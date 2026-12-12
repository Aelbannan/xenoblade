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
CScnEnvLgtData* ScnEnvLgt_Propagate(CScnEnvLgtData* lgt, const CScnEnvLgtData* rhs) {
    if (lgt != rhs) {
        for (int i = 0; i < 8; i++) {
            lgt->mLightObjs[i].Disable();
        }
        const CLight* src = rhs->mLights;
        CLight* dst = lgt->mLights;
        const nw4r::g3d::LightObj* obj = rhs->mLightObjs;
        int count = 0;
        for (int i = 0; i < 8; i++, obj++, src++) {
            if (obj->IsEnable()) {
                LightCtlCopyObj(dst, src);
                dst++;
                count++;
            }
        }
        lgt->mActiveLightCount = count;
        lgt->mFlags = rhs->mFlags;
        lgt->mLerpSpeed = rhs->mLerpSpeed;
        lgt->mAmbMul = rhs->mAmbMul;
        lgt->mAmbColor = rhs->mAmbColor;
        ScnEnvLgt_ApplyFalloff(lgt);
    }
    return lgt;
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
void scnLgtPushFogNone(CScnEnvLgtCtrlResList* lgt);
void scnLgtScaleLgtRing(CScnEnvLgtCtrlResList* lgt, f32 scale);
void scnLgtEnterMode10(CScnEnvLgtCtrlResList* lgt);
extern "C" void scnLgtEnterMode20(CScnEnvLgtCtrlResList* lgt);

// Pushes the ambient colour and the eight light objects into the G3D state,
// then picks the scene light-ring mode from the env flags / lerp speed.
extern "C" void ScnEnvLgt_ApplyLightRig(CScnEnvLgtData* lgt) {
    nw4r::g3d::G3DState::Invalidate(nw4r::g3d::G3DState::INVALIDATE_LIGHT);
    nw4r::g3d::AmbLightObj amb;
    amb.r = 255.0f * lgt->mAmbColor.x;
    amb.g = 255.0f * lgt->mAmbColor.y;
    amb.b = 255.0f * lgt->mAmbColor.z;
    nw4r::g3d::G3DState::SetAmbLightObj(amb, 0);
    for (int i = 0; i < 8; i++) {
        nw4r::g3d::G3DState::SetLightObj(lgt->mLightObjs[i], i);
    }
    if (lgt->mFlags & 0x20) {
        scnLgtPushFogNone(Scn_GetCurrentScene()->mLgtCtrl);
    } else if (lgt->mLerpSpeed != 0.0f && lgt->mLerpSpeed != 1.0f) {
        scnLgtScaleLgtRing(Scn_GetCurrentScene()->mLgtCtrl, lgt->mLerpSpeed);
    } else if (lgt->mFlags & 1) {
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
void scnVlUpdateShape(CScnEnvLgtData* lgt, const ml::CVec3* pos, int mode, int reset, f32 height) {
    int outdoor;
    if (!reset || !(lgt->mFlags & 8)) {
        lgt->mFlags &= ~0x67;
        lgt->mAmbMul.x = 0.5f;
        lgt->mAmbMul.y = 0.5f;
        lgt->mAmbMul.z = 0.5f;
        lgt->mDirColorMul.x = 0.5f;
        lgt->mDirColorMul.y = 0.5f;
        lgt->mDirColorMul.z = 0.5f;
        lgt->mLerpSpeed = 0.0f;
        return;
    }
    if (lgt->mFlags & 0x10) {
        lgt->mFlags &= ~0x61;
        lgt->mDirColorMul.x = 0.5f;
        lgt->mDirColorMul.y = 0.5f;
        lgt->mDirColorMul.z = 0.5f;
        lgt->mLerpSpeed = 0.0f;
    } else {
        if (lgt->mFlags & 0x180) {
            outdoor = !(lgt->mFlags & 0x80);
            lgt->mDirColorMul.x = 0.5f;
            lgt->mDirColorMul.y = 0.5f;
            lgt->mDirColorMul.z = 0.5f;
            lgt->mFlags &= ~0x40;
        } else {
            int cast = 1;
            if (lgt->mFlags & 0x40) {
                nw4r::math::VEC3 d;
                nw4r::math::VEC3Sub(&d, lgt->mDirColorBase2, *pos);
                if (nw4r::math::VEC3LenSq(&d) <= 0.0025f) {
                    outdoor = (lgt->mFlags & 1) != 0;
                    cast = 0;
                } else {
                    lgt->mFlags &= ~0x40;
                }
            }
            if (cast) {
                if (ScnRes_MoverRayProject(&lgt->mDirColorMul, &ml::CVec3(*pos + ml::CVec3(0.0f, 1.0f, 0.0f)), 0x6a01, 0, -height, 0.0f)) {
                    outdoor = ScnRes_HasHighFlagEntry_E5AC();
                    if (lgt->mDirColorMul.x == 0.0f && lgt->mDirColorMul.y == 0.0f &&
                        lgt->mDirColorMul.z == 0.0f) {
                        lgt->mDirColorMul.x = 0.5f;
                        lgt->mDirColorMul.y = 0.5f;
                        lgt->mDirColorMul.z = 0.5f;
                    }
                    if (ScnRes_HasFlaggedEntry_E5A0(0x20)) {
                        lgt->mFlags |= 0x20;
                    } else {
                        lgt->mFlags &= ~0x20;
                    }
                    lgt->mFlags |= 0x40;
                    lgt->mDirColorBase2 = *pos;
                } else {
                    outdoor = (Scn_GetCurrentScene()->mLgtCtrl->flags >> 2) & 1;
                    lgt->mDirColorMul = lgt->mAmbMul;
                    lgt->mFlags &= ~0x40;
                }
            }
        }
        if (outdoor) {
            if (!(lgt->mFlags & 1)) {
                lgt->mLerpT = 1.0f;
                lgt->mDirColorBase[0] = lgt->mAmbColorBase[0];
                lgt->mDirColorBase[1] = lgt->mAmbColorBase[1];
                lgt->mDirColorBase[2] = lgt->mAmbColorBase[2];
            }
            lgt->mFlags |= 1;
        } else {
            if (lgt->mFlags & 1) {
                lgt->mLerpT = 1.0f;
                lgt->mDirColorBase[0] = lgt->mAmbColorBase[0];
                lgt->mDirColorBase[1] = lgt->mAmbColorBase[1];
                lgt->mDirColorBase[2] = lgt->mAmbColorBase[2];
            }
            lgt->mFlags &= ~1;
        }
    }
    if ((lgt->mFlags & 4) && mode) {
        lgt->mAmbMul.x = 0.2f * (lgt->mDirColorMul.x - lgt->mAmbMul.x) + lgt->mAmbMul.x;
        lgt->mAmbMul.y = 0.2f * (lgt->mDirColorMul.y - lgt->mAmbMul.y) + lgt->mAmbMul.y;
        lgt->mAmbMul.z = 0.2f * (lgt->mDirColorMul.z - lgt->mAmbMul.z) + lgt->mAmbMul.z;
        if (lgt->mFlags & 1) {
            lgt->mLerpSpeed += 0.05f;
            if (lgt->mLerpSpeed > 1.0f) {
                lgt->mLerpSpeed = 1.0f;
            }
        } else {
            lgt->mLerpSpeed -= 0.05f;
            if (lgt->mLerpSpeed < 0.0f) {
                lgt->mLerpSpeed = 0.0f;
            }
        }
    } else {
        lgt->mLerpT = 0.0f;
        if (lgt->mFlags & 1) {
            lgt->mLerpSpeed = 1.0f;
        } else {
            lgt->mLerpSpeed = 0.0f;
        }
        lgt->mAmbMul = lgt->mDirColorMul;
        if (mode) {
            lgt->mFlags |= 4;
        } else {
            lgt->mFlags &= ~4;
        }
    }
    lgt->mFlags |= 2;
}

// Blends the ambient colour between its two base triples by mLerpT (scaled
// by 2*mAmbMul, saturated at 1.0) and steps mLerpT down; without a pending
// blend (flag 2) it snaps to the base colour.
extern "C" void scnVlUpdateColor(CScnEnvLgtData* lgt) {
    if (lgt->mFlags & 2) {
        f32 s = 1.0f - lgt->mLerpT;
        f32 t = lgt->mLerpT;
        lgt->mAmbColor.x = 2.0f * lgt->mAmbMul.x * (lgt->mDirColorBase[0] * t + lgt->mAmbColorBase[0] * s);
        lgt->mAmbColor.y = 2.0f * lgt->mAmbMul.y * (lgt->mDirColorBase[1] * t + lgt->mAmbColorBase[1] * s);
        lgt->mAmbColor.z = 2.0f * lgt->mAmbMul.z * (lgt->mDirColorBase[2] * t + lgt->mAmbColorBase[2] * s);
        if (lgt->mAmbColor.x > 1.0f) {
            lgt->mAmbColor.x = 1.0f;
        }
        if (lgt->mAmbColor.y > 1.0f) {
            lgt->mAmbColor.y = 1.0f;
        }
        if (lgt->mAmbColor.z > 1.0f) {
            lgt->mAmbColor.z = 1.0f;
        }
        lgt->mLerpT -= 0.1f;
        if (lgt->mLerpT < 0.0f) {
            lgt->mLerpT = 0.0f;
        }
        lgt->mFlags &= ~2;
    } else {
        lgt->mAmbColor.x = lgt->mAmbColorBase[0];
        lgt->mAmbColor.y = lgt->mAmbColorBase[1];
        lgt->mAmbColor.z = lgt->mAmbColorBase[2];
        lgt->mLerpSpeed = 0.0f;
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

void ScnEnvLgt_ApplyFalloff(CScnEnvLgtData* lgt) {
    f32 scale;
    f32 intensity;
    if (lgt->mFlags & 1) {
        scale = lgt->mDirColor[0];
        intensity = lgt->mDirColor[2];
        sScnEnvLgtFalloffIdx = 2;
    } else {
        scale = lgt->mDirColor[1];
        intensity = lgt->mDirColorA;
        sScnEnvLgtFalloffIdx = 0;
    }
    lgt->mAmbColor.x *= scale;
    lgt->mAmbColor.y *= scale;
    lgt->mAmbColor.z *= scale;

    ml::CCol4 color(1.0f, 1.0f, 1.0f, 1.0f);
    CLight* light = lgt->mLights;
    for (int i = 0; i < 8; i++, light++) {
        if (!(light->unk30 & 0x10000)) {
            break;
        }
        if (light->unk34 == 1) {
            f32 r = ScnEnvLgt_Falloff(2.0f * lgt->mAmbMul.x);
            color.r = intensity * (r * light->mColor.r);
            f32 g = ScnEnvLgt_Falloff(2.0f * lgt->mAmbMul.y);
            color.g = intensity * (g * light->mColor.g);
            f32 b = ScnEnvLgt_Falloff(2.0f * lgt->mAmbMul.z);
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
void ScnEnvLgt_EnableFlag80(CScnEnvLgtData* lgt, int enable) {
    if (enable != 0) {
        lgt->mFlags = (lgt->mFlags & ~0x100) | 0x80;
    } else {
        lgt->mFlags &= ~0x80;
    }
}

// Sets bit 0x100 of mFlags when 'enable' is non-zero, and clears bit 0x80
// either way.
extern "C" void ScnEnvLgt_EnableFlag100(CScnEnvLgtData* lgt, int enable) {
    if (enable != 0) {
        lgt->mFlags = (lgt->mFlags & ~0x80) | 0x100;
    } else {
        lgt->mFlags &= ~0x100;
    }
}
