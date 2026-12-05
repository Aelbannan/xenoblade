// Translation unit: monolib/src/coli/code_804A7878


#include <harness_catalog.h>
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include <cstring>
#include <new>
#include <monolib/coli/code_804A6C60.hpp>
#include <monolib/coli/CColiProc.hpp> // CColiProc/CColiObjCall/CColiWork hierarchy
#include <monolib/lod/CLODCacheManagerS.hpp>
#include <monolib/math/CVec3.hpp>
#include <monolib/util/MemManager.hpp>
#include <nw4r/math.h>
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/vec.h>



int ColiSweepSegmentSphere(CColiObject* self);

int ColiClassifyXfrmRadius(CColiObject* self);

int ColiResolveContacts(CColiObject* self);

int ColiSweepSphereCylinder(CColiObject* self);

bool ColiTestSegmentCapsule(CColiObject* self);

int ColiSweepCapsulePair(CColiObject* self);

bool ColiTestSphereContains(CColiObject* self);

bool ColiTestCylinderContains(CColiObject* self);

bool ColiTestCapsule(CColiObject* self);

bool ColiTestPointInXfrmBox(CColiObject* self);

bool ColiTestSphereOverlap(CColiObject* self);

bool ColiTestCappedSphere(CColiObject* self);

bool ColiTestSpherePointPair(CColiObject* self);

bool ColiTestPartnerRows(CColiObject* self);

bool ColiTestSphereCone(CColiObject* self);

bool ColiTestCappedCone(CColiObject* self);

bool ColiTestDualPointCone(CColiObject* self);

bool ColiTestPartnerCone(CColiObject* self);

void ColiClipClampedSegment(CColiObject* self);

int ColiClipDualSegment(CColiObject* self);

void ColiClipSampledRows(struct CColiContactObj* self);

int ColiClipContactPoint(struct CColiContactObj* self, const VEC3* v, f32 f);

int ColiReturnZeroStub(CColiObject* self);

int ColiSweepSphere(CColiObject* self);

int ColiSweepSphereSegment(CColiObject* self);

int ColiSweepPointPair(CColiObject* self);

int ColiSweepClipSegment(CColiObject* self);

int ColiSweepCylinderClip(CColiObject* self);

int ColiClipPartnerBox(CColiObject* self);

int ColiProcessBoxTree(CColiObject* self);

int ColiClipCentreRadius(CColiObject* self);

// Embedded CColiProc sub-object at +0x04 of the objects the ColiInit*Spec
// helpers fill in. Those helpers construct it in place; MWCC's placement-new
// expansion adds a null guard retail does not have (see MWCC_PATTERNS "Guard
// on a provably-nonnull member address"), so the ctor is called through its
// own symbol, as the sibling __dt__/__ct__ call sites do.
extern "C" void __ct__9CColiProcFv(CColiProc* self);

// nw4r FSqrt assert strings (retail .data, shared with other TUs).
extern const char lbl_eu_80526324[];
extern const char lbl_eu_80526300[];

// Sweep-control record for ColiProcessBoxTree: the +0x00 record count re-bases
// the 0x14-stride array (sColiCurrentTriangle), +0x04 is the top record index
// and +0x08 the member count sizing the visited-bitset memset.
struct CColiSweepCtrl {
    u32 field_0x00;   // +0x00 record count
    u32 field_0x04;   // +0x04 top record index
    u32 field_0x08;   // +0x08 member count
};

// Name word written into the proc object's +0x08 slot at the start of the
// sweep/contact helpers (ColiSweepBoxContact / ColiSweepSphereBound):
// .sdata {"base", 0}; the string is the first entry of this unit's .sdata2.
u32 sColiBaseName[2] = { (u32)"base", 0 };

// Visited-id bitset shared by the sweep/recursion helpers: each id marks
// the sub-object as already processed (ColiTraverseRecordTree / ColiTraverseRecordRadius).
u32 sColiVisitedIds[0x100 / 4];

// Registered-collision globals written by ColiRegisterSubObjects /
// ColiLinkSweepRecord / ColiSetDispatchIndex: the current collision object
// plus its sub-objects.
ml::coli::CColiObject* sColiVertices;
ml::coli::CColiObject* sColiPartnerVertices;
ml::coli::CColiObject* sColiDirections;
ml::coli::CColiObject* sColiQuads;
ml::coli::CColiObject* sColiTrianglesBase;
ml::coli::CColiObject* sColiCurrentTriangle;
ml::coli::CColiObject* sColiExtraVertices;
ml::coli::CColiObject* sColiRecords;
ml::coli::CColiObject* sColiCurrentObject;
CColiSweepCtrl* sColiSweepControl;
u32 sColiDispatchIndex[2];

static inline f32 clamp01(f32 value) {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

int ColiSweepPointBox(CColiObject* self, const f32* a, const VEC3* b,
                             const Mtx m, f32 f);

// u32 view of a CColiObject used by the ColiInitPointSpec constructor: the
// sub-spec words are copied raw (lwz/stw) into the +0x44 point and the
// +0x40/+0x8c/+0x314 fields are seeded as integers.
struct CColiCtor804A7878 {
    u8 _00[0x04];
    u32 field_0x04;            // +0x04 embedded CColiProc base
    u8 _08[0x3c - 0x08];       // +0x08 .. +0x3b
    CColiObject* field_0x3c;   // +0x3c partner / self slot
    u32 field_0x40;            // +0x40 behaviour flags
    u32 field_0x44;            // +0x44 point (raw u32 copy)
    u32 field_0x48;            // +0x48
    u32 field_0x4c;            // +0x4c
    u8 _50[0x5c - 0x50];       // +0x50 .. +0x5b
    f32 field_0x5c;            // +0x5c scalar (ColiInitPointRadius radius)
    f32 field_0x60;            // +0x60 (ColiInitScaledSpec: sdata2 const * f2)
    f32 field_0x64;            // +0x64 (ColiInitScaledSpec: f3)
    u8 _68[0x8c - 0x68];       // +0x68 .. +0x8b
    u32 field_0x8c;            // +0x8c
    u8 _90[0x210 - 0x90];      // +0x90 .. +0x20f
    u32 field_0x210;           // +0x210
    u8 _214[0x2d4 - 0x214];    // +0x214 .. +0x2d3
    u32 field_0x2d4;           // +0x2d4
    u8 _2d8[0x314 - 0x2d8];    // +0x2d8 .. +0x313
    u32 field_0x314;           // +0x314
};

// Link a sweep record: sum the shared object pointer with the offset at
// p+4 into the sweep-control member-count, update the +0x8C flag from bit 1
// of the u16 at p+2, and park the new node (p+16) plus the value into the
// shared sweep-control globals.
// Sweep-link record lens for ColiLinkSweepRecord: flag halfword at +0x02,
// offset word at +0x04, embedded node at +0x10 (address taken).
struct CColiSweepLinkView {
    u8 _00[2];             // 0x00..0x01
    u16 flag02;            // 0x02
    u32 off04;             // 0x04..0x07
    u8 _08[8];             // 0x08..0x0F
    CColiSweepCtrl node10; // 0x10 embedded node
};

// Object handed to the collision dispatch handlers: ColiDispatchByIndex stores the
// caller parameter into field_0x00 and dispatches through the ptmf table at
// sColiSweepDispatch selected by (field_0x40 + sColiDispatchIndex).
struct CColiDispatchObj {
    u32 field_0x00;        // +0x00
    u8 _04[0x40 - 0x04];   // +0x04 .. +0x40
    u32 field_0x40;        // +0x40 dispatch index
};

// Member-function-pointer dispatch table (12-byte ptmf stride, 0x1A8 bytes).
// Each entry is invoked with the dispatch object as `this` and no arguments;
// MWCC lowers the member-fn-pointer call to __ptmf_scall.
typedef void (CColiDispatchObj::*CColiDispatchFn)();

extern "C" u32 sColiSweepDispatch[0x6A] = { 0x00000000, 0xFFFFFFFF, (u32)&ColiSweepSphere, 0x00000000, 0xFFFFFFFF, (u32)&ColiSweepSphereSegment, 0x00000000, 0xFFFFFFFF, (u32)&ColiSweepSegmentSphere, 0x00000000, 0xFFFFFFFF, (u32)&ColiClassifyXfrmRadius, 0x00000000, 0xFFFFFFFF, (u32)&ColiResolveContacts, 0x00000000, 0xFFFFFFFF, (u32)&ColiSweepSphereCylinder, 0x00000000, 0xFFFFFFFF, (u32)&ColiSweepPointPair, 0x00000000, 0xFFFFFFFF, (u32)&ColiSweepClipSegment, 0x00000000, 0xFFFFFFFF, (u32)&ColiClassifyXfrmRadius, 0x00000000, 0xFFFFFFFF, (u32)&ColiResolveContacts, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestSegmentCapsule, 0x00000000, 0xFFFFFFFF, (u32)&ColiSweepCylinderClip, 0x00000000, 0xFFFFFFFF, (u32)&ColiSweepCapsulePair, 0x00000000, 0xFFFFFFFF, (u32)&ColiClipPartnerBox, 0x00000000, 0xFFFFFFFF, (u32)&ColiProcessBoxTree, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestSphereContains, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestCylinderContains, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestCapsule, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestPointInXfrmBox, 0x00000000, 0xFFFFFFFF, (u32)&ColiReturnZeroStub, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestSphereOverlap, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestCappedSphere, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestSpherePointPair, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestPartnerRows, 0x00000000, 0xFFFFFFFF, (u32)&ColiReturnZeroStub, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestSphereCone, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestCappedCone, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestDualPointCone, 0x00000000, 0xFFFFFFFF, (u32)&ColiTestPartnerCone, 0x00000000, 0xFFFFFFFF, (u32)&ColiReturnZeroStub, 0x00000000, 0xFFFFFFFF, (u32)&ColiClipCentreRadius, 0x00000000, 0xFFFFFFFF, (u32)&ColiClipClampedSegment, 0x00000000, 0xFFFFFFFF, (u32)&ColiClipDualSegment, 0x00000000, 0xFFFFFFFF, (u32)&ColiClipSampledRows, 0x00000000, 0xFFFFFFFF, (u32)&ColiReturnZeroStub, 0x00000000 };

// Sphere test with contact write-back (defined at the end of the file).
int ColiSweepSphere(CColiObject* self);

// Object reached through CColiObject::field_0x3c (the proc): the computed
// contact point at +0x0c, the contact normal at +0x18 and the vtable in
// slot 0. Vtable slot 2 is the contact callback invoked with the +0x314
// argument after the normal is written.
struct CColiObj3C;

struct CColiVtbl3C {
    void (*field_0x00)(CColiObj3C* self);           // vtable slot 0
    void (*field_0x04)(CColiObj3C* self);           // vtable slot 1
    void (*field_0x08)(CColiObj3C* self, u32 arg);  // vtable slot 2
};

struct CColiObj3C {
    CColiVtbl3C* vtbl;      // +0x00 vtable pointer
    u32 field_0x04;         // +0x04
    u32 field_0x08;         // +0x08 (seeded by the sweep helpers)
    ml::CVec3 field_0x0c;   // +0x0c contact point
    ml::CVec3 field_0x18;   // +0x18 contact normal
    ml::CVec3 field_0x24;   // +0x24 normal scaled by the penetration
};

// Partner cylinder geometry reached through CColiObject::field_0x00: the
// centre point at +0x04, the radius at +0x10 and the y-extent bounds at
// +0x14 (upper) / +0x18 (lower). ColiClipClampedSegment uses the +0x14/+0x18 values
// as y-offsets added to the centre instead.
struct CColiCylinder804ABA68 {
    u8 _00[0x04];
    VEC3 field_0x04;   // +0x04 centre
    f32 field_0x10;    // +0x10 radius
    f32 field_0x14;    // +0x14 y upper bound / offset
    f32 field_0x18;    // +0x18 y lower bound / offset
    u8 _1c[0x28 - 0x1c];   // +0x1c .. +0x27
    f32 field_0x28;    // +0x28 scalar (ColiTestSpherePointPair radius term)
};

// Segment-sphere test with contact write-back (defined at the end of the file).
int ColiSweepSegmentSphere(CColiObject* self);

// Partner transform view used by ColiClassifyXfrmRadius / ColiTestPointInXfrmBox: the +0x34
// matrix maps self's point into the local frame, +0x64/+0x68/+0x6c are the
// half-extents, +0x04 the partner point.
struct CColiXfrm804ABBF4 {
    u8 _00[0x04];        // +0x00
    VEC3 field_0x04;     // +0x04..+0x0f partner point (ColiClassifyXfrmRadius arg)
    u8 _10[0x34 - 0x10]; // +0x10..+0x33
    Mtx field_0x34;      // +0x34..+0x63 transform
    f32 field_0x64;      // +0x64 half-extent x
    f32 field_0x68;      // +0x68 half-extent y
    f32 field_0x6c;      // +0x6c half-extent z
};

// 16-byte collision registration record (definition just below).
struct CColiRec16;

// Sibling sweep helpers invoked from ColiResolveContacts (definitions below).
void ColiSweepTriangle(CColiObject* self, u16 id);

void ColiTraverseRecordRadius(CColiObject* self, CColiRec16* obj);

// 16-byte collision registration record: two sub-object ids, a point and a
// radius, plus the kind (+0x0c; 3 = group of sub-objects) and the group
// member count (+0x0e). Records live in a stride-16 array behind the
// sColiRecords pointer; a group's member ids are u16s in the byte-offset
// array behind sColiCurrentObject.
struct CColiRec16 {
    union {
        u32 field_0x00_off;   // +0x00 byte offset (group path)
        struct {
            u16 field_0x00;   // +0x00 sub-object id A
            u16 field_0x02;   // +0x02 sub-object id B
        };
    };
    f32 field_0x04;           // +0x04 point y
    f32 field_0x08;           // +0x08 radius
    u16 field_0x0c;           // +0x0c kind (3 = group)
    u16 field_0x0e;           // +0x0e group member count
};

// Delegates to the segment-sphere contact test, describing the partner
// object's sphere from its centre (+4) and band/radius (+16) fields.
// Segment-sphere contact test (defined at the end of the file).
extern "C" int ColiCastSegmentSphere(CColiObject* self, const _VEC3* a, const _VEC3* b);

// Point-pair partner lens for ColiSweepPointPair: segment endpoints at +0x04/+0x10.
struct CColiPointPairView {
    u8 _00[4];      // 0x00..0x03
    _VEC3 point04;  // 0x04..0x0F
    _VEC3 point10;  // 0x10..0x1B
};

// Two-point clip sweep with contact write-back (defined at the end of the file).
int ColiSweepClipSegment(CColiObject* self);

// Partner geometry for ColiTestSegmentCapsule: centre at +0x04 and radius at +0x10
// (subset of the CColiCylinder804ABA68 fields used here).
struct CColiCyl804AA870 {
    u8 _00[0x04];
    VEC3 field_0x04;   // +0x04 centre
    f32 field_0x10;    // +0x10 radius
};

// Cylinder clip with contact write-back (defined at the end of the file).
int ColiSweepCylinderClip(CColiObject* self);

// Partner capped segment reached through CColiObject::field_0x00 for the
// capsule-vs-capsule resolver ColiSweepCapsulePair: base point +0x04, end point
// +0x10, sweep direction +0x1c, radius +0x28, squared direction length +0x2c.
struct CColiSegObj804AAD90 {
    u8 _00[0x04];
    VEC3 field_0x04;   // +0x04 base point Q
    VEC3 field_0x10;   // +0x10 end point R
    VEC3 field_0x1c;   // +0x1c sweep direction
    f32 field_0x28;    // +0x28 radius
    f32 field_0x2c;    // +0x2c squared sweep direction length
};

// Segment-vs-segment clip (defined at the end of the file): passes the
// partner's +0x64 scalar list, +4 AABB matrix and +0x34 transform matrix.
extern "C" int ColiCastRayAabb(CColiObject* self, const f32* a, const Mtx b,
                             const Mtx c);

// AABB-kind partner lens for ColiClipPartnerBox: ray scalar at +0x64 with the
// two matrices at +0x04/+0x34 (contiguous 48-byte blocks).
struct CColiAabbPartnerView {
    u8 _00[4];  // 0x00..0x03
    Mtx mat04;  // 0x04..0x33
    Mtx mat34;  // 0x34..0x63
    f32 f64;    // 0x64
};

// 16-byte collision registration record (full definition above
// ColiResolveContacts).

// Sibling record handlers used by the sweep pass below.
void ColiVisitGroupMember(CColiObject* self, u16 id);

void ColiTraverseRecordTree(CColiObject* self, CColiRec16* obj);

// Segment/capsule partner geometry for ColiTestCapsule: base point at +0x04,
// direction vector at +0x1c, radius at +0x28 and the direction length^2 at
// +0x2c (used to normalise the projection parameter).
struct CColiSegment804ABAF0 {
    u8 _00[0x04];
    VEC3 field_0x04;       // +0x04 base point
    u8 _10[0x1c - 0x10];   // +0x10..+0x1b
    VEC3 field_0x1c;       // +0x1c direction
    f32 field_0x28;        // +0x28 radius
    f32 field_0x2c;        // +0x2c direction length^2
};

// Partner collision record reached through CColiObject::field_0x00: the
// point at +0x04 and the radius at +0x10.
struct CColiSphere804ABCA4 {
    u8 _00[0x04];
    VEC3 field_0x04;   // +0x04 centre
    f32 field_0x10;    // +0x10 radius
};

// Angle gate for the sphere-or-cone test: wrap the FIdx-scaled azimuth into
// [-pi, pi] and test it against the +0x60 bound (inline; MWCC expands it at
// the condition site so the retail's bl Atan2FIdx lands inside the || chain).
static inline bool angleOK804AC198(CColiObject* self, const VEC3* d) {
    f32 ang = 0.024543693f * nw4r::math::Atan2FIdx(d->x, d->z) -
              self->field_0x64;
    while (ang >= ml::pi) ang -= ml::tau;
    while (ang < -ml::pi) ang += ml::tau;
    return -self->field_0x60 <= ang && ang <= self->field_0x60;
}

// Contact-partner geometry view used by ColiTestPartnerCone: point rows at
// +0x10/+0x20/+0x30 and the scalar at +0x70 (same fields CColiContactObj
// declares for the clip helper).
struct CColiContact804AC3B0 {
    u8 _00[0x10];            // +0x00 .. +0x10
    f32 field_0x10;          // +0x10
    u8 _14[0x20 - 0x14];     // +0x14 .. +0x20
    f32 field_0x20;          // +0x20
    u8 _24[0x30 - 0x24];     // +0x24 .. +0x30
    f32 field_0x30;          // +0x30
    u8 _34[0x70 - 0x34];     // +0x34 .. +0x70
    f32 field_0x70;          // +0x70
};

// Contact object sampled by ColiClipSampledRows / ColiClipContactPoint: field_0x00 links
// the paired collision object; the VEC3s at +0x10/+0x20/+0x30 and the scalar
// at +0x70 describe the segment passed to the clip helper.
struct CColiContactObj {
    CColiContactObj* field_0x00; // +0x00 linked partner
    u8 _04[0x10 - 0x04];         // +0x04 .. +0x10
    f32 field_0x10;              // +0x10 (point rows are 0x10-stride)
    u8 _14[0x20 - 0x14];         // +0x14 .. +0x20
    f32 field_0x20;              // +0x20
    u8 _24[0x30 - 0x24];         // +0x24 .. +0x30
    f32 field_0x30;              // +0x30
    u8 _34[0x70 - 0x34];         // +0x34 .. +0x70
    f32 field_0x70;              // +0x70
};

int ColiClipContactPoint(CColiContactObj* self, const VEC3* v, f32 f);

int ColiClipContactPoint(CColiContactObj* self, const VEC3* v, f32 f);

int ColiClipContactPoint(CColiContactObj* self, const VEC3* v, f32 f);

// Enumerate a group record's members: each id not yet marked in the shared
// visited bitset is marked and handed to the per-id processor. (Inlined at
// each group site; retail keeps three separate copies.)

void ColiVisitGroupMember(CColiObject* self, u16 id);

void ColiSweepTriangle(CColiObject* self, u16 id);

// Recurse the record tree: for each non-group record, the record's sphere
// (field_0x04 + field_0x08) must sit within self's per-kind box bounds
// (field_0x2fc upper / field_0x2f0 lower) for its id-A child to be
// processed, and its point (field_0x04) must sit within the shrunken box
// for the id-B child. Group children enumerate their members instead of
// recursing. Records are 16-byte entries behind sColiRecords.
// Retail re-reads obj->field_0x0c / arr[i] at every use rather than caching
// them in locals (the callee-saved set stays at r25-r31).
// Group-member enumeration shared by all three group sites (retail keeps
// three inlined copies).
static inline void GroupEnumAC9F4(CColiObject* self, const CColiRec16* rec) {
    u16 count = rec->field_0x0e;
    u16* arr = (u16*)((u8*)sColiCurrentObject + rec->field_0x00_off);
    for (int i = 0; i < count; i++) {
        u32 bit = 1u << (arr[i] & 31);
        if ((sColiVisitedIds[arr[i] >> 5] & bit) == 0) {
            sColiVisitedIds[arr[i] >> 5] |= bit;
            ColiVisitGroupMember(self, arr[i]);
        }
    }
}

// Sibling of ColiTraverseRecordTree using the per-kind radius bounds at +0x2d8 with
// self's +0x5c scalar as the margin: the record's sphere must sit within
// [field_0x2d8[kind] - self->field_0x5c, field_0x2d8[kind] + radius +
// self->field_0x5c] for the id-A child, and the record's point within
// [field_0x2d8[kind] - radius - self->field_0x5c, field_0x2d8[kind] +
// self->field_0x5c] for the id-B child. Group records enumerate members
// (ColiSweepTriangle) instead of recursing.
// Retail re-reads obj->field_0x0c / sub->field_0x0c / arr[i] from memory
// at every use instead of caching them in locals (keeps the callee-saved
// set at r25-r31).
void ColiSweepTriangle(CColiObject* self, u16 id);

void ColiSweepTriangle(CColiObject* self, u16 id);

// Triangle record (0x14-byte entries behind sColiCurrentTriangle) used by
// ColiSweepTriangle: the plane offset scalar at +0x00, three vertex ids
// (+0x04/+0x06/+0x08) into the point array (sColiVertices), a quad id
// (+0x0a) into the 0x24-byte record array (sColiQuads) and a direction
// id (+0x10) into the 0xc-byte direction array (sColiDirections).
struct CColiRec14 {
    f32 field_0x00;   // +0x00 plane offset
    u16 field_0x04;   // +0x04 vertex id 1
    u16 field_0x06;   // +0x06 vertex id 2
    u16 field_0x08;   // +0x08 vertex id 3
    u16 field_0x0a;   // +0x0a quad id
    u16 field_0x0c;   // +0x0c
    u16 field_0x0e;   // +0x0e
    u16 field_0x10;   // +0x10 direction id
    u16 field_0x12;   // +0x12
};

// Componentwise vector helpers for ColiClipSegmentStrip: retail expands every
// operation inline (paired singles). Inputs stay non-const on purpose -
// possible aliasing between destination and sources forces MWCC to keep
// the vectors in stack slots (retail shape) instead of promoting them
// to registers.
static inline void v3_sub(VEC3* o, VEC3* a, VEC3* b) {
    o->x = a->x - b->x;
    o->y = a->y - b->y;
    o->z = a->z - b->z;
}

static inline void v3_add(VEC3* o, VEC3* a, VEC3* b) {
    o->x = a->x + b->x;
    o->y = a->y + b->y;
    o->z = a->z + b->z;
}

static inline f32 v3_dot(VEC3* a, VEC3* b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

// Scale through a local temporary plus struct copy: retail shows the result
// materialized in a temp slot before being copied into the named local.
static inline void v3_scale(VEC3* o, VEC3* i, f32 s) {
    VEC3 t;
    t.x = i->x * s;
    t.y = i->y * s;
    t.z = i->z * s;
    *o = t;
}

// Partner geometry for ColiSweepClipSegment: two points at +0x04/+0x10 and the
// radius scalar at +0x28 (the segment the sweep is tested against).
struct CColiSeg2Pt804AA504 {
    u8 _00[0x04];
    VEC3 field_0x04;       // +0x04 point A
    VEC3 field_0x10;       // +0x10 point B
    u8 _1c[0x28 - 0x1c];   // +0x1c..+0x27
    f32 field_0x28;        // +0x28 radius
};

// Defined later in this unit.
void ColiClipSegmentStrip(VEC3* pOutA, VEC3* pOutB, VEC3* pA, VEC3* pB, VEC3* pC, VEC3* pD);
int ColiClipStripRadius(VEC3* a, VEC3* b, const VEC3* c, const VEC3* d, VEC3* e, f32 f);

CColiObject* ColiInitPointSpec(CColiObject* self, const CColiSubSpec804A7878* spec,
                           CColiObject* parent) {
    CColiCtor804A7878* s = (CColiCtor804A7878*)self;
    __ct__9CColiProcFv((CColiProc*)&s->field_0x04);
    s->field_0x44 = spec->field_0x00;
    s->field_0x48 = spec->field_0x04;
    s->field_0x4c = spec->field_0x08;
    s->field_0x40 = 0xf;
    s->field_0x8c = 0;
    if (parent != 0) {
        s->field_0x3c = parent;
    } else {
        s->field_0x3c = (CColiObject*)&s->field_0x04;
    }
    s->field_0x314 = 0;
    return self;
}

CColiObject* ColiInitPointRadius(CColiObject* out, const VEC3* in, f32 d, u32 idx) {
    CColiCtor804A7878* s = (CColiCtor804A7878*)out;
    __ct__9CColiProcFv((CColiProc*)&s->field_0x04);
    const u32* src = (const u32*)in;
    s->field_0x44 = src[0];
    s->field_0x48 = src[1];
    s->field_0x4c = src[2];
    s->field_0x5c = d;
    s->field_0x40 = 0;
    s->field_0x8c = 0;
    s->field_0x210 = 0;
    s->field_0x2d4 = 0;
    if (idx != 0) {
        s->field_0x3c = (CColiObject*)idx;
    } else {
        s->field_0x3c = (CColiObject*)&s->field_0x04;
    }
    s->field_0x314 = 0;
    return out;
}

// Constructor with angular parameters
// at +0x04, copy the 3-word sub-spec into the +0x44/+0x50 point slots (raw
// word copies; +0x48 is later re-written as the float sum), seed the +0x40
// sub-object offset (= 5) and the +0x5c/+0x60 angle-pair scalars. When the
// +0x60 bound exceeds const * +0x5c, set flag bit 3 and compute the +0x310
// gap from the +0x54 scalar. The +0x3c partner slot points at the caller's
// index or the embedded proc itself. Returns self.
CColiObject* ColiInitAngleSpec(CColiObject* self, const CColiSubSpec804A7878* spec,
                           double f1, double f2, u32 idx) {
    __ct__9CColiProcFv((CColiProc*)&self->field_0x04);
    const u32* s = (const u32*)spec;
    u32* d = (u32*)&self->field_0x44;
    d[1] = s[1];   // +0x48
    d[0] = s[0];   // +0x44
    d[2] = s[2];   // +0x4c
    d[3] = s[0];   // +0x50
    d[4] = s[1];   // +0x54
    d[1] = s[1];   // +0x48
    self->field_0x40 = 5;
    d[0] = s[0];   // +0x44
    self->field_0x44.y += (f32)f1;
    d[2] = s[2];   // +0x4c
    self->field_0x5c = f1;
    d[3] = s[0];   // +0x50
    self->field_0x60 = f2;
    d[4] = s[1];   // +0x54
    d[5] = s[2];   // +0x58
    if ((f32)f2 > 2.0f * (f32)f1) {
        self->field_0x8c |= 0x8;
        self->field_0x310 = self->field_0x50.y + (f32)f2 - (f32)f1;
    }
    self->field_0x8c = 0;
    self->field_0x210 = 0;
    self->field_0x2d4 = 0;
    if (idx != 0) {
        self->field_0x3c_u = idx;
    } else {
        self->field_0x3c_u = (u32)&self->field_0x04;
    }
    self->field_0x314 = 0;
    return self;
}

// Segment constructor: run the embedded CColiProc base ctor at +0x04, copy
// the 3-word sub-spec into the +0x44 point and the 3-word vector into the
// +0x50 point (raw word copies), then write the segment diff (b - a) at
// +0x68 and normalise it to unit length, storing the original length at
// +0x308. The +0x40 sub-object offset is 10; the +0x3c partner slot points
// at the caller's index or the embedded proc itself. Returns self.
extern "C" CColiObject* ColiInitSegment(CColiObject* self, const CColiSubSpec804A7878* spec,
                                         const VEC3* v, u32 idx) {
    __ct__9CColiProcFv((CColiProc*)&self->field_0x04);
    const u32* sa = (const u32*)spec;
    const u32* sv = (const u32*)v;
    u32* d = (u32*)&self->field_0x44;
    self->field_0x40 = 0xa;
    d[0] = sa[0];   // +0x44
    d[1] = sa[1];   // +0x48
    d[2] = sa[2];   // +0x4c
    d[3] = sv[0];   // +0x50
    d[4] = sv[1];   // +0x54
    d[5] = sv[2];   // +0x58
    VEC3Sub(&self->field_0x68, &self->field_0x50, &self->field_0x44);
    // mag stays double-modeled: the frsp feeds only the division (f0), the
    // const load lands in f2, and the +0x308 store folds the double->float
    // conversion into stfs straight from the call-result register (f1).
    double mag = PSVECMag((const Vec*)&self->field_0x68);
    f32 inv = 1.0f / (f32)mag;
    self->field_0x308 = mag;
    VEC3Scale(&self->field_0x68, &self->field_0x68, inv);
    self->field_0x8c = 0;
    self->field_0x210 = 0;
    self->field_0x2d4 = 0;
    if (idx != 0) {
        self->field_0x3c_u = idx;
    } else {
        self->field_0x3c_u = (u32)&self->field_0x04;
    }
    self->field_0x314 = 0;
    return self;
}

CColiObject* ColiInitPointScalar14(CColiObject* self, const VEC3* v, f32 f) {
    __ct__9CColiProcFv((CColiProc*)&self->field_0x04);
    const u32* sv = (const u32*)v;
    u32* d = (u32*)&self->field_0x44;
    d[0] = sv[0];
    d[1] = sv[1];
    d[2] = sv[2];
    self->field_0x5c = f;
    self->field_0x40 = 0x14;
    self->field_0x8c = 0;
    self->field_0x210 = 0;
    self->field_0x2d4 = 0;
    self->field_0x3c_u = 0;
    self->field_0x314 = 0;
    return self;
}

// Constructor sibling of ColiInitPointRadius / ColiInitPointSpec: run the embedded
// CColiProc base ctor at +0x04, copy the 3-word sub-spec into the +0x44
// point, then seed the +0x5c/+0x60/+0x64 scalars (0x60 = sdata2 const *
// f2) and the +0x40 sub-object offset (= 0x19). Returns self.
// C linkage (retail symbol is unmangled); -inline noauto keeps retail's
// `bl` here (separate TU in the original source).
CColiObject* ColiInitScaledSpec(CColiObject* self, const CColiSubSpec804A7878* spec,
                            f32 f1, f32 f2, f32 f3) {
    CColiCtor804A7878* s = (CColiCtor804A7878*)self;
    __ct__9CColiProcFv((CColiProc*)&s->field_0x04);
    s->field_0x44 = spec->field_0x00;
    s->field_0x48 = spec->field_0x04;
    s->field_0x4c = spec->field_0x08;
    s->field_0x5c = f1;
    s->field_0x60 = 0.5f * f2;
    s->field_0x64 = f3;
    s->field_0x40 = 0x19;
    s->field_0x8c = 0;
    return self;
}

// Local-object constructor: run the embedded CColiProc base ctor at +0x04,
// copy the two 3-word points into the +0x44/+0x50 slots, then write the
// horizontal segment diff (b - a with y forced to zero) at +0x68 and its
// squared horizontal length at +0x308 (inverted to 1/length^2 when non-zero).
// -inline noauto: retail calls this via `bl` from ColiCheckStateGate.
CColiObject* ColiInitFlatSegment(CColiObject* self, const VEC3* a,
                                       const VEC3* b, f32 f) {
    __ct__9CColiProcFv((CColiProc*)&self->field_0x04);
    // Raw word copies so MWCC emits lwz/stw for the point slots (retail).
    const u32* sa = (const u32*)a;
    const u32* sb = (const u32*)b;
    u32* da = (u32*)&self->field_0x44;
    u32* db = (u32*)&self->field_0x50;
    self->field_0x40 = 0x1e;
    da[0] = sa[0];
    da[1] = sa[1];
    db[0] = sb[0];
    db[1] = sb[1];
    da[2] = sa[2];
    db[2] = sb[2];
    VEC3Sub(&self->field_0x68, &self->field_0x50, &self->field_0x44);
    self->field_0x68.y = 0.0f;
    self->field_0x5c = f;
    double sq = VEC3Dot(&self->field_0x68, &self->field_0x68);
    self->field_0x308 = sq;
    f32 fsq = (f32)sq;
    if (fsq != 0.0f) {
        self->field_0x308 = 1.0f / fsq;
    }
    self->field_0x8c = 0;
    return self;
}

// Register the collision object and its sub-objects with the global
// collision state (sbss 0x65910..0x65930). The first parameter is unused
// (retail keeps it in r3 and the object in r4). Each field at 0x10..0x40
// holds a byte offset to a sub-object relative to self; the chain is stored
// as absolute pointers, and the object itself is always registered last.
// The seven pointers are computed into locals first so MWCC hoists all the
// loads/adds ahead of the stores (retail's schedule).
extern "C" void ColiRegisterSubObjects(u32 unused, CColiObject* self) {
    if (self->field_0x10 != 0) {
        CColiObject* p0 = (CColiObject*)((u8*)self + self->field_0x10);
        CColiObject* p1 = (CColiObject*)((u8*)self + self->field_0x38);
        CColiObject* p2 = (CColiObject*)((u8*)self + self->field_0x28);
        CColiObject* p3 = (CColiObject*)((u8*)self + self->field_0x20);
        CColiObject* p4 = (CColiObject*)((u8*)self + self->field_0x18);
        CColiObject* p5 = (CColiObject*)((u8*)self + self->field_0x30_off);
        CColiObject* p6 = (CColiObject*)((u8*)self + self->field_0x40);
        // Store order matches retail's global-registration sequence.
        sColiVertices = p0;
        sColiPartnerVertices = p1;
        sColiTrianglesBase = p2;
        sColiDirections = p3;
        sColiQuads = p4;
        sColiExtraVertices = p5;
        sColiRecords = p6;
    }
    sColiCurrentObject = self;
}

extern "C" void ColiLinkSweepRecord(CColiObject* self, u32 v, u8* p) {
    CColiSweepLinkView* rec = (CColiSweepLinkView*)p;
    u16 flag = rec->flag02;
    CColiSweepCtrl* ctrl = (CColiSweepCtrl*)(uintptr_t)self->field_0x3c_u;
    ctrl->field_0x08 = (u32)sColiCurrentObject + rec->off04;
    if (flag & 2) {
        self->field_0x8c |= 2;
    } else {
        self->field_0x8c &= ~2;
    }
    sColiSweepControl = &rec->node10;
    sColiDispatchIndex[0] = v;
}

extern "C" u32 ColiSetDispatchIndex(u32 unused, u32 val) { sColiDispatchIndex[0] = val; return unused; }

extern "C" void ColiTranslatePoints(CColiObject* self, const VEC3* v) {
    // Add v to both embedded vectors; the nw4r VEC3Add helper reproduces
    // the retail paired-single (psq_l/ps_add/psq_st) sequence.
    VEC3Add(&self->field_0x44, &self->field_0x44, v);
    VEC3Add(&self->field_0x50, &self->field_0x50, v);
}

extern "C" void ColiDispatchByIndex(CColiDispatchObj* self, u32 val) {
    self->field_0x00 = val;
    u32 idx = self->field_0x40 + sColiDispatchIndex[0];
    CColiDispatchFn const& pmf =
        *(CColiDispatchFn const*)((u8*)&sColiSweepDispatch[idx * 3]);
    (self->*pmf)();
}

// ---------------------------------------------------------------------------
// Sphere test with contact write-back (target ColiSweepSphere): when the
// squared distance from self's point (+0x44) to the partner's centre (+0x04)
// is within the squared sum of the two radii (+0x5c, +0x10), the proc object
// (+0x3c) gets the contact point (normal * radius + centre) at +0x0c, the
// contact normal at +0x18 (from the point offset, or randomized when the
// centres coincide) and the normal scaled by the penetration at +0x24; the
// vtable slot-2 callback fires with the +0x314 argument. The partner and
// proc pointers are re-read per region so they die before the rand/sqrt
// calls (retail re-loads them instead of keeping callee-saved copies).
// ---------------------------------------------------------------------------
int ColiSweepSphere(CColiObject* self) {
    CColiCyl804AA870* partner = (CColiCyl804AA870*)self->field_0x00_obj;
    VEC3 diff;
    VEC3Sub(&diff, &self->field_0x44, &partner->field_0x04);
    f32 rsum = self->field_0x5c + partner->field_0x10;
    f32 dist2 = VEC3LenSq(&diff);
    if (rsum * rsum < dist2) return 0;
    f32 pen = rsum;
    if (dist2 != 0.0f) {
        if (!(dist2 >= 0.0f)) {
            nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
        }
        f32 dist = dist2 <= 0.0f
                       ? 0.0f
                       : dist2 * nw4r::math::FrSqrt(dist2);
        pen = rsum - dist;
        f32 inv = 1.0f / dist;
        CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
        VEC3Scale((VEC3*)&proc->field_0x18, &diff, inv);
    } else {
        // Random horizontal direction (y = 0) when the centres coincide.
        CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
        ml::CVec3* n = &proc->field_0x18;
        f32 rz = (f32)(rand() % 200 - 100);
        f32 rx = (f32)(rand() % 200 - 100);
        n->x = rx;
        n->y = 0.0f;
        n->z = rz;
        if (n->x == 0.0f && n->z == 0.0f) {
            n->x = 0.0f;
            n->y = 0.0f;
            n->z = 1.0f;
        } else {
            f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
            if (len2 == 0.0f) {
                *n = ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)n, (Vec*)n);
            }
        }
    }
    // Contact point: normal * partner radius + partner centre; the normal
    // scaled by the penetration goes to +0x24.  The partner/proc pointers
    // are re-derived per statement so MWCC reloads them after each store
    // (retail re-loads self->field_0x00 / self->field_0x3c four times).
    VEC3Scale(
        (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x0c,
        (const VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)
                         ->field_0x18,
        ((CColiCyl804AA870*)self->field_0x00_obj)->field_0x10);
    VEC3Add((VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x0c,
            (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x0c,
            &((CColiCyl804AA870*)self->field_0x00_obj)->field_0x04);
    VEC3Scale(
        (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x24,
        (const VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)
                         ->field_0x18,
        pen);
    CColiObj3C* pc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    pc->vtbl->field_0x08(pc, self->field_0x314);
    return 1;
}

// CColiProc's virtual slot 0: the empty default the base vtable installs
// (retail ColiNoop, 4-byte `blr`).
void CColiProc::Update() {}

// Sphere-vs-vertical-segment sweep (retail ColiSweepSphereSegment): test the sphere
// at self->field_0x44 (radius field_0x5c) against the partner's vertical
// segment (base partner->field_0x04, radius field_0x10, y-band
// [field_0x18, field_0x14]). Same contact/normal/epilogue pattern as
// func_804AE388 but with the segment read through field_0x00: the contact
// point is the partner base + radial normal * radius (y at the near
// endcap), the sphere must contain it, and the contact normal is the 3D
// offset from the contact point to the sphere centre.
int ColiSweepSphereSegment(CColiObject* self) {
    CColiCylinder804ABA68* partner =
        (CColiCylinder804ABA68*)self->field_0x00_obj;
    // Prologue bounds cached in volatile FPRs (retail f5/f4); every site
    // after the branchy section re-reads the fields from memory.
    // Stack-slot order matters: MWCC allocates local slots in reverse
    // declaration order, so the conv doubles are declared before diff and
    // in reverse usage order (retail: convA@0x18, convB@0x20, diff@0x08).
    VEC3 diff;
    f32 top = partner->field_0x14;
    f32 radius = self->field_0x5c;
    // Declaration order drives FPR allocation: rsum -> f31, dist2 -> f30.
    f32 rsum, dist2;
    f32 pen;
    VEC3Sub(&diff, &self->field_0x44, &partner->field_0x04);
    if (diff.y > top + radius) return 0;
    if (diff.y < partner->field_0x18 - radius) return 0;
    rsum = radius + partner->field_0x10;
    dist2 = diff.z * diff.z + diff.x * diff.x;
    if (rsum * rsum < dist2) return 0;

    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    ml::CVec3* n = &proc->field_0x18;
    f32 dist2b;
    pen = rsum;
    if (diff.y <= partner->field_0x14 && diff.y >= partner->field_0x18) {
        // Sphere centre vertically inside the segment: radial normal.
        if (dist2 != 0.0f) {
            if (!(dist2 >= 0.0f)) {
                nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
            }
            // Predicated definition: retail skips the FrSqrt entirely when
            // dist2 <= 0 instead of selecting a fallback.
            f32 dist;
            if (dist2 > 0.0f)
                dist = dist2 * nw4r::math::FrSqrt(dist2);
            pen = rsum - dist;
            f32 inv = 1.0f / dist;
            n->x = diff.x * inv;
            n->z = diff.z * inv;
        } else {
            // Random horizontal direction when the centres coincide.
            n->z = (f32)(rand() % 200 - 100);
            n->y = 0.0f;
            n->x = (f32)(rand() % 200 - 100);
            if (n->x == 0.0f && n->z == 0.0f) {
                n->x = 0.0f;
                n->y = 0.0f;
                n->z = 1.0f;
            } else {
                f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
                if (len2 == 0.0f) {
                    *n = ml::CVec3::zero;
                } else {
                    PSVECNormalize((const Vec*)n, (Vec*)n);
                }
            }
        }
        n->y = 0.0f;
        proc->field_0x0c.x = n->x * partner->field_0x10 + partner->field_0x04.x;
        proc->field_0x0c.z = n->z * partner->field_0x10 + partner->field_0x04.z;
        proc->field_0x0c.y = self->field_0x44.y;
    } else if (self->field_0x5c * self->field_0x5c >= dist2) {
        // Sphere centre above/below the segment but horizontally within
        // its own radius: contact along the segment axis.
        n->x = 0.0f;
        n->z = 0.0f;
        if (diff.y > 0.0f) {
            n->y = 1.0f;
            pen = partner->field_0x14 + self->field_0x5c - diff.y;
            proc->field_0x0c.y = partner->field_0x04.y + partner->field_0x14;
        } else {
            n->y = -1.0f;
            pen = diff.y + self->field_0x5c - partner->field_0x18;
            proc->field_0x0c.y = partner->field_0x04.y + partner->field_0x18;
        }
        proc->field_0x0c.x = self->field_0x44.x;
        proc->field_0x0c.z = self->field_0x44.z;
    } else {
        // Corner: the sphere centre is horizontally beyond its own radius
        // but within the sum of radii. The contact point sits on the
        // segment surface (base + horizontal normal * radius, y at the
        // near endcap); the sphere must contain it and the contact normal
        // is the (3D) offset from the contact point to the sphere centre.
        if (!(dist2 >= 0.0f)) {
            nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
        }
        f32 dist;
        if (dist2 > 0.0f)
            dist = dist2 * nw4r::math::FrSqrt(dist2);
        f32 inv = 1.0f / dist;
        f32 nx = diff.x * inv;
        f32 nz = diff.z * inv;
        proc->field_0x0c.x = nx * partner->field_0x10 + partner->field_0x04.x;
        proc->field_0x0c.z = nz * partner->field_0x10 + partner->field_0x04.z;
        if (diff.y > 0.0f) {
            proc->field_0x0c.y = partner->field_0x04.y + partner->field_0x14;
        } else {
            proc->field_0x0c.y = partner->field_0x04.y + partner->field_0x18;
        }
        VEC3Sub(&diff, &self->field_0x44, (const VEC3*)&proc->field_0x0c);
        dist2b = VEC3LenSq(&diff);
        // Containment here tests against the full sum of radii (rsum),
        // not the sphere radius alone.
        if (rsum * rsum < dist2b) return 0;
        if (dist2b == 0.0f) {
            // Random direction when the sphere centre is on the axis.
            n->z = (f32)(rand() % 200 - 100);
            n->y = 0.0f;
            n->x = (f32)(rand() % 200 - 100);
            if (n->x == 0.0f && n->z == 0.0f) {
                n->x = 0.0f;
                n->y = 0.0f;
                n->z = 1.0f;
            } else {
                f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
                if (len2 == 0.0f) {
                    *n = ml::CVec3::zero;
                } else {
                    PSVECNormalize((const Vec*)n, (Vec*)n);
                }
            }
        } else {
            if (!(dist2b >= 0.0f)) {
                nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
            }
            f32 distb;
            if (dist2b > 0.0f)
                distb = dist2b * nw4r::math::FrSqrt(dist2b);
            f32 invb = 1.0f / distb;
            VEC3Scale((VEC3*)&proc->field_0x18, &diff, invb);
            pen = self->field_0x5c - distb;
        }
    }
    // Contact normal scaled by the penetration into +0x24, then the
    // vtable slot-2 callback with the +0x314 argument.
    VEC3Scale((VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x24,
              (const VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x18,
              pen);
    CColiObj3C* pc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    pc->vtbl->field_0x08(pc, self->field_0x314);
    return 1;
}

// ---------------------------------------------------------------------------
// Segment-sphere test with contact write-back (target ColiSweepSegmentSphere): the
// partner's segment (base +0x04, direction +0x1c, radius +0x28, length^2
// +0x2c) is projected from self's point (+0x44); the clamped projection
// parameter scales the direction to give the closest point. When the squared
// distance from the point to the closest point is within the squared sum of
// the two radii, the proc object gets the contact point (normal * radius +
// closest point) at +0x0c, the normal at +0x18 and the normal scaled by the
// penetration at +0x24; flag bit 15 is set from bit 1 and the vtable slot-2
// callback fires. The partner pointer is re-read where retail re-loads it.
// ---------------------------------------------------------------------------
int ColiSweepSegmentSphere(CColiObject* self) {
    CColiSegment804ABAF0* partner = (CColiSegment804ABAF0*)self->field_0x00_obj;
    VEC3 diff;
    VEC3 v;
    VEC3Sub(&diff, &self->field_0x44, &partner->field_0x04);
    f32 t = clamp01(VEC3Dot(&partner->field_0x1c, &diff) / partner->field_0x2c);
    VEC3Scale(&v, &partner->field_0x1c, t);
    VEC3Add(&v, &v, &partner->field_0x04);
    VEC3Sub(&diff, &self->field_0x44, &v);
    f32 dist2 = VEC3LenSq(&diff);
    f32 rsum = self->field_0x5c +
               ((CColiSegment804ABAF0*)self->field_0x00_obj)->field_0x28;
    if (rsum * rsum < dist2) return 0;
    f32 pen = rsum;
    if (dist2 != 0.0f) {
        if (!(dist2 >= 0.0f)) {
            nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
        }
        f32 dist = dist2 <= 0.0f
                       ? 0.0f
                       : dist2 * nw4r::math::FrSqrt(dist2);
        pen = rsum - dist;
        f32 inv = 1.0f / dist;
        CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
        VEC3Scale((VEC3*)&proc->field_0x18, &diff, inv);
    } else {
        // Random horizontal direction (y = 0) when the points coincide.
        CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
        ml::CVec3* n = &proc->field_0x18;
        f32 rz = (f32)(rand() % 200 - 100);
        f32 rx = (f32)(rand() % 200 - 100);
        n->x = rx;
        n->y = 0.0f;
        n->z = rz;
        if (n->x == 0.0f && n->z == 0.0f) {
            n->x = 0.0f;
            n->y = 0.0f;
            n->z = 1.0f;
        } else {
            f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
            if (len2 == 0.0f) {
                *n = ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)n, (Vec*)n);
            }
        }
    }
    // Contact point: normal * partner radius + closest point; the normal
    // scaled by the penetration goes to +0x24.  The partner/proc pointers
    // are re-derived per statement so MWCC reloads them like retail.
    VEC3Scale(
        (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x0c,
        (const VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)
                         ->field_0x18,
        ((CColiSegment804ABAF0*)self->field_0x00_obj)->field_0x28);
    VEC3Add((VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x0c,
            (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x0c,
            &v);
    VEC3Scale(
        (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x24,
        (const VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)
                         ->field_0x18,
        pen);
    if (self->field_0x8c & 0x2) {
        self->field_0x8c |= 0x8000;
    }
    CColiObj3C* pc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    pc->vtbl->field_0x08(pc, self->field_0x314);
    return 1;
}

// Transform the (radius, 0, 0) normal of self (+0x5c) into the partner's
// frame (+0x34) and ask ColiSweepPointBox to classify the point against the
// partner's half-extents (+0x64/+0x04/+0x34). On a miss, re-run the same
// check with self's +0x48 scalar temporarily swapped to +0x310 when flag
// bit 4 is set; the +0x48 scalar is restored before returning.
int ColiClassifyXfrmRadius(CColiObject* self) {
    // Partner transform re-read from self->field_0x00 for each access block;
    // nothing but `self` stays live across the classification calls (retail
    // keeps only r31/f31 callee-saved).
    VEC3 v;
    v.x = self->field_0x5c;
    v.y = 0.0f;
    v.z = 0.0f;
    nw4r::math::VEC3TransformNormal(
        &v,
        (const nw4r::math::MTX34*)
            ((CColiXfrm804ABBF4*)self->field_0x00_obj)->field_0x34,
        &v);
    f32 len = PSVECMag((const Vec*)&v);
    CColiXfrm804ABBF4* xf = (CColiXfrm804ABBF4*)self->field_0x00_obj;
    int result = ColiSweepPointBox(self, &xf->field_0x64, &xf->field_0x04,
                               xf->field_0x34, len);
    if (result != 0) {
        return result;
    }
    if (self->field_0x8c & 0x8) {
        // Retry with self's +0x48 y temporarily swapped to +0x310.
        f32 save = self->field_0x44.y;
        self->field_0x44.y = self->field_0x310;
        len = PSVECMag((const Vec*)&v);
        xf = (CColiXfrm804ABBF4*)self->field_0x00_obj;
        result = ColiSweepPointBox(self, &xf->field_0x64, &xf->field_0x04,
                               xf->field_0x34, len);
        self->field_0x44.y = save;
    } else {
        result = 0;
    }
    return result;
}

// Big contact-resolution pass (retail ColiResolveContacts): transform self's
// radius vector and point into the partner frame, run the registered-record
// traversal (top record + A/B children), then fold every newly collected
// contact point/normal pair into the proc object: average point, average
// normal (random unit direction when degenerate) and push-outs along each
// contact normal; fires the proc vtable slot-2 callback at the end.
int ColiResolveContacts(CColiObject* self) {

    // Phase 1: transform the radius vector (field_0x5c, 0, 0) into the
    // partner frame; its length seeds field_0x308/0x30c.
    VEC3 v;
    v.x = self->field_0x5c;
    v.y = 0.0f;
    v.z = 0.0f;
    nw4r::math::VEC3TransformNormal(
        &v, (const nw4r::math::MTX34*)((u8*)self->field_0x00_obj + 0x34), &v);
    f32 mag = PSVECMag((const Vec*)&v);
    self->field_0x308 = mag;
    self->field_0x30c = mag * mag;
    PSMTXMultVec((const f32 (*)[4])((u8*)self->field_0x00_obj + 0x34),
                 (const Vec*)&self->field_0x44, (Vec*)&self->field_0x2d8);

    // Phase 2: registered-record traversal over ctrl's top record.
    CColiSweepCtrl* ctrl = sColiSweepControl;
    u32* visited = sColiVisitedIds;
    memset(visited, 0, ((ctrl->field_0x08 >> 5) + 1) * 4);
    sColiCurrentTriangle =
        (ml::coli::CColiObject*)((u8*)sColiTrianglesBase + ctrl->field_0x00 * 0x14);
    self->field_0x80 = 0;
    self->field_0x84 = self->field_0x210;
    self->field_0x88 = self->field_0x2d4;

    CColiRec16* recs = (CColiRec16*)sColiRecords;
    CColiRec16* rec = &recs[ctrl->field_0x04];
    if (rec->field_0x0c == 3) {
        // Top record is itself a group of sub-object ids.
        u16* arr = (u16*)((u8*)sColiCurrentObject + rec->field_0x00_off);
        u16 count = rec->field_0x0e;
        int i = 0;
        while (i < count) {
            u16 id = *arr;
            u32 bit = 1u << (id & 31);
            u32* word = &visited[id >> 5];
            if ((*word & bit) == 0) {
                *word |= bit;
                ColiSweepTriangle(self, *arr);
            }
            i++;
            arr++;
        }
    } else {
        // A child: the record's lower band [y - r, y + rad + r].
        if (self->field_0x2d8[rec->field_0x0c] >=
                rec->field_0x04 - self->field_0x5c &&
            self->field_0x2d8[rec->field_0x0c] <=
                rec->field_0x04 + rec->field_0x08 + self->field_0x5c &&
            rec->field_0x00 != 0) {
            CColiRec16* sub = &recs[rec->field_0x00];
            if (sub->field_0x0c == 3) {
                u16* arr = (u16*)((u8*)sColiCurrentObject + sub->field_0x00_off);
                u16 count = sub->field_0x0e;
                int i = 0;
                while (i < count) {
                    u16 id = *arr;
                    u32 bit = 1u << (id & 31);
                    u32* word = &visited[id >> 5];
                    if ((*word & bit) == 0) {
                        *word |= bit;
                        ColiSweepTriangle(self, *arr);
                    }
                    i++;
                    arr++;
                }
            } else {
                if (self->field_0x2d8[sub->field_0x0c] >=
                        sub->field_0x04 - self->field_0x5c &&
                    self->field_0x2d8[sub->field_0x0c] <=
                        sub->field_0x04 + sub->field_0x08 +
                            self->field_0x5c &&
                    sub->field_0x00 != 0) {
                    ColiTraverseRecordRadius(self, &recs[sub->field_0x00]);
                }
                if (self->field_0x2d8[sub->field_0x0c] <=
                        sub->field_0x04 + self->field_0x5c &&
                    self->field_0x2d8[sub->field_0x0c] >=
                        sub->field_0x04 - sub->field_0x08 -
                            self->field_0x5c &&
                    sub->field_0x02 != 0) {
                    ColiTraverseRecordRadius(self, &recs[sub->field_0x02]);
                }
            }
        }
        // B child: the record's upper band [y - rad - r, y + r].
        if (self->field_0x2d8[rec->field_0x0c] <=
                rec->field_0x04 + self->field_0x5c &&
            self->field_0x2d8[rec->field_0x0c] >=
                rec->field_0x04 - rec->field_0x08 - self->field_0x5c &&
            rec->field_0x02 != 0) {
            CColiRec16* sub = &recs[rec->field_0x02];
            if (sub->field_0x0c == 3) {
                u16* arr = (u16*)((u8*)sColiCurrentObject + sub->field_0x00_off);
                u16 count = sub->field_0x0e;
                int i = 0;
                while (i < count) {
                    u16 id = *arr;
                    u32 bit = 1u << (id & 31);
                    u32* word = &visited[id >> 5];
                    if ((*word & bit) == 0) {
                        *word |= bit;
                        ColiSweepTriangle(self, *arr);
                    }
                    i++;
                    arr++;
                }
            } else {
                if (self->field_0x2d8[sub->field_0x0c] >=
                        sub->field_0x04 - self->field_0x5c &&
                    self->field_0x2d8[sub->field_0x0c] <=
                        sub->field_0x04 + sub->field_0x08 +
                            self->field_0x5c &&
                    sub->field_0x00 != 0) {
                    ColiTraverseRecordRadius(self, &recs[sub->field_0x00]);
                }
                if (self->field_0x2d8[sub->field_0x0c] <=
                        sub->field_0x04 + self->field_0x5c &&
                    self->field_0x2d8[sub->field_0x0c] >=
                        sub->field_0x04 - sub->field_0x08 -
                            self->field_0x5c &&
                    sub->field_0x02 != 0) {
                    ColiTraverseRecordRadius(self, &recs[sub->field_0x02]);
                }
            }
        }
    }
    if (self->field_0x80 == 0) return 0;
    if (self->field_0x8c & 1) return 2;

    // Phase 3: fold the newly gathered contacts into the proc object.
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->field_0x0c.set(0.0f, 0.0f, 0.0f);
    proc->field_0x18.set(0.0f, 0.0f, 0.0f);
    proc->field_0x24.set(0.0f, 0.0f, 0.0f);
    VEC3 posBuf(self->field_0x44.x, self->field_0x44.y, self->field_0x44.z);
    VEC3 accNBuf(0.0f, 0.0f, 0.0f);
    // Addressable views of the working vectors; retail keeps the three
    // stack-slot addresses in callee-saved registers across both loops.
    VEC3* pos = &posBuf;
    VEC3* accN = &accNBuf;
    f32 cnt = 0.0f;
    f32 rr = self->field_0x5c * self->field_0x5c;
    // Warning assert strings cached across the contact loops (retail keeps
    // their @ha halves in callee-saved registers).
    const char* warnFile = lbl_eu_80526324;
    const char* warnFunc = lbl_eu_80526300;
    bool warnedA = false;

    // Pass 1: points collected before this call (old list head saved in
    // field_0x84). Each contact within its own radius is skipped; others
    // push pos/accN along the contact normal scaled by the penetration.
    int idx = self->field_0x84;
    while (idx < self->field_0x210) {
        _VEC3* p = &self->field_0x90[idx];
        proc->field_0x0c.x += p->x;
        proc->field_0x0c.y += p->y;
        proc->field_0x0c.z += p->z;
        VEC3 diffBuf(pos->x - p->x, pos->y - p->y, pos->z - p->z);
        VEC3* diff = &diffBuf;
        f32 d2 = diff->z * diff->z + diff->y * diff->y + diff->x * diff->x;
        if (!(d2 <= rr)) {
            if (!(d2 >= 0.0f)) {
                if (!warnedA) {
                    nw4r::db::Warning(warnFile, 0x273, warnFunc);
                    warnedA = true;
                }
            }
            f32 dist;
            if (d2 > 0.0f)
                dist = d2 * nw4r::math::FrSqrt(d2);
            else
                dist = 0.0f;
            _VEC3* n = &self->field_0x150[idx];
            if (0.5f < n->y) {
                // Steep normal: adjust only the y components.
                f32 k = diff->z / dist * (self->field_0x5c - dist);
                pos->y += k;
                accN->y += k;
            } else {
                f32 k = self->field_0x5c - dist;
                accN->x += n->x * k;
                accN->y += n->y * k;
                accN->z += n->z * k;
                pos->x += n->x * k;
                pos->y += n->y * k;
                pos->z += n->z * k;
            }
        }
        cnt += 1.0f;
        idx++;
    }
    if (cnt != 0.0f) {
        proc->field_0x24.set(accN->x, accN->y, accN->z);
    }

    bool warnedB = false;
    bool warnedC = false;
    int j = self->field_0x88;
    while (j < self->field_0x2d4) {
        _VEC3* p = &self->field_0x214[j];
        proc->field_0x0c.x += p->x;
        proc->field_0x0c.y += p->y;
        proc->field_0x0c.z += p->z;
        // Direction from the contact point back toward self's centre;
        // degenerate cases pick a random horizontal unit vector.
        VEC3 dirBuf;
        VEC3* dir = &dirBuf;
        dir->x = self->field_0x44.x - p->x;
        dir->y = self->field_0x44.y - p->y;
        dir->z = self->field_0x44.z - p->z;
        f32 d2 = dir->x * dir->x + dir->y * dir->y + dir->z * dir->z;
        if (d2 != 0.0f) {
            if (!(d2 >= 0.0f)) {
                if (!warnedB) {
                    nw4r::db::Warning(warnFile, 0x273, warnFunc);
                    warnedB = true;
                }
            }
            f32 len;
            if (d2 > 0.0f)
                len = d2 * nw4r::math::FrSqrt(d2);
            else
                len = 0.0f;
            f32 inv = 1.0f / len;
            dir->x *= inv;
            dir->y *= inv;
            dir->z *= inv;
        } else {
            dir->z = (f32)(rand() % 200 - 100);
            dir->y = 0.0f;
            dir->x = (f32)(rand() % 200 - 100);
            if (dir->x == 0.0f && dir->z == 0.0f) {
                dir->x = 0.0f;
                dir->y = 0.0f;
                dir->z = 1.0f;
            } else {
                f32 len2 = dir->y * dir->y + dir->x * dir->x + dir->z * dir->z;
                if (len2 == 0.0f) {
                    *dir = *(const VEC3*)&ml::CVec3::zero;
                } else {
                    PSVECNormalize((const Vec*)dir, (Vec*)dir);
                }
            }
        }
        proc->field_0x18.x += dir->x;
        proc->field_0x18.y += dir->y;
        proc->field_0x18.z += dir->z;

        // Push-out pass: recompute the offset from the working position
        // and displace along it when the point lies inside the sphere.
        dir->x = pos->x - p->x;
        dir->y = pos->y - p->y;
        dir->z = pos->z - p->z;
        d2 = dir->x * dir->x + dir->y * dir->y + dir->z * dir->z;
        if (d2 < rr) {
            f32 len;
            if (d2 != 0.0f) {
                if (!(d2 >= 0.0f)) {
                    if (!warnedC) {
                        nw4r::db::Warning(warnFile, 0x273, warnFunc);
                        warnedC = true;
                    }
                }
                if (d2 > 0.0f)
                    len = d2 * nw4r::math::FrSqrt(d2);
                else
                    len = 0.0f;
                f32 inv = 1.0f / len;
                dir->x *= inv;
                dir->y *= inv;
                dir->z *= inv;
            } else {
                len = 0.0f;
                dir->z = (f32)(rand() % 200 - 100);
                dir->y = 0.0f;
                dir->x = (f32)(rand() % 200 - 100);
                if (dir->x == 0.0f && dir->z == 0.0f) {
                    dir->x = 0.0f;
                    dir->y = 0.0f;
                    dir->z = 1.0f;
                } else {
                    f32 len2 = dir->y * dir->y + dir->x * dir->x + dir->z * dir->z;
                    if (len2 == 0.0f) {
                        *dir = *(const VEC3*)&ml::CVec3::zero;
                    } else {
                        PSVECNormalize((const Vec*)dir, (Vec*)dir);
                    }
                }
            }
            f32 k = self->field_0x5c - len;
            dir->x *= k;
            dir->y *= k;
            dir->z *= k;
            if (pos->y > p->y) dir->y = 0.0f;
            pos->x += dir->x;
            pos->y += dir->y;
            pos->z += dir->z;
            accN->x += dir->x;
            accN->y += dir->y;
            accN->z += dir->z;
        }
        cnt += 1.0f;
        j++;
    }

    // Average the accumulated point/normal by the processed-contact count
    // and fold the extra normal sum into the scaled-normal slot.
    if (cnt != 0.0f) {
        f32 inv = 1.0f / cnt;
        proc->field_0x0c.x *= inv;
        proc->field_0x0c.y *= inv;
        proc->field_0x0c.z *= inv;
        proc->field_0x18.x *= inv;
        proc->field_0x18.y *= inv;
        proc->field_0x18.z *= inv;
        proc->field_0x24.x += accN->x;
        proc->field_0x24.y += accN->y;
        proc->field_0x24.z += accN->z;
    }
    CColiObj3C* pc = proc;
    pc->vtbl->field_0x08(pc, self->field_0x314);
    self->field_0x8c |= 0x8000;
    return 2;
}

// Sphere-vs-cylinder sweep: test the sphere at self->field_0x50 (radius
// field_0x5c, height field_0x60) against the partner cylinder (axis point
// partner->field_0x04, radius field_0x10). diff = partner centre - sphere
// centre. The sphere centre must lie in the band [-radius, height + radius]
// and within the sum of radii horizontally, otherwise 0. Inside the band the
// contact is radial on the side surface; above/below it the contact sits on
// the cap (or on the sphere surface when farther than the sphere radius).
// On success the contact point/normal are written into the +0x3c proc object
// (point +0x0c, normal +0x18, scaled normal +0x24) and its vtable slot-2
// callback fires with the +0x314 argument; returns 1.
int ColiSweepSphereCylinder(CColiObject* self) {
    CColiCylinder804ABA68* partner =
        (CColiCylinder804ABA68*)self->field_0x00_obj;
    // NOTE (matching): retail lays diff @ sp+0x08 with the conversion
    // doubles @ 0x18/0x20; a scalar-component rewrite of this body was tried
    // and REGRESSED (structural 663->720), so keep the VEC3 + inlined
    // VEC3Sub form.
    VEC3 diff;
    f32 dist2, rsum;  // dist2 declared first -> f31, rsum/pen -> f30
    f32 pen;
    VEC3Sub(&diff, &partner->field_0x04, &self->field_0x50);
    if (diff.y > partner->field_0x10 + self->field_0x60) goto FAIL;
    if (diff.y < -partner->field_0x10) goto FAIL;
    rsum = self->field_0x5c + partner->field_0x10;
    dist2 = diff.z * diff.z + diff.x * diff.x;
    if (rsum * rsum < dist2) goto FAIL;

    // Derive the contact pointers from the proc object (the load stays
    // here and the proc pointer dies immediately -> scratch r4).
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    ml::CVec3* n = &proc->field_0x18;
    ml::CVec3* point = &proc->field_0x0c;

    // Sphere centre inside the cylinder band (0 <= diff.y <= height): radial
    // contact on the side surface.
    if (diff.y > self->field_0x60 || diff.y < 0.0f) goto BEYOND;

    if (dist2 != 0.0f) {
        if (!(dist2 >= 0.0f)) {
            nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
        }
        f32 dist = dist2 <= 0.0f
                       ? 0.0f
                       : dist2 * nw4r::math::FrSqrt(dist2);
        pen = rsum - dist;
        f32 inv = 1.0f / dist;
        n->x = -diff.x * inv;
        n->z = -diff.z * inv;
    } else {
        // Random horizontal direction when the centres coincide.
        f32 rz = (f32)(rand() % 200 - 100);
        f32 rx = (f32)(rand() % 200 - 100);
        n->x = rx;
        n->y = 0.0f;
        n->z = rz;
        if (n->x == 0.0f && n->z == 0.0f) {
            n->x = 0.0f;
            n->y = 0.0f;
            n->z = 1.0f;
        } else {
            f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
            if (len2 == 0.0f) {
                *n = ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)n, (Vec*)n);
            }
        }
        pen = rsum;
    }
    // Contact point on the cylinder side surface (y at the axis point).
    point->x = n->x * partner->field_0x10 + partner->field_0x04.x;
    point->z = n->z * partner->field_0x10 + partner->field_0x04.z;
    point->y = partner->field_0x04.y;
    n->y = 0.0f;
    goto EPILOGUE;

BEYOND:
    // Sphere centre above/below the band: cap contact if the sphere centre
    // is horizontally within its own radius, else sphere-surface contact.
    if (self->field_0x5c * self->field_0x5c < dist2) goto FAR;
    point->x = partner->field_0x04.x;
    point->z = partner->field_0x04.z;
    if (self->field_0x8c & 0x2) {
        // Bit 1 set: normal keeps the sphere radius scale (cap / slanted
        // cap contact with y = 1 uplift).
        if (diff.y > 0.5f * self->field_0x60) {
            // Above the cylinder's top: straight-down normal on the top cap.
            n->x = 0.0f;
            n->y = -1.0f;
            n->z = 0.0f;
            pen = self->field_0x60 + partner->field_0x10 - diff.y;
            point->y = partner->field_0x04.y - partner->field_0x10;
            goto EPILOGUE;
        }
        if (partner->field_0x10 * partner->field_0x10 > dist2) goto AXIS;
        if (dist2 != 0.0f) {
            if (!(dist2 >= 0.0f)) {
                nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
            }
            f32 dist = dist2 <= 0.0f
                           ? 0.0f
                           : dist2 * nw4r::math::FrSqrt(dist2);
            f32 inv = 1.0f / dist;
            n->x = -diff.x * inv;
            n->z = -diff.z * inv;
        } else {
            f32 rz = (f32)(rand() % 200 - 100);
            f32 rx = (f32)(rand() % 200 - 100);
            n->x = rx;
            n->y = 0.0f;
            n->z = rz;
            if (n->x == 0.0f && n->z == 0.0f) {
                n->x = 0.0f;
                n->y = 0.0f;
                n->z = 1.0f;
            } else {
                f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
                if (len2 == 0.0f) {
                    *n = ml::CVec3::zero;
                } else {
                    PSVECNormalize((const Vec*)n, (Vec*)n);
                }
            }
        }
        // Uplift the horizontal normal to y = 1 and re-normalise.
        n->y = 1.0f;
        {
            f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
            if (len2 == 0.0f) {
                *n = ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)n, (Vec*)n);
            }
        }
        goto NEAR_TAIL;
AXIS:
        // Sphere centre horizontally inside the cylinder radius: straight-up
        // axis contact on the top cap.
        n->x = 0.0f;
        n->y = 1.0f;
        n->z = 0.0f;
NEAR_TAIL:
        point->y = partner->field_0x04.y + partner->field_0x10;
        pen = diff.y + partner->field_0x10;
        self->field_0x8c |= 0x8000;
        goto EPILOGUE;
    } else {
        // Bit 1 clear: normal pre-scaled by 8066AE54 * sphere radius, then
        // length-normalised (penetration = pre-normalisation length).
        if (dist2 != 0.0f) {
            if (!(dist2 >= 0.0f)) {
                nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
            }
            f32 dist = dist2 <= 0.0f
                           ? 0.0f
                           : dist2 * nw4r::math::FrSqrt(dist2);
            f32 inv = 1.0f / dist;
            f32 s = 0.2f * (inv * self->field_0x5c);
            n->x = -diff.x * s;
            n->z = -diff.z * s;
        } else {
            f32 rz = (f32)(rand() % 200 - 100);
            f32 rx = (f32)(rand() % 200 - 100);
            n->x = rx;
            n->y = 0.0f;
            n->z = rz;
            if (n->x == 0.0f && n->z == 0.0f) {
                n->x = 0.0f;
                n->y = 0.0f;
                n->z = 1.0f;
            } else {
                f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
                if (len2 == 0.0f) {
                    *n = ml::CVec3::zero;
                } else {
                    PSVECNormalize((const Vec*)n, (Vec*)n);
                }
            }
            n->x *= 0.2f * self->field_0x5c;
            n->z *= 0.2f * self->field_0x5c;
        }
        if (diff.y > 0.5f * self->field_0x60) {
            n->y = -(self->field_0x60 + partner->field_0x10 - diff.y);
            point->y = partner->field_0x04.y - partner->field_0x10;
        } else {
            n->y = diff.y + partner->field_0x10;
            point->y = partner->field_0x04.y + partner->field_0x10;
        }
        double mag = PSVECMag((const Vec*)n);
        pen = (f32)mag;
        f32 inv = 1.0f / (f32)mag;
        VEC3Scale((VEC3*)n, (const VEC3*)n, inv);
        goto EPILOGUE;
    }

FAR:
    // Sphere centre farther than its own radius: pick a point on the sphere
    // surface toward the cylinder axis, then check it against the partner
    // radius (sphere-surface contact when inside).
    if (dist2 != 0.0f) {
        if (!(dist2 >= 0.0f)) {
            nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
        }
        f32 dist = dist2 <= 0.0f
                       ? 0.0f
                       : dist2 * nw4r::math::FrSqrt(dist2);
        f32 inv = 1.0f / dist;
        f32 t = inv * self->field_0x5c;
        diff.x = diff.x * t;
        diff.z = diff.z * t;
    } else {
        f32 rz = (f32)(rand() % 200 - 100);
        f32 rx = (f32)(rand() % 200 - 100);
        diff.y = 0.0f;
        diff.z = rz;
        diff.x = rx;
        if (diff.x == 0.0f && diff.z == 0.0f) {
            diff.x = 0.0f;
            diff.y = 0.0f;
            diff.z = 1.0f;
        } else {
            f32 len2 = diff.y * diff.y + diff.x * diff.x + diff.z * diff.z;
            if (len2 == 0.0f) {
                *(ml::CVec3*)&diff = ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)&diff, (Vec*)&diff);
            }
        }
        diff.x *= self->field_0x5c;
        diff.z *= self->field_0x5c;
    }
    // Candidate contact point on the sphere surface, then re-measure the
    // distance from the cylinder axis point to it.
    if (diff.y > 0.5f * self->field_0x60) {
        diff.y = self->field_0x50.y + self->field_0x60;
    } else {
        diff.y = self->field_0x50.y;
    }
    diff.x += self->field_0x50.x;
    diff.z += self->field_0x50.z;
    VEC3Sub(&diff, &partner->field_0x04, &diff);
    f32 dist2b = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
    if (partner->field_0x10 * partner->field_0x10 < dist2b) return 0;
    if (dist2b != 0.0f) {
        if (!(dist2b >= 0.0f)) {
            nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
        }
        f32 distb = dist2b <= 0.0f
                        ? 0.0f
                        : dist2b * nw4r::math::FrSqrt(dist2b);
        f32 invb = 1.0f / distb;
        n->x = -diff.x * invb;
        n->y = -diff.y * invb;
        n->z = -diff.z * invb;
        pen = partner->field_0x10 - distb;
    } else {
        f32 rz = (f32)(rand() % 200 - 100);
        f32 rx = (f32)(rand() % 200 - 100);
        n->x = rx;
        n->y = 0.0f;
        n->z = rz;
        if (n->x == 0.0f && n->z == 0.0f) {
            n->x = 0.0f;
            n->y = 0.0f;
            n->z = 1.0f;
        } else {
            f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
            if (len2 == 0.0f) {
                *n = ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)n, (Vec*)n);
            }
        }
        pen = partner->field_0x10;
    }
    point->x = n->x * partner->field_0x10 + partner->field_0x04.x;
    point->y = n->y * partner->field_0x10 + partner->field_0x04.y;
    point->z = n->z * partner->field_0x10 + partner->field_0x04.z;
    if (self->field_0x8c & 0x2) self->field_0x8c |= 0x8000;
    goto EPILOGUE;

EPILOGUE:
    // Contact normal scaled by the penetration into +0x24, then the vtable
    // slot-2 callback with the +0x314 argument. The proc is re-read here so
    // the load stays in scratch (retail lwz r3, 0x3c(r28)).
    CColiObj3C* ep = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    ep->field_0x24.x = n->x * pen;
    ep->field_0x24.y = n->y * pen;
    ep->field_0x24.z = n->z * pen;
    ep->vtbl->field_0x08(ep, self->field_0x314);
    return 1;

FAIL:
    return 0;
}

int ColiSweepPointPair(CColiObject* self) {
    CColiPointPairView* partner = (CColiPointPairView*)self->field_0x00_obj;
    return ColiCastSegmentSphere(self, &partner->point04, &partner->point10);
}

// ---------------------------------------------------------------------------
// Clip-sweep test with contact write-back (target ColiSweepClipSegment): when the
// sdata2 gate scale * +0x5c is at least +0x60 the sphere test
// (ColiSweepSegmentSphere) handles it; otherwise the partner's segment (+0x04/+0x10)
// is clipped against the vertical band [y + 0x5c, y + 0x60 - 0x5c] of
// self's +0x50 point (ColiClipSegmentStrip) and the squared distance between the
// clip endpoints is tested against the squared sum of the radii (+0x28,
// +0x5c). On a hit the proc object gets the normal at +0x18, the normal
// scaled by the penetration at +0x24 and the contact point (normal * radius
// + clip start) at +0x0c; flag bit 15 is set from bit 1 and the vtable
// slot-2 callback fires.
// ---------------------------------------------------------------------------
int ColiSweepClipSegment(CColiObject* self) {
    if (2.1f * self->field_0x5c >= self->field_0x60) {
        return ColiSweepSegmentSphere(self);
    }
    CColiSeg2Pt804AA504* partner = (CColiSeg2Pt804AA504*)self->field_0x00_obj;
    // Both clip endpoints start as copies of the +0x50 point; their y
    // components are raised to the band edges afterwards.
    VEC3 a = self->field_0x50;
    VEC3 b = self->field_0x50;
    f32 dy = self->field_0x60 - self->field_0x5c;
    a.y = a.y + self->field_0x5c;
    b.y = b.y + dy;
    VEC3 outA;
    VEC3 outB;
    ColiClipSegmentStrip(&outA, &outB, &partner->field_0x10, &partner->field_0x04,
                  &a, &b);
    VEC3 diff;
    VEC3Sub(&diff, &outB, &outA);
    f32 rsum = self->field_0x5c +
               ((CColiSeg2Pt804AA504*)self->field_0x00_obj)->field_0x28;
    f32 dist2 = VEC3LenSq(&diff);
    if (rsum * rsum < dist2) return 0;
    f32 pen = rsum;
    if (dist2 != 0.0f) {
        if (!(dist2 >= 0.0f)) {
            nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
        }
        f32 dist = dist2 <= 0.0f
                       ? 0.0f
                       : dist2 * nw4r::math::FrSqrt(dist2);
        pen = rsum - dist;
        f32 inv = 1.0f / dist;
        CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
        VEC3Scale((VEC3*)&proc->field_0x18, &diff, inv);
    } else {
        // Random horizontal direction (y = 0) when the clip is degenerate.
        CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
        ml::CVec3* n = &proc->field_0x18;
        f32 rz = (f32)(rand() % 200 - 100);
        f32 rx = (f32)(rand() % 200 - 100);
        n->z = rz;
        n->x = rx;
        n->y = 0.0f;
        if (n->x == 0.0f && n->z == 0.0f) {
            n->x = 0.0f;
            n->y = 0.0f;
            n->z = 1.0f;
        } else {
            f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
            if (len2 == 0.0f) {
                *n = ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)n, (Vec*)n);
            }
        }
    }
    // Penetration-scaled normal first, then the contact point.  The
    // partner/proc pointers are re-derived per statement so MWCC reloads
    // them like retail.
    VEC3Scale(
        (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x24,
        (const VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)
                         ->field_0x18,
        pen);
    VEC3Scale(
        (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x0c,
        (const VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)
                         ->field_0x18,
        ((CColiSeg2Pt804AA504*)self->field_0x00_obj)->field_0x28);
    VEC3Add((VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x0c,
            (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x0c,
            &outA);
    if (self->field_0x8c & 0x2) {
        self->field_0x8c |= 0x8000;
    }
    CColiObj3C* pc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    pc->vtbl->field_0x08(pc, self->field_0x314);
    return 1;
}

// Segment-capsule collision with normal write-back: project self's point
// (+0x44) along its segment direction (+0x68) onto the partner sphere
// (+0x04 centre, +0x10 radius). On a hit, write the contact point
// (point + dir*t) and the contact normal (point - partner centre,
// normalised or zeroed) into the +0x3c proc object and fire its contact
// callback (vtable slot 2). The t parameter is the root of
// |point + dir*t - centre|^2 == r^2 along the segment.
bool ColiTestSegmentCapsule(CColiObject* self) {
    CColiCyl804AA870* partner = (CColiCyl804AA870*)self->field_0x00_obj;
    VEC3 diff;
    VEC3Sub(&diff, &self->field_0x44, &partner->field_0x04);
    f32 dot = VEC3Dot(&diff, &self->field_0x68);
    f32 dist2 = VEC3LenSq(&diff);
    f32 r = partner->field_0x10;
    // Only proceed when the sphere is ahead of the segment start.
    if (!(dist2 - r * r >= 0.0f)) return false;
    if (!(dot >= 0.0f)) return false;
    f32 d = dot * dot - (dist2 - r * r);
    if (!(d > 0.0f)) return false;
    if (!(d >= 0.0f)) {
        nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
    }
    f32 sq = 0.0f;
    if (d > 0.0f) {
        sq = d * nw4r::math::FrSqrt(d);
    }
    f32 t = -dot - sq;
    if (t < 0.0f || self->field_0x308 < t) return false;

    // Contact point: point + dir * t, written into the proc object (reuses
    // the dead diff local, so it keeps the single sp+0x8 slot).
    CColiObj3C* obj = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    VEC3Scale(&diff, &self->field_0x68, t);
    VEC3Add((VEC3*)&obj->field_0x0c, &diff, &self->field_0x44);

    // Contact normal: contact - partner centre, then normalise (or zero it
    // when degenerate).
    obj = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    VEC3Sub((VEC3*)&obj->field_0x18, (VEC3*)&obj->field_0x0c,
            &((CColiCyl804AA870*)self->field_0x00_obj)->field_0x04);
    ml::CVec3* n = &((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x18;
    f32 len2 = n->x * n->x + n->y * n->y + n->z * n->z;
    if (len2 == 0.0f) {
        *n = ml::CVec3::zero;
    } else {
        PSVECNormalize((const Vec*)n, (Vec*)n);
    }

    // Fire the contact callback (vtable slot 2) with the +0x314 arg.
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->vtbl->field_0x08(proc, self->field_0x314);
    return true;
}

// ---------------------------------------------------------------------------
// Cylinder clip with contact write-back (target ColiSweepCylinderClip): the
// partner's centre (+0x04) and its y-band offsets (+0x14 upper, +0x18
// lower) form the two clip segment points passed to ColiClipStripRadius along
// with self's +0x44/+0x50 points and the partner radius (+0x10). When the
// clip reports a hit the contact normal is derived from the clip point and
// the segment points (up/down for exact y matches, radial otherwise, or
// randomized when degenerate) and the vtable slot-2 callback fires.
// ---------------------------------------------------------------------------
int ColiSweepCylinderClip(CColiObject* self) {
    CColiCylinder804ABA68* c = (CColiCylinder804ABA68*)self->field_0x00_obj;
    // Two clip points: the cylinder centre raised by the upper/lower y
    // bounds. Component-wise assignment in x/y/z order keeps each value in
    // a register so both vectors are stored straight from them (retail).
    VEC3 clipA;
    VEC3 clipB;
    clipA.x = c->field_0x04.x;
    clipA.y = c->field_0x04.y;
    clipA.z = c->field_0x04.z;
    clipB.x = clipA.x;
    clipB.y = clipA.y;
    clipB.z = clipA.z;
    clipA.y += c->field_0x14;
    clipB.y += c->field_0x18;
    if (ColiClipStripRadius(&self->field_0x44, &self->field_0x50, &clipA, &clipB,
                      (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)
                           ->field_0x0c,
                      c->field_0x10) == 0) {
        return 0;
    }
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    if (clipA.y == proc->field_0x0c.y) {
        proc->field_0x18.x = 0.0f;
        proc->field_0x18.y = 1.0f;
        proc->field_0x18.z = 0.0f;
    } else if (clipB.y == proc->field_0x0c.y) {
        proc->field_0x18.x = 0.0f;
        proc->field_0x18.y = -1.0f;
        proc->field_0x18.z = 0.0f;
    } else {
        // Radial normal: measured from the lower clip point.
        f32 dz = proc->field_0x0c.z - clipB.z;
        f32 dx = proc->field_0x0c.x - clipB.x;
        f32 dist2 = dz * dz + dx * dx;
        if (dist2 != 0.0f) {
            if (!(dist2 >= 0.0f)) {
                nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
            }
            f32 dist = dist2 <= 0.0f
                           ? 0.0f
                           : dist2 * nw4r::math::FrSqrt(dist2);
            f32 inv = 1.0f / dist;
            CColiObj3C* p3 = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
            p3->field_0x18.x = dx * inv;
            p3->field_0x18.y = 0.0f;
            p3->field_0x18.z = dz * inv;
        } else {
            // Random horizontal direction (y = 0) when the clip is degenerate.
            ml::CVec3* n = &proc->field_0x18;
            f32 rz = (f32)(rand() % 200 - 100);
            f32 rx = (f32)(rand() % 200 - 100);
            n->x = rx;
            n->y = 0.0f;
            n->z = rz;
            if (n->x == 0.0f && n->z == 0.0f) {
                n->x = 0.0f;
                n->y = 0.0f;
                n->z = 1.0f;
            } else {
                f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
                if (len2 == 0.0f) {
                    *n = ml::CVec3::zero;
                } else {
                    PSVECNormalize((const Vec*)n, (Vec*)n);
                }
            }
        }
    }
    proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->vtbl->field_0x08(proc, self->field_0x314);
    return 1;
}

// Capsule (segment Q..R with radius) vs self capsule (points 0x44..0x50,
// contact normal basis at 0x68): closest approach of the two axis segments;
// on hit the contact point/normal are written through the +0x3c processor
// and its slot-2 callback fires. Endcap hits slide the contact along self's
// own normal basis; interior hits measure penetration along the partner
// sweep direction instead.
int ColiSweepCapsulePair(CColiObject* self) {
    CColiSegObj804AAD90* o = (CColiSegObj804AAD90*)self->field_0x00_obj;
    // Diff axes relative to Q, kept as one contiguous array so MWCC spills
    // them to a single stack block addressed via hoisted base pointers
    // (retail): d[0]=C=P50-P44, d[1]=A=P44-Q, d[2]=B=R-Q.
    VEC3 d[3];
    d[1].x = self->field_0x44.x - o->field_0x04.x;
    d[1].y = self->field_0x44.y - o->field_0x04.y;
    d[2].x = o->field_0x10.x - o->field_0x04.x;
    d[2].y = o->field_0x10.y - o->field_0x04.y;
    d[1].z = self->field_0x44.z - o->field_0x04.z;
    d[2].z = o->field_0x10.z - o->field_0x04.z;
    d[0].x = self->field_0x50.x - self->field_0x44.x;
    d[0].y = self->field_0x50.y - self->field_0x44.y;
    d[0].z = self->field_0x50.z - self->field_0x44.z;
    const VEC3& A = d[1];
    const VEC3& B = d[2];
    const VEC3& C = d[0];

    f32 AB = A.x * B.x + A.y * B.y + A.z * B.z;
    f32 BB = B.x * B.x + B.y * B.y + B.z * B.z;
    f32 CB = C.x * B.x + C.y * B.y + C.z * B.z;
    // Early outs: both self endpoints strictly beyond one end of B.
    if (AB < 0.0f && AB + CB < 0.0f) return 0;
    if (AB > BB && AB + CB > BB) return 0;

    f32 CC = C.x * C.x + C.y * C.y + C.z * C.z;
    f32 AA = A.x * A.x + A.y * A.y + A.z * A.z;
    f32 AC = A.x * C.x + A.y * C.y + A.z * C.z;

    f32 rad = o->field_0x28;
    // Infinite-line closest approach; near-parallel axes are rejected.
    f32 denom = BB * CC - CB * CB;
    if ((f32)__fabs(denom) < 0.00001f) return 0;
    f32 discBase = BB * (AA - rad * rad) - AB * AB;
    f32 t1 = BB * AC - CB * AB;
    f32 disc = t1 * t1 - discBase;
    f32 sq = 0.0f;
    if (!(disc >= 0.0f)) {
        nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
    }
    if (disc > 0.0f) {
        sq = disc * nw4r::math::FrSqrt(disc);
    }
    f32 t = (-t1 - sq) / denom;
    f32 proj = t * CB + AB;
    if (proj < 0.0f) {
        // ---- Q-endcap resolution -------------------------------------
        CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
        // V = P44-Q; solve |V + k*N|^2 = r^2 for the approach distance.
        f32 vx = self->field_0x44.x - o->field_0x04.x;
        f32 vy = self->field_0x44.y - o->field_0x04.y;
        f32 vz = self->field_0x44.z - o->field_0x04.z;
        f32 vn = vx * self->field_0x68.x + vy * self->field_0x68.y +
                 vz * self->field_0x68.z;
        f32 vv = vx * vx + vy * vy + vz * vz;
        f32 c0 = vv - rad * rad;
        // Outside and receding: no hit.
        if (c0 >= 0.0f && vn >= 0.0f) return 0;
        f32 d2 = vn * vn - c0;
        f32 sq2 = 0.0f;
        if (!(d2 >= 0.0f)) {
            nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
        }
        if (d2 > 0.0f) {
            sq2 = d2 * nw4r::math::FrSqrt(d2);
        }
        f32 k = -vn - sq2;
        if (k < 0.0f) return 0;
        if (self->field_0x308 < k) return 0;
        proc->field_0x0c.x = self->field_0x44.x + self->field_0x68.x * k;
        proc->field_0x0c.y = self->field_0x44.y + self->field_0x68.y * k;
        proc->field_0x0c.z = self->field_0x44.z + self->field_0x68.z * k;
        proc->field_0x18.x = proc->field_0x0c.x - o->field_0x04.x;
        proc->field_0x18.y = proc->field_0x0c.y - o->field_0x04.y;
        proc->field_0x18.z = proc->field_0x0c.z - o->field_0x04.z;
        ml::CVec3* n = &proc->field_0x18;
        f32 len2 = n->x * n->x + n->y * n->y + n->z * n->z;
        if (len2 == 0.0f) {
            *n = ml::CVec3::zero;
        } else {
            PSVECNormalize((const Vec*)n, (Vec*)n);
        }
        proc->vtbl->field_0x08(proc, self->field_0x314);
        return 1;
    }
    if (proj > BB) {
        // ---- R-endcap resolution (mirror of the Q case) ---------------
        CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
        f32 vx = self->field_0x44.x - o->field_0x10.x;
        f32 vy = self->field_0x44.y - o->field_0x10.y;
        f32 vz = self->field_0x44.z - o->field_0x10.z;
        f32 vn = vx * self->field_0x68.x + vy * self->field_0x68.y +
                 vz * self->field_0x68.z;
        f32 vv = vx * vx + vy * vy + vz * vz;
        f32 c0 = vv - rad * rad;
        if (c0 >= 0.0f && vn >= 0.0f) return 0;
        f32 d2 = vn * vn - c0;
        f32 sq2 = 0.0f;
        if (!(d2 >= 0.0f)) {
            nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
        }
        if (d2 > 0.0f) {
            sq2 = d2 * nw4r::math::FrSqrt(d2);
        }
        f32 k = -vn - sq2;
        if (k < 0.0f) return 0;
        if (self->field_0x308 < k) return 0;
        proc->field_0x0c.x = self->field_0x44.x + self->field_0x68.x * k;
        proc->field_0x0c.y = self->field_0x44.y + self->field_0x68.y * k;
        proc->field_0x0c.z = self->field_0x44.z + self->field_0x68.z * k;
        proc->field_0x18.x = proc->field_0x0c.x - o->field_0x10.x;
        proc->field_0x18.y = proc->field_0x0c.y - o->field_0x10.y;
        proc->field_0x18.z = proc->field_0x0c.z - o->field_0x10.z;
        ml::CVec3* n = &proc->field_0x18;
        f32 len2 = n->x * n->x + n->y * n->y + n->z * n->z;
        if (len2 == 0.0f) {
            *n = ml::CVec3::zero;
        } else {
            PSVECNormalize((const Vec*)n, (Vec*)n);
        }
        proc->vtbl->field_0x08(proc, self->field_0x314);
        return 1;
    }
    // ---- Interior: contact lies between the two self points ----------
    if (t < 0.0f) return 0;
    if (t > 1.0f) return 0;
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->field_0x0c.x = self->field_0x44.x + C.x * t;
    proc->field_0x0c.y = self->field_0x44.y + C.y * t;
    proc->field_0x0c.z = self->field_0x44.z + C.z * t;
    // Penetration depth of the contact along the partner sweep direction,
    // clamped to the unit interval, gives the closest point on the partner.
    f32 dx = proc->field_0x0c.x - o->field_0x04.x;
    f32 dy = proc->field_0x0c.y - o->field_0x04.y;
    f32 dz = proc->field_0x0c.z - o->field_0x04.z;
    f32 s = (dx * o->field_0x1c.x + dy * o->field_0x1c.y +
             dz * o->field_0x1c.z) /
            o->field_0x2c;
    if (s < 0.0f) {
        s = 0.0f;
    }
    if (s > 1.0f) {
        s = 1.0f;
    }
    f32 cx = o->field_0x1c.x * s + o->field_0x04.x;
    f32 cy = o->field_0x1c.y * s + o->field_0x04.y;
    f32 cz = o->field_0x1c.z * s + o->field_0x04.z;
    proc->field_0x18.x = proc->field_0x0c.x - cx;
    proc->field_0x18.y = proc->field_0x0c.y - cy;
    proc->field_0x18.z = proc->field_0x0c.z - cz;
    ml::CVec3* n = &proc->field_0x18;
    f32 len2 = n->x * n->x + n->y * n->y + n->z * n->z;
    if (len2 == 0.0f) {
        *n = ml::CVec3::zero;
    } else {
        PSVECNormalize((const Vec*)n, (Vec*)n);
    }
    proc->vtbl->field_0x08(proc, self->field_0x314);
    return 1;
}

int ColiClipPartnerBox(CColiObject* self) {
    CColiAabbPartnerView* partner = (CColiAabbPartnerView*)self->field_0x00_obj;
    return ColiCastRayAabb(self, &partner->f64, partner->mat04, partner->mat34);
}

// Sweep pass (retail ColiProcessBoxTree): transform both self points into the
// partner frame, fold them into per-kind min/max bounds, clear the visited
// bitset, re-base the 0x14-stride record array and run the top record's
// A/B child recursion (group records enumerate their members via
// ColiVisitGroupMember, other records recurse via ColiTraverseRecordTree). Returns 2 when
// the sweep registered a hit (+0x80 counter), else 0.
int ColiProcessBoxTree(CColiObject* self) {
    PSMTXMultVec((const f32(*)[4])((u8*)self->field_0x00_obj + 0x34),
                 (const Vec*)&self->field_0x44, (Vec*)&self->field_0x2d8);
    PSMTXMultVec((const f32(*)[4])((u8*)self->field_0x00_obj + 0x34),
                 (const Vec*)&self->field_0x50, (Vec*)&self->field_0x2e4);

    // Fold the transformed point pair into per-axis max (0x2f0) / min
    // (0x2fc) bounds; compare orientation matches retail's fcmpo/ble shape.
    if (self->field_0x2e4[0] >= self->field_0x2d8[0]) {
        self->field_0x2f0[0] = self->field_0x2e4[0];
        self->field_0x2fc[0] = self->field_0x2d8[0];
    } else {
        self->field_0x2f0[0] = self->field_0x2d8[0];
        self->field_0x2fc[0] = self->field_0x2e4[0];
    }
    if (self->field_0x2e4[1] >= self->field_0x2d8[1]) {
        self->field_0x2f0[1] = self->field_0x2e4[1];
        self->field_0x2fc[1] = self->field_0x2d8[1];
    } else {
        self->field_0x2f0[1] = self->field_0x2d8[1];
        self->field_0x2fc[1] = self->field_0x2e4[1];
    }
    if (self->field_0x2e4[2] >= self->field_0x2d8[2]) {
        self->field_0x2f0[2] = self->field_0x2e4[2];
        self->field_0x2fc[2] = self->field_0x2d8[2];
    } else {
        self->field_0x2f0[2] = self->field_0x2d8[2];
        self->field_0x2fc[2] = self->field_0x2e4[2];
    }

    CColiSweepCtrl* ctrl = sColiSweepControl;
    u32* visited = sColiVisitedIds;
    memset(visited, 0, ((ctrl->field_0x08 >> 5) + 1) * 4);
    sColiCurrentTriangle =
        (ml::coli::CColiObject*)((u8*)sColiTrianglesBase + ctrl->field_0x00 * 0x14);
    self->field_0x80 = 0;
    VEC3Sub(&self->field_0x68, (const VEC3*)self->field_0x2e4,
            (const VEC3*)self->field_0x2d8);

    CColiRec16* rec = &((CColiRec16*)sColiRecords)[ctrl->field_0x04];
    if (rec->field_0x0c == 3) {
        // Group: mark each member id as visited and process it. The loop
        // keeps both the counter and a walking pointer (retail shape).
        u16* arr = (u16*)((u8*)sColiCurrentObject + rec->field_0x00_off);
        u16 count = rec->field_0x0e;
        int i = 0;
        while (i < count) {
            u16 id = *arr;
            u32 bit = 1u << (id & 31);
            u32* word = &visited[id >> 5];
            if ((*word & bit) == 0) {
                *word |= bit;
                ColiVisitGroupMember(self, *arr);
            }
            i++;
            arr++;
        }
    } else {
        // A: the record's sphere within self's box at the record's kind.
        if (self->field_0x2fc[rec->field_0x0c] <=
                rec->field_0x04 + rec->field_0x08 &&
            self->field_0x2f0[rec->field_0x0c] >= rec->field_0x04 &&
            rec->field_0x00 != 0) {
            CColiRec16* sub = &((CColiRec16*)sColiRecords)[rec->field_0x00];
            if (sub->field_0x0c == 3) {
                u16* arr = (u16*)((u8*)sColiCurrentObject + sub->field_0x00_off);
                u16 count = sub->field_0x0e;
                int i = 0;
                while (i < count) {
                    u16 id = *arr;
                    u32 bit = 1u << (id & 31);
                    u32* word = &visited[id >> 5];
                    if ((*word & bit) == 0) {
                        *word |= bit;
                        ColiVisitGroupMember(self, *arr);
                    }
                    i++;
                    arr++;
                }
            } else {
                if (self->field_0x2fc[sub->field_0x0c] <=
                        sub->field_0x04 + sub->field_0x08 &&
                    self->field_0x2f0[sub->field_0x0c] >= sub->field_0x04 &&
                    sub->field_0x00 != 0) {
                    ColiTraverseRecordTree(
                        self, &((CColiRec16*)sColiRecords)[sub->field_0x00]);
                }
                if (self->field_0x2fc[sub->field_0x0c] <= sub->field_0x04 &&
                    self->field_0x2f0[sub->field_0x0c] >=
                        sub->field_0x04 - sub->field_0x08 &&
                    sub->field_0x02 != 0) {
                    ColiTraverseRecordTree(
                        self, &((CColiRec16*)sColiRecords)[sub->field_0x02]);
                }
            }
        }
        // B: the record's point within the shrunken box at its kind.
        if (self->field_0x2fc[rec->field_0x0c] <= rec->field_0x04 &&
            self->field_0x2f0[rec->field_0x0c] >=
                rec->field_0x04 - rec->field_0x08 &&
            rec->field_0x02 != 0) {
            CColiRec16* sub2 = &((CColiRec16*)sColiRecords)[rec->field_0x02];
            if (sub2->field_0x0c == 3) {
                u16* arr = (u16*)((u8*)sColiCurrentObject + sub2->field_0x00_off);
                u16 count = sub2->field_0x0e;
                int i = 0;
                while (i < count) {
                    u16 id = *arr;
                    u32 bit = 1u << (id & 31);
                    u32* word = &visited[id >> 5];
                    if ((*word & bit) == 0) {
                        *word |= bit;
                        ColiVisitGroupMember(self, *arr);
                    }
                    i++;
                    arr++;
                }
            } else {
                if (self->field_0x2fc[sub2->field_0x0c] <=
                        sub2->field_0x04 + sub2->field_0x08 &&
                    self->field_0x2f0[sub2->field_0x0c] >= sub2->field_0x04 &&
                    sub2->field_0x00 != 0) {
                    ColiTraverseRecordTree(
                        self, &((CColiRec16*)sColiRecords)[sub2->field_0x00]);
                }
                if (self->field_0x2fc[sub2->field_0x0c] <= sub2->field_0x04 &&
                    self->field_0x2f0[sub2->field_0x0c] >=
                        sub2->field_0x04 - sub2->field_0x08 &&
                    sub2->field_0x02 != 0) {
                    ColiTraverseRecordTree(
                        self, &((CColiRec16*)sColiRecords)[sub2->field_0x02]);
                }
            }
        }
    }
    return self->field_0x80 != 0 ? 2 : 0;
}

// Inner-sphere test: true when the squared distance between self's point
// (+0x44) and the partner's point (+0x04) is within the partner's own
// squared radius (+0x10) - no self-radius term. Same VEC3Sub/VEC3LenSq
// paired-single lowering as ColiTestSphereOverlap.
bool ColiTestSphereContains(CColiObject* self) {
    CColiSphere804ABCA4* o = (CColiSphere804ABCA4*)self->field_0x00_obj;
    VEC3 diff;
    VEC3Sub(&diff, &self->field_0x44, &o->field_0x04);
    return o->field_0x10 * o->field_0x10 >= VEC3LenSq(&diff);
}

// (ColiTestSphereContains defined below, after CColiSphere804ABCA4)

// Cylinder-overlap test: true when the horizontal squared distance from
// self's point (+0x44) to the partner's centre (+0x04) is within the
// partner's squared radius (+0x10) and the vertical offset lies between
// the partner's y bounds (+0x14 upper, +0x18 lower). VEC3Sub lowers to
// the retail paired-single (psq_l/ps_sub/psq_st) sequence.
bool ColiTestCylinderContains(CColiObject* self) {
    CColiCylinder804ABA68* other = (CColiCylinder804ABA68*)self->field_0x00_obj;
    VEC3 diff;
    VEC3Sub(&diff, &self->field_0x44, &other->field_0x04);
    if (diff.y <= other->field_0x14 && diff.y >= other->field_0x18) {
        // Squared horizontal distance vs squared radius; the dist
        // expression is evaluated first so the r^2 fmuls lands between the
        // dx^2 and the fmadds (retail's schedule).
        f32 dist = diff.x * diff.x + diff.z * diff.z;
        if (other->field_0x10 * other->field_0x10 >= dist) {
            return true;
        }
    }
    return false;
}

// Capsule test: project self's point (+0x44) onto the partner's segment
// (base +0x04, direction +0x1c, param clamped to [0,1] via length^2 +0x2c),
// then compare the squared distance to the closest point against the squared
// radius (+0x28). VEC3Sub/VEC3Dot/VEC3Scale/VEC3Add/VEC3LenSq lower to the
// retail paired-single sequences.
bool ColiTestCapsule(CColiObject* self) {
    CColiSegment804ABAF0* o = (CColiSegment804ABAF0*)self->field_0x00_obj;
    VEC3 d;
    VEC3 v;
    VEC3Sub(&d, &self->field_0x44, &o->field_0x04);
    f32 t = clamp01(VEC3Dot(&o->field_0x1c, &d) / o->field_0x2c);
    o = (CColiSegment804ABAF0*)self->field_0x00_obj;
    VEC3Scale(&v, &o->field_0x1c, t);
    VEC3Add(&v, &v, &o->field_0x04);
    VEC3Sub(&d, &self->field_0x44, &v);
    return o->field_0x28 * o->field_0x28 >= VEC3LenSq(&d);
}

// Partner transform AABB test: the partner's +0x34 matrix maps self's point
// (+0x44) into the local frame, then each axis of the result is checked
// against the partner's half-extents at +0x64/+0x68/+0x6c (|axis| <= extent).
bool ColiTestPointInXfrmBox(CColiObject* self) {
    CColiXfrm804ABBF4* obj = (CColiXfrm804ABBF4*)self->field_0x00_obj;
    VEC3 out;
    PSMTXMultVec(obj->field_0x34, self->field_0x44, out);
    obj = (CColiXfrm804ABBF4*)self->field_0x00_obj;
    if (obj->field_0x64 < out.x || -obj->field_0x64 > out.x) return false;
    if (obj->field_0x68 < out.y || -obj->field_0x68 > out.y) return false;
    if (obj->field_0x6c < out.z || -obj->field_0x6c > out.z) return false;
    return true;
}

// Sphere-overlap test: true when the squared distance between self's point
// (+0x44) and the partner's point (+0x04) is within the squared sum of the
// two radii (+0x10, +0x5c). VEC3Sub/VEC3LenSq lower to the retail
// paired-single sequence (psq_l/ps_sub/psq_st, ps_mul/ps_madd/ps_sum0).
bool ColiTestSphereOverlap(CColiObject* self) {
    CColiSphere804ABCA4* o = (CColiSphere804ABCA4*)self->field_0x00_obj;
    VEC3 diff;
    // `f32 r = o->field_0x10 + self->field_0x5c;` makes MWCC coalesce the load
    // with r and colour r into f1 (retail keeps the sum in f4 and the load in
    // f2); computing the sum in two statements moves it to f4 like retail and
    // leaves only the paired-single work registers rotated (12/32 insns).
    f32 r = o->field_0x10;
    r += self->field_0x5c;
    VEC3Sub(&diff, &self->field_0x44, &o->field_0x04);
    return r * r >= VEC3LenSq(&diff);
}

// Cylinder-capped sphere test: clamp self's point (+0x44) y-coordinate into
// the partner's [centre.y + lower, centre.y + upper] band, then test the
// squared distance against the squared sum of the partner radius (+0x10) and
// self's scalar (+0x5c). Mirrors ColiTestSphereOverlap with the clamped point;
// VEC3Sub/VEC3LenSq lower to the retail paired-single sequence.
bool ColiTestCappedSphere(CColiObject* self) {
    CColiObject* other = self->field_0x00_obj;
    CColiCylinder804ABA68* obj = (CColiCylinder804ABA68*)other;
    VEC3 v;
    VEC3 diff;
    v.x = obj->field_0x04.x;
    v.y = obj->field_0x04.y;
    v.z = obj->field_0x04.z;
    if (v.y + obj->field_0x14 <= self->field_0x44.y) {
        v.y = v.y + obj->field_0x14;
    } else {
        f32 lo = v.y + obj->field_0x18;
        if (lo >= self->field_0x44.y) {
            v.y = lo;
        } else {
            v.y = self->field_0x44.y;
        }
    }
    VEC3Sub(&diff, &self->field_0x44, &v);
    f32 pr = ((CColiSphere804ABCA4*)self->field_0x00_obj)->field_0x10;
    // Different struct view for the radius read: retail does NOT merge this
    // pointer load with the clamp section's (TBAA barrier -> tail reloads
    // self->field_0x00 into a fresh register).
    return (pr + self->field_0x5c) * (pr + self->field_0x5c) >=
           VEC3LenSq(&diff);
}

// Sphere test against the partner's point pair: squared distance from
// self's point (+0x44) to the partner's +0x04 point, then to its +0x10
// point, each within the squared sum of the partner +0x28 scalar and
// self's +0x5c radius. Mirrors ColiTestSphereOverlap with the second point.
bool ColiTestSpherePointPair(CColiObject* self) {
    CColiCylinder804ABA68* obj = (CColiCylinder804ABA68*)self->field_0x00_obj;
    f32 r = obj->field_0x28 + self->field_0x5c;
    VEC3 diff1;
    VEC3 diff2;
    VEC3Sub(&diff1, &self->field_0x44, &obj->field_0x04);
    if (r * r >= VEC3LenSq(&diff1)) {
        return true;
    }
    VEC3Sub(&diff2, &self->field_0x44, (VEC3*)&obj->field_0x10);
    return r * r >= VEC3LenSq(&diff2);
}

// Sphere-overlap test against the contact partner: squared distance from
// self's point (+0x44) to the partner's point rows (+0x10/+0x20/+0x30) is
// within the squared sum of the partner scalar (+0x70) and self's radius
// (+0x5c). Mirrors ColiTestSphereOverlap with the v built from the partner rows.
bool ColiTestPartnerRows(CColiObject* self) {
    CColiContactObj* obj = (CColiContactObj*)self->field_0x00_obj;
    // Scalars named up-front so their loads schedule early (retail keeps
    // +0x70 in f4 across the sub/len-sequence).
    f32 pr = obj->field_0x70;
    VEC3 v(obj->field_0x10, obj->field_0x20, obj->field_0x30);
    VEC3 diff;
    VEC3Sub(&diff, &self->field_0x44, &v);
    f32 r = pr + self->field_0x5c;
    return r * r >= VEC3LenSq(&diff);
}

// Sphere/cone test against the cylinder partner: returns true when the
// squared distance from self's point (+0x44) to the partner centre (+0x04)
// is within the partner's squared radius (+0x10), or within the squared sum
// of the partner radius and self's scalar (+0x5c) AND the azimuth of the
// offset vector (Atan2FIdx of x/z) scaled by the FIdx constant, offset by
// +0x64 and wrapped into [-pi, pi], lies within the +0x60 bound.
bool ColiTestSphereCone(CColiObject* self) {
    CColiCylinder804ABA68* other = (CColiCylinder804ABA68*)self->field_0x00_obj;
    VEC3 diff = other->field_0x04 - self->field_0x44;
    f32 r = other->field_0x10;
    f32 dist2 = VEC3LenSq(&diff);
    if (r * r >= dist2) return true;
    f32 rs = r + self->field_0x5c;
    if (rs * rs >= dist2) {
        // Split so the scale-constant load lands immediately after the
        // Atan2FIdx call and the phase-offset load follows it (retail order).
        f32 scaled = 0.024543693f *
                     nw4r::math::Atan2FIdx(diff.x, diff.z);
        f32 ang = scaled - self->field_0x64;
        while (ml::pi <= ang) ang -= ml::tau;
        while (ang < -ml::pi) ang += ml::tau;
        if (-self->field_0x60 <= ang && ang <= self->field_0x60) {
            return true;
        }
    }
    return false;
}

// Cylinder-with-angle test: clamp self's point y (+0x48) into the partner's
// vertical band [centre.y + lower, centre.y + upper], then accept when the
// squared distance from the clamped point to self's point (+0x44) is within
// the partner's squared radius, or within the squared sum of the partner
// radius and self's scalar (+0x5c) AND the azimuth (Atan2FIdx of x/z scaled
// by the FIdx constant, offset by +0x64, wrapped into [-pi, pi]) lies within
// the +0x60 bound. Mirrors ColiTestSphereCone with the clamped point.
bool ColiTestCappedCone(CColiObject* self) {
    CColiCylinder804ABA68* other = (CColiCylinder804ABA68*)self->field_0x00_obj;
    VEC3 v;
    v.x = other->field_0x04.x;
    v.y = other->field_0x04.y;
    v.z = other->field_0x04.z;
    if (v.y + other->field_0x14 <= self->field_0x44.y) {
        v.y = v.y + other->field_0x14;
    } else {
        f32 lo = v.y + other->field_0x18;
        if (lo >= self->field_0x44.y) {
            v.y = lo;
        } else {
            v.y = self->field_0x44.y;
        }
    }
    VEC3 diff = v - self->field_0x44;
    f32 dist2 = VEC3LenSq(&diff);
    // Partner pointer re-read so it does not survive across the block.
    f32 r = ((CColiCylinder804ABA68*)self->field_0x00_obj)->field_0x10;
    if (r * r >= dist2) return true;
    f32 rs = r + self->field_0x5c;
    if (rs * rs < dist2) return false;
    // Split so the scale-constant load lands immediately after the
    // Atan2FIdx call and the phase-offset load follows it (retail order).
    f32 scaled = 0.024543693f *
                 nw4r::math::Atan2FIdx(diff.x, diff.z);
    f32 ang = scaled - self->field_0x64;
    while (ml::pi <= ang) ang -= ml::tau;
    while (ang < -ml::pi) ang += ml::tau;
    if (-self->field_0x60 <= ang && ang <= self->field_0x60) return true;
    return false;
}

// Sphere-or-cone test against both partner points (+0x04 then +0x10): for
// each point, accept when the squared distance from self's point (+0x44) is
// within the partner's squared radius (+0x28), or within the squared sum of
// the partner radius and self's radius (+0x5c) AND the angle gate passes.
// The partner pointer is re-read from self->field_0x00 for each point so it
// never survives the Atan2FIdx call (retail reloads it in block 2).
bool ColiTestDualPointCone(CColiObject* self) {
    CColiCylinder804ABA68* obj = (CColiCylinder804ABA68*)self->field_0x00_obj;

    VEC3 diff;
    VEC3Sub(&diff, &obj->field_0x04, &self->field_0x44);
    f32 r = obj->field_0x28;
    f32 r2 = r * r;
    f32 dist2 = VEC3LenSq(&diff);
    bool hit =
        r2 >= dist2 ||
        ((r + self->field_0x5c) * (r + self->field_0x5c) >= dist2 &&
         angleOK804AC198(self, &diff));
    if (hit) return true;

    obj = (CColiCylinder804ABA68*)self->field_0x00_obj;
    VEC3 diff2;
    VEC3Sub(&diff2, (VEC3*)&obj->field_0x10, &self->field_0x44);
    r = obj->field_0x28;
    r2 = r * r;
    dist2 = VEC3LenSq(&diff2);
    if (r2 >= dist2 ||
        ((r + self->field_0x5c) * (r + self->field_0x5c) >= dist2 &&
         angleOK804AC198(self, &diff2))) {
        return true;
    }
    return false;
}

// Sphere/cone test against the contact partner: returns true when the
// squared distance from self's point (+0x44) to the partner's point rows
// (+0x10/+0x20/+0x30) is within the partner's squared scalar (+0x70), or
// within the squared sum of the partner scalar and self's radius (+0x5c)
// AND the azimuth of the offset vector (Atan2FIdx of x/z) scaled by the
// FIdx constant, offset by +0x64 and wrapped into [-pi, pi], lies within
// the +0x60 bound.
bool ColiTestPartnerCone(CColiObject* self) {
    CColiContact804AC3B0* obj = (CColiContact804AC3B0*)self->field_0x00_obj;
    VEC3 v(obj->field_0x10, obj->field_0x20, obj->field_0x30);
    // r hoisted to right after the fill so its load lands where retail's
    // lfs f4 sits (between the partner stores and the paired reload).
    f32 r = obj->field_0x70;
    VEC3 diff;
    VEC3Sub(&diff, &v, &self->field_0x44);
    // r2 computed here so the fmuls still lands after the xy reload
    // (retail interleaves it inside the VEC3Sub schedule).
    f32 r2 = r * r;
    f32 dist2 = VEC3LenSq(&diff);
    if (r2 >= dist2) return true;
    f32 rs = r + self->field_0x5c;
    if (rs * rs >= dist2) {
        // Atan2FIdx result on the left of the multiply so the sdata2 scale
        // constant is loaded only after the call returns (retail order);
        // phase-offset load follows it, then the pi constants.
        f32 scaled =
            nw4r::math::Atan2FIdx(diff.x, diff.z) * 0.024543693f;
        f32 ang = scaled - self->field_0x64;
        while (ml::pi <= ang) ang -= ml::tau;
        while (ang < -ml::pi) ang += ml::tau;
        if (-self->field_0x60 <= ang && ang <= self->field_0x60) return true;
    }
    return false;
}

// Delegates to the contact clip helper, describing the partner object's
// segment from its centre (+4) and radius (+0x10) fields.
int ColiClipCentreRadius(CColiObject* self) {
    CColiCylinder804ABA68* partner = (CColiCylinder804ABA68*)self->field_0x00_obj;
    f32 radius = partner->field_0x10;
    const VEC3* seg = &partner->field_0x04;
    return ColiClipContactPoint((CColiContactObj*)self, seg, radius);
}

// Sample the partner's point (+0x04) into v, clamp v.y so the caller's
// +0x48 scalar lies inside [v.y + field_0x18, v.y + field_0x14], then hand
// the clamped segment to the clip helper along with the partner radius
// (+0x10). The VEC3 fields are written component-wise so MWCC keeps v.y
// live in a register for the clamping adds (retail's f2).
void ColiClipClampedSegment(CColiObject* self) {
    CColiCylinder804ABA68* obj = (CColiCylinder804ABA68*)self->field_0x00_obj;
    VEC3 v;
    v.x = obj->field_0x04.x;
    v.y = obj->field_0x04.y;
    v.z = obj->field_0x04.z;
    if (v.y + obj->field_0x14 <= self->field_0x44.y) {
        v.y = v.y + obj->field_0x14;
    } else {
        f32 hi = v.y + obj->field_0x18;
        if (hi >= self->field_0x44.y) {
            v.y = hi;
        } else {
            v.y = self->field_0x44.y;
        }
    }
    ColiClipContactPoint((CColiContactObj*)self, &v,
                  ((CColiCylinder804ABA68*)self->field_0x00_obj)->field_0x10);
}

// Point-pair clip gate: run the contact clip helper (ColiClipContactPoint) against
// the partner's +0x04 point; when it clips (non-zero), retry with the
// partner's +0x10 point and forward its status. The scalar +0x28 feeds the
// helper's radius argument both times, re-read through a fresh cast so the
// partner pointer is reloaded per call (retail's two lwz r4, 0(r31)).
int ColiClipDualSegment(CColiObject* self) {
    CColiCylinder804ABA68* obj = (CColiCylinder804ABA68*)self->field_0x00_obj;
    if (ColiClipContactPoint((CColiContactObj*)self, &obj->field_0x04,
                      obj->field_0x28) != 0) {
        return 1;
    }
    obj = (CColiCylinder804ABA68*)self->field_0x00_obj;
    return ColiClipContactPoint((CColiContactObj*)self, (const VEC3*)&obj->field_0x10,
                         obj->field_0x28);
}

void ColiClipSampledRows(CColiContactObj* self) {
    // Sample the partner's point rows (+0x10/+0x20/+0x30) plus the scalar at
    // +0x70, then ask the clip helper to classify the segment. The VEC3
    // 3-float ctor inlines to loads z,y,x into f2,f1,f0 then ascending stores.
    CColiContactObj* obj = self->field_0x00;
    VEC3 v(obj->field_0x10, obj->field_0x20, obj->field_0x30);
    ColiClipContactPoint(self, &v, obj->field_0x70);
}

// Default false-return handler. Used as a placeholder in collision method
// dispatch tables for boolean-returning virtual method slots that are
// not overridden (always returns 0 / false). The self pointer is unused.
int ColiReturnZeroStub(CColiObject* /*self*/) { return 0; }

void ColiTraverseRecordRadius(CColiObject* self, CColiRec16* obj) {
    if (obj->field_0x0c == 3) {
        // Group: mark each member id as visited and process it.
        u16* arr = (u16*)((u8*)sColiCurrentObject + obj->field_0x00_off);
        u16 count = obj->field_0x0e;
        int i;
        for (i = 0; i < count; i++) {
            u32 bit = 1u << (arr[i] & 31);
            if ((sColiVisitedIds[arr[i] >> 5] & bit) == 0) {
                sColiVisitedIds[arr[i] >> 5] |= bit;
                ColiSweepTriangle(self, arr[i]);
            }
        }
        return;
    }
    // A: the record's sphere within self's box at the record's kind index.
    if (self->field_0x2d8[obj->field_0x0c] >=
            obj->field_0x04 - self->field_0x5c &&
        self->field_0x2d8[obj->field_0x0c] <=
            obj->field_0x04 + obj->field_0x08 + self->field_0x5c &&
        obj->field_0x00 != 0) {
        CColiRec16* sub =
            &((CColiRec16*)sColiRecords)[obj->field_0x00];
        if (sub->field_0x0c == 3) {
            u16* arr = (u16*)((u8*)sColiCurrentObject + sub->field_0x00_off);
            u16 count = sub->field_0x0e;
            int i;
            for (i = 0; i < count; i++) {
                u32 bit = 1u << (arr[i] & 31);
                if ((sColiVisitedIds[arr[i] >> 5] & bit) == 0) {
                    sColiVisitedIds[arr[i] >> 5] |= bit;
                    ColiSweepTriangle(self, arr[i]);
                }
            }
        } else {
            if (self->field_0x2d8[sub->field_0x0c] >=
                    sub->field_0x04 - self->field_0x5c &&
                self->field_0x2d8[sub->field_0x0c] <=
                    sub->field_0x04 + sub->field_0x08 + self->field_0x5c &&
                sub->field_0x00 != 0) {
                ColiTraverseRecordRadius(self,
                             &((CColiRec16*)sColiRecords)[sub->field_0x00]);
            }
            if (self->field_0x2d8[sub->field_0x0c] <=
                    sub->field_0x04 + self->field_0x5c &&
                self->field_0x2d8[sub->field_0x0c] >=
                    sub->field_0x04 - sub->field_0x08 - self->field_0x5c &&
                sub->field_0x02 != 0) {
                ColiTraverseRecordRadius(self,
                             &((CColiRec16*)sColiRecords)[sub->field_0x02]);
            }
        }
    }
    // B: the record's point within the shrunken box at its kind index.
    if (self->field_0x2d8[obj->field_0x0c] <=
            obj->field_0x04 + self->field_0x5c &&
        self->field_0x2d8[obj->field_0x0c] >=
            obj->field_0x04 - obj->field_0x08 - self->field_0x5c &&
        obj->field_0x02 != 0) {
        CColiRec16* sub2 =
            &((CColiRec16*)sColiRecords)[obj->field_0x02];
        if (sub2->field_0x0c == 3) {
            u16* arr = (u16*)((u8*)sColiCurrentObject + sub2->field_0x00_off);
            u16 count = sub2->field_0x0e;
            int i;
            for (i = 0; i < count; i++) {
                u32 bit = 1u << (arr[i] & 31);
                if ((sColiVisitedIds[arr[i] >> 5] & bit) == 0) {
                    sColiVisitedIds[arr[i] >> 5] |= bit;
                    ColiSweepTriangle(self, arr[i]);
                }
            }
        } else {
            if (self->field_0x2d8[sub2->field_0x0c] >=
                    sub2->field_0x04 - self->field_0x5c &&
                self->field_0x2d8[sub2->field_0x0c] <=
                    sub2->field_0x04 + sub2->field_0x08 + self->field_0x5c &&
                sub2->field_0x00 != 0) {
                ColiTraverseRecordRadius(self,
                             &((CColiRec16*)sColiRecords)[sub2->field_0x00]);
            }
            if (self->field_0x2d8[sub2->field_0x0c] <=
                    sub2->field_0x04 + self->field_0x5c &&
                self->field_0x2d8[sub2->field_0x0c] >=
                    sub2->field_0x04 - sub2->field_0x08 - self->field_0x5c &&
                sub2->field_0x02 != 0) {
                ColiTraverseRecordRadius(self,
                             &((CColiRec16*)sColiRecords)[sub2->field_0x02]);
            }
        }
    }
}

void ColiTraverseRecordTree(CColiObject* self, CColiRec16* obj) {
    u16 kind = obj->field_0x0c;
    if (kind == 3) {
        // Group: mark each member id as visited and process it.
        GroupEnumAC9F4(self, obj);
        return;
    }
    // A: the record's sphere within self's box at the record's kind index.
    if (self->field_0x2fc[kind] <=
            obj->field_0x04 + obj->field_0x08 &&
        self->field_0x2f0[kind] >= obj->field_0x04 &&
        obj->field_0x00 != 0) {
        CColiRec16* sub =
            &((CColiRec16*)sColiRecords)[obj->field_0x00];
        if (sub->field_0x0c == 3) {
            GroupEnumAC9F4(self, sub);
        } else {
            if (self->field_0x2fc[sub->field_0x0c] <=
                    sub->field_0x04 + sub->field_0x08 &&
                self->field_0x2f0[sub->field_0x0c] >= sub->field_0x04 &&
                sub->field_0x00 != 0) {
                ColiTraverseRecordTree(
                    self, &((CColiRec16*)sColiRecords)[sub->field_0x00]);
            }
            if (self->field_0x2fc[sub->field_0x0c] <= sub->field_0x04 &&
                self->field_0x2f0[sub->field_0x0c] >=
                    sub->field_0x04 - sub->field_0x08 &&
                sub->field_0x02 != 0) {
                ColiTraverseRecordTree(
                    self, &((CColiRec16*)sColiRecords)[sub->field_0x02]);
            }
        }
    }
    // B: the record's point within the shrunken box at its kind index.
    if (self->field_0x2fc[kind] <= obj->field_0x04 &&
        self->field_0x2f0[kind] >=
            obj->field_0x04 - obj->field_0x08 &&
        obj->field_0x02 != 0) {
        CColiRec16* sub2 =
            &((CColiRec16*)sColiRecords)[obj->field_0x02];
        if (sub2->field_0x0c == 3) {
            GroupEnumAC9F4(self, sub2);
        } else {
            if (self->field_0x2fc[sub2->field_0x0c] <=
                    sub2->field_0x04 + sub2->field_0x08 &&
                self->field_0x2f0[sub2->field_0x0c] >= sub2->field_0x04 &&
                sub2->field_0x00 != 0) {
                ColiTraverseRecordTree(
                    self, &((CColiRec16*)sColiRecords)[sub2->field_0x00]);
            }
            if (self->field_0x2fc[sub2->field_0x0c] <= sub2->field_0x04 &&
                self->field_0x2f0[sub2->field_0x0c] >=
                    sub2->field_0x04 - sub2->field_0x08 &&
                sub2->field_0x02 != 0) {
                ColiTraverseRecordTree(
                    self, &((CColiRec16*)sColiRecords)[sub2->field_0x02]);
            }
        }
    }
}

// Sweep/segment vs triangle test (retail ColiSweepTriangle): cull the segment
// against the triangle's plane (record offset, direction), then either store
// the projected point when it lies inside the triangle (all three half-space
// dot gates pass) or sweep the segment origin along the triangle edges,
// appending the transformed contact point/normal into the self lists.
// Axis reads go through self directly; no axis pointer local.
void ColiSweepTriangle(CColiObject* self, u16 id) {
    CColiRec14* rec = &((CColiRec14*)sColiCurrentTriangle)[id];
    // Plane cull: |dot(dir, self axis) - plane offset| >= reach. The axis
    // vector is addressed through self directly (retail keeps no pointer
    // register for it); dir is formed inside the dot argument list so MWCC
    // schedules the id -> pointer math between the paired loads.
    f32 d = VEC3Dot((const VEC3*)self->field_0x2d8,
                    &((const VEC3*)sColiDirections)[rec->field_0x10])
          - rec->field_0x00;
    if ((f32)__fabs(d) >= self->field_0x308) return;

    const VEC3* dir = &((const VEC3*)sColiDirections)[rec->field_0x10];

    const VEC3* pts[4];
    VEC3 o[3];
    VEC3 P;
    VEC3 toSelf;
    // Project the axis point onto the plane (retail computes z, y, x).
    P.z = self->field_0x2d8[2] - dir->z * d;
    P.y = self->field_0x2d8[1] - dir->y * d;
    P.x = self->field_0x2d8[0] - dir->x * d;

    const VEC3* base = (const VEC3*)sColiVertices;
    const VEC3* quad = &((const VEC3*)sColiQuads)[rec->field_0x0a];
    f32 gate = -0.00001f;
    pts[0] = &base[rec->field_0x04];
    VEC3Sub(&o[0], &P, pts[0]);
    pts[1] = &base[rec->field_0x06];
    VEC3Sub(&o[1], &P, pts[1]);
    pts[2] = &base[rec->field_0x08];
    VEC3Sub(&o[2], &P, pts[2]);

    int insideEdge = 0;
    if (VEC3Dot(&o[0], &quad[0]) > gate) {
        insideEdge = 1;
        if (VEC3Dot(&o[1], &quad[1]) > gate) {
            insideEdge = 2;
            if (VEC3Dot(&o[2], &quad[2]) > gate) {
                insideEdge = 3;
            }
        }
    }
    if (insideEdge != 3) {
        // Sweep the axis point along the triangle edges; P is dead here so
        // it doubles as the per-edge scratch (edge diff then closest point).
        f32 lo = 0.0f;
        f32 hi = 1.0f;
        pts[3] = pts[0];
        for (int i = 0; i < 3; i++) {
            VEC3Sub(&P, pts[i + 1], pts[i]);
            f32 t = VEC3Dot(&P, &o[i]) / VEC3Dot(&P, &P);
            if (lo > t) t = lo;
            if (hi < t) t = hi;
            VEC3Scale(&P, &P, t);
            VEC3Add(&P, pts[i], &P);
            toSelf.x = self->field_0x2d8[0] - P.x;
            toSelf.y = self->field_0x2d8[1] - P.y;
            toSelf.z = self->field_0x2d8[2] - P.z;
            if (VEC3Dot(&toSelf, &toSelf) < self->field_0x30c) {
                if (self->field_0x2d4 < 0x10) {
                    PSMTXMultVec((const f32(*)[4])((u8*)self->field_0x00_obj + 4),
                                 (const Vec*)&P,
                                 (Vec*)&self->field_0x214[self->field_0x2d4]);
                    self->field_0x2d4++;
                    self->field_0x80++;
                }
                return;
            }
        }
    } else {
        // P is inside the triangle: append the transformed point + normal.
        if (self->field_0x210 < 0x10) {
            PSMTXMultVec((const f32(*)[4])((u8*)self->field_0x00_obj + 4),
                         (const Vec*)&P,
                         (Vec*)&self->field_0x90[self->field_0x210]);
            VEC3TransformNormal(
                &self->field_0x150[self->field_0x210],
                (const nw4r::math::MTX34*)((u8*)self->field_0x00_obj + 4), dir);
            VEC3* n = &self->field_0x150[self->field_0x210];
            f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
            if (len2 == 0.0f) {
                *n = *(const VEC3*)(const void*)&ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)n, (Vec*)n);
            }
            self->field_0x210++;
            self->field_0x80++;
        }
    }
}

void ColiVisitGroupMember(CColiObject* self, u16 id) {}

// Classify the partner point against self's half-extent block (retail
// ColiSweepPointBox): transform self's point (+0x44) by the matrix m, clamp it
// into the [-a, a] box and either (all three axes already inside) pick the
// closest exit face, or (edge case) clip the offset to the box and derive
// the contact along the sphere of reach f. The contact point and the
// axis-aligned/radial normal (scaled by self's +0x5c radius) are written
// into the proc object (+0x0c/+0x18) and its contact callback fires.
int ColiSweepPointBox(CColiObject* self, const f32* a, const VEC3* b,
                             const Mtx m, f32 f) {
    VEC3 out;            // sp+0x08 contact offset
    f32 clamped[3];      // sp+0x14 point clamped into the box
    VEC3 local;          // sp+0x20 transformed self point
    f32 pen = f;         // reach, lives in f31 across the calls
    PSMTXMultVec(m, (const Vec*)&self->field_0x44, (Vec*)&local);

    int count = 0;
    if (a[0] >= local.x) {
        if (-a[0] <= local.x) {
            clamped[0] = local.x;
            count = 1;
        } else {
            clamped[0] = -a[0];
        }
    } else {
        clamped[0] = a[0];
    }
    if (a[1] >= local.y) {
        if (-a[1] <= local.y) {
            clamped[1] = local.y;
            count++;
        } else {
            clamped[1] = -a[1];
        }
    } else {
        clamped[1] = a[1];
    }
    if (a[2] >= local.z) {
        if (-a[2] <= local.z) {
            clamped[2] = local.z;
            count++;
        } else {
            clamped[2] = -a[2];
        }
    } else {
        clamped[2] = a[2];
    }

    if (count == 3) {
        // All axes inside: pick the exit face with the smallest remaining
        // reach (a[i] - |local[i]|) and build the axis-aligned normal.
        f32 best = 100000.0f;
        f32 sign = 1.0f;
        int axis = 0;
        for (int i = 0; i < 3; i++) {
            f32 val;
            f32 s;
            if (((f32*)&local)[i] < 0.0f) {
                val = a[i] + ((f32*)&local)[i];
                s = -1.0f;
            } else {
                val = a[i] - ((f32*)&local)[i];
                s = 1.0f;
            }
            if (best > val) {
                best = val;
                axis = i;
                sign = s;
            }
        }
        out.x = 0.0f;
        out.y = 0.0f;
        out.z = 0.0f;
        ((f32*)&out)[axis] = sign * (f + best);
    } else {
        // Edge case: offset from the clamped box; outside the reach sphere
        // the segment misses, otherwise normalise the offset and set the
        // penetration to the reach minus the distance.
        VEC3Sub(&out, &local, (const VEC3*)&clamped);
        f32 d2 = VEC3Dot(&out, &out);
        if (f * f < d2) return 0;
        if (d2 != 0.0f) {
            if (!(d2 >= 0.0f)) {
                nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
            }
            f32 dist = d2 <= 0.0f
                           ? 0.0f
                           : d2 * nw4r::math::FrSqrt(d2);
            pen = f - dist;
            VEC3Scale(&out, &out, 1.0f / dist);
        } else {
            // Degenerate offset: random horizontal direction.
            f32 rz = (f32)(rand() % 200 - 100);
            out.y = 0.0f;
            out.z = rz;
            f32 rx = (f32)(rand() % 200 - 100);
            out.x = rx;
            if (rx == 0.0f && rz == 0.0f) {
                out.x = 0.0f;
                out.y = 0.0f;
                out.z = 1.0f;
            } else {
                PSVECNormalize((const Vec*)&out, (Vec*)&out);
            }
        }
        VEC3Scale(&out, &out, pen);
    }

    // Contact: transform the direction by the partner matrix, normalise it
    // into +0x18, then write self point - (normal * radius - +0x24) into
    // the +0x0c contact slot. The proc pointer stays live in a saved GPR
    // across the calls (MWCC proves the reloads redundant).
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    VEC3TransformNormal(
        (VEC3*)&proc->field_0x24,
        (const nw4r::math::MTX34*)(const void*)b,
        (const VEC3*)&out);
    PSVECNormalize((const Vec*)&proc->field_0x24,
                   (Vec*)&proc->field_0x18);
    VEC3Scale(&out, (const VEC3*)&proc->field_0x18, self->field_0x5c);
    VEC3Sub(&out, &out, (const VEC3*)&proc->field_0x24);
    VEC3Sub((VEC3*)&proc->field_0x0c, &self->field_0x44, &out);

    if (self->field_0x8c & 0x2) {
        self->field_0x8c |= 0x8000;
    } else if (proc->field_0x24.x == 0.0f &&
               proc->field_0x24.z == 0.0f) {
        proc->field_0x24.x = 0.2f * self->field_0x5c;
    }
    proc->vtbl->field_0x08(proc, self->field_0x314);
    return 1;
}

// Segment-sphere contact: cast self's segment (+0x50 point, +0x5c radius)
// against the sphere described by a (centre) and b (radius at b->x, y-band
// from b->y to b->z). The point offset from a is stored in v; when the
// squared horizontal distance is within the squared summed radius and the
// y-band gates pass, the contact normal is derived (axis-aligned when the
// +0x8c bit-1 flag is set, else radial/random) and written into the proc
// object along with the contact point and the normal scaled by the
// penetration. Returns 1 on a hit, else 0.
int ColiCastSegmentSphere(CColiObject* self, const _VEC3* a, const _VEC3* b) {
    f32 f8 = self->field_0x50.y;
    f32 f7 = a->y + b->y;
    // Nested positive-form NaN-preserving compares: retail shares one
    // trailing fail block, so each gate branches over the whole body.
    if (f8 <= f7) {
        f32 f6 = f8 + self->field_0x60;
        f32 f5 = a->y + b->z;
        if (f6 >= f5) {
            f32 zz = self->field_0x50.z - a->z;
            f32 xx = self->field_0x50.x - a->x;
            f32 f31 = self->field_0x5c + b->x;
            VEC3 v;
            v.x = xx;
            f32 f27 = zz * zz + xx * xx;
            v.z = zz;
            if (f31 * f31 >= f27) {

                f32 f30 = f7 - f8;
                u32 flags = self->field_0x8c;
                f32 d = f5 - f6;
                CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
                ml::CVec3* n = &proc->field_0x18;
                f32 f28 = __fabs(f30);
                f32 f29 = __fabs(d);
                if ((flags & 0x2) && b->x * b->x >= f27) {
                    self->field_0x8c = flags | 0x8000;
                    if (f28 < f29) {
                        proc->field_0x0c.x = self->field_0x44.x;
                        proc->field_0x0c.y = f7;
                        proc->field_0x0c.z = self->field_0x44.z;
                    } else {
                        f30 = d;
                        proc->field_0x0c.x = self->field_0x44.x;
                        proc->field_0x0c.y = f5;
                        proc->field_0x0c.z = self->field_0x44.z;
                    }
                    n->x = 0.0f;
                    n->y = 1.0f;
                    n->z = 0.0f;
                } else {
                    int nonzero = 0.0f != f27;
                    if (f27 != 0.0f) {
                        if (!(f27 >= 0.0f)) {
                            nw4r::db::Warning(lbl_eu_80526324, 0x273,
                                              lbl_eu_80526300);
                        }
                        f32 dist = f27 <= 0.0f
                                       ? 0.0f
                                       : f27 * nw4r::math::FrSqrt(f27);
                        f30 = f31 - dist;
                        f32 inv = 1.0f / dist;
                        n->x = v.x * inv;
                        n->z = v.z * inv;
                    } else {
                        // Degenerate offset: random horizontal direction.
                        f30 = f31;
                        f32 rz = (f32)(rand() % 200 - 100);
                        f32 rx = (f32)(rand() % 200 - 100);
                        n->x = rx;
                        n->y = 0.0f;
                        n->z = rz;
                        if (n->x == 0.0f && n->z == 0.0f) {
                            n->x = 0.0f;
                            n->y = 0.0f;
                            n->z = 1.0f;
                        } else {
                            f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
                            if (len2 == 0.0f) {
                                *n = ml::CVec3::zero;
                            } else {
                                PSVECNormalize((const Vec*)n, (Vec*)n);
                            }
                        }
                    }
                    if (f28 < f29) {
                        n->y = 1.0f;
                    } else {
                        f28 = f29;
                        n->y = -1.0f;
                    }
                    if (f28 < f30 && nonzero != 0) {
                        // Scale the horizontal normal by the vertical reach,
                        // then normalise the result.
                        n->x *= 0.2f * self->field_0x5c;
                        n->z *= 0.2f * self->field_0x5c;
                        n->y *= f28;
                        f32 mag = PSVECMag((const Vec*)n);
                        f30 = mag;
                        VEC3Scale((VEC3*)n, (VEC3*)n, 1.0f / mag);
                    } else {
                        n->y = 0.0f;
                    }
                }
                // Contact point and the penetration-scaled normal.
                proc->field_0x0c.y = self->field_0x44.y;
                proc->field_0x0c.x = n->x * b->x + a->x;
                proc->field_0x0c.z = n->z * b->x + a->z;
                nw4r::math::VEC3Scale((VEC3*)&proc->field_0x24, (const VEC3*)n,
                                      f30);
                proc->vtbl->field_0x08(proc, self->field_0x314);
                return 1;
            }
        }
    }
    return 0;
}

// Ray-cast against the transformed AABB: transform self's two segment
// points (+0x44/+0x50) by c into the box frame, normalise the difference,
// then clip the ray against [-a, a] on each axis. The greatest positive
// interval lower bound tmax is the entry parameter; the contact point
// v1 + diff * tmax is transformed by b into the proc object's +0x0c slot
// and the axis-aligned normal (a +/-1 unit on the hit axis, transformed by
// b) goes to +0x18. Returns 1 on a hit, else 0.
int ColiCastRayAabb(CColiObject* self, const f32* a, const Mtx b, const Mtx c) {
    VEC3 v1;
    VEC3 v2;
    PSMTXMultVec(c, (const Vec*)&self->field_0x44, (Vec*)&v1);
    PSMTXMultVec(c, (const Vec*)&self->field_0x50, (Vec*)&v2);
    VEC3 diff;
    VEC3Sub(&diff, &v2, &v1);
    f32 mag = PSVECMag((const Vec*)&diff);
    f32 zero = 0.0f;
    f32 thresh = 0.001f;
    f32 one = 1.0f;
    int any = 0;
    f32 inv = one / mag;
    VEC3Scale(&diff, &diff, inv);
    f32 vals[3];
    f32 ax = __fabs(diff.x);
    if (ax < thresh) {
        vals[0] = zero;
    } else {
        vals[0] = one / diff.x;
        any = 1;
    }
    f32 ay = __fabs(diff.y);
    if (ay < thresh) {
        vals[1] = zero;
    } else {
        vals[1] = one / diff.y;
        any = 1;
    }
    f32 az = __fabs(diff.z);
    if (az < thresh) {
        vals[2] = zero;
    } else {
        vals[2] = one / diff.z;
        any = 1;
    }
    if (any == 0) return 0;

    f32 tmin = 1000000.0f;
    f32 tmax = -1000000.0f;
    int hit = 0;
    int idx = 0;
    f32 sign;
    const f32* v1p = (const f32*)&v1;
    int i;
    for (i = 0; i < 3; i++) {
        f32 val = vals[i];
        if (val == 0.0f) {
            if (v1p[i] < -a[i] || v1p[i] > a[i]) return 0;
        } else {
            f32 av = a[i];
            f32 vv = v1p[i];
            f32 t1 = val * (av - vv);
            f32 t0 = val * (-av - vv);
            f32 lo, hi;
            if (t0 > t1) {
                lo = t1;
                hi = t0;
                if (lo >= 0.0f && lo > tmax) {
                    tmax = lo;
                    sign = 1.0f;
                    idx = i;
                    hit = 1;
                }
                if (hi < tmin) tmin = hi;
            } else {
                lo = t0;
                hi = t1;
                if (lo >= 0.0f && lo > tmax) {
                    tmax = lo;
                    sign = -1.0f;
                    idx = i;
                    hit = 1;
                }
                if (hi < tmin) tmin = hi;
            }
            if (tmax > tmin) return 0;
        }
    }
    if (tmax < 0.0f) return 0;
    if (mag < tmax) return 0;
    if (hit == 0) return 0;

    // Contact point: v1 + diff * tmax, then transformed by b into the
    // proc object's +0x0c slot.
    VEC3 cp;
    cp.x = v1.x;
    cp.y = v1.y;
    cp.z = v1.z;
    VEC3Scale(&cp, &diff, tmax);
    VEC3Add(&cp, &cp, &v1);
    PSMTXMultVec(b, (const Vec*)&cp,
                 (Vec*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)
                      ->field_0x0c);

    // Axis-aligned normal: +/-1 on the hit axis, transformed by b.
    cp.x = 0.0f;
    cp.y = 0.0f;
    cp.z = 0.0f;
    ((f32*)&cp)[idx] = sign;
    nw4r::math::VEC3TransformNormal(
        (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x18,
        (const nw4r::math::MTX34*)b, &cp);

    // Normalise the transformed normal (or zero it when degenerate).
    ml::CVec3* n = &((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x18;
    f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
    if (len2 == 0.0f) {
        *n = ml::CVec3::zero;
    } else {
        PSVECNormalize((const Vec*)n, (Vec*)n);
    }
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->vtbl->field_0x08(proc, self->field_0x314);
    return 1;
}

int ColiSweepVecToPoint(CColiObject* self, const VEC3* v, f32 f1,
                              f32 f2) {
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->field_0x08 = sColiBaseName[0];
    self->field_0x8c &= ~2;
    VEC3 vec;
    vec.x = f1;
    vec.y = f2;
    vec.z = 0.0f;
    return ColiCastSegmentSphere(self, v, &vec);
}

// Sweep/contact helpers (targets): ColiSweepSphereBound is a sphere-sweep contact test.
// ColiSweepBoxContact / ColiBoxSweepClassify are the box-sweep variants (defined below).
int ColiSweepSphereBound(CColiObject* self, const VEC3* arg4, f32 f1,
                             f32 f2) {
    // f6 is the sweep bound: the large constant when the +0x74 gate point is
    // inside the +0x74 radius, else zero.
    f32 f6 = 0.0f;
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->field_0x08 = sColiBaseName[0];
    if (self->field_0x8c & 0x8) {
        f32 gy = self->field_0x74.y;
        f32 f1sq = f1 * f1;
        if (gy <= arg4->y + f2 && gy >= arg4->y &&
            f1sq >= (self->field_0x74.z - arg4->z) *
                        (self->field_0x74.z - arg4->z) +
                    (self->field_0x74.x - arg4->x) *
                        (self->field_0x74.x - arg4->x)) {
            f6 = 20.0f;
        }
    }
    f32 py = self->field_0x50.y;
    if (py > arg4->y + f2) return 0;
    if (py + self->field_0x60 < arg4->y) return 0;
    f32 dz = self->field_0x50.z - arg4->z;
    f32 f29 = f1 - self->field_0x5c;
    f32 dx = self->field_0x50.x - arg4->x;
    if (f29 <= 0.0f) return 0;
    f32 f30 = dz * dz + dx * dx;
    if (f29 * f29 >= f30) return 0;
    f32 g = f6 + self->field_0x5c + f1;
    if (g * g < f30) return 0;
    proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    if (!(f30 >= 0.0f)) {
        nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
    }
    f32 dist = f30 <= 0.0f
                   ? 0.0f
                   : f30 * nw4r::math::FrSqrt(f30);
    f32 nx = dx * (1.0f / dist);
    f32 nz = dz * (1.0f / dist);
    f32 scale = -(dist - f29);
    // Contact normal at +0x18 and contact point at +0x0c of the proc object.
    proc->field_0x18.x = nx;
    proc->field_0x18.z = nz;
    proc->field_0x18.y = 0.0f;
    proc->field_0x0c.y = arg4->y;
    proc->field_0x0c.x = arg4->x + f1 * nx;
    proc->field_0x0c.z = arg4->z + f1 * nz;
    // Normal scaled by the penetration depth into +0x24 (paired-single ops).
    CColiObj3C* p2 = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    nw4r::math::VEC3Scale((VEC3*)&p2->field_0x24, (VEC3*)&p2->field_0x18,
                          scale);
    CColiObj3C* p3 = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    p3->vtbl->field_0x08(p3, self->field_0x314);
    return 1;
}

// Clip/classify helpers reached via `bl` from ColiProcessSegmentPair / ColiProcessSegmentSelect
// (retail bodies still to be decompiled; the signatures match the call
// shapes: partner object, work vector, then the two angle scalars or the
// +0x30/+0x3c/+0x6c axis block). -inline noauto keeps the call sites
// emitting real `bl`s.
// Sphere-vs-vertical-segment sweep (retail func_804AE388): test the sphere
// at self->field_0x44 (radius field_0x5c) against the vertical segment
// [vec, vec + (0, y, 0)] of radius x. The contact normal at +0x18 is
// radial in the horizontal plane (or (0, +-1, 0) when the sphere centre is
// directly above/below the segment), the +0x0c contact point sits on the
// segment surface and the +0x24 slot gets the normal scaled by the
// penetration; the vtable slot-2 callback fires with the +0x314 argument.
int func_804AE388(CColiObject* self, const _VEC3* vec, f32 x, f32 y) {
    CColiObj3C* proc0 = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc0->field_0x08 = sColiBaseName[0];
    VEC3 diff;
    VEC3Sub(&diff, &self->field_0x44, (const VEC3*)vec);
    if (diff.y > y + self->field_0x5c) return 0;
    if (diff.y < -self->field_0x5c) return 0;
    f32 rsum = self->field_0x5c + x;
    f32 dist2 = diff.z * diff.z + diff.x * diff.x;
    if (rsum * rsum < dist2) return 0;

    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    ml::CVec3* n = &proc->field_0x18;
    f32 pen = rsum;
    f32 dist2b;
    if (diff.y <= y && diff.y >= 0.0f) {
        // Sphere centre vertically inside the segment: radial normal.
        if (dist2 != 0.0f) {
            if (!(dist2 >= 0.0f)) {
                nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
            }
            f32 dist = dist2 <= 0.0f
                           ? 0.0f
                           : dist2 * nw4r::math::FrSqrt(dist2);
            pen = rsum - dist;
            f32 inv = 1.0f / dist;
            n->x = diff.x * inv;
            n->z = diff.z * inv;
        } else {
            // Random horizontal direction when the centres coincide.
            f32 rz = (f32)(rand() % 200 - 100);
            f32 rx = (f32)(rand() % 200 - 100);
            n->x = rx;
            n->y = 0.0f;
            n->z = rz;
            if (n->x == 0.0f && n->z == 0.0f) {
                n->x = 0.0f;
                n->y = 0.0f;
                n->z = 1.0f;
            } else {
                f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
                if (len2 == 0.0f) {
                    *n = ml::CVec3::zero;
                } else {
                    PSVECNormalize((const Vec*)n, (Vec*)n);
                }
            }
        }
        n->y = 0.0f;
        proc->field_0x0c.x = vec->x + n->x * x;
        proc->field_0x0c.z = vec->z + n->z * x;
        proc->field_0x0c.y = self->field_0x44.y;
    } else if (self->field_0x5c * self->field_0x5c >= dist2) {
        // Sphere centre above/below the segment but horizontally within
        // its own radius: contact along the segment axis.
        n->x = 0.0f;
        n->z = 0.0f;
        if (diff.y > 0.5f * y) {
            n->y = 1.0f;
            pen = y + self->field_0x5c - diff.y;
            proc->field_0x0c.y = vec->y + y;
        } else {
            n->y = -1.0f;
            pen = self->field_0x5c + diff.y;
            proc->field_0x0c.y = vec->y;
        }
        proc->field_0x0c.x = self->field_0x44.x;
        proc->field_0x0c.z = self->field_0x44.z;
    } else {
        // Corner: the sphere centre is horizontally beyond its own radius
        // but within the sum of radii. The contact point sits on the
        // segment surface (base + horizontal normal * x, y at the near
        // endcap); the sphere must contain it (r^2 >= |centre - contact|^2,
        // retail's second return-0 block) and the contact normal is the
        // (3D) offset from the contact point to the sphere centre
        // normalised by its length, with the penetration r minus it.
        if (!(dist2 >= 0.0f)) {
            nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
        }
        f32 dist = dist2 <= 0.0f
                       ? 0.0f
                       : dist2 * nw4r::math::FrSqrt(dist2);
        f32 inv = 1.0f / dist;
        f32 nx = diff.x * inv;
        f32 nz = diff.z * inv;
        proc->field_0x0c.x = x * nx + vec->x;
        proc->field_0x0c.z = x * nz + vec->z;
        if (diff.y > 0.5f * y) {
            proc->field_0x0c.y = vec->y + y;
        } else {
            proc->field_0x0c.y = vec->y;
        }
        pen = self->field_0x5c;
        VEC3Sub(&diff, &self->field_0x44, (const VEC3*)&proc->field_0x0c);
        dist2b = VEC3LenSq(&diff);
        if (pen * pen < dist2b) return 0;
        if (dist2b == 0.0f) {
            // Random direction when the sphere centre is on the axis.
            f32 rz = (f32)(rand() % 200 - 100);
            f32 rx = (f32)(rand() % 200 - 100);
            n->x = rx;
            n->y = 0.0f;
            n->z = rz;
            if (n->x == 0.0f && n->z == 0.0f) {
                n->x = 0.0f;
                n->y = 0.0f;
                n->z = 1.0f;
            } else {
                f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
                if (len2 == 0.0f) {
                    *n = ml::CVec3::zero;
                } else {
                    PSVECNormalize((const Vec*)n, (Vec*)n);
                }
            }
        } else {
            if (!(dist2b >= 0.0f)) {
                nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
            }
            f32 distb = dist2b <= 0.0f
                            ? 0.0f
                            : dist2b * nw4r::math::FrSqrt(dist2b);
            f32 invb = 1.0f / distb;
            VEC3Scale((VEC3*)&proc->field_0x18, &diff, invb);
            pen = self->field_0x5c - distb;
        }
    }
    // Contact normal scaled by the penetration into +0x24, then the
    // vtable slot-2 callback with the +0x314 argument.
    VEC3Scale((VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x24,
              (const VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x18,
              pen);
    CColiObj3C* pc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    pc->vtbl->field_0x08(pc, self->field_0x314);
    return 1;
}

// ---------------------------------------------------------------------------
// Sphere clip with contact write-back (target ColiSweepSphereClip): the partner
// segment point (vec) and its +y top point form the two clip segment points
// passed to ColiClipStripRadius along with self's +0x44/+0x50 points and the
// caller's x scalar. When the clip reports a hit the contact normal is
// derived from the clip point and the segment points (up/down for exact y
// matches, radial otherwise, or randomized when degenerate) and the vtable
// slot-2 callback fires.
// ---------------------------------------------------------------------------
int ColiSweepSphereClip(CColiObject* self, const _VEC3* vec, f32 x,
                             f32 y) {
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->field_0x08 = sColiBaseName[0];
    VEC3 base(vec->x, vec->y, vec->z);
    VEC3 top(vec->x, vec->y + y, vec->z);
    if (ColiClipStripRadius(&self->field_0x44, &self->field_0x50, &base, &top,
                      (VEC3*)&proc->field_0x0c, x) == 0) {
        return 0;
    }
    proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    if (base.y == proc->field_0x0c.y) {
        proc->field_0x18.x = 0.0f;
        proc->field_0x18.y = 1.0f;
        proc->field_0x18.z = 0.0f;
    } else if (top.y == proc->field_0x0c.y) {
        proc->field_0x18.x = 0.0f;
        proc->field_0x18.y = -1.0f;
        proc->field_0x18.z = 0.0f;
    } else {
        f32 dz = proc->field_0x0c.z - top.z;
        f32 dx = proc->field_0x0c.x - top.x;
        f32 dist2 = dz * dz + dx * dx;
        if (dist2 != 0.0f) {
            if (!(dist2 >= 0.0f)) {
                nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
            }
            f32 dist = dist2 <= 0.0f
                           ? 0.0f
                           : dist2 * nw4r::math::FrSqrt(dist2);
            f32 inv = 1.0f / dist;
            CColiObj3C* p3 = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
            p3->field_0x18.x = dx * inv;
            p3->field_0x18.y = 0.0f;
            p3->field_0x18.z = dz * inv;
        } else {
            // Random horizontal direction (y = 0) when the clip is degenerate.
            ml::CVec3* n = &proc->field_0x18;
            f32 rz = (f32)(rand() % 200 - 100);
            f32 rx = (f32)(rand() % 200 - 100);
            n->x = rx;
            n->y = 0.0f;
            n->z = rz;
            if (n->x == 0.0f && n->z == 0.0f) {
                n->x = 0.0f;
                n->y = 0.0f;
                n->z = 1.0f;
            } else {
                f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
                if (len2 == 0.0f) {
                    *n = ml::CVec3::zero;
                } else {
                    PSVECNormalize((const Vec*)n, (Vec*)n);
                }
            }
        }
    }
    proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->vtbl->field_0x08(proc, self->field_0x314);
    return 1;
}

// Two-point clip against the vertical cylinder around the partner point:
// test self's +0x44 and +0x50 points against the (x-radius, y-height)
// cylinder; when exactly one is inside, clip the segment between them
// against the band [vec.y, vec.y + y] via ColiClipStripRadius and derive the
// contact normal (down/up for exact y matches, radial otherwise, or
// randomized when degenerate). Returns 1 on a hit, else 0.
int ColiSweepCylinderPair(CColiObject* self, const _VEC3* vec, f32 x,
                             f32 y) {
    VEC3 diff;
    bool flagA = false;
    bool flagB = false;
    VEC3Sub(&diff, &self->field_0x44, (const VEC3*)vec);
    if (diff.y <= y && diff.y >= 0.0f &&
        diff.z * diff.z + diff.x * diff.x <= x * x) {
        flagA = true;
    }
    VEC3Sub(&diff, &self->field_0x50, (const VEC3*)vec);
    if (diff.y <= y && diff.y >= 0.0f &&
        diff.z * diff.z + diff.x * diff.x <= x * x) {
        flagB = true;
    }
    if (flagA == flagB) return 0;

    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->field_0x08 = sColiBaseName[0];
    VEC3 cpA;
    VEC3 cpB;
    cpA.x = vec->x;
    cpA.y = vec->y;
    cpA.z = vec->z;
    cpB.x = vec->x;
    cpB.y = vec->y;
    cpB.z = vec->z;
    VEC3* pa;
    VEC3* pb;
    if (flagA) {
        pa = &self->field_0x50;
        pb = &self->field_0x44;
    } else {
        pa = &self->field_0x44;
        pb = &self->field_0x50;
    }
    cpB.y += y;
    if (ColiClipStripRadius(pa, pb, &cpA, &cpB,
                      (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)
                           ->field_0x0c,
                      x) == 0) {
        return 0;
    }
    proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    if (cpA.y == proc->field_0x0c.y) {
        proc->field_0x18.x = 0.0f;
        proc->field_0x18.y = -1.0f;
        proc->field_0x18.z = 0.0f;
    } else if (cpB.y == proc->field_0x0c.y) {
        proc->field_0x18.x = 0.0f;
        proc->field_0x18.y = 1.0f;
        proc->field_0x18.z = 0.0f;
    } else {
        f32 dz = cpB.z - proc->field_0x0c.z;
        f32 dx = cpB.x - proc->field_0x0c.x;
        f32 dist2 = dz * dz + dx * dx;
        if (dist2 != 0.0f) {
            if (!(dist2 >= 0.0f)) {
                nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
            }
            f32 dist = dist2 <= 0.0f
                           ? 0.0f
                           : dist2 * nw4r::math::FrSqrt(dist2);
            f32 inv = 1.0f / dist;
            CColiObj3C* p3 = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
            p3->field_0x18.x = dx * inv;
            p3->field_0x18.y = 0.0f;
            p3->field_0x18.z = dz * inv;
        } else {
            // Random horizontal direction when the clip is degenerate.
            ml::CVec3* n = &proc->field_0x18;
            f32 rz = (f32)(rand() % 200 - 100);
            f32 rx = (f32)(rand() % 200 - 100);
            n->x = rx;
            n->y = 0.0f;
            n->z = rz;
            if (n->x == 0.0f && n->z == 0.0f) {
                n->x = 0.0f;
                n->y = 0.0f;
                n->z = 1.0f;
            } else {
                f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
                if (len2 == 0.0f) {
                    *n = ml::CVec3::zero;
                } else {
                    PSVECNormalize((const Vec*)n, (Vec*)n);
                }
            }
        }
    }
    proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->vtbl->field_0x08(proc, self->field_0x314);
    return 1;
}

// Seed the proc's +0x08 with the sweep global, clear the +0x8c axis bit,
// then pass the box description through to the point/box classifier
// (ColiSweepPointBox) with self's +0x5c radius. The args travel unchanged, so
// retail tail-calls.
int ColiBoxSweepClassify(CColiObject* self, const VEC3* extents,
                             const Mtx m1, const Mtx m2) {
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->field_0x08 = sColiBaseName[0];
    self->field_0x8c &= ~0x2u;
    return ColiSweepPointBox(self, (const f32*)extents, (const VEC3*)m1, m2,
                         self->field_0x5c);
}

// Box-sweep contact: when behaviour bit 4 is set, transform self's +0x74
// point by m2 and - if the result lies inside the extents box - widen the
// sweep bound. Then transform self's +0x44 point by m2 and walk the three
// axes: the axis must be at least the +0x5c radius away (else fail), the
// clamped axis is written into the result vector, and two per-axis counts
// gate the final contact (all three axes within the shrunk box fail; all
// three within the grown box pass). On success the result vector is
// transformed by m1, the contact offset (result - point) is written into the
// proc object and its vtable slot 2 fires with the +0x314 argument.
int ColiSweepBoxContact(CColiObject* self, const VEC3* extents,
                             const Mtx m1, const Mtx m2) {
    f32 bound = 0.0f;
    ((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x08 = sColiBaseName[0];
    Vec out;
    if (self->field_0x8c & 0x10) {
        PSMTXMultVec(m2, (const Vec*)&self->field_0x74, &out);
        int c = 0;
        if (extents->x >= out.x && -extents->x <= out.x) c++;
        if (extents->y >= out.y && -extents->y <= out.y) c++;
        if (extents->z >= out.z && -extents->z <= out.z) c++;
        if (c == 3) bound = 20.0f;
    }
    PSMTXMultVec(m2, (const Vec*)&self->field_0x44, &out);
    Vec res;
    const f32* ep = &extents->x;
    f32* op = &out.x;
    f32* rp = &res.x;
    int c1 = 0;
    int c2 = 0;
    for (int i = 0; i < 3; i++) {
        if (*ep < self->field_0x5c) return 0;
        f32 d = *ep - self->field_0x5c;
        if (d >= *op && -d <= *op) c1++;
        if (d < *op) {
            *rp = d;
        } else {
            if (-d > *op) {
                *rp = -d;
            } else {
                *rp = *op;
            }
        }
        f32 g = self->field_0x5c + *ep + bound;
        if (g >= *op && -g <= *op) c2++;
        ep++;
        op++;
        rp++;
    }
    if (c1 == 3) goto fail;
    if (c2 == 3) goto contact;
fail:
    return 0;
contact:
    {
        Vec tmp;
        PSMTXMultVec(m1, (const Vec*)&res, &tmp);
        // The partner slot is read as a word for the subtract destination and
        // as a pointer for the notify: the stores through the first view may
        // alias the slot, so retail issues a fresh load for the second use.
        nw4r::math::VEC3Sub(
            (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x24,
            (const VEC3*)&tmp, (const VEC3*)&self->field_0x44);
        CColiObj3C* p3 = (CColiObj3C*)self->field_0x3c_p;
        p3->vtbl->field_0x08(p3, self->field_0x314);
        return 1;
    }
}

// Seed the proc's +0x08 with the sweep global, clear the +0x8c axis bit,
// then pass the axis-frame description through to the point/box classifier
// (ColiSweepPointBox) with self's +0x5c radius (retail tail-calls).
int ColiFrameSweepClassify(CColiObject* self, const _VEC3* a, const _VEC3* b,
                             const _VEC3* c) {
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->field_0x08 = sColiBaseName[0];
    self->field_0x8c &= ~0x2u;
    return ColiSweepPointBox(self, (const f32*)a, (const VEC3*)b,
                         (const f32(*)[4])c, self->field_0x5c);
}

// Seed the proc's +0x08 with the sweep global, clear the +0x8c axis bits,
// then pass the segment description through to the segment-vs-segment clip
// (ColiCastRayAabb). The args travel unchanged, so retail tail-calls.
int ColiFrameSweepClip(CColiObject* self, const _VEC3* a, const _VEC3* b,
                             const _VEC3* c) {
    CColiObj3C* proc = (CColiObj3C*)(uintptr_t)self->field_0x3c_u;
    proc->field_0x08 = sColiBaseName[0];
    self->field_0x8c &= ~0x2u;
    return ColiCastRayAabb(self, (const f32*)a, (const f32(*)[4])b,
                         (const f32(*)[4])c);
}

// Segment-vs-AABB clip with contact write-back (retail ColiSweepSegmentAabb):
// transform both segment points (+0x50, +0x44) by the partner matrix c,
// check each axis of a against the local AABB, and when exactly one point
// is inside, find the entry t along the segment (per-axis inverse bounds
// with the zero-axis fallback), write the entry point into the proc's
// +0x0c contact slot and the axis-aligned normal (transformed by c) into
// +0x18, then fire the proc's contact callback. Returns 1 on a hit.
int ColiSweepSegmentAabb(CColiObject* self, const _VEC3* a,
                             const Mtx b, const Mtx c) {
    // Both flags seeded ahead of the first transform call (retail li
    // r27/li r26 sit ahead of the bl).
    int insideA = 1;
    int insideB = 1;
    VEC3 in;   // sp+0x44 transformed +0x50 point
    VEC3 out;  // sp+0x38 transformed +0x44 point
    PSMTXMultVec(c, (const Vec*)&self->field_0x50, (Vec*)&in);
    if (a->x < in.x || -a->x > in.x) {
        insideA = 0;
    } else {
        if (a->y < in.y || -a->y > in.y) {
            insideA = 0;
        } else {
            if (a->z < in.z || -a->z > in.z) {
                insideA = 0;
            }
        }
    }
    PSMTXMultVec(c, (const Vec*)&self->field_0x44, (Vec*)&out);
    if (a->x < out.x || -a->x > out.x) {
        insideB = 0;
    } else {
        if (a->y < out.y || -a->y > out.y) {
            insideB = 0;
        } else {
            if (a->z < out.z || -a->z > out.z) {
                insideB = 0;
            }
        }
    }
    if (insideA == insideB) return 0;

    if (insideA != 0) {
        // Swap so in holds the inside point and out the outside point.
        VEC3 t = in;
        in = out;
        out = t;
    }
    // The partner-proc pointer is re-loaded from +0x3c at every use (retail
    // never caches it in a callee-saved register).
    ((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x08 =
        sColiBaseName[0];
    VEC3 dir;  // sp+0x20 outside - inside
    VEC3Sub(&dir, &out, &in);
    f32 mag = PSVECMag((const Vec*)&dir);
    f32 inv = 1.0f / mag;
    VEC3Scale(&dir, &dir, inv);

    f32 oneOver[3];  // sp+0x14 per-axis inverse
    int nonzero = 0;
    if ((f32)__fabs(dir.x) < 0.001f) {
        oneOver[0] = 0.0f;
    } else {
        oneOver[0] = 1.0f / dir.x;
        nonzero = 1;
    }
    if ((f32)__fabs(dir.y) < 0.001f) {
        oneOver[1] = 0.0f;
    } else {
        oneOver[1] = 1.0f / dir.y;
        nonzero = 1;
    }
    if ((f32)__fabs(dir.z) < 0.001f) {
        oneOver[2] = 0.0f;
    } else {
        oneOver[2] = 1.0f / dir.z;
        nonzero = 1;
    }
    if (nonzero == 0) return 0;

    // Per-axis entry bounds along the segment; track the tightest lower
    // bound and the axis/sign that produced it.
    f32 tLo = -1000000.0f;
    f32 tHi = 1000000.0f;
    f32 axisSign = 0.0f;
    int axis = 0;
    int found = 0;
    // Retail walks the extents pointer forward one float per iteration
    // (addi r29,r29,4): advance a itself.
    for (int i = 0; i < 3; i++) {
        f32 iv = oneOver[i];
        if (iv == 0.0f) {
            // Zero direction on this axis: the inside point must already
            // lie within the AABB on it.
            if (((f32*)&in)[i] < -a->x || ((f32*)&in)[i] > a->x) {
                return 0;
            }
        } else {
            f32 t0 = iv * (a->x - ((f32*)&in)[i]);
            f32 t1 = iv * (-a->x - ((f32*)&in)[i]);
            if (t1 > t0) {
                if (t0 >= 0.0f && t0 > tLo) {
                    tLo = t0;
                    axisSign = 1.0f;
                    axis = i;
                    found = 1;
                }
                if (t1 < tHi) tHi = t1;
            } else {
                if (t1 >= 0.0f && t1 > tLo) {
                    tLo = t1;
                    axisSign = -1.0f;
                    axis = i;
                    found = 1;
                }
                if (t0 < tHi) tHi = t0;
            }
            if (tLo > tHi) return 0;
        }
        a = (const _VEC3*)((const f32*)a + 1);
    }
    if (tLo < 0.0f || mag < tLo) return 0;
    if (found == 0) return 0;

    // Entry point: inside + dir * tLo, transformed into the proc contact.
    VEC3 hit;  // sp+0x8
    VEC3Scale(&hit, &dir, tLo);
    VEC3Add(&hit, &in, &hit);
    // Every access reloads self->field_0x3c_u (retail never keeps the
    // partner-proc pointer in a callee-saved register).
    PSMTXMultVec(b, (const Vec*)&hit,
                 (Vec*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)
                      ->field_0x0c);
    // Axis-aligned normal in the partner frame.
    hit.x = 0.0f;
    hit.y = 0.0f;
    hit.z = 0.0f;
    ((f32*)&hit)[axis] = -axisSign;
    VEC3TransformNormal(
        (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x18,
        (const nw4r::math::MTX34*)b, (const VEC3*)&hit);
    VEC3* n = (VEC3*)&((CColiObj3C*)(uintptr_t)self->field_0x3c_u)->field_0x18;
    f32 len2 = n->y * n->y + n->x * n->x + n->z * n->z;
    if (len2 == 0.0f) {
        *n = *(const VEC3*)(const void*)&ml::CVec3::zero;
    } else {
        PSVECNormalize((const Vec*)n, (Vec*)n);
    }
    ((CColiObj3C*)(uintptr_t)self->field_0x3c_u)
        ->vtbl->field_0x08((CColiObj3C*)(uintptr_t)self->field_0x3c_u,
                           self->field_0x314);
    return 1;
}

// Stub body (not yet decompiled): -inline noauto keeps callers emitting a
// real `bl` instead of inlining the empty body.
// Clip helper for the contact object (retail body): accept when the squared
// distance from self's point (+0x44) or (+0x50) to v is within f^2, else
// project the horizontal offset onto the segment direction ((+0x68.x,
// +0x68.z) over +0x308), extend the point along it and test the enlarged
// squared distance against (f + +0x5c)^2. -inline noauto: retail callers
// (ColiClipClampedSegment / ColiClipSampledRows) call via `bl`.
int ColiClipContactPoint(CColiContactObj* self, const VEC3* v, f32 f) {
    CColiObject* o = (CColiObject*)self;
    VEC3 diff;
    VEC3 w;
    f32 r2 = f * f;
    VEC3Sub(&diff, &o->field_0x44, v);
    if (r2 >= VEC3LenSq(&diff)) return 1;
    VEC3Sub(&diff, &o->field_0x50, v);
    if (r2 >= VEC3LenSq(&diff)) return 1;
    f32 t = clamp01(o->field_0x68.z * (v->z - o->field_0x44.z) /
                        o->field_0x308 +
                    o->field_0x68.x * (v->x - o->field_0x44.x));
    f32 r = f + o->field_0x5c;
    w.x = o->field_0x68.x * t;
    w.y = 0.0f;
    w.z = o->field_0x68.z * t;
    VEC3Add(&w, &w, &o->field_0x44);
    VEC3Sub(&w, &w, v);
    if (r * r >= VEC3LenSq(&w)) return 1;
    return 0;
}

// Cylinder test: the offset of self's point (+0x44) from other is within a
// vertical cylinder of radius a and height b around other's point (y in
// [0, b], horizontal squared distance <= a^2). The VEC3Sub + component
// reads reproduce the retail paired-single sequence.
// -inline noauto: retail calls this via `bl` (ColiQueryNodePoint).
bool ColiTestPointColumn(CColiObject* self, const VEC3* other, f32 a, f32 b) {
    VEC3 diff;
    VEC3Sub(&diff, &self->field_0x44, other);
    if (diff.y <= b && diff.y >= 0.0f &&
        diff.x * diff.x + diff.z * diff.z <= a * a) {
        return true;
    }
    return false;
}

// Point-in-box + half-extent gate used by ColiQueryNodePoint: when the object's
// point (+0x44) lies inside the box spanned by (boxA, boxB) - checked in
// x, z, y order to mirror the retail compare sequence - transform it by m
// and verify each axis of the result is within the half-extent vector.
// -inline noauto: retail calls this via `bl` (ColiQueryNodePoint).
int ColiTestPointInBoxHalf(CColiObject* self, const VEC3* half, const Mtx m,
                  const VEC3* boxA, const VEC3* boxB) {
    Vec out;
    if (boxA->x >= self->field_0x44.x && boxB->x <= self->field_0x44.x &&
        boxA->z >= self->field_0x44.z && boxB->z <= self->field_0x44.z &&
        boxA->y >= self->field_0x44.y && boxB->y <= self->field_0x44.y) {
        PSMTXMultVec(m, (const Vec*)&self->field_0x44, &out);
        if (half->x < out.x || -half->x > out.x) return 0;
        if (half->y < out.y || -half->y > out.y) return 0;
        if (half->z < out.z || -half->z > out.z) return 0;
        return 1;
    }
    return 0;
}

// Clip the segment (pA, pB) against the frame spanned by (pC, pD): writes the
// entry/exit points of the portion of the segment that lies within the strip
// between the two parallel lines through pC and pD into pOutA/pOutB.
void ColiClipSegmentStrip(VEC3* pOutA, VEC3* pOutB, VEC3* pA,
                              VEC3* pB, VEC3* pC, VEC3* pD) {
    VEC3 v2;
    VEC3 scratch;
    VEC3 v4;
    VEC3 v1;
    VEC3 v3;
    v3_sub(&v1, pD, pC);
    v3_scale(&v2, &v1, -1.0f);
    v3_sub(&v3, pB, pA);
    v3_sub(&v4, pC, pA);

    f32 a = v3_dot(&v1, &v1);
    f32 b = v3_dot(&v3, &v3);
    f32 c = v3_dot(&v3, &v2);
    f32 d = v3_dot(&v3, &v4);
    f32 e = v3_dot(&v2, &v4);

    f32 t = (b * e - c * d) / (a * b - c * c);
    f32 u = (d - c * t) / b;

    if ((u < 0.0f || u > 1.0f) &&
        (t < 0.0f || t > 1.0f)) {
        // both out of range
        f32 uc = clamp01(u);
        v3_scale(&scratch, &v3, uc);
        v3_add(pOutA, pA, &scratch);
        v3_sub(&v4, pOutA, pC);
        f32 s = v3_dot(&v1, &v4) / a;
        if (s < 0.0f || s > 1.0f) {
            f32 sc = clamp01(s);
            v3_scale(&scratch, &v1, sc);
            v3_add(pOutB, pC, &scratch);
            v3_sub(&v4, pOutB, pA);
            f32 s2 = v3_dot(&v3, &v4) / b;
            f32 sc2 = clamp01(s2);
            v3_scale(&scratch, &v3, sc2);
            v3_add(pOutA, pA, &scratch);
        } else {
            v3_scale(&scratch, &v1, s);
            v3_add(pOutB, pC, &scratch);
        }
    } else {
        if (u < 0.0f || u > 1.0f) {
            // u out, t in
            f32 uc = clamp01(u);
            v3_scale(&scratch, &v3, uc);
            v3_add(pOutA, pA, &scratch);
            v3_sub(&v4, pOutA, pC);
            f32 s = v3_dot(&v1, &v4) / a;
            f32 sc = clamp01(s);
            v3_scale(&scratch, &v1, sc);
            v3_add(pOutB, pC, &scratch);
        } else {
            if (t < 0.0f || t > 1.0f) {
                // t out, u in
                f32 tc = clamp01(t);
                v3_scale(&scratch, &v1, tc);
                v3_add(pOutB, pC, &scratch);
                v3_sub(&v4, pOutB, pA);
                f32 s2 = v3_dot(&v3, &v4) / b;
                f32 sc2 = clamp01(s2);
                v3_scale(&scratch, &v3, sc2);
                v3_add(pOutA, pA, &scratch);
            } else {
                // both in range
                v3_scale(&scratch, &v3, u);
                v3_add(pOutA, pA, &scratch);
                v3_scale(&scratch, &v1, t);
                v3_add(pOutB, pC, &scratch);
            }
        }
    }
}

// Clip the segment (a, b) against the strip spanned by the segment (c, d)
// with radius f (retail ColiClipStripRadius). The frame direction v0 = d - c, the
// offsets v1 = a - c and the segment direction v2 = b - a define three dots
// used for the endpoint gates; when the lines are near-parallel the
// intersection parameter comes from a projection, otherwise a quadratic
// determines the closest approach. On a hit the contact point a + v2*t is
// written into e and 1 is returned.
int ColiClipStripRadius(VEC3* a, VEC3* b, const VEC3* c, const VEC3* d,
                             VEC3* e, f32 f) {
    VEC3 v0;  // b - a
    VEC3 v1;  // a - c
    VEC3 v2;  // d - c
    // Declared in the retail's saved-FPR order (first-declared -> f31); all
    // nine stay live across the Warning/FrSqrt calls in the general branch.
    f32 v1v0;   // v1 . v0
    f32 v2v0;   // v2 . v0
    f32 v0sq;   // |v0|^2
    f32 v2sq;   // |v2|^2
    f32 v1v2;   // v1 . v2
    f32 det;    // Gram determinant
    f32 f25v;   // |v1|^2 - f^2
    f32 f24v;   // cross term
    f32 disc;   // discriminant
    f32 f4v;    // |v1|^2 (volatile scratch)
    f32 f3v;    // v0^2*f25 - v1v0^2 (volatile scratch)
    VEC3Sub(&v0, b, a);
    VEC3Sub(&v1, a, c);
    VEC3Sub(&v2, d, c);
    v0sq = VEC3Dot(&v2, &v2);
    v1v0 = VEC3Dot(&v1, &v2);
    v2v0 = VEC3Dot(&v0, &v2);
    // Endpoint gates: the whole segment before the frame start or past the
    // frame end misses.
    if (v1v0 < 0.0f && v1v0 + v2v0 < 0.0f) return 0;
    if (v1v0 > v0sq && v1v0 + v2v0 > v0sq) return 0;

    v2sq = VEC3Dot(&v0, &v0);
    f4v = VEC3Dot(&v1, &v1);
    f32 sq30 = v2v0 * v2v0;
    f32 sq31 = v1v0 * v1v0;
    det = v0sq * v2sq - sq30;
    f25v = f4v - f * f;
    v1v2 = VEC3Dot(&v1, &v0);
    f3v = v0sq * f25v - sq31;
    if ((f32)__fabs(det) < 0.00001f) {
        // Near-parallel: project the frame-start offset onto the segment.
        if (f3v > 0.0f) return 0;
        f32 t;
        if (v1v0 < 0.0f) {
            t = -v1v2 / v2sq;
        } else if (v1v0 > v0sq) {
            t = (v2v0 - v1v2) / v2sq;
        }
        VEC3Scale(e, &v0, t);
        VEC3Add(e, e, a);
        return 1;
    }
    // General (non-parallel) intersection: quadratic closest approach.
    f24v = v0sq * v1v2 - v2v0 * v1v0;
    disc = f24v * f24v - det * f3v;
    if (disc < 0.0f) return 0;
    if (!(disc >= 0.0f)) {
        nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
    }
    f32 sq;
    if (disc > 0.0f) {
        sq = disc * nw4r::math::FrSqrt(disc);
    } else {
        sq = 0.0f;
    }
    f32 t = (-f24v - sq) / det;
    f32 proj = t * v2v0 + v1v0;
    if (proj < 0.0f) {
        // Closest approach before the frame start: clip at the start line
        // and test the quadratic there.
        if (v2v0 <= 0.0f) return 0;
        f32 t2 = -v1v0 / v2v0;
        if (t2 * (2.0f * v1v2 + t2 * v2sq) + f25v >
            0.0f) {
            return 0;
        }
        VEC3Scale(e, &v0, t2);
        VEC3Add(e, e, a);
        return 1;
    }
    if (proj > v0sq) {
        // Closest approach past the frame end: clip at the end line.
        if (v2v0 >= 0.0f) return 0;
        f32 t3 = (v0sq - v1v0) / v2v0;
        if (t3 * (2.0f * (v1v2 - v2v0) + t3 * v2sq) +
                (f25v + v0sq - 2.0f * v1v0) >
            0.0f) {
            return 0;
        }
        VEC3Scale(e, &v0, t3);
        VEC3Add(e, e, a);
        return 1;
    }
    // Closest approach within the frame: parameter must be interior.
    if (t >= 0.0f && t <= 1.0f) {
        VEC3Scale(e, &v0, t);
        VEC3Add(e, e, a);
        return 1;
    }
    return 0;
}
