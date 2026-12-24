// Auto-scaffolded catalog TU for monolib/src/scn/CScnFogMan
#include <harness_catalog.h>
#include "monolib/scn/CScnNw4r.hpp"
#include "revolution/GX.h"
#include "nw4r/db/db_assert.h"  // nw4r::db::Panic
#include "nw4r/g3d/g3d_anmclr.h"
#include "nw4r/g3d/g3d_anmobj.h"
#include "nw4r/g3d/g3d_anmscn.h"
#include "nw4r/g3d/g3d_anmtexpat.h"
#include "nw4r/g3d/g3d_anmtexsrt.h"
#include "nw4r/g3d/g3d_fog.h"
#include "nw4r/g3d/g3d_scnmdl.h"
#include "nw4r/g3d/g3d_scnobj.h"
#include "nw4r/g3d/g3d_scnroot.h"
#include "nw4r/g3d/res/g3d_resfile.h"
#include "nw4r/g3d/res/g3d_resmdl.h"
#include "nw4r/g3d/res/g3d_resanmchr.h"
#include "nw4r/math/math_arithmetic.h"
#include "nw4r/math/math_triangular.h"
#include "revolution/MTX.h"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // getScnG3dRoot
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"

CScnFogMan::CScnFogMan(CScn* scene) {
    this->mScene = scene;
    this->value08 = 0;
    this->mColor.r = 0.0f;
    this->mColor.g = 0.0f;
    this->mColor.b = 0.0f;
    this->mColor.a = 1.0f;
    this->field_0x1c = 1000.0f;
    this->field_0x20 = 0.1f;
    this->mActiveFog = 0;
    this->field_0x28 = 0;
    this->field_0x2c = 2;
    this->field_0x30 = 1.0f;
    this->field_0x34 = 100.0f;
    this->field_0x38 = 1.0f;
    this->field_0x3c = 100.0f;
    this->mMode1Color.r = 1.0f;
    this->mMode1Color.g = 1.0f;
    this->mMode1Color.b = 1.0f;
    this->mMode1Color.a = 1.0f;
    this->field_0x50 = 2;
    this->field_0x54 = 1.0f;
    this->field_0x58 = 100.0f;
    this->field_0x5c = 1.0f;
    this->field_0x60 = 100.0f;
    this->mBaseColor.r = 1.0f;
    this->mBaseColor.g = 1.0f;
    this->mBaseColor.b = 1.0f;
    this->mBaseColor.a = 1.0f;
}



// The virtual destructor supplies the retail deleting-dtor epilogue.
CScnFogMan::~CScnFogMan() {}


void CScnFogMan::setValue08(u32 val) {
    value08 = val;
}



// Tail-call trampoline over FogManApplyFog (retail is a single `b`).
// Retail symbol is unmangled (C linkage); other TUs' relocs target
// `FogManApplyFog` directly.
// (memberized: FogManApplyFog -> CScnFogMan::ApplyFog; declaration moved into class CScnFogMan)
bool FogManIsFogEnabled(CScnFogMan* fogMan) {
    return fogMan->ApplyFog();
}



// Copy a fog parameter block into the near/far fog fields. mValue lands in
// field_0x50, the four floats into 0x54-0x60, and the source word-vector is
// mirrored into both 0x64-0x70 and 0xc-0x18. The word copies are bit-reinterpreted
// integer stores so they compile to lwz/stw (retail has no float conversion).
extern "C" void FogManCopyFogParams(CScnFogMan* fogMan, GXFogType type, const ml::CCol4& color,
                              f32 p0, f32 p1, f32 p2, f32 p3) {
    fogMan->field_0x50 = type;
    fogMan->field_0x54 = p0;
    fogMan->field_0x58 = p1;
    fogMan->field_0x5c = p2;
    fogMan->field_0x60 = p3;
    fogMan->mBaseColor = color;
    fogMan->mColor = color;
    fogMan->field_0x1c = p1;
    fogMan->field_0x20 = p0;
}



static inline GXColor packFogColor(const ml::CCol4& col) {
    u8 tmp[4];
    tmp[0] = (u8)(255.0f * col.r);
    tmp[1] = (u8)(255.0f * col.g);
    tmp[2] = (u8)(255.0f * col.b);
    tmp[3] = (u8)(255.0f * col.a);
    return *(GXColor*)tmp;
}

// Apply the fog-manager state to the scene root's slot-0 fog according to
// value08, then optionally propagate a grayscaled fog colour to all 32 slots
// (when field_0x28 is set). Fog mode 4 means "fog disabled".
bool CScnFogMan::ApplyFog() {
    if (this->value08 == 4) {
        return false;
    }

    nw4r::g3d::ScnRoot* root =
        getScnG3dRoot(this->mScene);
    nw4r::g3d::Fog fog = root->GetFog(0);

    // Comparison order matches the retail branch chain (1, 2, 0, 3).
    if (this->value08 == 1) {
        fog.SetFogType((GXFogType)this->field_0x2c);
        fog.SetZ(this->field_0x30, this->field_0x34);
        fog.SetFogColor(packFogColor(this->mMode1Color));
        return true;
    } else if (this->value08 == 2) {
        this->mScene->mLgtCtrl->scnLgtApplyFogByte();
    } else if (this->value08 == 0) {
        fog.SetFogType((GXFogType)this->field_0x50);
        fog.SetFogColor(packFogColor(this->mColor));
        fog.SetZ(this->field_0x20, this->field_0x1c);
    } else if (this->value08 == 3) {
        fog.SetFogType(GX_FOG_NONE);
    }

    if (this->field_0x28 != 0) {
        for (int i = 0; i < 0x20; i++) {
            nw4r::g3d::Fog fogSlot = root->GetFog(i);
            GXColor color;
            fogSlot.GetFog(NULL, NULL, NULL, NULL, NULL, &color);

            // Luminance-weighted grayscale of the current fog colour,
            // clamped above only (retail has no lower clamp).
            f32 lum = 0.298912f * color.r + 0.586611f * color.g +
                      0.114477f * color.b;
            s32 gray = (s32)lum;
            if (gray > 255) {
                gray = 255;
            }
            color.r = (u8)gray;
            color.g = (u8)gray;
            color.b = (u8)gray;
            fogSlot.SetFogColor(color);
        }
    }

    return true;
}



void FogManCopyFogWords(CScnFogMan* fog, const void* src) {
    fog->mColor = *static_cast<const ml::CCol4*>(src);
}



void FogManSetNearFar(CScnFogMan* fog, float a, float b) {
    fog->field_0x20 = a;
    fog->field_0x1c = b;
}
