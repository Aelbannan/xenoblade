// Auto-scaffolded catalog TU for monolib/src/scn/CScnFogMan
#include <harness_catalog.h>
#include "monolib/scn/CScnMem.hpp"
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

// NW4R assert strings living in this TU's blob (see data below):
// each Panic site references its own copy of the file/message pair.
extern char sScnFogManFileName[];
extern char sCScnEnvLgtCtrlFogPanicFile[];
extern char sScnEnvLgtFogNameA[];
extern char sScnFogManFileName2[];
extern char sScnEnvLgtFogNameB[];
extern char sScnFogColorFileName[];


// [.data] string definitions live at end of file (same order); keeping this
// block comment-only preserves downstream line numbers for -ipa file.
// Layout: EBE0[0x20] EC00[0x10] EC10[0x20] EC30[0x10] EC40[0x20] EC60[0x10].
// (msg strings are 0x20 each; file [0x10] sizes include the 6 zero pad
// bytes to the next 8-aligned label; section stays byte-identical 0x90.)
// Retail defines one label per string (msg 0x20, file 0xA); see EOF defs.
// The three message/file pairs below appear in source order at EOF.
// EBE0/EC00 is the first pair, EC10/EC30 the second, EC40/EC60 third.
// Each pair is one assert message plus its g3d_fog.h file string, exactly
// as the retail splitter records them (sizes 0x20/0xA alternating).
// Byte content is unchanged from the previous single-blob initializer.
// (retired DECOMP_FORCEACTIVE keep-alives: assert-blob and RTTI name are
// section-defined globals that survive linking without text refs.)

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
extern "C" void FogManCopyFogParams(CScnFogMan* fogMan, u32 value, const ml::CCol4* color,
                              f32 p0, f32 p1, f32 p2, f32 p3) {
    fogMan->field_0x50 = value;
    fogMan->field_0x54 = p0;
    fogMan->field_0x58 = p1;
    fogMan->field_0x5c = p2;
    fogMan->field_0x60 = p3;
    fogMan->mBaseColor = *color;
    fogMan->mColor = *color;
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

static inline void setFogColor(nw4r::g3d::Fog& fog, GXColor c) {
    if (fog.ptr() == NULL) {
        nw4r::db::Panic(sScnFogColorFileName, 0x63, sScnEnvLgtFogNameB);
    }
    if (fog.ptr() != NULL) {
        nw4r::g3d::FogData* pfd = &fog.ref();
        pfd->color.r = c.r;
        pfd->color.g = c.g;
        pfd->color.b = c.b;
        pfd->color.a = c.a;
    }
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
        GXFogType newType = (GXFogType)this->field_0x2c;
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(sCScnEnvLgtCtrlFogPanicFile, 0x41, sScnFogManFileName);
        }
        if (fog.ptr() != NULL) {
            fog.ref().type = newType;
        }

        f32 startz1;
        f32 endz1;
        endz1 = this->field_0x34;
        startz1 = this->field_0x30;
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(sScnFogManFileName2, 0x4b, sScnEnvLgtFogNameA);
        }
        if (fog.ptr() != NULL) {
            fog.ref().startz = startz1;
            fog.ref().endz = endz1;
        }

        setFogColor(fog, packFogColor(this->mMode1Color));
        return true;
    } else if (this->value08 == 2) {
        this->mScene->mLgtCtrl->scnLgtApplyFogByte();
    } else if (this->value08 == 0) {
        GXFogType newType = (GXFogType)this->field_0x50;
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(sCScnEnvLgtCtrlFogPanicFile, 0x41, sScnFogManFileName);
        }
        if (fog.ptr() != NULL) {
            fog.ref().type = newType;
        }

        setFogColor(fog, packFogColor(this->mColor));

        f32 startz0;
        f32 endz0;
        endz0 = this->field_0x1c;
        startz0 = this->field_0x20;
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(sScnFogManFileName2, 0x4b, sScnEnvLgtFogNameA);
        }
        if (fog.ptr() != NULL) {
            fog.ref().startz = startz0;
            fog.ref().endz = endz0;
        }
    } else if (this->value08 == 3) {
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(sCScnEnvLgtCtrlFogPanicFile, 0x41, sScnFogManFileName);
        }
        if (fog.ptr() != NULL) {
            fog.ref().type = GX_FOG_NONE;
        }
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
            setFogColor(fogSlot, color);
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


// [.data] 0x8056EBE0-0x8056EC70: NW4R assert message/file string pairs.
// One label per retail string; file [0x10] sizes include the 6 zero pad
// bytes to the next 8-aligned label so the section stays byte-identical.
__declspec(align(8)) char sScnFogManFileName[0x20] = { 0x4E,0x57,0x34,0x52,0x3A,0x46,0x61,0x69,0x6C,0x65,0x64,0x20,0x61,0x73,0x73,0x65, 0x72,0x74,0x69,0x6F,0x6E,0x20,0x49,0x73,0x56,0x61,0x6C,0x69,0x64,0x28,0x29,0x00 };
__declspec(align(8)) char sCScnEnvLgtCtrlFogPanicFile[0x10] = { 0x67,0x33,0x64,0x5F,0x66,0x6F,0x67,0x2E,0x68,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
__declspec(align(8)) char sScnEnvLgtFogNameA[0x20] = { 0x4E,0x57,0x34,0x52,0x3A,0x46,0x61,0x69,0x6C,0x65,0x64,0x20,0x61,0x73,0x73,0x65, 0x72,0x74,0x69,0x6F,0x6E,0x20,0x49,0x73,0x56,0x61,0x6C,0x69,0x64,0x28,0x29,0x00 };
__declspec(align(8)) char sScnFogManFileName2[0x10] = { 0x67,0x33,0x64,0x5F,0x66,0x6F,0x67,0x2E,0x68,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
__declspec(align(8)) char sScnEnvLgtFogNameB[0x20] = { 0x4E,0x57,0x34,0x52,0x3A,0x46,0x61,0x69,0x6C,0x65,0x64,0x20,0x61,0x73,0x73,0x65, 0x72,0x74,0x69,0x6F,0x6E,0x20,0x49,0x73,0x56,0x61,0x6C,0x69,0x64,0x28,0x29,0x00 };
__declspec(align(8)) char sScnFogColorFileName[0x10] = { 0x67,0x33,0x64,0x5F,0x66,0x6F,0x67,0x2E,0x68,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
