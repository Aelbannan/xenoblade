// The character model of the equipment screens.

#include "kyoshin/ResToken.hpp"
#include "libs/monolib/src/scn/CMdlAnmEye.hpp"
#include <stdio.h>
#include "kyoshin/CPartyMemBudget.hpp"
#include "monolib/core/CSchedule.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/menu/parts/CModelDispEquip.hpp"
#include <cstdlib>
#include "kyoshin/cf/CMcaFile.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "monolib/work/CEventFile.hpp"

#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
// Default camera eye and target of the display.
static ml::CVec3 equipCameraPos(0.0f, 1.5f, 5.0f);
static ml::CVec3 equipCameraTarget(0.0f, 1.0f, 0.0f);

// The two idle actions picked at random by TickAnim.
static u32 equipIdleActions[2] = {cf::ACTION_BATTLE_END, cf::ACTION_BATTLE_START};

CModelDispEquip::CModelDispEquip(CScn* scene, s32 memberIndex)
    : mScene(scene),
      mWeaponId(0),
      mMemberIndex(memberIndex),
      mState(MODEL_DISP_EQUIP_STATE_HIDDEN),
      mTransparency(1.0f),
      mFadeInDelay(0.0f),
      mFadeDone(true),
      mBuilt(true),
      mEffectFileHandle(nullptr),
      mEffectData(nullptr) {
    CActParamHolder* holder = &mHolder;
    holder->mModel = nullptr;
    holder->mMotion = nullptr;
    holder->mBattleMotion = nullptr;
    holder->mWeaponMotion = nullptr;
    holder->mIdleTimer = 0;
    holder->mActor = nullptr;
    for (u8 i = 0; i < 2; i++) {
        holder->mWeaponModels[i] = nullptr;
        holder->mWeaponEffects[i] = nullptr;
    }
    for (u8 i = 0; i < 8; i++) {
        holder->mResIds[i] = 0;
    }
    for (u8 i = 0; i < 9; i++) {
        FileSlot empty;
        mFileSlots[i].handle = empty.handle;
        mFileSlots[i].data = empty.data;
        mFileSlots[i].isShared = empty.isShared;
    }
}

CModelDispEquip::~CModelDispEquip() {}

// Puts the camera at its default place.
void CModelDispEquip::InitCamera() {
    mCameraPos = equipCameraPos;
    mCameraTarget = equipCameraTarget;
    mScene->findCamera(-1)->pointAt(mCameraPos, mCameraTarget, 0.0f);
}

void CModelDispEquip::Update() {
    switch (mState) {
    case MODEL_DISP_EQUIP_STATE_HIDDEN:
        if (mBuilt)
            return;
        BuildModel();
        break;
    case MODEL_DISP_EQUIP_STATE_FADE_IN:
        StepFadeIn();
        break;
    case MODEL_DISP_EQUIP_STATE_SHOWN:
        StepShown();
        break;
    case MODEL_DISP_EQUIP_STATE_FADE_OUT:
        StepFadeOut();
        break;
    }
}

// Waits for the running loads and frees the models and files.
void CModelDispEquip::Teardown() {
    CDeviceVI::waitForDrawDone();
    for (u8 i = 0; i < 9; i++) {
        closeFileHandle(&mFileSlots[i].handle);
    }
    ReleaseHolder(&mHolder);
    for (u8 i = 0; i < 9; i++) {
        FileSlot* slot = &mFileSlots[i];
        if (slot->isShared != 0) {
            slot->data = nullptr;
            slot->isShared = 0;
        } else if (slot->data != nullptr) {
            mtl::MemManager::deallocate(slot->data);
            slot->data = nullptr;
        }
    }
    closeFileHandle(&mEffectFileHandle);
    if (mEffectData != nullptr) {
        gEffectSystem.releaseRes(mEffectData);
        if (mEffectData != nullptr) {
            mtl::MemManager::deallocate(mEffectData);
            mEffectData = nullptr;
        }
    }
    mBuilt = true;
}

bool CModelDispEquip::IsFadeDone() {
    return mFadeDone;
}

bool CModelDispEquip::IsBuilt() {
    return mBuilt;
}

void CModelDispEquip::StartFadeIn() {
    if (mState != MODEL_DISP_EQUIP_STATE_HIDDEN) return;
    mState = MODEL_DISP_EQUIP_STATE_FADE_IN;
    mFadeDone = false;
}

void CModelDispEquip::StartFadeOut() {
    mState = MODEL_DISP_EQUIP_STATE_FADE_OUT;
    mFadeDone = false;
}

u32 CModelDispEquip::GetMember() {
    return (u32)(u8)mMemberIndex;
}

// Fades the model in after five frames; a transparency of 0 shows it fully.
void CModelDispEquip::StepFadeIn() {
    mFadeInDelay += 1.0f;
    if (mFadeInDelay >= 5.0f) {
        mTransparency -= 0.2f;
        if (mTransparency < 0.0f) {
            mTransparency = 0.0f;
            mState = MODEL_DISP_EQUIP_STATE_SHOWN;
            mFadeDone = true;
        }
        CActParamHolder* holder = &mHolder;
        CScnItemModel* obj = holder->mModel;
        if (obj != nullptr) {
            obj->setTransparency(mTransparency);
        }
        ml::CCol4 color;
        color.set(1.0f, 1.0f, 1.0f, 1.0f - mTransparency);
        for (u8 i = 0; i < 2; i++) {
            if (holder->mWeaponEffects[i] != nullptr) holder->mWeaponEffects[i]->mColor = color;
        }
    }
}

void CModelDispEquip::StepShown() {
    if (!mBuilt)
        BuildModel();
    else
        TickAnim();
}

// Fades the model out.
void CModelDispEquip::StepFadeOut() {
    mTransparency += 0.2f;
    if (mTransparency > 1.0f) {
        mTransparency = 1.0f;
        mState = MODEL_DISP_EQUIP_STATE_HIDDEN;
        mFadeDone = true;
    }
    CActParamHolder* holder = &mHolder;
    CScnItemModel* obj = holder->mModel;
    if (obj != nullptr) {
        obj->setTransparency(mTransparency);
    }
    ml::CCol4 color;
    color.set(1.0f, 1.0f, 1.0f, 1.0f - mTransparency);
    for (u8 i = 0; i < 2; i++) {
        if (holder->mWeaponEffects[i] != nullptr) holder->mWeaponEffects[i]->mColor = color;
    }
}

// Detaches the effects and releases the models, their animations and files.
void CModelDispEquip::ReleaseHolder(CActParamHolder* holder) {
    CDeviceVI::waitForDrawDone();
    if (holder->mModel == nullptr)
        return;
    for (u8 i = 0; i < 2; i++) {
        CSchedule* effect = holder->mWeaponEffects[i];
        if (effect != nullptr) {
            effect->DetachChild(this);
            holder->mWeaponEffects[i]->Retire();
            holder->mWeaponEffects[i] = nullptr;
        }
        CScnItemModel* weapon = holder->mWeaponModels[i];
        if (weapon != nullptr) {
            if (mMemberIndex >= 3) {
                holder->mModel->unlinkFromNode(weapon);
                holder->mWeaponActParams[i].releaseAnimObj(holder->mWeaponMotion);
            }
            holder->mWeaponActParams[i].initAnimState();
        }
    }
    CScn::releaseItem(holder->mWeaponMotion);
    holder->mWeaponMotion = nullptr;
    for (u8 i = 0; i < 2; i++) {
        CScnItemModel* weapon = holder->mWeaponModels[i];
        if (weapon != nullptr) {
            CScn::releaseItem(weapon);
            holder->mWeaponModels[i] = nullptr;
        }
    }
    holder->mActParam.releaseAnimObj(holder->mMotion);
    holder->mActParam.releaseAnimObj(holder->mBattleMotion);
    holder->mActParam.initAnimState();
    CScn::releaseItem(holder->mMotion);
    CScn::releaseItem(holder->mBattleMotion);
    CScn::releaseItem(holder->mModel);
    holder->mModel = nullptr;
    for (u8 i = 0; i < 9; i++) {
        if (mFileSlots[i].isShared != 0) {
            mFileSlots[i].data = nullptr;
            mFileSlots[i].isShared = 0;
        } else if (mFileSlots[i].data != nullptr) {
            mtl::MemManager::deallocate(mFileSlots[i].data);
            mFileSlots[i].data = nullptr;
        }
    }
    closeFileHandle(&mEffectFileHandle);
    if (mEffectData != nullptr) {
        gEffectSystem.releaseRes(mEffectData);
        if (mEffectData != nullptr) {
            mtl::MemManager::deallocate(mEffectData);
            mEffectData = nullptr;
        }
    }
}

void CModelDispEquip::BuildModel() {
    if (mMemberIndex < 3)
        BuildFieldModel();
    else
        BuildReserveModel();
}

// Shows one of the first three party members with a copy of its models in the field.
void CModelDispEquip::BuildFieldModel() {
    u32 filters[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2, cf::CfObjEnumList::ENUM_MEMBER_3};
    CActParamHolder* holder = &mHolder;
    CfEnumListHolder enumHolder;
    enumHolder.get()->startEnumObjects(filters[mMemberIndex], 0);
    if (enumHolder.get()->mObjList.mCount >= 1) {
        cf::CfObjEnumList::sObjInfo* slot = enumHolder.get()->getEntryAt(0);
        cf::CfObjectMove* cfMove = static_cast<cf::CfObjectMove*>(slot->object);
        if (cfMove != nullptr) {
            cf::CfObjectPc* actor = getCfObjectPc(cfMove);
            int ready = actor != nullptr;
            nw4r::g3d::ResFileData* modelData = nullptr;
            if (actor != nullptr) {
                modelData = actor->mModelData;
                if (modelData == nullptr) ready = 0;
                if (!actor->isReady()) ready = 0;
                if (LoadEffectFile(actor->mDataIndex) == 0) ready = 0;
            }
            if (holder->mModel == nullptr && ready != 0) {
                holder->mActor = actor;
                holder->mModel = mScene->loadModel(modelData, -1, 1);
                holder->mModel->setEyeState(CMdlAnmEye::EYE_BLINK);
                holder->mResIds[1] =
                    ((u32)actor->getResId(1) >> 10) & 0x3FF;
                s16 pcIndex = actor->getResEntryIndex();
                ResInfoEntry* entries = cf::CfRes::tryGetPcEntry(pcIndex, 0);
                for (u8 part = 2; part <= 5; part++) {
                    if (actor->getResId(part) != 0) {
                        cf::IResInfo* resInfo = entries[part].mInfo;
                        holder->mModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(resInfo->getResourceBase(&entries[part], actor->mDataIndex)));
                        holder->mResIds[part] =
                            ((u32)actor->getResId(part) >> 10) & 0x3FF;
                    }
                }
                holder->mMotion = initMcaFile(mScene, actor->mMotionData, "BBB");
                holder->mBattleMotion = initMcaFile(mScene,
                    actor->getBattleMotionData(), "FFF");
                holder->mActParam.initAnimState();
                holder->mActParam.attachAnimObj(holder->mModel, holder->mBattleMotion, actor->getBattleMotionData());
                holder->mActParam.pushAnimNode(holder->mMotion, actor->mMotionData);
                holder->mActParam.mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
                holder->mActParam.setModelPos(ml::CVec3(0.2f, 0.0f, 0.0f));
                holder->mActParam.mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER | CActParamAnim::ANIM_NO_GRAVITY | CActParamAnim::ANIM_NO_TURN);
                setActParamParent(&holder->mActParam, this);
                mModelPos = ml::CVec3(0.2f, 0.0f, 0.0f);
                mModelRotY = 0.0f;
                ResInfoEntry* weaponEntry = cf::CfRes::tryGetPcWeaponEntry(pcIndex);
                if ((actor->mLoadFlags & cf::CfObject::LOAD_WEAPON0) != 0) {
                    holder->mWeaponModels[0] = mScene->loadModel((nw4r::g3d::ResFileData*)weaponEntry->mInfo->getResourceBase(weaponEntry, 0));
                    if (holder->mWeaponModels[0] != nullptr) {
                        holder->mModel->linkToNamedNode(
                            holder->mWeaponModels[0],
                            actor->getDefMountName(0), nullptr);
                    }
                }
                if ((actor->mLoadFlags & cf::CfObject::LOAD_WEAPON1) != 0) {
                    holder->mWeaponModels[1] = mScene->loadModel((nw4r::g3d::ResFileData*)weaponEntry->mInfo->getResourceBase(weaponEntry, 0));
                    if (holder->mWeaponModels[1] != nullptr) {
                        holder->mModel->linkToNamedNode(
                            holder->mWeaponModels[1],
                            actor->getDefMountName(1), nullptr);
                    }
                }
                if ((actor->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION) != 0) {
                    if (actor->getWeaponMotionData() != nullptr) {
                        CMcaFile mca(actor->getWeaponMotionData());
                        holder->mWeaponMotion = mScene->createItemAnim(mca.mResFile, "AAA");
                        for (u8 i = 0; i < 2; i++) {
                            CScnItemModel* weapon =
                                holder->mWeaponModels[i];
                            if (weapon == nullptr || holder->mWeaponMotion == nullptr)
                                continue;
                            holder->mWeaponActParams[i].mSubIndex = i;
                            holder->mWeaponActParams[i].setStateFlags();
                            holder->mWeaponActParams[i].attachAnimObj(weapon, holder->mWeaponMotion, actor->getWeaponMotionData());
                            holder->mWeaponActParams[i].startAnimSlot((int)(u32)holder->mActParam.getCurrentActionId(), 0, -1, 0);
                        }
                    }
                }
                if (actor->mDataIndex == cf::CHARA_FIORA_MECHON) {
                    if ((u32)cf::CfGameManager::getStoryProgress() >= 0x167) {
                        actor->mModel->setNodeVisible("core", 0);
                    }
                }
                holder->mIdleTimer = 0x96;
                holder->mModel->setTransparency(mTransparency);
                holder->mModel->setFixedLight(3, 0);
                mBuilt = true;
                StartFadeIn();
            } else if (holder->mModel != nullptr && ready == 0) {
                ReleaseHolder(holder);
            }
        }
    } else {
        ReleaseHolder(holder);
    }
}

void setActParamParent(CActParamAnim* anim, IActParamEvent* listener) {
    anim->mEventReceiver = reinterpret_cast<u32>(listener);
    anim->mData.mEvent = listener;
}

// Shows a party member that is not in the field: loads three animation files and the five models of its equipment and
// its weapon.
void CModelDispEquip::BuildReserveModel() {
    CActParamHolder* holder = &mHolder;
    CPartyMemBudget budget;
    ActParamStream* weaponMotionData;
    if (holder->mModel != nullptr) return;

    cf::CtrlObjectParamWork::getSlots();
    u8 charId = (u8)getPartyPcId((u8)mMemberIndex);
    if (charId == 0) return;

    cf::CtrlObjectParamEntry* rec = cf::CtrlObjectParamWork::getCharEntry(charId);
    mWeaponId = rec->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_WEAPON];
    holder->mResIds[1] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_HEAD], 1, 0);
    holder->mResIds[2] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_BODY], 2, 0);
    holder->mResIds[3] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_ARM], 3, 0);
    holder->mResIds[4] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_WAIST], 4, 0);
    holder->mResIds[5] = cf::CfBdat::getPcPartsRes(charId, (s16)(u16)rec->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_LEGG], 5, 0);

    u32 weaponRes = cf::CfBdat::getWeaponRes(mWeaponId & 0xFFFF);
    holder->mResIds[6] = weaponRes;
    s32 allLoaded = 1;
    // Slots 6 to 8 are the animation files. Characters 4, 12 and 13 have an own one for the weapon group 0x2B.
    if (mFileSlots[6].data == nullptr) {
        if (mFileSlots[6].handle == nullptr) {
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
            mFileSlots[6].handle = fh;
            CDeviceFile::setHandleTailAlloc(fh);
        }
        allLoaded = 0;
    }
    if (mFileSlots[7].data == nullptr) {
        if (mFileSlots[7].handle == nullptr) {
            u32 weaponGroup = (holder->mResIds[6] >> 20) & 0x7F;
            char buf2[0x20];
            if ((charId == cf::CHARA_DUNBAN || (u16)(charId + 0x10000 - 0xC) <= 1) && weaponGroup == 0x2B) {
                sprintf(buf2, "/chr/jp/pc/mp%02d%02d%02d.mca", charId, weaponGroup, 0x14);
            } else {
                sprintf(buf2, "/chr/jp/pc/mp%02d%02d%02d.mca", charId, 0, 0x14);
            }
            int size = CDeviceFile::getFileSize(buf2, 1);
            mtl::ALLOC_HANDLE alloc = budget.pickHandle(size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, buf2, this, 0, 0);
            mFileSlots[7].handle = fh;
            CDeviceFile::setHandleTailAlloc(fh);
        }
        allLoaded = 0;
    }
    if (mFileSlots[8].data == nullptr) {
        if (mFileSlots[8].handle == nullptr) {
            char* name = BdatGetStrByTableKey("ITM_wpnlist", "resource", rec->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_WEAPON]);
            char buf3[0x20];
            sprintf(buf3, "/chr/jp/wp/mw%s.mca", name + 2);
            if (strlen(buf3) >= 0x15) {
                if (buf3[0xE] != '9') buf3[0xE] = '1';
                buf3[0xF] = '0';
                buf3[0x10] = '1';
            }
            u32 weaponGroup = (holder->mResIds[6] >> 20) & 0x7F;
            if ((charId == cf::CHARA_DUNBAN || (u16)(charId + 0x10000 - 0xC) <= 1) && weaponGroup == 0x2B) {
                buf3[0xE] = '3';
            }
            int size = CDeviceFile::getFileSize(buf3, 1);
            if (size >= 0) {
                mtl::ALLOC_HANDLE alloc = budget.pickHandle(size);
                CFileHandle* fh = CDeviceFile::readFile(alloc, buf3, this, 0, 0);
                mFileSlots[8].handle = fh;
                CDeviceFile::setHandleTailAlloc(fh);
            }
        }
        allLoaded = 0;
    }

    // Slots 0 to 4 are the equipment, slot 5 is the weapon. Models that the field already holds are shared.
    ml::FixStr<64> path(false);
    for (u32 i = 1, slot = 0; i <= 6; i++, slot++) {
        u32 modelId = holder->mResIds[i];
        if (modelId == 0) continue;
        path.mString[0] = '\0';
        path.mLength = 0;
        if (formatToken(path, modelId, 1, 1) == 0) continue;
        FileSlot* fs = &mFileSlots[slot];
        if (fs->data != nullptr) continue;
        allLoaded = 0;
        if (!cf::CfRes::arePcFilesRead()) continue;
        if (charId > 8) {
            if (fs->handle != nullptr) continue;
            int size = CDeviceFile::getFileSize(path.mString, 1);
            mtl::ALLOC_HANDLE alloc = budget.pickHandle(size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, path.mString, this, 0, 0);
            fs->handle = fh;
            CDeviceFile::setHandleTailAlloc(fh);
        } else {
            fs->isShared = 1;
            int outType;
            fs->data = cf::CfRes::tryGetResData(holder->mResIds[i], &outType);
            if (outType == -1) {
                cf::CfGameManager::requestCharResources(charId, 0);
            }
        }
    }

    if (LoadEffectFile(charId) == 0) allLoaded = 0;
    if (allLoaded == 0) return;

    holder->mModel = mScene->loadModel(static_cast<nw4r::g3d::ResFileData*>(mFileSlots[0].data), -1, 1);
    holder->mModel->setEyeState(CMdlAnmEye::EYE_BLINK);
    holder->mModel->setLeafFlag4000(1);
    holder->mModel->setDynamicsRestart(1);
    if (holder->mModel == nullptr) return;
    holder->mModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(mFileSlots[1].data));
    holder->mModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(mFileSlots[2].data));
    holder->mModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(mFileSlots[3].data));
    holder->mModel->attachModel(static_cast<nw4r::g3d::ResFileData*>(mFileSlots[4].data));

    // Where the weapon sits: 2 off hand, 3 and 8 both hands, all others main hand.
    nw4r::g3d::ResFileData* weaponFile = static_cast<nw4r::g3d::ResFileData*>(mFileSlots[5].data);
    u8 mount = (u8)BdatGetU8ByTableKey("ITM_wpnlist", "def_mount", rec->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_WEAPON]);
    if (mount == 8) {
        holder->mWeaponModels[0] = mScene->loadModel(weaponFile);
        holder->mWeaponModels[1] = mScene->loadModel(weaponFile);
    } else {
        mount = (u8)BdatGetU8ByTableKey("ITM_wpnlist", "bat_mount", rec->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_WEAPON]);
        if (mount == 3) {
            holder->mWeaponModels[0] = mScene->loadModel(weaponFile);
            holder->mWeaponModels[1] = mScene->loadModel(weaponFile);
        } else if (mount == 2) {
            holder->mWeaponModels[0] = mScene->loadModel(weaponFile);
        } else {
            holder->mWeaponModels[1] = mScene->loadModel(weaponFile);
        }
    }

    // Hang the weapons on the body.
    if (holder->mWeaponModels[0] != nullptr) {
        u8 sub = (u8)getWeaponMount(rec->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_WEAPON], "def_mount", 0);
        if (sub != 0) {
            holder->mModel->linkToNamedNode(
                holder->mWeaponModels[0],
                getWeaponMountName(sub), nullptr);
        }
    }
    if (holder->mWeaponModels[1] != nullptr) {
        u8 sub = (u8)getWeaponMount(rec->mItemRows[cf::CtrlObjectParamEquipStats::SLOT_WEAPON], "def_mount", 1);
        if (sub != 0) {
            holder->mModel->linkToNamedNode(
                holder->mWeaponModels[1],
                getWeaponMountName(sub), nullptr);
        }
    }

    ActParamStream* battleMotionData = static_cast<ActParamStream*>(mFileSlots[6].data);
    ActParamStream* motionData = static_cast<ActParamStream*>(mFileSlots[7].data);
    holder->mMotion = initMcaFile(mScene, motionData, "BBB");
    holder->mBattleMotion = initMcaFile(mScene, battleMotionData, "FFF");
    holder->mActParam.initAnimState();
    holder->mActParam.attachAnimObj(holder->mModel, holder->mBattleMotion, battleMotionData);
    holder->mActParam.pushAnimNode(holder->mMotion, motionData);
    holder->mActParam.mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
    holder->mActParam.setModelPos(ml::CVec3(0.2f, 0.0f, 0.0f));
    holder->mActParam.mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER | CActParamAnim::ANIM_NO_GRAVITY | CActParamAnim::ANIM_NO_TURN);
    setActParamParent(&holder->mActParam, this);
    mModelPos = ml::CVec3(0.2f, 0.0f, 0.0f);
    mModelRotY = 0.0f;

    weaponMotionData = static_cast<ActParamStream*>(mFileSlots[8].data);
    CMcaFile mca(weaponMotionData);
    holder->mWeaponMotion = mScene->createItemAnim(mca.mResFile, "AAA");

    // Start the weapon animations.
    for (u8 i = 0; i < 2; i++) {
        CScnItemModel* am = holder->mWeaponModels[i];
        if (am != nullptr && holder->mWeaponMotion != nullptr) {
            holder->mWeaponActParams[i].mSubIndex = i;
            holder->mWeaponActParams[i].setStateFlags();
            holder->mWeaponActParams[i].attachAnimObj(am, holder->mWeaponMotion, weaponMotionData);
            holder->mWeaponActParams[i].startAnimSlot((int)(u32)holder->mActParam.getCurrentActionId(), 0, -1, 0);
        }
    }

    if (charId == cf::CHARA_FIORA_MECHON) {
        if ((u32)cf::CfGameManager::getStoryProgress() >= 0x167) {
            holder->mModel->setNodeVisible("core", 0);
        }
    }

    holder->mIdleTimer = 0x96;
    holder->mModel->setTransparency(mTransparency);
    holder->mModel->setFixedLight(3, 0);
    mBuilt = true;
    StartFadeIn();
}

// Loads the effect file for the weapon of a character; 1 when it is there.
int CModelDispEquip::LoadEffectFile(u32 pcId) {
    CPartyMemBudget budget;
    if (mEffectData != nullptr)
        return 1;
    if (mEffectFileHandle == nullptr) {
        u32 weaponRes = cf::CfGameManager::getCharSlotRes(pcId, 5);
        ml::FixStr<64> path(false);
        path.mString[0] = '\0';
        path.mLength = 0;
        formatToken(path, ((u32)pcId << 20) | ((u32)RES_KIND_EFFECT_PC << 27) | (((weaponRes >> 20) & 0x7F) << 10), 1, 1);
        int size = CDeviceFile::getFileSize(path.mString, 1);
        if (size >= 0) {
            mtl::ALLOC_HANDLE alloc = budget.pickHandle(size);
            CFileHandle* fh = CDeviceFile::readFile(alloc, path.mString, this, 0, 0);
            mEffectFileHandle = fh;
            CDeviceFile::setHandleTailAlloc(fh);
        }
    }
    return 0;
}

// Plays one of the idle animations at random intervals and steps the models.
void CModelDispEquip::TickAnim() {
    CActParamHolder* holder = &mHolder;
    if (mHolder.mModel == nullptr)
        return;
    if (holder->mIdleTimer <= 0) {
        int r = ml::MTRand::getInstance()->rand31();
        s32 anim = equipIdleActions[r % 2];
        if ((anim == cf::ACTION_BATTLE_START && holder->mActParam.mMoveState == CActParamAnim::MOVE_STATE_NORMAL) ||
            (anim == cf::ACTION_BATTLE_END && holder->mActParam.mMoveState == CActParamAnim::MOVE_STATE_BATTLE)) {
            holder->mActParam.startAnimSlot((int)anim, 0, -1, 0);
        }
        holder->mIdleTimer = 0x96;
    }
    holder->mIdleTimer--;
    holder->mActParam.tickAnimFrame();
    for (int i = 0; i < 2; i++) {
        if (holder->mWeaponModels[i] != nullptr)
            holder->mWeaponActParams[i].tickAnimFrame();
    }
}

// Takes the data of the files asked for: nine model and animation files and the effect file.
bool CModelDispEquip::OnFileEvent(CEventFile* event) {
    u8* d;
    for (u8 i = 0; i < 9; i++) {
        FileSlot* slot = &mFileSlots[i];
        if (slot->handle != event->mFileHandle)
            continue;
        d = slot->handle->mData;
        slot->handle->mData = nullptr;
        slot->data = d;
        slot->handle = nullptr;
        return true;
    }
    if (mEffectFileHandle == event->mFileHandle) {
        if (event->mResult == CBM_DONE) {
            d = mEffectFileHandle->mData;
            mEffectFileHandle->mData = nullptr;
            mEffectData = reinterpret_cast<SchedResData*>(d);
            gEffectSystem.loadRes(mEffectData);
        }
        mEffectFileHandle = nullptr;
    }
    return false;
}

// Hangs a weapon on another node of the body.
void CModelDispEquip::MoveWeapon(const char* name, int index) {
    CActParamHolder* holder = &mHolder;
    if (holder->mWeaponModels[index] != nullptr) {
        holder->mModel->unlinkFromNode(
            holder->mWeaponModels[index]);
        holder->mModel->linkToNamedNode(
            holder->mWeaponModels[index],
            name, nullptr);
    }
}

void CModelDispEquip::MoveFieldWeapon(cf::CfObjectPc* actor, const char* name, int index) {
    if (actor == nullptr) return;
    if (findWeaponMount(name) <= 0) return;
    CActParamHolder* holder = &mHolder;
    if (holder->mWeaponModels[index] == nullptr) return;
    holder->mModel->unlinkFromNode(
        holder->mWeaponModels[index]);
    holder->mModel->linkToNamedNode(
        holder->mWeaponModels[index],
        name, nullptr);
}

// The first three members are in the field and know their nodes, the others look them up by weapon.
void CModelDispEquip::onItemMount(CActParamAnim* parent, int kind, int index) {
    if (mMemberIndex < 3)
        MountFieldWeapon(parent, kind, index);
    else
        MountReserveWeapon(parent, kind, index);
}

// Hangs a weapon on its node: `kind` 0 the one for battle, 1 the one at rest; `subKind` is the hand.
void CModelDispEquip::MountFieldWeapon(CActParamAnim* parent,
                              int kind, int subKind) {
    CActParamHolder* holder = &mHolder;
    if (holder->mModel != parent->mModel) return;
    u32 filters[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2, cf::CfObjEnumList::ENUM_MEMBER_3};
    CfEnumListHolder lh;
    lh.get()->startEnumObjects(filters[mMemberIndex], 0);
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
                if (res != nullptr) MoveFieldWeapon(actor, res, idx);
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
                if (res != nullptr) MoveFieldWeapon(actor, res, idx);
                break;
            }
        }
    }
}

// Hangs a weapon on the node of the item table: `kind` 0 "bat_mount", 1 "def_mount"; `subKind` is the hand.
void CModelDispEquip::MountReserveWeapon(CActParamAnim* unused,
                              int kind, int subKind) {
    cf::CfGameManager::getPlayer(0);
    const char* mountName = nullptr;
    int index = 0;
    switch (kind) {
    case 0:
        switch (subKind) {
        case 0:
            index = 0;
            mountName = getWeaponMountName((u8)getWeaponMount(mWeaponId, "bat_mount", 0));
            break;
        case 1:
            index = 1;
            mountName = getWeaponMountName((u8)getWeaponMount(mWeaponId, "bat_mount", 1));
            break;
        }
        if (mountName != nullptr)
            MoveWeapon(mountName, index);
        break;
    case 1:
        switch (subKind) {
        case 0:
            index = 0;
            mountName = getWeaponMountName((u8)getWeaponMount(mWeaponId, "def_mount", 0));
            break;
        case 1:
            index = 1;
            mountName = getWeaponMountName((u8)getWeaponMount(mWeaponId, "def_mount", 1));
            break;
        }
        if (mountName != nullptr)
            MoveWeapon(mountName, index);
        break;
    }
}

// The weapons follow the animation of the body.
void CModelDispEquip::onTransition(CActParamAnim* src, u32 kind, const CActParamRec*, u32, u32) {
    CActParamHolder* holder = &mHolder;
    for (u8 i = 0; i < 2; i++) {
        if (holder->mWeaponModels[i] != nullptr) {
            u32 p = holder->mActParam.getActionNo();
            holder->mWeaponActParams[i].mActionNo = p;
            holder->mWeaponActParams[i].startAnimSlot(kind, 0, -1, 0);
        }
    }
}

void CModelDispEquip::onEffect(CActParamAnim*, const ActParamEffectRec*) {}

// Starts the effect of the weapons, or puts the running ones on channel 1.
void CModelDispEquip::onRequest(CActParamAnim* src, const ActParamRequestRec* rec) {
    CActParamHolder* holder = &mHolder;
    if (rec->mMode == ActParamRequestRec::REQUEST_WEAPON_EFFECT_START) {
        int val = 0xb;
        u8 c = rec->mName[0];
        if ((u8)(c - '0') <= 9)
            val = atoi(rec->mName);
        for (u8 i = 0; i < 2; i++) {
            if (holder->mWeaponModels[i] != nullptr &&
                holder->mWeaponEffects[i] == nullptr) {
                CSchedule* effect =
                    gEffectSystem.addSchedReq(mEffectData, mScene, val - 1, 1, 0);
                holder->mWeaponEffects[i] = effect;
                if (effect != nullptr) {
                    effect->AttachChild(this);
                    holder->mWeaponEffects[i]->mAct =
                        holder->mWeaponModels[i]->getEffectAct();
                }
            }
        }
    } else if (rec->mMode == ActParamRequestRec::REQUEST_WEAPON_EFFECT_STOP) {
        for (u8 i = 0; i < 2; i++) {
            CSchedule* effect = holder->mWeaponEffects[i];
            if (effect != nullptr)
                effect->mChannel = 1;
        }
    }
}

void CModelDispEquip::onSound(CActParamAnim*, const ActParamSoundRec*) {}

// An effect has ended by itself: forget it.
void CModelDispEquip::OnScheduleDelete(CSchedule* pSchedule) {
    CActParamHolder* holder = &mHolder;
    for (u8 i = 0; i < 2; i++) {
        if (holder->mWeaponEffects[i] == pSchedule) {
            holder->mWeaponEffects[i] = nullptr;
        }
    }
}

void CModelDispEquip::SetMember(s32 val) {
    Teardown();
    if (val >= 0)
        mMemberIndex = val;
    mBuilt = false;
}

void CModelDispEquip::NextMember() {
    Teardown();
    mMemberIndex += 1;
    if (mMemberIndex >= getPartyCount())
        mMemberIndex = 0;
    mBuilt = false;
}

void CModelDispEquip::PrevMember() {
    Teardown();
    if (--mMemberIndex < 0)
        mMemberIndex = getPartyCount() - 1;
    mBuilt = false;
}

// Turns the model to one side.
void CModelDispEquip::TurnModelPlus() {
    if (mHolder.mModel != nullptr) {
        mModelRotY += 0.1f;
        mHolder.mActParam.mFlags.reset(CActParamAnim::ANIM_NO_TURN);
        mHolder.mActParam.snapRotY(mModelRotY);
        mHolder.mActParam.mFlags.set(CActParamAnim::ANIM_NO_TURN);
    }
}

// Turns the model to the other side.
void CModelDispEquip::TurnModelMinus() {
    if (mHolder.mModel != nullptr) {
        mModelRotY -= 0.1f;
        mHolder.mActParam.mFlags.reset(CActParamAnim::ANIM_NO_TURN);
        mHolder.mActParam.snapRotY(mModelRotY);
        mHolder.mActParam.mFlags.set(CActParamAnim::ANIM_NO_TURN);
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
    if (mHolder.mModel != nullptr) {
        mModelPos = ml::CVec3(0.2f, 0.0f, 0.0f);
        mModelRotY = 0.0f;
        mHolder.mActParam.mFlags.reset(CActParamAnim::ANIM_NO_TURN);
        mHolder.mActParam.snapRotY(mModelRotY);
        mHolder.mActParam.mFlags.set(CActParamAnim::ANIM_NO_TURN);
        mHolder.mActParam.mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
        mHolder.mActParam.setModelPos(mModelPos);
        mHolder.mActParam.mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER);
    }
    mCameraPos = equipCameraPos;
    mCameraTarget = equipCameraTarget;
    mScene->findCamera(-1)->pointAt(mCameraPos, mCameraTarget, 0.0f);
}

// Puts the model and the camera back; the model stands at x 0.
void CModelDispEquip::ResetView() {
    if (mHolder.mModel != nullptr) {
        mModelPos = ml::CVec3(0.0f, 0.0f, 0.0f);
        mModelRotY = 0.0f;
        mHolder.mActParam.mFlags.reset(CActParamAnim::ANIM_NO_TURN);
        mHolder.mActParam.snapRotY(mModelRotY);
        mHolder.mActParam.mFlags.set(CActParamAnim::ANIM_NO_TURN);
        mHolder.mActParam.mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
        mHolder.mActParam.setModelPos(mModelPos);
        mHolder.mActParam.mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER);
    }
    mCameraPos = equipCameraPos;
    mCameraTarget = equipCameraTarget;
    mScene->findCamera(-1)->pointAt(mCameraPos, mCameraTarget, 0.0f);
}
