#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/coli/code_804B59C8.hpp"
#include "monolib/scn/ScnIdFile.hpp"

// Collision mover state.  The single instance is the 0xC4-byte .bss global
// sColiMoverState, defined in coli/code_804B59C8.cpp (whose static
// initializer constructs it and registers its destructor).  CScnColiHandle::parseChunks
// in scn/code_804BC9EC.cpp fills its table pointers from the map's 'IDDE'
// chunk file.
//
// The registration passes install per-stage callbacks into the five
// member-function-pointer slots at 0x7C..0xB8 and the query walkers dispatch
// through them: a triangle sampler (0x7C), a volume-index collector (0x88),
// two hit sinks (0x94 / 0xA0), a triangle-list registrar (0xAC) and a height
// gate (0xB8).
//
// Retail evidence for the base class: the derived destructor's extab entry
// is a DESTROYBASE action at offset 0 naming the separate out-of-line base
// destructor, whose body is reset(); the sinit runs reset() before the
// derived constructor body, and the derived dtor re-tests `this` for the
// inlined base dtor.  The base's real name is unknown.

// Record types the tables point at (forward-declared ones are defined by the
// coli unit that walks them).
struct ColiTri;
struct ColiNode;
struct CColiMtx4;
struct CColiEntry16;
// 48-byte 3x4 collision matrix.  A struct (not a bare Mtx array) so that a
// whole-matrix copy assignment compiles to the retail 8-byte lwz/stw pair
// schedule.
struct CColiMtx {
    f32 m[3][4];   // 0x00 - row-major 3x4
};
struct Vec;

// 12-byte collision entry (indexed from CColiMoverState::field_0x38).
struct CColiEntry12 {
    u8 field_0x00;    // 0x00
    u8 field_0x01;    // 0x01 - flags (bit 0: the vertical flag pass takes the volume)
    u16 field_0x02;   // 0x02 - bit flags (word = >>5, bit = & 0x1F); triangle count for the debug render
    u32 field_0x04;   // 0x04 - element index (ColiQuerySphere)
    u32 field_0x08;   // 0x08 - byte offset of its CColiFace run in the IDDE file
};


// 0x3C-byte input record: 12 matrix floats plus an extrusion scalar.
struct CColiInEntry {
    u16 field_0x00;   // 0x00 - index into the CColiEntry12 table
    u16 field_0x02;   // 0x02 - seen-bit index
    f32 m[12];        // 0x04 - 12 matrix floats (3x4)
    f32 field_0x34;   // 0x34
    f32 field_0x38;   // 0x38 - half-extent (radius)
};

// 0x80-byte volume entry (indexed from CColiMoverState::field_0x40): 3x3
// rotation with 0x10 row stride at +0x04, full 3x4 matrix at +0x34 and an
// extrusion scale at +0x7C.
struct CColiVolEntry {
    u16 field_0x00;        // 0x00 - index into the CColiEntry12 table
    u16 field_0x02;        // 0x02 - flags (bit 0x8000 selects the triangle-ray callback)
    f32 m[3][4];           // 0x04 - 3x3 rotation (row stride 0x10)
    Mtx field_0x34;        // 0x34 - 3x4 matrix
    ml::CVec3 field_0x64;  // 0x64 - segment start (ColiTestSegSlab family)
    ml::CVec3 field_0x70;  // 0x70 - segment end
    f32 field_0x7C;        // 0x7C - scale
};

// 0xE0-byte mover-state entry (indexed from CColiMoverState::field_0x60).
struct CColiOutEntry {
    u32 field_0x00;        // 0x00 - flags (0 / 2)
    f32 field_0x04;        // 0x04 - 0.0
    CColiMtx mtx;          // 0x08 - current matrix
    CColiMtx inv;          // 0x38 - current inverse
    CColiMtx savedMtx;     // 0x68 - previous matrix
    CColiMtx savedInv;     // 0x98 - previous inverse
    ml::CVec3 aabbMax;     // 0xC8 - translation + radius
    ml::CVec3 aabbMin;     // 0xD4 - translation - radius
};

// One collision triangle (chunk 1, and the runs of the volumes). The names are guesses.
struct CColiFace {
    f32 planeDist;   // 0x00 - distance of its plane from the origin along the normal
    u16 vertIdx[3];  // 0x04 - corners (vertex table)
    u16 edgeIdx;     // 0x0A - record of its three edge normals
    u8 colorIdx[3];  // 0x0C - palette index of each corner
    u8 field_0x0F;   // 0x0F
    u16 normalIdx;   // 0x10 - normal (packed normal table)
    u16 category;    // 0x12 - index into the category flag table
};

// Chunk 1 of the IDDE file: a 0x20-byte header, then the static triangles
// (ScnResEntry::count of them).
struct ColiTriChunk {
    u32 field_0x00;
    u32 rootIndex;       // 0x04 - triangle-tree element the queries start from
    u8 field_0x08[0x18];
    CColiFace tris[1];  // 0x20
};

// Chunk 0xA: offsets, from the start of the IDDE file, of the triangle tree's
// three tables.
struct ColiTreeChunk {
    u32 field_0x00;
    s32 trisOffset;      // 0x04
    s32 vertsOffset;     // 0x08
    s32 indicesOffset;   // 0x0C
};

// Chunk 0x11: offsets, from the start of the chunk, of the ray-cast tables.
struct ColiRayChunk {
    u32 segVertsOffset;    // 0x00
    u32 rayVertsOffset;    // 0x04
    u32 matricesOffset;    // 0x08
    u32 entriesOffset;     // 0x0C
    u32 seenBitBase;       // 0x10
    u32 bvhNodesOffset;    // 0x14
    u32 bvhIndicesOffset;  // 0x18
};

// Registration query: guard flag at +0x00, entry-table index at +0x02.
struct CColiQuery {
    u16 field_0x00;  // 0x00
    u16 field_0x02;  // 0x02
};

// Triangle tree (chunk 0xA via setTriTree) and BVH node tree
// (installRayTables via setBvh): the leading 0x14 bytes of the mover state.
class CColiTriTree {
public:
    CColiTriTree() { reset(); }
    ~CColiTriTree();

    void reset();
    u32 hasTriTree();
    void setTriTree(ScnIdFile* file, ColiTreeChunk* chunk);
    void setBvh(ColiNode* nodes, u16* nodeIndices);

    ColiTri* tris;                 // 0x00 - 12-byte triangle tree elements
    ml::CVec3* verts;              // 0x04 - vertex array (12-byte stride)
    u16* indices;                  // 0x08 - tree index lists
    ColiNode* tris2;               // 0x0C - BVH nodes (12-byte stride)
    u16* indices2;                 // 0x10 - BVH index lists
};

class CColiMoverState : public CColiTriTree {
public:
    typedef void (CColiMoverState::*TriCb)(CColiFace* tri);
    typedef void (CColiMoverState::*QueryCb)(CColiQuery* query);
    typedef void (CColiMoverState::*HitCb)(ml::CVec3* pos, ml::CVec3* nrm);
    typedef void (CColiMoverState::*ListCb)(u16* list, int count);
    typedef u32 (CColiMoverState::*GateCb)(f32 y);

    CColiMoverState() {
        field_0x60 = NULL;
        initColiMover();
    }
    ~CColiMoverState();

    // 0x00-0x10: CColiTriTree.
    ScnIdFile* mFile;              // 0x14 - the 'IDDE' chunk file itself
    ml::CVec3* field_0x18;         // 0x18 - float vertex table (chunk 5)
    s16 (*field_0x1C)[3];          // 0x1C - quantized s16 triples, 1/16384 scale (chunk 7)
    // 0x20 - quantized s16 edge normals, three per triangle (chunk 6). Aligned:
    // retail compiles CScnColiHandle::parseChunks, which fills this member in,
    // without the IR optimizer, and the aligned qualifier is what turns it off.
    s16 (*field_0x20 ALIGN(4))[3][3];
    ml::CVec3* field_0x24;         // 0x24 - second float vertex table (chunk 0x10)
    u32* field_0x28;               // 0x28 - category flag table (chunk 8)
    CColiFace* field_0x2C;        // 0x2C - default triangle table (chunk 1)
    CColiFace* field_0x30;        // 0x30 - current triangle table (chunk 1)
    ColiTriChunk* mTriChunk;       // 0x34 - chunk 1 itself
    CColiEntry12* field_0x38;      // 0x38 - 12-byte entry table (chunk 2)
    CColiQuery* field_0x3C;        // 0x3C - query record table (chunk 0xB)
    CColiVolEntry* field_0x40;     // 0x40 - 0x80-byte volume entry table (chunk 0xC)
    CColiInEntry* field_0x44;      // 0x44 - input entry array, 0x3C-byte stride (chunk 0x13)
    void* field_0x48;              // 0x48 - chunk 0xD, never read
    f32* field_0x4C;               // 0x4C - per-entry scale pair table (chunk 0x12)
    nw4r::math::VEC3* field_0x50;  // 0x50 - segment vertex table (chunk 0x11)
    ml::CVec3* field_0x54;         // 0x54 - ray vertex table (chunk 0x11)
    CColiMtx4* field_0x58;         // 0x58 - 0x30-byte matrix table (chunk 0x11)
    CColiEntry16* field_0x5C;      // 0x5C - 16-byte raycast entry table (chunk 0x11)
    CColiOutEntry* field_0x60;     // 0x60 - 0xE0-byte entry table
    f32 field_0x64;                // 0x64 - upper Y bound (height gate)
    f32 field_0x68;                // 0x68 - lower Y bound
    u32 field_0x6C;                // 0x6C - triangle count (chunk 1)
    u32 field_0x70;                // 0x70 - query record count (chunk 0xB)
    s32 field_0x74;                // 0x74 - seen-bit index base (chunk 0x11)
    u32 field_0x78;                // 0x78 - input entry count (chunk 0x13)
    TriCb field_0x7C;              // 0x7C - triangle sampler
    QueryCb field_0x88;            // 0x88 - volume-index collector
    HitCb field_0x94;              // 0x94 - hit sink
    HitCb field_0xA0;              // 0xA0 - transformed hit sink
    ListCb field_0xAC;             // 0xAC - triangle-list registrar
    GateCb field_0xB8;             // 0xB8 - height gate

    // Triangles of a volume. (name-guess) Retail loads mFile before the offset, which
    // ScnIdFile::getData does not give.
    CColiFace* getFaces(const CColiEntry12* run) const {
        return (CColiFace*)((u8*)mFile + run->field_0x08);
    }

    void initColiMover();
    void DispatchRegCb(u16* entry, u16 value);
    void setSeenBitLst(u16* list, int count);
    bool rayBoxHitTest(u16* list, int count);
    void installRayTables(ColiRayChunk* chunk);
    u32 hasRayTable();

    void Coli_Noop_5B34(CColiFace* tri);
    void samplePlaneAbs(CColiFace* tri);
    void sampleCastRay(CColiFace* tri);
    void sampleInFront(CColiFace* tri);
    void sampleGateRay(CColiFace* tri);
    void samplePlaneOk(CColiFace* tri);
    void clipTri6Plane(CColiFace* tri);
    void resolveHitFwd();
    void resolveHitBwd();

    void Coli_Noop_61F8(CColiQuery* query);
    void appendQryIdx1(CColiQuery* query);
    void appendQryIdx2(CColiQuery* query);
    void appendQryIdx3(CColiQuery* query);
    void appendQryIdx4(CColiQuery* query);
    void appendSlabIdx(CColiQuery* query);
    void appendBoxIdx(CColiQuery* query);

    void Coli_Noop_6634(ml::CVec3* pos, ml::CVec3* nrm);
    void appendScnEntA(ml::CVec3* head, ml::CVec3* info);
    void appendScnEntB(ml::CVec3* head, ml::CVec3* info);
    void regScnHitDist(ml::CVec3* head, ml::CVec3* info);
    void regScnHitVert(ml::CVec3* head, ml::CVec3* info);
    void Coli_InvokeMgrCb_6954(ml::CVec3* pos, ml::CVec3* nrm);
    void xformNrmVecCb(ml::CVec3* in1, ml::CVec3* in2);
    void buildRayTriCb(ml::CVec3* in1, ml::CVec3* in2);
    void Coli_XformNotifyA_6C48(ml::CVec3* a, ml::CVec3* in);
    void buildRayTriC2(ml::CVec3* in1, ml::CVec3* in2);
    void Coli_XformNotifyB_6F58(ml::CVec3* vecs, ml::CVec3* in);

    void regSeenListCb(u16* list, int count);
    void regSeenListC2(u16* list, int count);
    void Coli_Noop_7AC8(u16* list, int count);

    u32 Coli_IsHeightInRange_7044(f32 y);
    u32 Coli_IsUnderCeiling_7074(f32 y);

    void makeObbPlanes(ml::CVec3 center, const ml::CMat34& mtx, f32 scaleY, f32 scaleX, f32 scaleZ);
    u32 regColiVolume(CColiOutEntry* vol, CColiInEntry* in, u32 idx);

    // Mover table (code_804B59C8): input records from chunk 0x13 and the
    // per-entry output matrices.
    void allocMoverTbl(CColiInEntry* input, int count);
    void setSeenBitTbl(int idx);
    void clrSeenBitTbl(int idx);
    void updateMoverSt(int idx, const CColiMtx* data);
    void clearOutFlag(int idx);
    CColiMtx* getOutMatrix(int idx);
    int getMoverEntry(int idx);

    // Registration passes (code_804B59C8).
    void beginLinkPass(const ml::CVec3& offset, u32 flags, int mode, f32 radius);
    void beginColiPass(const ml::CVec3& offset, u32 flags, int mode, f32 radius);
    void obbVolumePass(ColiStreamCb ctx, const ml::CMat34& mtx, u32 flagsA, u32 flagsB, f32 sx, f32 sy, f32 sz);
    void segVolumePass(const ml::CVec3& data, const ml::CVec3& pos2, u32 flagsA, u32 flagsB, u32 flag);
    void segVolumeFrontPass(const ml::CVec3& data, const ml::CVec3& pos2, u32 flagsA, u32 flagsB, u32 flag);
    void updownRayPass(const ml::CVec3& pos, u32 filterA, u32 mode, u32 flag, f32 rayLen, f32 yBound);
    void updownRayFlag(const ml::CVec3& pos, u32 filterA, u32 mode, f32 rayLen, f32 yBound);
    bool launchRayScan(const ml::CVec3& a, const ml::CVec3& b);
    u32 scanVertQuery(ml::CVec3& src, ml::CVec3& dst, f32* angle, u32 flagsA, u32 flagsB, f32 yOff,
                      f32 yRange);

    // Tree walkers and query entry points (code_804BAE10).  They call the
    // mover-state hooks (DispatchRegCb, setSeenBitLst, rayBoxHitTest), so
    // they are members of the derived class, not of CColiTriTree.
    void walkSphereTree(ColiTri* tri);
    void walkSegTree(ColiTri* tri);
    void walkBoxTreeA(ColiTri* tri);
    void walkBoxTreeB(ColiTri* tri);
    bool walkBvhSplit(ColiNode* node);
    void querySphere(const ml::CVec3& src, int idx, f32 radius);
    void querySegmentSweep(const ml::CVec3& a, const ml::CVec3& b, int idx);
    void queryBoxPt(const ml::CVec3& src, int idx, f32 radius);
    void queryOrientBox(const ml::CVec3* pts, const ml::CVec3& base, f32 s0, f32 s1, f32 s2, int idx);
    bool queryBoxBvh(const ml::CVec3& minSrc, const ml::CVec3& maxSrc);
};

extern CColiMoverState sColiMoverState;
