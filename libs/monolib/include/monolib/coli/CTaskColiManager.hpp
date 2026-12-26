#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include <nw4r/math.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/math/CVec3.hpp"

class CColiNode;
class CColiProc;
class CTaskColiManager;
class CProcess;
class CScn;
class CView;

extern CTaskColiManager* sColiManager;

// The collision nodes of a scene, sorted by their low x, and queries against all
// of them.
class CTaskColiManager : public CTTask<CTaskColiManager> {
public:
    // name-guess: mFlags.
    enum {
        FLAG_SHADOW_NODES = 0x2 // a node takes shadows
    };

    CTaskColiManager(CScn* scene, CView* view);

    void Init() override;
    void Term() override;
    void Move() override;
    void Draw() override;

    virtual ~CTaskColiManager();

    static CTaskColiManager* create(CProcess* parent, CScn* scene, CView* view);

    static CTaskColiManager* getInstance() { return sColiManager; }
    ml::CVec3& getHitPos() { return mHitPos; }
    ml::CVec3& getHitNormal() { return mHitNormal; }

    void addNode(CColiNode* node);
    void removeNode(CColiNode* node);

    // Queries against the other nodes near `owner`, of its level or a higher one.
    // Nodes with a bit of `mask` in mFilter are left out; with useBody 0 only the
    // shapes of the spec files count. The contacts go to `proc`; without one the
    // nearest is left in mHitPos and mHitNormal.
    bool hitSphere(CColiNode* owner, const ml::CVec3* centre, u32 mask, int useBody, CColiProc* proc, f32 radius);
    bool hitSegment(CColiNode* owner, const ml::CVec3* start, const ml::CVec3* end, u32 mask, int useBody,
                   CColiProc* proc);
    bool isPointInside(CColiNode* owner, const ml::CVec3* point, u32 mask, u32 useBody);
    // The queries with the points bound to references (callers pass temporaries).
    bool hitSphere(CColiNode* owner, const ml::CVec3& centre, u32 mask, int useBody, CColiProc* proc, f32 radius) {
        return hitSphere(owner, &centre, mask, useBody, proc, radius);
    }
    bool hitSegment(CColiNode* owner, const ml::CVec3& start, const ml::CVec3& end, u32 mask, int useBody,
                   CColiProc* proc) {
        return hitSegment(owner, &start, &end, mask, useBody, proc);
    }
    bool isPointInside(CColiNode* owner, const ml::CVec3& point, u32 mask, u32 useBody) {
        return isPointInside(owner, &point, mask, useBody);
    }

    bool takeNearestHit(bool found);
    CColiProc* startNearestHit(const ml::CVec3& start);
    // As hitSegment, but against every node.
    bool querySegment(const ml::CVec3* start, const ml::CVec3* end, u32 mask, CColiProc* proc);
    // name-guess: only nodes a shadow can fall on.
    bool findShadowGround(ml::CVec3* pos, ml::CVec3* normal, const ml::CVec3* start, const ml::CVec3* end);

    CScn* mpScene;        // 0x54
    CView* mpView;        // 0x58
    CColiNode* mHead;     // 0x5C
    ml::CVec3 mHitPos;    // 0x60 contact of the last query without a proc
    ml::CVec3 mHitNormal; // 0x6C
    u32 mFlags;           // 0x78 FLAG_*
    u32 mHeap;            // 0x7C for the shapes' records
};
