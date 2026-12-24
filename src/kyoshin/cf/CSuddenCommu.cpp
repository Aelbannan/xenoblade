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
// ml::math::mtRand(int) - mangles to the retail mtRand__Q22ml4mathFi.
#include "monolib/math/Random.hpp"
// NOTE: CVision.hpp omitted - its extern "C" __ct__16CfEnumListHolderFv(void*) clashes
// with the typed decl reachable via harness_catalog.hpp -> CfObjectImplMove.hpp.
#include "kyoshin/cf/CCharEffect.hpp" // setChildB59__ (cue release)
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp" // CfObjectImplPc::mChainPick (player mSubObj38)
#include "kyoshin/cf/object/CfObjectEff.hpp" // voice-cue effect (field_20p)
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/CUICfManager.hpp"

// Voice-manager imports (voice/CCharVoiceMan.cpp).
int CCharVoiceMan_IsNodeActive(u32 arg);
void CCharVoiceMan_PlayNodeById(u32 arg);
int CCharVoiceMan_AllocCommuVoiceId();

// Constants owned by this TU (retail .sdata 0x806625E0..0x80662610; the retail
// section is writable, so none of these are const). The tables that follow them
// there belong to tryStart and playCue.
// name-guess: behavioural names from their only readers; values and order
// are taken from the retail split object.
// tallyParty: party-gauge gain before the 0x61 stat bonuses are added.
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
    return static_cast<CfObjectImplPc*>(actor->mSubObj38)->mChainPick.mResult != 0;
}

// Constructor: clears the flag word, the voice id and the cue, then runs the
// common reset (resetPairingState, inlined here; the PlayNodeById call sees
// the just-parked -1 voice id).
cf::CSuddenCommu::CSuddenCommu() {
    field_24 = 0;
    field_10 = -1;
    field_20 = 0;
    resetPairingState();
}

// Commu state reset: clears the pairing/state fields and retires the current
// voice id, then parks the timer at 450 and zeroes the flag word.
void CSuddenCommu::resetPairingState() {
    field_14 = 0;
    field_4 = -1;
    field_6 = -1;
    field_8 = -1;
    field_A = 0;
    field_C = 0;
    field_E = 0;
    CCharVoiceMan_PlayNodeById(field_10);
    field_10 = -1;
    field_18 = 450.0f;
    // Non-volatile final store: a volatile one makes MWCC hoist the LR
    // restore above the callee-saved loads; retail restores them first.
    *(u32*)&field_24 = 0;
}

void CSuddenCommu::releaseEffect(CfObjectEff* eff) { field_20 = 0; }

// Sudden-commu per-frame driver: only runs while the CfGameManager singleton
// is absent (getInstance() == 0); otherwise just re-arms (rearmTimer) and
// ticks (tickActive), then dispatches the handler selected by field_14
// through sStateFuncs.
void CSuddenCommu::driveFrame() {
    if (cf::CfGameManager::isSceneLoading() != 0) return;
    rearmTimer();
    if (tickActive() != 0) return;
    (this->*sStateFuncs[field_14])();
}

unsigned long CSuddenCommu::isStateActive() {
    unsigned long v = field_14;
    return !!v;
}

// Sudden-commu availability gate. Returns 0 while the commu state machine is
// live (field_14 non-zero) or the battle/voice system is busy, 1 when the
// commu may start. Read-only - no side effects on self.
__declspec(noinline) int CSuddenCommu::canStart() {
    if (field_14 != 0) return 0;
    bool voiceRes = (CtrlRemote_TouchBitByArg(0x335F) == 0);
    if (voiceRes) return 0;
    if (cf::CBattleManager::getInstance()->mChain.mHead.field_2 != cf::CHAIN_STATE_IDLE) return 0;
    if (cf::CBattleManager::getInstance()->unk20C8.field_0 != 0) return 0;
    if ((field_24 & 1) == 0) return 0;
    CGimmickGlobal* global = getUnk80664658();
    if (global->mFlags & 2) return 0;
    if (GetZealObjPtr() != 0) return 0;
    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player == 0) return 0;
    if (sSuddenCommuSpecialPcId == player->unk8C_3) {
        // Both the A (0xA) and B (0xB) voice probes must be idle before the
        // commu can start; then the current voice action must be in the 7..9
        // window (anything else means the commu is blocked).
        if (player->hasActorStatus(0xA) != 0 ||
            player->hasActorStatus(0xB) != 0) {
            // Commu armed: the current voice action must be in the 7..9 window
            // (anything else means the commu is blocked).
            if ((s32)player->CActorParam_getBattleStats()->unk48 >= 7 &&
                (s32)player->CActorParam_getBattleStats()->unk48 <= 9) return 0;
        }
    }
    return 1;
}

// Sudden-commu voice-count sweep: for each of the three player slots, probe
// the battle object at +0x15E0 via CActorParamStatusTable::QuerySumFloat (0x34) and broadcast the
// command payload to every idle actor (vtable 0x2BC == 0); accumulate the
// 0x61 stat into the global voice count and, when the 0x47 stat is present,
// scale it (0.01f) and feed each idle actor's 0x11C slot with the
// truncated result. Then commit the count to the party gauge and either reset
// the commu state (field_C == 4) or re-arm the partner pairing.
//
__declspec(noinline) void CSuddenCommu::tallyParty() {
    u32 total = sSuddenCommuGaugeBase;

    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player == 0) continue;
        cf::CActorParamStatusTable* obj = player->getStatusTable();
        if (obj == 0) continue;

        s32 stat;
        f32 statF;
        if (obj->QuerySumFloat(0x34, &stat, &statF) != 0) {
            cf::CBattleStateEntry cmd;
            std::memset(&cmd, 0, sizeof(cmd));
            cmd.unk0C = 2;
            cmd.unk10 = stat;
            cmd.unk20 = statF;
            for (int j = 0; j < 3; j++) {
                cf::CfObjectActor* other = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(j));
                if (other == 0) continue;
                if (other->CActorParam_isBattleLocked() == 0) {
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
                if (other->CActorParam_isBattleLocked() == 0) {
                    f32 res = cf::CBattleManager::getInstance()->calcBattleDamage(0, other, 0);
                    f32 w = res * (prod * other->CActorParam_getDamageScale()) + 0.01f;
                    // Truncate -> back-to-float -> truncate -> back-to-float.
                    s32 i2 = (s32)w;
                    f32 g = (f32)i2;
                    s32 j2 = (s32)g;
                    other->CActorParam_addHp((f32)j2);
                }
            }
        }
    }

    cf::CfObjectActor* player0 = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(field_4));

    if (total != 0) {
        if (field_24 & 0x4) total += 0x19;
        cf::CBattleManager::getInstance()->unk194.addClamped(total);
    }

    if (field_C == 4) {
        initResetState();
        if (player0 != 0) {
            if (player0->hasActorStatus(0x803)) {
                player0->CActorParam_resetTensionState(4);
            }
        }
    } else {
        field_14 = 5;
        if (player0 != 0) {
            if (player0->hasActorStatus(0x803)) {
                if (field_C == 0) {
                    if (player0->CActorParam_getStatusCount() == 0) {
                        player0->CActorParam_initStatusCounter();
                    }
                } else {
                    if (player0->CActorParam_getStatusCount() == 3) {
                        player0->CActorParam_resetTensionState(4);
                    } else if (player0->CActorParam_getStatusCount() == 0) {
                        player0->CActorParam_initStatusCounter();
                    }
                }
            }
        }
        int limit = field_24 & 0x4 ? 0x1E : 0xA;
        cf::CfObjectActor* partner = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(field_4));
        if (partner != 0) {
            for (int j = 0; j < 3; j++) {
                if (field_4 == j) continue;
                cf::CfObjectActor* other = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(j));
                if (other == 0) continue;
                cf::CfGameManager::addTableValueWithClamp(partner->unk8C_3, other->unk8C_3, limit);
            }
        }
    }
    SysWinLog_TickCounter5A();
}

// Sudden-commu state dispatch (called from dispatchFlags when no 0x20/0x40
// flag is set). Player slot field_4 selects the actor; then on the actor:
// state 4 -> full reset + voice-action probe (0x803) and vf314 kick;
// state 0 -> record state 0xB, probe 0x803 and chain vf308/vf304;
// otherwise just reset. A missing player also resets.
__declspec(noinline) void CSuddenCommu::resolvePhaseState() {
    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(field_4));
    if (player != 0) {
        s16 state = field_C;
        if (state == 4) {
            initResetState();
            // Probe the actor's current voice action; a hit kicks vf314.
            if (player->hasActorStatus(0x803)) {
                player->CActorParam_initStatusCounter();
            }
        } else if (state == 0) {
            field_14 = 0xB;
            if (player->hasActorStatus(0x803)) {
                if (player->CActorParam_getStatusCount() == 1) {
                    player->CActorParam_resetTensionState(0);
                }
            }
        } else {
            initResetState();
        }
    } else {
        initResetState();
    }
}

// Sudden-commu attack trigger: gate on the attacker being player-controlled
// (+0x3F00 bit 0x2) and the partner-state helper, then scan the three player
// slots for the actor matching the attacker. Depending on the target's HP
// (vtable slot 0x128) against 0.0f and the move flag words,
// dispatch the commu (tryStart) with mode 3 / 1 / 0.
//
// OPEN RESIDUAL (us-801bc48c): retail ends the mode-0 arm with a DUPLICATED
// exit branch (`bl tryStart; b <epi>; b <epi>`) right before the loop
// latch; every dispatch path here exits the FUNCTION (retail `ble <epi>` on
// count<=1, not the latch). All high-level spellings tried (plain return,
// break, goto-shared-exit with multi-pred block, do{}while(0), else-return,
// negated-guard early return, materialized type, for(;;) wrapper) compile to
// byte-identical output with a single merged exit - MWCC threads them all.
// The missing 4B accounts for the whole remaining diff (10 shifted tail
// slots, 10 branch-displacement words, both restgpr reloc sites).
void CSuddenCommu::dispatchAttacker(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorParam_UnkStruct1* move) {
    if (!(attacker->unk64 & 0x2)) return;
    if (canStart() == 0) return;
    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (player == 0) continue;
        if (player != attacker) continue;
        if (target->CActorParam_getHp() <= 0.0f) {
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
            if (!(move->mFlagsArray[1].flags & 0x200)) arg5 = 0x19;
            tryStart(i, 3, player, arg5);
            return;
        } else {
            u32 flags = move->mFlagsArray[0].flags;
            if (flags & 0x100) {
                tryStart(i, 1, player, 0);
                return;
            }
            if (!(flags & 0x40)) return;
            if ((s32)target->CActorParam_getActorType() == 1 ||
                (s32)target->CActorParam_getActorType() == 2) {
                tryStart(i, 0, player, 0);
                return;
            }
            return;
        }
    }
}

// Sudden-commu partner dispatch: gate on the partner-state helper, then pick
// the match target (the given target when its +0x3F00 bit 0x2 is set, else the
// attacker) and scan the three player slots for the matching player actor.
void CSuddenCommu::dispatchPartner(cf::CfObjectActor* attacker, cf::CfObjectActor* target) {
    if (canStart() == 0) return;
    int mode;
    cf::CfObjectActor* match;
    if (target->unk64 & 0x2) {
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

// Sudden-commu re-arm: clear the armed flag, then while the battle manager is
// active, decay field_18 and check the party state. If player 0 exists, probe
// its sub-object list with six voice/action flags (0x1C/0x16/0x17/0x18/0x1A/
// 0x19) plus the body-36C non-zero test; a hit clamps field_18 to E4C and
// exits, otherwise field_18 decays to E48. Then scan players 1..2 for the
// same flags: if every one is idle (all probes fail) and at least two slots
// were checked, arm the commu again (field_24 |= 1); otherwise run the
// pre-start gate (voice, battle flags, camera mode, player voice ids) and
// either re-enter the commu (state 4) or restart the timer.
void CSuddenCommu::rearmTimer() {
    // Single "current player" slot reused across the probe blocks (retail r30).
    cf::CfObjectActor* player;
    field_24 &= ~1;
    if (cf::CfGameManager::isTimerActive() != 0) {
        field_18 -= 1.0f;
        if (cf::CfGameManager::getPlayer(0) != 0) {
            player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
            if (isActorBusy(player)) {
                if (field_18 < 60.0f) field_18 = 60.0f;
                return;
            }
        } else {
            field_18 = 300.0f;
        }
        // The whole re-arm scan only runs while the timer is still at/below
        // the E48 threshold; retail skips straight to the epilogue otherwise.
        if (field_18 <= 0.0f) {
            field_18 = 0.0f;

            int flag29 = 1;
            int count28 = 1;
            for (int i = 1; i < 3; i++) {
                player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
                if (player == 0) continue;
                if (isActorBusy(player)) flag29 = 0;
                if (player->unk8C_3 == 0xa) return;
                count28++;
            }
            if (flag29 != 0 && count28 >= 2) {
                field_24 |= 1;
            } else if (field_14 == 0) {
                bool voiceRes = (CtrlRemote_TouchBitByArg(0x335F) == 0);
                if (voiceRes) return;
                if (cf::CBattleManager::getInstance()->mChain.mHead.field_2 != cf::CHAIN_STATE_IDLE) return;
                if (cf::CBattleManager::getInstance()->unk20C8.field_0 != 0) return;
                if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0) return;
                if (getUnk80664658()->mFlags & 2) return;
                cf::CfObjectActor* pG = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
                if (pG == 0) return;
                if (sSuddenCommuSpecialPcId == pG->unk8C_3) {
                    if (pG->hasActorStatus(0xa) != 0 ||
                        pG->hasActorStatus(0xb) != 0) {
                        if ((s32)pG->CActorParam_getBattleStats()->unk48 >= 7 &&
                            (s32)pG->CActorParam_getBattleStats()->unk48 <= 9) return;
                    }
                }
                if (pG->CActorParam_getStatusCount() > 1) return;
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
                        field_4 = 0;
                        field_A = 0;
                        field_C = 4;
                        field_E = 0;
                        field_14 = 1;
                    } else {
                        field_18 = 300.0f;
                    }
                }
            }
        }
    } else {
        field_18 = 300.0f;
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

// Sudden-commu start: roll a chance check against a per-type threshold table
// indexed by the partner actor's vf308 state (type 2 adds a 0x6a battle-stat
// bonus), then scan the three player slots: record the initiating slot in
// field_4, queue the others in pair_6/field_A, optionally shuffle the queue,
// probe the partner's voice action (0x803) and either arm (field_14 = 1) or
// park the timer at E50.
//
// OPEN RESIDUAL (us-801bcd5c, 42 mism / size -4B): retail ends the found
// check with a DUPLICATED exit (`bne body; b <epi>` before the arm block);
// every high-level spelling (plain if-return, &&, nested if, goto gate,
// else-return, switch(found) case-0/default, cached s16 local) compiles to
// a single merged exit - MWCC threads them all. Same class as the
// documented us-801bc48c duplicated-exit wall in dispatchAttacker.
__declspec(noinline) void CSuddenCommu::tryStart(int playerIdx, int type, cf::CfObjectActor* player, int arg5) {
    // Start-roll thresholds per commu type, indexed by status count. Local to the function: retail reads
    // them past the field_E store, which it does not do for a table at file scope.
    static u8 sType0Thresholds[8] = { 15, 10, 5, 10, 15 };
    static u8 sType1Thresholds[8] = { 0, 3, 5, 10 };
    static u8 sType2Thresholds[8] = { 20, 15, 5, 10 };
    static u8 sType3Thresholds[8] = { 0, 10, 15, 50 };

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0) return;
    // Roll against the per-type threshold; arg5 lowers the chance.
    int chance = ml::math::mtRand(100) - arg5;
    if (chance < 0) chance = 0;
    field_C = type;
    field_E = type;
    int thresh; // int: retail keeps the table byte in a full register
    // (no rlwinm re-mask after the += below).
    if (type == 0) {
        thresh = sType0Thresholds[player->CActorParam_getStatusCount()];
    }
    if (type == 1) {
        thresh = sType1Thresholds[player->CActorParam_getStatusCount()];
    }
    if (type == 2) {
        thresh = sType2Thresholds[player->CActorParam_getStatusCount()];
        cf::CActorParamStatusTable* obj = player->getStatusTable();
        if (obj != 0) {
            s32 v;
            if (obj->GetSum(0x6a, &v) != 0) thresh += v;
        }
    }
    if (type == 3) {
        thresh = sType3Thresholds[player->CActorParam_getStatusCount()];
        field_E = 1;
    }
    if (chance >= thresh) return;
    field_A = 0;
    int found = 0;
    for (int i = 0; i < 3; i++) {
        cf::CfObjectActor* p = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(i));
        if (p == 0) continue;
        // Any busy party member aborts the whole commu start.
        if (isActorBusy(p)) {
            return;
        }
        if (playerIdx == i) {
            field_4 = i;
            found = 1;
        } else {
            pair_6[field_A] = i;
            field_A = field_A + 1;
        }
    }
    // Cached once in a scratch register by MWCC (retail reuses r0 for both
    // the zero-test and the swap test; no call intervenes).
    s16 queued = field_A;
    if (queued == 0 || found == 0) return;
    // With exactly two queued partners the retail randomly swaps the pair.
    if (queued == 2 && ml::math::mtRand(2) != 0) {
        s16 t = field_6;
        field_6 = field_8;
        field_8 = t;
    }
    if (player->hasActorStatus(0x803)) {
        field_14 = 1;
    } else {
        field_18 = 300.0f;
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
    CCharVoiceMan_PlayNodeById(field_10);
    field_10 = CCharVoiceMan_AllocCommuVoiceId();
    cf::CfObjectActor* player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player != 0) {
        cue = (cf::CfObjectEff*)bindIndexedEffect(0xC0, static_cast<cf::CfObjectMove*>(player));
        field_20p = cue;
        if (cue != 0) {
            cue->CfObject_pushRefreshValue(5.0f);
            // Typed re-read through field_20p (see header note): the typed
            // access path lets MWCC order the float-arg load before this
            // store, matching retail.
            field_20p->mFieldB0 = this;
            cf::CfSoundMan::playActorSound(0, 0x8e, 0, 0, 1.0f);
        }
    }
    // Retail interleaves the field_1C store inside the field_24 read-modify-
    // write, so the flag update is spelled out as load/modify/store with the
    // timer store textually between the modify and the store.
    u32 flags = field_24 | 0x10;
    field_1C = 0.0f;
    field_24 = flags;
    playCue(field_4, 0);
    if (field_C != 4)
        field_14 = 2;
    else
        field_14 = 3;
}

// Voice-node gate (state 1 handler): once the voice id at +0x10 is retired,
// re-arm via playCue using the initiator slot constant 0 when +0x04 is
// set, otherwise the queued partner at +0x06; then advance state (+0x14) to 3
// (committed even when neither partner id is set).
void CSuddenCommu::gatePhaseTo3() {
    bool missing = !CCharVoiceMan_IsNodeActive(field_10);
    if (missing) {
        if (field_4 != 0)
            playCue(0, 4);
        else if (field_6 != 0)
            playCue(field_6, 4);
        field_14 = 3;
    }
}

// Voice-node gate: if no voice node is registered for the id at +0x10,
// record state 4 at +0x14 (flag dispatch in dispatchFlags picks it up).
void CSuddenCommu::gatePhaseTo4() {
    bool missing = !CCharVoiceMan_IsNodeActive(field_10);
    if (missing) {
        field_14 = 4;
    }
}

// Flag dispatch: reads the flag word at +0x24. If any of bits 5/6/7
// (0xE0) are set, dispatch on bit 5 (0x20) -> set flag 0x4 and call
// tallyParty, else bit 6 (0x40) -> tallyParty, else resolvePhaseState.
void CSuddenCommu::dispatchFlags() {
    u32 flags = field_24;
    if ((flags & 0xE0) == 0) return;
    if (flags & 0x20) {
        field_24 |= 0x4;
        tallyParty();
    } else if (flags & 0x40) {
        tallyParty();
    } else {
        resolvePhaseState();
    }
}

void CSuddenCommu::playPartnerCue6() {
    playCue(field_6, 1);
    field_14 = 6;
}

// Same voice-node gate as gatePhaseTo4, but the recorded state depends on
// +0x0A and bit 2 of the +0x24 flag word (0x4).
void CSuddenCommu::branchGate7or9() {
    bool missing = !CCharVoiceMan_IsNodeActive(field_10);
    if (missing) {
        if (field_A == 1 || (field_24 & 0x4) == 0) {
            field_14 = 9;
        } else {
            field_14 = 7;
        }
    }
}

void CSuddenCommu::playPartnerCue8() {
    playCue(field_8, 3);
    field_14 = 8;
}

void CSuddenCommu::gatePhase9Plain() {
    bool missing = !CCharVoiceMan_IsNodeActive(field_10);
    if (missing) {
        field_14 = 9;
    }
}

void CSuddenCommu::playInitiatorCue10() {
    playCue(field_4, 5);
    field_14 = 10;
}

void CSuddenCommu::voiceEndGateA() {
    bool missing = !CCharVoiceMan_IsNodeActive(field_10);
    if (missing) {
        field_14 = 0xD;
    }
}

void CSuddenCommu::playInitiatorCue12() {
    playCue(field_4, 2);
    field_14 = 12;
}

void CSuddenCommu::voiceEndGateB() {
    bool missing = !CCharVoiceMan_IsNodeActive(field_10);
    if (missing) {
        field_14 = 0xD;
    }
}

// Commu-state initializer (same reset shape as resetPairingState) preceded by a
// battle-manager voice-volume call that retires cue id 0x13.
void CSuddenCommu::initResetState() {
    cf::CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x13);
    resetPairingState();
}

// Sudden-commu per-frame tick, run by driveFrame before the state handler.
// While field_14 is non-zero the lead player (field_C == 4) or the party is
// probed for the six action-status busy bits: a hit resets the commu. The
// camera gate (global flag mask / fade alpha) runs the end-of-commu reset.
// If the commu is still running, bit 0x10 counts the cue down and opens the
// zeal window (-> 0x8), and bit 0x8 polls the commu button and raises the
// follow-up move flags. Returns 1 (skipping the state handler) when the commu
// was reset this frame, after releasing the live cue (CfGameManager::
// releaseObject when it ended, else setChildB59__); 0 otherwise.
int CSuddenCommu::tickActive() {
    // camRun mirrors retail r31 (camera/pad path taken), ended retail r30.
    int camRun;
    int ended;
    cf::CfObjectActor* player;
    if (field_14 != 0) {
        player = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        camRun = 0;
        ended = 0;
        if (player != 0) {
            camRun = 1;
            if (field_C == 4) {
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
            u32 flags = field_24;
            if (flags & 0x10) {
                // Cue countdown: tick the cue; on timeout open the zeal window
                // and move to the input phase (0x8).
                if (field_20p != 0) {
                    field_20p->CfObject_pushRefreshValue(5.0f);
                }
                field_1C += gmScene->getFrameDelta();
                if (field_1C >= 30.0f) {
                    field_24 &= ~0x10;
                    CUICfManager_queueFactoryMenu(2, 1.2f);
                    field_1C = 0.0f;
                    field_24 |= 0x8;
                }
            } else if (flags & 0x8) {
                // Input phase: keep the cue ticking while the pad is polled.
                if (field_20p != 0) {
                    field_20p->CfObject_pushRefreshValue(5.0f);
                }
                field_1C += gmScene->getFrameDelta();
                // Pad dispatch: read the commu button, release the current cue,
                // and raise the flag word for the chosen follow-up move.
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
                if (field_20p != 0) {
                    field_20p->mFieldB0 = 0;
                    field_20p->setChildB59__(1);
                    field_20p->CfObject_pushRefreshValue(1.0f);
                    field_20p = 0;
                }
                if (padBit != 0) {
                    if (moveSel == 2) {
                        field_24 |= 0x24;
                        AddZealEffect(winState, 1);
                    } else if (moveSel == 1) {
                        field_24 |= 0x40;
                        AddZealEffect(winState, 0);
                    } else {
                        field_24 |= 0x80;
                    }
                } else {
                    field_24 |= 0x80;
                }
                clearCommuVoices();
                cf::CBattleManager::getInstance()->refreshBattleActors(1.0f, 0x13);
                field_24 &= ~0x8;
            }
        } else {
            // No dispatch ran this frame: release the live cue. When the commu
            // just ended (ended set by the camera reset), stop it through
            // CfGameManager; otherwise release it through the char-effect API.
            if (field_20p != 0) {
                field_20p->mFieldB0 = 0;
                if (ended != 0) {
                    cf::CfGameManager::releaseObject(field_20p);
                } else {
                    field_20p->setChildB59__(1);
                }
                field_20p = 0;
            }
            return 1;
        }
    } else {
        // Idle commu: clamp the timer while the window system is open, then
        // retire any attached cue.
        if (GetZealObjPtr() != 0) {
            if (field_18 < 90.0f) field_18 = 90.0f;
        }
        if (field_20p != 0) {
            field_20p->mFieldB0 = 0;
            field_20p->setChildB59__(1);
            field_20p = 0;
        }
    }
    return 0;
}

// Two holders keep the retail stack slots (sp+0x10, sp+0x08); sibling scopes
// end each holder's lifetime at its dtor call like retail.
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
    // Split RMW so the last store is a plain stw (ctor epilogue shape):
    // retail restores r31/r30 then LR; `|=` hoists LR first.
    u32 flags = field_24;
    flags |= 0x2;
    *(u32*)&field_24 = flags;
}

// Sudden-commu flag-clear sweep: when field_24 bit 0x2 is set, clear it and
// clear ring bits 0x6 on every battle actor's CAIAction (+0x3380)
// across both enum lists.
void CSuddenCommu::clearCommuVoices() {
    if (!(field_24 & 0x2)) return;
    field_24 &= ~0x2;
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

// playCue voice tables (retail .rodata 0x805050B0, one anchored block).
// name-guess: indexed by PC id - 1; values from the retail split object.
static const u8 sPcSlot[11] = { 1, 2, 3, 4, 5, 6, 7, 3, 8, 1, 9 };
static const u16 sPartyVoice[9] = { 0x70E, 0x579, 0x579, 0x579, 0x579, 0x57A, 0x579, 0x579, 0x70E };
static const u16 sPartyVoiceAlt[9] = { 0x25B, 0x25E, 0x25E, 0x89F, 0x89D, 0xDB9, 0x89D, 0x195, 0xDAF };

// Pick the battle-voice id for the commu's current phase and hand it to the
// voice manager (CCharVoiceMan_ForwardNodeCall). `playerIdx` selects the actor whose spot the
// voice is attached to; `num` selects the phase table: 0 = random companion
// line, 1 = random entry from the field_E table, 2/3 = fixed ids, 4 =
// character-specific (matches partner voice ids), 5 = party table.
// Written as an if/else chain (retail emits a compare chain, not a jumptable).
__declspec(noinline) void CSuddenCommu::playCue(int playerIdx, int num) {
    // Companion line ids of case 1 (+ field_E * 100).
    static u16 sCompanionVoiceIds[3] = { 0x3EB, 0x3EC, 0x3EE };

    cf::CfObjectActor* player1 = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(playerIdx));
    int result = -1;
    switch (num) {
    case 0: {
        int r = ml::math::mtRand(2);
        int scaled = r + field_E * 100;
        result = scaled + 0x3E9;
        break;
    }
    case 1:
        int rand;
        if (field_C != 0)
            rand = ml::math::mtRand(3);
        else
            rand = ml::math::mtRand(2);
        result = sCompanionVoiceIds[rand] + field_E * 100;
        break;
    case 2:
        result = field_E * 100 + 0x3EE;
        break;
    case 3:
        result = field_E * 100 + 0x3ED;
        break;
    case 4: {
        cf::CfObjectActor* player2 = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(field_4));
        u16 v2 = player2->unk8C_3;
        if (v2 > 0xB) return;
        int base = (field_E == 0) ? 0x214 : 0x20B;
        result = base + sPcSlot[v2 - 1];
        if (player1->unk8C_3 == 2 && v2 == 6 &&
            cf::CfGameManager::getQueuedFileEventCount() < 0x91) {
            result = 0x1FA;
        }
        break;
    }
    case 5: {
        u16 v1 = player1->unk8C_3;
        if (v1 > 0xB) return;
        int idx = sPcSlot[v1 - 1] - 1;
        if (field_E == 0)
            result = sPartyVoice[idx];
        else
            result = sPartyVoiceAlt[idx];
        break;
    }
    }
    CCharVoiceMan_ForwardNodeCall(field_10, static_cast<cf::CfObjectMove*>(player1), result);
}

// State handlers, indexed by field_14.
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
