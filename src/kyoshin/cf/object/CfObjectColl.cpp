// kyoshin/cf/object/CfObjectColl: one retail TU holding the CfColl*Impl shape
// classes (circle, sphere, AABB, cylinder, capsule) ahead of CfObjectColl;
// they share a single .sdata2 pool (0x80666910..0x80666958) and .rodata block.

#include "monolib/math/CVec3.hpp"
#include <nw4r/math.h>

#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

#include "kyoshin/cf/CfGameManager.hpp"

// Retail callee keeps its flat, unmangled name (reloc-name fix, PLAN.md 17.6).
#include "kyoshin/code_800AA008_Tok.hpp"
#include "types.h"
#include "monolib/core/CDrawGX.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "monolib/math.hpp"
#include "monolib/math/CCol4.hpp"

namespace ml {
    struct CMat34;
}

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" void TexMan_ApplyCamPersp_034C(void* a, void* b, int c);
// Retail CfDebugDrawManager entries under their Fv linker names: the calls
// pass the shape geometry in r3.. and the radius in f1.
extern "C" void renderSphere__Q22cf18CfDebugDrawManagerFv(const ml::CVec3* center, float radius);
extern "C" void renderCylinder__Q22cf18CfDebugDrawManagerFv(const ml::CVec3* start, const ml::CVec3* end, ml::CCol4* color, float radius);
extern "C" void renderCapsule__Q22cf18CfDebugDrawManagerFv(
    const ml::CVec3* start, const ml::CVec3* end, const float* color, float radius);

namespace cf {

// RGBA debug color for capsule rendering (passed to CfDebugDrawManager).
// Written as floats but copied as words, matching retail stfs/lwz/stw.
union CfDebugCol {
    float f[4]; // 0x00
    u32 u[4];
};

// ---- CfCollCircleImpl ----
// Filled debug circle at the shape position with the shape's radius
// (truncated to an integer).
void CfCollCircleImpl::drawDebug(CfObjectColl* coll) {
    CDrawGX gx;
    TexMan_ApplyCamPersp_034C(gmScene, &gx, 0);

    ml::CCol4 col;
    col.r = 0.0f;
    col.g = 1.0f;
    col.b = 1.0f;
    col.a = 0.3f;
    gx.setCol(col);

    u32 uval = static_cast<u32>(coll->field_0xB8);
    ml::CVec3* pos = coll->CfObject_getPosVector();
    gx.renderCircle(*pos, 0x24, static_cast<float>(uval));
}

int CfCollCircleImpl::pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset) {
    u32 uval = static_cast<u32>(coll->field_0xB8);
    ml::CVec3* pos = coll->CfObject_getPosVector();
    return VecMath_PushOutCircleXZ(obj, *pos, static_cast<float>(uval), out);
}

// ---- CfCollSphereImpl ----
void CfCollSphereImpl::drawDebug(CfObjectColl* coll) {
    u32 uval = static_cast<u32>(coll->field_0xB8);
    ml::CVec3* pos = coll->CfObject_getPosVector();
    renderSphere__Q22cf18CfDebugDrawManagerFv(pos, static_cast<float>(uval));
}

int CfCollSphereImpl::pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset) {
    u32 uval = static_cast<u32>(coll->field_0xB8);
    ml::CVec3* pos = coll->CfObject_getPosVector();
    return VecMath_PushOutSphere(obj, pos, static_cast<float>(uval), out);
}

// ---- CfCollAABBImpl ----
// Debug box: a Y-axis rotation by the shape's yaw (+0x14C) placed at its
// world position, coloured by field_0x94, drawn from mBoxMin to mBoxMax.
void CfCollAABBImpl::drawDebug(CfObjectColl* coll) {
    float angle = coll->field_0x14C;
    float sinVal = nw4r::math::SinRad(angle);
    float cosVal = nw4r::math::CosRad(angle);

    ml::CMat34 mat;
    mat.m[0][0] = cosVal;
    mat.m[0][1] = 0.0f;
    mat.m[0][2] = sinVal;
    mat.m[0][3] = 0.0f;
    mat.m[1][0] = 0.0f;
    mat.m[1][1] = 1.0f;
    mat.m[1][2] = 0.0f;
    mat.m[1][3] = 0.0f;
    mat.m[2][0] = -sinVal;
    mat.m[2][1] = 0.0f;
    mat.m[2][2] = cosVal;
    mat.m[2][3] = 0.0f;

    // world position via CfObject virtual at +0xAC
    mat.replaceTranslation(*coll->CfObject_getPosVector());

    ml::CCol4 lineCol;
    if ((int)coll->field_0x94 == 1) {
        ml::CCol4 tmp;
        tmp.set(0.0f, 1.0f, 1.0f, 0.1f);
        lineCol = tmp;
    } else {
        ml::CCol4 tmp;
        tmp.set(0.0f, 0.5f, 1.0f, 0.15f);
        lineCol = tmp;
    }

    CDrawGX gx;
    TexMan_ApplyCamPersp_034C(gmScene, &gx, 0);

    ml::CCol4 col(0.0f, 1.0f, 1.0f, 0.3f);
    gx.setCol(col);
    gx.setMatrix(mat);
    gx.setCol(lineCol);
    gx.renderCube(coll->mBoxMin, coll->mBoxMax);
}

int CfCollAABBImpl::pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset) {
    return VecMath_PushOutBoxMtx(obj, coll->mBoxMin, coll->mBoxMax, coll->mBoxMtx, out);
}

// ---- CfCollCylinderImpl ----
// Debug cylinder coloured by collision kind (field_0x94).
void CfCollCylinderImpl::drawDebug(CfObjectColl* coll) {
    ml::CCol4 col;

    // Case 1 is a standalone `if` (not part of the else-chain below): retail
    // falls through past it, re-loading mKind for the 6/5/0/2 chain (so a
    // kind==1 hull ends up coloured by the default else). The else-chain then
    // binds to case 6, giving each matched body its own branch-to-tail.
    //
    // Colour components go through named float locals: MWCC colours the FPRs
    // by local declaration order (low -> high) while emitting the sdata2
    // loads in assignment order, which is what fixes the retail register
    // assignment (components allocated high-to-low).
    if ((int)coll->field_0x94 == 1) {
        float ca, cg, cr;
        cg = 1.0f;
        cr = 0.0f;
        ca = 0.1f;
        col = ml::CCol4(cr, cg, cg, ca);
    }
    if ((int)coll->field_0x94 == 6) {
        float ca, cg, cr;
        cg = 0.7f;
        cr = 0.0f;
        ca = 0.1f;
        col = ml::CCol4(cr, cg, cg, ca);
    } else if ((int)coll->field_0x94 == 5) {
        if ((coll->field_0x9C & 0xFFFF) == 1) {
            float ca, cg, cr;
            cg = 0.0f;
            cr = 1.0f;
            ca = 0.2f;
            col = ml::CCol4(cr, cg, cg, ca);
        } else {
            float ca, cb, cg, cr;
            cr = 0.5f;
            cg = 0.0f;
            cb = 1.0f;
            ca = 0.1f;
            col = ml::CCol4(cr, cg, cb, ca);
        }
    } else if ((int)coll->field_0x94 == 0) {
        float ca, cb, cg, cr;
        cr = 0.3f;
        cg = 1.0f;
        cb = 0.5f;
        ca = 0.1f;
        col = ml::CCol4(cr, cg, cb, ca);
    } else if ((int)coll->field_0x94 == 2) {
        float ca, cb, cg, cr;
        cr = 0.2f;
        cg = 0.3f;
        cb = 1.0f;
        ca = 0.15f;
        col = ml::CCol4(cr, cg, cb, ca);
    } else {
        float ca, cb, cg, cr;
        cr = 0.0f;
        cg = 0.5f;
        cb = 1.0f;
        ca = 0.15f;
        col = ml::CCol4(cr, cg, cb, ca);
    }

    renderCylinder__Q22cf18CfDebugDrawManagerFv(&coll->mSegStart, &coll->mSegEnd, &col, coll->field_0xB8);
}

// Push the object out of the cylinder grown by offset. A near-zero offset
// tests the whole cylinder; otherwise the probe origin drops by 0.4*offset
// and the height span grows by the remainder.
int CfCollCylinderImpl::pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset) {
    // Axis height span, used to clamp the probe point along Y.
    float heightDiff = coll->mSegEnd.y - coll->mSegStart.y;

    if (offset < 0.01f) {
        // Whole cylinder: probe straight from mStart with radius grown by offset.
        return VecMath_PushOutCylinder(obj, coll->mSegStart, out, coll->field_0xB8 + offset, heightDiff);
    } else {
        // Truncated segment: drop the probe origin by 0.4*offset and extend the
        // height span by what remains (offset - 0.4*offset).
        ml::CVec3 pos;
        pos.x = coll->mSegStart.x;
        pos.y = coll->mSegStart.y;
        float adj = 0.4f * offset;
        pos.z = coll->mSegStart.z;
        pos.y -= adj;
        return VecMath_PushOutCylinder(obj, pos, out, coll->field_0xB8 + offset, heightDiff + (offset - adj));
    }
}

// ---- CfCollCapsuleImpl ----
void CfCollCapsuleImpl::drawDebug(CfObjectColl* coll) {
    cf::CfDebugCol col;
    col.f[0] = 0.0f;
    col.f[1] = 0.5f;
    col.f[2] = 1.0f;
    col.f[3] = 0.15f;

    if ((int)coll->field_0x94 == 1) {
        // Build the branch color as floats, then copy word-by-word (lwz/stw).
        // Mirrors retail's stfs-build-then-block-copy codegen.
        cf::CfDebugCol tmp;
        tmp.f[0] = 0.0f;
        tmp.f[1] = 1.0f;
        tmp.f[2] = 1.0f;
        tmp.f[3] = 0.1f;
        col.u[0] = tmp.u[0];
        col.u[1] = tmp.u[1];
        col.u[2] = tmp.u[2];
        col.u[3] = tmp.u[3];
    } else if ((int)coll->field_0x94 == 6) {
        cf::CfDebugCol tmp;
        tmp.f[0] = 0.0f;
        tmp.f[1] = 0.75f;
        tmp.f[2] = 0.75f;
        tmp.f[3] = 0.1f;
        col.u[0] = tmp.u[0];
        col.u[1] = tmp.u[1];
        col.u[2] = tmp.u[2];
        col.u[3] = tmp.u[3];
    }

    renderCapsule__Q22cf18CfDebugDrawManagerFv(
        &coll->mSegStart, &coll->mSegEnd, col.f, coll->field_0xB8);
}

int CfCollCapsuleImpl::pushOut(CfObjectColl* coll, CfObject* obj, ml::CVec3* out, float offset) {
    return VecMath_SegSphereProbe(obj, coll->mSegStart, coll->mSegEnd, out, coll->field_0xB8 + offset);
}

} // namespace cf

// ---- CfObjectColl ----
extern "C" u32 Tok_ParseFile(const char* path);

// Null-guarded bit-15 flag test on +0x64
// set (retail keeps the object pointer in r3 and tests with r0 via bclr 4,2).
cf::CfObjectColl* CollObjHasFlag64Bit15(cf::CfObject* obj) {
    if (obj && (obj->unk64 & 0x8000))
        return static_cast<cf::CfObjectColl*>(obj);
    return 0;
}

namespace cf {

int CfObjectColl::CfObject_initialize(CfObjectImpl* impl) {
    field_0x154 = 0.0f;
    CfObject_setImpl(impl);
    return true;
}

CfObjectColl::~CfObjectColl() {
    CfObject_releaseMoveTargets();
}

void CfObjectColl::CfObject_UnkVirtualFunc3() {
    setPointEnabled(1);
}

} // namespace cf

// Shape strategy for field_0x98 (1..5); anything else tests as a sphere.
cf::CfCollImpl* getCollImpl(cf::CfObjectColl* coll) {
    static cf::CfCollCircleImpl sCircle;
    static cf::CfCollSphereImpl sSphere;
    static cf::CfCollAABBImpl sAABB;
    static cf::CfCollCylinderImpl sCylinder;
    static cf::CfCollCapsuleImpl sCapsule;
    static cf::CfCollImpl* sImpls[6] = {&sSphere, &sCircle, &sSphere, &sAABB, &sCylinder, &sCapsule};

    int id = coll->field_0x98;
    if (1 <= id) {
        if (id < 6) {
            return sImpls[id];
        }
    }
    return &sSphere;
}

namespace cf {

void CfObjectColl::CfObject_UnkVirtualFunc7(const ml::CVec3* vec) {
    CfObjectPoint::CfObject_UnkVirtualFunc7(vec);
}

} // namespace cf

// Null-guarded bit-13 flag test on +0x68: reject when the object is marked
// as coll-disabled, optionally fetch the current vector through the CfObject
// slot at vtable +0xAC (CfObject_getPosVector), then run the resource load
// through the coll-impl singleton (cf::CfCollImpl slot +0x0C) and drive the
// per-state +0x154 timer update.
// Retail symbol is flat/unmangled; C linkage keeps the emitted name
// byte-exact so objdiff/certifier pair it (body codegen is unchanged).
extern "C" int CollObjLoadResourceTimed(cf::CfObjectColl* coll, cf::CfObject* obj, ml::CVec3* out, float f1) {
    if (obj == NULL)
        return 0;
    u32 flags = coll->mFlags68;
    // IBM bits 13/15 of the shared flag word.
    if (flags & 0x00040000)
        return 0;
    if (!(flags & 0x00010000) && out != NULL) {
        *out = *obj->CfObject_getPosVector();
        out = NULL; // vector already captured; loader receives a null sink
    }
    int ok = getCollImpl(coll)->pushOut(coll, obj, out, f1);
    // Flag bit 0: a successful load while the flag is set fails without
    // clearing; a failed load clears the flag. The clear path re-reads the
    // flag through a volatile cast so MWCC emits a fresh lhz like retail.
    if (coll->field_0x158 & 1) {
        if (ok != 0) {
            ok = 0;
        } else {
            *(volatile u16*)&coll->field_0x158 &= ~1;
        }
    }
    if ((int)coll->field_0x94 == 6) {
        if (ok != 0) {
            if (gmGameFlags & 0x00200000) {
                coll->field_0x154 = 30.0f;
            } else {
                coll->field_0x154 += cf::CfGameManager::updatePadState();
            }
            if (coll->field_0x154 < 30.0f) {
                ok = 0;
            } else {
                coll->field_0x154 = 30.0f;
            }
        } else {
            coll->field_0x154 = 0.0f;
        }
    } else if ((int)coll->field_0x94 == 4) {
        if (ok != 0) {
            coll->field_0x154 += cf::CfGameManager::updatePadState();
            if (coll->field_0x154 < 3.0f) {
                ok = 0;
            } else {
                coll->field_0x154 = 3.0f;
            }
        } else {
            coll->field_0x154 = 0.0f;
        }
    }
    if (ok != 0 && ((int)coll->field_0x94 == 1 || (int)coll->field_0x94 == 6)) {
        if ((int)coll->field_0x98 == 3) {
            coll->field_0x150 = 0.0f;
        } else {
            coll->field_0x150 = VecMath_SegmentParam(
                coll->mSegStart,
                coll->mSegEnd,
                *obj->CfObject_getPosVector());
        }
    }
    return ok;
}


namespace cf {

void CfObjectColl::CfObject_syncMoveTarget(const ml::CVec3* vec) {
    CfObject_setMoveTargetVec(vec);
}

// Snap to the ground through slot 0xB4, then commit the snapped position.
void CfObjectColl::CfObject_applyMoveOffset(const ml::CVec3* vec, float amount) {
    CfObject_snapMoveTarget(vec, amount);
    CfObject_setMoveTargetVec(&mPos);
}

} // namespace cf

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 4 / state 5.
extern "C" void CollObjSetupVecsState5(cf::CfObjectColl* coll, const ml::CVec3* a, const ml::CVec3* b, float val) {
    coll->CfObject_setMoveTargetVec(a);
    coll->mSegStart = *a;
    coll->mSegEnd = *b;
    coll->field_0xB8 = val;
    coll->field_0x98 = 4;
    coll->field_0x94 = 5;
}

// Two-point shape with four extra halfwords: like state 5, plus the +0x154
// timer reset and flag bit 0.
extern "C" void CollObjSetupVecsState6(cf::CfObjectColl* coll, const ml::CVec3* a, const ml::CVec3* b,
                   u16 p4, u16 p5, u16 p6, u16 p7, float val) {
    coll->CfObject_setMoveTargetVec(a);
    coll->mSegStart = *a;
    coll->mSegEnd = *b;
    coll->field_0xB8 = val;
    coll->field_0x98 = 4;
    coll->field_0x94 = 6;
    coll->field_0x15A = p5;
    coll->field_0x15C = p4;
    coll->field_0x15E = p7;
    coll->field_0x160 = p6;
    coll->field_0x154 = 0.0f;
    coll->field_0x158 |= 1;
}

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 5 / state 1.
extern "C" void CollObjSetupVecsState1(cf::CfObjectColl* coll, const ml::CVec3* a, const ml::CVec3* b, float val) {
    coll->CfObject_setMoveTargetVec(a);
    coll->mSegStart = *a;
    coll->mSegEnd = *b;
    coll->field_0xB8 = val;
    coll->field_0x98 = 5;
    coll->field_0x94 = 1;
    coll->field_0x158 |= 1;
}

// Store the lerp endpoint pair and its two scalars after refreshing through
// vtable slot 0x9C.
extern "C" void CollObjSetupVecPair(cf::CfObjectColl* coll, const ml::CVec3* a, const ml::CVec3* b, float f1, float f2) {
    coll->CfObject_setMoveTargetVec(a);
    coll->mLerpStart = *a;
    coll->mLerpEnd = *b;
    coll->field_0xD4 = f1;
    coll->field_0x148 = f2;
}

// Copy vector A into the 0xA0 block / B into the 0xAC block with default
// scalar, refresh resource via slot 0x9C, negate/expand B into the 0xD8 block,
// build+invert the Y-rotation matrix at +0xF0, raise flag bit 0 and stamp
// 0x98=3 / 0x94=1.
// Copy vector A into both the 0xA0 and 0xAC blocks (retail quirk: the second
// block also reads A), store the default scalar, refresh resource via slot
// 0x9C, negate/expand B into the 0xD8 block, build+invert the Y-rotation
// matrix at +0xF0 using the translation from A, raise flag bit 0 and stamp
// 0x98=3 / 0x94=1. Pointers stay non-const: retail reloads A's words between
// the two block copies, which requires potential aliasing.
void CollObjSetupRotBoxFromAVec(cf::CfObjectColl* coll, ml::CVec3* a, const ml::CVec3* ext,
                   float angle) {
    coll->mSegStart = *a;
    coll->mSegEnd = *a;
    coll->field_0xB8 = 0.0f;
    coll->CfObject_setMoveTargetVec(a);
    Mtx& m = coll->mBoxMtx;
    coll->mBoxMin.x = -ext->x;
    coll->mBoxMin.y = 0.0f;
    coll->mBoxMin.z = -ext->z;
    coll->mBoxMax.x = ext->x;
    coll->mBoxMax.y = ext->y;
    coll->mBoxMax.z = ext->z;
    coll->field_0x14C = 0.0f;
    f32 s = nw4r::math::SinRad(angle);
    f32 c = nw4r::math::CosRad(angle);
    m[0][0] = c;
    m[0][1] = 0.0f;
    m[0][2] = s;
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = 1.0f;
    m[1][2] = 0.0f;
    m[1][3] = 0.0f;
    m[2][0] = -s;
    m[2][1] = 0.0f;
    m[2][2] = c;
    m[2][3] = 0.0f;
    m[0][3] = a->x;
    m[1][3] = a->y;
    m[2][3] = a->z;
    PSMTXInverse(m, m);
    coll->field_0x98 = 3;
    coll->field_0x94 = 1;
    coll->field_0x158 |= 1;
}

// Lerp the stored vector pair A'(0xBC)..B'(0xC8) toward B' by the factor at
// +0x150 and write the result through the out pointer.
void CollObjLerpVecPair(ml::CVec3* out, cf::CfObjectColl* coll) {
    float s = coll->field_0x150;
    ml::CVec3* b = &coll->mLerpEnd;
    ml::CVec3* a = &coll->mLerpStart;
    ml::CVec3 diff = *b - *a;
    ml::CVec3 step = diff * s;
    out->set(step + *a);
}

// Sum of the coll object's two stored vectors; written as an inlinable
// by-value helper so MWCC materializes the intermediate copy like retail.
static ml::CVec3 CollVecSum(cf::CfObjectColl* coll) {
    ml::CVec3 out;
    ml::CVec3::add(out, coll->mSegStart, coll->mSegEnd);
    return out;
}

// State 3 fetches the current vector through slot 0xAC; otherwise the result
// is the scaled sum of the two stored vectors (0xA0 / 0xAC).
// Residual (open-item): shape, size (232B) and relocs fully match; only the
// three PS-kernel base registers are cyclically rotated vs retail
// (add-pOut/scale-pIn/scale-pOut: decomp r5/r7/r6 vs retail r6/r5/r7).
// Every source lever tried (operator+ vs add()/scale() statics, by-value
// helpers, named vs anonymous temps, decl-order permutations) either elides
// the mid set() copy or leaves the rotation unchanged.
extern "C" void CollObjScaledVecSum(ml::CVec3* out, cf::CfObjectColl* coll) {
    if ((int)coll->field_0x98 == 3) {
        out->set(*coll->CfObject_getPosVector());
    } else {
        out->set(CollVecSum(coll) * 0.5f);
    }
}

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 4 / state 0.
extern "C" void CollObjSetupVecsState0(cf::CfObjectColl* coll, const ml::CVec3* a, const ml::CVec3* b, float val) {
    coll->CfObject_setMoveTargetVec(a);
    coll->mSegStart = *a;
    coll->mSegEnd = *b;
    coll->field_0xB8 = val;
    coll->field_0x98 = 4;
    coll->field_0x94 = 0;
}

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 4 / state 2.
extern "C" void CollObjSetupVecsState2(cf::CfObjectColl* coll, const ml::CVec3* a, const ml::CVec3* b, float val) {
    coll->CfObject_setMoveTargetVec(a);
    coll->mSegStart = *a;
    coll->mSegEnd = *b;
    coll->field_0xB8 = val;
    coll->field_0x98 = 4;
    coll->field_0x94 = 2;
}

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 4 / state 3.
extern "C" void CollObjSetupVecsState3(cf::CfObjectColl* coll, const ml::CVec3* a, const ml::CVec3* b, float val) {
    coll->CfObject_setMoveTargetVec(a);
    coll->mSegStart = *a;
    coll->mSegEnd = *b;
    coll->field_0xB8 = val;
    coll->field_0x98 = 4;
    coll->field_0x94 = 3;
}

// Refresh resource via slot 0x9C, negate/expand the extent vector into the
// 0xD8 block, build a Y-rotation matrix at +0xF0 (angle scaled to FIdx space),
// invert it in place, then stamp the state words 0x98=3 / 0x94=5.
void CollObjSetupRotBoxState5(cf::CfObjectColl* coll, ml::CVec3* pos, const ml::CVec3* ext, float angle) {
    coll->CfObject_setMoveTargetVec(pos);
    Mtx& m = coll->mBoxMtx;
    ml::CVec3 e;
    e.x = ext->x;
    e.y = ext->y;
    e.z = ext->z;
    coll->mBoxMin.x = -e.x;
    coll->mBoxMin.y = 0.0f;
    coll->mBoxMin.z = -e.z;
    coll->mBoxMax.x = e.x;
    coll->mBoxMax.y = e.y;
    coll->mBoxMax.z = e.z;
    coll->field_0x14C = angle;
    f32 s = nw4r::math::SinRad(angle);
    f32 c = nw4r::math::CosRad(angle);
    m[0][0] = c;
    m[0][1] = 0.0f;
    m[0][2] = s;
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = 1.0f;
    m[1][2] = 0.0f;
    m[1][3] = 0.0f;
    m[2][0] = -s;
    m[2][1] = 0.0f;
    m[2][2] = c;
    m[2][3] = 0.0f;
    m[0][3] = pos->x;
    m[1][3] = pos->y;
    m[2][3] = pos->z;
    PSMTXInverse(m, m);
    coll->field_0x98 = 3;
    coll->field_0x94 = 5;
}

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 4 / state 4.
extern "C" void CollObjSetupVecsState4(cf::CfObjectColl* coll, const ml::CVec3* a, const ml::CVec3* b, float val) {
    coll->field_0x154 = 0.0f;
    coll->CfObject_setMoveTargetVec(a);
    coll->mSegStart = *a;
    coll->mSegEnd = *b;
    coll->field_0xB8 = val;
    coll->field_0x98 = 4;
    coll->field_0x94 = 4;
}

// Refresh resource via slot 0x9C, negate/expand the extent vector into the
// 0xD8 block, reset the +0x154 timer, build a Y-rotation matrix at +0xF0
// (angle scaled to FIdx space), invert it in place, then stamp 0x98=3 / 0x94=4.
// pos is intentionally non-const: retail relies on potential aliasing with
// the matrix block, which keeps both translation stores alive.
void CollObjSetupRotBoxState4Timed(cf::CfObjectColl* coll, ml::CVec3* pos, const ml::CVec3* ext,
                   float angle) {
    coll->CfObject_setMoveTargetVec(pos);
    Mtx& m = coll->mBoxMtx;
    ml::CVec3 e;
    e.x = ext->x;
    e.y = ext->y;
    e.z = ext->z;
    coll->mBoxMin.x = -e.x;
    coll->mBoxMin.y = 0.0f;
    coll->mBoxMin.z = -e.z;
    coll->mBoxMax.x = e.x;
    coll->mBoxMax.y = e.y;
    coll->mBoxMax.z = e.z;
    coll->field_0x14C = angle;
    coll->field_0x154 = 0.0f;
    f32 s = nw4r::math::SinRad(angle);
    f32 c = nw4r::math::CosRad(angle);
    m[0][0] = c;
    m[0][1] = 0.0f;
    m[0][2] = s;
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = 1.0f;
    m[1][2] = 0.0f;
    m[1][3] = 0.0f;
    m[2][0] = -s;
    m[2][1] = 0.0f;
    m[2][2] = c;
    m[2][3] = 0.0f;
    m[0][3] = pos->x;
    m[1][3] = pos->y;
    m[2][3] = pos->z;
    PSMTXInverse(m, m);
    coll->field_0x98 = 3;
    coll->field_0x94 = 4;
}

// Resolve the packed resource id from the (a, b) pair via the shared helper,
// then format the display name from the retail format string.
extern "C" void CollObjSetResIdPairName(cf::CfObjectColl* coll, u32 a, u32 b) {
    coll->field_0x9C = Tok_Pack08(a, b);
    coll->mNames[0].format("%02d%02df", a, b);
}

// Set or clear the indexed FixStr<16> entry in the name array that starts at
// offset 0x120 (each entry is 0x14 bytes: 16-char buffer + length word).
void CollObjSetNameSlot(cf::CfObjectColl* coll, const char* name, int index) {
    // Indexed name-table entry (each slot is 0x14 bytes); the 0x120 field
    // offset is left in the store displacements rather than folded into the
    // entry pointer.
    if (name != NULL) {
        coll->mNames[index].mLength = strlen(name);
        strcpy(coll->mNames[index].mString, name);
    } else {
        coll->mNames[index].mString[0] = '\0';
        coll->mNames[index].mLength = 0;
    }
}

// Resolve the resource id for the given path, then format its display name
// into the embedded FixStr<16> using the suffix of the retail format string.
extern "C" void CollObjSetResIdPathName(cf::CfObjectColl* coll, const char* name) {
    coll->field_0x9C = Tok_ParseFile(name);
    coll->mNames[0].format("%s", name);
}

void CollObjPackResIdWords(void* coll, unsigned long a, unsigned long b) {
    ((cf::CfObjectColl*)coll)->field_0x9C = (a << 16) + b;
}

extern "C" void CtrlRemote_SetSharedBit(u32 destination, u32 value);
void CollObjSetResIdReady(void* coll, u32 value) {
    unsigned long v = ((cf::CfObjectColl*)coll)->field_0x9C;
    CtrlRemote_SetSharedBit((v >> 16) + 0x20c8, value);
}

// Sign test on a call through the u16 index at +0x9C (offset 0x20C8 table).
#include "kyoshin/cf/CtrlRemoteApi.hpp"
bool CollObjTestResIdReady(void* coll) {
    return CtrlRemote_TouchBitByArg((((cf::CfObjectColl*)coll)->field_0x9C >> 16) + 0x20C8) != 0;
}

extern "C" void CollObjStoreResIdRaw(void* coll, u32 val) { ((cf::CfObjectColl*)coll)->field_0x9C = val; }

void* CollObjHasFlag64Bit5(void* param_1) {
    if (param_1 != NULL && (((cf::CfObject*)param_1)->unk64 & 0x20)) {
        return param_1;
    }
    return NULL;
}

