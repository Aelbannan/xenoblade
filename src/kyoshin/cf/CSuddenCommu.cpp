#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include <types.h>
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/CBattleManager.hpp"

#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/Award.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CfSoundMan.hpp" // cf::CfSoundMan::playActorSound
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CCharEffect.hpp" // setSignal (cue release)
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp" // CfObjectImplPc::mChainPick (player mImpl)
#include "kyoshin/cf/object/CfObjectEff.hpp" // voice-cue effect (mCue)
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"


// Constants and tables of this unit; the names come from their only readers.
// sSuddenCommuGaugeBase: party gauge gain before the bonuses.
u32 sSuddenCommuGaugeBase = 50;
// canStart/rearmTimer: lead PC id whose arts window (7..9) blocks the commu.
int sSuddenCommuSpecialPcId = 4;

namespace cf {}
using namespace cf;

// Whether the actor carries one of the statuses that keep it from acting, or
// still has a chain pick running.
static inline bool isActorBusy(cf::CfObjectActor* actor) {
    if (actor->hasActorStatus(cf::ACTOR_STATE_DEFEATED)) return true;
    if (actor->hasActorStatus(cf::ACTOR_STATE_FALL_DOWN)) return true;
    if (actor->hasActorStatus(cf::ACTOR_STATE_DOWN)) return true;
    if (actor->hasActorStatus(cf::ACTOR_STATE_GET_UP)) return true;
    if (actor->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY)) return true;
    if (actor->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK)) return true;
    return static_cast<CfObjectImplPc*>(actor->mImpl)->mChainPick.mResult != 0;
}

// Constructor: the reset below, before any voice was played.
cf::CSuddenCommu::CSuddenCommu() {
    mFlags = 0;
    mVoiceId = -1;
    mCueRaw = 0;
    resetPairingState();
}

// Forget the actors and the voice and start the waiting time again.
void CSuddenCommu::resetPairingState() {
    mState = STATE_IDLE;
    mInitiator = -1;
    mPartner1 = -1;
    mPartner2 = -1;
    mPartnerCount = 0;
    mType = 0;
    mVoiceType = 0;
    cf::CCharVoiceMan::playNodeById(mVoiceId);
    mVoiceId = -1;
    mTimer = 450.0f;
    // Not a volatile store, that changes the code.
    *(u32*)&mFlags = 0;
}

void CSuddenCommu::releaseEffect(CfObjectEff* eff) { mCueRaw = 0; }

// Sudden-commu per-frame driver: only runs while the CfGameManager singleton
// is absent (getInstance() == 0); otherwise just re-arms (rearmTimer) and
// ticks (tickActive), then dispatches the handler selected by mState
// through sStateFuncs.
void CSuddenCommu::driveFrame() {
    if (cf::CfGameManager::isSceneStopped() != 0) return;
    rearmTimer();
    if (tickActive() != 0) return;
    (this->*sStateFuncs[mState])();
}

bool CSuddenCommu::isStateActive() {
    return !!mState;
}

// Whether an encouragement may start: none is running and neither the battle nor the voices are busy.
bool CSuddenCommu::canStart() {
    if (mState != STATE_IDLE) return false;
    bool voiceRes = (getGameFlag(FLAG_TUTORIAL_SUDDEN_COMMU) == 0);
    if (voiceRes) return false;
    if (cf::CBattleManager::getInstance()->mChain.mHead.mState != cf::CHAIN_STATE_IDLE) return false;
    if (cf::CBattleManager::getInstance()->mChainState.mState != cf::CChainState::STATE_IDLE) return false;
    if ((mFlags & COMMU_READY) == 0) return false;
    CGimmickGlobal* global = getGimmickGlobal();
    if (global->mFlags & CGimmickGlobal::FLAG_NO_CONTROL) return false;
    if (CMenuZeal::getInstance() != nullptr) return false;
    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player == nullptr) return false;
    if (sSuddenCommuSpecialPcId == player->mDataIndex) {
        // Both the A (0xA) and B (0xB) voice probes must be idle before the
        // commu can start; then the current voice action must be in the 7..9
        // window (anything else means the commu is blocked).
        if (player->hasActorStatus(cf::ACTOR_STATE_ARTS) != 0 ||
            player->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS) != 0) {
            // Commu armed: the current voice action must be in the 7..9 window
            // (anything else means the commu is blocked).
            if (player->getActionNo() >= 7 &&
                player->getActionNo() <= 9) return false;
        }
    }
    return true;
}

// Reward of a successful encouragement: party gauge, tension, affinity and the status effects of the three members.
// Afterwards the state is reset (type 4) or the partners are asked.
void CSuddenCommu::tallyParty() {
    u32 total = sSuddenCommuGaugeBase;

    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player == nullptr) continue;
        cf::CActorParamStatusTable* obj = player->statusTable();
        if (obj == nullptr) continue;

        s32 stat;
        f32 statF;
        if (obj->QuerySumFloat(0x34, &stat, &statF) != 0) {
            cf::CBattleStateEntry cmd;
            std::memset(&cmd, 0, sizeof(cmd));
            cmd.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
            cmd.mValue = stat;
            cmd.mTimeLeft = statF;
            for (int j = 0; j < 3; j++) {
                cf::CfObjectActor* other = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(j));
                if (other == nullptr) continue;
                if (other->isDead() == 0) {
                    cf::CBattleManager::getInstance()->applySelfEvent(other, &cmd, 0x34);
                }
            }
        }

        if (obj->GetSum(0x61, &stat) != 0) {
            total += stat;
        }

        if (obj->GetSum(0x47, &stat) != 0) {
            f32 prod = 0.01f * (f32)stat;
            for (int j = 0; j < 3; j++) {
                cf::CfObjectActor* other = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(j));
                if (other == nullptr) continue;
                if (other->isDead() == 0) {
                    f32 res = cf::CBattleManager::getInstance()->calcBattleDamage(nullptr, other, nullptr);
                    f32 w = res * (prod * other->getMaxHp()) + 0.01f;
                    // Truncate -> back-to-float -> truncate -> back-to-float.
                    s32 i2 = (s32)w;
                    f32 g = (f32)i2;
                    s32 j2 = (s32)g;
                    other->addHp((f32)j2);
                }
            }
        }
    }

    cf::CfObjectActor* player0 = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(mInitiator));

    if (total != 0) {
        if (mFlags & COMMU_FOLLOW_UP) total += 0x19;
        cf::CBattleManager::getInstance()->mPartyGauge.addClamped(total);
    }

    if (mType == TYPE_OTHERS_DOWN) {
        initResetState();
        if (player0 != nullptr) {
            if (player0->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
                player0->setTensionLevel(TENSION_HIGHEST);
            }
        }
    } else {
        mState = STATE_PARTNER1_VOICE;
        if (player0 != nullptr) {
            if (player0->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
                if (mType == TYPE_MISS) {
                    if (player0->getTensionLevel() == TENSION_LOWEST) {
                        player0->initTension();
                    }
                } else {
                    if (player0->getTensionLevel() == TENSION_HIGH) {
                        player0->setTensionLevel(TENSION_HIGHEST);
                    } else if (player0->getTensionLevel() == TENSION_LOWEST) {
                        player0->initTension();
                    }
                }
            }
        }
        int limit = mFlags & COMMU_FOLLOW_UP ? 0x1E : 0xA;
        cf::CfObjectActor* partner = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(mInitiator));
        if (partner != nullptr) {
            for (int j = 0; j < 3; j++) {
                if (mInitiator == j) continue;
                cf::CfObjectActor* other = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(j));
                if (other == nullptr) continue;
                cf::CfGameManager::addAffinity(partner->mDataIndex, other->mDataIndex, limit);
            }
        }
    }
    tickAwardCounter5A();
}

// End of an encouragement without success: the initiator says something or loses tension, then reset.
void CSuddenCommu::resolvePhaseState() {
    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(mInitiator));
    if (player != nullptr) {
        if (mType == TYPE_OTHERS_DOWN) {
            initResetState();
            // Probe the actor's current voice action; a hit kicks vf314.
            if (player->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
                player->initTension();
            }
        } else if (mType == TYPE_MISS) {
            mState = STATE_FAILURE_VOICE;
            if (player->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
                if (player->getTensionLevel() == TENSION_LOW) {
                    player->setTensionLevel(TENSION_LOWEST);
                }
            }
        } else {
            initResetState();
        }
    } else {
        initResetState();
    }
}

// Encouragement after an attack by a party member: for a defeated enemy while others are left (3), or for a hit whose
// move has flag 0x100 (1) or, against families 1 and 2, flag 0x40 (0).
void CSuddenCommu::dispatchAttacker(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (!(attacker->mKindFlags & cf::CfObject::KIND_PC)) return;
    if (!canStart()) return;
    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player == nullptr) continue;
        if (player != attacker) continue;
        if (target->getHp() <= 0.0f) {
            int count = cf::CBattleManager::getInstance()->mActorList3.size();
            if (count <= 1) return;
            int bonus = 0;
            if (!(move->mFlags[1].flags & cf::CActorMove::MOVE_ATTACK)) bonus = 0x19;
            tryStart(i, TYPE_DEFEAT, player, bonus);
            return;
        } else {
            u32 flags = move->mFlags[0].flags;
            if (flags & cf::CActorMove::RESULT_CRITICAL) {
                tryStart(i, TYPE_CRITICAL, player, 0);
                return;
            }
            if (!(flags & cf::CActorMove::RESULT_ARMOUR)) return;
            if ((s32)target->getFamily() == cf::CActorParam::FAMILY_ARMOURED ||
                (s32)target->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED) {
                tryStart(i, TYPE_MISS, player, 0);
                return;
            }
            return;
        }
    }
}

// Encouragement after an attack on a party member.
void CSuddenCommu::dispatchPartner(cf::CfObjectActor* attacker, cf::CfObjectActor* target) {
    if (!canStart()) return;
    int mode;
    cf::CfObjectActor* match;
    if (target->mKindFlags & cf::CfObject::KIND_PC) {
        mode = TYPE_EVADE;
        match = target;
    } else {
        mode = TYPE_MISS;
        match = attacker;
    }
    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player == nullptr) continue;
        if (player != match) continue;
        tryStart(i, mode, player, 0);
        break;
    }
}

// Count the time until the party members encourage each other again. Only while nobody has a bad status and at least
// two members are free.
void CSuddenCommu::rearmTimer() {
    // One variable for all probes.
    cf::CfObjectActor* player;
    mFlags &= ~COMMU_READY;
    if (cf::CfGameManager::isInBattle() != 0) {
        mTimer -= 1.0f;
        if (cf::CfGameManager::getPlayer(0) != nullptr) {
            player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
            if (isActorBusy(player)) {
                if (mTimer < 60.0f) mTimer = 60.0f;
                return;
            }
        } else {
            mTimer = 300.0f;
        }
        // Nothing to do before the time is over.
        if (mTimer <= 0.0f) {
            mTimer = 0.0f;

            int allFree = 1;
            int memberCount = 1;
            for (int i = 1; i < 3; i++) {
                player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
                if (player == nullptr) continue;
                if (isActorBusy(player)) allFree = 0;
                if (player->mDataIndex == 0xa) return;
                memberCount++;
            }
            if (allFree != 0 && memberCount >= 2) {
                mFlags |= COMMU_READY;
            } else if (mState == STATE_IDLE) {
                bool voiceRes = (getGameFlag(FLAG_TUTORIAL_SUDDEN_COMMU) == 0);
                if (voiceRes) return;
                if (cf::CBattleManager::getInstance()->mChain.mHead.mState != cf::CHAIN_STATE_IDLE) return;
                if (cf::CBattleManager::getInstance()->mChainState.mState != cf::CChainState::STATE_IDLE) return;
                if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) return;
                if (getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_NO_CONTROL) return;
                cf::CfObjectActor* pG = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                if (pG == nullptr) return;
                if (sSuddenCommuSpecialPcId == pG->mDataIndex) {
                    if (pG->hasActorStatus(cf::ACTOR_STATE_ARTS) != 0 ||
                        pG->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS) != 0) {
                        if (pG->getActionNo() >= 7 &&
                            pG->getActionNo() <= 9) return;
                    }
                }
                if (pG->getTensionLevel() > TENSION_LOW) return;
                int allFound = 1;
                for (int i2 = 1; i2 < 3; i2++) {
                    player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i2));
                    if (player == nullptr) continue;
                    if (player->hasActorStatus(cf::ACTOR_STATE_DEFEATED) == 0) {
                        allFound = 0;
                        break;
                    }
                }
                if (allFound != 0) {
                    player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                    if (player->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
                        mInitiator = 0;
                        mPartnerCount = 0;
                        mType = TYPE_OTHERS_DOWN;
                        mVoiceType = 0;
                        mState = STATE_ENTER_BATTLE;
                    } else {
                        mTimer = 300.0f;
                    }
                }
            }
        }
    } else {
        mTimer = 300.0f;
    }
    return;
}

// How far the scene is faded in: 1 when nothing covers the screen.
static inline f32 getFadeRate() {
    return 1.0f - gmScene->getFadeColor()->a;
}

static inline bool isPartyBusy() {
    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player != nullptr && isActorBusy(player)) {
            return true;
        }
    }
    return false;
}

// Start: roll the chance (by type and tension of the actor, type 2 adds a status bonus), remember who begins and
// who answers, show the cue and wait for the first voice.
void CSuddenCommu::tryStart(int playerIdx, int type, cf::CfObjectActor* player, int bonus) {
    // Chance of a start by kind, indexed by the number of statuses. A table of the function: one at file scope is read
    // before mVoiceType is stored.
    static u8 sType0Thresholds[8] = { 15, 10, 5, 10, 15 };
    static u8 sType1Thresholds[8] = { 0, 3, 5, 10 };
    static u8 sType2Thresholds[8] = { 20, 15, 5, 10 };
    static u8 sType3Thresholds[8] = { 0, 10, 15, 50 };

    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) return;
    // Roll against the per-type threshold; bonus is taken off the roll.
    int chance = ml::math::mtRand(100) - bonus;
    if (chance < 0) chance = 0;
    mType = type;
    mVoiceType = type;
    int thresh;  // int: the value of the table is not narrowed again
    if (type == TYPE_MISS) {
        thresh = sType0Thresholds[player->getTensionLevel()];
    }
    if (type == TYPE_CRITICAL) {
        thresh = sType1Thresholds[player->getTensionLevel()];
    }
    if (type == TYPE_EVADE) {
        thresh = sType2Thresholds[player->getTensionLevel()];
        cf::CActorParamStatusTable* obj = player->statusTable();
        if (obj != nullptr) {
            s32 v;
            if (obj->GetSum(0x6a, &v) != 0) thresh += v;
        }
    }
    if (type == TYPE_DEFEAT) {
        thresh = sType3Thresholds[player->getTensionLevel()];
        mVoiceType = 1;
    }
    if (chance >= thresh) return;
    mPartnerCount = 0;
    int found = 0;
    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* p = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (p == nullptr) continue;
        // Any busy party member aborts the whole commu start.
        if (isActorBusy(p)) {
            return;
        }
        if (playerIdx == i) {
            mInitiator = i;
            found = 1;
        } else {
            mPartners[mPartnerCount] = i;
            mPartnerCount = mPartnerCount + 1;
        }
    }
    if (mPartnerCount == 0 || found == 0) return;
    // Two partners answer in random order.
    if (mPartnerCount == 2 && ml::math::mtRand(2) != 0) {
        s16 t = mPartner1;
        mPartner1 = mPartner2;
        mPartner2 = t;
    }
    if (player->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
        mState = STATE_ENTER_BATTLE;
    } else {
        mTimer = 300.0f;
    }
}

void CSuddenCommu::idleNop() {}

// Battle-state entry (mode 2/3): refresh the actor enum lists, fade the BGM,
// retire the old voice id and pick the next one, attach a voice-cue object to
// player 0, then arm the commu via playCue.
void CSuddenCommu::enterBattle() {
    markCommuVoices();
    cf::CBattleManager::getInstance()->applyTimeScale(0.2f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
        cf::CBattleManager::TIME_SCALE_ACTORS | cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
    cf::CCharVoiceMan::playNodeById(mVoiceId);
    mVoiceId = cf::CCharVoiceMan::allocCommuVoiceId();
    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player != nullptr) {
        cf::CfObjectEff* cue = CTaskGameEff::bindIndexedEffect(0xC0, player);
        mCue = cue;
        if (cue != nullptr) {
            cue->setActSpeed(5.0f);
            mCue->mListener = this;
            cf::CfSoundMan::playActorSound(0, 0x8e, 0, 0, 1.0f);
        }
    }
    mCueTimer = 0.0f;
    mFlags |= COMMU_CUE;
    playCue(mInitiator, CUE_CALL);
    if (mType != TYPE_OTHERS_DOWN)
        mState = STATE_WAIT_START;
    else
        mState = STATE_SHOW_CUE;
}

// When the voice is over, lets the initiator or the first partner answer and shows the cue.
void CSuddenCommu::waitStart() {
    bool missing = !cf::CCharVoiceMan::isNodeActive(mVoiceId);
    if (missing) {
        if (mInitiator != 0)
            playCue(0, CUE_ANSWER);
        else if (mPartner1 != 0)
            playCue(mPartner1, CUE_ANSWER);
        mState = STATE_SHOW_CUE;
    }
}

// When the voice is over, the button can be pressed.
void CSuddenCommu::waitCue() {
    bool missing = !cf::CCharVoiceMan::isNodeActive(mVoiceId);
    if (missing) {
        mState = STATE_WAIT_INPUT;
    }
}

// Waits for the result of the button and picks what happens.
void CSuddenCommu::waitInput() {
    u32 flags = mFlags;
    if ((flags & (COMMU_BEST | COMMU_GOOD | COMMU_MISSED)) == 0) return;
    if (flags & COMMU_BEST) {
        mFlags |= COMMU_FOLLOW_UP;
        tallyParty();
    } else if (flags & COMMU_GOOD) {
        tallyParty();
    } else {
        resolvePhaseState();
    }
}

void CSuddenCommu::playPartner1Voice() {
    playCue(mPartner1, CUE_PARTNER1);
    mState = STATE_WAIT_PARTNER1;
}

// When the voice is over, the second partner speaks too if there is one and the button was timed best.
void CSuddenCommu::waitPartner1() {
    bool missing = !cf::CCharVoiceMan::isNodeActive(mVoiceId);
    if (missing) {
        if (mPartnerCount == 1 || (mFlags & COMMU_FOLLOW_UP) == 0) {
            mState = STATE_CLOSING_VOICE;
        } else {
            mState = STATE_PARTNER2_VOICE;
        }
    }
}

void CSuddenCommu::playPartner2Voice() {
    playCue(mPartner2, CUE_PARTNER2);
    mState = STATE_WAIT_PARTNER2;
}

void CSuddenCommu::waitPartner2() {
    bool missing = !cf::CCharVoiceMan::isNodeActive(mVoiceId);
    if (missing) {
        mState = STATE_CLOSING_VOICE;
    }
}

void CSuddenCommu::playClosingVoice() {
    playCue(mInitiator, CUE_CLOSING);
    mState = STATE_WAIT_CLOSING;
}

void CSuddenCommu::waitClosing() {
    bool missing = !cf::CCharVoiceMan::isNodeActive(mVoiceId);
    if (missing) {
        mState = STATE_RESET;
    }
}

void CSuddenCommu::playFailureVoice() {
    playCue(mInitiator, CUE_FAILURE);
    mState = STATE_WAIT_FAILURE;
}

void CSuddenCommu::waitFailure() {
    bool missing = !cf::CCharVoiceMan::isNodeActive(mVoiceId);
    if (missing) {
        mState = STATE_RESET;
    }
}

// Commu-state initializer (same reset shape as resetPairingState) preceded by a
// battle-manager voice-volume call that retires cue id 0x13.
void CSuddenCommu::initResetState() {
    cf::CBattleManager::getInstance()->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
        cf::CBattleManager::TIME_SCALE_ACTORS | cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
    resetPairingState();
}

// Update of one frame before the state is run: resets when an actor gets a bad status or the scene changes, counts the
// cue down, opens the window for the button and reads it. Returns 1 when the state must not run any more.
int CSuddenCommu::tickActive() {
    if (mState != STATE_IDLE) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        int camRun = 0;
        int ended = 0;
        if (player != nullptr) {
            camRun = 1;
            if (mType == TYPE_OTHERS_DOWN) {
                if (isActorBusy(player)) {
                    // Busy actor: retire the voice, reset the commu state, and
                    // drop out of the camera path for this frame.
                    clearCommuVoices();
                    cf::CBattleManager::getInstance()->applyTimeScale(1.0f,
                        cf::CBattleManager::TIME_SCALE_MAP_OBJECTS | cf::CBattleManager::TIME_SCALE_ACTORS |
                        cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
                    initResetState();
                    camRun = 0;
                }
            } else {
                if (isPartyBusy()) {
                    clearCommuVoices();
                    cf::CBattleManager::getInstance()->applyTimeScale(1.0f,
                        cf::CBattleManager::TIME_SCALE_MAP_OBJECTS | cf::CBattleManager::TIME_SCALE_ACTORS |
                        cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
                    initResetState();
                    camRun = 0;
                }
            }
        } else {
            // No lead player: nothing to drive, end the commu frame.
            ended = 1;
        }
        if (camRun != 0) {
            // Camera gate: the mask test short-circuits the distance check.
            if ((gmGameFlags & GAME_MASK_BUSY) != 0 || getFadeRate() < 1.0f) {
                // Camera reached the commu target: full reset and mark ended.
                clearCommuVoices();
                cf::CBattleManager::getInstance()->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
                    cf::CBattleManager::TIME_SCALE_ACTORS | cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
                initResetState();
                camRun = 0;
                ended = 1;
            }
        }
        if (camRun != 0) {
            u32 flags = mFlags;
            if (flags & COMMU_CUE) {
                // Cue countdown: tick the cue; on timeout open the zeal window
                // and move to the input phase.
                if (mCue != nullptr) {
                    mCue->setActSpeed(5.0f);
                }
                mCueTimer += gmScene->getFrameDelta();
                if (mCueTimer >= 30.0f) {
                    mFlags &= ~COMMU_CUE;
                    CUICfManager::queueZealMenu(2, 1.2f);
                    mCueTimer = 0.0f;
                    mFlags |= COMMU_INPUT;
                }
            } else if (flags & COMMU_INPUT) {
                // Input phase: keep the cue ticking while the pad is polled.
                if (mCue != nullptr) {
                    mCue->setActSpeed(5.0f);
                }
                mCueTimer += gmScene->getFrameDelta();
                // Read the button, end the cue and note which move follows.
                int padBit = 0;
                int moveSel = 0;
                CMenuZeal* winState = CMenuZeal::getInstance();
                if (winState != nullptr) {
                    CPad* pad = cf::CfGameManager::getCurrentPad();
                    if (cf::CfGameManager::isClassicController(-1) != 0) {
                        padBit = (pad->mHeldButtonFlags >> 22) & 1;
                    } else {
                        padBit = (pad->mHeldButtonFlags >> 5) & 1;
                    }
                    if (padBit == 0) return 0;
                    moveSel = winState->getZealResult();
                }
                if (mCue != nullptr) {
                    mCue->mListener = nullptr;
                    mCue->setSignal(1);
                    mCue->setActSpeed(1.0f);
                    mCue = nullptr;
                }
                if (padBit != 0) {
                    if (moveSel == 2) {
                        mFlags |= COMMU_FOLLOW_UP | COMMU_BEST;
                        winState->addEffect(1);
                    } else if (moveSel == 1) {
                        mFlags |= COMMU_GOOD;
                        winState->addEffect(0);
                    } else {
                        mFlags |= COMMU_MISSED;
                    }
                } else {
                    mFlags |= COMMU_MISSED;
                }
                clearCommuVoices();
                cf::CBattleManager::getInstance()->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_MAP_OBJECTS |
                    cf::CBattleManager::TIME_SCALE_ACTORS | cf::CBattleManager::TIME_SCALE_EFFECT_TASK);
                mFlags &= ~COMMU_INPUT;
            }
        } else {
            // No dispatch ran this frame: release the live cue. When the commu
            // just ended (ended set by the camera reset), stop it through
            // CfGameManager; otherwise release it through the char-effect API.
            if (mCue != nullptr) {
                mCue->mListener = nullptr;
                if (ended != 0) {
                    cf::CfGameManager::releaseObject(mCue);
                } else {
                    mCue->setSignal(1);
                }
                mCue = nullptr;
            }
            return 1;
        }
    } else {
        // Idle commu: clamp the timer while the window system is open, then
        // retire any attached cue.
        if (CMenuZeal::getInstance() != nullptr) {
            if (mTimer < 90.0f) mTimer = 90.0f;
        }
        if (mCue != nullptr) {
            mCue->mListener = nullptr;
            mCue->setSignal(1);
            mCue = nullptr;
        }
    }
    return 0;
}

// Tells every enemy and NPC that an encouragement runs. Two scopes, as each list ends at its own.
void CSuddenCommu::markCommuVoices() {
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_ENE, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList* list = holder.get();
            cf::CfObjectActor* actor =
                static_cast<cf::CfObjectActor*>(list->getObjectAt(i));
            actor->ring.mFlags |= cf::CAIActionRing::RING_STOPPED;
        }
    }
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList* list = holder.get();
            cf::CfObjectActor* actor =
                static_cast<cf::CfObjectActor*>(list->getObjectAt(i));
            actor->ring.mFlags |= cf::CAIActionRing::RING_STOPPED;
        }
    }
    // In steps, as the last store is not volatile: `|= 2` changes the code.
    u32 flags = mFlags;
    flags |= COMMU_PARTY_STOPPED;
    *(u32*)&mFlags = flags;
}

// Take the mark away again.
void CSuddenCommu::clearCommuVoices() {
    if (!(mFlags & COMMU_PARTY_STOPPED)) return;
    mFlags &= ~COMMU_PARTY_STOPPED;
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_ENE, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList* list = holder.get();
            cf::CfObjectActor* actor =
                static_cast<cf::CfObjectActor*>(list->getObjectAt(i));
            actor->clearHoldFlags();
        }
    }
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList* list = holder.get();
            cf::CfObjectActor* actor =
                static_cast<cf::CfObjectActor*>(list->getObjectAt(i));
            actor->clearHoldFlags();
        }
    }
}

// Voices of playCue, by the number of the party member - 1. name-guess.
static const u8 sPcSlot[11] = { 1, 2, 3, 4, 5, 6, 7, 3, 8, 1, 9 };
static const u16 sPartyVoice[9] = { 0x70E, 0x579, 0x579, 0x579, 0x579, 0x57A, 0x579, 0x579, 0x70E };
static const u16 sPartyVoiceAlt[9] = { 0x25B, 0x25E, 0x25E, 0x89F, 0x89D, 0xDB9, 0x89D, 0x195, 0xDAF };

// Picks the line for the current phase and hands it to the voice manager. `playerIdx` selects who speaks, `num` the
// phase: 0 = random line of a companion, 1 = random line from the mVoiceType table, 2 and 3 = fixed lines, 4 = line of
// the character, 5 = line from the party table.
void CSuddenCommu::playCue(int playerIdx, int num) {
    // Companion line ids of case 1 (+ mVoiceType * 100).
    static u16 sCompanionVoiceIds[3] = { 0x3EB, 0x3EC, 0x3EE };

    cf::CfObjectActor* player1 = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(playerIdx));
    int result = -1;
    switch (num) {
    case CUE_CALL: {
        int r = ml::math::mtRand(2);
        int scaled = r + mVoiceType * 100;
        result = scaled + 0x3E9;
        break;
    }
    case CUE_PARTNER1:
        int rand;
        if (mType != TYPE_MISS)
            rand = ml::math::mtRand(3);
        else
            rand = ml::math::mtRand(2);
        result = sCompanionVoiceIds[rand] + mVoiceType * 100;
        break;
    case CUE_FAILURE:
        result = mVoiceType * 100 + 0x3EE;
        break;
    case CUE_PARTNER2:
        result = mVoiceType * 100 + 0x3ED;
        break;
    case CUE_ANSWER: {
        cf::CfObjectActor* player2 = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(mInitiator));
        u16 chara2 = player2->mDataIndex;
        if (chara2 > 0xB) return;
        int base = (mVoiceType == 0) ? 0x214 : 0x20B;
        result = base + sPcSlot[chara2 - 1];
        if (player1->mDataIndex == cf::CHARA_REYN && chara2 == 6 &&
            cf::CfGameManager::getStoryProgress() < 0x91) {
            result = 0x1FA;
        }
        break;
    }
    case CUE_CLOSING: {
        u16 chara1 = player1->mDataIndex;
        if (chara1 > 0xB) return;
        int idx = sPcSlot[chara1 - 1] - 1;
        if (mVoiceType == 0)
            result = sPartyVoice[idx];
        else
            result = sPartyVoiceAlt[idx];
        break;
    }
    }
    cf::CCharVoiceMan::forwardNodeCall(mVoiceId, static_cast<cf::CfObjectMove*>(player1), result);
}

// State handlers, indexed by mState.
CSuddenCommu::StateFunc CSuddenCommu::sStateFuncs[14] = {
    (StateFunc)&CSuddenCommu::idleNop,
    (StateFunc)&CSuddenCommu::enterBattle,
    (StateFunc)&CSuddenCommu::waitStart,
    (StateFunc)&CSuddenCommu::waitCue,
    (StateFunc)&CSuddenCommu::waitInput,
    (StateFunc)&CSuddenCommu::playPartner1Voice,
    (StateFunc)&CSuddenCommu::waitPartner1,
    (StateFunc)&CSuddenCommu::playPartner2Voice,
    (StateFunc)&CSuddenCommu::waitPartner2,
    (StateFunc)&CSuddenCommu::playClosingVoice,
    (StateFunc)&CSuddenCommu::waitClosing,
    (StateFunc)&CSuddenCommu::playFailureVoice,
    (StateFunc)&CSuddenCommu::waitFailure,
    (StateFunc)&CSuddenCommu::initResetState,
};
