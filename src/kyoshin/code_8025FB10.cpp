// Auto-scaffolded catalog TU for kyoshin/code_8025FB10
// Replace stubs with high-level C/C++ during decomp.

// Must come before any header that pulls in nw4r/ut (the hub headers do).
#define private public
#define protected public
#include <nw4r/ut/ut_TextWriterBase.h>
#undef private
#undef protected

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CFontLayer.hpp"

#include "monolib/lib/CLibLayout.hpp"
#include <revolution/GX.h>
#include <revolution/MTX.h>

#include "kyoshin/CSysWin.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/code_80296898.hpp"
#include "kyoshin/CPassiveSkill.hpp"
#include "kyoshin/CPcKizunagram.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CTagProcessor.hpp"
namespace nw4r { namespace db { void Panic(const char* file, int line, const char* fmt, ...); } }

namespace {

struct GXCacheTextProjection {
    u8 padding[0x4bc];
    s16 width;
    s16 height;
};

// nw4r pointer validation (CTagProcessor-proven shape): flags declared in
// reverse chain order so volatile GPRs color validRegs2=r4 .. validMem1=r9,
// and masks recompute from the pointer each check so stack locals rematerialize
// via addi from sp (retail) instead of CSE'ing a single address local.
// `hi` is the caller's 0xFF000000 mask (retail r30), shared with compact checks.
#define VALIDATE_NW4R_POINTER_HI(pointer, hi, file, line, message)             \
    {                                                                         \
        /* Forward decl → LIFO select colors validMem1=r9 .. validRegs2=r4   \
         * (matches retail). Assign in reverse so the scheduler emits        \
         * li r4..r9 (retail init order); combined = FULL_MATCH colors+order. */ \
        bool validMem1;                                                        \
        bool validMem2;                                                        \
        bool validIo;                                                          \
        bool validIo2;                                                         \
        bool validRegs;                                                        \
        bool validRegs2;                                                       \
        validRegs2 = true;                                                     \
        validRegs = true;                                                      \
        validIo2 = true;                                                       \
        validIo = true;                                                        \
        validMem2 = true;                                                      \
        validMem1 = true;                                                      \
        if ((hi) != 0x80000000 &&                                              \
            ((u32)(pointer) & 0xFF800000) != 0x81000000) {                     \
            validMem1 = false;                                                 \
        }                                                                      \
        if (!validMem1 && ((u32)(pointer) & 0xF8000000) != 0x90000000) {       \
            validMem2 = false;                                                 \
        }                                                                      \
        if (!validMem2 && (hi) != 0xC0000000) {                                \
            validIo = false;                                                   \
        }                                                                      \
        if (!validIo && ((u32)(pointer) & 0xFF800000) != 0xC1000000) {         \
            validIo2 = false;                                                  \
        }                                                                      \
        if (!validIo2 && ((u32)(pointer) & 0xF8000000) != 0xD0000000) {         \
            validRegs = false;                                                 \
        }                                                                      \
        if (!validRegs && ((u32)(pointer) & 0xFFFFC000) != 0xE0000000) {        \
            validRegs2 = false;                                                \
        }                                                                      \
        if (!validRegs2) {                                                     \
            nw4r::db::Panic(file, line, message, pointer);          \
        }                                                                      \
    }

#define VALIDATE_NW4R_POINTER(pointer, file, line, message)                    \
    {                                                                         \
        u32 hi = (u32)(pointer) & 0xFF000000;                                  \
        VALIDATE_NW4R_POINTER_HI(pointer, hi, file, line, message);            \
    }

extern "C" {

extern void* cacheInstance__9CDeviceGX;
int getAdjustFlag__8CGXCacheFv(void*);
s16* getSubRectPtr__8CGXCacheFv(void*);

// textStateFontLayer / textStateTagProcessor are defined in this TU near
// TextState_Init; they are not imported from another translation unit.

extern char lbl_eu_805377CC[];
extern char lbl_eu_80537798[];
extern char lbl_eu_80537784[];
extern char lbl_eu_80537748[];
extern char lbl_eu_8053785C[];
extern char lbl_eu_80537828[];
extern char lbl_eu_80537818[];
extern char lbl_eu_805377E0[];
extern char lbl_eu_805378A0[];
extern char lbl_eu_8053786C[];
extern char lbl_eu_80537734[];
extern char lbl_eu_80537700[];
extern char lbl_eu_805376EC[];
extern char lbl_eu_805376B8[];
}

#define _NW4R_CONCAT(a, b) a##b
#define NW4R_CONCAT(a, b) _NW4R_CONCAT(a, b)

#define VALIDATE_NW4R_POINTER_COMPACT(pointer, hi, file, line, message)        \
    {                                                                         \
        /* beq past masks when hi matches; nest m90 after m80 check so the   \
         * rlwinm cannot hoist above retail's cmpli/bc (PLAN §17.6 goto). */  \
        bool valid = false;                                                    \
        if ((hi) != 0x80000000) {                                              \
            u32 addr = (u32)(pointer);                                         \
            u32 m80 = addr & 0xFF800000;                                       \
            if (m80 != 0x81000000) {                                           \
                u32 m90 = addr & 0xF8000000;                                   \
                if (!(m90 == 0x90000000 ||                                     \
                      (hi) == 0xC0000000 ||                                    \
                      m80 == 0xC1000000 ||                                     \
                      m90 == 0xD0000000 ||                                     \
                      (addr & 0xFFFFC000) == 0xE0000000)) {                    \
                    goto NW4R_CONCAT(nw4r_compact_check_, __LINE__);           \
                }                                                              \
            }                                                                  \
        }                                                                      \
        valid = true;                                                          \
        NW4R_CONCAT(nw4r_compact_check_, __LINE__):                            \
        if (!valid) {                                                          \
            nw4r::db::Panic(file, line, message, pointer);          \
        }                                                                      \
    }

#define VALIDATE_NW4R_POINTER_FLAG(pointer, region, file, line, message)       \
    VALIDATE_NW4R_POINTER_COMPACT(pointer, region, file, line, message)

typedef nw4r::ut::TextWriterBase<wchar_t> WideTextWriter;

static inline void setTagProcessorChecked(
    WideTextWriter* writer,
    nw4r::ut::TagProcessorBase<wchar_t>* processor,
    u32 writerHi) {
    VALIDATE_NW4R_POINTER_HI(writer, writerHi, lbl_eu_805377CC, 151,
                          lbl_eu_80537798);
    VALIDATE_NW4R_POINTER(processor, lbl_eu_80537784, 152,
                          lbl_eu_80537748);
    writer->SetTagProcessor(processor);
}

static inline void setDrawFlagChecked(WideTextWriter* writer, u32 writerHi,
                                      u32 flag) {
    VALIDATE_NW4R_POINTER_COMPACT(writer, writerHi, lbl_eu_8052DC70, 139,
                          lbl_eu_8052DC3C);
    writer->SetDrawFlag(flag);
}

static inline void setScaleChecked(WideTextWriter* writer, u32 writerHi,
                                   f32 x, f32 y) {
    VALIDATE_NW4R_POINTER_COMPACT(writer, writerHi, lbl_eu_8052DD84, 171,
                          lbl_eu_8052DD50);
    writer->SetScale(x, y);
}

static inline void setCharSpaceChecked(WideTextWriter* writer, u32 writerHi,
                                       f32 space) {
    VALIDATE_NW4R_POINTER_COMPACT(writer, writerHi, lbl_eu_8052DC28, 98,
                          lbl_eu_8052DBF4);
    writer->SetCharSpace(space);
}

static inline void setFontChecked(WideTextWriter* writer, u32 writerHi,
                                  const nw4r::ut::Font* font) {
    VALIDATE_NW4R_POINTER_COMPACT(writer, writerHi, lbl_eu_8053785C, 65,
                          lbl_eu_80537828);
    VALIDATE_NW4R_POINTER(font, lbl_eu_80537818, 66,
                          lbl_eu_805377E0);
    writer->SetFont(*font);
}

static inline void setCursorChecked(WideTextWriter* writer, u32 writerRegion,
                                    f32 x, f32 y, f32 z) {
    VALIDATE_NW4R_POINTER_FLAG(writer, writerRegion, lbl_eu_805378A0, 258,
                          lbl_eu_8053786C);
    writer->SetCursor(x, y, z);
}

static inline void printCheckedInitial(WideTextWriter* writer,
                                      u32 writerRegion,
                                      const wchar_t* text,
                                      u32 textRegion) {
    VALIDATE_NW4R_POINTER_FLAG(writer, writerRegion, lbl_eu_80537734, 256,
                          lbl_eu_80537700);
    VALIDATE_NW4R_POINTER(text, lbl_eu_805376EC, 257,
                          lbl_eu_805376B8);
    writer->Print(text, static_cast<int>(wcslen(text)));
}

static inline void printChecked(WideTextWriter* writer, u32 writerRegion,
                                const wchar_t* text, u32 textRegion) {
    VALIDATE_NW4R_POINTER_FLAG(writer, writerRegion, lbl_eu_80537734, 256,
                          lbl_eu_80537700);
    VALIDATE_NW4R_POINTER_FLAG(text, textRegion, lbl_eu_805376EC, 257,
                          lbl_eu_805376B8);
    writer->Print(text, static_cast<int>(wcslen(text)));
}

} // namespace

// ---------------------------------------------------------------------------
// Shared object layouts for this TU's accessor functions.
// ---------------------------------------------------------------------------

// Object touched by Counter_TestBit / Counter_SetClamped / Counter884_AddClamped:
//   +0x870: u32 bitmap array (32 bits per entry)
//   +0x884: signed counter clamped to [0, 999]
//   +0x888: signed int array clamped to [0, 999999]

// Walk the +0x18 chain to its last node (defined below; called by the
// accessor family after their 16-level unroll). The node is a real
// CPcKizunaSlotEntry from the canonical Kizunagram header.
CPcKizunaSlotEntry* IdTable_WalkToLast(CPcKizunaSlotEntry* p);

// ID-table entry / walk node for the IdTable_SumValues accessor family.  Rows of
// the +0x000 table are 0xC4 bytes (6 entries + 4 pad); each entry is 32
// bytes.  Entries also form two linked chains: +0x18 child chain (walked to
// its deepest node, 16 levels unrolled here then IdTable_WalkToLast) and +0x1C
// sibling chain (summed/maxed by the accessors).

// Entry (0x60) of the IdTable_DeepCopy copy object; six self-relative
// pointers get rebased after the bulk copy. Rows are 0xC4 (two entries +
// pad).
struct CUnkCopyEntry8025FB10 {
    u8 pad_00[0x18];
    u32 mPtr18;
    u32 mPtr1C;
    u8 pad_20[0x38 - 0x20];
    u32 mPtr38;
    u32 mPtr3C;
    u8 pad_40[0x58 - 0x40];
    u32 mPtr58;
    u32 mPtr5C;
};

struct CUnkCopyRow8025FB10 {
    CUnkCopyEntry8025FB10 mEntries[2]; // 0xC0
    u32 mPad;                          // 0xC4
};

struct CUnkCopyBulk8025FB10 {
    CUnkCopyRow8025FB10 mRows[11]; // 0x864
    u8 mPad864[0x8];               // ..0x86C
};

struct CUnkCopyObj8025FB10 {
    CUnkCopyBulk8025FB10 mBulk;
    u32 mField86C;
    u32 mField870;
    u32 mField874;
    u32 mField878;
    u32 mField87C;
    u32 mField880;
    u32 mField884;
    u32 mField888;
    u32 mField88C;
    u32 mField890;
    u32 mField894;
    u32 mField898;
    u32 mField89C;
};


// Object shared by the IdTable_SumValues accessor family:
//   +0x000: 11 groups x 0xC4 (66 ID entries)
//   +0x870: bitmap, one bit per reachable ID

// textStateTextBuffer is defined in this TU near TextState_Init.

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

// us-80261c5c - if the ID's bitmap bit is clear return 0; else look
// the ID up in the 66-entry table (signed i/6, i%6 -> row/column), walk the
// entry's +0x18 child chain to its deepest node (retail unrolls 16 levels
// then delegates the remainder to IdTable_WalkToLast) and return the sum of the
// +0x1C sibling chain's +0x08 values.
s32 IdTable_SumValues(cf::CActorParamStatusTable* obj, int index) {
    if (!(obj->idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        return 0;
    }

    CPcKizunaSlotEntry* rec;
    if (index >= 0x9E) {
        rec = NULL;
    } else {
        rec = findRecByIndex(obj, index);
    }
    if (rec == NULL) {
        return 0;
    }

    // Deepest node of the +0x18 child chain.  Retail unrolls 16 levels,
    // alternating the cursor between `result` and a scratch pointer; each
    // even level keeps its own copy block at the bottom.
    CPcKizunaSlotEntry* result;
    CPcKizunaSlotEntry* t = rec->pField18;
    if (t == 0) goto KR;
    result = t->pField18;
    if (result == 0) goto K2;
    t = result->pField18;
    if (t == 0) goto SUM;
    result = t->pField18;
    if (result == 0) goto K4;
    t = result->pField18;
    if (t == 0) goto SUM;
    result = t->pField18;
    if (result == 0) goto K6;
    t = result->pField18;
    if (t == 0) goto SUM;
    result = t->pField18;
    if (result == 0) goto K8;
    t = result->pField18;
    if (t == 0) goto SUM;
    result = t->pField18;
    if (result == 0) goto K10;
    t = result->pField18;
    if (t == 0) goto SUM;
    result = t->pField18;
    if (result == 0) goto K12;
    t = result->pField18;
    if (t == 0) goto SUM;
    result = t->pField18;
    if (result == 0) goto K14;
    t = result->pField18;
    if (t == 0) goto SUM;
    result = t->pField18;
    if (result == 0) goto K16;
    result = IdTable_WalkToLast(result);
    goto SUM;
K16: result = t; goto SUM;
K14: result = t; goto SUM;
K12: result = t; goto SUM;
K10: result = t; goto SUM;
K8: result = t; goto SUM;
K6: result = t; goto SUM;
K4: result = t; goto SUM;
K2: result = t;
    goto SUM;
KR: result = rec;
SUM:
    // child.
    s32 total = 0;
    do {
        total += result->field08;
        result = result->pField1C;
    } while (result != NULL);
    return total;
}

// us-80261eac - walk the +0x18 linked list to its last node.
// Retail unrolls 5 levels then tail-calls itself. The nested-if shape with
// the n3-return kept flat reproduces retail's register rotation (n1=r4,
// n2=r5, n3=r3, n4=r4, n5=r3) and bottom ret-blocks (MWCC_CASES
// KizunaEntryFindListHead pattern); the fully-flat or fully-nested forms differ.
// extern "C" keeps the self tail-call reloc name verbatim (reloc-site
// gate) - same as KizunaEntryFindListHead in CPcKizunagram.cpp.
CPcKizunaSlotEntry* IdTable_WalkToLast(CPcKizunaSlotEntry* p) {
    CPcKizunaSlotEntry* n1 = p->pField18;
    if (n1 == 0) return p;
    CPcKizunaSlotEntry* n2 = n1->pField18;
    if (n2 != 0) {
        CPcKizunaSlotEntry* n3 = n2->pField18;
        if (n3 != 0) {
            CPcKizunaSlotEntry* n4 = n3->pField18;
            if (n4 == 0) return n3;
            CPcKizunaSlotEntry* n5 = n4->pField18;
            if (n5 != 0) {
                return IdTable_WalkToLast(n5);
            }
            return n4;
        }
        return n2;
    }
    return n1;
}

// us-80261f04 - like IdTable_SumValues but returns the maximum s16
// +0x0C value along the deepest child's +0x1C sibling chain (or 0 when the
// ID is absent).
s32 IdTable_MaxValueC(cf::CActorParamStatusTable* obj, int index) {
    if (!(obj->idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        return 0;
    }

    CPcKizunaSlotEntry* rec;
    if (index >= 0x9E) {
        rec = NULL;
    } else {
        rec = findRecByIndex(obj, index);
    }
    if (rec == NULL) {
        return 0;
    }

    // Deepest node of the +0x18 child chain.  Retail unrolls 16 levels,
    // alternating the cursor between `result` and a scratch pointer; each
    // even level keeps its own copy block at the bottom.
    CPcKizunaSlotEntry* result;
    CPcKizunaSlotEntry* t = rec->pField18;
    if (t == 0) goto SR;
    result = t->pField18;
    if (result == 0) goto S2;
    t = result->pField18;
    if (t == 0) goto SMAX;
    result = t->pField18;
    if (result == 0) goto S4;
    t = result->pField18;
    if (t == 0) goto SMAX;
    result = t->pField18;
    if (result == 0) goto S6;
    t = result->pField18;
    if (t == 0) goto SMAX;
    result = t->pField18;
    if (result == 0) goto S8;
    t = result->pField18;
    if (t == 0) goto SMAX;
    result = t->pField18;
    if (result == 0) goto S10;
    t = result->pField18;
    if (t == 0) goto SMAX;
    result = t->pField18;
    if (result == 0) goto S12;
    t = result->pField18;
    if (t == 0) goto SMAX;
    result = t->pField18;
    if (result == 0) goto S14;
    t = result->pField18;
    if (t == 0) goto SMAX;
    result = t->pField18;
    if (result == 0) goto S16;
    result = IdTable_WalkToLast(result);
    goto SMAX;
S16: result = t; goto SMAX;
S14: result = t; goto SMAX;
S12: result = t; goto SMAX;
S10: result = t; goto SMAX;
S8: result = t; goto SMAX;
S6: result = t; goto SMAX;
S4: result = t; goto SMAX;
S2: result = t;
    goto SMAX;
SR: result = rec;
SMAX:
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

// us-8026215c - like IdTable_SumValues but returns the maximum f32
// +0x10 value along the deepest child's +0x1C sibling chain, else the shared
// sdata2 constant (0.0f).
f32 IdTable_MaxValue10(cf::CActorParamStatusTable* obj, int index) {
    if (!(obj->idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        return 0.0f;
    }

    CPcKizunaSlotEntry* rec;
    if (index >= 0x9E) {
        rec = NULL;
    } else {
        rec = findRecByIndex(obj, index);
    }
    if (rec == NULL) {
        return 0.0f;
    }

    // Deepest node of the +0x18 child chain.  Retail unrolls 16 levels,
    // alternating the cursor between `result` and a scratch pointer; each
    // even level keeps its own copy block at the bottom.
    CPcKizunaSlotEntry* result;
    CPcKizunaSlotEntry* t = rec->pField18;
    if (t == 0) goto MR;
    result = t->pField18;
    if (result == 0) goto M2;
    t = result->pField18;
    if (t == 0) goto MMAX;
    result = t->pField18;
    if (result == 0) goto M4;
    t = result->pField18;
    if (t == 0) goto MMAX;
    result = t->pField18;
    if (result == 0) goto M6;
    t = result->pField18;
    if (t == 0) goto MMAX;
    result = t->pField18;
    if (result == 0) goto M8;
    t = result->pField18;
    if (t == 0) goto MMAX;
    result = t->pField18;
    if (result == 0) goto M10;
    t = result->pField18;
    if (t == 0) goto MMAX;
    result = t->pField18;
    if (result == 0) goto M12;
    t = result->pField18;
    if (t == 0) goto MMAX;
    result = t->pField18;
    if (result == 0) goto M14;
    t = result->pField18;
    if (t == 0) goto MMAX;
    result = t->pField18;
    if (result == 0) goto M16;
    result = IdTable_WalkToLast(result);
    goto MMAX;
M16: result = t; goto MMAX;
M14: result = t; goto MMAX;
M12: result = t; goto MMAX;
M10: result = t; goto MMAX;
M8: result = t; goto MMAX;
M6: result = t; goto MMAX;
M4: result = t; goto MMAX;
M2: result = t;
    goto MMAX;
MR: result = rec;
MMAX:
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

// us-802623b0 - like IdTable_SumValues but stores the sum through the
// third argument and returns whether the sum is non-zero.
extern "C" bool IdTable_GetSum(cf::CActorParamStatusTable* obj, int index, s32* outSum) {
    s32 sum = 0;
    if (obj->idBits[(u32)index >> 5] & (1 << (index & 0x1F))) {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(obj, index);
        }
        if (rec != NULL) {
            // Deepest node of the +0x18 child chain.  Retail unrolls 10
            // pointer pairs; odd-level nulls copy at the bottom, even-level
            // nulls fall straight through, and deep walks delegate to
            // IdTable_WalkToLast with the odd-level cursor.
            CPcKizunaSlotEntry* result;
            CPcKizunaSlotEntry* a = rec->pField18;
            if (a == 0) goto PR;
            CPcKizunaSlotEntry* b = a->pField18;
            if (b == 0) goto PSUM;
            a = b->pField18;
            if (a == 0) goto P3;
            b = a->pField18;
            if (b == 0) goto PSUM;
            a = b->pField18;
            if (a == 0) goto P5;
            b = a->pField18;
            if (b == 0) goto PSUM;
            a = b->pField18;
            if (a == 0) goto P7;
            b = a->pField18;
            if (b == 0) goto PSUM;
            a = b->pField18;
            if (a == 0) goto P9;
            b = a->pField18;
            if (b == 0) goto PSUM;
            a = b->pField18;
            if (a == 0) goto P11;
            b = a->pField18;
            if (b == 0) goto PSUM;
            a = b->pField18;
            if (a == 0) goto P13;
            b = a->pField18;
            if (b == 0) goto PSUM;
            a = b->pField18;
            if (a == 0) goto P15;
            b = a->pField18;
            if (b == 0) goto PSUM;
            a = b->pField18;
            if (a == 0) goto P17;
            b = a->pField18;
            if (b == 0) goto PSUM;
            a = b->pField18;
            if (a == 0) goto P19;
            b = a->pField18;
            if (b == 0) goto PSUM;
            result =
                IdTable_WalkToLast(a);
            goto PSUM;
        P19: result = b; goto PSUM;
        P17: result = b; goto PSUM;
        P15: result = b; goto PSUM;
        P13: result = b; goto PSUM;
        P11: result = b; goto PSUM;
        P9: result = b; goto PSUM;
        P7: result = b; goto PSUM;
        P5: result = b; goto PSUM;
        P3: result = b;
            goto PSUM;
        PR: result = rec;
        PSUM:
            // Sum of the +0x1C sibling chain's +0x08 values from the
            // deepest child.
            sum = 0;
            CPcKizunaSlotEntry* node = result;
            do {
                sum += node->field08;
                node = node->pField1C;
            } while (node != NULL);
        }
    }
    *outSum = sum;
    return sum != 0;
}

// us-80262664 - dual accessor.  Stores the +0x08 sum chain total for
// the ID through outSum, and (only when that sum is non-zero) the +0x10
// float max through outFloat; returns whether the float max is non-zero.
extern "C" bool IdTable_QuerySumFloat(cf::CActorParamStatusTable* obj, int index, s32* outSum, f32* outFloat) {
    s32 sum;
    if (!(obj->idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        sum = 0;
        goto SUMSTORE;
    }

    CPcKizunaSlotEntry* rec;
    if (index >= 0x9E) {
        rec = NULL;
    } else {
        rec = findRecByIndex(obj, index);
    }
    if (rec == NULL) {
        sum = 0;
        goto SUMSTORE;
    }

    // Deepest node of the +0x18 child chain (21 unrolled levels, then
    // IdTable_WalkToLast).  Odd levels reuse `result` so even-level null paths
    // need no copy (direct to the sum loop); odd-level nulls (result =
    // even node) land in bottom blocks, mirroring retail's rotation.
    CPcKizunaSlotEntry* result;
    CPcKizunaSlotEntry* n2;
    CPcKizunaSlotEntry* n4;
    CPcKizunaSlotEntry* n6;
    CPcKizunaSlotEntry* n8;
    CPcKizunaSlotEntry* n10;
    CPcKizunaSlotEntry* n12;
    CPcKizunaSlotEntry* n14;
    CPcKizunaSlotEntry* n16;
    CPcKizunaSlotEntry* n18;
    CPcKizunaSlotEntry* n20;
    result = rec->pField18;
    if (result == 0) goto D01;
    n2 = result->pField18;
    if (n2 == 0) goto DSUM;
    result = n2->pField18;
    if (result == 0) goto D03;
    n4 = result->pField18;
    if (n4 == 0) goto DSUM;
    result = n4->pField18;
    if (result == 0) goto D05;
    n6 = result->pField18;
    if (n6 == 0) goto DSUM;
    result = n6->pField18;
    if (result == 0) goto D07;
    n8 = result->pField18;
    if (n8 == 0) goto DSUM;
    result = n8->pField18;
    if (result == 0) goto D09;
    n10 = result->pField18;
    if (n10 == 0) goto DSUM;
    result = n10->pField18;
    if (result == 0) goto D11;
    n12 = result->pField18;
    if (n12 == 0) goto DSUM;
    result = n12->pField18;
    if (result == 0) goto D13;
    n14 = result->pField18;
    if (n14 == 0) goto DSUM;
    result = n14->pField18;
    if (result == 0) goto D15;
    n16 = result->pField18;
    if (n16 == 0) goto DSUM;
    result = n16->pField18;
    if (result == 0) goto D17;
    n18 = result->pField18;
    if (n18 == 0) goto DSUM;
    result = n18->pField18;
    if (result == 0) goto D19;
    n20 = result->pField18;
    if (n20 == 0) goto DSUM;
    result = n20->pField18;
    if (result == 0) goto D21;
    result = IdTable_WalkToLast(result);
    goto DSUM;
D21: result = n20; goto DSUM;
D19: result = n18; goto DSUM;
D17: result = n16; goto DSUM;
D15: result = n14; goto DSUM;
D13: result = n12; goto DSUM;
D11: result = n10; goto DSUM;
D09: result = n8; goto DSUM;
D07: result = n6; goto DSUM;
D05: result = n4; goto DSUM;
D03: result = n2; goto DSUM;
D01: result = rec; goto DSUM;
DSUM:
    // Sum of the +0x1C sibling chain's +0x08 values from the deepest child.
    sum = 0;
    CPcKizunaSlotEntry* node = result;
    do {
        sum += node->field08;
        node = node->pField1C;
    } while (node != NULL);

SUMSTORE:
    *outSum = sum;
    if (sum == 0) {
        return false;
    }

    // Second pass: +0x10 float max, stored through outFloat.
    f32 best;
    if (!(obj->idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        best = 0.0f;
        goto FSTORE;
    }

    CPcKizunaSlotEntry* recF;
    if (index >= 0x9E) {
        recF = NULL;
    } else {
        recF = findRecByIndex(obj, index);
    }
    if (recF == NULL) {
        best = 0.0f;
        goto FSTORE;
    }

    // Deepest node of the +0x18 child chain; same shape as above.
    CPcKizunaSlotEntry* resultF;
    CPcKizunaSlotEntry* f2;
    CPcKizunaSlotEntry* f4;
    CPcKizunaSlotEntry* f6;
    CPcKizunaSlotEntry* f8;
    CPcKizunaSlotEntry* f10;
    CPcKizunaSlotEntry* f12;
    CPcKizunaSlotEntry* f14;
    CPcKizunaSlotEntry* f16;
    CPcKizunaSlotEntry* f18;
    CPcKizunaSlotEntry* f20;
    resultF = recF->pField18;
    if (resultF == 0) goto E01;
    f2 = resultF->pField18;
    if (f2 == 0) goto EMAX;
    resultF = f2->pField18;
    if (resultF == 0) goto E03;
    f4 = resultF->pField18;
    if (f4 == 0) goto EMAX;
    resultF = f4->pField18;
    if (resultF == 0) goto E05;
    f6 = resultF->pField18;
    if (f6 == 0) goto EMAX;
    resultF = f6->pField18;
    if (resultF == 0) goto E07;
    f8 = resultF->pField18;
    if (f8 == 0) goto EMAX;
    resultF = f8->pField18;
    if (resultF == 0) goto E09;
    f10 = resultF->pField18;
    if (f10 == 0) goto EMAX;
    resultF = f10->pField18;
    if (resultF == 0) goto E11;
    f12 = resultF->pField18;
    if (f12 == 0) goto EMAX;
    resultF = f12->pField18;
    if (resultF == 0) goto E13;
    f14 = resultF->pField18;
    if (f14 == 0) goto EMAX;
    resultF = f14->pField18;
    if (resultF == 0) goto E15;
    f16 = resultF->pField18;
    if (f16 == 0) goto EMAX;
    resultF = f16->pField18;
    if (resultF == 0) goto E17;
    f18 = resultF->pField18;
    if (f18 == 0) goto EMAX;
    resultF = f18->pField18;
    if (resultF == 0) goto E19;
    f20 = resultF->pField18;
    if (f20 == 0) goto EMAX;
    resultF = f20->pField18;
    if (resultF == 0) goto E21;
    resultF = IdTable_WalkToLast(resultF);
    goto EMAX;
E21: resultF = f20; goto EMAX;
E19: resultF = f18; goto EMAX;
E17: resultF = f16; goto EMAX;
E15: resultF = f14; goto EMAX;
E13: resultF = f12; goto EMAX;
E11: resultF = f10; goto EMAX;
E09: resultF = f8; goto EMAX;
E07: resultF = f6; goto EMAX;
E05: resultF = f4; goto EMAX;
E03: resultF = f2; goto EMAX;
E01: resultF = recF; goto EMAX;
EMAX:
    // Max of the +0x1C sibling chain's +0x10 floats from the deepest child.
    best = 0.0f;
    CPcKizunaSlotEntry* nodeF = resultF;
    do {
        if (best < nodeF->field10) {
            best = nodeF->field10;
        }
        nodeF = nodeF->pField1C;
    } while (nodeF != NULL);

FSTORE:
    *outFloat = best;
    return best;
}

// us-80262bb8 - dual accessor.
// the ID through out1, and (only when that sum is non-zero) the +0x0C
// halfword max through out2; returns whether the second total is non-zero.
extern "C" bool IdTable_GetSumMax(cf::CActorParamStatusTable* obj, int index, s32* outSum, s32* outMax) {
    s32 sum = 0;
    if (obj->idBits[(u32)index >> 5] & (1 << (index & 0x1F))) {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(obj, index);
        }
        if (rec != NULL) {
            // Deepest node of the +0x18 child chain.  Retail unrolls 8
            // pointer pairs; odd-level nulls copy at the bottom, even-level
            // nulls fall straight through.
            CPcKizunaSlotEntry* result;
            CPcKizunaSlotEntry* a = rec->pField18;
            if (a == 0) goto AR;
            CPcKizunaSlotEntry* b = a->pField18;
            if (b == 0) goto ASUM;
            a = b->pField18;
            if (a == 0) goto A3;
            b = a->pField18;
            if (b == 0) goto ASUM;
            a = b->pField18;
            if (a == 0) goto A5;
            b = a->pField18;
            if (b == 0) goto ASUM;
            a = b->pField18;
            if (a == 0) goto A7;
            b = a->pField18;
            if (b == 0) goto ASUM;
            a = b->pField18;
            if (a == 0) goto A9;
            b = a->pField18;
            if (b == 0) goto ASUM;
            a = b->pField18;
            if (a == 0) goto A11;
            b = a->pField18;
            if (b == 0) goto ASUM;
            a = b->pField18;
            if (a == 0) goto A13;
            b = a->pField18;
            if (b == 0) goto ASUM;
            a = b->pField18;
            if (a == 0) goto A15;
            b = a->pField18;
            if (b == 0) goto ASUM;
            result =
                IdTable_WalkToLast(a);
            goto ASUM;
        A15: result = b; goto ASUM;
        A13: result = b; goto ASUM;
        A11: result = b; goto ASUM;
        A9: result = b; goto ASUM;
        A7: result = b; goto ASUM;
        A5: result = b; goto ASUM;
        A3: result = b;
            goto ASUM;
        AR: result = rec;
        ASUM:
            // Sum of the +0x1C sibling chain's +0x08 values from the
            // deepest child.
            sum = 0;
            CPcKizunaSlotEntry* node = result;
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

    // Second pass: +0x0C halfword max, stored through outMax.
    s32 max = 0;
    if (obj->idBits[(u32)index >> 5] & (1 << (index & 0x1F))) {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(obj, index);
        }
        if (rec != NULL) {
            // Deepest node of the +0x18 child chain; 10 pointer pairs, same
            // shape as the sum pass above.
            CPcKizunaSlotEntry* result;
            CPcKizunaSlotEntry* a = rec->pField18;
            if (a == 0) goto BR;
            CPcKizunaSlotEntry* b = a->pField18;
            if (b == 0) goto BMAX;
            a = b->pField18;
            if (a == 0) goto B3;
            b = a->pField18;
            if (b == 0) goto BMAX;
            a = b->pField18;
            if (a == 0) goto B5;
            b = a->pField18;
            if (b == 0) goto BMAX;
            a = b->pField18;
            if (a == 0) goto B7;
            b = a->pField18;
            if (b == 0) goto BMAX;
            a = b->pField18;
            if (a == 0) goto B9;
            b = a->pField18;
            if (b == 0) goto BMAX;
            a = b->pField18;
            if (a == 0) goto B11;
            b = a->pField18;
            if (b == 0) goto BMAX;
            a = b->pField18;
            if (a == 0) goto B13;
            b = a->pField18;
            if (b == 0) goto BMAX;
            a = b->pField18;
            if (a == 0) goto B15;
            b = a->pField18;
            if (b == 0) goto BMAX;
            a = b->pField18;
            if (a == 0) goto B17;
            b = a->pField18;
            if (b == 0) goto BMAX;
            a = b->pField18;
            if (a == 0) goto B19;
            b = a->pField18;
            if (b == 0) goto BMAX;
            a = b->pField18;
            if (a == 0) goto B21;
            b = a->pField18;
            if (b == 0) goto BMAX;
            result =
                IdTable_WalkToLast(a);
            goto BMAX;
        B21: result = b; goto BMAX;
        B19: result = b; goto BMAX;
        B17: result = b; goto BMAX;
        B15: result = b; goto BMAX;
        B13: result = b; goto BMAX;
        B11: result = b; goto BMAX;
        B9: result = b; goto BMAX;
        B7: result = b; goto BMAX;
        B5: result = b; goto BMAX;
        B3: result = b;
            goto BMAX;
        BR: result = rec;
        BMAX:
            // Max of the +0x1C sibling chain's +0x0C halfwords.
            max = 0;
            CPcKizunaSlotEntry* node = result;
            do {
                if (max < node->field0C) {
                    max = node->field0C;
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
extern "C" bool IdTable_QuerySumMaxFloat(cf::CActorParamStatusTable* obj, int index, s32* outSum, s32* outMax,
                   f32* outFloat) {
    s32 sum;
    s32 max;
    if (!(obj->idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        sum = 0;
        goto SUMSTORE;
    }

    CPcKizunaSlotEntry* rec;
    if (index >= 0x9E) {
        rec = NULL;
    } else {
        rec = findRecByIndex(obj, index);
    }
    if (rec == NULL) {
        sum = 0;
        goto SUMSTORE;
    }

    // Deepest node of the +0x18 child chain (21 unrolled levels, then
    // IdTable_WalkToLast).  Odd levels reuse `result` so even-level null paths
    // need no copy (direct to the sum loop); odd-level nulls (result =
    // even node) land in bottom blocks, mirroring retail's rotation.
    CPcKizunaSlotEntry* result;
    CPcKizunaSlotEntry* s2;
    CPcKizunaSlotEntry* s4;
    CPcKizunaSlotEntry* s6;
    CPcKizunaSlotEntry* s8;
    CPcKizunaSlotEntry* s10;
    CPcKizunaSlotEntry* s12;
    CPcKizunaSlotEntry* s14;
    CPcKizunaSlotEntry* s16;
    CPcKizunaSlotEntry* s18;
    CPcKizunaSlotEntry* s20;
    result = rec->pField18;
    if (result == 0) goto SS01;
    s2 = result->pField18;
    if (s2 == 0) goto SSUM;
    result = s2->pField18;
    if (result == 0) goto SS03;
    s4 = result->pField18;
    if (s4 == 0) goto SSUM;
    result = s4->pField18;
    if (result == 0) goto SS05;
    s6 = result->pField18;
    if (s6 == 0) goto SSUM;
    result = s6->pField18;
    if (result == 0) goto SS07;
    s8 = result->pField18;
    if (s8 == 0) goto SSUM;
    result = s8->pField18;
    if (result == 0) goto SS09;
    s10 = result->pField18;
    if (s10 == 0) goto SSUM;
    result = s10->pField18;
    if (result == 0) goto SS11;
    s12 = result->pField18;
    if (s12 == 0) goto SSUM;
    result = s12->pField18;
    if (result == 0) goto SS13;
    s14 = result->pField18;
    if (s14 == 0) goto SSUM;
    result = s14->pField18;
    if (result == 0) goto SS15;
    s16 = result->pField18;
    if (s16 == 0) goto SSUM;
    result = s16->pField18;
    if (result == 0) goto SS17;
    s18 = result->pField18;
    if (s18 == 0) goto SSUM;
    result = s18->pField18;
    if (result == 0) goto SS19;
    s20 = result->pField18;
    if (s20 == 0) goto SSUM;
    result = s20->pField18;
    if (result == 0) goto SS21;
    result = IdTable_WalkToLast(result);
    goto SSUM;
SS21: result = s20; goto SSUM;
SS19: result = s18; goto SSUM;
SS17: result = s16; goto SSUM;
SS15: result = s14; goto SSUM;
SS13: result = s12; goto SSUM;
SS11: result = s10; goto SSUM;
SS09: result = s8; goto SSUM;
SS07: result = s6; goto SSUM;
SS05: result = s4; goto SSUM;
SS03: result = s2; goto SSUM;
SS01: result = rec; goto SSUM;
SSUM:
    // Sum of the +0x1C sibling chain's +0x08 values from the deepest child.
    sum = 0;
    CPcKizunaSlotEntry* node = result;
    do {
        sum += node->field08;
        node = node->pField1C;
    } while (node != NULL);

SUMSTORE:
    *outSum = sum;
    if (sum == 0) {
        return false;
    }

    // Second pass: +0x0C halfword max, stored through outMax.
    if (!(obj->idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        max = 0;
        goto MAXSTORE;
    }

    CPcKizunaSlotEntry* recM;
    if (index >= 0x9E) {
        recM = NULL;
    } else {
        recM = findRecByIndex(obj, index);
    }
    if (recM == NULL) {
        max = 0;
        goto MAXSTORE;
    }

    // Deepest node of the +0x18 child chain; same shape as above.
    CPcKizunaSlotEntry* resultM;
    CPcKizunaSlotEntry* m2;
    CPcKizunaSlotEntry* m4;
    CPcKizunaSlotEntry* m6;
    CPcKizunaSlotEntry* m8;
    CPcKizunaSlotEntry* m10;
    CPcKizunaSlotEntry* m12;
    CPcKizunaSlotEntry* m14;
    CPcKizunaSlotEntry* m16;
    CPcKizunaSlotEntry* m18;
    CPcKizunaSlotEntry* m20;
    resultM = recM->pField18;
    if (resultM == 0) goto MM01;
    m2 = resultM->pField18;
    if (m2 == 0) goto MMAX;
    resultM = m2->pField18;
    if (resultM == 0) goto MM03;
    m4 = resultM->pField18;
    if (m4 == 0) goto MMAX;
    resultM = m4->pField18;
    if (resultM == 0) goto MM05;
    m6 = resultM->pField18;
    if (m6 == 0) goto MMAX;
    resultM = m6->pField18;
    if (resultM == 0) goto MM07;
    m8 = resultM->pField18;
    if (m8 == 0) goto MMAX;
    resultM = m8->pField18;
    if (resultM == 0) goto MM09;
    m10 = resultM->pField18;
    if (m10 == 0) goto MMAX;
    resultM = m10->pField18;
    if (resultM == 0) goto MM11;
    m12 = resultM->pField18;
    if (m12 == 0) goto MMAX;
    resultM = m12->pField18;
    if (resultM == 0) goto MM13;
    m14 = resultM->pField18;
    if (m14 == 0) goto MMAX;
    resultM = m14->pField18;
    if (resultM == 0) goto MM15;
    m16 = resultM->pField18;
    if (m16 == 0) goto MMAX;
    resultM = m16->pField18;
    if (resultM == 0) goto MM17;
    m18 = resultM->pField18;
    if (m18 == 0) goto MMAX;
    resultM = m18->pField18;
    if (resultM == 0) goto MM19;
    m20 = resultM->pField18;
    if (m20 == 0) goto MMAX;
    resultM = m20->pField18;
    if (resultM == 0) goto MM21;
    resultM = IdTable_WalkToLast(resultM);
    goto MMAX;
MM21: resultM = m20; goto MMAX;
MM19: resultM = m18; goto MMAX;
MM17: resultM = m16; goto MMAX;
MM15: resultM = m14; goto MMAX;
MM13: resultM = m12; goto MMAX;
MM11: resultM = m10; goto MMAX;
MM09: resultM = m8; goto MMAX;
MM07: resultM = m6; goto MMAX;
MM05: resultM = m4; goto MMAX;
MM03: resultM = m2; goto MMAX;
MM01: resultM = recM; goto MMAX;
MMAX:
    // Max of the +0x1C sibling chain's +0x0C halfwords.
    max = 0;
    CPcKizunaSlotEntry* nodeM = resultM;
    do {
        int v = nodeM->field0C;
        if (max < v) {
            max = v;
        }
        nodeM = nodeM->pField1C;
    } while (nodeM != NULL);

MAXSTORE:
    *outMax = max;
    if (max == 0) {
        return false;
    }

    // Third pass: +0x10 float max, stored through outFloat.
    f32 best;
    if (!(obj->idBits[(u32)index >> 5] & (1 << (index & 0x1F)))) {
        best = 0.0f;
        goto FSTORE;
    }

    CPcKizunaSlotEntry* recF;
    if (index >= 0x9E) {
        recF = NULL;
    } else {
        recF = findRecByIndex(obj, index);
    }
    if (recF == NULL) {
        best = 0.0f;
        goto FSTORE;
    }

    // Deepest node of the +0x18 child chain; same shape as above.
    CPcKizunaSlotEntry* resultF;
    CPcKizunaSlotEntry* g2;
    CPcKizunaSlotEntry* g4;
    CPcKizunaSlotEntry* g6;
    CPcKizunaSlotEntry* g8;
    CPcKizunaSlotEntry* g10;
    CPcKizunaSlotEntry* g12;
    CPcKizunaSlotEntry* g14;
    CPcKizunaSlotEntry* g16;
    CPcKizunaSlotEntry* g18;
    CPcKizunaSlotEntry* g20;
    resultF = recF->pField18;
    if (resultF == 0) goto GG01;
    g2 = resultF->pField18;
    if (g2 == 0) goto GMAX;
    resultF = g2->pField18;
    if (resultF == 0) goto GG03;
    g4 = resultF->pField18;
    if (g4 == 0) goto GMAX;
    resultF = g4->pField18;
    if (resultF == 0) goto GG05;
    g6 = resultF->pField18;
    if (g6 == 0) goto GMAX;
    resultF = g6->pField18;
    if (resultF == 0) goto GG07;
    g8 = resultF->pField18;
    if (g8 == 0) goto GMAX;
    resultF = g8->pField18;
    if (resultF == 0) goto GG09;
    g10 = resultF->pField18;
    if (g10 == 0) goto GMAX;
    resultF = g10->pField18;
    if (resultF == 0) goto GG11;
    g12 = resultF->pField18;
    if (g12 == 0) goto GMAX;
    resultF = g12->pField18;
    if (resultF == 0) goto GG13;
    g14 = resultF->pField18;
    if (g14 == 0) goto GMAX;
    resultF = g14->pField18;
    if (resultF == 0) goto GG15;
    g16 = resultF->pField18;
    if (g16 == 0) goto GMAX;
    resultF = g16->pField18;
    if (resultF == 0) goto GG17;
    g18 = resultF->pField18;
    if (g18 == 0) goto GMAX;
    resultF = g18->pField18;
    if (resultF == 0) goto GG19;
    g20 = resultF->pField18;
    if (g20 == 0) goto GMAX;
    resultF = g20->pField18;
    if (resultF == 0) goto GG21;
    resultF = IdTable_WalkToLast(resultF);
    goto GMAX;
GG21: resultF = g20; goto GMAX;
GG19: resultF = g18; goto GMAX;
GG17: resultF = g16; goto GMAX;
GG15: resultF = g14; goto GMAX;
GG13: resultF = g12; goto GMAX;
GG11: resultF = g10; goto GMAX;
GG09: resultF = g8; goto GMAX;
GG07: resultF = g6; goto GMAX;
GG05: resultF = g4; goto GMAX;
GG03: resultF = g2; goto GMAX;
GG01: resultF = recF; goto GMAX;
GMAX:
    // Max of the +0x1C sibling chain's +0x10 floats from the deepest child.
    best = 0.0f;
    CPcKizunaSlotEntry* nodeF = resultF;
    do {
        if (best < nodeF->field10) {
            best = nodeF->field10;
        }
        nodeF = nodeF->pField1C;
    } while (nodeF != NULL);

FSTORE:
    *outFloat = best;
    return best;
}

// us-802638d8 - test bit (index & 0x1F) of bitmap word (index >> 5)
// at +0x870. Returns 0/1.
int Counter_TestBit(cf::CActorParamStatusTable* obj, u32 index) {
    return (obj->idBits[index >> 5] & (1 << (index & 0x1F))) != 0;
}

// us-80263904 - gated counter add: when the script flag at slot
// 0x3356 is set, add value to mValues888[index], clamped to [0, 999999].
void Counter_AddClamped(cf::CActorParamStatusTable* obj, int index, int value) {
    // Materializing the negation reproduces retail's cntlzw/srwi idiom.
    s32 gated = !CtrlRemote_TouchBitByArg(0x3356);
    if (gated) {
        return;
    }
    {
        s32* pValue = &obj->data888[index];
        *pValue += value;
        if (*pValue < 0) {
            *pValue = 0;
        } else if (*pValue > 0xF423F) {
            *pValue = 0xF423F;
        }
    }
}

// us-80263990 - set mValues888[index] to value, clamped to [0, 999999].
void Counter_SetClamped(cf::CActorParamStatusTable* obj, int index, int value) {
    s32* pValue = &obj->data888[index];
    *pValue = value;
    if (value < 0) {
        *pValue = 0;
    } else if (value > 0xF423F) {
        *pValue = 0xF423F;
    }
}

// us-802639c8 - add delta to the +0x884 counter, clamped to [0, 999].
void Counter884_AddClamped(cf::CActorParamStatusTable* obj, int delta) {
    s32 value = obj->field_0x884 + delta;
    obj->field_0x884 = value;
    if (value < 0) {
        obj->field_0x884 = 0;
    } else if (value > 0x3e7) {
        obj->field_0x884 = 0x3e7;
    }
}

void Counter884_SetClamped(u8* obj, int value) {
    int* field = (int*)(obj + 0x884);
    *field = value;
    if (value < 0) *field = 0;
    else if (value > 0x3e7) *field = 0x3e7;
}

// us-80263a24 - deep-copy the coop object from src to dst, rebasing
// the internal self-relative pointers by the instance delta.
extern "C" void IdTable_DeepCopy(CUnkCopyObj8025FB10* dst, CUnkCopyObj8025FB10* src) {
    dst->mBulk = src->mBulk;
    s32 delta = (u8*)dst - (u8*)src;
    dst->mField86C = src->mField86C;
    dst->mField870 = src->mField870;
    dst->mField874 = src->mField874;
    dst->mField878 = src->mField878;
    dst->mField87C = src->mField87C;
    dst->mField880 = src->mField880;
    dst->mField884 = src->mField884;
    dst->mField888 = src->mField888;
    dst->mField88C = src->mField88C;
    dst->mField890 = src->mField890;
    dst->mField894 = src->mField894;
    dst->mField898 = src->mField898;
    dst->mField89C = src->mField89C;
    for (int r = 0; r < 11; r++) {
        CUnkCopyEntry8025FB10* e = dst->mBulk.mRows[r].mEntries;
        for (int i = 0; i < 2; i++, e++) {
            if (e->mPtr18 != 0) e->mPtr18 += delta;
            if (e->mPtr1C != 0) e->mPtr1C += delta;
            if (e->mPtr38 != 0) e->mPtr38 += delta;
            if (e->mPtr3C != 0) e->mPtr3C += delta;
            if (e->mPtr58 != 0) e->mPtr58 += delta;
            if (e->mPtr5C != 0) e->mPtr5C += delta;
        }
    }
}

// us-80263b68 - init the shared text globals and allocate the tag
// processor + text buffer on the lib-layout alloc handle.
// These globals are owned by this TU: the -1 initializer puts the index in
// .sdata; the rest are .sbss in retail's declaration order.
void* textStateFontLayer;
int textStateEnabled;
int textStateMessageCursor;
nw4r::ut::TagProcessorBase<wchar_t>* textStateTagProcessor;
u8* textStateTextBuffer;
int textStateMessageIndex = -1;
int textStateMessageText;

void TextState_Init(CView* arg) {
    textStateEnabled = 0;
    textStateMessageCursor = 0;
    textStateMessageIndex = -1;
    textStateMessageText = 0;
    textStateFontLayer = arg;

    textStateTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();

    u32 handle2 = CLibLayout::getAllocHandle();
    textStateTextBuffer = (u8*)mtl::MemManager::allocate_head(handle2, 0x400, 0x20);
}

void TextState_Reset(int arg) {
    textStateEnabled = arg;
    textStateMessageCursor = arg;
    textStateMessageIndex = -1;
    textStateMessageText = 0;
}

// us-80263bf0 - scan the packed message table for the entry covering
// idx and stage its string into the text buffer. Entries are [hi id][lo id]
// followed by a nul-terminated string; the B8 18 marker terminates the table.
namespace {

// UTF-16 string staging helper from code_80135FDC.cpp (C linkage there).

} // namespace

void IdTable_SeekIndex(int idx) {
    if (textStateEnabled == 0) {
        return;
    }
    int prev = textStateMessageIndex;
    if (idx < prev) {
        // Restart the cursor when moving backwards.
        textStateMessageCursor = textStateEnabled;
        textStateMessageIndex = -1;
        textStateMessageText = 0;
    }
    if (prev == idx) {
        return;
    }

    u8* p = (u8*)textStateMessageCursor;
    u8* found = NULL;
    while (true) {
        u8 idHi = p[0];
        if (idHi == 0xB8 && p[1] == 0x18) {
            break;
        }
        s32 id = (idHi << 8) + p[1];
        if (id > idx) {
            break;
        }
        found = p + 2;
        p = found;
        while (*p++) {}
        textStateMessageCursor = (int)p;
    }

    textStateMessageIndex = idx;

    if (found == NULL) {
        return;
    }
    if (*found == 0) {
        textStateMessageText = 0;
        return;
    }
    Utf8ToWcsCopyFix((const char*)found, (u16*)textStateTextBuffer, 0x200);
    textStateMessageText = (s32)((CTagProcessorBase*)textStateTagProcessor)
                          ->Proc((wchar_t*)textStateTextBuffer, 0,
                                 38.0f, 38.0f);
}

// us-80263d14 - draw the shared message centered horizontally,
// above the bottom of the frame buffer (PAL-safe height offset).
void TextState_DrawTextOrtho(const wchar_t* text, f32 x, f32 y);

void TextState_DrawStaged() {
    if (Class_80296898::getInstance()->mConfigData[0x22] == 0) {
        return;
    }
    if (textStateEnabled == 0) {
        return;
    }
    if (textStateMessageText == 0) {
        return;
    }
    // Half frame width (arithmetic shift), PAL-safe bottom margin.
    s32 halfWidth = CDeviceVI::getRenderModeObj()->fbWidth >> 1;
    s32 bottomOffset = CDeviceVI::isTvFormatPal() ? 0x44 : 0x38;
    s32 efbHeight = CDeviceVI::getRenderModeObj()->efbHeight;
    TextState_DrawTextOrtho((const wchar_t*)textStateMessageText,
                  halfWidth,
                  efbHeight - bottomOffset);
}

// us-80263dcc - static shutdown for the shared text state: free the
// tag processor and text buffer, then clear all globals.
void __dt__80261B1C() {
    textStateEnabled = 0;
    textStateMessageCursor = 0;
    textStateMessageIndex = -1;
    textStateMessageText = 0;
    textStateFontLayer = NULL;

    // Explicit guard plus delete's own null check reproduces retail's
    // doubled branch on this block.
    if (textStateTagProcessor != NULL) {
        delete textStateTagProcessor;
        textStateTagProcessor = NULL;
    }

    // delete[] of a POD array emits no null check of its own, so the guard
    // must be explicit.
    if (textStateTextBuffer != NULL) {
        delete[] textStateTextBuffer;
        textStateTextBuffer = NULL;
    }
}

// C-linkage so caller relocs reference the literal retail symbol name.
void TextState_DrawTextOrtho(const wchar_t* text, f32 x, f32 y) {
    Mtx44 identity;
    Mtx44 projection;

    PSMTXIdentity(identity);
    GXLoadPosMtxImm(identity, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);

    if (!getAdjustFlag__8CGXCacheFv(cacheInstance__9CDeviceGX)) {
        f32 width = static_cast<f32>(CDeviceVI::getRenderModeObj()->fbWidth);
        f32 height = static_cast<f32>(CDeviceVI::getRenderModeObj()->efbHeight);
        C_MTXOrtho(projection, 0.0f, height,
                   0.0f, width, 0.0f,
                   (-16777216.0f));
    } else {
        // renderWidth first so unsigned→float divisor keeps f28; then bottom,
        // left so NV result colors match retail (left=f26, bottom=f27).
        f32 renderWidth;
        f32 bottom;
        f32 left;
        GXCacheTextProjection* cache =
            static_cast<GXCacheTextProjection*>(cacheInstance__9CDeviceGX);
        s16 cacheWidth = cache->width;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->fbWidth);
        s16* rect = getSubRectPtr__8CGXCacheFv(cache);
        f32 rectRatio = static_cast<f32>(rect[2]) / renderWidth;
        f32 right = static_cast<f32>(cacheWidth) * rectRatio;

        cache = static_cast<GXCacheTextProjection*>(
            cacheInstance__9CDeviceGX);
        cacheWidth = cache->width;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->fbWidth);
        rect = getSubRectPtr__8CGXCacheFv(cache);
        f32 rectRatioLeft = static_cast<f32>(rect[0]) / renderWidth;
        left = static_cast<f32>(cacheWidth) * rectRatioLeft;

        // Reload cacheInstance like the right→left transition so MWCC emits
        // the interleaved lwz r30 + lha height into the left float convert.
        cache = static_cast<GXCacheTextProjection*>(
            cacheInstance__9CDeviceGX);
        s16 cacheHeight = cache->height;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->efbHeight);
        rect = getSubRectPtr__8CGXCacheFv(cache);
        f32 rectRatioBottom = static_cast<f32>(rect[3]) / renderWidth;
        bottom = static_cast<f32>(cacheHeight) * rectRatioBottom;

        cache = static_cast<GXCacheTextProjection*>(
            cacheInstance__9CDeviceGX);
        cacheHeight = cache->height;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->efbHeight);
        rect = getSubRectPtr__8CGXCacheFv(cache);
        f32 rectRatioTop = static_cast<f32>(rect[1]) / renderWidth;
        f32 top = static_cast<f32>(cacheHeight) * rectRatioTop;

        C_MTXOrtho(projection, top, bottom, left, right,
                   0.0f, (-16777216.0f));
    }
    GXSetProjection(projection, GX_ORTHOGRAPHIC);

    WideTextWriter writer;
    writer.SetupGX();
    u32 writerRegion = (u32)&writer & 0xFF000000;

    setTagProcessorChecked(&writer, textStateTagProcessor, writerRegion);
    setDrawFlagChecked(&writer, writerRegion, 0x110);
    setScaleChecked(&writer, writerRegion, 1.0f, 1.2658228f);
    setCharSpaceChecked(&writer, writerRegion, 0.0f);

    // The text-state owner is a view; its CFontLayer base sits at +0x1C4
    // (retail adds the offset without CView's null-checked base cast).
    CFontLayer* fontLayer =
        reinterpret_cast<CFontLayer*>(static_cast<u8*>(textStateFontLayer) + 0x1c4);
    const nw4r::ut::Font* font =
        static_cast<const nw4r::ut::Font*>(fontLayer->getFontSlotData(1));
    setFontChecked(&writer, writerRegion, font);
    {
        // Color(valid,…) shares li r6,0; assign valid=(OR) so the false web
        // dies after Color and mask remats color addr=r5 (if(OR) valid=true
        // kept false live → addr=r3 vs retail r5).
        bool valid = false;
        nw4r::ut::Color color(valid, valid, valid, 255);
        nw4r::ut::Color* colorKeep = &color;
        valid = (writerRegion == 0x80000000 ||
                 ((u32)&writer & 0xFF800000) == 0x81000000 ||
                 ((u32)&writer & 0xF8000000) == 0x90000000 ||
                 writerRegion == 0xC0000000 ||
                 ((u32)&writer & 0xFF800000) == 0xC1000000 ||
                 ((u32)&writer & 0xF8000000) == 0xD0000000 ||
                 ((u32)&writer & 0xFFFFC000) == 0xE0000000);
        if (!valid) {
            nw4r::db::Panic(lbl_eu_8052DCFC, 135, lbl_eu_8052DCC8, &writer);
        }
        writer.mTextColor.start.r = colorKeep->r;
        writer.mTextColor.start.g = colorKeep->g;
        writer.mTextColor.start.b = colorKeep->b;
        writer.mTextColor.start.a = colorKeep->a;
        writer.UpdateVertexColor();
    }

    setCursorChecked(&writer, writerRegion, x - 1.0f,
                     y - 1.0f, (-1.0f));
    // textRegion is only needed for later FLAG checks; computing it before
    // printCheckedInitial lets the FF000000 rlwinm hoist into setCursor.
    printCheckedInitial(&writer, writerRegion, text, 0);
    u32 textRegion = (u32)text & 0xFF000000;
    setCursorChecked(&writer, writerRegion, 1.0f + x,
                     y - 1.0f, (-1.0f));
    printChecked(&writer, writerRegion, text, textRegion);
    setCursorChecked(&writer, writerRegion, x - 1.0f,
                     1.0f + y, (-1.0f));
    printChecked(&writer, writerRegion, text, textRegion);
    setCursorChecked(&writer, writerRegion, 1.0f + x,
                     1.0f + y, (-1.0f));
    printChecked(&writer, writerRegion, text, textRegion);

    {
        bool valid = false;
        nw4r::ut::Color color(255, 255, 255, 255);
        nw4r::ut::Color* colorKeep = &color;
        valid = (writerRegion == 0x80000000 ||
                 ((u32)&writer & 0xFF800000) == 0x81000000 ||
                 ((u32)&writer & 0xF8000000) == 0x90000000 ||
                 writerRegion == 0xC0000000 ||
                 ((u32)&writer & 0xFF800000) == 0xC1000000 ||
                 ((u32)&writer & 0xF8000000) == 0xD0000000 ||
                 ((u32)&writer & 0xFFFFC000) == 0xE0000000);
        if (!valid) {
            nw4r::db::Panic(lbl_eu_8052DCFC, 135, lbl_eu_8052DCC8, &writer);
        }
        writer.mTextColor.start.r = colorKeep->r;
        writer.mTextColor.start.g = colorKeep->g;
        writer.mTextColor.start.b = colorKeep->b;
        writer.mTextColor.start.a = colorKeep->a;
        writer.UpdateVertexColor();
    }
    setCursorChecked(&writer, writerRegion, x, y, 0.0f);
    printChecked(&writer, writerRegion, text, textRegion);
    setCursorChecked(&writer, writerRegion, x, y, 0.0f);
    printChecked(&writer, writerRegion, text, textRegion);
    setCursorChecked(&writer, writerRegion, x, y, 0.0f);
    printChecked(&writer, writerRegion, text, textRegion);
}

#undef VALIDATE_NW4R_POINTER_FLAG
#undef VALIDATE_NW4R_POINTER_COMPACT
#undef VALIDATE_NW4R_POINTER
