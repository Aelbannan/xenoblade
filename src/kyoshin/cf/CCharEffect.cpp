#include "kyoshin/cf/CCharEffect.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/code_802B8A3C.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/util/reslist.hpp"

#include <string.h>

// name-guess: per-slot setChildB59__ value used when a slot's release bit is
// processed (0: kill the effect instead).
static const s8 sReleaseFade[44] = {
    0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 0,
};

// name-guess: per-slot setChildB59__ value used when a loaded slot's effect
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
extern cf::CfObjectModel* sDefaultCfObjectModel;


int CharEffIsTimeNot4(cf::CCharEffect* effect);
int CharEffIsTime4(cf::CCharEffect* effect);
int CharEffGetBattleActorId(cf::CCharEffect* effect);
int CharEffGetActorId803(cf::CCharEffect* effect);

// Per-slot predicate: a non-zero result requests the slot's effect, zero
// releases it. Slots without a predicate are driven by the request/release
// bits alone.
static int (*sSlotCheckFuncs[44])(cf::CCharEffect*) = {
    NULL,
    NULL,
    NULL,
    CharEffAlwaysTrue,
    CharEffIsTimeNot4,
    CharEffIsTime4,
    CharEffGetBattleActorId,
    CharEffGetActorId803,
    NULL,
    CharEffAlwaysFalse,
};

namespace cf {

// Clears the latch flags and the fixed words, then zeroes both 0xB0-byte
// effect-slot arrays (the vptr store comes first, from the compiler).
CCharEffect::CCharEffect() {
    mFlags = 0;
    mManager = NULL;
    mBattleObj = NULL;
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
    if (manager != NULL) {
        u32 a, b, c, d;
        Tok_Unpack(manager->mTarget70, &a, &b, &c, &d);
        if (a == 4 && b == 7 && c == 1 && d >= 1 && d <= 6) {
            mFlags |= 4;
        }
    }
}

// Forwards the point-enable flag to every loaded effect.
void CCharEffect::setPointEnabled(u32 enable) {
    for (u32 i = 0; i < 44; i++) {
        if (mEffects[i] != NULL) {
            mEffects[i]->setPointEnabled(enable);
        }
    }
}

// Detaches every effect (primary slots and the 8 extra ones): the owner link
// is cleared and the effect is flagged for deletion (0x40).
void CCharEffect::detachAllSlots() {
    for (u32 i = 0; i < 44; i++) {
        if (mEffects[i] != NULL) {
            mEffects[i]->mFieldB0 = NULL;
            mEffects[i]->mFlags68 |= 0x40;
            mEffects[i] = NULL;
            mTargets[i] = NULL;
        }
    }
    for (u32 i = 0; i < 8; i++) {
        if (mExtraEffects[i] != NULL) {
            mExtraEffects[i]->mFieldB0 = NULL;
            mExtraEffects[i]->mFlags68 |= 0x40;
            mExtraEffects[i] = NULL;
        }
    }
}

// Called by an effect that is being torn down. Clears its owner link and
// drops it from the slot tables; unless the effect is bound or the slot is
// above 9, the slot is marked blocked.
void CCharEffect::releaseEffect(CfObjectEff* eff) {
    eff->mFieldB0 = NULL;
    for (u32 i = 0; i < 44; i++) {
        if (mEffects[i] == eff) {
            u32 bit = 1u << i;
            u32* blocked = &mSlotBits[0].mBlocked;
            if (i >= 32) {
                bit = 1u << (i - 32);
                blocked = &mSlotBits[1].mBlocked;
            }
            mEffects[i] = NULL;
            mTargets[i] = NULL;
            if (eff->mFieldB4 != 0) return;
            if (i > 9) return;
            *blocked |= bit;
            return;
        }
    }
    for (u32 i = 0; i < 8; i++) {
        if (mExtraEffects[i] == eff) {
            mExtraEffects[i] = NULL;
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
    if (target == NULL) {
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
        if (mEffects[idx] != NULL) {
            mEffects[idx]->mFieldB0 = NULL;
            mEffects[idx]->mFlags68 |= 0x40;
            mEffects[idx] = NULL;
        }
        mTargets[idx] = NULL;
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
        if (mEffects[i] != NULL && mEffects[i]->mChildEff != NULL) {
            mEffects[i]->mChildEff->mColor.a = alpha;
        }
    }
}

// Drops eff from the slot tables without touching it.
void CCharEffect::removeByPtr(CfObjectEff* eff) {
    for (u32 i = 0; i < 44; i++) {
        if (mEffects[i] == eff) {
            mEffects[i] = NULL;
            mTargets[i] = NULL;
            return;
        }
    }
    for (u32 i = 0; i < 8; i++) {
        if (mExtraEffects[i] == eff) {
            mExtraEffects[i] = NULL;
            return;
        }
    }
}

bool CCharEffect::isSlotOccupied(int idx) {
    return mEffects[idx] != NULL;
}

// Binds a freshly loaded effect to the manager. The lock flag comes from the
// apply flags (bit 7) or the manager's param byte list; per-type actions copy
// the model scale or scale the effect by the model radius.
void CCharEffect::applyEffect(CfObjectEff* eff, u32 type, u32 flags) {
    if (mManager->mSubObj98 == NULL) return;

    u32 x = ((flags >> 7) & 1) | hasParamByteVal(&mManager->mTarget[0]->mData, type);
    bool lock = (x != 0);
    if (strstr(mManager->mSubObj98->getName(), "en014911") != NULL && type == 3) {
        lock = 1;
    }

    eff->bindPartnerO_(mManager, NULL);
    eff->setEffLockFg_(lock);

    s8 action = sCharEffTypeAction[type];
    if (action == 1) {
        eff->setChild34Sc_(&mManager->mSubObj98->mScale);
    } else if (action == 2) {
        eff->CfObject_setObjScale(0.25f * mManager->mSubObj98->mBoundRadius);
    }

    eff->setChildF50G_(mManager->mSubObj98->getLeafDist7B0());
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
    if (check != NULL && (!(mFlags & 4) || idx == 3)) {
        if (check(this)) {
            *request |= bit;
        } else {
            *release |= bit;
        }
    }

    if ((*request & bit) && mManager->mTarget[0] != NULL) {
        if (mEffects[idx] != NULL) {
            if (mEffectIds[idx] >= 0 && mLoadedIds[idx] != mEffectIds[idx]) {
                mEffects[idx]->mFieldB0 = NULL;
                mEffects[idx]->mFlags68 |= 0x40;
                mEffects[idx] = NULL;
                mTargets[idx] = NULL;
                mLoadedIds[idx] = -1;
            } else {
                if (!(*active & bit)) {
                    s8 fade = sRestartFade[idx];
                    if (fade > 0) {
                        mEffects[idx]->setChildB59__(fade);
                        *active |= bit;
                    } else {
                        mEffects[idx]->mFieldB0 = NULL;
                        mEffects[idx]->mFlags68 |= 0x40;
                        mEffects[idx] = NULL;
                        mTargets[idx] = NULL;
                        mLoadedIds[idx] = -1;
                    }
                }
                if (mEffects[idx] != NULL && mTargets[idx] != NULL) {
                    mEffects[idx]->setTargetObj_(mTargets[idx]);
                }
            }
        }

        if (mEffects[idx] == NULL) {
            CfObjectEff* eff = getObj(idx, mEffectIds[idx]);
            if (eff != NULL && mEffectIds[idx] >= 0) {
                mLoadedIds[idx] = mEffectIds[idx];
            }
            if (idx <= 9) {
                if (eff == NULL) {
                    *blocked |= bit;
                } else {
                    *blocked &= ~bit;
                }
            }
            *active &= ~bit;
            if (eff != NULL) {
                mEffects[idx] = eff;
                *active |= bit;
                applyEffect(eff, idx, mApplyFlags[idx]);
                eff->setTargetObj_(mTargets[idx]);
                eff->CfObject_pushRefreshValue(mManager->CfObject_getMoveSpeedRate());
                eff->mFieldB0 = reinterpret_cast<IObjectInfo*>(this);
                if (mIntervals[idx] != 0 && eff->mChildEff != NULL) {
                    eff->mChildEff->SetStepIntervals((f32)mIntervals[idx], 1.0f);
                }
                if (idx == 3) {
                    u32 a, b, c, d;
                    Tok_Unpack(mManager->mTarget70, &a, &b, &c, &d);
                    if (a == 4 && b == 20 && c == 2 && d == 1) {
                        CfObjectEne* found = NULL;
                        reslist<CfObject*>::iterator it = CfGameManager::getGimmickList()->begin();
                        for (; it != CfGameManager::getGimmickList()->end(); ++it) {
                            CfObjectEne* ene = getEffOwner__(*it);
                            if (ene != NULL) {
                                Tok_Unpack(ene->mTarget70, &a, &b, &c, &d);
                                if (b == 1 && c == 58) {
                                    found = ene;
                                    break;
                                }
                            }
                        }
                        if (found != NULL) {
                            mTargets[idx] = found;
                            eff->setTargetObj_(found);
                        }
                    }
                }
            }
        }
        *request &= ~bit;
    }

    if (*release & bit) {
        if (mEffects[idx] != NULL && (*active & bit)) {
            s8 fade = sReleaseFade[idx];
            if (fade > 0) {
                mEffects[idx]->mFieldB0 = NULL;
                mEffects[idx]->setChildB59__(fade);
                mEffects[idx] = NULL;
                *active &= ~bit;
            } else {
                *kill |= bit;
            }
        }
        *release &= ~bit;
    }

    if (*kill & bit) {
        if (mEffects[idx] != NULL) {
            mEffects[idx]->mFieldB0 = NULL;
            mEffects[idx]->mFlags68 |= 0x40;
            mEffects[idx] = NULL;
            mTargets[idx] = NULL;
            mLoadedIds[idx] = -1;
            *active &= ~bit;
        }
        *kill &= ~bit;
    }
}

// Detaches every effect whose schedule is positioned by model's effect act.
void CCharEffect::detachBySubId(CScnItemModel* model) {
    IEffectAct* act;
    if (model == NULL) return;
    CfObjectEff** slot = (CfObjectEff**)this;
    for (u32 i = 0; i < 44; i++, slot++) {
        CfObjectEff* eff = slot[1];
        if (eff != NULL) {
            CSchedule* sched = eff->mChildEff;
            if (sched != NULL) {
                act = sched->field_0x14;
                if (act == model->getEffectActOwner()) {
                    slot[1]->mFieldB0 = NULL;
                    slot[1]->mChildEff->field_0x14 = NULL;
                    slot[1]->mFlags68 |= 0x40;
                    slot[1] = NULL;
                }
            }
        }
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
            if (!(mSlotBits[0].mBlocked & bit) && (sSlotCheckFuncs[i] != NULL || (mSlotBits[0].mActive & bit))) {
                updateSlot(i);
            }
        }
        bit = 1;
        for (u32 i = 32; i < 44; i++, bit <<= 1) {
            if (!(mSlotBits[1].mBlocked & bit) && (sSlotCheckFuncs[i] != NULL || (mSlotBits[1].mActive & bit))) {
                updateSlot(i);
            }
        }
    }
}

} // namespace cf

int CharEffAlwaysTrue(cf::CCharEffect* effect) { return 1; }

int CharEffIsTimeNot4(cf::CCharEffect* effect) {
    return cf::CfGameManager::getCurrentSlotIndex() != 4;
}

int CharEffIsTime4(cf::CCharEffect* effect) {
    return cf::CfGameManager::getCurrentSlotIndex() == 4;
}

// Tests status 0x802 of the battle actor's current state (1 without one).
int CharEffGetBattleActorId(cf::CCharEffect* effect) {
    cf::CfObjectActor* battleObj = effect->mBattleObj;
    if (battleObj != NULL) {
        u32 id = *battleObj->CActorState::unk4->getStateData();
        return testActorStatus(battleObj, &id, 0x802);
    }
    return 1;
}

// Tests status 0x803 of the battle actor's current state (0 without one).
int CharEffGetActorId803(cf::CCharEffect* effect) {
    cf::CfObjectActor* battleObj = effect->mBattleObj;
    if (battleObj != NULL) {
        u32 id = *battleObj->CActorState::unk4->getStateData();
        return testActorStatus(battleObj, &id, 0x803);
    }
    return 0;
}

int CharEffAlwaysFalse(cf::CCharEffect* effect) { return 0; }
