#pragma once

/**
 * CTaskColiManager - Collision task manager.
 *
 * Manages collision processing as a process task.
 * Inherits from CTTask<CTaskColiManager> (CRTP) for Move/Draw dispatch.
 * CTTask's Move/Draw/dtor are declared-only; the owning TU
 * (CTaskColiManager.cpp) emits the explicit specializations, so including
 * this header elsewhere emits nothing.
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
    // Inlined into create(): the scene/view arguments, an empty node list and
    // AABB, the MEM1 heap handle, then the shared probe pointer.
    CTaskColiManager(CScn* scene, CView* view)
        : mpScene(scene), mpView(view), mHead(0), mFlags(0),
          mHeap(mtl::MemManager::getHandleMEM1()) {
        f32 z = 0.0f;
        mAabbMin[0] = z;
        mAabbMin[1] = z;
        mAabbMin[2] = z;
        mAabbMax[0] = z;
        mAabbMax[1] = z;
        mAabbMax[2] = z;
        sEneColiProbe = this;
    }

    // Overrides from CProcess (pure virtual)
    void Init() override;
    void Term() override;
    void Move() override;
    void Draw() override;

    virtual ~CTaskColiManager();

    static CTaskColiManager* create(CProcess* parent, CScn* scene, CView* view);

    // Node list maintenance: append the node at the tail / unlink it.
    void AppendNode(CColiNode* node);
    void RemoveNode(CColiNode* node);

    // Segment/point queries against the node list. The walk forms start from
    // an owner node; the hit box is left in mAabbMin/mAabbMax.
    int walkQuery(CColiNode* owner, const ml::CVec3* a, u32 mask, int arg, CColiProc* proc,
                  f32 val);
    int walkSegment(CColiNode* owner, const ml::CVec3* a, const ml::CVec3* b,
                    u32 mask, int arg, CColiProc* proc);
    int sweepSegNodes(CColiNode* owner, const ml::CVec3* point, u32 mask, u32 flag);
    int walkReport(ml::CVec3* out1, ml::CVec3* out2, const ml::CVec3* a,
                   const ml::CVec3* b);

    // create() stores the scene/view arguments at 0x54/0x58, zeroes the
    // six-word AABB at 0x60..0x6F, then clears the walk flag.
    CScn* mpScene;              //0x54
    CView* mpView;              //0x58
    CColiNode* mHead;      //0x5C
    f32 mAabbMin[3];            //0x60
    f32 mAabbMax[3];            //0x6C
    u32 mFlags;                 //0x78
    u32 mHeap;                  //0x7C MEM1 heap handle
};

// Segment query against the manager's node list: returns non-zero on a hit and
// leaves the hit box in mAabbMin/mAabbMax.
extern "C" int ColiQuerySegment(CTaskColiManager* manager, const nw4r::math::VEC3* a, const nw4r::math::VEC3* b,
                                u32 filter, CColiProc* proc);
