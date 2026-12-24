#pragma once

/**
 * CTaskColiManager - Collision task manager.
 *
 * Manages collision processing as a process task.
 * Inherits from CTTask<CTaskColiManager> (CRTP) for Move/Draw dispatch.
 */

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

// Task singleton (.sbss 0x80665958), set by the ctor and cleared by the dtor.
extern "C" CTaskColiManager* sEneColiProbe;

class CTaskColiManager : public CTTask<CTaskColiManager> {
public:
    CTaskColiManager(CScn* scene, CView* view);

    // Overrides from CProcess (pure virtual)
    void Init() override;
    void Term() override;
    void Move() override;
    void Draw() override;

    virtual ~CTaskColiManager();

    static CTaskColiManager* create(CProcess* parent, CScn* scene, CView* view);

    static CTaskColiManager* getInstance() { return sEneColiProbe; }
    ml::CVec3& getHitPos() { return mHitPos; }
    ml::CVec3& getHitNormal() { return mHitNormal; }

    // Node list maintenance: append the node at the tail / unlink it.
    void AppendNode(CColiNode* node);
    void RemoveNode(CColiNode* node);

    // Segment/point queries against the node list. The walk forms start from
    // an owner node; the contact is left in mHitPos/mHitNormal.
    int walkQuery(CColiNode* owner, const ml::CVec3* a, u32 mask, int arg, CColiProc* proc,
                  f32 val);
    int walkSegment(CColiNode* owner, const ml::CVec3* a, const ml::CVec3* b,
                    u32 mask, int arg, CColiProc* proc);
    int sweepSegNodes(CColiNode* owner, const ml::CVec3* point, u32 mask, u32 flag);
    // The queries with the points bound to references (callers pass temporaries).
    int walkQuery(CColiNode* owner, const ml::CVec3& a, u32 mask, int arg, CColiProc* proc, f32 val) {
        return walkQuery(owner, &a, mask, arg, proc, val);
    }
    int walkSegment(CColiNode* owner, const ml::CVec3& a, const ml::CVec3& b, u32 mask, int arg, CColiProc* proc) {
        return walkSegment(owner, &a, &b, mask, arg, proc);
    }
    int sweepSegNodes(CColiNode* owner, const ml::CVec3& point, u32 mask, u32 flag) {
        return sweepSegNodes(owner, &point, mask, flag);
    }
    int walkReport(ml::CVec3* out1, ml::CVec3* out2, const ml::CVec3* a,
                   const ml::CVec3* b);

    // create() stores the scene/view arguments at 0x54/0x58, zeroes the
    // contact at 0x60..0x6F, then clears the walk flag.
    CScn* mpScene;              //0x54
    CView* mpView;              //0x58
    CColiNode* mHead;      //0x5C
    ml::CVec3 mHitPos;          //0x60 contact position of the last query
    ml::CVec3 mHitNormal;       //0x6C contact normal of the last query
    u32 mFlags;                 //0x78
    u32 mHeap;                  //0x7C MEM1 heap handle
};

// Segment query against the manager's node list: returns non-zero on a hit and
// leaves the contact in mHitPos/mHitNormal.
extern "C" int ColiQuerySegment(CTaskColiManager* manager, const ml::CVec3* a, const ml::CVec3* b,
                                u32 filter, CColiProc* proc);
