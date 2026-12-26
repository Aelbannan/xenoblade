#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>

// A square region of the map: the ids of its nodes, its links and its corner.
struct WalkRegion {
    u16 nodeBase;   // 0x00 first node id of the region
    u16 nodeCount;  // 0x02 node count
    u32 linkList;   // 0x04 edge-pool index of the region's link list
    s16 x;          // 0x08 fixed point, the scale is in GQR5
    s16 z;          // 0x0A

    u32 getLinkList() const { return linkList; } // name-guess
};

// Level rectangle that can be walked on.
struct WalkNode {
    // name-guess
    enum Flag {
        FLAG_LINK = 0x1,   // a link to another region starts here
        FLAG_CLOSED = 0x2, // usable only with a walk box, within its height limits
        FLAG_BIT2 = 0x4    // see CWalkGraph::Flag
    };

    f32 y;
    u32 edgeOffset; // edge-pool index of the list of neighbours
    u16 flags;      // Flag; the top 4 bits are the direction of a closed node
    u8 width;       // size and position in steps of 0.5, the size less one
    u8 depth;
    s16 x;
    s16 z;
};

// Header of the walk graph data. The offsets are relative to it.
struct WalkGraphHeader {
    u32 nodeCount;       // 0x00 walk node count (name-guess)
    u32 offNodes;      // 0x04 relative pointer
    u32 regionCount;    // 0x08 name-guess: not read
    u32 offRegions;      // 0x0C relative pointer
    u32 linkCount; // 0x10 name-guess: number of link records
    u32 offLinks;    // 0x14 relative pointer
    u32 edgeCount;       // 0x18 name-guess: not read
    u32 offEdges;    // 0x1C relative pointer
    u32 pad_20;
    u32 offField24;    // 0x24 relative pointer; the data is not read
    u32 offRegionTree;        // 0x28 relative pointer to a WalkRegionTree
    f32 regionSize;      // 0x2C side of a region (name-guess)
    f32 vertClearanceMargin; // 0x30 added to 1.0f in init for the base vertical clearance (name-guess)
};

// kd-tree node (stride 8) used by findRegion; cell -> edge-list lookup.
struct WalkKdNode {
    u16 edgeBase;
    u16 originSlot;  // slot holding the grid origin
    u16 mask;   // bit per cell: 0 = internal (descend), 1 = leaf
    u8 scaleSlot;   // slot holding the cells-per-unit scale
    u8 cellsX : 4;
    u8 cellsZ : 4;
};

// x/z pair shared by the kd-tree nodes: grid origins and cell scales.
// The accessors are guessed names.
struct WalkKdSlot {
    f32 x;
    f32 z;

    const f32& getX() const { return x; }
    const f32& getZ() const { return z; }
};

// Block referenced by WalkGraphHeader::offRegionTree: the bounds of the whole walk
// area and the kd-tree that finds the region under a position.
struct WalkRegionTree {
    u32 pad_00;
    f32 maxX;       // 0x04
    f32 minX;       // 0x08
    f32 maxZ;       // 0x0C
    f32 minZ;       // 0x10
    u32 listBase;   // 0x14 edge-pool index of the kd-tree's lists
    u32 offSlots;   // 0x18 relative to the descriptor
    u32 offNodes;   // 0x1C relative to the descriptor
};

// Link between two regions, one entry for each end.
struct WalkLink {
    u16 node[2];
    u16 region[2];
    u8 side[2];    // links of a region with the same side can be reached from each other (name-guess)
};

class CWalkGraph;
// walker step callback held in the slot at 0x9C
typedef bool (CWalkGraph::*WalkNodeTest)(const WalkNode*);

// name-guess: entries of CWalkGraph::waypointTable. The search grows from both ends; the upper bits tell the front that
// reached the link, the others its distance.
enum WalkFront {
    FRONT_DISTANCE = 0x3FFF,
    FRONT_GOAL = 0x4000,
    FRONT_START = 0x8000
};

// The walk graph of the current map and the searches in it. (name-guess)
class CWalkGraph {
public:
    // name-guess
    enum Flag {
        FLAG_WALK_BOX = 0x1,   // set by setWalkBox
        FLAG_USE_BIT2 = 0x2,   // nodes with FLAG_BIT2 may be used; never set
        FLAG_PREFER_BIT2 = 0x4 // and are preferred; never set
    };

    const WalkGraphHeader* header; // 0x00
    WalkNode* nodes;   // 0x04 node pool
    WalkRegion* regions; // 0x08
    WalkLink* links; // 0x0C region link records
    u32 field_0x10;
    u16* edges;           // 0x14 edge pool
    f32 regionSize;       // 0x18 side of a region (name-guess)
    f32 baseVertClearance; // 0x1C base vertical clearance (name-guess)
    f32 vertClearance; // 0x20 vertical clearance (name-guess)
    f32 heightLimit[2]; // 0x24 max height step to a neighbour: [0] drop, [1] rise (name-guess)
    ml::CVec3 walkBoxPos; // 0x2C position the walk box was set from
    u32 flags;      // 0x38 Flag
    const WalkRegionTree* regionTree; // 0x3C area bounds and kd-tree header (name-guess)
    const WalkKdNode* kdNodes;  // 0x40 kd-tree node pool (name-guess)
    const WalkKdSlot* kdSlots; // 0x44 projection slot pool (name-guess)
    ml::CVec3 boxMin;         // 0x48 walk-box min corner
    ml::CVec3 boxMax;         // 0x54 walk-box max corner
    ml::CVec3 dir;            // 0x60 travel direction
    ml::CVec3 contactPos; // 0x6C best contact position (name-guess)
    u8 pad_78[4];
    f32 boxRadius;        // 0x7C walk-box radius (name-guess)
    f32 farthestMissDist2; // 0x80 farthest-miss dist^2 (name-guess)
    f32 bestProj;          // 0x84 best forward projection (name-guess)
    f32 portalScaleX;       // 0x88 x-portal threshold scale (name-guess)
    f32 portalScaleZ;       // 0x8C z-portal threshold scale (name-guess)
    u16 contactFlags; // 0x90 contact-probe flags: bit 0 farthest miss, bit 1 best projection (name-guess)
    u8 pad_92[2];
    u16* waypointTable; // 0x94 link distances written by floodFillWalkTable (name-guess)
    u16* tableCursor;   // 0x98 link-id lists behind them (name-guess)
    WalkNodeTest callback; // 0x9C walker step callback

    // entry `index` of the edge pool; a list starts with its count (name-guess)
    u16& getEdge(u32 index) { return edges[index]; }

    void init(WalkGraphHeader* desc);
    s32 findRegion(const ml::CVec3* pos);
    s32 findClosestNode(const ml::CVec3* pos, s32 index, f32 clearance);
    // node may be walked under the current flags (closed nodes only while
    // the walk box is active; bit 2 nodes only when the flags allow them)
    bool isNodeUsable(const WalkNode* node) {
        if (!(flags & FLAG_WALK_BOX) && (node->flags & WalkNode::FLAG_CLOSED))
            return false;
        if (!(flags & FLAG_USE_BIT2)) {
            if (node->flags & WalkNode::FLAG_BIT2)
                return false;
        } else if (!(flags & FLAG_PREFER_BIT2) && (node->flags & WalkNode::FLAG_BIT2)) {
            return false;
        }
        return true;
    }
    // node `id` is in the link list of `node` (name-guess)
    bool isLinked(const WalkNode& node, s32 id) {
        u16 count = getEdge(node.edgeOffset);
        const u16* p = &getEdge(node.edgeOffset + 1);
        for (s32 k = 0; k < count; k++, p++) {
            if (id == *p)
                return true;
        }
        return false;
    }
    bool findNode(s32* outSeg, s32* outNode, const ml::CVec3* pos, f32 clearance);
    bool resolveNodeAtPos(s32* outValue, s32* outNode, s32 value, s32 idx, const ml::CVec3* pos, f32 clearance);
    s32 buildCandidateList(u16* out, s32 a, s32 b, s32 mode);
    bool scanNeighbors(const WalkNode* node, s32 value, s32 slotSel);
    s32 expandWalkPath(u16* out, s32 seed, s32 dir = 0);
    void getNodeCenter(ml::CVec3* out, const WalkNode* node); // name-guess; stripped in retail
    void computeWalkDirection(ml::CVec3* out, const ml::CVec3* pos, s32 idxA, s32 idxB);
    s32 getClosedNodeDir(ml::CVec3* out, s32 idx, s32 idx2);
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
    s32 queryWalkTable(u16* outResult, u16* outValue, s32 startRegion, s32 startNode, s32 goalRegion, s32 goalNode);
    s32 seedPathTable(u16* out, u16* weights, const u32* bits, s32, s32, s32 startA, s32 startB, s32 limit);
    void stepToBestNeighbor(u16* out, const u16* weights, const u32* bits, s32 start, s32 count, const WalkRegion& region);
    s32 findPathBfs(u16* outFound, u16* outBuf, s32 limit, s32 key, s32 goal, s32 recIdx);
    s32 findPathBidirectional(u16* outPath, u16* outAux, s32 limit, s32 seedA, s32 seedB);
    bool testPortalCrossing(const ml::CVec3* position, s32 start, s32 goal, f32 clearance);
    bool hasNeighbor(u32 nodeIndex, s32 value);
    bool areLinksAtSameNode(s32 value, s32 idxA, s32 idxB);
    void setWalkBox(f32 rise, f32 drop, const ml::CVec3& pos, f32 margin);
    bool probeWalkerContact(const WalkNode* node);
    bool isNodeInWalkBox(const WalkNode* node);
    bool isNodeAtPosition(const WalkNode* node);
    void rebuildWalkBox(const ml::CVec3* cornerA, const ml::CVec3* cornerB, f32 paramF);
    void setWalkBoxCenter(const ml::CVec3* v);
    void setWalkBoxBounds(const ml::CVec3* cornerMin, const ml::CVec3* cornerMax);
    bool searchWalkGraph(s32 startNode);
    bool isNodeClosed(u32 nodeIndex);
    bool stepWalker(s32 idx);
};

extern CWalkGraph sWalkGraph;

