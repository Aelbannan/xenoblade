#pragma once

#include <types.h>
#include <monolib/coli/coli_types.hpp>
#include <monolib/coli/CColiNode.hpp>
#include <monolib/coli/CColiProc.hpp>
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
struct CColiRec16;

// Partner shape records (code_804B2FF0.hpp) reached through CColiObject::field_0x00.
struct CColiSphereOb;
struct CColiEllipsoidOb;
struct CColiCapsuleNode;
struct CColiXformShape;
struct CColiMtxNode;

// Collision query object: a shape (kind at +0x40, points at +0x44/+0x50,
// scalars from +0x5c) swept/tested against the node tree. Hits are reported
// through the proc at +0x3c: the caller's, or the embedded default mProc.
// The constructors (code_804A7878) build mProc first, then the shape; the
// unit's -inline noauto policy keeps retail's `bl` at every construction.
struct CColiObject {
    union {
        CColiObject* field_0x00_obj;        // 0x00 partner-object pointer
        // Partner shape record, by dispatch column (ColiSpecDispatchClass):
        CColiSphereOb* field_0x00_sphere;      // 0x00 column 0
        CColiEllipsoidOb* field_0x00_ellip;    // 0x00 column 1
        CColiCapsuleNode* field_0x00_capsule;  // 0x00 column 2
        CColiXformShape* field_0x00_xfrm;      // 0x00 column 3
        CColiMtxNode* field_0x00_mtxnode;      // 0x00 column 4 (node tree)
    };
    CColiProc mProc;          // 0x04 default contact proc
    union {
        u8 field_0x3c[8];     // 0x3c..0x43
        struct {
            CColiProc* field_0x3c_p;   // 0x3c contact proc (the embedded +0x04 one or the caller's)
            u32 field_0x40;            // 0x40 shape kind
        };
    };
    ml::CVec3 field_0x44;     // 0x44 first point
    ml::CVec3 field_0x50;     // 0x50 second point
    union {
        u8 _5c[0x150 - 0x5c]; struct { u8 _5c_pad[0x10]; Mtx field_0x6c; }; // 0x5c..0x14f
        struct {
            f32 field_0x5c;            // 0x5c radius / scalar
            f32 field_0x60;            // 0x60 (ColiInitScaledSpec: 0.5f * coneAngle)
            f32 field_0x64;            // 0x64 (ColiInitScaledSpec: coneYaw)
            ml::CVec3 field_0x68;      // 0x68..0x73 segment diff (y forced to 0)
            ml::CVec3 field_0x74;           // 0x74..0x7f (SweepBoxContact / SweepSphereBound gate point)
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
    ml::CVec3 field_0x2d8;     // 0x2d8 per-kind radius bounds (ColiTraverseRecordRadius)
    ml::CVec3 field_0x2e4;     // 0x2e4 (ProcessBoxTree transformed partner point)
    ml::CVec3 field_0x2f0;     // 0x2f0 per-kind lower distance bounds (ColiTraverseRecordTree)
    ml::CVec3 field_0x2fc;     // 0x2fc per-kind upper distance bounds (ColiTraverseRecordTree)
    f32 field_0x308;          // 0x308 horizontal squared distance
    f32 field_0x30c;          // 0x30c (SweepTriangle sweep distance gate)
    f32 field_0x310;          // 0x310
    u32 field_0x314;          // 0x314

    // Shape constructors, one per kind (+0x40).
    CColiObject(const VEC3* in, f32 radius, CColiProc* proc);           // kind 0x00
    CColiObject(const VEC3* spec, f32 radius, f32 height,
                CColiProc* proc = NULL);                                 // kind 0x05
    CColiObject(const VEC3* a, const VEC3* b, CColiProc* proc);         // kind 0x0a
    CColiObject(const VEC3* point, CColiProc* proc = NULL);             // kind 0x0f
    CColiObject(const VEC3* v, f32 f);                                  // kind 0x14
    CColiObject(const VEC3* spec, f32 radius, f32 coneAngle, f32 coneYaw); // kind 0x19
    CColiObject(const VEC3* a, const VEC3* b, f32 f);                   // kind 0x1e

    // Route hits to `proc`, or to the embedded default proc when none is given.
    void SetProc(CColiProc* proc) {
        if (proc != 0) {
            field_0x3c_p = proc;
        } else {
            field_0x3c_p = &mProc;
        }
    }

    // Spec registration and dispatch (code_804A7878): publish the spec
    // table's sub-object arrays, link a sweep record, pick the partner
    // column and run the sColiSweepDispatch handler for it.
    void RegisterSubObjects(const CColiProcTarget* spec);
    void LinkSweepRecord(u32 cls, CColiEntry* entry);
    void SetDispatchIndex(u32 val);
    void TranslatePoints(const VEC3* v);
    int DispatchByIndex(u8* shape);

    // Recursive record-tree walks used by ResolveContacts / ProcessBoxTree.
    void TraverseRecordRadius(CColiRec16* rec);
    void TraverseRecordTree(CColiRec16* rec);
    inline void VisitUnseenMembers(int count, const u16* ids);
    inline void SweepUnseenTriangles(int count, const u16* ids);
    inline bool TestPointCone(const VEC3* p, f32 r);
    inline bool TestPointRadius(const VEC3* p, f32 r);

    int SweepSphereClip(const _VEC3* vec, f32 x, f32 y);
    int SweepCylinderPair(const _VEC3* vec, f32 x, f32 y);
    int SweepBoxContact(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);
    int BoxSweepClassify(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);
    int SweepVecToPoint(const VEC3* v, f32 extentX, f32 extentY);
    int SweepSphereBound(const VEC3* base, f32 r, f32 h);
    int SweepSphereColumn(const _VEC3* vec, f32 x, f32 y);
    int FrameSweepClassify(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);
    int FrameSweepClip(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);
    int SweepSegmentAabb(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);
    bool TestPointColumn(const VEC3* other, f32 a, f32 b);
    int TestPointInBoxHalf(const VEC3* half, const Mtx m, const VEC3* boxA, const VEC3* boxB);

    int SweepPointBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal, f32 f);
    void SweepTriangle(u16 id);
    void VisitGroupMember(u16 id);
    int CastSegmentSphere(const _VEC3* a, const _VEC3* b);
    int CastRayAabb(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);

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
// (CColiObject shape constructors: see the class; former ColiInit* free functions.)
void ColiMoveAabbThreshold(f32* aabb, const f32* v);
