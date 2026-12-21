#pragma once

#include <types.h>

namespace nw4r {
namespace g3d {
struct ChrAnmResult;
}
}

// Forward declarations keep this header dependency-free.
class CScnItemModelNw4r;
class CMdlMouth;

// Frame-table add + ascending bubble-sort for the owner model's frame table

extern "C" void scnImN4AddFrameId(CScnItemModelNw4r* ths, u32 value);


class CMdlMouth {
public:
    CMdlMouth();
    virtual ~CMdlMouth();

    void bindModel(CScnItemModelNw4r* model);
    void setMode(int mode, int reset);
    void setValue(float val);
    int pollAnim(u32 nodeId, nw4r::g3d::ChrAnmResult* result);
    void teardown();

    /* 0x04 */ CScnItemModelNw4r* field_0x04;  // owner model
    /* 0x08 */ s32   field_0x08;
    /* 0x0C */ s32   field_0x0C;    // node id
    /* 0x10 */ f32   field_0x10;    // mouth-open angle
    /* 0x14 */ f32   field_0x14;    // open speed X
    /* 0x18 */ f32   field_0x18;    // open speed Y
    /* 0x1C */ f32   field_0x1C;    // last computed open amount
    /* 0x20 */ f32   field_0x20;
    /* 0x24 */ s32   field_0x24;    // material index (-1 = none)
    /* 0x28 */ s32   field_0x28;    // close timer
    /* 0x2C */ f32   value2C;
};