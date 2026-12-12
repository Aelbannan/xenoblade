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
#include "kyoshin/cf/CfCollCircleImpl.hpp"

namespace cf { class CfObject; }

// C-linkage imports (retail symbol names - keep linkage verbatim).
// renderSphere: retail CfDebugDrawManager entry under the Fv linker name; the
// call passes the sphere centre in r3 and the radius in f1 (same convention
// as renderCapsule in CfCollCapsuleImpl.hpp).
// VecMath_PushOutSphere: defined in kyoshin/code_800A3B24.
extern "C" void renderSphere__Q22cf18CfDebugDrawManagerFv(const ml::CVec3* center, float radius);
int VecMath_PushOutSphere(cf::CfObject* query, ml::CVec3* center, float radius, ml::CVec3* out);

// cf::CfCollSphereImpl has no data of its own: its retail vtable
// (lbl_eu_80528800: RTTI "cf::CfCollSphereImpl", 0, CfCollSphere_DebugDrawSimple,
// CfCollSphere_DebugDrawXform) is emitted as raw .data in CfCollSphereImpl.cpp,
// and both slots read the radius (+0xB8) and position of the owning
// cf::CfObjectColl passed as the second argument.


namespace ml {
    struct CCol4;
    struct CMat34;
}

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" void TexMan_ApplyCamPersp_034C(void* a, void* b, int c);
extern "C" void VecMath_PushOutBoxMtx(void* a, void* b, void* c, void* d, void* e);

// Debug color / scale constants from .sdata2.

namespace cf {

// Collision AABB shape implementation.
// Retail __vt__ is lbl_eu_805287E0 (US) / __vt__Q22cf14CfCollAABBImpl (JP)
//   0x10 bytes: RTTI lbl_eu_80661C90 "cf::CfCollAABBImpl", 0, CollAABB_DrawDebugShape, CollAABB_RenderQuery
//   Two virtuals at +0x08/+0x0C (CfCollImpl base). TU has no .data
//   (build/us/asm/kyoshin/cf/CfCollAABBImpl.s), so no compiler __vt__ is emitted.
//   The world-position getter at +0xAC is cf::CfObject::GetPosition
//   (ml::CVec3* at +0xAC, lbl_eu_80528600), called on the CfObjectColl that
//   carries the AABB data at 0x94/0xD8/0xE4/0xF0/0x14C.
// Layout offsets derived from CfCollAABBImpl.s (view onto CfObjectColl union).
struct CfCollAABBImpl {
    void* vtable;           // 0x00 (retail singleton vptr at lbl_eu_805287E0 when used as CfCollImpl)
    u8 pad_04[0x94 - 0x04];
    int field_94;           // 0x94: color-mode selection flag (compared signed)
    u8 pad_98[0xD8 - 0x98];
    ml::CVec3 mMin;         // 0xD8: AABB minimum corner
    ml::CVec3 mMax;         // 0xE4: AABB maximum corner
    ml::CVec3 mCenter;      // 0xF0: AABB center
    u8 pad_FC[0x14C - 0xFC];
    float mAngle;           // 0x14C: rotation angle (used by debug render)
};

} // namespace cf

#include "monolib/math.hpp"

// C-linkage imports: both carry unmangled verbatim retail symbol names, so
// they must keep C linkage.
// - VecMath_PushOutCylinder: cylinder push-out helper (retail symbol is unmangled).
extern "C" void VecMath_PushOutCylinder(void* query, const ml::CVec3* start, void* out, float f1, float f2);
// - renderCylinder__...Fv: real renderer is the Fb overload; this call site
//   branches into the Fv-labelled entry point, whose parameter list cannot be
//   expressed as a C++ declaration.
extern "C" void renderCylinder__Q22cf18CfDebugDrawManagerFv(const ml::CVec3* start, const ml::CVec3* end, ml::CCol4* color, float radius);

// Debug color constants for the collision-cylinder render (loaded from .sdata2).
// Global-scope variables are not mangled by MWCC, so plain extern declarations
// emit the retail label names directly.
// lbl_eu_80666910 (0.0) and lbl_eu_80666914 (1.0) come from CfObjectColl.hpp.
// Threshold below which the whole cylinder is submitted. const qualifies it as
// compile-time-invariant so MWCC hoists its load to function top, letting the
// threshold compare emit before the height-diff loads (retail shape).
// 0.4 truncation factor - NOT const: retail loads this lazily in the else arm.

namespace cf {

// Collision cylinder shape implementation.
// Layout offsets derived from CfCollCylinderImpl.s.
struct CfCollCylinderImpl {
    u8 pad_00[0x94];            // 0x00: vtable + unknown fields
    int mKind;                  // 0x94: collision kind (0,1,2,5,6); compared as signed
    u8 pad_98[4];               // 0x98: padding
    u32 mSubKind;               // 0x9C: sub-kind discriminator (used when mKind=5)
    ml::CVec3 mStart;           // 0xA0: cylinder start point
    ml::CVec3 mEnd;             // 0xAC: cylinder end point
    float mRadius;              // 0xB8: cylinder radius
};

} // namespace cf

#include "monolib/math/CCol4.hpp"

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" void renderCapsule__Q22cf18CfDebugDrawManagerFv(
    const ml::CVec3* start, const ml::CVec3* end, const float* color, float radius);

namespace cf {

// Collision capsule shape implementation.
// Layout offsets derived from CfCollCapsuleImpl.s.
// RGBA debug color for capsule rendering (passed to CfDebugDrawManager).
// Written as floats but copied as words, matching retail stfs/lwz/stw.
union CfDebugCol {
    float f[4]; // 0x00
    u32 u[4];
};

struct CfCollCapsuleImpl {
    u8 pad_00[0x94];            // 0x00: vtable + unknown fields
    u32 mKind;                  // 0x94: collision kind (1=player, 6=enemy)
    u8 pad_98[8];               // 0x98: padding
    ml::CVec3 mStart;           // 0xA0: capsule start point
    ml::CVec3 mEnd;             // 0xAC: capsule end point
    float mRadius;              // 0xB8: capsule radius
};

} // namespace cf


// ---- CfCollCircleImpl ----
// CollCircle_DrawDebugShape: debug draw for the circle collision shape.
// Builds a stack CDrawGX, sets a cyan-ish color, then renders a filled
// circle at the shape's fetched position with the shape's radius.
// The shape is a CfObject-family coll object (radius at 0xB8); position
// comes from the real cf::CfObject virtual at +0xAC
// (CfObject_getPosVector, cf. CfCollSphereImpl).
void CollCircle_DrawDebugShape(void* context, cf::CfObjectColl* shape){
    CDrawGX gx;
    TexMan_ApplyCamPersp_034C(gmScene, &gx, 0);

    ml::CCol4 col;
    col.r = 0.0f;
    col.g = 1.0f;
    col.b = 1.0f;
    col.a = 0.3f;
    gx.setCol(col);

    u32 uval = static_cast<u32>(shape->field_0xB8);
    ml::CVec3* pos = shape->CfObject_getPosVector();
    gx.renderCircle(*pos, 0x24, static_cast<float>(uval));
}

// CollCircle_ForwardDrawCall: debug draw helper that forwards position + radius to
// VecMath_PushOutCircleXZ after going through the shape's virtual getter.
void CollCircle_ForwardDrawCall(void* context, cf::CfObjectColl* shape, void* c, void* d){
    u32 uval = static_cast<u32>(shape->field_0xB8);
    ml::CVec3* pos = shape->CfObject_getPosVector();
    VecMath_PushOutCircleXZ(c, pos, static_cast<float>(uval), d);
}

// ---- CfCollSphereImpl ----
// CfCollSphere_DebugDrawSimple: debug draw for sphere collision shape (single call).
// r3 (the impl's this) is unused.
void CfCollSphere_DebugDrawSimple(void* /*unused*/, cf::CfObjectColl* shape) {
    u32 uval = static_cast<u32>(shape->field_0xB8);
    ml::CVec3* pos = shape->CfObject_getPosVector();
    renderSphere__Q22cf18CfDebugDrawManagerFv(pos, static_cast<float>(uval));
}

// CfCollSphere_DebugDrawXform: debug draw for sphere with extra transform params.
void CfCollSphere_DebugDrawXform(void* /*unused*/, cf::CfObjectColl* shape, cf::CfObject* query, ml::CVec3* out) {
    u32 uval = static_cast<u32>(shape->field_0xB8);
    ml::CVec3* pos = shape->CfObject_getPosVector();
    VecMath_PushOutSphere(query, pos, static_cast<float>(uval), out);
}

// --- retail .rodata owned by this TU (RTTI name strings) ---
// .rodata 0x70
__declspec(section ".rodata") __attribute__((aligned(8), used)) const unsigned char __rodata_CfCollSphereImpl[0x70] = {
    0x63,0x66,0x3A,0x3A,0x43,0x66,0x4F,0x62,0x6A,0x65,0x63,0x74,0x43,0x6F,0x6C,0x6C,0x00,0x00,0x00,0x00,
    0x63,0x66,0x3A,0x3A,0x43,0x66,0x43,0x6F,0x6C,0x6C,0x43,0x61,0x70,0x73,0x75,0x6C,0x65,0x49,0x6D,0x70,0x6C,0x00,0x00,0x00,
    0x63,0x66,0x3A,0x3A,0x43,0x66,0x43,0x6F,0x6C,0x6C,0x43,0x79,0x6C,0x69,0x6E,0x64,0x65,0x72,0x49,0x6D,0x70,0x6C,0x00,
    0x00,
    0x63,0x66,0x3A,0x3A,0x43,0x66,0x43,0x6F,0x6C,0x6C,0x41,0x41,0x42,0x42,0x49,0x6D,0x70,0x6C,0x00,
    0x00,
    0x63,0x66,0x3A,0x3A,0x43,0x66,0x43,0x6F,0x6C,0x6C,0x53,0x70,0x68,0x65,0x72,0x65,0x49,0x6D,0x70,0x6C,0x00,0x00,0x00,0x00,
};

// ---- CfCollAABBImpl ----
// Render an AABB debug box: builds a Y-axis rotation matrix from the shape's
// angle plus its world position, then draws the min/max cube through CDrawGX.
// The AABB data (angle at 0x14C, flag at 0x94, vectors at 0xD8/0xE4/0xF0) lives
// in the CfObjectColl union; the CfCollAABBImpl struct is a view onto that
// memory. Position is fetched via cf::CfObject::GetPosition (virtual at +0xAC,
// lbl_eu_80528600) on the CfObjectColl.

void CollAABB_DrawDebugShape(void* /*ctx*/, cf::CfObjectColl* coll) {
    // View coll memory as AABB data.
    cf::CfCollAABBImpl* aabb = reinterpret_cast<cf::CfCollAABBImpl*>(coll);

    float angle = aabb->mAngle;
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
    if (aabb->field_94 == 1) {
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
    gx.renderCube(aabb->mMin, aabb->mMax);
}

// Render AABB collision shape into a collision query context.
// r4 is the CfObjectColl carrying AABB data; r3 (unused, the CfCollImpl this)
// is ignored. Tail-calls VecMath_PushOutBoxMtx.
void CollAABB_RenderQuery(void* /*ctx*/, cf::CfObjectColl* coll, void* query, void* result) {
    cf::CfCollAABBImpl* aabb = reinterpret_cast<cf::CfCollAABBImpl*>(coll);
    VecMath_PushOutBoxMtx(query, &aabb->mMin, &aabb->mMax, &aabb->mCenter, result);
}

// ---- CfCollCylinderImpl ----
// Debug-render a collision cylinder from its impl, colouring it by collision kind.
// Colour chosen per collision kind (see retail .sdata2 constants).
void CollCylinder_DrawDebugShape(void* /*unused*/, cf::CfCollCylinderImpl* impl) {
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
    if (impl->mKind == 1) {
        float ca, cg, cr;
        cg = 1.0f;
        cr = 0.0f;
        ca = 0.1f;
        col = ml::CCol4(cr, cg, cg, ca);
    }
    if (impl->mKind == 6) {
        float ca, cg, cr;
        cg = 0.7f;
        cr = 0.0f;
        ca = 0.1f;
        col = ml::CCol4(cr, cg, cg, ca);
    } else if (impl->mKind == 5) {
        if ((impl->mSubKind & 0xFFFF) == 1) {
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
    } else if (impl->mKind == 0) {
        float ca, cb, cg, cr;
        cr = 0.3f;
        cg = 1.0f;
        cb = 0.5f;
        ca = 0.1f;
        col = ml::CCol4(cr, cg, cb, ca);
    } else if (impl->mKind == 2) {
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

    renderCylinder__Q22cf18CfDebugDrawManagerFv(&impl->mStart, &impl->mEnd, &col, impl->mRadius);
}

// Push a cylinder segment (starting at mStart, offset by f1 along its axis) into
// Push a cylinder segment (starting at mStart, offset by f1 along its axis)
// against the collision object and write the pushed-out point to out. When f1
// is near zero the whole cylinder is submitted; otherwise a truncated segment
// starting below mStart is drawn.
void collCylinderQueryOffset(void* /*unused*/, cf::CfCollCylinderImpl* impl, void* query, void* out, float f1) {
    // Axis height span, used to clamp the probe point along Y.
    float heightDiff = impl->mEnd.y - impl->mStart.y;

    if (f1 < 0.01f) {
        // Whole cylinder: probe straight from mStart with radius grown by f1.
        VecMath_PushOutCylinder(query, &impl->mStart, out, impl->mRadius + f1, heightDiff);
    } else {
        // Truncated segment: drop the probe origin by 0.4*f1 and extend the
        // height span by what remains (f1 - 0.4*f1).
        ml::CVec3 pos;
        pos.x = impl->mStart.x;
        pos.y = impl->mStart.y;
        float adj = 0.4f * f1;
        pos.z = impl->mStart.z;
        pos.y -= adj;
        VecMath_PushOutCylinder(query, &pos, out, impl->mRadius + f1, heightDiff + (f1 - adj));
    }
}

// ---- CfCollCapsuleImpl ----
// Canonical declarations of the shared debug-colour constants live in the
// owning collision headers; do not repeat them here as per-TU extern copies.

// Collision query helper: process capsule against collision context.
// Retail names this symbol UNMANGLED (plain C linkage).
extern "C" void VecMath_SegSphereProbe(void* query, const ml::CVec3* start,
                               const ml::CVec3* end, float radius);

// Render the capsule for debug visualization.
// r3 is unused (this of CfDebugDrawManager).
void CollCapsule_DrawDebugShape(void* /*unused*/, cf::CfCollCapsuleImpl* capsule){
    cf::CfDebugCol col;
    col.f[0] = 0.0f;
    col.f[1] = 0.5f;
    col.f[2] = 1.0f;
    col.f[3] = 0.15f;

    if ((int)capsule->mKind == 1) {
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
    } else if ((int)capsule->mKind == 6) {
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
        &capsule->mStart, &capsule->mEnd, col.f, capsule->mRadius);
}

// Forward capsule collision data to the collision query system.
// r3 is unused.
void collCapsuleQueryOffset(void* /*unused*/, cf::CfCollCapsuleImpl* capsule,
                               void* query, float offsetRadius) {
    VecMath_SegSphereProbe(query, &capsule->mStart, &capsule->mEnd,
                  capsule->mRadius + offsetRadius);
}

// ---- CfObjectColl ----
extern "C" u32 Tok_ParseFile(const char* path);

// Null-guarded bit-15 flag test on +0x64
// set (retail keeps r3 = self and tests with r0 via bclr 4,2).
extern "C" void* CollObjHasFlag64Bit15(void* self) {
    if (self && (((cf::CfObject*)self)->unk64 & 0x8000))
        return self;
    return 0;
}

// Reset the +0x154 default value, then notify through the CfObjectPoint slot
// at vtable +0x70 (setChildPoint). Const self so MWCC hoists the sdata2 lfs
// above the LR-save store (load-hoist family).
int cf::CfObjectColl::resetCollTimer(CfObjectImpl* impl) {
    field_0x154 = 0.0f;
    this->CfObject_setImpl(impl);
    return true;
}

// Most-derived destructor: stores the class vptr, releases the resource via
// the CfObjectPoint slot at +0x68 (releasePointLink), then runs the base
// destructor and the flag-guarded operator delete (compiler-generated).
cf::CfObjectColl::~CfObjectColl() {
    this->CfObject_releaseMoveTargets();
}

// Set/clear the coll-enable flag through the CfObjectPoint slot at vtable
// +0x158 (setPointEnabled(flag)).
void cf::CfObjectColl::enableCollision() {
    this->setPointEnabled(1);
}

// Lazily bind each coll-impl singleton once, then return the packed resource
// pointer for field_0x98 in 1..5 (defaulting to the second instance slot).
// Retail callee keeps a flat, unmangled name (reloc-name fix, PLAN.md 17.6).
cf::CfCollImpl* CfObjectColl_initCollImplInstances(cf::CfObjectColl* self) {
    if (lbl_eu_80663EA0 == 0) {
        *(const void**)&lbl_eu_80663EA4 = &lbl_eu_80528820;
        lbl_eu_80663EA0 = 1;
    }
    if (lbl_eu_80663EA8 == 0) {
        *(const void**)&lbl_eu_80663EAC = &lbl_eu_80528800;
        lbl_eu_80663EA8 = 1;
    }
    if (lbl_eu_80663EB0 == 0) {
        *(const void**)&lbl_eu_80663EB4 = &lbl_eu_805287E0;
        lbl_eu_80663EB0 = 1;
    }
    if (lbl_eu_80663EB8 == 0) {
        *(const void**)&lbl_eu_80663EBC = &lbl_eu_805287C0;
        lbl_eu_80663EB8 = 1;
    }
    if (lbl_eu_80663EC0 == 0) {
        *(const void**)&lbl_eu_80663EC4 = &lbl_eu_805287A0;
        lbl_eu_80663EC0 = 1;
    }
    int id = self->field_0x98;
    if (1 <= id) {
        if (id < 6) {
            return lbl_eu_805285E8[id];
        }
    }
    return &lbl_eu_80663EAC;
}
void cf::CfObjectColl::refreshCollLink(const ml::CVec3* pos) {
    notifyChildUpdate(pos);
}

// Null-guarded bit-13 flag test on +0x68: reject when the object is marked
// as coll-disabled, optionally fetch the current vector through the CfObject
// slot at vtable +0xAC (CfObject_getPosVector), then run the resource load
// through the coll-impl singleton (cf::CfCollImpl slot +0x0C) and drive the
// per-state +0x154 timer update.
// Retail symbol is flat/unmangled; C linkage keeps the emitted name
// byte-exact so objdiff/certifier pair it (body codegen is unchanged).
extern "C" int CollObjLoadResourceTimed(cf::CfObjectColl* self, cf::CfObject* obj, ml::CVec3* out, float f1) {
    if (obj == NULL)
        return 0;
    u32 flags = self->mFlags68;
    // IBM bits 13/15 of the shared flag word.
    if (flags & 0x00040000)
        return 0;
    if (!(flags & 0x00010000) && out != NULL) {
        *out = *obj->CfObject_getPosVector();
        out = NULL; // vector already captured; loader receives a null sink
    }
    int ok = CfObjectColl_initCollImplInstances(self)->load(self, obj, out, f1);
    // Flag bit 0: a successful load while the flag is set fails without
    // clearing; a failed load clears the flag. The clear path re-reads the
    // flag through a volatile cast so MWCC emits a fresh lhz like retail.
    if (self->field_0x158 & 1) {
        if (ok != 0) {
            ok = 0;
        } else {
            *(volatile u16*)&self->field_0x158 &= ~1;
        }
    }
    if ((int)self->field_0x94 == 6) {
        if (ok != 0) {
            if (gmGameFlags & 0x00200000) {
                self->field_0x154 = 30.0f;
            } else {
                self->field_0x154 += cf::CfGameManager::updatePadState();
            }
            if (self->field_0x154 < 30.0f) {
                ok = 0;
            } else {
                self->field_0x154 = 30.0f;
            }
        } else {
            self->field_0x154 = 0.0f;
        }
    } else if ((int)self->field_0x94 == 4) {
        if (ok != 0) {
            self->field_0x154 += cf::CfGameManager::updatePadState();
            if (self->field_0x154 < 3.0f) {
                ok = 0;
            } else {
                self->field_0x154 = 3.0f;
            }
        } else {
            self->field_0x154 = 0.0f;
        }
    }
    if (ok != 0 && ((int)self->field_0x94 == 1 || (int)self->field_0x94 == 6)) {
        if ((int)self->field_0x98 == 3) {
            self->field_0x150 = 0.0f;
        } else {
            self->field_0x150 = VecMath_SegmentParam(
                self->mSegStart,
                self->mSegEnd,
                *obj->CfObject_getPosVector());
        }
    }
    return ok;
}


// Forward the +0xB8 caller's (pos, scale) - still live in r4/f1 - straight
// into the +0xB4 slot (CfObject_snapMoveTarget, hidden args), then copy the
// position block at self+0x3C through the CfObjectPoint slot at vtable
// +0x9C (func_80047814). Same argument-forwarding shape as CfObject
// UVF26->UVF19. Forced-name free-function form keeps the Fv linker name
// byte-exact (the hand-built vtable in CfCollSphereImpl.cpp spells it);
// the widened header decl serves call-site codegen only.
extern "C" void copyCollPosition__Q22cf12CfObjectCollFv(cf::CfObjectColl* self, ml::CVec3* pos, float scale) {
    self->CfObject_snapMoveTarget(pos, scale);
    self->CfObject_setMoveTargetVec(&self->mPos);
}

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 4 / state 5.
extern "C" void CollObjSetupVecsState5(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, float val) {
    self->CfObject_setMoveTargetVec(a);
    self->mSegStart = *a;
    self->mSegEnd = *b;
    self->field_0xB8 = val;
    self->field_0x98 = 4;
    self->field_0x94 = 5;
}

// Two-point shape with four extra halfwords: like state 5, plus the +0x154
// timer reset and flag bit 0.
extern "C" void CollObjSetupVecsState6(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b,
                   u16 p4, u16 p5, u16 p6, u16 p7, float val) {
    self->CfObject_setMoveTargetVec(a);
    self->mSegStart = *a;
    self->mSegEnd = *b;
    self->field_0xB8 = val;
    self->field_0x98 = 4;
    self->field_0x94 = 6;
    self->field_0x15A = p5;
    self->field_0x15C = p4;
    self->field_0x15E = p7;
    self->field_0x160 = p6;
    self->field_0x154 = 0.0f;
    self->field_0x158 |= 1;
}

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 5 / state 1.
extern "C" void CollObjSetupVecsState1(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, float val) {
    self->CfObject_setMoveTargetVec(a);
    self->mSegStart = *a;
    self->mSegEnd = *b;
    self->field_0xB8 = val;
    self->field_0x98 = 5;
    self->field_0x94 = 1;
    self->field_0x158 |= 1;
}

// Store the lerp endpoint pair and its two scalars after refreshing through
// vtable slot 0x9C.
extern "C" void CollObjSetupVecPair(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, float f1, float f2) {
    self->CfObject_setMoveTargetVec(a);
    self->mLerpStart = *a;
    self->mLerpEnd = *b;
    self->field_0xD4 = f1;
    self->field_0x148 = f2;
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
void CollObjSetupRotBoxFromAVec(cf::CfObjectColl* self, ml::CVec3* a, const ml::CVec3* ext,
                   float angle) {
    self->mSegStart = *a;
    self->mSegEnd = *a;
    self->field_0xB8 = 0.0f;
    self->CfObject_setMoveTargetVec(a);
    Mtx& m = self->field_0xF0;
    self->field_0xD8 = -ext->x;
    self->field_0xDC = 0.0f;
    self->field_0xE0 = -ext->z;
    self->field_0xE4 = ext->x;
    self->field_0xE8 = ext->y;
    self->field_0xEC = ext->z;
    self->field_0x14C = 0.0f;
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
    self->field_0x98 = 3;
    self->field_0x94 = 1;
    self->field_0x158 |= 1;
}

// Lerp the stored vector pair A'(0xBC)..B'(0xC8) toward B' by the factor at
// +0x150 and write the result through the out pointer.
void CollObjLerpVecPair(ml::CVec3* out, cf::CfObjectColl* self) {
    float s = self->field_0x150;
    ml::CVec3* b = &self->mLerpEnd;
    ml::CVec3* a = &self->mLerpStart;
    ml::CVec3 diff = *b - *a;
    ml::CVec3 step = diff * s;
    out->set(step + *a);
}

// Sum of the coll object's two stored vectors; written as an inlinable
// by-value helper so MWCC materializes the intermediate copy like retail.
static ml::CVec3 CollVecSum(cf::CfObjectColl* self) {
    ml::CVec3 out;
    ml::CVec3::add(out, self->mSegStart, self->mSegEnd);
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
extern "C" void CollObjScaledVecSum(ml::CVec3* out, cf::CfObjectColl* self) {
    if ((int)self->field_0x98 == 3) {
        out->set(*self->CfObject_getPosVector());
    } else {
        out->set(CollVecSum(self) * 0.5f);
    }
}

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 4 / state 0.
extern "C" void CollObjSetupVecsState0(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, float val) {
    self->CfObject_setMoveTargetVec(a);
    self->mSegStart = *a;
    self->mSegEnd = *b;
    self->field_0xB8 = val;
    self->field_0x98 = 4;
    self->field_0x94 = 0;
}

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 4 / state 2.
extern "C" void CollObjSetupVecsState2(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, float val) {
    self->CfObject_setMoveTargetVec(a);
    self->mSegStart = *a;
    self->mSegEnd = *b;
    self->field_0xB8 = val;
    self->field_0x98 = 4;
    self->field_0x94 = 2;
}

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 4 / state 3.
extern "C" void CollObjSetupVecsState3(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, float val) {
    self->CfObject_setMoveTargetVec(a);
    self->mSegStart = *a;
    self->mSegEnd = *b;
    self->field_0xB8 = val;
    self->field_0x98 = 4;
    self->field_0x94 = 3;
}

// Refresh resource via slot 0x9C, negate/expand the extent vector into the
// 0xD8 block, build a Y-rotation matrix at +0xF0 (angle scaled to FIdx space),
// invert it in place, then stamp the state words 0x98=3 / 0x94=5.
void CollObjSetupRotBoxState5(cf::CfObjectColl* self, ml::CVec3* pos, const ml::CVec3* ext, float angle) {
    self->CfObject_setMoveTargetVec(pos);
    Mtx& m = self->field_0xF0;
    ml::CVec3 e;
    e.x = ext->x;
    e.y = ext->y;
    e.z = ext->z;
    self->field_0xD8 = -e.x;
    self->field_0xDC = 0.0f;
    self->field_0xE0 = -e.z;
    self->field_0xE4 = e.x;
    self->field_0xE8 = e.y;
    self->field_0xEC = e.z;
    self->field_0x14C = angle;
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
    self->field_0x98 = 3;
    self->field_0x94 = 5;
}

// Two-point shape: refresh through vtable slot 0x9C, store both endpoints and
// the radius, then stamp shape 4 / state 4.
extern "C" void CollObjSetupVecsState4(cf::CfObjectColl* self, const ml::CVec3* a, const ml::CVec3* b, float val) {
    self->field_0x154 = 0.0f;
    self->CfObject_setMoveTargetVec(a);
    self->mSegStart = *a;
    self->mSegEnd = *b;
    self->field_0xB8 = val;
    self->field_0x98 = 4;
    self->field_0x94 = 4;
}

// Refresh resource via slot 0x9C, negate/expand the extent vector into the
// 0xD8 block, reset the +0x154 timer, build a Y-rotation matrix at +0xF0
// (angle scaled to FIdx space), invert it in place, then stamp 0x98=3 / 0x94=4.
// pos is intentionally non-const: retail relies on potential aliasing with
// the matrix block, which keeps both translation stores alive.
void CollObjSetupRotBoxState4Timed(cf::CfObjectColl* self, ml::CVec3* pos, const ml::CVec3* ext,
                   float angle) {
    self->CfObject_setMoveTargetVec(pos);
    Mtx& m = self->field_0xF0;
    ml::CVec3 e;
    e.x = ext->x;
    e.y = ext->y;
    e.z = ext->z;
    self->field_0xD8 = -e.x;
    self->field_0xDC = 0.0f;
    self->field_0xE0 = -e.z;
    self->field_0xE4 = e.x;
    self->field_0xE8 = e.y;
    self->field_0xEC = e.z;
    self->field_0x14C = angle;
    self->field_0x154 = 0.0f;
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
    self->field_0x98 = 3;
    self->field_0x94 = 4;
}

// Resolve the packed resource id from the (a, b) pair via the shared helper,
// then format the display name from the retail format string.
extern "C" void CollObjSetResIdPairName(cf::CfObjectColl* self, u32 a, u32 b) {
    self->field_0x9C = Tok_Pack08(a, b);
    self->fieldName120.format("%02d%02df", a, b);
}

// Set or clear the indexed FixStr<16> entry in the name array that starts at
// offset 0x120 (each entry is 0x14 bytes: 16-char buffer + length word).
void CollObjSetNameSlot(cf::CfObjectColl* self, const char* name, int index) {
    // Indexed name-table entry (each slot is 0x14 bytes); the 0x120 field
    // offset is left in the store displacements rather than folded into the
    // entry pointer.
    if (name != NULL) {
        (&self->fieldName120)[index].mLength = strlen(name);
        strcpy((&self->fieldName120)[index].mString, name);
    } else {
        (&self->fieldName120)[index].mString[0] = '\0';
        (&self->fieldName120)[index].mLength = 0;
    }
}

// Resolve the resource id for the given path, then format its display name
// into the embedded FixStr<16> using the suffix of the retail format string.
extern "C" void CollObjSetResIdPathName(cf::CfObjectColl* self, const char* name) {
    self->field_0x9C = Tok_ParseFile(name);
    self->fieldName120.format("%s", name);
}

void CollObjPackResIdWords(void* self, unsigned long a, unsigned long b) {
    ((cf::CfObjectColl*)self)->field_0x9C = (a << 16) + b;
}

extern "C" void CtrlRemote_SetSharedBit(u32 destination, u32 value);
void CollObjSetResIdReady(void* self, u32 value) {
    unsigned long v = ((cf::CfObjectColl*)self)->field_0x9C;
    CtrlRemote_SetSharedBit((v >> 16) + 0x20c8, value);
}

// Sign test on a call through the u16 index at +0x9C (offset 0x20C8 table).
#include "kyoshin/cf/CtrlRemoteApi.hpp"
bool CollObjTestResIdReady(void* self) {
    return CtrlRemote_TouchBitByArg((((cf::CfObjectColl*)self)->field_0x9C >> 16) + 0x20C8) != 0;
}

extern "C" void CollObjStoreResIdRaw(void* self, u32 val) { ((cf::CfObjectColl*)self)->field_0x9C = val; }

// The base CfObject stubs below are real members of cf::CfObject, declared in
// CfObject.hpp in retail vtable order. Their linker names are unchanged.

float cf::CfObject::CfObject_getProgressHigh() { return 1.0f; }

void cf::CfObject::CfObject_setProgressHigh(float value) {}

float cf::CfObject::CfObject_getProgressLow() { return 0.0f; }

void cf::CfObject::CfObject_syncModelRate(float value) {}

u32 cf::CfObject::CfObject_isVisibleFlag() { return 0; }

// Set/clear bit 22 of the shared flag word at +0x68.
void cf::CfObject::CfObject_setVisibleFlag(int flag) {
    if (flag != 0) {
        mFlags68 |= 0x00400000;
    } else {
        mFlags68 &= ~0x00400000;
    }
}

// Set/clear bit 25 of the shared flag word at +0x68.
void cf::CfObject::CfObject_setMoveReadyFlag(int flag) {
    if (flag != 0) {
        mFlags68 |= 0x02000000;
    } else {
        mFlags68 &= ~0x02000000;
    }
}

u32 cf::CfObject::CfObject_getSlotBits(u32 arg) { return 0; }

void cf::CfObject::CfObject_setAnimSlotEntry(u32 a, u32 b) {}

float cf::CfObject::CfObject_getMoveFactor() { return 0.0f; }

void cf::CfObject::CfObject_setMoveScale(float value) {}

void cf::CfObject::CfObject_setMoveValue(float value) {}

int cf::CfObject::CfObject_getNpcTargetAction() { return -1; }

void cf::CfObject::CfObject_rearmAnimSlot(u32 value, u32 index) {}

int cf::CfObject::CfObject_armAnimSlot1(u32 id, u32 tag) { return 0; }

int cf::CfObject::CfObject_armAnimSlot1N(u32 id, u32 nameIdx) { return 0; }

int cf::CfObject::CfObject_UnkVirtualFunc44() { return 0; }

int cf::CfObject::CfObject_armAnimSlot0(u32 id, u32 tag) { return 0; }

int cf::CfObject::CfObject_armAnimSlot0N(u32 id, u32 nameIdx) { return 0; }

int cf::CfObject::CfObject_UnkVirtualFunc41() { return 0; }

int cf::CfObject::CfObject_clearAnimEntry(u32 arg) { return 0; }

int cf::CfObject::CfObject_resetAnimSlots(u32 arg) { return 0; }

float cf::CfObject::CfObject_getObjScale() { return mFloat60; }

void cf::CfObject::CfObject_setObjScale(float value) { mFloat60 = value; }

void* cf::CfObject::CfObject_getField48() { return &mRot.x; }

void* cf::CfObject::CfObject_getPosTriple() { return &mPos; }

// Retail Fv spelling: the three floats arrive in f1..f3 and are stored to
// +0x3C/0x40/0x44 in that order. Kept as the counted Fv stub until the retail
// symbol can be renamed to the real (float, float, float) signature.
// Retail stores x, z, y in that order.
extern "C" void CfObject_setPosXYZ__Q22cf8CfObjectFv(cf::CfObject* self, float a, float b, float c) {
    self->mPos.x = a;
    self->mPos.z = c;
    self->mPos.y = b;
}


int cf::CfObject::CfObject_checkTargetState() { return 1; }

float cf::CfObject::CfObject_readRefreshValue() { return 0.0f; }

void cf::CfObject::CfObject_pushRefreshExtra(float value) {}

float cf::CfObject::CfObject_getMoveSpeedRate() { return 0.0f; }

void cf::CfObject::CfObject_pushRefreshValue(float value) {}

int cf::CfObject::CfObject_queryTargetState() { return 1; }

void cf::CfObject::CfObject_refreshSubB0() {}

int cf::CfObject::CfObject_notifyMemberRemoved() {
    return field_0x6C & 1;
}

void cf::CfObject::CfObject_forwardSubObject() {
    this->CfObject_isMoveActiveNow();
}

void cf::CfObject::CfObject_updateMoveRate() {}

int cf::CfObjectPoint::isCollEnabled() {
    return (mFlags68 >> 20) & 1;
}

void* CollObjHasFlag64Bit5(void* param_1) {
    if (param_1 != NULL && (((cf::CfObject*)param_1)->unk64 & 0x20)) {
        return param_1;
    }
    return NULL;
}

// Forward the position refresh through the Point slot at vtable +0x9C.
// Retail keeps the Fv linker name even though the forwarded param is r4.
extern "C" void syncCollVectors__Q22cf12CfObjectCollFv(cf::CfObjectColl* self, void* param) {
    self->CfObject_setMoveTargetVec((const ml::CVec3*)param);
}
