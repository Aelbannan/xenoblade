// Scene collision results: edge projection, crossing records and the result table.

#include <harness_catalog.h>
#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/coli/CColiMoverState.hpp"
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>
#include <nw4r/db/db_assert.h>
#include "monolib/effect/code_804CC2B8.hpp"
#include "monolib/scn/ScnResWork.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

// Interpolates the per-vertex values of the first hit's triangle at the hit position.
// Returns 0 without a hit.
//
// The triangle is looked at along the axis its normal points to most: u and v are the
// two other components. The line through the hit position along v crosses two edges; the
// value is interpolated along both edges, then between the crossings.
s32 ScnRes_ProjectTracked(ml::CVec3* out) {
    if (sColiHitCount != 0) {
        const ScnResourceEntry& hit = sColiHitList[0];
        const CColiFace* tri = hit.tri;
        const s16* packed = sColiMoverState.field_0x1C[tri->normalIdx];
        const ml::CVec3* vert0 = &sColiMoverState.field_0x18[tri->vertIdx[0]];
        const ml::CVec3* vert1 = &sColiMoverState.field_0x18[tri->vertIdx[1]];
        const ml::CVec3* vert2 = &sColiMoverState.field_0x18[tri->vertIdx[2]];
        const ml::CVec3* value0 = &sColiMoverState.field_0x24[tri->colorIdx[0]];
        const ml::CVec3* value1 = &sColiMoverState.field_0x24[tri->colorIdx[1]];
        const ml::CVec3* value2 = &sColiMoverState.field_0x24[tri->colorIdx[2]];
        ml::CVec3 crossValue[2];
        ml::CVec3 normal;
        normal.x = packed[0] * (1.0f / 16384.0f);
        normal.y = packed[1] * (1.0f / 16384.0f);
        normal.z = packed[2] * (1.0f / 16384.0f);
        ml::CVec3 local;
        const ml::CVec3* pos = &hit.pos;
        if (hit.mtx != NULL) {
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
        ml::CVec3 temp;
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
                    nw4r::math::VEC3Scale(temp, *value1, 1.0f - b * inv);
                    nw4r::math::VEC3Add(result, result, temp);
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
            nw4r::math::VEC3Scale(crossValue[count], *value0, 1.0f - a * inv);
            nw4r::math::VEC3Scale(temp, *value1, 1.0f - b * inv);
            nw4r::math::VEC3Add(crossValue[count], crossValue[count], temp);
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
                    nw4r::math::VEC3Scale(temp, *value2, 1.0f - b * inv);
                    nw4r::math::VEC3Add(result, result, temp);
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
            nw4r::math::VEC3Scale(crossValue[count], *value1, 1.0f - a * inv);
            nw4r::math::VEC3Scale(temp, *value2, 1.0f - b * inv);
            nw4r::math::VEC3Add(crossValue[count], crossValue[count], temp);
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
                    nw4r::math::VEC3Scale(temp, *value0, 1.0f - b * inv);
                    nw4r::math::VEC3Add(result, result, temp);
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
            nw4r::math::VEC3Scale(crossValue[count], *value2, 1.0f - a * inv);
            nw4r::math::VEC3Scale(temp, *value0, 1.0f - b * inv);
            nw4r::math::VEC3Add(crossValue[count], crossValue[count], temp);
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
            nw4r::math::VEC3Scale(temp, crossValue[1], 1.0f - b * inv);
            nw4r::math::VEC3Add(result, result, temp);
            out->set(result);
        }
        return 1;
    }
    return 0;
}

// Report whether resource entry [index]'s info selects a mask bit enabled by
// 'mask', and store the following table record's byte at 'offset' into *dst.
s32 ScnRes_ReadTableByte_EDFC(u32* dst, u32 mask, u32 index, u32 offset) {
    u32* table = sColiMoverState.field_0x28;
    u32 sel = sColiHitList[index].tri->category;
    if (table[sel] & mask) {
        *dst = ((u8*)&table[sel + 1])[offset];
        return 1;
    }
    return 0;
}

// Scan every active resource entry; report 1 when any entry's info selects a
// mask bit enabled by 'flags'.
int ScnRes_ScanFlaggedEntry_EE54(u32 flags) {
    s32 count = sColiHitCount;
    if (count != 0) {
        ScnResourceEntry* p = sColiHitList;
        u32* table = sColiMoverState.field_0x28;
        for (; count > 0; --count) {
            u32 sel = p->tri->category;
            if (flags & table[sel]) {
                return 1;
            }
            p++;
        }
    }
    return 0;
}

// Report whether resource entry [index]'s info selects a mask bit enabled by
// 'flags' (result shifted left by one like retail).
int ScnRes_IsEntryFlagged_EEAC(u32 flags, u32 index) {
    u32* table = sColiMoverState.field_0x28;
    u32 sel = sColiHitList[index].tri->category;
    return (flags & table[sel]) != 0 ? 1 : 0;
}

// Crossing test of the ground resolve (ScnRes_InstallCrossCb_F3B4 replaces it).
s32 (*ScnResCrossCallback)(s32 index) = ScnRes_RecordCrossing;

// Hits of the last query.
ScnResourceEntry sColiHitList[32];
ScnResAnchor ScnResAnchorArray;
ml::CVec3 ScnResHistoryRecords[32];

const ml::CVec3* sScnResRefPosPtr;
s32 sScnIndexCount;
s32 sScnRmObjCounter;
u8 ScnResGroundCrossFlag;
u8 ScnResCrossNotifyFlag;
u8 ScnResFlatCrossFlag;
u8 ScnResValidateCrossingEnabled;
f32 ScnResHeightThreshold;
f32 ScnResMoveThreshold;
s32 sColiHitCount;
u32 sColiHitMask;
u32 sSceneResRegMaskCounts;

s32 ScnRes_DispatchCrossCb_EEEC(s32 index) {
    return ScnResCrossCallback(index);
}

// Crossing test for spheres pushed out of the ground: a hit whose sColiHitMask bit is
// set counts with the direction from its position to the reference position, the others
// with their normal. Returns 1 when the way is blocked: a second hit straight below or
// above, or two hits facing each other.
s32 ScnRes_ValidateCrossing(s32 idx) {
    u32 mask = (1 << idx) & sColiHitMask;
    const ScnResourceEntry& hit = sColiHitList[idx];
    const ml::CVec3* dir = &hit.normal;
    ml::CVec3 normal;
    ml::CVec3 offset;
    bool isEdge;

    if (mask) {
        isEdge = true;
        nw4r::math::VEC3Sub(offset, *sScnResRefPosPtr, hit.pos);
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
        if (dir->y >= ScnResHeightThreshold) {
            if (isEdge) {
                if (offset.x * offset.x + offset.z * offset.z <= 0.2f * 0.2f) {
                    ScnResFlatCrossFlag = 1;
                } else {
                    sScnRmObjCounter++;
                }
            } else {
                sScnRmObjCounter++;
                if (dir->y >= 0.98f) return 0;
            }
        } else if (dir->y >= 0.5f) {
            sScnRmObjCounter++;
        }
        // Inferred: nothing reads it here. Retail's constant pool has 0.1f at this point, where
        // ScnRes_RecordCrossing computes the same value.
        bool isSlope = dir->y >= 0.1f;

        if (ScnResFlatCrossFlag) {
            if (sScnIndexCount >= 1) return 1;
        } else {
            ml::CVec3& record = ScnResHistoryRecords[sScnIndexCount];
            record.x = dir->x;
            record.z = dir->z;
            f32 scale = 1.0f / nw4r::math::FSqrt(record.x * record.x + record.z * record.z);
            record.x *= scale;
            record.z *= scale;
            if (sScnRmObjCounter != 0) {
                for (s32 i = 0; i < sScnIndexCount; i++) {
                    if (record.x * ScnResHistoryRecords[i].x + record.z * ScnResHistoryRecords[i].z < -0.4f) {
                        return 1;
                    }
                }
            }
        }
        sScnIndexCount++;
    }

    if (!ScnResGroundCrossFlag && (dir->y < ScnResHeightThreshold || (isEdge && dir->y <= 0.9f))) {
        if (dir->x * ScnResAnchorArray.dir.x + dir->z * ScnResAnchorArray.dir.z < 0.0f) {
            ScnResGroundCrossFlag = 1;
        }
    }
    return 0;
}

// Crossing test by the hit normals alone. Returns 1 when two hits face each other.
s32 ScnRes_RecordCrossing(s32 index) {
    const ScnResourceEntry& hit = sColiHitList[index];

    if (hit.normal.y >= -0.05f) {
        if (hit.normal.y >= 0.5f) {
            sScnRmObjCounter++;
        }
        bool isSlope = hit.normal.y >= 0.1f;

        ScnResHistoryRecords[sScnIndexCount].x = hit.normal.x;
        ScnResHistoryRecords[sScnIndexCount].z = hit.normal.z;
        const ml::CVec3& record = ScnResHistoryRecords[sScnIndexCount];
        const ml::CVec3* other = ScnResHistoryRecords;
        for (s32 i = 0; i < sScnIndexCount; i++, other++) {
            f32 dot = record.x * other->x + record.z * other->z;
            if (sScnRmObjCounter != 0) {
                if (dot < -0.4f) return 1;
            } else if (isSlope && dot < -0.79f) {
                return 1;
            }
        }
        sScnIndexCount++;
    }

    if (!ScnResGroundCrossFlag && hit.normal.y < ScnResHeightThreshold) {
        if (ScnResAnchorArray.dir.x * hit.normal.x + ScnResAnchorArray.dir.z * hit.normal.z < 0.0f) {
            ScnResGroundCrossFlag = 1;
        }
    }
    return 0;
}

// Install the active crossing-record callback (ScnRes_ValidateCrossing when enabled,
// ScnRes_RecordCrossing otherwise) and its enabled flag.
void ScnRes_InstallCrossCb_F3B4(s32 flag) {
    if (flag != 0) {
        ScnResCrossCallback = ScnRes_ValidateCrossing;
        ScnResValidateCrossingEnabled = 1;
    } else {
        ScnResCrossCallback = ScnRes_RecordCrossing;
        ScnResValidateCrossingEnabled = 0;
    }
}

// Quantize the vector length: snap v onto a grid derived from 'scale' and
// report the step count through the return value (1 = zero vector, 2 =
// sub-step clamped, else the quantized step count).
s32 ScnRes_QuantizeVecSteps(f32* v, f32* outLen, s32 flag, f32 scale) {
    s32 result = 1;
    outLen[0] = 1.0f;
    // Single-exit shape: retail branches straight to the epilogue for the
    // zero-vector early out (no `li r3, 1` materialisation).
    f32 zero = 0.0f;
    if (v[0] != zero || v[1] != zero ||
        v[2] != zero) {
        f32 mag = PSVECMag((const Vec*)v);
        f32 zero2 = 0.0f;
        if (mag != zero2) {
            result = (s32)(mag / scale);
            if (result == 0) {
                if (flag != 0) {
                    // Too short to quantise: halve it in place.
                    outLen[0] = 0.5f;
                    nw4r::math::VEC3Scale((nw4r::math::VEC3*)v,
                                          (const nw4r::math::VEC3*)v,
                                          0.5f);
                    result = 2;
                } else {
                    result = 1;
                }
            } else {
                ++result;
                if (flag != 0) {
                    result <<= 1;
                }
                outLen[0] = 1.0f / mag;
                nw4r::math::VEC3Scale((nw4r::math::VEC3*)v,
                                      (const nw4r::math::VEC3*)v, outLen[0]);
                nw4r::math::VEC3Scale((nw4r::math::VEC3*)v,
                                      (const nw4r::math::VEC3*)v,
                                      mag / (f32)(s32)result);
            }
        }
    }
    return result;
}
