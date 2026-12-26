#pragma once

#include <types.h>
#include <monolib/coli/coli_types.hpp>
#include <monolib/coli/CColiNode.hpp>
#include <monolib/coli/CColiProc.hpp>
#include <nw4r/math.h>
#include <revolution/mtx/mtx.h>

using nw4r::math::VEC3;

class CColiProc;
struct CColiTreeNode;

// The shapes a query object is tested against (ColiShape.hpp).
struct CColiSphereShape;
struct CColiCylinderShape;
struct CColiCapsuleShape;
struct CColiBoxShape;
struct CColiMeshShape;
struct CColiCylinderSize;

namespace ml {
namespace coli {

// name-guess: CColiObject::mKind. The first group reports each contact to the
// object's proc, the *_TEST kinds only answer whether there is one. Each kind is
// a row of five handlers in sColiTestTable, one per shape.
enum ColiObjectKind {
    COLI_OBJECT_SPHERE = 0,
    COLI_OBJECT_COLUMN = 5,         // upright cylinder with a rounded edge
    COLI_OBJECT_SEGMENT = 10,
    COLI_OBJECT_POINT_TEST = 15,
    COLI_OBJECT_SPHERE_TEST = 20,
    COLI_OBJECT_CONE_TEST = 25,     // sphere, limited to a sector around the y axis
    COLI_OBJECT_PATH_TEST = 30      // segment with a radius, seen from above
};

// name-guess: CColiObject::mFlags.
enum ColiObjectFlag {
    COLI_OBJECT_COLLECT = 0x1,          // mesh: only collect the hits, leave the proc alone
    COLI_OBJECT_MOVING_SHAPE = 0x2,     // the shape carries its previous state (platforms)
    COLI_OBJECT_SHAPES_SOLID = 0x4,     // the object's own node is COLI_NODE_SPEC_SOLID
    COLI_OBJECT_TALL = 0x8,             // a column higher than its two end spheres
    COLI_OBJECT_USE_PREV_POS = 0x10,    // mPrevPos is set
    COLI_OBJECT_ON_MOVING_SHAPE = 0x8000 // result: stands on a moving shape
};

// Query object: one shape of the caller's, tested against the shapes of the
// collision nodes. Contacts go to the proc: the caller's, or the empty mProc.
struct CColiObject {
    union {                         // 0x00 the shape being tested, by its column
        u8* mShape;
        CColiSphereShape* mSphere;
        CColiCylinderShape* mCylinder;
        CColiCapsuleShape* mCapsule;
        CColiBoxShape* mBox;
        CColiMeshShape* mMesh;
    };
    CColiProc mProc;                // 0x04 used when the caller gives none
    CColiProc* mpProc;              // 0x3c
    u32 mKind;                      // 0x40 ColiObjectKind
    ml::CVec3 mPosA;                // 0x44 centre, or start of the segment; column: centre of the lower end sphere
    ml::CVec3 mPosB;                // 0x50 end of the segment; column: foot
    f32 mRadius;                    // 0x5c
    f32 mHeight;                    // 0x60 column: height; cone: half the opening angle
    f32 mConeYaw;                   // 0x64
    ml::CVec3 mDir;                 // 0x68 segment: unit direction, in a mesh A to B; path: A to B, level
    ml::CVec3 mPrevPos;             // 0x74 name-guess: position before the move
    u32 mTriangleHits;              // 0x80 triangles hit in the current mesh
    s32 mFirstFaceHit;              // 0x84 mFaceHitCount when the current mesh was begun
    s32 mFirstEdgeHit;              // 0x88 the same for mEdgeHitCount
    u32 mFlags;                     // 0x8c ColiObjectFlag
    VEC3 mFacePoints[16];           // 0x90 contacts inside a triangle
    VEC3 mFaceNormals[16];          // 0x150
    s32 mFaceHitCount;              // 0x210
    VEC3 mEdgePoints[16];           // 0x214 contacts on a triangle's edge
    s32 mEdgeHitCount;              // 0x2d4
    ml::CVec3 mLocalA;              // 0x2d8 mPosA and mPosB in the mesh's space
    ml::CVec3 mLocalB;              // 0x2e4
    ml::CVec3 mLocalMax;            // 0x2f0 box around the two
    ml::CVec3 mLocalMin;            // 0x2fc
    f32 mLength;                    // 0x308 segment: length; path: 1 / squared length; mesh: radius in its space
    f32 mLocalRadiusSq;             // 0x30c
    f32 mUpperY;                    // 0x310 column: height of the upper end sphere's centre
    u32 mUserId;                    // 0x314 passed on to CColiProc::Update: the CColiNode being tested

    CColiObject(const VEC3* centre, f32 radius, CColiProc* proc);              // sphere
    CColiObject(const VEC3* foot, f32 radius, f32 height, CColiProc* proc = nullptr); // column
    CColiObject(const VEC3* start, const VEC3* end, CColiProc* proc);          // segment
    CColiObject(const VEC3* point, CColiProc* proc = nullptr);                    // point test
    CColiObject(const VEC3* centre, f32 radius);                               // sphere test
    CColiObject(const VEC3* centre, f32 radius, f32 coneAngle, f32 coneYaw);   // cone test
    CColiObject(const VEC3* start, const VEC3* end, f32 radius);               // path test

    // Report contacts to `proc`, or to the empty mProc when none is given.
    void setProc(CColiProc* proc) {
        if (proc != nullptr) {
            mpProc = proc;
        } else {
            mpProc = &mProc;
        }
    }

    // Shapes of a spec file (CColiWork's walks): publish the file's mesh tables,
    // begin a shape of a column, then test the object against its record.
    void setMeshTables(const CColiProcTarget* spec);
    void beginShape(u32 column, CColiEntry* entry);
    void setShapeColumn(u32 column);
    int testShape(u8* shape);
    void translate(const VEC3* move);

    // Contacts with a node's own body: an upright cylinder, or a box. The
    // "Inside" ones keep the object within it, the "Wall" ones report where a
    // segment crosses its surface in either direction.
    int columnHitsBaseColumn(const VEC3* base, f32 radius, f32 height);
    int columnInsideBaseColumn(const VEC3* base, f32 radius, f32 height);
    int sphereHitsBaseColumn(const VEC3* base, f32 radius, f32 height);
    int segmentHitsBaseColumn(const VEC3* base, f32 radius, f32 height);
    int segmentHitsBaseColumnWall(const VEC3* base, f32 radius, f32 height);
    bool isPointInBaseColumn(const VEC3* base, f32 radius, f32 height);
    int columnHitsBaseBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);
    int columnInsideBaseBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);
    int sphereHitsBaseBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);
    int segmentHitsBaseBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);
    int segmentHitsBaseBoxWall(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);
    bool isPointInBaseBox(const VEC3* extents, const Mtx toLocal, const VEC3* boxMax, const VEC3* boxMin);

    typedef int (CColiObject::*TestFn)();

    // Handlers of sColiTestTable: the object's kind against a shape.
    int sphereHitsSphere();
    int sphereHitsCylinder();
    int sphereHitsCapsule();
    int sphereHitsBox();    // also a column, as one or two spheres
    int sphereHitsMesh();   // also a column, as its lower sphere
    int columnHitsSphere();
    int columnHitsCylinder();
    int columnHitsCapsule();
    int segmentHitsSphere();
    int segmentHitsCylinder();
    int segmentHitsCapsule();
    int segmentHitsBox();
    int segmentHitsMesh();
    int isPointInSphere();
    int isPointInCylinder();
    int isPointInCapsule();
    int isPointInBox();
    int hitsNothing();
    int sphereTouchesSphere();
    int sphereTouchesCylinder();
    int sphereTouchesCapsule();
    int sphereTouchesBox();
    int coneTouchesSphere();
    int coneTouchesCylinder();
    int coneTouchesCapsule();
    int coneTouchesBox();
    int pathTouchesSphere();
    int pathTouchesCylinder();
    int pathTouchesCapsule();
    int pathTouchesBox();

private:
    int hitBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal, f32 localRadius);
    int hitCylinder(const VEC3* centre, const CColiCylinderSize* size);
    int castBox(const ml::CVec3& extents, const nw4r::math::MTX34& world, const nw4r::math::MTX34& toLocal);
    int pathTouchesPoint(const VEC3* point, f32 radius);
    inline bool sphereTouchesPoint(const VEC3* point, f32 radius);
    inline bool coneTouchesPoint(const VEC3* point, f32 radius);

    // Mesh: walk the tree with the sphere, or with the segment's box.
    void hitTree(CColiTreeNode* node);
    void castTree(CColiTreeNode* node);
    inline void hitTriangles(int count, const u16* ids);
    inline void castTriangles(int count, const u16* ids);
    void hitTriangle(u16 id);
    void castTriangle(u16 id);
};

} // namespace coli
} // namespace ml

using ml::coli::CColiObject;

void ColiMoveAabbThreshold(f32* aabb, const f32* v);
