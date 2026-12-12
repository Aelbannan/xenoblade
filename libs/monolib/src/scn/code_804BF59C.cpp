// Auto-scaffolded catalog TU for monolib/src/scn/code_804BF59C
// Replace stubs with high-level C/C++ during decomp.
//
// This TU defines a light-environment management class containing:
//   - 8 CLight objects (offset 0x00, 0x40 bytes each)
//   - 8 nw4r::g3d::LightObj objects (offset 0x200, 0x44 bytes each)
//   - Ambient/directional light parameters and flags (offset 0x420+)
//
// Used by CScnEnvLgtCtrl and CVirtualLightObj for scene lighting.

#include <harness_catalog.h>
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include "monolib/scn/code_804BF59C.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"
#include <nw4r/g3d/g3d_state.h>

// ---------------------------------------------------------------------------
// FULL_MATCH: No-op default constructor for trivial sub-object arrays.
//
// Used as a constructor callback by __construct_array in sinit_804BF540
// to initialize a BSS array of 32 objects (0x24 bytes each) at lbl_eu_8065F428.
// Since BSS provides zero-initialization, runtime construction is a no-op.
// ---------------------------------------------------------------------------
void ScnEnvLgt_noopF59C(void) {}

// CScnEnvLgtData::CScnEnvLgtData: the light arrays are built by
// __construct_array, the defaults follow in member order, then every LightObj
// is cleared and disabled and handed to its CLight.
CScnEnvLgtData::CScnEnvLgtData() {
    mDirColorBase2.x = 0.0f;
    mDirColorBase2.y = 0.0f;
    mDirColorBase2.z = 0.0f;
    mDirColorMul.x = 0.5f;
    mDirColorMul.y = 0.5f;
    mDirColorMul.z = 0.5f;
    mAmbColorBase[0] = 0.5f;
    mAmbColorBase[1] = 0.5f;
    mAmbColorBase[2] = 0.5f;
    mAmbMul.x = 0.5f;
    mAmbMul.y = 0.5f;
    mAmbMul.z = 0.5f;
    mLerpT = 0.0f;
    mLerpSpeed = 0.0f;
    mDirColor[0] = 1.0f;
    mDirColor[1] = 1.0f;
    mDirColor[2] = 1.0f;
    mDirColorA = 1.0f;
    mFlags = 0;
    for (u32 i = 0; i < 8; i++) {
        mLightObjs[i].Clear();
        mLightObjs[i].Disable();
        LightCtlSetObj(&mLights[i], reinterpret_cast<int>(&mLightObjs[i]));
    }
    mAmbColor.x = 0.0f;
    mAmbColor.y = 0.0f;
    mAmbColor.z = 0.0f;
    mAmbColorBase[0] = 0.0f;
    mAmbColorBase[1] = 0.0f;
    mAmbColorBase[2] = 0.0f;
    mDirColorBase[0] = 0.0f;
    mDirColorBase[1] = 0.0f;
    mDirColorBase[2] = 0.0f;
    mActiveLightCount = 0;
}

// CScnEnvLgtData::~CScnEnvLgtData: the compiler destroys mLightObjs, then
// mLights (__destroy_arr), and frees the object for a deleting call.
CScnEnvLgtData::~CScnEnvLgtData() {}

// Copy-assign from rhs: disable every LightObj, then compact rhs's enabled
// lights into the front of mLights; copy flags, lerp speed and the ambient
// multiplier/colour, and re-run the falloff pass.
CScnEnvLgtData* ScnEnvLgt_Propagate(CScnEnvLgtData* self, const CScnEnvLgtData* rhs) {
    if (self != rhs) {
        for (int i = 0; i < 8; i++) {
            self->mLightObjs[i].Disable();
        }
        const CLight* src = rhs->mLights;
        CLight* dst = self->mLights;
        const nw4r::g3d::LightObj* obj = rhs->mLightObjs;
        int count = 0;
        for (int i = 0; i < 8; i++, obj++, src++) {
            if (obj->IsEnable()) {
                LightCtlCopyObj(dst, src);
                dst++;
                count++;
            }
        }
        self->mActiveLightCount = count;
        self->mFlags = rhs->mFlags;
        self->mLerpSpeed = rhs->mLerpSpeed;
        self->mAmbMul = rhs->mAmbMul;
        self->mAmbColor = rhs->mAmbColor;
        ScnEnvLgt_ApplyFalloff(self);
    }
    return self;
}

// ---------------------------------------------------------------------------
// Clears all 8 nw4r::g3d::LightObj subobjects in mLightObjs and resets the
// ambient/directional float fields plus the active-light count.
//
// For each LightObj, calls Clear() and then masks FLAG_ENABLE_LIGHT (bit 2)
// out of mFlag. The floating-point fields at 0x438-0x440 and 0x450-0x458
// are reset to 0.0f (0.0f), and mActiveLightCount at 0x480 is
// reset to 0.
//
// Implemented as a stand-alone function because CScnEnvLgtData does not
// declare this method; the catalog retains the original retail address
// 0x804C3A04 and only its body is reconstructed.
// ---------------------------------------------------------------------------
void CScnEnvLgtData::ClearLights() {
    // Walk each of the 8 LightObj entries: call Clear() on the cursor and
    // mask FLAG_ENABLE_LIGHT (LSB bit 2) out of mFlag. The retail codegen
    // keeps three pointers live (r28 = this, r30 = LightObj for the Clear()
    // call, r31 = the lagging base pointer used for the flag load/store)
    // plus the counter (r29).
    char* clearCursor = reinterpret_cast<char*>(&this->mLightObjs[0]);
    char* flagCursor = reinterpret_cast<char*>(this);
    for (u32 i = 0; i < 8; ++i) {
        reinterpret_cast<nw4r::g3d::LightObj*>(clearCursor)->Clear();
        // Clear the FLAG_ENABLE_LIGHT bit (LSB bit 2) from mFlag. The retail
        // encodes this as rlwinm r0,r0,0,30,28, which in PPC's MSB-first bit
        // numbering clears PPC bit 29 = LSB bit 2.
        *((u32*)(flagCursor + 0x200)) = *((u32*)(flagCursor + 0x200)) & 0xFFFFFFFBU;
        clearCursor += 0x44;
        flagCursor += 0x44;
    }

    // Reset the six float fields to 0.0f and the active-light count to 0.
    // The store order must match the retail (0x450 cluster first, then 0x438).
    this->mAmbColor.x = 0.0f;
    this->mAmbColor.y = 0.0f;
    this->mAmbColor.z = 0.0f;
    f32* floats438 = this->mAmbColorBase;  // 0x438
    floats438[0] = 0.0f;
    floats438[1] = 0.0f;
    floats438[2] = 0.0f;
    this->mActiveLightCount = 0;
}

// ---------------------------------------------------------------------------
// FULL_MATCH: Placeholder method called after updating light parameters.
//
// Passed 'this' in r3 from CScnEnvLgtCtrl and CVirtualLightObj call sites.
// Currently a no-op in the base implementation; likely overridden in derived
// classes for post-processing after light parameter updates.
// ---------------------------------------------------------------------------
void ScnEnvLgt_noopF940(void) {}

extern "C" CScn* Scn_GetCurrentScene();
void scnLgtPushFogNone(CScnEnvLgtCtrlResList* self);
void scnLgtScaleLgtRing(CScnEnvLgtCtrlResList* self, f32 scale);
void scnLgtEnterMode10(CScnEnvLgtCtrlResList* self);
extern "C" void scnLgtEnterMode20(CScnEnvLgtCtrlResList* self);

// Pushes the ambient colour and the eight light objects into the G3D state,
// then picks the scene light-ring mode from the env flags / lerp speed.
extern "C" void ScnEnvLgt_ApplyLightRig(CScnEnvLgtData* self) {
    nw4r::g3d::G3DState::Invalidate(nw4r::g3d::G3DState::INVALIDATE_LIGHT);
    nw4r::g3d::AmbLightObj amb;
    amb.r = 255.0f * self->mAmbColor.x;
    amb.g = 255.0f * self->mAmbColor.y;
    amb.b = 255.0f * self->mAmbColor.z;
    nw4r::g3d::G3DState::SetAmbLightObj(amb, 0);
    for (int i = 0; i < 8; i++) {
        nw4r::g3d::G3DState::SetLightObj(self->mLightObjs[i], i);
    }
    if (self->mFlags & 0x20) {
        scnLgtPushFogNone(Scn_GetCurrentScene()->mLgtCtrl);
    } else if (self->mLerpSpeed != 0.0f && self->mLerpSpeed != 1.0f) {
        scnLgtScaleLgtRing(Scn_GetCurrentScene()->mLgtCtrl, self->mLerpSpeed);
    } else if (self->mFlags & 1) {
        scnLgtEnterMode10(Scn_GetCurrentScene()->mLgtCtrl);
    } else {
        scnLgtEnterMode20(Scn_GetCurrentScene()->mLgtCtrl);
    }
}

s32 ScnRes_MoverRayProject(ml::CVec3* out, const ml::CVec3* pos, u32 filter, u32 mode, f32 rayLen,
                            f32 yBound);
int ScnRes_HasHighFlagEntry_E5AC();
int ScnRes_HasFlaggedEntry_E5A0(u32 flags);

// Per-frame virtual-light shape update: casts a ray down from just above pos
// to pick up the ground light colour (mDirColorMul) and the indoor/outdoor
// state, then eases mAmbMul toward it and steps the day/night blend.
// OPEN ITEM (11%, 0x42C/0x444): retail tests one mFlags load but reloads it
// for every `mFlags &= ...`, and its `outdoor = flags & 1` uses neg/or/srwi;
// a local snapshot, inline flag helpers and bool did not reproduce either.
void scnVlUpdateShape(CScnEnvLgtData* self, const ml::CVec3* pos, int mode, int reset, f32 height) {
    int outdoor;
    if (!reset || !(self->mFlags & 8)) {
        self->mFlags &= ~0x67;
        self->mAmbMul.x = 0.5f;
        self->mAmbMul.y = 0.5f;
        self->mAmbMul.z = 0.5f;
        self->mDirColorMul.x = 0.5f;
        self->mDirColorMul.y = 0.5f;
        self->mDirColorMul.z = 0.5f;
        self->mLerpSpeed = 0.0f;
        return;
    }
    if (self->mFlags & 0x10) {
        self->mFlags &= ~0x61;
        self->mDirColorMul.x = 0.5f;
        self->mDirColorMul.y = 0.5f;
        self->mDirColorMul.z = 0.5f;
        self->mLerpSpeed = 0.0f;
    } else {
        if (self->mFlags & 0x180) {
            outdoor = !(self->mFlags & 0x80);
            self->mDirColorMul.x = 0.5f;
            self->mDirColorMul.y = 0.5f;
            self->mDirColorMul.z = 0.5f;
            self->mFlags &= ~0x40;
        } else {
            int cast = 1;
            if (self->mFlags & 0x40) {
                nw4r::math::VEC3 d;
                nw4r::math::VEC3Sub(&d, self->mDirColorBase2, *pos);
                if (nw4r::math::VEC3LenSq(&d) <= 0.0025f) {
                    outdoor = (self->mFlags & 1) != 0;
                    cast = 0;
                } else {
                    self->mFlags &= ~0x40;
                }
            }
            if (cast) {
                if (ScnRes_MoverRayProject(&self->mDirColorMul, &ml::CVec3(*pos + ml::CVec3(0.0f, 1.0f, 0.0f)), 0x6a01, 0, -height, 0.0f)) {
                    outdoor = ScnRes_HasHighFlagEntry_E5AC();
                    if (self->mDirColorMul.x == 0.0f && self->mDirColorMul.y == 0.0f &&
                        self->mDirColorMul.z == 0.0f) {
                        self->mDirColorMul.x = 0.5f;
                        self->mDirColorMul.y = 0.5f;
                        self->mDirColorMul.z = 0.5f;
                    }
                    if (ScnRes_HasFlaggedEntry_E5A0(0x20)) {
                        self->mFlags |= 0x20;
                    } else {
                        self->mFlags &= ~0x20;
                    }
                    self->mFlags |= 0x40;
                    self->mDirColorBase2 = *pos;
                } else {
                    outdoor = (Scn_GetCurrentScene()->mLgtCtrl->flags >> 2) & 1;
                    self->mDirColorMul = self->mAmbMul;
                    self->mFlags &= ~0x40;
                }
            }
        }
        if (outdoor) {
            if (!(self->mFlags & 1)) {
                self->mLerpT = 1.0f;
                self->mDirColorBase[0] = self->mAmbColorBase[0];
                self->mDirColorBase[1] = self->mAmbColorBase[1];
                self->mDirColorBase[2] = self->mAmbColorBase[2];
            }
            self->mFlags |= 1;
        } else {
            if (self->mFlags & 1) {
                self->mLerpT = 1.0f;
                self->mDirColorBase[0] = self->mAmbColorBase[0];
                self->mDirColorBase[1] = self->mAmbColorBase[1];
                self->mDirColorBase[2] = self->mAmbColorBase[2];
            }
            self->mFlags &= ~1;
        }
    }
    if ((self->mFlags & 4) && mode) {
        self->mAmbMul.x = 0.2f * (self->mDirColorMul.x - self->mAmbMul.x) + self->mAmbMul.x;
        self->mAmbMul.y = 0.2f * (self->mDirColorMul.y - self->mAmbMul.y) + self->mAmbMul.y;
        self->mAmbMul.z = 0.2f * (self->mDirColorMul.z - self->mAmbMul.z) + self->mAmbMul.z;
        if (self->mFlags & 1) {
            self->mLerpSpeed += 0.05f;
            if (self->mLerpSpeed > 1.0f) {
                self->mLerpSpeed = 1.0f;
            }
        } else {
            self->mLerpSpeed -= 0.05f;
            if (self->mLerpSpeed < 0.0f) {
                self->mLerpSpeed = 0.0f;
            }
        }
    } else {
        self->mLerpT = 0.0f;
        if (self->mFlags & 1) {
            self->mLerpSpeed = 1.0f;
        } else {
            self->mLerpSpeed = 0.0f;
        }
        self->mAmbMul = self->mDirColorMul;
        if (mode) {
            self->mFlags |= 4;
        } else {
            self->mFlags &= ~4;
        }
    }
    self->mFlags |= 2;
}

// Blends the ambient colour between its two base triples by mLerpT (scaled
// by 2*mAmbMul, saturated at 1.0) and steps mLerpT down; without a pending
// blend (flag 2) it snaps to the base colour.
extern "C" void scnVlUpdateColor(CScnEnvLgtData* self) {
    if (self->mFlags & 2) {
        f32 s = 1.0f - self->mLerpT;
        f32 t = self->mLerpT;
        self->mAmbColor.x = 2.0f * self->mAmbMul.x * (self->mDirColorBase[0] * t + self->mAmbColorBase[0] * s);
        self->mAmbColor.y = 2.0f * self->mAmbMul.y * (self->mDirColorBase[1] * t + self->mAmbColorBase[1] * s);
        self->mAmbColor.z = 2.0f * self->mAmbMul.z * (self->mDirColorBase[2] * t + self->mAmbColorBase[2] * s);
        if (self->mAmbColor.x > 1.0f) {
            self->mAmbColor.x = 1.0f;
        }
        if (self->mAmbColor.y > 1.0f) {
            self->mAmbColor.y = 1.0f;
        }
        if (self->mAmbColor.z > 1.0f) {
            self->mAmbColor.z = 1.0f;
        }
        self->mLerpT -= 0.1f;
        if (self->mLerpT < 0.0f) {
            self->mLerpT = 0.0f;
        }
        self->mFlags &= ~2;
    } else {
        self->mAmbColor.x = self->mAmbColorBase[0];
        self->mAmbColor.y = self->mAmbColorBase[1];
        self->mAmbColor.z = self->mAmbColorBase[2];
        self->mLerpSpeed = 0.0f;
    }
}

// [.data] 0x8056F940-0x8056F950 (jp split assigns it to this TU).
// name-guess: 4-f32 falloff curve indexed by light mode in
// ScnEnvLgt_ApplyFalloff (0x804C4180 lis / 0x804C41FC lfsx); no retail name.
f32 sScnEnvLgtFalloffCurve[4] = { 0.6f, 0.2f, 0.3f, 0.1f };
extern u32 sScnEnvLgtFalloffIdx;

// Maps a scaled ambient factor through the active falloff curve pair:
// {threshold, floor}; at or below the threshold the floor is used, above it
// the value ramps linearly from the floor up to 1.0.
static inline f32 ScnEnvLgt_Falloff(f32 x) {
    if (x <= 1.0f) {
        f32* curve = &sScnEnvLgtFalloffCurve[sScnEnvLgtFalloffIdx];
        if (x <= curve[0]) {
            x = curve[1];
        } else {
            x = (1.0f - curve[1]) * ((x - curve[0]) / (1.0f - curve[0])) + curve[1];
        }
    }
    return x;
}

static inline void ScnEnvLgt_Saturate(f32& v) {
    if (v > 1.0f) {
        v = 1.0f;
    }
}

void ScnEnvLgt_ApplyFalloff(CScnEnvLgtData* self) {
    f32 scale;
    f32 intensity;
    if (self->mFlags & 1) {
        scale = self->mDirColor[0];
        intensity = self->mDirColor[2];
        sScnEnvLgtFalloffIdx = 2;
    } else {
        scale = self->mDirColor[1];
        intensity = self->mDirColorA;
        sScnEnvLgtFalloffIdx = 0;
    }
    self->mAmbColor.x *= scale;
    self->mAmbColor.y *= scale;
    self->mAmbColor.z *= scale;

    ml::CCol4 color(1.0f, 1.0f, 1.0f, 1.0f);
    CLight* light = self->mLights;
    for (int i = 0; i < 8; i++, light++) {
        if (!(light->unk30 & 0x10000)) {
            break;
        }
        if (light->unk34 == 1) {
            f32 r = ScnEnvLgt_Falloff(2.0f * self->mAmbMul.x);
            color.r = intensity * (r * light->mColor.r);
            f32 g = ScnEnvLgt_Falloff(2.0f * self->mAmbMul.y);
            color.g = intensity * (g * light->mColor.g);
            f32 b = ScnEnvLgt_Falloff(2.0f * self->mAmbMul.z);
            color.b = intensity * (b * light->mColor.b);
            ScnEnvLgt_Saturate(color.r);
            ScnEnvLgt_Saturate(color.g);
            ScnEnvLgt_Saturate(color.b);
            LightCtlSetColor(light, &color);
        }
    }
}

// Sets bit 0x80 of mFlags when 'enable' is non-zero, and clears bit 0x100
// either way.
void ScnEnvLgt_EnableFlag80(CScnEnvLgtData* self, int enable) {
    if (enable != 0) {
        self->mFlags = (self->mFlags & ~0x100) | 0x80;
    } else {
        self->mFlags &= ~0x80;
    }
}

// Sets bit 0x100 of mFlags when 'enable' is non-zero, and clears bit 0x80
// either way.
extern "C" void ScnEnvLgt_EnableFlag100(CScnEnvLgtData* self, int enable) {
    if (enable != 0) {
        self->mFlags = (self->mFlags & ~0x80) | 0x100;
    } else {
        self->mFlags &= ~0x100;
    }
}
