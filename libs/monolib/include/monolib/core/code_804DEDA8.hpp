#pragma once

#include <types.h>

#include "monolib/core/CScheduleItem.hpp"
#include <revolution/gx/GXTypes.h>
#include "monolib/math/CVec3.hpp"

namespace ml {
struct CCol4;
}

// Schedule item pool (sScheduleItemPool, 0x10 bytes in .bss).
struct CScheduleItemPool {
    CScheduleItem* base; // 0x0: item array (stride 0x58)
    s32 count;           // 0x4
    s32 freeCount;       // 0x8
    s32 lastHandle;      // 0xC

    // Claim the first free item of the ring, starting at the most recently
    // released handle: clear its slots, stamp its pool index and move the
    // cursor past it. NULL when the pool is full or every slot is taken.
    CScheduleItem* claim() {
        if (freeCount < count) {
            s32 idx = lastHandle;
            s32 last = idx;
            do {
                if (base[idx].mPoolIndex < 0) {
                    base[idx].ClearSlots();
                    base[idx].mPoolIndex = idx;
                    lastHandle = (idx + 1) % count;
                    freeCount++;
                    return &base[idx];
                }
                idx = (idx + 1) % count;
            } while (idx != last);
        }
        return NULL;
    }
};

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" CScheduleItemPool sScheduleItemPool;
// (schedReleaseItemSlots is now CScheduleItem::ReleaseSlots; stale decl retired.)

// Effect-node pool allocator defined in this TU. The effect startup code in
// code_804C8718.cpp includes this header instead of redeclaring it locally.
u8* SchedNode_AllocPool(u32 size, s32 count);

// Plain 3-float vector POD. Nesting the floats in a nameless struct makes
// MWCC use lwz/stw for struct copies (same trick as ml::CVec3).
struct AnimVec3 {
    struct {
        f32 x;
        f32 y;
        f32 z;
    };
};

// Plain 4-float vector POD (same lwz/stw copy trick as AnimVec3).
struct AnimVec4 {
    struct {
        f32 x;
        f32 y;
        f32 z;
        f32 w;
    };
};

// Result of CSchedAnimItem::SplitHue: hue sector fraction, delta/max and the
// max channel of a scaled RGB triple.
struct HueSplitOut {
    f32 mHue;   // 0x00
    f32 mDelta; // 0x04
    f32 mMax;   // 0x08
};


// View of the schedule item used by the anim/entry helpers (FrameRate,
// AdvanceCursor): f32 at 0x00, byte frame fields at 0x05/0x06, f32s at
// 0x0C/0x10. Overlaps CScheduleItem (same object, different class view).
struct CEntryElem;
struct CSchedule;
struct SplinePt;

struct CSchedAnimItem {
    f32 mField00;   // 0x00
    union {         // 0x04: flag byte (MWCC allocates bitfields MSB-first)
        u8 field_0x04; // raw view: bit 0x20/0x40 = non-identity scale, bit 0x80
        struct {
            u8 mFlagBit07 : 1;  // bit 7
            u8 mScaleFlag : 2;  // bits 5-6 (0x60): non-identity scale flag
            u8 mFlagBit04 : 1;  // bit 4
            u8 mFlagBit03 : 1;  // bit 3
            u8 mFlagBits02 : 3; // bits 2-0
        };
    };
    u8 mField05;    // 0x05: entry-run start (written by SchedEntry_PickRandom)
    u8 mField06;    // 0x06
    u8 mField07;    // 0x07: entry-run tail count (written by SchedEntry_PickRandom)
    u8 _pad08[4];   // 0x08..0x0B
    union {         // 0x0C..0x30: three anim vectors (also read component-wise
                    // as the flat mFieldNN floats below)
        struct {
            AnimVec3 mVecScale; // 0x0C
            AnimVec3 mVecPos;   // 0x18
            AnimVec3 mVecColor; // 0x24
        };
        struct { // handle view: shared-component pointers (bit-punned)
            f32* mRef0; // 0x0C
            f32* mRef1; // 0x10
            f32* mRef2; // 0x14
        };
        struct { // flat component-wise float view (sequential, 0x0C..0x2C)
            f32 mField0C; // 0x0C
            f32 mField10; // 0x10
            f32 mField14; // 0x14
            f32 mField18; // 0x18
            f32 mField1C; // 0x1C
            f32 mField20; // 0x20
            f32 mField24; // 0x24
            f32 mField28; // 0x28
            f32 mField2C; // 0x2C
        };
        struct { // s16 pair view of the first vector word (slot handles)
            u16 mSlot0C;
            u16 mSlot0E;
        };
        AnimVec4 mQuad0C; // 0x0C: 16-byte quad view spanning +0x0C..+0x1B
        u32 mSplineMode;  // 0x0C: UpdateSpline14 mode word (9-11 = spline)
        struct { // byte/extended-float view used by AdvanceQuad
            u8 mByte0C;       // 0x0C: low byte of the first scale float
            u8 _pad0D[3];     // 0x0D..0x0F
            ml::CVec3 mVel10; // 0x10: per-frame velocity
            u8 mByte1C;       // 0x1C..0x1F: per-channel color bytes
            u8 mByte1D;
            u8 mByte1E;
            u8 mByte1F;
            u8 _pad20[4];
            u8 mByte24;       // 0x24
            u8 _pad25[3];
            ml::CVec3 mPos28; // 0x28: position/color working vector
            ml::CVec3 mMul34; // 0x34: per-channel multipliers
        };
    };

    // HSV-style channel decomposition of a scaled RGB triple (`this` unused).
    void SplitHue(HueSplitOut* out, const AnimVec3* src, f32 div);
    // HSV-like -> RGB conversion scaled by `mul` (`this` unused).
    void HsvToRgb(AnimVec3* out, const AnimVec3* hsv, f32 mul);
    // Tinted colour of this colour anim item, as bytes in a shared scratch.
    GXColor* TintColor(const ml::CCol4* tint);
    // Entry-blob run interpreter: advances the frame by `rate` and returns
    // the run's first element (NULL while inactive or finished).
    CEntryElem* ResolveElem(CEntryElem* entries, s32 stride, CSchedule* sched, f32 rate);
    // Interpolation factor of the current frame within the run.
    f32 FrameRate(CEntryElem* entries, s32 index);
    // Per-kind initializers (`base` = entry blob, NULL for defaults).
    void InitVec28(u8* base);
    void InitVec28B(u8* base);
    void RerollSlots(u8* base);
    void BlendFrameU16(u8* base);
    void InitRandDir14(u8* base, f32* ref);
    void InitRand08(u8* base);
    void InitSlots(u8* base);
    void InitQuad14(u8* base);
    void InitRand3Ch(u8* base);
    void InitPosDir(u8* base, u8 arg3);
    void InitColor10(u8* base);
    void InitVec10(u8* base);
    // Per-kind per-frame updaters (advance the run by `f1`). The float comes
    // before the schedule: retail callers load f1 between the r4 and r5 args.
    void AdvanceVec28(CEntryElem* entries, f32 f1, CSchedule* sched);
    void AdvanceVec28B(CEntryElem* entries, f32 f1, CSchedule* sched);
    void AdvanceColor8(CEntryElem* entries, f32 f1, CSchedule* sched);
    void UpdateSpline14(CEntryElem* entries, f32 f1, CSchedule* sched);
    void AdvanceCursor(CEntryElem* entries, f32 f1, CSchedule* sched);
    void RefreshSlotHandles(CEntryElem* entries, f32 f1, CSchedule* sched);
    void AdvanceScale4(CEntryElem* entries, f32 f1, CSchedule* sched);
    void LerpVec24(CEntryElem* entries, f32 f1, CSchedule* sched);
    void AdvanceQuad(CEntryElem* entries, f32 f1, CSchedule* sched);
    void AdvanceColor10(CEntryElem* entries, f32 f1, CSchedule* sched);
    void RefreshScaleVec(CEntryElem* entries, f32 f1, CSchedule* sched);
    // Four-point spline window evaluator (`this` unused).
    void EvalSpline(ml::CVec3* outPos, f32* outVal, s32 mode, SplinePt** pts, f32 t);
};

// Schedule resource / item / effect-object pools (code_804DEDA8.cpp).
struct CResEntry;
struct CItemEntry;
struct ScheduleEntry;
struct CTexLoader;
struct EffSrc3; // effect spawn source (defined in effect/code_804CC2B8.cpp)
class CScn;
class CScnItemModel;
void SchedElem_ClaimNode(CSchedule* sched, s32 prio, CEffectObj* obj, f32 delta);
u32 SchedFx_AllocPool(u32 size, s32 count);
s32 SchedFx_ClaimConstruct(ScheduleEntry* entries, CItemEntry* entry, CSchedule* sched, s32 slot, u8 index);
u32 SchedItem_AllocPool(u32 size, s32 count);
s32 SchedNode_ClaimActivate(const EffSrc3* src);
void SchedRes_AllocElemTables(u32 count);
u8* SchedRes_EntryByIndex(CResEntry* lookup, int index);
s32 SchedRes_FindEntryValue(CResEntry** outEntry, u32* outValue, u32 key, u32 index);
s32 SchedRes_FindOrClaim(u32 key);
const char* SchedRes_FindValueByKey(CResEntry* lookup, ScheduleEntry* key);
s32 SchedRes_ReleaseEntries(u32 key);
CScnItemModel* SchedRes_ResetAnimViaTable(CResEntry* lookup, CScn* scene, int index);
void SchedTexLoadCached(CTexLoader* mgr, s32 index, GXTexMapID texMap, GXTexWrapMode wrapMode);
