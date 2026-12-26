// Scene collision queries: ground resolve and the query front end.

#include <types.h>
#include "monolib/scn/ScnColi.hpp"
#include "monolib/coli/CColiMoverState.hpp"
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>
#include <nw4r/db/db_assert.h>
#include "monolib/effect/EffectScene.hpp"
#include "monolib/scn/ScnColiHits.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

const f32 ScnColi_slopeCos45 = 0.7071f;

s32 ScnColi_MoveOnGround(ml::CVec3* pos, const ml::CVec3* move, u32 exclude, u32 include, s32 fineSteps,
                               u32 alongNormal, f32 radius, f32 height, f32 drop, f32 walkableY, f32 lift) {
    sScnColiMove.dir = ml::CVec3(*move);
    sScnColiWalkableY = walkableY;
    sScnColiRadius = radius;
    sScnColiHasHitWall = false;
    sScnColiWasPushed = false;
    sScnColiIsEdgeBelow = 0;

    f32 startTop = pos->y + height;
    ml::CVec3 step(*move);
    ml::CVec3 start(*pos);
    f32 stepLen;
    s32 steps = ScnColi_SplitMove(step, &stepLen, fineSteps, radius);
    f32 radiusSq = radius * radius;
    s32 crossed = 0;

    for (s32 n = 0; n < steps; n++) {
        pos->add(step);
        ml::CVec3 center(*pos);
        center.y += radius + lift;
        sColiMoverState.collideSphereFront(center, exclude, include, radius);
        if (sColiHitCount == 0) continue;

        s32 pushed = 0;
        ml::CVec3 push(0.0f, 0.0f, 0.0f);
        ml::CVec3 diff;
        sScnColiPushCount = 0;
        sScnColiFloorHitCount = 0;
        sScnColiIsEdgeBelow = 0;
        sScnColiCenter = &center;

        // Faces: along their normal.
        for (s32 i = 0; i < sColiHitCount; i++) {
            if ((1 << i) & sColiEdgeHitMask) continue;
            nw4r::math::VEC3Sub(diff, center, (const nw4r::math::VEC3*)&sColiHitList[i].pos);
            f32 distSq = ml::CVec3::dot(diff, diff);
            if (distSq <= radiusSq) {
                f32 dist = nw4r::math::FSqrt(distSq);
                if (alongNormal) {
                    nw4r::math::VEC3Scale(diff, (const nw4r::math::VEC3*)&sColiHitList[i].normal, radius - dist);
                    center += diff;
                } else if (walkableY < sColiHitList[i].normal.y) {
                    center.y += diff.y * (1.0f / dist) * (radius - dist);
                } else {
                    sScnColiWasPushed = true;
                    nw4r::math::VEC3Scale(diff, (const nw4r::math::VEC3*)&sColiHitList[i].normal, radius - dist);
                    center += diff;
                    if (sColiHitList[i].normal.y < 0.0f) alongNormal = 1;
                }
                if (!crossed) crossed = ScnColi_TestBlocked(i);
                pushed++;
            }
        }

        // Edges: away from the hit position, level when it lies above the centre.
        if (sColiEdgeHitMask != 0) {
            for (s32 i = 0; i < sColiHitCount; i++) {
                if (!((1 << i) & sColiEdgeHitMask)) continue;
                if (center.y > sColiHitList[i].pos.y) {
                    nw4r::math::VEC3Sub(diff, center, (const nw4r::math::VEC3*)&sColiHitList[i].pos);
                    f32 distSq = ml::CVec3::dot(diff, diff);
                    if (distSq <= radiusSq) {
                        f32 dist = nw4r::math::FSqrt(distSq);
                        f32 scale = (1.0f / dist) * (radius - dist);
                        diff *= scale;
                        center += diff;
                        sScnColiWasPushed = true;
                        pushed++;
                        if (!crossed) crossed = ScnColi_TestBlocked(i);
                    }
                } else {
                    diff.x = center.x - sColiHitList[i].pos.x;
                    diff.z = center.z - sColiHitList[i].pos.z;
                    f32 distSq = diff.x * diff.x + diff.z * diff.z;
                    if (distSq <= radiusSq) {
                        f32 dist = nw4r::math::FSqrt(distSq);
                        f32 scale = (1.0f / dist) * (radius - dist);
                        diff.x *= scale;
                        diff.z *= scale;
                        center.x += diff.x;
                        center.z += diff.z;
                        sScnColiWasPushed = true;
                        pushed++;
                        if (!crossed) crossed = ScnColi_TestBlocked(i);
                    }
                }
            }
        }

        if (pushed) {
            pos->x = center.x;
            pos->z = center.z;
            pos->y = center.y - (radius + lift);
        }
    }

    // Do not end up behind a wall.
    if (sScnColiEdgeBlocking) {
        if (probeSegment(start + ml::CVec3(0.0f, 0.5f * height, 0.0f),
                             *pos + ml::CVec3(0.0f, 0.5f * height, 0.0f), exclude, include)) {
            ml::CVec3 moved = *pos - start;
            if (ml::CVec3::dot(moved, sColiHitList[0].normal) <= 0.0f) {
                *pos = start;
            }
        }
    }

    // Search the ground from the top of the head.
    f32 rayLen = -height;
    step.set(pos->x, pos->y + height, pos->z);
    if (move->y <= 0.0f && drop) {
        rayLen += drop - 0.05f;
        if (startTop < step.y) rayLen += startTop - step.y;
    } else if (startTop < step.y) {
        f32 raised = step.y - startTop;
        if (raised > 2.0f * move->y) rayLen -= raised;
    }
    sColiMoverState.collideVertical(step, exclude, include, 1, rayLen, 0.0f);
    if (sColiHitCount != 0) {
        // The lowest ceiling above the feet, then the highest ground below it.
        f32 y = pos->y;
        f32 ceiling = step.y;
        bool hasCeiling = false;
        for (s32 i = 0; i < sColiHitCount; i++) {
            if (sColiHitList[i].normal.y < 0.0f && sColiHitList[i].pos.y > pos->y && sColiHitList[i].pos.y < ceiling) {
                ceiling = sColiHitList[i].pos.y;
                hasCeiling = true;
                y = ceiling - height;
            }
        }
        bool isLow = false;
        if (hasCeiling && step.y - ceiling >= 0.5f * height) isLow = true;

        bool hasGround = false;
        bool isWalkable = false;
        for (s32 i = 0; i < sColiHitCount; i++) {
            if (sColiHitList[i].normal.y > 0.0f && step.y - sColiHitList[i].pos.y >= 0.5f * height) {
                if (sColiHitList[i].pos.y < ceiling) {
                    if (hasGround) {
                        if (sColiHitList[i].pos.y > y) y = sColiHitList[i].pos.y;
                    } else {
                        y = sColiHitList[i].pos.y;
                        hasGround = true;
                    }
                    if (sColiHitList[i].normal.y > walkableY) isWalkable = true;
                } else if (isLow) {
                    if (hasGround) {
                        if (sColiHitList[i].pos.y > y) y = sColiHitList[i].pos.y;
                    } else {
                        y = sColiHitList[i].pos.y;
                        hasGround = true;
                    }
                    if (sColiHitList[i].normal.y > walkableY) isWalkable = true;
                }
            }
        }
        pos->y = y;
        return (isWalkable | crossed) != 0;
    }
    return crossed;
}

s32 ScnColi_QuerySphere(const ml::CVec3* center, u32 exclude, int include, int frontOnly, f32 radius) {
    if (frontOnly != 0) {
        sColiMoverState.collideSphereFront(*center, exclude, include, radius);
    } else {
        sColiMoverState.collideSphere(*center, exclude, include, radius);
    }
    return sColiHitCount;
}

s32 ScnColi_QuerySegment(const ml::CVec3* start, const ml::CVec3* end, u32 exclude, u32 include,
                                u32 allHits) {
    sColiMoverState.collideSegment(*start, *end, exclude, include, allHits);
    return sColiHitCount;
}

s32 ScnColi_QueryVertical(const ml::CVec3* pos, f32 rayLen, f32 minNormalY, u32 exclude, u32 include, u32 allHits) {
    sColiMoverState.collideVertical(*pos, exclude, include, allHits, rayLen, minNormalY);
    return sColiHitCount;
}

void ScnColi_QueryBox(ColiStreamCb callback, const ml::CMat34& mtx, u32 exclude, u32 include, f32 halfY, f32 halfX,
                                 f32 halfZ) {
    sColiMoverState.collideBox(callback, mtx, exclude, include, halfY, halfX, halfZ);
}

s32 ScnColi_QueryGroundColor(ml::CVec3* color, const ml::CVec3* pos, u32 exclude, u32 include, f32 rayLen,
                           f32 minNormalY) {
    sColiMoverState.collideVerticalFloor(*pos, exclude, include, rayLen, minNormalY);
    if (sColiHitCount != 0) {
        return ScnColi_CalcHitColor(color);
    }
    return 0;
}

s32 ScnColi_IsHidden(const ml::CVec3* from, const ml::CVec3* to) {
    return sColiMoverState.isSightBlocked(*from, *to);
}

s32 ScnColi_GetGroundMotion(ml::CVec3* pos, ml::CVec3* motion, f32* angle, u32 exclude, u32 include, f32 rayLen,
                           f32 minNormalY) {
    return sColiMoverState.getGroundMotion(*pos, *motion, angle, exclude, include, rayLen, minNormalY);
}

bool ScnColi_HasRayTables() {
    return sColiMoverState.hasRayTable();
}

s32 ScnColi_GetHitCount() {
    return sColiHitCount;
}

void ScnColi_CopyHitPos(ml::CVec3* dst, int index) {
    *dst = sColiHitList[index].pos;
}

void ScnColi_CopyHitNormal(ml::CVec3* dst, int index) {
    *dst = sColiHitList[index].normal;
}

ml::CVec3* ScnColi_GetHitPos(u32 index) { return &sColiHitList[index].pos; }

ml::CVec3* ScnColi_GetHitNormal(int index) {
    return &sColiHitList[index].normal;
}

s32 ScnColi_GetHitColor(ml::CVec3* color) { return ScnColi_CalcHitColor(color); }

s32 ScnColi_GetHitScroll(f32* dst, s32 index) {
    u8 code = sColiHitList[index].tri->scrollIdx;
    if (code != 0) {
        s32 sel = code - 1;
        dst[0] = sColiMoverState.mScrolls[sel * 2];
        dst[1] = 0.0f;
        dst[2] = sColiMoverState.mScrolls[sel * 2 + 1];
        return 1;
    }
    return 0;
}

bool ScnColi_AnyHitHasFlag(u32 flags) { return ScnColi_FindFlag(flags); }

bool ScnColi_HitHasFlag(u32 flags, u32 index) { return ScnColi_TestFlag(flags, index); }

s32 ScnColi_GetHitAttribute(u32* dst, u32 mask, u32 index, u32 offset) {
    return ScnColi_ReadAttribute(dst, mask, index, offset);
}

bool ScnColi_IsIndoor() {
    return ScnColi_FindFlag(SCN_COLI_INDOORS);
}

bool ScnColi_HasHitWall() { return sScnColiHasHitWall; }

bool ScnColi_WasPushed() { return sScnColiWasPushed; }

bool ScnColi_AnyHitOnVolume() {
    s32 count = sColiHitCount;
    const ScnColiHit* entries = sColiHitList;
    for (; count > 0; --count) {
        if (entries->volumeId != 0) {
            return true;
        }
        entries++;
    }
    return false;
}

bool ScnColi_IsHitOnVolume(int index) {
    return sColiHitList[index].volumeId != 0;
}

void ScnColi_SetEdgeBlocking(s32 enabled) { ScnColi_SelectBlockTest(enabled); }
