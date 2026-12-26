// Scene collision results: edge projection, crossing records and the result table.

#include <harness_catalog.h>
#include "monolib/scn/ScnColi.hpp"
#include "monolib/coli/CColiMoverState.hpp"
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>
#include <nw4r/db/db_assert.h>
#include "monolib/effect/EffectScene.hpp"
#include "monolib/scn/ScnColiHits.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

// Interpolates the per-vertex values of the first hit's triangle at the hit position.
// Returns 0 without a hit.
//
// The triangle is looked at along the axis its normal points to most: u and v are the
// two other components. The line through the hit position along v crosses two edges; the
// value is interpolated along both edges, then between the crossings.
s32 ScnColi_CalcHitColor(ml::CVec3* out) {
    if (sColiHitCount != 0) {
        const ScnColiHit& hit = getColiHit(0);
        const CColiFace* tri = hit.tri;
        const s16 (*normals)[3] = sColiMoverState.mNormals;
        const ml::CVec3* vert0 = &sColiMoverState.mVerts[tri->vertIdx[0]];
        const ml::CVec3* vert1 = &sColiMoverState.mVerts[tri->vertIdx[1]];
        const ml::CVec3* vert2 = &sColiMoverState.mVerts[tri->vertIdx[2]];
        const ml::CVec3* value0 = &sColiMoverState.mPalette[tri->colorIdx[0]];
        const ml::CVec3* value1 = &sColiMoverState.mPalette[tri->colorIdx[1]];
        const ml::CVec3* value2 = &sColiMoverState.mPalette[tri->colorIdx[2]];
        const s16* packed = normals[tri->normalIdx];
        // Array elements are cast for nw4r's functions, not converted, as in MPFDrawDisplayList::testDrawEntry.
        ml::CVec3 crossValue[2];
        ml::CVec3 normal;
        normal.x = packed[0] * (1.0f / 16384.0f);
        normal.y = packed[1] * (1.0f / 16384.0f);
        normal.z = packed[2] * (1.0f / 16384.0f);
        ml::CVec3 local;
        const ml::CVec3* pos = &hit.pos;
        if (hit.mtx != nullptr) {
            PSMTXMultVec(hit.mtx, *pos, local);
            pos = &local;
        }

        s32 u;
        s32 v;
        if (normal.y >= 0.3f || normal.y <= -0.3f) {
            u = 0;
            v = 2;
        } else if (normal.x >= 0.3f || normal.x <= -0.3f) {
            u = 2;
            v = 1;
        } else {
            u = 0;
            v = 1;
        }

        f32 u0 = vert0->v[u] - pos->v[u];
        f32 v0 = vert0->v[v] - pos->v[v];
        f32 u1 = vert1->v[u] - pos->v[u];
        f32 v1 = vert1->v[v] - pos->v[v];
        f32 u2 = vert2->v[u] - pos->v[u];
        f32 v2 = vert2->v[v] - pos->v[v];
        ml::CVec3 weighted;
        ml::CVec3 result;
        result.setZero();
        f32 crossPos[2];
        s32 count = 0;

        // Edge 0-1.
        if (u0 * u1 <= 0.0f) {
            if (u0 * u1 >= -0.001f) {
                f32 a = ml::math::abs(v0);
                f32 b = ml::math::abs(v1);
                f32 sum = a + b;
                if (sum) {
                    f32 inv = 1.0f / sum;
                    nw4r::math::VEC3Scale(result, *value0, 1.0f - a * inv);
                    nw4r::math::VEC3Scale(weighted, *value1, 1.0f - b * inv);
                    nw4r::math::VEC3Add(result, result, weighted);
                    out->set(result);
                } else {
                    if (a > b) value0 = value1;
                    out->set(*value0);
                }
                return 1;
            }
            f32 a = ml::math::abs(u0);
            f32 b = ml::math::abs(u1);
            f32 inv = 1.0f / (a + b);
            nw4r::math::VEC3Scale((nw4r::math::VEC3*)&crossValue[count], *value0, 1.0f - a * inv);
            nw4r::math::VEC3Scale(weighted, *value1, 1.0f - b * inv);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&crossValue[count], (const nw4r::math::VEC3*)&crossValue[count],
                                    weighted);
            crossPos[count] = a * inv * (vert1->v[v] - vert0->v[v]) + vert0->v[v];
            count++;
        }

        // Edge 1-2.
        if (u1 * u2 <= 0.0f) {
            if (u1 * u2 >= -0.001f) {
                f32 a = ml::math::abs(v1);
                f32 b = ml::math::abs(v2);
                f32 sum = a + b;
                if (sum) {
                    f32 inv = 1.0f / sum;
                    nw4r::math::VEC3Scale(result, *value1, 1.0f - a * inv);
                    nw4r::math::VEC3Scale(weighted, *value2, 1.0f - b * inv);
                    nw4r::math::VEC3Add(result, result, weighted);
                    out->set(result);
                } else {
                    if (a > b) value1 = value2;
                    out->set(*value1);
                }
                return 1;
            }
            f32 a = ml::math::abs(u1);
            f32 b = ml::math::abs(u2);
            f32 inv = 1.0f / (a + b);
            nw4r::math::VEC3Scale((nw4r::math::VEC3*)&crossValue[count], *value1, 1.0f - a * inv);
            nw4r::math::VEC3Scale(weighted, *value2, 1.0f - b * inv);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&crossValue[count], (const nw4r::math::VEC3*)&crossValue[count],
                                    weighted);
            crossPos[count] = a * inv * (vert2->v[v] - vert1->v[v]) + vert1->v[v];
            count++;
        }

        // Edge 2-0.
        if (count < 2) {
            if (u0 * u2 <= 0.0f && u0 * u2 >= -0.001f) {
                f32 a = ml::math::abs(v2);
                f32 b = ml::math::abs(v0);
                f32 sum = a + b;
                if (sum) {
                    f32 inv = 1.0f / sum;
                    nw4r::math::VEC3Scale(result, *value2, 1.0f - a * inv);
                    nw4r::math::VEC3Scale(weighted, *value0, 1.0f - b * inv);
                    nw4r::math::VEC3Add(result, result, weighted);
                    out->set(result);
                } else {
                    if (a > b) value2 = value0;
                    out->set(*value2);
                }
                return 1;
            }
            f32 a = ml::math::abs(u2);
            f32 b = ml::math::abs(u0);
            f32 inv = 1.0f / (a + b);
            nw4r::math::VEC3Scale((nw4r::math::VEC3*)&crossValue[count], *value2, 1.0f - a * inv);
            nw4r::math::VEC3Scale(weighted, *value0, 1.0f - b * inv);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&crossValue[count], (const nw4r::math::VEC3*)&crossValue[count],
                                    weighted);
            crossPos[count] = a * inv * (vert0->v[v] - vert2->v[v]) + vert2->v[v];
            count++;
            if (count == 1) {
                out->set(crossValue[0]);
                return 1;
            }
        }

        // Between the two crossings.
        f32 a = ml::math::abs(crossPos[0] - pos->v[v]);
        f32 b = ml::math::abs(crossPos[1] - pos->v[v]);
        f32 sum = a + b;
        if (sum <= 0.001f) {
            s32 nearest = a > b;
            out->set(crossValue[nearest]);
        } else {
            f32 inv = 1.0f / sum;
            nw4r::math::VEC3Scale(result, crossValue[0], 1.0f - a * inv);
            nw4r::math::VEC3Scale(weighted, crossValue[1], 1.0f - b * inv);
            nw4r::math::VEC3Add(result, result, weighted);
            out->set(result);
        }
        return 1;
    }
    return 0;
}

// Report whether resource entry [index]'s info selects a mask bit enabled by
// 'mask', and store the following table record's byte at 'offset' into *dst.
s32 ScnColi_ReadAttribute(u32* dst, u32 mask, u32 index, u32 offset) {
    u32* table = sColiMoverState.mCategoryFlags;
    u32 sel = getColiHit(index).tri->category;
    if (table[sel] & mask) {
        *dst = ((u8*)&table[sel + 1])[offset];
        return 1;
    }
    return 0;
}

// Scan every active resource entry; report 1 when any entry's info selects a
// mask bit enabled by 'flags'.
bool ScnColi_FindFlag(u32 flags) {
    s32 count = sColiHitCount;
    if (count != 0) {
        ScnColiHit* p = sColiHitList;
        u32* table = sColiMoverState.mCategoryFlags;
        for (; count > 0; --count) {
            u32 sel = p->tri->category;
            if (flags & table[sel]) {
                return true;
            }
            p++;
        }
    }
    return false;
}

// Report whether resource entry [index]'s info selects a mask bit enabled by
// 'flags' (result shifted left by one).
bool ScnColi_TestFlag(u32 flags, u32 index) {
    u32* table = sColiMoverState.mCategoryFlags;
    u32 sel = getColiHit(index).tri->category;
    return (flags & table[sel]) != 0 ? 1 : 0;
}

// Crossing test of the ground resolve (ScnColi_SelectBlockTest replaces it).
s32 (*sScnColiBlockTest)(s32 index) = ScnColi_TestBlockedByFaces;

// Hits of the last query.
ScnColiHit sColiHitList[32];
ScnColiMove sScnColiMove;
ml::CVec3 sScnColiPushDirs[32];

const ml::CVec3* sScnColiCenter;
s32 sScnColiPushCount;
s32 sScnColiFloorHitCount;
bool sScnColiHasHitWall;
bool sScnColiWasPushed;
u8 sScnColiIsEdgeBelow;
u8 sScnColiEdgeBlocking;
f32 sScnColiWalkableY;
f32 sScnColiRadius;
s32 sColiHitCount;
u32 sColiEdgeHitMask;
u32 sColiUnusedCount;

s32 ScnColi_TestBlocked(s32 index) {
    return sScnColiBlockTest(index);
}

// Crossing test for spheres pushed out of the ground: a hit whose sColiEdgeHitMask bit is
// set counts with the direction from its position to the reference position, the others
// with their normal. Returns 1 when the way is blocked: a second hit straight below or
// above, or two hits facing each other.
s32 ScnColi_TestBlockedByEdges(s32 idx) {
    u32 mask = (1 << idx) & sColiEdgeHitMask;
    const ScnColiHit& hit = sColiHitList[idx];
    const ml::CVec3* dir = &hit.normal;
    ml::CVec3 normal;
    ml::CVec3 offset;
    bool isEdge;

    if (mask) {
        isEdge = true;
        nw4r::math::VEC3Sub(offset, *sScnColiCenter, hit.pos);
        if (offset.x || offset.y || offset.z) {
            normal = offset;
            normal.normalizeSub();
        } else {
            normal.set(0.0f, 1.0f, 0.0f);
        }
        dir = &normal;
    } else {
        isEdge = false;
    }

    if (dir->y >= -0.05f) {
        if (dir->y >= sScnColiWalkableY) {
            if (isEdge) {
                if (offset.x * offset.x + offset.z * offset.z <= 0.2f * 0.2f) {
                    sScnColiIsEdgeBelow = 1;
                } else {
                    sScnColiFloorHitCount++;
                }
            } else {
                sScnColiFloorHitCount++;
                if (dir->y >= 0.98f) return 0;
            }
        } else if (dir->y >= 0.5f) {
            sScnColiFloorHitCount++;
        }
        // Inferred: nothing reads it here. Retail's constant pool has 0.1f at this point, where
        // ScnColi_TestBlockedByFaces computes the same value.
        bool isSlope = dir->y >= 0.1f;

        if (sScnColiIsEdgeBelow) {
            if (sScnColiPushCount >= 1) return 1;
        } else {
            ml::CVec3& record = sScnColiPushDirs[sScnColiPushCount];
            record.x = dir->x;
            record.z = dir->z;
            f32 scale = 1.0f / nw4r::math::FSqrt(record.x * record.x + record.z * record.z);
            record.x *= scale;
            record.z *= scale;
            if (sScnColiFloorHitCount != 0) {
                for (s32 i = 0; i < sScnColiPushCount; i++) {
                    if (record.x * sScnColiPushDirs[i].x + record.z * sScnColiPushDirs[i].z < -0.4f) {
                        return 1;
                    }
                }
            }
        }
        sScnColiPushCount++;
    }

    if (!sScnColiHasHitWall && (dir->y < sScnColiWalkableY || (isEdge && dir->y <= 0.9f))) {
        if (dir->x * sScnColiMove.dir.x + dir->z * sScnColiMove.dir.z < 0.0f) {
            sScnColiHasHitWall = true;
        }
    }
    return 0;
}

// Crossing test by the hit normals alone. Returns 1 when two hits face each other.
s32 ScnColi_TestBlockedByFaces(s32 index) {
    const ScnColiHit& hit = getColiHit(index);

    if (hit.normal.y >= -0.05f) {
        if (hit.normal.y >= 0.5f) {
            sScnColiFloorHitCount++;
        }
        bool isSlope = hit.normal.y >= 0.1f;

        sScnColiPushDirs[sScnColiPushCount].x = hit.normal.x;
        sScnColiPushDirs[sScnColiPushCount].z = hit.normal.z;
        const ml::CVec3& record = sScnColiPushDirs[sScnColiPushCount];
        const ml::CVec3* other = sScnColiPushDirs;
        for (s32 i = 0; i < sScnColiPushCount; i++, other++) {
            f32 dot = record.x * other->x + record.z * other->z;
            if (sScnColiFloorHitCount != 0) {
                if (dot < -0.4f) return 1;
            } else if (isSlope && dot < -0.79f) {
                return 1;
            }
        }
        sScnColiPushCount++;
    }

    if (!sScnColiHasHitWall && hit.normal.y < sScnColiWalkableY) {
        if (sScnColiMove.dir.x * hit.normal.x + sScnColiMove.dir.z * hit.normal.z < 0.0f) {
            sScnColiHasHitWall = true;
        }
    }
    return 0;
}

// Install the active crossing-record callback (ScnColi_TestBlockedByEdges when enabled,
// ScnColi_TestBlockedByFaces otherwise) and its enabled flag.
void ScnColi_SelectBlockTest(s32 flag) {
    if (flag != 0) {
        sScnColiBlockTest = ScnColi_TestBlockedByEdges;
        sScnColiEdgeBlocking = 1;
    } else {
        sScnColiBlockTest = ScnColi_TestBlockedByFaces;
        sScnColiEdgeBlocking = 0;
    }
}

// Cuts the movement v into steps no longer than `scale` (half of that with `flag`): v becomes
// one step, outLen the inverse of the old length (0.5 when a short v is only halved, 1 for a
// zero vector). Returns the number of steps.
s32 ScnColi_SplitMove(ml::CVec3& v, f32* outLen, s32 flag, f32 scale) {
    s32 result = 1;
    *outLen = 1.0f;
    if (v.x || v.y || v.z) {
        f32 mag = v.length();
        if (mag) {
            result = (s32)(mag / scale);
            if (result == 0) {
                if (flag != 0) {
                    *outLen = 0.5f;
                    v *= 0.5f;
                    result = 2;
                } else {
                    result = 1;
                }
            } else {
                ++result;
                if (flag != 0) {
                    result <<= 1;
                }
                *outLen = 1.0f / mag;
                v *= *outLen;
                v *= mag / (f32)result;
            }
        }
    }
    return result;
}
