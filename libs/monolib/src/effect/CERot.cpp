// monolib effect matrix utilities.
//
// Axis/euler-angle -> rotation matrix builders for all six rotation orders
// (table-driven sin/cos, see CESinCos.cpp) and an axis remap table.

#include <harness_catalog.h>
#include <revolution/MTX.h>
#include <monolib/math/CMat34.hpp>
#include <monolib/math/CVec3.hpp>
#include "monolib/effect/CERot.hpp"
#include <nw4r/math.h>
#include "monolib/math/FloatUtils.hpp"
#include "monolib/effect/CESinCos.hpp"

// Cardinal axis rotation from the degree tables, linearly interpolated.
static void CERotTrig(Mtx m, f32 rad, char axis) {
    f32 deg = 57.29578f * rad;
    int n = (int)deg;
    int idx = n % 360;
    f32 frac = deg - (f32)n;
    if (idx < 0) {
        idx += 360;
    }
    const CESinCosEntry* cosE = &sCosTable[idx];
    const CESinCosEntry* sinE = &sGradSinTable[idx];
    PSMTXRotTrig(m, frac * sinE->delta + sinE->value,
                 frac * cosE->delta + cosE->value, axis);
}

// ---------------------------------------------------------------------------
// Cardinal axis rotation builders.
// ---------------------------------------------------------------------------


int CERot_AxisToMatrix(Mtx mtx, const Vec* v);

// All six euler rotation orders (RotOrder).
// Each case builds R3 * (R2 * R1).
void CERotEulerOrder(ml::CMat34* mtx, Vec* ang, int order) {
    switch (order) {
    case ROT_ORDER_XYZ: {
        if (CERot_AxisToMatrix(mtx->mtx, ang) != 0) {
            return;
        }
        CERotTrig(mtx->mtx, ang->x, 'x');
        // Slot order (first-declared = highest): rotZ 0x458, work2 0x428,
        // rotY 0x3f8, work 0x3c8.
        ml::CMat34 rotZ;
        ml::CMat34 work2;
        ml::CMat34 rotY;
        ml::CMat34 work;
        CERotTrig(rotY.mtx, ang->y, 'y');
        PSMTXConcat(rotY.mtx, mtx->mtx, work.mtx);
        *mtx = work;
        CERotTrig(rotZ.mtx, ang->z, 'z');
        PSMTXConcat(rotZ.mtx, mtx->mtx, work2.mtx);
        *mtx = work2;
        break;
    }
    case ROT_ORDER_XZY: {
        if (CERot_AxisToMatrix(mtx->mtx, ang) != 0) {
            return;
        }
        CERotTrig(mtx->mtx, ang->x, 'x');
        ml::CMat34 rotY;
        ml::CMat34 work2;
        ml::CMat34 rotZ;
        ml::CMat34 work;
        CERotTrig(rotZ.mtx, ang->z, 'z');
        PSMTXConcat(rotZ.mtx, mtx->mtx, work.mtx);
        *mtx = work;
        CERotTrig(rotY.mtx, ang->y, 'y');
        PSMTXConcat(rotY.mtx, mtx->mtx, work2.mtx);
        *mtx = work2;
        break;
    }
    case ROT_ORDER_YXZ: {
        if (CERot_AxisToMatrix(mtx->mtx, ang) != 0) {
            return;
        }
        CERotTrig(mtx->mtx, ang->y, 'y');
        ml::CMat34 rotZ;
        ml::CMat34 work2;
        ml::CMat34 rotX;
        ml::CMat34 work;
        CERotTrig(rotX.mtx, ang->x, 'x');
        PSMTXConcat(rotX.mtx, mtx->mtx, work.mtx);
        *mtx = work;
        CERotTrig(rotZ.mtx, ang->z, 'z');
        PSMTXConcat(rotZ.mtx, mtx->mtx, work2.mtx);
        *mtx = work2;
        break;
    }
    case ROT_ORDER_YZX: {
        if (CERot_AxisToMatrix(mtx->mtx, ang) != 0) {
            return;
        }
        CERotTrig(mtx->mtx, ang->y, 'y');
        ml::CMat34 rotX;
        ml::CMat34 work2;
        ml::CMat34 rotZ;
        ml::CMat34 work;
        CERotTrig(rotZ.mtx, ang->z, 'z');
        PSMTXConcat(rotZ.mtx, mtx->mtx, work.mtx);
        *mtx = work;
        CERotTrig(rotX.mtx, ang->x, 'x');
        PSMTXConcat(rotX.mtx, mtx->mtx, work2.mtx);
        *mtx = work2;
        break;
    }
    case ROT_ORDER_ZXY: {
        if (CERot_AxisToMatrix(mtx->mtx, ang) != 0) {
            return;
        }
        CERotTrig(mtx->mtx, ang->z, 'z');
        ml::CMat34 rotY;
        ml::CMat34 work2;
        ml::CMat34 rotX;
        ml::CMat34 work;
        CERotTrig(rotX.mtx, ang->x, 'x');
        PSMTXConcat(rotX.mtx, mtx->mtx, work.mtx);
        *mtx = work;
        CERotTrig(rotY.mtx, ang->y, 'y');
        PSMTXConcat(rotY.mtx, mtx->mtx, work2.mtx);
        *mtx = work2;
        break;
    }
    case ROT_ORDER_ZYX: {
        if (CERot_AxisToMatrix(mtx->mtx, ang) != 0) {
            return;
        }
        CERotTrig(mtx->mtx, ang->z, 'z');
        ml::CMat34 rotX;
        ml::CMat34 work2;
        ml::CMat34 rotY;
        ml::CMat34 work;
        CERotTrig(rotY.mtx, ang->y, 'y');
        PSMTXConcat(rotY.mtx, mtx->mtx, work.mtx);
        *mtx = work;
        CERotTrig(rotX.mtx, ang->x, 'x');
        PSMTXConcat(rotX.mtx, mtx->mtx, work2.mtx);
        *mtx = work2;
        break;
    }
}
}

// ---------------------------------------------------------------------------
// Euler angle -> matrix builders. The angle vector is first tried as a
// single-axis rotation; otherwise three cardinal rotations are accumulated:
//   mtx = R3(a3) * (R2(a2) * R1(a1))
// ---------------------------------------------------------------------------

// Order X, Y, Z.
void CERotEulerXYZ(ml::CMat34* mtx, Vec* ang) {
    // Retail frame slots run work(0x98) > rotY(0x68) > work2(0x38) > rotZ(0x8):
    // first-declared local takes the highest slot.
    ml::CMat34 work;
    ml::CMat34 rotY;
    ml::CMat34 work2;
    ml::CMat34 rotZ;
    if (CERot_AxisToMatrix(mtx->mtx, ang) != 0) {
        return;
    }
    CERotTrig(mtx->mtx, ang->x, 'x');
    CERotTrig(rotY.mtx, ang->y, 'y');
    PSMTXConcat(rotY.mtx, mtx->mtx, work.mtx);
    *mtx = work;
    f32 az = ang->z;
    CERotTrig(rotZ.mtx, az, 'z');
    PSMTXConcat(rotZ.mtx, mtx->mtx, work2.mtx);
    *mtx = work2;
}

// Order Z, X, Y.
void CERotEulerZXY(ml::CMat34* mtx, Vec* ang) {
    // Retail frame slots run work(0x98) > rotX(0x68) > work2(0x38) > rotY(0x8):
    // first-declared local takes the highest slot. Plain Mtx locals: copying
    // the raw array pairs load/store words in retail's order.
    ml::CMat34 work;
    ml::CMat34 rotX;
    ml::CMat34 work2;
    ml::CMat34 rotY;
    if (CERot_AxisToMatrix(mtx->mtx, ang) != 0) {
        return;
    }
    CERotTrig(mtx->mtx, ang->z, 'z');
    CERotTrig(rotX.mtx, ang->x, 'x');
    PSMTXConcat(rotX.mtx, mtx->mtx, work.mtx);
    *mtx = work;
    f32 ay = ang->y;
    CERotTrig(rotY.mtx, ay, 'y');
    PSMTXConcat(rotY.mtx, mtx->mtx, work2.mtx);
    *mtx = work2;
}

// ---------------------------------------------------------------------------
// Single-axis rotation from an "axis vector": exactly one non-zero component
// selects the axis, its value is the angle. Unit-length vectors mean "no
// rotation" (identity). Returns false when the vector is not single-axis.
// ---------------------------------------------------------------------------

int CERot_AxisToMatrix(Mtx mtx, const Vec* v) {
    f32 mag = PSVECMag(v);
    bool nearOne = ml::math::abs(mag - 1.0f) <= ml::epsilon;
    if (nearOne) {
        PSMTXIdentity(mtx);
        return 1;
    }
    if (v->x && !v->y && !v->z) {
        CERotTrig(mtx, v->x, 'x');
        return 1;
    }
    if (!v->x && v->y && !v->z) {
        CERotTrig(mtx, v->y, 'y');
        return 1;
    }
    if (!v->x && !v->y && v->z) {
        CERotTrig(mtx, v->z, 'z');
        return 1;
    }
    return 0;
}

// Cardinal axis rotation builders: build a 4x4 matrix rotating about the
// given axis by `rad` radians (table-interpolated sin/cos).
void CERotXMatrix(Mtx mtx, f32 rad) {
    CERotTrig(mtx, rad, 'x');
}

void CERotYMatrix(Mtx mtx, f32 rad) {
    CERotTrig(mtx, rad, 'y');
}

void CERotZMatrix(Mtx mtx, f32 rad) {
    CERotTrig(mtx, rad, 'z');
}

void CERotYConcat(ml::CMat34* mtx, f32 rad) {
    ml::CMat34 rot;
    ml::CMat34 result;
    CERotTrig(rot.mtx, rad, 'y');
    PSMTXConcat(rot.mtx, mtx->mtx, result.mtx);
    *mtx = result;
}

// Axis order remap used by the effect system.
int CERot_RemapIndex(int val) {
    switch (val) {
        case 0: return ROT_ORDER_ZYX;
        case 1: return ROT_ORDER_YZX;
        case 2: return ROT_ORDER_ZXY;
        case 3: return ROT_ORDER_XZY;
        case 4: return ROT_ORDER_YXZ;
        case 5: return ROT_ORDER_XYZ;
        default: return ROT_ORDER_XYZ;
    }
}

