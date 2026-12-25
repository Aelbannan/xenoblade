#pragma once

#include <types.h>

namespace nw4r {
namespace g3d {
struct ChrAnmResult;
}
}

class CScnItemModelNw4r;

// Moves the mouth of a model that talks: turns the jaw node, or picks a mouth picture on the
// material, in random swings.
class CMdlMouth {
public:
    CMdlMouth();
    virtual ~CMdlMouth();

    void bindModel(CScnItemModelNw4r* model);
    void setTalking(int talking, int close);
    void setScale(f32 scale);
    int applyToNode(u32 nodeId, nw4r::g3d::ChrAnmResult* result);
    void applyToMaterial();

    /* 0x04 */ CScnItemModelNw4r* mModel;
    /* 0x08 */ s32 mTalking;
    /* 0x0C */ s32 mNodeId;     // jaw, -1 = none
    /* 0x10 */ f32 mPhase;     // of the swing, up to pi
    /* 0x14 */ f32 mPhaseSpeed;
    /* 0x18 */ f32 mAmplitude; // of the swing
    /* 0x1C */ f32 mOpen;
    /* 0x20 */ f32 mRestRotZ;
    /* 0x24 */ s32 mMatId;     // -1 = none
    /* 0x28 */ s32 mDelay;     // updates until the mouth starts
    /* 0x2C */ f32 mScale;
};

// Offset of the mouth pictures in the texture, by how far the mouth is open.
extern const f32 CMdlMouthSrtOffsets[3];
