#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/Award.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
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
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/CtrlWork.hpp"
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
// (createEffect reads the first column).
static const CVisionClassTableEntry visionEffectClassTable[4] = {
    {0xa1, 0xa2}, {0xa3, 0xa4}, {0xb8, 0xb8}, {0xbd, 0xbd}};

// Functions of other files without a header.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CFlagBuffer.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"












// name-guess. Dead-stripped from retail, only inlined. Evidence: its -2.0f opens the pool.
bool isHighAboveFloor(cf::CfObjectActor* actor) {
    cf::CActParamAnimGame* target;
    if (actor == nullptr || (target = actor->mTarget[0]) == nullptr) {
        return true;
    }
    return target->mFloorPos.y - actor->getPosVector()->y < -2.0f;
}

cf::CVision::CVision() {

    this->mTime = 0.0f;
    this->mPrevTime = 0.0f;
    this->mStateTime = 0.0f;
    this->mStateStart = 0.0f;
    this->mChainStarted = 0;
    memset(mEffects, 0, sizeof(mEffects));

    setState(nullptr);
}


cf::CVision::~CVision() {
    clearAllEffects();
}



void cf::CVision::reset() {
    this->mTime = 0.0f;
    this->mPrevTime = 0.0f;
    this->mStateTime = 0.0f;
    this->mStateStart = 0.0f;
    this->mChainStarted = 0;

    this->setState(nullptr);

    this->clearAllEffects();

    for (int i = 0; i < 4; i++) {
        this->sub[i].reset();
    }

    for (int i = 0; i < 8; i++) {
        this->mSlots[i].reset();
    }
}

// name-guess, inlined into setupEngagement, the copy here is stripped. Evidence: its -1.0f stands in the pool in
// front of the 1/30 of driveRingFx.
f32 getVisionFaderRate(CAttackParam* ref) {
    return ref->mCast ? ref->mCastLeft / ref->mCast : -1.0f;
}

// Every frame: turns the tiles whose time is up, then runs the state function and the two clocks of the state. Without
// a vision it only cleans up.
void CVision::driveRingFx() {
    CVisionSub* sub = getActiveSub();
    if (sub == nullptr) {
        if (!mTileTimers.empty()) {
            mTileTimers.clear();
        }
        if (mState) {
            checkCallbackState();
        }
        mChainStarted = 0;
        return;
    }
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_EVENT_STARTED) != 0 ||
        cf::CfGameManager::getInstance()->isEventRunning() != 0) {
        return;
    }
    for (u32 i = 0; i < mTileTimers.size(); i++) {
        CVisionTileTimer& el = mTileTimers[i];
        el.mTimeLeft -= 0.033333335f * gmScene->getFrameDelta();
        if (el.mTimeLeft <= 0.0f) {
            switch (el.mTile) {
            case 1: CMenuVision::driveUpdate(CMenuVision::PICTURE_ATTACKER); sub->mFlags |= cf::CVisionSub::VISION_TILE_1_TURNED; break;
            case 2: CMenuVision::driveUpdate(CMenuVision::PICTURE_ARTS); sub->mFlags |= cf::CVisionSub::VISION_TILE_2_TURNED; break;
            case 3: CMenuVision::driveUpdate(CMenuVision::PICTURE_TARGET); sub->mFlags |= cf::CVisionSub::VISION_TILE_3_TURNED; break;
            case 4: CMenuVision::driveUpdate(CMenuVision::PICTURE_DAMAGE); sub->mFlags |= cf::CVisionSub::VISION_TILE_4_TURNED; break;
            case 5: CMenuVision::driveUpdate(CMenuVision::PICTURE_TIME); sub->mFlags |= cf::CVisionSub::VISION_TILE_5_TURNED; break;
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
        if (isState(&CVision::pollSlots)) {
            if ((int)mPrevTime != (int)mTime) {
                cf::CfSoundMan::playActorSound(0, 0x1c1, 0, 0,
                                               0.6f);
            }
        }
        if (mStateStart != mTime) {
            mStateTime += step;
        }

        if (getActiveSub() == nullptr) {
            for (int pi = 0; pi < 3; pi++) {
                cf::CfObjectActor* p =
                    getObjectActor(
                        cf::CfGameManager::getPlayer(pi));
                if (p != nullptr) {
                    p->ring.mFlags &= ~cf::CAIActionRing::RING_MARKED;
                }
            }
            setState(nullptr);
        }
    }
}



void CVision::openPairEngage() {
    CVisionSub* sub = getActiveSub();
    CActorParam* actor = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mActorId)));
    CActorParam* target = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mTargetId)));
    if (actor == nullptr || target == nullptr) {
        this->teardownFx(1);
        return;
    }
    // Testing mStateTime directly, here and in the states below, changes the code.
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        cf::CfCamFollow::copySavedState(nullptr);
        CBattleManager::getInstance()->resetTimeScale();
    }
    if (isStateTimeReached(0.0f)) {
        CBattleManager::getInstance()->applyTimeScale(0.5f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
            cf::CBattleManager::TIME_SCALE_ACTORS);
    }
    if (isStateTimeReached(0.5f)) {
        CBattleManager::getInstance()->applyTimeScale(0.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
            cf::CBattleManager::TIME_SCALE_ACTORS);
    }
    if (isStateTimeReached(0.5f)) {
        this->createEffect(0);
        cf::CfSoundMan::playActorSound(0, 0x1be, 0, 0, 0.6f);
    }
    if (isStateTimeReached(0.8333334f)) {
        {
            CfEnumListHolder vdlist;
            vdlist.get()->startEnumObjects(cf::CfObjEnumList::ENUM_MAP | cf::CfObjEnumList::ENUM_PC |
                    cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_NPC, 0);
            u32 i = 0;
            while (i < vdlist.get()->mObjList.mCount) {
                cf::CfObjectModel* obj = dynamic_cast<cf::CfObjectModel*>(vdlist.get()->getObjectAt(i));
                if (obj == nullptr) {
                    this->teardownFx(1);
                    return;
                }
                u32 id = obj->mObjectId;
                if (sub->mActorId != id && sub->mTargetId != id) {
                    obj->setMono(1);
                }
                i++;
            }
        }
        if (CTaskEnvironment::getInstance() != nullptr) {
            CTaskEnvironment* env = CTaskEnvironment::getInstance();
            env->mMonochrome = 1;
        }
        this->createEffect(1);
        cf::CfSoundMan::applyFxSendAll(0, 0x2, 0.5f);
        cf::CfSoundMan::applyFxSendAll(1, 0x0, 0.5f);
        cf::CCharVoiceMan::releaseVoices(1);
        setState(&CVision::resumeFromFader);
    }
    if (actor->isDead() != 0 ||
        target->isDead() != 0) {
        this->checkCallbackState();
    }
}



void CVision::managePlayerCallbacks() {
    CVisionSub* sub = getActiveSub();
    if (sub->mFlags & cf::CVisionSub::VISION_ZEAL) {
        CActorParam* actor = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mActorId)));
        CActorParam* target = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mTargetId)));
        if (actor == nullptr || target == nullptr) {
            this->teardownFx(1);
            return;
        }
        bool atBase = mStateTime == 0.0f;
        if (atBase) {
            CBattleManager::getInstance()->applyTimeScale(0.01f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
                cf::CBattleManager::TIME_SCALE_ACTORS);
        }
        if (isStateTimeReached(1.0f)) {
            CUICfManager::queueZealMenu(5, 1.0f);
        }
        if (sub->mFlags & cf::CVisionSub::VISION_ZEAL_DONE) {
            setState(&CVision::openForPairs);
        }
        if (isStateTimeReached(2.0f)) {
            setState(&CVision::runIdleWindows);
        }
        if (actor->isDead() != 0 ||
            target->isDead() != 0) {
            this->checkCallbackState();
        }
    }
}



void CVision::openForPairs() {
    CActorParam* actor = nullptr;
    CActorParam* target = nullptr;
    CVisionSub* sub = getActiveSub();
    actor = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mActorId)));
    target = static_cast<CActorParam*>(getObjectActor(findObjectById(sub->mTargetId)));
    if (actor == nullptr || target == nullptr) {
        this->teardownFx(1);
        return;
    }
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
        CTaskGame::playVoice(1, 0x12f, 0.9f, (u32)mem, 2, 1);
    }
    if (isStateTimeReached(0.0f)) {
        CBattleManager::getInstance()->applyTimeScale(0.5f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
            cf::CBattleManager::TIME_SCALE_ACTORS);
    }
    if (isStateTimeReached(0.5f)) {
        CBattleManager::getInstance()->applyTimeScale(0.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
            cf::CBattleManager::TIME_SCALE_ACTORS);
    }
    if (isStateTimeReached(0.5f)) {
        this->createEffect(0);
        cf::CfSoundMan::playActorSound(0, 0x1be, 0, 0, 0.6f);
        cf::CfGameManager::createFollowCamera(0, 0, 0);
    }
    if (isStateTimeReached(0.8333334f)) {
        {
            CfEnumListHolder vdlist;
            vdlist.get()->startEnumObjects(cf::CfObjEnumList::ENUM_MAP | cf::CfObjEnumList::ENUM_PC |
                    cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_NPC, cf::CfObjEnumList::ENUM_OPT_NOT_READY);
            u32 i = 0;
            while (i < vdlist.get()->mObjList.mCount) {
                cf::CfObjectModel* obj = dynamic_cast<cf::CfObjectModel*>(vdlist.get()->getObjectAt(i));
                if (obj == nullptr) {
                    this->teardownFx(1);
                    return;
                }
                u32 id = obj->mObjectId;
                if (sub->mActorId != id && sub->mTargetId != id) {
                    obj->setMono(1);
                }
                i++;
            }
        }
        if (CTaskEnvironment::getInstance() != nullptr) {
            CTaskEnvironment* env = CTaskEnvironment::getInstance();
            env->mMonochrome = 1;
        }
        this->createEffect(1);
        cf::CfSoundMan::applyFxSendAll(0, 0x2, 0.5f);
        cf::CfSoundMan::applyFxSendAll(1, 0x0, 0.5f);
        cf::CCharVoiceMan::releaseVoices(1);
        setState(&CVision::resumeFromFader);
    }
    if (actor->isDead() != 0 ||
        target->isDead() != 0) {
        this->checkCallbackState();
    }
}



void CVision::runIdleWindows() {
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        this->createEffect(3);
        mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
        CTaskGame::playVoice(1, 0x130, 0.9f, (u32)mem, 2, 1);
    }
    if (isStateTimeReached(0.5f)) {
        cf::CfGameManager::createFollowCamera(0, 0, 0);
        cf::CfCamFollow::pushStateToActive(nullptr);
    }
    if (isStateTimeReached(3.0f)) {
        this->teardownFx(0);
    }
}



void CVision::resumeFromFader() {
    CVisionSub* sub = getActiveSub();
    if (sub == nullptr) {
        this->teardownFx(1);
        return;
    }
    cf::CfObjectActor* actor = getObjectActor(findObjectById(sub->mActorId));
    cf::CfObjectActor* target = getObjectActor(findObjectById(sub->mTargetId));
    if (actor == nullptr || target == nullptr) {
        this->teardownFx(1);
        return;
    }
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        // Resume callback clear: restore the sub fader, play a sound.
        if (sub->mFlags & cf::CVisionSub::VISION_FATAL) {
            sub->mArts->mCastLeft = 4.0f;
        } else {
            sub->mArts->mCastLeft = 2.0f;
        }
        if (sub->mFlags & cf::CVisionSub::VISION_FATAL) {
            cf::CfGameManager::createPlayerCamera(0x26, 0);
        }
        cf::CfSoundMan::playActorSound(0, 0x1bf, 0, 0, 0.6f);
    }
    if (isStateTimeReached(0.0f)) {
        actor->setActSpeed(1.0f);
        if (sub->mFlags & cf::CVisionSub::VISION_FATAL) {
            actor->setActBranch(1);
            actor->startAct(cf::ACTION_CAST, 1, -1, 1);
        } else {
            actor->startAct(cf::ACTION_IDLE, 1, -1, 1);
        }
        actor->setActorStatus(cf::ACTOR_STATE_HELD);
        if (actor != target) {
            target->setActSpeed(1.0f);
            target->startAct(cf::ACTION_IDLE, 1, -1, 1);
            target->setActorStatus(cf::ACTOR_STATE_HELD);
            target->ring.mFlags |= cf::CAIActionRing::RING_STOPPED;
        }
        if (target->mKindFlags & cf::CfObject::KIND_PC) {
            if (isHighAboveFloor(target)) {
                this->teardownFx(1);
            }
        }
    }
    if (isStateTimeReached(0.33333334f)) {
        CMenuVision::driveUpdate(CMenuVision::PICTURE_ATTACKER);
    }
    if (actor->readActionScale() == 0.0f) {
        setState(&CVision::checkSecondFusion);
    }
}



void CVision::checkSecondFusion() {
    CVisionSub* sub = getActiveSub();
    cf::CfObjectActor* target = getObjectActor(findObjectById(sub->mTargetId));
    if (target->mKindFlags & cf::CfObject::KIND_PC) {
        if (isHighAboveFloor(target)) {
            this->teardownFx(1);
        }
    }
    if (isStateTimeReached(0.16666667f)) {
        CBattleManager::getInstance()->applyTimeScale(0.0f, cf::CBattleManager::TIME_SCALE_VISION |
            cf::CBattleManager::TIME_SCALE_VISION_EFFECTS);
    }
    if (isStateTimeReached(0.16666667f)) {
        CMenuVision::driveUpdate(CMenuVision::PICTURE_ARTS);
    }
    if (isStateTimeReached(0.5f)) {
        setState(&CVision::showSecondFusion);
    }
}



void CVision::showSecondFusion() {
    if (isStateTimeReached(0.33333334f)) {
        CMenuVision::driveUpdate(CMenuVision::PICTURE_TARGET);
    }
    if (isStateTimeReached(1.3333334f)) {
        setState(&CVision::runTierWindows);
    }
}



void CVision::runTierWindows() {
    if (isStateTimeReached(0.0f)) {
        cf::CBattleManager::getInstance()->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
        cf::CBattleManager::getInstance()->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_VISION |
            cf::CBattleManager::TIME_SCALE_VISION_EFFECTS);
    }
    if (isStateTimeReached(10.0f)) {
        this->checkCallbackState();
    }
}



// name-guess
// Reports a hit of `obj` on `other`. While the vision plays the attack it adds the move to those of the vision; when
// the attack was already under way it ends the vision.
void CVision::onHit(cf::CfObjectActor* obj, cf::CfObjectActor* other) {
    StateFunc state = mState;
    if (!state) {
        return;
    }
    CVisionSub* sub = getActiveSub();
    cf::CfObjectActor* fu = getObjectActor(findObjectById(sub->mActorId));
    if (fu == nullptr) {
        this->teardownFx(1);
        return;
    }
    if (obj != fu) {
        return;
    }

    // Only the two FX states install the item blocks; the poll state
    // releases the slot instead.
    if (isState(&CVision::runTierWindows) || isState(&CVision::gateByFusionParam)) {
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
            if (d->mFlags[0].flags & cf::CActorMove::RESULT_SET) {
                sub->mMove.mFlags[0].flags |= d->mFlags[0].flags;
            } else {
                sub->mMove.mFlags[1].flags |= d->mFlags[0].flags;
            }
        }
        if (obj->getMoveIndex() > 0 &&
            obj->getMove()->getRoundedDamage() > 0) {
            sub->mMove.mDamage += obj->getMove()->getRoundedDamage();
        }
        if (other->isDead() != 0 || (obj->getMove()->mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED)) {
            sub->mFlags |= cf::CVisionSub::VISION_TARGET_DIES;
        }

        setState(&CVision::gateByFusionParam);
    } else if (isState(&CVision::pollSlots)) {
        sub->reset();
    } else if (isState(&CVision::driveSubVisionFx)) {
    }
}



void CVision::gateByFusionParam() {
    CVisionSub* sub = getActiveSub();
    cf::CfObjectActor* p = getObjectActor(findObjectById(sub->mActorId));
    if (p == nullptr) {
        teardownFx(1);
        return;
    }
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        p->ring.mFlags |= cf::CAIActionRing::RING_STOPPED;
    }
    cf::CActorMove* a = p->getSelectedMove();
    cf::CAttackParam* prm = a->mArts;
    u8 byte = prm->mDmgTime;
    s32 result = p->getMoveIndex();
    // Whether all hits of the art are done.
    int changed = byte <= result;

    if (isStateTimeReached(0.0f)) {
        if (changed) {
            CBattleManager::getInstance()->setTimeScale(0.25f, 0.415f, CBattleManager::TIME_SCALE_SCENE);
        }
    }
    if (isStateTimeReached(0.0f)) {
        CMenuVision::driveUpdate(CMenuVision::PICTURE_DAMAGE);
    }
    if (isStateTimeReached(0.415f)) {
        if (changed) {
            CBattleManager::getInstance()->applyTimeScale(0.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
                cf::CBattleManager::TIME_SCALE_ACTORS);
        }
    }
    if (isStateTimeReached(0.415f)) {
        // Without the flag, bail out early unless vt2BC says otherwise.
        if (!changed) {
            if (p->isDead() == 0) {
                return;
            }
        }
        setState(&CVision::forwardShowRequests);
    }
}



// Sets how long the vision gives the party: 8 seconds, 12 for arts of type 1, more by status effect 0x6C.
void CVision::forwardShowRequests() {
    CVisionSub* sub = getActiveSub();
    if (isStateTimeReached(0.0f)) {
        f32 scl = 8.0f;
        if (sub->getArts() != nullptr) {
            if (sub->getArts()->getArtsType() == 1) {
                scl = 12.0f;
            }
        }
        // Each party member's status-table bonus (id 0x6C) widens the range.
        for (int i = 0; i < 3; i++) {
            CActorParam* p = static_cast<CActorParam*>(getObjectActor(cf::CfGameManager::getPlayer(i)));
            if (p != nullptr && p->getStatusTable() != nullptr) {
                s32 out;
                if (p->getStatusTable()->GetSum(0x6c, &out) != 0) {
                    scl += out;
                }
            }
        }
        if (sub->mFlags & cf::CVisionSub::VISION_FATAL) {
            scl = sub->mArts->mCast;
        }
        if (CBattleManager::getInstance()->checkFlag(cf::CBattleManager::BATTLE_FLAG_VISION_TIME_4) != 0) {
            scl = 4.0f;
        }
        if (CBattleManager::getInstance()->checkFlag(cf::CBattleManager::BATTLE_FLAG_VISION_TIME_300) != 0) {
            scl = 300.0f;
        }
        sub->mTimeMax = scl;
        CMenuVision::driveUpdate(CMenuVision::PICTURE_TIME);
    }
    if (isStateTimeReached(0.33333334f)) {
        setState(&CVision::runResetWindows);
    }
}




void CVision::runResetWindows() {
    if (isStateTimeReached(0.0f)) {
        this->createEffect(2);
        cf::CfSoundMan::stopSlotByMode(0, 0x1bf, 0);
        cf::CfSoundMan::playActorSound(0, 0x1c0, 0, 0, 0.6f);
    }
    if (isStateTimeReached(0.33333334f)) {
        {
            CfEnumListHolder vdlist;
            vdlist.get()->startEnumObjects(cf::CfObjEnumList::ENUM_MAP | cf::CfObjEnumList::ENUM_PC |
                    cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_NPC, 0);
            // Flag every matching player object; bail out with teardownFx(1) if the
            // cast fails mid-iteration.
            u32 i = 0;
            while (i < vdlist.get()->mObjList.mCount) {
                cf::CfObjectModel* obj = dynamic_cast<cf::CfObjectModel*>(vdlist.get()->getObjectAt(i));
                if (obj == nullptr) {
                    this->teardownFx(1);
                    return;
                }
                obj->setMono(0);
                i++;
            }
        }
        if (CTaskEnvironment::getInstance() != nullptr) {
            CTaskEnvironment* env = CTaskEnvironment::getInstance();
            env->mMonochrome = 0;
        }
        this->driveFxUpdates();
        this->clearEffect(1);
        cf::CfGameManager::createFollowCamera(0, 0, 0);
        cf::CfCamFollow::pushStateToActive(nullptr);
    }
    if (isStateTimeReached(0.6666667f)) {
        setState(&CVision::resumeBattle);
    }
}



// The view of the vision has ended: the battle goes on, and both actors are let go. name-guess
void CVision::resumeBattle() {
    CVisionSub* sub = getActiveSub();
    cf::CfObjectActor* fr = getObjectActor(findObjectById(sub->mActorId));
    cf::CfObjectActor* target = getObjectActor(findObjectById(sub->mTargetId));
    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        fr->clearHoldFlags();
    }
    if (isStateTimeReached(0.0f)) {
        CBattleManager::getInstance()->applyTimeScale(0.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
            cf::CBattleManager::TIME_SCALE_ACTORS);
    }
    if (isStateTimeReached(0.0f)) {
        CBattleManager::getInstance()->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
            cf::CBattleManager::TIME_SCALE_ACTORS | cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
        fr->ring.mFlags &= ~cf::CAIActionRing::RING_STOPPED;
        fr->mObjectState->clearObjState(cf::ACTOR_STATE_HELD);
        if (fr != target) {
            target->ring.mFlags &= ~cf::CAIActionRing::RING_STOPPED;
            target->mObjectState->clearObjState(cf::ACTOR_STATE_HELD);
        }
        sub->mArts->mCastLeft = sub->getTimeLeft();
        this->checkCallbackState();
    }
}





// Updates the visions of all slots.
void CVision::pollSlots() {
    if (CBattleManager::getInstance() &&
        &CBattleManager::getInstance()->mVision) {
        CBattleManager::getInstance()->mVision.manageSlotFx(nullptr, nullptr);
    }
}



// The enemy carries out the attack that was foreseen: on the first frame it starts the action again and queues the
// tiles, 2.5 seconds later the battle goes on.
void CVision::driveSubVisionFx() {
    CVisionSub* sub = getActiveSub();
    if (sub == nullptr) {
        return;
    }
    cf::CfObjectActor* fu = getObjectActor(findObjectById(sub->mActorId));
    if (fu == nullptr) {
        this->teardownFx(1);
        return;
    }

    bool atBase = mStateTime == 0.0f;
    if (atBase) {
        // Setup path: begin driving the FX on the fusion parameter block.
        CBattleManager::getInstance()->applyTimeScale(0.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
            cf::CBattleManager::TIME_SCALE_ACTORS | cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
        sub->mFlags |= cf::CVisionSub::VISION_CARRIED_OUT;
        fu->rebootAction();
        cf::CAIActionSlot p;
        cf::CAttackParam* src = sub->mArts;
        if (src != nullptr) {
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
        fu->startAct(cf::ACTION_IDLE, 0, -1, 1);
        if (fu->fetchAction(&p) == 0) {
            fu->clearHoldFlags();
            CBattleManager::getInstance()->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
                cf::CBattleManager::TIME_SCALE_ACTORS | cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
            setState(&CVision::pollSlots);
            return;
        }

        // Program the battle object from the filled-in parameter block.
        fu->getMove()->mTargetId = p.mTargetId;
        fu->getMove()->mArts = p.mArts;
        fu->getMove()->mFlags[1].flags &= ~(cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS);
        if (p.mArts->mFlags & cf::CAttackParam::ARTS_FLAG_TALENT) {
            fu->getMove()->mFlags[1].flags |= cf::CActorMove::MOVE_TALENT_ARTS | cf::CActorMove::MOVE_SET;
        } else {
            fu->getMove()->mFlags[1].flags |= cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_SET;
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
        if (CMenuVision::isSlotAnimating(CMenuVision::PICTURE_ATTACKER) == 0) {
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
        CBattleManager::getInstance()->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
            cf::CBattleManager::TIME_SCALE_ACTORS | cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
        setState(&CVision::pollSlots);
    }
}



// Lets the enemy of the vision act at once when it has one of the statuses 0x113 to 0x115. Returns 1 when it does.
int CVision::installStateCallback(cf::CfObjectActor* obj) {
    if (!mState) {
        return 0;
    }
    if ((obj->mKindFlags & cf::CfObject::KIND_ENE) == 0) {
        return 0;
    }
    CVisionSub* sub = getActiveSub();
    if (sub == nullptr) {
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
    if ((sub->mFlags & cf::CVisionSub::VISION_CHANGED) == 0) {
        return 0;
    }
    setState(&CVision::driveSubVisionFx);
    return 1;
}



// Shows a vision of the move `move` that `obj` is about to make, when it is dangerous enough and nothing forbids one.
// Returns 1 when it starts.
int CVision::tryEngageCutscene(cf::CfObjectActor* obj, cf::CActorMove* move) {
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
    if (CBattleManager::getInstance()->mChainState.mState != cf::CChainState::STATE_IDLE) {
        return 0;
    }
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_EVENT_STARTED) ||
        cf::CfGameManager::getInstance()->isEventRunning()) {
        return 0;
    }
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_GAME_OVER) != 0) {
        return 0;
    }
    if (CBattleManager::getInstance()->checkFlag(cf::CBattleManager::BATTLE_FLAG_NO_VISION) != 0) {
        return 0;
    }
    if (CMenuGetItemMulti::isActive() != 0) {
        return 0;
    }

    // Busy gate: a running state other than the two vision handlers blocks.
    StateFunc state = mState;
    if (state) {
        if (!isState(&CVision::pollSlots) && !isState(&CVision::driveSubVisionFx)) {
            return 0;
        }
    }

    // Target actor (move record id) and the selected arts.
    cf::CAttackParam* arts = move->mArts;
    cf::CfObjectActor* target = getObjectActor(findObjectById(move->mTargetId));
    if (target == nullptr || arts == nullptr) {
        return 0;
    }
    cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(0));
    if (player == nullptr) {
        return 0;
    }
    if (player->isDead() != 0) {
        return 0;
    }

    int engage = 0;
    if (CBattleManager::getInstance()->checkFlag(cf::CBattleManager::BATTLE_FLAG_VISION_ALWAYS) == 0) {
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
        if (cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK)->readWeaponType() != 0) {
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
        if (isHighAboveFloor(target)) {
            return 0;
        }
    }

    // Forced arts, a forced battle mode, or the active vision slot already
    // holding this model id.
    if ((arts->mFlags & cf::CAttackParam::ARTS_FLAG_ALWAYS_FORESEEN) ||
        CBattleManager::getInstance()->checkFlag(cf::CBattleManager::BATTLE_FLAG_VISION_ALWAYS) ||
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
            if ((hpCur - total) / hpDen <= 0.15f) {
                engage = 1;
            }
        }
    }
    if (engage != 0) {
        if (this->setupEngagement(obj, target) == 0) {
            return 0;
        }
    }
    return 1;
}

int CVision::setupEngagement(cf::CfObjectActor* obj, cf::CfObjectActor* obj2) {
    if (obj == nullptr) {
        this->teardownFx(1);
        return 0;
    }
    CAttackParam* eff = obj->trailer.mArts;
    if (eff == nullptr) {
        this->teardownFx(1);
        return 0;
    }
    // A vision that is shown already stays, unless it fades out.
    CVisionSub* sub = getActiveSub();
    if (sub != nullptr) {
        if (eff->mFlags & cf::CAttackParam::ARTS_FLAG_FATAL_VISION) {
            this->checkCallbackState();
        } else if (!sub->isOwner(obj->mObjectId)) {
            return 0;
        }
    }
    if (sub == nullptr) {
        // Claim a free slot. A slot already holding this id cancels instead.
        u32 id = obj->getObjectId();
        CVisionSub* dup = id == 0 ? nullptr : findSub(id);
        if (dup != nullptr) {
            sub = nullptr;
        } else {
            sub = this->findSub(0);
        }
    }
    if (sub == nullptr) {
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
    if (eff->mFlags & cf::CAttackParam::ARTS_FLAG_FATAL_VISION) {
        sub->mFlags |= cf::CVisionSub::VISION_FATAL;
        setGameFlag(0x30e3, 0);
        CFlagBuffer::build(0x375)->forget();
    }
    if (obj->mKindFlags & cf::CfObject::KIND_ENE) {
        u16 h = obj->mDataIndex;
        if (h == 0x967 || h == 0x96b || h == 0x96c || h == 0x969) {
            sub->mFlags |= cf::CVisionSub::VISION_ZEAL;
        }
    }
    eff->mCastLeft = eff->mCast;
    obj->saveToVision(&this->mSlots[0]);
    if (obj2 != nullptr && obj != obj2) {
        obj2->saveToVision(&this->mSlots[1]);
    }
    // Clear the engaged flag on every other battle actor and refresh its
    // per-slot vision parameter block.
    {
        CfEnumListHolder vdlist;
        vdlist.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
        for (u32 i = 0; i < vdlist.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* actor = dynamic_cast<cf::CfObjectActor*>(vdlist.get()->getObjectAt(i));
            if (actor != obj && actor != obj2) {
                actor->ring.mFlags &= ~cf::CAIActionRing::RING_MARKED;
                actor->saveToVision(&this->mSlots[i + 2]);
            }
        }
    }
    eff->mCastLeft = 10.0f;
    this->mTime = 0.0f;
    this->mPrevTime = 0.0f;
    gCfTPlayClockFlags |= PLAY_CLOCK_PAUSED;
    gmGameFlags |= GAME_FLAG_VISION_EVENT;
    cf::CCharVoiceMan::pushFreshSoundNode(obj, obj2);
    // Install the fade-in / fade-out resume callback depending on the
    // auto-vision flag captured above.
    if (sub->mFlags & cf::CVisionSub::VISION_ZEAL) {
        setState(&CVision::managePlayerCallbacks);
    } else {
        setState(&CVision::openPairEngage);
    }
    return 1;
}



// Ends the state: after the last one the time to change the vision begins and TP are given by status effect 0x39,
// before that the vision is broken off.
void CVision::checkCallbackState() {
    if (!isState(&CVision::resumeBattle)) {
        if (!isState(&CVision::pollSlots)) {
            this->teardownFx(1);
        } else {
            this->teardownFx(0);
        }
        return;
    }
    // 0x114 entry matched: clear the vision field.
    this->mTime = 0.0f;
    // Clear the two global state bytes/words (bit-range masks).
    gCfTPlayClockFlags = gCfTPlayClockFlags & (u8)~PLAY_CLOCK_PAUSED;
    gmGameFlags = gmGameFlags & ~GAME_FLAG_VISION_EVENT;
    CVisionSub* sub = getActiveSub();
    if (sub->mFlags & cf::CVisionSub::VISION_FATAL) {
        setGameFlag(0x30e3, 1);
    }
    // Per-player: refill the arts gauge from the status-table sum.
    int i = 0;
    do {
        CActorParam* p = static_cast<CActorParam*>(getObjectActor(cf::CfGameManager::getPlayer(i)));
        if (p != nullptr && p->getStatusTable() != nullptr) {
            s32 out;
            if (p->getStatusTable()->GetSum(0x39, &out) != 0) {
                p->addTp(out);
            }
        }
        i++;
    } while (i < 3);
    setState(&CVision::pollSlots);
}



// Puts all actors back to the state that was recorded in mSlots, gives the foreseen moves to the attacker and removes
// the effects that the vision played.
void CVision::driveFxUpdates() {
    CVisionSub* sub = getActiveSub();
    cf::CfObjectActor* visionActor = getObjectActor(findObjectById(sub->mActorId));
    cf::CfObjectActor* target = getObjectActor(findObjectById(sub->mTargetId));
    if (visionActor == nullptr) {
        this->teardownFx(1);
        return;
    }
    if (target == nullptr) {
        this->teardownFx(1);
        return;
    }
    visionActor->clearEntriesByMask(cf::CBattleStateEntry::FLAG_VISION);
    visionActor->restoreFromVision(&this->mSlots[0]);
    if (target != nullptr && visionActor != target) {
        target->clearEntriesByMask(cf::CBattleStateEntry::FLAG_VISION);
        target->restoreFromVision(&this->mSlots[1]);
        target->setActorSubStatus(cf::ACTOR_STATE_ORDER_NONE);
    }

    {
        CfEnumListHolder vdlist;
        vdlist.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
        for (u32 i = 0; i < vdlist.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* obj = dynamic_cast<cf::CfObjectActor*>(vdlist.get()->getObjectAt(i));
            if (obj == visionActor || obj == target) {
                continue;
            }
            obj->restoreFromVision(&this->mSlots[i + 2]);
            obj->setActorSubStatus(cf::ACTOR_STATE_ORDER_NONE);
        }
    }
    CBattleManager::getInstance()->applyTimeScale(0.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
        cf::CBattleManager::TIME_SCALE_ACTORS);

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

    // Every actor whose status is not one of those that belong to a vision (visionEffectClassTable).
    CfEnumListHolder vdlist2;
    vdlist2.get()->startEnumObjects(cf::CfObjEnumList::ENUM_EFFECT, 0);
    for (u32 i = 0; i < vdlist2.get()->mObjList.mCount; i++) {
        cf::CfObjectEff* obj = dynamic_cast<cf::CfObjectEff*>(vdlist2.get()->getObjectAt(i));
        if (obj == nullptr) {
            this->teardownFx(1);
            return;
        }
        if (obj->testEffectFlags(cf::CfObjectEff::EFFECT_FROM_VISION)) {
            int id = obj->mDataIndex;
            if ((id < 0xa1 || 0xa4 < id) && (id < 0xb8 || 0xb8 < id)) {
                obj->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
            }
        }
    }
}



void CVision::teardownFx(int releaseFx) {
    CVisionSub* sub = getActiveSub();
    CfEnumListHolder vdlist;
    vdlist.get()->startEnumObjects(cf::CfObjEnumList::ENUM_MAP | cf::CfObjEnumList::ENUM_PC |
            cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_NPC, 0);
    for (u32 i = 0; i < vdlist.get()->mObjList.mCount; i++) {
        cf::CfObjectModel* obj = dynamic_cast<cf::CfObjectModel*>(vdlist.get()->getObjectAt(i));
        if (obj == nullptr) {
            this->teardownFx(1);
            return;
        }
        obj->setMono(0);
    }
    if (CTaskEnvironment::getInstance() != nullptr) {
        CTaskEnvironment* env = CTaskEnvironment::getInstance();
        env->mMonochrome = 0;
    }
    this->clearEffect(1);
    if (releaseFx != 0) {
        cf::CfGameManager::createFollowCamera(1, 0, 0);
        cf::CfCamFollow::pushStateToActive(nullptr);
    }
    CBattleManager::getInstance()->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
        cf::CBattleManager::TIME_SCALE_ACTORS | cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
    CMenuVision::resetSlots(0);
    if (sub != nullptr) {
        cf::CfObjectActor* visionActor = getObjectActor(findObjectById(sub->mActorId));
        cf::CfObjectActor* target = getObjectActor(findObjectById(sub->mTargetId));
        if (visionActor != nullptr) {
            visionActor->ring.mFlags &= ~cf::CAIActionRing::RING_STOPPED;
            visionActor->mObjectState->clearObjState(cf::ACTOR_STATE_HELD);
        }
        if (target != nullptr) {
            target->ring.mFlags &= ~cf::CAIActionRing::RING_STOPPED;
            target->mObjectState->clearObjState(cf::ACTOR_STATE_HELD);
        }
        sub->reset();
    }
    vdlist.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
    for (u32 i = 0; i < vdlist.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* actor = dynamic_cast<cf::CfObjectActor*>(vdlist.get()->getObjectAt(i));
        actor->ring.mFlags &= ~cf::CAIActionRing::RING_STOPPED;
        actor->mObjectState->clearObjState(cf::ACTOR_STATE_HELD);
    }
    this->mTime = 0.0f;
    cf::CfSoundMan::clearFxEffect(0, 0);
    cf::CfSoundMan::clearFxEffect(1, 0);
    cf::CCharVoiceMan::releaseVoices(0);
    gCfTPlayClockFlags &= ~PLAY_CLOCK_PAUSED;
    gmGameFlags &= ~GAME_FLAG_VISION_EVENT;
    setState(nullptr);
}



cf::CVisionSub* cf::CVision::getActiveSub() {
    if (sub[0].mActorId == 0) {
        return nullptr;
    }
    return &sub[0];
}



// Creates the effect of a slot (0 to 3), unless it has one.
void CVision::createEffect(int index) {
    // The address is computed by hand; &mEffects[index] changes the code.
    u32 addr = (u32)index * 4;
    CfObjectEff** slot =
        (CfObjectEff**)(addr + (u32)this->mEffects);
    if (*slot != nullptr) {
        return;
    }
    CfObjectEff* eff =
        CTaskGameEff::bindIndexedEffect(visionEffectClassTable[index].mFirst, nullptr);
    *slot = eff;
    if (eff != nullptr) {
        eff->mListener = this;
    }
}



void CVision::clearEffect(int index) {
    if (this->mEffects[index] != nullptr) {
        this->mEffects[index]->mListener = nullptr;
        this->mEffects[index]->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
    }
    this->mEffects[index] = nullptr;
}



void CVision::clearAllEffects() {
    for (int i = 0; i < 4; i++) {
        if (this->mEffects[i] != nullptr) {
            this->mEffects[i]->mListener = nullptr;
            this->mEffects[i]->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
        }
        this->mEffects[i] = nullptr;
    }
}



// Forgets an effect.
void CVision::detachEffect(CfObjectEff* value) {
    for (int i = 0; i < 4; i++) {
        if (this->mEffects[i] == value) {
            this->mEffects[i] = nullptr;
            return;
        }
    }
}



// Changes the vision by one of five degrees; each includes the lower ones (VisionChange). 0 does nothing
// but clear. Sets the flags of the tiles, queues their turning, raises the tension of the party and lets a character
// comment on it.
void CVision::routeSlotFx(CVisionSub* slot, int mode, int voiceEnabled, cf::CfObjectActor* voiceActor) {
    cf::CfObjectActor* fu = getObjectActor(findObjectById(slot->mActorId));
    getObjectActor(findObjectById(slot->mTargetId));
    if (fu == nullptr) {
        teardownFx(1);
        return;
    }
    int engaged = 0;
    int stage = 0;
    // Tier gate: modes 1-3 refuse to re-engage while their flag bit is set.
    switch (mode) {
    case CHANGE_WENT_DOWN:
        if (slot->mFlags & cf::CVisionSub::VISION_NEW_DAMAGE) return;
        break;
    case CHANGE_DAMAGE:
        if (slot->mFlags & cf::CVisionSub::VISION_NEW_TARGET) return;
        break;
    case CHANGE_TARGET:
        if (slot->mFlags & cf::CVisionSub::VISION_TILE_2_TURNED) return;
        break;
    }
    if (mode != 0) {
        mTileTimers.clear();
    }
    if (mode != 0) {
        CfEnumListHolder vdlist;
        vdlist.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
        for (u32 i = 0; i < vdlist.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* obj = getObjectActor(vdlist.get()->getObjectAt(i));
            if (obj->getTensionLevel() == TENSION_HIGH) {
                obj->setTensionLevel(TENSION_HIGHEST);
            } else if (obj->getTensionLevel() == TENSION_LOWEST) {
                obj->setTensionLevel(TENSION_NORMAL);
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
    case CHANGE_DEAD:
        slot->mFlags |= cf::CVisionSub::VISION_ATTACKER_DEAD;
        CMenuVision::restartSlots(CMenuVision::PICTURE_ATTACKER);
        slot->reset();
        CBattleManager::getInstance()->mPartyGauge.addClamped(0);
        CBattleManager::getInstance()->applyTensionEvent(fu, nullptr, 0x17, 0);
        engaged = 1;
    case CHANGE_STOPPED:
        slot->mFlags = (slot->mFlags | cf::CVisionSub::VISION_ATTACKER_STOPPED) & ~cf::CVisionSub::VISION_TILE_2_TURNED;
        CMenuVision::restartSlots(CMenuVision::PICTURE_ARTS);
        if (engaged == 0) {
            CBattleManager::getInstance()->mPartyGauge.addClamped(0);
            CBattleManager::getInstance()->applyTensionEvent(fu, nullptr, 0x18, 0);
            engaged = 1;
        }
    case CHANGE_TARGET:
        slot->mFlags = (slot->mFlags | cf::CVisionSub::VISION_NEW_TARGET) & ~cf::CVisionSub::VISION_TILE_3_TURNED;
        CMenuVision::restartSlots(CMenuVision::PICTURE_TARGET);
        if (engaged == 0) {
            CBattleManager::getInstance()->mPartyGauge.addClamped(0);
            CBattleManager::getInstance()->applyTensionEvent(fu, nullptr, 0x19, 0);
            engaged = 1;
        }
        if (mode < CHANGE_STOPPED) {
            mTileTimers.push_back(CVisionTileTimer(3, 0.5f * stage + 1.0f, 0));
            stage++;
        }
    case CHANGE_DAMAGE:
        slot->mFlags = (slot->mFlags | cf::CVisionSub::VISION_NEW_DAMAGE) & ~cf::CVisionSub::VISION_TILE_4_TURNED;
        CMenuVision::restartSlots(CMenuVision::PICTURE_DAMAGE);
        // Track the actor's fusion-readiness bit in the tier-2 flag word.
        if (slot->mMove.mFlags[1].flags & cf::CActorMove::MOVE_DEFEATED) {
            slot->mFlags |= cf::CVisionSub::VISION_TARGET_DIES;
        } else {
            slot->mFlags &= ~cf::CVisionSub::VISION_TARGET_DIES;
        }
        if (engaged == 0) {
            CBattleManager::getInstance()->mPartyGauge.addClamped(0);
            CBattleManager::getInstance()->applyTensionEvent(fu, nullptr, 0x1a, 0);
            engaged = 1;
        }
        if (mode < CHANGE_STOPPED) {
            mTileTimers.push_back(CVisionTileTimer(4, 0.5f * stage++ + 1.0f, 0));
        }
    case CHANGE_WENT_DOWN:
        slot->mFlags = ((slot->mFlags | cf::CVisionSub::VISION_WENT_DOWN) & ~cf::CVisionSub::VISION_TILE_5_TURNED) |
            cf::CVisionSub::VISION_CHANGED;
        CMenuVision::restartSlots(CMenuVision::PICTURE_TIME);
        if (engaged == 0) {
            CBattleManager::getInstance()->mPartyGauge.addClamped(0);
            CBattleManager::getInstance()->applyTensionEvent(fu, nullptr, 0x1b, 0);
        }
        {
            CBattleManager::getInstance()->setTimeScale(0.1f, 0.5f * mode, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
                cf::CBattleManager::TIME_SCALE_ACTORS | cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
        }
        if (mode < CHANGE_STOPPED) {
            mTileTimers.push_back(CVisionTileTimer(5, 0.5f * stage + 1.0f, 0));
        }
    }

    gmPauseFlags |= PAUSE_FLAG_VISION_BGM;
    if (mode != CHANGE_DEAD) {
        return;
    }
    // Full-tier engage: fire vf1E8 on the slot and spawn a vision effect for
    // each player whose fusion state passes the CActorParamStatusTable::TestBit probe.
    {
        CVisionArg5 rates;
        CVisionArg5 data = {0.03f, 0.06f, 0.09f, 0.12f, 0.15f};
        for (int i = 0; i < 3; i++) {
            cf::CfObjectActor* pl = getObjectActor(cf::CfGameManager::getPlayer(i));
            if (pl == nullptr) continue;
            if (pl->getStatusTable() == nullptr) continue;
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
        CBattleManager::getInstance()->mVision.manageSlotFx(actor, entry);
    }
}



// With an actor: works out the foreseen damage again and shows what changed. Without: checks each vision for what has
// changed since (attacker dead, stopped, other target).
void CVision::manageSlotFx(cf::CfObjectActor* actor, const cf::CBattleStateEntry* entry) {
    if (actor != nullptr) {
        if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) {
            return;
        }
        CVisionSub* bs = cf::CBattleManager::getInstance()->getActiveVision();
        if (bs == nullptr) {
            return;
        }
        if (bs->mFlags & cf::CVisionSub::VISION_TIME_OVER) {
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
        if (fu == nullptr) {
            return;
        }
        if (fu->getMove()->mTargetId != 0) {
            u32 statusId0 = bs->mStatusIds[0];
            u32 statusId1 = bs->mStatusIds[1];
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
                statusId0 != bs->mStatusIds[0] || statusId1 != bs->mStatusIds[1]) {
                bool dropped = (int)outF < summed;
                CBattleManager::getInstance()->mVision.routeSlotFx(bs, CVision::CHANGE_DAMAGE, dropped, nullptr);
                return;
            }
            if (fu != actor) {
                return;
            }
            if (entry == nullptr) {
                return;
            }
            if (entry->mId == cf::BATTLE_STATUS_DOWN) {
                if (actor->isStatusActive(cf::BATTLE_STATUS_DOWN) != 0) {
                    CBattleManager::getInstance()->mVision.routeSlotFx(bs, CVision::CHANGE_WENT_DOWN, 1, nullptr);
                    return;
                }
                if (entry->mTimeLeft > 0.0f) {
                    CBattleManager::getInstance()->mVision.routeSlotFx(bs, CVision::CHANGE_WENT_DOWN, 1, nullptr);
                    return;
                }
            }
        } else if (fu == actor && entry != nullptr &&
                   entry->mId == cf::BATTLE_STATUS_SLEEP &&
                   actor->isStatusActive(cf::BATTLE_STATUS_SLEEP) != 0) {
            CBattleManager::getInstance()->mVision.routeSlotFx(bs, CVision::CHANGE_STOPPED, 1, nullptr);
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
            if (obj == nullptr ||
                (obj != nullptr &&
                 obj->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE) != 0)) {
                this->teardownFx(1);
                continue;
            }
            if (p->mFlags & cf::CVisionSub::VISION_TIME_OVER) {
                // Five independent gates; passing all of them cancels the vision.
                if (obj->hasActorStatus(cf::ACTOR_STATE_ANY_ACTION) == 0) {
                    if (obj->hasActorStatus(cf::ACTOR_STATE_GUARD) == 0) {
                        if (obj->hasActorStatus(cf::ACTOR_STATE_FLINCH) == 0) {
                            if (obj->hasActorStatus(0x800) == 0) {
                                if (obj->hasActorStatus(cf::ACTOR_STATE_BATTLE) == 0) {
                                    this->teardownFx(1);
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
                if ((((flags & cf::CVisionSub::VISION_ATTACKER_DEAD) &&
                    !(flags & cf::CVisionSub::VISION_TILE_1_TURNED)) ||
                    ((flags & cf::CVisionSub::VISION_ATTACKER_STOPPED) &&
                    !(flags & cf::CVisionSub::VISION_TILE_2_TURNED)) ||
                     ((flags & cf::CVisionSub::VISION_NEW_TARGET) &&
                         !(flags & cf::CVisionSub::VISION_TILE_3_TURNED)) ||
                         ((flags & cf::CVisionSub::VISION_NEW_DAMAGE) &&
                         !(flags & cf::CVisionSub::VISION_TILE_4_TURNED)) ||
                     ((flags & cf::CVisionSub::VISION_WENT_DOWN) && !(flags & cf::CVisionSub::VISION_TILE_5_TURNED)))) {
                    // fall through to the refresh flow below
                } else {
                    if (!(flags & cf::CVisionSub::VISION_TIME_OVER)) {
                        CMenuVision::resetSlots(0);
                        p->mFlags |= cf::CVisionSub::VISION_TIME_OVER;
                        if (p->mFlags & cf::CVisionSub::VISION_FATAL) {
                            setGameFlag(0x30e3, 0);
                            CFlagBuffer::build(0x375)->forget();
                        }
                    }
                    continue;
                }
            }
            u32 kind = CHANGE_NONE;
            if (!(p->mFlags & cf::CVisionSub::VISION_ATTACKER_DEAD) && obj->isDead() != 0) {
                kind = CHANGE_DEAD;
            }
            // Each progress bit A pairs with a done bit B: while A is clear (and
            // nothing is selected yet) the stage runs; once both are set they are
            // collapsed back to zero.
            if (!(p->mFlags & cf::CVisionSub::VISION_ATTACKER_STOPPED) && kind == CHANGE_NONE) {
                // None of these nine states: stopped.
                if (obj->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) == 0) {
                    if (obj->hasActorStatus(0x800) == 0) {
                        if (obj->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN) == 0) {
                            if (obj->hasActorStatus(cf::ACTOR_STATE_GET_UP) == 0) {
                                if (obj->hasActorStatus(cf::ACTOR_STATE_BATTLE) == 0) {
                                    if (obj->hasActorStatus(cf::ACTOR_STATE_ANY_ACTION) == 0) {
                                        if (obj->hasActorStatus(cf::ACTOR_STATE_GUARD) == 0) {
                                            if (obj->hasActorStatus(cf::ACTOR_STATE_FLINCH) == 0) {
                                                if (obj->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK) == 0) {
                                                    kind = CHANGE_STOPPED;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                if (obj->isStatusActive(cf::BATTLE_STATUS_FAINT) != 0 ||
                    obj->isStatusActive(cf::BATTLE_STATUS_SLEEP) != 0 ||
                    obj->isStatusActive(cf::BATTLE_STATUS_SWAY) != 0) {
                    kind = CHANGE_STOPPED;
                }
                if (obj->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL) != 0 &&
                    (p->getArts() == nullptr ||
                     !(p->getArts()->mFlags & cf::CAttackParam::ARTS_FLAG_TALENT))) {
                    kind = CHANGE_STOPPED;
                }
            } else if ((p->mFlags & cf::CVisionSub::VISION_ATTACKER_STOPPED) &&
                (p->mFlags & cf::CVisionSub::VISION_TILE_2_TURNED)) {
                p->mFlags &= ~cf::CVisionSub::VISION_ATTACKER_STOPPED;
                p->mFlags &= ~cf::CVisionSub::VISION_TILE_2_TURNED;
            }
            if (!(p->mFlags & cf::CVisionSub::VISION_NEW_TARGET) && kind == CHANGE_NONE) {
                if (p->isDistinctFrom(obj) != 0 && !(p->mFlags & cf::CVisionSub::VISION_FATAL)) {
                    kind = CHANGE_TARGET;
                    p->mTargetId = obj->getTargetId();
                    CBattleManager::getInstance()->previewBattleDamage(p, obj, &outF2, &outI2);
                }
            } else if ((p->mFlags & cf::CVisionSub::VISION_NEW_TARGET) &&
                (p->mFlags & cf::CVisionSub::VISION_TILE_3_TURNED)) {
                p->mFlags &= ~cf::CVisionSub::VISION_NEW_TARGET;
                p->mFlags &= ~cf::CVisionSub::VISION_TILE_3_TURNED;
            }
            if (!(p->mFlags & cf::CVisionSub::VISION_NEW_DAMAGE) && kind == CHANGE_NONE) {
            } else if ((p->mFlags & cf::CVisionSub::VISION_NEW_DAMAGE) &&
                (p->mFlags & cf::CVisionSub::VISION_TILE_4_TURNED)) {
                p->mFlags &= ~cf::CVisionSub::VISION_NEW_DAMAGE;
                p->mFlags &= ~cf::CVisionSub::VISION_TILE_4_TURNED;
            }
            if (!(p->mFlags & cf::CVisionSub::VISION_WENT_DOWN) && kind == CHANGE_NONE) {
            } else if ((p->mFlags & cf::CVisionSub::VISION_WENT_DOWN) &&
                (p->mFlags & cf::CVisionSub::VISION_TILE_5_TURNED)) {
                p->mFlags &= ~cf::CVisionSub::VISION_WENT_DOWN;
                p->mFlags &= ~cf::CVisionSub::VISION_TILE_5_TURNED;
            }
            if (kind != CHANGE_NONE) {
                routeSlotFx(p, kind, 1, nullptr);
            }
        }
    }
}



// Forgets an effect that is being deleted.
void CVision::releaseEffect(CfObjectEff* eff) {
    for (int i = 0; i < 4; i++) {
        if (this->mEffects[i] == eff) {
            CfObjectEff* e = this->mEffects[i];
            e->mListener = nullptr;
            this->mEffects[i] = nullptr;
            return;
        }
    }
}



void cf::CVision::setEffectScale(u32 active) {
    f32 scl = (active != 0) ? 0.0f : 1.0f;
    for (int i = 0; i < 4; i++) {
        if (mEffects[i] != nullptr) {
            mEffects[i]->setPlaySpeed(scl);
            if (mEffects[i]->mSchedule != nullptr) {
                (mEffects[i]->mSchedule)->Update(1.0f);
            }
        }
    }
}
