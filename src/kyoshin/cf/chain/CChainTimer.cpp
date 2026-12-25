// CChainTimer - chain timer / battle-chain state management.
//
// cf::CChainState is the battle manager's chain state (CBattleManager::mChainState):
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


cf::CChainState::CChainState() {
    mState = 0;
    Tmr_Reset();
}

// Ends the turn at once.
void cf::CChainState::Tmr_Reset() {
    if (mState != 0) {
        visionSharedStateFlags &= 0xFE;
        mChainTime.resetChainTime();
        mWave.clear();
    }
    mState = 0;
    mCaller = 0;
    mActor = 0;
    mTargetId = 0;
}

// Per-frame update. The turn ends when the caller, the called member or their target is gone.
void cf::CChainState::Tmr_Update() {
    if (cf::CfGameManager::isSceneLoading() != 0) return;
    if (mState == 0) return;

    int changed = 0;
    if (isLiveObject(static_cast<cf::CfObjectMove*>(mCaller)) == 0) {
        mCaller = 0;
        changed = 1;
    }
    if (isLiveObject(static_cast<cf::CfObjectMove*>(mActor)) == 0) {
        mActor = 0;
        changed = 1;
        mWave.clear();
    }
    if (findObjectById((int)mTargetId) == 0) {
        mTargetId = 0;
        changed = 1;
    }

    if (changed) {
        Tmr_SetActive(0);
        if (mState != 0) {
            visionSharedStateFlags &= 0xFE;
            mChainTime.resetChainTime();
            mWave.clear();
        }
        mState = 0;
        mCaller = 0;
        mActor = 0;
        mTargetId = 0;
    }
    if (!changed) {
        if (mChainTimer.mFrames > 0) mChainTimer.mFrames--;
        Tmr_Advance();

        mWave.update();
        tickChainTimer(&mChainTime);
        if (mCaller != 0) mCaller->setActSpeed(1.0f);
        if (mActor != 0) mActor->setActSpeed(1.0f);
    }
}

// Raises the damage of an action started during a chain by the status rates that count for it.
void cf::CChainState::Tmr_CheckArts(cf::CfObjectActor* obj) {
    if ((obj->trailer.entry.flags & 0x1000) == 0) return;

    cf::CActorMove* action = obj->getMove();
    bool artsUnusable = (isArtsUsable(action->mArts->mStType, 1) == 0);
    if (artsUnusable) {
        f32 sum = action->mDamage + action->mAddedDamage;
        int count;
        if (sum < 0.0f) {
            count = 0;
        } else if ((action->mFlags[0].flags & 0x80) != 0) {
            count = 0;
        } else {
            f64 bias = (sum > 0.0f) ? 0.5 : -0.5;
            count = (int)(sum + bias);
        }
        f32 rate;
        if (obj->getStatusTable() != 0) {
            rate = 0.01f * (f32)obj->getStatusTable()->SumValues(0x4c);
        } else {
            rate = 0.0f;
        }
        f32 delta = (f32)count * rate;
        action->mDamage += delta;

        f32 rate2;
        if (obj->getStatusTable() != 0) {
            rate2 = 0.01f * (f32)obj->getStatusTable()->SumValues(0x4c);
        } else {
            rate2 = 0.0f;
        }
        action->mDamageRate += rate2;

        if (CtrlObjectParam_GetSlotTableBase()->ids.arr1[0] == 1) {
            f32 sum2 = action->mDamage + action->mAddedDamage;
            int count2;
            if (sum2 < 0.0f) {
                count2 = 0;
            } else if ((action->mFlags[0].flags & 0x80) != 0) {
                count2 = 0;
            } else {
                f64 bias2 = (sum2 > 0.0f) ? 0.5 : -0.5;
                count2 = (int)(sum2 + bias2);
            }
            f32 rate3;
            if (obj->getStatusTable() != 0) {
                rate3 = 0.01f * (f32)obj->getStatusTable()->SumValues(0x4d);
            } else {
                rate3 = 0.0f;
            }
            f32 delta2 = (f32)count2 * rate3;
            action->mDamage += delta2;

            f32 rate4;
            if (obj->getStatusTable() != 0) {
                rate4 = 0.01f * (f32)obj->getStatusTable()->SumValues(0x4d);
            } else {
                rate4 = 0.0f;
            }
            action->mDamageRate += rate4;
        }
    } else {
        f32 sum3 = action->mDamage + action->mAddedDamage;
        int count3;
        if (sum3 < 0.0f) {
            count3 = 0;
        } else if ((action->mFlags[0].flags & 0x80) != 0) {
            count3 = 0;
        } else {
            f64 bias3 = (sum3 > 0.0f) ? 0.5 : -0.5;
            count3 = (int)(sum3 + bias3);
        }
        f32 rate5;
        if (obj->getStatusTable() != 0) {
            rate5 = 0.01f * (f32)obj->getStatusTable()->SumValues(0x41);
        } else {
            rate5 = 0.0f;
        }
        f32 delta3 = (f32)count3 * rate5;
        action->mDamage += delta3;

        f32 rate6;
        if (obj->getStatusTable() != 0) {
            rate6 = 0.01f * (f32)obj->getStatusTable()->SumValues(0x41);
        } else {
            rate6 = 0.0f;
        }
        action->mDamageRate += rate6;
    }
}

static inline cf::CfObjectActor* getActor(u32 id) {
    return MapFx_ResolveOwner(findObjectById((int)id));
}

void cf::CChainState::Tmr_Advance() {
    int st = 0;
    cf::CfObjectActor* voice =
        getActor(this->mTargetId);
    if (voice == 0) st = 1;
    else if (voice->isDead() != 0) st = 1;
    else if (this->mCaller->isDead() != 0) st = 1;
    else if (this->mActor->isDead() != 0) st = 1;
    else if (this->Tmr_IsUsable(this->mActor) == 0) st = 1;
    else st = (this->Tmr_ScanUsable(this->mActor, 0) == 0);
    if (st != 0) this->mState = 3;

    cf::CfGameManager::resetCameraTarget();

    cf::CfObjectActor* o1 = this->mCaller;
    if (o1->hasActorStatus(0x4000) == 0)
        this->mCaller->dispatchItemLoad(0x4000);
    cf::CfObjectActor* o2 = this->mActor;
    if (o2->hasActorStatus(0x4000) == 0)
        this->mActor->dispatchItemLoad(0x4000);

    if (this->mCaller->mTarget[0] != 0)
        this->mCaller->mTarget[0]->mMoveFlags |= 0x1000;
    if (this->mActor->mTarget[0] != 0)
        this->mActor->mTarget[0]->mMoveFlags |= 0x1000;

    switch (this->mState) {
    case 1:
        this->mState++;
        break;
    case 2: {
        CArtsSelectState* state = CMenuArtsSelect_getSelectState();
        if (state == 0) break;
        if (state->mIndex == -1) break;
        chainUnbindMatchingObjects(0x7a, (int)(u32)this->mActor);
        if (state->mKind == 0 && state->mIndex == 5) {
            int chk;
            if (this->mActor->mDataIndex != 1) {
                chk = 0;
            } else {
                if ((this->mActor->mActorFlags & 0x4000) == 0 &&
                    (this->mActor->mActorFlags & 0x8000) == 0) {
                    chk = 0;
                } else {
                    chk = 1;
                }
            }
            if (chk != 0) break;
        }
        this->mState++;
        break;
    }
    case 3:
        this->Tmr_SetActive(0);
        visionSharedStateFlags &= 0xFE;
        this->mChainTime.mTimeScale = 1.0f;
        this->mChainTime.mShowEffect = 0;
        this->mChainTime.mIsChanged = 1;
        this->mState = 0;
        break;
    }
}

// Holds the caller and the called member, or lets them go, and opens or closes the arts menu of the turn.
void cf::CChainState::Tmr_SetActive(int val) {
    if (this->mCaller != 0) {
        if (val != 0) {
            this->mCaller->dispatchItemLoad(0x4000);
            this->mCaller->rebootAction();
            if (this->mCaller->mTarget[0] != 0)
                this->mCaller->mTarget[0]->mMoveFlags |= 0x1000;
        } else {
            this->mCaller->clearRingBits0006();
            this->mCaller->mObjectState->clearStateFlags8(0x4000);
        }
    }
    if (this->mActor != 0) {
        if (val != 0) {
            this->mChainTemp.saveRecasts(this->mActor);
            mWave.set(this->mActor);
            this->mActor->clearRecasts();
            this->mActor->requestItemLoad(0x40);
            this->mActor->dispatchItemLoad(0x4000);
            this->mActor->clearStatusId(0xeb);
            this->mActor->rebootAction();

            // Only when the actor that started the chain is within 50 of it.
            u32 id = this->mTargetId;
            cf::CfObjectActor* actor = this->mActor;
            cf::CfObjectActor* owner = getActor(id);
            f32 distSq;
            if (owner == 0) {
                distSq = 99999.0f;
            } else {
                ml::CVec3 diff = *owner->getPosVector() - *actor->getPosVector();
                distSq = diff.lenSq();
            }
            if (distSq < 2500.0f)
                this->mActor->CObjectParam_setTargetId(this->mTargetId);
            if (this->mActor->mDataIndex != 5)
                this->mActor->fillTp();
            else
                this->mActor->setTp(0.0f);
            if (this->mActor->mTarget[0] != 0)
                this->mActor->mTarget[0]->mMoveFlags |= 0x1000;
        } else {
            this->mActor->clearRingBits0006();
            this->mActor->mObjectState->clearStateFlags8(0x4000);
            if (mWave.mObject != 0)
                mWave.mObject->setAmbientColor(&ml::CCol3::white.r);
            mWave.clear();
            this->mChainTemp.restoreRecasts(this->mActor);
        }
    }
    if (val != 0) {
        cf::CfGameManager::swapLeader(static_cast<cf::CfObjectMove*>(this->mActor));
        CMenuArtsSelect_setDisabled();
        CMenuArtsSelect_ResetSlotAnims();
    } else {
        cf::CfGameManager::reorderPlayers();
        CMenuArtsSelect_setDisabled();
    }
}

// Gives p1's order to p2: p2 may use one art against object `p3`.
int cf::CChainState::Tmr_Start(cf::CfObjectActor* p1, cf::CfObjectActor* p2, u32 p3) {
    int ok;
    if (mState != 0) {
        ok = 0;
    } else {
        // Not during a chain. The constant-first `1 <= v` keeps retail's two standalone cmplwi compares.
        u8 v = cf::CBattleManager::getInstance()->mChain.mHead.mState;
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

    mState = 1;
    mCaller = p1;
    mActor = p2;
    mTargetId = p3;
    visionSharedStateFlags |= 1;
    startChainTimer(&mChainTime, (p1->mKindFlags >> 1) & 1);
    mChainTime.mTimeScale = 0.0f;
    mChainTime.mShowEffect = 1;
    mChainTime.mIsChanged = 1;
    Tmr_SetActive(1);
    return 1;
}

// Whether the arts in one of the eight normal slots are of the reverse-cone range type
// and pass the usage check.
static inline int isConeReverseArts(cf::CfObjectActor* obj, int slot) {
    if (0 > slot || slot >= 8) return 0;
    cf::CAttackParam* arts = (cf::CAttackParam*)getArtsParamAtCnt(obj->getArtsSet(), slot);
    if (checkArtsFull(arts, obj, -2) != 0) return 0;
    return arts->mRangeType == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE;
}

// Sharla has no talent art here (slot 8).
static inline int isMissingSlot(cf::CfObjectActor* obj, int slot) {
    return obj->mDataIndex == 5 && slot == 8;
}

// Usage check of an arts slot; slot 8 is the talent arts.
static inline int checkSlotArts(cf::CfObjectActor* obj, int slot, int flags) {
    if (slot < 8) {
        return checkArtsFull((cf::CAttackParam*)getArtsParamAtCnt(obj->getArtsSet(), slot), obj, flags);
    }
    if (slot == 8) {
        return checkArtsFull((cf::CAttackParam*)obj->getArtsSet()->getArtsParamRC(2, 0), obj, flags);
    }
    return 0;
}

// Whether the turn blocks the art in slot `cnt`: every art until the menu is open (state 2), and without `flag`
// those that have to be used from behind.
int cf::CChainState::Tmr_GateArts(cf::CfObjectActor* obj, int flag, int cnt) const {
    if (mState != 0) {
        if (flag == 0) {
            if (isConeReverseArts(obj, cnt)) return 1;
        }
        if (mState != 2) return 1;
    }
    return 0;
}

int cf::CChainState::Tmr_StartUsable(cf::CfObjectActor* obj) {
    if (Tmr_IsUsable(obj) == 0) return 0;
    return Tmr_ScanUsable(obj, 1);
}

int cf::CChainState::Tmr_IsUsable(cf::CfObjectActor* obj) {
    if (obj->isDead() != 0) return 0;
    if (obj->hasActorStatus(0x803) == 0) return 0;
    if (obj->hasActorStatus(0x1a) != 0) return 0;
    if (obj->mDataIndex == 5) {
        if (obj->isStatusActive(0xf0) != 0) return 0;
        if (obj->isStatusActive(0xf1) != 0) return 0;
        if (obj->hasActorStatus(0xb) != 0) return 0;
        f32 a = obj->getTp();
        f32 b = obj->getMaxTp();
        if (b <= a) return 0;
    }
    return 1;
}

// Whether one of the arts can be used. Arts that have to be used from behind do not count.
int cf::CChainState::Tmr_ScanUsable(cf::CfObjectActor* obj, int flag) {
    int flags = 0x22;
    if (flag) flags |= 0x10;

    if (this->mState == 2) {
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
