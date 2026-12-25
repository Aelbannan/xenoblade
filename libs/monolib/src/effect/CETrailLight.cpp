// monolib/src/effect/CETrailLight.cpp
// Trail light attachment + scene fog fade (retail 0x804DC1F0..0x804DC6C0).
//
// TU boundary evidence (docs/design/float_pool.md S4): CETrail's .sdata2 pool
// ends with its RTTI name "CETrail" at 0x8066B190; CETrailLight::Drive loads a
// second copy of 0/1/3 and the int->float magic from 0x8066B198..0x8066B1B8,
// which a single TU-wide pool would have deduplicated.  A new extabindex run
// starts at the CETrailLight constructor (0x804DC1F0).  The fog-fade state
// (.bss 0x8065FCA0, .sbss 0x806659B8, .sdata 0x80663B38) is only written by
// Trail_SnapFog / Trail_RestoreFog here and read by code_804D854C and EffectRoot.

#include <harness_catalog.h>
#include "monolib/scn/CLight.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "libs/monolib/src/effect/CETrailLight.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "monolib/effect/code_804CC2B8.hpp"

// [.bss] 0x8065FCA0-0x8065FD00: fade-start and current fog snapshots.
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

// ---------------------------------------------------------------------------
// __dt__804D80F0: light attachment deleting destructor
// ---------------------------------------------------------------------------
CETrailLight::~CETrailLight() {
    if (m_light != nullptr) {
        m_scene->mVirtualLight->freeSlot(m_light);
        m_light = nullptr;
    }
}

// ---------------------------------------------------------------------------
// TrailLight_Drive: drive the attached light
// ---------------------------------------------------------------------------

void CETrailLight::Drive(const ml::CVec3* pos, s32 mode, const ml::CCol4* color, f32 refDist, f32 refBright) {
    // NOTE: this->m_light is re-read for every call (never cached in a local)
    // so MWCC keeps it in a volatile register like retail.
    if (this->m_light == nullptr) {
        return;
    }

    if (color->a <= 0.0f) {
        this->m_light->setEnable(0);
        return;
    }

    // Clamp the fade parameter
    if (refBright < 0.1f) {
        refBright = 0.1f;
    }
    if (0.99f < refBright) {
        refBright = 0.99f;
    }

    // Clamp the light index through a float round-trip (retail does the same).
    f32 fm = (f32)mode;
    if (fm < 1.0f) {
        fm = 1.0f;
    }
    if (3.0f < fm) {
        fm = 3.0f;
    }
    mode = (s32)fm;

    this->m_light->setEnable(1);
    this->m_light->setPos(pos);
    this->m_light->initDistAttn(refDist, refBright, (GXDistAttnFn)mode);

    this->m_light->mRange = 99999.0f;
    ml::CCol4 out(color->r * color->a, color->g * color->a, color->b * color->a, 1.0f);
    this->m_light->setColor(&out);
}

// ---------------------------------------------------------------------------
// Trail_SnapFog: snapshot the scene fog state
// ---------------------------------------------------------------------------
// Trail_SnapFog: snapshot the scene fog state
void Trail_SnapFog(CScn* scene) {
    // -1 stays live in a register across both lookups; 0 is rematerialized.
    s32 invalid = -1;
    sActiveSceneRoot = scene;
    sTrailFogIndex = invalid;
    sFogFadeFrames = 0;
    sSceneIsActiveRoot = true;

    copyFogParams(sTrailFogBackup, getScnG3dRoot(scene)->GetFog(0));

    // Retail re-reads the global for the second lookup.
    copyFogParams(sTrailFogCur, getScnG3dRoot(sActiveSceneRoot)->GetFog(0));
}

// ---------------------------------------------------------------------------
// Trail_RestoreFog: per-frame fog restore
// ---------------------------------------------------------------------------
void Trail_RestoreFog(void) {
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

// [.sdata] 0x80663B38-0x80663B40: current fog index + fog-active flag.
s32 sTrailFogIndex = -1;
bool sSceneIsActiveRoot = true;
