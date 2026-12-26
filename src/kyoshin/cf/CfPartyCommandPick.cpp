// Picks the partner a battle command goes to. A file of its own: its data and constants start again at an 8-byte
// boundary.

#include "kyoshin/cf/CfPartyCommandPick.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"

float getPartyCommandRange() { return 2.5f; }

// Whether a vision can be picked now: one is up and none is in use.
static inline bool isVisionFree(cf::CVisionSub* sub, cf::CVision* vision) {
    return sub != nullptr && vision->mIsTellUsed == 0 ? true : false;
}

// Picks the nearest member that needs something and what the actor can do for it: only the command `mode`, or with 0 the
// first one that fits. `filter` allows only this member.
int pickPartyCommand(CfPartyCommandPick* result, cf::CfObjectActor* actor, int mode,
                               cf::CfObjectActor* filter) {
    result->mCommand = cf::PARTY_COMMAND_NONE;
    result->mVisionPick = 0;
    result->mTarget = nullptr;

    if (actor->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE)) return 0;
    if (actor->hasActorStatus(cf::ACTOR_STATE_TALK)) return 0;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT)) return 0;
    bool noTutorial = getGameFlag(FLAG_TUTORIAL_SUDDEN_COMMU) == 0;
    if (noTutorial) return 0;
    if (CMenuZeal::getInstance() != nullptr) return 0;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) return 0;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT)) return 0;
    if (actor->hasActorStatus(cf::ACTOR_STATE_COMMAND)) return 0;
    if (actor->hasActorStatus(cf::ACTOR_STATE_TURNS)) return 0;
    if (actor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) return 0;
    bool chainIdle = cf::CBattleManager::getInstance()->mChain.mHead.mState == 0;
    bool chainActive = !chainIdle;
    if (chainActive) return 0;
    if (cf::CBattleManager::isVisionTellRunning()) return 0;

    if (actor->mTarget[0] != nullptr && actor->mTarget[0]->mMoveState == CActParamAnim::MOVE_STATE_NORMAL) {
        return 0;
    }
    if (actor->isDead()) {
        return 0;
    }

    if (actor->isStatusActive(cf::BATTLE_STATUS_SLEEP) ||
        actor->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
        actor->isStatusActive(cf::BATTLE_STATUS_DOWN) ||
        actor->isStatusActive(0xa) ||
        actor->isStatusActive(cf::BATTLE_STATUS_SWAY)) {
        return 0;
    }
    // Nor while it holds a stance, uses an art or is thrown about.
    if (actor->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) ||
        actor->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE) ||
        actor->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS) ||
        actor->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD) ||
        actor->hasActorStatus(cf::ACTOR_STATE_ARTS) ||
        actor->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS) ||
        actor->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY) ||
        actor->mTarget[0]->getCurrentActionId() == cf::ACTION_BREAK_OFF) {
        return 0;
    }

    if (actor->getFaintGauge() == actor->getFaintGaugeMax()) return 0;

    // Not Sharla while her gauge is full.
    if (actor->getDataIndex() == cf::CHARA_SHARLA && actor->getTp() >= 100.0f) {
        return 0;
    }

    result->mVisionPick = 0;
    CfEnumListHolder holder(cf::CfObjEnumList::ENUM_PC, 0);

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

    if (mode == cf::PARTY_COMMAND_NONE || mode == cf::PARTY_COMMAND_REVIVE) {
        cf::CfObjectActor* cand;
        for (int k = 0; k < count; k++) {
            cand = cands[k];
            if (cand->isDead() &&
                cand->isActEnd() &&
                cand->mTarget[0]->getCurrentActionId() == cf::ACTION_DEFEATED &&
                !cand->hasActorStatus(cf::ACTOR_STATE_REVIVE) &&
                cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue >= 100 &&
                !(dists[k] > getPartyCommandRange()) &&
                (filter == nullptr || filter == cand)) {
                result->mTarget = cand;
                result->mCommand = cf::PARTY_COMMAND_REVIVE;
                return cf::PARTY_COMMAND_REVIVE;
            }
        }
    }
    if (mode == cf::PARTY_COMMAND_NONE || mode == cf::PARTY_COMMAND_WAKE) {
        cf::CfObjectActor* cand;
        for (int k = 0; k < count; k++) {
            cand = cands[k];
            if (!cand->isDead() &&
                (cand->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                 cand->isStatusActive(cf::BATTLE_STATUS_SLEEP) ||
                 cand->isStatusActive(cf::BATTLE_STATUS_SWAY)) &&
                !(dists[k] > getPartyCommandRange()) &&
                (filter == nullptr || filter == cand)) {
                result->mTarget = cand;
                result->mCommand = cf::PARTY_COMMAND_WAKE;
                return cf::PARTY_COMMAND_WAKE;
            }
        }
    }
    if (mode == cf::PARTY_COMMAND_NONE || mode == cf::PARTY_COMMAND_HELP_UP) {
        cf::CfObjectActor* cand;
        for (int k = 0; k < count; k++) {
            cand = cands[k];
            if (!cand->isDead() &&
                cand->isStatusActive(cf::BATTLE_STATUS_DOWN) &&
                !cand->hasActorStatus(cf::ACTOR_STATE_FALL_DOWN) &&
                !(dists[k] > getPartyCommandRange()) &&
                (filter == nullptr || filter == cand)) {
                result->mTarget = cand;
                result->mCommand = cf::PARTY_COMMAND_HELP_UP;
                return cf::PARTY_COMMAND_HELP_UP;
            }
        }
    }
    if (mode == cf::PARTY_COMMAND_NONE || mode == cf::PARTY_COMMAND_VISION_TELL) {
        cf::CVision* vision = cf::CBattleManager::getInstance()->getVision();
        cf::CVisionSub* sub = cf::CBattleManager::getInstance()->getActiveVision();
        bool ready = isVisionFree(sub, vision) &&
                     cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue >= 100 &&
                     cf::CBattleManager::isVisionState(&cf::CVision::watchChanges);
        if (ready) {
            if (count == 0) {
                result->mCommand = cf::PARTY_COMMAND_NONE;
                return 0;
            }
            cf::CfObjectActor* cand;
            for (int k = 0; k < count; k++) {
                cand = cands[k];
                if (!cand->isDead() &&
                    !(dists[k] > getPartyCommandRange()) &&
                    !cand->ring.testFlag(cf::CAIActionRing::RING_MARKED) &&
                    cf::CBattleManager::getInstance()->mVisionTell.canStart(cand)) {
                    result->mTarget = cand;
                    result->mVisionPick = 1;
                    result->mCommand = cf::PARTY_COMMAND_VISION_TELL;
                    return cf::PARTY_COMMAND_VISION_TELL;
                }
            }
        }
    }
    if (mode == cf::PARTY_COMMAND_NONE || mode == cf::PARTY_COMMAND_ENCOURAGE) {
        cf::CfObjectActor* cand;
        for (int k = 0; k < count; k++) {
            cand = cands[k];
            if (!cand->isDead() &&
                !cand->hasActorStatus(cf::ACTOR_STATE_REVIVE) &&
                cand->getTensionLevel() < TENSION_NORMAL &&
                !(dists[k] > getPartyCommandRange())) {
                result->mTarget = cand;
                result->mCommand = cf::PARTY_COMMAND_ENCOURAGE;
                return cf::PARTY_COMMAND_ENCOURAGE;
            }
        }
    }

    return result->mCommand;
}
