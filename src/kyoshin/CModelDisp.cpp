
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/CModelDisp.hpp"
#include "kyoshin/menu/parts/CModelDispEquip.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"

CModelDisp::CModelDisp(CScn* scene) : mScene(scene) {

    mFadeState = FADE_STATE_IDLE;
    mDisplayAlpha = 1.0f;
    mFadeOutTimer = 0.0f;
    mDoneFlag = 1;

    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        sub->mModel = NULL;
        sub->mMcaAnim = NULL;
        sub->mStateAnim = NULL;
        sub->unk_55C = NULL;
        sub->timer = 0;
        for (u8 j = 0; j < 2; j++) {
            sub->animModelPtrs[j] = NULL;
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
    ScnCamPointAt(camera, ml::CVec3(0.0f, 1.5f, 5.0f), ml::CVec3(0.0f, 1.0f, 0.0f), 0.0f);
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
            if (sub->mModel != NULL) {
                sub->mModel->setTransparency(mDisplayAlpha);
            }
        }
    }
}

// Fades the models in.
void CModelDisp::driveFadeIn() {
    mDisplayAlpha += 0.2f;
    // in this order: the other one swaps the operands of the compare
    if (mDisplayAlpha > 1.0f) {
        mDisplayAlpha = 1.0f;
        mFadeState = FADE_STATE_IDLE;
        mDoneFlag = 1;
    }

    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel != NULL) {
            sub->mModel->setTransparency(mDisplayAlpha);
        }
    }
}

// Releases the model of a slot, its weapons and its animations.
void CModelDisp::teardownSlot(CModelDispSub* h) {
    if (h->mModel == NULL) {
        return;
    }
    for (u8 i = 0; i < 2; i++) {
        if (h->animModelPtrs[i] != NULL) {
            // Controller pointer lives in the first word of each act param.
            static_cast<CActParamAnim&>(h->actParams[i]).initAnimState();
        }
    }
    Scn_ReleaseItem(h->unk_55C);
    h->unk_55C = NULL;
    for (u8 i = 0; i < 2; i++) {
        if (h->animModelPtrs[i] != NULL) {
            Scn_ReleaseItem(h->animModelPtrs[i]);
            h->animModelPtrs[i] = NULL;
        }
    }
    h->actParam.releaseAnimObj(h->mMcaAnim);
    h->actParam.releaseAnimObj(h->mStateAnim);
    static_cast<CActParamAnim&>(h->actParam).initAnimState();
    Scn_ReleaseItem(h->mMcaAnim);
    Scn_ReleaseItem(h->mStateAnim);
    Scn_ReleaseItem(h->mModel);
    h->mModel = NULL;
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
        if (slot->object == NULL) {
            continue;
        }
        cf::CfObjectPc* actor = getCfObjectPc(static_cast<cf::CfObjectMove*>(slot->object));
        // Two tests: the pointer itself and `ok`.
        int ok = actor != NULL;
        cf::CActParamAnimGame* ap;
        nw4r::g3d::ResFileData* modelData = 0;
        if (actor != NULL) {
            modelData = reinterpret_cast<nw4r::g3d::ResFileData*>(actor->mModelData);
            if (modelData == 0)
                ok = false;
            s16 idx = actor->getResEntryIndex();
            ResInfoEntry* table = cf::CfRes::tryGetPcEntry(idx, 0);
            for (u8 j = 2; j <= 5; j++) {
                if (actor->getResId(j) == 0)
                    continue;
                ResInfoEntry* ps = &table[j];
                if (ps->mInfo->getResourceBase(ps, actor->mDataIndex) == NULL) {
                    ok = false;
                    break;
                }
            }
            if (actor->mMotionData == 0 ||
                actor->getBattleMotionData() == 0)
                ok = false;
            ResInfoEntry* e = cf::CfRes::tryGetPcWeaponEntry(idx);
            if (e->mInfo->getResourceBase(e, 0) == NULL)
                ok = false;
            if (e->mInfo->isInUse(e) == 0)
                ok = false;
            if (actor->getWeaponMotionData() == 0)
                ok = false;
        }
        // Build the model when the slot is empty and the member ready, release it when it no longer is.
        if (h->mModel == NULL && ok != false) {
            h->mModel = mScene->loadModel(modelData, -1, 1);
            h->mModel->setEyeState(0);
            u32 stateBits = actor->getResId(1);
            h->equipPtrs[1] = (stateBits >> 10) & 0x3FF;
            s16 idx2 = actor->getResEntryIndex();
            ResInfoEntry* table2 = cf::CfRes::tryGetPcEntry(idx2, 0);
            for (u8 j = 2; j <= 5; j++) {
                if (actor->getResId(j) != 0) {
                    ResInfoEntry* ps = &table2[j];
                    nw4r::g3d::ResFileData* p = static_cast<nw4r::g3d::ResFileData*>(ps->mInfo->getResourceBase(ps, actor->mDataIndex));
                    h->mModel->attachModel(p);
                    u32 bits = actor->getResId(j);
                    h->equipPtrs[j] = (bits >> 10) & 0x3FF;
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
            // Clear act-param flag bit 8, then restart its chain buffer.
            h->actParam.mFlags.reset(0x100);
            startAnimSlot(&h->actParam, 1, 0, -1, 0);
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
            if (actor->mDataIndex == 6) {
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
            h->actParam.mFlags.set(0x160);
            h->actParam.mEventReceiver = reinterpret_cast<u32>(this);
            h->actParam.mData.mEvent = this;
            ResInfoEntry* e3 = cf::CfRes::tryGetPcWeaponEntry(idx2);
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON0) {
                h->animModelPtrs[0] =
                    mScene->loadModel((nw4r::g3d::ResFileData*)e3->mInfo->getResourceBase(e3, 0));
                if (h->animModelPtrs[0] != NULL) {
                    h->mModel->linkToNamedNode(
                        h->animModelPtrs[0],
                        actor->getDefMountName(0), 0);
                }
            }
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON1) {
                h->animModelPtrs[1] =
                    mScene->loadModel((nw4r::g3d::ResFileData*)e3->mInfo->getResourceBase(e3, 0));
                if (h->animModelPtrs[1] != NULL) {
                    h->mModel->linkToNamedNode(
                        h->animModelPtrs[1],
                        actor->getDefMountName(1), 0);
                }
            }
            if (actor->mLoadFlags & cf::CfObject::LOAD_WEAPON_MOTION &&
                actor->getWeaponMotionData() != 0) {
                CMcaFile mca(actor->getWeaponMotionData());
                h->unk_55C = mScene->createItemAnim((nw4r::g3d::ResFileData*)mca.mDataAdj, "AAA");
                for (u8 j = 0; j < 2; j++) {
                    CScnItemModel* mp = h->animModelPtrs[j];
                    if (mp != NULL && h->unk_55C != NULL) {
                        h->actParams[j].mSubIndex = j;
                        ap = &h->actParams[j];
                        ap->setStateFlags();
                        ap->attachAnimObj(mp, h->unk_55C, actor->getWeaponMotionData());
                        startAnimSlot(ap, 1, 0, -1, 0);
                    }
                }
            }
            if (actor->mDataIndex == 8 &&
                cf::CfGameManager::getStoryProgress() >= 0x167) {
                actor->mModel->setNodeVisible("core", 0);
            }
            h->timer = 150;
            h->mModel->setTransparency(mDisplayAlpha);
            h->mModel->setFixedLight(3, 0);
            flushSlotAnims();
        } else if (h->mModel != NULL && ok == false) {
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
        if (sub->mModel == NULL) {
            continue;
        }
        if (sub->timer <= 0) {
            startAnimSlot(&sub->actParam, 1, 0, -1, 0);
            sub->timer = 150;
        }
        sub->actParam.tickAnimFrame();
    }
}

// Hangs a weapon on another node of the body.
void CModelDisp::rebindSlot(cf::CfObjectPc* actor, s32 idx, const char* name, s32 slotIdx) {
    if (actor == NULL)
        return;
    if (findWeaponMount(name) <= 0)
        return;
    {
        CModelDispSub* sub = &mSubs[idx];
        if (sub->animModelPtrs[slotIdx] != NULL) {
            sub->mModel->unlinkFromNode(sub->animModelPtrs[slotIdx]);
            sub->mModel->linkToNamedNode(sub->animModelPtrs[slotIdx], name, 0);
        }
    }
}

// Default of the virtual function (see CScnItemModel.hpp).
int CScnItemModel::unlinkFromNode(CScnItemModel* other) { return 0; }

// Hangs a weapon on its node: `enable` 0 the one for battle, 1 the one at rest; slotIdx is the hand.
void CModelDisp::onItemMount(CActParamAnim* param, int enable, int slotIdx) {
    for (u8 i = 0; i < 3; i++) {
        CModelDispSub* sub = &mSubs[i];
        if (sub->mModel == param->mModel) {
            u32 names[3] = {0x10, 0x100000, 0x200000};
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(names[i], 0);
            if (holder.get()->mObjList.mCount >= 1) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
                if (slot->object != NULL) {
                    cf::CfObjectPc* actor = getCfObjectPc(static_cast<cf::CfObjectMove*>(slot->object));
                    const char* res = NULL; // name param from the lookup
                    s32 flag = 0;                    // slot kind for the rebinder
                    switch (enable) {
                    case 0:
                        switch (slotIdx) {
                        case 0:
                            flag = 0;
                            res = actor->getBatMountName(0);
                            break;
                        case 1:
                            flag = 1;
                            res = actor->getBatMountName(1);
                            break;
                        }
                        if (res != NULL) {
                            rebindSlot(actor, i, res, flag);
                        }
                        break;
                    case 1:
                        switch (slotIdx) {
                        case 0:
                            flag = 0;
                            res = actor->getDefMountName(0);
                            break;
                        case 1:
                            flag = 1;
                            res = actor->getDefMountName(1);
                            break;
                        }
                        if (res != NULL) {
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
            if (sub->animModelPtrs[0] != NULL) {
                sub->actParams[0].mActionNo = sub->actParam.getActionNo();
                startAnimSlot(&sub->actParams[0], kind, 0, -1, 0);
            }

            if (sub->animModelPtrs[1] != NULL) {
                sub->actParams[1].mActionNo = sub->actParam.getActionNo();
                startAnimSlot(&sub->actParams[1], kind, 0, -1, 0);
            }

            break;
        }
    }
}
