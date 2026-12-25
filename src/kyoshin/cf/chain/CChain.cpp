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
// startAct is also declared locally (with different arg spellings) by
// CBattleManager.cpp / CVision.cpp, which include CChain.hpp via
// CBattleManager.hpp - keep it out of the header like the trio above.
// (func_800F3970: single shared decl on kyoshin/cf/CBattleManager.hpp.)
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/ObjListAccess.hpp"
namespace cf {
    CChain::CChain(){
        mChainMenu.trackChainPlayer();
        mErrMes.sub.isActive = 0;
        mHead.mState = cf::CHAIN_STATE_IDLE;
        // Retail keeps this branch: the condition is forwarded to the constant
        // 0 just stored, but MWCC does not fold the branch itself.
        if (mHead.mState != cf::CHAIN_STATE_IDLE) {
            mChainTime.setTime(1.0f, 0);
            visionSharedStateFlags &= 0xFE;
        }
        mHead.mState = cf::CHAIN_STATE_IDLE;
        mHead.mMemberIndex = 0;
        mHead.mLastMemberIndex = -1;
        mChainTime.resetChainTime();
        mChainActorList.ClearAll();
        mChainMember.Clear();
        mChainCombo.reset();
        mChainMenu.trackChainPlayer();
        mErrMes.clear();
        CChain_DiscardVoiceId();
    }


}

// Whether a chain is running and its members are not leaving yet. The constant-first `1 <= type` keeps
// retail's two standalone cmplwi compares (`type >= 1` folds to (u8)(type-1)<=23).
static inline int chainIsBattleType(const cf::CChain* chain) {
    int ok = 0;
    if (cf::CHAIN_STATE_START <= chain->mHead.mState &&
        chain->mHead.mState <= cf::CHAIN_STATE_END_VOICES) {
        ok = 1;
    }
    return ok;
}
// Whether a member is carrying out its art (states 0xA..0xC, 0x14, 0x15).
static inline int chainIsComboType(cf::CChain* chain) {
    int flag = 1;
    int ok = 0;
    if (cf::CHAIN_STATE_SET_TIMERS <= chain->mHead.mState &&
        chain->mHead.mState <= cf::CHAIN_STATE_WAIT_VOICE) {
        ok = 1;
    }
    if (ok == 0) {
        ok = 0;
        if (cf::CHAIN_STATE_ACTION_CHECK <= chain->mHead.mState &&
            chain->mHead.mState <= cf::CHAIN_STATE_ARTS_CHECK) {
            ok = 1;
        }
        if (ok == 0) {
            flag = 0;
        }
    }
    return flag;
}
// Ends any chain at once: normal time, no members, no menu, no messages, no voice.
void cf::CChain::CChain_ResetChainState() {
    if (mHead.mState != cf::CHAIN_STATE_IDLE) {
        mChainTime.setTime(1.0f, 0);
        visionSharedStateFlags &= 0xFE;
    }
    mHead.mState = cf::CHAIN_STATE_IDLE;
    mHead.mMemberIndex = 0;
    mHead.mLastMemberIndex = -1;
    mChainTime.resetChainTime();
    mChainActorList.ClearAll();
    mChainMember.Clear();
    mChainCombo.reset();
    mChainMenu.trackChainPlayer();
    mErrMes.clear();
    CChain_DiscardVoiceId();
}
// Per-frame update: drops dead actors, links the rest again and advances a running chain.
void cf::CChain::UpdatePerFrame() {
    if (cf::CfGameManager::isSceneLoading() != 0) return;
    if ((gmPauseFlags & 0x80000) != 0) return;
    this->mChainActorList.SweepDeadActors();
    mChainMember.SweepDead();
    this->mChainActorList.RebuildLinks();
    if (mHead.mState != cf::CHAIN_STATE_IDLE) {
        mChainMember.UpdateAll();
        if (this->mChainTimer1.mFrames > 0) this->mChainTimer1.mFrames--;
        if (this->mChainTimer2.mFrames > 0) this->mChainTimer2.mFrames--;
        this->mChainChance.tickCount();
        this->TickChain();
        tickChainTimer(&this->mChainTime);
        mChainMenu.consumeChainToggles();
        CChain_RetireVoiceId();
    }
    mErrMes.refreshSub();
}
// The current member starts its art: counts it for the combo.
void cf::CChain::StartArtsCombo(cf::CfObjectActor* target) {
    if (!chainIsComboType(this)) return;

    s8 idx = mHead.mMemberIndex;
    cf::CChainActor* actor;
    if ((int)idx < (int)mChainMember.mCount) {
        actor = mChainMember.mActors[idx];
    } else {
        actor = 0;
    }
    u32 actorKey;
    if (actor != 0) {
        actorKey = (u32)actor->mObj;
    } else {
        actorKey = 0;
    }
    if ((u32)target != actorKey) return;
    if (mHead.mHasHit != 0) return;
    mChainCombo.update(target);
    if (mHead.mIsPcChain == 0) return;
    cf::CActorMove* holder = target->getSelectedMove();
    cf::CAttackParam* arts = holder->mArts;
    mHead.field_9 = isArtsUsable(arts->mStType, 1) ? 0 : 1;
}

// Raises the damage by the rate of one actor status. name-guess
static inline void addDamageRate(cf::CActorMove* damage, cf::CfObjectActor* obj, int id) {
    f32 bonus = (f32)damage->getRoundedDamage() * cf::getActorStatusRate(obj, id);
    damage->mDamage += bonus;
    damage->mDamageRate += cf::getActorStatusRate(obj, id);
}

// Whether the current art has no hit left. name-guess
static inline int isLastHit(cf::CfObjectActor* obj) {
    if (obj->getSelectedMove()->mArts != 0) {
        int hitCount = obj->getSelectedMove()->mArts->mDmgTime;
        if (obj->getMoveIndex() < hitCount - 1) return 0;
    }
    return 1;
}

// Applies a chain hit of the current member: damage bonus, combo payout, last-hit flag.
void cf::CChain::RegisterCombo(cf::CfObjectActor* target) {
    if (!chainIsComboType(this)) return;
    cf::CChainActor* actor = mChainMember.getActor(mHead.mMemberIndex);
    if (target != (actor != 0 ? actor->mObj : 0)) return;

    if (mHead.mIsPcChain != 0) {
        cf::CActorMove* damage = target->getMove();
        if (mHead.field_9 != 0) {
            addDamageRate(damage, target, 0x4A);
            if (mChainMember.hasChara(1) != 0) {
                addDamageRate(damage, target, 0x4B);
            }
        } else {
            addDamageRate(damage, target, 0x40);
        }
    }

    // Register the combo once, then flag the last hit of the current art.
    if (mHead.mHasHit == 0) {
        mChainCombo.payout(target);
    }
    mHead.mHasHit = 1;
    mHead.mIsLastHit = isLastHit(target);
}
// Adds damage done to an enemy to the total of the party's chain, up to 9999999.
void cf::CChain::addDamage(cf::CfObjectActor* target, float damage) {
    if (mHead.mIsPcChain != 0 && (target->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
        if ((int)damage > 0) {
            if (!chainIsComboType(this)) return;
            cf::CChainChance* tail =
                &mChainChance;
            int sum = tail->mTotalDamage.mValue + (int)damage;
            tail->mTotalDamage.mValue = sum;
            if (sum > 0x98967F) tail->mTotalDamage.mValue = 0x98967F;
        }
    }
}
// name-guess
void cf::CChain::discardVoice() { CChain_DiscardVoiceId(); }


// No battle, no member, no target, or the member list is flagged. name-guess
inline int cf::CChain::isChainBroken() {
    if ((gmGameFlags & 0x400000) != 0) return 1;
    if (getCurrentActor() == 0) return 1;
    if (getCurrentActor()->getTargetId() == 0) return 1;
    return mChainMember.mIsMemberRemoved;
}

// Unlinks the members and puts time, move locks, menu and messages back. name-guess
inline void cf::CChain::endChain() {
    mChainMember.bindEffects(0, -1);
    mChainTime.setTime(1.0f, 0);
    visionSharedStateFlags &= 0xFE;
    mChainMember.setChainModes(0);
    mChainActorList.setMoveLocks(0);
    cf::CfGameManager::reorderPlayers();
    mErrMes.resetRecord();
    if (mHead.mIsPcChain != 0) {
        mChainChance.mTotalDamage.showTotal();
    }
    mChainCombo.reset();
    mChainMenu.updateChainPlayer();
}

void cf::CChain::TickChain() {
    if (isChainBroken() != 0) {
        if (mHead.mState < cf::CHAIN_STATE_LINK_CHECK && mHead.mIsPcChain != 0) fillChainStock();
        endChain();
        mHead.mState = cf::CHAIN_STATE_TEARDOWN;
    }
    switch (mHead.mState) {
    case cf::CHAIN_STATE_IDLE:
        break;
    case cf::CHAIN_STATE_START: {
        // Every member follows the first actor's target.
        cf::CChainActor* actor = getCurrentActor();
        cf::CfObjectActor* target = MapFx_ResolveOwner(findObjectById(getCurrentActor()->getTargetId()));
        if (target != 0) {
            mChainActorList.FindOrCreateActor(target);
        }
        mChainMember.setTargetIds(getCurrentActor()->getTargetId());
        visionSharedStateFlags |= 1;
        mChainMenu.requestArtsRef();
        getCurrentActor()->mObj->startAct(0x1b, 0, 3, 1);
        cf::CBattleManager::getInstance()->func_800F3970(getCurrentActor()->mObj, 0, 0, 0);
        mChainChance.reset();
        CChain_ResetVoiceMgr();
        actor->reloadVoice(0, 0);
        cf::CfSoundMan::playActorSound(0, 0x69, 0, 0, 0.6f);
        mHead.mIsFirstRound = 1;
        mHead.mIsBackward = 0;
        mHead.mState++;
        break;
    }
    case cf::CHAIN_STATE_LINK_SCAN: {
        // Wait for the menu, the voice and every member before the first link.
        cf::CChainActor* actor = getCurrentActor();
        if (mChainMenu.isChainMenuBusy() == 0) break;
        if (actor->queryVoice() != 0) break;
        if (mChainMember.checkStatus(6, 1) == 0) break;
        if (mChainMember.checkStatus(0x1f, 0) != 0) break;
        if (mChainActorList.HasValidTarget() != 0) break;
        mChainMember.clearStatus(0x11);
        mHead.mState = cf::CHAIN_STATE_LINK_CHECK;
        break;
    }
    case cf::CHAIN_STATE_LINK_CHECK:
        if (mHead.mIsPcChain != 0) {
            mHead.mState = cf::CHAIN_STATE_ADVANCE_LINK;
        } else {
            mHead.mState = cf::CHAIN_STATE_EXTEND;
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
        mHead.mHasHit = 0;
        mHead.mIsLastHit = 0;
        mHead.mIsWaiting = 1;
        setTargetIds(actor);
        cf::CAIActionSlot slot;
        slot.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_14;
        slot.mArtsSlot = -1;
        slot.mDelay = 0.0f;
        slot.entry.flags = 0;
        slot.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
        actor->mObj->ringAppend(&slot);
        mChainTime.setTime(1.25f, 0);
        mChainTimer1.mFrames = 0x3c;
        mHead.mState++;
        break;
    }
    case cf::CHAIN_STATE_LINK_ACCEPT: {
        cf::CChainActor* actor = getCurrentActor();
        if (!actor->mObj->hasActorStatus(0xa)) {
            if (mHead.mIsWaiting != 0) {
                mErrMes.regEntryS1(actor->mObj);
                mHead.mIsWaiting = 0;
            }
            if (mChainTimer1.mFrames > 0) break;
            actor->mObj->ring.queue.clear();
            mHead.mState = cf::CHAIN_STATE_MEMBER_ADVANCE;
        } else {
            mErrMes.regEntryS3(actor->mObj);
            mChainTimer1.mFrames = 5;
            mHead.mState++;
        }
        break;
    }
    case cf::CHAIN_STATE_LINK_TIMER_A:
        if (mChainTimer1.mFrames > 0) break;
        mChainTime.setTime(0.3f, 1);
        mChainTimer1.mFrames = 0xa;
        mHead.mState++;
        break;
    case cf::CHAIN_STATE_LINK_TIMER_B:
        if (mChainTimer1.mFrames > 0) break;
        mChainTime.setTime(1.0f, 0);
        mHead.mState = cf::CHAIN_STATE_SET_TIMERS;
        break;
    case cf::CHAIN_STATE_SET_TIMERS:
        mChainTimer1.mFrames = 0x1e;
        mChainTimer2.mFrames = 0x96;
        mHead.mState++;
        break;
    case cf::CHAIN_STATE_DRIVE_EXTEND:
        DriveChainExtend();
        break;
    case cf::CHAIN_STATE_WAIT_VOICE:
        if (mChainTimer1.mFrames > 0) break;
        if (getCurrentActor()->queryVoice() != 0) break;
        mHead.mState = cf::CHAIN_STATE_MEMBER_ADVANCE;
        break;
    case cf::CHAIN_STATE_MEMBER_ADVANCE:
        // Decide whether the chain goes on after the current member.
        if (mHead.mLastMemberIndex != -1) {
            mChainMember.bindEffects(0, mHead.mLastMemberIndex);
        }
        mHead.mLastMemberIndex = mHead.mMemberIndex;
        if (mHead.mIsFirstRound != 0) {
            mHead.mState = cf::CHAIN_STATE_MEMBER_RELINK;
            break;
        }
        if (mChainMember.getActor(getNextIndex())->checkArtsUsable(0) == 0) {
            mHead.mState = cf::CHAIN_STATE_COUNTER_DRAIN;
            break;
        }
        if (mHead.mIsTimedOut == 0 && mHead.mIsPcChain != 0) {
            mHead.mState = cf::CHAIN_STATE_CHANCE_ROLL;
            break;
        }
        mHead.mState = cf::CHAIN_STATE_COUNTER_DRAIN;
        break;
    case cf::CHAIN_STATE_MEMBER_RELINK: {
        cf::CChainActor* actor = getCurrentActor();
        cf::CChainActor* next = mChainMember.getActor(getNextIndex());
        mChainTime.setTime(0.3f, 0);
        mChainMember.bindEffects(1, mHead.mMemberIndex);
        if (mHead.mIsFirstRound != 0) {
            actor->reloadVoice(1, next);
        } else {
            actor->reloadVoice(3, 0);
        }
        mHead.mState++;
        break;
    }
    case cf::CHAIN_STATE_MEMBER_SWITCH:
        if (getCurrentActor()->queryVoice() != 0) break;
        mHead.mMemberIndex = getNextIndex();
        if ((int)mChainMember.mCount - 1 <= mHead.mMemberIndex) {
            mHead.mIsFirstRound = 0;
        }
        mHead.mState = cf::CHAIN_STATE_LINK_CHECK;
        break;
    case cf::CHAIN_STATE_CHANCE_ROLL: {
        s8 next = getNextIndex();
        cf::CfObjectActor* obj = getCurrentActor()->mObj;
        if (mChainChance.rollActivation(obj, mChainMember.getActor(next)->mObj) != 0) {
            mChainTime.setTime(0.3f, 0);
            mHead.mState++;
        } else {
            mHead.mState = cf::CHAIN_STATE_COUNTER_DRAIN;
        }
        break;
    }
    case cf::CHAIN_STATE_ACTION_SELECT: {
        u8 success;
        if (mChainChance.readButton(&success) != 0) {
            if (success != 0) {
                mHead.mState = cf::CHAIN_STATE_MEMBER_RELINK;
            } else {
                mHead.mState = cf::CHAIN_STATE_COUNTER_DRAIN;
            }
        }
        break;
    }
    case cf::CHAIN_STATE_TALENT_TIMER:
        mChainTimer1.mFrames = 0x1e;
        mHead.mIsTalentTurn = 1;
        mHead.mState++;
        break;
    case cf::CHAIN_STATE_TARGET_STATUS:
        if (mChainTimer1.mFrames > 0) break;
        if (getCurrentActor()->mObj->hasActorStatus(6)) {
            mHead.mState = cf::CHAIN_STATE_TRY_EXTEND;
        }
        break;
    case cf::CHAIN_STATE_ACTION_CHECK: {
        s8 index = mHead.mMemberIndex;
        mChainTimer1.mFrames = 0x1e;
        mHead.mTargetId = getMemberObject(index)->CObjectParam_getTargetId();
        mHead.mState++;
        break;
    }
    case cf::CHAIN_STATE_ARTS_CHECK:
        if (mHead.mTargetId == getCurrentObject()->CObjectParam_getTargetId()) {
            if (mChainTimer1.mFrames > 0 || !getCurrentActor()->mObj->hasActorStatus(6)) break;
        } else {
            getCurrentObject()->rebootAction();
        }
        mHead.mState = cf::CHAIN_STATE_MEMBER_ADVANCE;
        break;
    case cf::CHAIN_STATE_COUNTER_DRAIN:
        if (mHead.mIsPcChain != 0) {
            mChainChance.mTotalDamage.showTotal();
        }
        mChainTime.setTime(1.0f, 0);
        mHead.mState++;
        break;
    case cf::CHAIN_STATE_CANCEL:
        if (mChainMember.checkStatus(6, 1) == 0) break;
        if (mHead.mIsPcChain != 0) {
            for (s8 i = 0; i < mChainMember.getCount(); i++) {
                getMemberObject(i)->startAct(0x1b, 0, 5, 1);
            }
            bool backward = ml::math::mtRand(2) != 0;
            s8 index = mHead.mMemberIndex;
            mHead.mIsBackward = backward;
            mChainMember.getActor(index)->reloadVoice(4, 0);
            mHead.mMemberIndex = getNextIndex();
            mHead.mState++;
        } else {
            endChain();
            mHead.mState = cf::CHAIN_STATE_TEARDOWN;
        }
        break;
    case cf::CHAIN_STATE_END_VOICES:
        if (mHead.mMemberIndex != mHead.mLastMemberIndex) {
            if (getCurrentActor()->queryVoice() == 0) {
                getCurrentActor()->reloadVoice(5, 0);
                mHead.mMemberIndex = getNextIndex();
            }
        }
        if (mChainMember.checkStatus(6, 1) == 0) break;
        endChain();
        mHead.mState++;
        break;
    case cf::CHAIN_STATE_END_VOICES_LAST:
        if (mHead.mMemberIndex != mHead.mLastMemberIndex) {
            if (getCurrentActor()->queryVoice() == 0) {
                getCurrentActor()->reloadVoice(5, 0);
                mHead.mMemberIndex = getNextIndex();
            }
        }
        if (getCurrentActor()->queryVoice() != 0) break;
        mHead.mState = cf::CHAIN_STATE_TEARDOWN;
        return;
    case cf::CHAIN_STATE_TEARDOWN:
        mHead.mMemberIndex = 0;
        mHead.mLastMemberIndex = -1;
        mChainActorList.MergeList(&mChainMember);
        CChain_DiscardVoiceId();
        mHead.mState = cf::CHAIN_STATE_IDLE;
        break;
    }
}
// Hands the turn to the current member: clears the state of the last turn, gives every member its target, makes it
// the leader and, from the second turn on, shows its menu and reports the link.
void cf::CChain::AdvanceChainLink() {
    cf::CChainActor* actor = getCurrentActor();
    mHead.mHasHit = 0;
    mHead.mIsLastHit = 0;
    mHead.mIsWaiting = 1;
    mHead.mIsTimedOut = 0;
    mHead.mIsTalentTurn = 0;
    mHead.mHeading = actor->mObj->getRotY();
    mChainTimer1.mFrames = 0x96;
    mChainMember.setTargetIds(actor->getTargetId());
    actor->mObj->clearStatusId(0xeb);
    cf::CfGameManager::swapLeader(static_cast<cf::CfObjectMove*>(actor->mObj));
    if (mHead.mLastMemberIndex != -1) {
        mChainMenu.reinitChainPlayer();
        actor->reloadVoice(2, 0);
        Chain_EmitCountEvents(actor->mObj);
    }
    mHead.mState++;
}

void cf::CChainActor::setTargetId(int key) {
    mObj->CObjectParam_setTargetId(key);
}

// Object id of the battle object's target.
int cf::CChainActor::getTargetId() {
    return mObj->CObjectParam_getTargetId();
}

// Waits for the current member to settle, then moves on to its command selection.
void cf::CChain::TryExtend() {
    cf::CChainActor* actor = mChainMember.getActor(mHead.mMemberIndex);
    if (mHead.mIsWaiting != 0) {
        // Wait until the member stops turning, or the timer runs out.
        f32 heading = mHead.mHeading;
        mHead.mHeading = actor->mObj->getRotY();
        if ((actor->checkVoice() != 0 && mHead.mHeading == heading) || mChainTimer1.mFrames <= 0) {
            mErrMes.regEntryS2(actor->mObj);
            mChainMenu.requestAnimReset();
            mChainTimer2.mFrames = 45;
            mHead.mIsWaiting = 0;
        } else {
            mErrMes.regEntryS1(actor->mObj);
        }
    } else if (actor->checkArtsUsable(1) == 0 && mChainTimer2.mFrames <= 0) {
        mHead.mState = cf::CHAIN_STATE_MEMBER_ADVANCE;
        mHead.mIsTimedOut = 1;
        return;
    }

    if (actor->checkVoice() != 0 || mChainTimer1.mFrames <= 0) {
        mChainTime.setTime(0.0f, 1);
    } else {
        mChainTime.setTime(1.0f, 0);
    }

    u8 useTalent;
    if (mChainMenu.isChainReady(&useTalent) == 0) return;
    mChainTime.setTime(1.0f, 0);
    if (useTalent != 0) {
        // Shulk with one of the two flags of his monado menu.
        int stanceActive;  // name-guess
        if (actor->getCharaId() != 1) {
            stanceActive = 0;
        } else if ((actor->mObj->mActorFlags & 0x4000) == 0 && (actor->mObj->mActorFlags & 0x8000) == 0) {
            stanceActive = 0;
        } else {
            stanceActive = 1;
        }
        if (stanceActive != 0) {
            mErrMes.regEntryS2(actor->mObj);
            mHead.mState = cf::CHAIN_STATE_TALENT_TIMER;
            return;
        }
    }
    if (useTalent != 0) {
        bool charaFour = actor->getCharaId() == 4;
        if (charaFour) {
            mErrMes.regEntryS3(actor->mObj);
            mHead.mState = cf::CHAIN_STATE_ACTION_CHECK;
            return;
        }
    }
    mErrMes.regEntryS3(actor->mObj);
    mHead.mState = cf::CHAIN_STATE_SET_TIMERS;
}
// Waits for the art to end: the action queue has to run empty and the last hit has to land, or the timers run out.
void cf::CChain::DriveChainExtend() {
    cf::CfObjectActor* obj = getCurrentObject();
    if (obj->ring.queue.size() != 0 && (int)obj->ring.queue[0].entry.b9 != cf::CAIActionEntry::AI_ACTION_TYPE_1) {
        if (mChainTimer2.mFrames > 0) return;
    } else if (obj->hasActorStatus(0xA) || obj->hasActorStatus(0xB)) {
        if (mChainTimer1.mFrames > 0) return;
        if (mHead.mIsLastHit == 0) return;
    } else {
        if (mChainTimer1.mFrames > 0) return;
    }
    mChainTimer1.mFrames = 2;
    mHead.mState++;
}
// Starts a chain of `param`, the leader when 0. Returns whether it could.
int cf::CChain::TryActivateChain(cf::CfObjectActor* param) {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) return 0;
    if (param != 0 && (param->cf::CfObject::mKindFlags & cf::CfObject::KIND_ENE) != 0) {
        if (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj() != 0) return 0;
    }
    if (param == 0) {
        param = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    }
    if (param == 0) return 0;
    if (CheckActivateReady(param) == 0) return 0;
    mChainActorList.CollectChainable(&mChainMember, param);
    mChainMember.setTargetIds(param->CObjectParam_getTargetId());
    mChainMember.setChainModes(1);
    mChainActorList.setMoveLocks(1);
    startChainTimer(&mChainTime,
                  (u8)((param->cf::CfObject::mKindFlags >> 1) & 1));
    mChainMember.bindEffects(0, -1);
    cf::CChainActor* actor = mChainMember.findActor(param);
    actor->makeEffect();
    mHead.mLastMemberIndex = -1;
    mHead.mMemberIndex = 0;
    mHead.mIsPcChain = (u8)((param->cf::CfObject::mKindFlags >> 1) & 1);
    mChainChance.mTotalDamage.mValue = 0;
    mChainCombo.reset();
    mChainMenu.trackChainPlayer();
    mErrMes.clear();
    Chain_EmitThresholdEvents(param);
    mHead.mState = cf::CHAIN_STATE_START;
    return 1;
}
// Whether `param`, the leader when 0, may start a chain: no vision, no sudden commu and no chain is running.
int cf::CChain::CheckActivateReady(cf::CfObjectActor* param) {
    if (param == 0) {
        param = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    }
    if (param == 0) return 0;
    if (cf::CBattleManager::getInstance()->mChainState.mState != 0) return 0;
    if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive() != 0) return 0;
    if (mHead.mState != cf::CHAIN_STATE_IDLE) return 0;
    return mChainActorList.CheckActivatable(param);
}

void cf::CChain::addActor(cf::CfObjectActor* actor) {
    mChainActorList.FindOrCreateActor(actor);
}

// Object `param` is going away: takes it out of the effects and the lists.
void cf::CChain::NotifyStateChange(u32 param) {
    _reslist_node<cf::CChainActor*>* node = mChainActorList.mChainActorList.mStartNodePtr->mNext;
    while (node != mChainActorList.mChainActorList.mStartNodePtr) {
        node->mItem->releaseEffect(param);
        node = node->mNext;
    }
    mChainMember.releaseEffects(param);
    // Retail keeps the second helper's compare as a dead instruction: the
    // original source nested `if (CChainMember::removeObject(...) == 0) return;` inside
    // the outer gate (the trailing branch folds, the compare stays).
    if (mChainActorList.RemoveActor(param) == 0) {
        if (mChainMember.removeObject(param) == 0) {
            return;
        }
    }
}

int cf::CChainActor::getCharaId() {
    return mObj->mDataIndex;
}

// Whether the leader has its monado turn. name-guess
inline int cf::CChain::queryLeaderFlag(cf::CfObjectActor* target) {
    if (!chainIsBattleType(this)) return 0;
    if (target != cf::CfGameManager::getPlayer(0)) return 0;
    return mHead.mIsTalentTurn;
}

// Whether the target may act in the running chain.
int cf::CChain::ValidateTarget(cf::CfObjectActor* target) {
    if (!chainIsBattleType(this)) return 0;
    cf::CChainActor* actor = mChainMember.findActor(target);
    if (actor == 0) return 0;
    int ret = mHead.mState >= (u32)cf::CHAIN_STATE_SET_TIMERS;
    if (ret != 0) {
        ret = mHead.mState <= (u32)cf::CHAIN_STATE_WAIT_VOICE;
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
        if (mHead.mState != cf::CHAIN_STATE_TRY_EXTEND) return true;
        if (actor->mDataIndex == 5 && a3 != 0) return true;
    }
    return false;
}

// Whether the target is a member of the running chain that can be hurt: no hard landing, and the special enemy
// of ScanGimmickArts is not using its art.
int cf::CChain::ProbeActorReady(CfObjectActor* target) {
    u32 v = mHead.mState;
    int ok = 0;
    if (1 <= v && v <= 0x18) ok = 1;
    // The explicit else keeps MWCC's two-phase shape: the invalid path
    // re-writes ok = 0 before merging (retail `li r0,0; b`), with the
    // member lookup as the branch target.
    if (ok == 0) {
        ok = 0;
    } else {
        ok = mChainMember.findActor(target) != 0;
    }
    int result = 0;
    int memberOk = 0;
    if (ok != 0) {
        if (ScanGimmickArts() == 0) memberOk = 1;
    }
    if (memberOk != 0) {
        cf::CActParamAnimGame* anim = target->mTarget[0];
        int flag = (anim != 0 && anim->isLandingDamage());
        if (flag == 0) result = 1;
    }
    return result;
}
// Whether the target is a member of the running chain.
bool cf::CChain::HasMemberEntry(cf::CfObjectActor* target) {
    u32 v = mHead.mState;
    int valid = 0;
    if (1 <= v && v <= 0x18) valid = 1;
    if (valid == 0) return false;
    return mChainMember.findActor(target) != 0;
}

// Whether the enemy with data index 0x9C5 is using art 4.
int cf::CChain::ScanGimmickArts() {
    reslist<cf::CfObject*>* list = getEneObjList();
    _reslist_node<cf::CfObject*>* head = list->mStartNodePtr;
    _reslist_node<cf::CfObject*>* node;
    u32 local;
    cf::CfObjectActor* obj;
    for (node = head->mNext; node != head; node = node->mNext) {
        // Retail folds the null check into a conditional subtract on the
        // same register (a null entry just faults through the id read).
        obj = static_cast<cf::CfObjectActor*>(node->mItem);
        if (obj->mDataIndex == 0x9C5) {
            local = *(int*)obj->mObjectState->getStateData();
            if (testActorStatus(obj, &local, 0xA) == 0) return 0;
            cf::CActorMove* holder = obj->getSelectedMove();
            if (holder->mArts == 0) return 0;
            return (holder->mArts->mIdx == 4)
                       ? 1
                       : 0;
        }
    }
    return 0;
}
