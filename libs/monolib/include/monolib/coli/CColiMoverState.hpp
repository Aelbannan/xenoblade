#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/coli/ColiQueryState.hpp"
#include "monolib/scn/ScnIdFile.hpp"

// Collision data of the current map (the 'IDDE' file loaded by CScnColiHandle::parseChunks)
// and the queries against it. The names of the members and types are guesses (name-guess).
//
// The data has three parts:
//  - the static faces, found through the triangle tree of CColiTriTree;
//  - the volumes: placed meshes, which the same tree lists next to the faces;
//  - the movers: meshes whose matrix changes while the game runs (elevators, doors).
//
// A query (collideSphere, collideSegment, ...) picks its callbacks, walks the tree, then
// repeats the walk inside every volume and mover the query touches, in their own space.
// Its hits are left in sColiHitList (scn/ScnColiHits.hpp).

struct ColiTreeNode;
struct ColiBvhNode;
struct CColiQuadEdges;
struct CColiQuad;

// Chunks of the IDDE file.
enum {
    COLI_CHUNK_FACES = 1,
    COLI_CHUNK_MESHES = 2,
    COLI_CHUNK_VERTS = 5,
    COLI_CHUNK_EDGE_NORMALS = 6,
    COLI_CHUNK_NORMALS = 7,
    COLI_CHUNK_CATEGORIES = 8,
    COLI_CHUNK_TREE = 0xA,
    COLI_CHUNK_VOLUME_REFS = 0xB,
    COLI_CHUNK_VOLUMES = 0xC,
    COLI_CHUNK_UNUSED = 0xD,
    COLI_CHUNK_PALETTE = 0x10,
    COLI_CHUNK_SIGHT = 0x11,
    COLI_CHUNK_SCROLLS = 0x12,
    COLI_CHUNK_MOVERS = 0x13
};

// 3x4 matrix that can be assigned.
struct CColiMtx {
    f32 m[3][4];
};

// Run of faces with its own tree (chunk 2).
struct CColiMesh {
    // name-guess
    enum Flag {
        FLAG_FLOOR = 0x1  // counts for collideVerticalFloor
    };

    u8 pad_00;
    u8 flags;         // 0x01 - Flag
    u16 faceCount;    // 0x02
    u32 rootIndex;    // 0x04 - tree node the queries start from
    u32 facesOffset;  // 0x08 - offset of its faces from the start of the IDDE file
};

// Mover as the file describes it (chunk 0x13).
struct CColiMoverDef {
    u16 meshIndex;  // 0x00
    u16 id;         // 0x02 - bit in sColiDisabledVolumes; findMover searches for it
    f32 m[12];      // 0x04 - start matrix
    f32 invScale;   // 0x34 - scales a length to the space of the mesh
    f32 radius;     // 0x38 - bounding sphere
};

// Placed mesh (chunk 0xC).
struct CColiVolume {
    // name-guess
    enum Flag {
        FLAG_UNEVEN_SCALE = 0x8000  // of idFlags
    };

    u16 meshIndex;      // 0x00
    u16 idFlags;        // 0x02 - bit in sColiDisabledVolumes, and Flag
    Mtx mtx;            // 0x04 - volume to world
    Mtx inv;            // 0x34 - world to volume
    ml::CVec3 aabbMax;  // 0x64
    ml::CVec3 aabbMin;  // 0x70
    f32 invScale;       // 0x7C - scales a length to the space of the mesh
};

// Current state of a mover.
struct CColiMover {
    // name-guess
    enum Flag {
        FLAG_MOVED = 0x2  // set by setMoverMatrix, until clearMoverMoved
    };

    u32 flags;          // 0x00 - Flag
    f32 field_0x04;     // 0x04 - only ever cleared
    CColiMtx mtx;       // 0x08 - mover to world
    CColiMtx inv;       // 0x38 - world to mover
    CColiMtx savedMtx;  // 0x68 - the matrices before the last move
    CColiMtx savedInv;  // 0x98
    ml::CVec3 aabbMax;  // 0xC8 - bounds of the last move
    ml::CVec3 aabbMin;  // 0xD4
};

// One collision triangle (chunk 1, and the runs of the volumes). The names are guesses.
struct CColiFace {
    f32 planeDist;   // 0x00 - distance of its plane from the origin along the normal
    u16 vertIdx[3];  // 0x04 - corners (vertex table)
    u16 edgeIdx;     // 0x0A - record of its three edge normals
    u8 colorIdx[3];  // 0x0C - palette index of each corner
    u8 scrollIdx;    // 0x0F - 1 + index of its scroll pair (0: does not scroll)
    u16 normalIdx;   // 0x10 - normal (packed normal table)
    u16 category;    // 0x12 - index into the category flag table
};

// Chunk 1 of the IDDE file: a 0x20-byte header, then the static triangles
// (ScnResEntry::count of them).
struct ColiFaceChunk {
    u32 field_0x00;
    u32 rootIndex;       // 0x04 - tree node the queries start from
    u8 field_0x08[0x18];
    CColiFace faces[1];  // 0x20
};

// Chunk 0xA: offsets, from the start of the IDDE file, of the triangle tree's
// three tables.
struct ColiTreeChunk {
    u32 pad_00;
    s32 nodesOffset;    // 0x04
    s32 vertsOffset;    // 0x08
    s32 indicesOffset;  // 0x0C
};

// Chunk 0x11: offsets, from the start of the chunk, of the sight-quad tables.
struct ColiRayChunk {
    u32 vertsOffset;       // 0x00
    u32 normalsOffset;     // 0x04
    u32 edgesOffset;       // 0x08
    u32 quadsOffset;       // 0x0C
    u32 quadCount;         // 0x10
    u32 bvhNodesOffset;    // 0x14
    u32 bvhIndicesOffset;  // 0x18

    template <typename T> T* getData(u32 offset) { return (T*)((u8*)this + offset); }
};

// Entry of the list the tree leaves point at (chunk 0xB).
struct CColiVolumeRef {
    u16 type;   // 0x00 - 0: volume (nothing else is handled)
    u16 index;  // 0x02
};

// Tree over the faces and volumes (chunk 0xA) and the one over the sight quads (chunk
// 0x11). The real name of the class is unknown.
class CColiTriTree {
public:
    CColiTriTree() { reset(); }
    ~CColiTriTree();

    void reset();
    bool hasTriTree();
    void setTriTree(ScnIdFile* file, ColiTreeChunk* chunk);
    void setBvh(ColiBvhNode* nodes, u16* nodeIndices);

    ColiTreeNode* treeNodes;  // 0x00
    ml::CVec3* treeVerts;     // 0x04 - corners of the node boxes
    u16* treeIndices;         // 0x08 - child and leaf lists
    ColiBvhNode* bvhNodes;    // 0x0C
    u16* bvhIndices;          // 0x10
};

class CColiMoverState : public CColiTriTree {
public:
    typedef void (CColiMoverState::*FaceCb)(CColiFace* face);
    typedef void (CColiMoverState::*VolumeRefCb)(CColiVolumeRef* ref);
    typedef void (CColiMoverState::*HitCb)(ml::CVec3* pos, ml::CVec3* normal);
    typedef void (CColiMoverState::*FaceListCb)(u16* list, int count);
    typedef bool (CColiMoverState::*RejectCb)(f32 normalY);

    CColiMoverState() {
        mMovers = nullptr;
        initColiMover();
    }
    ~CColiMoverState();

    ScnIdFile* mFile;             // 0x14
    ml::CVec3* mVerts;            // 0x18
    s16 (*mNormals)[3];           // 0x1C - face normals, 1/16384 scale
    // Three normals per face: in its plane, pointing in from each edge (same scale). The alignment
    // attribute decides how CScnColiHandle::parseChunks, which fills this member in, is compiled.
    s16 (*mEdgeNormals ALIGN(4))[3][3];
    ml::CVec3* mPalette;          // 0x24 - vertex colours
    u32* mCategoryFlags;          // 0x28 - flags of each face category
    CColiFace* mStaticFaces;      // 0x2C - faces of mFaceChunk
    CColiFace* mFaces;            // 0x30 - faces being tested: the static ones or a mesh's
    ColiFaceChunk* mFaceChunk;    // 0x34
    CColiMesh* mMeshes;           // 0x38
    CColiVolumeRef* mVolumeRefs;  // 0x3C
    CColiVolume* mVolumes;        // 0x40
    CColiMoverDef* mMoverDefs;    // 0x44
    void* mUnusedChunk;           // 0x48 - never read
    f32* mScrolls;                // 0x4C - x and z speed of each moving floor
    nw4r::math::VEC3* mQuadVerts; // 0x50 - tables of the sight quads
    ml::CVec3* mQuadNormals;      // 0x54
    CColiQuadEdges* mQuadEdges;   // 0x58
    CColiQuad* mQuads;            // 0x5C
    CColiMover* mMovers;          // 0x60 - one per mover definition
    f32 mRejectMaxY;              // 0x64 - range of normal.y isWallNormal rejects
    f32 mRejectMinY;              // 0x68
    u32 mFaceCount;               // 0x6C - static faces
    u32 mVolumeRefCount;          // 0x70
    s32 mQuadCount;               // 0x74
    u32 mMoverCount;              // 0x78

    // Callbacks of the current query.
    FaceCb mFaceCb;            // 0x7C - tests a face
    VolumeRefCb mVolumeRefCb;  // 0x88 - collects the volumes the query touches
    HitCb mHitCb;              // 0x94 - takes a hit in the space of the tested faces
    HitCb mWorldHitCb;         // 0xA0 - takes a hit of a volume or mover, back in the world
    FaceListCb mFaceListCb;    // 0xAC - visits the faces of a tree leaf
    RejectCb mRejectCb;        // 0xB8 - true: the normal is not wanted

    // Faces of a mesh. (name-guess)
    CColiFace* getFaces(const CColiMesh* mesh) const {
        return (CColiFace*)((u8*)mFile + mesh->facesOffset);
    }

    void initColiMover();
    void setRayTables(ColiRayChunk* chunk);
    bool hasRayTable();

    // Leaves of the trees.
    void dispatchFaces(u16* list, u16 count);
    void visitVolumeRefs(u16* list, int count);
    bool testQuads(u16* list, int count);

    // Face callbacks.
    void ignoreFace(CColiFace* face);
    void testFaceSphere(CColiFace* face);
    void testFaceSegment(CColiFace* face);
    void testFaceRay(CColiFace* face);
    void testFaceSegmentGated(CColiFace* face);
    void testFaceSphereFront(CColiFace* face);
    void clipTri6Plane(CColiFace* face);
    void finishSegmentHit();
    void finishSphereHit();

    // Volume callbacks.
    void ignoreVolumeRef(CColiVolumeRef* ref);
    void collectVolumeSphere(CColiVolumeRef* ref);
    void collectVolumeSphereFront(CColiVolumeRef* ref);
    void collectVolumeSegment(CColiVolumeRef* ref);
    void collectVolumeRay(CColiVolumeRef* ref);
    void collectVolumeVertical(CColiVolumeRef* ref);
    void collectVolumeBox(CColiVolumeRef* ref);

    // Hit callbacks.
    void ignoreHit(ml::CVec3* pos, ml::CVec3* normal);
    void addHit(ml::CVec3* pos, ml::CVec3* normal);
    void addHitFront(ml::CVec3* pos, ml::CVec3* normal);
    void keepNearestHit(ml::CVec3* pos, ml::CVec3* normal);
    void keepNearestHitY(ml::CVec3* pos, ml::CVec3* normal);
    void streamPolygon(ml::CVec3* verts, ml::CVec3* normal);
    void hitToWorld(ml::CVec3* pos, ml::CVec3* normal);
    void hitToWorldScaled(ml::CVec3* pos, ml::CVec3* normal);
    void hitToWorldGated(ml::CVec3* pos, ml::CVec3* normal);
    void hitToWorldScaledGated(ml::CVec3* pos, ml::CVec3* normal);
    void polygonToWorld(ml::CVec3* verts, ml::CVec3* normal);

    // Face list callbacks.
    void visitFaces(u16* list, int count);
    void visitFacesIncluded(u16* list, int count);
    void ignoreFaces(u16* list, int count);

    // Normal callbacks.
    bool isWallNormal(f32 normalY);
    bool isNotFloorNormal(f32 normalY);

    void makeObbPlanes(ml::CVec3 center, const ml::CMat34& mtx, f32 halfY, f32 halfX, f32 halfZ);

    // Volumes and movers.
    u32 beginMover(CColiMover* mover, CColiMoverDef* def, u32 index);
    void setMovers(CColiMoverDef* defs, int count);
    void disableVolume(int id);
    void enableVolume(int id);
    void setMoverMatrix(int index, const CColiMtx* mtx);
    void clearMoverMoved(int index);
    CColiMtx* getMoverMatrix(int index);
    int findMover(int id);

    // Steps the queries share.
    inline void setFilter(u32 exclude, u32 include);
    inline void beginQuery();
    inline void enterVolume(CColiVolume* volume, CColiMesh* mesh);

    // Queries. `exclude` and `include` select the face categories by their flags.
    void collideSphere(const ml::CVec3& center, u32 exclude, int include, f32 radius);
    void collideSphereFront(const ml::CVec3& center, u32 exclude, int include, f32 radius);
    void collideBox(ColiStreamCb callback, const ml::CMat34& mtx, u32 exclude, u32 include, f32 halfY,
                    f32 halfX, f32 halfZ);
    void collideSegment(const ml::CVec3& start, const ml::CVec3& end, u32 exclude, u32 include, u32 allHits);
    void collideRay(const ml::CVec3& start, const ml::CVec3& end, u32 exclude, u32 include, u32 allHits);
    void collideVertical(const ml::CVec3& pos, u32 exclude, u32 include, u32 allHits, f32 rayLen,
                         f32 minNormalY);
    void collideVerticalFloor(const ml::CVec3& pos, u32 exclude, u32 include, f32 rayLen, f32 minNormalY);
    bool isSightBlocked(const ml::CVec3& from, const ml::CVec3& to);
    u32 getGroundMotion(ml::CVec3& pos, ml::CVec3& motion, f32* angle, u32 exclude, u32 include,
                        f32 rayLen, f32 minNormalY);

    // Tree walks and what starts them (CColiTriTree).
    inline void visitLeaf(ColiTreeNode* node);
    void walkSphereTree(ColiTreeNode* node);
    void walkSegTree(ColiTreeNode* node);
    void walkVerticalTree(ColiTreeNode* node);
    void walkBoxTree(ColiTreeNode* node);
    bool walkBvh(ColiBvhNode* node);
    void querySphere(const ml::CVec3& center, int root, f32 radius);
    void querySegment(const ml::CVec3& start, const ml::CVec3& end, int root);
    void queryVertical(const ml::CVec3& bottom, int root, f32 topY);
    void queryBox(const ml::CVec3* axes, const ml::CVec3& center, f32 halfY, f32 halfX, f32 halfZ, int root);
    bool queryBvh(const ml::CVec3& from, const ml::CVec3& to);
};

extern CColiMoverState sColiMoverState;
