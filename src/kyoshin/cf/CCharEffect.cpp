#include "kyoshin/cf/CCharEffect.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfTime.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/voice/cvsys/EncounterVoice.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/util/reslist.hpp"

#include <string.h>

// name-guess: signal for the effect of each slot when it is stopped (0: it is killed instead).
static const s8 sReleaseSignals[cf::CCharEffect::SLOT_COUNT] = {
    0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1,
};

// name-guess: signal for the effect of each slot when it is started again (0: it is created anew instead).
static const s8 sRestartSignals[cf::CCharEffect::SLOT_COUNT] = {
    0, 0, 0, 2, 2, 2, 2, 2, 2, 2,
};

// name-guess: size of the effect of each slot: 1 = scale of the model, 2 = from the radius of the model.
static const s8 sSlotScaling[0x30] = {
    2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2,
    2, 2, 1, 1, 1, 0, 1, 1, 2, 2, 2, 1,
};

// Target when startEffect is given none.
cf::CfObjectModel* sDefaultCfObjectModel;


int CharEffIsDay(cf::CCharEffect* effect);
int CharEffIsNight(cf::CCharEffect* effect);
int CharEffIsOutOfBattle(cf::CCharEffect* effect);
int CharEffIsInBattle(cf::CCharEffect* effect);

// Checks for the slots that start and stop by themselves. The others wait for startEffect and stopEffect.
static int (*sSlotCheckFuncs[cf::CCharEffect::SLOT_COUNT])(cf::CCharEffect*) = {
    nullptr,
    nullptr,
    nullptr,
    CharEffAlwaysTrue,
    CharEffIsDay,
    CharEffIsNight,
    CharEffIsOutOfBattle,
    CharEffIsInBattle,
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

// Takes the character and clears all slots. The enemies 7-1, numbers 1 to 6, get FLAG_FEW_CHECKS.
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
    for (int i = 0; i < SLOT_COUNT; i++) {
        mEffectIds[i] = -1;
        mLoadedIds[i] = -1;
    }
    if (manager != nullptr) {
        u32 a, b, c, d;
        unpackToken(manager->mResToken, &a, &b, &c, &d);
        if (a == RES_KIND_MODEL_ENE && b == 7 && c == 1 && d >= 1 && d <= 6) {
            mFlags |= FLAG_FEW_CHECKS;
        }
    }
}

// Shows or hides all effects.
void CCharEffect::setVisible(u32 enable) {
    for (u32 i = 0; i < SLOT_COUNT; i++) {
        if (mEffects[i] != nullptr) {
            mEffects[i]->setVisible(enable);
        }
    }
}

// Removes all effects, also the 8 extra ones.
void CCharEffect::detachAll() {
    for (u32 i = 0; i < SLOT_COUNT; i++) {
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

// Forgets an effect that is being deleted. If it was never created, slots up to SLOT_NEVER are blocked from now on.
void CCharEffect::releaseEffect(CfObjectEff* eff) {
    eff->mListener = nullptr;
    for (u32 i = 0; i < SLOT_COUNT; i++) {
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
            if (i > SLOT_NEVER) return;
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

// Asks for an effect in the slot; the next update creates it.
void CCharEffect::startEffect(u32 idx, CfObjectModel* target, s16 id, u16 interval, u8 flags) {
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
    mFlags |= FLAG_CHANGED;
}

// Removes the effect of the slot in the next update.
void CCharEffect::killEffect(u32 idx) {
    u32 bit = 1u << idx;
    u32* kill = &mSlotBits[0].mKill;
    if (idx >= 32) {
        idx -= 32;
        bit = 1u << idx;
        kill = &mSlotBits[1].mKill;
    }
    *kill |= bit;
    mFlags |= FLAG_CHANGED;
}

// Lets the effect of the slot run out from the next update on.
void CCharEffect::stopEffect(u32 idx) {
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
    mFlags |= FLAG_CHANGED;
}

// Removes the effects of the weapons and that of slot 0x10, and clears the slots.
void CCharEffect::clearWeaponEffects() {
    for (u32 idx = SLOT_WEAPON_A; idx < SLOT_AIMED_AT; idx++) {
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

// Sets the alpha of all effects.
void CCharEffect::setAlpha(f32 alpha) {
    for (u32 i = 0; i < SLOT_COUNT; i++) {
        if (mEffects[i] != nullptr && mEffects[i]->mSchedule != nullptr) {
            mEffects[i]->mSchedule->mColor.a = alpha;
        }
    }
}

// Forgets the effect without touching it.
void CCharEffect::removeEffect(CfObjectEff* eff) {
    for (u32 i = 0; i < SLOT_COUNT; i++) {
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

bool CCharEffect::hasEffect(int idx) {
    return mEffects[idx] != nullptr;
}

// Sets up a new effect for the character. Its scale is fixed when bit 7 of the flags or the action data say so.
void CCharEffect::applyEffect(CfObjectEff* eff, u32 idx, u32 flags) {
    if (mManager->mModel == nullptr) return;

    u32 x = ((flags >> 7) & 1) | mManager->mTarget[0]->mData.isEffectScaleFixed(idx);
    bool lock = (x != 0);
    if (strstr(mManager->mModel->getName(), "en014911") != nullptr && idx == SLOT_ALWAYS) {
        lock = 1;
    }

    eff->setCaster(mManager, nullptr);
    eff->setScaleLocked(lock);

    s8 scaling = sSlotScaling[idx];
    if (scaling == 1) {
        eff->setScale(&mManager->mModel->mScale);
    } else if (scaling == 2) {
        eff->setObjScale(0.25f * mManager->mModel->mBound.mRadius);
    }

    eff->setPlaySpeed(mManager->mModel->getAnimSpeed());
}

// Carries out what a slot was asked for: a request creates the effect or starts it again, a release signals it to end or
// kills it, a kill removes it. The check of the slot, if it has one, asks for the first two.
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
    if (check != nullptr && (!(mFlags & FLAG_FEW_CHECKS) || idx == SLOT_ALWAYS)) {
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
                    s8 signal = sRestartSignals[idx];
                    if (signal > 0) {
                        mEffects[idx]->setSignal(signal);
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
            CfObjectEff* eff = createEffect(idx, mEffectIds[idx]);
            if (eff != nullptr && mEffectIds[idx] >= 0) {
                mLoadedIds[idx] = mEffectIds[idx];
            }
            if (idx <= SLOT_NEVER) {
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
                if (idx == SLOT_ALWAYS) {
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
            s8 signal = sReleaseSignals[idx];
            if (signal > 0) {
                mEffects[idx]->mListener = nullptr;
                mEffects[idx]->setSignal(signal);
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

// Removes an effect that is attached to the model.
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

// Removes all effects that are attached to the model, which is about to go.
void CCharEffect::detachModel(CScnItemModel* model) {
    if (model == nullptr) return;
    for (u32 i = 0; i < SLOT_COUNT; i++) {
        detachIfUsing(mEffects[i], model);
    }
}

// Updates the slots: all of them once one was asked for something, for an enemy without effects those with a check,
// otherwise those that have a check or an effect and are not blocked.
void CCharEffect::update() {
    if (mFlags & FLAG_CHANGED) {
        for (u32 i = 0; i < SLOT_COUNT; i++) {
            updateSlot(i);
        }
    } else if ((mFlags & FLAG_ENEMY) && mSlotBits[0].mActive == 0 && mSlotBits[1].mActive == 0) {
        if (!(mSlotBits[0].mBlocked & (1 << SLOT_ALWAYS))) updateSlot(SLOT_ALWAYS);
        if (!(mSlotBits[0].mBlocked & (1 << SLOT_DAY))) updateSlot(SLOT_DAY);
        if (!(mSlotBits[0].mBlocked & (1 << SLOT_NIGHT))) updateSlot(SLOT_NIGHT);
        if (!(mSlotBits[0].mBlocked & (1 << SLOT_OUT_OF_BATTLE))) updateSlot(SLOT_OUT_OF_BATTLE);
        if (!(mSlotBits[0].mBlocked & (1 << SLOT_IN_BATTLE))) updateSlot(SLOT_IN_BATTLE);
        if (!(mSlotBits[0].mBlocked & (1 << SLOT_NEVER))) updateSlot(SLOT_NEVER);
    } else if ((mFlags & FLAG_ENEMY) || mSlotBits[0].mActive != 0 || mSlotBits[1].mActive != 0) {
        u32 bit = 1;
        for (u32 i = 0; i < 32; i++, bit <<= 1) {
            if (!(mSlotBits[0].mBlocked & bit) && (sSlotCheckFuncs[i] != nullptr || (mSlotBits[0].mActive & bit))) {
                updateSlot(i);
            }
        }
        bit = 1;
        for (u32 i = 32; i < SLOT_COUNT; i++, bit <<= 1) {
            if (!(mSlotBits[1].mBlocked & bit) && (sSlotCheckFuncs[i] != nullptr || (mSlotBits[1].mActive & bit))) {
                updateSlot(i);
            }
        }
    }
}

} // namespace cf

int CharEffAlwaysTrue(cf::CCharEffect* effect) { return 1; }

int CharEffIsDay(cf::CCharEffect* effect) {
    return cf::CfGameManager::getTimeOfDay() != TIME_OF_DAY_NIGHT;
}

int CharEffIsNight(cf::CCharEffect* effect) {
    return cf::CfGameManager::getTimeOfDay() == TIME_OF_DAY_NIGHT;
}

// Whether the character is out of battle; 1 when it is not an actor.
int CharEffIsOutOfBattle(cf::CCharEffect* effect) {
    cf::CfObjectActor* battleObj = effect->mBattleObj;
    if (battleObj != nullptr) {
        return battleObj->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE);
    }
    return 1;
}

// Whether the character is in a battle; 0 when it is not an actor.
int CharEffIsInBattle(cf::CCharEffect* effect) {
    cf::CfObjectActor* battleObj = effect->mBattleObj;
    if (battleObj != nullptr) {
        return battleObj->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE);
    }
    return 0;
}

int CharEffAlwaysFalse(cf::CCharEffect* effect) { return 0; }
