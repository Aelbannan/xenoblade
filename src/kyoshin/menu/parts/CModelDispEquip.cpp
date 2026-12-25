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
static ml::CVec3 equipScaleBaseA(0.0f, 1.5f, 5.0f);
static ml::CVec3 equipScaleBaseB(0.0f, 1.0f, 0.0f);

// The two idle animations picked at random by ModelDispEquip_TickAnim.
static u32 equipSignAnimTable[2] = {0x7, 0x12};

void storeFloat4(float* dest, float a, float b, float c, float d);

CModelDispEquip::CModelDispEquip(CScn* scene, s32 equipSlot)
    : mScene(scene),
      weaponId(0),
      equipSlot(equipSlot),
      state(MODEL_DISP_EQUIP_STATE_BUILD_DISPLAY),
      alpha(1.0f),
      alphaTimer(0.0f),
      state20(1),
      state21(1),
      modelFileHandle(NULL),
      modelData(NULL) {
    CActParamHolder* holder = &actParamHolder;
    holder->mModel = NULL;
    holder->mMcaAnim = NULL;
    holder->mStateAnim = NULL;
    holder->unk_55C = NULL;
    holder->timer = 0;
    holder->currentActor = 0;
    for (u8 i = 0; i < 2; i++) {
        holder->animModelPtrs[i] = NULL;
        holder->animPtrs[i] = NULL;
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

// -O4,s unit
CModelDispEquip::~CModelDispEquip() {}

// Puts the camera back to its default place.
void CModelDispEquip::SyncScalePose() {
    scale1 = equipScaleBaseA;
    scale2 = equipScaleBaseB;
    ScnCamPointAt(mScene->findCamera(-1), scale1, scale2, 0.0f);
}

void CModelDispEquip::StepStateDispatch() {
    switch (state) {
    case MODEL_DISP_EQUIP_STATE_BUILD_DISPLAY:
        if (state21 != 0)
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
            slot->data = 0;
            slot->flag = 0;
        } else if (slot->data != 0) {
            mtl::MemManager::deallocate(slot->data);
            slot->data = 0;
        }
    }
    closeFileHandle(&modelFileHandle);
    u8* md = modelData;
    if (md != NULL) {
        gEffectSystem.EffSched_ReleaseRes(md);
        u8* md2 = modelData;
        if (md2 != NULL) {
            mtl::MemManager::deallocate(md2);
            modelData = NULL;
        }
    }
    state21 = 1;
}

int CModelDispEquip::GetState20() {
    return state20;
}

int CModelDispEquip::GetState21() {
    return state21;
}

void CModelDispEquip::StartFadeOut() {
    if (state != MODEL_DISP_EQUIP_STATE_BUILD_DISPLAY) return;
    state = MODEL_DISP_EQUIP_STATE_STEP_FADE_OUT;
    state20 = 0;
}

void CModelDispEquip::StartFadeIn() {
    state = MODEL_DISP_EQUIP_STATE_STEP_FADE_IN;
    state20 = 0;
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
            state20 = 1;
        }
        CActParamHolder* holder = &actParamHolder;
        CScnItemModel* obj = holder->mModel;
        if (obj != 0) {
            obj->setTransparency(alpha);
        }
        struct V4 {
            u32 w[4];
        };
        u32 tmp[4];
        storeFloat4(reinterpret_cast<float*>(tmp), 1.0f, 1.0f,
                      1.0f, 1.0f - alpha);
        CSchedule* p;
        for (u8 i = 0; i < 2; i++) {
            p = holder->animPtrs[i];
            if (p != 0)
                *(V4*)&p->mColor = *(const V4*)tmp;
        }
    }
}

void storeFloat4(float* dest, float a, float b, float c, float d) {
    dest[0] = a;
    dest[1] = b;
    dest[2] = c;
    dest[3] = d;
}

void CModelDispEquip::StepIdleBuildOrTick() {
    if (state21 == 0)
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
        state20 = 1;
    }
    CActParamHolder* holder = &actParamHolder;
    CScnItemModel* obj = holder->mModel;
    if (obj != 0) {
        obj->setTransparency(alpha);
    }
    u32 tmp[4];
    storeFloat4((float*)tmp, 1.0f, 1.0f, 1.0f,
                  1.0f - alpha);
    struct V4 { u32 w[4]; };
    CSchedule* p;
    for (u8 i = 0; i < 2; i++) {
        p = holder->animPtrs[i];
        if (p != 0)
            *(V4*)&p->mColor = *(const V4*)tmp;
    }
}

// Detaches the effects and releases the models, their animations and files.
void CModelDispEquip::TeardownHolder(CActParamHolder* holder) {
    CDeviceVI::waitForDrawDone();
    if (holder->mModel == 0)
        return;
    for (u8 i = 0; i < 2; i++) {
        CSchedule* e = holder->animPtrs[i];
        if (e != 0) {
            e->DetachChild(this);
            holder->animPtrs[i]->Retire();
            holder->animPtrs[i] = 0;
        }
        CScnItemModel* m = holder->animModelPtrs[i];
        if (m != 0) {
            if (equipSlot >= 3) {
                holder->mModel->unlinkFromNode(m);
                holder->actParams[i].releaseAnimObj(holder->unk_55C);
            }
            holder->actParams[i].initAnimState();
        }
    }
    Scn_ReleaseItem(holder->unk_55C);
    holder->unk_55C = 0;
    for (u8 i = 0; i < 2; i++) {
        CScnItemModel* m = holder->animModelPtrs[i];
        if (m != 0) {
            Scn_ReleaseItem(m);
            holder->animModelPtrs[i] = 0;
        }
    }
    holder->actParam.releaseAnimObj(holder->mMcaAnim);
    holder->actParam.releaseAnimObj(holder->mStateAnim);
    holder->actParam.initAnimState();
    Scn_ReleaseItem(holder->mMcaAnim);
    Scn_ReleaseItem(holder->mStateAnim);
    Scn_ReleaseItem(holder->mModel);
    holder->mModel = 0;
    for (u8 i = 0; i < 9; i++) {
        if (fileSlots[i].flag != 0) {
            fileSlots[i].data = 0;
            fileSlots[i].flag = 0;
        } else if (fileSlots[i].data != 0) {
            mtl::MemManager::deallocate(fileSlots[i].data);
            fileSlots[i].data = 0;
        }
    }
    closeFileHandle(&modelFileHandle);
    // Nested re-tests: each condition reloads modelData from memory.
    if (modelData != 0) {
        gEffectSystem.EffSched_ReleaseRes(modelData);
        u8* md = modelData;
        if (md != 0) {
            mtl::MemManager::deallocate(md);
            modelData = 0;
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
        if (cfMove != 0) {
            cf::CfObjectPc* actor = getCfObjectPc(cfMove);
            int ready = actor != 0;
            nw4r::g3d::ResFileData* m = 0;
            if (actor != 0) {
                m = reinterpret_cast<nw4r::g3d::ResFileData*>(actor->mModelData);
                if (m == 0) ready = 0;
                if (actor->isReady() == 0) ready = 0;
                if (LoadModelArc(actor->mDataIndex) == 0) ready = 0;
            }
            if (holder->mModel == 0 && ready != 0) {
                holder->currentActor = actor;
                holder->mModel = mScene->loadModel(m, -1, 1);
                holder->mModel->setEyeState(0);
                holder->equipPtrs[1] =
((u32)actor->getResId(1) >> 10) & 0x3FF;
                s16 be = actor->getResEntryIndex();
                ResInfoEntry* param = cf::CfRes::tryGetPcEntry(be, 0);
                for (u8 idx = 2; idx <= 5; idx++) {
if (actor->getResId(idx) != 0) {
                        cf::IResInfo* obj = param[idx].mInfo;
                        holder->mModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(obj->getResourceBase(&param[idx], actor->mDataIndex)));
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
                holder->actParam.mFlags.reset(0x100);
                holder->actParam.setAnimSubPos(ml::CVec3(0.2f, 0.0f, 0.0f));
                holder->actParam.mFlags.set(0x160);
                setActParamParent(&holder->actParam, this);
                color = ml::CVec3(0.2f, 0.0f, 0.0f);
                colorA = 0.0f;
                ResInfoEntry* mainSlot = cf::CfRes::tryGetPcWeaponEntry(be);
                if ((actor->mLoadFlags & cf::CfObject::LOAD_WEAPON0) != 0) {
                    holder->animModelPtrs[0] = mScene->loadModel((nw4r::g3d::ResFileData*)mainSlot->mInfo->getResourceBase(mainSlot, 0));
                    if (holder->animModelPtrs[0] != 0) {
                        holder->mModel->linkToNamedNode(
                            holder->animModelPtrs[0],
                            actor->getDefMountName(0), 0);
                    }
                }
                if ((actor->mLoadFlags & cf::CfObject::LOAD_WEAPON1) != 0) {
                    holder->animModelPtrs[1] = mScene->loadModel((nw4r::g3d::ResFileData*)mainSlot->mInfo->getResourceBase(mainSlot, 0));
                    if (holder->animModelPtrs[1] != 0) {
                        holder->mModel->linkToNamedNode(
                            holder->animModelPtrs[1],
                            actor->getDefMountName(1), 0);
                    }
                }
                if ((actor->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION) != 0) {
                    if (actor->getWeaponMotionData() != 0) {
                        CMcaFile mca(actor->getWeaponMotionData());
                        holder->unk_55C = mScene->createItemAnim((nw4r::g3d::ResFileData*)mca.mDataAdj, "AAA");
                        for (u8 i = 0; i < 2; i++) {
                            CScnItemModel* am =
                                holder->animModelPtrs[i];
                            if (am == 0 || holder->unk_55C == 0)
                                continue;
                            holder->actParams[i].mSubIndex = i;
                            holder->actParams[i].setStateFlags();
                            holder->actParams[i].attachAnimObj(am, holder->unk_55C, actor->getWeaponMotionData());
                            startAnimSlot(&holder->actParams[i],
                                          (int)(u32)holder->actParam.getCurrentActionId(), 0, -1, 0);
                        }
                    }
                }
                if (actor->mDataIndex == 8) {
                    if ((u32)cf::CfGameManager::getStoryProgress() >= 0x167) {
                        actor->mModel->setNodeVisible("core", 0);
                    }
                }
                holder->timer = 0x96;
                holder->mModel->setTransparency(alpha);
                holder->mModel->setFixedLight(3, 0);
                state21 = 1;
                StartFadeOut();
            } else if (holder->mModel != 0 && ready == 0) {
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
    int outType;
    CPartyMemBudget budget;
    char buf1[0x20];
    char buf2[0x20];
    char buf3[0x20];
    u8* itemAnimData;
    if (holder->mModel != 0) return;

    cf::CtrlObjectParamWork::getSlots();
    u8 charId = (u8)getPartyPcId((u8)equipSlot);
    if (charId == 0) return;

    CModelDispCharRecord* rec = (CModelDispCharRecord*)cf::CtrlObjectParamWork::getCharEntry(charId);
    weaponId = rec->weaponId;
    holder->equipPtrs[1] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->equipSlot1Id, 1, 0);
    holder->equipPtrs[2] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->equipSlot2Id, 2, 0);
    holder->equipPtrs[3] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->equipSlot3Id, 3, 0);
    holder->equipPtrs[4] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->equipSlot4Id, 4, 0);
    holder->equipPtrs[5] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->equipSlot5Id, 5, 0);

    u32 v6 = cf::CfBdat::getResByIndex(weaponId & 0xFFFF);
    holder->equipPtrs[6] = v6;
    s32 allLoaded = 1;
    // Slots 6 to 8 are the animation files. Characters 4, 12 and 13 have an own one for the weapon group 0x2B.
    if (fileSlots[6].data == 0) {
        if (fileSlots[6].handle == 0) {
            u32 ex = (v6 >> 20) & 0x7F;
            if ((charId == 4 || (u16)(charId + 0x10000 - 0xC) <= 1) && ex == 0x2B) {
                sprintf(buf1, "/chr/jp/pc/mp%02d%02d%02d.mca", charId, ex, 0xa);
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
    if (fileSlots[7].data == 0) {
        if (fileSlots[7].handle == 0) {
            u32 ex2 = (holder->equipPtrs[6] >> 20) & 0x7F;
            if ((charId == 4 || (u16)(charId + 0x10000 - 0xC) <= 1) && ex2 == 0x2B) {
                sprintf(buf2, "/chr/jp/pc/mp%02d%02d%02d.mca", charId, ex2, 0x14);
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
    if (fileSlots[8].data == 0) {
        if (fileSlots[8].handle == 0) {
            char* name = BdatTouchStringCell("ITM_wpnlist", "resource", rec->weaponId);
            sprintf(buf3, "/chr/jp/wp/mw%s.mca", name + 2);
            if (strlen(buf3) >= 0x15) {
                if (buf3[0xE] != '9') buf3[0xE] = '1';
                buf3[0xF] = '0';
                buf3[0x10] = '1';
            }
            u32 ex3 = (holder->equipPtrs[6] >> 20) & 0x7F;
            if ((charId == 4 || (u16)(charId + 0x10000 - 0xC) <= 1) && ex3 == 0x2B) {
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
        if (fs->data != 0) continue;
        allLoaded = 0;
        if (cf::CfRes::isGridLoadIdle() == 0) continue;
        if (charId > 8) {
            if (fs->handle != 0) continue;
            int size = CDeviceFile::getFileSize(buf.mString, 1);
            mtl::ALLOC_HANDLE alloc = budget.pickHandle(size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, buf.mString, this, 0, 0);
            fs->handle = fh;
            CDeviceFile::setHandleTailAlloc(fh);
        } else {
            fs->flag = 1;
            fs->data = static_cast<u8*>(cf::CfRes::tryResolveToken(holder->equipPtrs[i], &outType));
            if (outType == -1) {
                cf::CfGameManager::requestCharResources(charId, 0);
            }
        }
    }

    if (LoadModelArc(charId) == 0) allLoaded = 0;
    if (allLoaded == 0) return;

    holder->mModel = mScene->loadModel(reinterpret_cast<nw4r::g3d::ResFileData*>(fileSlots[0].data), -1, 1);
    holder->mModel->setEyeState(0);
    holder->mModel->setLeafFlag4000(1);
    holder->mModel->setDynamicsRestart(1);
    if (holder->mModel == 0) return;
    holder->mModel->attachModel(reinterpret_cast<nw4r::g3d::ResFileData*>(fileSlots[1].data));
    holder->mModel->attachModel(reinterpret_cast<nw4r::g3d::ResFileData*>(fileSlots[2].data));
    holder->mModel->attachModel(reinterpret_cast<nw4r::g3d::ResFileData*>(fileSlots[3].data));
    holder->mModel->attachModel(reinterpret_cast<nw4r::g3d::ResFileData*>(fileSlots[4].data));

    // Where the weapon sits: 2 off hand, 3 and 8 both hands, all others main hand.
    nw4r::g3d::ResFileData* f5 = reinterpret_cast<nw4r::g3d::ResFileData*>(fileSlots[5].data);
    u8 wtype = (u8)BdatGetU8ByTableKey("ITM_wpnlist", "def_mount", rec->weaponId);
    if (wtype == 8) {
        holder->animModelPtrs[0] = mScene->loadModel(f5);
        holder->animModelPtrs[1] = mScene->loadModel(f5);
    } else {
        wtype = (u8)BdatGetU8ByTableKey("ITM_wpnlist", "bat_mount", rec->weaponId);
        if (wtype == 3) {
            holder->animModelPtrs[0] = mScene->loadModel(f5);
            holder->animModelPtrs[1] = mScene->loadModel(f5);
        } else if (wtype == 2) {
            holder->animModelPtrs[0] = mScene->loadModel(f5);
        } else {
            holder->animModelPtrs[1] = mScene->loadModel(f5);
        }
    }

    // Name the anim models and attach them to the display model.
    if (holder->animModelPtrs[0] != 0) {
        u8 sub = (u8)bdatBitFromCol(rec->weaponId, "def_mount", 0);
        if (sub != 0) {
            holder->mModel->linkToNamedNode(
                holder->animModelPtrs[0],
                getWeaponMountName(sub), 0);
        }
    }
    if (holder->animModelPtrs[1] != 0) {
        u8 sub = (u8)bdatBitFromCol(rec->weaponId, "def_mount", 1);
        if (sub != 0) {
            holder->mModel->linkToNamedNode(
                holder->animModelPtrs[1],
                getWeaponMountName(sub), 0);
        }
    }

    u8* stateData = fileSlots[6].data;
    u8* mcaData = fileSlots[7].data;
    holder->mMcaAnim = initMcaFile(mScene, mcaData, "BBB");
    holder->mStateAnim = initMcaFile(mScene, stateData, "FFF");
    holder->actParam.initAnimState();
    holder->actParam.attachAnimObj(holder->mModel, holder->mStateAnim, stateData);
    holder->actParam.pushAnimNode(holder->mMcaAnim, mcaData);
    holder->actParam.mFlags.reset(0x100);
    holder->actParam.setAnimSubPos(ml::CVec3(0.2f, 0.0f, 0.0f));
    holder->actParam.mFlags.set(0x160);
    setActParamParent(&holder->actParam, this);
    color = ml::CVec3(0.2f, 0.0f, 0.0f);
    colorA = 0.0f;

    itemAnimData = fileSlots[8].data;
    CMcaFile mca(itemAnimData);
    holder->unk_55C = mScene->createItemAnim((nw4r::g3d::ResFileData*)mca.mDataAdj, "AAA");

    // Start the weapon animations.
    for (u8 i = 0; i < 2; i++) {
        CScnItemModel* am = holder->animModelPtrs[i];
        if (am != 0 && holder->unk_55C != 0) {
            holder->actParams[i].mSubIndex = i;
            holder->actParams[i].setStateFlags();
            holder->actParams[i].attachAnimObj(am, holder->unk_55C, itemAnimData);
            startAnimSlot(&holder->actParams[i], (int)(u32)holder->actParam.getCurrentActionId(), 0, -1, 0);
        }
    }

    // Character 8 gets a special greeting at high progress.
    if (charId == 8) {
        if ((u32)cf::CfGameManager::getStoryProgress() >= 0x167) {
            holder->mModel->setNodeVisible("core", 0);
        }
    }

    holder->timer = 0x96;
    holder->mModel->setTransparency(alpha);
    holder->mModel->setFixedLight(3, 0);
    state21 = 1;
    StartFadeOut();
}

// Loads the effect archive of a weapon.
int CModelDispEquip::LoadModelArc(u32 param) {
    CPartyMemBudget budget;
    if (modelData != 0)
        return 1;
    if (modelFileHandle == 0) {
        u32 h = cf::CfGameManager::getCharSlotRes(param, 5);
        // As above, constructed as unused and set to empty by hand.
        ml::FixStr<64> buf(false);
        buf.mString[0] = '\0';
        buf.mLength = 0;
        // Token 15: param1 = param, param2 = the column's 7-bit field at 20..26.
        formatToken(buf, ((u32)param << 20) | 0x78000000 | (((h >> 20) & 0x7F) << 10), 1, 1);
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
    int i;
    CActParamHolder* holder = &actParamHolder;
    if (actParamHolder.mModel == 0)
        return;
    if (holder->timer <= 0) {
        u32 r = ml::MTRand::getInstance()->rand31();
        s32 sign = (s32)(((r & 1) ^ (r >> 31)) - (r >> 31));
        s32 anim = equipSignAnimTable[sign];
        if ((anim == 0x12 && holder->actParam.mMoveState == 0) ||
            (anim == 0x7 && holder->actParam.mMoveState == 0xb)) {
            startAnimSlot(&holder->actParam, (int)anim, 0, -1, 0);
        }
        holder->timer = 0x96;
    }
    holder->timer--;
    holder->actParam.tickAnimFrame();
    for (i = 0; i < 2; i++) {
        if (holder->animModelPtrs[i] != 0)
            holder->actParams[i].tickAnimFrame();
    }
}

// Takes the data of the files asked for: nine model and animation files and the effect archive.
bool CModelDispEquip::OnFileEvent(CEventFile* event) {
    CFileHandle* h;
    u8* d;
    for (u8 i = 0; i < 9; i++) {
        FileSlot* slot = &fileSlots[i];
        if (slot->handle != event->mFileHandle)
            continue;
        d = slot->handle->mData;
        slot->handle->mData = 0;
        slot->data = d;
        slot->handle = 0;
        return 1;
    }
    h = modelFileHandle;
    if (h == event->mFileHandle) {
        if (event->mResult == CBM_DONE) {
            d = h->mData;
            h->mData = 0;
            modelData = d;
            gEffectSystem.EffSched_LoadRes(d);
        }
        modelFileHandle = 0;
    }
    return 0;
}

// Hangs a weapon model on another node of the body.
void CModelDispEquip::RearmAnimSlot(const char* name, int index) {
    CActParamHolder* holder = &actParamHolder;
    if (holder->animModelPtrs[index] != 0) {
        holder->mModel->unlinkFromNode(
            holder->animModelPtrs[index]);
        holder->mModel->linkToNamedNode(
            holder->animModelPtrs[index],
            name, 0);
    }
}

void CModelDispEquip::RearmAnimSlotChecked(cf::CfObjectPc* actor, const char* name, int index) {
    if (actor == 0) return;
    if (findWeaponMount(name) <= 0) return;
    CActParamHolder* holder = &actParamHolder;
    if (holder->animModelPtrs[index] == 0) return;
    holder->mModel->unlinkFromNode(
        holder->animModelPtrs[index]);
    holder->mModel->linkToNamedNode(
        holder->animModelPtrs[index],
        name, 0);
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
        if (cfMove != 0) {
            cf::CfObjectPc* actor = getCfObjectPc(cfMove);
            const char* res = 0;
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
                if (res != 0) RearmAnimSlotChecked(actor, res, idx);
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
                if (res != 0) RearmAnimSlotChecked(actor, res, idx);
                break;
            }
        }
    }
}

// Hangs a weapon on the node of the item table: `kind` 0 "bat_mount", 1 "def_mount"; `subKind` is the hand.
void CModelDispEquip::SwapWeaponEquip(CActParamAnim* unused,
                              int kind, int subKind) {
    cf::CfGameManager::getPlayer(0);
    const char* arg = 0;
    int index = 0;
    switch (kind) {
    case 0:
        switch (subKind) {
        case 0:
            index = 0;
            arg = getWeaponMountName((u8)bdatBitFromCol(weaponId, "bat_mount", 0));
            break;
        case 1:
            index = 1;
            arg = getWeaponMountName((u8)bdatBitFromCol(weaponId, "bat_mount", 1));
            break;
        }
        if (arg != 0)
            RearmAnimSlot(arg, index);
        break;
    case 1:
        switch (subKind) {
        case 0:
            index = 0;
            arg = getWeaponMountName((u8)bdatBitFromCol(weaponId, "def_mount", 0));
            break;
        case 1:
            index = 1;
            arg = getWeaponMountName((u8)bdatBitFromCol(weaponId, "def_mount", 1));
            break;
        }
        if (arg != 0)
            RearmAnimSlot(arg, index);
        break;
    }
}

// The weapons follow the animation of the body.
void CModelDispEquip::driveTransition(CActParamAnim* src, u32 kind, const CActParamRec*, u32, u32) {
    CActParamHolder* holder = &actParamHolder;
    for (u8 i = 0; i < 2; i++) {
        if (holder->animModelPtrs[i] != 0) {
            u32 p = holder->actParam.getActionNo();
            holder->actParams[i].mActionNo = p;
            startAnimSlot(&holder->actParams[i], kind, 0, -1, 0);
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
            if (holder->animModelPtrs[i] != 0 &&
                holder->animPtrs[i] == 0) {
                CSchedule* effect =
                    gEffectSystem.EffRoot_AddSchedReq(modelData, mScene, val - 1, 1, 0);
                holder->animPtrs[i] = effect;
                if (effect != 0) {
                    effect->AttachChild(this);
                    holder->animPtrs[i]->mAct =
                        holder->animModelPtrs[i]->getEffectAct();
                }
            }
        }
    } else if (cmd->mMode == CfMoveReqParam::CF_MOVE_REQUEST_MODE_TRANSFER_SLOTS_A) {
        for (u8 i = 0; i < 2; i++) {
            CSchedule* effect = (CSchedule*)holder->animPtrs[i];
            if (effect != 0)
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
            holder->animPtrs[i] = 0;
        }
    }
}

void CModelDispEquip::SetEquipSlot(s32 val) {
    ResetDisplay();
    if (val >= 0)
        equipSlot = val;
    state21 = 0;
}

void CModelDispEquip::NextEquipSlot() {
    ResetDisplay();
    equipSlot += 1;
    if (equipSlot >= getPartyCount())
        equipSlot = 0;
    state21 = 0;
}

void CModelDispEquip::PrevEquipSlot() {
    ResetDisplay();
    if (--equipSlot < 0)
        equipSlot = getPartyCount() - 1;
    state21 = 0;
}

// Turns the model to one side.
void CModelDispEquip::FadeAlphaUp() {
    if (actParamHolder.mModel != 0) {
        colorA += 0.1f;
        actParamHolder.actParam.mFlags.reset(0x20);
        setTurnScale(&actParamHolder.actParam, colorA);
        actParamHolder.actParam.mFlags.set(0x20);
    }
}

// Turns the model to the other side.
void CModelDispEquip::FadeAlphaDown() {
    if (actParamHolder.mModel != 0) {
        colorA -= 0.1f;
        actParamHolder.actParam.mFlags.reset(0x20);
        setTurnScale(&actParamHolder.actParam, colorA);
        actParamHolder.actParam.mFlags.set(0x20);
    }
}

// Moves the camera up, to its limit.
void CModelDispEquip::ScaleHeightUp() {
    scale1.y += 0.1f;
    if (scale1.y > 4.0f)
        scale1.y = 4.0f;
    scale2.y += 0.1f;
    if (scale2.y > 3.5f)
        scale2.y = 3.5f;
    ScnCamPointAt(mScene->findCamera(-1), scale1, scale2, 0.0f);
}

// Moves the camera down, to its limit.
void CModelDispEquip::ScaleHeightDown() {
    scale1.y -= 0.1f;
    if (scale1.y < -1.0f)
        scale1.y = -1.0f;
    scale2.y -= 0.1f;
    if (scale2.y < -1.5f)
        scale2.y = -1.5f;
    ScnCamPointAt(mScene->findCamera(-1), scale1, scale2, 0.0f);
}

// Moves the camera nearer, to its limit.
void CModelDispEquip::ScaleDepthDown() {
    scale1.z -= 0.1f;
    if (scale1.z < 2.0f)
        scale1.z = 2.0f;
    ScnCamPointAt(mScene->findCamera(-1), scale1, scale2, 0.0f);
}

// Moves the camera away, to its limit.
void CModelDispEquip::ScaleDepthUp() {
    scale1.z += 0.1f;
    if (scale1.z > 8.0f)
        scale1.z = 8.0f;
    ScnCamPointAt(mScene->findCamera(-1), scale1, scale2, 0.0f);
}

// Puts the model and the camera back; the model stands at x 0.2.
void CModelDispEquip::ResetColorStep() {
    if (actParamHolder.mModel != 0) {
        color = ml::CVec3(0.2f, 0.0f, 0.0f);
        colorA = 0.0f;
        actParamHolder.actParam.mFlags.reset(0x20);
        setTurnScale(&actParamHolder.actParam, colorA);
        actParamHolder.actParam.mFlags.set(0x20);
        actParamHolder.actParam.mFlags.reset(0x100);
        actParamHolder.actParam.setAnimSubPos(color);
        actParamHolder.actParam.mFlags.set(0x100);
    }
    scale1 = equipScaleBaseA;
    scale2 = equipScaleBaseB;
    ScnCamPointAt(mScene->findCamera(-1), scale1, scale2, 0.0f);
}

// Puts the model and the camera back; the model stands at x 0.
void CModelDispEquip::ResetColorWhite() {
    if (actParamHolder.mModel != 0) {
        color = ml::CVec3(0.0f, 0.0f, 0.0f);
        colorA = 0.0f;
        actParamHolder.actParam.mFlags.reset(0x20);
        setTurnScale(&actParamHolder.actParam, colorA);
        actParamHolder.actParam.mFlags.set(0x20);
        actParamHolder.actParam.mFlags.reset(0x100);
        actParamHolder.actParam.setAnimSubPos(color);
        actParamHolder.actParam.mFlags.set(0x100);
    }
    scale1 = equipScaleBaseA;
    scale2 = equipScaleBaseB;
    ScnCamPointAt(mScene->findCamera(-1), scale1, scale2, 0.0f);
}
