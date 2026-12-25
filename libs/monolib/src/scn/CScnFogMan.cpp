// CScnFogMan, the fog of a scene.

#include <harness_catalog.h>
#include "monolib/scn/CScnNw4r.hpp"
#include "revolution/GX.h"
#include "nw4r/g3d/g3d_fog.h"
#include "nw4r/g3d/g3d_scnroot.h"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // getScnG3dRoot
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"

CScnFogMan::CScnFogMan(CScn* scene) {
    mScene = scene;
    mMode = MODE_SCENE;
    mColor.r = 0.0f;
    mColor.g = 0.0f;
    mColor.b = 0.0f;
    mColor.a = 1.0f;
    mEnd = 1000.0f;
    mStart = 0.1f;
    mActiveFog = 0;
    mMonochrome = 0;
    mFixedType = GX_FOG_PERSP_LIN;
    mFixedStart = 1.0f;
    mFixedEnd = 100.0f;
    mFixedNear = 1.0f;
    mFixedFar = 100.0f;
    mFixedColor.r = 1.0f;
    mFixedColor.g = 1.0f;
    mFixedColor.b = 1.0f;
    mFixedColor.a = 1.0f;
    mBaseType = GX_FOG_PERSP_LIN;
    mBaseStart = 1.0f;
    mBaseEnd = 100.0f;
    mBaseNear = 1.0f;
    mBaseFar = 100.0f;
    mBaseColor.r = 1.0f;
    mBaseColor.g = 1.0f;
    mBaseColor.b = 1.0f;
    mBaseColor.a = 1.0f;
}

CScnFogMan::~CScnFogMan() {}

void CScnFogMan::setMode(u32 mode) {
    mMode = mode;
}

bool CScnFogMan::applyFog() {
    return apply();
}

void CScnFogMan::setBaseFog(GXFogType type, const ml::CCol4& color, f32 start, f32 end, f32 nearZ, f32 farZ) {
    mBaseType = type;
    mBaseStart = start;
    mBaseEnd = end;
    mBaseNear = nearZ;
    mBaseFar = farZ;
    mBaseColor = color;
    mColor = color;
    mEnd = end;
    mStart = start;
}

static inline GXColor packFogColor(const ml::CCol4& col) {
    u8 channels[4];
    channels[0] = (u8)(255.0f * col.r);
    channels[1] = (u8)(255.0f * col.g);
    channels[2] = (u8)(255.0f * col.b);
    channels[3] = (u8)(255.0f * col.a);
    return *(GXColor*)channels;
}

bool CScnFogMan::apply() {
    if (mMode == MODE_KEEP) {
        return false;
    }

    nw4r::g3d::ScnRoot* root = getScnG3dRoot(mScene);
    nw4r::g3d::Fog fog = root->GetFog(0);

    if (mMode == MODE_FIXED) {
        fog.SetFogType((GXFogType)mFixedType);
        fog.SetZ(mFixedStart, mFixedEnd);
        fog.SetFogColor(packFogColor(mFixedColor));
        return true;
    } else if (mMode == MODE_LIGHT) {
        mScene->mLgtCtrl->importFogs();
    } else if (mMode == MODE_SCENE) {
        fog.SetFogType((GXFogType)mBaseType);
        fog.SetFogColor(packFogColor(mColor));
        fog.SetZ(mStart, mEnd);
    } else if (mMode == MODE_NONE) {
        fog.SetFogType(GX_FOG_NONE);
    }

    if (mMonochrome != 0) {
        for (int i = 0; i < 0x20; i++) {
            nw4r::g3d::Fog fogSlot = root->GetFog(i);
            GXColor color;
            fogSlot.GetFog(nullptr, nullptr, nullptr, nullptr, nullptr, &color);

            // Only the upper bound is needed.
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

void CScnFogMan::setColor(const ml::CCol4* color) {
    mColor = *color;
}

void CScnFogMan::setRange(f32 start, f32 end) {
    mStart = start;
    mEnd = end;
}
