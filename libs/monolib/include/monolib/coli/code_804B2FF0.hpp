#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>
#include "monolib/coli/CTaskColiManager.hpp"
#include "monolib/coli/CColiProc.hpp"
#include <monolib/math/CMat34.hpp>
#include <monolib/math/CVec3.hpp>

class CColiNode;
class CScnItemModelNw4r;

// Shapes of a spec file (CColiProcTarget). Every CColiEntry has a record in the
// node's buffer: found from CColiEntry::type through the ColiSpec* tables,
// updated from the model's bones each step, and tested by CColiObject.
//
//   type  shape     payload                       record
//   0     sphere    f32 radius                    CColiSphereShape
//   1     sphere    CColiSphereSeed               CColiSphereShape
//   2     cylinder  CColiCylinderSize             CColiCylinderShape
//   3     cylinder  CColiCylinderSeed             CColiCylinderShape
//   4     capsule   Mtx                           CColiCapsuleShape
//   5     capsule   CColiCapsulePair (two bones)  CColiCapsuleShape
//   6     box       CColiBoxSeed                  CColiBoxShape
//   7     mesh      CColiMeshEntry                CColiMeshShape
//   8     none: sets the node's own body          CColiCylinderSeed

// name-guess: CColiHead::flags.
enum ColiHeadFlag {
    COLI_HEAD_UPDATED = 0x1,    // has been updated once
    COLI_HEAD_NO_NODE = 0x2     // the bone was not found: follows the model itself
};

struct CColiHead {
    s16 nodeId; // 0x0 matrix id of the bone
    u16 flags;  // 0x2 ColiHeadFlag

    // Matrices of a moving shape: the next step, and the first.
    void stepBoneMtx(CColiMtxOut* dst, CScnItemModelNw4r* model);
    void initBoneMtx(CColiMtxOut* dst, CScnItemModelNw4r* model);
};

// CColiAabb with its axes as arrays.
struct CColiBounds {
    f32 max[3]; // 0x0
    f32 min[3]; // 0xC
};

struct CColiSphereShape : CColiHead {
    ml::CVec3 pos; // 0x4
    f32 radius;    // 0x10

    f32 GetRadius() const { return radius; }
};

// Top and bottom are heights relative to the position.
struct CColiCylinderSize {
    f32 radius; // 0x0
    f32 top;    // 0x4
    f32 bottom; // 0x8
};

// Always upright.
struct CColiCylinderShape : CColiHead {
    ml::CVec3 pos;          // 0x4
    CColiCylinderSize size; // 0x10
};

struct CColiCapsuleShape : CColiHead {
    ml::CVec3 posA;  // 0x4
    ml::CVec3 posB;  // 0x10
    ml::CVec3 dir;   // 0x1C posA to posB
    f32 radius;      // 0x28
    f32 lenSq;       // 0x2C
    s16 nodeId2;     // 0x30

    f32 GetLenSq() const { return lenSq; }
    f32 GetRadius() const { return radius; }
};

struct CColiBoxShape : CColiHead {
    nw4r::math::MTX34 world;   // 0x4
    nw4r::math::MTX34 toLocal; // 0x34
    ml::CVec3 extents;         // 0x64
    f32 radius;                // 0x70 of the bounding sphere

    f32 GetRadius() const { return radius; }
};

struct CColiMeshShape : CColiHead {
    ml::CMat34 world;   // 0x4
    ml::CMat34 toLocal; // 0x34
    f32 radius;         // 0x64 of the bounding sphere
};

struct CColiCenteredSphereSeed {
    f32 radius; // 0x0
};

struct CColiSphereSeed {
    Vec pos;    // 0x0
    f32 radius; // 0xC
};

struct CColiCylinderSeed {
    Vec pos;                // 0x0
    CColiCylinderSize size; // 0xC
};

struct CColiCapsulePair {
    f32 radius;     // 0x0
    s32 nameOffset; // 0x4 name of the second bone, from the start of the spec file
};

struct CColiBoxSeed {
    Mtx mtx;     // 0x0
    Vec extents; // 0x30
};

// Part of the file's triangle table and its tree (code_804A7878.cpp).
struct CColiMeshEntry {
    u32 firstTriangle; // 0x0
    u32 rootNode;      // 0x4
    u32 triangleCount; // 0x8
    u32 field_0xC;
    f32 radius;        // 0x10
};

void ColiExpandSphere(CColiSphereShape* p);
void ColiExpandCylinder(CColiCylinderShape* p);
void ColiExpandCapsule(CColiCapsuleShape* p);
void ColiExpandBox(CColiBoxShape* p);
void ColiExpandMesh(CColiMeshShape* p);
void ColiExpandBody();

// Handlers of a type: find the bones, update the record, grow g_coliBounds. Each
// takes its own record type and the payload.
typedef void (*CColiBindFn)(CColiHead* head, const char* name, CScnItemModelNw4r* model, const u8* data);
typedef void (*CColiUpdateFn)(CColiHead* head, CScnItemModelNw4r* model, const u8* data);
typedef void (*CColiExpandFn)(CColiHead* head);

extern s16 ColiSpecPayloadSize[];
extern s16 ColiSpecRecordSize[];
extern s16 ColiSpecShapeColumn[];   // column of the shape in sColiTestTable
extern CColiBindFn ColiSpecBindHandlers[];
extern CColiUpdateFn ColiSpecUpdateHandlers[];
extern CColiExpandFn ColiSpecExpandHandlers[];

// The node the handlers work on, set by CColiWork's walks.
extern CColiBounds* g_coliBounds;
extern ml::CVec3* g_coliBodySize;   // radius and height
extern ml::CVec3* g_coliBodyPos;
extern s16 g_coliBodyNode;          // matrix id of the body's bone, -1 = none
extern const char* g_coliSpecTable;

