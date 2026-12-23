// Scene collision queries: ground resolve and the query front end.

#include <harness_catalog.h>
#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/coli/CColiMoverState.hpp"
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>
#include <nw4r/db/db_assert.h>
#include "monolib/effect/code_804CC2B8.hpp"
#include "monolib/scn/ScnResWork.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

// Begin a registration pass over the scene resources. select picks between
// the default matrix configuration pass (beginColiPass) and the linked-
// object/default-table swapping pass (beginLinkPass).
// Begin a registration pass over the scene resources.
//
// Sets up the shared crossing state (anchor position, thresholds, flags),
// quantizes the movement vector via ScnRes_QuantizeVecSteps, then walks every enabled
// resource entry (push pass + resolve pass), recording height crossings into
// the history table and finally re-resolving the ground height against the
// recorded data.
// NOTE: partial reconstruction - the tail of retail is not fully visible in
// the reference listing; control flow here follows the visible structure.
extern "C" s32 ScnRes_ResolveGroundHeight(ml::CVec3* pos, const ml::CVec3* anchor, u32 filterA, u32 filterB,
                                          s32 pushMode, u32 flag, f32 t1, f32 t2, f32 t3, f32 t4, f32 t5) {
    ScnWork* w = (ScnWork*)sColiHitList;
    // Retail calls this helper with the entry index; the TU-local definition
    // is declared without parameters, so go through a typed pointer.
    s32 (*recordCrossing)(s32) = (s32 (*)(s32))&ScnRes_DispatchCrossCb_EEEC;

    // Publish the anchor and thresholds into the shared state block.
    w->anchor[0] = anchor->x;
    w->anchor[1] = anchor->y;
    w->anchor[2] = anchor->z;
    ScnResHeightThreshold = t4;
    ScnResMoveThreshold = t1;
    ScnResGroundCrossFlag = 0;
    ScnResCrossNotifyFlag = 0;
    ScnResFlatCrossFlag = 0;

    // Working copy of the current position, offset by the second threshold.
    ml::CVec3 cur;
    cur.x = pos->x;
    cur.y = pos->y;
    cur.z = pos->z;
    ml::CVec3 base;
    base.x = pos->x;
    base.y = pos->y + t2;
    base.z = pos->z;

    // Quantize the step length of the working vector.
    f32 stepLen;
    s32 steps = ScnRes_QuantizeVecSteps(&cur.x, &stepLen, pushMode != 0 ? 1 : 0, t5);
    (void)steps;

    f32 dy = t1 * t1;
    f32 moveY = t1 + t5;
    s32 crossed = 0;

    // Pass 1: walk every enabled entry, accumulate crossings.
    for (s32 i = 0; i < (s32)sColiHitCount; ++i) {
        ScnResourceEntry* e = &w->entries[i];
        e->mid.x += cur.x;
        e->mid.y += cur.y;
        e->mid.z += cur.z;
        e->mid.y += moveY;
        sColiMoverState.beginColiPass(base, 0, 1, t1);
        if (sColiHitCount == 0) {
            continue;
        }
        s32 count = 0;
        for (s32 j = 0; j < (s32)sColiHitCount; ++j) {
            if (!((1 << j) & sColiHitMask)) {
                continue;
            }
            // Distance from the tracked point to entry j's position.
            f32 dx = base.x - w->entries[j].mid.x;
            f32 dyy = base.y - w->entries[j].mid.y;
            f32 dz2 = base.z - w->entries[j].mid.z;
            f32 distSq = dx * dx + dyy * dyy + dz2 * dz2;
            if (distSq >= dy) {
                continue;
            }
            f32 inv = nw4r::math::FSqrt(distSq);
            f32 scale = 1.0f / inv;
            if (pushMode != 0) {
                w->entries[j].mid.x += (t1 - scale) * dx;
                w->entries[j].mid.y += (t1 - scale) * dyy;
                w->entries[j].mid.z += (t1 - scale) * dz2;
                base.x += scale * dx / t1;
                base.y += scale * dyy / t1;
                base.z += scale * dz2 / t1;
            } else {
                w->entries[j].mid.y -= scale * dyy;
                ScnResCrossNotifyFlag = 1;
            }
            ++count;
        }
        if (crossed == 0) {
            crossed = recordCrossing(i);
        }
    }

    // Pass 2: resolve remaining collisions against the recorded history.
    for (s32 i = 0; i < (s32)sColiHitCount; ++i) {
        if (!((1 << i) & sColiHitMask)) {
            continue;
        }
        ScnResourceEntry* e = &w->entries[i];
        f32 dx = base.x - e->mid.x;
        f32 dyy = base.y - e->mid.y;
        f32 dz2 = base.z - e->mid.z;
        if (base.y > e->mid.y) {
            f32 distSq = dx * dx + dyy * dyy + dz2 * dz2;
            if (distSq >= dy) {
                continue;
            }
            f32 inv = nw4r::math::FSqrt(distSq);
            f32 scale = 1.0f / inv;
            f32 push = scale * (t1 - scale);
            w->entries[i].mid.x += push * dx;
            w->entries[i].mid.y += push * dyy;
            w->entries[i].mid.z += push * dz2;
            ScnResCrossNotifyFlag = 1;
            if (crossed == 0) {
                crossed = recordCrossing(i);
            }
        } else {
            f32 distSq = dx * dx + dz2 * dz2;
            if (distSq >= dy) {
                continue;
            }
            f32 inv = nw4r::math::FSqrt(distSq);
            f32 scale = 1.0f / inv;
            w->entries[i].mid.y += scale * dyy;
            ScnResCrossNotifyFlag = 1;
        }
    }

    // Final vertical clamp: find the highest entry surface below the point.
    f32 bestY = base.y;
    s32 found = 0;
    for (s32 i = 0; i < (s32)sColiHitCount; ++i) {
        ScnResourceEntry* e = &w->entries[i];
        if (e->mid.y < 0.0f && e->mid.y > pos->y && e->mid.y < bestY) {
            bestY = e->mid.y;
            found = 1;
        }
    }

    s32 result = crossed;
    if (found != 0 && bestY - base.y <= 0.5f * t2) {
        f32 lowest = bestY - 0.5f * t2;
        f32 hi = 0.0f;
        s32 seen = 0;
        for (s32 i = 0; i < (s32)sColiHitCount; ++i) {
            ScnResourceEntry* e = &w->entries[i];
            if (e->mid.y > 0.0f && base.y - e->mid.y > lowest) {
                continue;
            }
            if (e->mid.y < hi || seen == 0) {
                hi = e->mid.y;
                seen = 1;
            }
            if (e->mid.y > t4) {
                result = 1;
            }
        }
        if (seen != 0) {
            w->anchor[1] = hi;
        }
    }
    return result;
}

// Begin a registration pass over the scene resources.
s32 ScnRes_RegPassSelect_E2E8(const ml::CVec3* offset, u32 flags, int mode, int select, f32 radius) {
    if (select != 0) {
        sColiMoverState.beginColiPass(*offset, flags, mode, radius);
    } else {
        sColiMoverState.beginLinkPass(*offset, flags, mode, radius);
    }
    return sColiHitCount;
}

// Forward the segment-query pass to the collision manager and surface the
// shared entry count.
s32 ScnRes_SegQueryForward_E348(const void* start, const void* end, u32 filterA, u32 filterB,
                  u32 flag) {
    sColiMoverState.segVolumePass(*static_cast<const ml::CVec3*>(start), *static_cast<const ml::CVec3*>(end), filterA, filterB, flag);
    return sColiHitCount;
}

// Forward the vertical ray registration pass to the collision manager.
s32 ScnRes_VertRayForward_E398(const void* pos, u32 filterA, u32 mode, u32 flag, f32 rayLen,
                                          f32 yBound) {
    sColiMoverState.updownRayPass(*static_cast<const ml::CVec3*>(pos), filterA, mode, flag, rayLen, yBound);
    return sColiHitCount;
}

void ScnRes_ObbQueryForward_E3E0(ColiStreamCb ctx, const ml::CMat34& mtx, u32 flagsA, u32 flagsB, f32 sx, f32 sy,
                                 f32 sz) {
    sColiMoverState.obbVolumePass(ctx, mtx, flagsA, flagsB, sx, sy, sz);
}

// Run the mover ray pass variant, then project the tracked position when
// any resource entry is active.
s32 ScnRes_MoverRayProject(ml::CVec3* out, const ml::CVec3* pos, u32 filter, u32 mode, f32 rayLen,
                            f32 yBound) {
    sColiMoverState.updownRayFlag(*pos, filter, mode, rayLen, yBound);
    if (sColiHitCount != 0) {
        return ScnRes_ProjectTracked(out);
    }
    return 0;
}





s32 ScnRes_Notify2Word_E458(const void* from, const void* to) {
    return sColiMoverState.launchRayScan(*static_cast<const ml::CVec3*>(from), *static_cast<const ml::CVec3*>(to));
}

s32 ScnRes_Notify5Ptr_E470(void* src, void* dst, f32* angle, u32 flagsA, u32 flagsB, f32 yOff,
                                      f32 yRange) {
    return sColiMoverState.scanVertQuery(*static_cast<ml::CVec3*>(src), *static_cast<ml::CVec3*>(dst), angle, flagsA, flagsB, yOff, yRange);
}

u32 ScnRes_IsStateActive_E4A0() {
    return sColiMoverState.hasRayTable();
}

s32 ScnRes_GetEntryCount_E4AC() {
    return sColiHitCount;
}

// Copy the 12-byte header of resource entry [index] into dst.
void ScnRes_CopyEntryHead(ml::CVec3* dst, int index) {
    ScnResourceEntry* entries = (ScnResourceEntry*)sColiHitList;
    *dst = entries[index].head;
}

// Copy the 12-byte secondary header of resource entry [index] into dst.
void ScnRes_CopyEntryMid(ml::CVec3* dst, int index) {
    ScnResourceEntry* entries = (ScnResourceEntry*)sColiHitList;
    *dst = entries[index].mid;
}

ml::CVec3* ScnRes_GetEntryPtr_E50C(u32 idx) { return &((ScnResourceEntry*)sColiHitList)[idx].head; }

ml::CVec3* ScnRes_GetEntryHead2_E520(int index) {
    return &((ScnResourceEntry*)sColiHitList)[index].mid;
}

s32 ScnRes_ProjThunk_E538(ml::CVec3* out) { return ScnRes_ProjectTracked(out); }

// Fetch the scale/pair table row referenced by resource entry [index].
s32 ScnRes_FetchScaleRow_E53C(f32* dst, s32 index) {
    u8 code = ((ScnResourceEntry*)sColiHitList)[index].tri->field_0x0F;
    if (code != 0) {
        s32 sel = code - 1;
        dst[0] = sColiMoverState.field_0x4C[sel * 2];
        dst[1] = 0.0f;
        dst[2] = sColiMoverState.field_0x4C[sel * 2 + 1];
        return 1;
    }
    return 0;
}

int ScnRes_HasFlaggedEntry_E5A0(u32 flags) { return ScnRes_ScanFlaggedEntry_EE54(flags); }

int ScnRes_EntryFlagThunk_E5A4(u32 flags, u32 index) { return ScnRes_IsEntryFlagged_EEAC(flags, index); }

s32 ScnRes_TableByteThunk_E5A8(u32* dst, u32 mask, u32 index, u32 offset) {
    return ScnRes_ReadTableByte_EDFC(dst, mask, index, offset);
}

int ScnRes_HasHighFlagEntry_E5AC() {
    return ScnRes_ScanFlaggedEntry_EE54(0x8000);
}

int ScnRes_GetCrossFlagA_E5B8() { return ScnResGroundCrossFlag; }

int ScnRes_GetCrossFlagB_E5C0() { return ScnResCrossNotifyFlag; }

// Scan the resource entries for one whose info selects an enabled mask bit.
s32 ScnRes_AnyEntryValued_E5C8() {
    s32 count = sColiHitCount;
    ScnResourceEntry* entries = (ScnResourceEntry*)sColiHitList;
    for (; count > 0; --count) {
        if (entries->value != 0) {
            return 1;
        }
        entries++;
    }
    return 0;
}

int ScnRes_IsEntryValued_E604(int index) {
    ScnResourceEntry* entries = (ScnResourceEntry*)sColiHitList;
    return entries[index].value != 0;
}

void ScnRes_XCrossCbThunk_E628(s32 flag) { ScnRes_InstallCrossCb_F3B4(flag); }
