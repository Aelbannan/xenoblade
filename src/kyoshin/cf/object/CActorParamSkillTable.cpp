// cf::CActorParamSkillTable accessors (affinity chart records, SP rows).

#include "kyoshin/cf/object/CActorParamSkillTable.hpp"

#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"

static inline CActorSkillEntry* findRecByIndex(cf::CActorParamSkillTable* obj,
                                               int index) {
    for (int i = 0; i < 66; i++) {
        CActorSkillEntry* rec = &obj->slots[i / 6].entries[i % 6];
        if (index == rec->mSkill) {
            return rec;
        }
    }
    return nullptr;
}

// The end of the chain over mNext.
static inline CActorSkillEntry* lastOf(CActorSkillEntry* p) {
    return p->mNext != nullptr ? p->mNext->WalkToLast() : p;
}

// Sum over all entries with this id, 0 when there is none.
s32 cf::CActorParamSkillTable::SumValues(int index) {
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        return 0;
    }

    CActorSkillEntry* rec = index >= 0x9E ? nullptr : findRecByIndex(this, index);
    if (rec == nullptr) {
        return 0;
    }

    CActorSkillEntry* result = lastOf(rec);
    s32 total = 0;
    do {
        total += result->mVal1;
        result = result->mPrev;
    } while (result != nullptr);
    return total;
}

// The end of the chain over mNext.
CActorSkillEntry* CActorSkillEntry::WalkToLast() {
    return mNext != nullptr ? mNext->WalkToLast() : this;
}

// The highest value over all entries with this id, 0 when there is none.
s32 cf::CActorParamSkillTable::MaxVal2(int index) {
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        return 0;
    }

    CActorSkillEntry* rec = index >= 0x9E ? nullptr : findRecByIndex(this, index);
    if (rec == nullptr) {
        return 0;
    }

    CActorSkillEntry* node = lastOf(rec);
    s32 best = 0;
    do {
        if (best < node->mVal2) {
            best = node->mVal2;
        }
        node = node->mPrev;
    } while (node != nullptr);
    return best;
}

// The highest value over all entries with this id, 0 when there is none.
f32 cf::CActorParamSkillTable::MaxTime(int index) {
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        return 0.0f;
    }

    CActorSkillEntry* rec = index >= 0x9E ? nullptr : findRecByIndex(this, index);
    if (rec == nullptr) {
        return 0.0f;
    }

    CActorSkillEntry* node = lastOf(rec);
    f32 best = 0.0f;
    do {
        if (best < node->mTime) {
            best = node->mTime;
        }
        node = node->mPrev;
    } while (node != nullptr);
    return best;
}

// Whether the sum is not 0.
bool cf::CActorParamSkillTable::GetSum(int index, s32* outSum) {
    s32 sum = SumValues(index);
    *outSum = sum;
    return sum != 0;
}

// The sum and the highest value; the second is read only when the first is not 0.
bool cf::CActorParamSkillTable::QuerySumFloat(int index, s32* outSum, f32* outFloat) {
    s32 sum = SumValues(index);
    *outSum = sum;
    if (sum == 0) {
        return false;
    }
    f32 best = MaxTime(index);
    *outFloat = best;
    return best;
}

// The sum and the highest value; the second is read only when the first is not 0.
bool cf::CActorParamSkillTable::GetSumMax(int index, s32* outSum, s32* outMax) {
    s32 sum = SumValues(index);
    *outSum = sum;
    if (sum == 0) {
        return false;
    }
    s32 max = MaxVal2(index);
    *outMax = max;
    return max != 0;
}

// The three values; each is read only when the one before is not 0.
bool cf::CActorParamSkillTable::QuerySumMaxFloat(int index, s32* outSum, s32* outMax,
                                                 f32* outFloat) {
    s32 sum = SumValues(index);
    *outSum = sum;
    if (sum == 0) {
        return false;
    }
    s32 max = MaxVal2(index);
    *outMax = max;
    if (max == 0) {
        return false;
    }
    f32 best = MaxTime(index);
    *outFloat = best;
    return best;
}

int cf::CActorParamSkillTable::TestBit(u32 index) {
    return (idBits[index >> 5] & (1 << (index & 0x1F))) != 0;
}

// Only after the tutorial about passive skills.
void cf::CActorParamSkillTable::AddRowSp(int index, int value) {
    if (isSkillLocked()) {
        return;
    }
    mRowSp[index] += value;
    if (mRowSp[index] < 0) {
        mRowSp[index] = 0;
    } else if (mRowSp[index] > 999999) {
        mRowSp[index] = 999999;
    }
}

// Set mRowSp[index] to value, clamped to [0, 999999].
void cf::CActorParamSkillTable::SetRowSp(int index, int value) {
    mRowSp[index] = value;
    if (value < 0) {
        mRowSp[index] = 0;
    } else if (value > 999999) {
        mRowSp[index] = 999999;
    }
}

void cf::CActorParamSkillTable::addLinkPoints(int delta) {
    mLinkPoints += delta;
    if (mLinkPoints < 0) {
        mLinkPoints = 0;
    } else if (mLinkPoints > 0x3e7) {
        mLinkPoints = 0x3e7;
    }
}

void cf::CActorParamSkillTable::setLinkPoints(int value) {
    mLinkPoints = value;
    if (value < 0) {
        mLinkPoints = 0;
    } else if (value > 0x3e7) {
        mLinkPoints = 0x3e7;
    }
}

// The links point into the table itself and are moved with it.
void cf::CActorParamSkillTable::DeepCopy(const CActorParamSkillTable* src) {
    *this = *src;
    s32 delta = (u8*)this - (u8*)src;
    for (int i = 0; i < 11; i++) {
        for (int j = 0; j < 6; j++) {
            CActorSkillEntry* e = &slots[i].entries[j];
            if (e->mNext != nullptr) {
                e->mNext = (CActorSkillEntry*)(delta + (s32)e->mNext);
            }
            if (e->mPrev != nullptr) {
                e->mPrev = (CActorSkillEntry*)(delta + (s32)e->mPrev);
            }
        }
    }
}
