#include "kyoshin/cf/CfGameManager.hpp"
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
void CModelDisp::releaseSlot(CModelDispSub* h) {
    if (h->mModel == nullptr) {
        return;
    }
    for (u8 i = 0; i < 2; i++) {
        if (h->mWeaponModels[i] != nullptr) {
            static_cast<CActParamAnim&>(h->mWeaponActParams[i]).initAnimState();
        }
    }
    CScn::releaseItem(h->mWeaponMotion);
    h->mWeaponMotion = nullptr;
    for (u8 i = 0; i < 2; i++) {
        if (h->mWeaponModels[i] != nullptr) {
            CScn::releaseItem(h->mWeaponModels[i]);
            h->mWeaponModels[i] = nullptr;
        }
    }
    h->mActParam.releaseAnimObj(h->mMotion);
    h->mActParam.releaseAnimObj(h->mBattleMotion);
    static_cast<CActParamAnim&>(h->mActParam).initAnimState();
    CScn::releaseItem(h->mMotion);
    CScn::releaseItem(h->mBattleMotion);
    CScn::releaseItem(h->mModel);
    h->mModel = nullptr;
}

// Shows the first three party members: builds a model when the member is ready, releases it when the member is gone,
// and starts the next idle animation every 150 frames.
void CModelDisp::refreshModels() {
    u32 names[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2, cf::CfObjEnumList::ENUM_MEMBER_3};
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* h = &mSubs[i];
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(names[i], 0);
        if (holder.get()->mObjList.mCount == 0) {
            releaseSlot(h);
            continue;
        }
        cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
        if (slot->object == nullptr) {
            continue;
        }
        cf::CfObjectPc* actor = getCfObjectPc(slot->object);
        bool ok = actor != nullptr;
        cf::CActParamAnimGame* ap;
        nw4r::g3d::ResFileData* modelData = nullptr;
        if (actor != nullptr) {
            modelData = actor->mModelData;
            if (modelData == nullptr)
                ok = false;
            s16 idx = actor->getResEntryIndex();
            ResInfoEntry* entry = cf::CfRes::tryGetPcEntry(idx, 0);
            for (u8 j = 2; j <= 5; j++) {
                if (actor->getResId(j) == 0)
                    continue;
                ResInfoEntry* ps = &entry[j];
                if (ps->mInfo->getResourceBase(ps, actor->mDataIndex) == nullptr) {
                    ok = false;
                    break;
                }
            }
            if (actor->mMotionData == nullptr ||
                actor->getBattleMotionData() == nullptr)
                ok = false;
            ResInfoEntry* e = cf::CfRes::tryGetPcWeaponEntry(idx);
            if (e->mInfo->getResourceBase(e, 0) == nullptr)
                ok = false;
            if (!e->mInfo->isLoaded(e))
                ok = false;
            if (actor->getWeaponMotionData() == nullptr)
                ok = false;
        }
        // Build the model when the slot is empty and the member ready, release it when it no longer is.
        if (h->mModel == nullptr && ok) {
            h->mModel = mScene->loadModel(modelData, -1, 1);
            h->mModel->setEyeState(0);
            h->mResIds[1] = (actor->getResId(1) >> 10) & 0x3FF;
            s16 idx2 = actor->getResEntryIndex();
            ResInfoEntry* entry2 = cf::CfRes::tryGetPcEntry(idx2, 0);
            for (u8 j = 2; j <= 5; j++) {
                if (actor->getResId(j) != 0) {
                    ResInfoEntry* ps = &entry2[j];
                    nw4r::g3d::ResFileData* p = static_cast<nw4r::g3d::ResFileData*>(ps->mInfo->getResourceBase(ps, actor->mDataIndex));
                    h->mModel->attachModel(p);
                    h->mResIds[j] = (actor->getResId(j) >> 10) & 0x3FF;
                }
            }
            h->mMotion = initMcaFile(mScene, actor->mMotionData,
                                          "BBB");
            h->mBattleMotion = initMcaFile(
                mScene,
                actor->getBattleMotionData(), "FFF");
            static_cast<CActParamAnim&>(h->mActParam).initAnimState();
            h->mActParam.attachAnimObj(h->mModel, h->mBattleMotion, actor->getBattleMotionData());
            h->mActParam.pushAnimNode(h->mMotion, actor->mMotionData);
            h->mActParam.mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
            h->mActParam.startAnimSlot(cf::ACTION_IDLE, 0, -1, 0);
            // Place of the slot; Riki stands higher.
            f32 subX = 0.0f;
            f32 subY = 0.0f;
            f32 subZ = 0.0f;
            switch (i) {
            case 0:
                subX = -0.7f;
                break;
            case 1:
                subX = -2.0f;
                subZ = -1.0f;
                break;
            case 2:
                subX = 0.3f;
                subZ = -1.0f;
                break;
            }
            if (actor->mDataIndex == cf::CHARA_RIKI) {
                switch (i) {
                case 0:
                    subY = 0.25f;
                    break;
                case 1:
                    subY = 0.1f;
                    break;
                case 2:
                    subY = 0.1f;
                    break;
                }
            }
            h->mActParam.setModelPos(ml::CVec3(subX, subY, subZ));
            h->mActParam.mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER | CActParamAnim::ANIM_NO_GRAVITY | CActParamAnim::ANIM_NO_TURN);
            h->mActParam.setEventReceiver(this);
            ResInfoEntry* weaponEntry = cf::CfRes::tryGetPcWeaponEntry(idx2);
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON0) {
                h->mWeaponModels[0] =
                    mScene->loadModel((nw4r::g3d::ResFileData*)weaponEntry->mInfo->getResourceBase(weaponEntry, 0));
                if (h->mWeaponModels[0] != nullptr) {
                    h->mModel->linkToNamedNode(
                        h->mWeaponModels[0],
                        actor->getDefMountName(0), nullptr);
                }
            }
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON1) {
                h->mWeaponModels[1] =
                    mScene->loadModel((nw4r::g3d::ResFileData*)weaponEntry->mInfo->getResourceBase(weaponEntry, 0));
                if (h->mWeaponModels[1] != nullptr) {
                    h->mModel->linkToNamedNode(
                        h->mWeaponModels[1],
                        actor->getDefMountName(1), nullptr);
                }
            }
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION &&
                actor->getWeaponMotionData() != nullptr) {
                CMcaFile mca(actor->getWeaponMotionData());
                h->mWeaponMotion = mScene->createItemAnim(mca.mResFile, "AAA");
                for (u8 j = 0; j < 2; j++) {
                    CScnItemModel* mp = h->mWeaponModels[j];
                    if (mp != nullptr && h->mWeaponMotion != nullptr) {
                        h->mWeaponActParams[j].mSubIndex = j;
                        ap = &h->mWeaponActParams[j];
                        ap->setStateFlags();
                        ap->attachAnimObj(mp, h->mWeaponMotion, actor->getWeaponMotionData());
                        ap->startAnimSlot(cf::ACTION_IDLE, 0, -1, 0);
                    }
                }
            }
            if (actor->mDataIndex == cf::CHARA_FIORA_MECHON &&
                cf::CfGameManager::getStoryProgress() >= 0x167) {
                actor->mModel->setNodeVisible("core", 0);
            }
            h->mIdleTimer = 150;
            h->mModel->setTransparency(mTransparency);
            h->mModel->setFixedLight(3, 0);
            tickAnims();
        } else if (h->mModel != nullptr && !ok) {
            releaseSlot(h);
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
            u32 names[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2, cf::CfObjEnumList::ENUM_MEMBER_3};
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(names[i], 0);
            if (holder.get()->mObjList.mCount >= 1) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
                if (slot->object != nullptr) {
                    cf::CfObjectPc* actor = getCfObjectPc(slot->object);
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
