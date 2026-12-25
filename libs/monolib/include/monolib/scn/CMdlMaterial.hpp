#pragma once

#include <types.h>
#include <nw4r/g3d/res/g3d_resmat.h>

class CScnItemModelNw4r;
namespace nw4r {
namespace g3d { class ResNode; }
namespace math { struct MTX34; }
}

// The materials of a model: their own ambient colours, and those that are hidden while a part
// (hair, body, ...) is attached that covers them. Both come from user data of the model.
class CMdlMaterial {
public:
    CMdlMaterial();
    virtual ~CMdlMaterial();

    void bindModel(CScnItemModelNw4r* model);
    void releaseBuffer();
    void readNodeUserData(nw4r::g3d::ResNode node, nw4r::math::MTX34* mtx);
    void showGroup(int show, u32 group);
    int setAmbient(const f32* rgb);
    int setLightSetAmbient(const f32* rgb, s32 lightSet);
    int restoreAmbient();
    void showCoveredGroups(u32 show, CScnItemModelNw4r* part);

    /* 0x04 */ CScnItemModelNw4r* mModel;
    /* 0x08 */ GXColor* mAmbColors;      // of the resource, 4 per material
    /* 0x0C */ u32 mAmbColorCount;
    /* 0x10 */ u8 mInModelPool;         // mAmbColors is part of the model's pool
    /* 0x11 */ u8 pad_0x11[3];
    /* 0x14 */ u32 mPartId;              // last digit of the model's name, -1 = none
    /* 0x18 */ u16 mHideMats[8];         // material * 10 + group
    /* 0x28 */ u8 mHideParts[8];         // part * 10 + group to hide in it
    /* 0x30 */ u32 mHidePartCount;
    /* 0x34 */ s32 mHideMatCount;
};
