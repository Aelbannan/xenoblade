#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <types.h>
#include "monolib/scn/CScn.hpp"
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include <new>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CEquipChange.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/code_801A929C.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CTaskEnvironment.hpp"
#include "kyoshin/CFlagBuffer.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/menu/CMenuVision.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

using namespace cf;

// name-guess: CVisionClassTableEntry. [first, last] effect-id pair.
struct CVisionClassTableEntry { u32 mFirst; u32 mLast; };

// name-guess: visionEffectClassTable. Effect ids bound per vision effect slot
// (createVisionEffect reads the first column).
static const CVisionClassTableEntry visionEffectClassTable[4] = {
    {0xa1, 0xa2}, {0xa3, 0xa4}, {0xb8, 0xb8}, {0xbd, 0xbd}};

// Functions of other files without a header.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CFlagBuffer.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
extern u8 visionSharedStateFlags;












// name-guess, inlined everywhere, the copy here is stripped. Evidence: its -2.0f opens the pool.
bool isFusionHpLagging(cf::CfObjectActor* actor) {
    cf::CActParamAnimGame* target;
    if (actor == NULL || (target = actor->mTarget[0]) == NULL) {
        return true;
    }
    return target->mFloorPos.y - actor->getPosVector()->y < -2.0f;
}

cf::CVision::CVision() {

    f32 zeroFields = 0.0f;
    this->mTime = zeroFields;
    this->mPrevTime = zeroFields;
    this->mStateTime = zeroFields;
    this->mStateStart = zeroFields;
    this->field_261A4 = 0;
    memset(mEffects, 0, sizeof(mEffects));

    setState(NULL);
}


cf::CVision::~CVision() {
    clearAllVisionEffects();
}



void cf::CVision::reset() {
    f32 zero = 0.0f;
    this->mTime = zero;
    this->mPrevTime = zero;
    this->mStateTime = zero;
    this->mStateStart = zero;
    this->field_261A4 = 0;

    this->setState(NULL);

    this->clearAllVisionEffects();

    for (int i = 0; i < 4; i++) {
        this->sub[i].reset();
    }

    for (int i = 0; i < 8; i++) {
        this->mSlots[i].reset();
    }
}

// name-guess, inlined into setupVisionEngagement, the copy here is stripped. Evidence: its -1.0f stands in the pool in
// front of the 1/30 of driveVisionRingFx.
f32 getVisionFaderRate(CAttackParam* ref) {
    return ref->mCast ? ref->mCastLeft / ref->mCast : -1.0f;
}

// Every frame: turns the tiles whose time is up, then runs the state function and the two clocks of the state. Without
// a vision it only cleans up.
void CVision::driveVisionRingFx() {
    CVisionSub* sub = getActiveSub();
    if (sub == 0) {
        if (!mTileTimers.empty()) {
            mTileTimers.clear();
        }
        if (mState) {
            checkVisionCallbackState();
        }
        field_261A4 = 0;
        return;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x40000) != 0 ||
        cf::CfGameManager::getInstance()->getE24Bit22() != 0) {
        return;
    }
    for (u32 i = 0; i < mTileTimers.size(); i++) {
        CVisionTileTimer& el = mTileTimers[i];
        el.mTimeLeft -= 0.033333335f * gmScene->getFrameDelta();
        if (el.mTimeLeft <= 0.0f) {
            switch (el.mTile) {
            case 1: CMenuVision::driveUpdate(1); sub->mFlags |= 0x20; break;
            case 2: CMenuVision::driveUpdate(2); sub->mFlags |= 0x40; break;
            case 3: CMenuVision::driveUpdate(4); sub->mFlags |= 0x80; break;
            case 4: CMenuVision::driveUpdate(8); sub->mFlags |= 0x100; break;
            case 5: CMenuVision::driveUpdate(0x10); sub->mFlags |= 0x200; break;
            }
            mTileTimers.erase(i);
            i--;
        }
    }

    if (mState) {
        f32 step = 0.033333335f * gmScene->getFrameDelta();
        mPrevTime = mTime;
        mTime += step;
        (this->*mState)();

        // In the poll state, play a sound each time the state clock crosses
        // an integer boundary.
        if (isState(&CVision::pollVisionSlots)) {
            if ((int)mPrevTime != (int)mTime) {
                cf::CfSoundMan::playActorSound(0, 0x1c1, 0, 0,
                                               0.6f);
            }
        }
        if (mStateStart != mTime) {
            mStateTime += step;
        }

        CVisionSub* subEnd = getActiveSub();
        if (subEnd == 0) {
            for (int pi = 0; pi < 3; pi++) {
                cf::CfObjectActor* p =
                    getObjectActor(
                        cf::CfGameManager::getPlayer(pi));
                if (p != 0) {
                    p->ring.mFlags &= ~0x8u;
                }
            }
            setState(NULL);
        }
    }
}



void CVision::openVisionPairEngage() {
    CVisionSub* sub = getActiveSub();
    CActorParam* actor = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mActorId)));
    CActorParam* target = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mTargetId)));
    if (actor == 0 || target == 0) {
        this->teardownVisionFx(1);
        return;
    }
    // Testing mStateTime directly, here and in the states below, changes the code.
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        cf::CfCamFollow::copySavedState(0);
        CBattleManager::getInstance()->CBattleMan_ResetTimer();
    }
    if (isStateTimeReached(0.0f)) {
        CBattleManager::getInstance()->refreshBattleActors(0.5f, 3);
    }
    if (isStateTimeReached(0.5f)) {
        CBattleManager::getInstance()->refreshBattleActors(0.0f, 3);
    }
    if (isStateTimeReached(0.5f)) {
        this->createVisionEffect(0);
        cf::CfSoundMan::playActorSound(0, 0x1be, 0, 0, 0.6f);
    }
    if (isStateTimeReached(0.8333334f)) {
        {
            CfEnumListHolder vdlist;
            vdlist.get()->startEnumObjects(0x328, 0);
            u32 i = 0;
            while (i < vdlist.get()->mObjList.mCount) {
                cf::CfObjectModel* obj = dynamic_cast<cf::CfObjectModel*>(vdlist.get()->getObjectAt(i));
                if (obj == 0) {
                    this->teardownVisionFx(1);
                    return;
                }
                u32 id = obj->mObjectId;
                if (sub->mActorId != id && sub->mTargetId != id) {
                    obj->setMono(1);
                }
                i++;
            }
        }
        if (CTaskEnvironment::getInstance() != 0) {
            CTaskEnvironment* env = CTaskEnvironment::getInstance();
            env->mMonochrome = 1;
        }
        this->createVisionEffect(1);
        cf::CfSoundMan::applyFxSendAll(0, 0x2, 0.5f);
        cf::CfSoundMan::applyFxSendAll(1, 0x0, 0.5f);
        cf::CCharVoiceMan::releaseVoices(1);
        setState(&CVision::resumeVisionFromFader);
    }
    if (actor->isDead() != 0 ||
        target->isDead() != 0) {
        this->checkVisionCallbackState();
    }
}



void CVision::manageVisionPlayerCallbacks() {
    CVisionSub* sub = getActiveSub();
    if (sub->mFlags & 0x40000) {
        CActorParam* actor = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mActorId)));
        CActorParam* target = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mTargetId)));
        if (actor == 0 || target == 0) {
            this->teardownVisionFx(1);
            return;
        }
        bool atBase = mStateTime == 0.0f;
        if (atBase) {
            CBattleManager::getInstance()->refreshBattleActors(0.01f, 3);
        }
        if (isStateTimeReached(1.0f)) {
            CUICfManager::queueZealMenu(5, 1.0f);
        }
        if (sub->mFlags & 0x80000) {
            setState(&CVision::openVisionForPairs);
        }
        if (isStateTimeReached(2.0f)) {
            setState(&CVision::runVisionIdleWindows);
        }
        if (actor->isDead() != 0 ||
            target->isDead() != 0) {
            this->checkVisionCallbackState();
        }
    }
}



void CVision::openVisionForPairs() {
    u32 dlt, obj, pfn;
    u32* src;
    CActorParam* actor = 0;
    CActorParam* target = 0;
    CVisionSub* sub = getActiveSub();
    actor = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mActorId)));
    target = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mTargetId)));
    if (actor == 0 || target == 0) {
        this->teardownVisionFx(1);
        return;
    }
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
        CTaskGame::playVoice(1, 0x12f, 0.9f, (u32)mem, 2, 1);
    }
    if (isStateTimeReached(0.0f)) {
        CBattleManager::getInstance()->refreshBattleActors(0.5f, 3);
    }
    if (isStateTimeReached(0.5f)) {
        CBattleManager::getInstance()->refreshBattleActors(0.0f, 3);
    }
    if (isStateTimeReached(0.5f)) {
        this->createVisionEffect(0);
        cf::CfSoundMan::playActorSound(0, 0x1be, 0, 0, 0.6f);
        cf::CfGameManager::createFollowCamera(0, 0, 0);
    }
    if (isStateTimeReached(0.8333334f)) {
        {
            CfEnumListHolder vdlist;
            vdlist.get()->startEnumObjects(0x328, 0x1);
            u32 i = 0;
            while (i < vdlist.get()->mObjList.mCount) {
                cf::CfObjectModel* obj = dynamic_cast<cf::CfObjectModel*>(vdlist.get()->getObjectAt(i));
                if (obj == 0) {
                    this->teardownVisionFx(1);
                    return;
                }
                u32 id = obj->mObjectId;
                if (sub->mActorId != id && sub->mTargetId != id) {
                    obj->setMono(1);
                }
                i++;
            }
        }
        if (CTaskEnvironment::getInstance() != 0) {
            CTaskEnvironment* env = CTaskEnvironment::getInstance();
            env->mMonochrome = 1;
        }
        this->createVisionEffect(1);
        cf::CfSoundMan::applyFxSendAll(0, 0x2, 0.5f);
        cf::CfSoundMan::applyFxSendAll(1, 0x0, 0.5f);
        cf::CCharVoiceMan::releaseVoices(1);
        setState(&CVision::resumeVisionFromFader);
    }
    if (actor->isDead() != 0 ||
        target->isDead() != 0) {
        this->checkVisionCallbackState();
    }
}



void CVision::runVisionIdleWindows() {
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        this->createVisionEffect(3);
        mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
        CTaskGame::playVoice(1, 0x130, 0.9f, (u32)mem, 2, 1);
    }
    if (isStateTimeReached(0.5f)) {
        cf::CfGameManager::createFollowCamera(0, 0, 0);
        cf::CfCamFollow::pushStateToActive(0);
    }
    if (isStateTimeReached(3.0f)) {
        this->teardownVisionFx(0);
    }
}



void CVision::resumeVisionFromFader() {
    CVisionSub* sub = getActiveSub();
    if (sub == 0) {
        this->teardownVisionFx(1);
        return;
    }
    cf::CfObjectActor* actor = getObjectActor(findObjectById(sub->mActorId));
    cf::CfObjectActor* target = getObjectActor(findObjectById(sub->mTargetId));
    if (actor == 0 || target == 0) {
        this->teardownVisionFx(1);
        return;
    }
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        // Resume callback clear: restore the sub fader, play a sound.
        if (sub->mFlags & 0x20000) {
            sub->mArts->mCastLeft = 4.0f;
        } else {
            sub->mArts->mCastLeft = 2.0f;
        }
        if (sub->mFlags & 0x20000) {
            cf::CfGameManager::createPlayerCamera(0x26, 0);
        }
        cf::CfSoundMan::playActorSound(0, 0x1bf, 0, 0, 0.6f);
    }
    if (isStateTimeReached(0.0f)) {
        actor->setActSpeed(1.0f);
        if (sub->mFlags & 0x20000) {
            actor->setActBranch(1);
            actor->startAct(0x11, 1, -1, 1);
        } else {
            actor->startAct(0x1, 1, -1, 1);
        }
        actor->dispatchItemLoad(0x4000);
        if (actor != target) {
            target->setActSpeed(1.0f);
            target->startAct(0x1, 1, -1, 1);
            target->dispatchItemLoad(0x4000);
            target->ring.mFlags |= 0x2;
        }
        if (target->mKindFlags & cf::CfObject::KIND_PC) {
            if (isFusionHpLagging(target)) {
                this->teardownVisionFx(1);
            }
        }
    }
    if (isStateTimeReached(0.33333334f)) {
        CMenuVision::driveUpdate(1);
    }
    f32 f = actor->readActionScale();
    if (f == 0.0f) {
        setState(&CVision::checkSecondFusionVision);
    }
}



void CVision::checkSecondFusionVision() {
    CVisionSub* sub = getActiveSub();
    cf::CfObjectActor* target = getObjectActor(findObjectById(sub->mTargetId));
    if (target->mKindFlags & cf::CfObject::KIND_PC) {
        if (isFusionHpLagging(target)) {
            this->teardownVisionFx(1);
        }
    }
    if (isStateTimeReached(0.16666667f)) {
        CBattleManager::getInstance()->refreshBattleActors(0.0f, 0x24);
    }
    if (isStateTimeReached(0.16666667f)) {
        CMenuVision::driveUpdate(2);
    }
    if (isStateTimeReached(0.5f)) {
        setState(&CVision::showSecondFusionVision);
    }
}



void CVision::showSecondFusionVision() {
    if (isStateTimeReached(0.33333334f)) {
        CMenuVision::driveUpdate(4);
    }
    if (isStateTimeReached(1.3333334f)) {
        setState(&CVision::runVisionTierWindows);
    }
}



void CVision::runVisionTierWindows() {
    if (isStateTimeReached(0.0f)) {
        cf::CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x10);
        cf::CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x24);
    }
    if (isStateTimeReached(10.0f)) {
        this->checkVisionCallbackState();
    }
}



// Reports a hit of `obj` on `other`. While the vision plays the attack it adds the move to those of the vision; when
// the attack was already under way it ends the vision.
void CVision::matchVisionModelCallback(cf::CfObjectActor* obj, cf::CfObjectActor* other) {
    StateFunc state = mState;
    if (!state) {
        return;
    }
    CVisionSub* sub = getActiveSub();
    cf::CfObjectActor* fu = getObjectActor(findObjectById(sub->mActorId));
    if (fu == 0) {
        this->teardownVisionFx(1);
        return;
    }
    if (obj != fu) {
        return;
    }

    // Only the two FX states install the item blocks; the poll state
    // releases the slot instead.
    if (isState(&CVision::runVisionTierWindows) || isState(&CVision::gateVisionByFusionParam)) {
        // FX-install path: pull the item block and the mid block from `obj`.
        cf::CActorMove* src = obj->getMove();
        int slot = obj->getMoveIndex();
        sub->mMoves[slot] = *src;
        if (obj->getMoveIndex() == 0) {
            sub->mMove = *obj->getMove();
            cf::CActorMove& base = sub->mMove;
            if (base.getRoundedDamage() <= 0) {
                base.mDamage = 0.0f;
            }
        } else {
            cf::CActorMove* d = obj->getMove();
            if (d->mFlags[0].flags & 0x80000000) {
                sub->mMove.mFlags[0].flags |= d->mFlags[0].flags;
            } else {
                sub->mMove.mFlags[1].flags |= d->mFlags[0].flags;
            }
        }
        if (obj->getMoveIndex() > 0 &&
            obj->getMove()->getRoundedDamage() > 0) {
            sub->mMove.mDamage += obj->getMove()->getRoundedDamage();
        }
        if (other->isDead() != 0 || (obj->getMove()->mFlags[1].flags & 0x1000)) {
            sub->mFlags |= 0x400;
        }

        // Install the +0x78 identity callback with the fader fields.
        setState(&CVision::gateVisionByFusionParam);
    } else if (isState(&CVision::pollVisionSlots)) {
        sub->reset();
    } else if (isState(&CVision::driveSubVisionFx)) {
    }
}



void CVision::gateVisionByFusionParam() {
    CVisionSub* sub = getActiveSub();
    cf::CfObjectActor* p = getObjectActor(findObjectById(sub->mActorId));
    if (p == 0) {
        teardownVisionFx(1);
        return;
    }
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        p->ring.mFlags |= 0x2;
    }
    cf::CActorMove* a = p->getSelectedMove();
    cf::CAttackParam* prm = a->mArts;
    u8 byte = prm->mDmgTime;
    s32 result = p->getMoveIndex();
    // Whether all hits of the art are done.
    int changed = byte <= result;

    if (isStateTimeReached(0.0f)) {
        if (changed) {
            CBattleManager::getInstance()->CBattleMan_SetTimers(0.25f, 0.415f, 8);
        }
    }
    if (isStateTimeReached(0.0f)) {
        CMenuVision::driveUpdate(8);
    }
    if (isStateTimeReached(0.415f)) {
        if (changed) {
            CBattleManager::getInstance()->refreshBattleActors(0.0f, 3);
        }
    }
    if (isStateTimeReached(0.415f)) {
        // Without the flag, bail out early unless vt2BC says otherwise.
        if (!changed) {
            if (((cf::CActorParam*)p)->isDead() == 0) {
                return;
            }
        }
        setState(&CVision::forwardVisionShowRequests);
    }
}



// Sets how long the vision gives the party: 8 seconds, 12 for arts of type 1, more by status effect 0x6C.
void CVision::forwardVisionShowRequests() {
    CVisionSub* sub = getActiveSub();
    int i;
    CActorParam* p;
    if (isStateTimeReached(0.0f)) {
        f32 scl = 8.0f;
        if (sub->getArts() != 0) {
            if (sub->getArts()->getArtsType() == 1) {
                scl = 12.0f;
            }
        }
        // Each party member's status-table bonus (id 0x6C) widens the range.
        for (i = 0; i < 3; i++) {
            p = static_cast<CActorParam*>(getObjectActor(cf::CfGameManager::getPlayer(i)));
            if (p != 0 && p->getStatusTable() != 0) {
                s32 out;
                if (p->getStatusTable()->GetSum(0x6c, &out) != 0) {
                    scl += out;
                }
            }
        }
        if (sub->mFlags & 0x20000) {
            scl = sub->mArts->mCast;
        }
        if (CBattleManager::getInstance()->CheckUnk84Flag(0x400) != 0) {
            scl = 4.0f;
        }
        if (CBattleManager::getInstance()->CheckUnk84Flag(0x800) != 0) {
            scl = 300.0f;
        }
        sub->mTimeMax = scl;
        CMenuVision::driveUpdate(0x10);
    }
    if (isStateTimeReached(0.33333334f)) {
        setState(&CVision::runVisionResetWindows);
    }
}




void CVision::runVisionResetWindows() {
    if (isStateTimeReached(0.0f)) {
        this->createVisionEffect(2);
        cf::CfSoundMan::stopSlotByMode(0, 0x1bf, 0);
        cf::CfSoundMan::playActorSound(0, 0x1c0, 0, 0, 0.6f);
    }
    if (isStateTimeReached(0.33333334f)) {
        {
            CfEnumListHolder vdlist;
            vdlist.get()->startEnumObjects(0x328, 0);
            // Flag every matching player object; bail out with teardownVisionFx(1) if the
            // cast fails mid-iteration.
            u32 i = 0;
            while (i < vdlist.get()->mObjList.mCount) {
                cf::CfObjectModel* obj = dynamic_cast<cf::CfObjectModel*>(vdlist.get()->getObjectAt(i));
                if (obj == 0) {
                    this->teardownVisionFx(1);
                    return;
                }
                obj->setMono(0);
                i++;
            }
        }
        if (CTaskEnvironment::getInstance() != 0) {
            CTaskEnvironment* env = CTaskEnvironment::getInstance();
            env->mMonochrome = 0;
        }
        this->driveVisionFxUpdates();
        this->clearVisionEffect(1);
        cf::CfGameManager::createFollowCamera(0, 0, 0);
        cf::CfCamFollow::pushStateToActive(0);
    }
    if (isStateTimeReached(0.6666667f)) {
        setState(&CVision::evalVisionTrigger);
    }
}



void CVision::evalVisionTrigger() {
    CVisionSub* sub = getActiveSub();
    cf::CfObjectActor* fr = getObjectActor(findObjectById(sub->mActorId));
    cf::CfObjectActor* fr2 = getObjectActor(findObjectById(sub->mTargetId));
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        fr->clearHoldFlags();
    }
    if (isStateTimeReached(0.0f)) {
        CBattleManager::getInstance()->refreshBattleActors(0.0f, 0x3);
    }
    if (isStateTimeReached(0.0f)) {
        CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x13);
        fr->ring.mFlags &= 0xFFFD;
        fr->mObjectState->clearStateFlags8(0x4000);
        if (fr != fr2) {
            fr2->ring.mFlags &= 0xFFFD;
            fr2->mObjectState->clearStateFlags8(0x4000);
        }
        sub->mArts->mCastLeft = sub->getTimeLeft();
        this->checkVisionCallbackState();
    }
}





// Updates the visions of all slots.
void CVision::pollVisionSlots() {
    if (CBattleManager::getInstance() &&
        &CBattleManager::getInstance()->mVision) {
        CBattleManager::getInstance()->mVision.manageVisionSlotFx(0, 0);
    }
}



// The enemy carries out the attack that was foreseen: on the first frame it starts the action again and queues the
// tiles, 2.5 seconds later the battle goes on.
void CVision::driveSubVisionFx() {
    CVisionSub* sub = getActiveSub();
    if (sub == 0) {
        return;
    }
    cf::CfObjectActor* fu = getObjectActor(findObjectById(sub->mActorId));
    if (fu == 0) {
        this->teardownVisionFx(1);
        return;
    }

    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        // Setup path: begin driving the FX on the fusion parameter block.
        CBattleManager::getInstance()->refreshBattleActors(0.0f, 0x13);
        sub->mFlags |= 0x100000;
        fu->rebootAction();
        cf::CAIActionSlot p;
        cf::CAttackParam* src = sub->mArts;
        if (src != 0) {
            u8 id = src->mIdx;
            p.entry.mType = cf::CAIActionEntry::AI_ACTION_TYPE_90;
            p.mArtsSlot = id;
            p.mDelay = 0.0f;
            p.entry.flags = 0;
            p.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
        } else {
            p.entry.mType = cf::CAIActionEntry::AI_ACTION_TYPE_13;
            p.mArtsSlot = -1;
            p.mDelay = 0.0f;
            p.entry.flags = 0;
            p.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
        }
        fu->ringPrepend(&p);
        fu->startAct(1, 0, -1, 1);
        if (fu->fetchAction(&p) == 0) {
            fu->clearHoldFlags();
            CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x13);
            setState(&CVision::pollVisionSlots);
            return;
        }

        // Program the battle object from the filled-in parameter block.
        fu->getMove()->mTargetId = p.mTargetId;
        fu->getMove()->mArts = p.mArts;
        fu->getMove()->mFlags[1].flags &= ~0xC00u;
        if (p.mArts->mFlags & 0x80000000) {
            fu->getMove()->mFlags[1].flags |= 0x40000000 | 0x800;
        } else {
            fu->getMove()->mFlags[1].flags |= 0x40000000 | 0x400;
        }
        sub->mTargetId = p.mTargetId;
        sub->mArts = p.mArts;

        fu->clearHoldFlags();
        f32 outC;
        s32 out8;
        CBattleManager::getInstance()->previewBattleDamage(sub, fu, &outC, &out8);
        sub->mTimeMax = 0.0f;

        // Queue FX events on the vision ring at step-increasing times; event 1
        // is skipped while slot 1 is still animating.
        f32 t = 0.5f;
        if (CMenuVision::isSlotAnimating(1) == 0) {
            this->mTileTimers.push_back(CVisionTileTimer(1, t, 0));
            t += 0.5f;
        }
        this->mTileTimers.push_back(CVisionTileTimer(2, t, 0));
        t += 0.5f;
        this->mTileTimers.push_back(CVisionTileTimer(3, t, 0));
        t += 0.5f;
        this->mTileTimers.push_back(CVisionTileTimer(4, t, 0));
        t += 0.5f;
        this->mTileTimers.push_back(CVisionTileTimer(5, t, 0));
    }

    // Release window check shared by the baseline path and post-setup.
    if (isStateTimeReached(2.5f)) {
        CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x13);
        setState(&CVision::pollVisionSlots);
    }
}



// Lets the enemy of the vision act at once when it has one of the statuses 0x113 to 0x115. Returns 1 when it does.
int CVision::installVisionStateCallback(cf::CfObjectActor* obj) {
    if (!mState) {
        return 0;
    }
    if ((obj->mKindFlags & cf::CfObject::KIND_ENE) == 0) {
        return 0;
    }
    CVisionSub* sub = getActiveSub();
    if (sub == 0) {
        return 0;
    }
    if (obj->mObjectId != sub->mActorId) {
        return 0;
    }
    if (obj->isStatusActive(0x113) == 0 &&
        obj->isStatusActive(0x114) == 0 &&
        obj->isStatusActive(0x115) == 0) {
        return 0;
    }
    if ((sub->mFlags & 0x4000) == 0) {
        return 0;
    }
    setState(&CVision::driveSubVisionFx);
    return 1;
}



// Shows a vision of the move `move` that `obj` is about to make, when it is dangerous enough and nothing forbids one.
// Returns 1 when it starts.
int CVision::tryEngageVisionCutscene(cf::CfObjectActor* obj, cf::CActorMove* move) {
    if ((obj->mKindFlags & cf::CfObject::KIND_ENE) == 0) {
        return 0;
    }
    if (obj->isDead() != 0) {
        return 0;
    }
    if (CActParamAnim::getAnimGate() != 0) {
        return 0;
    }
    if (CBattleManager::getInstance()->isChainActive()) {
        return 0;
    }
    if (CBattleManager::getInstance()->mChainState.mState != 0) {
        return 0;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x40000) ||
        cf::CfGameManager::getInstance()->getE24Bit22()) {
        return 0;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x200) != 0) {
        return 0;
    }
    if (CBattleManager::getInstance()->CheckUnk84Flag(0x200) != 0) {
        return 0;
    }
    if (CMenuGetItemMulti::isActive() != 0) {
        return 0;
    }

    // Busy gate: a running state other than the two vision handlers blocks.
    StateFunc state = mState;
    if (state) {
        bool busy = !isState(&CVision::pollVisionSlots) && !isState(&CVision::driveSubVisionFx);
        if (busy) {
            return 0;
        }
    }

    // Target actor (move record id) and the selected arts.
    cf::CAttackParam* arts = move->mArts;
    cf::CfObjectActor* target = getObjectActor(findObjectById(move->mTargetId));
    if (target == NULL || arts == NULL) {
        return 0;
    }
    cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(0));
    if (player == NULL) {
        return 0;
    }
    if (player->isDead() != 0) {
        return 0;
    }

    int engage = 0;
    if (CBattleManager::getInstance()->CheckUnk84Flag(0x100) == 0) {
        // Movie/dialogue mode gates: the vision tutorial was shown and the
        // current event must be an accepted type (or the damage preview failed).
        bool bitClear = getGameFlag(FLAG_TUTORIAL_VISION) == 0;
        if (bitClear) {
            return 0;
        }
        u32 mode = getGameFlag(FLAG_SCENARIO);
        int type;
        int index;
        s32 ok = cf::CtrlObjectParamWork::getSlots()->findTypeIndex(1, &type, &index);
        if (ok == 0 && (int)mode != 0x166) {
            return 0;
        }
        if (cf::CtrlObjectParamWork::getCharEntry(1)->getRowColumnByte() != 0) {
            return 0;
        }
        if ((int)mode <= 0x1f) {
            return 0;
        }
        if ((int)mode > 0x16a && (int)mode < 0x178) {
            return 0;
        }
    } else {
        if (!arts->mAtkType == true) {
            return 0;
        }
    }

    // Cancel while the target's remaining-HP delta falls below the threshold.
    if (target->mKindFlags & cf::CfObject::KIND_PC) {
        if (isFusionHpLagging(target)) {
            return 0;
        }
    }

    // Forced arts, a forced battle mode, or the active vision slot already
    // holding this model id.
    if ((arts->mFlags & 0x1000) || CBattleManager::getInstance()->CheckUnk84Flag(0x100) ||
        (getActiveSub() && getActiveSub()->isOwner(obj->mObjectId))) {
        engage = 1;
    }

    // Damage timing: engage when incoming damage would exceed max HP or drop
    // the HP fraction below the 0.15f threshold.
    if (obj != target) {
        f32 total = 0.0f;
        u32 hits = 0;
        cf::CBattleManager::getInstance()->preCalcTotalDamage(obj, &total, &hits);
        if (hits != 0 && total > 0.0f) {
            f32 hpMax = target->getHp();
            if (total >= hpMax) {
                engage = 1;
            }
            f32 hpDen = target->getMaxHp();
            f32 hpCur = target->getHp();
            f32 frac = (hpCur - total) / hpDen;
            if (frac <= 0.15f) {
                engage = 1;
            }
        }
    }
    if (engage != 0) {
        if (this->setupVisionEngagement(obj, target) == 0) {
            return 0;
        }
    }
    return 1;
}

int CVision::setupVisionEngagement(cf::CfObjectActor* obj, cf::CfObjectActor* obj2) {
    if (obj == 0) {
        this->teardownVisionFx(1);
        return 0;
    }
    CAttackParam* eff = obj->trailer.mArts;
    if (eff == 0) {
        this->teardownVisionFx(1);
        return 0;
    }
    // Active vision slot (or none): if one exists it must either be fading
    // out (0x8000) or already own this model id.
    CVisionSub* sub = getActiveSub();
    if (sub != 0) {
        if (eff->mFlags & 0x8000) {
            this->checkVisionCallbackState();
        } else if (!sub->isOwner(obj->mObjectId)) {
            return 0;
        }
    }
    if (sub == 0) {
        // Claim a free slot. A slot already holding this id cancels instead.
        u32 id = obj->getObjectId();
        CVisionSub* dup = id == 0 ? 0 : this->findSub(id);
        if (dup != 0) {
            sub = 0;
        } else {
            sub = this->findSub(0);
        }
    }
    if (sub == 0) {
        return 0;
    }
    // Remaining-vision ratio; zero denominator means the full default.
    if (0.0f == getVisionFaderRate(eff)) {
        return 0;
    }
    sub->reset();
    sub->mActorId = obj->mObjectId;
    sub->mTargetId = obj2->mObjectId;
    sub->mArts = eff;
    if (eff->mFlags & 0x8000) {
        sub->mFlags |= 0x20000;
        setGameFlag(0x30e3, 0);
        CFlagBuffer::build(0x375)->forget();
    }
    if (obj->mKindFlags & cf::CfObject::KIND_ENE) {
        u16 h = obj->mDataIndex;
        if (h == 0x967 || h == 0x96b || h == 0x96c || h == 0x969) {
            sub->mFlags |= 0x40000;
        }
    }
    eff->mCastLeft = eff->mCast;
    obj->saveToVision(&this->mSlots[0]);
    if (obj2 != 0 && obj != obj2) {
        obj2->saveToVision(&this->mSlots[1]);
    }
    // Clear the engaged flag on every other battle actor and refresh its
    // per-slot vision parameter block.
    {
        CfEnumListHolder vdlist;
        vdlist.get()->startEnumObjects(0x20, 0);
        for (u32 i = 0; i < vdlist.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* actor = dynamic_cast<cf::CfObjectActor*>(vdlist.get()->getObjectAt(i));
            if (actor != obj && actor != obj2) {
                actor->ring.mFlags &= ~0x8u;
                actor->saveToVision(&this->mSlots[i + 2]);
            }
        }
    }
    eff->mCastLeft = 10.0f;
    this->mTime = 0.0f;
    this->mPrevTime = 0.0f;
    visionSharedStateFlags |= 0x1;
    gmGameFlags |= 0x04000000;
    cf::CCharVoiceMan::pushFreshSoundNode(obj, obj2);
    // Install the fade-in / fade-out resume callback depending on the
    // auto-vision flag captured above.
    if (sub->mFlags & 0x40000) {
        setState(&CVision::manageVisionPlayerCallbacks);
    } else {
        setState(&CVision::openVisionPairEngage);
    }
    return 1;
}



// Ends the state: after the last one the time to change the vision begins and TP are given by status effect 0x39,
// before that the vision is broken off.
void CVision::checkVisionCallbackState() {
    if (!isState(&CVision::evalVisionTrigger)) {
        if (!isState(&CVision::pollVisionSlots)) {
            this->teardownVisionFx(1);
        } else {
            this->teardownVisionFx(0);
        }
        return;
    }
    // 0x114 entry matched: clear the vision field.
    this->mTime = 0.0f;
    // Clear the two global state bytes/words (bit-range masks).
    u8 da0 = visionSharedStateFlags;
    visionSharedStateFlags = da0 & 0xFE;
    u32 e24 = gmGameFlags;
    gmGameFlags = e24 & 0xFBFFFFFF;
    CVisionSub* sub = getActiveSub();
    if (sub->mFlags & 0x20000) {
        setGameFlag(0x30e3, 1);
    }
    // Per-player: refill the arts gauge from the status-table sum.
    int i = 0;
    do {
        CActorParam* p = static_cast<CActorParam*>(getObjectActor(cf::CfGameManager::getPlayer(i)));
        if (p != 0 && p->getStatusTable() != 0) {
            s32 out;
            if (p->getStatusTable()->GetSum(0x39, &out) != 0) {
                p->addTp(out);
            }
        }
        i++;
    } while (i < 3);
    setState(&CVision::pollVisionSlots);
}



// Puts all actors back to the state that was recorded in mSlots, gives the foreseen moves to the attacker and removes
// the effects that the vision played.
void CVision::driveVisionFxUpdates() {
    CVisionSub* sub = getActiveSub();
    cf::CfObjectActor* visionActor = getObjectActor(findObjectById(sub->mActorId));
    cf::CfObjectActor* target = getObjectActor(findObjectById(sub->mTargetId));
    if (visionActor == 0) {
        this->teardownVisionFx(1);
        return;
    }
    if (target == 0) {
        this->teardownVisionFx(1);
        return;
    }
    visionActor->clearEntriesByMask(0x10);
    visionActor->restoreFromVision(&this->mSlots[0]);
    if (target != 0 && visionActor != target) {
        target->clearEntriesByMask(0x10);
        target->restoreFromVision(&this->mSlots[1]);
        target->requestItemLoad(0x40);
    }

    {
        CfEnumListHolder vdlist;
        vdlist.get()->startEnumObjects(0x20, 0);
        for (u32 i = 0; i < vdlist.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* obj = dynamic_cast<cf::CfObjectActor*>(vdlist.get()->getObjectAt(i));
            if (obj == visionActor || obj == target) {
                continue;
            }
            obj->restoreFromVision(&this->mSlots[i + 2]);
            obj->requestItemLoad(0x40);
        }
    }
    CBattleManager::getInstance()->refreshBattleActors(0.0f, 3);

    // Push the five sub-item blocks onto the fusion, then copy the first
    // block back into the fusion's own second block.
    cf::CActorMove* src = sub->mMoves;
    int n = 0;
    do {
        *visionActor->getMoveAt(n) = *src;
        n++;
        src++;
    } while (n < 5);
    *visionActor->getSelectedMove() = *visionActor->getMoveAt(0);
    if (visionActor != target) {
        visionActor->addHate(target, 0.0f, 2500.0f, 0.0f);
    }
    sub->mArts->mCastLeft = 3.0f;
    cf::CfSoundMan::clearFxEffect(0, 0);
    cf::CfSoundMan::clearFxEffect(1, 0);
    cf::CCharVoiceMan::releaseVoices(0);

    // Enumerate the 0x8000000-tagged list; raise a state flag on every
    // actor whose battle-state id lies outside both vision effect id ranges
    // [0xa1,0xa4] and [0xb8,0xb8] (visionEffectClassTable).
    CfEnumListHolder vdlist2;
    vdlist2.get()->startEnumObjects(0x80000, 0);
    for (u32 i = 0; i < vdlist2.get()->mObjList.mCount; i++) {
        cf::CfObjectEff* obj = dynamic_cast<cf::CfObjectEff*>(vdlist2.get()->getObjectAt(i));
        if (obj == 0) {
            this->teardownVisionFx(1);
            return;
        }
        if (obj->testEffectFlags(2)) {
            int id = obj->mDataIndex;
            if ((id < 0xa1 || 0xa4 < id) && (id < 0xb8 || 0xb8 < id)) {
                obj->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
            }
        }
    }
}



void CVision::teardownVisionFx(int releaseFx) {
    CVisionSub* sub = getActiveSub();
    CfEnumListHolder vdlist;
    vdlist.get()->startEnumObjects(0x328, 0);
    for (u32 i = 0; i < vdlist.get()->mObjList.mCount; i++) {
        cf::CfObjectModel* obj = dynamic_cast<cf::CfObjectModel*>(vdlist.get()->getObjectAt(i));
        if (obj == 0) {
            this->teardownVisionFx(1);
            return;
        }
        obj->setMono(0);
    }
    if (CTaskEnvironment::getInstance() != 0) {
        CTaskEnvironment* env = CTaskEnvironment::getInstance();
        env->mMonochrome = 0;
    }
    this->clearVisionEffect(1);
    if (releaseFx != 0) {
        cf::CfGameManager::createFollowCamera(1, 0, 0);
        cf::CfCamFollow::pushStateToActive(0);
    }
    CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x13);
    CMenuVision::resetSlots(0);
    if (sub != 0) {
        cf::CfObjectActor* visionActor = getObjectActor(findObjectById(sub->mActorId));
        cf::CfObjectActor* target = getObjectActor(findObjectById(sub->mTargetId));
        if (visionActor != 0) {
            visionActor->ring.mFlags &= 0xFFFD;
            visionActor->mObjectState->clearStateFlags8(0x4000);
        }
        if (target != 0) {
            target->ring.mFlags &= 0xFFFD;
            target->mObjectState->clearStateFlags8(0x4000);
        }
        sub->reset();
    }
    vdlist.get()->startEnumObjects(0x20, 0);
    for (u32 i = 0; i < vdlist.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* actor = dynamic_cast<cf::CfObjectActor*>(vdlist.get()->getObjectAt(i));
        actor->ring.mFlags &= 0xFFFD;
        actor->mObjectState->clearStateFlags8(0x4000);
    }
    this->mTime = 0.0f;
    cf::CfSoundMan::clearFxEffect(0, 0);
    cf::CfSoundMan::clearFxEffect(1, 0);
    cf::CCharVoiceMan::releaseVoices(0);
    visionSharedStateFlags &= ~1;
    gmGameFlags &= ~0x04000000;
    setState(NULL);
}



cf::CVisionSub* cf::CVision::getActiveSub() {
    if (sub[0].mActorId == 0) {
        return 0;
    }
    return &sub[0];
}



// Creates the effect of a slot (0 to 3), unless it has one.
void CVision::createVisionEffect(int index) {
    // The address is computed by hand; &mEffects[index] changes the code.
    u32 addr = (u32)index * 4;
    CfObjectEff** slot =
        (CfObjectEff**)(addr + (u32)this->mEffects);
    if (*slot != 0) {
        return;
    }
    CfObjectEff* eff =
        static_cast<CfObjectEff*>(CTaskGameEff::bindIndexedEffect(visionEffectClassTable[index].mFirst, 0));
    *slot = eff;
    if (eff != 0) {
        eff->mListener = this;
    }
}



void CVision::clearVisionEffect(int index) {
    if (this->mEffects[index] != 0) {
        this->mEffects[index]->mListener = 0;
        this->mEffects[index]->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
    }
    this->mEffects[index] = 0;
}



void CVision::clearAllVisionEffects() {
    for (int i = 0; i < 4; i++) {
        if (this->mEffects[i] != 0) {
            this->mEffects[i]->mListener = 0;
            this->mEffects[i]->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
        }
        this->mEffects[i] = 0;
    }
}



// Forgets an effect.
void CVision::detachVisionEffect(CfObjectEff* value) {
    for (int i = 0; i < 4; i++) {
        if (this->mEffects[i] == value) {
            this->mEffects[i] = 0;
            return;
        }
    }
}



// Changes the vision by one of five degrees; each includes the lower ones: 1 the attacker or its target went down
// (status 0x10), 2 other damage or statuses, 3 another target, 4 the attacker is stopped, 5 it is dead. 0 does nothing
// but clear. Sets the flags of the tiles, queues their turning, raises the tension of the party and lets a character
// comment on it.
void CVision::routeVisionSlotFx(CVisionSub* slot, int mode, int voiceEnabled, cf::CfObjectActor* voiceActor) {
    cf::CfObjectActor* fu = getObjectActor(findObjectById(slot->mActorId));
    getObjectActor(findObjectById(slot->mTargetId));
    if (fu == 0) {
        teardownVisionFx(1);
        return;
    }
    int engaged = 0;
    int stage = 0;
    // Tier gate: modes 1-3 refuse to re-engage while their flag bit is set.
    switch (mode) {
    case 1:
        if (slot->mFlags & 0x8) return;
        break;
    case 2:
        if (slot->mFlags & 0x4) return;
        break;
    case 3:
        if (slot->mFlags & 0x40) return;
        break;
    }
    if (mode != 0) {
        mTileTimers.clear();
    }
    if (mode != 0) {
        CfEnumListHolder vdlist;
        vdlist.get()->startEnumObjects(0x20, 0);
        for (u32 i = 0; i < vdlist.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* obj = getObjectActor(vdlist.get()->getObjectAt(i));
            if (obj->getTensionLevel() == 3) {
                obj->setTensionLevel(4);
            } else if (obj->getTensionLevel() == 0) {
                obj->setTensionLevel(2);
            }
        }
    }
    if (mode != 0) {
        if (voiceEnabled != 0) {
            cf::CCharVoiceMan::enqueuePendingActionVoice(mode, voiceActor, fu);
        }
        advanceAwardTiers(mode);
    }

    // Per-mode FX routing. Cases fall through; each block sets its flag bit
    // (and clears the bit the next tier owns), lazily engages the gauge once,
    // then pushes a ring entry while mode < 4.
    switch (mode) {
    default:
        return;
    case 5:
        slot->mFlags |= 0x1;
        CMenuVision::restartSlots(1);
        slot->reset();
        CBattleManager::getInstance()->mPartyGauge.addClamped(0);
        CBattleManager::getInstance()->applyTensionEvent(fu, 0, 0x17, 0);
        engaged = 1;
    case 4:
        slot->mFlags = (slot->mFlags | 0x2) & ~0x40;
        CMenuVision::restartSlots(2);
        if (engaged == 0) {
            CBattleManager::getInstance()->mPartyGauge.addClamped(0);
            CBattleManager::getInstance()->applyTensionEvent(fu, 0, 0x18, 0);
            engaged = 1;
        }
    case 3:
        slot->mFlags = (slot->mFlags | 0x4) & ~0x80;
        CMenuVision::restartSlots(4);
        if (engaged == 0) {
            CBattleManager::getInstance()->mPartyGauge.addClamped(0);
            CBattleManager::getInstance()->applyTensionEvent(fu, 0, 0x19, 0);
            engaged = 1;
        }
        if (mode < 4) {
            mTileTimers.push_back(CVisionTileTimer(3, 0.5f * stage + 1.0f, 0));
            stage++;
        }
    case 2:
        slot->mFlags = (slot->mFlags | 0x8) & ~0x100;
        CMenuVision::restartSlots(8);
        // Track the actor's fusion-readiness bit in the tier-2 flag word.
        if (slot->mMove.mFlags[1].flags & 0x1000) {
            slot->mFlags |= 0x400;
        } else {
            slot->mFlags &= ~0x400;
        }
        if (engaged == 0) {
            CBattleManager::getInstance()->mPartyGauge.addClamped(0);
            CBattleManager::getInstance()->applyTensionEvent(fu, 0, 0x1a, 0);
            engaged = 1;
        }
        if (mode < 4) {
            mTileTimers.push_back(CVisionTileTimer(4, 0.5f * stage++ + 1.0f, 0));
        }
    case 1:
        slot->mFlags = ((slot->mFlags | 0x10) & ~0x200) | 0x4000;
        CMenuVision::restartSlots(0x10);
        if (engaged == 0) {
            CBattleManager::getInstance()->mPartyGauge.addClamped(0);
            CBattleManager::getInstance()->applyTensionEvent(fu, 0, 0x1b, 0);
        }
        {
            CBattleManager::getInstance()->CBattleMan_SetTimers(0.1f, 0.5f * mode, 0x13);
        }
        if (mode < 4) {
            mTileTimers.push_back(CVisionTileTimer(5, 0.5f * stage + 1.0f, 0));
        }
    }

    gmPauseFlags |= 0x8;
    if (mode != 5) {
        return;
    }
    // Full-tier engage: fire vf1E8 on the slot and spawn a vision effect for
    // each player whose fusion state passes the CActorParamStatusTable::TestBit probe.
    {
        CVisionArg5 rates;
        CVisionArg5 data = {0.03f, 0.06f, 0.09f, 0.12f, 0.15f};
        for (int i = 0; i < 3; i++) {
            cf::CfObjectActor* pl = getObjectActor(cf::CfGameManager::getPlayer(i));
            if (pl == 0) continue;
            if (pl->getStatusTable() == 0) continue;
            if (pl->getStatusTable()->TestBit(0x8c) == 0) continue;
            rates = data;
            s32 n = (s32)(*(rates.f + mode - 1) * fu->getExp());
            cf::CtrlObjectParamEntry* handle = cf::CtrlObjectParamWork::getCharEntry(pl->mDataIndex);
            handle->giveRewards(n, 0, fu->getLevel(), 0, 0, 1);
        }
    }
}



// Updates the vision after a change of a status of `actor`.
void releaseVisionSlot(cf::CfObjectActor* actor, const cf::CBattleStateEntry* entry) {
    if (CBattleManager::getInstance() &&
        &CBattleManager::getInstance()->mVision) {
        CBattleManager::getInstance()->mVision.manageVisionSlotFx(actor, entry);
    }
}



// With an actor: works out the foreseen damage again and shows what changed. Without: checks each vision for what has
// changed since (attacker dead, stopped, other target).
void CVision::manageVisionSlotFx(cf::CfObjectActor* actor, const cf::CBattleStateEntry* entry) {
    if (actor != 0) {
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) {
            return;
        }
        CVisionSub* bs = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (bs == 0) {
            return;
        }
        if (bs->mFlags & 0x10000) {
            return;
        }
        if (bs->decodeFlagPriority() > 2) {
            return;
        }
        u32 x = actor->mObjectId;
        if (bs->mActorId != x && bs->mTargetId != x) {
            return;
        }
        cf::CfObjectActor* fu = getObjectActor(findObjectById(bs->mActorId));
        if (fu == 0) {
            return;
        }
        if (fu->getMove()->mTargetId != 0) {
            u32 v26 = bs->mStatusIds[0];
            u32 v25 = bs->mStatusIds[1];
            int summed = bs->getVisionDamage();
            f32 outF;
            s32 outI;
            CBattleManager::getInstance()->previewBattleDamage(bs, fu, &outF, &outI);
            if (bs->isDistinctFrom(fu) != 0) {
                return;
            }
            f32 dmg = outF;
            f64 adj = (dmg > 0.0f) ? 0.5 : -0.5;
            int r = (int)(dmg + adj);
            if (summed != r || ((bs->mFlags >> 10) & 1) != ((bs->mMove.mFlags[1].flags >> 12) & 1) ||
                v26 != bs->mStatusIds[0] || v25 != bs->mStatusIds[1]) {
                bool dropped = (int)outF < summed;
                CBattleManager::getInstance()->mVision.routeVisionSlotFx(bs, 2, dropped, 0);
                return;
            }
            if (fu != actor) {
                return;
            }
            if (entry == 0) {
                return;
            }
            if (entry->mId == 0x10) {
                if (actor->isStatusActive(0x10) != 0) {
                    CBattleManager::getInstance()->mVision.routeVisionSlotFx(bs, 1, 1, 0);
                    return;
                }
                if (entry->mTimeLeft > 0.0f) {
                    CBattleManager::getInstance()->mVision.routeVisionSlotFx(bs, 1, 1, 0);
                    return;
                }
            }
        } else if (fu == actor && entry != 0 &&
                   entry->mId == 0x9 &&
                   actor->isStatusActive(0x9) != 0) {
            CBattleManager::getInstance()->mVision.routeVisionSlotFx(bs, 4, 1, 0);
            return;
        }
    } else {
        // No actor: walk the four vision slots.
        f32 outF2;
        s32 outI2;
        CVisionSub* p = &this->sub[0];
        for (int i = 0; i < 4; i++, p++) {
            if (p->mActorId == 0) {
                continue;
            }
            cf::CfObjectActor* obj = getObjectActor(findObjectById(p->mActorId));
            // Second id lookup result is discarded (presence check only).
            getObjectActor(findObjectById(p->mTargetId));
            if (obj == 0 ||
                (obj != 0 &&
                 obj->hasActorStatus(0x802) != 0)) {
                this->teardownVisionFx(1);
                continue;
            }
            if (p->mFlags & 0x10000) {
                // Five independent gates; passing all of them cancels the vision.
                if (obj->hasActorStatus(0x801) == 0) {
                    if (obj->hasActorStatus(0x13) == 0) {
                        if (obj->hasActorStatus(0x12) == 0) {
                            if (obj->hasActorStatus(0x800) == 0) {
                                if (obj->hasActorStatus(0x6) == 0) {
                                    this->teardownVisionFx(1);
                                    continue;
                                }
                            }
                        }
                    }
                }
            }
            if (!p->getRatio()) {
                // Timer expired: re-arm unless a pair of progress bits is half-set
                // (started but not finished) or the effect flag is already up.
                u32 flags = p->mFlags;
                if ((((flags & 1) && !(flags & 0x20)) || ((flags & 2) && !(flags & 0x40)) ||
                     ((flags & 4) && !(flags & 0x80)) || ((flags & 8) && !(flags & 0x100)) ||
                     ((flags & 0x10) && !(flags & 0x200)))) {
                    // fall through to the refresh flow below
                } else {
                    if (!(flags & 0x10000)) {
                        CMenuVision::resetSlots(0);
                        p->mFlags |= 0x10000;
                        if (p->mFlags & 0x20000) {
                            setGameFlag(0x30e3, 0);
                            CFlagBuffer::build(0x375)->forget();
                        }
                    }
                    continue;
                }
            }
            u32 kind = 0;
            if (!(p->mFlags & 1) && obj->isDead() != 0) {
                kind = 5;
            }
            // Each progress bit A pairs with a done bit B: while A is clear (and
            // nothing is selected yet) the stage runs; once both are set they are
            // collapsed back to zero.
            if (!(p->mFlags & 0x2) && kind == 0) {
                // None of these nine states: kind 4.
                if (obj->hasActorStatus(0x806) == 0) {
                    if (obj->hasActorStatus(0x800) == 0) {
                        if (obj->hasActorStatus(0x805) == 0) {
                            if (obj->hasActorStatus(0x18) == 0) {
                                if (obj->hasActorStatus(0x6) == 0) {
                                    if (obj->hasActorStatus(0x801) == 0) {
                                        if (obj->hasActorStatus(0x13) == 0) {
                                            if (obj->hasActorStatus(0x12) == 0) {
                                                if (obj->hasActorStatus(0x19) == 0) {
                                                    kind = 4;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                if (obj->isStatusActive(0xf) != 0 ||
                    obj->isStatusActive(0x9) != 0 ||
                    obj->isStatusActive(0xb) != 0) {
                    kind = 4;
                }
                if (obj->isStatusActive(0xc) != 0 &&
                    (p->getArts() == 0 ||
                     !(p->getArts()->mFlags & 0x80000000))) {
                    kind = 4;
                }
            } else if ((p->mFlags & 0x2) && (p->mFlags & 0x40)) {
                p->mFlags &= ~0x2;
                p->mFlags &= ~0x40;
            }
            if (!(p->mFlags & 0x4) && kind == 0) {
                // Fusion hand-off: run the embedded sub-object's slot-0x4C call
                // and feed the result plus both actors to the battle manager.
                if (p->isDistinctFrom(obj) != 0 && !(p->mFlags & 0x20000)) {
                    kind = 3;
                    p->mTargetId = obj->CObjectParam_getTargetId();
                    CBattleManager::getInstance()->previewBattleDamage(p, obj, &outF2, &outI2);
                }
            } else if ((p->mFlags & 0x4) && (p->mFlags & 0x80)) {
                p->mFlags &= ~0x4;
                p->mFlags &= ~0x80;
            }
            if (!(p->mFlags & 0x8) && kind == 0) {
            } else if ((p->mFlags & 0x8) && (p->mFlags & 0x100)) {
                p->mFlags &= ~0x8;
                p->mFlags &= ~0x100;
            }
            if (!(p->mFlags & 0x10) && kind == 0) {
            } else if ((p->mFlags & 0x10) && (p->mFlags & 0x200)) {
                p->mFlags &= ~0x10;
                p->mFlags &= ~0x200;
            }
            if (kind != 0) {
                routeVisionSlotFx(p, kind, 1, 0);
            }
        }
    }
}



// Forgets an effect that is being deleted.
void CVision::releaseEffect(CfObjectEff* eff) {
    for (int i = 0; i < 4; i++) {
        if (this->mEffects[i] == eff) {
            CfObjectEff* e = this->mEffects[i];
            e->mListener = 0;
            this->mEffects[i] = 0;
            return;
        }
    }
}



void cf::CVision::setEffectScale(u32 active) {
    f32 scl = (active != 0) ? 0.0f : 1.0f;
    for (int i = 0; i < 4; i++) {
        if (mEffects[i] != 0) {
            mEffects[i]->setPlaySpeed(scl);
            if (mEffects[i]->mSchedule != 0) {
                (mEffects[i]->mSchedule)->Update(1.0f);
            }
        }
    }
}
