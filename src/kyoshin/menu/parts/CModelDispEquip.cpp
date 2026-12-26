// The character model of the equipment screens.

#include "kyoshin/menu/parts/CModelDispEquip.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "monolib/work/CEventFile.hpp"

#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
// Default camera eye and target of the display.
static ml::CVec3 equipCameraPos(0.0f, 1.5f, 5.0f);
static ml::CVec3 equipCameraTarget(0.0f, 1.0f, 0.0f);

// The two idle animations picked at random by TickAnim.
static u32 equipSignAnimTable[2] = {0x7, 0x12};

CModelDispEquip::CModelDispEquip(CScn* scene, s32 equipSlot)
    : mScene(scene),
      weaponId(0),
      equipSlot(equipSlot),
      state(MODEL_DISP_EQUIP_STATE_BUILD_DISPLAY),
      alpha(1.0f),
      alphaTimer(0.0f),
      fadeDone(true),
      built(true),
      modelFileHandle(nullptr),
      effectData(nullptr) {
    CActParamHolder* holder = &actParamHolder;
    holder->mModel = nullptr;
    holder->mMcaAnim = nullptr;
    holder->mStateAnim = nullptr;
    holder->mWeaponAnim = nullptr;
    holder->timer = 0;
    holder->currentActor = nullptr;
    for (u8 i = 0; i < 2; i++) {
        holder->animModelPtrs[i] = nullptr;
        holder->animPtrs[i] = nullptr;
    }
    for (u8 i = 0; i < 8; i++) {
        holder->equipPtrs[i] = 0;
    }
    for (u8 i = 0; i < 9; i++) {
        FileSlot empty;
        fileSlots[i].handle = empty.handle;
        fileSlots[i].data = empty.data;
        fileSlots[i].flag = empty.flag;
    }
}

CModelDispEquip::~CModelDispEquip() {}

// Puts the camera back to its default place.
void CModelDispEquip::SyncScalePose() {
    mCameraPos = equipCameraPos;
    mCameraTarget = equipCameraTarget;
    mScene->findCamera(-1)->pointAt(mCameraPos, mCameraTarget, 0.0f);
}

void CModelDispEquip::StepStateDispatch() {
    switch (state) {
    case MODEL_DISP_EQUIP_STATE_BUILD_DISPLAY:
        if (built)
            return;
        BuildDisplay();
        break;
    case MODEL_DISP_EQUIP_STATE_STEP_FADE_OUT:
        StepFadeOut();
        break;
    case MODEL_DISP_EQUIP_STATE_STEP_IDLE_BUILD_OR_TICK:
        StepIdleBuildOrTick();
        break;
    case MODEL_DISP_EQUIP_STATE_STEP_FADE_IN:
        StepFadeIn();
        break;
    }
}

// Waits for the running loads and frees the models and files.
void CModelDispEquip::ResetDisplay() {
    CDeviceVI::waitForDrawDone();
    for (u8 i = 0; i < 9; i++) {
        closeFileHandle(&fileSlots[i].handle);
    }
    TeardownHolder(&actParamHolder);
    for (u8 i = 0; i < 9; i++) {
        FileSlot* slot = &fileSlots[i];
        if (slot->flag != 0) {
            slot->data = nullptr;
            slot->flag = 0;
        } else if (slot->data != nullptr) {
            mtl::MemManager::deallocate(slot->data);
            slot->data = nullptr;
        }
    }
    closeFileHandle(&modelFileHandle);
    if (effectData != nullptr) {
        gEffectSystem.releaseRes(effectData);
        if (effectData != nullptr) {
            mtl::MemManager::deallocate(effectData);
            effectData = nullptr;
        }
    }
    built = true;
}

bool CModelDispEquip::IsFadeDone() {
    return fadeDone;
}

bool CModelDispEquip::IsBuilt() {
    return built;
}

void CModelDispEquip::StartFadeOut() {
    if (state != MODEL_DISP_EQUIP_STATE_BUILD_DISPLAY) return;
    state = MODEL_DISP_EQUIP_STATE_STEP_FADE_OUT;
    fadeDone = false;
}

void CModelDispEquip::StartFadeIn() {
    state = MODEL_DISP_EQUIP_STATE_STEP_FADE_IN;
    fadeDone = false;
}

u32 CModelDispEquip::GetEquipSlot() {
    return (u32)(u8)equipSlot;
}

// Fades the model out after five frames.
void CModelDispEquip::StepFadeOut() {
    alphaTimer += 1.0f;
    if (alphaTimer >= 5.0f) {
        alpha -= 0.2f;
        if (alpha < 0.0f) {
            alpha = 0.0f;
            state = MODEL_DISP_EQUIP_STATE_STEP_IDLE_BUILD_OR_TICK;
            fadeDone = true;
        }
        CActParamHolder* holder = &actParamHolder;
        CScnItemModel* obj = holder->mModel;
        if (obj != nullptr) {
            obj->setTransparency(alpha);
        }
        ml::CCol4 color;
        color.set(1.0f, 1.0f, 1.0f, 1.0f - alpha);
        for (u8 i = 0; i < 2; i++) {
            if (holder->animPtrs[i] != nullptr) holder->animPtrs[i]->mColor = color;
        }
    }
}

void CModelDispEquip::StepIdleBuildOrTick() {
    if (!built)
        BuildDisplay();
    else
        TickAnim();
}

// Fades the model in.
void CModelDispEquip::StepFadeIn() {
    alpha += 0.2f;
    if (alpha > 1.0f) {
        alpha = 1.0f;
        state = MODEL_DISP_EQUIP_STATE_BUILD_DISPLAY;
        fadeDone = true;
    }
    CActParamHolder* holder = &actParamHolder;
    CScnItemModel* obj = holder->mModel;
    if (obj != nullptr) {
        obj->setTransparency(alpha);
    }
    ml::CCol4 color;
    color.set(1.0f, 1.0f, 1.0f, 1.0f - alpha);
    for (u8 i = 0; i < 2; i++) {
        if (holder->animPtrs[i] != nullptr) holder->animPtrs[i]->mColor = color;
    }
}

// Detaches the effects and releases the models, their animations and files.
void CModelDispEquip::TeardownHolder(CActParamHolder* holder) {
    CDeviceVI::waitForDrawDone();
    if (holder->mModel == nullptr)
        return;
    for (u8 i = 0; i < 2; i++) {
        CSchedule* e = holder->animPtrs[i];
        if (e != nullptr) {
            e->DetachChild(this);
            holder->animPtrs[i]->Retire();
            holder->animPtrs[i] = nullptr;
        }
        CScnItemModel* m = holder->animModelPtrs[i];
        if (m != nullptr) {
            if (equipSlot >= 3) {
                holder->mModel->unlinkFromNode(m);
                holder->actParams[i].releaseAnimObj(holder->mWeaponAnim);
            }
            holder->actParams[i].initAnimState();
        }
    }
    CScn::releaseItem(holder->mWeaponAnim);
    holder->mWeaponAnim = nullptr;
    for (u8 i = 0; i < 2; i++) {
        CScnItemModel* m = holder->animModelPtrs[i];
        if (m != nullptr) {
            CScn::releaseItem(m);
            holder->animModelPtrs[i] = nullptr;
        }
    }
    holder->actParam.releaseAnimObj(holder->mMcaAnim);
    holder->actParam.releaseAnimObj(holder->mStateAnim);
    holder->actParam.initAnimState();
    CScn::releaseItem(holder->mMcaAnim);
    CScn::releaseItem(holder->mStateAnim);
    CScn::releaseItem(holder->mModel);
    holder->mModel = nullptr;
    for (u8 i = 0; i < 9; i++) {
        if (fileSlots[i].flag != 0) {
            fileSlots[i].data = nullptr;
            fileSlots[i].flag = 0;
        } else if (fileSlots[i].data != nullptr) {
            mtl::MemManager::deallocate(fileSlots[i].data);
            fileSlots[i].data = nullptr;
        }
    }
    closeFileHandle(&modelFileHandle);
    if (effectData != nullptr) {
        gEffectSystem.releaseRes(effectData);
        if (effectData != nullptr) {
            mtl::MemManager::deallocate(effectData);
            effectData = nullptr;
        }
    }
}

void CModelDispEquip::BuildDisplay() {
    if (equipSlot < 3)
        BuildPartyModel();
    else
        BuildEquipModel();
}

// Shows one of the first three party members with a copy of its models in the field.
void CModelDispEquip::BuildPartyModel() {
    u32 filters[3] = {0x10, 0x100000, 0x200000};
    CActParamHolder* holder = &actParamHolder;
    CfEnumListHolder lh;
    lh.get()->startEnumObjects(filters[equipSlot], 0);
    if (lh.get()->mObjList.mCount >= 1) {
        cf::CfObjEnumList::sObjInfo* slot = lh.get()->getEntryAt(0);
        cf::CfObjectMove* cfMove = static_cast<cf::CfObjectMove*>(slot->object);
        if (cfMove != nullptr) {
            cf::CfObjectPc* actor = getCfObjectPc(cfMove);
            int ready = actor != nullptr;
            nw4r::g3d::ResFileData* m = nullptr;
            if (actor != nullptr) {
                m = actor->mModelData;
                if (m == nullptr) ready = 0;
                if (!actor->isReady()) ready = 0;
                if (LoadModelArc(actor->mDataIndex) == 0) ready = 0;
            }
            if (holder->mModel == nullptr && ready != 0) {
                holder->currentActor = actor;
                holder->mModel = mScene->loadModel(m, -1, 1);
                holder->mModel->setEyeState(0);
                holder->equipPtrs[1] =
((u32)actor->getResId(1) >> 10) & 0x3FF;
                s16 be = actor->getResEntryIndex();
                ResInfoEntry* entries = cf::CfRes::tryGetPcEntry(be, 0);
                for (u8 idx = 2; idx <= 5; idx++) {
if (actor->getResId(idx) != 0) {
                        cf::IResInfo* obj = entries[idx].mInfo;
                        holder->mModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(obj->getResourceBase(&entries[idx], actor->mDataIndex)));
                        holder->equipPtrs[idx] =
((u32)actor->getResId(idx) >> 10) & 0x3FF;
                    }
                }
                holder->mMcaAnim = initMcaFile(mScene, actor->mMotionData, "BBB");
                holder->mStateAnim = initMcaFile(mScene,
                    actor->getBattleMotionData(), "FFF");
                holder->actParam.initAnimState();
                holder->actParam.attachAnimObj(holder->mModel, holder->mStateAnim, actor->getBattleMotionData());
                holder->actParam.pushAnimNode(holder->mMcaAnim, actor->mMotionData);
                holder->actParam.mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
                holder->actParam.setAnimSubPos(ml::CVec3(0.2f, 0.0f, 0.0f));
                holder->actParam.mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER | CActParamAnim::ANIM_NO_GRAVITY | CActParamAnim::ANIM_NO_TURN);
                setActParamParent(&holder->actParam, this);
                mModelPos = ml::CVec3(0.2f, 0.0f, 0.0f);
                mModelRotY = 0.0f;
                ResInfoEntry* mainSlot = cf::CfRes::tryGetPcWeaponEntry(be);
                if ((actor->mLoadFlags & cf::CfObject::LOAD_WEAPON0) != 0) {
                    holder->animModelPtrs[0] = mScene->loadModel((nw4r::g3d::ResFileData*)mainSlot->mInfo->getResourceBase(mainSlot, 0));
                    if (holder->animModelPtrs[0] != nullptr) {
                        holder->mModel->linkToNamedNode(
                            holder->animModelPtrs[0],
                            actor->getDefMountName(0), nullptr);
                    }
                }
                if ((actor->mLoadFlags & cf::CfObject::LOAD_WEAPON1) != 0) {
                    holder->animModelPtrs[1] = mScene->loadModel((nw4r::g3d::ResFileData*)mainSlot->mInfo->getResourceBase(mainSlot, 0));
                    if (holder->animModelPtrs[1] != nullptr) {
                        holder->mModel->linkToNamedNode(
                            holder->animModelPtrs[1],
                            actor->getDefMountName(1), nullptr);
                    }
                }
                if ((actor->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION) != 0) {
                    if (actor->getWeaponMotionData() != nullptr) {
                        CMcaFile mca(actor->getWeaponMotionData());
                        holder->mWeaponAnim = mScene->createItemAnim(mca.mResFile, "AAA");
                        for (u8 i = 0; i < 2; i++) {
                            CScnItemModel* am =
                                holder->animModelPtrs[i];
                            if (am == nullptr || holder->mWeaponAnim == nullptr)
                                continue;
                            holder->actParams[i].mSubIndex = i;
                            holder->actParams[i].setStateFlags();
                            holder->actParams[i].attachAnimObj(am, holder->mWeaponAnim, actor->getWeaponMotionData());
                            holder->actParams[i].startAnimSlot((int)(u32)holder->actParam.getCurrentActionId(), 0, -1, 0);
                        }
                    }
                }
                if (actor->mDataIndex == cf::CHARA_FIORA_MECHON) {
                    if ((u32)cf::CfGameManager::getStoryProgress() >= 0x167) {
                        actor->mModel->setNodeVisible("core", 0);
                    }
                }
                holder->timer = 0x96;
                holder->mModel->setTransparency(alpha);
                holder->mModel->setFixedLight(3, 0);
                built = true;
                StartFadeOut();
            } else if (holder->mModel != nullptr && ready == 0) {
                TeardownHolder(holder);
            }
        }
    } else {
        TeardownHolder(holder);
    }
}

void setActParamParent(CActParamAnim* anim, IActParamEvent* listener) {
    anim->mEventReceiver = reinterpret_cast<u32>(listener);
    anim->mData.mEvent = listener;
}

// Shows a party member that is not in the field: loads three animation files and the five models of its equipment and
// its weapon.
void CModelDispEquip::BuildEquipModel() {
    CActParamHolder* holder = &actParamHolder;
    CPartyMemBudget budget;
    ActParamStream* itemAnimData;
    if (holder->mModel != nullptr) return;

    cf::CtrlObjectParamWork::getSlots();
    u8 charId = (u8)getPartyPcId((u8)equipSlot);
    if (charId == 0) return;

    cf::CtrlObjectParamEntry* rec = cf::CtrlObjectParamWork::getCharEntry(charId);
    weaponId = rec->mItemRows[5];
    holder->equipPtrs[1] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->mItemRows[0], 1, 0);
    holder->equipPtrs[2] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->mItemRows[1], 2, 0);
    holder->equipPtrs[3] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->mItemRows[2], 3, 0);
    holder->equipPtrs[4] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->mItemRows[3], 4, 0);
    holder->equipPtrs[5] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->mItemRows[4], 5, 0);

    u32 weaponRes = cf::CfBdat::getResByIndex(weaponId & 0xFFFF);
    holder->equipPtrs[6] = weaponRes;
    s32 allLoaded = 1;
    // Slots 6 to 8 are the animation files. Characters 4, 12 and 13 have an own one for the weapon group 0x2B.
    if (fileSlots[6].data == nullptr) {
        if (fileSlots[6].handle == nullptr) {
            u32 weaponGroup = (weaponRes >> 20) & 0x7F;
            char buf1[0x20];
            if ((charId == cf::CHARA_DUNBAN || (u16)(charId + 0x10000 - 0xC) <= 1) && weaponGroup == 0x2B) {
                sprintf(buf1, "/chr/jp/pc/mp%02d%02d%02d.mca", charId, weaponGroup, 0xa);
            } else {
                sprintf(buf1, "/chr/jp/pc/mp%02d%02d%02d.mca", charId, 0, 0xa);
            }
            int size = CDeviceFile::getFileSize(buf1, 1);
            mtl::ALLOC_HANDLE alloc = budget.pickHandle(size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, buf1, this, 0, 0);
            fileSlots[6].handle = fh;
            CDeviceFile::setHandleTailAlloc(fh);
        }
        allLoaded = 0;
    }
    if (fileSlots[7].data == nullptr) {
        if (fileSlots[7].handle == nullptr) {
            u32 weaponGroup = (holder->equipPtrs[6] >> 20) & 0x7F;
            char buf2[0x20];
            if ((charId == cf::CHARA_DUNBAN || (u16)(charId + 0x10000 - 0xC) <= 1) && weaponGroup == 0x2B) {
                sprintf(buf2, "/chr/jp/pc/mp%02d%02d%02d.mca", charId, weaponGroup, 0x14);
            } else {
                sprintf(buf2, "/chr/jp/pc/mp%02d%02d%02d.mca", charId, 0, 0x14);
            }
            int size = CDeviceFile::getFileSize(buf2, 1);
            mtl::ALLOC_HANDLE alloc = budget.pickHandle(size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, buf2, this, 0, 0);
            fileSlots[7].handle = fh;
            CDeviceFile::setHandleTailAlloc(fh);
        }
        allLoaded = 0;
    }
    if (fileSlots[8].data == nullptr) {
        if (fileSlots[8].handle == nullptr) {
            char* name = BdatTouchStringCell("ITM_wpnlist", "resource", rec->mItemRows[5]);
            char buf3[0x20];
            sprintf(buf3, "/chr/jp/wp/mw%s.mca", name + 2);
            if (strlen(buf3) >= 0x15) {
                if (buf3[0xE] != '9') buf3[0xE] = '1';
                buf3[0xF] = '0';
                buf3[0x10] = '1';
            }
            u32 weaponGroup = (holder->equipPtrs[6] >> 20) & 0x7F;
            if ((charId == cf::CHARA_DUNBAN || (u16)(charId + 0x10000 - 0xC) <= 1) && weaponGroup == 0x2B) {
                buf3[0xE] = '3';
            }
            int size = CDeviceFile::getFileSize(buf3, 1);
            if (size >= 0) {
                mtl::ALLOC_HANDLE alloc = budget.pickHandle(size);
                CFileHandle* fh = CDeviceFile::readFile(alloc, buf3, this, 0, 0);
                fileSlots[8].handle = fh;
                CDeviceFile::setHandleTailAlloc(fh);
            }
        }
        allLoaded = 0;
    }

    // Slots 0 to 4 are the equipment, slot 5 is the weapon. Models that the field already holds are shared.
    ml::FixStr<64> buf(false);
    // Emptied for every model.
    for (u32 i = 1, slot = 0; i <= 6; i++, slot++) {
        u32 modelId = holder->equipPtrs[i];
        if (modelId == 0) continue;
        buf.mString[0] = '\0';
        buf.mLength = 0;
        if (formatToken(buf, modelId, 1, 1) == 0) continue;
        FileSlot* fs = &fileSlots[slot];
        if (fs->data != nullptr) continue;
        allLoaded = 0;
        if (!cf::CfRes::isGridLoadIdle()) continue;
        if (charId > 8) {
            if (fs->handle != nullptr) continue;
            int size = CDeviceFile::getFileSize(buf.mString, 1);
            mtl::ALLOC_HANDLE alloc = budget.pickHandle(size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, buf.mString, this, 0, 0);
            fs->handle = fh;
            CDeviceFile::setHandleTailAlloc(fh);
        } else {
            fs->flag = 1;
            int outType;
            fs->data = cf::CfRes::tryResolveToken(holder->equipPtrs[i], &outType);
            if (outType == -1) {
                cf::CfGameManager::requestCharResources(charId, 0);
            }
        }
    }

    if (LoadModelArc(charId) == 0) allLoaded = 0;
    if (allLoaded == 0) return;

    holder->mModel = mScene->loadModel(static_cast<nw4r::g3d::ResFileData*>(fileSlots[0].data), -1, 1);
    holder->mModel->setEyeState(0);
    holder->mModel->setLeafFlag4000(1);
    holder->mModel->setDynamicsRestart(1);
    if (holder->mModel == nullptr) return;
    holder->mModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(fileSlots[1].data));
    holder->mModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(fileSlots[2].data));
    holder->mModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(fileSlots[3].data));
    holder->mModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(fileSlots[4].data));

    // Where the weapon sits: 2 off hand, 3 and 8 both hands, all others main hand.
    nw4r::g3d::ResFileData* weaponFile = static_cast<nw4r::g3d::ResFileData*>(fileSlots[5].data);
    u8 wtype = (u8)BdatGetU8ByTableKey("ITM_wpnlist", "def_mount", rec->mItemRows[5]);
    if (wtype == 8) {
        holder->animModelPtrs[0] = mScene->loadModel(weaponFile);
        holder->animModelPtrs[1] = mScene->loadModel(weaponFile);
    } else {
        wtype = (u8)BdatGetU8ByTableKey("ITM_wpnlist", "bat_mount", rec->mItemRows[5]);
        if (wtype == 3) {
            holder->animModelPtrs[0] = mScene->loadModel(weaponFile);
            holder->animModelPtrs[1] = mScene->loadModel(weaponFile);
        } else if (wtype == 2) {
            holder->animModelPtrs[0] = mScene->loadModel(weaponFile);
        } else {
            holder->animModelPtrs[1] = mScene->loadModel(weaponFile);
        }
    }

    // Name the anim models and attach them to the display model.
    if (holder->animModelPtrs[0] != nullptr) {
        u8 sub = (u8)bdatBitFromCol(rec->mItemRows[5], "def_mount", 0);
        if (sub != 0) {
            holder->mModel->linkToNamedNode(
                holder->animModelPtrs[0],
                getWeaponMountName(sub), nullptr);
        }
    }
    if (holder->animModelPtrs[1] != nullptr) {
        u8 sub = (u8)bdatBitFromCol(rec->mItemRows[5], "def_mount", 1);
        if (sub != 0) {
            holder->mModel->linkToNamedNode(
                holder->animModelPtrs[1],
                getWeaponMountName(sub), nullptr);
        }
    }

    ActParamStream* stateData = static_cast<ActParamStream*>(fileSlots[6].data);
    ActParamStream* mcaData = static_cast<ActParamStream*>(fileSlots[7].data);
    holder->mMcaAnim = initMcaFile(mScene, mcaData, "BBB");
    holder->mStateAnim = initMcaFile(mScene, stateData, "FFF");
    holder->actParam.initAnimState();
    holder->actParam.attachAnimObj(holder->mModel, holder->mStateAnim, stateData);
    holder->actParam.pushAnimNode(holder->mMcaAnim, mcaData);
    holder->actParam.mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
    holder->actParam.setAnimSubPos(ml::CVec3(0.2f, 0.0f, 0.0f));
    holder->actParam.mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER | CActParamAnim::ANIM_NO_GRAVITY | CActParamAnim::ANIM_NO_TURN);
    setActParamParent(&holder->actParam, this);
    mModelPos = ml::CVec3(0.2f, 0.0f, 0.0f);
    mModelRotY = 0.0f;

    itemAnimData = static_cast<ActParamStream*>(fileSlots[8].data);
    CMcaFile mca(itemAnimData);
    holder->mWeaponAnim = mScene->createItemAnim(mca.mResFile, "AAA");

    // Start the weapon animations.
    for (u8 i = 0; i < 2; i++) {
        CScnItemModel* am = holder->animModelPtrs[i];
        if (am != nullptr && holder->mWeaponAnim != nullptr) {
            holder->actParams[i].mSubIndex = i;
            holder->actParams[i].setStateFlags();
            holder->actParams[i].attachAnimObj(am, holder->mWeaponAnim, itemAnimData);
            holder->actParams[i].startAnimSlot((int)(u32)holder->actParam.getCurrentActionId(), 0, -1, 0);
        }
    }

    // Character 8 gets a special greeting at high progress.
    if (charId == cf::CHARA_FIORA_MECHON) {
        if ((u32)cf::CfGameManager::getStoryProgress() >= 0x167) {
            holder->mModel->setNodeVisible("core", 0);
        }
    }

    holder->timer = 0x96;
    holder->mModel->setTransparency(alpha);
    holder->mModel->setFixedLight(3, 0);
    built = true;
    StartFadeOut();
}

// Loads the effect archive of a weapon.
int CModelDispEquip::LoadModelArc(u32 pcId) {
    CPartyMemBudget budget;
    if (effectData != nullptr)
        return 1;
    if (modelFileHandle == nullptr) {
        u32 h = cf::CfGameManager::getCharSlotRes(pcId, 5);
        // As above, constructed as unused and set to empty by hand.
        ml::FixStr<64> buf(false);
        buf.mString[0] = '\0';
        buf.mLength = 0;
        // Token 15: param1 = param, param2 = the column's 7-bit field at 20..26.
        formatToken(buf, ((u32)pcId << 20) | 0x78000000 | (((h >> 20) & 0x7F) << 10), 1, 1);
        int size = CDeviceFile::getFileSize(buf.mString, 1);
        if (size >= 0) {
            mtl::ALLOC_HANDLE alloc = budget.pickHandle(size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, buf.mString, this, 0, 0);
            modelFileHandle = fh;
            CDeviceFile::setHandleTailAlloc(fh);
        }
    }
    return 0;
}

// Plays one of the idle animations at random intervals and steps the models.
void CModelDispEquip::TickAnim() {
    CActParamHolder* holder = &actParamHolder;
    if (actParamHolder.mModel == nullptr)
        return;
    if (holder->timer <= 0) {
        int r = ml::MTRand::getInstance()->rand31();
        s32 anim = equipSignAnimTable[r % 2];
        if ((anim == 0x12 && holder->actParam.mMoveState == 0) ||
            (anim == 0x7 && holder->actParam.mMoveState == 0xb)) {
            holder->actParam.startAnimSlot((int)anim, 0, -1, 0);
        }
        holder->timer = 0x96;
    }
    holder->timer--;
    holder->actParam.tickAnimFrame();
    for (int i = 0; i < 2; i++) {
        if (holder->animModelPtrs[i] != nullptr)
            holder->actParams[i].tickAnimFrame();
    }
}

// Takes the data of the files asked for: nine model and animation files and the effect archive.
bool CModelDispEquip::OnFileEvent(CEventFile* event) {
    u8* d;
    for (u8 i = 0; i < 9; i++) {
        FileSlot* slot = &fileSlots[i];
        if (slot->handle != event->mFileHandle)
            continue;
        d = slot->handle->mData;
        slot->handle->mData = nullptr;
        slot->data = d;
        slot->handle = nullptr;
        return true;
    }
    if (modelFileHandle == event->mFileHandle) {
        if (event->mResult == CBM_DONE) {
            d = modelFileHandle->mData;
            modelFileHandle->mData = nullptr;
            effectData = reinterpret_cast<SchedResData*>(d);
            gEffectSystem.loadRes(effectData);
        }
        modelFileHandle = nullptr;
    }
    return false;
}

// Hangs a weapon model on another node of the body.
void CModelDispEquip::RearmAnimSlot(const char* name, int index) {
    CActParamHolder* holder = &actParamHolder;
    if (holder->animModelPtrs[index] != nullptr) {
        holder->mModel->unlinkFromNode(
            holder->animModelPtrs[index]);
        holder->mModel->linkToNamedNode(
            holder->animModelPtrs[index],
            name, nullptr);
    }
}

void CModelDispEquip::RearmAnimSlotChecked(cf::CfObjectPc* actor, const char* name, int index) {
    if (actor == nullptr) return;
    if (findWeaponMount(name) <= 0) return;
    CActParamHolder* holder = &actParamHolder;
    if (holder->animModelPtrs[index] == nullptr) return;
    holder->mModel->unlinkFromNode(
        holder->animModelPtrs[index]);
    holder->mModel->linkToNamedNode(
        holder->animModelPtrs[index],
        name, nullptr);
}

// The first three members are in the field and know their nodes, the others look them up by weapon.
void CModelDispEquip::onItemMount(CActParamAnim* parent, int kind, int index) {
    if (equipSlot < 3)
        SwapPartyEquip(parent, kind, index);
    else
        SwapWeaponEquip(parent, kind, index);
}

// Hangs a weapon on its node: `kind` 0 the one for battle, 1 the one at rest; `subKind` is the hand.
void CModelDispEquip::SwapPartyEquip(CActParamAnim* parent,
                              int kind, int subKind) {
    CActParamHolder* holder = &actParamHolder;
    if (holder->mModel != parent->mModel) return;
    u32 filters[3] = {0x10, 0x100000, 0x200000};
    CfEnumListHolder lh;
    lh.get()->startEnumObjects(filters[equipSlot], 0);
    if (lh.get()->mObjList.mCount >= 1) {
        cf::CfObjEnumList::sObjInfo* slot = lh.get()->getEntryAt(0);
        cf::CfObjectMove* cfMove = static_cast<cf::CfObjectMove*>(slot->object);
        if (cfMove != nullptr) {
            cf::CfObjectPc* actor = getCfObjectPc(cfMove);
            const char* res = nullptr;
            int idx = 0;
            switch (kind) {
            case 0:
                switch (subKind) {
                case 0:
                    idx = 0;
                    res = actor->getBatMountName(idx);
                    break;
                case 1:
                    idx = 1;
                    res = actor->getBatMountName(idx);
                    break;
                }
                if (res != nullptr) RearmAnimSlotChecked(actor, res, idx);
                break;
            case 1:
                switch (subKind) {
                case 0:
                    idx = 0;
                    res = actor->getDefMountName(idx);
                    break;
                case 1:
                    idx = 1;
                    res = actor->getDefMountName(idx);
                    break;
                }
                if (res != nullptr) RearmAnimSlotChecked(actor, res, idx);
                break;
            }
        }
    }
}

// Hangs a weapon on the node of the item table: `kind` 0 "bat_mount", 1 "def_mount"; `subKind` is the hand.
void CModelDispEquip::SwapWeaponEquip(CActParamAnim* unused,
                              int kind, int subKind) {
    cf::CfGameManager::getPlayer(0);
    const char* mountName = nullptr;
    int index = 0;
    switch (kind) {
    case 0:
        switch (subKind) {
        case 0:
            index = 0;
            mountName = getWeaponMountName((u8)bdatBitFromCol(weaponId, "bat_mount", 0));
            break;
        case 1:
            index = 1;
            mountName = getWeaponMountName((u8)bdatBitFromCol(weaponId, "bat_mount", 1));
            break;
        }
        if (mountName != nullptr)
            RearmAnimSlot(mountName, index);
        break;
    case 1:
        switch (subKind) {
        case 0:
            index = 0;
            mountName = getWeaponMountName((u8)bdatBitFromCol(weaponId, "def_mount", 0));
            break;
        case 1:
            index = 1;
            mountName = getWeaponMountName((u8)bdatBitFromCol(weaponId, "def_mount", 1));
            break;
        }
        if (mountName != nullptr)
            RearmAnimSlot(mountName, index);
        break;
    }
}

// The weapons follow the animation of the body.
void CModelDispEquip::driveTransition(CActParamAnim* src, u32 kind, const CActParamRec*, u32, u32) {
    CActParamHolder* holder = &actParamHolder;
    for (u8 i = 0; i < 2; i++) {
        if (holder->animModelPtrs[i] != nullptr) {
            u32 p = holder->actParam.getActionNo();
            holder->actParams[i].mActionNo = p;
            holder->actParams[i].startAnimSlot(kind, 0, -1, 0);
        }
    }
}

void CModelDispEquip::driveRequest(CActParamAnim*, const CfMoveParam*) {}

// Starts the effect of the weapons, or puts the running ones on channel 1.
void CModelDispEquip::dispatchRequest(CActParamAnim* src, const CfMoveReqParam* cmd) {
    CActParamHolder* holder = &actParamHolder;
    if (cmd->mMode == CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_A) {
        int val = 0xb;
        u8 c = cmd->mName[0];
        if ((u8)(c - '0') <= 9)
            val = atoi(cmd->mName);
        for (u8 i = 0; i < 2; i++) {
            if (holder->animModelPtrs[i] != nullptr &&
                holder->animPtrs[i] == nullptr) {
                CSchedule* effect =
                    gEffectSystem.addSchedReq(effectData, mScene, val - 1, 1, 0);
                holder->animPtrs[i] = effect;
                if (effect != nullptr) {
                    effect->AttachChild(this);
                    holder->animPtrs[i]->mAct =
                        holder->animModelPtrs[i]->getEffectAct();
                }
            }
        }
    } else if (cmd->mMode == CfMoveReqParam::CF_MOVE_REQUEST_MODE_TRANSFER_SLOTS_A) {
        for (u8 i = 0; i < 2; i++) {
            CSchedule* effect = holder->animPtrs[i];
            if (effect != nullptr)
                effect->mChannel = 1;
        }
    }
}

void CModelDispEquip::driveMoveSounds(CActParamAnim*, const CfMoveSndParam*) {}

// An effect has ended by itself: forget it.
void CModelDispEquip::OnScheduleDelete(CSchedule* pSchedule) {
    CModelDispEquip* equip = this;
    CActParamHolder* holder = &equip->actParamHolder;
    for (u8 i = 0; i < 2; i++) {
        if (holder->animPtrs[i] == pSchedule) {
            holder->animPtrs[i] = nullptr;
        }
    }
}

void CModelDispEquip::SetEquipSlot(s32 val) {
    ResetDisplay();
    if (val >= 0)
        equipSlot = val;
    built = false;
}

void CModelDispEquip::NextEquipSlot() {
    ResetDisplay();
    equipSlot += 1;
    if (equipSlot >= getPartyCount())
        equipSlot = 0;
    built = false;
}

void CModelDispEquip::PrevEquipSlot() {
    ResetDisplay();
    if (--equipSlot < 0)
        equipSlot = getPartyCount() - 1;
    built = false;
}

// Turns the model to one side.
void CModelDispEquip::TurnModelPlus() {
    if (actParamHolder.mModel != nullptr) {
        mModelRotY += 0.1f;
        actParamHolder.actParam.mFlags.reset(CActParamAnim::ANIM_NO_TURN);
        actParamHolder.actParam.snapRotY(mModelRotY);
        actParamHolder.actParam.mFlags.set(CActParamAnim::ANIM_NO_TURN);
    }
}

// Turns the model to the other side.
void CModelDispEquip::TurnModelMinus() {
    if (actParamHolder.mModel != nullptr) {
        mModelRotY -= 0.1f;
        actParamHolder.actParam.mFlags.reset(CActParamAnim::ANIM_NO_TURN);
        actParamHolder.actParam.snapRotY(mModelRotY);
        actParamHolder.actParam.mFlags.set(CActParamAnim::ANIM_NO_TURN);
    }
}

// Moves the camera up, to its limit.
void CModelDispEquip::MoveCameraUp() {
    mCameraPos.y += 0.1f;
    if (mCameraPos.y > 4.0f)
        mCameraPos.y = 4.0f;
    mCameraTarget.y += 0.1f;
    if (mCameraTarget.y > 3.5f)
        mCameraTarget.y = 3.5f;
    mScene->findCamera(-1)->pointAt(mCameraPos, mCameraTarget, 0.0f);
}

// Moves the camera down, to its limit.
void CModelDispEquip::MoveCameraDown() {
    mCameraPos.y -= 0.1f;
    if (mCameraPos.y < -1.0f)
        mCameraPos.y = -1.0f;
    mCameraTarget.y -= 0.1f;
    if (mCameraTarget.y < -1.5f)
        mCameraTarget.y = -1.5f;
    mScene->findCamera(-1)->pointAt(mCameraPos, mCameraTarget, 0.0f);
}

// Moves the camera nearer, to its limit.
void CModelDispEquip::MoveCameraNear() {
    mCameraPos.z -= 0.1f;
    if (mCameraPos.z < 2.0f)
        mCameraPos.z = 2.0f;
    mScene->findCamera(-1)->pointAt(mCameraPos, mCameraTarget, 0.0f);
}

// Moves the camera away, to its limit.
void CModelDispEquip::MoveCameraFar() {
    mCameraPos.z += 0.1f;
    if (mCameraPos.z > 8.0f)
        mCameraPos.z = 8.0f;
    mScene->findCamera(-1)->pointAt(mCameraPos, mCameraTarget, 0.0f);
}

// Puts the model and the camera back; the model stands at x 0.2.
void CModelDispEquip::ResetViewShifted() {
    if (actParamHolder.mModel != nullptr) {
        mModelPos = ml::CVec3(0.2f, 0.0f, 0.0f);
        mModelRotY = 0.0f;
        actParamHolder.actParam.mFlags.reset(CActParamAnim::ANIM_NO_TURN);
        actParamHolder.actParam.snapRotY(mModelRotY);
        actParamHolder.actParam.mFlags.set(CActParamAnim::ANIM_NO_TURN);
        actParamHolder.actParam.mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
        actParamHolder.actParam.setAnimSubPos(mModelPos);
        actParamHolder.actParam.mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER);
    }
    mCameraPos = equipCameraPos;
    mCameraTarget = equipCameraTarget;
    mScene->findCamera(-1)->pointAt(mCameraPos, mCameraTarget, 0.0f);
}

// Puts the model and the camera back; the model stands at x 0.
void CModelDispEquip::ResetView() {
    if (actParamHolder.mModel != nullptr) {
        mModelPos = ml::CVec3(0.0f, 0.0f, 0.0f);
        mModelRotY = 0.0f;
        actParamHolder.actParam.mFlags.reset(CActParamAnim::ANIM_NO_TURN);
        actParamHolder.actParam.snapRotY(mModelRotY);
        actParamHolder.actParam.mFlags.set(CActParamAnim::ANIM_NO_TURN);
        actParamHolder.actParam.mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
        actParamHolder.actParam.setAnimSubPos(mModelPos);
        actParamHolder.actParam.mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER);
    }
    mCameraPos = equipCameraPos;
    mCameraTarget = equipCameraTarget;
    mScene->findCamera(-1)->pointAt(mCameraPos, mCameraTarget, 0.0f);
}
