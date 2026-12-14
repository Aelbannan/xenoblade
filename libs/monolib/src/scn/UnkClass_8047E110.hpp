#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>

// 12-byte per-node reference record (manager +0x08 pool): neighbour run
// start/count over the waypoint pool, an edge-list index, two spare ids.
struct ScnNodeRef {
    u16 edgeStart;   // 0x00 first neighbour pool index
    u16 edgeCount;   // 0x02 neighbour count
    u32 edgeListIndex; // 0x04 edge-list index (name-guess)
    u16 field_0x8;   // 0x08
    u16 field_0xa;   // 0x0a
};

// 10-byte per-node lookup record (manager +0x0C pool): two alternate ids, a
// value, and two flag bytes.
struct ScnNodeMap {
    u16 field_0x0;   // 0x00
    u16 field_0x2;   // 0x02
    u16 field_0x4;   // 0x04
    u16 field_0x6;   // 0x06
    u8 field_0x8;    // 0x08
    u8 field_0x9;    // 0x09
};

// Walk-graph node pool entry (stride 0x10).
struct ScnWalkNode {
    union {
        u32 reserved; // reinterpreted as f32 by fetchWalkTarget
        f32 xPos;
    };
    u32 edgeOffset;
    u16 reserved8;
    u8 width;
    u8 depth;
    s16 x;
    s16 z;
};

// Walk graph header stored at the manager base.
struct ScnWalkGraph {
    u32 reserved;
    ScnWalkNode* nodes;
    u8 reserved8[12];
    u16* edges;
};

// 12-byte word triple copied verbatim as raw words.
struct ScnVecWords {
    u32 field_0x0;
    u32 field_0x4;
    u32 field_0x8;
};

// 12-byte reference block / pointer-to-member slot.
struct ScnPtmf {
    u32 field_0x0;
    u32 field_0x4;
    u32 field_0x8;
};

// Spawn descriptor consumed by func_8047E110 (offsets are rebased against
// the descriptor address itself).
struct WalkSpawnDesc {
    u32 nodeCount;       // 0x00 walk node count (name-guess)
    u32 offNodes;      // 0x04 relative pointer
    u32 field_0x8;
    u32 offEdges;      // 0x0C relative pointer
    u32 walkTableEntryCount; // 0x10 walk-table entry count (name-guess)
    u32 offField14;    // 0x14 relative pointer
    u32 field_0x18;
    u32 offField1C;    // 0x1C relative pointer
    u32 field_0x20;
    u32 offField24;    // 0x24 relative pointer
    u32 offRef;        // 0x28 relative pointer to a DescRef block
    f32 waypointCellSize; // 0x2C quantized waypoint cell size (name-guess)
    f32 vertClearanceMargin; // 0x30 added to 1.0f in init for the base vertical clearance (name-guess)
};

// Block referenced by WalkSpawnDesc::offRef.
struct WalkDescRef {
    u8 field_0x0[0x18];
    u32 relField18; // relative pointer
    u32 relField1C; // relative pointer
};

// Per-node distance info used by stepToBestNeighbor (overlays 4-byte ScnWpKey).
struct WalkDistInfo {
    u16 baseIndex;
    u16 limit;
};

// kd-tree node (stride 8) used by findNodeContaining; cell -> edge-list lookup.
struct ScnKdNode {
    u16 edgeBase;
    u16 slotA;
    u16 mask;   // bit per cell: 0 = internal (descend), 1 = leaf
    u8 slotB;
    u8 dims;    // high nibble = x cells, low nibble = z cells
};

// quantized waypoint block (stride 12); the halfwords at +8/+A are read as
// floats through GQR5 dequantization.
struct ScnWpQ {
    u16 pad[4];
    s16 q0; // +8
    s16 q1; // +A
};

// stride-10 per-node record used by expandWalkPath / func_80480F48.
// (+4/+6) select the record by node id; (+0/+2) hold each endpoint's paired id.
struct ScnRec10 {
    u16 node[2];   // paired ids for the two endpoints (+0/+2)
    u16 coord[2];  // endpoint ids (+4/+6)
    u8 grp[2];
};

// edge-list block (stride 12) referenced by ScnRec10 coordinates.
struct ScnBlockC {
    u8 pad[4];
    u32 edgeBase;
};

// Fe48Table extended view (+0x14 range-limit word read by expandWalkPath).
struct Fe48TableExt {
    u8 pad[0x14];
    u32 rangeLimit; // range-limit word (name-guess)
};

// query record consumed by probeWalkerContact.
struct WalkHitQuery {
    f32 posY; // query Y position (name-guess)
    u8 pad[6];
    u8 gxCell; // 0xA
    u8 gzCell; // 0xB
    s16 gridX; // 0xC
    s16 gridZ; // 0xE
};

struct WalkDistInfo;
struct WalkQueryInfo;

class UnkClass_8047E110 {
public:
    u32 spawnDesc; // 0x00 spawn descriptor (name-guess)
    ScnWalkNode* nodes;   // 0x04 node pool
    u32 quantWaypointPool; // 0x08 quantized waypoint pool (name-guess)
    u32 rec10Pool; // 0x0C stride-10 record pool (name-guess)
    u32 field_0x10;
    u16* edges;           // 0x14 edge pool
    f32 waypointCellSize; // 0x18 quantized waypoint cell size (name-guess)
    f32 baseVertClearance; // 0x1C base vertical clearance (name-guess)
    f32 vertClearance; // 0x20 vertical clearance (name-guess)
    f32 heightDropLimit; // 0x24 max height drop to a neighbour (name-guess)
    f32 heightRiseLimit; // 0x28 max height rise to a neighbour (name-guess)
    u32 field_0x2C;
    u32 field_0x30;
    u32 field_0x34;
    u32 flags;      // 0x38 flags (bit 0 = walk box active)
    u32 boundsBlock; // 0x3C bounds block pointer (name-guess)
    u32 kdNodePool;  // 0x40 kd-tree node pool (name-guess)
    u32 projSlotPool; // 0x44 projection slot pool (name-guess)
    ml::CVec3 boxMin;         // 0x48 walk-box min corner
    ml::CVec3 boxMax;         // 0x54 walk-box max corner
    ml::CVec3 dir;            // 0x60 travel direction
    f32 contactPos[3]; // 0x6C contact pos (name-guess)
    u8 field_0x78[4];
    f32 boxRadius;        // 0x7C walk-box radius (name-guess)
    f32 farthestMissDist2; // 0x80 farthest-miss dist^2 (name-guess)
    f32 bestProj;          // 0x84 best forward projection (name-guess)
    f32 portalScaleX;       // 0x88 x-portal threshold scale (name-guess)
    u8 pad_0x8C[4];
    u16 contactFlags; // 0x90 contact-probe flags: bit 0 farthest miss, bit 1 best projection (name-guess)
    u8 field_0x92[2];
    u32 waypointTable; // 0x94 waypoint table pointer (name-guess)
    u32 tableCursor;   // 0x98 current table cursor (name-guess)
    ScnPtmf callback; // 0x9C null pointer-to-member block

    void init(WalkSpawnDesc* desc);
    s32 findNodeContaining(const ml::CVec3* pos);
    s32 findClosestNeighbor(const ml::CVec3* pos, s32 index, f32 clearance);
    s32 findNode(u32* outSeg, u32* outNode, const ml::CVec3* pos, f32 clearance);
    s32 resolveNodeAtPos(u32* outValue, u32* outNode, s32 value, s32 idx, const ml::CVec3* pos, f32 clearance);
    s32 buildCandidateList(u16* out, s32 a, s32 b, s32 mode);
    bool scanNeighbors(const WalkQueryInfo* info, s32 value, s32 slotSel);
    s32 expandWalkPath(u16* out, s32 seed, s32 dir = 0);
    void computeWalkDirection(ml::CVec3* out, const ml::CVec3* pos, s32 idxA, s32 idxB);
    s32 fetchWalkTarget(ScnVecWords* out, s32 idx, s32 idx2);
    s32 floodFillWalkTable(u16* out, s32 count1, s32 count2);
    s32 queryWalkTable(u16* outResult, u16* outValue, s32 p1, s32 p2, s32 p3, s32 p4);
    s32 seedPathTable(u16* out, const u16* weights, const u32* bits, s32, s32, s32 startA, s32 startB, s32 limit);
    void stepToBestNeighbor(u16* out, const u16* weights, const u32* bits, s32 start, s32 count, const WalkDistInfo& info);
    s32 findPathBfs(u16* outFound, u16* outBuf, s32 limit, s32 key, s32 goal, s32 recIdx);
    s32 findPathBidirectional(u16* outPath, u16* outAux, s32 limit, s32 seedA, s32 seedB);
    bool testPortalCrossing(const ml::CVec3* position, s32 startNode, s32 goalNode, f32 clearance);
    s32 hasNeighbor(u32 nodeIndex, s32 value);
    bool compareRecords(s32 value, s32 idxA, s32 idxB);
    void setWalkBox(f32 a, f32 b, const ScnVecWords* v, f32 c);
    void probeWalkerContact();
    void isNodeInWalkBox();
    void isNodeAtPosition();
    void rebuildWalkBox(const ml::CVec3* cornerA, const ml::CVec3* cornerB, f32 paramF);
    void setWalkBoxCenter(const ml::CVec3* v);
    void setWalkBoxBounds(const ml::CVec3* cornerMin, const ml::CVec3* cornerMax);
    s32 searchWalkGraph(s32 startNode);
    s32 isNodeBlocked(u32 nodeIndex);
    s32 stepWalker(s32 idx);
};

// quantized walk-table key record (indexed by coordinate selector): covers
// node ids [base, base+range) for the BFS distance map.
struct ScnWpKey {
    u16 base;
    u16 range;
};

// walker step callback invoked through the ptmf slot at 0x9C
// (retail lowers calls through it to __ptmf_scall)
typedef bool (UnkClass_8047E110::*ScnWalkFn)(const ScnWalkNode*);

namespace nw4r {
namespace db {
void Warning(const char* file, int line, const char* fmt, ...);
}
} // namespace nw4r

// Query descriptor consumed by scanNeighbors.
struct WalkQueryInfo {
    u32 field_0x0;
    u32 edgeListIndex; // edge-list index (name-guess)
    u16 statusFlags;   // status flags (name-guess)
};

// Foreign data table read by queryWalkTable (+0x8 = waypoint table pointer).
// const so loads of its fields hoist across calls.
struct Fe48Table {
    u32 field_0x0;
    u32 field_0x4;
    u32 field_0x8;
};

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

// Walk-graph float constants (retail .rodata pool)
extern "C" const f32 lbl_eu_8066A898;
extern "C" const f32 lbl_eu_8066A8B4;
extern "C" const f32 lbl_eu_8066A8AC;
extern "C" u32 sDefaultPositionCallbackBlock[4]; // ptmf reference block copied into the 0x9C slot
