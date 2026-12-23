#include "kyoshin/action/CActParamAnim.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/CUIErrMesWin.hpp"
#include "kyoshin/cf/chain/CChainCombo.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/cf/CArtsSet.hpp" // cf::CAttackParam (arts param +0x5e probe)
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
// CfObjectMove_setAnimModeArgs is also declared locally (with different arg spellings) by
// CBattleManager.cpp / CVision.cpp, which include CChain.hpp via
// CBattleManager.hpp - keep it out of the header like the trio above.
// (func_800F3970: single shared decl on kyoshin/cf/CBattleManager.hpp.)
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/ObjListAccess.hpp"
// (The former TU-local voice-dispatch pads are gone. Their slots are
// recovered: the first dispatched on the actor's CfObjectMove base at +0x3E9C
// (slots +0x4C / +0x50 = CObjectParam_getSelfObjectId /
// CObjectParam_signalActionEnd); the second dispatched on the actor itself at
// slot +0x2BC (= CActorParam_isBattleLocked). The three users below are the
// cf::CChainActor manual-vtable slots +0x68 / +0x6C / +0x70.)
namespace cf {
    CChain::CChain(){
        // The member sub-objects construct implicitly before this body, in
        // declaration order: actor-list / member / two timers / time / chance /
        // combo (retail interleaves the inlined vptr-store ctors of member,
        // timers and chance between the out-of-line actor-list, time and
        // combo ctors). The body mirrors the retail reset block.
        mChainMenu.trackChainPlayer();
        mErrMes.sub.isActive = 0;
        mHead.field_2 = cf::CHAIN_STATE_IDLE;
        // Retail keeps this branch: the condition is forwarded to the constant
        // 0 just stored, but MWCC does not fold the branch itself.
        if (mHead.field_2 != cf::CHAIN_STATE_IDLE) {
            mChainTime.setTime(1.0f, 0);
            visionSharedStateFlags &= 0xFE;
        }
        mHead.field_2 = cf::CHAIN_STATE_IDLE;
        mHead.field_0 = 0;
        mHead.field_1 = -1;
        mChainTime.resetChainTime();
        mChainActorList.ClearAll();
        mChainMember.Clear();
        mChainCombo.func1();
        mChainMenu.trackChainPlayer();
        mErrMes.clear();
        CChain_DiscardVoiceId();
    }


}

// Battle chain types: 1..0x18. The constant-first `1 <= type` keeps retail's
// two standalone cmplwi compares (`type >= 1` folds to (u8)(type-1)<=23).
static inline int chainIsBattleType(const cf::CChain* chain) {
    int ok = 0;
    if (cf::CHAIN_STATE_START <= chain->mHead.field_2 &&
        chain->mHead.field_2 <= cf::CHAIN_STATE_END_VOICES) {
        ok = 1;
    }
    return ok;
}
// Arts-combo chain types: 0xA..0xC or 0x14..0x15.
static inline int chainIsComboType(cf::CChain* chain) {
    int flag = 1;
    int ok = 0;
    if (cf::CHAIN_STATE_SET_TIMERS <= chain->mHead.field_2 &&
        chain->mHead.field_2 <= cf::CHAIN_STATE_WAIT_VOICE) {
        ok = 1;
    }
    if (ok == 0) {
        ok = 0;
        if (cf::CHAIN_STATE_ACTION_CHECK <= chain->mHead.field_2 &&
            chain->mHead.field_2 <= cf::CHAIN_STATE_ARTS_CHECK) {
            ok = 1;
        }
        if (ok == 0) {
            flag = 0;
        }
    }
    return flag;
}
// Full chain-state reset: seed the chain timer when the chain type is set,
// clear the type/actor bytes, then reset every sub-object (time, actor list,
// member list, combo, chain-menu state, error-message record, voice).
void cf::CChain::CChain_ResetChainState() {
    if (mHead.field_2 != cf::CHAIN_STATE_IDLE) {
        mChainTime.setTime(1.0f, 0);
        visionSharedStateFlags &= 0xFE;
    }
    mHead.field_2 = cf::CHAIN_STATE_IDLE;
    mHead.field_0 = 0;
    mHead.field_1 = -1;
    mChainTime.resetChainTime();
    mChainActorList.ClearAll();
    mChainMember.Clear();
    mChainCombo.func1();
    mChainMenu.trackChainPlayer();
    mErrMes.clear();
    CChain_DiscardVoiceId();
}
// Per-frame chain update: after the battle-manager / mode-flag gates, sweep
// the actor list (dead-actor removal, member rebuild, run-linkage), then when
// a chain type is active decrement both chain timers and advance the chance /
// voice / time / menu sub-objects; finally forward the err-mes record.
void cf::CChain::UpdatePerFrame() {
    if (cf::CfGameManager::isSceneLoading() != 0) return;
    // rlwinm r0,r0,0,12,12: bit 19 (0x80000) of the mode-flag word.
    if ((gmPauseFlags & 0x80000) != 0) return;
    this->mChainActorList.SweepDeadActors();
    mChainMember.SweepDead();
    this->mChainActorList.RebuildLinks();
    if (mHead.field_2 != cf::CHAIN_STATE_IDLE) {
        mChainMember.UpdateAll();
        if (this->mChainTimer1.unk0 > 0) this->mChainTimer1.unk0--;
        if (this->mChainTimer2.unk0 > 0) this->mChainTimer2.unk0--;
        this->mChainChance.tickCount();
        this->TickChain();
        tickChainTimer(&this->mChainTime);
        mChainMenu.consumeChainToggles();
        CChain_RetireVoiceId();
    }
    mErrMes.refreshSub();
}
// Chain-start path for the arts combo: valid only for chain types in the
// gauge-accumulating ranges (0xA..0xC or 0x14..0x15); resolves the member
// entry for the target battle object, registers the combo, and refreshes the
// arts-voice flag from the current arts id.
void cf::CChain::StartArtsCombo(cf::CfObjectActor* target) {
    if (!chainIsComboType(this)) return;

    s8 idx = mHead.field_0;
    cf::CChainActor* actor;
    if ((int)idx < (int)mChainMember.mCount) {
        actor = mChainMember.mActors[idx];
    } else {
        actor = 0;
    }
    u32 actorKey;
    if (actor != 0) {
        actorKey = (u32)actor->unk0;
    } else {
        actorKey = 0;
    }
    if ((u32)target != actorKey) return;
    if (mHead.field_3 != 0) return;
    mChainCombo.update(target);
    if (mHead.field_8 == 0) return;
    cf::CActorParam_UnkStruct1* holder = target->CActorParam_getMoveRecord();
    cf::CAttackParam* arts = holder->unk50;
    mHead.field_9 = isArtsUsable(arts->unk48, 1) ? 0 : 1;
}

// Raises the damage by the rate of one actor status. name-guess
static inline void addDamageRate(cf::CActorParam_UnkStruct1* damage, cf::CfObjectActor* obj, int id) {
    f32 bonus = (f32)damage->getRoundedDamage() * cf::getActorStatusRate(obj, id);
    damage->unk5C += bonus;
    damage->unk58 += cf::getActorStatusRate(obj, id);
}

// Whether the current art has no hit left. name-guess
static inline int isLastHit(cf::CfObjectActor* obj) {
    if (obj->CActorParam_getMoveRecord()->unk50 != 0) {
        int hitCount = obj->CActorParam_getMoveRecord()->unk50->unk44;
        if (obj->CActorParam_getStatsSlot() < hitCount - 1) return 0;
    }
    return 1;
}

// Applies a chain hit of the current member: damage bonus, combo payout, last-hit flag.
void cf::CChain::RegisterCombo(cf::CfObjectActor* target) {
    if (!chainIsComboType(this)) return;
    cf::CChainActor* actor = mChainMember.getActor(mHead.field_0);
    if (target != (actor != 0 ? actor->unk0 : 0)) return;

    if (mHead.field_8 != 0) {
        cf::CActorParam_UnkStruct1* damage = target->CActorParam_getBattleStats();
        if (mHead.field_9 != 0) {
            addDamageRate(damage, target, 0x4A);
            if (mChainMember.HasCount(1) != 0) {
                addDamageRate(damage, target, 0x4B);
            }
        } else {
            addDamageRate(damage, target, 0x40);
        }
    }

    // Register the combo once, then flag the last hit of the current art.
    if (mHead.field_3 == 0) {
        mChainCombo.payout(target);
    }
    mHead.field_3 = 1;
    mHead.field_4 = isLastHit(target);
}
// Chain-state driver: after the chain-start gate (battle-manager mode flag /
// current actor's run-key availability), either runs the chain-start block
// (re-arm the member list, chain time, actor reslist, menu / err-mes / combo
// records, then jump to state 0x1a) or dispatches the current state byte
// through the jump table (chain types 0..0x1a).
// Chain-gauge accumulation: when the chain is active (type byte set and the
// battle-object flag bit 2 set), add the frame delta to the gauge at 0x1EF0,
// clamped to 0x98967F. Only chain types 0xA..0xC and 0x14..0x15 accumulate.
void cf::CChain::AccumGaugeDelta(cf::CChainFlag* flag, float f1) {
    if (mHead.field_8 != 0 && (flag->field_0x3F00 & 4) != 0) {
        if ((int)f1 > 0) {
            if (!chainIsComboType(this)) return;
            cf::CChainChance* tail =
                &mChainChance;
            int sum = tail->mGauge.mValue + (int)f1;
            tail->mGauge.mValue = sum;
            if (sum > 0x98967F) tail->mGauge.mValue = 0x98967F;
        }
    }
}
// name-guess
void cf::CChain::discardVoice() { CChain_DiscardVoiceId(); }


// No battle, no member, no target, or the member list is flagged. name-guess
inline int cf::CChain::isChainBroken() {
    if ((gmGameFlags & 0x400000) != 0) return 1;
    if (getCurrentActor() == 0) return 1;
    if (getCurrentActor()->getRunKey() == 0) return 1;
    return mChainMember.mFlag;
}

// Unlinks the members and puts time, move locks, menu and messages back. name-guess
inline void cf::CChain::endChain() {
    mChainMember.LinkList(0, -1);
    mChainTime.setTime(1.0f, 0);
    visionSharedStateFlags &= 0xFE;
    mChainMember.StepTargets(0);
    mChainActorList.setMoveLocks(0);
    cf::CfGameManager::processFieldEffects();
    mErrMes.resetRecord();
    if (mHead.field_8 != 0) {
        mChainChance.mGauge.drain();
    }
    mChainCombo.func1();
    mChainMenu.updateChainPlayer();
}

void cf::CChain::TickChain() {
    if (isChainBroken() != 0) {
        if (mHead.field_2 < cf::CHAIN_STATE_LINK_CHECK && mHead.field_8 != 0) fillChainStock();
        endChain();
        mHead.field_2 = cf::CHAIN_STATE_TEARDOWN;
    }
    switch (mHead.field_2) {
    case cf::CHAIN_STATE_IDLE:
        break;
    case cf::CHAIN_STATE_START: {
        // Every member follows the first actor's target.
        cf::CChainActor* actor = getCurrentActor();
        cf::CfObjectActor* target = MapFx_ResolveOwner(findObjectById(getCurrentActor()->getRunKey()));
        if (target != 0) {
            mChainActorList.FindOrCreateActor(target);
        }
        mChainMember.setRunKeys(getCurrentActor()->getRunKey());
        visionSharedStateFlags |= 1;
        mChainMenu.requestArtsRef();
        getCurrentActor()->unk0->setAnimModeArgs(0x1b, 0, 3, 1);
        cf::CBattleManager::getInstance()->func_800F3970(getCurrentActor()->unk0, 0, 0, 0);
        mChainChance.reset();
        CChain_ResetVoiceMgr();
        actor->reloadVoice(0, 0);
        cf::CfSoundMan::playActorSound(0, 0x69, 0, 0, 0.6f);
        mHead.field_7 = 1;
        mHead.field_5 = 0;
        mHead.field_2++;
        break;
    }
    case cf::CHAIN_STATE_LINK_SCAN: {
        // Wait for the menu, the voice and every member before the first link.
        cf::CChainActor* actor = getCurrentActor();
        if (mChainMenu.isChainMenuBusy() == 0) break;
        if (actor->queryVoice() != 0) break;
        if (mChainMember.CheckCondition(6, 1) == 0) break;
        if (mChainMember.CheckCondition(0x1f, 0) != 0) break;
        if (mChainActorList.HasValidTarget() != 0) break;
        mChainMember.clearStatus(0x11);
        mHead.field_2 = cf::CHAIN_STATE_LINK_CHECK;
        break;
    }
    case cf::CHAIN_STATE_LINK_CHECK:
        if (mHead.field_8 != 0) {
            mHead.field_2 = cf::CHAIN_STATE_ADVANCE_LINK;
        } else {
            mHead.field_2 = cf::CHAIN_STATE_EXTEND;
        }
        break;
    case cf::CHAIN_STATE_ADVANCE_LINK:
        AdvanceChainLink();
        break;
    case cf::CHAIN_STATE_TRY_EXTEND:
        TryExtend();
        break;
    case cf::CHAIN_STATE_EXTEND: {
        // Queue the talent action on the current member.
        cf::CChainActor* actor = getCurrentActor();
        mHead.field_3 = 0;
        mHead.field_4 = 0;
        mHead.field_6 = 1;
        setRunKeys(actor);
        cf::CAIActionSlot slot;
        slot.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_14;
        slot.unk12 = -1;
        slot.unk14 = 0.0f;
        slot.entry.flags = 0;
        slot.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
        actor->unk0->ringAppend(&slot);
        mChainTime.setTime(1.25f, 0);
        mChainTimer1.unk0 = 0x3c;
        mHead.field_2++;
        break;
    }
    case cf::CHAIN_STATE_LINK_ACCEPT: {
        cf::CChainActor* actor = getCurrentActor();
        if (!actor->unk0->hasActorStatus(0xa)) {
            if (mHead.field_6 != 0) {
                mErrMes.regEntryS1(actor->unk0);
                mHead.field_6 = 0;
            }
            if (mChainTimer1.unk0 > 0) break;
            actor->unk0->ring.queue.clear();
            mHead.field_2 = cf::CHAIN_STATE_MEMBER_ADVANCE;
        } else {
            mErrMes.regEntryS3(actor->unk0);
            mChainTimer1.unk0 = 5;
            mHead.field_2++;
        }
        break;
    }
    case cf::CHAIN_STATE_LINK_TIMER_A:
        if (mChainTimer1.unk0 > 0) break;
        mChainTime.setTime(0.3f, 1);
        mChainTimer1.unk0 = 0xa;
        mHead.field_2++;
        break;
    case cf::CHAIN_STATE_LINK_TIMER_B:
        if (mChainTimer1.unk0 > 0) break;
        mChainTime.setTime(1.0f, 0);
        mHead.field_2 = cf::CHAIN_STATE_SET_TIMERS;
        break;
    case cf::CHAIN_STATE_SET_TIMERS:
        mChainTimer1.unk0 = 0x1e;
        mChainTimer2.unk0 = 0x96;
        mHead.field_2++;
        break;
    case cf::CHAIN_STATE_DRIVE_EXTEND:
        DriveChainExtend();
        break;
    case cf::CHAIN_STATE_WAIT_VOICE:
        if (mChainTimer1.unk0 > 0) break;
        if (getCurrentActor()->queryVoice() != 0) break;
        mHead.field_2 = cf::CHAIN_STATE_MEMBER_ADVANCE;
        break;
    case cf::CHAIN_STATE_MEMBER_ADVANCE:
        // Decide whether the chain goes on after the current member.
        if (mHead.field_1 != -1) {
            mChainMember.LinkList(0, mHead.field_1);
        }
        mHead.field_1 = mHead.field_0;
        if (mHead.field_7 != 0) {
            mHead.field_2 = cf::CHAIN_STATE_MEMBER_RELINK;
            break;
        }
        if (mChainMember.getActor(getNextIndex())->checkArtsUsable(0) == 0) {
            mHead.field_2 = cf::CHAIN_STATE_COUNTER_DRAIN;
            break;
        }
        if (mHead.field_A == 0 && mHead.field_8 != 0) {
            mHead.field_2 = cf::CHAIN_STATE_CHANCE_ROLL;
            break;
        }
        mHead.field_2 = cf::CHAIN_STATE_COUNTER_DRAIN;
        break;
    case cf::CHAIN_STATE_MEMBER_RELINK: {
        cf::CChainActor* actor = getCurrentActor();
        cf::CChainActor* next = mChainMember.getActor(getNextIndex());
        mChainTime.setTime(0.3f, 0);
        mChainMember.LinkList(1, mHead.field_0);
        if (mHead.field_7 != 0) {
            actor->reloadVoice(1, next);
        } else {
            actor->reloadVoice(3, 0);
        }
        mHead.field_2++;
        break;
    }
    case cf::CHAIN_STATE_MEMBER_SWITCH:
        if (getCurrentActor()->queryVoice() != 0) break;
        mHead.field_0 = getNextIndex();
        if ((int)mChainMember.mCount - 1 <= mHead.field_0) {
            mHead.field_7 = 0;
        }
        mHead.field_2 = cf::CHAIN_STATE_LINK_CHECK;
        break;
    case cf::CHAIN_STATE_CHANCE_ROLL: {
        s8 next = getNextIndex();
        cf::CfObjectActor* obj = getCurrentActor()->unk0;
        if (mChainChance.rollActivation(obj, mChainMember.getActor(next)->unk0) != 0) {
            mChainTime.setTime(0.3f, 0);
            mHead.field_2++;
        } else {
            mHead.field_2 = cf::CHAIN_STATE_COUNTER_DRAIN;
        }
        break;
    }
    case cf::CHAIN_STATE_ACTION_SELECT: {
        u8 success;
        if (mChainChance.readPadAction(&success) != 0) {
            if (success != 0) {
                mHead.field_2 = cf::CHAIN_STATE_MEMBER_RELINK;
            } else {
                mHead.field_2 = cf::CHAIN_STATE_COUNTER_DRAIN;
            }
        }
        break;
    }
    case cf::CHAIN_STATE_TALENT_TIMER:
        mChainTimer1.unk0 = 0x1e;
        mHead.field_10 = 1;
        mHead.field_2++;
        break;
    case cf::CHAIN_STATE_TARGET_STATUS:
        if (mChainTimer1.unk0 > 0) break;
        if (getCurrentActor()->unk0->hasActorStatus(6)) {
            mHead.field_2 = cf::CHAIN_STATE_TRY_EXTEND;
        }
        break;
    case cf::CHAIN_STATE_ACTION_CHECK: {
        s8 index = mHead.field_0;
        mChainTimer1.unk0 = 0x1e;
        mHead.field_C = getMemberObject(index)->CObjectParam_getSelfObjectId();
        mHead.field_2++;
        break;
    }
    case cf::CHAIN_STATE_ARTS_CHECK:
        if (mHead.field_C == getCurrentObject()->CObjectParam_getSelfObjectId()) {
            if (mChainTimer1.unk0 > 0 || !getCurrentActor()->unk0->hasActorStatus(6)) break;
        } else {
            getCurrentObject()->rebootAction();
        }
        mHead.field_2 = cf::CHAIN_STATE_MEMBER_ADVANCE;
        break;
    case cf::CHAIN_STATE_COUNTER_DRAIN:
        if (mHead.field_8 != 0) {
            mChainChance.mGauge.drain();
        }
        mChainTime.setTime(1.0f, 0);
        mHead.field_2++;
        break;
    case cf::CHAIN_STATE_CANCEL:
        if (mChainMember.CheckCondition(6, 1) == 0) break;
        if (mHead.field_8 != 0) {
            for (s8 i = 0; i < mChainMember.getCount(); i++) {
                getMemberObject(i)->setAnimModeArgs(0x1b, 0, 5, 1);
            }
            bool backward = ml::math::mtRand(2) != 0;
            s8 index = mHead.field_0;
            mHead.field_5 = backward;
            mChainMember.getActor(index)->reloadVoice(4, 0);
            mHead.field_0 = getNextIndex();
            mHead.field_2++;
        } else {
            endChain();
            mHead.field_2 = cf::CHAIN_STATE_TEARDOWN;
        }
        break;
    case cf::CHAIN_STATE_END_VOICES:
        if (mHead.field_0 != mHead.field_1) {
            if (getCurrentActor()->queryVoice() == 0) {
                getCurrentActor()->reloadVoice(5, 0);
                mHead.field_0 = getNextIndex();
            }
        }
        if (mChainMember.CheckCondition(6, 1) == 0) break;
        endChain();
        mHead.field_2++;
        break;
    case cf::CHAIN_STATE_END_VOICES_LAST:
        if (mHead.field_0 != mHead.field_1) {
            if (getCurrentActor()->queryVoice() == 0) {
                getCurrentActor()->reloadVoice(5, 0);
                mHead.field_0 = getNextIndex();
            }
        }
        if (getCurrentActor()->queryVoice() != 0) break;
        mHead.field_2 = cf::CHAIN_STATE_TEARDOWN;
        return;
    case cf::CHAIN_STATE_TEARDOWN:
        mHead.field_0 = 0;
        mHead.field_1 = -1;
        mChainActorList.MergeList(&mChainMember);
        CChain_DiscardVoiceId();
        mHead.field_2 = cf::CHAIN_STATE_IDLE;
        break;
    }
}
// Chain-start driver: resolve the current member actor, clear the per-chain
// state bytes, seed the chain timer (0x96) and the chain gauge from the
// battle-object slot 0x5b4 query, then fan the run key out to every member
// (slot 0x6c), arm the arts-select voice (sub8 slot 0x20), refresh the
// tracked player, and only when a voice is loaded re-arm the chain menu.
void cf::CChain::AdvanceChainLink() {
    cf::CChainActor* actor = getCurrentActor();
    mHead.field_3 = 0;
    mHead.field_4 = 0;
    mHead.field_6 = 1;
    mHead.field_A = 0;
    mHead.field_10 = 0;
    mHead.field_14 = actor->unk0->CfObject_getMoveHeadAngle();
    mChainTimer1.unk0 = 0x96;
    mChainMember.setRunKeys(actor->getRunKey());
    actor->unk0->CBattleState_clearStatusId(0xeb);
    cf::CfGameManager::syncBattleState(static_cast<cf::CfObjectMove*>(actor->unk0));
    if (mHead.field_1 != -1) {
        mChainMenu.reinitChainPlayer();
        actor->reloadVoice(2, 0);
        Chain_EmitCountEvents(actor->unk0);
    }
    mHead.field_2++;
}

void cf::CChainActor::setRunKey(int key) {
    unk0->CObjectParam_signalActionEnd(key);
}

// Object id of the battle object's target.
int cf::CChainActor::getRunKey() {
    return unk0->CObjectParam_getSelfObjectId();
}

// Waits for the current member to settle, then moves on to its command selection.
void cf::CChain::TryExtend() {
    cf::CChainActor* actor = mChainMember.getActor(mHead.field_0);
    if (mHead.field_6 != 0) {
        // Wait until the member stops turning, or the timer runs out.
        f32 heading = mHead.field_14;
        mHead.field_14 = actor->unk0->CfObject_getMoveHeadAngle();
        if ((actor->checkVoice() != 0 && mHead.field_14 == heading) || mChainTimer1.unk0 <= 0) {
            mErrMes.regEntryS2(actor->unk0);
            mChainMenu.requestAnimReset();
            mChainTimer2.unk0 = 45;
            mHead.field_6 = 0;
        } else {
            mErrMes.regEntryS1(actor->unk0);
        }
    } else if (actor->checkArtsUsable(1) == 0 && mChainTimer2.unk0 <= 0) {
        mHead.field_2 = cf::CHAIN_STATE_MEMBER_ADVANCE;
        mHead.field_A = 1;
        return;
    }

    if (actor->checkVoice() != 0 || mChainTimer1.unk0 <= 0) {
        mChainTime.setTime(0.0f, 1);
    } else {
        mChainTime.setTime(1.0f, 0);
    }

    u8 useTalent;
    if (mChainMenu.isChainReady(&useTalent) == 0) return;
    mChainTime.setTime(1.0f, 0);
    if (useTalent != 0) {
        // Chara 1 with either of its two state bits set.
        int stanceActive;  // name-guess
        if (actor->getCharaId() != 1) {
            stanceActive = 0;
        } else if ((actor->unk0->unk3374 & 0x4000) == 0 && (actor->unk0->unk3374 & 0x8000) == 0) {
            stanceActive = 0;
        } else {
            stanceActive = 1;
        }
        if (stanceActive != 0) {
            mErrMes.regEntryS2(actor->unk0);
            mHead.field_2 = cf::CHAIN_STATE_TALENT_TIMER;
            return;
        }
    }
    if (useTalent != 0) {
        bool charaFour = actor->getCharaId() == 4;
        if (charaFour) {
            mErrMes.regEntryS3(actor->unk0);
            mHead.field_2 = cf::CHAIN_STATE_ACTION_CHECK;
            return;
        }
    }
    mErrMes.regEntryS3(actor->unk0);
    mHead.field_2 = cf::CHAIN_STATE_SET_TIMERS;
}
// Chain-extension driver: resolve the member actor and its battle object,
// then gate on the arts-table entry (indexed by field_3590 % field_3598):
// when the entry is the special id-1 record (or the +0x3594 gate is clear)
// the actor-id checks (testActorStatus with 0xA/0xB masks) decide whether to
// re-arm the chain timer; otherwise the chain just continues while the
// second timer is still running.
void cf::CChain::DriveChainExtend() {
    cf::CfObjectActor* obj = getCurrentObject();
    if (obj->ring.queue.size() != 0 && (int)obj->ring.queue[0].entry.b9 != cf::CAIActionEntry::AI_ACTION_TYPE_1) {
        if (mChainTimer2.unk0 > 0) return;
    } else if (obj->hasActorStatus(0xA) || obj->hasActorStatus(0xB)) {
        if (mChainTimer1.unk0 > 0) return;
        if (mHead.field_4 == 0) return;
    } else {
        if (mChainTimer1.unk0 > 0) return;
    }
    mChainTimer1.unk0 = 2;
    mHead.field_2++;
}
// Chain-start validation + activation: after the presentation gate
// (isGlobalCamFlagSet(0x4000000)) and the battle-object / battle-manager checks,
// resolve the target battle object (explicit key, or the first player's
// embedded spot minus 0x3E9C - the resolution runs twice, once for the gate
// key and once for the activation target), activate the member actors
// (slot 0x6c fan-out), re-arm the actor reslist (slot 0x1c), and initialize
// every chain sub-object. Returns 1 on success.
int cf::CChain::TryActivateChain(cf::CfObjectActor* param) {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) return 0;
    if (param != 0 && (param->cf::CfObject::unk64 & 4) != 0) {
        if (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj() != 0) return 0;
    }
    if (param == 0) {
        param = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    }
    if (param == 0) return 0;
    if (CheckActivateReady(param) == 0) return 0;
    mChainActorList.CollectChainable(&mChainMember, param);
    mChainMember.setRunKeys(param->CObjectParam_getSelfObjectId());
    mChainMember.StepTargets(1);
    mChainActorList.setMoveLocks(1);
    startChainTimer(&mChainTime,
                  (u8)((param->cf::CfObject::unk64 >> 1) & 1));
    mChainMember.LinkList(0, -1);
    cf::CChainActor* actor = mChainMember.FindKey(param);
    actor->makeEffect();
    mHead.field_1 = -1;
    mHead.field_0 = 0;
    mHead.field_8 = (u8)((param->cf::CfObject::unk64 >> 1) & 1);
    mChainChance.mGauge.mValue = 0;
    mChainCombo.func1();
    mChainMenu.trackChainPlayer();
    mErrMes.clear();
    Chain_EmitThresholdEvents(param);
    mHead.field_2 = cf::CHAIN_STATE_START;
    return 1;
}
// Chain-start validation: resolves the target battle object (explicit key, or
// the first player's embedded spot minus 0x3E9C), then gates on battle state
// (chain-state word, sudden-commu pause) and the chain-type byte before
// running the actor-list activation check.
int cf::CChain::CheckActivateReady(cf::CfObjectActor* param) {
    if (param == 0) {
        param = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    }
    if (param == 0) return 0;
    if (cf::CBattleManager::getInstance()->unk20C8.field_0 != 0) return 0;
    if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive() != 0) return 0;
    if (mHead.field_2 != cf::CHAIN_STATE_IDLE) return 0;
    return mChainActorList.CheckActivatable(param);
}

// Retail size 0x8: this-adjust +0x18 into the embedded actor list, then tail call.
void cf::CChain::chkActorList(cf::CfObjectActor* actor) {
    mChainActorList.FindOrCreateActor(actor);
}

// Passes the key to every actor and member, then removes it from the lists.
void cf::CChain::NotifyStateChange(u32 param) {
    _reslist_node<cf::CChainActor*>* node = mChainActorList.mChainActorList.mStartNodePtr->mNext;
    while (node != mChainActorList.mChainActorList.mStartNodePtr) {
        node->mItem->releaseEffect(param);
        node = node->mNext;
    }
    mChainMember.releaseEffects(param);
    // Retail keeps the second helper's compare as a dead instruction: the
    // original source nested `if (CChainMember::RemoveKey(...) == 0) return;` inside
    // the outer gate (the trailing branch folds, the compare stays).
    if (mChainActorList.RemoveActor(param) == 0) {
        if (mChainMember.RemoveKey(param) == 0) {
            return;
        }
    }
}

// Chara id of the battle object.
int cf::CChainActor::getCharaId() {
    return unk0->unk8C_3;
}

// Head flag +0x10 when the target is the player leader. name-guess
inline int cf::CChain::queryLeaderFlag(cf::CfObjectActor* target) {
    if (!chainIsBattleType(this)) return 0;
    if (target != cf::CfGameManager::getPlayer(0)) return 0;
    return mHead.field_10;
}

// Whether the target may act in the running chain.
int cf::CChain::ValidateTarget(cf::CfObjectActor* target) {
    if (!chainIsBattleType(this)) return 0;
    cf::CChainActor* actor = mChainMember.FindKey(target);
    if (actor == 0) return 0;
    int ret = mHead.field_2 >= (u32)cf::CHAIN_STATE_SET_TIMERS;
    if (ret != 0) {
        ret = mHead.field_2 <= (u32)cf::CHAIN_STATE_WAIT_VOICE;
    }
    if (ret == 0) {
        ret = queryLeaderFlag(target);
    }
    if (ret == 0) {
        ret = actor->checkFacing();
    }
    return ret;
}

bool cf::CChain::isValidChain(cf::CfObjectActor* actor, int a3) {
    if (chainIsBattleType(this)) {
        if (mHead.field_2 != cf::CHAIN_STATE_TRY_EXTEND) return true;
        if (actor->unk8C_3 == 5 && a3 != 0) return true;
    }
    return false;
}

// Chain-actor availability probe: valid only for chain types 1..0x18, then
// resolves the member-list entry for the target battle object and gates on
// the chain battle-object availability (CChain::ScanGimmickArts) plus the target's
// +0x3F60 flag word bit 16 (0x10000).
int cf::CChain::ProbeActorReady(CfObjectActor* target) {
    u32 v = mHead.field_2;
    int ok = 0;
    if (1 <= v && v <= 0x18) ok = 1;
    // The explicit else keeps MWCC's two-phase shape: the invalid path
    // re-writes ok = 0 before merging (retail `li r0,0; b`), with the
    // member lookup as the branch target.
    if (ok == 0) {
        ok = 0;
    } else {
        ok = mChainMember.FindKey(target) != 0;
    }
    int result = 0;
    int memberOk = 0;
    if (ok != 0) {
        if (ScanGimmickArts() == 0) memberOk = 1;
    }
    if (memberOk != 0) {
        cf::CActParamAnimGame* anim = target->mTarget[0];
        int flag = (anim != 0 && anim->hasFlag10000());
        if (flag == 0) result = 1;
    }
    return result;
}
// Chain-membership probe: valid only for chain types 1..0x18, then reports
// whether the member list holds an entry whose unk0 equals @p target.
bool cf::CChain::HasMemberEntry(cf::CfObjectActor* target) {
    u32 v = mHead.field_2;
    int valid = 0;
    if (1 <= v && v <= 0x18) valid = 1;
    if (valid == 0) return false;
    return mChainMember.FindKey(target) != 0;
}

// Scans the gimmick object list for a chain battle object (voice sub-object
// base minus 0x3E9C) whose battle id is 0x9C5; the first such object is
// validated through the word-holder / arts-category checks and returns
// whether its arts category byte equals 4.
// Retail passes the chain object in r3 at every call site (e.g.
// CChain::ProbeActorReady's `mr r3, r28; bl CChain::ScanGimmickArts`); the body ignores it.
int cf::CChain::ScanGimmickArts() {
    reslist<cf::CfObject*>* list = getReslistB48();
    _reslist_node<cf::CfObject*>* head = list->mStartNodePtr;
    _reslist_node<cf::CfObject*>* node;
    u32 local;
    cf::CfObjectActor* obj;
    for (node = head->mNext; node != head; node = node->mNext) {
        // Retail folds the null check into a conditional subtract on the
        // same register (a null entry just faults through the id read).
        obj = static_cast<cf::CfObjectActor*>(node->mItem);
        if (obj->unk8C_3 == 0x9C5) {
            local = *(int*)static_cast<cf::CObjectState*>(obj->cf::CActorState::unk4)->getStateData();
            if (testActorStatus(obj, &local, 0xA) == 0) return 0;
            cf::CActorParam_UnkStruct1* holder = obj->CActorParam_getMoveRecord();
            if (holder->unk50 == 0) return 0;
            return (holder->unk50->unk77 == 4)
                       ? 1
                       : 0;
        }
    }
    return 0;
}
