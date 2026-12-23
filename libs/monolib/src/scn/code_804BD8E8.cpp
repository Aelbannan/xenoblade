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

// Moves a standing character by `move` and resolves it against the scene: `pos` is the
// foot position, and a sphere of radius t1 whose centre lies t1 + t5 above it is pushed out
// of every hit on the way. t2 is the character's height, t3 how far below the feet the
// ground is searched, t4 the smallest normal y that counts as walkable. Returns 1 when
// the way was blocked.
extern "C" s32 ScnRes_ResolveGroundHeight(ml::CVec3* pos, const ml::CVec3* anchor, u32 filterA, u32 filterB,
                                          s32 pushMode, u32 flag, f32 t1, f32 t2, f32 t3, f32 t4, f32 t5) {
    ScnResAnchorArray.dir = ml::CVec3(*anchor);
    ScnResHeightThreshold = t4;
    ScnResMoveThreshold = t1;
    ScnResGroundCrossFlag = 0;
    ScnResCrossNotifyFlag = 0;
    ScnResFlatCrossFlag = 0;

    f32 startTop = pos->y + t2;
    ml::CVec3 move(*anchor);
    ml::CVec3 start(*pos);
    f32 stepLen;
    s32 steps = ScnRes_QuantizeVecSteps(&move.x, &stepLen, pushMode, t1);
    f32 radiusSq = t1 * t1;
    s32 crossed = 0;

    for (s32 step = 0; step < steps; step++) {
        *pos += move;
        ml::CVec3 center(*pos);
        center.y += t1 + t5;
        sColiMoverState.beginColiPass(center, filterA, filterB, t1);
        if (sColiHitCount == 0) continue;

        s32 pushed = 0;
        ml::CVec3 push(0.0f, 0.0f, 0.0f);
        ml::CVec3 diff;
        sScnIndexCount = 0;
        sScnRmObjCounter = 0;
        ScnResFlatCrossFlag = 0;
        sScnResRefPosPtr = &center;

        // Faces: along their normal.
        for (s32 i = 0; i < sColiHitCount; i++) {
            if ((1 << i) & sColiHitMask) continue;
            nw4r::math::VEC3Sub(diff, center, sColiHitList[i].head);
            f32 distSq = ml::CVec3::dot(diff, diff);
            if (distSq <= radiusSq) {
                f32 dist = nw4r::math::FSqrt(distSq);
                if (flag) {
                    nw4r::math::VEC3Scale(diff, sColiHitList[i].mid, t1 - dist);
                    center += diff;
                } else if (t4 < sColiHitList[i].mid.y) {
                    center.y += diff.y * (1.0f / dist) * (t1 - dist);
                } else {
                    ScnResCrossNotifyFlag = 1;
                    nw4r::math::VEC3Scale(diff, sColiHitList[i].mid, t1 - dist);
                    center += diff;
                    if (sColiHitList[i].mid.y < 0.0f) flag = 1;
                }
                if (!crossed) crossed = ScnRes_DispatchCrossCb_EEEC(i);
                pushed++;
            }
        }

        // Edges: away from the hit position, level when it lies above the centre.
        if (sColiHitMask != 0) {
            for (s32 i = 0; i < sColiHitCount; i++) {
                if (!((1 << i) & sColiHitMask)) continue;
                if (center.y > sColiHitList[i].head.y) {
                    nw4r::math::VEC3Sub(diff, center, sColiHitList[i].head);
                    f32 distSq = ml::CVec3::dot(diff, diff);
                    if (distSq <= radiusSq) {
                        f32 dist = nw4r::math::FSqrt(distSq);
                        f32 scale = (1.0f / dist) * (t1 - dist);
                        diff *= scale;
                        center += diff;
                        ScnResCrossNotifyFlag = 1;
                        pushed++;
                        if (!crossed) crossed = ScnRes_DispatchCrossCb_EEEC(i);
                    }
                } else {
                    diff.x = center.x - sColiHitList[i].head.x;
                    diff.z = center.z - sColiHitList[i].head.z;
                    f32 distSq = diff.x * diff.x + diff.z * diff.z;
                    if (distSq <= radiusSq) {
                        f32 dist = nw4r::math::FSqrt(distSq);
                        f32 scale = (1.0f / dist) * (t1 - dist);
                        diff.x *= scale;
                        diff.z *= scale;
                        center.x += diff.x;
                        center.z += diff.z;
                        ScnResCrossNotifyFlag = 1;
                        pushed++;
                        if (!crossed) crossed = ScnRes_DispatchCrossCb_EEEC(i);
                    }
                }
            }
        }

        if (pushed) {
            pos->x = center.x;
            pos->z = center.z;
            pos->y = center.y - (t1 + t5);
        }
    }

    // Do not end up behind a wall.
    if (ScnResValidateCrossingEnabled) {
        sColiMoverState.segVolumePass(start + ml::CVec3(0.0f, 0.5f * t2, 0.0f),
                                      *pos + ml::CVec3(0.0f, 0.5f * t2, 0.0f), filterA, filterB, 0);
        if (sColiHitCount != 0) {
            ml::CVec3 moved = *pos - start;
            if (ml::CVec3::dot(moved, sColiHitList[0].mid) <= 0.0f) {
                *pos = start;
            }
        }
    }

    // Search the ground from the top of the head.
    f32 rayLen = -t2;
    move.set(pos->x, pos->y + t2, pos->z);
    if (anchor->y <= 0.0f && t3) {
        rayLen += t3 - 0.05f;
        if (startTop < move.y) rayLen += startTop - move.y;
    } else if (startTop < move.y) {
        f32 raised = move.y - startTop;
        if (raised > 2.0f * anchor->y) rayLen -= raised;
    }
    sColiMoverState.updownRayPass(move, filterA, filterB, 1, rayLen, 0.0f);
    if (sColiHitCount != 0) {
        // The lowest ceiling above the feet, then the highest ground below it.
        f32 y = pos->y;
        f32 ceiling = move.y;
        bool hasCeiling = false;
        for (s32 i = 0; i < sColiHitCount; i++) {
            if (sColiHitList[i].mid.y < 0.0f && sColiHitList[i].head.y > pos->y && sColiHitList[i].head.y < ceiling) {
                ceiling = sColiHitList[i].head.y;
                hasCeiling = true;
                y = ceiling - t2;
            }
        }
        bool isLow = false;
        if (hasCeiling && move.y - ceiling >= 0.5f * t2) isLow = true;

        bool hasGround = false;
        bool isWalkable = false;
        for (s32 i = 0; i < sColiHitCount; i++) {
            if (sColiHitList[i].mid.y > 0.0f && move.y - sColiHitList[i].head.y >= 0.5f * t2) {
                if (sColiHitList[i].head.y < ceiling) {
                    if (hasGround) {
                        if (sColiHitList[i].head.y > y) y = sColiHitList[i].head.y;
                    } else {
                        y = sColiHitList[i].head.y;
                        hasGround = true;
                    }
                    if (sColiHitList[i].mid.y > t4) isWalkable = true;
                } else if (isLow) {
                    if (hasGround) {
                        if (sColiHitList[i].head.y > y) y = sColiHitList[i].head.y;
                    } else {
                        y = sColiHitList[i].head.y;
                        hasGround = true;
                    }
                    if (sColiHitList[i].mid.y > t4) isWalkable = true;
                }
            }
        }
        pos->y = y;
        return (isWalkable | crossed) != 0;
    }
    return crossed;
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
    *dst = sColiHitList[index].head;
}

// Copy the 12-byte secondary header of resource entry [index] into dst.
void ScnRes_CopyEntryMid(ml::CVec3* dst, int index) {
    *dst = sColiHitList[index].mid;
}

ml::CVec3* ScnRes_GetEntryPtr_E50C(u32 idx) { return &sColiHitList[idx].head; }

ml::CVec3* ScnRes_GetEntryHead2_E520(int index) {
    return &sColiHitList[index].mid;
}

s32 ScnRes_ProjThunk_E538(ml::CVec3* out) { return ScnRes_ProjectTracked(out); }

// Fetch the scale/pair table row referenced by resource entry [index].
s32 ScnRes_FetchScaleRow_E53C(f32* dst, s32 index) {
    u8 code = sColiHitList[index].tri->field_0x0F;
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
    const ScnResourceEntry* entries = sColiHitList;
    for (; count > 0; --count) {
        if (entries->value != 0) {
            return 1;
        }
        entries++;
    }
    return 0;
}

int ScnRes_IsEntryValued_E604(int index) {
    return sColiHitList[index].value != 0;
}

void ScnRes_XCrossCbThunk_E628(s32 flag) { ScnRes_InstallCrossCb_F3B4(flag); }
