#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/coli/ColiQueryState.hpp"

// Scene collision queries. Each query collects its hits, 32 at most, in one shared list; the
// hit functions below read that list until the next query.
//
// Every triangle has a word of category flags. The queries skip triangles with a flag of
// `exclude`, and when `include` is not 0 those without a flag of it.
// name-guess: the flags named after their use in the game.
enum ScnColiFlag {
    SCN_COLI_NO_CAMERA = 0x2, // does not stop the camera
    SCN_COLI_NO_PC = 0x4, // does not stop the party
    SCN_COLI_NO_NPC = 0x8,
    SCN_COLI_NO_ENE = 0x10,
    SCN_COLI_NO_FOG = 0x20, // ground whose light leaves the fog out
    SCN_COLI_SLIPPERY = 0x400,
    SCN_COLI_CLIMB = 0x2000, // a wall to climb
    SCN_COLI_DEADLY = 0x4000,
    SCN_COLI_INDOORS = 0x8000, // by its use in the lighting
    SCN_COLI_DAMAGE = 0x20000, // hurts who stands on it
    SCN_COLI_WATER = 0x40000, // surface of the water

    // What the probes of the game skip; most of them skip the water as well.
    SCN_COLI_SKIP_ALL = 0x4A01,
    SCN_COLI_SKIP_CAMERA = SCN_COLI_SKIP_ALL | SCN_COLI_NO_CAMERA,
    SCN_COLI_SKIP_PC = SCN_COLI_SKIP_ALL | SCN_COLI_NO_PC,
    SCN_COLI_SKIP_NPC = SCN_COLI_SKIP_ALL | SCN_COLI_NO_NPC,
    SCN_COLI_SKIP_ENE = SCN_COLI_SKIP_ALL | SCN_COLI_NO_ENE
};

// Slope limit of the ground probes: normal y of a 45 degree slope.
extern const f32 ScnColi_slopeCos45;

// Moves a standing character by `move` and settles it on the ground: `pos` is the foot
// position, the body a sphere of `radius` whose centre lies radius + lift above it. `height` is
// the character's height, `drop` (0 or negative) how far below the feet the ground is searched and
// `walkableY` the smallest normal y that counts as walkable. fineSteps halves the steps;
// alongNormal pushes out of walkable ground along its normal instead of straight up.
// Returns 1 when the way was blocked.
s32 ScnColi_MoveOnGround(ml::CVec3* pos, const ml::CVec3* move, u32 exclude, u32 include, s32 fineSteps,
                               u32 alongNormal, f32 radius, f32 height, f32 drop, f32 walkableY, f32 lift);

// ---- queries; they return the number of hits ----

// Sphere of `radius` around `center`. With `frontOnly` only faces with the centre in front of
// them count, else both sides do.
s32 ScnColi_QuerySphere(const ml::CVec3* center, u32 exclude, int include, int frontOnly, f32 radius);

// Segment from `start` to `end`: the nearest hit, or every hit with `allHits`.
s32 ScnColi_QuerySegment(const ml::CVec3* start, const ml::CVec3* end, u32 exclude, u32 include,
                                u32 allHits);

// The same for the nearest hit only, with the points by reference: 1 when something is in the way. (name-guess)
inline int probeSegment(const ml::CVec3& from, const ml::CVec3& to, u32 exclude, u32 include = 0) {
    return ScnColi_QuerySegment(&from, &to, exclude, include, 0);
}

// Vertical ray from `pos`, down when rayLen is negative: the nearest hit, or every hit with
// `allHits`. Faces steeper than minNormalY (|normal y| up to it) don't count.
s32 ScnColi_QueryVertical(const ml::CVec3* pos, f32 rayLen, f32 minNormalY, u32 exclude, u32 include, u32 allHits);

// The same with the start point by reference. (name-guess)
inline int probeVertical(const ml::CVec3& pos, u32 exclude, u32 include, u32 allHits, f32 rayLen, f32 minNormalY) {
    return ScnColi_QueryVertical(&pos, rayLen, minNormalY, exclude, include, allHits);
}

// Vertical probe for ground that is flat enough to stand on. (name-guess)
inline int probeFloor(const ml::CVec3& pos, f32 rayLen, u32 exclude, u32 allHits = 1) {
    return ScnColi_QueryVertical(&pos, rayLen, ScnColi_slopeCos45, exclude, 0, allHits);
}

// Oriented box `mtx` (its translation is the centre) that reaches halfY, halfX and halfZ to each side.
// Every triangle goes to `callback`.
void ScnColi_QueryBox(ColiStreamCb callback, const ml::CMat34& mtx, u32 exclude, u32 include, f32 halfY, f32 halfX,
                                 f32 halfZ);

// Vertical ray for lighting, against faces that look up: fills `color` with the vertex colour of
// the ground at the first hit. Returns 0 without a hit.
s32 ScnColi_QueryGroundColor(ml::CVec3* color, const ml::CVec3* pos, u32 exclude, u32 include, f32 rayLen,
                           f32 minNormalY);

// Whether something hides `to` from `from`; needs the ray tables of the map.
s32 ScnColi_IsHidden(const ml::CVec3* from, const ml::CVec3* to);
bool ScnColi_HasRayTables();

// Vertical ray from `pos` against the moving volumes only. On a hit `pos` becomes the place the
// volume has carried the hit point to, `motion` the way it went there and `angle`, when given,
// the turn of the volume. Returns whether something was hit.
s32 ScnColi_GetGroundMotion(ml::CVec3* pos, ml::CVec3* motion, f32* angle, u32 exclude, u32 include, f32 rayLen,
                           f32 minNormalY);

// ---- hits of the last query ----

s32 ScnColi_GetHitCount();

// Position and normal of a hit, as a copy or in place.
void ScnColi_CopyHitPos(ml::CVec3* dst, int index);
void ScnColi_CopyHitNormal(ml::CVec3* dst, int index);
ml::CVec3* ScnColi_GetHitPos(u32 index);
ml::CVec3* ScnColi_GetHitNormal(int index);

// Vertex colour of the first hit's triangle at the hit position; 0 without a hit.
s32 ScnColi_GetHitColor(ml::CVec3* color);

// Scroll speed (x, 0, z) of the triangle that was hit; 0 when it does not scroll.
s32 ScnColi_GetHitScroll(f32* dst, s32 index);

// Whether any hit, or hit `index`, has one of the category flags.
bool ScnColi_AnyHitHasFlag(u32 flags);
bool ScnColi_HitHasFlag(u32 flags, u32 index);

// Byte `offset` of the extra word that follows the category flags of hit `index`, when it has
// one of the flags in `mask`.
s32 ScnColi_GetHitAttribute(u32* dst, u32 mask, u32 index, u32 offset);

// Whether any hit has SCN_COLI_INDOORS. (name-guess)
bool ScnColi_IsIndoor();

// Whether any hit, or hit `index`, is on a volume and not on the map itself.
bool ScnColi_AnyHitOnVolume();
bool ScnColi_IsHitOnVolume(int index);

// ---- state of the last ScnColi_MoveOnGround ----

// It ran against a wall / was pushed aside by one.
bool ScnColi_HasHitWall();
bool ScnColi_WasPushed();

// Lets edges block the way too, and checks for walls between the old and the new position.
void ScnColi_SetEdgeBlocking(s32 enabled);

// ---- implementation, scn/ScnColiHits.cpp; TestBlocked and its variants are name-guess ----

s32 ScnColi_CalcHitColor(ml::CVec3* color);
s32 ScnColi_ReadAttribute(u32* dst, u32 mask, u32 index, u32 offset);
bool ScnColi_FindFlag(u32 flags);
bool ScnColi_TestFlag(u32 flags, u32 index);
s32 ScnColi_TestBlocked(s32 index);
s32 ScnColi_TestBlockedByEdges(s32 idx);
s32 ScnColi_TestBlockedByFaces(s32 index);
void ScnColi_SelectBlockTest(s32 enabled);
s32 ScnColi_SplitMove(ml::CVec3& v, f32* outInvLen, s32 fineSteps, f32 maxStep);
