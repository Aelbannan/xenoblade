#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>

// 12-byte walk-region record (manager +0x08 pool): the region's node id
// range, the edge-pool index of its link list, and its quantized origin.
struct ScnNodeRef {
    u16 nodeBase;   // 0x00 first node id of the region
    u16 nodeCount;  // 0x02 node count
    u32 linkList;   // 0x04 edge-pool index of the region's link list
    s16 q0;         // 0x08 quantized origin x (GQR5)
    s16 q1;         // 0x0A quantized origin z (GQR5)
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

// kd-tree node (stride 8) used by findNodeContaining; cell -> edge-list lookup.
struct ScnKdNode {
    u16 edgeBase;
    u16 slotA;
    u16 mask;   // bit per cell: 0 = internal (descend), 1 = leaf
    u8 slotB;
    u8 dims;    // high nibble = x cells, low nibble = z cells
};

// stride-10 per-node record used by expandWalkPath / func_80480F48.
// (+4/+6) select the record by node id; (+0/+2) hold each endpoint's paired id.
struct ScnRec10 {
    u16 node[2];   // paired ids for the two endpoints (+0/+2)
    u16 coord[2];  // endpoint ids (+4/+6)
    u8 grp[2];
};

class UnkClass_8047E110;
// walker step callback held in the slot at 0x9C
typedef bool (UnkClass_8047E110::*ScnWalkFn)(const ScnWalkNode*);

class UnkClass_8047E110 {
public:
    u32 spawnDesc; // 0x00 spawn descriptor (name-guess)
    ScnWalkNode* nodes;   // 0x04 node pool
    ScnNodeRef* nodeRefs; // 0x08 walk-region records
    ScnRec10* links; // 0x0C region link records
    u32 field_0x10;
    u16* edges;           // 0x14 edge pool
    f32 waypointCellSize; // 0x18 quantized waypoint cell size (name-guess)
    f32 baseVertClearance; // 0x1C base vertical clearance (name-guess)
    f32 vertClearance; // 0x20 vertical clearance (name-guess)
    f32 heightLimit[2]; // 0x24 max height step to a neighbour: [0] drop, [1] rise (name-guess)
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
    ml::CVec3 contactPos; // 0x6C best contact position (name-guess)
    u8 field_0x78[4];
    f32 boxRadius;        // 0x7C walk-box radius (name-guess)
    f32 farthestMissDist2; // 0x80 farthest-miss dist^2 (name-guess)
    f32 bestProj;          // 0x84 best forward projection (name-guess)
    f32 portalScaleX;       // 0x88 x-portal threshold scale (name-guess)
    f32 portalScaleZ;       // 0x8C z-portal threshold scale (name-guess)
    u16 contactFlags; // 0x90 contact-probe flags: bit 0 farthest miss, bit 1 best projection (name-guess)
    u8 field_0x92[2];
    u32 waypointTable; // 0x94 waypoint table pointer (name-guess)
    u32 tableCursor;   // 0x98 current table cursor (name-guess)
    ScnWalkFn callback; // 0x9C walker step callback

    void init(WalkSpawnDesc* desc);
    s32 findNodeContaining(const ml::CVec3* pos);
    s32 findClosestNeighbor(const ml::CVec3* pos, s32 index, f32 clearance);
    // node may be walked under the current flags (closed nodes only while
    // the walk box is active; bit 2 nodes only when the flags allow them)
    bool isNodeUsable(const ScnWalkNode* node) const {
        if (!(flags & 1) && (node->reserved8 & 2))
            return false;
        if (!(flags & 2)) {
            if (node->reserved8 & 4)
                return false;
        } else if (!(flags & 4) && (node->reserved8 & 4)) {
            return false;
        }
        return true;
    }
    s32 findNode(u32* outSeg, u32* outNode, const ml::CVec3* pos, f32 clearance);
    s32 resolveNodeAtPos(u32* outValue, u32* outNode, s32 value, s32 idx, const ml::CVec3* pos, f32 clearance);
    s32 buildCandidateList(u16* out, s32 a, s32 b, s32 mode);
    s32 collectGroupLinks(u16* out, const u16* list, s32 count, s32 region, s32 node);
    bool scanNeighbors(const ScnWalkNode* node, s32 value, s32 slotSel);
    s32 expandWalkPath(u16* out, s32 seed, s32 dir = 0);
    void computeWalkDirection(ml::CVec3* out, const ml::CVec3* pos, s32 idxA, s32 idxB);
    s32 fetchWalkTarget(ScnVecWords* out, s32 idx, s32 idx2);
    s32 floodFillWalkTable(u16* out, s32 count1, s32 count2);
    s32 queryWalkTable(u16* outResult, u16* outValue, s32 p1, s32 p2, s32 p3, s32 p4);
    s32 seedPathTable(u16* out, const u16* weights, const u32* bits, s32, s32, s32 startA, s32 startB, s32 limit);
    void stepToBestNeighbor(u16* out, const u16* weights, const u32* bits, s32 start, s32 count, const ScnNodeRef& region);
    s32 findPathBfs(u16* outFound, u16* outBuf, s32 limit, s32 key, s32 goal, s32 recIdx);
    s32 findPathBidirectional(u16* outPath, u16* outAux, s32 limit, s32 seedA, s32 seedB);
    bool testPortalCrossing(const ml::CVec3* position, s32 startNode, s32 goalNode, f32 clearance);
    s32 hasNeighbor(u32 nodeIndex, s32 value);
    bool compareRecords(s32 value, s32 idxA, s32 idxB);
    void setWalkBox(f32 a, f32 b, const ScnVecWords* v, f32 c);
    bool probeWalkerContact(const ScnWalkNode* node);
    bool isNodeInWalkBox(const ScnWalkNode* node);
    bool isNodeAtPosition(const ScnWalkNode* node);
    void rebuildWalkBox(const ml::CVec3* cornerA, const ml::CVec3* cornerB, f32 paramF);
    void setWalkBoxCenter(const ml::CVec3* v);
    void setWalkBoxBounds(const ml::CVec3* cornerMin, const ml::CVec3* cornerMax);
    s32 searchWalkGraph(s32 startNode);
    s32 isNodeBlocked(u32 nodeIndex);
    s32 stepWalker(s32 idx);
};

namespace nw4r {
namespace db {
void Warning(const char* file, int line, const char* fmt, ...);
}
} // namespace nw4r


// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

// Walk-graph float constants (retail .rodata pool)
extern "C" const f32 lbl_eu_8066A898;
extern "C" const f32 lbl_eu_8066A8B4;
extern "C" const f32 lbl_eu_8066A8AC;
