// Picks the partner a battle command goes to. A file of its own: its data and constants start again at an 8-byte
// boundary.

#include "kyoshin/cf/CfChainPick.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"

// The chain-target gates and this getter share the 2.5f threshold.
float getChainThreshold() { return 2.5f; }

// Whether a vision can be picked now: one is up and none is in use.
static inline bool isVisionFree(cf::CVisionSub* sub, cf::CVision* vision) {
    return sub != nullptr && vision->mChainStarted == 0 ? true : false;
}

// Battle-target search used by the party menu: validates the queried actor
// against a long chain of state gates, then sweeps the enum-list of nearby
// actors (tracking distance to each candidate), and finally runs a
// mode-specific selection pass over the closest candidates.
int pickChainTarget(CfChainPickResult* result, cf::CfObjectActor* actor, int mode,
                               cf::CfObjectActor* filter) {
    result->mResult = 0;
    result->mVisionPick = 0;
    result->mTarget = nullptr;

    if (actor->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE)) return 0;
    if (actor->hasActorStatus(cf::ACTOR_STATE_TALK)) return 0;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT)) return 0;
    bool remoteIdle = getGameFlag(FLAG_TUTORIAL_SUDDEN_COMMU) == 0;
    if (remoteIdle) return 0;
    if (CMenuZeal::getInstance() != nullptr) return 0;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) return 0;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT)) return 0;
    if (actor->hasActorStatus(cf::ACTOR_STATE_COMMAND)) return 0;
    if (actor->hasActorStatus(cf::ACTOR_STATE_TURNS)) return 0;
    if (actor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) return 0;
    bool chainIdle = cf::CBattleManager::getInstance()->mChain.mHead.mState == 0;
    bool chainActive = !chainIdle;
    if (chainActive) return 0;
    if (cf::CBattleManager::isChainRunning()) return 0;

    // If an anim target is attached its counter must be running.
    if (actor->mTarget[0] != nullptr && actor->mTarget[0]->mMoveState == 0) {
        return 0;
    }
    if (actor->isDead() != 0) {
        return 0;
    }

    // None of the busy/exclusion statuses may be active.
    if (actor->isStatusActive(cf::BATTLE_STATUS_SLEEP) != 0 ||
        actor->isStatusActive(cf::BATTLE_STATUS_FAINT) != 0 ||
        actor->isStatusActive(cf::BATTLE_STATUS_DOWN) != 0 ||
        actor->isStatusActive(0xa) != 0 ||
        actor->isStatusActive(cf::BATTLE_STATUS_SWAY) != 0) {
        return 0;
    }
    // None of the event-lockout statuses may be active either.
    if (actor->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) != 0 ||
        actor->isStatusActive(0xf0) != 0 ||
        actor->isStatusActive(0xf1) != 0 ||
        actor->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD) != 0 ||
        actor->hasActorStatus(cf::ACTOR_STATE_ARTS) ||
        actor->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS) ||
        actor->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY) ||
        actor->mTarget[0]->getCurrentActionId() == 0x31) {
        return 0;
    }

    if (actor->getFaintGauge() == actor->getFaintGaugeMax()) return 0;

    // While in data state 5 the arts gauge must stay below the cap.
    if (actor->getDataIndex() == 5 && actor->getTp() >= 100.0f) {
        return 0;
    }

    result->mVisionPick = 0;
    CfEnumListHolder holder(0x20, 0);

    cf::CfObjectActor* cands[2] = {nullptr, nullptr};
    float dists[2] = {0.0f, 0.0f};

    // Candidate sweep: every other actor in the list, with its distance to
    // the queried actor (minus the candidate's collision radius).
    int count = 0;
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        if (static_cast<cf::CfObjectMove*>(actor) == holder.get()->getObjectAt(i)) continue;
        cands[count] = static_cast<cf::CfObjectActor*>(
            static_cast<cf::CfObjectMove*>(holder.get()->getObjectAt(i)));
        dists[count] = ml::CVec3::difference(*cands[count]->getPosVector(),
                                             *actor->getPosVector()).length() -
                       cands[count]->mColi.mBodySize.x;
        count++;
    }
    // Move the nearer of the first two candidates into slot 0.
    if (cands[1] != nullptr && dists[0] > dists[1]) {
        float td = dists[0];
        cf::CfObjectActor* tp = cands[0];
        dists[0] = dists[1];
        cands[0] = cands[1];
        dists[1] = td;
        cands[1] = tp;
    }

    if (mode == 0 || mode == 1) {
        // Mode 0/1: nearest battle-locked candidate on the chain anim with
        // a full party gauge.
        cf::CfObjectActor* cand;
        for (int k = 0; k < count; k++) {
            cand = cands[k];
            if (cand->isDead() != 0 &&
                cand->isActEnd() != 0 &&
                cand->mTarget[0]->getCurrentActionId() == 5 &&
                !cand->hasActorStatus(cf::ACTOR_STATE_REVIVE) &&
                cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue >= 100 &&
                !(dists[k] > getChainThreshold()) &&
                (filter == nullptr || filter == cand)) {
                result->mTarget = cand;
                result->mResult = 1;
                return 1;
            }
        }
    }
    if (mode == 0 || mode == 2) {
        // Mode 0/2: nearest candidate carrying one of the support statuses.
        cf::CfObjectActor* cand;
        for (int k = 0; k < count; k++) {
            cand = cands[k];
            if (cand->isDead() == 0 &&
                (cand->isStatusActive(cf::BATTLE_STATUS_FAINT) != 0 ||
                 cand->isStatusActive(cf::BATTLE_STATUS_SLEEP) != 0 ||
                 cand->isStatusActive(cf::BATTLE_STATUS_SWAY) != 0) &&
                !(dists[k] > getChainThreshold()) &&
                (filter == nullptr || filter == cand)) {
                result->mTarget = cand;
                result->mResult = 2;
                return 2;
            }
        }
    }
    if (mode == 0 || mode == 3) {
        // Mode 0/3: nearest candidate with the chain-attack status ready.
        cf::CfObjectActor* cand;
        for (int k = 0; k < count; k++) {
            cand = cands[k];
            if (cand->isDead() == 0 &&
                cand->isStatusActive(cf::BATTLE_STATUS_DOWN) != 0 &&
                !cand->hasActorStatus(cf::ACTOR_STATE_FALL_DOWN) &&
                !(dists[k] > getChainThreshold()) &&
                (filter == nullptr || filter == cand)) {
                result->mTarget = cand;
                result->mResult = 3;
                return 3;
            }
        }
    }
    if (mode == 0 || mode == 4) {
        // Mode 0/4: vision pick, gated on a free vision object, a full
        // party gauge and the vision state machine polling its slots.
        cf::CVision* vision = cf::CBattleManager::getInstance()->getVision();
        cf::CVisionSub* sub = cf::CBattleManager::getInstance()->getActiveVision();
        bool ready = isVisionFree(sub, vision) &&
                     cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue >= 100 &&
                     cf::CBattleManager::isVisionState(&cf::CVision::pollSlots);
        if (ready) {
            if (count == 0) {
                result->mResult = 0;
                return 0;
            }
            cf::CfObjectActor* cand;
            for (int k = 0; k < count; k++) {
                cand = cands[k];
                if (cand->isDead() == 0 &&
                    !(dists[k] > getChainThreshold()) &&
                    !cand->ring.testFlag(cf::CAIActionRing::RING_MARKED) &&
                    cf::CBattleManager::getInstance()->mChainState.canStart(cand) != 0) {
                    result->mTarget = cand;
                    result->mVisionPick = 1;
                    result->mResult = 4;
                    return 4;
                }
            }
        }
    }
    if (mode == 0 || mode == 7) {
        // Mode 0/7: nearest candidate available for a top-up action.
        cf::CfObjectActor* cand;
        for (int k = 0; k < count; k++) {
            cand = cands[k];
            if (cand->isDead() == 0 &&
                !cand->hasActorStatus(cf::ACTOR_STATE_REVIVE) &&
                cand->getTensionLevel() < TENSION_NORMAL &&
                !(dists[k] > getChainThreshold())) {
                result->mTarget = cand;
                result->mResult = 7;
                return 7;
            }
        }
    }

    return result->mResult;
}
