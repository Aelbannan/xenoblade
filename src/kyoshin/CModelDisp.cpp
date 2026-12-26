#include "kyoshin/cf/CfGameManager.hpp"
#include "libs/monolib/src/scn/CMdlAnmEye.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/CModelDisp.hpp"
#include "kyoshin/ResToken.hpp"
#include <stdio.h>
#include "kyoshin/CPartyMemBudget.hpp"
#include "monolib/core/CSchedule.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include "monolib/scn/CScnItemCamera.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/menu/parts/CModelDispEquip.hpp"
#include <cstdlib>
#include "kyoshin/cf/CMcaFile.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId

CModelDisp::CModelDisp(CScn* scene) : mScene(scene) {

    mFadeState = FADE_STATE_HIDDEN;
    mTransparency = 1.0f;
    mFadeInDelay = 0.0f;
    mFadeDone = true;

    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        sub->mModel = nullptr;
        sub->mMotion = nullptr;
        sub->mBattleMotion = nullptr;
        sub->mWeaponMotion = nullptr;
        sub->mIdleTimer = 0;
        for (u8 j = 0; j < 2; j++) {
            sub->mWeaponModels[j] = nullptr;
        }
        for (u8 j = 0; j < 8; j++) {
            sub->mResIds[j] = 0;
        }
    }
}

CModelDisp::~CModelDisp() {
}

// Sets the camera and shows the first models.
void CModelDisp::init() {
    CScnItemCamera* camera = mScene->findCamera(-1);
    camera->pointAt(ml::CVec3(0.0f, 1.5f, 5.0f), ml::CVec3(0.0f, 1.0f, 0.0f), 0.0f);
    refreshModels();
}

void CModelDisp::update() {
    switch (mFadeState) {
    case FADE_STATE_FADE_IN:
        stepFadeIn();
        break;
    case FADE_STATE_SHOWN:
        refreshModels();
        tickAnims();
        break;
    case FADE_STATE_FADE_OUT:
        stepFadeOut();
        break;
    }
}

// Releases all three models.
void CModelDisp::teardown() {
    for (u8 i = 0; i < 3; i++)
        releaseSlot(&mSubs[i]);
}

bool CModelDisp::isFadeDone() { return mFadeDone; }

void CModelDisp::startFadeIn() {
    if (mFadeState != FADE_STATE_HIDDEN) return;
    mFadeState = FADE_STATE_FADE_IN;
    mFadeDone = false;
}

void CModelDisp::startFadeOut() {
    if (mFadeState == FADE_STATE_SHOWN) {
        mFadeState = FADE_STATE_FADE_OUT;
        mFadeDone = false;
    }
}

// Fades the models in after five frames; a transparency of 0 shows them fully.
void CModelDisp::stepFadeIn() {
    mFadeInDelay += 1.0f;
    if (mFadeInDelay >= 5.0f) {
        mTransparency -= 0.2f;
        if (mTransparency < 0.0f) {
            mTransparency = 0.0f;
            mFadeState = FADE_STATE_SHOWN;
            mFadeDone = true;
        }

        for (u8 i = 0; i < 3; i++) {
            CModelDispSub* sub = &mSubs[i];
            if (sub->mModel != nullptr) {
                sub->mModel->setTransparency(mTransparency);
            }
        }
    }
}

// Fades the models out.
void CModelDisp::stepFadeOut() {
    mTransparency += 0.2f;
    if (mTransparency > 1.0f) {
        mTransparency = 1.0f;
        mFadeState = FADE_STATE_HIDDEN;
        mFadeDone = true;
    }

    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel != nullptr) {
            sub->mModel->setTransparency(mTransparency);
        }
    }
}

// Releases the model of a slot, its weapons and its animations.
void CModelDisp::releaseSlot(CModelDispSub* sub) {
    if (sub->mModel == nullptr) {
        return;
    }
    for (u8 i = 0; i < 2; i++) {
        if (sub->mWeaponModels[i] != nullptr) {
            static_cast<CActParamAnim&>(sub->mWeaponActParams[i]).initAnimState();
        }
    }
    CScn::releaseItem(sub->mWeaponMotion);
    sub->mWeaponMotion = nullptr;
    for (u8 i = 0; i < 2; i++) {
        if (sub->mWeaponModels[i] != nullptr) {
            CScn::releaseItem(sub->mWeaponModels[i]);
            sub->mWeaponModels[i] = nullptr;
        }
    }
    sub->mActParam.releaseAnimObj(sub->mMotion);
    sub->mActParam.releaseAnimObj(sub->mBattleMotion);
    static_cast<CActParamAnim&>(sub->mActParam).initAnimState();
    CScn::releaseItem(sub->mMotion);
    CScn::releaseItem(sub->mBattleMotion);
    CScn::releaseItem(sub->mModel);
    sub->mModel = nullptr;
}

// Shows the first three party members: builds a model when the member is ready and releases it when the member is gone.
void CModelDisp::refreshModels() {
    u32 members[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2, cf::CfObjEnumList::ENUM_MEMBER_3};
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(members[i], 0);
        if (holder.get()->mObjList.mCount == 0) {
            releaseSlot(sub);
            continue;
        }
        cf::CfObjEnumList::sObjInfo* info = holder.get()->getEntryAt(0);
        if (info->object == nullptr) {
            continue;
        }
        cf::CfObjectPc* actor = getCfObjectPc(info->object);
        bool isReady = actor != nullptr;
        cf::CActParamAnimGame* weaponParam;
        nw4r::g3d::ResFileData* modelData = nullptr;
        if (actor != nullptr) {
            modelData = actor->mModelData;
            if (modelData == nullptr)
                isReady = false;
            s16 pcIndex = actor->getResEntryIndex();
            ResInfoEntry* entry = cf::CfRes::tryGetPcEntry(pcIndex, 0);
            for (u8 j = 2; j <= 5; j++) {
                if (actor->getResId(j) == 0)
                    continue;
                ResInfoEntry* partEntry = &entry[j];
                if (partEntry->mInfo->getResourceBase(partEntry, actor->mDataIndex) == nullptr) {
                    isReady = false;
                    break;
                }
            }
            if (actor->mMotionData == nullptr ||
                actor->getBattleMotionData() == nullptr)
                isReady = false;
            ResInfoEntry* weaponRes = cf::CfRes::tryGetPcWeaponEntry(pcIndex);
            if (weaponRes->mInfo->getResourceBase(weaponRes, 0) == nullptr)
                isReady = false;
            if (!weaponRes->mInfo->isLoaded(weaponRes))
                isReady = false;
            if (actor->getWeaponMotionData() == nullptr)
                isReady = false;
        }
        // Build the model when the slot is empty and the member ready, release it when it no longer is.
        if (sub->mModel == nullptr && isReady) {
            sub->mModel = mScene->loadModel(modelData, -1, 1);
            sub->mModel->setEyeState(CMdlAnmEye::EYE_BLINK);
            sub->mResIds[1] = (actor->getResId(1) >> 10) & 0x3FF;
            s16 loadIndex = actor->getResEntryIndex();
            ResInfoEntry* loadEntry = cf::CfRes::tryGetPcEntry(loadIndex, 0);
            for (u8 j = 2; j <= 5; j++) {
                if (actor->getResId(j) != 0) {
                    ResInfoEntry* partEntry = &loadEntry[j];
                    nw4r::g3d::ResFileData* partData = static_cast<nw4r::g3d::ResFileData*>(partEntry->mInfo->getResourceBase(partEntry, actor->mDataIndex));
                    sub->mModel->attachModel(partData);
                    sub->mResIds[j] = (actor->getResId(j) >> 10) & 0x3FF;
                }
            }
            sub->mMotion = initMcaFile(mScene, actor->mMotionData,
                                          "BBB");
            sub->mBattleMotion = initMcaFile(
                mScene,
                actor->getBattleMotionData(), "FFF");
            static_cast<CActParamAnim&>(sub->mActParam).initAnimState();
            sub->mActParam.attachAnimObj(sub->mModel, sub->mBattleMotion, actor->getBattleMotionData());
            sub->mActParam.pushAnimNode(sub->mMotion, actor->mMotionData);
            sub->mActParam.mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
            sub->mActParam.startAnimSlot(cf::ACTION_IDLE, 0, -1, 0);
            // Place of the slot; Riki stands higher.
            f32 x = 0.0f;
            f32 y = 0.0f;
            f32 z = 0.0f;
            switch (i) {
            case 0:
                x = -0.7f;
                break;
            case 1:
                x = -2.0f;
                z = -1.0f;
                break;
            case 2:
                x = 0.3f;
                z = -1.0f;
                break;
            }
            if (actor->mDataIndex == cf::CHARA_RIKI) {
                switch (i) {
                case 0:
                    y = 0.25f;
                    break;
                case 1:
                    y = 0.1f;
                    break;
                case 2:
                    y = 0.1f;
                    break;
                }
            }
            sub->mActParam.setModelPos(ml::CVec3(x, y, z));
            sub->mActParam.mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER | CActParamAnim::ANIM_NO_GRAVITY | CActParamAnim::ANIM_NO_TURN);
            sub->mActParam.setEventReceiver(this);
            ResInfoEntry* weaponEntry = cf::CfRes::tryGetPcWeaponEntry(loadIndex);
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON0) {
                sub->mWeaponModels[0] =
                    mScene->loadModel((nw4r::g3d::ResFileData*)weaponEntry->mInfo->getResourceBase(weaponEntry, 0));
                if (sub->mWeaponModels[0] != nullptr) {
                    sub->mModel->linkToNamedNode(
                        sub->mWeaponModels[0],
                        actor->getDefMountName(0), nullptr);
                }
            }
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON1) {
                sub->mWeaponModels[1] =
                    mScene->loadModel((nw4r::g3d::ResFileData*)weaponEntry->mInfo->getResourceBase(weaponEntry, 0));
                if (sub->mWeaponModels[1] != nullptr) {
                    sub->mModel->linkToNamedNode(
                        sub->mWeaponModels[1],
                        actor->getDefMountName(1), nullptr);
                }
            }
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION &&
                actor->getWeaponMotionData() != nullptr) {
                CMcaFile mca(actor->getWeaponMotionData());
                sub->mWeaponMotion = mScene->createItemAnim(mca.mResFile, "AAA");
                for (u8 j = 0; j < 2; j++) {
                    CScnItemModel* weaponModel = sub->mWeaponModels[j];
                    if (weaponModel != nullptr && sub->mWeaponMotion != nullptr) {
                        sub->mWeaponActParams[j].mSubIndex = j;
                        weaponParam = &sub->mWeaponActParams[j];
                        weaponParam->setStateFlags();
                        weaponParam->attachAnimObj(weaponModel, sub->mWeaponMotion, actor->getWeaponMotionData());
                        weaponParam->startAnimSlot(cf::ACTION_IDLE, 0, -1, 0);
                    }
                }
            }
            if (actor->mDataIndex == cf::CHARA_FIORA_MECHON &&
                cf::CfGameManager::getStoryProgress() >= 0x167) {
                actor->mModel->setNodeVisible("core", 0);
            }
            sub->mIdleTimer = 150;
            sub->mModel->setTransparency(mTransparency);
            sub->mModel->setFixedLight(3, 0);
            tickAnims();
        } else if (sub->mModel != nullptr && !isReady) {
            releaseSlot(sub);
        }
    }
}

// Default of the virtual function (see CScnItemModel.hpp).
int CScnItemModel::linkToNamedNode(CScnItemModel* other, const char* name, const ml::CMat34* mtx) { return 0; }

// Starts the next idle animation every 150 frames.
void CModelDisp::tickAnims() {
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel == nullptr) {
            continue;
        }
        if (sub->mIdleTimer <= 0) {
            sub->mActParam.startAnimSlot(cf::ACTION_IDLE, 0, -1, 0);
            sub->mIdleTimer = 150;
        }
        sub->mActParam.tickAnimFrame();
    }
}

// Hangs a weapon on another node of the body.
void CModelDisp::moveWeapon(cf::CfObjectPc* actor, s32 slot, const char* mountName, s32 weapon) {
    if (actor == nullptr)
        return;
    if (findWeaponMount(mountName) <= 0)
        return;
    {
        CModelDispSub* sub = &mSubs[slot];
        if (sub->mWeaponModels[weapon] != nullptr) {
            sub->mModel->unlinkFromNode(sub->mWeaponModels[weapon]);
            sub->mModel->linkToNamedNode(sub->mWeaponModels[weapon], mountName, nullptr);
        }
    }
}

// Default of the virtual function (see CScnItemModel.hpp).
int CScnItemModel::unlinkFromNode(CScnItemModel* other) { return 0; }

// Hangs a weapon on its node: `kind` 0 the one for battle, 1 the one at rest; index is the hand.
void CModelDisp::onItemMount(CActParamAnim* parent, int kind, int index) {
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel == parent->mModel) {
            u32 members[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2, cf::CfObjEnumList::ENUM_MEMBER_3};
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(members[i], 0);
            if (holder.get()->mObjList.mCount >= 1) {
                cf::CfObjEnumList::sObjInfo* info = holder.get()->getEntryAt(0);
                if (info->object != nullptr) {
                    cf::CfObjectPc* actor = getCfObjectPc(info->object);
                    const char* mountName = nullptr;
                    s32 weapon = 0;
                    switch (kind) {
                    case 0:
                        switch (index) {
                        case 0:
                            weapon = 0;
                            mountName = actor->getBatMountName(0);
                            break;
                        case 1:
                            weapon = 1;
                            mountName = actor->getBatMountName(1);
                            break;
                        }
                        if (mountName != nullptr) {
                            moveWeapon(actor, i, mountName, weapon);
                        }
                        break;
                    case 1:
                        switch (index) {
                        case 0:
                            weapon = 0;
                            mountName = actor->getDefMountName(0);
                            break;
                        case 1:
                            weapon = 1;
                            mountName = actor->getDefMountName(1);
                            break;
                        }
                        if (mountName != nullptr) {
                            moveWeapon(actor, i, mountName, weapon);
                        }
                        break;
                    }
                }
            }
            return;
        }
    }
}

// The weapons follow the animation of the body.
void CModelDisp::onTransition(CActParamAnim* src, u32 kind, const CActParamRec*, u32, u32) {
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel == src->mModel) {
            if (sub->mWeaponModels[0] != nullptr) {
                sub->mWeaponActParams[0].mActionNo = sub->mActParam.getActionNo();
                sub->mWeaponActParams[0].startAnimSlot(kind, 0, -1, 0);
            }

            if (sub->mWeaponModels[1] != nullptr) {
                sub->mWeaponActParams[1].mActionNo = sub->mActParam.getActionNo();
                sub->mWeaponActParams[1].startAnimSlot(kind, 0, -1, 0);
            }

            break;
        }
    }
}
