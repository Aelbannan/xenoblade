#pragma once

#include <types.h>

namespace ml {
struct CVec3;
}

// Follows a route through the walk graph (sWalkGraph). (name-guess)
struct CWalker {
    // name-guess
    enum Flag {
        FLAG_IN_USE = 0x1,     // handed out by CWalkerSet
        FLAG_HAS_ROUTE = 0x2, // mRoute is set
        FLAG_PATH = 0x4,      // mRoute holds a path
        FLAG_LONG_PATH = 0x8, // through several regions: links first, then the nodes to the next link
        FLAG_ROUTE_STATE = 0x7C // the bits that go when a new route begins
    };

    s32 updateRoute(ml::CVec3* outDir, const ml::CVec3* pos, f32 rise, f32 drop,
                      const ml::CVec3* target);
    bool findPosAwayFrom(ml::CVec3* out, const ml::CVec3* pos, const ml::CVec3* target, f32 distance,
                      f32 rise, f32 drop);
    bool canReach(const ml::CVec3* pos, const ml::CVec3* target, f32 rise,
                     f32 drop, u32 straight);
    bool findNodeAt(const ml::CVec3* pos, f32 rise, f32 drop);
    bool findGoalNode(const ml::CVec3* pos, f32 rise, f32 drop);
    bool findCurrentNode(s32* outNode, const ml::CVec3* pos, f32 rise, f32 drop);

    u16* mRoute;    // 0x00 - link ids of a long path, then node ids
    f32 mHeightMargin; // 0x04 - added to the vertical clearance of the graph
    u16 mLinkCount; // 0x08 - links at the start of mRoute, 0 for a path inside a region
    u16 mLinkIdx;   // 0x0A - link the walker goes to
    u16 mPathCount; // 0x0C - nodes in mRoute, behind the links
    u16 mPathPos;   // 0x0E - node the walker goes to
    u16 mFlags;     // 0x10
    u16 mShortcutSlack; // 0x12 - name-guess: slack, in hundredths of a unit, when nodes of the path are skipped
    u16 mCurNode;   // 0x14 - node under the walker
    u16 mGoalNode;  // 0x16 - node under the target
    u16 mCurRegion; // 0x18
    u16 mGoalRegion; // 0x1A
    u16 mPathGoalNode; // 0x1C - goal node the path was searched for
    u16 mRouteIndex; // 0x1E - number of mRoute in the pool
    u16 mStep;      // 0x20 - how many nodes ahead the next shortcut is tried
    u16 mLimit;     // 0x22 - with fewer links left the goal is searched directly
    u16 mStuck;     // 0x24 - updates off the path without a straight way back
};

// A walker of the pool; CWalkerSet hands them out. (name-guess)
struct CWalkerNode : public CWalker {
    void reset();
    void setDefaults();
    void attachRoute(u32 index);
};
