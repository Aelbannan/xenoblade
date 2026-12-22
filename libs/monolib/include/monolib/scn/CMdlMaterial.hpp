#pragma once

#include <types.h>
#include <nw4r/g3d/res/g3d_resmat.h>

// Node user-data key defined by CMdlMaterial.cpp.
extern const char* sMatCullModeKey;

/**
 * CMdlMaterial - model material descriptor.
 *
 * One virtual (the destructor); compiler vtable and RTTI, key function
 * ~CMdlMaterial in CMdlMaterial.cpp. Size 0x38: embedded in
 * CScnItemModelNw4r at 0x16C8, ahead of the CMdlMouth at 0x1700.
 */
class CScnItemModelNw4r;
namespace nw4r {
namespace g3d { class ResNode; }
namespace math { struct MTX34; }
}

class CMdlMaterial {
public:
    CMdlMaterial();
    virtual ~CMdlMaterial();

    void setupFromModel(CScnItemModelNw4r* model);
    void releaseBuffer();
    void scanNodeUserData(nw4r::g3d::ResNode* node, nw4r::math::MTX34* mtx);
    void applyCullByGroup(int show, u32 subIdx);
    int applyAmbientAll(const f32* rgb);
    int applyAmbientByLight(const f32* rgb, s32 lightSet);
    int applyAmbientArray();
    void notifyGroupChain(u32 param, CScnItemModelNw4r* owner);

    /* 0x04 */ CScnItemModelNw4r* field_0x04; // owning model
    /* 0x08 */ GXColor* buffer;     // ambient colours, 4 per material
    /* 0x0C */ u32 field_0x0C;      // Write index for GXColor buffer
    /* 0x10 */ u8 flag_0x10;        // Controls buffer ownership: 0 = owned (delete[]), non-0 = unowned
    /* 0x11 */ u8 pad_0x11[3];
    /* 0x14 */ u32 field_0x14;      // Initialized to -1
    /* 0x18 */ u16 field_0x18[8];   // Accumulated material values
    /* 0x28 */ u8 field_0x28[8];    // Per-material flag bytes
    /* 0x30 */ u32 field_0x30;
    /* 0x34 */ s32 field_0x34;      // Write index for field_0x18 array
};
