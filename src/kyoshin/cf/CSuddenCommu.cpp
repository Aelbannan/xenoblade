#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include <types.h>
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/cf/CBattleManager.hpp"

#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CfSoundMan.hpp" // cf::CfSoundMan::playActorSound
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CCharEffect.hpp" // setSignal (cue release)
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp" // CfObjectImplPc::mChainPick (player mImpl)
#include "kyoshin/cf/object/CfObjectEff.hpp" // voice-cue effect (mCue)
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/CUICfManager.hpp"

// Voice-manager imports (voice/CCharVoiceMan.cpp).
int CCharVoiceMan_IsNodeActive(u32 arg);
void CCharVoiceMan_PlayNodeById(u32 arg);
int CCharVoiceMan_AllocCommuVoiceId();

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
    if (actor->hasActorStatus(0x1c)) return true;
    if (actor->hasActorStatus(0x16)) return true;
    if (actor->hasActorStatus(0x17)) return true;
    if (actor->hasActorStatus(0x18)) return true;
    if (actor->hasActorStatus(0x1a)) return true;
    if (actor->hasActorStatus(0x19)) return true;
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
    mState = 0;
    mInitiator = -1;
    mPartner1 = -1;
    mPartner2 = -1;
    mPartnerCount = 0;
    mType = 0;
    mVoiceType = 0;
    CCharVoiceMan_PlayNodeById(mVoiceId);
    mVoiceId = -1;
    mTimer = 450.0f;
    // Non-volatile final store: a volatile one makes MWCC hoist the LR
    // restore above the callee-saved loads; retail restores them first.
    *(u32*)&mFlags = 0;
}

void CSuddenCommu::releaseEffect(CfObjectEff* eff) { mCueRaw = 0; }

// Sudden-commu per-frame driver: only runs while the CfGameManager singleton
// is absent (getInstance() == 0); otherwise just re-arms (rearmTimer) and
// ticks (tickActive), then dispatches the handler selected by mState
// through sStateFuncs.
void CSuddenCommu::driveFrame() {
    if (cf::CfGameManager::isSceneLoading() != 0) return;
    rearmTimer();
    if (tickActive() != 0) return;
    (this->*sStateFuncs[mState])();
}

unsigned long CSuddenCommu::isStateActive() {
    unsigned long v = mState;
    return !!v;
}

// Whether an encouragement may start: none is running and neither the battle nor the voices are busy.
int CSuddenCommu::canStart() {
    if (mState != 0) return 0;
    bool voiceRes = (getGameFlag(FLAG_TUTORIAL_SUDDEN_COMMU) == 0);
    if (voiceRes) return 0;
    if (cf::CBattleManager::getInstance()->mChain.mHead.field_2 != cf::CHAIN_STATE_IDLE) return 0;
    if (cf::CBattleManager::getInstance()->mChainState.field_0 != 0) return 0;
    if ((mFlags & 1) == 0) return 0;
    CGimmickGlobal* global = getGimmickGlobal();
    if (global->mFlags & 2) return 0;
    if (GetZealObjPtr() != 0) return 0;
    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player == 0) return 0;
    if (sSuddenCommuSpecialPcId == player->mDataIndex) {
        // Both the A (0xA) and B (0xB) voice probes must be idle before the
        // commu can start; then the current voice action must be in the 7..9
        // window (anything else means the commu is blocked).
        if (player->hasActorStatus(0xA) != 0 ||
            player->hasActorStatus(0xB) != 0) {
            // Commu armed: the current voice action must be in the 7..9 window
            // (anything else means the commu is blocked).
            if (player->getActionNo() >= 7 &&
                player->getActionNo() <= 9) return 0;
        }
    }
    return 1;
}

// Reward of a successful encouragement: party gauge, tension, affinity and the status effects of the three members.
// Afterwards the state is reset (type 4) or the partners are asked.
void CSuddenCommu::tallyParty() {
    u32 total = sSuddenCommuGaugeBase;

    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player == 0) continue;
        cf::CActorParamStatusTable* obj = player->statusTable();
        if (obj == 0) continue;

        s32 stat;
        f32 statF;
        if (obj->QuerySumFloat(0x34, &stat, &statF) != 0) {
            cf::CBattleStateEntry cmd;
            std::memset(&cmd, 0, sizeof(cmd));
            cmd.mId = 2;
            cmd.mValue = stat;
            cmd.mTimeLeft = statF;
            for (int j = 0; j < 3; j++) {
                cf::CfObjectActor* other = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(j));
                if (other == 0) continue;
                if (other->isDead() == 0) {
                    cf::CBattleManager::getInstance()->fireActorEvent918(other, &cmd, 0x34);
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
                if (other == 0) continue;
                if (other->isDead() == 0) {
                    f32 res = cf::CBattleManager::getInstance()->calcBattleDamage(0, other, 0);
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
        if (mFlags & 0x4) total += 0x19;
        cf::CBattleManager::getInstance()->mPartyGauge.addClamped(total);
    }

    if (mType == 4) {
        initResetState();
        if (player0 != 0) {
            if (player0->hasActorStatus(0x803)) {
                player0->setTensionLevel(4);
            }
        }
    } else {
        mState = 5;
        if (player0 != 0) {
            if (player0->hasActorStatus(0x803)) {
                if (mType == 0) {
                    if (player0->getTensionLevel() == 0) {
                        player0->initTension();
                    }
                } else {
                    if (player0->getTensionLevel() == 3) {
                        player0->setTensionLevel(4);
                    } else if (player0->getTensionLevel() == 0) {
                        player0->initTension();
                    }
                }
            }
        }
        int limit = mFlags & 0x4 ? 0x1E : 0xA;
        cf::CfObjectActor* partner = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(mInitiator));
        if (partner != 0) {
            for (int j = 0; j < 3; j++) {
                if (mInitiator == j) continue;
                cf::CfObjectActor* other = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(j));
                if (other == 0) continue;
                cf::CfGameManager::addAffinity(partner->mDataIndex, other->mDataIndex, limit);
            }
        }
    }
    SysWinLog_TickCounter5A();
}

// End of an encouragement without success: the initiator says something or loses tension, then reset.
void CSuddenCommu::resolvePhaseState() {
    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(mInitiator));
    if (player != 0) {
        s16 state = mType;
        if (state == 4) {
            initResetState();
            // Probe the actor's current voice action; a hit kicks vf314.
            if (player->hasActorStatus(0x803)) {
                player->initTension();
            }
        } else if (state == 0) {
            mState = 0xB;
            if (player->hasActorStatus(0x803)) {
                if (player->getTensionLevel() == 1) {
                    player->setTensionLevel(0);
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
    if (canStart() == 0) return;
    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player == 0) continue;
        if (player != attacker) continue;
        if (target->getHp() <= 0.0f) {
            _reslist_node<cf::CfObjectActor*>* node;
            int count;
            _reslist_node<cf::CfObjectActor*>* head =
                cf::CBattleManager::getInstance()->mActorList3.mStartNodePtr;
            count = 0;
            for (node = head->mNext; node != head; node = node->mNext) {
                count++;
            }
            if (count <= 1) return;
            int arg5 = 0;
            if (!(move->mFlags[1].flags & 0x200)) arg5 = 0x19;
            tryStart(i, 3, player, arg5);
            return;
        } else {
            u32 flags = move->mFlags[0].flags;
            if (flags & 0x100) {
                tryStart(i, 1, player, 0);
                return;
            }
            if (!(flags & 0x40)) return;
            if ((s32)target->getFamily() == 1 ||
                (s32)target->getFamily() == 2) {
                tryStart(i, 0, player, 0);
                return;
            }
            return;
        }
    }
}

// Encouragement after an attack on a party member.
void CSuddenCommu::dispatchPartner(cf::CfObjectActor* attacker, cf::CfObjectActor* target) {
    if (canStart() == 0) return;
    int mode;
    cf::CfObjectActor* match;
    if (target->mKindFlags & cf::CfObject::KIND_PC) {
        mode = 2;
        match = target;
    } else {
        mode = 0;
        match = attacker;
    }
    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player == 0) continue;
        if (player != match) continue;
        tryStart(i, mode, player, 0);
        break;
    }
}

// Count the time until the party members encourage each other again. Only while nobody has a bad status and at least
// two members are free.
void CSuddenCommu::rearmTimer() {
    // One variable for all probes, as in retail.
    cf::CfObjectActor* player;
    mFlags &= ~1;
    if (cf::CfGameManager::isInBattle() != 0) {
        mTimer -= 1.0f;
        if (cf::CfGameManager::getPlayer(0) != 0) {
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

            int flag29 = 1;
            int count28 = 1;
            for (int i = 1; i < 3; i++) {
                player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
                if (player == 0) continue;
                if (isActorBusy(player)) flag29 = 0;
                if (player->mDataIndex == 0xa) return;
                count28++;
            }
            if (flag29 != 0 && count28 >= 2) {
                mFlags |= 1;
            } else if (mState == 0) {
                bool voiceRes = (getGameFlag(FLAG_TUTORIAL_SUDDEN_COMMU) == 0);
                if (voiceRes) return;
                if (cf::CBattleManager::getInstance()->mChain.mHead.field_2 != cf::CHAIN_STATE_IDLE) return;
                if (cf::CBattleManager::getInstance()->mChainState.field_0 != 0) return;
                if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0) return;
                if (getGimmickGlobal()->mFlags & 2) return;
                cf::CfObjectActor* pG = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                if (pG == 0) return;
                if (sSuddenCommuSpecialPcId == pG->mDataIndex) {
                    if (pG->hasActorStatus(0xa) != 0 ||
                        pG->hasActorStatus(0xb) != 0) {
                        if (pG->getActionNo() >= 7 &&
                            pG->getActionNo() <= 9) return;
                    }
                }
                if (pG->getTensionLevel() > 1) return;
                int allFound = 1;
                for (int i2 = 1; i2 < 3; i2++) {
                    player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i2));
                    if (player == 0) continue;
                    if (player->hasActorStatus(0x1c) == 0) {
                        allFound = 0;
                        break;
                    }
                }
                if (allFound != 0) {
                    player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                    if (player->hasActorStatus(0x803) != 0) {
                        mInitiator = 0;
                        mPartnerCount = 0;
                        mType = 4;
                        mVoiceType = 0;
                        mState = 1;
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
        if (player != 0 && isActorBusy(player)) {
            return true;
        }
    }
    return false;
}

// Start: roll the chance (by type and tension of the actor, type 2 adds a status bonus), remember who begins and
// who answers, show the cue and wait for the first voice.
void CSuddenCommu::tryStart(int playerIdx, int type, cf::CfObjectActor* player, int arg5) {
    // Start-roll thresholds per commu type, indexed by status count. Local to the function: retail reads
    // them past the mVoiceType store, which it does not do for a table at file scope.
    static u8 sType0Thresholds[8] = { 15, 10, 5, 10, 15 };
    static u8 sType1Thresholds[8] = { 0, 3, 5, 10 };
    static u8 sType2Thresholds[8] = { 20, 15, 5, 10 };
    static u8 sType3Thresholds[8] = { 0, 10, 15, 50 };

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0) return;
    // Roll against the per-type threshold; arg5 lowers the chance.
    int chance = ml::math::mtRand(100) - arg5;
    if (chance < 0) chance = 0;
    mType = type;
    mVoiceType = type;
    int thresh; // int: retail keeps the table byte in a full register
    // (no rlwinm re-mask after the += below).
    if (type == 0) {
        thresh = sType0Thresholds[player->getTensionLevel()];
    }
    if (type == 1) {
        thresh = sType1Thresholds[player->getTensionLevel()];
    }
    if (type == 2) {
        thresh = sType2Thresholds[player->getTensionLevel()];
        cf::CActorParamStatusTable* obj = player->statusTable();
        if (obj != 0) {
            s32 v;
            if (obj->GetSum(0x6a, &v) != 0) thresh += v;
        }
    }
    if (type == 3) {
        thresh = sType3Thresholds[player->getTensionLevel()];
        mVoiceType = 1;
    }
    if (chance >= thresh) return;
    mPartnerCount = 0;
    int found = 0;
    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* p = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (p == 0) continue;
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
    s16 queued = mPartnerCount;
    if (queued == 0 || found == 0) return;
    // Two partners answer in random order.
    if (queued == 2 && ml::math::mtRand(2) != 0) {
        s16 t = mPartner1;
        mPartner1 = mPartner2;
        mPartner2 = t;
    }
    if (player->hasActorStatus(0x803)) {
        mState = 1;
    } else {
        mTimer = 300.0f;
    }
}

void CSuddenCommu::idleNop() {}

// Battle-state entry (mode 2/3): refresh the actor enum lists, fade the BGM,
// retire the old voice id and pick the next one, attach a voice-cue object to
// player 0, then arm the commu via playCue.
void CSuddenCommu::enterBattle() {
    cf::CfObjectEff* cue;
    markCommuVoices();
    cf::CBattleManager::getInstance()->refreshBattleActors(0.2f, 0x13);
    CCharVoiceMan_PlayNodeById(mVoiceId);
    mVoiceId = CCharVoiceMan_AllocCommuVoiceId();
    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player != 0) {
        cue = (cf::CfObjectEff*)bindIndexedEffect(0xC0, static_cast<cf::CfObjectMove*>(player));
        mCue = cue;
        if (cue != 0) {
            cue->setActSpeed(5.0f);
            mCue->mListener = this;
            cf::CfSoundMan::playActorSound(0, 0x8e, 0, 0, 1.0f);
        }
    }
    // Written in three steps: retail stores mCueTimer between the change and the store of the flags.
    u32 flags = mFlags | 0x10;
    mCueTimer = 0.0f;
    mFlags = flags;
    playCue(mInitiator, 0);
    if (mType != 4)
        mState = 2;
    else
        mState = 3;
}

// State 1: when the voice is over, let the initiator or the first partner answer and go to state 3.
void CSuddenCommu::gatePhaseTo3() {
    bool missing = !CCharVoiceMan_IsNodeActive(mVoiceId);
    if (missing) {
        if (mInitiator != 0)
            playCue(0, 4);
        else if (mPartner1 != 0)
            playCue(mPartner1, 4);
        mState = 3;
    }
}

// When the voice is over, go to state 4.
void CSuddenCommu::gatePhaseTo4() {
    bool missing = !CCharVoiceMan_IsNodeActive(mVoiceId);
    if (missing) {
        mState = 4;
    }
}

// Pick the result by the flags the player's input set: 0x20 success with the follow-up move, 0x40 success, otherwise
// failure.
void CSuddenCommu::dispatchFlags() {
    u32 flags = mFlags;
    if ((flags & 0xE0) == 0) return;
    if (flags & 0x20) {
        mFlags |= 0x4;
        tallyParty();
    } else if (flags & 0x40) {
        tallyParty();
    } else {
        resolvePhaseState();
    }
}

void CSuddenCommu::playPartnerCue6() {
    playCue(mPartner1, 1);
    mState = 6;
}

// When the voice is over, go to state 7 or 9, depending on the result and the type.
void CSuddenCommu::branchGate7or9() {
    bool missing = !CCharVoiceMan_IsNodeActive(mVoiceId);
    if (missing) {
        if (mPartnerCount == 1 || (mFlags & 0x4) == 0) {
            mState = 9;
        } else {
            mState = 7;
        }
    }
}

void CSuddenCommu::playPartnerCue8() {
    playCue(mPartner2, 3);
    mState = 8;
}

void CSuddenCommu::gatePhase9Plain() {
    bool missing = !CCharVoiceMan_IsNodeActive(mVoiceId);
    if (missing) {
        mState = 9;
    }
}

void CSuddenCommu::playInitiatorCue10() {
    playCue(mInitiator, 5);
    mState = 10;
}

void CSuddenCommu::voiceEndGateA() {
    bool missing = !CCharVoiceMan_IsNodeActive(mVoiceId);
    if (missing) {
        mState = 0xD;
    }
}

void CSuddenCommu::playInitiatorCue12() {
    playCue(mInitiator, 2);
    mState = 12;
}

void CSuddenCommu::voiceEndGateB() {
    bool missing = !CCharVoiceMan_IsNodeActive(mVoiceId);
    if (missing) {
        mState = 0xD;
    }
}

// Commu-state initializer (same reset shape as resetPairingState) preceded by a
// battle-manager voice-volume call that retires cue id 0x13.
void CSuddenCommu::initResetState() {
    cf::CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x13);
    resetPairingState();
}

// Update of one frame before the state is run: resets when an actor gets a bad status or the scene changes, counts the
// cue down, opens the window for the button and reads it. Returns 1 when the state must not run any more.
int CSuddenCommu::tickActive() {
    int camRun;
    int ended;
    cf::CfObjectActor* player;
    if (mState != 0) {
        player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        camRun = 0;
        ended = 0;
        if (player != 0) {
            camRun = 1;
            if (mType == 4) {
                if (isActorBusy(player)) {
                    // Busy actor: retire the voice, reset the commu state, and
                    // drop out of the camera path for this frame.
                    clearCommuVoices();
                    cf::CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x13);
                    initResetState();
                    camRun = 0;
                }
            } else {
                if (isPartyBusy()) {
                    clearCommuVoices();
                    cf::CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x13);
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
            if ((gmGameFlags & 0xAFA40000) != 0 || getFadeRate() < 1.0f) {
                // Camera reached the commu target: full reset and mark ended.
                clearCommuVoices();
                cf::CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x13);
                initResetState();
                camRun = 0;
                ended = 1;
            }
        }
        if (camRun != 0) {
            u32 flags = mFlags;
            if (flags & 0x10) {
                // Cue countdown: tick the cue; on timeout open the zeal window
                // and move to the input phase (0x8).
                if (mCue != 0) {
                    mCue->setActSpeed(5.0f);
                }
                mCueTimer += gmScene->getFrameDelta();
                if (mCueTimer >= 30.0f) {
                    mFlags &= ~0x10;
                    CUICfManager::queueZealMenu(2, 1.2f);
                    mCueTimer = 0.0f;
                    mFlags |= 0x8;
                }
            } else if (flags & 0x8) {
                // Input phase: keep the cue ticking while the pad is polled.
                if (mCue != 0) {
                    mCue->setActSpeed(5.0f);
                }
                mCueTimer += gmScene->getFrameDelta();
                // Read the button, end the cue and note which move follows.
                int padBit = 0;
                int moveSel = 0;
                CMenuZeal* winState = GetZealObjPtr();
                if (winState != 0) {
                    CPad* pad = cf::CfGameManager::getCurrentPad();
                    if (cf::CfGameManager::isClassicController(-1) != 0) {
                        padBit = (pad->mHeldButtonFlags >> 22) & 1;
                    } else {
                        padBit = (pad->mHeldButtonFlags >> 5) & 1;
                    }
                    if (padBit == 0) return 0;
                    moveSel = winState->getZealResult();
                }
                if (mCue != 0) {
                    mCue->mListener = 0;
                    mCue->setSignal(1);
                    mCue->setActSpeed(1.0f);
                    mCue = 0;
                }
                if (padBit != 0) {
                    if (moveSel == 2) {
                        mFlags |= 0x24;
                        AddZealEffect(winState, 1);
                    } else if (moveSel == 1) {
                        mFlags |= 0x40;
                        AddZealEffect(winState, 0);
                    } else {
                        mFlags |= 0x80;
                    }
                } else {
                    mFlags |= 0x80;
                }
                clearCommuVoices();
                cf::CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x13);
                mFlags &= ~0x8;
            }
        } else {
            // No dispatch ran this frame: release the live cue. When the commu
            // just ended (ended set by the camera reset), stop it through
            // CfGameManager; otherwise release it through the char-effect API.
            if (mCue != 0) {
                mCue->mListener = 0;
                if (ended != 0) {
                    cf::CfGameManager::releaseObject(mCue);
                } else {
                    mCue->setSignal(1);
                }
                mCue = 0;
            }
            return 1;
        }
    } else {
        // Idle commu: clamp the timer while the window system is open, then
        // retire any attached cue.
        if (GetZealObjPtr() != 0) {
            if (mTimer < 90.0f) mTimer = 90.0f;
        }
        if (mCue != 0) {
            mCue->mListener = 0;
            mCue->setSignal(1);
            mCue = 0;
        }
    }
    return 0;
}

// Tell every enemy and NPC that an encouragement runs. Two scopes, because retail ends each list at its own.
void CSuddenCommu::markCommuVoices() {
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x100, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList* list = holder.get();
            cf::CfObjectActor* actor =
                static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(list->getObjectAt(i)));
            actor->ring.unk4 |= 0x2;
        }
    }
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x20, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList* list = holder.get();
            cf::CfObjectActor* actor =
                static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(list->getObjectAt(i)));
            actor->ring.unk4 |= 0x2;
        }
    }
    // Written in three steps so that the last store is a plain one, as in retail.
    u32 flags = mFlags;
    flags |= 0x2;
    *(u32*)&mFlags = flags;
}

// Take the mark away again.
void CSuddenCommu::clearCommuVoices() {
    if (!(mFlags & 0x2)) return;
    mFlags &= ~0x2;
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x100, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList* list = holder.get();
            cf::CfObjectActor* actor =
                static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(list->getObjectAt(i)));
            actor->clearRingBits0006();
        }
    }
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x20, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList* list = holder.get();
            cf::CfObjectActor* actor =
                static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(list->getObjectAt(i)));
            actor->clearRingBits0006();
        }
    }
}

// Voices of playCue, by the number of the party member - 1. name-guess.
static const u8 sPcSlot[11] = { 1, 2, 3, 4, 5, 6, 7, 3, 8, 1, 9 };
static const u16 sPartyVoice[9] = { 0x70E, 0x579, 0x579, 0x579, 0x579, 0x57A, 0x579, 0x579, 0x70E };
static const u16 sPartyVoiceAlt[9] = { 0x25B, 0x25E, 0x25E, 0x89F, 0x89D, 0xDB9, 0x89D, 0x195, 0xDAF };

// Pick the battle-voice id for the commu's current phase and hand it to the
// voice manager (CCharVoiceMan_ForwardNodeCall). `playerIdx` selects the actor whose spot the
// voice is attached to; `num` selects the phase table: 0 = random companion
// line, 1 = random entry from the mVoiceType table, 2/3 = fixed ids, 4 =
// character-specific (matches partner voice ids), 5 = party table.
// Written as an if/else chain (retail emits a compare chain, not a jumptable).
void CSuddenCommu::playCue(int playerIdx, int num) {
    // Companion line ids of case 1 (+ mVoiceType * 100).
    static u16 sCompanionVoiceIds[3] = { 0x3EB, 0x3EC, 0x3EE };

    cf::CfObjectActor* player1 = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(playerIdx));
    int result = -1;
    switch (num) {
    case 0: {
        int r = ml::math::mtRand(2);
        int scaled = r + mVoiceType * 100;
        result = scaled + 0x3E9;
        break;
    }
    case 1:
        int rand;
        if (mType != 0)
            rand = ml::math::mtRand(3);
        else
            rand = ml::math::mtRand(2);
        result = sCompanionVoiceIds[rand] + mVoiceType * 100;
        break;
    case 2:
        result = mVoiceType * 100 + 0x3EE;
        break;
    case 3:
        result = mVoiceType * 100 + 0x3ED;
        break;
    case 4: {
        cf::CfObjectActor* player2 = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(mInitiator));
        u16 v2 = player2->mDataIndex;
        if (v2 > 0xB) return;
        int base = (mVoiceType == 0) ? 0x214 : 0x20B;
        result = base + sPcSlot[v2 - 1];
        if (player1->mDataIndex == 2 && v2 == 6 &&
            cf::CfGameManager::getStoryProgress() < 0x91) {
            result = 0x1FA;
        }
        break;
    }
    case 5: {
        u16 v1 = player1->mDataIndex;
        if (v1 > 0xB) return;
        int idx = sPcSlot[v1 - 1] - 1;
        if (mVoiceType == 0)
            result = sPartyVoice[idx];
        else
            result = sPartyVoiceAlt[idx];
        break;
    }
    }
    CCharVoiceMan_ForwardNodeCall(mVoiceId, static_cast<cf::CfObjectMove*>(player1), result);
}

// State handlers, indexed by mState.
CSuddenCommu::StateFunc CSuddenCommu::sStateFuncs[14] = {
    (StateFunc)&CSuddenCommu::idleNop,
    (StateFunc)&CSuddenCommu::enterBattle,
    (StateFunc)&CSuddenCommu::gatePhaseTo3,
    (StateFunc)&CSuddenCommu::gatePhaseTo4,
    (StateFunc)&CSuddenCommu::dispatchFlags,
    (StateFunc)&CSuddenCommu::playPartnerCue6,
    (StateFunc)&CSuddenCommu::branchGate7or9,
    (StateFunc)&CSuddenCommu::playPartnerCue8,
    (StateFunc)&CSuddenCommu::gatePhase9Plain,
    (StateFunc)&CSuddenCommu::playInitiatorCue10,
    (StateFunc)&CSuddenCommu::voiceEndGateA,
    (StateFunc)&CSuddenCommu::playInitiatorCue12,
    (StateFunc)&CSuddenCommu::voiceEndGateB,
    (StateFunc)&CSuddenCommu::initResetState,
};
