// Scene collision results: edge projection, crossing records and the result table.

#include <harness_catalog.h>
#include "monolib/math/MathCalls.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/coli/CColiMoverState.hpp"
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>
#include <nw4r/db/db_assert.h>
#include "monolib/effect/code_804CC2B8.hpp"
#include "monolib/scn/ScnResWork.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

extern "C" void ScnEnvLgt_noopF59C(void);

// Project the tracked height position onto the triangle of resource entry 0,
// resolving the closest point across the three edge pairs. Returns 1 when a
// projected position was written to out, 0 when no data is active.
s32 ScnRes_ProjectTracked(ml::CVec3* out) {
    if (sColiHitCount == 0) {
        return 0;
    }

    ScnResourceEntry* e = (ScnResourceEntry*)sColiHitList;
    ScnTriInfo* info = e->tri;
    CColiMoverState* st = &sColiMoverState;

    // Vertex 0 lives in an s16 buffer (1/16384 fixed point).
    const s16* sv = st->field_0x1C[info->vtxIdx];
    ml::CVec3 pos;
    pos.x = (f32)sv[0] * 6.1035156e-05f;
    pos.y = (f32)sv[1] * 6.1035156e-05f;
    pos.z = (f32)sv[2] * 6.1035156e-05f;

    // Optional world matrix applied to the converted point.
    ml::CVec3 xf;
    const ml::CVec3* q = &pos;
    if (e->mtx != NULL) {
        PSMTXMultVec(e->mtx, (const Vec*)&pos, (Vec*)&xf);
        q = &xf;
    }

    // Pick the two projection axes from where q sits between the slab
    // constants (dominant-axis style selection).
    s32 ca, cb;
    if (q->y >= 0.3f) {
        ca = 0;
        cb = 2;
    } else if (q->y <= -0.3f) {
        ca = 2;
        cb = 1;
    } else {
        ca = 0;
        cb = 1;
    }

    const ml::CVec3* va = &st->field_0x18[info->idxA];
    const ml::CVec3* vb = &st->field_0x18[info->idxB];
    const ml::CVec3* vc = &st->field_0x24[info->idxC];
    const ml::CVec3* vd = &st->field_0x24[info->idxD];
    const ml::CVec3* ve = &st->field_0x24[info->idxE];

    // Component deltas of each triangle corner against q on both axes.
    f32 ax[3] = { va->x, va->y, va->z };
    f32 bx[3] = { vb->x, vb->y, vb->z };
    f32 cx[3] = { vc->x, vc->y, vc->z };
    f32 dx[3] = { vd->x, vd->y, vd->z };
    f32 ex[3] = { ve->x, ve->y, ve->z };
    f32 qx[3] = { q->x, q->y, q->z };

    f32 e0a = ax[ca] - qx[ca];
    f32 e0b = bx[ca] - qx[ca];
    f32 e1a = cx[ca] - qx[ca];
    f32 e1b = dx[ca] - qx[ca];
    f32 dotA = e0a * e1a;
    f32 dotB = e0b * e1b;

    ml::CVec3 r;
    // Edge AB region: barycentric solve along the first axis pair.
    if (dotA <= 0.0f && dotA >= -0.001f) {
        f32 ex0 = (ax[cb] - qx[cb]) < 0.0f ? -(ax[cb] - qx[cb]) : (ax[cb] - qx[cb]);
        f32 ex1 = (cx[cb] - qx[cb]) < 0.0f ? -(cx[cb] - qx[cb]) : (cx[cb] - qx[cb]);
        f32 sum = ex0 + ex1;
        if (sum != 0.0f) {
            f32 t = 1.0f / sum;
            f32 u = ex0 - ex0 * t;
            f32 v = ex1 - ex1 * t;
            r.x = bx[0] * u + dx[0] * v;
            r.y = bx[1] * u + dx[1] * v;
            r.z = bx[2] * u + dx[2] * v;
        } else {
            if (ex0 > ex1) {
                vc = ve;
            }
            r = *vc;
        }
        *out = r;
        return 1;
    }

    // Edge AC region.
    if (dotB <= 0.0f && dotB >= -0.001f) {
        f32 ex0 = (bx[cb] - qx[cb]) < 0.0f ? -(bx[cb] - qx[cb]) : (bx[cb] - qx[cb]);
        f32 ex1 = (dx[cb] - qx[cb]) < 0.0f ? -(dx[cb] - qx[cb]) : (dx[cb] - qx[cb]);
        f32 sum = ex0 + ex1;
        if (sum != 0.0f) {
            f32 t = 1.0f / sum;
            f32 u = ex0 - ex0 * t;
            f32 v = ex1 - ex1 * t;
            r.x = cx[0] * u + ve->x * v;
            r.y = cx[1] * u + ve->y * v;
            r.z = cx[2] * u + ve->z * v;
        } else {
            if (ex0 > ex1) {
                vd = vc;
            }
            r = *vd;
        }
        *out = r;
        return 1;
    }

    // Interior / third-edge fallback.
    if (cb < 2) {
        f32 ex0 = (cx[ca] - qx[ca]) < 0.0f ? -(cx[ca] - qx[ca]) : (cx[ca] - qx[ca]);
        f32 ex1 = (ex[ca] - qx[ca]) < 0.0f ? -(ex[ca] - qx[ca]) : (ex[ca] - qx[ca]);
        f32 sum = ex0 + ex1;
        if (sum != 0.0f) {
            f32 t = 1.0f / sum;
            f32 u = ex0 - ex0 * t;
            f32 v = ex1 - ex1 * t;
            r.x = bx[0] * u + cx[0] * v;
            r.y = bx[1] * u + cx[1] * v;
            r.z = bx[2] * u + cx[2] * v;
        } else {
            if (ex0 > ex1) {
                vb = vd;
            }
            r = *vb;
        }
        *out = r;
        return 1;
    }

    // Final plane distance test against the transformed point.
    f32 t0 = (qx[2] - ax[2]) < 0.0f ? -(qx[2] - ax[2]) : (qx[2] - ax[2]);
    f32 t1 = (qx[1] - ax[1]) < 0.0f ? -(qx[1] - ax[1]) : (qx[1] - ax[1]);
    f32 dist = t0 + t1;
    if (dist <= 0.001f) {
        if (qx[1] <= qx[2]) {
            r.x = ax[0];
            r.y = ax[1];
            r.z = ax[2];
        } else {
            r.x = bx[0];
            r.y = bx[1];
            r.z = bx[2];
        }
    } else {
        f32 t = 1.0f / dist;
        f32 u = (qx[2] - ax[2]) - (qx[2] - ax[2]) * t;
        f32 v = (qx[1] - ax[1]) - (qx[1] - ax[1]) * t;
        r.x = ax[0] * u + bx[0] * v;
        r.y = ax[1] * u + bx[1] * v;
        r.z = ax[2] * u + bx[2] * v;
    }
    *out = r;
    return 1;
}

#pragma push
// Report whether resource entry [index]'s info selects a mask bit enabled by
// 'mask', and store the following table record's byte at 'offset' into *dst.
s32 ScnRes_ReadTableByte_EDFC(u32* dst, u32 mask, u32 index, u32 offset) {
    ScnResourceEntry* entries = (ScnResourceEntry*)sColiHitList;
    u32* table = sColiMoverState.field_0x28;
    u32 sel = entries[index].tri->field_0x12;
    if (table[sel] & mask) {
        *dst = ((u8*)&table[sel + 1])[offset];
        return 1;
    }
    return 0;
}
#pragma pop

#pragma push
// Scan every active resource entry; report 1 when any entry's info selects a
// mask bit enabled by 'flags'.
int ScnRes_ScanFlaggedEntry_EE54(u32 flags) {
    s32 count = sColiHitCount;
    if (count != 0) {
        ScnResourceEntry* p = (ScnResourceEntry*)sColiHitList;
        u32* table = sColiMoverState.field_0x28;
        for (; count > 0; --count) {
            u32 sel = p->tri->field_0x12;
            if (flags & table[sel]) {
                return 1;
            }
            p++;
        }
    }
    return 0;
}
#pragma pop

#pragma push
// Report whether resource entry [index]'s info selects a mask bit enabled by
// 'flags' (result shifted left by one like retail).
int ScnRes_IsEntryFlagged_EEAC(u32 flags, u32 index) {
    ScnResourceEntry* entries = (ScnResourceEntry*)sColiHitList;
    u32* table = sColiMoverState.field_0x28;
    u32 sel = entries[index].tri->field_0x12;
    return (flags & table[sel]) != 0 ? 1 : 0;
}
#pragma pop

// Dissolved monolibdata2 sdata slot: word 0 is the ScnRes_RecordCrossing pointer
// called by ScnRes_DispatchCrossCb_EEEC (retail loads the data word, not the address).
extern "C" u32 ScnResCrossCallback[2];

void ScnRes_DispatchCrossCb_EEEC() {
    ((void (*)())*(u32*)&ScnResCrossCallback)();
}

// Validate the height-crossing direction for resource entry [idx]: build the
// normalized offset between the tracked position and the entry position, run
// the threshold ladder, project onto the crossing-history table and flag the
// ground/anchor crossings.
s32 ScnRes_ValidateCrossing(s32 idx) {
    ScnWork* w = (ScnWork*)sColiHitList;
    ml::CVec3* ref;
    s32 crossing;
    ml::CVec3 dir;
    ml::CVec3 diff;
    ml::CVec3* pos = (ml::CVec3*)(&w->entries[0] + idx);
    s32 mask = 1 << idx;
    mask &= sColiHitMask;
    ref = pos;

    if (mask != 0) {
        crossing = 1;
        ml::CVec3* cur = (ml::CVec3*)sScnResRefPosPtr;
        ml::CVec3* dchk = &diff;
        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&diff, (const nw4r::math::VEC3*)cur, (const nw4r::math::VEC3*)pos);
        if (dchk->x == 0.0f && dchk->y == 0.0f && dchk->z == 0.0f) {
            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
        } else {
            dir = diff;
            f32 mag2 = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
            if (mag2 == 0.0f) {
                dir = ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)&dir, (Vec*)&dir);
            }
        }
        ref = &dir;
    } else {
        crossing = 0;
    }

    if (ref->y >= -0.05f) {
        if (ref->y >= ScnResHeightThreshold) {
            if (crossing != 0) {
                f32 flat = diff.z * diff.z + diff.x * diff.x;
                if (flat <= 0.040000003f) {
                    ScnResFlatCrossFlag = 1;
                } else {
                    sScnRmObjCounter++;
                }
            } else {
                sScnRmObjCounter++;
                if (ref->y >= 0.98f) {
                    return 0;
                }
            }
        } else {
            if (ref->y < 0.5f) {
                sScnRmObjCounter++;
            }
        }

        if (ScnResFlatCrossFlag != 0) {
            if (sScnIndexCount >= 1) {
                return 1;
            }
        }

        s32 n = sScnIndexCount;
        Rec12* slot = &w->recs[n];
        slot->x = ref->x;
        slot->z = ref->z;
        f32 mag2 = slot->z * slot->z + slot->x * slot->x;
        f32 inv = nw4r::math::FSqrt(mag2);
        f32 scale = 1.0f / inv;
        slot->x *= scale;
        slot->z *= scale;
        if (sScnRmObjCounter != 0) {
            for (s32 i = 0; i < sScnRmObjCounter; ++i) {
                if (slot->x * w->recs[i].x + slot->z * w->recs[i].z <
                    -0.4f) {
                    return 1;
                }
            }
        }
        sScnIndexCount++;
    }

    if (ScnResGroundCrossFlag == 0) {
        bool check;
        if (ref->y < ScnResHeightThreshold) {
            check = true;
        } else if (crossing != 0 && ref->y <= 0.9f) {
            check = true;
        } else {
            check = false;
        }
        if (check) {
            f32 t = w->anchor[2] * ref->z + w->anchor[0] * ref->x;
            if (t < 0.0f) {
                ScnResGroundCrossFlag = 1;
            }
        }
    }
    return 0;
}

// Record a height crossing for resource entry [index] into the history
// table and project it against previously recorded positions. Returns 1
// when the projected position dips below the active threshold.
s32 ScnRes_RecordCrossing(s32 index) {
    ScnWork* w = (ScnWork*)sColiHitList;
    ScnResourceEntry* e = &w->entries[index];
    f32 y = e->mid.y;
    if (y >= -0.05f) {
        if (y >= 0.5f) {
            sScnRmObjCounter++;
        }
        // Upper-threshold flag is captured before the walk; the loop picks
        // the comparison limit based on the crossing counter.
        bool geUpper = y >= 0.1f;
        s32 n = sScnIndexCount;
        Rec12* slot = &w->recs[n];
        // The projection math rounds the coordinates to single precision
        // while the history record keeps the raw field values.
        double xd = e->mid.x;
        double zd = e->mid.z;
        slot->x = e->mid.x;
        slot->z = e->mid.z;
        s32 cnt = sScnRmObjCounter;
        const Rec12* it = w->recs;
        for (s32 i = n; i > 0; --i) {
            f32 v = (f32)xd * it->x + (f32)zd * it->z;
            if (cnt != 0) {
                if (v < -0.4f) {
                    return 1;
                }
            } else if (geUpper && v < -0.79f) {
                return 1;
            }
            ++it;
        }
        sScnIndexCount++;
    }
    if (ScnResGroundCrossFlag == 0 && e->mid.y < ScnResHeightThreshold) {
        f32 t = w->anchor[2] * e->mid.z + w->anchor[0] * e->mid.x;
        if (t < 0.0f) {
            ScnResGroundCrossFlag = 1;
        }
    }
    return 0;
}

#pragma push
// Install the active crossing-record callback (ScnRes_ValidateCrossing when enabled,
// ScnRes_RecordCrossing otherwise) and its enabled flag.
void ScnRes_InstallCrossCb_F3B4(s32 flag) {
    if (flag != 0) {
        ScnResCrossCallback[0] = (u32)&ScnRes_ValidateCrossing;
        ScnResValidateCrossingEnabled = 1;
    } else {
        ScnResCrossCallback[0] = (u32)&ScnRes_RecordCrossing;
        ScnResValidateCrossingEnabled = 0;
    }
}
#pragma pop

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

// --- hard-symbol stubs (scaffold_hard_symbols) ---
// Construct the 32 resource-entry records and the 32 history slots.
extern u8 ScnResHistoryRecords[384];
void sinit_804BF540() {
    __construct_array(sColiHitList, (ConstructorDestructor)ScnEnvLgt_noopF59C,
                      NULL, 0x24, 32);
    __construct_array(ScnResHistoryRecords, (ConstructorDestructor)__ct__Q22ml5CVec3Fv,
                      NULL, 12, 32);
}

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// ScnRes_RecordCrossing is defined in this TU above (plain C++ linkage, unmangled name)

// [.sdata] 0x80663AD8-0x80663AE0 (8B). (__RTTI__6CLight follows; CLight.cpp emits it.)
u32 ScnResCrossCallback[2] = { (u32)&ScnRes_RecordCrossing, 0x00000000 };

// [.bss] 0x8065F428-0x8065FA40 (0x618 = 1560B) zero-fill
u8 sColiHitList[1152];
u8 ScnResAnchorArray[24];
u8 ScnResHistoryRecords[384];

// [.sbss] 0x80665970-0x80665998
u32 sScnResRefPosPtr;
s32 sScnIndexCount;
s32 sScnRmObjCounter;
u8 ScnResGroundCrossFlag;
u8 ScnResCrossNotifyFlag;
u8 ScnResFlatCrossFlag;
u8 ScnResValidateCrossingEnabled;
f32 ScnResHeightThreshold;
f32 ScnResMoveThreshold;
u32 sColiHitCount;
u32 sColiHitMask;
u32 sSceneResRegMaskCounts;
