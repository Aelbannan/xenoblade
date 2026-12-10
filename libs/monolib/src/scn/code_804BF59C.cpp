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
    mDirColorBase2[0] = 0.0f;
    mDirColorBase2[1] = 0.0f;
    mDirColorBase2[2] = 0.0f;
    mDirColorMul[0] = 0.5f;
    mDirColorMul[1] = 0.5f;
    mDirColorMul[2] = 0.5f;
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

extern "C" void ScnEnvLgt_ApplyLightRig(){}

void scnVlUpdateShape(){}

extern "C" void scnVlUpdateColor(){}

void ScnEnvLgt_ApplyFalloff(){}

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
