// cf::CActorParamStatusTable accessors (affinity chart records, SP rows).

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"

#include "kyoshin/CPcKizunagram.hpp"

// ---------------------------------------------------------------------------
// Shared object layouts for this TU's accessor functions.
// ---------------------------------------------------------------------------

// cf::CActorParamStatusTable (kyoshin/cf/object/CActorParamStatusTable.hpp):
//   +0x870: idBits, one bit per id present in the chart (TestBit)
//   +0x884: counter clamped to [0, 999] (AddCounter884 / SetCounter884)
//   +0x888: per-row SP clamped to [0, 999999] (AddRowSp / SetRowSp)

//   +0x000: 11 slots x 0xC4 (six 0x20-byte CPcKizunaSlotEntry + pad, 66 ids).
//   Entries form two linked chains: the +0x18 child chain (walked to its
//   deepest node via lastOf/deepestOf and CPcKizunaSlotEntry::WalkToLast)
//   and the +0x1C sibling chain (summed/maxed by the accessors).

// Inline helper: MWCC's inliner lowers the in-loop `return rec` to an
// unconditional `b` after the `bne` (branch-over-branch `bne next; b found`),
// which an inline `if (index == rec->field04) break;` loop folds into a single
// `beq found` (see MWCC_CASES btm_acl "bne next; b found").
static inline CPcKizunaSlotEntry* findRecByIndex(cf::CActorParamStatusTable* obj,
                                               int index) {
    for (int i = 0; i < 66; i++) {
        CPcKizunaSlotEntry* rec = &obj->slots[i / 6].entries[i % 6];
        if (index == rec->field04) {
            return rec;
        }
    }
    return NULL;
}

// Deepest node of a record's +0x18 child chain.  CPcKizunaSlotEntry::WalkToLast is
// recursive, so MWCC expands it five levels per inline pass: inlined once
// here (plus the walker's own pre-expansion) it gives retail's 16-level
// unroll in the single accessors below.
static inline CPcKizunaSlotEntry* lastOf(CPcKizunaSlotEntry* p) {
    CPcKizunaSlotEntry* n = p->pField18;
    return n != 0 ? n->WalkToLast() : p;
}

// us-80261c5c - if the ID's bitmap bit is clear return 0; else look
// the ID up in the 66-entry table (signed i/6, i%6 -> row/column), walk the
// entry's +0x18 child chain to its deepest node and return the sum of the
// +0x1C sibling chain's +0x08 values.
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

    // Sum of the +0x1C sibling chain's +0x08 values from the deepest child.
    CPcKizunaSlotEntry* result = lastOf(rec);
    s32 total = 0;
    do {
        total += result->field08;
        result = result->pField1C;
    } while (result != NULL);
    return total;
}

// us-80261eac - walk the +0x18 linked list to its last node.  Retail
// self-expands the recursion five levels, then tail-calls itself; the
// ternary re-reads p->pField18, which gives retail's register rotation.
CPcKizunaSlotEntry* CPcKizunaSlotEntry::WalkToLast() {
    return pField18 != 0 ? pField18->WalkToLast() : this;
}

// us-80261f04 - like SumValues but returns the maximum s16
// +0x0C value along the deepest child's +0x1C sibling chain (or 0 when the
// ID is absent).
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

    // Deepest node of the +0x18 child chain.
    CPcKizunaSlotEntry* result = lastOf(rec);
    // Max of the +0x1C sibling chain's +0x0C halfwords from the deepest
    // child.
    s32 best = 0;
    CPcKizunaSlotEntry* node = result;
    do {
        if (best < node->field0C) {
            best = node->field0C;
        }
        node = node->pField1C;
    } while (node != NULL);
    return best;
}

// us-8026215c - like SumValues but returns the maximum f32
// +0x10 value along the deepest child's +0x1C sibling chain, else the shared
// sdata2 constant (0.0f).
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

    // Deepest node of the +0x18 child chain.
    CPcKizunaSlotEntry* result = lastOf(rec);
    // Max of the +0x1C sibling chain's +0x10 floats from the deepest child.
    f32 best = 0.0f;
    CPcKizunaSlotEntry* node = result;
    do {
        if (best < node->field10) {
            best = node->field10;
        }
        node = node->pField1C;
    } while (node != NULL);
    return best;
}

// us-802623b0 - like SumValues but stores the sum through the
// third argument and returns whether the sum is non-zero.
bool cf::CActorParamStatusTable::GetSum(int index, s32* outSum) {
    s32 sum = SumValues(index);
    *outSum = sum;
    return sum != 0;
}

// Deepest node again, one inline level further out: the dual and triple
// accessors below get retail's 21-level unroll (one more five-level pass
// of the walker) from this extra layer.
static inline CPcKizunaSlotEntry* deepestOf(CPcKizunaSlotEntry* p) {
    return lastOf(p);
}

// us-80262664 - dual accessor.  Stores the +0x08 sum chain total for
// the ID through outSum, and (only when that sum is non-zero) the +0x10
// float max through outFloat; returns whether the float max is non-zero.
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
                sum += node->field08;
                node = node->pField1C;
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
                if (best < node->field10) {
                    best = node->field10;
                }
                node = node->pField1C;
            } while (node != NULL);
        }
    }
    *outFloat = best;
    return best;
}

// us-80262bb8 - dual accessor.
// the ID through out1, and (only when that sum is non-zero) the +0x0C
// halfword max through out2; returns whether the second total is non-zero.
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
                sum += node->field08;
                node = node->pField1C;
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
                int v = node->field0C;
                if (max < v) {
                    max = v;
                }
                node = node->pField1C;
            } while (node != NULL);
        }
    }
    *outMax = max;
    return max != 0;
}

// us-802630fc - triple accessor.  Stores the +0x08 sum chain total
// for the ID through outSum, then (when non-zero) the +0x0C halfword max
// through outMax, then (when non-zero) the +0x10 float max through outFloat;
// returns whether the float max is non-zero.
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
                sum += node->field08;
                node = node->pField1C;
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
                int v = node->field0C;
                if (max < v) {
                    max = v;
                }
                node = node->pField1C;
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
                if (best < node->field10) {
                    best = node->field10;
                }
                node = node->pField1C;
            } while (node != NULL);
        }
    }
    *outFloat = best;
    return best;
}

// us-802638d8 - test bit (index & 0x1F) of bitmap word (index >> 5)
// at +0x870. Returns 0/1.
int cf::CActorParamStatusTable::TestBit(u32 index) {
    return (idBits[index >> 5] & (1 << (index & 0x1F))) != 0;
}

// us-80263904 - gated counter add: when the script flag at slot
// 0x3356 is set, add value to mValues888[index], clamped to [0, 999999].
void cf::CActorParamStatusTable::AddRowSp(int index, int value) {
    // Materializing the negation reproduces retail's cntlzw/srwi idiom.
    s32 gated = !CtrlRemote_TouchBitByArg(0x3356);
    if (gated) {
        return;
    }
    {
        s32* pValue = &data888[index];
        *pValue += value;
        if (*pValue < 0) {
            *pValue = 0;
        } else if (*pValue > 0xF423F) {
            *pValue = 0xF423F;
        }
    }
}

// us-80263990 - set mValues888[index] to value, clamped to [0, 999999].
void cf::CActorParamStatusTable::SetRowSp(int index, int value) {
    s32* pValue = &data888[index];
    *pValue = value;
    if (value < 0) {
        *pValue = 0;
    } else if (value > 0xF423F) {
        *pValue = 0xF423F;
    }
}

// us-802639c8 - add delta to the +0x884 counter, clamped to [0, 999].
void cf::CActorParamStatusTable::AddCounter884(int delta) {
    s32 value = field_0x884 + delta;
    field_0x884 = value;
    if (value < 0) {
        field_0x884 = 0;
    } else if (value > 0x3e7) {
        field_0x884 = 0x3e7;
    }
}

// us-802639f8 - set the +0x884 counter, clamped to [0, 999].
void cf::CActorParamStatusTable::SetCounter884(int value) {
    field_0x884 = value;
    if (value < 0) {
        field_0x884 = 0;
    } else if (value > 0x3e7) {
        field_0x884 = 0x3e7;
    }
}

// us-80263a24 - deep-copy the coop object from src to dst, rebasing
// the internal self-relative pointers by the instance delta.
void cf::CActorParamStatusTable::DeepCopy(const CActorParamStatusTable* src) {
    *this = *src;
    s32 delta = (u8*)this - (u8*)src;
    for (int i = 0; i < 11; i++) {
        for (int j = 0; j < 6; j++) {
            CPcKizunaSlotEntry* e = &slots[i].entries[j];
            if (e->pField18 != 0) {
                e->pField18 = (CPcKizunaSlotEntry*)(delta + (s32)e->pField18);
            }
            if (e->pField1C != 0) {
                e->pField1C = (CPcKizunaSlotEntry*)(delta + (s32)e->pField1C);
            }
        }
    }
}
