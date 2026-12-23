// CChainTimer - chain timer / battle-chain state management.
//
// cf::CChainState is the battle manager's chain state (CBattleManager::unk20C8):
// start/gate/usability checks, the per-frame update (dead-object cleanup and
// the chain wave) and the chain state machine.

#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"

#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CVision.hpp" // visionSharedStateFlags
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp" // cf::CfGameManager::isSceneLoading
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include <math.h>
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "monolib/math/CCol3.hpp"


// The member sub-objects construct implicitly before this body (flusher
// vptr/zero, chain-temp vptr/memset, chain-time ctor call, chain-timer vptr).
// The body zeroes field_0, then runs Tmr_Reset (auto-inlined): the check reads
// the just-zeroed field_0 (retail compares the zero register), and the tail
// zeroes the state again.
cf::CChainState::CChainState() {
    field_0 = 0;
    Tmr_Reset();
}

// Chain reset: if a chain is active, clear the global chain flag, reset the
// embedded chain timer and wave state; then zero the whole chain state.
void cf::CChainState::Tmr_Reset() {
    if (field_0 != 0) {
        visionSharedStateFlags &= 0xFE;
        field_84.resetChainTime();
        mWave.clear();
    }
    field_0 = 0;
    field_4 = 0;
    field_8 = 0;
    field_C = 0;
}

// Per-frame chain-state update. Clears dead battle objects out of the state,
// resets the chain when any died, otherwise advances the state machine and
// drives the chain wave effect.
void cf::CChainState::Tmr_Update() {
    if (cf::CfGameManager::isSceneLoading() != 0) return;
    if (field_0 == 0) return;

    int changed = 0;
    // Null-preserving base conversion: the retail conditional-addi form.
    if (lookupWorkAtAddr(static_cast<cf::CfObjectMove*>(field_4)) == 0) {
        field_4 = 0;
        changed = 1;
    }
    if (lookupWorkAtAddr(static_cast<cf::CfObjectMove*>(field_8)) == 0) {
        field_8 = 0;
        changed = 1;
        mWave.clear();
    }
    if (findObjectById((int)field_C) == 0) {
        field_C = 0;
        changed = 1;
    }

    if (changed) {
        Tmr_SetActive(0);
        if (field_0 != 0) {
            visionSharedStateFlags &= 0xFE;
            field_84.resetChainTime();
            mWave.clear();
        }
        field_0 = 0;
        field_4 = 0;
        field_8 = 0;
        field_C = 0;
    }
    if (!changed) {
        // Retail evaluates the chain-timer countdown before advancing the
        // state machine.
        if (field_9C.unk0 > 0) field_9C.unk0--;
        Tmr_Advance();

        mWave.update();
        tickChainTimer(&field_84);
        if (field_4 != 0) field_4->CfObject_pushRefreshValue(1.0f);
        if (field_8 != 0) field_8->CfObject_pushRefreshValue(1.0f);
    }
}

// Chain-arts gauge advance for a battle object flagged as chain-active
// (CAIAction trailer slot +0x10, bit 12). Adds a counted amount to the action gauge, scaled by
// the arts-slot rate, when the arts id is usable; the count/rate block is
// replicated per arts-id branch (0x4c/0x4d/0x41) exactly as retail lays it
// out.
void cf::CChainState::Tmr_CheckArts(cf::CfObjectActor* obj) {
    if ((obj->trailer.entry.flags & 0x1000) == 0) return;

    cf::CActorParam_UnkStruct1* action = obj->CActorParam_getBattleStats();
    bool artsUnusable = (isArtsUsable(action->unk50->unk48, 1) == 0);
    if (artsUnusable) {
        f32 sum = action->unk5C + action->unk60;
        int count;
        if (sum < 0.0f) {
            count = 0;
        } else if ((action->mFlagsArray[0].flags & 0x80) != 0) {
            count = 0;
        } else {
            f64 bias = (sum > 0.0f) ? 0.5 : -0.5;
            count = (int)(sum + bias);
        }
        f32 rate;
        if (obj->CActorParam_getStatusTable() != 0) {
            rate = 0.01f * (f32)obj->CActorParam_getStatusTable()->SumValues(0x4c);
        } else {
            rate = 0.0f;
        }
        f32 delta = (f32)count * rate;
        action->unk5C += delta;

        f32 rate2;
        if (obj->CActorParam_getStatusTable() != 0) {
            rate2 = 0.01f * (f32)obj->CActorParam_getStatusTable()->SumValues(0x4c);
        } else {
            rate2 = 0.0f;
        }
        action->unk58 += rate2;

        if (CtrlObjectParam_GetSlotTableBase()->ids.arr1[0] == 1) {
            f32 sum2 = action->unk5C + action->unk60;
            int count2;
            if (sum2 < 0.0f) {
                count2 = 0;
            } else if ((action->mFlagsArray[0].flags & 0x80) != 0) {
                count2 = 0;
            } else {
                f64 bias2 = (sum2 > 0.0f) ? 0.5 : -0.5;
                count2 = (int)(sum2 + bias2);
            }
            f32 rate3;
            if (obj->CActorParam_getStatusTable() != 0) {
                rate3 = 0.01f * (f32)obj->CActorParam_getStatusTable()->SumValues(0x4d);
            } else {
                rate3 = 0.0f;
            }
            f32 delta2 = (f32)count2 * rate3;
            action->unk5C += delta2;

            f32 rate4;
            if (obj->CActorParam_getStatusTable() != 0) {
                rate4 = 0.01f * (f32)obj->CActorParam_getStatusTable()->SumValues(0x4d);
            } else {
                rate4 = 0.0f;
            }
            action->unk58 += rate4;
        }
    } else {
        f32 sum3 = action->unk5C + action->unk60;
        int count3;
        if (sum3 < 0.0f) {
            count3 = 0;
        } else if ((action->mFlagsArray[0].flags & 0x80) != 0) {
            count3 = 0;
        } else {
            f64 bias3 = (sum3 > 0.0f) ? 0.5 : -0.5;
            count3 = (int)(sum3 + bias3);
        }
        f32 rate5;
        if (obj->CActorParam_getStatusTable() != 0) {
            rate5 = 0.01f * (f32)obj->CActorParam_getStatusTable()->SumValues(0x41);
        } else {
            rate5 = 0.0f;
        }
        f32 delta3 = (f32)count3 * rate5;
        action->unk5C += delta3;

        f32 rate6;
        if (obj->CActorParam_getStatusTable() != 0) {
            rate6 = 0.01f * (f32)obj->CActorParam_getStatusTable()->SumValues(0x41);
        } else {
            rate6 = 0.0f;
        }
        action->unk58 += rate6;
    }
}

static inline cf::CfObjectActor* getActor(u32 id) {
    return MapFx_ResolveOwner(findObjectById((int)id));
}

// Chain state-machine advance. Revalidates the battle objects (voice actor,
// both chain members) then walks the 1/2/3 state transitions.
void cf::CChainState::Tmr_Advance() {
    int st = 0;
    cf::CfObjectActor* voice =
        getActor(this->field_C);
    if (voice == 0) st = 1;
    else if (voice->CActorParam_isBattleLocked() != 0) st = 1;
    else if (this->field_4->CActorParam_isBattleLocked() != 0) st = 1;
    else if (this->field_8->CActorParam_isBattleLocked() != 0) st = 1;
    else if (this->Tmr_IsUsable(this->field_8) == 0) st = 1;
    else st = (this->Tmr_ScanUsable(this->field_8, 0) == 0);
    if (st != 0) this->field_0 = 3;

    cf::CfGameManager::resetBattleGauge();

    cf::CfObjectActor* o1 = this->field_4;
    u32 id1 = *static_cast<cf::CObjectState*>(o1->cf::CActorState::unk4)->getStateData();
    if (testActorStatus(o1, &id1, 0x4000) == 0)
        this->field_4->dispatchItemLoad(0x4000);
    cf::CfObjectActor* o2 = this->field_8;
    u32 id2 = *static_cast<cf::CObjectState*>(o2->cf::CActorState::unk4)->getStateData();
    if (testActorStatus(o2, &id2, 0x4000) == 0)
        this->field_8->dispatchItemLoad(0x4000);

    if (this->field_4->mTarget[0] != 0)
        this->field_4->mTarget[0]->field4EC |= 0x1000;
    if (this->field_8->mTarget[0] != 0)
        this->field_8->mTarget[0]->field4EC |= 0x1000;

    switch (this->field_0) {
    case 1:
        this->field_0++;
        break;
    case 2: {
        CArtsSelectState* state = CMenuArtsSelect_getSelectState();
        if (state == 0) break;
        if (state->mIndex == -1) break;
        chainUnbindMatchingObjects(0x7a, (int)(u32)this->field_8);
        if (state->mKind == 0 && state->mIndex == 5) {
            // Do not advance while the arts-select target battle object is
            // flagged as busy (field_3374 bits 14/15).
            int chk;
            if (this->field_8->unk8C_3 != 1) {
                chk = 0;
            } else {
                if ((this->field_8->unk3374 & 0x4000) == 0 &&
                    (this->field_8->unk3374 & 0x8000) == 0) {
                    chk = 0;
                } else {
                    chk = 1;
                }
            }
            if (chk != 0) break;
        }
        this->field_0++;
        break;
    }
    case 3:
        this->Tmr_SetActive(0);
        visionSharedStateFlags &= 0xFE;
        this->field_84.mTimer = 1.0f;
        this->field_84.mEnabled = 0;
        this->field_84.mPaused = 1;
        this->field_0 = 0;
        break;
    }
}

// Chain on/off switch for both chain members. Re-registers the vision/voice
// sub-objects (aiRebootAction/E0 on +0x3380, vtable calls on the embedded
// +0x3E9C voice, refreshes the wave target / arts music table, and toggles
// the arts-select menu.
void cf::CChainState::Tmr_SetActive(int val) {
    if (this->field_4 != 0) {
        if (val != 0) {
            this->field_4->dispatchItemLoad(0x4000);
            this->field_4->rebootAction();
            if (this->field_4->mTarget[0] != 0)
                this->field_4->mTarget[0]->field4EC |= 0x1000;
        } else {
            this->field_4->clearRingBits0006();
            static_cast<cf::CObjectState*>(this->field_4->cf::CActorState::unk4)->clearStateFlags8(0x4000);
        }
    }
    if (this->field_8 != 0) {
        if (val != 0) {
            this->mChainTemp.saveSlots(this->field_8);
            mWave.set(this->field_8);
            this->field_8->CActorParam_setupActorState();
            this->field_8->requestItemLoad(0x40);
            this->field_8->dispatchItemLoad(0x4000);
            this->field_8->CBattleState_clearStatusId(0xeb);
            this->field_8->rebootAction();

            // Only when the actor that started the chain is within 50 of it.
            u32 id = this->field_C;
            cf::CfObjectActor* actor = this->field_8;
            cf::CfObjectActor* owner = getActor(id);
            f32 distSq;
            if (owner == 0) {
                distSq = 99999.0f;
            } else {
                ml::CVec3 diff = *owner->CfObject_getPosVector() - *actor->CfObject_getPosVector();
                distSq = diff.lenSq();
            }
            if (distSq < 2500.0f)
                this->field_8->CObjectParam_signalActionEnd(this->field_C);
            if (this->field_8->unk8C_3 != 5)
                this->field_8->CActorParam_applyStoredArtsGauge();
            else
                this->field_8->CActorParam_setTensionPoints(0.0f);
            if (this->field_8->mTarget[0] != 0)
                this->field_8->mTarget[0]->field4EC |= 0x1000;
        } else {
            this->field_8->clearRingBits0006();
            static_cast<cf::CObjectState*>(this->field_8->cf::CActorState::unk4)->clearStateFlags8(0x4000);
            if (mWave.mObject != 0)
                CfModel_GetSpeedRate(&static_cast<cf::CfObjectMove&>(*mWave.mObject), &ml::CCol3::white.r);
            mWave.clear();
            this->mChainTemp.restoreSlots(this->field_8);
        }
    }
    if (val != 0) {
        cf::CfGameManager::syncBattleState(static_cast<cf::CfObjectMove*>(this->field_8));
        CMenuArtsSelect_setDisabled();
        CMenuArtsSelect_ResetSlotAnims();
    } else {
        cf::CfGameManager::processFieldEffects();
        CMenuArtsSelect_setDisabled();
    }
}

// Starts a chain on the state object with the two battle objects and actor
// id, gated by the battle-manager state and the sudden-commu flag.
int cf::CChainState::Tmr_Start(cf::CfObjectActor* p1, cf::CfObjectActor* p2, u32 p3) {
    int ok;
    if (field_0 != 0) {
        ok = 0;
    } else {
        // Battle-phase gate: phases 1..0x18 block chain starts.
        // Retail calls the singleton getter once per gate (reload into r3).
        u8 v = cf::CBattleManager::getInstance()->mChain.mHead.field_2;
        // Battle-phase gate: phases 1..0x18 block chain starts. The
        // constant-first `1 <= v` keeps retail's two standalone cmplwi
        // compares; `v >= 1` lets MWCC fold the range to addi/rlwinm/cmpli.
        int inRange = 0;
        if (cf::CHAIN_STATE_START <= v) {
            if (v <= cf::CHAIN_STATE_END_VOICES)
                inRange = 1;
        }
        if (inRange != 0) {
            ok = 0;
        } else {
            int commu = cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive();
            ok = (commu == 0);
        }
    }
    if (ok == 0) return 0;

    field_0 = 1;
    field_4 = p1;
    field_8 = p2;
    field_C = p3;
    visionSharedStateFlags |= 1;
    startChainTimer(&field_84, (p1->unk64 >> 1) & 1);
    field_84.mTimer = 0.0f;
    field_84.mEnabled = 1;
    field_84.mPaused = 1;
    Tmr_SetActive(1);
    return 1;
}

// Whether the arts in one of the eight normal slots are of the reverse-cone range type
// and pass the usage check.
static inline int isConeReverseArts(cf::CfObjectActor* obj, int slot) {
    if (0 > slot || slot >= 8) return 0;
    cf::CAttackParam* arts = (cf::CAttackParam*)getArtsParamAtCnt(obj->CActorParam_getArtsSet(), slot);
    if (checkArtsFull(arts, obj, -2) != 0) return 0;
    return arts->unk5E == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE;
}

// Actor kind 5 has no talent arts (slot 8).
static inline int isMissingSlot(cf::CfObjectActor* obj, int slot) {
    return obj->unk8C_3 == 5 && slot == 8;
}

// Usage check of an arts slot; slot 8 is the talent arts.
static inline int checkSlotArts(cf::CfObjectActor* obj, int slot, int flags) {
    if (slot < 8) {
        return checkArtsFull((cf::CAttackParam*)getArtsParamAtCnt(obj->CActorParam_getArtsSet(), slot), obj, flags);
    }
    if (slot == 8) {
        return checkArtsFull((cf::CAttackParam*)obj->CActorParam_getArtsSet()->getArtsParamRC(2, 0), obj, flags);
    }
    return 0;
}

// Chain-target arts gate: with an active chain, when flag==0 scan arts slot
// cnt - if it passes checkArtsFull and its id is not 2 the chain is usable;
// otherwise only fail while the chain state is still in state 2.
int cf::CChainState::Tmr_GateArts(cf::CfObjectActor* obj, int flag, int cnt) const {
    if (field_0 != 0) {
        if (flag == 0) {
            if (isConeReverseArts(obj, cnt)) return 1;
        }
        if (field_0 != 2) return 1;
    }
    return 0;
}

// Chain-start usability gate: only allow starting a chain on obj when it
// passes the battle-object usability check.
int cf::CChainState::Tmr_StartUsable(cf::CfObjectActor* obj) {
    if (Tmr_IsUsable(obj) == 0) return 0;
    return Tmr_ScanUsable(obj, 1);
}

// Battle-object usability check: chainable (vtable 0x2bc), owns the actor id
// flags (testActorStatus), and in arts-select mode is not on cooldown
// (vtable 0x158/0x15c timers).
int cf::CChainState::Tmr_IsUsable(cf::CfObjectActor* obj) {
    if (obj->CActorParam_isBattleLocked() != 0) return 0;
    u32 id1 = *static_cast<cf::CObjectState*>(obj->cf::CActorState::unk4)->getStateData();
    if (testActorStatus(obj, &id1, 0x803) == 0) return 0;
    u32 id2 = *static_cast<cf::CObjectState*>(obj->cf::CActorState::unk4)->getStateData();
    if (testActorStatus(obj, &id2, 0x1a) != 0) return 0;
    if (obj->unk8C_3 == 5) {
        if (obj->CBattleState_isStatusActive(0xf0) != 0) return 0;
        if (obj->CBattleState_isStatusActive(0xf1) != 0) return 0;
        u32 id3 = *static_cast<cf::CObjectState*>(obj->cf::CActorState::unk4)->getStateData();
        if (testActorStatus(obj, &id3, 0xb) != 0) return 0;
        f32 a = obj->CActorParam_getArtsGauge();
        f32 b = obj->CActorParam_UnkVirtualFunc50();
        if (b <= a) return 0;
    }
    return 1;
}

// Arts-select usability scan: returns 1 when the first selectable arts slot
// (through the menu, or the battle object directly) passes all gates.
// Per-slot pipeline: menu slot check (state-2 path only), busy-slot skip
// (slot 8 while field_3F28 == 5), a pre-check that drops slots whose arts
// param is flagged (id == 2 via checkArtsFull -2), then the real usage check
// with the caller flag (slot 8 uses the RC arts param).
int cf::CChainState::Tmr_ScanUsable(cf::CfObjectActor* obj, int flag) {
    int flags = 0x22;
    if (flag) flags |= 0x10;

    if (this->field_0 == 2) {
        CMenuArtsSelect* menu = CMenuArtsSelect_getInstance();
        if (menu == 0) return 1;
        for (int i = 0; i <= 8; i++) {
            if (menu->checkSlotUsable(i) != 0) continue;
            if (isMissingSlot(obj, i)) continue;
            if (isConeReverseArts(obj, i)) continue;
            if (checkSlotArts(obj, i, flags) == 0) return 1;
        }
    } else {
        for (int i = 0; i <= 8; i++) {
            if (isMissingSlot(obj, i)) continue;
            if (isConeReverseArts(obj, i)) continue;
            if (checkSlotArts(obj, i, flags) == 0) return 1;
        }
    }
    return 0;
}
