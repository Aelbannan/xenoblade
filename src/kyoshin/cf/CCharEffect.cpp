#include "kyoshin/cf/CCharEffect.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/OrderConfigVoice.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/util/reslist.hpp"

#include <string.h>

// name-guess: per-slot setSignal value used when a slot's release bit is
// processed (0: kill the effect instead).
static const s8 sReleaseFade[44] = {
    0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1,
};

// name-guess: per-slot setSignal value used when a loaded slot's effect
// is restarted (0: detach the effect instead).
static const s8 sRestartFade[44] = {
    0, 0, 0, 2, 2, 2, 2, 2, 2, 2,
};

// name-guess: per-effect-type action selector read by applyEffect
// (1 = copy the model scale, 2 = scale the target).
static const s8 sCharEffTypeAction[0x30] = {
    2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2,
    2, 2, 1, 1, 1, 0, 1, 1, 2, 2, 2, 1,
};

// Default target used when registerSlot is given none.
cf::CfObjectModel* sDefaultCfObjectModel;


int CharEffIsTimeNot4(cf::CCharEffect* effect);
int CharEffIsTime4(cf::CCharEffect* effect);
int CharEffGetBattleActorId(cf::CCharEffect* effect);
int CharEffGetActorId803(cf::CCharEffect* effect);

// Per-slot predicate: a non-zero result requests the slot's effect, zero
// releases it. Slots without a predicate are driven by the request/release
// bits alone.
static int (*sSlotCheckFuncs[44])(cf::CCharEffect*) = {
    nullptr,
    nullptr,
    nullptr,
    CharEffAlwaysTrue,
    CharEffIsTimeNot4,
    CharEffIsTime4,
    CharEffGetBattleActorId,
    CharEffGetActorId803,
    nullptr,
    CharEffAlwaysFalse,
};

namespace cf {

CCharEffect::CCharEffect() {
    mFlags = 0;
    mManager = nullptr;
    mBattleObj = nullptr;
    mSlotBits[0].mActive = 0;
    mSlotBits[0].mBlocked = 0;
    mSlotBits[0].mRequest = 0;
    mSlotBits[0].mRelease = 0;
    mSlotBits[0].mKill = 0;
    mSlotBits[1].mActive = 0;
    mSlotBits[1].mBlocked = 0;
    mSlotBits[1].mRequest = 0;
    mSlotBits[1].mRelease = 0;
    mSlotBits[1].mKill = 0;
    mField2FC = 0;
    memset(mEffects, 0, sizeof(mEffects));
    memset(mTargets, 0, sizeof(mTargets));
}

// Binds the manager / battle object, clears every per-slot table (slot ids to
// -1) and latches flag 4 when the manager's resource token is a 4/7/1/1..6 one.
void CCharEffect::init(CfObjectMove* manager, CfObjectActor* battleObj) {
    mManager = manager;
    mBattleObj = battleObj;
    gmScene->getBaseHandle();
    memset(mEffects, 0, sizeof(mEffects));
    memset(mTargets, 0, sizeof(mTargets));
    memset(mExtraEffects, 0, sizeof(mExtraEffects));
    memset(pad_2EC, 0, sizeof(pad_2EC));
    memset(mIntervals, 0, sizeof(mIntervals));
    memset(mApplyFlags, 0, sizeof(mApplyFlags));
    for (int i = 0; i < 44; i++) {
        mEffectIds[i] = -1;
        mLoadedIds[i] = -1;
    }
    if (manager != nullptr) {
        u32 a, b, c, d;
        unpackToken(manager->mResToken, &a, &b, &c, &d);
        if (a == RES_KIND_MODEL_ENE && b == 7 && c == 1 && d >= 1 && d <= 6) {
            mFlags |= 4;
        }
    }
}

// Forwards the point-enable flag to every loaded effect.
void CCharEffect::setVisible(u32 enable) {
    for (u32 i = 0; i < 44; i++) {
        if (mEffects[i] != nullptr) {
            mEffects[i]->setVisible(enable);
        }
    }
}

// Detaches every effect (primary slots and the 8 extra ones): the owner link
// is cleared and the effect is flagged for deletion (0x40).
void CCharEffect::detachAllSlots() {
    for (u32 i = 0; i < 44; i++) {
        if (mEffects[i] != nullptr) {
            mEffects[i]->mListener = nullptr;
            mEffects[i]->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
            mEffects[i] = nullptr;
            mTargets[i] = nullptr;
        }
    }
    for (u32 i = 0; i < 8; i++) {
        if (mExtraEffects[i] != nullptr) {
            mExtraEffects[i]->mListener = nullptr;
            mExtraEffects[i]->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
            mExtraEffects[i] = nullptr;
        }
    }
}

// Called by an effect that is being torn down. Clears its owner link and
// drops it from the slot tables; unless the effect is bound or the slot is
// above 9, the slot is marked blocked.
void CCharEffect::releaseEffect(CfObjectEff* eff) {
    eff->mListener = nullptr;
    for (u32 i = 0; i < 44; i++) {
        if (mEffects[i] == eff) {
            u32 bit = 1u << i;
            u32* blocked = &mSlotBits[0].mBlocked;
            if (i >= 32) {
                bit = 1u << (i - 32);
                blocked = &mSlotBits[1].mBlocked;
            }
            mEffects[i] = nullptr;
            mTargets[i] = nullptr;
            if (eff->mIsCreated != 0) return;
            if (i > 9) return;
            *blocked |= bit;
            return;
        }
    }
    for (u32 i = 0; i < 8; i++) {
        if (mExtraEffects[i] == eff) {
            mExtraEffects[i] = nullptr;
            return;
        }
    }
}

// Requests slot idx: sets its request bit (clearing release/kill) and stores
// the target, effect id, step interval and apply flags.
void CCharEffect::registerSlot(u32 idx, CfObjectModel* target, s16 id, u16 interval, u8 flags) {
    u32 bit = 1u << idx;
    u32* request = &mSlotBits[0].mRequest;
    u32* release = &mSlotBits[0].mRelease;
    u32* kill = &mSlotBits[0].mKill;
    if (idx >= 32) {
        bit = 1u << (idx - 32);
        request = &mSlotBits[1].mRequest;
        release = &mSlotBits[1].mRelease;
        kill = &mSlotBits[1].mKill;
    }
    *request |= bit;
    *release &= ~bit;
    *kill &= ~bit;
    if (target == nullptr) {
        target = sDefaultCfObjectModel;
    }
    mTargets[idx] = target;
    mEffectIds[idx] = id;
    mIntervals[idx] = interval;
    mApplyFlags[idx] = flags;
    mFlags |= 2;
}

// Marks slot idx for killing.
void CCharEffect::setSlotBit(u32 idx) {
    u32 bit = 1u << idx;
    u32* kill = &mSlotBits[0].mKill;
    if (idx >= 32) {
        idx -= 32;
        bit = 1u << idx;
        kill = &mSlotBits[1].mKill;
    }
    *kill |= bit;
    mFlags |= 2;
}

// Turns a pending request for slot idx into a release.
void CCharEffect::moveBit(u32 idx) {
    u32 bit = 1u << idx;
    u32* release = &mSlotBits[0].mRelease;
    u32* request = &mSlotBits[0].mRequest;
    if (idx >= 32) {
        idx -= 32;
        bit = 1u << idx;
        release = &mSlotBits[1].mRelease;
        request = &mSlotBits[1].mRequest;
    }
    *request &= ~bit;
    *release |= bit;
    mFlags |= 2;
}

// Resets slots 0x0A..0x10: detaches the effect and clears every per-slot
// table entry and bit.
void CCharEffect::releaseSlots0A10() {
    for (u32 idx = 0xa; idx < 0x11; idx++) {
        u32 bit = 1u << idx;
        u32* kill = &mSlotBits[0].mKill;
        u32* active = &mSlotBits[0].mActive;
        u32* blocked = &mSlotBits[0].mBlocked;
        u32* request = &mSlotBits[0].mRequest;
        u32* release = &mSlotBits[0].mRelease;
        if (idx >= 32) {
            bit = 1u << (idx - 32);
            active = &mSlotBits[1].mActive;
            kill = &mSlotBits[1].mKill;
            blocked = &mSlotBits[1].mBlocked;
            request = &mSlotBits[1].mRequest;
            release = &mSlotBits[1].mRelease;
        }
        if (mEffects[idx] != nullptr) {
            mEffects[idx]->mListener = nullptr;
            mEffects[idx]->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
            mEffects[idx] = nullptr;
        }
        mTargets[idx] = nullptr;
        mLoadedIds[idx] = -1;
        mEffectIds[idx] = -1;
        *active &= ~bit;
        *kill &= ~bit;
        *blocked &= ~bit;
        *request &= ~bit;
        *release &= ~bit;
        mIntervals[idx] = 0;
        mApplyFlags[idx] = 0;
    }
}

// Sets the colour alpha of every loaded effect's schedule.
void CCharEffect::setSlotAlpha(f32 alpha) {
    for (u32 i = 0; i < 44; i++) {
        if (mEffects[i] != nullptr && mEffects[i]->mSchedule != nullptr) {
            mEffects[i]->mSchedule->mColor.a = alpha;
        }
    }
}

// Drops eff from the slot tables without touching it.
void CCharEffect::removeByPtr(CfObjectEff* eff) {
    for (u32 i = 0; i < 44; i++) {
        if (mEffects[i] == eff) {
            mEffects[i] = nullptr;
            mTargets[i] = nullptr;
            return;
        }
    }
    for (u32 i = 0; i < 8; i++) {
        if (mExtraEffects[i] == eff) {
            mExtraEffects[i] = nullptr;
            return;
        }
    }
}

bool CCharEffect::isSlotOccupied(int idx) {
    return mEffects[idx] != nullptr;
}

// Binds a freshly loaded effect to the manager. The lock flag comes from the
// apply flags (bit 7) or the manager's param byte list; per-type actions copy
// the model scale or scale the effect by the model radius.
void CCharEffect::applyEffect(CfObjectEff* eff, u32 type, u32 flags) {
    if (mManager->mModel == nullptr) return;

    u32 x = ((flags >> 7) & 1) | mManager->mTarget[0]->mData.isEffectScaleFixed(type);
    bool lock = (x != 0);
    if (strstr(mManager->mModel->getName(), "en014911") != nullptr && type == 3) {
        lock = 1;
    }

    eff->setCaster(mManager, nullptr);
    eff->setScaleLocked(lock);

    s8 action = sCharEffTypeAction[type];
    if (action == 1) {
        eff->setScale(&mManager->mModel->mScale);
    } else if (action == 2) {
        eff->setObjScale(0.25f * mManager->mModel->mBound.mRadius);
    }

    eff->setPlaySpeed(mManager->mModel->getAnimSpeed());
}

// Runs one slot's state machine: predicate -> request/release bits; a request
// (re)loads the effect through getObj and binds it, a release fades it out
// (or kills it), a kill detaches it.
void CCharEffect::updateSlot(u32 idx) {
    u32 bit = 1u << idx;
    u32* active = &mSlotBits[0].mActive;
    u32* blocked = &mSlotBits[0].mBlocked;
    u32* request = &mSlotBits[0].mRequest;
    u32* release = &mSlotBits[0].mRelease;
    u32* kill = &mSlotBits[0].mKill;
    if (idx >= 32) {
        bit = 1u << (idx - 32);
        active = &mSlotBits[1].mActive;
        blocked = &mSlotBits[1].mBlocked;
        request = &mSlotBits[1].mRequest;
        release = &mSlotBits[1].mRelease;
        kill = &mSlotBits[1].mKill;
    }
    if (*blocked & bit) return;

    int (*check)(CCharEffect*) = sSlotCheckFuncs[idx];
    if (check != nullptr && (!(mFlags & 4) || idx == 3)) {
        if (check(this)) {
            *request |= bit;
        } else {
            *release |= bit;
        }
    }

    if ((*request & bit) && mManager->mTarget[0] != nullptr) {
        if (mEffects[idx] != nullptr) {
            if (mEffectIds[idx] >= 0 && mLoadedIds[idx] != mEffectIds[idx]) {
                mEffects[idx]->mListener = nullptr;
                mEffects[idx]->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
                mEffects[idx] = nullptr;
                mTargets[idx] = nullptr;
                mLoadedIds[idx] = -1;
            } else {
                if (!(*active & bit)) {
                    s8 fade = sRestartFade[idx];
                    if (fade > 0) {
                        mEffects[idx]->setSignal(fade);
                        *active |= bit;
                    } else {
                        mEffects[idx]->mListener = nullptr;
                        mEffects[idx]->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
                        mEffects[idx] = nullptr;
                        mTargets[idx] = nullptr;
                        mLoadedIds[idx] = -1;
                    }
                }
                if (mEffects[idx] != nullptr && mTargets[idx] != nullptr) {
                    mEffects[idx]->setTargetObject(mTargets[idx]);
                }
            }
        }

        if (mEffects[idx] == nullptr) {
            CfObjectEff* eff = getObj(idx, mEffectIds[idx]);
            if (eff != nullptr && mEffectIds[idx] >= 0) {
                mLoadedIds[idx] = mEffectIds[idx];
            }
            if (idx <= 9) {
                if (eff == nullptr) {
                    *blocked |= bit;
                } else {
                    *blocked &= ~bit;
                }
            }
            *active &= ~bit;
            if (eff != nullptr) {
                mEffects[idx] = eff;
                *active |= bit;
                applyEffect(eff, idx, mApplyFlags[idx]);
                eff->setTargetObject(mTargets[idx]);
                eff->setActSpeed(mManager->getActSpeed());
                eff->mListener = this;
                if (mIntervals[idx] != 0 && eff->mSchedule != nullptr) {
                    eff->mSchedule->setSkip((f32)mIntervals[idx], 1.0f);
                }
                if (idx == 3) {
                    u32 a, b, c, d;
                    unpackToken(mManager->mResToken, &a, &b, &c, &d);
                    if (a == RES_KIND_MODEL_ENE && b == 20 && c == 2 && d == 1) {
                        CfObjectEne* found = nullptr;
                        reslist<CfObject*>::iterator it = CfGameManager::getEnemyList()->begin();
                        for (; it != CfGameManager::getEnemyList()->end(); ++it) {
                            CfObjectEne* ene = getObjectEne(*it);
                            if (ene != nullptr) {
                                unpackToken(ene->mResToken, &a, &b, &c, &d);
                                if (b == 1 && c == 58) {
                                    found = ene;
                                    break;
                                }
                            }
                        }
                        if (found != nullptr) {
                            mTargets[idx] = found;
                            eff->setTargetObject(found);
                        }
                    }
                }
            }
        }
        *request &= ~bit;
    }

    if (*release & bit) {
        if (mEffects[idx] != nullptr && (*active & bit)) {
            s8 fade = sReleaseFade[idx];
            if (fade > 0) {
                mEffects[idx]->mListener = nullptr;
                mEffects[idx]->setSignal(fade);
                mEffects[idx] = nullptr;
                *active &= ~bit;
            } else {
                *kill |= bit;
            }
        }
        *release &= ~bit;
    }

    if (*kill & bit) {
        if (mEffects[idx] != nullptr) {
            mEffects[idx]->mListener = nullptr;
            mEffects[idx]->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
            mEffects[idx] = nullptr;
            mTargets[idx] = nullptr;
            mLoadedIds[idx] = -1;
            *active &= ~bit;
        }
        *kill &= ~bit;
    }
}

// Detaches every effect whose schedule is positioned by model's effect act.
static inline void detachIfUsing(CfObjectEff*& slot, CScnItemModel* model) {
    if (slot != nullptr) {
        CSchedule* sched = slot->mSchedule;
        if (sched != nullptr) {
            IEffectAct* act = sched->mAct;
            if (act == model->getEffectAct()) {
                slot->mListener = nullptr;
                slot->mSchedule->mAct = nullptr;
                slot->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
                slot = nullptr;
            }
        }
    }
}

void CCharEffect::detachBySubId(CScnItemModel* model) {
    if (model == nullptr) return;
    for (u32 i = 0; i < 44; i++) {
        detachIfUsing(mEffects[i], model);
    }
}

// Per-frame update. A dirty table (flag 2) updates every slot. An enemy table
// (flag 1) with nothing active only polls the fixed slots 3-7 and 9; otherwise
// every unblocked slot with a predicate or an active effect is updated.
void CCharEffect::update() {
    if (mFlags & 2) {
        for (u32 i = 0; i < 44; i++) {
            updateSlot(i);
        }
    } else if ((mFlags & 1) && mSlotBits[0].mActive == 0 && mSlotBits[1].mActive == 0) {
        if (!(mSlotBits[0].mBlocked & (1 << 3))) updateSlot(3);
        if (!(mSlotBits[0].mBlocked & (1 << 4))) updateSlot(4);
        if (!(mSlotBits[0].mBlocked & (1 << 5))) updateSlot(5);
        if (!(mSlotBits[0].mBlocked & (1 << 6))) updateSlot(6);
        if (!(mSlotBits[0].mBlocked & (1 << 7))) updateSlot(7);
        if (!(mSlotBits[0].mBlocked & (1 << 9))) updateSlot(9);
    } else if ((mFlags & 1) || mSlotBits[0].mActive != 0 || mSlotBits[1].mActive != 0) {
        u32 bit = 1;
        for (u32 i = 0; i < 32; i++, bit <<= 1) {
            if (!(mSlotBits[0].mBlocked & bit) && (sSlotCheckFuncs[i] != nullptr || (mSlotBits[0].mActive & bit))) {
                updateSlot(i);
            }
        }
        bit = 1;
        for (u32 i = 32; i < 44; i++, bit <<= 1) {
            if (!(mSlotBits[1].mBlocked & bit) && (sSlotCheckFuncs[i] != nullptr || (mSlotBits[1].mActive & bit))) {
                updateSlot(i);
            }
        }
    }
}

} // namespace cf

int CharEffAlwaysTrue(cf::CCharEffect* effect) { return 1; }

int CharEffIsTimeNot4(cf::CCharEffect* effect) {
    return cf::CfGameManager::getTimeOfDay() != 4;
}

int CharEffIsTime4(cf::CCharEffect* effect) {
    return cf::CfGameManager::getTimeOfDay() == 4;
}

// Whether the character is out of battle; 1 when it is not an actor.
int CharEffGetBattleActorId(cf::CCharEffect* effect) {
    cf::CfObjectActor* battleObj = effect->mBattleObj;
    if (battleObj != nullptr) {
        return battleObj->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE);
    }
    return 1;
}

// Whether the character is in a battle; 0 when it is not an actor.
int CharEffGetActorId803(cf::CCharEffect* effect) {
    cf::CfObjectActor* battleObj = effect->mBattleObj;
    if (battleObj != nullptr) {
        return battleObj->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE);
    }
    return 0;
}

int CharEffAlwaysFalse(cf::CCharEffect* effect) { return 0; }
