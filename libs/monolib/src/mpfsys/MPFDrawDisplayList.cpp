// Auto-scaffolded catalog TU for monolib/src/mpfsys/MPFDrawDisplayList
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "monolib/mpfsys/MPFDrawDisplayList.hpp"
#include "monolib/mpfsys/UnkClass_80471EC8.hpp"

#include <nw4r/math/math_types.h>
#include <nw4r/math/math_arithmetic.h>
#include <revolution/os/OSFastCast.h>
#include <revolution/os/OSCache.h>
#include <revolution/GX.h>
#include <monolib/math/CVec3.hpp>
#include <monolib/math/Utility.hpp>

#include <stdlib.h>
#include <string.h>

extern const f64 lbl_eu_8066A7F8;  // u8/u16->f32 magic
extern const f64 lbl_eu_8066A808;  // s32->f32 magic

// nw4r diagnostics (retail-named; see UnkClass_80471EC8.cpp).


// Builtin (f32) casts pool TU-local magic doubles; the retail object
// references the blob pool entries (lbl_eu_8066A7F8 u8/u16, lbl_eu_8066A808
// s32) instead. Union helpers keep this TU's .sdata2 empty (retail shape).
static inline f32 u8ToF_a7f8(u8 v) {
    union { double d; u32 w[2]; } c;
    c.w[0] = 0x43300000u;
    c.w[1] = v;
    return (f32)(c.d - lbl_eu_8066A7F8);
}
static inline f32 s32ToF_a808(s32 v) {
    union { double d; u32 w[2]; } c;
    c.w[0] = 0x43300000u;
    c.w[1] = (u32)v ^ 0x80000000u;
    return (f32)(c.d - lbl_eu_8066A808);
}
// Caller-owned bit-cast slot: w[0] is written once by the caller, only
// w[1] changes per conversion (matches the retail store/lfd shape).
union S32Cast {
    f64 d;
    u32 w[2];
};
static inline f64 s32ToF64_a808(s32 v, S32Cast* c) {
    c->w[1] = (u32)v ^ 0x80000000u;
    return c->d - lbl_eu_8066A808;
}
// f32 flavor over the same caller-owned slot (header pre-stored once).
static inline f32 s32ToF32_a808(s32 v, S32Cast* c) {
    c->w[1] = (u32)v ^ 0x80000000u;
    return (f32)(c->d - lbl_eu_8066A808);
}

// ---------------------------------------------------------------------------
// Data layouts recovered from the retail assembly (testDrawEntry walks the
// 2D map triangle grid and interpolates height + color at the current
// position).
//
//   self+0x04 : axis-aligned bounds (used by sibling functions)
//   self+0x08 : vertex array (2D float pairs, 8-byte stride)
//   self+0x0C : triangle-height array ({s16, s16, f32}, 8-byte stride)
//   self+0x10 : vertex-color array (RGB bytes, 3-byte stride)
//   self+0x14 : current position + interpolated color
//   self+0x30 : entry array (16-byte stride) - this function's argument
//   self+0x38 : flag mask gate
// ---------------------------------------------------------------------------

struct MPFDrawEntry {          // 0x10-byte walk entries (self+0x30)
    u16 i0;                    // +0x00 vertex index A
    u16 i1;                    // +0x02 vertex index B
    u16 i2;                    // +0x04 third vertex index = i1 + i2
    u16 c0;                    // +0x06 color index A
    u16 c1;                    // +0x08 color index B
    u16 c2;                    // +0x0A color index C
    u16 tri;                   // +0x0C height-plane index
    u16 mask;                  // +0x0E flag mask
};

struct MPFDrawVert {           // 8-byte 2D vertex
    f32 x;
    f32 y;
};

struct MPFDrawTri {            // 8-byte height plane: y = h0*x + h1*y + off
    s16 h0;
    s16 h1;
    f32 off;
};

struct MPFDrawCol {            // 3-byte RGB color
    u8 r;
    u8 g;
    u8 b;
};

// 0x10-byte probe record; each slot embeds two of them at +0x2c.
struct MPFDrawProbe {
    f32 x;                    // +0x00
    f32 y;                    // +0x04
    f32 z;                    // +0x08
    u8 r;                     // +0x0C
    u8 g;                     // +0x0D
    u8 b;                     // +0x0E
    u8 counter;               // +0x0F proximity counter
};

struct MPFColor {              // float color used for the interpolation
    f32 r;
    f32 g;
    f32 b;
};

// Draw-data chain handed to setPlainDrawNode / setColorDrawNode (retail r4).  The
// pointer is stored at self+0x04 and forwarded to the sibling draw walkers
// (drawPlainList / drawColoredList) when the chain carries data.
struct MPFDrawNode {
    u32 field_0x0;            // +0x00 arena offset of the batch data
    u32 field_0x4;            // +0x04 non-zero when the chain has draw data
    u32 field_0x8;            // +0x08 arena offset
    u32 field_0xC;            // +0x0C arena offset
    u32 field_0x10;           // +0x10 arena offset
    u32 field_0x14;           // +0x14 arena offset
    u32 field_0x18;           // +0x18 arena offset
    u32 field_0x1C;           // +0x1C arena offset
    u32 field_0x20;           // +0x20 arena offset
    u32 field_0x24;           // +0x24 arena offset
    u32 field_0x28;           // +0x28 arena offset
    f32 field_0x2c;           // +0x2C bounds min X
    f32 field_0x30;           // +0x30 bounds min Z
    f32 field_0x34;           // +0x34 bounds max X
    f32 field_0x38;           // +0x38 bounds max Z
};

// Global slot chain (head at MpfSlotChainHead) browsed by allocateDrawSlot.  The
// key at +0x00 is an arena offset expressed in 16-byte units with a 0x2c
// base; +0x0e bit 1 marks a slot as occupied.
struct MPFDrawSlot {
    u32 field_0x0;            // +0x00 key
    MPFDrawSlot* next;        // +0x04 global chain
    MPFDrawSlot* field_0x8;   // +0x08 bucket-chain link
    u8 field_0xc;             // +0x0c
    u8 field_0xd;             // +0x0d
    u8 field_0xe;             // +0x0e flags (bit 1 = in use)
    u8 gap0f;                 // +0x0f
    u16 field_0x10;           // +0x10
    u16 field_0x12;           // +0x12
    f32 field_0x14;           // +0x14
    f32 field_0x18;           // +0x18
    f32 field_0x1c;           // +0x1c
    f32 field_0x20;           // +0x20
    f32 field_0x24;           // +0x24
    u16 field_0x28;           // +0x28
    u16 field_0x2a;           // +0x2a
    MPFDrawProbe probes[2];   // +0x2c two embedded 0x10-byte probe records

    bool checkProbeRange();
};

// 0xC-byte walk cells (self+0x34).  The grid at self+0x20 holds indices into
// this array; even values recurse into another cell, odd values select a
// draw-list run from the u16 index array at self+0x24.
struct MPFDrawCell {
    u32 offset;               // +0x00 base offset into the cell grid
    u16 i0;                   // +0x04 vertex index A
    u16 i1;                   // +0x06 vertex index B
    u8 w;                     // +0x08 grid width
    u8 h;                     // +0x09 grid height
    u16 mask;                 // +0x0A flag mask
};

// 0x4c-byte per-item data (self+0x18 cursor advances by 0x4c per entry).
struct MPFDrawItem {
    u8 gap00[0x16];           // +0x00
    u8 field_0x16;            // +0x16
    u8 field_0x17;            // +0x17 scatter mode (1 = jittered, 2 = random)
    u8 field_0x18;            // +0x18
    u8 gap19[0xF];            // +0x19..+0x28
    f32 field_0x28;           // +0x28
    u8 gap2C[8];              // +0x2C..+0x34
    u8 field_0x34;            // +0x34
    u8 gap35[0x17];           // +0x35..+0x4C
};

// Per-billboard item data (0x4c stride) consumed by scanBillboard and
// writeDispList.  The position is at +0x00/+0x04, the flag word at +0x10,
// the layer index at +0x1b and the spread value at +0x20; the sibling draw
// walkers (drawPlainList etc.) read the remaining fields.
struct MPFBillItem {
    f32 x;                    // +0x00
    f32 y;                    // +0x04
    u8 gap08[8];              // +0x08
    u32 flags;                // +0x10
    u8 gap14[7];              // +0x14
    u8 layer;                 // +0x1b
    u8 gap1c[4];              // +0x1c
    f32 spread;               // +0x20
    u8 gap24[8];              // +0x24
    f32 field_0x2c;           // +0x2c near radius
    f32 field_0x30;           // +0x30 far radius
    u8 field_0x34;            // +0x34 mask-table index
    f32 field_0x38;           // +0x38 fallback radius
    u8 gap3c[0x4c - 0x3c];    // +0x3c
};

// Display-list entry written by writeDispList (0xcc0-byte stride).
// field_0x10/field_0x14 are the position/color cursors; field_0x4 counts
// the written quads and doubles as the copy format for setupDrawCmds.
struct MPFDispEntryFull {
    u16 field_0x0;            // +0x00 layer
    u16 field_0x2;            // +0x02 flags
    u32 field_0x4;            // +0x04 quad count / copy format
    u32 field_0x8;            // +0x08 quad byte size
    u32 field_0xc;            // +0x0C display-list byte count
    u32 field_0x10;           // +0x10 position cursor
    u32 field_0x14;           // +0x14 color cursor
    u32 field_0x18;           // +0x18 display-list pointer
    u8 arrayA[0xbe0];         // +0x20 position/alignment area
    MPFDrawCol colors[0x40];  // +0xc00 colors for 64 quads (3-byte stride)
};

// 0xb4-byte per-layer draw matrix entry returned by UnkClass_80471EC8::
// func_804734F4.  The transform matrix sits at +0x54 and each entry advances
// by 0xb4.
struct MPFBillMtx {
    u8 gap00[0x54];           // +0x00
    Mtx mtx;                  // +0x54
    u8 gap84[0x30];           // +0x84
};

// Draw-list buffer header used by createSlotFromPool.  Slots (0x2c bytes each)
// are carved out of the buffer at 16-byte-unit offsets past the header.
struct MPFDrawListHdr {
    u32 field_0x0;            // +0x00 free-space / arena offset
    MPFDrawSlot* field_0x4;   // +0x04 last allocated slot
    u8 gap08[6];              // +0x08
    u8 field_0xe;             // +0x0e flags
    u8 gap0f[0x19];           // +0x0f
    u16 field_0x28;           // +0x28 slot count (16-byte units)
    u16 field_0x2a;           // +0x2a
};

// Draw-list entry (0xcc0-byte stride) iterated by the display-list walkers.
struct MPFDispEntry {
    u16 field_0x0;            // +0x00 billboard index
    u16 field_0x2;            // +0x02 flags (bit 1 = enabled for the color pass)
    u8 gap04[8];              // +0x04
    u32 field_0xc;            // +0x0c display-list byte count
    u8 gap10[8];              // +0x10
    u8* field_0x18;           // +0x18 display-list pointer
    u8 pad1c[4];              // +0x1c
    u8 arrayA[0xbc0];         // +0x20 position array (12-byte stride)
    u8 arrayB[0xe0];          // +0xbe0 color array (3-byte stride)
};

// Billboard data entry (0x4c-byte stride) indexed by MPFDispEntry.field_0x0.
struct MPFDrawData {
    u8 gap00[0x10];           // +0x00
    u32 field_0x10;           // +0x10 flags
    s16 field_0x14;           // +0x14 tex index
    u8 gap16[3];              // +0x16
    u8 field_0x19;            // +0x19 tex map id
    u8 gap1a[2];              // +0x1a
    f32 field_0x1c;           // +0x1c tex scale
    u8 gap20[0x4c - 0x20];    // +0x20 tail
};

// Display-list walk config (MpfDrawWalkConfig): two counts, flags and the
// entry-array base used by the draw walkers.
struct MPFDrawCfg {
    s32 field_0x0;            // +0x00
    s32 field_0x4;            // +0x04
    u16 field_0x8;            // +0x08 flags
    u8 gap0a[2];              // +0x0a
    s32 field_0xc;            // +0x0c
    MPFDispEntry* field_0x10; // +0x10
    u8 gap14[0xC];            // +0x14..+0x20
    u8 field_0x20;            // +0x20
};

// Draw command used by setupDrawCmds: index, format, size and buffer.
struct MPFDrawCmd {
    u16 field_0x0;            // +0x00 index
    u16 field_0x2;            // +0x02 flags (bit 1)
    s32 field_0x4;            // +0x04 format (0xfc = direct copy)
    u8 gap08[4];              // +0x08
    s32 field_0xc;            // +0x0c byte size
    u8 gap10[8];              // +0x10
    u8* field_0x18;           // +0x18 destination buffer
};

// Singleton block (.bss, 0x60 bytes = 0x18 pointer slots): the first slot is
// the instance pointer returned by getInstance.  Declared at the full retail
// size so MWCC keeps absolute lis/addi addressing (small externs default to
// sda21).
// Singleton instance + init guard are emitted as function-local static storage
// by MPFDrawDisplayList::getInstance() (.bss 0x60B + .sbss guard).

// Prototype instance body defined by monolibdata2 (.data, 0x10 bytes).
struct MPFDrawProto {
    u8 body[0x10];                    // +0x00
};

// ---------------------------------------------------------------------------
// Imports (defined by other units / monolibdata2; global-scope names are not
// mangled by MWCC, so plain extern declarations emit the retail symbols).
// ---------------------------------------------------------------------------
extern ml::CVec3 sMpfProbeRefVec3;                   // probe reference vector (.bss)
extern ml::CVec3 sColiProbeCoefVec;                   // probe coefficient vector (.bss)
extern Mtx sBillboardViewMatrix;                        // shared billboard matrix

namespace mpfsys {

MPFDrawDisplayList* MPFDrawDisplayList::getInstance() {
    static MPFDrawDisplayList sInstance;
    return &sInstance;
}

void MPFDrawDisplayList::drawPaired(void*, void*) {}

void MPFDrawDisplayList::draw(void*, void*) {}

} // namespace mpfsys

// SDA2 float/double constants referenced by the retail body (pooled in the
// retail build; referencing the named symbols avoids TU-local pool labels).
extern "C" {

extern const f32 lbl_eu_8066A7F0;  // 1.0f
extern const f32 lbl_eu_8066A810;  // probe range scale
extern const f32 lbl_eu_8066A824;  // fallback probe radius


extern const f32 lbl_eu_8066A838;  // fast-path probe radius
extern const f32 lbl_eu_8066A840;  // mid-path probe radius

// TEV / texture pipeline helpers implemented by mpfsys::UnkClass_80471EC8.
// Retail mangles them as Fv/Fif members but they are invoked with the
// arguments below (see the sibling MPFDrawBillLayTex / MPFDrawMdlColor
// units).
// (memberized: bindTexture__Q26mpfsys17UnkClass_80471EC8Fif -> mpfsys::UnkClass_80471EC8::bindTexture; declaration moved into class mpfsys::UnkClass_80471EC8)

void* Coli_GetBitTable_5A68(void);

// Sibling draw walkers (drawPlainList / drawColoredList): real
// MPFDrawDisplayList members, declared in the class header.

// Per-item draw helpers: real MPFDrawDisplayList members, declared in the
// class header; called from paintDrawNode with the item index / scale below.

// Height/color walker + position advance (testDrawEntry) and the cell probe
// (probeDrawCell): real MPFDrawDisplayList members, declared in the class
// header and defined below in this unit.
// shiftDrawSlot: real MPFDrawDisplayList member (declared in the header).
// (memberized: allocateDrawSlot__Q26mpfsys18MPFDrawDisplayListFv -> mpfsys::MPFDrawDisplayList::allocateDrawSlot; declaration moved into class mpfsys::MPFDrawDisplayList)
// (memberized: createSlotFromPool__Q26mpfsys18MPFDrawDisplayListFv -> mpfsys::MPFDrawDisplayList::createSlotFromPool; declaration moved into class mpfsys::MPFDrawDisplayList)

// collectActiveSlots: collect the in-use, non-empty slots from the global chain
// into 16 buckets keyed by slot->field_0xc, then splice the buckets into a
// single list whose head is stored at self+0x58.
void mpfsys::MPFDrawDisplayList::collectActiveSlots() {
    MPFDrawSlot* buckets[16];
    MPFDrawSlot* tails[16];
    MPFDrawSlot* s = MpfSlotChainHead;
    memset(buckets, 0, 0x40);

    while (s != 0) {
        if ((s->field_0xe & 2) != 0 && s->field_0x28 != 0) {
            u32 idx = s->field_0xc;
            if (buckets[idx] == 0) {
                buckets[idx] = s;
            } else {
                tails[idx]->field_0x8 = s;
            }
            tails[idx] = s;
        }
        s = s->next;
    }

    mSlotHead = 0;
    MPFDrawSlot* prev = 0;
    for (u32 i = 0; i < 16; i++) {
        if (buckets[i] != 0) {
            if (mSlotHead == 0) {
                mSlotHead = buckets[i];
            }
            if (prev != 0) {
                prev->field_0x8 = buckets[i];
            }
            prev = tails[i];
            prev->field_0x8 = 0;
        }
    }
}

// walkDrawCells: walk the cell grid from the node bounds.  Each cell
// interpolates a quantized grid coordinate from the vertex pair, then either
// descends into a sub-cell (even grid value) or runs its draw-list entries
// through the height/color walker (testDrawEntry) and advances the position
// (shiftDrawSlot).  The x coordinate re-reads the i1 vertex x as its own
// multiplier (retail shape).
bool mpfsys::MPFDrawDisplayList::walkDrawCells() {
    // Declarations in MWCC scratch-color priority (ascending); assignments
    // keep the retail load/statement order.
    u32 mask;
    s32 ix;
    s32 iz;
    const MPFDrawVert* v1;
    MPFDrawNode* node;
    MPFDrawCell* cells;
    MPFDrawProbe* pos;
    pos = mProbe;
    node = mNode;

    // Gate: the walk position must lie inside the node's X/Z extents.
    if (node->field_0x34 > pos->x || node->field_0x2c < pos->x) return false;
    if (node->field_0x38 > pos->z || node->field_0x30 < pos->z) return false;

    mask = mFlagMask;
    cells = mCells;

    MPFDrawCell* e = cells;
    while (true) {
        if (!(e->mask & mask)) break;
        v1 = &mCellVerts[e->i1];
        ix = (s32)((pos->x - mCellVerts[e->i1].x) * mCellVerts[e->i0].x);
        iz = (s32)((pos->z - v1->y) * mCellVerts[e->i0].y);
        if (ix < 0 || ix >= e->w) return false;
        if (iz < 0 || iz >= e->h) return false;

        u32 cell = mCellGrid[e->offset + ix * e->w + iz];
        if (cell != 0) {
            s32 odd = cell & 1;
            if (odd != 0) {
                // Declaration order drives saved-reg colors: n -> r30,
                // p -> r29, i -> r28.
                s32 n = mCellIndex[cell];
                const u16* p = &mCellIndex[cell];
                p++;
                s32 i = 0;
                while (i < n) {
                    if (this->testDrawEntry(&mEntries[*p])) {
                        if (this->shiftDrawSlot()) return true;
                    }
                    i++;
                    p++;
                }
                return false;
            }
            e = &cells[cell];
            continue;
        }
        return false;
    }
    return false;
}

// shiftDrawSlot: advance the walk position by one step.  The current slot's
// bounds are grown to include the position; when the slot's step counter
// exceeds its limit the position is moved to the embedded second slot, and
// when the slot list is exhausted a fresh slot is allocated from the arena.
//
// All state is reached through the members on every use (no caching): retail
// reloads the walk position and the current slot around every call/store.
// Declaration order drives scratch colors to r27/r26 and the third clamp
// result stays in r0.
bool mpfsys::MPFDrawDisplayList::shiftDrawSlot() {
    s32 n;
    s32 rnd;
    s32 off;
    s32 r;
    s32 g;
    s32 b;
    f32 height;

    mProbe->counter = (u8)mGate;

    if (mItem->field_0x18 != 0) {
        // Jitter the interpolated vertex color by +/- n over each channel,
        // clamped to the u8 range.  rnd = 2n, off = 4n.
        n = mItem->field_0x18;
        rnd = n << 1;
        off = n << 2;
        r = mProbe->r + (rand() % rnd) * 4 - off;
        g = mProbe->g + (rand() % rnd) * 4 - off;
        b = mProbe->b + (rand() % rnd) * 4 - off;
        if (r > 0xff) r = 0xff;
        else if (r < 0) r = 0;
        if (g > 0xff) g = 0xff;
        else if (g < 0) g = 0;
        if (b > 0xff) b = 0xff;
        else if (b < 0) b = 0;
        mProbe->r = (u8)r;
        mProbe->g = (u8)g;
        mProbe->b = (u8)b;
    }

    // Grow the slot's Y bounds to include the walk position.
    if (mCurSlot->field_0x18 >= mProbe->y) mCurSlot->field_0x18 = mProbe->y;
    if (mCurSlot->field_0x20 <= mProbe->y) mCurSlot->field_0x20 = mProbe->y;

    mCurSlot->field_0x28++;
    // Unsigned compare (cmplw).  if/else keeps the allocation path as the
    // fall-through and shares one `return false` exit with the slide path,
    // matching the retail branch layout.
    if ((u32)mCurSlot->field_0x2a <= (u32)mCurSlot->field_0x28) {
        // Slot exhausted: grow the buffer chain, then claim a fresh slot
        // carrying over the color, dimensions and height of the filled one.
        this->createSlotFromPool((MPFDrawListHdr*)mCurSlot);
        height = mCurSlot->field_0x24;
        // Reuses `off` (dead after the jitter block) to hold the carried
        // slot color across the allocation call - this is what pins it to
        // the same saved register (r29) as retail.
        off = mCurSlot->field_0xc;
        MPFDrawSlot* slot = this->allocateDrawSlot(
            0x20, off, mCurSlot->field_0xd + 1, mCurSlot->field_0x10,
            mCurSlot->field_0x12, mCurSlot->field_0x14, mCurSlot->field_0x1c);
        mCurSlot = slot;
        if (slot != NULL) {
            // Carry the walk position into the new slot's embedded position
            // area; x/z are read from the old position after the allocation.
            f32 x = mProbe->x;
            f32 z = mProbe->z;
            mProbe = &slot->probes[0];
            slot->field_0xc = (u8)off;
            mCurSlot->field_0x24 = height;
            mProbe->x = x;
            mProbe->z = z;
        } else {
            return true;
        }
    } else {
        // Slot not full yet: slide to the embedded second position slot.
        mProbe[1].x = mProbe->x;
        mProbe[1].z = mProbe->z;
        mProbe = &mProbe[1];
    }
    return false;
}

// setPlainDrawNode: attach a node chain and hand it to the plain draw walker
// when the chain carries data.
void mpfsys::MPFDrawDisplayList::setPlainDrawNode(MPFDrawNode* node) {
    mNode = node;
    if (node->field_0x4 != 0) {
        this->drawPlainList();
    }
}

// setColorDrawNode: same as setPlainDrawNode but for the colored draw walker.
void mpfsys::MPFDrawDisplayList::setColorDrawNode(MPFDrawNode* node) {
    mNode = node;
    if (node->field_0x4 != 0) {
        this->drawColoredList();
    }
}

// allocateDrawSlot: scan the global slot chain for a free slot at/after the
// given 16-byte-unit position and fill it; otherwise record the best-fit
// insertion slot in self+0x54 and report failure.
MPFDrawSlot* mpfsys::MPFDrawDisplayList::allocateDrawSlot(u32 index, s32 v1, s32 v2, u16 v3, u16 v4, f32 f1, f32 f2) {
    u32 key;
    MPFDrawSlot* best;
    MPFDrawSlot* slot;
    u32 limit;

    mBestSlot = 0;
    limit = (index << 4) + 0x2c;
    slot = MpfSlotChainHead;
    while (slot != 0) {
        if ((slot->field_0xe & 0x2) == 0) {
            key = slot->field_0x0;
            if (key >= limit) {
                slot->field_0x28 = 0;
                slot->field_0xc = v1;
                slot->field_0xd = v2;
                slot->field_0x10 = v3;
                slot->field_0x12 = v4;
                slot->field_0x14 = f1;
                slot->field_0x1c = f2;
                slot->field_0x18 = 1e+05f;
                slot->field_0x20 = -1e+05f;
                slot->field_0x2a = index + ((slot->field_0x0 - limit) >> 4);
                return slot;
            }
            best = mBestSlot;
            if (best == 0) {
                mBestSlot = slot;
            } else if (best->field_0x0 > key) {
                mBestSlot = slot;
            }
        }
        slot = slot->next;
    }
    return 0;
}

// checkProbeRange: probe test - is the probe vector (self+0x14) still inside
// the moving display range?  The VEC3Sub inline lowers to paired-single
// psq_l/ps_sub/psq_st so the x/z deltas are computed in one pass.
bool MPFDrawSlot::checkProbeRange() {
    ml::CVec3 diff;
    nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff, (const nw4r::math::VEC3*)&field_0x14,
                       (const nw4r::math::VEC3*)&sMpfProbeRefVec3);
    f32 val = sColiProbeCoefVec.x * diff.x + sColiProbeCoefVec.z * diff.z;
    if (val <= 0.0f) {
        f32 d2 = diff.x * diff.x + diff.z * diff.z;
        f32 sel;
        if (field_0xe & 0x40) {
            sel = lbl_eu_8066A838;
        } else if (field_0xe & 0x20) {
            sel = lbl_eu_8066A840;
        } else {
            sel = lbl_eu_8066A824;
        }
        sel *= lbl_eu_8066A810;
        if (d2 > sel * sel) {
            return false;
        }
    }
    return true;
}

// Height/color walker: test the current position against the map triangle
// grid, then interpolate the height plane and vertex colors at the position.
bool mpfsys::MPFDrawDisplayList::testDrawEntry(const MPFDrawEntry* e) {
    const MPFDrawVert* v0;
    const MPFDrawVert* v1;
    const MPFDrawVert* v2;
    f32 v0x, v1x, v2x, v0y, v1y, v2y;
    f32 c01, c12, c20;
    MPFColor outSlot[2];
    MPFColor c0, c1, c2;
    MPFColor tmp;
    ml::CVec3 out;
    f32 yCross[2];
    s32 i;

    if (!(mFlagMask & e->mask)) return false;

    v0 = &mVerts[e->i0];
    v1 = &mVerts[e->i1];
    v2 = &mVerts[e->i1 + e->i2];

    v0x = v0->x - mProbe->x;
    v0y = v0->y - mProbe->z;
    v1x = v1->x - mProbe->x;
    v1y = v1->y - mProbe->z;
    v2x = v2->x - mProbe->x;
    v2y = v2->y - mProbe->z;

    // 2D cross products of (vertex - position); all must share a sign for the
    // position to lie inside (or on) the triangle.
    c01 = v0y * v1x - v0x * v1y;
    c12 = v1y * v2x - v1x * v2y;
    c20 = v2y * v0x - v2x * v0y;

    if (c01 * c12 < 0.0f || c01 * c20 < 0.0f || c20 * c12 < 0.0f) return false;

    // Height plane of the containing triangle (quantized s16 gradients via
    // the Gekko fast-cast, plus a full-precision offset).
    f32 h0, h1;
    OSs16tof32(&mTris[e->tri].h0, &h0);
    OSs16tof32(&mTris[e->tri].h1, &h1);
    f32 off = mTris[e->tri].off;
    mProbe->y = h1 * v0y + (h0 * v0x + off);

    // Vertex colors as floats (pointer cached for the degenerate-copy paths).
    const MPFDrawCol* pc0 = &mCols[e->c0];
    const MPFDrawCol* pc1 = &mCols[e->c1];
    const MPFDrawCol* pc2 = &mCols[e->c2];
    c0.b = u8ToF_a7f8(pc0->b);
    c0.g = u8ToF_a7f8(pc0->g);
    c0.r = u8ToF_a7f8(pc0->r);
    c1.b = u8ToF_a7f8(pc1->b);
    c1.g = u8ToF_a7f8(pc1->g);
    c1.r = u8ToF_a7f8(pc1->r);
    c2.b = u8ToF_a7f8(pc2->b);
    c2.g = u8ToF_a7f8(pc2->g);
    c2.r = u8ToF_a7f8(pc2->r);

    out = ml::CVec3::zero;
    i = 0;

    // The vertical line x = pos.x crosses edge (v0, v1) when v0x and v1x have
    // opposite signs.  Depending on which edge is crossed, interpolate either
    // along y (horizontal crossing -> final color) or along x (vertical
    // crossing -> intermediate color + crossing height, blended at the end).
    f32 p01 = v0x * v1x;
    if (!(p01 > 0.0f)) {  // x-crossing on edge (v0,v1)
        if (p01 >= -0.001f) {
            // horizontal-line crossing of edge (v0, v1): final color
            f32 a0 = ml::math::abs(v0y);
            f32 a1 = ml::math::abs(v1y);
            f32 s = a0 + a1;
            if (s != 0.0f) {
                f32 t = lbl_eu_8066A7F0 / s;
                nw4r::math::VEC3Scale((nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&c0, lbl_eu_8066A7F0 - a0 * t);
                nw4r::math::VEC3Scale((nw4r::math::VEC3*)&tmp, (const nw4r::math::VEC3*)&c1, lbl_eu_8066A7F0 - a1 * t);
                nw4r::math::VEC3Add((nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&tmp);
                mProbe->r = (u8)out.x;
                mProbe->g = (u8)out.y;
                mProbe->b = (u8)out.z;
                return true;
            }
            mProbe->r = pc0->r;
            mProbe->g = pc0->g;
            mProbe->b = pc0->b;
            return true;
        }

        // vertical-line crossing of edge (v0, v1)
        {
            f32 a0 = ml::math::abs(v0x);
            f32 a1 = ml::math::abs(v1x);
            f32 t = lbl_eu_8066A7F0 / (a0 + a1);
            f32 w0 = lbl_eu_8066A7F0 - a0 * t;
            f32 w1 = lbl_eu_8066A7F0 - a1 * t;
            nw4r::math::VEC3Scale((nw4r::math::VEC3*)&outSlot[i], (const nw4r::math::VEC3*)&c0, w0);
            nw4r::math::VEC3Scale((nw4r::math::VEC3*)&tmp, (const nw4r::math::VEC3*)&c1, w1);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&outSlot[i], (const nw4r::math::VEC3*)&outSlot[i], (const nw4r::math::VEC3*)&tmp);
            yCross[i] = v0->y + (a0 * t) * (v1->y - v0->y);
            i = 1;
        }
    }

    {
        f32 p12 = v1x * v2x;
        if (!(p12 >= 0.0f)) {  // x-crossing on edge (v1,v2)
            if (p12 >= -0.001f) {
                // horizontal-line crossing of edge (v1, v2): final color
                f32 a0 = ml::math::abs(v1y);
                f32 a1 = ml::math::abs(v2y);
                f32 s = a0 + a1;
                if (s != 0.0f) {
                    f32 t = lbl_eu_8066A7F0 / s;
                    nw4r::math::VEC3Scale((nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&c1, lbl_eu_8066A7F0 - a0 * t);
                    nw4r::math::VEC3Scale((nw4r::math::VEC3*)&tmp, (const nw4r::math::VEC3*)&c2, lbl_eu_8066A7F0 - a1 * t);
                    nw4r::math::VEC3Add((nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&tmp);
                    mProbe->r = (u8)out.x;
                    mProbe->g = (u8)out.y;
                    mProbe->b = (u8)out.z;
                    return true;
                }
                mProbe->r = pc1->r;
                mProbe->g = pc1->g;
                mProbe->b = pc1->b;
                return true;
            }

            // vertical-line crossing of edge (v1, v2)
            {
                f32 a0 = ml::math::abs(v1x);
                f32 a1 = ml::math::abs(v2x);
                f32 t = lbl_eu_8066A7F0 / (a0 + a1);
                f32 w0 = lbl_eu_8066A7F0 - a0 * t;
                f32 w1 = lbl_eu_8066A7F0 - a1 * t;
                nw4r::math::VEC3Scale((nw4r::math::VEC3*)&outSlot[i], (const nw4r::math::VEC3*)&c1, w0);
                nw4r::math::VEC3Scale((nw4r::math::VEC3*)&tmp, (const nw4r::math::VEC3*)&c2, w1);
                nw4r::math::VEC3Add((nw4r::math::VEC3*)&outSlot[i], (const nw4r::math::VEC3*)&outSlot[i], (const nw4r::math::VEC3*)&tmp);
                yCross[i] = v1->y + (a0 * t) * (v2->y - v1->y);
                i++;
            }
        }
    }

    if (i < 2) {
        f32 p12 = v1x * v2x;
        if (p12 <= 0.001f && p12 >= -0.001f) {
            // degenerate (vertical line through a vertex): horizontal crossing
            // of edge (v0, v2)
            f32 a0 = ml::math::abs(v0y);
            f32 a2 = ml::math::abs(v2y);
            f32 s = a0 + a2;
            if (s != 0.0f) {
                f32 t = lbl_eu_8066A7F0 / s;
                nw4r::math::VEC3Scale((nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&c2, lbl_eu_8066A7F0 - a2 * t);
                nw4r::math::VEC3Scale((nw4r::math::VEC3*)&tmp, (const nw4r::math::VEC3*)&c0, lbl_eu_8066A7F0 - a0 * t);
                nw4r::math::VEC3Add((nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&tmp);
                mProbe->r = (u8)out.x;
                mProbe->g = (u8)out.y;
                mProbe->b = (u8)out.z;
                return true;
            }
            mProbe->r = pc2->r;
            mProbe->g = pc2->g;
            mProbe->b = pc2->b;
            return true;
        }
        // vertical-line crossing of edge (v0, v2)
        f32 a0 = ml::math::abs(v0x);
        f32 a2 = ml::math::abs(v2x);
        f32 t = lbl_eu_8066A7F0 / (a0 + a2);
        f32 w2 = lbl_eu_8066A7F0 - a2 * t;
        f32 w0 = lbl_eu_8066A7F0 - a0 * t;
        nw4r::math::VEC3Scale((nw4r::math::VEC3*)&outSlot[i], (const nw4r::math::VEC3*)&c2, w2);
        nw4r::math::VEC3Scale((nw4r::math::VEC3*)&tmp, (const nw4r::math::VEC3*)&c0, w0);
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&outSlot[i], (const nw4r::math::VEC3*)&outSlot[i], (const nw4r::math::VEC3*)&tmp);
        yCross[i] = v2->y + (a2 * t) * (v0->y - v2->y);
        i++;
    }

    // Blend the two vertical-crossing colors by the position of pos.z between
    // their crossing heights.
    {
        f32 d0 = ml::math::abs(yCross[0] - mProbe->z);
        f32 d1 = ml::math::abs(yCross[1] - mProbe->z);
        f32 t = lbl_eu_8066A7F0 / (d0 + d1);
        nw4r::math::VEC3Scale((nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&outSlot[0], lbl_eu_8066A7F0 - d0 * t);
        nw4r::math::VEC3Scale((nw4r::math::VEC3*)&tmp, (const nw4r::math::VEC3*)&outSlot[1], lbl_eu_8066A7F0 - d1 * t);
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&out, (const nw4r::math::VEC3*)&tmp);
        mProbe->r = (u8)out.x;
        mProbe->g = (u8)out.y;
        mProbe->b = (u8)out.z;
    }
    return true;
}

// createSlotFromPool: allocate a 0x2c-byte slot from the draw-list buffer when at
// least 0x12c bytes remain, prepend it to the buffer's chain, then set the
// buffer's flag byte from the shared state global (bit 2 -> 0x20, bit 3 ->
// 0x40, base 2).
void mpfsys::MPFDrawDisplayList::createSlotFromPool(MPFDrawListHdr* hdr) {
    u32 off = (hdr->field_0x28 << 4) + 0x2c;
    if (hdr->field_0x0 >= off + 0x12c) {
        MPFDrawSlot* node = (MPFDrawSlot*)((u8*)hdr + off);
        memset(node, 0, 0x2c);
        node->field_0x0 = hdr->field_0x0 - off;
        if (hdr->field_0x4 != 0) {
            node->next = hdr->field_0x4;
        } else {
            node->next = 0;
        }
        hdr->field_0x4 = node;
        hdr->field_0x0 = off;
    }
    hdr->field_0xe = 2;
    if (MpfTevZModeFlags & 4) {
        hdr->field_0xe = hdr->field_0xe | 0x20;
    } else if (MpfTevZModeFlags & 8) {
        hdr->field_0xe = hdr->field_0xe | 0x40;
    }
}

// updateSlotChain: walk the global slot chain (MpfSlotChainHead).  Slots marked
// in-use (bit 0) are freed unless bit 3 is set or the this+0x3c gate is open
// (then the slot key is merged into the previous slot); free slots are
// re-marked in-use, with the bit-2 transition gated on the mask argument.
void mpfsys::MPFDrawDisplayList::updateSlotChain(u32 mask) {
    MPFDrawSlot* slot = MpfSlotChainHead;
    MPFDrawSlot* prev = 0;
    while (slot != 0) {
        u8 flags = slot->field_0xe;
        if (flags & 1) {
            if (flags & 4) {
                if (!(flags & 8) || mGate != 0) {
                    slot->field_0xe = 0;
                    if (prev && !(prev->field_0xe & 2)) {
                        prev->next = slot->next;
                        prev->field_0x0 += slot->field_0x0;
                        slot = prev;
                    }
                } else {
                    slot->field_0xe = flags & 0xF7;
                }
            } else {
                if (flags & 2) {
                    if (mask & (1 << slot->field_0xc)) {
                        slot->field_0xe = flags & 0xF3;
                    } else {
                        slot->field_0xe = flags | 4;
                    }
                } else {
                    slot->field_0xe = flags | 4;
                }
            }
        } else {
            if (flags & 2) {
                slot->field_0xe = flags & 0xF3;
            }
            slot->field_0xe |= 1;
        }
        prev = slot;
        slot = slot->next;
    }
}

// setupDrawCmds: prepare a draw-list command.  Format 0xfc copies the whole
// 0x300-byte slot; otherwise the destination buffer is offset into the
// this+0x2c arena, the size is rounded up to a 32-byte boundary, the source
// is memcpy'd from the this+0x28 arena and the tail is zero-filled.
void mpfsys::MPFDrawDisplayList::setupDrawCmds(MPFDrawCmd* arg) {
    if (arg->field_0x4 == 0xfc) {
        u16 idx = arg->field_0x0;
        u32 sz = 0x300;
        u32 prod = idx * sz;
        u8* src = mSrcArena;
        arg->field_0xc = sz;
        arg->field_0x18 = src + prod;
    } else {
        if (arg->field_0x2 & 2) {
            arg->field_0x18 = &mDstArena[arg->field_0x0 * 0x600 + 0x300];
        } else {
            arg->field_0x18 = &mDstArena[arg->field_0x0 * 0x600];
        }
        s32 n = (arg->field_0x4 + 1) * 3;
        if (n & 0x1f) {
            arg->field_0xc = n + (0x20 - (n & 0x1f));
        } else {
            arg->field_0xc = n;
        }
        memcpy(arg->field_0x18, &mSrcArena[arg->field_0x0 * 0x300], arg->field_0xc);
        while (n < arg->field_0xc) {
            arg->field_0x18[n] = 0;
            n++;
        }
        arg->field_0x18[2] = (u8)arg->field_0x4;
    }
}

// drawPlainList: draw the plain (no vertex color) display list.  Walks the
// MPFDrawCfg entry array (0xcc0-byte stride) for the node chain attached at
// self+0x04, submitting each enabled entry's position/color arrays and its
// display list.
//
// Residual vs retail (17 mismatches @ last build): retail recomputes the
// entry base each iteration (add r24,r27,r31) while MWCC insistently turns
// this source into a loop-carried pointer (or-copy + +=1 step).  Recompute
// forms instead trigger strength reduction (cursor steals r31); declaration
// order here is required for the retail register map (off=r31 .. entry=r24).
void mpfsys::MPFDrawDisplayList::drawPlainList() {
    // Declaration order drives MWCC's preserved-register assignment (first
    // declared takes the highest GPR), so the walk state is declared in
    // retail allocation order: off, posOff, clrOff, dataBase, entries,
    // count, i, entry.
    MPFDrawCfg* cfg = (MPFDrawCfg*)MpfDrawWalkConfig;
    MPFDrawNode* chain = mNode;
    u8* base = sMpfDrawDataBase;
    u32 off;
    u32 posOff;
    u32 clrOff;
    MPFDrawData* dataBase = (MPFDrawData*)(base + chain->field_0x0);
    MPFDispEntry* entries = cfg->field_0x10;
    s32 count;
    s32 i;
    MPFDispEntry* entry;

    if (cfg->field_0x8 & 1) {
        count = cfg->field_0x0;
    } else {
        if (!(cfg->field_0x8 & 4)) return;
        count = cfg->field_0x4;
        // Element-pointer scaling emits the plain mulli/add shape.
        entries += cfg->field_0xc;
    }
    if (count == 0) return;

    mpfsys::UnkClass_80471EC8::setupGfxMode5();
    mpfsys::UnkClass_80471EC8::disableAlphaBlend();
    mpfsys::UnkClass_80471EC8::disableZMode();

    off = 0;
    entry = entries;
    for (i = 0; i < count; i++) {
        posOff = off + 0x20;
        clrOff = posOff + 0xbe0;
        if (!(entry->field_0x2 & 2)) {
            // The per-item data address is recomputed at every use (matches retail).
            mpfsys::UnkClass_80471EC8::bindTexture(
                dataBase[entry->field_0x0].field_0x14, dataBase[entry->field_0x0].field_0x1c);
            mpfsys::UnkClass_80471EC8::setFogIndex(dataBase[entry->field_0x0].field_0x19);
            if (dataBase[entry->field_0x0].field_0x10 & 8) {
                mpfsys::UnkClass_80471EC8::applyAmbient();
            } else {
                mpfsys::UnkClass_80471EC8::resetAmbient();
            }
            GXSetArray(GX_VA_POS, (u8*)entries + posOff, 12);
            GXSetArray(GX_VA_CLR0, (u8*)entries + clrOff, 3);
            GXCallDisplayList(entry->field_0x18, entry->field_0xc);
        }
        off += sizeof(MPFDispEntry);
        entry += 1;
    }
}

// drawColoredList: draw the vertex-colored display list.  Same walk as
// drawPlainList but for entries with bit 1 set, with the color TEV alpha
// inputs reconfigured up front.
//
// Declaration order drives MWCC's preserved-register assignment (first
// declared takes the highest GPR); retail map is off=r31 .. entry=r24.
void mpfsys::MPFDrawDisplayList::drawColoredList() {
    s32 flags;
    MPFDrawCfg* cfg = (MPFDrawCfg*)MpfDrawWalkConfig;
    MPFDrawNode* chain = mNode;
    u8* base = sMpfDrawDataBase;
    flags = cfg->field_0x8;
    u32 off;
    u32 posOff;
    u32 clrOff;
    MPFDrawData* dataBase = (MPFDrawData*)(base + chain->field_0x0);
    // Integer base keeps the per-iteration recompute as a plain add (MWCC
    // otherwise turns the pointer sum into a loop-carried cursor).
    u32 entriesAddr = (u32)cfg->field_0x10;
    s32 count;
    s32 i;

    if (flags & 1) {
        count = cfg->field_0x0;
    } else {
        if (!(flags & 4)) return;
        count = cfg->field_0x4;
        // Element scaling emits the plain mulli/add shape.
        entriesAddr += cfg->field_0xc * sizeof(MPFDispEntry);
    }
    if (count == 0) return;

    mpfsys::UnkClass_80471EC8::setupGfxMode5();
    mpfsys::UnkClass_80471EC8::enableAlphaBlend();
    mpfsys::UnkClass_80471EC8::enableZMode();
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);

    i = 0;
    off = 0;
    while (i < count) {
        MPFDispEntry* entry = (MPFDispEntry*)(entriesAddr + off);
        // Array offsets are formed before the enable test (matches retail).
        posOff = off + 0x20;
        clrOff = posOff + 0xbe0;
        if (entry->field_0x2 & 2) {
            // The per-item data address is recomputed at every use (matches retail).
            mpfsys::UnkClass_80471EC8::bindTexture(
                dataBase[entry->field_0x0].field_0x14, dataBase[entry->field_0x0].field_0x1c);
            mpfsys::UnkClass_80471EC8::setFogIndex(dataBase[entry->field_0x0].field_0x19);
            if (dataBase[entry->field_0x0].field_0x10 & 8) {
                mpfsys::UnkClass_80471EC8::applyAmbient();
            } else {
                mpfsys::UnkClass_80471EC8::resetAmbient();
            }
            GXSetArray(GX_VA_POS, (u8*)(entriesAddr + posOff), 12);
            GXSetArray(GX_VA_CLR0, (u8*)(entriesAddr + clrOff), 3);
            GXCallDisplayList(entry->field_0x18, entry->field_0xc);
        }
        off += sizeof(MPFDispEntry);
        i++;
    }
}

// writeDispList: walk the slot chain (this+0x58), probe-test each slot's
// position against the moving display range, and emit per-layer display-list
// quads.  Called from paintDrawNode with the destination entries, the entry
// counter and the counter limit.
//
// Each probe's proximity counter (MPFDrawProbe.counter) decays toward the
// band edges; the emitted quad corners are probe + arena[0..1] and
// probe + arena[i .. i+1] with the arena index derived from the probe colour
// sum, so consecutive quads tile the arena buffer.
void mpfsys::MPFDrawDisplayList::writeDispList(MPFDispEntryFull* dst, s32* counter, s32 limit) {
    MPFDrawNode* node = mNode;
    s32 prevLayer = -1;
    // Retail keeps the item base in a stack home (sp+0x3c) across the
    // outer loop iterations.
    MPFBillItem* itemBase = (MPFBillItem*)(sMpfDrawDataBase + node->field_0x0);
    Vec* arena = (Vec*)Coli_GetBitTable_5A68();
    s32 countB = 0;
    s32 countA = 8;
    Vec diff;
    Vec tmp;
    MPFDrawSlot* slot = mSlotHead;
    f32 layerScale = sMpfsysDrawState->mLayerScale;
    f32 foldedScale = sMpfsysDrawState->mFoldedLayerScale;
    MPFDispEntryFull* pendingA = 0;
    MPFDispEntryFull* pendingB = 0;
    f32 zero = 0.0f;
    f32 one = lbl_eu_8066A7F0;
    f32 alphaMax = 255.0f;
    const nw4r::math::VEC3* ref = (const nw4r::math::VEC3*)&sMpfProbeRefVec3;
    const nw4r::math::VEC3* coeff = (const nw4r::math::VEC3*)&sColiProbeCoefVec;

    while (slot != 0) {
        if (slot->checkProbeRange()) {
            s32 layer = slot->field_0xc;
            MPFBillItem* item = &itemBase[layer]; 
            if (!(sMpfDispListBitMaskTable[item->field_0x34 >> 5] & (1u << (item->field_0x34 & 31)))) {
                f32 outerR = item->field_0x30;
                f32 innerR;
                if (layerScale > outerR) {
                    outerR = layerScale;
                    innerR = foldedScale;
                } else {
                    innerR = item->field_0x38;
                }
                f32 ringWidth = outerR - innerR;
                f32 outerR2 = outerR * outerR;
                f32 innerR2 = innerR * innerR;
                f32 invRingWidth = one / ringWidth;

                if (prevLayer != layer) {
                    if (pendingA != 0) {
                        this->setupDrawCmds((MPFDrawCmd*)pendingA);
                        pendingA = 0;
                    }
                    if (pendingB != 0) {
                        this->setupDrawCmds((MPFDrawCmd*)pendingB);
                        pendingB = 0;
                    }
                    if (limit <= *counter && pendingA == 0 && pendingB == 0) {
                        return;
                    }
                    mpfsys::MPFDrawDisplayList::scanBillboard(item, arena, &countA, &countB);
                    prevLayer = layer;
                    u32 fv = item->flags;
                    u32 altEntry = (fv & 1) ? 0 : 1;   // odd flag word selects the alternate entry
                    (void)altEntry;
                }

                // Inner walk over the slot's probe array (0x10-byte stride).
                f32 slotRange2 = slot->field_0x24 * slot->field_0x24;
                MPFDrawProbe* probe = &slot->probes[0];
                f32 probeRadius = item->field_0x2c;
                s32 k = 0;
                u16 probeCount = slot->field_0x28;
                for (; k < probeCount; k++, probe++) {
                    s32 shade;
                    MPFDispEntryFull* entry;
                    bool emit = false;
                    if (slot->field_0xe & 4) {
                        if (probe->counter != 0) {
                            nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff, (const nw4r::math::VEC3*)probe, ref);
                            f32 dot = nw4r::math::VEC3Dot(coeff, (const nw4r::math::VEC3*)&diff);
                            if (dot <= zero) {
                                probe->counter = 0;
                            } else {
                                f32 along = dot * sBillboardProbeScaleA;
                                f32 rad = along * sBillboardProbeScaleB + probeRadius;
                                nw4r::math::VEC3Scale((nw4r::math::VEC3*)&tmp, coeff, along);
                                nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff, (const nw4r::math::VEC3*)&diff, (const nw4r::math::VEC3*)&tmp);
                                f32 d2 = nw4r::math::VEC3LenSq((const nw4r::math::VEC3*)&diff);
                                if (d2 <= rad * rad) {
                                    probe->counter = 0;
                                } else {
                                    probe->counter--;
                                    shade = (probe->counter << 4) + probe->counter;
                                    slot->field_0xe |= 8;
                                    emit = true;
                                }
                            }
                        }
                    } else {
                        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff, (const nw4r::math::VEC3*)probe, ref);
                        f32 dist2 = nw4r::math::VEC3LenSq((const nw4r::math::VEC3*)&diff);
                        if (slotRange2 > dist2) {
                            if (probeRadius < dist2) {
                                f32 dot = nw4r::math::VEC3Dot(coeff, (const nw4r::math::VEC3*)&diff);
                                if (dot <= zero) {
                                    probe->counter = 15;
                                    continue;
                                }
                                f32 along = dot * sBillboardProbeScaleA;
                                f32 rad = along * sBillboardProbeScaleB + probeRadius;
                                nw4r::math::VEC3Scale((nw4r::math::VEC3*)&tmp, coeff, along);
                                nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff, (const nw4r::math::VEC3*)&diff, (const nw4r::math::VEC3*)&tmp);
                                f32 d2 = nw4r::math::VEC3LenSq((const nw4r::math::VEC3*)&diff);
                                if (d2 <= rad * rad) {
                                    probe->counter = 15;
                                    continue;
                                }
                            }
                            // Inside the band: grow the counter, or compute the
                            // depth-shaded alpha from the ring distance.
                            if (probe->counter < 15) {
                                probe->counter++;
                                shade = (probe->counter << 4) + probe->counter;
                            } else {
                                shade = 0xff;
                            }
                            if (!(dist2 >= outerR2)) {
                                if (dist2 <= innerR2) {
                                    continue;
                                }
                                // Ring band: alpha from the distance to the
                                // inner ring.
                                f32 dist = nw4r::math::FSqrt(dist2);
                                shade = (s32)(alphaMax * invRingWidth * (dist - innerR));
                            }
                            emit = true;
                        } else {
                            // Outside the outer ring: decay the counter.
                            if (probe->counter != 0) {
                                f32 dot = nw4r::math::VEC3Dot(coeff, (const nw4r::math::VEC3*)&diff);
                                if (dot <= zero) {
                                    probe->counter = 0;
                                } else {
                                    f32 along = dot * sBillboardProbeScaleA;
                                    f32 rad = along * sBillboardProbeScaleB + probeRadius;
                                    nw4r::math::VEC3Scale((nw4r::math::VEC3*)&tmp, coeff, along);
                                    nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff, (const nw4r::math::VEC3*)&diff, (const nw4r::math::VEC3*)&tmp);
                                    f32 d2 = nw4r::math::VEC3LenSq((const nw4r::math::VEC3*)&diff);
                                    if (d2 <= rad * rad) {
                                        probe->counter = 0;
                                    } else {
                                        probe->counter--;
                                        shade = (probe->counter << 4) + probe->counter;
                                        emit = true;
                                    }
                                }
                            }
                        }
                    }
                    if (!emit) {
                        continue;
                    }

                    // Acquire the pending entry (main or alternate) for this
                    // alpha class, then write one quad.
                    if (shade == 0xff && (item->flags & 1) == 0) {
                        if (pendingA != 0) {
                            entry = pendingA;
                        } else {
                            if (limit <= *counter) {
                                if (pendingB != 0) {
                                    continue;
                                }
                                return;
                            }
                            (*counter)++;
                            pendingA = dst;
                            dst->field_0x4 = 0;
                            dst->field_0x2 = 0;
                            dst->field_0x10 = (u32)dst->arrayA;
                            dst->field_0x14 = (u32)dst->colors;
                            dst->field_0x8 = 3;
                            dst->field_0x0 = (u16)layer;
                            dst++;
                            entry = pendingA;
                        }
                    } else {
                        if (pendingB != 0) {
                            entry = pendingB;
                        } else {
                            if (limit <= *counter) {
                                if (pendingA != 0) {
                                    continue;
                                }
                                return;
                            }
                            (*counter)++;
                            pendingB = dst;
                            dst->field_0x4 = 0;
                            dst->field_0x10 = (u32)dst->arrayA;
                            dst->field_0x14 = (u32)dst->colors;
                            dst->field_0x8 = 3;
                            dst->field_0x0 = (u16)layer;
                            dst->field_0x2 = 2;
                            dst++;
                            entry = pendingB;
                        }
                    }

                    // Quad emission: colour-summed arena index + rotated corner
                    // adds, then the packed RGB colour word.
                    {
                        u8 pr = probe->r;
                        u8 pg = probe->g;
                        u8 pb = probe->b;
                        s32 idx = (pg + k) + (pb + pr);
                        u32 color = ((u32)(pr >> 2) << 26) | ((u32)pg << 18) | ((u32)pb << 12) | (((u32)shade & 0xFFFFFF) << 6);
                        union { u32 w; u8 b[4]; } col;
                        s32 aidx = (countB & ((idx % countA) << 1)) + 2;
                        Vec* pos = (Vec*)entry->field_0x10;
                        if (idx & 1) {
                            nw4r::math::VEC3Add((nw4r::math::VEC3*)&pos[0], (const nw4r::math::VEC3*)probe, (const nw4r::math::VEC3*)&arena[1]);
                            nw4r::math::VEC3Add((nw4r::math::VEC3*)&pos[1], (const nw4r::math::VEC3*)probe, (const nw4r::math::VEC3*)&arena[aidx + 1]);
                            nw4r::math::VEC3Add((nw4r::math::VEC3*)&pos[2], (const nw4r::math::VEC3*)probe, (const nw4r::math::VEC3*)&arena[aidx]);
                            nw4r::math::VEC3Add((nw4r::math::VEC3*)&pos[3], (const nw4r::math::VEC3*)probe, (const nw4r::math::VEC3*)&arena[0]);
                        } else {
                            nw4r::math::VEC3Add((nw4r::math::VEC3*)&pos[0], (const nw4r::math::VEC3*)probe, (const nw4r::math::VEC3*)&arena[0]);
                            nw4r::math::VEC3Add((nw4r::math::VEC3*)&pos[1], (const nw4r::math::VEC3*)probe, (const nw4r::math::VEC3*)&arena[aidx]);
                            nw4r::math::VEC3Add((nw4r::math::VEC3*)&pos[2], (const nw4r::math::VEC3*)probe, (const nw4r::math::VEC3*)&arena[aidx + 1]);
                            nw4r::math::VEC3Add((nw4r::math::VEC3*)&pos[3], (const nw4r::math::VEC3*)probe, (const nw4r::math::VEC3*)&arena[1]);
                        }
                        entry->field_0x10 = (u32)(pos + 4);
                        col.w = color;
                        u8* cptr = (u8*)entry->field_0x14;
                        cptr[0] = col.b[0];
                        cptr[1] = col.b[1];
                        cptr[2] = col.b[2];
                        entry->field_0x14 = (u32)(cptr + 3);
                        entry->field_0x4 += 4;
                        entry->field_0x8 += 0xc;
                        if (entry->field_0x4 >= 0xfc) {
                            this->setupDrawCmds((MPFDrawCmd*)entry);
                            if (shade == 0xff && (item->flags & 1) == 0) {
                                pendingA = 0;
                            } else {
                                pendingB = 0;
                            }
                        }
                    }
                }
            }
        }
        slot = slot->next;
    }

    if (pendingA != 0) {
        this->setupDrawCmds((MPFDrawCmd*)pendingA);
    }
    if (pendingB != 0) {
        this->setupDrawCmds((MPFDrawCmd*)pendingB);
    }
}

// trackGridStep: regenerate the display-list quads for the given map cell.
// Called from paintDrawNode with the cell index, density mode and scale.  When
// the cell aligns to the density spacing the cell index is advanced and the
// caller retries; otherwise a fresh slot is allocated for every in-range grid
// position and the walk is handed to probeDrawCell.
bool mpfsys::MPFDrawDisplayList::trackGridStep(s32 index, s32 mode, f32 scale) {
    mpfsys::UnkClass_80471EC8* g = sMpfsysDrawState;
    f32* cell = (f32*)((u8*)g + 0x2d20 + index * 0xc);
    f32 oldx = cell[0];
    f32 oldz = cell[2];
    cell[0] = sMpfProbeRefVec3.x;
    s32 ix = (s32)sMpfProbeRefVec3.x;
    s32 iz = (s32)sMpfProbeRefVec3.z;
    s32 step = 1;
    s32 ox = (s32)oldx;
    s32 oz = (s32)oldz;
    cell[2] = sMpfProbeRefVec3.z;

    // Density-gate bits (2/3) in the shared TEV state, selected by mode.
    u32 flag = MpfTevZModeFlags & ~0xCu;
    MpfTevZModeFlags = flag;
    s32 span;
    s32 spacing;
    if (mode < 3) {
        MpfTevZModeFlags = flag | 8;
        span = mode + 1;
        step = 4;
        spacing = 0x28;
    } else if (mode < 6) {
        MpfTevZModeFlags = flag | 4;
        span = (mode - 2) * 2;
        step = 2;
        spacing = 0x14;
    } else {
        span = mode - 2;
        spacing = 0xa;
    }

    // If the reference position aligns to the density spacing on both axes
    // the cell index is advanced and this call bails out early.
    if (ix - (ix / spacing) * spacing == ox - (ox / spacing) * spacing &&
        iz - (iz / spacing) * spacing == oz - (oz / spacing) * spacing) {
        MPFDrawNode* node = mNode;
        s16 next = g->mCellIndex + 1;
        if (node->field_0x4 <= (u32)next) {
            next = 0;
        }
        g->mCellIndex = next;
        return true;
    }

    // Two alternating fast-cast slots (retail pre-stores both 0x43300000
    // headers once and reuses slot A/B for every int->float conversion).
    S32Cast cvtA;
    S32Cast cvtB;
    cvtA.w[0] = 0x43300000u;
    cvtB.w[0] = 0x43300000u;

    // Fast-cast the spacing and validate the probe disc; degenerate spacing
    // raises the retail diagnostic and the normalized radius falls back to 0.
    f32 cellSize = s32ToF32_a808(spacing, &cvtA);
    f32 sq = cellSize * cellSize;
    f32 dd = cellSize * cellSize + sq;
    f32 norm = nw4r::math::FSqrt(dd);
    f32 discRadius = norm * 2.0f;

    s32 gridDim = ((s32)(scale / cellSize) + 4) * 2;
    f32 rangeSq = (scale + discRadius) * (scale + discRadius);
    s32 scatterCount = span * span;
    s32 halfExtent = spacing * (gridDim / 2);
    s32 tileX = ix / 10;
    s32 rz = iz / 10;
    s32 startX = ix - halfExtent;
    s32 startZ = iz - halfExtent;
    s32 halfRange = (gridDim * step) / 2;
    s32 baseCellX = tileX + 0x2710 - halfRange;
    s32 baseCellZ = rz + 0x2710 - halfRange;
    f32 originX = s32ToF32_a808(startX, &cvtB);
    f32 originZ = s32ToF32_a808(startZ, &cvtA);

    // Bit array of grid positions claimed by surviving slots.
    u32* bits = (u32*)Coli_GetBitTable_5A68();
    DCZeroRange((void*)bits, (((gridDim * gridDim) >> 5) + 1) * 4);

    // Claim every in-range slot's grid position, then deactivate the slots
    // whose probe disc falls inside the refreshed radius.
    {
        const u32 one = 1;
        MPFDrawSlot* slot = MpfSlotChainHead;
        while (slot != 0) {
            if ((slot->field_0xe & 2) && slot->field_0xc == (u8)index) {
                f32 dx = slot->field_0x1c - sMpfProbeRefVec3.z;
                f32 dz = slot->field_0x14 - sMpfProbeRefVec3.x;
                f32 rr = slot->field_0x24 + discRadius;
                f32 d2 = dx * dx + dz * dz;
                if (d2 <= rr * rr) {
                    slot->field_0xe &= (u8)~one;
                }
                s32 bx = (baseCellX - slot->field_0x10) / step;
                s32 bz = (baseCellZ - slot->field_0x12) / step;
                s32 bit = gridDim * bx + bz;
                bits[bit >> 5] |= one << (bit & 31);
            }
            slot = slot->next;
        }
    }

    f32 subStep = cellSize / s32ToF32_a808(span, &cvtB);
    f32 subOffset = 0.5f * subStep - cellSize;
    f32 half = 0.5f;
    f32 hundredth = 0.01f;
    f32 quarter = 0.25f;
    s32 bitBase = 0;
    s32 slotVal = 0;
    s32 drawCount = 0;
    s32 gridZOff = 0;
    s32 rowOff = 0;

    bool aborted = false;
    for (s32 row = 0; row < gridDim; row++) {
        f32 cellX = s32ToF32_a808(row, &cvtA) * cellSize + originX;
        f32 cellDx = half * cellSize + cellX - sMpfProbeRefVec3.x;
        s32 rowBase = bitBase;
        s32 vx = baseCellX + rowOff;
        for (s32 col = 0; col < gridDim; col++, gridZOff += step) {
            f32 cellZ = s32ToF32_a808(col, &cvtB) * cellSize + originZ;
            f32 dz = half * cellSize + cellZ - sMpfProbeRefVec3.z;
            s32 bitOff = col + rowBase;
            if (bits[bitOff >> 5] & (1u << (bitOff & 31))) {
                continue;
            }
            if (cellDx * cellDx + dz * dz > rangeSq) {
                continue;
            }
            {
                MPFDrawSlot* slot = this->allocateDrawSlot(
                    scatterCount, index, 0, (u16)vx, (u16)(baseCellZ + gridZOff), cellX, cellZ);
                mCurSlot = slot;
                if (slot == 0) {
                    aborted = true;
                    break;
                }
                mProbe = &slot->probes[0];
                slot->field_0x24 = scale;
                f32 cellMaxX = cellX + cellSize;
                f32 cellMaxZ = cellZ + cellSize;
                MPFDrawNode* node = mNode;
                s32 walked = 0;
                if (node->field_0x34 <= cellMaxX && node->field_0x2c <= cellX &&
                    node->field_0x38 <= cellMaxZ && node->field_0x30 <= cellZ) {
                    mBoundsMinX = cellX;
                    mBoundsMinZ = cellZ;
                    mBoundsMaxX = cellMaxX;
                    mBoundsMaxZ = cellMaxZ;
                    walked = this->probeDrawCell(mCells);
                }
                if (walked) {
                    // Grid walk hit: scatter billboards over the fresh quad.
                    s32 kind = mItem->field_0x17;
                    if (kind == 1) {
                        // Jittered scatter: two draws per billboard, the jitter
                        // scaled by the span-normalized step.
                        f32 jitterScale = hundredth * (half * subStep);
                        for (s32 i = 0; i < scatterCount; i++) {
                            s32 rv = rand();
                            f32 base = subStep * s32ToF32_a808(i % span, &cvtB) + cellX - subOffset;
                            mProbe->x = jitterScale * s32ToF32_a808(rv % 100, &cvtA) + (base - quarter * subStep);
                            s32 rv2 = rand();
                            f32 base2 = subStep * s32ToF32_a808(i % span, &cvtB) + cellZ - subOffset;
                            mProbe->z = jitterScale * s32ToF32_a808(rv2 % 100, &cvtA) + (base2 - quarter * subStep);
                            if (this->walkDrawCells()) {
                                break;
                            }
                        }
                    } else if (kind == 2) {
                        // Uniform random scatter across the quad.
                        f32 jitterScale = hundredth * subStep;
                        for (s32 i = 0; i < scatterCount; i++) {
                            mProbe->x = jitterScale * s32ToF32_a808(rand() % (span * 100), &cvtA) + cellX - subOffset;
                            mProbe->z = jitterScale * s32ToF32_a808(rand() % (span * 100), &cvtB) + cellZ - subOffset;
                            if (this->walkDrawCells()) {
                                break;
                            }
                        }
                    } else {
                        // Deterministic sweep along the span diagonal.
                        for (s32 i = 0; i < scatterCount; i++) {
                            mProbe->x = subStep * s32ToF32_a808(i % span, &cvtA) + cellX - subOffset;
                            mProbe->z = subStep * s32ToF32_a808(i / span, &cvtB) + i - subOffset;
                            if (this->walkDrawCells()) {
                                break;
                            }
                        }
                    }
                    if (mCurSlot == 0) {
                        aborted = true;
                        break;
                    }
                    if (mCurSlot->field_0x28 == 0 && mBestSlot != 0) {
                        MPFDrawSlot* cur = mCurSlot;
                        MPFDrawSlot* best = mBestSlot;
                        best->field_0x28 = (u16)slotVal;
                        best->field_0x2a = (u16)slotVal;
                        best->field_0xc = cur->field_0xc;
                        best->field_0xd = cur->field_0xd;
                        best->field_0x10 = cur->field_0x10;
                        best->field_0x12 = cur->field_0x12;
                        best->field_0x14 = cur->field_0x14;
                        best->field_0x1c = cur->field_0x1c;
                        best->field_0x18 = cur->field_0x18;
                        best->field_0x20 = cur->field_0x20;
                        best->field_0x24 = cur->field_0x24;
                        mCurSlot = best;
                    }
                    this->createSlotFromPool((MPFDrawListHdr*)mCurSlot);
                } else {
                    // Walk missed: splice in the best-fit slot and advance it.
                    if (mBestSlot != 0) {
                        MPFDrawSlot* best = mBestSlot;
                        best->field_0x28 = (u16)slotVal;
                        best->field_0x2a = (u16)slotVal;
                        best->field_0xc = slot->field_0xc;
                        best->field_0xd = slot->field_0xd;
                        best->field_0x10 = slot->field_0x10;
                        best->field_0x12 = slot->field_0x12;
                        best->field_0x14 = slot->field_0x14;
                        best->field_0x1c = slot->field_0x1c;
                        best->field_0x18 = slot->field_0x18;
                        best->field_0x20 = slot->field_0x20;
                        best->field_0x24 = slot->field_0x24;
                        mCurSlot = best;
                    }
                    this->createSlotFromPool((MPFDrawListHdr*)mCurSlot);
                }
                drawCount++;
                if (drawCount > 0x14 && mGate == 0) {
                    aborted = true;
                    break;
                }
            }
        }
        if (aborted) {
            break;
        }
        bitBase += gridDim;
        rowOff += step;
    }

    // Scan finished or aborted: park the cell and move on to the next one.
    cell[0] = -10000.0f;
    cell[2] = -10000.0f;
    {
        MPFDrawNode* node = mNode;
        s16 next = g->mCellIndex + 1;
        if (node->field_0x4 <= (u32)next) {
            next = 0;
        }
        g->mCellIndex = next;
    }
    return false;
}

// buildDrawItem: regenerate the display-list quads for the given map cell,
// with an interpolated half-step refinement between the density rows.  Called
// from paintDrawNode with the cell index, density mode and scale.
bool mpfsys::MPFDrawDisplayList::buildDrawItem(s32 index, s32 mode, f32 scale) {
    mpfsys::UnkClass_80471EC8* g = sMpfsysDrawState;
    // Two persistent int->float bit-cast slots (retail stores both 0x43300000
    // headers once in the prologue and only rewrites the low word).
    S32Cast cvtA;
    S32Cast cvtB;
    cvtA.w[0] = 0x43300000u;
    cvtB.w[0] = 0x43300000u;
    f32* cell = (f32*)((u8*)g + 0x2d20 + index * 0xc);
    f32 refx = sMpfProbeRefVec3.x;
    f32 refz = sMpfProbeRefVec3.z;
    f32 oldx = cell[0];
    f32 oldz = cell[2];
    cell[0] = refx;
    cell[2] = refz;
    s32 ix = (s32)refx;
    s32 iz = (s32)refz;
    s32 ox = (s32)oldx;
    s32 oz = (s32)oldz;
    f32 radius = scale;

    f32 cellSize = 10.0f;
    f32 probeRef = 200.0f;
    f32 probeMargin = probeRef * nw4r::math::FrSqrt(probeRef);
    f32 excess = scale - 30.0f;

    if (ix - ix % 10 == ox - ox % 10 && iz % 10 == oz % 10) {
        s16 next = g->mCellIndex + 1;
        if (next >= (s32)mNode->field_0x4) {
            next = 0;
        }
        g->mCellIndex = next;
        return true;
    }

    // Density step selection from the scale/fallback comparison.
    s32 subSteps;
    if (excess <= 0.0f) {
        subSteps = 2;
    } else if (excess <= 70.0f) {
        subSteps = (mode > 8) ? 4 : 3;
    } else if (radius <= 100.0f) {
        subSteps = (mode > 8) ? 5 : 4;
    } else {
        s32 v = mode ^ 6;
        subSteps = 4 + (((v >> 1) - (v & mode)) < 0 ? 1 : 0);
    }

    // Probe spacing factor for the step-count rows.
    f32 stepRatio = 0.0f;
    if (subSteps >= 3) {
        stepRatio = 0.5f * s32ToF32_a808(subSteps, &cvtA) /
              s32ToF32_a808(subSteps - 2, &cvtB);
    }

    s32 gridDim = ((s32)(radius / cellSize) + 1) * 2;
    s32 modeSq = mode * mode;
    s32 randRange = mode * 100;
    f32 magic = lbl_eu_8066A808;
    s32 snapX = ix - ix % 10;
    s32 snapZ = iz - iz % 10;
    s32 fracX = ix % 10;
    s32 fracZ = iz % 10;

    // Bit array of already-placed quads (size in bytes, rounded up to a word).
    u32* bits = (u32*)Coli_GetBitTable_5A68();
    s32 bitBytes = (((subSteps * gridDim * gridDim) >> 5) + 1) * 4;
    DCZeroRange((void*)bits, bitBytes);
    // Scatter stride/count for the index chain below.
    s32 pickStride = mode * (mode / 2 + 1) + 1;

    // Clear existing slots inside the new probe radius.
    {
        MPFDrawSlot* slot = MpfSlotChainHead;
        while (slot != 0) {
            if ((slot->field_0xe & 2) && slot->field_0xc == (u8)index) {
                s32 u = slot->field_0x10 - snapX;
                s32 v = slot->field_0x12 - snapZ;
                if (u >= 0 && v >= 0 && u < gridDim && v < gridDim) {
                    if (slot->field_0xe & 0x10) {
                        s32 n = subSteps;
                        for (s32 i = 0; i < n; i++) {
                            s32 bit = (v + i * gridDim) * gridDim + u;
                            bits[bit >> 5] |= 1u << (bit & 31);
                        }
                    } else {
                        s32 bit = v * gridDim + u;
                        bits[bit >> 5] |= 1u << (bit & 31);
                    }
                    // Probe the quad distance and clear the slot if inside.
                    f32 dx = slot->field_0x1c - sMpfProbeRefVec3.z;
                    f32 dz = slot->field_0x14 - sMpfProbeRefVec3.x;
                    f32 d2 = dx * dx + dz * dz;
                    f32 rr = slot->field_0x24 + probeMargin;
                    if (d2 <= rr * rr) {
                        slot->field_0xe &= ~1u;
                    }
                }
            }
            slot = slot->next;
        }
    }

    // Grid walk.  Position bases mirror the retail stack-slot scheme:
    // originX = half cell + floor10(ix), originZ/subStep = the z ramp bases,
    // xb/zb are the 10000-offset integer bases shared by both axes.
    f32 hundredth = 0.01f;
    f32 quarter = 0.25f;
    f32 half = 0.5f;
    f32 originX = half * cellSize + (f32)snapX;
    f32 originZ = half * cellSize + (f32)(snapZ - gridDim / 2 * 10);
    f32 snapZf = (f32)snapZ;
    f32 subStep = cellSize / (f32)(snapZ - gridDim / 2 * 10);
    f32 subOffset = -(half * subStep) + cellSize;
    s32 xb = snapX / 10 + 10000 - gridDim / 2;
    s32 zb = snapZ / 10 + 10000 - gridDim / 2;
    s32 halfModeSq = modeSq >> 1;
    s32 placed = 0;

    for (s32 zz = 0; zz < gridDim; zz++) {
        cvtA.w[1] = (u32)zz ^ 0x80000000u;
        f32 cellX = (f32)(cvtA.d - magic) * cellSize + originX;
        f32 cellDx = cellX - (f32)snapX;
        s32 cellIdX = xb + zz;
        for (s32 xx = 0; xx < gridDim; xx++) {
            cvtB.w[1] = (u32)xx ^ 0x80000000u;
            f32 cellZ = (f32)(cvtB.d - magic) * cellSize + originZ;
            f32 cellDz = cellZ - snapZf;
            s32 cellIdZ = zb + xx;
            s32 bitRow = 0;
            s32 extraIdx = 0;
            for (s32 s = 0; s < subSteps; s++) {
                s32 bit = (zz + bitRow) * gridDim + xx;
                if (bits[bit >> 5] & (1u << (bit & 31))) {
                    continue;
                }
                // Interpolated position for this sub-step.
                f32 stepRadius;
                if (s == 0) {
                    stepRadius = radius;
                } else if (s == subSteps - 1) {
                    stepRadius = 30.0f;
                } else {
                    cvtA.w[1] = (u32)(s - 1) ^ 0x80000000u;
                    stepRadius = -half * excess + radius + stepRatio * (f32)(cvtA.d - magic);
                }
                if (cellDx * cellDx + cellDz * cellDz > (stepRadius + probeMargin) * (stepRadius + probeMargin)) {
                    continue;
                }
                {
                    // Row reduction: two halve-and-subtract chains over the
                    // squared density mode produce the quad index pair.
                    s32 rr;
                    s32 rv;
                    if (s == subSteps - 1) {
                        rr = modeSq;
                        s32 t = halfModeSq;
                        for (s32 i = 1; i < subSteps; i++) {
                            t >>= 1;
                            rr -= t;
                        }
                        rv = modeSq - rr;
                    } else {
                        rr = modeSq;
                        rv = 0;
                        for (s32 i = s; i < subSteps; i++) {
                            rr >>= 1;
                            rv += rr;
                        }
                        rv = rr + halfModeSq - rv;
                    }
                    MPFDrawSlot* slot = this->allocateDrawSlot(
                        rr, index, extraIdx, (u16)cellIdX,
                        (u16)cellIdZ, cellX, cellZ);
                    mCurSlot = slot;
                    if (slot == 0) {
                        cell[0] = -10000.0f;
                        cell[2] = -10000.0f;
                        return false;
                    }
                    if (s == 0) {
                        // Row start: bound the walk and hand it over.
                        f32 cellMaxX = cellX + cellSize;
                        MPFDrawNode* node = mNode;
                        if (node->field_0x34 <= cellMaxX && node->field_0x2c <= cellX &&
                            node->field_0x38 <= cellZ && node->field_0x30 <= cellZ) {
                            mBoundsMinX = cellX;
                            mBoundsMinZ = cellZ;
                            mBoundsMaxX = cellMaxX;
                            mBoundsMaxZ = cellZ;
                            if (this->probeDrawCell(mCells)) {
                                placed++;
                                if (placed > 0x14 && mGate == 0) {
                                    cell[0] = -10000.0f;
                                    cell[2] = -10000.0f;
                                    return false;
                                }
                                continue;
                            }
                        }
                        // Merge the best-fit slot and advance the walk.
                        if (mBestSlot != 0) {
                            MPFDrawSlot* best = mBestSlot;
                            best->field_0x28 = 0;
                            best->field_0x2a = 0;
                            best->field_0xc = slot->field_0xc;
                            best->field_0xd = slot->field_0xd;
                            best->field_0x10 = slot->field_0x10;
                            best->field_0x12 = slot->field_0x12;
                            best->field_0x14 = slot->field_0x14;
                            best->field_0x1c = slot->field_0x1c;
                            best->field_0x18 = slot->field_0x18;
                            best->field_0x20 = slot->field_0x20;
                            best->field_0x24 = slot->field_0x24;
                            mCurSlot = best;
                        }
                        this->createSlotFromPool((MPFDrawListHdr*)mCurSlot);
                        if (mItem->field_0x17 != 1 && mItem->field_0x17 != 2) {
                            // Deterministic sub-grid: index v picks a cell;
                            // its /mode and %mode parts give the z/x offsets.
                            s32 cnt = 0;
                            while (cnt < rr) {
                                s32 v = cellIdX + (cnt + rv) * pickStride;
                                s32 m = v % modeSq;
                                mProbe->x = subStep * (m % mode) + cellX - subOffset;
                                mProbe->z = subStep * (m / mode) + cellZ - subOffset;
                                if (this->walkDrawCells()) {
                                    break;
                                }
                                cnt++;
                            }
                        } else if (mItem->field_0x17 == 1) {
                            // Jittered: deterministic base plus a
                            // rand()%100 term scaled by A820*A814*step.
                            f32 ramp = hundredth * half * subStep;
                            s32 cnt = 0;
                            while (cnt < rr) {
                                s32 v = cellIdX + (cnt + rv) * pickStride;
                                s32 m = v % modeSq;
                                s32 q = m % mode;
                                s32 rnd1 = rand() % 100;
                                mProbe->x = subStep * q + cellX - subOffset - quarter * subStep +
                                                   ramp * s32ToF_a808(rnd1);
                                s32 rnd2 = rand() % 100;
                                mProbe->z = subStep * q + cellZ - subOffset - quarter * subStep +
                                                   ramp * s32ToF_a808(rnd2);
                                if (this->walkDrawCells()) {
                                    break;
                                }
                                cnt++;
                            }
                        } else {
                            // Fully random over mode*100 positions.
                            f32 ramp = hundredth * subStep;
                            s32 cnt = 0;
                            while (cnt < rr) {
                                s32 rnd1 = rand() % randRange;
                                mProbe->x = ramp * s32ToF_a808(rnd1) + cellX - subOffset;
                                s32 rnd2 = rand() % randRange;
                                mProbe->z = ramp * s32ToF_a808(rnd2) + cellZ - subOffset;
                                if (this->walkDrawCells()) {
                                    break;
                                }
                                cnt++;
                            }
                        }
                        placed++;
                        if (placed > 0x14 && mGate == 0) {
                            cell[0] = -10000.0f;
                            cell[2] = -10000.0f;
                            return false;
                        }
                    } else {
                        // Sub-step: just position and store the slot.
                        mProbe = &slot->probes[0];
                        slot->field_0x24 = stepRadius;
                        this->createSlotFromPool((MPFDrawListHdr*)slot);
                    }
                }
            }
        }
    }

    cell[0] = -10000.0f;
    cell[2] = -10000.0f;
    s16 next = g->mCellIndex + 1;
    if (next >= (s32)mNode->field_0x4) {
        next = 0;
    }
    g->mCellIndex = next;
    return false;
}

// probeDrawCell: recursively walk the cell grid region bounded by the
// current bounds (this+0x40..+0x4C).  The four corner coordinates are
// converted from the vertex-pair gradient form (same (bnd - v1)*v0 shape the
// walker uses) into integer grid ranges, then every grid cell in the range
// is tested: empty cells are skipped, odd values report a hit and even
// values recurse into the referenced sub-cell.
bool mpfsys::MPFDrawDisplayList::probeDrawCell(MPFDrawCell* cell) {
    // Two alternating bit-cast slots (retail pre-stores both 0x43300000
    // headers up front, then reuses slot A for the min bounds and slot B
    // for the max bounds).
    S32Cast cvtA;
    S32Cast cvtB;
    cvtA.w[0] = 0x43300000u;
    cvtB.w[0] = 0x43300000u;
    if (!(cell->mask & mFlagMask)) return false;

    const MPFDrawVert* v1 = &mCellVerts[cell->i1];
    const MPFDrawVert* v0 = &mCellVerts[cell->i0];
    u8 h = cell->h;

    // Grid X start from the min-X bound (floor with an inclusive-equal step).
    f32 fx = (mBoundsMinX - v1->x) * v0->x;
    s32 ix = (s32)fx;
    if (fx - s32ToF64_a808(ix, &cvtA) <= 0.2f) ix--;
    if (ix > cell->w - 1) return false;
    if (ix < 0) ix = 0;

    // Grid Z start from the min-Z bound.
    f32 fz = (mBoundsMinZ - v1->y) * v0->y;
    s32 iz0 = (s32)fz;
    if (fz - s32ToF64_a808(iz0, &cvtB) <= 0.2f) iz0--;
    if (iz0 > h - 1) return false;
    if (iz0 < 0) iz0 = 0;

    // Grid X end from the max-X bound (rounded to nearest).
    f32 gx = (mBoundsMaxX - v1->x) * v0->x;
    s32 ex = (s32)gx;
    if (gx - s32ToF64_a808(ex, &cvtA) >= 0.8f) ex++;
    if (ex < 0) return false;
    if (ex > cell->w - 1) ex = cell->w - 1;

    // Grid Z end from the max-Z bound.
    f32 gz = (mBoundsMaxZ - v1->y) * v0->y;
    s32 ez = (s32)gz;
    if (gz - s32ToF64_a808(ez, &cvtB) >= 0.8f) ez++;
    if (ez < 0) return false;
    if (ez > h - 1) ez = h - 1;

    s32 stride = ix * h;
    for (; ix <= ex; ix++) {
        for (s32 iz = iz0; iz <= ez; iz++) {
            u32 val = mCellGrid[cell->offset + stride + iz];
            if (val == 0) continue;
            if (val & 1) return true;
            if (this->probeDrawCell(&mCells[val])) return true;
        }
        stride += h;
    }
    return false;
}

// scanBillboard: build the per-billboard display vectors.  The retail Fv
// symbol actually receives (item data, dst vectors, count out, flags out) -
// see the call site in writeDispList.
//
// Bit 0 of item->flags (flags & 2) selects the two-vector billboard shape;
// otherwise a four-vector fan (spread == 0) or a 10-entry ramp is emitted.
// When item->spread is non-zero the y offset ramps with the iteration
// counter through the probe-range scale (lbl_eu_8066A810) and a spread
// spread scale (10.0f / 0.1f).  Bit 1 (flags & 4) mirrors the
// emitted vectors' y components at the end.
void mpfsys::MPFDrawDisplayList::scanBillboard(MPFBillItem* item, Vec* dst, s32* countOut, s32* flagsOut) {
    Vec a;
    Vec b;
    // Single shared int->float bit-cast slot (retail reuses one stack slot
    // at sp+0x20 for every conversion in every path).
    S32Cast cvt;

    if (item->flags & 2) {
        // Two base vectors, transformed by the shared matrix, then by each
        // layer's draw matrix (func_804734F4 result).
        dst[0].y = 0.0f;
        dst[0].z = 0.0f;
        dst[1].y = 0.0f;
        dst[1].z = 0.0f;
        dst[0].x = -item->x;
        dst[1].x = item->x;
        PSMTXMultVec(sBillboardViewMatrix, &dst[0], &dst[0]);
        PSMTXMultVec(sBillboardViewMatrix, &dst[1], &dst[1]);

        MPFBillMtx* m = (MPFBillMtx*)sMpfsysDrawState->getLayerRecord(item->layer);
        Vec* out = &dst[2];

        if (item->spread != 0.0f) {
            // Ramp the y offset with the iteration counter (Gekko fast-cast
            // int->float through a shared stack bit-cast slot).
            s32 count = MpfBillboardCount;
            for (s32 i = 0; i < count; i++) {
                f32 sp = item->spread;
                f32 t = 2.0f * sp;
                cvt.w[0] = 0x43300000u;
                cvt.w[1] = (u32)i ^ 0x80000000u;
                f32 fi = (f32)(cvt.d - lbl_eu_8066A808);
                f32 k = item->y * (fi * t * 10.0f + lbl_eu_8066A7F0 - sp);
                a.x = -item->x;
                a.y = k;
                a.z = 0.0f;
                b.x = item->x;
                b.y = k;
                b.z = 0.0f;
                PSMTXMultVec(sBillboardViewMatrix, &a, &a);
                PSMTXMultVec(sBillboardViewMatrix, &b, &b);
                PSMTXMultVec(m->mtx, &a, &out[0]);
                PSMTXMultVec(m->mtx, &b, &out[1]);
                out += 2;
                m++;
            }
            *countOut = count;
            if (item->flags & 4) {
                Vec* n = &dst[2];
                for (s32 j = 0; j < count; j++) {
                    n[0].y = -n[0].y;
                    n[1].y = -n[1].y;
                    n += 2;
                }
            }
        } else {
            // Fixed base pair, reused for every layer entry.
            a.x = -item->x;
            a.y = item->y;
            a.z = 0.0f;
            b.x = item->x;
            b.y = item->y;
            b.z = 0.0f;
            PSMTXMultVec(sBillboardViewMatrix, &a, &a);
            PSMTXMultVec(sBillboardViewMatrix, &b, &b);
            s32 count = MpfBillboardCount;
            for (s32 i = 0; i < count; i++) {
                PSMTXMultVec(m->mtx, &a, &out[0]);
                PSMTXMultVec(m->mtx, &b, &out[1]);
                out += 2;
                m++;
            }
            *countOut = count;
            if (item->flags & 4) {
                Vec* n = &dst[2];
                for (s32 j = 0; j < count; j++) {
                    n[0].y = -n[0].y;
                    n[1].y = -n[1].y;
                    n += 2;
                }
            }
        }
        *flagsOut = -1;
    } else {
        if (item->spread != 0.0f) {
            // Fixed 10-iteration ramp, transformed directly into the output.
            dst[0].y = 0.0f;
            dst[0].z = 0.0f;
            dst[1].y = 0.0f;
            dst[1].z = 0.0f;
            dst[0].x = -item->x;
            dst[1].x = item->x;
            PSMTXMultVec(sBillboardViewMatrix, &dst[0], &dst[0]);
            PSMTXMultVec(sBillboardViewMatrix, &dst[1], &dst[1]);
            Vec* out = &dst[2];
            for (s32 i = 0; i < 10; i++) {
                f32 sp = item->spread;
                f32 t = 2.0f * sp;
                cvt.w[0] = 0x43300000u;
                cvt.w[1] = ((u32)(i % 10)) ^ 0x80000000u;
                f32 fi = (f32)(cvt.d - lbl_eu_8066A808);
                f32 k = item->y * (0.1f * (fi * t) + lbl_eu_8066A7F0 - sp);
                a.x = -item->x;
                a.y = k;
                a.z = 0.0f;
                b.x = item->x;
                b.y = k;
                b.z = 0.0f;
                PSMTXMultVec(sBillboardViewMatrix, &a, &out[0]);
                PSMTXMultVec(sBillboardViewMatrix, &b, &out[1]);
                out += 2;
            }
            *countOut = 10;
            *flagsOut = -1;
            if (item->flags & 4) {
                for (s32 j = 0; j < 20; j++) {
                    dst[2 + j].y = -dst[2 + j].y;
                }
            }
        } else {
            // Four-vector fan: two mirrored pairs, the second pair carrying
            // the y position.
            *flagsOut = 0;
            dst[0].y = 0.0f;
            dst[0].z = 0.0f;
            dst[1].y = 0.0f;
            dst[1].z = 0.0f;
            dst[2].y = item->y;
            dst[3].y = item->y;
            dst[2].z = 0.0f;
            dst[3].z = 0.0f;
            dst[0].x = -item->x;
            dst[1].x = item->x;
            dst[2].x = -item->x;
            dst[3].x = item->x;
            PSMTXMultVec(sBillboardViewMatrix, &dst[0], &dst[0]);
            PSMTXMultVec(sBillboardViewMatrix, &dst[1], &dst[1]);
            PSMTXMultVec(sBillboardViewMatrix, &dst[2], &dst[2]);
            PSMTXMultVec(sBillboardViewMatrix, &dst[3], &dst[3]);
            if (item->flags & 4) {
                dst[0].y = -dst[0].y;
                dst[1].y = -dst[1].y;
            }
        }
    }
}

// paintDrawNode: per-frame billboard regeneration driver.  Chains the arena
// region bases off the attached draw node, then for each active map cell that
// has come due (round-robin index in the global state) regenerates its display
// list quads via buildDrawItem / trackGridStep, collecting a completion mask.
// The mask drives the slot retirement walk (updateSlotChain), after which the
// slots are bucketed (collectActiveSlots) and the accumulated display-list buffers
// are flushed into the configured entry array and cache-stored.
//
// The retail Fv annotation is still on this definition: it receives
// (self, draw node, flagA, flagB) and is called from other units.
void mpfsys::MPFDrawDisplayList::paintDrawNode(MPFDrawNode* node,
                                                    s32 flagA, s32 flagB) {
    // Declarations in retail scratch-color order.
    s32 count;
    s32 i;
    s32 cellIdx;
    u32 doneMask;
    u32 k;

    mNode = node;
    if (node->field_0x4 == 0) {
        return;
    }

    // Default single pass (retail hoists this into the chain schedule);
    // multi-cell mode opens the gate and iterates every cell instead.
    count = 1;
    // Each region sits at arena-base + its node offset; the base global is
    // re-read per statement (retail emits one SDA reference each).
    mCols = (MPFDrawCol*)(sMpfDrawDataBase + node->field_0x14);
    mCellVerts = (MPFDrawVert*)(sMpfDrawDataBase + node->field_0x28);
    mCellGrid = (u32*)(sMpfDrawDataBase + node->field_0x20);
    mCellIndex = (u16*)(sMpfDrawDataBase + node->field_0x1C);
    mEntries = (MPFDrawEntry*)(sMpfDrawDataBase + node->field_0x8);
    mCells = (MPFDrawCell*)(sMpfDrawDataBase + node->field_0x18);
    mVerts = (MPFDrawVert*)(sMpfDrawDataBase + node->field_0xC);
    mTris = (MPFDrawTri*)(sMpfDrawDataBase + node->field_0x10);
    mItem = (MPFDrawItem*)(sMpfDrawDataBase + node->field_0x0);

    // Multi-cell mode: open the gate.
    if (flagA != 0) {
        mGate = 0xf;
        count = node->field_0x4;
    } else {
        mGate = 0;
    }

    f32 threshold = 40.0f;

    for (i = 0; i < count; i++) {
        cellIdx = sMpfsysDrawState->mCellIndex;
        doneMask = 0;
        for (k = 0; k < mNode->field_0x4; k++) {
            // Cells outside the current round-robin slot are only touched in
            // multi-cell mode (mask bit alone).
            if (cellIdx == (s32)k || flagA != 0) {
                MPFDrawItem* item = mItem;
                if (sMpfDispListBitMaskTable[item->field_0x34 >> 5] & (1u << (item->field_0x34 & 31))) {
                    // Due for regeneration: advance the round-robin index.
                    s16 next = (s16)(sMpfsysDrawState->mCellIndex + 1);
                    if (next >= (s32)mNode->field_0x4) {
                        next = 0;
                    }
                    sMpfsysDrawState->mCellIndex = next;
                    doneMask |= 1u << k;
                } else if (flagB != 0) {
                    // Regenerate now; the density split picks the interpolated
                    // walker when the scatter mode is dense and the scale is
                    // under the fast-path threshold.
                    mFlagMask = 1u << k;
                    f32 scale = item->field_0x28;
                    bool ok;
                    if (item->field_0x16 >= 6 && scale < threshold) {
                        ok = this->buildDrawItem(k, item->field_0x16 - 2, scale);
                    } else {
                        ok = this->trackGridStep(k, item->field_0x16, scale);
                    }
                    if (ok) {
                        doneMask |= 1u << k;
                    }
                } else {
                    doneMask |= 1u << k;
                }
            }
            mItem = (MPFDrawItem*)((u8*)mItem + sizeof(MPFDrawItem));
        }
        this->updateSlotChain(doneMask);
        this->collectActiveSlots();
    }

    // Flush the accumulated quads into the configured display-list entry
    // array.  Bit 0 of the config flags selects appending after the entries
    // already written this frame (counter at cfg+4); otherwise the full array
    // is rewritten from scratch (counter at cfg+0) and the position/color
    // arena gets the larger 0x900-per-cell reservation.
    MPFDrawCfg* cfg = MpfDrawWalkConfig;
    u8* entries = (u8*)cfg->field_0x10;
    mSrcArena = (u8*)&cfg->field_0x20;
    u32 flags = cfg->field_0x8;
    if (flags & 1) {
        cfg->field_0x8 = (u16)((flags & ~0xFFFFu) | 4);
        cfg->field_0x4 = 0;
        entries += cfg->field_0xc * sizeof(MPFDispEntryFull);
        mDstArena = mSrcArena + mNode->field_0x4 * 0x300;
        this->writeDispList((MPFDispEntryFull*)entries, &cfg->field_0x4,
                            cfg->field_0xc);
        DCStoreRange(entries, cfg->field_0x4 * 0xcc0);
    } else {
        cfg->field_0x8 = (u16)(flags | 3);
        cfg->field_0x0 = 0;
        mDstArena = mSrcArena + mNode->field_0x4 * 0x900;
        this->writeDispList((MPFDispEntryFull*)entries, &cfg->field_0x0,
                            cfg->field_0xc);
        DCStoreRange(entries, cfg->field_0x0 * 0xcc0);
    }
    DCStoreRange(mDstArena, mNode->field_0x4 * 0x600);
}

} // extern "C"
