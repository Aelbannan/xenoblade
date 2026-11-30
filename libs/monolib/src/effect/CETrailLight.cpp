// monolib/src/effect/CETrailLight.cpp
// Trail light attachment + scene fog fade (retail 0x804DC1F0..0x804DC6C0).
//
// TU boundary evidence (docs/design/float_pool.md S4): CETrail's .sdata2 pool
// ends with its RTTI name "CETrail" at 0x8066B190; CETrailLight::Drive loads a
// second copy of 0/1/3 and the int->float magic from 0x8066B198..0x8066B1B8,
// which a single TU-wide pool would have deduplicated.  A new extabindex run
// starts at Init__12CETrailLight (0x804DC1F0).  The fog-fade state
// (.bss 0x8065FCA0, .sbss 0x806659BC, .sdata 0x80663B38) is only touched by
// Trail_SnapFog / Trail_RestoreFog here and read by code_804D854C.

#include <harness_catalog.h>

extern "C" {
struct FogData {
    u32 m_type; // 0x00
    f32 m_startz;
    f32 m_endz;
    f32 m_nearz;
    f32 m_farz; // 0x10
    u8 m_r, m_g, m_b, m_a;
};
struct FogState {
    u32 m_type; // 0x00
    f32 m_startz;
    f32 m_endz;
    f32 m_nearz;
    f32 m_farz;  // 0x10
    u32 m_color; // 0x14
    u8 m_18;
    u8 m_19;
    u16 m_1A;
    u32 m_1C;
    u32 m_20;
    u32 m_24;
    u32 m_28;
    u32 m_2C;
};
FogState lbl_eu_8065FCA0;
FogState lbl_eu_8065FCD0;

struct CScnFogEnv {
    u8 m_pad00[0x24];
    s32 m_index; // 0x24
};
struct CScnRootEnv {
    u8 m_pad00[0x78];
    CScnFogEnv* m_fogEnv; // 0x78
};
extern CScnRootEnv* sActiveSceneRoot;
extern s32 lbl_eu_80663B38;
extern "C" s32 lbl_eu_806659BC;
extern u8 lbl_eu_80663B3C[4];
}

struct CLight; // local layout below; LightCtlSetEnable is a real C++ function
extern "C" {
void* scnVlAllocSlot(void* res);
void scnVlFreeSlot(void* res);
void LightCtlSetAttnMode(void* light, u32 mode);
void LightCtlSetPos(void* light, void* arg);
void LightCtlSetColor(void* light, const void* color);
void LightCtlInitDistAttn(void* light, s32 mode, f32 a, f32 b);
// Scene-root accessor (see CScnMem.cpp); single-argument signature keeps
// MWCC's IPA register info intact so r4/r5 constants survive across the calls.
void* getScnRootSlot10(void* scene);
}

void LightCtlSetEnable(CLight* light, int mode);


namespace nw4r {
namespace g3d {
struct ScnRoot {
    FogData* GetFog(int index);
};
} // namespace g3d
} // namespace nw4r
// Light wrapper used by TrailLight_Init/__dt__804D80F0/TrailLight_Drive
struct CLight {
    u8 m_pad00[0x30];
    u32 m_flags;    // 0x30
    u8 m_pad34[8];  // 0x34 (retail Drive stores the 99999.0f color cut at +0x3C)
    f32 m_3C;       // 0x3C
};

struct CResHolder {
    u8 m_pad00[0x5C];
    void* m_res; // 0x5C
};

struct CETrailLightParam;
struct CETrailLight {
    CResHolder* m_parent; // 0x0
    CLight* m_light;      // 0x4
    void Drive(void* arg, s32 mode, CETrailLightParam* p, f32 f1, f32 f2);
    CETrailLight* Init(CResHolder* parent);
};

struct CETrailLightParam {
    f32 m_r;         // 0x0
    f32 m_g;         // 0x4
    f32 m_b;         // 0x8
    f32 m_intensity; // 0xC
};


// ---------------------------------------------------------------------------
// TrailLight_Init: light attachment init
// ---------------------------------------------------------------------------
CETrailLight* CETrailLight::Init(CResHolder* parent) {
    this->m_parent = parent;
    this->m_light = (CLight*)scnVlAllocSlot(parent->m_res);
    if (this->m_light == nullptr) {
        return this;
    }
    LightCtlSetAttnMode(this->m_light, 3);
    this->m_light->m_flags = (this->m_light->m_flags & ~0xFu) | 0xFu;
    LightCtlSetEnable(this->m_light, 0);
    return this;
}

// ---------------------------------------------------------------------------
// __dt__804D80F0: light attachment deleting destructor
// ---------------------------------------------------------------------------
struct CETrailLightDtor {
    CResHolder* m_parent;
    CLight* m_light;
};

// __dt__804D80F0: light attachment deleting destructor.
// Known residual: MWCC colors the m_light temp r0 in every hand-written
// variant tried; retail reuses the freed arg register r4 (2 pure reg-swaps).
extern "C" CETrailLightDtor* __dt__804D80F0(CETrailLightDtor* self, int deleting) {
    if (self != nullptr) {
        if (self->m_light != nullptr) {
            scnVlFreeSlot(self->m_parent->m_res);
            self->m_light = nullptr;
        }
        if (deleting > 0) {
            operator delete(self);
        }
    }
    return self;
}

// ---------------------------------------------------------------------------
// TrailLight_Drive: drive the attached light
// ---------------------------------------------------------------------------
// Light color payload built on the stack for LightCtlSetColor
struct LightColor {
    f32 r, g, b, a;
};

void CETrailLight::Drive(void* arg, s32 mode, CETrailLightParam* p, f32 f1, f32 f2) {
    // NOTE: this->m_light is re-read for every call (never cached in a local)
    // so MWCC keeps it in a volatile register like retail.
    if (this->m_light == nullptr) {
        return;
    }

    if (p->m_intensity <= 0.0f) {
        LightCtlSetEnable(this->m_light, 0);
        return;
    }

    // Clamp the fade parameter
    if (f2 < 0.1f) {
        f2 = 0.1f;
    }
    if (0.99f < f2) {
        f2 = 0.99f;
    }

    // Clamp the light index through a float round-trip (retail does the same);
    // the int conversion stays inline at the call site so its stack round-trip
    // lands between the C08C8 and C09E0 calls like retail.
    f32 fm = (f32)mode;
    if (fm < 1.0f) {
        fm = 1.0f;
    }
    if (3.0f < fm) {
        fm = 3.0f;
    }
    s32 m = (s32)fm;

    LightCtlSetEnable(this->m_light, 1);
    LightCtlSetPos(this->m_light, arg);
    LightCtlInitDistAttn(this->m_light, m, f1, f2);

    LightColor out;
    this->m_light->m_3C = 99999.0f;
    out.b = p->m_b * p->m_intensity;
    out.g = p->m_g * p->m_intensity;
    out.r = p->m_r * p->m_intensity;
    out.a = 1.0f;
    LightCtlSetColor(this->m_light, &out);
}

// ---------------------------------------------------------------------------
// Trail_SnapFog: snapshot the scene fog state
// ---------------------------------------------------------------------------
// Trail_SnapFog: snapshot the scene fog state
void Trail_SnapFog(CScnRootEnv* scene) {
    // -1 stays live in a register across both lookups; 0 is rematerialized.
    s32 invalid = -1;
    sActiveSceneRoot = scene;
    lbl_eu_80663B38 = invalid;
    lbl_eu_806659BC = 0;
    lbl_eu_80663B3C[0] = 1;

    nw4r::g3d::ScnRoot* root = (nw4r::g3d::ScnRoot*)getScnRootSlot10(scene);
    *(FogData*)&lbl_eu_8065FCA0 = *root->GetFog(0);

    // Retail re-reads the global for the second lookup.
    nw4r::g3d::ScnRoot* root2 = (nw4r::g3d::ScnRoot*)getScnRootSlot10(sActiveSceneRoot);
    *(FogData*)&lbl_eu_8065FCD0 = *root2->GetFog(0);
}

// ---------------------------------------------------------------------------
// Trail_RestoreFog: per-frame fog restore
// ---------------------------------------------------------------------------
void Trail_RestoreFog(void) {
    s32 saved = lbl_eu_80663B38;
    s32 cur = sActiveSceneRoot->m_fogEnv->m_index;

    if (saved == -1) {
        lbl_eu_8065FCA0 = lbl_eu_8065FCD0;
        lbl_eu_806659BC = 0;
        lbl_eu_80663B38 = cur;
        saved = cur;
    }

    if (saved != cur) {
        lbl_eu_8065FCA0 = lbl_eu_8065FCD0;
        lbl_eu_806659BC = 30;
        lbl_eu_80663B38 = cur;
    }

    if (lbl_eu_806659BC > 0) {
        lbl_eu_806659BC = lbl_eu_806659BC - 1;
    }
}

// [.sbss] 0x806659BC-0x806659C8 (12B): fog fade counter + override fog color.
extern "C" __declspec(align(4)) s32 lbl_eu_806659BC = 0;
extern "C" __declspec(align(4)) u32 lbl_eu_806659C0 = 0;
extern "C" __declspec(align(4)) u32 lbl_eu_806659C4 = 0;

// [.sdata] 0x80663B38-0x80663B40: current fog index + fog-active flag.
extern "C" { s32 lbl_eu_80663B38 = -1; u8 lbl_eu_80663B3C[4] = { 1, 0, 0, 0 }; }  // 3B zero tail shares the initialized word (PROGBITS .sdata)
