// cf::CActorParamStatusTable accessors (affinity chart records, SP rows).

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

#include "kyoshin/CPcKizunagram.hpp"

static inline CPcKizunaSlotEntry* findRecByIndex(cf::CActorParamStatusTable* obj,
                                               int index) {
    for (int i = 0; i < 66; i++) {
        CPcKizunaSlotEntry* rec = &obj->slots[i / 6].entries[i % 6];
        if (index == rec->mSkill) {
            return rec;
        }
    }
    return NULL;
}

// The end of the chain over mNext.
static inline CPcKizunaSlotEntry* lastOf(CPcKizunaSlotEntry* p) {
    CPcKizunaSlotEntry* n = p->mNext;
    return n != 0 ? n->WalkToLast() : p;
}

// Sum over all entries with this id, 0 when there is none.
s32 cf::CActorParamStatusTable::SumValues(int index) {
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        return 0;
    }

    CPcKizunaSlotEntry* rec;
    if (index >= 0x9E) {
        rec = NULL;
    } else {
        rec = findRecByIndex(this, index);
    }
    if (rec == NULL) {
        return 0;
    }

    CPcKizunaSlotEntry* result = lastOf(rec);
    s32 total = 0;
    do {
        total += result->mVal1;
        result = result->mPrev;
    } while (result != NULL);
    return total;
}

// The end of the chain over mNext.
CPcKizunaSlotEntry* CPcKizunaSlotEntry::WalkToLast() {
    return mNext != 0 ? mNext->WalkToLast() : this;
}

// The highest value over all entries with this id, 0 when there is none.
s32 cf::CActorParamStatusTable::MaxValueC(int index) {
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        return 0;
    }

    CPcKizunaSlotEntry* rec;
    if (index >= 0x9E) {
        rec = NULL;
    } else {
        rec = findRecByIndex(this, index);
    }
    if (rec == NULL) {
        return 0;
    }

    CPcKizunaSlotEntry* result = lastOf(rec);
    s32 best = 0;
    CPcKizunaSlotEntry* node = result;
    do {
        if (best < node->mVal2) {
            best = node->mVal2;
        }
        node = node->mPrev;
    } while (node != NULL);
    return best;
}

// The highest value over all entries with this id, 0 when there is none.
f32 cf::CActorParamStatusTable::MaxValue10(int index) {
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        return 0.0f;
    }

    CPcKizunaSlotEntry* rec;
    if (index >= 0x9E) {
        rec = NULL;
    } else {
        rec = findRecByIndex(this, index);
    }
    if (rec == NULL) {
        return 0.0f;
    }

    CPcKizunaSlotEntry* result = lastOf(rec);
    f32 best = 0.0f;
    CPcKizunaSlotEntry* node = result;
    do {
        if (best < node->mTime) {
            best = node->mTime;
        }
        node = node->mPrev;
    } while (node != NULL);
    return best;
}

// Whether the sum is not 0.
bool cf::CActorParamStatusTable::GetSum(int index, s32* outSum) {
    s32 sum = SumValues(index);
    *outSum = sum;
    return sum != 0;
}

static inline CPcKizunaSlotEntry* deepestOf(CPcKizunaSlotEntry* p) {
    return lastOf(p);
}

// The sum and the highest value; the second is read only when the first is not 0.
bool cf::CActorParamStatusTable::QuerySumFloat(int index, s32* outSum, f32* outFloat) {
    s32 sum;
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        sum = 0;
    } else {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(this, index);
        }
        if (rec == NULL) {
            sum = 0;
        } else {
            CPcKizunaSlotEntry* node = deepestOf(rec);
            sum = 0;
            do {
                sum += node->mVal1;
                node = node->mPrev;
            } while (node != NULL);
        }
    }
    *outSum = sum;
    if (sum == 0) {
        return false;
    }

    f32 best;
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        best = 0.0f;
    } else {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(this, index);
        }
        if (rec == NULL) {
            best = 0.0f;
        } else {
            CPcKizunaSlotEntry* node = deepestOf(rec);
            best = 0.0f;
            do {
                if (best < node->mTime) {
                    best = node->mTime;
                }
                node = node->mPrev;
            } while (node != NULL);
        }
    }
    *outFloat = best;
    return best;
}

// The sum and the highest value; the second is read only when the first is not 0.
bool cf::CActorParamStatusTable::GetSumMax(int index, s32* outSum, s32* outMax) {
    s32 sum;
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        sum = 0;
    } else {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(this, index);
        }
        if (rec == NULL) {
            sum = 0;
        } else {
            CPcKizunaSlotEntry* node = deepestOf(rec);
            sum = 0;
            do {
                sum += node->mVal1;
                node = node->mPrev;
            } while (node != NULL);
        }
    }
    *outSum = sum;
    if (sum == 0) {
        return false;
    }

    s32 max;
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        max = 0;
    } else {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(this, index);
        }
        if (rec == NULL) {
            max = 0;
        } else {
            CPcKizunaSlotEntry* node = deepestOf(rec);
            max = 0;
            do {
                int v = node->mVal2;
                if (max < v) {
                    max = v;
                }
                node = node->mPrev;
            } while (node != NULL);
        }
    }
    *outMax = max;
    return max != 0;
}

// The three values; each is read only when the one before is not 0.
bool cf::CActorParamStatusTable::QuerySumMaxFloat(int index, s32* outSum, s32* outMax,
                                                 f32* outFloat) {
    s32 sum;
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        sum = 0;
    } else {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(this, index);
        }
        if (rec == NULL) {
            sum = 0;
        } else {
            CPcKizunaSlotEntry* node = deepestOf(rec);
            sum = 0;
            do {
                sum += node->mVal1;
                node = node->mPrev;
            } while (node != NULL);
        }
    }
    *outSum = sum;
    if (sum == 0) {
        return false;
    }

    s32 max;
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        max = 0;
    } else {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(this, index);
        }
        if (rec == NULL) {
            max = 0;
        } else {
            CPcKizunaSlotEntry* node = deepestOf(rec);
            max = 0;
            do {
                int v = node->mVal2;
                if (max < v) {
                    max = v;
                }
                node = node->mPrev;
            } while (node != NULL);
        }
    }
    *outMax = max;
    if (max == 0) {
        return false;
    }

    f32 best;
    if (!(idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        best = 0.0f;
    } else {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(this, index);
        }
        if (rec == NULL) {
            best = 0.0f;
        } else {
            CPcKizunaSlotEntry* node = deepestOf(rec);
            best = 0.0f;
            do {
                if (best < node->mTime) {
                    best = node->mTime;
                }
                node = node->mPrev;
            } while (node != NULL);
        }
    }
    *outFloat = best;
    return best;
}

int cf::CActorParamStatusTable::TestBit(u32 index) {
    return (idBits[index >> 5] & (1 << (index & 0x1F))) != 0;
}

// Only after the tutorial about passive skills.
void cf::CActorParamStatusTable::AddRowSp(int index, int value) {
    int locked = isSkillLocked();
    if (locked) {
        return;
    }
    {
        s32* pValue = &mRowSp[index];
        *pValue += value;
        if (*pValue < 0) {
            *pValue = 0;
        } else if (*pValue > 0xF423F) {
            *pValue = 0xF423F;
        }
    }
}

// Set mValues888[index] to value, clamped to [0, 999999].
void cf::CActorParamStatusTable::SetRowSp(int index, int value) {
    s32* pValue = &mRowSp[index];
    *pValue = value;
    if (value < 0) {
        *pValue = 0;
    } else if (value > 0xF423F) {
        *pValue = 0xF423F;
    }
}

void cf::CActorParamStatusTable::addLinkPoints(int delta) {
    s32 value = mLinkPoints + delta;
    mLinkPoints = value;
    if (value < 0) {
        mLinkPoints = 0;
    } else if (value > 0x3e7) {
        mLinkPoints = 0x3e7;
    }
}

void cf::CActorParamStatusTable::setLinkPoints(int value) {
    mLinkPoints = value;
    if (value < 0) {
        mLinkPoints = 0;
    } else if (value > 0x3e7) {
        mLinkPoints = 0x3e7;
    }
}

// The links point into the table itself and are moved with it.
void cf::CActorParamStatusTable::DeepCopy(const CActorParamStatusTable* src) {
    *this = *src;
    s32 delta = (u8*)this - (u8*)src;
    for (int i = 0; i < 11; i++) {
        for (int j = 0; j < 6; j++) {
            CPcKizunaSlotEntry* e = &slots[i].entries[j];
            if (e->mNext != 0) {
                e->mNext = (CPcKizunaSlotEntry*)(delta + (s32)e->mNext);
            }
            if (e->mPrev != 0) {
                e->mPrev = (CPcKizunaSlotEntry*)(delta + (s32)e->mPrev);
            }
        }
    }
}
