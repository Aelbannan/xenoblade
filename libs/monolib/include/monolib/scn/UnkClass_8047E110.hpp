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

// kd-tree node (stride 8) used by findNodeContaining; cell -> edge-list lookup.
struct ScnKdNode {
    u16 edgeBase;
    u16 slotA;  // slot holding the grid origin
    u16 mask;   // bit per cell: 0 = internal (descend), 1 = leaf
    u8 slotB;   // slot holding the cells-per-unit scale
    u8 cellsX : 4;
    u8 cellsZ : 4;
};

// x/z pair shared by the kd-tree nodes: grid origins and cell scales.
// The accessors are guessed names; the operand order of the multiplications in
// findNodeContaining shows that the scale was read through an inline call.
struct ScnKdSlot {
    f32 x;
    f32 z;

    const f32& getX() const { return x; }
    const f32& getZ() const { return z; }
};

// Block referenced by WalkSpawnDesc::offRef: the bounds of the whole walk
// area and the kd-tree that finds the region under a position.
struct WalkDescRef {
    u32 field_0x0;
    f32 maxX;       // 0x04
    f32 minX;       // 0x08
    f32 maxZ;       // 0x0C
    f32 minZ;       // 0x10
    u32 listBase;   // 0x14 edge-pool index of the kd-tree's lists
    u32 offSlots;   // 0x18 relative to the descriptor
    u32 offNodes;   // 0x1C relative to the descriptor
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
    const WalkSpawnDesc* spawnDesc; // 0x00 spawn descriptor (name-guess)
    ScnWalkNode* nodes;   // 0x04 node pool
    ScnNodeRef* nodeRefs; // 0x08 walk-region records
    ScnRec10* links; // 0x0C region link records
    u32 field_0x10;
    u16* edges;           // 0x14 edge pool
    f32 waypointCellSize; // 0x18 quantized waypoint cell size (name-guess)
    f32 baseVertClearance; // 0x1C base vertical clearance (name-guess)
    f32 vertClearance; // 0x20 vertical clearance (name-guess)
    f32 heightLimit[2]; // 0x24 max height step to a neighbour: [0] drop, [1] rise (name-guess)
    ml::CVec3 field_0x2C; // 0x2C position the walk box was set from
    u32 flags;      // 0x38 flags (bit 0 = walk box active)
    const WalkDescRef* boundsBlock; // 0x3C area bounds and kd-tree header (name-guess)
    const ScnKdNode* kdNodePool;  // 0x40 kd-tree node pool (name-guess)
    const ScnKdSlot* projSlotPool; // 0x44 projection slot pool (name-guess)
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
    u16* waypointTable; // 0x94 link distances written by floodFillWalkTable (name-guess)
    u16* tableCursor;   // 0x98 link-id lists behind them (name-guess)
    ScnWalkFn callback; // 0x9C walker step callback

    void init(WalkSpawnDesc* desc);
    s32 findNodeContaining(const ml::CVec3* pos);
    s32 findClosestNeighbor(const ml::CVec3* pos, s32 index, f32 clearance);
    // node may be walked under the current flags (closed nodes only while
    // the walk box is active; bit 2 nodes only when the flags allow them)
    bool isNodeUsable(const ScnWalkNode* node) {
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
    // node `id` is in the link list of `node` (name-guess)
    bool isLinked(const ScnWalkNode& node, s32 id) {
        u16 count = edges[node.edgeOffset];
        const u16* p = &edges[node.edgeOffset + 1];
        for (s32 k = 0; k < count; k++, p++) {
            if (id == *p)
                return true;
        }
        return false;
    }
    s32 findNode(s32* outSeg, s32* outNode, const ml::CVec3* pos, f32 clearance);
    s32 resolveNodeAtPos(s32* outValue, s32* outNode, s32 value, s32 idx, const ml::CVec3* pos, f32 clearance);
    s32 buildCandidateList(u16* out, s32 a, s32 b, s32 mode);
    s32 collectGroupLinks(u16* out, const u16* list, s32 count, s32 region, s32 node);
    bool scanNeighbors(const ScnWalkNode* node, s32 value, s32 slotSel);
    s32 expandWalkPath(u16* out, s32 seed, s32 dir = 0);
    void getNodeCenter(ml::CVec3* out, const ScnWalkNode* node); // name-guess; stripped in retail
    void computeWalkDirection(ml::CVec3* out, const ml::CVec3* pos, s32 idxA, s32 idxB);
    s32 fetchWalkTarget(ml::CVec3* out, s32 idx, s32 idx2);
    s32 floodFillWalkTable(u16* out, s32 count1, s32 count2);
    // true when the two candidate lists at the cursor share no link; the
    // first shared one goes to `out` otherwise (name-guess)
    bool isCandidatesDisjoint(u16* out, s32 countA, s32 countB) const {
        const u16* b = tableCursor + countA;
        const u16* a = tableCursor;
        for (s32 i = 0; i < countA; i++) {
            for (s32 j = 0; j < countB; j++) {
                if (a[i] == b[j]) {
                    *out = a[i];
                    return false;
                }
            }
        }
        return true;
    }
    s32 queryWalkTable(u16* outResult, u16* outValue, s32 p1, s32 p2, s32 p3, s32 p4);
    s32 seedPathTable(u16* out, u16* weights, const u32* bits, s32, s32, s32 startA, s32 startB, s32 limit);
    void stepToBestNeighbor(u16* out, const u16* weights, const u32* bits, s32 start, s32 count, const ScnNodeRef& region);
    s32 findPathBfs(u16* outFound, u16* outBuf, s32 limit, s32 key, s32 goal, s32 recIdx);
    s32 findPathBidirectional(u16* outPath, u16* outAux, s32 limit, s32 seedA, s32 seedB);
    bool testPortalCrossing(const ml::CVec3* position, s32 start, s32 goal, f32 clearance);
    s32 hasNeighbor(u32 nodeIndex, s32 value);
    bool compareRecords(s32 value, s32 idxA, s32 idxB);
    void setWalkBox(f32 rise, f32 drop, const ml::CVec3& pos, f32 margin);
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

// The global walk-graph scene manager (defined in UnkClass_8047E110.cpp).
extern UnkClass_8047E110 sUnkSceneMgrBlock;

