#pragma once

#include <types.h>
#include <monolib/coli/coli_types.hpp>
#include <monolib/coli/CColiNode.hpp>
#include <nw4r/math.h>
#include <revolution/mtx/mtx.h>

using ml::coli::CColiObject;
using nw4r::math::VEC3;
using nw4r::math::_VEC3;

// Shared declarations of the four collision units that retail links back to
// back (JP .text 0x804A6C60-0x804B2578; each unit has its own .sdata2 pool):
//   code_804A6C60  transform builders + sColiXformDispatch
//   code_804A7878  ColiInit* constructors, sweep/test handlers, sColiSweepDispatch,
//                  the sColi* registration globals and CColiProc::Update
//   code_804B06FC  AABB leaf helpers
//   code_804B0924  collision nodes / move resolution, CColiObjCall and its
//                  static instance sColiObjCall

/**
 * Collision object - layout recovered incrementally from retail access
 * patterns in this TU; unknown regions are kept as padding. field_0x00 is
 * the AABB corner pair + axis helpers; it is also read as u32 byte offsets
 * (ColiRegisterSubObjects) and as a partner-object pointer (TestSphereOverlap).
 * 0x04/0x08 are a kind/valid word pair (ColiSetAxisBlockInverse, ColiCheckStateGate);
 * 0x60/0x64 are scalars (ColiInitScaledSpec); 0x310/0x314 tail fields.
 */
class CColiProc;

// Transformed partner shape reached through CColiObject::field_0x00: the
// local->world matrix at +0x04 (group members map hits through it), its
// inverse at +0x34 and the ray scalar at +0x64 (ClipPartnerBox).
struct CColiXformPartner {
    u32 field_0x00;   // 0x00
    Mtx field_0x04;   // 0x04..0x33 local->world
    Mtx field_0x34;   // 0x34..0x63 world->local
    f32 field_0x64;   // 0x64
};

struct CColiObject {
    union {
        _VEC3 field_0x00[4];   // 0x00..0x2f corner pair + axes
        CColiXformPartner* field_0x00_xfrm; // 0x00 transformed partner shape
        struct {
            CColiObject* field_0x00_obj; // 0x00 partner-object pointer
            u32 field_0x04;              // 0x04 kind/valid word
            u32 field_0x08;              // 0x08
            u8 _0c[4];                   // 0x0c
            union {
                u32 field_0x10;          // 0x10 sub-object byte offset
                f32 field_0x10_f;        // 0x10 radius view (TestSphereOverlap)
            };
            u8 _14[4];                   // 0x14
            u32 field_0x18;              // 0x18
            u8 _1c[4];                   // 0x1c
            u32 field_0x20;              // 0x20
            u8 _24[4];                   // 0x24
            u32 field_0x28;              // 0x28
        };
    };
    union {
        _VEC3 field_0x30;     // 0x30..0x3b vector copied raw (lwz/stw)
        struct {
            u32 field_0x30_off;          // 0x30
            u8 _34[4];                   // 0x34
            u32 field_0x38;              // 0x38
        };
    };
    union {
        u8 field_0x3c[8];     // 0x3c..0x43
        struct {
            union {
                f32 field_0x3c_f;      // 0x3c (lfs view)
                u32 field_0x3c_u;      // 0x3c (stw view)
                CColiProc* field_0x3c_p;   // 0x3c contact proc (the embedded +0x04 one or the caller's)
            };
            union {
                u32 field_0x40;        // 0x40 (lwz/stw view)
                u8 field_0x40_b;       // 0x40 (lbz view)
            };
        };
    };
    VEC3 field_0x44;          // 0x44
    VEC3 field_0x50;          // 0x50
    union {
        u8 _5c[0x150 - 0x5c]; struct { u8 _5c_pad[0x10]; Mtx field_0x6c; }; // 0x5c..0x14f
        struct {
            f32 field_0x5c;            // 0x5c radius / scalar
            f32 field_0x60;            // 0x60 (ColiInitScaledSpec: sdata2 const * f2)
            f32 field_0x64;            // 0x64 (ColiInitScaledSpec: f3)
            VEC3 field_0x68;           // 0x68..0x73 segment diff (y forced to 0)
            VEC3 field_0x74;           // 0x74..0x7f (SweepBoxContact / SweepSphereBound gate point)
            u32 field_0x80;            // 0x80 (SweepTriangle hit counter)
            s32 field_0x84;            // 0x84 saved point-list count (ResolveContacts)
            s32 field_0x88;            // 0x88 saved sweep-point count (ResolveContacts)
            u32 field_0x8c;            // 0x8c
            union {
                _VEC3 field_0x90[16];   // 0x90..0x14f transformed point list
                struct {
                    _VEC3 field_0x90a[2];   // 0x90..0xa7
                    u32 field_0xa8;        // 0xa8 behaviour flags
                    u8 _ac[0xb0 - 0xac];   // 0xac..0xaf
                    _VEC3 field_0xb0[13];  // 0xb0..0x14b
                    f32 field_0x14c;       // 0x14c..0x14f
                };
            };
        };
    };
    VEC3 field_0x150[16];     // 0x150..0x20f transformed normal list
    s32 field_0x210;          // 0x210
    VEC3 field_0x214[16];     // 0x214..0x2d3 transformed point list
    s32 field_0x2d4;          // 0x2d4
    f32 field_0x2d8[3];       // 0x2d8 per-kind radius bounds (ColiTraverseRecordRadius)
    f32 field_0x2e4[3];       // 0x2e4 (ProcessBoxTree transformed partner point)
    f32 field_0x2f0[3];       // 0x2f0 per-kind lower distance bounds (ColiTraverseRecordTree)
    f32 field_0x2fc[3];       // 0x2fc per-kind upper distance bounds (ColiTraverseRecordTree)
    f32 field_0x308;          // 0x308 horizontal squared distance
    f32 field_0x30c;          // 0x30c (SweepTriangle sweep distance gate)
    f32 field_0x310;          // 0x310
    u32 field_0x314;          // 0x314

    int SweepSphereClip(const _VEC3* vec, f32 x, f32 y);
    int SweepCylinderPair(const _VEC3* vec, f32 x, f32 y);
    int SweepBoxContact(const VEC3* extents, const Mtx m1, const Mtx m2);
    int BoxSweepClassify(const VEC3* extents, const Mtx m1, const Mtx m2);
    int SweepVecToPoint(const VEC3* v, f32 f1, f32 f2);
    int SweepSphereBound(const VEC3* base, f32 r, f32 h);
    int SweepSphereColumn(const _VEC3* vec, f32 x, f32 y);
    int FrameSweepClassify(const _VEC3* a, const _VEC3* b, const _VEC3* c);
    int FrameSweepClip(const _VEC3* a, const _VEC3* b, const _VEC3* c);
    int SweepSegmentAabb(const _VEC3* ext, const Mtx b, const Mtx c);
    bool TestPointColumn(const VEC3* other, f32 a, f32 b);
    int TestPointInBoxHalf(const VEC3* half, const Mtx m, const VEC3* boxA, const VEC3* boxB);

    int SweepPointBox(const f32* a, const VEC3* b, const Mtx m, f32 f);
    void SweepTriangle(u16 id);
    void VisitGroupMember(u16 id);
    int CastSegmentSphere(const _VEC3* a, const _VEC3* b);
    int CastRayAabb(const f32* a, const Mtx b, const Mtx c);

    // Handler type of the sColiSweepDispatch table (code_804A7878).
    typedef int (CColiObject::*SweepFn)();

    int SweepSphere();
    int SweepSphereSegment();
    int SweepSegmentSphere();
    int ClassifyXfrmRadius();
    int ResolveContacts();
    int SweepSphereCylinder();
    int SweepPointPair();
    int SweepClipSegment();
    int TestSegmentCapsule();
    int SweepCylinderClip();
    int SweepCapsulePair();
    int ClipPartnerBox();
    int ProcessBoxTree();
    int TestSphereContains();
    int TestCylinderContains();
    int TestCapsule();
    int TestPointInXfrmBox();
    int ReturnZeroStub();
    int TestSphereOverlap();
    int TestCappedSphere();
    int TestSpherePointPair();
    int TestPartnerRows();
    int TestSphereCone();
    int TestCappedCone();
    int TestDualPointCone();
    int TestPartnerCone();
    int ClipCentreRadius();
    int ClipClampedSegment();
    int ClipDualSegment();
    int ClipSampledRows();
    int ClipContactPoint(const VEC3* v, f32 f);
};

// (memberized: ColiProc_IsTargetFlagged -> CColiProc::IsTargetFlagged; declaration moved into class CColiProc)
// (memberized: ColiProc_TestBit18State -> CColiProc::TestBit18State; declaration moved into class CColiProc)
CColiObject* ColiInitFlatSegment(CColiObject* self, const VEC3* a,
                                      const VEC3* b, f32 f);

// Partner-sample helper (sibling of ColiInitPointSpec / ColiInitPointScalar14): run the
// embedded CColiProc base ctor at +0x04, copy the 3-word segment point into
// the +0x44 slot, seed the +0x5c scalar and clear the state fields. The
// +0x3c partner slot points at the caller-supplied index or at the embedded
// proc itself. The unit's -inline noauto policy keeps retail's `bl` here.
// C-linkage forward decl so the definition emits the unmangled retail name
// (retail callers, including the sibling coli unit, link it as extern "C").
extern "C" CColiObject* ColiInitPointRadius(CColiObject* out, const VEC3* in, f32 d, CColiProc* proc);
extern "C" CColiObject* ColiInitSegment(CColiObject* self, const VEC3* a, const VEC3* b, CColiProc* proc);

// 3-word sub-object spec copied raw into the +0x44 point.
struct CColiSubSpec804A7878 {
    u32 field_0x00;   // +0x00
    u32 field_0x04;   // +0x04
    u32 field_0x08;   // +0x08
};

// CColiObject constructor: run the embedded CColiProc base ctor at +0x04,
// copy the 3-word sub-spec into the +0x44 point, seed the +0x40 behaviour
// flags (= 0xf) and clear +0x8c/+0x314; the +0x3c partner slot points at
// the caller-supplied parent object or at the embedded proc itself.
// C-linkage forward decl so the definition emits the unmangled retail name;
// -inline noauto keeps retail callers (ColiQuerySpecDispatch) emitting a real `bl`.
extern "C" CColiObject* ColiInitPointSpec(CColiObject* self,
                                       const VEC3* point,
                                       CColiProc* proc);

// CColiObject initialiser: run the embedded CColiProc base ctor at +0x04,
// copy the 3-word vector into the +0x44 point, then seed the +0x5c scalar,
// the +0x40 sub-object offset (= 0x14) and the cleared state fields.
// C-linkage so callers emit the unmangled retail symbol (bl ColiInitPointScalar14).
// -inline noauto: retail callers (ColiCheckMoveGate) call via `bl`.
extern "C" CColiObject* ColiInitPointScalar14(CColiObject* self, const VEC3* v, f32 f);



// Box-sweep contact helpers (target SweepBoxContact; sibling BoxSweepClassify).


// Cross-TU entry points (defined in the sibling coli units).
CColiObject* ColiInitAngleSpec(CColiObject* self, const CColiSubSpec804A7878* spec, double f1, double f2, u32 idx);
CColiObject* ColiInitScaledSpec(CColiObject* self, const CColiSubSpec804A7878* spec, f32 f1, f32 f2, f32 f3);
void ColiMoveAabbThreshold(f32* self, const f32* v);
