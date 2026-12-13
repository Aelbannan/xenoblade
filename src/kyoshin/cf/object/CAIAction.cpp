#include "kyoshin/cf/CfBdat.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMoveApi.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
// Owner-header decls for imports whose copies were removed from CAIAction.hpp:
// getArtsSlotRC/getArtsParamRC2 (canonical const void*/short forms) and
// CtrlObjectParam_GetCharEntry (single owner decl on CArtsInfo.hpp).
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

#include <cstring>
#include "kyoshin/cf/chain/CChainActorListImports.hpp"  // TU imports formerly reached via the fat CBattleManager/chain headers
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

// Retail float pools live in CMenuGetItem's sdata2; reference them as
// externs so this TU emits no local sdata2 (raw .data MATCH needs empty
// sdata2; the magic doubles dissolve via UNIT_RULES renames).

// Batch 2026-07-14e: aiaction-ctor owns CAIAction::CAIAction()
// Batch 2026-07-14f: aiaction-vfunc1 owns CAIAction_UnkVirtualFunc1 (Fv)

namespace cf {

CAIAction::CAIAction() {
    // Retail homes: r31=p (then end2), r30=q, r29=end, r28=this.
    // Reuse p as the second-loop limit so it coalesces with end2, not q.
    u8* p;
    u8* q;
    u8* end;
    u8* slotBase;

    p = ring.queue.slots;
    end = (u8*)&this->ring.queue.buffer;

    ring.unk4 = 0;

    do {
        std::memset(p + 4, 0, 0xE);
        std::memset(p, 0, 0x20);
        p += 0x20;
    } while (p < end);

    slotBase = ring.queue.slots;
    ring.queue.capacity = 0x10;
    q = (u8*)this->entries;
    p = this->trailer;
    *(void**)end = slotBase;
    ring.queue.count = 0;
    ring.queue.head = 0;

    do {
        std::memset(q, 0, 0xE);
        q += 0xE;
    } while (q < p);

    std::memset(this->trailer + 4, 0, 0xE);
    std::memset(trailer, 0, 0x20);

    unkAFC = 1;
    ring.unk0 = 1;
    unkB00 = 0;
    unkB10 = 0;
    unkB14 = 0;
    unkB18 = 0;
}

} // namespace cf

cf::CAIActionTable* gAIActionTable;

// Soft-cap ~96.02941%: MWCC fuses first dest store to stwux; retail is stwx+add
// (src in r9, 8-then-4). ring.queue.slots[]/dstBytes identical; dual buffer aliases regress.
// EQUIVALENT blocked by ring-loop bounds / Z3 timeout. No insn_patches/asm void.
void cf::CAIAction::CAIAction_UnkVirtualFunc1(cf::CAIActionSlot* outA, cf::CAIActionExport* outB) {
    cf::CAIActionSlot* trailer = (cf::CAIActionSlot*)this->trailer;

    outA->unk00 = trailer->unk00;
    {
        u32 a = trailer->unk04;
        u32 b = trailer->unk08;
        outA->unk08 = b;
        outA->unk04 = a;
    }
    outA->unk0C = trailer->unk0C;
    outA->unk10 = trailer->unk10;
    outA->unk12 = trailer->unk12;
    outA->unk14 = trailer->unk14;
    outA->unk18 = trailer->unk18;
    outA->unk1C = trailer->unk1C;

    outB->unk208 = 0;
    outB->unk204 = 0;

    for (u32 i = 0; i < this->ring.queue.count; i++) {
        u32 ringIdx = (this->ring.queue.head + i) % this->ring.queue.capacity;
        int outIdx = (int)(outB->unk204 + outB->unk208) % (int)outB->unk20C;
        cf::CAIActionSlot* src =
            (cf::CAIActionSlot*)((u8*)this->ring.queue.buffer + (ringIdx << 5));

        cf::CAIActionSlot* dst =
            (cf::CAIActionSlot*)((u8*)outB->buffer + ((u32)outIdx << 5));

        dst->unk00 = src->unk00;
        dst->unk08 = src->unk08;
        dst->unk04 = src->unk04;
        dst->unk0C = src->unk0C;
        dst->unk10 = src->unk10;
        dst->unk12 = src->unk12;
        dst->unk14 = src->unk14;
        dst->unk18 = src->unk18;
        dst->unk1C = src->unk1C;

        outB->unk208 = outB->unk208 + 1;
    }
}

// Batch 2026-07-14g: aiaction-vfunc2 owns CAIAction_UnkVirtualFunc2 (Fv)
// Inverse of UnkVirtualFunc1: imports trailer from inA, then drains ring
// entries from inB into this->ring.queue.buffer.
//
// Codegen note: retail keeps the leading word as `stwx r0, base, off` and
// materializes the slot pointer afterwards (`add`). The plain base+offset
// pointer reproduces that stwx+add at the exact size (structural 23 -> 5).
// Residual is register allocation only.
//
//
void cf::CAIAction::CAIAction_UnkVirtualFunc2(cf::CAIActionSlot* inA, cf::CAIActionExport* inB) {
    cf::CAIActionSlot* trailer = (cf::CAIActionSlot*)this->trailer;
    u32 i;

    this->ring.queue.count = 0;
    i = 0;
    this->ring.queue.head = 0;

    trailer->unk00 = inA->unk00;
    {
        u32 a = inA->unk04;
        u32 b = inA->unk08;
        trailer->unk08 = b;
        trailer->unk04 = a;
    }
    trailer->unk0C = inA->unk0C;
    trailer->unk10 = inA->unk10;
    trailer->unk12 = inA->unk12;
    trailer->unk14 = inA->unk14;
    trailer->unk18 = inA->unk18;
    trailer->unk1C = inA->unk1C;

    while (i < inB->unk208) {
        s32 dstIdx = (s32)(this->ring.queue.head + this->ring.queue.count) % (s32)this->ring.queue.capacity;
        u32 srcIdx = (inB->unk204 + i) % inB->unk20C;
        cf::CAIActionSlot* src =
            (cf::CAIActionSlot*)((u8*)inB->buffer + (srcIdx << 5));
        // See function comment: base+offset keeps the retail stwx form.
        u8* dstBase = (u8*)this->ring.queue.buffer;
        u32 dstOff = (u32)dstIdx << 5;
        cf::CAIActionSlot* dst = (cf::CAIActionSlot*)(dstBase + dstOff);
        *(u32*)(dstBase + dstOff) = src->unk00;
        {
            u32 t8 = src->unk08;
            u32 t4 = src->unk04;
            dst->unk04 = t4;
            dst->unk08 = t8;
        }
        dst->unk0C = src->unk0C;
        dst->unk10 = src->unk10;
        dst->unk12 = src->unk12;
        dst->unk14 = src->unk14;
        dst->unk18 = src->unk18;
        dst->unk1C = src->unk1C;

        this->ring.queue.count = this->ring.queue.count + 1;
        i = i + 1;
    }
}

void clearAIActionTable() {
    gAIActionTable = 0;
}
void cf::CAIAction::CAIAction_setOwner(u32 owner) {
    unkB14 = owner;
}

// Appends a slot to the ring buffer, inserting before the current head
// (decrementing ring.queue.head with modulo wraparound). If an existing ring entry
// already matches bytes [0x5..0xD] of `in`, returns 0 (duplicate); otherwise
// stores the slot, increments ring.queue.count, sets bit 0x8 in the new slot's flags,
// and returns 1.
extern "C" u32 aiRingPrepend(cf::CAIAction* action, const cf::CAIActionSlot* in) {
    u32 count = action->ring.queue.count;
    for (u32 i = 0; i < count; i++) {
        u32 ringIdx = (action->ring.queue.head + i) % action->ring.queue.capacity;
        const u8* sb = (const u8*)action->ring.queue.buffer + (ringIdx << 5);
        const u8* ib = (const u8*)in;
        // Byte-wise duplicate test over [0x5..0xD]; retail materializes each
        // comparison into a "duplicate" flag via an if/else-if chain.
        u32 dup;
        if (sb[0x5] != ib[0x5]) dup = 0;
        else if (sb[0x6] != ib[0x6]) dup = 0;
        else if (sb[0x7] != ib[0x7]) dup = 0;
        else if (sb[0x8] != ib[0x8]) dup = 0;
        else if (sb[0x9] != ib[0x9]) dup = 0;
        else if (sb[0xA] != ib[0xA]) dup = 0;
        else if (sb[0xB] != ib[0xB]) dup = 0;
        else if (sb[0xC] != ib[0xC]) dup = 0;
        else dup = (u32)(sb[0xD] == ib[0xD]);
        if (dup)
            return 0;
    }
    // Decrement head with wraparound.
    action->ring.queue.head = action->ring.queue.head - 1;
    if ((s32)action->ring.queue.head < 0)
        action->ring.queue.head = action->ring.queue.head + action->ring.queue.capacity;
    cf::CAIActionSlot* dst =
        (cf::CAIActionSlot*)((u8*)action->ring.queue.buffer + (action->ring.queue.head << 5));
    *dst = *in;
    action->ring.queue.count = action->ring.queue.count + 1;
    // Re-resolve the new slot pointer and OR bit 0x8 into its flags.
    cf::CAIActionSlot* slot =
        (cf::CAIActionSlot*)((u8*)action->ring.queue.buffer + (action->ring.queue.head << 5));
    slot->unk10 = slot->unk10 | 0x8;
    return 1;
}
// Ring slot accessors: the scan uses unsigned modulo; the removal/compaction
// paths use signed division (divw) like retail.
static inline cf::CAIActionSlot* CAIRingGetU(cf::CAIAction* self, u32 i) {
    return (cf::CAIActionSlot*)((u8*)self->ring.queue.buffer +
                                (((self->ring.queue.head + i) % self->ring.queue.capacity) << 5));
}
static inline cf::CAIActionSlot* CAIRingGetS(cf::CAIAction* self, s32 pos) {
    return (cf::CAIActionSlot*)(
        (u8*)self->ring.queue.buffer + ((u32)(pos % (s32)self->ring.queue.capacity) << 5));
}

// Copies all fields from src to dst in retail's load/store order.
static inline void CAIRingCopyTail(cf::CAIActionSlot* dst,
                                   const cf::CAIActionSlot* src) {
    dst->unk00 = src->unk00;
    {
        u32 t8 = src->unk08;
        u32 t4 = src->unk04;
        dst->unk04 = t4;
        dst->unk08 = t8;
    }
    dst->unk0C = src->unk0C;
    dst->unk10 = src->unk10;
    dst->unk12 = src->unk12;
    dst->unk14 = src->unk14;
    dst->unk18 = src->unk18;
    dst->unk1C = src->unk1C;
}

// Removes the action slot found at ring offset i whose flag bit 0x8 (at
// +0x10) is set: clears it out of the ring by compacting from whichever side
// of the ring is closer (shift entries down and bump the head, or shift
// entries up), decrementing ring.queue.count. The removed slot's float is read into a
// scratch local first.
extern "C" void aiRingCompact(cf::CAIAction* self) {
    for (u32 i = 0; i < self->ring.queue.count; i++) {
        cf::CAIActionSlot* slot = CAIRingGetU(self, i);
        if ((slot->unk10 & 0x8) == 0)
            continue;

        // Volatile view defeats CSE of the ring fields here (retail reloads
        // them after the flag test).
        volatile cf::CAIAction* vs = self;
        s32 pos = (s32)vs->ring.queue.head + (s32)i;
        u32 newCount = self->ring.queue.count - 1;
        s32 mid = (s32)newCount / 2;
        cf::CAIActionSlot* cur = (cf::CAIActionSlot*)(
            (u8*)vs->ring.queue.buffer +
            ((u32)(pos % (s32)vs->ring.queue.capacity) << 5));
        // Scratch copy of the removed entry's float (kept in retail).
        volatile f32 removedValue = cur->unk14;
        self->ring.queue.count = newCount;

        if ((s32)i >= mid) {
            // Near the head: move entries [0, i) one slot toward the tail,
            // then advance the ring head past the vacated front slot.
            for (s32 j = (s32)i - 1; j >= 0; j--) {
                s32 base = (s32)self->ring.queue.head + j;
                CAIRingCopyTail(CAIRingGetS(self, base + 1),
                                CAIRingGetS(self, base));
            }
            self->ring.queue.head = (u32)((((s32)self->ring.queue.head + 1) % (s32)self->ring.queue.capacity));
        } else {
            // Near the tail: pull entries [i+1, count) one slot toward the
            // front, leaving the head in place.
            for (u32 j = i; j < self->ring.queue.count; j++) {
                s32 base = (s32)self->ring.queue.head + (s32)j;
                CAIRingCopyTail(CAIRingGetS(self, base),
                                CAIRingGetS(self, base + 1));
            }
        }
        // Compensate for the loop increment: the slot at offset i now holds
        // the next entry, so it must be re-examined.
        i--;
    }
}
extern "C" int aiAppendToRing(cf::CAIAction* self, const cf::CAIActionSlot* in) {
    u32 i;
    for (i = 0; i < self->ring.queue.count; i++) {
        u32 pos = self->ring.queue.head + i;
        u32 cap = self->ring.queue.capacity;
        const u8* sb = (const u8*)self->ring.queue.buffer + ((pos % cap) << 5);
        // Byte-wise duplicate test over [0x5..0xD].
        u32 dup;
        if (sb[5] != ((const u8*)in)[5]) dup = 0;
        else if (sb[6] != ((const u8*)in)[6]) dup = 0;
        else if (sb[7] != ((const u8*)in)[7]) dup = 0;
        else if (sb[8] != ((const u8*)in)[8]) dup = 0;
        else if (sb[9] != ((const u8*)in)[9]) dup = 0;
        else if (sb[10] != ((const u8*)in)[10]) dup = 0;
        else if (sb[11] != ((const u8*)in)[11]) dup = 0;
        else if (sb[12] != ((const u8*)in)[12]) dup = 0;
        else dup = (u32)(sb[13] == ((const u8*)in)[13]);
        if (dup)
            return 0;
    }
    // Append at the tail of the ring; retail computes the index with signed
    // modulo here (divw) unlike the unsigned loop above.
    s32 abs = (s32)(self->ring.queue.head + self->ring.queue.count);
    s32 capS = (s32)self->ring.queue.capacity;
    s32 quot = abs / capS;
    cf::CAIActionSlot* dst =
        (cf::CAIActionSlot*)((u8*)self->ring.queue.buffer + ((abs - quot * capS) << 5));
    *dst = *in;
    self->ring.queue.count = self->ring.queue.count + 1;
    return 1;
}
void* aiActionClearBlockADC(void* action) {
    return memset(static_cast<cf::CAIAction*>(action)->trailer, 0, 0x20);
}
void aiActionUpdateEntriesDelta(void* action, float delta) {
    struct Entry {
        unsigned char pad0[0x14];
        float value;
        unsigned char pad1[0x08];
    };
    struct Object {
        unsigned char pad0[8];
        unsigned short flags;
        unsigned char pad1[0x202];
        Entry* entries;
        unsigned int start;
        unsigned int count;
        unsigned int period;
    };
    Object* object = static_cast<Object*>(action);
    if ((object->flags & 2u) != 0)
        return;
    unsigned int i = 0;
    while (i < object->count) {
        unsigned int index = (object->start + i) % object->period;
        object->entries[index].value -= delta;
        ++i;
    }
}
// Scratch image of the ring entry being removed. The retail stack image is
// sparse (fields at stride 0x21/0x22), so the layout is reproduced with
// explicit padding; volatile keeps the otherwise-dead stores in the output.
namespace {
struct CAIRemovedScratch {
    u8 pad00[0x0C];
    u8 at0C;         // 0x0C  <- slot byte 0x04
    u8 pad0D[0x20];
    u8 at2D;         // 0x2D  <- slot byte 0x05
    u8 pad2E[0x20];
    u8 at4E;
    u8 pad4F[0x20];
    u8 at6F;
    u8 pad70[0x20];
    u8 at90;
    u8 pad91[0x20];
    u8 atB1;
    u8 padB2[0x20];
    u8 atD2;
    u8 padD3[0x20];
    u8 atF3;
    u8 padF4[0x20];
    u8 at114;
    u8 pad115[0x20];
    u8 at135;
    u8 pad136[0x20];
    u8 at156;
    u8 pad157[0x21];
    u16 at178;       // 0x178 <- slot u16 0x10
    u8 pad17A[0x20];
    s16 at19A;       // 0x19A <- slot s16 0x12
    u8 pad19C[0x20];
    f32 at1BC;       // 0x1BC <- slot f32 0x14
    u8 pad1C0[0x08];
    u32 at1C8;       // 0x1C8 <- slot word 0x00
};
} // namespace

// Consumes the AI action queued at ring offset `index`: a terminal id byte
// (0x3F..0x48) latches `id-0x3E` into ring.unk0/trailer and flushes the ring;
// otherwise the entry is copied to the trailer and compacted out of the ring.
void aiRingConsume(cf::CAIAction* self, u32 index) {
    // Ring entry at offset `index`; retail recomputes the modulo expression
    // (unsigned) at each use and reloads the ring fields from `self`.
    cf::CAIActionSlot* slot = (cf::CAIActionSlot*)(
        (u8*)self->ring.queue.buffer +
        (((self->ring.queue.head + index) % self->ring.queue.capacity) << 5));

    u8 tag = ((const u8*)slot)[0xD];
    if (0x3F <= tag) {
        if (tag <= 0x48) {
        u32 v = tag - 0x3E;
        self->ring.unk0 = v;
        self->ring.unk4 = self->ring.unk4 | 1;
        self->unkAFC = v;
        self->ring.queue.count = 0;
        self->ring.queue.head = 0;
        return;
    }}

    u16 flags = slot->unk10;
    if (flags & 2)
        slot->unk10 = flags & 0xfffd;

    cf::CAIActionSlot* trailer = (cf::CAIActionSlot*)self->trailer;
    cf::CAIActionSlot* cur = (cf::CAIActionSlot*)(
        (u8*)self->ring.queue.buffer +
        (((self->ring.queue.head + index) % self->ring.queue.capacity) << 5));

    trailer->unk00 = cur->unk00;
    {
        u32 t4 = cur->unk04;
        u32 t8 = cur->unk08;
        trailer->unk08 = t8;
        trailer->unk04 = t4;
    }
    trailer->unk0C = cur->unk0C;
    trailer->unk10 = cur->unk10;
    trailer->unk12 = cur->unk12;
    trailer->unk14 = cur->unk14;
    trailer->unk18 = cur->unk18;
    trailer->unk1C = cur->unk1C;

    // If bit0 of ring.unk4 was pending and the entry's payload byte matches the
    // cached unkAFC value, drop the pending flag.
    if ((self->ring.unk4 & 1) &&
        self->unkAFC == (u32)((const u8*)trailer)[4])
        self->ring.unk4 = self->ring.unk4 & 0x7FFF0000;

    // Retail keeps `pos` live across the midpoint computation.
    s32 spos = (s32)(self->ring.queue.head + index);
    u32 newCount = self->ring.queue.count - 1;
    s32 mid = (s32)(newCount - 1) / 2;
    bool tailSide = (s32)index >= mid;

    // Removal pass resolves the entry with a *signed* modulo (divw), unlike
    // the unsigned computations above.
    cur = (cf::CAIActionSlot*)(
        (u8*)self->ring.queue.buffer +
        (((u32)(spos % (s32)self->ring.queue.capacity)) << 5));

    // Scratch copy of the removed entry before the compaction overwrites it.
    // Retail batches every load ahead of the writes.
    const cf::CAIActionSlot* vc = cur;
    u32 s00 = vc->unk00;
    u8 s04 = ((const u8*)vc)[0x04];
    u8 s05 = ((const u8*)vc)[0x05];
    u8 s06 = ((const u8*)vc)[0x06];
    u8 s07 = ((const u8*)vc)[0x07];
    u8 s08 = ((const u8*)vc)[0x08];
    u8 s09 = ((const u8*)vc)[0x09];
    u8 s0A = ((const u8*)vc)[0x0A];
    u8 s0B = ((const u8*)vc)[0x0B];
    u8 s0C = ((const u8*)vc)[0x0C];
    u8 s0D = ((const u8*)vc)[0x0D];
    u8 s0E = ((const u8*)vc)[0x0E];
    u16 s10 = vc->unk10;
    s16 s12 = vc->unk12;
    f32 s14 = vc->unk14;

    CAIRemovedScratch tmp;
    tmp.at1C8 = s00;
    tmp.at0C = s04;
    tmp.at2D = s05;
    tmp.at4E = s06;
    tmp.at6F = s07;
    tmp.at90 = s08;
    tmp.atB1 = s09;
    tmp.atD2 = s0A;
    tmp.atF3 = s0B;
    tmp.at114 = s0C;
    tmp.at135 = s0D;
    tmp.at156 = s0E;
    tmp.at178 = s10;
    tmp.at19A = s12;
    tmp.at1BC = s14;

    self->ring.queue.count = newCount;

    if (tailSide) {
        // Near the tail: pull later entries one slot toward the front.
        for (u32 j = index; j < self->ring.queue.count; j++) {
            s32 b = (s32)self->ring.queue.head + (s32)j;
            CAIRingCopyTail(CAIRingGetS(self, b), CAIRingGetS(self, b + 1));
        }
    } else {
        // Near the head: push earlier entries one slot toward the tail,
        // then advance the head past the vacated front slot.
        for (s32 j = (s32)index - 1; j >= 0; j--) {
            s32 b = (s32)self->ring.queue.head + j;
            CAIRingCopyTail(CAIRingGetS(self, b + 1), CAIRingGetS(self, b));
        }
        self->ring.queue.head = (u32)(((s32)self->ring.queue.head + 1) % (s32)self->ring.queue.capacity);
    }


}
// extern "C" per the CfObjectPc.hpp declaration (retail symbol is unmangled;
// CfObjectPc.cpp imports it under that exact name).
void aiActionStoreIndexedBytes(unsigned char* self, int index, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13) { unsigned char* base = self + index * 14; base[0x21c] = a2; base[0x21d] = a3; base[0x21e] = a4; base[0x21f] = a5; base[0x220] = a6; base[0x221] = a7; base[0x222] = a8; base[0x223] = a9; base[0x224] = a10; base[0x225] = a11; base[0x226] = a12; ((cf::CAIAction*)self)->entries[index].flags = a13; if (a7 == 11 || a9 == 11) ((cf::CAIAction*)self)->entries[index].flags |= 1; if (a7 == 10 || a9 == 10) ((cf::CAIAction*)self)->entries[index].flags |= 1; if (a7 == 7 || a9 == 7) ((cf::CAIAction*)self)->entries[index].flags |= 2; }
void aiActionClearBits0006(void* action) {
    static_cast<cf::CAIAction*>(action)->ring.unk4 &= ~0x0006;
}

// Loads the AI config table pointer into gAIActionTable and walks the
// variable-length entries once (copying each art name to a scratch buffer),
// so that later lookups can rely on the cached table pointer.
// The AI action table is a little-endian export: its u16 fields are
// byte-swapped on read.
static inline u16 aiSwap16(u32 v) { return (u16)(((v >> 8) & 0xFF) | ((v << 8) & 0xFF00)); }

void initAIActionTable(void* tableArg) {
    cf::CAIActionTable* table = (cf::CAIActionTable*)tableArg;
    gAIActionTable = table;
    u32 raw = table->count;
    s32 count = (s32)aiSwap16(raw);
    const u8* ep = (const u8*)table->entries;
    char name[0x11];
    for (s32 i = 0; i < count; i++) {
        std::memcpy(name, ep + 4, 0x10);
        name[0x10] = 0;
        const u8* mid = ep + ep[0x14] * 0xC;
        ep = mid + 0x16;
    }
}
// memset the 160-element x 14-byte action table at +0x21C.
void aiResetTables(void* action) {
    u8* p = (u8*)((cf::CAIAction*)action)->entries;
    for (int i = 0; i < 160; i++) {
        memset(p, 0, sizeof(cf::CAIActionEntry));
        p = (u8*)p + sizeof(cf::CAIActionEntry);
    }
}
void aiFetchAction(){}



// aiJudgeAction - evaluate one AI action entry for a party member and fill
// the 0x20-byte result slot. Returns 1 when the action is usable.
int aiJudgeAction(cf::CAIAction* self, const u8* e, cf::CAIActionSlot* out) {
    using namespace cf;
    u8* ob = (u8*)out;
    // Retail reloads self->unkB14 lazily in each branch (no prologue cache),
    // so the party pointer is expressed as an accessor, not a local.
#define party ((CAIPartyObj*)self->unkB14)

    // Gate 1: weight bytes must be non-zero, then a rand()%100 roll vs weight.
    if (e[9] == 0 || e[10] == 0)
        return 0;
    if (rand() % 100 >= e[10])
        return 0;

    // Result power (out+0x14): virtual probe when either key is 14,
    // value/10 or raw value otherwise.
    if (e[5] == 0xE || e[7] == 0xE) {
        out->unk14 = ((cf::CActorParam*)party)->CActorParam_getArtsPower();
    } else if (e[5] == 0xB || e[5] == 0xD) {
        out->unk14 = (f32)(u32)e[6] / 10.0f;
    } else if (e[5] == 0xA || e[5] == 0xC) {
        out->unk14 = (f32)(u32)e[6];
    } else if (e[7] == 0xB || e[7] == 0xD) {
        out->unk14 = (f32)(u32)e[8] / 10.0f;
    } else if (e[7] == 0xA || e[7] == 0xC) {
        out->unk14 = (f32)(u32)e[8];
    }

    // Copy the entry into the result slot (bytes 4..15 + halfword at 0x10).
    ob[4] = e[0]; ob[5] = e[1]; ob[6] = e[2]; ob[7] = e[3];
    ob[8] = e[4]; ob[9] = e[5]; ob[10] = e[6]; ob[11] = e[7];
    ob[12] = e[8]; ob[13] = e[9]; ob[14] = e[10];
    *(u16*)(ob + 0x10) = *(const u16*)(e + 0xC);

    // Two gate pairs: (a0,b0)=(e5,e6), (a1,b1)=(e7,e8); dispatch on a[i].
    u32 a[2];
    u32 b[2];
    a[0] = e[5]; b[0] = e[6];
    a[1] = e[7]; b[1] = e[8];

    for (int i = 0; i < 2; i++) {
        int k = (int)a[i];
        if (k < 0 || k > 0x4F)
            continue;
        switch (k) {
        case 7: {
            // State-tag probe must be accepted by the handler.
            u32 v;
            u32* p = (u32*)((cf::CObjectState*)party->unk04)->getStateData();
            v = *p;
            if (testActorStatus(p, &v, 0x800) == 0)
                return 0;
            break;
        }
        case 9:
            if ((self->ring.unk4 & 1) == 0)
                return 0;
            break;
        case 4: case 5: case 6: {
            // Enumerator limit gate (selector 0x20 normally / 0x8000 on flag).
            bool fail;
            {
                CfEnumListHolder h;
                u32 sel = (party->move.moveFlags & 4) ? 0x8000 : 0x20;
                h.get()->startEnumObjects(sel, 0x800);
                cf::CfObjEnumList* it = h.get();
                if (k == 4)
                    fail = (b[i] != it->mObjList.mCount);
                else if (k == 5)
                    fail = (it->mObjList.mCount < b[i]);
                else
                    fail = (it->mObjList.mCount > b[i]);
            }
            if (fail)
                return 0;
            break;
        }
        case 1: case 2: case 3: {
            // Same gate with inverted selector and keys 1..3.
            bool fail;
            {
                CfEnumListHolder h;
                u32 sel = (party->move.moveFlags & 4) ? 0x20 : 0x8000;
                h.get()->startEnumObjects(sel, 0x800);
                cf::CfObjEnumList* it = h.get();
                if (k == 1)
                    fail = (b[i] != it->mObjList.mCount);
                else if (k == 2)
                    fail = (it->mObjList.mCount < b[i]);
                else
                    fail = (it->mObjList.mCount > b[i]);
            }
            if (fail)
                return 0;
            break;
        }
        case 0xF:
            if ((party->unk3388 & 0x8) == 0)
                return 0;
            break;
        case 0x10:
            if ((party->unk3388 & 0x8) != 0)
                return 0;
            break;
        case 0x1C: case 0x19 + 4: { // 0x1C..0x27
            if (k > 0x27)
                break;
            void* artsSet = ((cf::CActorParam*)party)->CActorParam_getArtsSet();
            void* artsParam = lookupArtsParamById(artsSet, k - 0x1C);
            if (canAIUseArts(artsParam, party, 0) == 0)
                return 0;
            break;
        }
        case 0x28: case 0x29: case 0x2A: {
            // Count active sub-gates and compare against the pair value.
            int cnt = 0;
            if (isPcEffectSlotActive(0))
                cnt++;
            if (isPcEffectSlotActive(1))
                cnt++;
            if (isPcEffectSlotActive(2))
                cnt++;
            bool fail;
            if (k == 0x28)
                fail = (cnt != (int)b[i]);
            else if (k == 0x29)
                fail = (cnt < (int)b[i]);
            else
                fail = (cnt > (int)b[i]);
            if (fail)
                return 0;
            break;
        }
        case 0x2B: case 44: case 45: case 46: case 47: case 48: case 49:
        case 50: case 51: case 52: case 53: case 54: case 55:
            // World-state id must equal key-46.
            if ((u16)getReloadParam0() != (u32)(k - 0x2E))
                return 0;
            break;
        case 0x3E: {
            // Character category must match.
            void* ch = CtrlObjectParam_GetCharEntry(party->unk3F28);
            if (CtrlObjectParam_GetCurrentRowKey(ch) != b[i])
                return 0;
            break;
        }
        case 0x3F: {
            // BDAT column byte-3 comparison via the select table.
            void* ch = CtrlObjectParam_GetCharEntry(party->unk3F28);
            u16 v = *(u16*)((u8*)ch + 0xA);
            if (CItem_getNameIdFromFam(v)) {
                u32 col = getBdatStringColumnValue((void*)::cf::CfBdat::spItmEquipListFileData,
                                                    (const char*)&lbl_eu_80501968[1]);
                if ((u32)(u8)col - 3 != b[i])
                    return 0;
            }
            break;
        }
        case 0x40: case 0x41: {
            // Turn-counter window; inner dispatch keyed on 0x40/0x41 only.
            if (k == 0x40) {
                if (*(s32*)&((cf::CBattleManager*)cf::CBattleManager::getInstance())->unk194
                    < (s32)b[i] * 10)
                    return 0;
            } else if (k == 0x41) {
                if (*(s32*)&((cf::CBattleManager*)cf::CBattleManager::getInstance())->unk194
                    > (s32)b[i] * 10)
                    return 0;
            }
            break;
        }
        case 0x42:
            if (party->unk3E98 != 0)
                return 0;
            if ((party->unk3388 & 0x10) != 0)
                return 0;
            break;
        case 0x43:
            if (party->unk3E98 != 0)
                return 0;
            break;
        case 0x44:
            if ((party->unk3388 & 0x10) != 0)
                return 0;
            break;
        case 0x45: case 0x46: case 0x47: {
            // Element-row gate; inner dispatch keyed on 0x45/46/47 only.
            if (!(party->move.moveFlags & 4))
                return 0;
            void* obj = getEffOwner(&party->move);
            void* elem = CPartsChange_FindActorById(CPartsChange_GetActorTable(),
                                       ((CAIChDataView*)obj)->field45C0);
            if (elem == 0)
                return 0;
            s16 ev = ((CAIElemA4View*)elem)->fieldA2;
            if (k == 0x45) {
                if (ev != (s16)b[i])
                    return 0;
            } else if (k == 0x46) {
                if (ev < (s16)b[i])
                    return 0;
            } else if (k == 0x47) {
                if (ev > (s16)b[i])
                    return 0;
            }
            break;
        }
        case 0x4E: case 0x4F: {
            // Attack-slot accumulator window; inner keys 0x4E/0x4F only.
            u32 acc = 0;
            if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x8D))
                acc = *(u32*)((cf::CActorParam*)party)->CBattleState_findStatusEntry(0x8D);
            s32 probe = (s32)(uintptr_t)((cf::CActorParam*)party)->CActorParam_getStatusTable();
            if (probe != 0) {
                s32 val;
                if (IdTable_GetSum((void*)((cf::CActorParam*)party)->CActorParam_getStatusTable(), 0x57, &val))
                    acc += (u32)val;
            }
            if (k == 0x4E) {
                if (acc >= b[i])
                    return 0;
            } else if (k == 0x4F) {
                if (acc <= b[i])
                    return 0;
            }
            break;
        }
        default:
            break;
        }
    }

    // Post-loop: optional target selection, then an extra filter.
    if (ob[6] != 0) {
        u32 r = (u32)(uintptr_t)aiTargetQuery(self, (CAIActionQuery*)out);
        out->unk00 = r;
        if (r == 0)
            return 0;
    }
    if (e[3] != 0 && e[4] != 0) {
        if (aiDispatchAct(self, out) == 0)
            return 0;
    }

    // Final dispatch on the action class byte (result byte 0xD).
    u8 d = ob[13];
    if (d == 1)
        return 1;
    if ((6 <= d && d <= 0x10) || (0x21 <= d && d <= 0x26) || (0x36 <= d && d <= 0x39)
        || d == 0 || d >= 0x59)
        return 0;

    if (d == 4) {
        // Vision exclusion sweep + arts-slot lottery with power gates.
        cf::CBattleManager* bm = (cf::CBattleManager*)cf::CBattleManager::getInstance();
        cf::CVisionSub* vision = (cf::CVisionSub*)bm->CBattleMan_FetchVisionObj();
        if (vision != 0 && !(party->move.moveFlags & 2)
            && vision->field_00 != party->unk3F10 && !(vision->field_824 & 0x20000))
            return 0;

        // Sweep the enumerator: every tagged member must pass the move probe.
        if (!(party->move.moveFlags & 2)) {
            CfEnumListHolder h;
            h.get()->startEnumObjects(0x20, 0x800);
            for (u32 i = 0; i < h.get()->mObjList.mCount; i++) {
                void* obj = MapFx_ResolveOwner(h.get()->getObjectAt(i));
                if (obj == 0)
                    continue;
                u32 v;
                u32* p = (u32*)((cf::CObjectState*)((CAIPartyObj*)obj)->unk04)->getStateData();
                v = *p;
                if (testActorStatus(p, &v, 0x1F) != 0) {
                    return 0;
                }
                void* mo = (u8*)obj + 0x3E9C;
                s32 mv = ((s32(*)(void*, u32)) *(void**)((u8*)mo + 0xC)) (mo, 0x800);
                if (mv != 0) {
                    return 0;
                }
            }
        }

        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xC) != 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCB) != 0)
            return 0;

        // Collect usable arts slot indices.
        u32 buf[8];
        u32 count = 0;
        for (u32 j = 0; j < 8; j++) {
            cf::CArtsSet* set = ((cf::CActorParam*)party)->CActorParam_getArtsSet();
            if (set->getArtsSlotAtCnt(j)) {
                buf[count] = j;
                count++;
            }
        }
        if (count == 0)
            return 0;

        // Weighted random pick over count*100 tickets.
        int idx = (int)(rand() % (count * 100) / 100);
        out->unk12 = (s16)buf[idx];
        if (out->unk18 == 0) {
            cf::CArtsSet* set = ((cf::CActorParam*)party)->CActorParam_getArtsSet();
            if (set->getArtsSlotAtCnt(idx)) {
                out->unk18 = (u32)(uintptr_t)((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamByIdx(idx);
            }
        }

        cf::CArtsParam* param = (cf::CArtsParam*)(uintptr_t)out->unk18;
        if (param == 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x117) != 0 && isBattleEventKind3(param->unk48) != 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x2F) == 0 && param->unk80 - out->unk14 > 0.0f)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x30) == 0 && !(((cf::CActorParam*)party)->CActorParam_getHitCharge() >= 0.0f))
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x31) == 0
            && !((f64)(s16)param->unk34 <= (f64)((cf::CActorParam*)party)->CActorParam_getArtsGauge()))
            return 0;
        return 1;
    }

    if (d == 5) {
        // State probe + arts-slot-2 parameter fetch.
        u32 v;
        u32* p = (u32*)((cf::CObjectState*)party->unk04)->getStateData();
        v = *p;
        if (testActorStatus(p, &v, 6) == 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCC) != 0)
            return 0;
        int idx = d - 5; // always 0 here
        cf::CArtsSet* set = ((cf::CActorParam*)party)->CActorParam_getArtsSet();
        if (set->getArtsSlotRC(2, idx) == 0)
            return 0;
        ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamRC2(idx, 2);
        return 1;
    }

    if (d == 2 || d == 3 || d == 0x54 || d == 0x55) {
        // 0xCA list check + result slot reset.
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCA) != 0)
            return 0;
        out->unk12 = -1;
        return 1;
    }

    if (d >= 0x11 && d <= 0x20) {
        // Scan arts list for a category match, then full gate chain.
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xC) != 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCB) != 0)
            return 0;
        out->unk12 = -1;
        int want = d - 0x11;
        int sel = -1;
        for (int j = 0; j < 0x10; j++) {
            cf::CArtsSet* set = ((cf::CActorParam*)party)->CActorParam_getArtsSet();
            if (getArtsSlotByFlatIdx(set, j)) {
                cf::CArtsParam* p = ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamByIdx(j);
                if (p->unk77 == want) {
                    out->unk12 = (s16)j;
                    sel = j;
                    break;
                }
            }
        }
        if (out->unk12 == -1)
            return 0;

        if (!getArtsSlotByFlatIdx(((cf::CActorParam*)party)->CActorParam_getArtsSet(), sel))
            return 0;
        cf::CArtsParam* param = ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamByIdx(sel);
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x117) != 0 && isBattleEventKind3(param->unk48) != 0)
            return 0;
        if (ArtsGateClear(param, party, 0x200) == 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x2F) == 0) {
            if (!(param->unk48 == 0xEB && ((cf::CActorParam*)party)->CBattleState_isStatusActive(0xEB) != 0)
                && param->unk80 - out->unk14 > 0.0f)
                return 0;
        }
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x30) == 0 && !(((cf::CActorParam*)party)->CActorParam_getHitCharge() >= 0.0f))
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x31) == 0
            && !((f64)(s16)param->unk34 <= (f64)((cf::CActorParam*)party)->CActorParam_getArtsGauge()))
            return 0;

        // Vision exclusion, relaxed when either flag bit is set.
        cf::CBattleManager* bm = (cf::CBattleManager*)cf::CBattleManager::getInstance();
        cf::CVisionSub* vision = (cf::CVisionSub*)bm->CBattleMan_FetchVisionObj();
        if (vision != 0 && !(party->move.moveFlags & 2)
            && !(param->unk78 & 0x8000)
            && vision->field_00 != party->unk3F10 && !(vision->field_824 & 0x20000))
            return 0;
        return 1;
    }

    if ((d >= 0x27 && d <= 0x34) || d == 0x53)
        return ((cf::CActorParam*)party)->CBattleState_isStatusActive(6) == 0;

    if (d == 0x35) {
        // Pair-flag + unlock + turn-count gate chain.
        void* obj = MapFx_ResolveOwner(findObjectById((int)out->unk00));
        if (obj != 0 && !(((cf::CfObjectActor*)obj)->unk64 & 2))
            return 0;
        if (!(party->move.moveFlags & 2))
            return 0;
        if (*(s32*)&((cf::CBattleManager*)cf::CBattleManager::getInstance())->unk194 < 0x64)
            return 0;
        return CtrlRemote_TouchBitByArg(0x335f) != 0;
    }

    if (d >= 0x3A && d <= 0x3C) {
        // Pair flag gate; key 0x3B adds a target-tag probe and requires the
        // 0x335f unlock to be CLEAR.
        if (!(party->move.moveFlags & 2))
            return 0;
        if (d != 0x3B)
            return 1;
        void* obj = MapFx_ResolveOwner(findObjectById((int)out->unk00));
        if (obj != 0) {
            u32 v;
            u32* p = (u32*)((cf::CObjectState*)((CAIPartyObj*)obj)->unk04)->getStateData();
            v = *p;
            if (testActorStatus(p, &v, 0x1A) != 0)
                return 0;
        }
        return CtrlRemote_TouchBitByArg(0x335f) == 0;
    }

    if (d == 0x3D || d == 0x3E) {
        // Chained list checks (0x111 only on 0x3D, 0x112 only on 0x3E).
        if (!(party->move.moveFlags & 2))
            return 0;
        if (d == 0x3D && ((cf::CActorParam*)party)->CBattleState_isStatusActive(0x111) != 0)
            return 0;
        if (d == 0x3E && ((cf::CActorParam*)party)->CBattleState_isStatusActive(0x112) != 0)
            return 0;
        return ((cf::CActorParam*)party)->CBattleState_isStatusActive(0x117) == 0;
    }

    if (d >= 0x56 && d <= 0x58) {
        // Attack-slot pick with parameter fetch.
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCA) == 0)
            return 0;
        int idx = d - 0x56;
        void* set = ((cf::CActorParam*)party)->CActorParam_getArtsSlotIds();
        if (*(u16*)((u8*)set + idx * 2) == 0)
            return 0;
        out->unk18 = (u32)(uintptr_t)getAtkParam(((cf::CActorParam*)party)->CActorParam_getArtsSlotIds(), idx);
        out->unk12 = (s16)idx;
        return 1;
    }

    return 1; // 0x3F..0x52
#undef party
}
int aiTagDispatch(cf::CAIAction* self, CAIActionQuery* in) {
    // Retail dispatch on query byte 0xD (0..90, 91 entries -> EC80 0x16C).
    // Grouping mirrors the retail jumptable targets so MWCC lowers to a dense
    // 91-entry address table; each group probes a distinct action list id.
    u8 tag = in->unk0D;
    switch (tag) {
    case 0:
    case 15: case 16:
    case 33: case 34: case 35: case 36: case 37: case 38:
    case 57: case 58:
        in->unk1C = 3;
        return 0;
    case 1: {
        u16 f = in->unk10 | 0x400;
        in->unk10 = f;
        void* r = aiTargetQuery(self, in);
        in->unk00 = (u32)(uintptr_t)r;
        if (r == 0)
            return 0;
        return 1;
    }
    case 2: case 3:
    case 84: case 85:
        if (isPcEffectSlotActive(0))
            return 1;
        return 0;
    case 5: case 6: case 7: case 8:
    case 9: case 10: case 11: case 12:
        if (isPcEffectSlotActive(1))
            return 1;
        return 0;
    case 39: case 40: case 41: case 42: case 43: case 44: case 45:
    case 46: case 47: case 48: case 49: case 50: case 51: case 52:
    case 83:
        if (isPcEffectSlotActive(2))
            return 1;
        return 0;
    case 53:
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x11))
            return 1;
        return 0;
    case 54:
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x12))
            return 1;
        return 0;
    case 55:
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x13))
            return 1;
        return 0;
    case 56:
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x14))
            return 1;
        return 0;
    case 59:
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x15))
            return 1;
        return 0;
    case 60:
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x16))
            return 1;
        return 0;
    case 61: case 62:
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x17))
            return 1;
        return 0;
    case 63: case 64: case 65: case 66: case 67:
    case 68: case 69: case 70: case 71: case 72:
        return 1;
    case 73: case 74: case 75: case 76:
    case 77: case 78: case 79: case 80:
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x18))
            return 1;
        return 0;
    case 81: case 82:
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x19))
            return 1;
        return 0;
    case 86: case 87: case 88:
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x1A))
            return 1;
        return 0;
    case 89: case 90:
        return 0;
    default:
        return 0;
    }
}
// Returns the result of dispatching the query through the party's move
// vtable (or the cached battle handle at 0x3F10), with bit 0x400 in the
// query's flags set in two pre-dispatch paths.

void* aiTargetQuery(cf::CAIAction* self, CAIActionQuery* in) {
    void* result;

    CfEnumListHolder holder;

    CAIQueryTarget* tgt = in->unk18;
    if (tgt != 0 && tgt->unk3C != 3 && tgt->unk3C != 4) {
        in->unk10 = in->unk10 | 0x400;
    } else {
        // Action-class filter: bytes 0xCB..0xCD or the 0x3B sentinel also
        // request the 0x400 flag.
        u8 byteD = in->unk0D;
        u8 sum = byteD + 0xCB;
        if (sum <= 2 || byteD == 0x3B)
            in->unk10 = in->unk10 | 0x400;
    }

    if (in->unk06 == 0x25) {
        result = (void*)in->unk00;
        return result;
    }

    // aiQueryHandle returns the primary handle; on success one of the three
    // sub-cases (1/2/3 by target unk5C) refines it.
    result = aiQueryHandle(self, in);

    tgt = in->unk18;
    if (tgt != 0) {
        s16 which = tgt->unk5C;
        if (which == 1) {
            if (result != 0) {
                void* obj = MapFx_ResolveOwner(findObjectById((int)(uintptr_t)result));
                if (obj == 0) {
                    return 0;
                }
                // Cross-pair exclusion: party bit 2 (0x2) blocks when the
                // candidate has bit 4 (0x4), and vice versa; otherwise take
                // the move object's own vtable slot 0x4C result.
                CAIPartyObj* party = (CAIPartyObj*)self->unkB14;
                CAIPartyMoveObj* move = &party->move;
                u32 mf = move->moveFlags;
                u32 of = ((CAIPartyObj*)obj)->move.moveFlags;
                if (!((mf & 2) && (of & 4)) && !((mf & 4) && (of & 2))) {
                    result = (void*)(uintptr_t)((cf::CObjectParam*)move)->CObjectParam_getSelfObjectId();
                }
            }
        } else if (which == 2) {
            CAIPartyObj* party = (CAIPartyObj*)self->unkB14;
            void* v = (void*)party->unk3F10;
            if (result != v)
                result = v;
        } else if (which == 3) {
            if (result != 0) {
                void* obj = MapFx_ResolveOwner(findObjectById((int)(uintptr_t)result));
                if (obj == 0) {
                    return 0;
                }
                // Same-pair exclusion: matching bits suppress the fallback.
                CAIPartyObj* party = (CAIPartyObj*)self->unkB14;
                u32 mf = party->move.moveFlags;
                u32 of = ((CAIPartyObj*)obj)->move.moveFlags;
                if (!((mf & 2) && (of & 2)) && !((mf & 4) && (of & 4))) {
                    result = (void*)party->unk3F10;
                }
            }
        }
    }

    if (result == 0)
        in->unk1C = 6;
    return result;
}

// Returns the dispatch result for the query (see aiTargetQuery above; this
// comment block previously held an untyped draft implementation).


static inline void aiListClear(cf::CfObjEnumList* list) {
    list->mObjList.mCount = 0;
    list->mObjInfoCount = 0;
}
static f32 mlAbs(f32 x) { return x < 0.0f ? -x : x; }

// moveBase = unkB14 + 0x3E9C; retail pattern is lwzu on the base+0x3E9C,
// so the vtable call always targets (base + 0x3E9C) even when base is 0.
static inline void* aiMoveBaseSelfId(void* partyBase) {
    return (void*)(uintptr_t)((cf::CObjectParam*)((u8*)partyBase + 0x3E9C))->CObjectParam_getSelfObjectId();
}

void* aiDispatchAct(cf::CAIAction* self, const void* cmd) {
    const void* c = cmd;

    s32 op = (s32)((const u8*)c)[7];  // dispatch key A -- the "command"
    s32 sel = (s32)((const u8*)c)[8]; // dispatch key B -- the "selector"
    u32 countBefore;
    void* result = 0;

    CfEnumListHolder holder;

    switch (sel) {
    case 6: {
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x11)) {
            void* o = ((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_findStatusEntry(0x11);
            holder.get()->appendObjectById(*(u32*)((u8*)o + 0x10));
        } else if (self->unkB18) {
            void* v = MapFx_ResolveOwner(findObjectById((int)self->unkB18));
            if (v && ((cf::CActorParam*)v)->CActorParam_isBattleLocked() == 0)
                holder.get()->appendObjectById((u32)self->unkB18);
            else
                self->unkB18 = 0;
        } else {
            void* v = MapFx_ResolveOwner(findObjectById((int)(uintptr_t)aiMoveBaseSelfId((u8*)self->unkB14)));
            if (v) {
                u8* moveBase = (u8*)self->unkB14 + 0x3E9C;
                u32 mf = *(u32*)(moveBase + 0x64);
                if (mf & 0x2) {
                    if (!(((cf::CfObjectActor*)v)->unk64 & 0x2))
                        holder.get()->appendObjectById((u32)(uintptr_t)((cf::CObjectParam*)moveBase)->CObjectParam_getSelfObjectId());
                } else if (!(((cf::CfObjectActor*)v)->unk64 & 0x4)) {
                    holder.get()->appendObjectById((u32)(uintptr_t)((cf::CObjectParam*)moveBase)->CObjectParam_getSelfObjectId());
                }
            }
        }
        break;
    }

    case 35:
        holder.get()->appendObjectById(*(u32*)((const u8*)c + 0x00));
        break;

    case 36: {
        void* v = MapFx_ResolveOwner(findObjectById(*(u32*)((const u8*)c + 0x00)));
        if (v)
            holder.get()->appendObjectById((u32)(uintptr_t)aiMoveBaseSelfId((u8*)v));
        break;
    }

    case 1:
    case 10: {
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x11)) {
            void* o = ((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_findStatusEntry(0x11);
            holder.get()->appendObjectById(*(u32*)((u8*)o + 0x10));
        } else if (self->unkB18) {
            void* v = MapFx_ResolveOwner(findObjectById((int)self->unkB18));
            if (v && ((cf::CActorParam*)v)->CActorParam_isBattleLocked() == 0)
                holder.get()->appendObjectById((u32)self->unkB18);
            else
                self->unkB18 = 0;
        } else {
            u32 filter = 0x80000000;
            if (!(((cf::CfObjectActor*)self->unkB14)->unk64 & 0x4))
                filter = 0x20;
            holder.get()->startEnumObjects(filter, 0x800);
            if (holder.get()->mObjList.mCount == 0)
                holder.get()->appendObjectById((u32)(uintptr_t)aiMoveBaseSelfId((u8*)self->unkB14));
        }
        break;
    }

    case 2:
        holder.get()->appendObjectById(((cf::CfObjectActor*)self->unkB14)->field_0x74);
        break;

    case 4:
        holder.get()->startEnumObjects(0x10, 0);
        break;

    case 5: {
        void* obj;
        {
            CfEnumListHolder h2;
            h2.get()->startEnumObjects(0x10, 0);
            if (h2.get()->mObjList.mCount != 0) {
                obj = h2.get()->getObjectAt(0);
                if (obj)
                    obj = (u8*)obj - 0x3E9C;
                // unconditional lwzu deref (retail null path quirk).
                holder.get()->appendObjectById((u32)(uintptr_t)aiMoveBaseSelfId(obj));
            }
        }
        break;
    }

    case 7:
    case 9: {
        u32 filter = 0x20;
        if (((cf::CfObjectActor*)self->unkB14)->unk64 & 0x4)
            filter = 0x80000000;
        holder.get()->startEnumObjects(filter, 0);
        break;
    }

    case 8: {
        u32 i;
        u32 filter = 0x20;
        if (((cf::CfObjectActor*)self->unkB14)->unk64 & 0x4)
            filter = 0x80000000;
        holder.get()->startEnumObjects(filter, 0);
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (obj && obj == (void*)self->unkB14) {
                slot->field_18 = slot->field_18 | 0x70;
                break;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case 11: {
        u32 i;
        {
            CfEnumListHolder h2;
            {
                u32 filter = 0x20;
                if (((cf::CfObjectActor*)self->unkB14)->unk64 & 0x4)
                    filter = 0x80000000;
                h2.get()->startEnumObjects(filter, 0);
            }
            holder.get()->appendObjectById((u32)(uintptr_t)aiMoveBaseSelfId((u8*)self->unkB14));
            for (i = 0; i < h2.get()->mObjList.mCount; i++) {
                void* sub = h2.get()->getObjectAt(i);
                void* base = sub;
                if (sub)
                    base = (u8*)sub - 0x3E9C;
                if (base != (void*)self->unkB14)
                    holder.get()->appendObjectById((u32)(uintptr_t)aiMoveBaseSelfId(base));
            }
        }
        break;
    }

    case 12: {
        void* b = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (b != 0) {
            u32 val = *(u32*)((u8*)b + 0x00);
            if (val != 0)
                holder.get()->appendObjectById(val);
        }
        break;
    }

    case 13: {
        void* b = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (b != 0) {
            u32 val = *(u32*)((u8*)b + 0x04);
            if (val != 0)
                holder.get()->appendObjectById(val);
        }
        break;
    }

    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21: {
        getInstance();
        void* node = firstReslistB28();
        s32 want = (s32)sel - 13;
        while (node) {
            if (want == (s32)(u16)*(u16*)((u8*)node + 0x8C)) {
                holder.get()->appendObjectById(*(u32*)((u8*)node + 0x74));
                break;
            }
            getInstance();
            node = nextReslistB28((cf::CfObject*)node);
        }
        break;
    }

    case 34: {
        u32 filter = 0x80000000;
        if (!(((cf::CfObjectActor*)self->unkB14)->unk64 & 0x4))
            filter = 0x20;
        holder.get()->startEnumObjects(filter, 0x800);
        holder.get()->filterActorStatus(0x10000000, 0);
        break;
    }

    default:
        break;
    }

    // ---- .L_80153344 : common pre-dispatch check ------------------------
    if (holder.get()->mObjList.mCount == 0) {
        return 0;
    }
    countBefore = holder.get()->mObjList.mCount;

    // ---- second dispatch on op (byte 7), 0..178 -------------------------
    switch (op) {
    case 144:
    case 145:
    case 146:
    case 147:
    case 148:
    case 149:
    case 150:
    case 151: {
        u32 i;
        cf::CfObjEnumList* list = holder.get();
        if (list->mObjList.mCount != 0) {
            for (i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
                void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
                if (!(obj && (((cf::CfObjectActor*)obj)->unk64 & 0x2) &&
                      (op - 143) == (s32)((cf::CfObjectActor*)obj)->unk8C_3))
                    slot->field_18 = slot->field_18 | 0x70;
            }
            holder.get()->removeMarked();
        }
        break;
    }

    case 152:
    case 153:
    case 154:
    case 155:
    case 156:
    case 157:
    case 158:
    case 159:
    case 160:
    case 161:
    case 162:
    case 163: {
        if (holder.get()->mObjList.mCount != 0) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
            void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!(obj && (((cf::CfObjectActor*)obj)->unk64 & 0x4) &&
                  ((cf::CActorParam*)obj)->CActorParam_getActorType() == (s32)(op - 151)))
                aiListClear(holder.get());
        }
        break;
    }

    case 1: {
        void* obj;
        if (!((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x11)) {
            aiListClear(holder.get());
            obj = ((cf::CActorParam*)(u8*)self->unkB14)->CActorParam_findMaxGaugeEntry();
            if (obj == 0) {
                obj = aiMoveBaseSelfId((u8*)self->unkB14);
                void* v = MapFx_ResolveOwner(findObjectById((int)(uintptr_t)obj));
                if (v == 0)
                    goto fallback1;
                if (((cf::CActorParam*)v)->CActorParam_isBattleLocked() != 0)
                    goto fallback1;
                if (v != 0)
                    goto done1;
            fallback1:
                if (((cf::CfObjectActor*)self->unkB14)->unk64 & 0x2)
                    obj = (void*)(uintptr_t)((cf::CObjectParam*)cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId();
            }
        done1:
            holder.get()->appendObjectById((u32)(uintptr_t)obj);
        }
        break;
    }

    case 2: {
        void* obj;
        if (!((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(0x11)) {
            aiListClear(holder.get());
            obj = ((cf::CActorParam*)(u8*)self->unkB14)->CActorParam_findMinGaugeEntry();
            if (obj == 0) {
                obj = aiMoveBaseSelfId((u8*)self->unkB14);
                void* v = MapFx_ResolveOwner(findObjectById((int)(uintptr_t)obj));
                if (v == 0)
                    goto fallback2;
                if (((cf::CActorParam*)v)->CActorParam_isBattleLocked() != 0)
                    goto fallback2;
                if (v != 0)
                    goto done2;
            fallback2:
                if (((cf::CfObjectActor*)self->unkB14)->unk64 & 0x2)
                    obj = (void*)(uintptr_t)((cf::CObjectParam*)cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId();
            }
        done2:
            holder.get()->appendObjectById((u32)(uintptr_t)obj);
        }
        break;
    }

    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
        holder.get()->filterValueAtLeast(0, (f32)(s32)(op - 18) / 10.0f);
        break;

    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
        holder.get()->filterValueBelow(0, (f32)(s32)(op - 27) / 10.0f);
        holder.get()->filterActorStatus(0x1C, 2);
        break;

    case 37:
        holder.get()->filterValueAtLeast(0, 1.0f);
        break;

    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
    case 46:
        holder.get()->filterValue2AtLeast(0, (f32)(s32)(op - 37) / 10.0f);
        break;

    case 47:
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
        holder.get()->filterValue2Below(0, (f32)(s32)(op - 46) / 10.0f);
        break;

    case 56:
        holder.get()->filterValue2AtLeast(0, 1.0f);
        break;

    case 57: {
        void* moveBase = (u8*)self->unkB14 + 0x3E9C;
        holder.get()->sortEntriesByDistance(((cf::CfObject*)moveBase)->CfObject_getPosVector());
        break;
    }

    case 59:
        holder.get()->resortByActorValue();
        holder.get()->filterValueBelow(0, 0.2f);
        holder.get()->filterActorStatus(0x1C, 2);
        break;

    case 60:
        holder.get()->resortByActorValue();
        holder.get()->filterActorStatus(0x1C, 0);
        break;

    case 61: holder.get()->filterArtsGroup(1, 0); break;
    case 62: holder.get()->filterArtsGroup(2, 0); break;
    case 63: holder.get()->filterArtsGroup(3, 0); break;
    case 64: holder.get()->filterArtsGroup(4, 0); break;
    case 65: holder.get()->filterArtsGroup(5, 0); break;
    case 66: holder.get()->filterArtsGroup(6, 0); break;
    case 67: holder.get()->filterArtsGroup(7, 0); break;
    case 68: holder.get()->filterArtsGroup(8, 0); break;
    case 69: holder.get()->filterArtsGroup(9, 0); break;
    case 70: holder.get()->filterArtsGroup(10, 0); break;

    case 71:
        holder.get()->filterActorStatus(0x806, 0);
        break;

    case 72:
        holder.get()->filterBattleStatus(0xF, 0x9, 0);
        break;

    case 73:
        holder.get()->filterBattleStatus(0x10, 0);
        break;

    case 74:
    case 88:
        holder.get()->filterBattleStatus(0x132, 0);
        break;

    case 81:
        holder.get()->filterBattleStatus(0x131, 0);
        break;

    case 75:
    case 76:
    case 77:
    case 78:
    case 79:
    case 80:
        holder.get()->filterBattleStatus(op + 0xEE, 0);
        break;

    case 82:
    case 83:
    case 84:
    case 85:
    case 86:
    case 87:
        holder.get()->filterBattleStatus(op + 0xED, 0);
        break;

    case 89:
        holder.get()->filterBattleStatus(0xCE, 0);
        break;

    case 90:
        holder.get()->filterBattleStatus(0xCF, 0xD0, 0);
        break;

    case 91:
        holder.get()->filterBattleStatus(0xD1, 0);
        break;

    case 95:
        holder.get()->filterBattleStatus(0x34, 0);
        break;

    case 96:
        holder.get()->filterBattleStatus(0x36, 0);
        break;

    case 94:
        holder.get()->filterBattleStatus(0xF8, 0);
        break;

    case 97:
        holder.get()->filterBattleStatus(0x33, 0);
        break;

    case 98:
        holder.get()->filterBattleStatus(0xD7, 0);
        break;

    case 99:
        holder.get()->filterBattleStatus(0x58, 0);
        break;

    case 100:
        holder.get()->filterBattleStatus(0x52, 0);
        break;

    case 101:
        holder.get()->filterBattleStatus(0x59, 0);
        break;

    case 102:
        holder.get()->filterBattleStatus(0x53, 0);
        break;

    case 103:
        holder.get()->filterBattleStatus(0x5A, 0);
        break;

    case 104:
        holder.get()->filterBattleStatus(0x54, 0);
        break;

    case 105:
        holder.get()->filterBattleStatus(0x57, 0);
        break;

    case 106:
        holder.get()->filterBattleStatus(0x44, 0);
        break;

    case 107:
        holder.get()->filterBattleStatus(0x3C, 0);
        break;

    case 108:
        holder.get()->filterBattleStatus(0x45, 0);
        break;

    case 109:
        holder.get()->filterBattleStatus(0x3D, 0);
        break;

    case 110:
        holder.get()->filterBattleStatus(0x9, 0);
        break;

    case 111:
        holder.get()->filterBattleStatus(0xB, 0);
        break;

    case 112:
        holder.get()->filterBattleStatus(0xC, 0);
        break;

    case 116:
        holder.get()->filterBattleStatus(0x4, 0);
        break;

    case 117:
        holder.get()->filterBattleStatus(0x2, 0);
        break;

    case 118:
        holder.get()->filterBattleStatus(0x7, 0);
        break;

    case 119:
        holder.get()->filterBattleStatus(0x5, 0);
        break;

    case 120:
        holder.get()->filterBattleStatus(0x6, 0);
        break;

    case 121:
        holder.get()->filterBattleStatus(0x8, 0);
        break;

    case 123:
        holder.get()->filterBattleStatus(0x2A, 0);
        break;

    case 124:
        holder.get()->filterBattleStatus(0x2B, 0);
        break;

    case 125:
        holder.get()->filterBattleStatus(0x2C, 0);
        break;

    case 126:
        holder.get()->filterBattleStatus(0x2D, 0);
        break;

    case 127:
        holder.get()->filterBattleStatus(0x11, 0);
        break;

    case 128:
        holder.get()->filterBattleStatus(0x12, 0);
        break;

    case 129:
        holder.get()->filterBattleStatus(0x131, 2);
        break;

    case 130:
        holder.get()->filterBattleStatus(0x132, 2);
        break;

    case 131:
        holder.get()->filterBattleStatus(0x111, 0);
        break;

    case 132:
        holder.get()->filterBattleStatus(0x112, 0);
        break;

    case 133:
        holder.get()->filterBattleStatus(0x111, 2);
        break;

    case 134:
        holder.get()->filterBattleStatus(0x112, 2);
        break;

    case 176:
        holder.get()->filterBattleStatus(0x117, 2);
        break;

    case 177:
    case 178: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!obj)
                slot->field_18 = slot->field_18 | 0x70;
            else if (((cf::CActorParam*)obj)->CBattleState_isStatusActive(0x117))
                slot->field_18 = slot->field_18 | 0x70;
            else if (((cf::CBattleState*)(&((u8*)obj)[8]))->CBattleState_isStatusActive(0x6E))
                goto final177;
            else if (((cf::CBattleState*)((u8*)((unsigned long)obj + 8)))->CBattleState_isStatusActive(0x6F))
                goto final177;
            else if (((cf::CBattleState*)((u8*)((unsigned int)obj + 8)))->CBattleState_isStatusActive(0x70))
                goto final177;
            else if (((cf::CBattleState*)((u8*)obj + 0x8))->CBattleState_isStatusActive(0x71))
                goto final177;
            else
                slot->field_18 = slot->field_18 | 0x70;
        final177:
            if (op == 178) {
                if (!(*(u32*)((u8*)obj + 0x3374) & 0x40000))
                    slot->field_18 = slot->field_18 | 0x70;
            } else if (*(u32*)((u8*)obj + 0x3374) & 0x40000) {
                slot->field_18 = slot->field_18 | 0x70;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case 135:
    case 136: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!obj) {
                slot->field_18 = slot->field_18 | 0x70;
            } else if (op == 135) {
                if (*(u32*)((u8*)obj + 0x1530) == 0)
                    slot->field_18 = slot->field_18 | 0x70;
            } else if (op == 136) {
                if (*(u32*)((u8*)obj + 0x1530) != 0)
                    slot->field_18 = slot->field_18 | 0x70;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case 137:
    case 138:
    case 173:
    case 174:
    case 175: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!obj || ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() != 0) {
                slot->field_18 = slot->field_18 | 0x70;
                continue;
            }
            if (op == 174)
                goto L174;
            if (op == 137)
                goto L137;
            if (op == 173)
                goto L173;
            if (op == 138)
                goto L138;
            if (op == 175)
                goto L175;
            goto next137;
        L174:
            if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() <= 3)
                slot->field_18 = slot->field_18 | 0x70;
            goto next137;
        L137:
            if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() <= 2)
                slot->field_18 = slot->field_18 | 0x70;
            goto next137;
        L173:
            if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() != 2)
                slot->field_18 = slot->field_18 | 0x70;
            goto next137;
        L138:
            if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() >= 2)
                slot->field_18 = slot->field_18 | 0x70;
            goto next137;
        L175:
            if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() >= 1)
                slot->field_18 = slot->field_18 | 0x70;
        next137:
            ;
        }
        holder.get()->removeMarked();
        break;
    }

    case 139:
        holder.get()->filterHasRival(((cf::CfObjectActor*)self->unkB14)->field_0x74, 0);
        break;

    case 141:
        holder.get()->filterNotTargeting(((cf::CfObjectActor*)self->unkB14)->field_0x74, 0);
        break;

    case 142:
        holder.get()->filterNotEngaged(((cf::CfObjectActor*)self->unkB14)->field_0x74, 0);
        break;

    case 164:
    case 165:
    case 166:
    case 167:
    case 168:
    case 169:
    case 170:
    case 171: {
        if (findObjB28ById((s32)op - 163) != 0) {
            void* node = findObjB28ById((s32)(op - 163));
            holder.get()->filterNotTargeting(((cf::CfObjectActor*)node)->field_0x74, 0);
        } else {
            aiListClear(holder.get());
        }
        break;
    }

    default:
        break;
    }

    // ---- .L_801541A4 : epilogue checks ---------------------------------
    if (sel >= 9 && sel <= 10) {
        if (holder.get()->mObjList.mCount != countBefore) {
            return 0;
        }
    }
    if (holder.get()->mObjList.mCount != 0)
        result = (void*)holder.get()->findFirstCleanObjectId();
    return result;
}

// Base cf object as used here (MapFx_ResolveOwner returns obj = movePtr - 0x3E9C).
struct CfObjBase {
    void* vtable;          // 0x00
    u8    pad[0x1530 - 4];
    u32   unk1530;         // 0x1530 (battle-related state)
    u8    pad2[0x3374 - 0x1534];
    u32   unk3374;         // 0x3374 (flag 0x1000 = in-battle?)
    u8    pad3[0x3E9C - 0x3378];
    void* moveVptr;      // 0x3E9C embedded move object's vtable
    u8    pad4[0x64];
    u32   moveFlags;       // 0x3E9C+0x64 == 0x3F00 (bits 1,2 = move object)
    u32   unk3F10;         // 0x3F10 battle handle
};

void* aiQueryHandle(cf::CAIAction* self, CAIActionQuery* q) {
    const u8* qb = (const u8*)q;
    u8 b5  = qb[5];   // 2nd switch key (0..178)
    u8 b6  = qb[6];   // 1st switch key
    u8 b9  = qb[9];
    u8 b10 = qb[10];
    u8 b11 = qb[11];
    u8 b12 = qb[12];
    u32 result = 0;
    u32 savedCount = 0;

    CfEnumListHolder it;

    // ---- first switch: action class ---------------------------------------
    if (b6 == 2) {
        // +0x605C
        it.get()->appendObjectById(((CfObjBase*)self->unkB14)->unk3F10);
    } else if (b6 == 7 || b6 == 9) {
        // +0x6084
        u32 filter = (((CfObjBase*)self->unkB14)->moveFlags & 0x4) ? 0x80000000 : 32;
        it.get()->startEnumObjects(filter, 0);
    } else if (b6 == 8) {
        // +0x60BC : filter, then mark the entry whose object is self, commit.
        u32 filter = (((CfObjBase*)self->unkB14)->moveFlags & 0x4) ? 0x80000000 : 32;
        cf::CfObjEnumList* list = it.get();
        list->startEnumObjects(filter, 0);
        for (u32 i = 0; i < list->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* e = list->getEntryAt(i);
            void* obj = e ? MapFx_ResolveOwner(e->object) : 0;
            if (obj == 0) continue;
            if (obj != ((CfObjBase*)self->unkB14)) continue;
            e->field_18 = e->field_18 | 0x70;
            break;
        }
        it.get()->removeMarked();
    } else if (b6 >= 14 && b6 <= 21) {
        // +0x6178 : scan singleton node list (reslist at +0xB28) for tag b6-13
        getInstance();                       // singleton acquire (retail discards result)
        void* node = firstReslistB28();
        while (node != 0) {
            if (*(u16*)((u8*)node + 0x8C) == (u16)(b6 - 13)) {
                it.get()->appendObjectById(*(u32*)((u8*)node + 0x74));
                break;
            }
            getInstance();
            node = nextReslistB28((cf::CfObject*)node);
        }
    } else if (b6 == 13) {
        // +0x61D0 : battle vision object's field +4
        void* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (vision != 0 && *(u32*)((u8*)vision + 4) != 0) {
            it.get()->appendObjectById(*(u32*)((u8*)vision + 4));
        }
    } else {
        // +0x6200 default
        if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(274)) {
            void* tag = ((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_findStatusEntry(274);
            it.get()->appendObjectById(*(u32*)((u8*)tag + 0x10));
        } else if (b6 <= 34) {
            // ---- sub-switch (jumptable_eu_8052F1AC, 35 entries 0..34) ----
            switch (b6) {
            case 0: case 2: case 3: case 7: case 8: case 9:
            case 13: case 14: case 15: case 16: case 17: case 18:
            case 19: case 20: case 21: case 22: case 23: case 24:
            case 25: case 26: case 27: case 28: case 29: case 30:
            case 31: case 32: case 33:
                break;  // -> +0x66F0 (no-op case)

            case 1:
            case 10: {
                // +0x6410
                if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(17)) {
                    void* tag = ((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_findStatusEntry(17);
                    it.get()->appendObjectById(*(u32*)((u8*)tag + 0x10));
                    break;
                }
                if (self->unkB18 != 0) {
                    void* obj = MapFx_ResolveOwner(findObjectById((int)self->unkB18));
                    if (obj != 0 && ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() == 0) {
                        it.get()->appendObjectById(self->unkB18);
                    } else {
                        self->unkB18 = 0;
                    }
                    break;
                }
                // +0x64A4
                {
                    u32 filter = (((CfObjBase*)self->unkB14)->moveFlags & 0x4) ? 32 : 0x80000000;
                    cf::CfObjEnumList* list = it.get();
                    list->startEnumObjects(filter, 0x800);
                    if (list->mObjList.mCount != 0) {
                        void* id = (void*)(uintptr_t)((cf::CObjectParam*)((u8*)((CfObjBase*)self->unkB14) + 0x3E9C))->CObjectParam_getSelfObjectId();
                        it.get()->appendObjectById((u32)(uintptr_t)id);
                    }
                }
                break;
            }

            case 4:
                // +0x6510
                it.get()->startEnumObjects(16, 0);
                break;

            case 5: {
                // +0x6528 : secondary holder; filter; add move target of first
                //           entry's second word.
                {
                    CfEnumListHolder it2;
                    cf::CfObjEnumList* l2 = it2.get();
                    l2->startEnumObjects(16, 0);
                    if (l2->mObjList.mCount != 0) {
                        void* base = l2->getObjectAt(0);   // entries[0][1]
                        if (base) base = (u8*)base - 0x3E9C;
                        u32 id = (u32)(uintptr_t)((cf::CObjectParam*)((u8*)base + 0x3E9C))->CObjectParam_getSelfObjectId();
                        it.get()->appendObjectById(id);
                    }
                }
                break;
            }

            case 6: {
                // +0x6260
                if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(17)) {
                    void* tag = ((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_findStatusEntry(17);
                    it.get()->appendObjectById(*(u32*)((u8*)tag + 0x10));
                    break;
                }
                if (self->unkB18 != 0) {
                    void* obj = MapFx_ResolveOwner(findObjectById((int)self->unkB18));
                    if (obj != 0 && ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() == 0) {
                        it.get()->appendObjectById(self->unkB18);
                    } else {
                        self->unkB18 = 0;
                    }
                    break;
                }
                // +0x62F4 battle-object dance
                {
                    u32 id = (u32)(uintptr_t)((cf::CObjectParam*)((u8*)((CfObjBase*)self->unkB14) + 0x3E9C))->CObjectParam_getSelfObjectId();
                    CfObjBase* obj = (CfObjBase*)MapFx_ResolveOwner(findObjectById((int)id));
                    if (obj == 0 || ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() != 0) {
                        u32 filter = (((CfObjBase*)self->unkB14)->moveFlags & 0x4) ? 32 : 0x80000000;
                        it.get()->startEnumObjects(filter, 0x800);
                        break;
                    }
                    if (((CfObjBase*)self->unkB14)->moveFlags & 0x2) {
                        if (obj->moveFlags & 0x2) break;
                        u32 id2 = (u32)(uintptr_t)((cf::CObjectParam*)((u8*)((CfObjBase*)self->unkB14) + 0x3E9C))->CObjectParam_getSelfObjectId();
                        it.get()->appendObjectById(id2);
                        break;
                    }
                    if (obj->moveFlags & 0x4) break;
                    u32 id3 = (u32)(uintptr_t)((cf::CObjectParam*)((u8*)((CfObjBase*)self->unkB14) + 0x3E9C))->CObjectParam_getSelfObjectId();
                    it.get()->appendObjectById(id3);
                }
                break;
            }

            case 11: {
                // +0x65A8 : filter + add move targets of every list-3 entry
                {
                    CfEnumListHolder it3;
                    cf::CfObjEnumList* l3 = it3.get();
                    u32 filter = (((CfObjBase*)self->unkB14)->moveFlags & 0x4) ? 0x80000000 : 32;
                    l3->startEnumObjects(filter, 0);
                    u32 id0 = (u32)(uintptr_t)((cf::CObjectParam*)((u8*)((CfObjBase*)self->unkB14) + 0x3E9C))->CObjectParam_getSelfObjectId();
                    it.get()->appendObjectById(id0);
                    for (u32 i = 0; i < l3->mObjList.mCount; i++) {
                        void* base = l3->getObjectAt(i);
                        if (base) base = (u8*)base - 0x3E9C;
                        if (base != ((CfObjBase*)self->unkB14)) {
                            u32 id = (u32)(uintptr_t)((cf::CObjectParam*)((u8*)base + 0x3E9C))->CObjectParam_getSelfObjectId();
                            it.get()->appendObjectById(id);
                        }
                    }
                }
                break;
            }

            case 12: {
                // +0x6680
                void* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
                if (vision != 0 && *(u32*)((u8*)vision + 0) != 0) {
                    it.get()->appendObjectById(*(u32*)((u8*)vision + 0));
                }
                break;
            }

            case 34:
                // +0x66B0 : filter + queue "0x1000" action
                {
                    u32 filter = (((CfObjBase*)self->unkB14)->moveFlags & 0x4) ? 32 : 0x80000000;
                    cf::CfObjEnumList* list = it.get();
                    list->startEnumObjects(filter, 0x800);
                    it.get()->filterActorStatus(0x1000, 0);
                }
                break;
            }
        }
    }

    // ---- second switch setup (+0x66F0) ------------------------------------
    {
        cf::CfObjEnumList* list = it.get();
        if (list->mObjList.mCount == 0) {
            return 0;
        }
        savedCount = list->mObjList.mCount;   // retail keeps it in r22
    }

    if (b5 <= 178) {
        // ---- second switch (jumptable_eu_8052EEE0, 179 entries 0..178) ----
        switch (b5) {
        default:
            break;  // -> +0x7470 (no-op case; includes 0, 3..18, 58, 92, 93,
                    //    113..115, 122, 140, 143..162)

        case 1: {
            // +0x6744
            if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(17)) break;
            if (self->unkB18 != 0) break;
            cf::CfObjEnumList* list = it.get();
            list->mObjList.mCount = 0;
            list->mObjInfoCount = 0;
            void* battleObj = ((cf::CActorParam*)((CfObjBase*)self->unkB14))->CActorParam_findMaxGaugeEntry();
            u32 id = 0;
            if (battleObj != 0) {
                id = (u32)(uintptr_t)((cf::CObjectParam*)((u8*)((CfObjBase*)self->unkB14) + 0x3E9C))->CObjectParam_getSelfObjectId();
                void* obj = MapFx_ResolveOwner(findObjectById((int)id));
                if (obj == 0 || ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() != 0) {
                    if (((CfObjBase*)self->unkB14)->moveFlags & 0x2) {
                        void* player = cf::CfGameManager::getPlayer(0);
                        id = (u32)(uintptr_t)((cf::CObjectParam*)player)->CObjectParam_getSelfObjectId();
                    }
                }
            }
            it.get()->appendObjectById(id);
            break;
        }

        case 2: {
            // +0x6828 (same as case 1 but vtable slot 0x2EC)
            if (((cf::CBattleState*)((u8*)self->unkB14 + 8))->CBattleState_isStatusActive(17)) break;
            if (self->unkB18 != 0) break;
            cf::CfObjEnumList* list = it.get();
            list->mObjList.mCount = 0;
            list->mObjInfoCount = 0;
            void* battleObj = ((cf::CActorParam*)((CfObjBase*)self->unkB14))->CActorParam_findMinGaugeEntry();
            u32 id = 0;
            if (battleObj != 0) {
                id = (u32)(uintptr_t)((cf::CObjectParam*)((u8*)((CfObjBase*)self->unkB14) + 0x3E9C))->CObjectParam_getSelfObjectId();
                void* obj = MapFx_ResolveOwner(findObjectById((int)id));
                if (obj == 0 || ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() != 0) {
                    if (((CfObjBase*)self->unkB14)->moveFlags & 0x2) {
                        void* player = cf::CfGameManager::getPlayer(0);
                        id = (u32)(uintptr_t)((cf::CObjectParam*)player)->CObjectParam_getSelfObjectId();
                    }
                }
            }
            it.get()->appendObjectById(id);
            break;
        }

        case 19: case 20: case 21: case 22: case 23:
        case 24: case 25: case 26: case 27:
            // +0x690C
            it.get()->filterValueAtLeast(0, (f32)(b5 - 18) / 10.0f);
            break;

        case 28: case 29: case 30: case 31: case 32:
        case 33: case 34: case 35: case 36:
            // +0x6940
            it.get()->filterValueBelow(0, (f32)(b5 - 27) / 10.0f);
            it.get()->filterActorStatus(28, 2);
            break;

        case 37:
            // +0x6988
            it.get()->filterValueAtLeast(0, 1.0f);
            break;

        case 38: case 39: case 40: case 41: case 42: case 43:
        case 44: case 45: case 46:
            // +0x69A0
            it.get()->filterValue2AtLeast(0, (f32)(b5 - 37) / 10.0f);
            break;

        case 47: case 48: case 49: case 50: case 51: case 52:
        case 53: case 54: case 55:
            // +0x69D4
            it.get()->filterValue2Below(0, (f32)(b5 - 46) / 10.0f);
            break;

        case 56:
            // +0x6A08
            it.get()->filterValue2AtLeast(0, 1.0f);
            break;

        case 57: {
            // +0x6A20 : position-based action
            ml::CVec3* pos = ((cf::CfObject*)((u8*)((CfObjBase*)self->unkB14) + 0x3E9C))->CfObject_getPosVector();
            it.get()->sortEntriesByDistance(pos);
            break;
        }

        case 59:
            // +0x6A4C
            it.get()->resortByActorValue();
            it.get()->filterValueBelow(0, 0.2f);
            it.get()->filterActorStatus(28, 2);
            break;

        case 60:
            // +0x6A84
            it.get()->resortByActorValue();
            it.get()->filterActorStatus(28, 0);
            break;

        case 61: it.get()->filterArtsGroup(1, 0); break;
        case 62: it.get()->filterArtsGroup(2, 0); break;
        case 63: it.get()->filterArtsGroup(3, 0); break;
        case 64: it.get()->filterArtsGroup(4, 0); break;
        case 65: it.get()->filterArtsGroup(5, 0); break;
        case 66: it.get()->filterArtsGroup(6, 0); break;
        case 67: it.get()->filterArtsGroup(7, 0); break;
        case 68: it.get()->filterArtsGroup(8, 0); break;
        case 69: it.get()->filterArtsGroup(9, 0); break;
        case 70: it.get()->filterArtsGroup(10, 0); break;

        case 71:
            // +0x6B98
            it.get()->filterActorStatus(2054, 0);
            break;

        case 72:
            // +0x6BB0
            it.get()->filterBattleStatus(15, 9, 0);
            break;

        case 73:  it.get()->filterBattleStatus(16, 0);  break;
        case 74:  it.get()->filterBattleStatus(306, 0); break;
        case 75: case 76: case 77: case 78: case 79: case 80:
            // +0x6C14
            it.get()->filterBattleStatus(b5 + 238, 0);
            break;
        case 81:  it.get()->filterBattleStatus(305, 0); break;
        case 82: case 83: case 84: case 85: case 86: case 87:
            // +0x6C2C
            it.get()->filterBattleStatus(b5 + 237, 0);
            break;
        case 88:  it.get()->filterBattleStatus(306, 0); break;
        case 89:  it.get()->filterBattleStatus(206, 0); break;
        case 90:
            // +0x6C5C
            it.get()->filterBattleStatus(207, 208, 0);
            break;
        case 91:  it.get()->filterBattleStatus(209, 0); break;
        case 94:  it.get()->filterBattleStatus(248, 0); break;
        case 95:  it.get()->filterBattleStatus(52, 0);  break;
        case 96:  it.get()->filterBattleStatus(54, 0);  break;
        case 97:  it.get()->filterBattleStatus(51, 0);  break;
        case 98:  it.get()->filterBattleStatus(215, 0); break;
        case 99:  it.get()->filterBattleStatus(88, 0);  break;
        case 100: it.get()->filterBattleStatus(82, 0);  break;
        case 101: it.get()->filterBattleStatus(89, 0);  break;
        case 102: it.get()->filterBattleStatus(83, 0);  break;
        case 103: it.get()->filterBattleStatus(90, 0);  break;
        case 104: it.get()->filterBattleStatus(84, 0);  break;
        case 105: it.get()->filterBattleStatus(87, 0);  break;
        case 106: it.get()->filterBattleStatus(68, 0);  break;
        case 107: it.get()->filterBattleStatus(60, 0);  break;
        case 108: it.get()->filterBattleStatus(69, 0);  break;
        case 109: it.get()->filterBattleStatus(61, 0);  break;
        case 110: it.get()->filterBattleStatus(9, 0);   break;
        case 111: it.get()->filterBattleStatus(11, 0);  break;
        case 112: it.get()->filterBattleStatus(12, 0);  break;
        case 116: it.get()->filterBattleStatus(4, 0);   break;
        case 117: it.get()->filterBattleStatus(2, 0);   break;
        case 118: it.get()->filterBattleStatus(7, 0);   break;
        case 119: it.get()->filterBattleStatus(5, 0);   break;
        case 120: it.get()->filterBattleStatus(6, 0);   break;
        case 121: it.get()->filterBattleStatus(8, 0);   break;
        case 123: it.get()->filterBattleStatus(42, 0);  break;
        case 124: it.get()->filterBattleStatus(43, 0);  break;
        case 125: it.get()->filterBattleStatus(44, 0);  break;
        case 126: it.get()->filterBattleStatus(45, 0);  break;
        case 127: it.get()->filterBattleStatus(17, 0);  break;
        case 128: it.get()->filterBattleStatus(18, 0);  break;
        case 129: it.get()->filterBattleStatus(305, 2); break;
        case 130: it.get()->filterBattleStatus(306, 2); break;
        case 131: it.get()->filterBattleStatus(273, 0); break;
        case 132: it.get()->filterBattleStatus(274, 0); break;
        case 133: it.get()->filterBattleStatus(273, 2); break;
        case 134: it.get()->filterBattleStatus(274, 2); break;
        case 171: it.get()->filterBattleStatus(235, 0); break;
        case 175: it.get()->filterBattleStatus(279, 2); break;

        case 135: case 136: {
            // +0x7184 : mark entries by obj->unk1530
            cf::CfObjEnumList* list = it.get();
            for (u32 i = 0; i < list->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = list->getEntryAt(i);
                CfObjBase* obj = e ? (CfObjBase*)MapFx_ResolveOwner(e->object) : 0;
                if (obj == 0) {
                    if (e) e->field_18 = e->field_18 | 0x70;
                    continue;
                }
                if (b5 == 135) {
                    if (obj->unk1530 == 0) e->field_18 = e->field_18 | 0x70;
                } else {  // 136
                    if (obj->unk1530 != 0) e->field_18 = e->field_18 | 0x70;
                }
            }
            it.get()->removeMarked();
            break;
        }

        case 137: case 138: case 172: case 173: case 174: {
            // +0x723C : mark entries by obj state (vt[0x308]) and liveness
            cf::CfObjEnumList* list = it.get();
            for (u32 i = 0; i < list->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = list->getEntryAt(i);
                CfObjBase* obj = e ? (CfObjBase*)MapFx_ResolveOwner(e->object) : 0;
                if (obj == 0 || ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() == 0) {
                    if (e) e->field_18 = e->field_18 | 0x70;
                    continue;
                }
                int state = (int)(uintptr_t)((cf::CActorParam*)obj)->CActorParam_getStatusCount();
                if (b5 == 174) { if (state <= 3) e->field_18 = e->field_18 | 0x70; }
                else if (b5 == 137) { if (state <= 2) e->field_18 = e->field_18 | 0x70; }
                else if (b5 == 173) { if (state != 2) e->field_18 = e->field_18 | 0x70; }
                else if (b5 == 138) { if (state >= 2) e->field_18 = e->field_18 | 0x70; }
                else if (b5 == 175) { if (state >= 1) e->field_18 = e->field_18 | 0x70; }
            }
            it.get()->removeMarked();
            break;
        }

        case 139:
            // +0x73D4
            it.get()->filterHasRival(((CfObjBase*)self->unkB14)->unk3F10, 0);
            break;

        case 141:
            // +0x73F0
            it.get()->filterNotTargeting(((CfObjBase*)self->unkB14)->unk3F10, 0);
            break;

        case 142:
            // +0x740C
            it.get()->filterNotEngaged(((CfObjBase*)self->unkB14)->unk3F10, 0);
            break;

        case 163: case 164: case 165: case 166: case 167:
        case 168: case 169: case 170: {
            // +0x7428
            CfObjBase* obj = (CfObjBase*)findObjB28ById((int)b5 - 163);
            if (obj != 0) {
                it.get()->filterNotTargeting(obj->unk3F10, 0);
            } else {
                cf::CfObjEnumList* list = it.get();
                list->mObjList.mCount = 0;
                list->mObjInfoCount = 0;
            }
            break;
        }

        case 176: case 177: case 178: {
            // +0x7038 : mark entries by tags 279/110..113 and unk3374
            cf::CfObjEnumList* list = it.get();
            for (u32 i = 0; i < list->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = list->getEntryAt(i);
                CfObjBase* obj = e ? (CfObjBase*)MapFx_ResolveOwner(e->object) : 0;
                if (obj == 0) {
                    if (e) e->field_18 = e->field_18 | 0x70;
                    continue;
                }
                if (((cf::CActorParam*)obj)->CBattleState_isStatusActive(279)) { e->field_18 = e->field_18 | 0x70; continue; }
                if (((cf::CActorParam*)obj)->CBattleState_isStatusActive(110) &&
                    ((cf::CActorParam*)obj)->CBattleState_isStatusActive(111) &&
                    ((cf::CActorParam*)obj)->CBattleState_isStatusActive(112)) {
                    if (((cf::CActorParam*)obj)->CBattleState_isStatusActive(113)) { e->field_18 = e->field_18 | 0x70; continue; }
                }
                if (b5 == 178) {
                    if (!(obj->unk3374 & 0x1000)) e->field_18 = e->field_18 | 0x70;
                } else {  // 176, 177
                    if (!(obj->unk3374 & 0x1000)) {
                        e->field_18 = e->field_18 | 0x70;
                    } else if (((cf::CActorParam*)obj)->CBattleState_isStatusActive(16)) {
                        e->field_18 = e->field_18 | 0x70;
                    }
                }
            }
            it.get()->removeMarked();
            break;
        }
    }

    // ---- common tail (+0x7470) --------------------------------------------
    {
        void* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (vision != 0 && *(u32*)((u8*)vision + 0) != ((CfObjBase*)self->unkB14)->unk3F10) {
            // Retail packs the four q bytes into two u32 word-pairs in a
            // stack array {q9,q11} / {q10,q12} and iterates the pair twice:
            //   pair A: word = q[9]  (b9),  other/threshold = q[10] (b10)
            //   pair B: word = q[11] (b11), other/threshold = q[12] (b12)
            cf::CfObjEnumList* list = it.get();
            for (u32 pair = 0; pair < 2; pair++) {
                u32 word = (pair == 0) ? b9 : b11;
                u32 other = (pair == 0) ? b10 : b12;
                if (word == 0) continue;
                for (u32 i = 0; i < list->mObjList.mCount; i++) {
                    cf::CfObjEnumList::sObjInfo* e = list->getEntryAt(i);
                    CfObjBase* obj = e ? (CfObjBase*)MapFx_ResolveOwner(e->object) : 0;
                    if (obj == 0) continue;
                    if (word - 17 > 60) continue;
                    switch (word) {  // jumptable_eu_8052EDEC, words 17..77
                    case 17: case 18: case 19: {
                        // +0x7528
                        void* target = (cf::CfObjectMove*)((cf::CfObjectActor*)obj);
                        f32 dist = CREvtLight_DistToTarget((u8*)((CfObjBase*)self->unkB14) + 0x3E9C, target);
                        if (dist <= (f32)other) {
                            int st = CREvtLight_AngleState((u8*)((CfObjBase*)self->unkB14) + 0x3E9C, target);
                            if (word == 17) { if ((st & 0xFF) != 1) e->field_18 = e->field_18 | 0x70; }
                            else if (word == 18) { if ((st & 0xFF) != 4) e->field_18 = e->field_18 | 0x70; }
                            else { if ((st & 0xFF) != 2) e->field_18 = e->field_18 | 0x70; }
                        } else {
                            e->field_18 = e->field_18 | 0x70;
                        }
                        break;
                    }
                    case 20: {
                        // +0x7620
                        f32 dist = CREvtLight_DistToTarget((u8*)((CfObjBase*)self->unkB14) + 0x3E9C,
                                                 (cf::CfObjectMove*)((cf::CfObjectActor*)obj));
                        if (dist < (f32)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 21: {
                        // +0x75D8
                        f32 dist = CREvtLight_DistToTarget((u8*)((CfObjBase*)self->unkB14) + 0x3E9C,
                                                 (cf::CfObjectMove*)((cf::CfObjectActor*)obj));
                        if (dist >= (f32)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 22: {
                        // +0x7740 (args swapped: state of obj vs self)
                        int st = CREvtLight_AngleState((cf::CfObjectMove*)((cf::CfObjectActor*)obj),
                                               (u8*)((CfObjBase*)self->unkB14) + 0x3E9C);
                        if ((st & 0xFF) != 1) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 23: {
                        int st = CREvtLight_AngleState((cf::CfObjectMove*)((cf::CfObjectActor*)obj),
                                               (u8*)((CfObjBase*)self->unkB14) + 0x3E9C);
                        if ((st & 0xFF) != 4) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 24: {
                        int st = CREvtLight_AngleState((cf::CfObjectMove*)((cf::CfObjectActor*)obj),
                                               (u8*)((CfObjBase*)self->unkB14) + 0x3E9C);
                        if ((st & 0xFF) != 2) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 25: {
                        // +0x77DC : vt[0x328] returns struct; u16 flag bits
                        void* st = ((cf::CActorParam*)obj)->CActorParam_getBattleHitFlags();
                        if (*(u16*)st & 1) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 26: {
                        void* st = ((cf::CActorParam*)obj)->CActorParam_getBattleHitFlags();
                        if (*(u16*)st & 4) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 27: {
                        void* st = ((cf::CActorParam*)obj)->CActorParam_getBattleHitFlags();
                        if (*(u16*)st & 2) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 60: {
                        // +0x786C : vt[0x108] value difference
                        int mine = (int)(uintptr_t)((cf::CActorParam*)((CfObjBase*)self->unkB14))->CActorParam_getActorLevel();
                        int theirs = (int)(uintptr_t)((cf::CActorParam*)obj)->CActorParam_getActorLevel();
                        if (theirs - mine < (int)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 61: {
                        int mine = (int)(uintptr_t)((cf::CActorParam*)((CfObjBase*)self->unkB14))->CActorParam_getActorLevel();
                        int theirs = (int)(uintptr_t)((cf::CActorParam*)obj)->CActorParam_getActorLevel();
                        if (theirs - mine > (int)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 72: {
                        // +0x7904 : reversed difference
                        int mine = (int)(uintptr_t)((cf::CActorParam*)((CfObjBase*)self->unkB14))->CActorParam_getActorLevel();
                        int theirs = (int)(uintptr_t)((cf::CActorParam*)obj)->CActorParam_getActorLevel();
                        if (mine - theirs < (int)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 73: {
                        int mine = (int)(uintptr_t)((cf::CActorParam*)((CfObjBase*)self->unkB14))->CActorParam_getActorLevel();
                        int theirs = (int)(uintptr_t)((cf::CActorParam*)obj)->CActorParam_getActorLevel();
                        if (mine - theirs > (int)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 74: {
                        // +0x76D4 : |selfVert - objVert| >= threshold
                        // Retail: fabs(f1,f0); frsp f1,f1  -> fabsf(). Use
                        // ml::math::abs (NW4R FAbs) per MWCC_CASES
                        // (fabs+frsp pair), NOT libc fabsf.
                        void* selfPos = ((cf::CfObject*)((u8*)((CfObjBase*)self->unkB14) + 0x3E9C))->CfObject_getPosVector();
                        void* objPos  = ((cf::CfObjectActor*)obj)->CfObject_getPosVector();
                        f32 dz = *(f32*)((u8*)selfPos + 4) - *(f32*)((u8*)objPos + 4);
                        if (mlAbs(dz) >= (f32)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 75: {
                        void* selfPos = ((cf::CfObject*)((u8*)((CfObjBase*)self->unkB14) + 0x3E9C))->CfObject_getPosVector();
                        void* objPos  = ((cf::CfObjectActor*)obj)->CfObject_getPosVector();
                        f32 dz = *(f32*)((u8*)selfPos + 4) - *(f32*)((u8*)objPos + 4);
                        if (mlAbs(dz) < (f32)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 76:
                        // +0x799C
                        if (!(obj->unk3374 & 0x1000)) e->field_18 = e->field_18 | 0x70;
                        break;
                    case 77:
                        if (obj->unk3374 & 0x1000) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                }
            }
            it.get()->removeMarked();
        }
    }

    // ---- finalization (+0x7A08) -------------------------------------------
    if (b6 == 9 || b6 == 10) {
        cf::CfObjEnumList* list = it.get();
        if (savedCount != list->mObjList.mCount) {
            return 0;
        }
    }
    {
        cf::CfObjEnumList* list = it.get();
        if (list->mObjList.mCount != 0) {
            result = it.get()->findFirstCleanObjectId();
        }
    }
    return (void*)result;
}}



// ---------------------------------------------------------------------------
// aiDispatchAct -- AI-action dispatcher (retail 0x80152D08, 0x151C bytes).
// Given a 0x20-byte action-query struct, builds a CfObjEnumList of event
// entries (switch on byte 8 = sel), filters it (switch on byte 7 = op),
// and returns the selected entry payload (findFirstCleanObjectId) or 0.
// ---------------------------------------------------------------------------

// Object view for indirect vtable calls (ring.queue.slots 0x00..0x328).

// CfObjEnumList fields accessed by this function.


// Move-subobject interface view used by aiRebootAction: slot 0x4C returns
// the battle handle, slot 0x50 sets/clears it.


// Resets the action ring (count/start/trailer), then queries the party's
// current state via three tagged probes (3 / 0x1c / 0x805); if none hits,
// queues action 0x31 and refreshes the battle-object handle.
extern "C" void aiRebootAction(cf::CAIAction* action) {
    // Reset the ring; retail computes ring.unk4|4 between clearing ring.queue.count/ring.queue.head.
    action->ring.unk4 = action->ring.unk4 | 4;
    action->ring.queue.count = 0;
    action->ring.queue.head = 0;
    std::memset(action->trailer, 0, 0x20);

    // Three tagged probes on the party's state sub-object (vt slot 0x30).
    // Retail re-reads action->unkB14 before every probe and caches the party
    // pointer in a callee-saved reg only within each probe block.
    u32 tagA;
    u32 tagB;
    u32 tagC;
    {
        CAIPartyObj* pr1 = (CAIPartyObj*)action->unkB14;
        tagA = *(u32*)((cf::CObjectState*)pr1->unk04)->getStateData();
        if (testActorStatus(pr1, &tagA, 3) == 0) {
            CAIPartyObj* pr2 = (CAIPartyObj*)action->unkB14;
            tagB = *(u32*)((cf::CObjectState*)pr2->unk04)->getStateData();
            if (testActorStatus(pr2, &tagB, 0x1c) == 0) {
                CAIPartyObj* pr3 = (CAIPartyObj*)action->unkB14;
                tagC = *(u32*)((cf::CObjectState*)pr3->unk04)->getStateData();
                if (testActorStatus(pr3, &tagC, 0x805) == 0) {
                    CfObjectMove_setAnimModeArgs(
                        (u8*)(CAIPartyObj*)action->unkB14 + 0x3E9C, 0x31, 0, -1, 1);
                }
            }
        }
    }

    // Resolve the battle object from the move sub-object's vt slot 0x4C;
    // clear its action when it matches this party (or the party reports an
    // active battle via vt slot 0x5C0, probed with the resolved object).
    CAIPartyObj* cur = (CAIPartyObj*)action->unkB14;
    int src = ((cf::CObjectParam*)((u8*)cur + 0x3E9C))->CObjectParam_getSelfObjectId();
    cf::CfObjectActor* obj = static_cast<cf::CfObjectActor*>(MapFx_ResolveOwner(findObjectById(src)));
    cur = (CAIPartyObj*)action->unkB14;
    if (obj == (void*)cur || ((cf::CfObjectActor*)cur)->CfObjectActor_sharesMoveFlags(obj) != 0) {
        ((cf::CObjectParam*)((u8*)action->unkB14 + 0x3E9C))->CObjectParam_signalActionEnd(0);
    }
}
// Walks the AI config table (*gAIActionTable): finds the entry whose id
// matches (0x70/0x65 derived from the party flags when sel == 0, else sel
// itself) and whose arts id matches (the party's current arts id when
// sel == 0, else 0). The table's u16 fields are stored byte-swapped
// (little-endian export), so they go through aiSwap16 on load. On a hit the action ring is cleared,
// the art name is recorded (strlen -> unkB10, strcpy -> unkB00), and the
// entry's 0xC-byte action sub-entries are installed via aiActionStoreIndexedBytes.
// sel doubles as the lookup id throughout: retail keeps it in one
// callee-saved register, re-derived to 0x70/0x65/0x63 as the walk proceeds.
extern "C" void aiInstallArts(cf::CAIAction* self, u32 sel) {
    cf::CAIActionTable* table = gAIActionTable;
    u32 want;
    u32 raw = table->count;
    u16 count = aiSwap16(raw);
    const u8* cur = (const u8*)table + 2;

    if (sel == 0) {
        u32 flags = ((cf::CAIPartyInfo*)self->unkB14)->flags;
        if (flags & 0x2)
            sel = 0x70;
        else if (flags & 0x4)
            sel = 0x65;
        if (sel != 0) {
            // Declared index-first: MWCC hands the pointer the lower
            // callee-saved register this way (retail r25=ptr, r26=idx).
            u32 i = 0;
            u8* p = (u8*)self->entries;
            while (i < 0xA0) {
                std::memset(p, 0, 0xE);
                p += 0xE;
                i++;
            }
            // Countdown form: MWCC converts the unused-counter loop to
            // mtctr/bdnz with an initial zero guard.
            u32 k = 0;
            while (k < count) {
                const cf::CAIActionTableEntry* e = (const cf::CAIActionTableEntry*)cur;
                if (e->id == sel &&
                    (u32)aiSwap16(e->artsId) ==
                        (u32)((cf::CAIPartyInfo*)self->unkB14)->artsId) {
                    char name[0x11];
                    std::memcpy(name, e->name, 0x10);
                    sel = 0;
                    name[0x10] = (u8)sel;
                    self->unkB10 = (u32)std::strlen(name);
                    std::strcpy((char*)&self->unkB00, name);
                    {
                        const cf::CAIActionSubEntry* s = e->actions;
                        for (s32 j = 0; j < e->actionCount; j++) {
                            aiActionStoreIndexedBytes((unsigned char*)self, j, s->b0, s->b2, s->b3,
                                          s->b5, s->b4, s->b6, s->b7, s->b8, s->b9,
                                          s->b10, s->b11, (int)sel);
                            s++;
                        }
                    }
                    return;
                }
                cur += 0x16 + e->actionCount * 0xC;
                i++;
            }
        }
        sel = 0x63;
        want = 0;
    }

    {
        // Derived via the entries member (same address as table+2, but a
        // distinct expression so MWCC keeps the base pointer live like retail).
        const cf::CAIActionTableEntry* p =
            (const cf::CAIActionTableEntry*)table->entries;
        u32 i = 0;
        while (i < count) {
            if (p->id == sel &&
                (u32)aiSwap16(p->artsId) ==
                    (u32)want) {
                char name[0x11];
                std::memcpy(name, p->name, 0x10);
                sel = 0;
                name[0x10] = (u8)sel;
                self->unkB10 = (u32)std::strlen(name);
                std::strcpy((char*)&self->unkB00, name);
                {
                    const cf::CAIActionSubEntry* s = p->actions;
                    for (s32 j = 0; j < p->actionCount; j++) {
                        aiActionStoreIndexedBytes((unsigned char*)self, j, s->b0, s->b2, s->b3,
                                      s->b5, s->b4, s->b6, s->b7, s->b8, s->b9,
                                      s->b10, s->b11, (int)sel);
                        s++;
                    }
                }
                return;
            }
            p = (const cf::CAIActionTableEntry*)(p->actions + p->actionCount);
            i++;
        }
    }
}
