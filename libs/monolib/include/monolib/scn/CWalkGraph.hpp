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
        FLAG_STEP = 0x2, // joins two levels: usable only while steps are allowed, within their height limits
        FLAG_BIT2 = 0x4    // see CWalkGraph::Flag
    };

    f32 y;
    u32 edgeOffset; // edge-pool index of the list of neighbours
    u16 flags;      // Flag; the top 4 bits are the direction down from a step node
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
// Test of a node by searchWalkGraph and walkLine: true ends the search.
typedef bool (CWalkGraph::*WalkNodeTest)(const WalkNode*);

// name-guess: entries of CWalkGraph::linkDist. The search grows from both ends; the upper bits tell the front that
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
        FLAG_ALLOW_STEPS = 0x1,   // step nodes may be used, see heightLimit
        FLAG_USE_BIT2 = 0x2,   // nodes with FLAG_BIT2 may be used; never set
        FLAG_PREFER_BIT2 = 0x4 // and are preferred; never set
    };

    // The second choices of isNodeAwayFromTarget, in foundPos. (name-guess)
    enum FoundFlag {
        FOUND_FARTHEST = 0x1, // the farthest of the nodes that are too near or on the target's other side
        FOUND_ASIDE = 0x2     // the node nearest to the walker's direction
    };

    const WalkGraphHeader* mHeader; // 0x00
    WalkNode* mNodes;   // 0x04 node pool
    WalkRegion* mRegions; // 0x08
    WalkLink* mLinks; // 0x0C region link records
    u32 field_0x10;
    u16* mEdges;           // 0x14 edge pool
    f32 mRegionSize;       // 0x18 side of a region (name-guess)
    f32 mBaseVertClearance; // 0x1C base vertical clearance (name-guess)
    f32 mVertClearance; // 0x20 a position belongs to a node when it is less above or below it (name-guess)
    f32 mHeightLimit[2]; // 0x24 max height step to a neighbour: [0] drop, [1] rise (name-guess)
    ml::CVec3 mStepLimitPos; // 0x2C where the walker was when the limits were set; not read
    u32 mFlags;      // 0x38 Flag
    const WalkRegionTree* mRegionTree; // 0x3C area bounds and kd-tree header (name-guess)
    const WalkKdNode* mKdNodes;  // 0x40 kd-tree node pool (name-guess)
    const WalkKdSlot* mKdSlots; // 0x44 projection slot pool (name-guess)
    // For setReachTest the corners of the box around the target. setLineTest and setKeepAwayTest keep the
    // position of the walker in the first and the target in the second.
    ml::CVec3 mBoxMin;         // 0x48
    ml::CVec3 mBoxMax;         // 0x54
    ml::CVec3 mDir;            // 0x60 direction of the line, or from the target to the walker
    ml::CVec3 mFoundPos; // 0x6C the place setKeepAwayTest looks for (name-guess)
    u8 pad_78[4];
    f32 mMinDist;        // 0x7C distance to keep from the target (name-guess)
    f32 mFarthestMissDist2; // 0x80 squared distance of the FOUND_FARTHEST node (name-guess)
    f32 mBestProj;          // 0x84 cosine between mDir and the way to the FOUND_ASIDE node (name-guess)
    f32 mLineDzPerX;       // 0x88 slopes of the line, 0 when it runs along the other axis (name-guess)
    f32 mLineDxPerZ;       // 0x8C (name-guess)
    u16 mFoundFlags; // 0x90 FoundFlag (name-guess)
    u8 pad_92[2];
    u16* mLinkDist; // 0x94 distance of every link, written by findLinkPath (name-guess)
    u16* mLinkLists;   // 0x98 link-id lists behind them (name-guess)
    WalkNodeTest mCallback; // 0x9C

    // entry `index` of the edge pool; a list starts with its count (name-guess)
    u16& getEdge(u32 index) { return mEdges[index]; }

    void init(WalkGraphHeader* desc);
    s32 findRegion(const ml::CVec3* pos);
    s32 findClosestNode(const ml::CVec3* pos, s32 index, f32 clearance);
    // node may be walked under the current flags (step nodes only while
    // steps are allowed; bit 2 nodes only when the flags allow them)
    bool isNodeUsable(const WalkNode* node) {
        if (!(mFlags & FLAG_ALLOW_STEPS) && (node->flags & WalkNode::FLAG_STEP))
            return false;
        if (!(mFlags & FLAG_USE_BIT2)) {
            if (node->flags & WalkNode::FLAG_BIT2)
                return false;
        } else if (!(mFlags & FLAG_PREFER_BIT2) && (node->flags & WalkNode::FLAG_BIT2)) {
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
    bool findNode(s32* outRegion, s32* outNode, const ml::CVec3* pos, f32 clearance);
    bool resolveNodeAtPos(s32* outRegion, s32* outNode, s32 region, s32 idx, const ml::CVec3* pos, f32 clearance);
    s32 collectReachableLinks(u16* out, s32 regionIdx, s32 startNode, s32 backward);
    bool canEnterNode(const WalkNode* node, s32 from, s32 backward);
    s32 writeLinkPath(u16* out, s32 meetLink, s32 depth = 0);
    void getNodeCenter(ml::CVec3* out, const WalkNode* node); // name-guess; stripped in retail
    void computeWalkDirection(ml::CVec3* out, const ml::CVec3* pos, s32 from, s32 to);
    s32 getStepDir(ml::CVec3* out, s32 idx, s32 idx2);
    s32 findLinkPath(u16* out, s32 count1, s32 count2);
    // true when the two lists in linkLists share no link; the
    // first shared one goes to `out` otherwise (name-guess)
    bool areLinkListsDisjoint(u16* out, s32 countA, s32 countB) const {
        const u16* b = mLinkLists + countA;
        const u16* a = mLinkLists;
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
    s32 findRegionPath(u16* outCount, u16* outPath, s32 startRegion, s32 startNode, s32 goalRegion, s32 goalNode);
    s32 writeNodePath(u16* out, u16* dist, const u32* bits, s32, s32, s32 from, s32 to, s32 depth);
    void tracePathBack(u16* out, const u16* dist, const u32* bits, s32 start, s32 count, const WalkRegion& region);
    s32 findPathToLink(u16* outCount, u16* outPath, s32 limit, s32 regionIdx, s32 node, s32 linkIdx);
    s32 findPathBidirectional(u16* outCount, u16* outPath, s32 limit, s32 start, s32 goal);
    bool isWayStraight(const ml::CVec3* position, s32 start, s32 goal, f32 clearance);
    bool hasNeighbor(u32 nodeIndex, s32 neighbor);
    bool areLinksAtSameNode(s32 region, s32 idxA, s32 idxB);
    void setStepLimits(f32 rise, f32 drop, const ml::CVec3& pos, f32 margin);
    bool isNodeAwayFromTarget(const WalkNode* node);
    bool isNodeInBox(const WalkNode* node);
    bool isNodeAtPosition(const WalkNode* node);
    void setKeepAwayTest(const ml::CVec3* pos, const ml::CVec3* target, f32 distance);
    void setReachTest(const ml::CVec3* target);
    void setLineTest(const ml::CVec3* start, const ml::CVec3* end);
    bool searchWalkGraph(s32 startNode);
    bool isStepNode(u32 nodeIndex);
    bool walkLine(s32 idx);
};

extern CWalkGraph sWalkGraph;

