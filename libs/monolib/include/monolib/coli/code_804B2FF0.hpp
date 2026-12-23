#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>
#include "monolib/coli/CTaskColiManager.hpp"
#include "monolib/coli/CColiProc.hpp" // CColiMtxOut
#include <monolib/math/CMat34.hpp>
#include <monolib/math/CVec3.hpp>

class CColiManCall;
class CColiNode;
class CScnItemModelNw4r;

// ---------------------------------------------------------------------------
// Collision shape instance records (code_804B2FF0). The per-type spec walk in
// CColiProc packs one record per spec entry into the node's work buffer; the
// three .data handler tables below are indexed by the entry type and each
// handler receives the record by pointer. Every record starts with the
// CColiHead node header.
// ---------------------------------------------------------------------------

// Node header shared by every record: signed bone index at +0x0 and flags at
// +0x2 (bit 1 selects the model's world matrix instead of the bone table;
// bit 0 marks the record dirty after a bounds update).
struct CColiHead {
    s16 index; //0x0
    u16 flags; //0x2

    // Matrix-history helpers for the dual-buffer records (CColiProc
    // ColiProc_RefreshAxes calls them directly, not through a table).
    void ShiftMtxHist(CColiMtxOut* dst, CScnItemModelNw4r* model);
    void CopyBoneMtx(CColiMtxOut* dst, CScnItemModelNw4r* model);
};

// Global axis-aligned bounding box the expand helpers grow. Layout: max x/y/z
// at +0x0/+0x4/+0x8, min x/y/z at +0xC/+0x10/+0x14.
struct CColiBounds {
    f32 max[3]; //0x0 max x/y/z
    f32 min[3]; //0xC min x/y/z
};

// Types 0/1: sphere (position + radius).
struct CColiSphereOb : CColiHead {
    ml::CVec3 pos; //0x4
    f32 radius;   //0x10

    f32 GetRadius() const { return radius; }
};

// Types 2/3: ellipsoid with separate horizontal (x/z) and vertical (y) radii.
// The column-1 sweep handlers (code_804A7878) treat it as a y-banded
// cylinder: +0x14 and +0x18 are the band's upper and lower y offsets from
// pos, and SweepPointPair reads +0x10..+0x1b as one vector.
struct CColiEllipsoidOb : CColiHead {
    ml::CVec3 pos;    //0x4
    f32 radiusXZ;     //0x10
    f32 radiusY;      //0x14 (handlers: upper y offset)
    f32 extentZ;      //0x18 (handlers: lower y offset)
};

// Types 4/5: capsule (segment swept by a radius). Primary bone index in the
// head and a secondary index at 0x30 (both written by ColiFindNodePair).
struct CColiCapsuleNode : CColiHead {
    ml::CVec3 posA;  //0x4
    ml::CVec3 posB;  //0x10
    ml::CVec3 dir;   //0x1C
    f32 radius;      //0x28
    f32 lenSq;       //0x2C
    s16 index2;      //0x30

    f32 GetLenSq() const { return lenSq; }
    f32 GetRadius() const { return radius; }
};

// Type 6: rigid transform (world matrix, inverse world matrix, a local vector
// at +0x64 and a scalar bounds radius at +0x70).
struct CColiXformShape : CColiHead {
    nw4r::math::MTX34 mtxW;  //0x4
    nw4r::math::MTX34 invW;  //0x34
    ml::CVec3 vec;           //0x64
    f32 radius;              //0x70

    f32 GetRadius() const { return radius; }
};

// Type 7: world matrix copied from the bone/root source, its inverse, and a
// scalar radius at +0x64.
struct CColiMtxNode : CColiHead {
    ml::CMat34 mtxW;  //0x4
    ml::CMat34 invW;  //0x34
    f32 radius;      //0x64
};

// Spec payloads (the entry data the matrix handlers read).

// Second-name reference: a byte offset (+0x4) into the shared spec table.
struct CNameRef {
    char pad[0x4];
    s32 offset; //0x4
};

// Rigid reference matrix (+0x0) and position (+0x30), used for PSMTXConcat.
struct CColiRigid {
    Mtx mtx;    //0x0
    f32 pos[3]; //0x30
};

// Position (transform source) plus a secondary extent vector at +0xC.
struct CColiPosVec {
    Vec pos; //0x0
    Vec v;   //0xC
};

// Sphere seed: local position (+0x0) and radius (+0xC).
struct CColiSphereSeed {
    Vec pos;    //0x0
    f32 radius; //0xC
};

void ColiExpandSphere(CColiSphereOb* p);
void Coli_ExpandEllipsoid(CColiEllipsoidOb* p);
void ColiExpandCapsule(CColiCapsuleNode* p);
void Coli_ExpandPoint(CColiXformShape* p);
void ColiExpandPoint(CColiMtxNode* p);
void Coli_ExpandGlobalBox();

// Handler families (.data 0x8056F3FC..0x8056F468), one entry per type. Every
// handler of a family has the same signature: it gets the record by its
// own type and the spec payload as raw bytes.
typedef void (*CColiDataFn)(CColiHead* head, const char* name, CScnItemModelNw4r* model, const u8* data);
typedef void (*CColiMtxFn)(CColiHead* head, CScnItemModelNw4r* model, const u8* data);
typedef void (*CColiExpandFn)(CColiHead* head);

extern s16 ColiSpecEntryStep[];
extern s16 ColiSpecEntrySize[];
extern s16 ColiSpecDispatchClass[];
extern CColiDataFn ColiSpecDataHandlers[];
extern CColiMtxFn ColiSpecMtxHandlers[];
extern CColiExpandFn ColiSpecExpandHandlers[];

// .sbss holders the handlers share (seeded by the CColiProc walkers).
extern CColiBounds* g_coliBounds;
// The caller's node position and extent (CColiNode::mPos / mExtent); the
// type-8 (fixed bone) record rewrites them in place.
extern ml::CVec3* g_coliHalfExtent;
extern ml::CVec3* g_coliXformPos;
extern s16 g_coliNodeIndex; // master node index (lha)
// Spec table base (code_804B0924); second names are byte offsets into it.
extern const char* g_coliSpecTable;

// .sdata2 0x8066AEB0.. (0, 1, 0.5) and 0x8066AEC0.. (0, 1, 1e6) are the
// TU-local literal pools of code_804B2FF0 / CTaskColiManager.
extern CColiManCall sColiWalkState;
// Coli_WalkQuery still reads the 1e6 slot through its retail label (a
// volatile read that pins the load schedule; open item).
extern const f32 lbl_eu_8066AEC8;
