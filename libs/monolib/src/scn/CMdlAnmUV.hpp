#pragma once

#include <types.h>

class CScnItemModelNw4r;
namespace nw4r {
namespace g3d {
struct ChrAnmResult;
}
}

// Moves the irises of a model: the translation of each view node becomes the texture offset of
// the iris material with the same number.
class CMdlAnmUV {
public:
    CMdlAnmUV();
    virtual ~CMdlAnmUV();

    void bindModel(CScnItemModelNw4r* model);
    // Returns whether the node is one of the pairs.
    int applyNode(u32 nodeId, const nw4r::g3d::ChrAnmResult* result);

    /* 0x04 */ CScnItemModelNw4r* mModel;
    /* 0x08 */ u16 mNodeIds[8];
    /* 0x18 */ u16 mMatIds[8];
    /* 0x28 */ s16 mPairNo[8];  // number in the names, -1 = none
    /* 0x38 */ u32 mPairCount;
    /* 0x3C */ u8 mHasBasePair;    // the first pair has no number
    /* 0x3D */ u8 mTurnedAxes;     // models whose view nodes point along another axis
};
