#pragma once

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

// ---------------------------------------------------------------------------
// C-linkage imports
// ---------------------------------------------------------------------------

class CScn;

// Camera-control dispatch helpers
// (C++ linkage; retail emits their mangled names).
void* initCamControlInstances();
int camPadPress12(void* self);
int camPadBit4Reg(void* self);
int camPadBit5Reg(void* self);
int camPadIsHeld2(void* self);
int camPadIsHeld3(void* self);
int camPadIsHeld0(void* self);
int camPadIsHeld1(void* self);
int camPadLngHld11(void* self);

extern "C" float lbl_eu_806689E8; // 1.0

namespace cf {

class CfObjectMove;
class CfObjectEff;

} // namespace cf

// Target data struct pointed to by CfObjectMove::mTargetC4.
// Real name unknown; used by tboxState0Tick.
struct UnkTargetData {
    u8 _00[0xC];
    u32 field_0xC;           // bit flags
    u8 _10[0x3C4 - 0x10];
    float field_0x3C4;
    u8 _3C8[0x4EC - 0x3C8];
    u32 field_0x4EC;          // bit flags
    u8 _4F0[0x4F8 - 0x4F0];
    float field_0x4F8;
    u8 _4FC[0x504 - 0x4FC];
    float field_0x504;
    u8 _508[0x50C - 0x508];
    float field_0x50C;
};

// Position container pointed to by CfObjectModel::mSubObj98 (+0x98).
// Real name unknown; contains world-space coordinates for effects.
struct UnkPosContainer {
    u8 _000[0x760];
    float posX;    // 0x760
    float posY;    // 0x764
    float posZ;    // 0x768
};

// Camera/scene settings object returned by Scn_QueryUnk80State.
// Real name unknown; float at 0xC read by tboxState0Tick.
struct UnkCamObj {
    u8 _00[0xC];
    float field_0xC;
};

// Layout wrapper for CfObjectEff to access field at offset 0xB0
// without pointer arithmetic. Real field name unknown.
struct CfObjectEffB0 {
    u8 _00[0xB0];
    u8* field_0xB0;
};

// Child-effect state notifier (retail symbol is unmangled C-linkage).
extern "C" void setChildB59__(void* obj, s8 val);

// setChildV40__/bindPartnerO_/CfSoundMan_PlayLinkedParam: retail-unmangled C-linkage
// imports already declared by CfObjectImplMove.hpp.

