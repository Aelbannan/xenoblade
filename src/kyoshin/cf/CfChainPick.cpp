// Picks the partner a battle command goes to. A file of its own in retail: .data and
// .sdata2 start again at an 8-byte boundary here, in the US and in the JP image.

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
float CfCmd_GetThreshold() { return 2.5f; }

// Whether a vision can be picked now: one is up and none is in use.
static inline bool isVisionFree(cf::CVisionSub* sub, cf::CVision* vision) {
    return sub != NULL && vision->field_261A4 == 0 ? true : false;
}

// Battle-target search used by the party menu: validates the queried actor
// against a long chain of state gates, then sweeps the enum-list of nearby
// actors (tracking distance to each candidate), and finally runs a
// mode-specific selection pass over the closest candidates.
extern "C" int CfCmd_PickChain(CfChainPickResult* result, cf::CfObjectActor* actor, int mode,
                               cf::CfObjectActor* filter) {
    result->mResult = 0;
    result->mVisionPick = 0;
    result->mTarget = NULL;

    if (actor->hasActorStatus(0x802)) return 0;
    if (actor->hasActorStatus(1)) return 0;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000)) return 0;
    bool remoteIdle = CtrlRemote_TouchBitByArg(0x335f) == 0;
    if (remoteIdle) return 0;
    if (GetZealObjPtr() != 0) return 0;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) return 0;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000)) return 0;
    if (actor->hasActorStatus(0x1f)) return 0;
    if (actor->hasActorStatus(0x1000)) return 0;
    if (actor->hasActorStatus(0x806)) return 0;
    bool chainIdle = cf::CBattleManager::getInstance()->mChain.mHead.field_2 == 0;
    bool chainActive = !chainIdle;
    if (chainActive) return 0;
    if (cf::CBattleManager::isChainRunning()) return 0;

    // If an anim target is attached its counter must be running.
    if (actor->mTarget[0] != NULL && actor->mTarget[0]->field374 == 0) {
        return 0;
    }
    if (actor->CActorParam_isBattleLocked() != 0) {
        return 0;
    }

    // None of the busy/exclusion statuses may be active.
    if (actor->CBattleState_isStatusActive(0x9) != 0 ||
        actor->CBattleState_isStatusActive(0xf) != 0 ||
        actor->CBattleState_isStatusActive(0x10) != 0 ||
        actor->CBattleState_isStatusActive(0xa) != 0 ||
        actor->CBattleState_isStatusActive(0xb) != 0) {
        return 0;
    }
    // None of the event-lockout statuses may be active either.
    if (actor->CBattleState_isStatusActive(0xeb) != 0 ||
        actor->CBattleState_isStatusActive(0xf0) != 0 ||
        actor->CBattleState_isStatusActive(0xf1) != 0 ||
        actor->CBattleState_isStatusActive(0xf8) != 0 ||
        actor->hasActorStatus(0xa) ||
        actor->hasActorStatus(0xb) ||
        actor->hasActorStatus(0x1a) ||
        actor->mTarget[0]->getAnimModelId() == 0x31) {
        return 0;
    }

    if (actor->CActorParam_getSecondGauge() == actor->CActorParam_getSecondGaugeMax()) return 0;

    // While in data state 5 the arts gauge must stay below the cap.
    if (actor->getDataIndex() == 5 && actor->CActorParam_getArtsGauge() >= 100.0f) {
        return 0;
    }

    result->mVisionPick = 0;
    CfEnumListHolder holder(0x20, 0);

    cf::CfObjectActor* cands[2] = {NULL, NULL};
    float dists[2] = {0.0f, 0.0f};

    // Candidate sweep: every other actor in the list, with its distance to
    // the queried actor (minus the candidate's collision radius).
    int count = 0;
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        if (static_cast<cf::CfObjectMove*>(actor) == holder.get()->getObjectAt(i)) continue;
        cands[count] = static_cast<cf::CfObjectActor*>(
            static_cast<cf::CfObjectMove*>(holder.get()->getObjectAt(i)));
        dists[count] = ml::CVec3::difference(*cands[count]->CfObject_getPosVector(),
                                             *actor->CfObject_getPosVector()).length() -
                       cands[count]->mColi.mExtent.x;
        count++;
    }
    // Move the nearer of the first two candidates into slot 0.
    if (cands[1] != NULL && dists[0] > dists[1]) {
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
            if (cand->CActorParam_isBattleLocked() != 0 &&
                cand->CfObject_queryTargetState() != 0 &&
                cand->mTarget[0]->getAnimModelId() == 5 &&
                !cand->hasActorStatus(0x1d) &&
                cf::CBattleManager::getInstance()->unk194.gaugeValue >= 100 &&
                !(dists[k] > CfCmd_GetThreshold()) &&
                (filter == NULL || filter == cand)) {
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
            if (cand->CActorParam_isBattleLocked() == 0 &&
                (cand->CBattleState_isStatusActive(0xf) != 0 ||
                 cand->CBattleState_isStatusActive(0x9) != 0 ||
                 cand->CBattleState_isStatusActive(0xb) != 0) &&
                !(dists[k] > CfCmd_GetThreshold()) &&
                (filter == NULL || filter == cand)) {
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
            if (cand->CActorParam_isBattleLocked() == 0 &&
                cand->CBattleState_isStatusActive(0x10) != 0 &&
                !cand->hasActorStatus(0x16) &&
                !(dists[k] > CfCmd_GetThreshold()) &&
                (filter == NULL || filter == cand)) {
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
        cf::CVisionSub* sub = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        bool ready = isVisionFree(sub, vision) &&
                     cf::CBattleManager::getInstance()->unk194.gaugeValue >= 100 &&
                     cf::CBattleManager::isVisionState(&cf::CVision::pollVisionSlots);
        if (ready) {
            if (count == 0) {
                result->mResult = 0;
                return 0;
            }
            cf::CfObjectActor* cand;
            for (int k = 0; k < count; k++) {
                cand = cands[k];
                if (cand->CActorParam_isBattleLocked() == 0 &&
                    !(dists[k] > CfCmd_GetThreshold()) &&
                    !cand->ring.testFlag(0x8) &&
                    cf::CBattleManager::getInstance()->unk20C8.Tmr_StartUsable(cand) != 0) {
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
            if (cand->CActorParam_isBattleLocked() == 0 &&
                !cand->hasActorStatus(0x1d) &&
                cand->CActorParam_getStatusCount() < 2 &&
                !(dists[k] > CfCmd_GetThreshold())) {
                result->mTarget = cand;
                result->mResult = 7;
                return 7;
            }
        }
    }

    return result->mResult;
}
