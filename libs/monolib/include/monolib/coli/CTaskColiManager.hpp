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
#include "monolib/work/CTTask.hpp"
#include "monolib/util/MemManager.hpp"

struct CColiQueryNode;
class CTaskColiManager;

// Task singleton (.sbss 0x80665958), set by the ctor and cleared by the dtor.
extern "C" CTaskColiManager* sEneColiProbe;

class CTaskColiManager : public CTTask<CTaskColiManager> {
public:
    // Inlined into create(): the scene/model arguments, an empty node list and
    // AABB, the MEM1 heap handle, then the shared probe pointer.
    CTaskColiManager(void* scene, void* model)
        : mpScene(scene), mpModel(model), mHead(0), mFlags(0),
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

    // name-guess: create() stores the scene/model arguments at 0x54/0x58,
    // zeroes the six-word AABB at 0x60..0x6F, then clears the walk flag.
    void* mpScene;              //0x54
    void* mpModel;              //0x58
    CColiQueryNode* mHead;      //0x5C
    f32 mAabbMin[3];            //0x60
    f32 mAabbMax[3];            //0x6C
    u32 mFlags;                 //0x78
    u32 mHeap;                  //0x7C MEM1 heap handle
};

// Segment query against the manager's node list: returns non-zero on a hit and
// leaves the hit box in mAabbMin/mAabbMax.
extern "C" int ColiQuerySegment(CTaskColiManager* manager, const Vec* a, const Vec* b,
                                u32 filter, int isFirst);
