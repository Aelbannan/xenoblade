
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/CModelDisp.hpp"
#include "kyoshin/menu/parts/CModelDispEquip.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId

CModelDisp::CModelDisp(CScn* scene) : mScene(scene) {

    mFadeState = FADE_STATE_IDLE;
    mDisplayAlpha = 1.0f;
    mFadeOutTimer = 0.0f;
    mDoneFlag = 1;

    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        sub->mModel = nullptr;
        sub->mMcaAnim = nullptr;
        sub->mStateAnim = nullptr;
        sub->mWeaponAnim = nullptr;
        sub->timer = 0;
        for (u8 j = 0; j < 2; j++) {
            sub->animModelPtrs[j] = nullptr;
        }
        for (u8 j = 0; j < 8; j++) {
            sub->equipPtrs[j] = 0;
        }
    }
}

CModelDisp::~CModelDisp() {
}

// Sets the camera and shows the first models.
void CModelDisp::initPoseSlots() {
    CScnItemCamera* camera = mScene->findCamera(-1);
    camera->pointAt(ml::CVec3(0.0f, 1.5f, 5.0f), ml::CVec3(0.0f, 1.0f, 0.0f), 0.0f);
    updateSlots();
}

void CModelDisp::tickState() {
    switch (mFadeState) {
    case FADE_STATE_OUT:
        driveFadeOut();
        break;
    case FADE_STATE_ACTIVE:
        updateSlots();
        flushSlotAnims();
        break;
    case FADE_STATE_IN:
        driveFadeIn();
        break;
    }
}

// Releases all three models.
void CModelDisp::teardownAll() {
    for (u8 i = 0; i < 3; i++)
        teardownSlot(&mSubs[i]);
}

int CModelDisp::getDoneFlag() { return mDoneFlag; }

void CModelDisp::startFadeOut() {
    if (mFadeState != FADE_STATE_IDLE) return;
    mFadeState = FADE_STATE_OUT;
    mDoneFlag = 0;
}

void CModelDisp::startFadeIn() {
    if (mFadeState == FADE_STATE_ACTIVE) {
        mFadeState = FADE_STATE_IN;
        mDoneFlag = 0;
    }
}

// Fades the models out after five frames.
void CModelDisp::driveFadeOut() {
    mFadeOutTimer += 1.0f;
    if (mFadeOutTimer >= 5.0f) {
        mDisplayAlpha -= 0.2f;
        if (mDisplayAlpha < 0.0f) {
            mDisplayAlpha = 0.0f;
            mFadeState = FADE_STATE_ACTIVE;
            mDoneFlag = 1;
        }

        for (u8 i = 0; i < 3; i++) {
            CModelDispSub* sub = &mSubs[i];
            if (sub->mModel != nullptr) {
                sub->mModel->setTransparency(mDisplayAlpha);
            }
        }
    }
}

// Fades the models in.
void CModelDisp::driveFadeIn() {
    mDisplayAlpha += 0.2f;
    if (mDisplayAlpha > 1.0f) {
        mDisplayAlpha = 1.0f;
        mFadeState = FADE_STATE_IDLE;
        mDoneFlag = 1;
    }

    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel != nullptr) {
            sub->mModel->setTransparency(mDisplayAlpha);
        }
    }
}

// Releases the model of a slot, its weapons and its animations.
void CModelDisp::teardownSlot(CModelDispSub* h) {
    if (h->mModel == nullptr) {
        return;
    }
    for (u8 i = 0; i < 2; i++) {
        if (h->animModelPtrs[i] != nullptr) {
            // Controller pointer lives in the first word of each act param.
            static_cast<CActParamAnim&>(h->actParams[i]).initAnimState();
        }
    }
    CScn::releaseItem(h->mWeaponAnim);
    h->mWeaponAnim = nullptr;
    for (u8 i = 0; i < 2; i++) {
        if (h->animModelPtrs[i] != nullptr) {
            CScn::releaseItem(h->animModelPtrs[i]);
            h->animModelPtrs[i] = nullptr;
        }
    }
    h->actParam.releaseAnimObj(h->mMcaAnim);
    h->actParam.releaseAnimObj(h->mStateAnim);
    static_cast<CActParamAnim&>(h->actParam).initAnimState();
    CScn::releaseItem(h->mMcaAnim);
    CScn::releaseItem(h->mStateAnim);
    CScn::releaseItem(h->mModel);
    h->mModel = nullptr;
}

// Shows the first three party members: builds a model when the member is ready, releases it when the member is gone,
// and starts the next idle animation every 150 frames.
void CModelDisp::updateSlots() {
    // Object kinds of the first three party members.
    u32 names[3] = {0x10, 0x100000, 0x200000};
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* h = &mSubs[i];
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(names[i], 0);
        if (holder.get()->mObjList.mCount == 0) {
            teardownSlot(h);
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
            if (e->mInfo->isLoaded(e) == 0)
                ok = false;
            if (actor->getWeaponMotionData() == nullptr)
                ok = false;
        }
        // Build the model when the slot is empty and the member ready, release it when it no longer is.
        if (h->mModel == nullptr && ok) {
            h->mModel = mScene->loadModel(modelData, -1, 1);
            h->mModel->setEyeState(0);
            h->equipPtrs[1] = (actor->getResId(1) >> 10) & 0x3FF;
            s16 idx2 = actor->getResEntryIndex();
            ResInfoEntry* entry2 = cf::CfRes::tryGetPcEntry(idx2, 0);
            for (u8 j = 2; j <= 5; j++) {
                if (actor->getResId(j) != 0) {
                    ResInfoEntry* ps = &entry2[j];
                    nw4r::g3d::ResFileData* p = static_cast<nw4r::g3d::ResFileData*>(ps->mInfo->getResourceBase(ps, actor->mDataIndex));
                    h->mModel->attachModel(p);
                    h->equipPtrs[j] = (actor->getResId(j) >> 10) & 0x3FF;
                }
            }
            h->mMcaAnim = initMcaFile(mScene, actor->mMotionData,
                                          "BBB");
            h->mStateAnim = initMcaFile(
                mScene,
                actor->getBattleMotionData(), "FFF");
            static_cast<CActParamAnim&>(h->actParam).initAnimState();
            h->actParam.attachAnimObj(h->mModel, h->mStateAnim, actor->getBattleMotionData());
            h->actParam.pushAnimNode(h->mMcaAnim, actor->mMotionData);
            h->actParam.mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
            h->actParam.startAnimSlot(1, 0, -1, 0);
            // Place of the slot; higher with weapon 6.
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
            h->actParam.setAnimSubPos(ml::CVec3(subX, subY, subZ));
            h->actParam.mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER | CActParamAnim::ANIM_NO_GRAVITY | CActParamAnim::ANIM_NO_TURN);
            h->actParam.mEventReceiver = (u32)this;
            h->actParam.mData.mEvent = this;
            ResInfoEntry* weaponEntry = cf::CfRes::tryGetPcWeaponEntry(idx2);
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON0) {
                h->animModelPtrs[0] =
                    mScene->loadModel((nw4r::g3d::ResFileData*)weaponEntry->mInfo->getResourceBase(weaponEntry, 0));
                if (h->animModelPtrs[0] != nullptr) {
                    h->mModel->linkToNamedNode(
                        h->animModelPtrs[0],
                        actor->getDefMountName(0), nullptr);
                }
            }
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON1) {
                h->animModelPtrs[1] =
                    mScene->loadModel((nw4r::g3d::ResFileData*)weaponEntry->mInfo->getResourceBase(weaponEntry, 0));
                if (h->animModelPtrs[1] != nullptr) {
                    h->mModel->linkToNamedNode(
                        h->animModelPtrs[1],
                        actor->getDefMountName(1), nullptr);
                }
            }
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION &&
                actor->getWeaponMotionData() != nullptr) {
                CMcaFile mca(actor->getWeaponMotionData());
                h->mWeaponAnim = mScene->createItemAnim(mca.mResFile, "AAA");
                for (u8 j = 0; j < 2; j++) {
                    CScnItemModel* mp = h->animModelPtrs[j];
                    if (mp != nullptr && h->mWeaponAnim != nullptr) {
                        h->actParams[j].mSubIndex = j;
                        ap = &h->actParams[j];
                        ap->setStateFlags();
                        ap->attachAnimObj(mp, h->mWeaponAnim, actor->getWeaponMotionData());
                        ap->startAnimSlot(1, 0, -1, 0);
                    }
                }
            }
            if (actor->mDataIndex == cf::CHARA_FIORA_MECHON &&
                cf::CfGameManager::getStoryProgress() >= 0x167) {
                actor->mModel->setNodeVisible("core", 0);
            }
            h->timer = 150;
            h->mModel->setTransparency(mDisplayAlpha);
            h->mModel->setFixedLight(3, 0);
            flushSlotAnims();
        } else if (h->mModel != nullptr && !ok) {
            teardownSlot(h);
        }
    }
}

// Default of the virtual function (see CScnItemModel.hpp).
int CScnItemModel::linkToNamedNode(CScnItemModel* other, const char* name, const ml::CMat34* mtx) { return 0; }

// Starts the next idle animation every 150 frames.
void CModelDisp::flushSlotAnims() {
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel == nullptr) {
            continue;
        }
        if (sub->timer <= 0) {
            sub->actParam.startAnimSlot(1, 0, -1, 0);
            sub->timer = 150;
        }
        sub->actParam.tickAnimFrame();
    }
}

// Hangs a weapon on another node of the body.
void CModelDisp::rebindSlot(cf::CfObjectPc* actor, s32 idx, const char* name, s32 slotIdx) {
    if (actor == nullptr)
        return;
    if (findWeaponMount(name) <= 0)
        return;
    {
        CModelDispSub* sub = &mSubs[idx];
        if (sub->animModelPtrs[slotIdx] != nullptr) {
            sub->mModel->unlinkFromNode(sub->animModelPtrs[slotIdx]);
            sub->mModel->linkToNamedNode(sub->animModelPtrs[slotIdx], name, nullptr);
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
            u32 names[3] = {0x10, 0x100000, 0x200000};
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(names[i], 0);
            if (holder.get()->mObjList.mCount >= 1) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
                if (slot->object != nullptr) {
                    cf::CfObjectPc* actor = getCfObjectPc(slot->object);
                    const char* res = nullptr; // name param from the lookup
                    s32 flag = 0;                    // slot kind for the rebinder
                    switch (kind) {
                    case 0:
                        switch (index) {
                        case 0:
                            flag = 0;
                            res = actor->getBatMountName(0);
                            break;
                        case 1:
                            flag = 1;
                            res = actor->getBatMountName(1);
                            break;
                        }
                        if (res != nullptr) {
                            rebindSlot(actor, i, res, flag);
                        }
                        break;
                    case 1:
                        switch (index) {
                        case 0:
                            flag = 0;
                            res = actor->getDefMountName(0);
                            break;
                        case 1:
                            flag = 1;
                            res = actor->getDefMountName(1);
                            break;
                        }
                        if (res != nullptr) {
                            rebindSlot(actor, i, res, flag);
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
void CModelDisp::driveTransition(CActParamAnim* src, u32 kind, const CActParamRec*, u32, u32) {
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel == src->mModel) {
            if (sub->animModelPtrs[0] != nullptr) {
                sub->actParams[0].mActionNo = sub->actParam.getActionNo();
                sub->actParams[0].startAnimSlot(kind, 0, -1, 0);
            }

            if (sub->animModelPtrs[1] != nullptr) {
                sub->actParams[1].mActionNo = sub->actParam.getActionNo();
                sub->actParams[1].startAnimSlot(kind, 0, -1, 0);
            }

            break;
        }
    }
}
