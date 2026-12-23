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
// name-guess: no recovered name at 0x80662A20/24/28/30/38 or 0x805381C8 in config/*/symbols.txt; roles inferred from CChain_PickVoiceId and the voice-reset helpers.
// Chain-voice state owned by this TU (retail .sdata/.data objects): the -1
// sentinel, per-chain-type id tables and default table are written/read by
// the chain state machine below.
s32 sChainVoiceId = -1;
int sChainVoiceIdMode2Type8[1] = { 0x7DB };
int sChainVoiceIdMode2TypeA[2] = { 0x7DB, 0x7DC };
int sChainVoiceIdMode3Types[2] = { 0x7DD, 0 };
int sChainVoiceIdMode3Default[2] = { 0x7DD, 0x7E0 };
int sChainVoiceIdMode2Default[3] = { 0x7DB, 0x7DC, 0x7DF };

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
            mChainTime.mTimer = 1.0f;
            mChainTime.mEnabled = 0;
            mChainTime.mPaused = 1;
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
    if (cf::CHAIN_STATE_LINK_SCAN <= chain->mHead.field_2 &&
        chain->mHead.field_2 <= cf::CHAIN_STATE_RELINK_18) {
        ok = 1;
    }
    return ok;
}
bool cf::CChain::isValidChain(cf::CfObjectActor* actor, int a3) {
    if (chainIsBattleType(this)) {
        if (mHead.field_2 != 5) return true;
        if (actor->unk8C_3 == 5 && a3 != 0) return true;
    }
    return false;
}

// Returns the chain-voice state: 0 when the global voice id is the -1
// sentinel, otherwise the voice-node lookup result for that id.
int CChain_QueryVoiceNode() {
    if ((u32)sChainVoiceId + 0x10000 == 0xffff) return 0;
    return CCharVoiceMan_IsNodeActive((u32)sChainVoiceId);
}
// Arts-combo chain types: 0xA..0xC or 0x14..0x15.
static inline int chainIsComboType(cf::CChain* chain) {
    int flag = 1;
    int ok = 0;
    if (cf::CHAIN_STATE_DRIVE_EXTEND <= chain->mHead.field_2 &&
        chain->mHead.field_2 <= cf::CHAIN_STATE_MEMBER_ADVANCE) {
        ok = 1;
    }
    if (ok == 0) {
        ok = 0;
        if (cf::CHAIN_STATE_ARTS_CHECK <= chain->mHead.field_2 &&
            chain->mHead.field_2 <= cf::CHAIN_STATE_COUNTER_DRAIN) {
            ok = 1;
        }
        if (ok == 0) {
            flag = 0;
        }
    }
    return flag;
}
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
void CChain_DiscardVoiceId();
extern "C" void CChain_ForwardVoiceClear(void* arg) { CChain_DiscardVoiceId(); }

// Reset the chain-voice manager and clear the global voice id back to the
// -1 (not loaded) sentinel. noinline: retail CChain::TickChain emits a real bl.
__declspec(noinline) void CChain_ResetVoiceMgr() {
    CCharVoiceMan_FlushAll();
    sChainVoiceId = -1;
}
// If a voice id is loaded, retire it (CCharVoiceMan_PlayNodeById) and clear the global
// back to the -1 sentinel. noinline: retail CChain_UpdatePerFrame emits a real bl.
__declspec(noinline) void CChain_RetireVoiceId() {
    if ((u32)sChainVoiceId + 0x10000 != 0xffff) {
        if (CCharVoiceMan_IsNodeActive((u32)sChainVoiceId) == 0) {
            if ((u32)sChainVoiceId + 0x10000 != 0xffff) {
                CCharVoiceMan_PlayNodeById((u32)sChainVoiceId);
                sChainVoiceId = -1;
            }
        }
    }
}
// Reload the chain voice: retire any currently loaded voice id, allocate a
// new voice node, and dispatch it against the battle-object sub-object.
// @p c (unused) mirrors the retail three-arg call shape.
void CChain_ReloadVoiceDispatch(int mode, cf::CfObjectActor* speaker, cf::CfObjectActor* other) {
    int ret = CChain_PickVoiceId(mode, speaker, other);
    if ((u32)sChainVoiceId + 0x10000 != 0xffff) {
        CCharVoiceMan_PlayNodeById((u32)sChainVoiceId);
        sChainVoiceId = -1;
    }
    int id = CCharVoiceMan_AllocChainVoiceId();
    sChainVoiceId = id;
    if ((u32)id + 0x10000 != 0xffff) {
        CCharVoiceMan_ForwardNodeCall(id, static_cast<cf::CfObjectMove*>(speaker), ret);
    }
}
// Chain-voice selection: pick a voice id by mode. Modes 0/4/5 roll simple
// mtRand-based ids; modes 2/3 pick from per-chain-type id tables; mode 1
// maps both objects' +0x3F28 chain types to internal ids, rolls whether the
// voice falls on the "continue" id range (0x7D3..) and switches on the second
// object's mapped type.
int CChain_PickVoiceId(int mode, cf::CfObjectActor* p1, cf::CfObjectActor* p2) {
    switch (mode) {
    case 0:
        return ml::math::mtRand(2) + 0x7d1;
    case 1: {
        // Declared in this order so MWCC maps them to r4/r5/r6 like retail.
        int m1;
        int t2;
        bool cont;
        cont = ml::math::mtRand(2) != 0;
        int v1 = p1->unk8C_3;
        if (v1 == 8) m1 = 3;
        else if (v1 == 9) m1 = 8;
        else if (v1 == 0xa) m1 = 9;
        else if (v1 == 0xb) m1 = 0xa;
        else if (v1 == 0xc) m1 = 0xb;
        else if (v1 == 0xd) m1 = 0xc;
        else m1 = v1;
        int v2 = p2->unk8C_3;
        if (v2 == 8) t2 = 3;
        else if (v2 == 9) t2 = 8;
        else if (v2 == 0xa) t2 = 9;
        else if (v2 == 0xb) t2 = 0xa;
        else if (v2 == 0xc) t2 = 0xb;
        else if (v2 == 0xd) t2 = 0xc;
        else t2 = v2;
        // flag precedes result so MWCC pins flag->r31, result->r30.
        int flag;
        int result = -1;
        if (m1 == 8 || m1 == 0xa) cont = 1;
        switch (t2) {
        case 1: result = cont != 0 ? 0x7d3 : 0x1f5; break;
        case 2: result = cont != 0 ? 0x7d4 : 0x1f6; break;
        case 3: result = cont != 0 ? 0x7d5 : 0x1f7; break;
        case 4: result = cont != 0 ? 0x7d6 : 0x1f8; break;
        case 5: result = cont != 0 ? 0x7d7 : 0x1f9; break;
        case 6: result = cont != 0 ? 0x7d8 : 0x1fa; break;
        case 7: result = cont != 0 ? 0x7d9 : 0x1fb; break;
        case 8: result = 0x7de; break;
        case 0xa: result = 0x7da; break;
        default: break;
        }
        if (result == 0x7d8) {
            flag = 0;
            if (m1 == 2 && t2 == 6 &&
                cf::CfGameManager::getQueuedFileEventCount() < 0x91) {
                flag = 1;
            }
            if (flag != 0) result = 0xc25;
        }
        return result;
    }
    case 2: {
        int m;
        int v = p1->unk8C_3;
        if (v == 8) m = 3;
        else if (v == 9) m = 8;
        else if (v == 0xa) m = 9;
        else if (v == 0xb) m = 0xa;
        else if (v == 0xc) m = 0xb;
        else if (v == 0xd) m = 0xc;
        else m = v;
        if (m == 8) return sChainVoiceIdMode2Type8[ml::math::mtRand(1)];
        if (m == 0xa) return sChainVoiceIdMode2TypeA[ml::math::mtRand(2)];
        return sChainVoiceIdMode2Default[ml::math::mtRand(3)];
    }
    case 3: {
        int m;
        int v = p1->unk8C_3;
        if (v == 8) m = 3;
        else if (v == 9) m = 8;
        else if (v == 0xa) m = 9;
        else if (v == 0xb) m = 0xa;
        else if (v == 0xc) m = 0xb;
        else if (v == 0xd) m = 0xc;
        else m = v;
        if (m == 8 || m == 0xa) return sChainVoiceIdMode3Types[ml::math::mtRand(1)];
        return sChainVoiceIdMode3Default[ml::math::mtRand(2)];
    }
    case 4:
        return ml::math::mtRand(2) + 0x835;
    case 5:
        return ml::math::mtRand(2) + 0x837;
    default:
        return -1;
    }
}
#pragma push
#pragma auto_inline off
// If a voice id is loaded, retire it and clear the global back to the -1
// sentinel (auto_inline off keeps CChain_ForwardVoiceClear's call a real bl).
void CChain_DiscardVoiceId() {
    if ((u32)sChainVoiceId + 0x10000 != 0xffff) {
        CCharVoiceMan_PlayNodeById((u32)sChainVoiceId);
        sChainVoiceId = -1;
    }
}
#pragma pop
// Full chain-state reset: seed the chain timer when the chain type is set,
// clear the type/actor bytes, then reset every sub-object (time, actor list,
// member list, combo, chain-menu state, error-message record, voice).
void cf::CChain::CChain_ResetChainState() {
    if (mHead.field_2 != cf::CHAIN_STATE_IDLE) {
        mChainTime.mTimer = 1.0f;
        mChainTime.mEnabled = 0;
        mChainTime.mPaused = 1;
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
void cf::CChain::TickChain() {
    // Head / member-list views stay inline (no named cast locals): a named
    // mirror local gets enregistered into a callee-saved register and shifts
    // the whole allocation away from retail.
    int flag;
    if ((gmGameFlags & 0x400000) != 0) {
        flag = 1;
    } else {
        u8 rawIdx = (u8)mHead.field_0;
        int count =
            (int)mChainMember.mCount;
        cf::CChainActor* actor;
        if ((int)(s8)rawIdx < count) {
            actor = mChainMember.mActors[(s8)rawIdx];
        } else {
            actor = 0;
        }
        if (actor == 0) {
            flag = 1;
        } else {
            if ((int)(s8)rawIdx < count) {
                actor = mChainMember.mActors[(s8)rawIdx];
            } else {
                actor = 0;
            }
            if (actor->getRunKey() == 0) {
                flag = 1;
            } else {
                flag = mChainMember.mFlag;
            }
        }
    }
    if (flag != 0) {
        // Chain start: reset the chain voice while the chain type is still in
        // the early range, then re-arm the member list, chain time, actor
        // reslist and the menu / err-mes / combo records before state 0x1a.
        if (mHead.field_2 < cf::CHAIN_STATE_ADVANCE_LINK &&
            mHead.field_8 != 0)
            fillChainStock();
        mChainMember.LinkList(0, -1);
        mChainTime.mTimer = 1.0f;
        mChainTime.mEnabled = 0;
        mChainTime.mPaused = 1;
        visionSharedStateFlags &= 0xFE;
        mChainMember.StepTargets(0);
        _reslist_node<cf::CChainActor*>* node =
            mChainActorList.mChainActorList.mStartNodePtr->mNext;
        while (node != mChainActorList.mChainActorList.mStartNodePtr) {
            node->mItem->setMoveLock(0);
            node = node->mNext;
        }
        mChainActorList.unk1DA8[0] = 0;
        cf::CfGameManager::processFieldEffects();
        mErrMes.resetRecord();
        if (mHead.field_8 != 0) {
            mChainChance.mGauge.drain();
        }
        mChainCombo.func1();
        mChainMenu.updateChainPlayer();
        mHead.field_2 = cf::CHAIN_STATE_END;
    }
    switch (mHead.field_2) {
    case cf::CHAIN_STATE_IDLE: {
        // Chain-link start: re-run the actor's run key across every member,
        // register the chain-voice source on the actor list, set the
        // chain-voice flag, arm the chain time and reset the chain records.
        cf::CChainActor* actor0;
        cf::CChainActor* actor;
        if ((int)mHead.field_0 <
            (int)mChainMember.mCount) {
            actor0 = mChainMember.mActors[mHead.field_0];
        } else {
            actor0 = 0;
        }
        if ((int)mHead.field_0 <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[mHead.field_0];
        } else {
            actor = 0;
        }
        int runKey = actor->getRunKey();
        cf::CfObjectActor* src = MapFx_ResolveOwner(findObjectById(runKey));
        if (src != 0) {
            mChainActorList.FindOrCreateActor(src);
        }
        if ((int)mHead.field_0 <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[mHead.field_0];
        } else {
            actor = 0;
        }
        int runKey2 = actor->getRunKey();
        for (int i = 0; i < (int)mChainMember.mCount;
             i++) {
            mChainMember.mActors[i]->setRunKey(runKey2);
        }
        visionSharedStateFlags |= 1;
        mChainMenu.requestArtsRef();
        if ((int)mHead.field_0 <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[mHead.field_0];
        } else {
            actor = 0;
        }
        actor->unk0->setAnimModeArgs(0x1b, 0, 3, 1);
        if ((int)mHead.field_0 <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[mHead.field_0];
        } else {
            actor = 0;
        }
        cf::CBattleManager::getInstance()->func_800F3970(actor->unk0, 0, 0, 0);
        mChainChance.reset();
        CChain_ResetVoiceMgr();
        actor0->reloadVoice(0, 0);
        cf::CfSoundMan::playActorSound(0, 0x69, 0, 0, 0.6f);
        mHead.field_7 = 1;
        mHead.field_5 = 0;
        mHead.field_2++;
        break;
    }
    case cf::CHAIN_STATE_LINK_SCAN: {
        // Chain-link candidate scan: the menu must be up and the actor must
        // not report an active chain; then the member / actor-list gates and
        // a voice sweep over every member move to state 3.
        cf::CChainActor* actor;
        s8 idx = mHead.field_0;
        if ((int)idx <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[idx];
        } else {
            actor = 0;
        }
        if (mChainMenu.isChainMenuBusy() == 0) break;
        if (actor->queryVoice() != 0) break;
        if (mChainMember.CheckCondition(6, 1) == 0) break;
        if (mChainMember.CheckCondition(0x1f, 0) != 0) break;
        if (mChainActorList.HasValidTarget() != 0) break;
        for (int i = 0; i < (int)mChainMember.mCount;
             i++) {
            cf::CChainActor* actor2 =
                mChainMember.mActors[i];
            if (actor2->unk0->CBattleState_isStatusActive(0x11) != 0) {
                actor2->unk0->CBattleState_clearStatusId(0x11);
            }
        }
        mHead.field_2 = cf::CHAIN_STATE_ADVANCE_LINK;
        break;
    }
    case cf::CHAIN_STATE_LINK_CHECK: {
        if (mHead.field_8 != 0) {
            mHead.field_2 = cf::CHAIN_STATE_TRY_EXTEND;
        } else {
            mHead.field_2 = cf::CHAIN_STATE_LINK_ACCEPT;
        }
        break;
    }
    case cf::CHAIN_STATE_ADVANCE_LINK:
        AdvanceChainLink();
        break;
    case cf::CHAIN_STATE_TRY_EXTEND:
        TryExtend();
        break;
    case cf::CHAIN_STATE_EXTEND: {
        // Chain-extend: clear the per-chain state bytes, re-run the actor's
        // run key, arm the chain-voice scratch records and the chain timer.
        s8 idx = mHead.field_0;
        cf::CChainActor* actor;
        if ((int)idx <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[idx];
        } else {
            actor = 0;
        }
        mHead.field_3 = 0;
        mHead.field_4 = 0;
        mHead.field_6 = 1;
        int i;
        int runKey = actor->getRunKey();
        for (i = 0; i < (int)mChainMember.mCount;
             i++) {
            mChainMember.mActors[i]->setRunKey(runKey);
        }
        cf::CAIActionSlot slot;
        // Retail loads 0xe / -1 / 0 / 6 then stores b9, unk12, unk14, flags,
        // b2 (the float is hoisted); assignment order follows that.
        slot.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_14;
        slot.unk12 = -1;
        slot.unk14 = 0.0f;
        slot.entry.flags = 0;
        slot.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
        actor->unk0->ringAppend(&slot);
        {
            u8 state = mHead.field_2;
            u8 next = (u8)(state + 1);
            mChainTime.mTimer = 1.25f;
            mChainTime.mEnabled = 0;
            mChainTime.mPaused = 1;
            mChainTimer1.unk0 = 0x3c;
            mHead.field_2 = next;
        }
        break;
    }
    case cf::CHAIN_STATE_LINK_ACCEPT: {
        // Chain-link accept/reject: the arts-select actor-id check decides
        // whether the link is accepted (err-mes register + timer re-arm) or
        // rejected (move-flag cleanup, then state 0xd once the timer runs out).
        cf::CChainActor* actor;
        s8 idx = mHead.field_0;
        if ((int)idx <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[idx];
        } else {
            actor = 0;
        }
        // Keep actor live and reload unk0 at each later use so MWCC emits
        // the three retail `lwz r4, 0(r27)` reloads (12 bytes).
        cf::CfObjectActor* battleObj = actor->unk0;
        u32 local14 = *(int*)static_cast<cf::CObjectState*>(battleObj->cf::CActorState::unk4)->getStateData();
        if (testActorStatus(battleObj, &local14, 0xa) == 0) {
            if (mHead.field_6 != 0) {
                mErrMes.regEntryS1(
                              actor->unk0);
                mHead.field_6 = 0;
            }
            if (mChainTimer1.unk0 > 0) break;
            {
                cf::CfObjectActor* cleared =
                    actor->unk0;
                cleared->ring.queue.mSize = 0;
                cleared->ring.queue.mFront = 0;
            }
            mHead.field_2 = cf::CHAIN_STATE_MEMBER_RELINK;
        } else {
            mErrMes.regEntryS3(
                          actor->unk0);
            mChainTimer1.unk0 = 5;
            mHead.field_2++;
        }
        break;
    }
    case cf::CHAIN_STATE_LINK_TIMER_A: {
        if (mChainTimer1.unk0 > 0) break;
        mChainTime.mTimer = 0.3f;
        mChainTime.mEnabled = 1;
        mChainTime.mPaused = 1;
        mChainTimer1.unk0 = 0xa;
        mHead.field_2++;
        break;
    }
    case cf::CHAIN_STATE_LINK_TIMER_B: {
        if (mChainTimer1.unk0 > 0) break;
        mChainTime.mTimer = 1.0f;
        mChainTime.mEnabled = 0;
        mChainTime.mPaused = 1;
        mHead.field_2 = cf::CHAIN_STATE_DRIVE_EXTEND;
        break;
    }
    case cf::CHAIN_STATE_SET_TIMERS: {
        mChainTimer1.unk0 = 0x1e;
        mChainTimer2.unk0 = 0x96;
        mHead.field_2++;
        break;
    }
    case cf::CHAIN_STATE_DRIVE_EXTEND:
        DriveChainExtend();
        break;
    case cf::CHAIN_STATE_WAIT_VOICE: {
        if (mChainTimer1.unk0 > 0) break;
        cf::CChainActor* actor;
        s8 idx = mHead.field_0;
        if ((int)idx <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[idx];
        } else {
            actor = 0;
        }
        if (actor->queryVoice() != 0) break;
        mHead.field_2 = cf::CHAIN_STATE_MEMBER_RELINK;
        break;
    }
    case cf::CHAIN_STATE_MEMBER_ADVANCE: {
        // Member advance: re-register the last member on the list, then move
        // the current index (direction from field_5) and gate on the new
        // actor's chainable probe / the chain-voice flags.
        if (mHead.field_1 != -1) {
            mChainMember.LinkList(0,
                          mHead.field_1);
        }
        u8 idx = (u8)mHead.field_0;
        mHead.field_1 = idx;
        if (mHead.field_7 != 0) {
            mHead.field_2 = cf::CHAIN_STATE_MEMBER_SWITCH;
            break;
        }
        if (mHead.field_5 == 0) {
            idx += 1;
            if (!((s16)mChainMember.mCount >
                  (s8)idx))
                idx = 0;
        } else {
            idx = (u8)(idx - 1);
            if ((s8)idx < 0)
                idx = (u8)((s16)mChainMember.mCount -
                           1);
        }
        cf::CChainActor* newActor;
        if ((s8)idx <
            (int)mChainMember.mCount) {
            newActor = mChainMember.mActors[(s8)idx];
        } else {
            newActor = 0;
        }
        if (newActor->checkArtsUsable(0) == 0) {
            mHead.field_2 = cf::CHAIN_STATE_CANCEL;
            break;
        }
        if (mHead.field_A == 0 &&
            mHead.field_8 != 0) {
            mHead.field_2 = cf::CHAIN_STATE_ACTION_SELECT;
            break;
        }
        mHead.field_2 = cf::CHAIN_STATE_CANCEL;
        break;
    }
    case cf::CHAIN_STATE_MEMBER_RELINK: {
        // Member advance + chain re-link: re-register the current member,
        // arm the chain time, then fan the advance out through the actor's
        // manual vtable (1/3 flag pair, second actor as the move target).
        u8 idx = (u8)mHead.field_0;
        int count =
            (int)mChainMember.mCount;
        cf::CChainActor* actor;
        if ((s8)idx < count) {
            actor = mChainMember.mActors[(s8)idx];
        } else {
            actor = 0;
        }
        if (mHead.field_5 == 0) {
            idx += 1;
            if (!((s16)mChainMember.mCount >
                  (s8)idx))
                idx = 0;
        } else {
            idx -= 1;
            if ((s8)idx < 0)
                idx = (u8)((s16)mChainMember.mCount -
                           1);
        }
        cf::CChainActor* nextActor;
        if ((s8)idx < count) {
            nextActor = mChainMember.mActors[(s8)idx];
        } else {
            nextActor = 0;
        }
        mChainTime.mTimer = 0.3f;
        mChainTime.mEnabled = 0;
        mChainTime.mPaused = 1;
        mChainMember.LinkList(1,
                      mHead.field_0);
        if (mHead.field_7 != 0) {
            actor->reloadVoice(1, nextActor);
        } else {
            actor->reloadVoice(3, 0);
        }
        mHead.field_2++;
        break;
    }
    case cf::CHAIN_STATE_MEMBER_SWITCH: {
        cf::CChainActor* actor;
        s8 idx = mHead.field_0;
        if ((int)idx <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[idx];
        } else {
            actor = 0;
        }
        if (actor->queryVoice() != 0) break;
        s8 newIdx;
        if (mHead.field_5 == 0) {
            newIdx = (s8)(idx + 1);
            if (!((s16)mChainMember.mCount >
                  (int)newIdx))
                newIdx = 0;
        } else {
            newIdx = (s8)(idx - 1);
            if ((int)newIdx < 0)
                newIdx = (s8)((s16)mChainMember.mCount -
                              1);
        }
        mHead.field_0 = newIdx;
        if (mHead.field_0 >=
            (int)mChainMember.mCount - 1) {
            mHead.field_7 = 0;
        }
        mHead.field_2 = cf::CHAIN_STATE_ADVANCE_LINK;
        break;
    }
    case cf::CHAIN_STATE_CHANCE_ROLL: {
        // Chain-message gate: the chance check (current + next battle object)
        // decides whether the link continues or drops to state 0x16.
        s8 idx = mHead.field_0;
        s8 newIdx;
        if (mHead.field_5 == 0) {
            newIdx = (s8)(idx + 1);
            if (!((s16)mChainMember.mCount >
                  (int)newIdx))
                newIdx = 0;
        } else {
            newIdx = (s8)(idx - 1);
            if ((int)newIdx < 0)
                newIdx = (s8)((s16)mChainMember.mCount -
                              1);
        }
        cf::CChainActor* actor;
        cf::CChainActor* nextActor;
        int count =
            (int)mChainMember.mCount;
        if ((int)idx < count) {
            actor = mChainMember.mActors[idx];
        } else {
            actor = 0;
        }
        s8 lookIdx = newIdx;
        if ((int)lookIdx < count) {
            nextActor = mChainMember.mActors[lookIdx];
        } else {
            nextActor = 0;
        }
        if (mChainChance.rollActivation(actor->unk0,
                          nextActor->unk0) != 0) {
            u8 newState = (u8)(mHead.field_2 + 1);
            mChainTime.mTimer = 0.3f;
            mChainTime.mEnabled = 0;
            mChainTime.mPaused = 1;
            mHead.field_2 = newState;
        } else {
            mHead.field_2 = cf::CHAIN_STATE_CANCEL;
        }
        break;
    }
    case cf::CHAIN_STATE_ACTION_SELECT: {
        // Chain action select: the pad-action helper writes the chosen action;
        // 0xe when a real action came back, 0x16 otherwise.
        u8 actionOut;
        if (mChainChance.readPadAction(&actionOut) != 0) {
            if (actionOut != 0) {
                mHead.field_2 = cf::CHAIN_STATE_MEMBER_SWITCH;
            } else {
                mHead.field_2 = cf::CHAIN_STATE_CANCEL;
            }
        }
        break;
    }
    case cf::CHAIN_STATE_TIMER_11: {
        mChainTimer1.unk0 = 0x1e;
        mHead.field_10 = 1;
        mHead.field_2++;
        break;
    }
    case cf::CHAIN_STATE_TARGET_STATUS: {
        if (mChainTimer1.unk0 > 0) break;
        cf::CChainActor* actor;
        s8 idx = mHead.field_0;
        if ((int)idx <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[idx];
        } else {
            actor = 0;
        }
        cf::CfObjectActor* battleObj = actor->unk0;
        u32 local10 = *(int*)static_cast<cf::CObjectState*>(battleObj->cf::CActorState::unk4)->getStateData();
        if (testActorStatus(battleObj, &local10, 6) != 0) {
            mHead.field_2 = cf::CHAIN_STATE_EXTEND;
        }
        break;
    }
    case cf::CHAIN_STATE_ACTION_CHECK: {
        mChainTimer1.unk0 = 0x1e;
        cf::CChainActor* actor;
        s8 idx = mHead.field_0;
        if ((int)idx <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[idx];
        } else {
            actor = 0;
        }
        cf::CfObjectActor* battleObj = (actor != 0 ? actor->unk0 : NULL);
        mHead.field_C =
            battleObj->CObjectParam_getSelfObjectId();
        mHead.field_2++;
        break;
    }
    case cf::CHAIN_STATE_ARTS_CHECK: {
        // Arts-index check: when the embedded sub-object's arts index still
        // matches the stored one, wait for the timer then re-check the actor
        // id; otherwise refresh the voice-act marker. Both paths drop to
        // state 0xd (shared store in the retail).
        cf::CChainActor* actor;
        if ((int)mHead.field_0 <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[mHead.field_0];
        } else {
            actor = 0;
        }
        cf::CfObjectActor* battleObj =
            (actor != 0) ? actor->unk0 : NULL;
        if (mHead.field_C ==
            battleObj->CObjectParam_getSelfObjectId()) {
            if (mChainTimer1.unk0 > 0) break;
            if ((int)mHead.field_0 <
                (int)mChainMember.mCount) {
                actor = mChainMember.mActors[mHead.field_0];
            } else {
                actor = 0;
            }
            cf::CfObjectActor* b214 = actor->unk0;
            u32 localC = *(int*)static_cast<cf::CObjectState*>(b214->cf::CActorState::unk4)->getStateData();
            if (testActorStatus(b214, &localC, 6) == 0) break;
        } else {
            if ((int)mHead.field_0 <
                (int)mChainMember.mCount) {
                actor = mChainMember.mActors[mHead.field_0];
            } else {
                actor = 0;
            }
            cf::CfObjectActor* b2 =
                (actor != 0) ? actor->unk0 : NULL;
            b2->rebootAction();
        }
        mHead.field_2 = cf::CHAIN_STATE_MEMBER_RELINK;
        break;
    }
    case cf::CHAIN_STATE_COUNTER_DRAIN: {
        if (mHead.field_8 != 0) {
            mChainChance.mGauge.drain();
        }
        u8 newState = (u8)(mHead.field_2 + 1);
        mChainTime.mTimer = 1.0f;
        mChainTime.mEnabled = 0;
        mChainTime.mPaused = 1;
        mHead.field_2 = newState;
        break;
    }
    case cf::CHAIN_STATE_CANCEL: {
        // Chain-cancel sweep: when the chain-voice flag is set, roll the next
        // move direction and re-link (randomized); otherwise reset the whole
        // chain state (member list, time, actor reslist, records) and drop to
        // state 0x1a.
        if (mChainMember.CheckCondition(6, 1) == 0) break;
        if (mHead.field_8 != 0) {
            s8 j;
            for (j = 0; j < (s16)mChainMember.mCount;
                 j++) {
                cf::CChainActor* actor;
                if ((int)j <
                    (int)mChainMember.mCount) {
                    actor = mChainMember.mActors[j];
                } else {
                    actor = 0;
                }
                cf::CfObjectActor* battleObj = (actor != 0) ? actor->unk0 : 0;
                battleObj->setAnimModeArgs(0x1b, 0, 5, 1);
            }
            mHead.field_5 =
                (u8)(ml::math::mtRand(2) != 0);
            cf::CChainActor* actor;
            if ((int)mHead.field_0 <
                (int)mChainMember.mCount) {
                actor = mChainMember.mActors[mHead.field_0];
            } else {
                actor = 0;
            }
            actor->reloadVoice(4, 0);
            s8 idx2 = mHead.field_0;
            s8 newIdx;
            if (mHead.field_5 == 0) {
                newIdx = (s8)(idx2 + 1);
                if (!((s16)mChainMember.mCount > (int)newIdx))
                    newIdx = 0;
            } else {
                newIdx = (s8)(idx2 - 1);
                if ((int)newIdx < 0)
                    newIdx = (s8)((s16)mChainMember.mCount -
                                  1);
            }
            mHead.field_0 = newIdx;
            mHead.field_2++;
        } else {
            mChainMember.LinkList(0, -1);
            mChainTime.mTimer = 1.0f;
            mChainTime.mEnabled = 0;
            mChainTime.mPaused = 1;
            visionSharedStateFlags &= 0xFE;
            mChainMember.StepTargets(0);
            _reslist_node<cf::CChainActor*>* node =
                mChainActorList.mChainActorList.mStartNodePtr->mNext;
            while (node != mChainActorList.mChainActorList.mStartNodePtr) {
                node->mItem->setMoveLock(0);
                node = node->mNext;
            }
            mChainActorList.unk1DA8[0] = 0;
            cf::CfGameManager::processFieldEffects();
            mErrMes.resetRecord();
            if (mHead.field_8 != 0) {
                mChainChance.mGauge.drain();
            }
            mChainCombo.func1();
            mChainMenu.updateChainPlayer();
            mHead.field_2 = cf::CHAIN_STATE_END;
        }
        break;
    }
    case cf::CHAIN_STATE_RELINK_17: {
        // Chain re-link while the member changed: re-register the old member,
        // then run the shared chain-reset block and bump the state.
        if (mHead.field_0 !=
            mHead.field_1) {
            cf::CChainActor* actor;
            if ((int)mHead.field_0 <
                (int)mChainMember.mCount) {
                actor = mChainMember.mActors[mHead.field_0];
            } else {
                actor = 0;
            }
            if (actor->queryVoice() == 0) {
                if ((int)mHead.field_0 <
                    (int)mChainMember.mCount) {
                    actor = mChainMember.mActors[mHead.field_0];
                } else {
                    actor = 0;
                }
                actor->reloadVoice(5, 0);
                s8 idx = mHead.field_0;
                s8 newIdx;
                if (mHead.field_5 == 0) {
                    newIdx = (s8)(idx + 1);
                    if (!((s16)mChainMember.mCount > (int)newIdx))
                        newIdx = 0;
                } else {
                    newIdx = (s8)(idx - 1);
                    if ((int)newIdx < 0)
                        newIdx = (s8)((s16)mChainMember.mCount -
                                      1);
                }
                mHead.field_0 = newIdx;
            }
        }
        if (mChainMember.CheckCondition(6, 1) == 0) break;
        mChainMember.LinkList(0, -1);
        mChainTime.mTimer = 1.0f;
        mChainTime.mEnabled = 0;
        mChainTime.mPaused = 1;
        visionSharedStateFlags &= 0xFE;
        mChainMember.StepTargets(0);
        _reslist_node<cf::CChainActor*>* node =
            mChainActorList.mChainActorList.mStartNodePtr->mNext;
        while (node != mChainActorList.mChainActorList.mStartNodePtr) {
            node->mItem->setMoveLock(0);
            node = node->mNext;
        }
        mChainActorList.unk1DA8[0] = 0;
        cf::CfGameManager::processFieldEffects();
        mErrMes.resetRecord();
        if (mHead.field_8 != 0) {
            mChainChance.mGauge.drain();
        }
        mChainCombo.func1();
        mChainMenu.updateChainPlayer();
        mHead.field_2++;
        break;
    }
    case cf::CHAIN_STATE_RELINK_18: {
        // Chain re-link (member changed): same advance as 0x17, then re-check
        // the actor's chain-state query before ending the chain (0x1a).
        if (mHead.field_0 !=
            mHead.field_1) {
            cf::CChainActor* actor;
            if ((int)mHead.field_0 <
                (int)mChainMember.mCount) {
                actor = mChainMember.mActors[mHead.field_0];
            } else {
                actor = 0;
            }
            if (actor->queryVoice() == 0) {
                if ((int)mHead.field_0 <
                    (int)mChainMember.mCount) {
                    actor = mChainMember.mActors[mHead.field_0];
                } else {
                    actor = 0;
                }
                actor->reloadVoice(5, 0);
                s8 idx = mHead.field_0;
                s8 newIdx;
                if (mHead.field_5 == 0) {
                    newIdx = (s8)(idx + 1);
                    if (!((s16)mChainMember.mCount > (int)newIdx))
                        newIdx = 0;
                } else {
                    newIdx = (s8)(idx - 1);
                    if ((int)newIdx < 0)
                        newIdx = (s8)((s16)mChainMember.mCount -
                                      1);
                }
                mHead.field_0 = newIdx;
            }
        }
        cf::CChainActor* actor;
        if ((int)mHead.field_0 <
            (int)mChainMember.mCount) {
            actor = mChainMember.mActors[mHead.field_0];
        } else {
            actor = 0;
        }
        if (actor->queryVoice() != 0) break;
        mHead.field_2 = cf::CHAIN_STATE_END;
        return;
    }
    case cf::CHAIN_STATE_TEARDOWN: {
        // Chain teardown: clear the member indices, rebuild the actor list
        // from the member list, reset the chain voice and the state byte.
        mHead.field_0 = 0;
        mHead.field_1 = -1;
        mChainActorList.MergeList(&mChainMember);
        CChain_DiscardVoiceId();
        mHead.field_2 = cf::CHAIN_STATE_IDLE;
        break;
    }
    case cf::CHAIN_STATE_END:
        return;
    }
}
// Chain-start driver: resolve the current member actor, clear the per-chain
// state bytes, seed the chain timer (0x96) and the chain gauge from the
// battle-object slot 0x5b4 query, then fan the run key out to every member
// (slot 0x6c), arm the arts-select voice (sub8 slot 0x20), refresh the
// tracked player, and only when a voice is loaded re-arm the chain menu.
// Chain-start driver: resolve the current member actor, clear the per-chain
// state bytes, seed the chain timer (0x96) and the chain gauge from the
// battle-object slot 0x5b4 query, then fan the run key out to every member
// (slot 0x6c), arm the arts-select voice (sub8 slot 0x20), refresh the
// tracked player, and only when a voice is loaded re-arm the chain menu.
void cf::CChain::AdvanceChainLink() {
    s8 idx = mHead.field_0;
    int runKey;
    int i;
    cf::CChainActor* actor;
    cf::CChainActor** p;
    if ((int)idx < (int)mChainMember.mCount) {
        actor = mChainMember.mActors[idx];
    } else {
        actor = 0;
    }
    mHead.field_3 = 0;
    mHead.field_4 = 0;
    mHead.field_6 = 1;
    mHead.field_A = 0;
    mHead.field_10 = 0;
    mHead.field_14 = actor->unk0->CfObject_getMoveHeadAngle();
    mChainTimer1.unk0 = 0x96;
    runKey = actor->getRunKey();
    for (i = 0, p = (cf::CChainActor**)this; i < (int)mChainMember.mCount;
         p++, i++) {
        // mActors sits at CChain+0x1DC8 (0x772 pointer slots from this).
        p[0x772]->setRunKey(runKey);
    }
    actor->unk0->CBattleState_clearStatusId(0xeb);
    cf::CfGameManager::syncBattleState(static_cast<cf::CfObjectMove*>(actor->unk0));
    if (mHead.field_1 != -1) {
        mChainMenu.reinitChainPlayer();
        actor->reloadVoice(2, 0);
        Chain_EmitCountEvents(actor->unk0);
    }
    mHead.field_2++;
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
        mHead.field_2 = cf::CHAIN_STATE_MEMBER_RELINK;
        mHead.field_A = 1;
        return;
    }

    if (actor->checkVoice() != 0 || mChainTimer1.unk0 <= 0) {
        mChainTime.mTimer = 0.0f;
        mChainTime.mEnabled = 1;
        mChainTime.mPaused = 1;
    } else {
        mChainTime.mTimer = 1.0f;
        mChainTime.mEnabled = 0;
        mChainTime.mPaused = 1;
    }

    u8 useTalent;
    if (mChainMenu.isChainReady(&useTalent) == 0) return;
    mChainTime.mTimer = 1.0f;
    mChainTime.mEnabled = 0;
    mChainTime.mPaused = 1;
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
            mHead.field_2 = cf::CHAIN_STATE_TARGET_STATUS;
            return;
        }
    }
    if (useTalent != 0) {
        bool charaFour = actor->getCharaId() == 4;
        if (charaFour) {
            mErrMes.regEntryS3(actor->unk0);
            mHead.field_2 = cf::CHAIN_STATE_ARTS_CHECK;
            return;
        }
    }
    mErrMes.regEntryS3(actor->unk0);
    mHead.field_2 = cf::CHAIN_STATE_DRIVE_EXTEND;
}
// Chain-extension driver: resolve the member actor and its battle object,
// then gate on the arts-table entry (indexed by field_3590 % field_3598):
// when the entry is the special id-1 record (or the +0x3594 gate is clear)
// the actor-id checks (testActorStatus with 0xA/0xB masks) decide whether to
// re-arm the chain timer; otherwise the chain just continues while the
// second timer is still running.
void cf::CChain::DriveChainExtend() {
    s8 idx = mHead.field_0;
    cf::CChainActor* actor;
    if ((int)idx < (int)mChainMember.mCount) {
        actor = mChainMember.mActors[idx];
    } else {
        actor = 0;
    }
    cf::CfObjectActor* battleObj =
        (actor != 0 ? actor->unk0 : NULL);
    if (battleObj->ring.queue.mSize != 0) {
        u32 rem = battleObj->ring.queue.mFront % battleObj->ring.queue.mCapacity;
        cf::CChainArt214Entry* entry =
            (cf::CChainArt214Entry*)(((u8*)battleObj->ring.queue.mArrayPtr) + rem * 32);
        if (entry->field_0xD != 1) {
            if (mChainTimer2.unk0 <= 0) goto setTimer;
            return;
        }
    }
    // Special entry / cleared gate: the arts-select actor-id checks gate the
    // timer re-arm (both masks must match for the plain re-arm path).
    {
        // Hoisted decls: MWCC rejects a jump past a declaration/initializer.
        u32 local1;
        u32 local2;
        int res1;
        int res2;
        local1 = *(int*)static_cast<cf::CObjectState*>(battleObj->cf::CActorState::unk4)->getStateData();
        res1 = testActorStatus(battleObj, &local1, 0xA);
        if (res1 != 0) goto merge;
        local2 = *battleObj->cf::CActorState::unk4->getStateData();
        res2 = testActorStatus(battleObj, &local2, 0xB);
        if (res2 != 0) {
        merge:
            if (mChainTimer1.unk0 > 0) return;
            if (mHead.field_4 != 0) goto setTimer;
            return;
        }
        // Both actor-id checks passed: plain re-arm when the timer expired.
        if (mChainTimer1.unk0 > 0) return;
        goto setTimer;
    }
setTimer:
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
    cf::CfObjectActor* target = param;
    if (param == 0) {
        target = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    }
    int result;
    if (target == 0) {
        result = 0;
    } else {
        if (cf::CBattleManager::getInstance()->unk20C8.field_0 != 0) {
            result = 0;
        } else {
            if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive() != 0) {
                result = 0;
            } else if (mHead.field_2 != cf::CHAIN_STATE_IDLE) {
                result = 0;
            } else {
                result = mChainActorList.CheckActivatable(target);
            }
        }
    }
    if (result == 0) return 0;
    mChainActorList.CollectChainable(&mChainMember, param);
    int moveSub;
    int i;
    cf::CChainActor** p;
    moveSub = param->CObjectParam_getSelfObjectId();
    for (i = 0, p = (cf::CChainActor**)this; i < (int)mChainMember.mCount;
         p++, i++) {
        // mActors sits at CChain+0x1DC8 (0x772 pointer slots from this).
        p[0x772]->setRunKey(moveSub);
    }
    mChainMember.StepTargets(1);
    _reslist_node<cf::CChainActor*>* node =
        mChainActorList.mChainActorList.mStartNodePtr->mNext;
    while (node != mChainActorList.mChainActorList.mStartNodePtr) {
        node->mItem->setMoveLock(1);
        node = node->mNext;
    }
    mChainActorList.unk1DA8[0] = 1;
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
    mHead.field_2 = cf::CHAIN_STATE_LINK_SCAN;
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
    int ret = mHead.field_2 >= (u32)cf::CHAIN_STATE_DRIVE_EXTEND;
    if (ret != 0) {
        ret = mHead.field_2 <= (u32)cf::CHAIN_STATE_MEMBER_ADVANCE;
    }
    if (ret == 0) {
        ret = queryLeaderFlag(target);
    }
    if (ret == 0) {
        ret = actor->checkFacing();
    }
    return ret;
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
