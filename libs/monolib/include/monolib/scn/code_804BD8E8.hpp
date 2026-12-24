#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/coli/code_804B59C8.hpp"

// Canonical declarations for libs/monolib/src/scn/code_804BD8E8.cpp, the
// scene-side collision query layer. Each query forwards to the collision
// manager pass, and the hits land in a 32-entry result table: per entry a hit
// position (+0x00), a hit normal (+0x0C), a triangle-info pointer (+0x18) and
// a value word (+0x20). Callers include this header and do not declare copies.

// Ground-height resolve over the recorded crossings.
extern "C" s32 ScnRes_ResolveGroundHeight(ml::CVec3* pos, const ml::CVec3* anchor, u32 filterA, u32 filterB,
                                          s32 pushMode, u32 flag, f32 t1, f32 t2, f32 t3, f32 t4, f32 t5);

// Starts a resource-registration pass (sphere of `radius` at `offset`):
// beginColiPass when `select` is set, else beginLinkPass. Returns the hit count.
s32 ScnRes_RegPassSelect_E2E8(const ml::CVec3* offset, u32 flags, int mode, int select, f32 radius);

// Segment query from `start` to `end`; returns the hit count.
extern "C" s32 ScnRes_SegQueryForward_E348(const void* start, const void* end, u32 filterA, u32 filterB,
                                           u32 flag);

// name-guess: whether anything blocks the segment. Retail builds the end points
// as temporaries bound to reference parameters.
inline int isSegmentBlocked(const ml::CVec3& from, const ml::CVec3& to, u32 filterA, u32 filterB = 0) {
    return ScnRes_SegQueryForward_E348(&from, &to, filterA, filterB, 0);
}

// Vertical ray through `pos`; returns the hit count.
extern "C" s32 ScnRes_VertRayForward_E398(const void* pos, f32 rayLen, f32 yBound, u32 filterA, u32 mode, u32 flag);

// name-guess: vertical ray whose start point is a temporary bound to a reference.
inline int probeVertical(const ml::CVec3& pos, u32 filterA, u32 mode, u32 flag, f32 rayLen, f32 yBound) {
    return ScnRes_VertRayForward_E398(&pos, rayLen, yBound, filterA, mode, flag);
}

// name-guess: shared .sdata2 0.7071f (cos 45 deg) slope limit that callers pass
// to the ray / ground probes (retail 0x8066AF20 eu/us).
extern const f32 ScnRes_slopeCos45;

// name-guess: vertical probe for ground that is flat enough to stand on. The
// limit is read inside: retail loads it after the other arguments.
inline int probeFloor(const ml::CVec3& pos, f32 rayLen, u32 filterA, u32 flag = 1) {
    return ScnRes_VertRayForward_E398(&pos, rayLen, ScnRes_slopeCos45, filterA, 0, flag);
}

// Oriented-box query over the box `mtx` (translation = centre) scaled by
// sx/sy/sz; `ctx` is the per-hit callback parked in the query manager.
void ScnRes_ObbQueryForward_E3E0(ColiStreamCb ctx, const ml::CMat34& mtx, u32 flagsA, u32 flagsB, f32 sx, f32 sy, f32 sz);

// Mover ray pass, then project the tracked position when any entry is active.
s32 ScnRes_MoverRayProject(ml::CVec3* out, const ml::CVec3* pos, u32 filter, u32 mode, f32 rayLen,
                           f32 yBound);

// Ray scan from `from` to `to`; returns the hit result.
s32 ScnRes_Notify2Word_E458(const void* from, const void* to);

// Vertical sweep query from `src` to `dst`.
extern "C" s32 ScnRes_Notify5Ptr_E470(void* src, void* dst, f32* angle, u32 flagsA, u32 flagsB, f32 yOff,
                                      f32 yRange);

// Returns non-zero while the collision-resource state is active.
u32 ScnRes_IsStateActive_E4A0();

// Number of hits recorded by the last query.
s32 ScnRes_GetEntryCount_E4AC();

// Copy hit [index]'s position / normal out.
extern "C" void ScnRes_CopyEntryHead(ml::CVec3* dst, int index);
extern "C" void ScnRes_CopyEntryMid(ml::CVec3* dst, int index);

// Hit [index]'s position / normal in place.
extern "C" ml::CVec3* ScnRes_GetEntryPtr_E50C(u32 index);
extern "C" ml::CVec3* ScnRes_GetEntryHead2_E520(int index);

extern "C" s32 ScnRes_ProjectTracked(ml::CVec3* out);
extern "C" s32 ScnRes_ProjThunk_E538(ml::CVec3* out);

// Scale-table and entry-value queries.
s32 ScnRes_FetchScaleRow_E53C(f32* dst, s32 index);
int ScnRes_HasFlaggedEntry_E5A0(u32 flags);
extern "C" int ScnRes_EntryFlagThunk_E5A4(u32 flags, u32 index);
extern "C" s32 ScnRes_TableByteThunk_E5A8(u32* dst, u32 mask, u32 index, u32 offset);

// Non-zero when a resource entry carries the high flag bit.
int ScnRes_HasHighFlagEntry_E5AC();

// Cross-navigation flag accessors (raw word return).
int ScnRes_GetCrossFlagA_E5B8();
int ScnRes_GetCrossFlagB_E5C0();

s32 ScnRes_AnyEntryValued_E5C8();
int ScnRes_IsEntryValued_E604(int index);
extern "C" void ScnRes_XCrossCbThunk_E628(s32 flag);

s32 ScnRes_ReadTableByte_EDFC(u32* dst, u32 mask, u32 index, u32 offset);
int ScnRes_ScanFlaggedEntry_EE54(u32 flags);
int ScnRes_IsEntryFlagged_EEAC(u32 flags, u32 index);
s32 ScnRes_DispatchCrossCb_EEEC(s32 index);
extern "C" s32 ScnRes_ValidateCrossing(s32 idx);
s32 ScnRes_RecordCrossing(s32 index);
void ScnRes_InstallCrossCb_F3B4(s32 flag);
s32 ScnRes_QuantizeVecSteps(ml::CVec3& v, f32* outLen, s32 flag, f32 scale);
