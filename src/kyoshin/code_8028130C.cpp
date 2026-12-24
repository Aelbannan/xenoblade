// Scenario log checks of battles, chains and hits: they raise the scenario
// counters and queue a scenario event at the thresholds. The checks of code_80283188.cpp are
// another file: there the two counter helpers are called, here they are inlined.

#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <types.h>

#include "kyoshin/CSysWinScenarioLog.hpp"
#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/cf/chain/UnkClass_8027AD70.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnimForeign.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CDeviceVI.hpp"

#include <revolution/gx/GXPixel.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"


// name-guess: us/eu/jp symbol maps carry no recovered names for these five
// retail .sbss objects; the names describe their observed scenario-log roles.
extern "C" {
u8 sSysWinLogBattleActive;       // name-guess: no map name; battle-list presence flag (0x80664910)
u8 sSysWinLogSequenceShown;      // name-guess: no map name; one-shot shown flag (0x80664911)
u8 sSysWinLogSequenceGate;       // name-guess: no map name; sequence gate flag (0x80664912)
u32 sSysWinLogProgressCounter;   // name-guess: no map name; sequence progress counter (0x80664914)
u8 sSysWinLogDeviceLatches[8];   // name-guess: no map name; device latch bytes (0x80664918)
}

// Adds amount to the scenario counter id, up to 0xFFFF, unless the scene is
// frozen by a subwindow. Returns the counter.
u32 SysWinLog_BumpEventValue(u32 id, u32 amount) {
    u32 n = cf::CfGameManager::getEventValue40(id);
    if (gNandTeardownFlag != 0) {
        return n;
    }
    n = n + amount;
    if (n >= 0xFFFF) {
        n = 0xFFFF;
    }
    cf::CfGameManager::setEventManagerValue(id, n);
    return n;
}

// Queues the scenario event id while no file event is loading and the scene
// is not frozen.
void SysWinLog_QueueEvent(u32 id) {
    bool booting = cf::CfGameManager::getQueuedFileEventCount() <= 3;
    if (!booting && gNandTeardownFlag == 0) {
        cf::CfGameManager::queueEventId(id);
    }
}

// ---------------------------------------------------------------------------
void SysWinLog_PollBattleEnd() {
    if (sSysWinLogBattleActive != 0) {
        s32 count = cf::CBattleManager::getInstance()->mActorList3.size();
        if (count <= 0) {
            if (sSysWinLogSequenceShown == 0) {
                SysWinLog_QueueEvent(0xC);
            }
            // Player hit-rate window check: both sides call the same virtual.
            bool inRange;
            cf::CfObjectActor* actor = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0));
            if (actor != 0) {
                inRange = false;
                if (0.0f < actor->CActorParam_getHitRate() &&
                    actor->CActorParam_getHitRate() < 0.15f) {
                    inRange = true;
                }
            } else {
                inRange = false;
            }
            if (inRange) {
                SysWinLog_QueueEvent(0x3B);
            }
        }
    }
    sSysWinLogBattleActive = 0;
    sSysWinLogSequenceGate = 0;
}

// SysWinLog_ResetState (us-80281524)
// Clears the "scenario log open / state" globals to their closed values.
// ---------------------------------------------------------------------------
void SysWinLog_ResetState() {
    sSysWinLogBattleActive = 0;
    sSysWinLogSequenceShown = 0;
    sSysWinLogSequenceGate = 0;
    sSysWinLogProgressCounter = 0;
}


void SysWinLog_PollBattleStart() {
    s32 partyCount = cf::CBattleManager::getInstance()->getPartyActorCount();
    if (partyCount > 0) {
        if (sSysWinLogSequenceGate != 0) {
            SysWinLog_QueueEvent(0x3A);
        }
        sSysWinLogBattleActive = 1;
    }
}


// ---------------------------------------------------------------------------
// SysWinLog_CheckOpenGate (us-802815cc)
// Scenario-log open gate: every actor in the manager list must report its
// device usable (vtable 0x2bc) and pass the arts-state gate
// (testActorStatus with the +0x4 sub-object's slot-0x30 state, mode 0x1d);
// when all pass, bump/close the 0x3c counter (100-threshold close) and the
// 0x57 counter (50-threshold close).
// ---------------------------------------------------------------------------
void SysWinLog_CheckOpenGate() {
    int result;
    u32 n;
    reslist<cf::CfObject*>* list = getListB28();
    // Declaration order drives MWCC callee-saved coloring (retail colors the
    // walk pointer r29 and the actor r30).
    cf::CfObjectActor* actor;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        // First usable-gate call takes the actor as a pure argument
        // expression (retail keeps it in the caller-temp r3, not a
        // callee-saved); only the arts-state half below materializes it.
        if (static_cast<cf::CfObjectActor*>(*it)->CActorParam_isBattleLocked() == 0) {
            result = 0;
            goto done;
        }
        actor = static_cast<cf::CfObjectActor*>(*it);
        u32 x = *actor->CActorState::unk4->getStateData();
        if (testActorStatus(actor, &x, 0x1d) != 0) {
            result = 0;
            goto done;
        }
    }
    // All actors passed the gates: result = 1 on the loop fall-through only
    // (the failure paths jump past this, matching retail's volatile r0).
    result = 1;
done:
    if (result != 0) {
        n = SysWinLog_BumpEventValue(0x3c, 1);
        if (n >= 1) {
            SysWinLog_QueueEvent(0x3c);
        }
        if (n >= 0x32) {
            SysWinLog_QueueEvent(0x57);
        }
    }
}


// ---------------------------------------------------------------------------
// SysWinLog_AdvanceOwnerLadder (us-80281760)
// Advance scenario-log counters based on the owner's sub-state. Guards against
// two condition shapes (base==1 with sub value 7, base==5 with sub value in
// [7,14]) that force an early return, bumps/closes the 0x3d/0x3e counters,
// then, when the embedded player matches, runs a 1..7 ladder (0x3F..0x45) and
// marks the shown flag.
// ---------------------------------------------------------------------------
void SysWinLog_AdvanceOwnerLadder(cf::CfObjectActor* owner) {
    if ((owner->unk64 & 0x2) == 0) {
        return;
    }
    // Guard 1: base==1 with the sub-state value exactly 7 forces an early
    // return. The test is computed into a result (retail's cntlzw boolean),
    // with the else-branches written first so MWCC keeps retail's layout.
    {
        u16 h = owner->unk8C_3;
        int base = (h == 0x8) ? 3 : h;
        int result;
        if (base != 1) {
            result = 0;
        } else {
            cf::CActParamAnimGame* p = owner->mTarget[0];
            if (p == 0) {
                result = 0;
            } else {
                result = (p->owner08->mField18 == 7);
            }
        }
        if (result != 0) {
            return;
        }
    }
    // Guard 2: base==5 with the sub-state value in [7,14] forces an early
    // return.
    {
        u16 h = owner->unk8C_3;
        int base = (h == 0x8) ? 3 : h;
        int result;
        if (base != 5) {
            result = 0;
        } else {
            cf::CActParamAnimGame* p = owner->mTarget[0];
            if (p == 0) {
                result = 0;
            } else {
                s32 val = (s32)p->owner08->mField18;
                switch (val) {
                default:
                    result = 0;
                    break;
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                    result = 1;
                    break;
                }
            }
        }
        if (result != 0) {
            return;
        }
    }
    // Bump 0x3d then close the 0x3d / 0x3e gates past their thresholds.
    u32 v = SysWinLog_BumpEventValue(0x3d, 1);
    if (v >= 0x3E8) {
        SysWinLog_QueueEvent(0x3d);
    }
    if (v >= 0x2710) {
        SysWinLog_QueueEvent(0x3e);
    }
    // Player check: continue with the ladder only for the first player slot or
    // when force-flagged.
    if (owner == cf::CfGameManager::getPlayer(0) ||
        (owner->trailer.entry.flags & 0x1000)) {
        u16 h3 = owner->unk8C_3;
        int base3 = (h3 == 0x8) ? 3 : h3;
        if (base3 == 1) {
            if (SysWinLog_BumpEventValue(0x3F, 1) >= 0x64) {
                SysWinLog_QueueEvent(0x3F);
            }
        }
        if (base3 == 2) {
            if (SysWinLog_BumpEventValue(0x40, 1) >= 0x64) {
                SysWinLog_QueueEvent(0x40);
            }
        }
        if (base3 == 3) {
            if (SysWinLog_BumpEventValue(0x41, 1) >= 0x64) {
                SysWinLog_QueueEvent(0x41);
            }
        }
        if (base3 == 4) {
            if (SysWinLog_BumpEventValue(0x42, 1) >= 0x64) {
                SysWinLog_QueueEvent(0x42);
            }
        }
        if (base3 == 5) {
            if (SysWinLog_BumpEventValue(0x43, 1) >= 0x64) {
                SysWinLog_QueueEvent(0x43);
            }
        }
        if (base3 == 6) {
            if (SysWinLog_BumpEventValue(0x44, 1) >= 0x64) {
                SysWinLog_QueueEvent(0x44);
            }
        }
        if (base3 == 7) {
            if (SysWinLog_BumpEventValue(0x45, 1) >= 0x64) {
                SysWinLog_QueueEvent(0x45);
            }
        }
        sSysWinLogSequenceShown = 1;
    }
}


// ---------------------------------------------------------------------------
// SysWinLog_PollSequenceProgress (us-80281ccc)
// Scenario-log sequence progress. Guarded by the owner flag word bit 1. Emits
// one-shot sequence-close calls at several time/event gates, bumps and closes
// the 0x26/0x38 counters, then marks the global flags and increments the
// open-window counter.
// ---------------------------------------------------------------------------
void SysWinLog_PollSequenceProgress(cf::CfObjectActor* owner, s32 value, cf::CActorParam_UnkStruct1* arg) {
    if (owner->unk64 & 0x2) {
        if (value >= 0xBB8) {
            SysWinLog_QueueEvent(0x1);
        }
        if (value >= 0x61A8) {
            SysWinLog_QueueEvent(0x2);
        }
        if (value >= 0x10000 - 0x3CB0) {
            SysWinLog_QueueEvent(0x3);
        }
        if (value == 0x29A) {
            SysWinLog_QueueEvent(0x5F);
        }
        if (value == 0x309) {
            SysWinLog_QueueEvent(0x60);
        }
        if (arg->mFlagsArray[0].flags & 0x100) {
            u32 v26 = SysWinLog_BumpEventValue(0x26, 1);
            if (v26 >= 0x32) {
                SysWinLog_QueueEvent(0x26);
            }
            if (v26 >= 0x5DC) {
                SysWinLog_QueueEvent(0x27);
            }
            if (v26 >= 0x1388) {
                SysWinLog_QueueEvent(0x28);
            }
        }

        // Player check: enter the 0x38 ladder when the embedded player matches
        // the first player slot, or the forced-player flag is set.
        if (owner == cf::CfGameManager::getPlayer(0) ||
            (owner->trailer.entry.flags & 0x1000)) {
            if (arg->mFlagsArray[1].flags & 0x2) {
                u32 v38 = SysWinLog_BumpEventValue(0x38, 1);
                if (v38 >= 1) {
                    SysWinLog_QueueEvent(0x38);
                }
                if (v38 >= 0x32) {
                    SysWinLog_QueueEvent(0x39);
                }
                if ((s32)sSysWinLogProgressCounter <= 0) {
                    sSysWinLogSequenceGate = 1;
                }
            }
        }

        // Second player check: advance owner to the embedded player marker in
        // place (retail's addi writes r29), then gate the shown flag.
        if (owner == cf::CfGameManager::getPlayer(0)) {
            if (value > 0) {
                sSysWinLogSequenceShown = 1;
            }
        }
        sSysWinLogProgressCounter += 1;
    }
}


// ---------------------------------------------------------------------------
// SysWinLog_DrivePair (us-80282088)
// When both the owner (bit 2) and the peer window (bit 1) gates are set,
// resolve both device objects via their vtable-0x28c virtual and drive the
// scenario-log counters for the pair.
// ---------------------------------------------------------------------------
void SysWinLog_DriveCounters(cf::CActorParam* device, cf::CActorParam* other);

void SysWinLog_DrivePair(cf::CfObjectActor* first, cf::CfObjectActor* second) {
    if ((first->unk64 & 4) != 0 && (second->unk64 & 2) != 0) {
        cf::CActorParam* devOther = (cf::CActorParam*)second->CActorParam_getCopyParam();
        SysWinLog_DriveCounters((cf::CActorParam*)first->CActorParam_getCopyParam(), devOther);
    }
}


// ---------------------------------------------------------------------------
// SysWinLog_DriveCounters (us-80282104)
// Drive the scenario-log counters for a given device/window pair: bump 0x4
// with its 50/200/1000/5000 gate ladder, then, unless the game mode is 0x16,
// run state-dependent ladders: window state 1/2 bumps 0xd (and sets a guard
// that suppresses the remaining flag-driven ladders), the clear-flag case
// bumps 0x10, the 0x100-flag case bumps 0x13, fixed window states 6/7/9 bump
// 0x16/0x18/0x1a, and the 0x8000-flag case bumps 0x1c. Finally, when other's
// embedded player matches the first slot, compare progress values (vtable
// 0x224) and close 0x5d/0x5e once other trails device by 5 / 10.
// ---------------------------------------------------------------------------
void SysWinLog_DriveCounters(cf::CActorParam* device, cf::CActorParam* other) {
    u32 dev = device->CActorParam_getActorType();
    u32 guard = 0;

    u32 v4 = SysWinLog_BumpEventValue(0x4, 1);
    if (v4 >= 0x32) {
        SysWinLog_QueueEvent(0x4);
    }
    if (v4 >= 0xC8) {
        SysWinLog_QueueEvent(0x5);
    }
    if (v4 >= 0x3E8) {
        SysWinLog_QueueEvent(0x6);
    }
    if (v4 >= 0x1388) {
        SysWinLog_QueueEvent(0x7);
    }

    if (gmGlobalFlag42 != 0x16) {
        if ((dev - 1) <= 1) {
            u32 vd = SysWinLog_BumpEventValue(0xD, 1);
            if (vd >= 0x1E) {
                SysWinLog_QueueEvent(0xD);
            }
            if (vd >= 0x64) {
                SysWinLog_QueueEvent(0xE);
            }
            if (vd >= 0xFA) {
                SysWinLog_QueueEvent(0xF);
            }
            guard = 1;
        }
        if (guard == 0) {
            // Bool-materialized gate (retail emits li r3,0 / two bit tests /
            // li r3,1 / cmpi): enter the ladder only when neither flag is set.
            u32 flags = device->unk3374;
            int ok = 0;
            if ((flags & 0x100) == 0) {
                if ((flags & 0x10000) == 0) {
                    ok = 1;
                }
            }
            if (ok != 0) {
                u32 v10 = SysWinLog_BumpEventValue(0x10, 1);
                if (v10 >= 0x1E) {
                    SysWinLog_QueueEvent(0x10);
                }
                if (v10 >= 0x64) {
                    SysWinLog_QueueEvent(0x11);
                }
                if (v10 >= 0xFA) {
                    SysWinLog_QueueEvent(0x12);
                }
            }
        }
        if (guard == 0) {
            if (device->unk3374 & 0x100) {
                u32 v13 = SysWinLog_BumpEventValue(0x13, 1);
                if (v13 >= 0x1E) {
                    SysWinLog_QueueEvent(0x13);
                }
                if (v13 >= 0x64) {
                    SysWinLog_QueueEvent(0x14);
                }
                if (v13 >= 0xFA) {
                    SysWinLog_QueueEvent(0x15);
                }
            }
        }
        if ((s32)dev == 6) {
            u32 v16 = SysWinLog_BumpEventValue(0x16, 1);
            if (v16 >= 0x1E) {
                SysWinLog_QueueEvent(0x16);
            }
            if (v16 >= 0x64) {
                SysWinLog_QueueEvent(0x17);
            }
        }
        if ((s32)dev == 7) {
            u32 v18 = SysWinLog_BumpEventValue(0x18, 1);
            if (v18 >= 0x1E) {
                SysWinLog_QueueEvent(0x18);
            }
            if (v18 >= 0x64) {
                SysWinLog_QueueEvent(0x19);
            }
        }
        if ((s32)dev == 9) {
            u32 v1a = SysWinLog_BumpEventValue(0x1A, 1);
            if (v1a >= 0x1E) {
                SysWinLog_QueueEvent(0x1A);
            }
            if (v1a >= 0x64) {
                SysWinLog_QueueEvent(0x1B);
            }
        }
        if (guard == 0) {
            if (device->unk3374 & 0x10000) {
                u32 v1c = SysWinLog_BumpEventValue(0x1C, 1);
                if (v1c >= 0x1E) {
                    SysWinLog_QueueEvent(0x1C);
                }
            }
        }
    }

    if (other != 0) {
        cf::CfObjectActor* p = static_cast<cf::CfObjectActor*>(other->CBattleState_getOwner());
        if (p == cf::CfGameManager::getPlayer(0)) {
            u32 a0 = device->CActorParam_getBattleParams()->field_00;
            u32 b0 = other->CActorParam_getBattleParams()->field_00;
            if (b0 + 5 <= a0) {
                SysWinLog_QueueEvent(0x5D);
            }
            a0 = device->CActorParam_getBattleParams()->field_00;
            b0 = other->CActorParam_getBattleParams()->field_00;
            if (b0 + 10 <= a0) {
                SysWinLog_QueueEvent(0x5E);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// SysWinLog_LatchOneShot (us-8028297c)
// Device-side one-shot latch: when the device's owner has scenario flag bit 2
// live, store the device's usable result (vtable 0x2bc) into the one-shot
// byte sSysWinLogDeviceLatches[0].
// ---------------------------------------------------------------------------
void SysWinLog_LatchOneShot(cf::CActorParam* device) {
    int flag = 0;
    if (device->CBattleState_getOwner() != 0 &&
        (static_cast<cf::CfObjectActor*>(device->CBattleState_getOwner())->unk64 & 4)) {
        flag = 1;
    }
    if (flag != 0) {
        sSysWinLogDeviceLatches[0] = (u8)device->CActorParam_isBattleLocked();
    }
}


// ---------------------------------------------------------------------------
// SysWinLog_GateDevice (us-80282a0c)
// Device-side scenario-log gate: when the device's owner is set and its flag
// word bit 1 is live, and the one-shot byte is still clear, ask the device
// (vtable 0x2bc) whether it is usable; if so, drive the pair's counters via
// SysWinLog_DriveCounters and latch the one-shot byte.
// ---------------------------------------------------------------------------
void SysWinLog_GateDevice(cf::CActorParam* device) {
    bool flag = false;
    if (device->CBattleState_getOwner() != 0 &&
        (static_cast<cf::CfObjectActor*>(device->CBattleState_getOwner())->unk64 & 0x4)) {
        flag = true;
    }
    if (flag == false || sSysWinLogDeviceLatches[0] != 0 ||
        device->CActorParam_isBattleLocked() == 0) {
        return;
    }
    SysWinLog_DriveCounters(device, 0);
    sSysWinLogDeviceLatches[0] = 1;
}


// ---------------------------------------------------------------------------
// SysWinLog_ScanDeviceOwners (us-80282ac4)
// Device-side scenario-log gate (variant of SysWinLog_GateDevice): when the device's
// owner is set with flag bit 2 live and the one-shot byte is clear, ask the
// device (vtable 0x2bc) whether it is usable; if so, scan the actor list for
// the first owner that passes a state gate (sub-state 1: flag bits 14/15;
// sub-state 4: the character category is 1) and drive the pair's counters
// with that owner, then latch the one-shot byte.
// NOTE: all three guards are one || chain so MWCC keeps retail's layout:
// the flag recheck survives mid-chain, and the final usable test renders as
// the branch-over-branch (bne body; b epilogue).
// Saved-register order: declaring found/owner before the loop node births the
// owner web after the walk node, so MWCC colors node=r29 / owner+found=r30
// exactly like retail (node declared first gives node=r30 / owner=r29).
// BYTE-MATCH 100% via hexdiff.
// ---------------------------------------------------------------------------

void SysWinLog_ScanDeviceOwners(cf::CActorParam* device) {
    int flag = 0;
    if (device->CBattleState_getOwner() != 0 &&
        (static_cast<cf::CfObjectActor*>(device->CBattleState_getOwner())->unk64 & 4)) {
        flag = 1;
    }
    // One || chain for all three guards: the flag recheck stays (mid-chain
    // disjuncts can't be folded past the lbl byte read) and the final test
    // renders as retail's branch-over-branch (bne body; b epilogue).
    if (flag == 0 || sSysWinLogDeviceLatches[0] != 0 ||
        device->CActorParam_isBattleLocked() == 0) {
        return;
    }
    reslist<cf::CfObject*>* list = getListB28();
    cf::CfObjectActor* found;
    cf::CfObjectActor* owner;
    _reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext;
    while (node != list->mStartNodePtr) {
        owner = static_cast<cf::CfObjectActor*>(node->mItem);
        int result;
        u16 h = owner->unk8C_3;
        if (h == 1) {
            u32 flags = owner->unk3374;
            result = 1;
            if ((flags & 0x4000) == 0) {
                if ((flags & 0x8000) == 0) {
                    result = 0;
                }
            }
        } else if (h == 4) {
            result = (CtrlObjectParam_GetCharEntry(4)->getCurrentRowKey() == 1);
        } else {
            result = 0;
        }
        if (result != 0) {
            found = owner;
            goto emit;
        }
        node = node->mNext;
    }
    // Loop fell through with no matching owner: pass null. (The
    // found-owner path jumps past this default, matching retail.)
    found = 0;
emit:
    SysWinLog_DriveCounters(device, found);
    sSysWinLogDeviceLatches[0] = 1;
}

// ---------------------------------------------------------------------------
// SysWinLog_GateOwner (us-80282c24)
// When the owner's scenario gate (flag bit 2) is set and the owner is a
// member of the battle manager's list, resolve the owner's device object via
// its vtable and drive the scenario-log counters for that device.
// ---------------------------------------------------------------------------
void SysWinLog_GateOwner(cf::CfObjectActor* owner) {
    if ((owner->unk64 & 4) != 0) {
        if (cf::CBattleManager::getInstance()->listHasValue(owner) != 0) {
            SysWinLog_DriveCounters((cf::CActorParam*)owner->CActorParam_getCopyParam(), 0);
        }
    }
}

// Bump sequence counter 0xB once (while not paused), then close it once the
// counter passes 100.
void SysWinLog_TickCounter0B(void* flagObj) {
    cf::CfObjectActor* owner = static_cast<cf::CfObjectActor*>(flagObj);
    if ((owner->unk64 & 0x2) != 0) {
        u32 n = SysWinLog_BumpEventValue(0xB, 1);
        if (n >= 0x64) {
            SysWinLog_QueueEvent(0xB);
        }
    }
}

void SysWinLog_TickCounter2C(s32 value) {
    if (value < 4) {
        return;
    }
    u32 seq = SysWinLog_BumpEventValue(0x2C, 1);
    if (seq >= 0x1) {
        SysWinLog_QueueEvent(0x2C);
    }
    if (seq >= 0x32) {
        SysWinLog_QueueEvent(0x2D);
    }
    if (seq >= 0xC8) {
        SysWinLog_QueueEvent(0x2E);
    }
}


// ---------------------------------------------------------------------------
// SysWinLog_TickCounter23 (us-80282e4c)
// Bump/close the scenario-log sequence counters at three gates (10 / 100 /
// 500). Retails only clamps once per open window and only closes each gate
// when the scene is not booting and no subwindow is freezing the game.
// ---------------------------------------------------------------------------
void SysWinLog_TickCounter23() {
    u32 n = SysWinLog_BumpEventValue(0x23, 1);
    if (n >= 0xA) {
        SysWinLog_QueueEvent(0x23);
    }
    if (n >= 0x64) {
        SysWinLog_QueueEvent(0x24);
    }
    if (n >= 0x1F4) {
        SysWinLog_QueueEvent(0x25);
    }
}


void SysWinLog_TickCounter29() {
    u32 n = SysWinLog_BumpEventValue(0x29, 1);
    if (n >= 0x1) {
        SysWinLog_QueueEvent(0x29);
    }
    if (n >= 0x64) {
        SysWinLog_QueueEvent(0x2A);
    }
    if (n >= 0x3E8) {
        SysWinLog_QueueEvent(0x2B);
    }
}


// Bump sequence counter 0x5A once while the scene is active, then fire
// one-shot closes at the 1 / 300 / 2000 thresholds. All three gates read the
// post-bump value (retail keeps it live in r31 across every gate).
void SysWinLog_TickCounter5A() {
    u32 n = SysWinLog_BumpEventValue(0x5A, 1);
    if (n >= 0x1) {
        SysWinLog_QueueEvent(0x5A);
    }
    if (n >= 0x12C) {
        SysWinLog_QueueEvent(0x5B);
    }
    if (n >= 0x7D0) {
        SysWinLog_QueueEvent(0x5C);
    }
}
