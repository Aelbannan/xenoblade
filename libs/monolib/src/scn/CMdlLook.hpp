#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

class CScnItemModel;
class CScnItemModelNw4r;
namespace nw4r { namespace g3d { class WorldMtxManip; } }

// size: 0x74 (CScnItemModelNw4r allocates 0x74 bytes for it)
// Model-look controller: turns the spine ("JUspA") and head ("JUhead") nodes of a
// model toward a target point.
class CMdlLook {
public:
    CMdlLook();
    virtual ~CMdlLook();

    void bindModel(CScnItemModelNw4r* model);
    void setTarget(const ml::CVec3* vec);
    void setLimits(f32 pitch, f32 yaw);
    // World-matrix callback feed: when nodeId matches a slot, refresh it.
    void applyNode(CScnItemModel* model, u32 nodeId, nw4r::g3d::WorldMtxManip* manip);
    void turnSpine(CScnItemModel* model, u32 nodeId, nw4r::g3d::WorldMtxManip* manip);
    void turnHead(CScnItemModel* model, u32 nodeId, nw4r::g3d::WorldMtxManip* manip);

    // 0x00: vtable
    ml::CVec3 mSpineFacing;  // 0x04 spine-local facing direction (X axis through the node's animation matrix)
    ml::CVec3 mHeadAxes[2];  // 0x10 head-local rotation axes: 0 = yaw (up), 1 = pitch (right)
    ml::CVec3 mHeadFacing;   // 0x28 head-local facing direction
    ml::CVec3 mTarget;       // 0x34 look target in world space
    ml::CVec3 mHeadAngles;   // 0x40 current XYZ rotation applied to the head node
    ml::CVec3 mSpineAngles;  // 0x4C current XYZ rotation applied to the spine node
    f32 mPitchLimit;         // 0x58 radians
    f32 mYawLimit;           // 0x5C radians
    f32 mBlendRate;          // 0x60 0.1 after a target change, grows to 0.9 while tracking
    f32 mAxisAngles[2];      // 0x64 current head angle per rotation axis
    u32 mSpineNodeId;        // 0x6C node index of "JUspA" (-1 = none)
    u32 mHeadNodeId;         // 0x70 node index of "JUhead" (-1 = none)
};
