#pragma once

#include <types.h>
#include <nw4r/math/math_types.h>
#include <monolib/math/CVec3.hpp>
#include <monolib/coli/coli_types.hpp>

// Collision-procedure class hierarchy (monolib/src/coli CColiProc unit).
//
// Retail shape, read off the DOL tables:
//   .data 0x8056F380 __vt__12CColiObjCall  {__RTTI__12CColiObjCall, 0, Update__12CColiObjCallFUl}
//   .data 0x8056F398 __vt__9CColiProc      {__RTTI__9CColiProc, 0, Update__9CColiProcFUl}
//   .data 0x8056F3A8 __vt__12CColiResCall  {__RTTI__12CColiResCall, 0, Update__12CColiResCallFUl}
//   both base lists are {__RTTI__9CColiProc, 0, 0} => single inheritance, one
//   virtual slot each, so the hierarchy is
//
//       class CColiProc      0x38, vtable + slot0 (empty default)
//       class CColiObjCall   0x48, overrides slot0
//       class CColiResCall   0x50, overrides slot0
//
// Sizes come from the two static instances in .bss (0x8065D0A0 = 0x48,
// 0x8065D0E8 = 0x50) and from the base sub-object at +0x38 that the +0x44
// matrix-source/target slots of the res object follow.
//
// The /proc* helpers in CColiProc.cpp do NOT operate on this class: they fill
// a <=0x10-byte stack work object {target, a, b, flags} (their first store is
// at +0x00, i.e. it would overwrite a CColiProc vptr), so they are members of
// CColiWork below.

struct CColiProcTarget {
    u32 field_0x0;
    u16 field_0x4;
    u16 field_0x6;
};

// Matrix source a res object tracks: ColiMoverUpdate reads cur.m0 (the world
// matrix) and old.m1 (the previous inverse), while the matrix-history helpers
// in code_804B2FF0 shift cur into old. CObjMtx keeps the word-copy shape those
// helpers use. Defined here once so both units see the same real type.
struct CObjMtx {
    f32 m[3][4];
};

struct CColiMtxPair {
    CObjMtx m0; //0x0
    CObjMtx m1; //0x30
};

struct CColiMtxOut {
    CColiMtxPair cur; //0x0
    CColiMtxPair old; //0x60
};

class CColiProc {
public:
    CColiProc();
    // Contact notification: the collision tests call it through the vtable
    // with the hit object's +0x314 id once pos/normal/off are written.
    virtual void Update(u32 id); // slot 0 (empty default: retail ColiNoop)

    u32 field_0x4;                 // +0x04 zeroed by the ctor
    u32 field_0x8;                 // +0x08
    ml::CVec3 pos;                 // +0x0C contact / mover position
    ml::CVec3 field_0x18;          // +0x18 contact normal
    ml::CVec3 off;                 // +0x24 mover offset (normal * penetration)
    u8 field_0x30[0x38 - 0x30];    // +0x30
};

class CColiObjCall : public CColiProc {
public:
    // Retail static instance (lbl_eu_8065D0A0) is built by this inline ctor:
    // base ctor, own vptr, then +0x38/+0x3C/+0x40 cleared and the +0x3C
    // scalar set to 0.0f.
    CColiObjCall() : field_0x38(0), field_0x3c(0.0f), field_0x40(0) {}
    virtual void Update(u32 id); // +0x38 accumulator, +0x3C scale, +0x40 flag

    nw4r::math::VEC3* field_0x38;  // +0x38 accumulator vector
    f32 field_0x3c;                // +0x3C scale
    u8 field_0x40;                 // +0x40 flag (overwrite acc.y with the pool constant)
    u8 field_0x41[0x48 - 0x41];    // +0x41
};

struct CColiAabb;

class CColiResCall : public CColiProc {
public:
    virtual void Update(u32 id); // ColiMoverUpdate
    nw4r::math::VEC3 acc;          // +0x38 accumulated displacement
    CColiMtxOut* src;              // +0x44 matrix source (cleared by the walkers)
    ml::coli::CColiObject* target; // +0x48 object the points are resolved against
    u32 field_0x4c;                // +0x4C
};

// 0x10-byte stack work object the /proc entry walkers fill in and classify.
class CColiWork {
public:
    void InitTriple(CColiProcTarget* target, u32 a);
    void InitQuad(CColiProcTarget* target, u32 a, u8* b);
    bool IsTargetFlagged();
    bool TestBit18State();

    // Spec-table walkers (CColiProc unit): classify/pack the target's spec
    // entries, rebuild their axes, and run them against a collision object.
    int ClassifyEntries(u16* outIndex, void** outBuf, ml::CVec3* halfExtent);
    void RefreshAxes(CColiAabb* bounds, ml::CVec3* pos, ml::CVec3* extent, u16 index);
    u32 RunCollideScan(nw4r::math::VEC3* pVec, ml::coli::CColiObject* obj, s32 flag);
    int ProcessSegments(ml::coli::CColiObject* obj);
    int CheckEntries(ml::coli::CColiObject* obj);
    int DispatchSpec(ml::coli::CColiObject* obj);

    CColiProcTarget* field_0x0; // +0x00 target data
    u32 field_0x4;              // +0x04
    u8* field_0x8;              // +0x08 classification buffer
    u32 field_0xC;              // +0x0C flags (bit 18 set by ColiProc_ClassifyEntries)
};

// Binary collision spec table header (the table stored at CColiWork::field_0x0
// and passed to ColiRegisterSubObjects). Each section is an (offset, count)
// pair relative to the header base.
struct CColiSpecHead {
    u32 magic;                // +0x00
    u32 version;              // +0x04
    u32 entriesOff;           // +0x08 byte offset to first CColiEntry
    u32 entryCount;           // +0x0C entry count
    u32 verticesOff;          // +0x10 byte offset to vertex array
    u32 verticesCount;        // +0x14
    u32 quadsOff;             // +0x18 byte offset to quad array
    u32 quadsCount;           // +0x1C
    u32 directionsOff;        // +0x20 byte offset to direction array
    u32 directionsCount;      // +0x24
    u32 trianglesOff;         // +0x28 byte offset to triangle array
    u32 trianglesCount;       // +0x2C
    u32 extraVerticesOff;     // +0x30 byte offset to extra vertex array
    u32 extraVerticesCount;   // +0x34
    u32 partnerVerticesOff;   // +0x38 byte offset to partner vertex array
    u32 partnerVerticesCount; // +0x3C
    u32 recordsOff;           // +0x40 byte offset to record array
};
