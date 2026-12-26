// monolib/src/effect/CETrailLight.cpp
// Trail light attachment + scene fog fade. The fog-fade state is only written by
// Trail_SnapFog / Trail_RestoreFog here and read by EffectFog and EffectRoot.

#include <types.h>
#include "monolib/scn/CLight.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "libs/monolib/src/effect/CETrailLight.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "monolib/effect/EffectScene.hpp"

// The fog a fade starts from, and the current fog.
nw4r::g3d::FogData sTrailFogBackup;
nw4r::g3d::FogData sTrailFogCur;

// ---------------------------------------------------------------------------
// Takes a light of the scene and sets it up.
// ---------------------------------------------------------------------------
CETrailLight::CETrailLight(CScn* scene) {
    this->m_scene = scene;
    this->m_light = scene->mVirtualLight->allocSlot();
    if (this->m_light == nullptr) {
        return;
    }
    this->m_light->setType(CLight::TYPE_POINT);
    CLight* light = this->m_light;
    light->mFlags.reset(CLight::FLAG_SLOTS);
    light->mFlags.set(CLight::FLAG_SLOTS);
    this->m_light->setEnable(0);
}

CETrailLight::~CETrailLight() {
    if (m_light != nullptr) {
        m_scene->mVirtualLight->freeSlot(m_light);
        m_light = nullptr;
    }
}

void CETrailLight::Drive(const ml::CVec3* pos, s32 distAttnFn, const ml::CCol4* color, f32 refDist, f32 refBright) {
    if (this->m_light == nullptr) {
        return;
    }

    if (color->a <= 0.0f) {
        this->m_light->setEnable(0);
        return;
    }

    // initDistAttn takes only what lies between 0 and 1.
    if (refBright < 0.1f) {
        refBright = 0.1f;
    }
    if (0.99f < refBright) {
        refBright = 0.99f;
    }

    // Keep the attenuation function in GX_DA_GENTLE .. GX_DA_STEEP; retail goes through a float.
    f32 fm = (f32)distAttnFn;
    if (fm < 1.0f) {
        fm = 1.0f;
    }
    if (3.0f < fm) {
        fm = 3.0f;
    }
    distAttnFn = (s32)fm;

    this->m_light->setEnable(1);
    this->m_light->setPos(pos);
    this->m_light->initDistAttn(refDist, refBright, (GXDistAttnFn)distAttnFn);

    this->m_light->mRange = 99999.0f;
    ml::CCol4 out(color->r * color->a, color->g * color->a, color->b * color->a, 1.0f);
    this->m_light->setColor(&out);
}

void Trail_SnapFog(CScn* scene) {
    s32 invalid = -1;
    sActiveSceneRoot = scene;
    sTrailFogIndex = invalid;
    sFogFadeFrames = 0;
    sSceneIsActiveRoot = true;

    copyFogParams(sTrailFogBackup, getScnG3dRoot(scene)->GetFog(0));

    copyFogParams(sTrailFogCur, getScnG3dRoot(sActiveSceneRoot)->GetFog(0));
}

void Trail_RestoreFog() {
    s32 saved = sTrailFogIndex;
    s32 cur = sActiveSceneRoot->mFogMan->mActiveFog;

    if (saved == -1) {
        sTrailFogBackup = sTrailFogCur;
        sFogFadeFrames = 0;
        sTrailFogIndex = cur;
        saved = cur;
    }

    if (saved != cur) {
        sTrailFogBackup = sTrailFogCur;
        sFogFadeFrames = 30;
        sTrailFogIndex = cur;
    }

    if (sFogFadeFrames > 0) {
        sFogFadeFrames = sFogFadeFrames - 1;
    }
}

CScn* sActiveSceneRoot; // scene whose fog is being tracked
s32 sFogFadeFrames;
GXColor sFogOverrideColor;

// The fog in use (-1 = none yet), and whether the frame draws the scene whose fog is tracked.
s32 sTrailFogIndex = -1;
bool sSceneIsActiveRoot = true;
