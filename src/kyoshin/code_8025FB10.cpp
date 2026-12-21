// Auto-scaffolded catalog TU for kyoshin/code_8025FB10
// Replace stubs with high-level C/C++ during decomp.

#include "monolib/core/CView.hpp"
#include <nw4r/ut/ut_WideTextWriter.h>
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceGX.hpp"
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

struct Sdata2Head { f32 zero; f32 pad; f32 c38; };
__attribute__((section(".sdata2"), used))
extern const Sdata2Head sTextStateHead = { 0.0f, 0.0f, 38.0f };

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
        return sTextStateHead.zero;
    }

    CPcKizunaSlotEntry* rec;
    if (index >= 0x9E) {
        rec = NULL;
    } else {
        rec = findRecByIndex(this, index);
    }
    if (rec == NULL) {
        return sTextStateHead.zero;
    }

    // Deepest node of the +0x18 child chain.
    CPcKizunaSlotEntry* result = lastOf(rec);
    // Max of the +0x1C sibling chain's +0x10 floats from the deepest child.
    f32 best = sTextStateHead.zero;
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
        best = sTextStateHead.zero;
    } else {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(this, index);
        }
        if (rec == NULL) {
            best = sTextStateHead.zero;
        } else {
            CPcKizunaSlotEntry* node = deepestOf(rec);
            best = sTextStateHead.zero;
            do {
                if (best < node->field10) {
                    best = node->field10;
                }
                node = node->pField1C;
            } while (node != NULL);
        }
    }
    *outFloat = best;
    return best != sTextStateHead.zero;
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
        best = sTextStateHead.zero;
    } else {
        CPcKizunaSlotEntry* rec;
        if (index >= 0x9E) {
            rec = NULL;
        } else {
            rec = findRecByIndex(this, index);
        }
        if (rec == NULL) {
            best = sTextStateHead.zero;
        } else {
            CPcKizunaSlotEntry* node = deepestOf(rec);
            best = sTextStateHead.zero;
            do {
                if (best < node->field10) {
                    best = node->field10;
                }
                node = node->pField1C;
            } while (node != NULL);
        }
    }
    *outFloat = best;
    return best != sTextStateHead.zero;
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

// us-80263b68 - init the shared text globals and allocate the tag
// processor + text buffer on the lib-layout alloc handle.
// These globals are owned by this TU: the -1 initializer puts the index in
// .sdata; the rest are .sbss in retail's declaration order.
CView* textStateFontLayer;
const u8* textStateEnabled;       // message table (0 = no messages)
const u8* textStateMessageCursor; // scan position in the message table
nw4r::ut::TagProcessorBase<wchar_t>* textStateTagProcessor;
u8* textStateTextBuffer;
int textStateMessageIndex = -1;
u16* textStateMessageText;   // processed text of the current message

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

void TextState_Reset(const u8* arg) {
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

    const u8* p = textStateMessageCursor;
    const u8* found = NULL;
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
        textStateMessageCursor = p;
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
    textStateMessageText = ((CTagProcessorBase*)textStateTagProcessor)
                          ->Proc((wchar_t*)textStateTextBuffer, 0,
                                 sTextStateHead.c38, sTextStateHead.c38);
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

    if (!CDeviceGX::getCacheInstance()->getAdjustFlag()) {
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
        CGXCache* cache =
            CDeviceGX::getCacheInstance();
        s16 cacheWidth = cache->rect4B8.mSize.x;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->fbWidth);
        s16* rect = cache->getSubRectPtr();
        f32 rectRatio = static_cast<f32>(rect[2]) / renderWidth;
        f32 right = static_cast<f32>(cacheWidth) * rectRatio;

        cache = CDeviceGX::getCacheInstance();
        cacheWidth = cache->rect4B8.mSize.x;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->fbWidth);
        rect = cache->getSubRectPtr();
        f32 rectRatioLeft = static_cast<f32>(rect[0]) / renderWidth;
        left = static_cast<f32>(cacheWidth) * rectRatioLeft;

        // Reload cacheInstance like the right→left transition so MWCC emits
        // the interleaved lwz r30 + lha height into the left float convert.
        cache = CDeviceGX::getCacheInstance();
        s16 cacheHeight = cache->rect4B8.mSize.y;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->efbHeight);
        rect = cache->getSubRectPtr();
        f32 rectRatioBottom = static_cast<f32>(rect[3]) / renderWidth;
        bottom = static_cast<f32>(cacheHeight) * rectRatioBottom;

        cache = CDeviceGX::getCacheInstance();
        cacheHeight = cache->rect4B8.mSize.y;
        renderWidth =
            static_cast<f32>(CDeviceVI::getRenderModeObj()->efbHeight);
        rect = cache->getSubRectPtr();
        f32 rectRatioTop = static_cast<f32>(rect[1]) / renderWidth;
        f32 top = static_cast<f32>(cacheHeight) * rectRatioTop;

        C_MTXOrtho(projection, top, bottom, left, right,
                   0.0f, (-16777216.0f));
    }
    GXSetProjection(projection, GX_ORTHOGRAPHIC);

    nw4r::ut::WideTextWriter writer;
    writer.SetupGX();
    writer.SetTagProcessor(textStateTagProcessor);
    writer.SetDrawFlag(0x110);
    writer.SetScale(1.0f, 1.2658228f);
    writer.SetCharSpace(0.0f);

    // CFontLayer member called through the view (its base at +0x1C4: a
    // this-adjust, no null check).
    const nw4r::ut::Font* font =
        static_cast<const nw4r::ut::Font*>(textStateFontLayer->getFontSlotData(1));
    writer.SetFont(*font);

    // Shadow pass: four black copies around the final position.
    writer.SetTextColor(nw4r::ut::Color(0, 0, 0, 255));
    writer.SetCursor(x - 1.0f, y - 1.0f, -1.0f);
    writer.Print(text);
    writer.SetCursor(1.0f + x, y - 1.0f, -1.0f);
    writer.Print(text);
    writer.SetCursor(x - 1.0f, 1.0f + y, -1.0f);
    writer.Print(text);
    writer.SetCursor(1.0f + x, 1.0f + y, -1.0f);
    writer.Print(text);

    writer.SetTextColor(nw4r::ut::Color(255, 255, 255, 255));
    writer.SetCursor(x, y, 0.0f);
    writer.Print(text);
    writer.SetCursor(x, y, 0.0f);
    writer.Print(text);
    writer.SetCursor(x, y, 0.0f);
    writer.Print(text);
}

