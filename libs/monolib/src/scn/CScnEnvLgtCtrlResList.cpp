// The catalog header declares the post-update hook ScnEnvLgt_noopF940 as (void),
// which conflicts with the real signature (the retail call site passes the
// data pointer in r3). Rename the catalog's declaration out of the way for
// every inclusion in this TU so only the correct one is visible.
#define ScnEnvLgt_noopF940 ScnEnvLgt_noopF940_catalog_unused
// Auto-scaffolded catalog TU for monolib/src/scn/CScnEnvLgtCtrl
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "monolib/scn/CScn.hpp"
#include <nw4r/db/db_assert.h>            // nw4r::db::Panic
#include <nw4r/g3d/g3d_anmclr.h>
#include <nw4r/g3d/g3d_anmobj.h>
#include <nw4r/g3d/g3d_anmscn.h>
#include <nw4r/g3d/g3d_anmtexpat.h>
#include <nw4r/g3d/g3d_anmtexsrt.h>
#include <nw4r/g3d/g3d_fog.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/g3d/g3d_scnobj.h>
#include <nw4r/g3d/g3d_scnroot.h>         // ScnRoot::GetFog / G3DState::SetFog
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/math/math_arithmetic.h>   // nw4r::math::FrSqrt
#include <nw4r/math/math_triangular.h>   // nw4r::math::SinFIdx / CosFIdx
#include <revolution/MTX.h>              // PSMTXConcat / PSMTXIdentity / PSVECNormalize
#include "monolib/math/CCol3.hpp"        // ml::CCol3::black (CVec3 via CLight.hpp)
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"
#include <new>
#include "monolib/scn/code_804BD8E8.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // getScnRootSlot10 / CScn::getFrameDelta queries
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "monolib/scn/CScnBloom.hpp"
#include "monolib/math/CVec4.hpp"       // ml::CVec4 (scnLgtDispatchEnv slot/walk vecs)
// The catalog header declares the post-update hook ScnEnvLgt_noopF940 as (void),
// which conflicts with the real signature declared in CScnEnvLgtCtrl.hpp
// (the retail call site passes the data pointer in r3). Rename the catalog's
// declaration out of the way so only the correct one is visible.
#include "monolib/scn/code_804BF59C.hpp"  // CScnEnvLgtData (mAmbColorBase / mFlags)
#undef ScnEnvLgt_noopF940
// Real signature of the post-update hook (retail passes the data pointer in
// r3); the catalog header's (void) declaration is renamed out of the way.
extern "C" void ScnEnvLgt_noopF940(CScnEnvLgtData* self);
// (memberized: ScnEnvLgt_ClearLights -> CScnEnvLgtData::ClearLights; declaration moved into class CScnEnvLgtData)
#include "monolib/util/MemManager.hpp"    // mtl::MemManager (allocate / deallocate)
#include "monolib/util/reslist.hpp"       // reslist<T> (embedded light-item list)

// shared float constant in .sdata2 (referenced via @sda21 by this TU)
extern const float kLgtZeroShared;

// Float -> u32 bit-pattern helper: forces the retail stfs-to-stack/lwz
// roundtrip per element (scnLgtWriteSlotScale / scnLgtPushSlotBlend).
static inline u32 f32tou32(f32 f) {
    union { f32 f; u32 u; } cv;
    cv.f = f;
    return cv.u;
}

// Float -> u32 bit-cast via address-of: MWCC spills the FPR to a stack temp
// (ascending temp-slot allocation, cf. scnLgtFillTargetBack/6F78 tail roundtrips)
// instead of the union-local form above (descending local slots).
static inline u32 f32tou32b(f32 f) { return *(u32*)&f; }

// Signed u32 -> f32 through the .sdata2 2^52 magic this TU owns
// (scnLgtPushSlotBlend's slot-blend bounds are the only users).
static inline f32 u32ToF_b0e8(u32 v) {
    union { u32 w[2]; double d; } c;
    c.w[0] = 0x43300000u;
    c.w[1] = v ^ 0x80000000u;
    return (f32)(c.d - kSignedIntToF64Magic);
}
static inline f32 s32ToF_2(s32 v) {
    union { u32 w[2]; double d; } c;
    c.w[0] = 0x43300000u;
    c.w[1] = (u32)v ^ 0x80000000u;
    return (f32)(c.d - kSignedIntToF64Magic);
}



// CScnEnvLgtCtrlResList constructor (retail __ct__reslist_IScnEnvCtl).
// Constructs the embedded reslist<IScnEnvCtl*> at +0x08 (instantiating its
// vtables/dtors at the top of the TU, ahead of the fog assert strings and
// CScnEnvLgtCtrl's vtable), initialises the light-slot fields, and reserves 8
// ring nodes on the scene owner's heap handle.
CScnEnvLgtCtrlResList::CScnEnvLgtCtrlResList(CScnItemModelNw4rOwner* owner)
    : mCount(0), mOwner(owner), base() {
    field_0x28 = 0;
    field_0x2C = 0;
    field_0x30 = 0;
    field_0x34 = kLgtBlendWeightLo;
    field_0x38 = kLgtBlendHalf;
    field_0x3C = 0;
    field_0x40 = 0;
    base.reserve(reinterpret_cast<CScn*>(mOwner)->getGroupHandle(), 8);
    mCount = 0;
}

// CScnEnvLgtCtrlResList destructor (retail __dt__804C0E48). Releases every
// ring item via delete, clears and destroys the node pool, releases the
// blend/bloom pair when bit 3 is set, then lets MWCC destroy `base`.
CScnEnvLgtCtrlResList::~CScnEnvLgtCtrlResList() {
    CScnEnvLgtCtrlListNode* node = base.mStartNodePtr->mNext;
    while (node != base.mStartNodePtr) {
        IScnEnvCtl* item = node->mItem;
        if (item != 0) {
            delete item;
            node->mItem = 0;
        }
        node = node->mNext;
    }
    base.clear();
    base.destroyList();
    if (flags & 0x8) {
        if (field_0x28 != 0) {
            if (field_0x28 != 0) {
                field_0x28->release(1);
            }
            field_0x28 = 0;
        }
        if (field_0x2C != 0) {
            delete field_0x2C;
            field_0x2C = 0;
        }
    }
}


// scnLgtSetBlendBloom (us-804c51f0): init/destroy the blend+bloom filter pair.
// With r4 != 0 and +0x00 bit 3 clear: allocate CScnBlend (0x6C) and
// CScnBloom (0x84), construct them, resolve the +0x30 control, register the
// filters with the owner's +0x70 manager, then clear the new objects' idle
// flags. With r4 == 0 and bit 3 set: unregister both filters, release the
// blend and bloom objects (deleting-dtor dispatch through their vtable
// entries; the bloom's main vtable sits at +0x80) and clear +0x00 bit 3.
void scnLgtSetBlendBloom(CScnEnvLgtCtrlResList* self, int init) {
    if (init != 0) {
        if (!(self->flags & 0x8)) {
            CScnEnvLgtBlend* blend =
                (CScnEnvLgtBlend*)new (reinterpret_cast<CScn*>(self->mOwner)->getGroupHandle()) CScnBlend;
            self->field_0x28 = blend;
            self->field_0x2C = new (reinterpret_cast<CScn*>(self->mOwner)->getGroupHandle()) CScnBloom;
            self->field_0x30 = (CScnEnvLgtCtrlLgtParamCtl*)reinterpret_cast<CScn*>(self->mOwner)->getBloom();
            // Reload everything from self (retail keeps only r31 alive).
            ScnFilterMan_appendFilter(((CScnEnvLgtOwnerLgt*)self->mOwner)->field_0x70,
                          self->field_0x28);
            // The bloom registers through its CScnFilter sub-object (+0x48).
            CScnFilter* filter = self->field_0x2C;
            ScnFilterMan_appendFilter(
                ((CScnEnvLgtOwnerLgt*)self->mOwner)->field_0x70,
                (CScnEnvLgtBlend*)filter);
            self->flags |= 0x8;
            scnLgtResetLightState(self);
            ((CScnEnvLgtCtrlLgtParamCtlTail*)self->field_0x30)->field_0x64 &= ~1;
            self->field_0x28->mFlags &= ~2;
            self->field_0x2C->mFlags &= ~2;
        }
    } else {
        if (self->flags & 0x8) {
            // Reload the manager slot per call (retail register profile).
            ScnFilterMan_toggleFilter(
                ((CScnEnvLgtOwnerLgt*)self->mOwner)->field_0x70,
                self->field_0x28);
            CScnFilter* filter = self->field_0x2C;
            ScnFilterMan_toggleFilter(
                ((CScnEnvLgtOwnerLgt*)self->mOwner)->field_0x70,
                (CScnEnvLgtBlend*)filter);
            if (self->field_0x28 != 0) {
                if (self->field_0x28 != 0) {
                    self->field_0x28->release(1);
                }
                self->field_0x28 = 0;
            }
            if (self->field_0x2C != 0) {
                delete self->field_0x2C;
                self->field_0x2C = 0;
            }
            self->field_0x30 = 0;
            self->flags &= ~8;
        }
    }
}
void scnLgtSetSinkBit1(CScnEnvLgtCtrlResList* self, int flag) {
    CScnEnvLgtBlend* obj = self->field_0x28;
    if (obj == 0) return;
    if (flag != 0)
        obj->mFlags |= 2;
    else
        obj->mFlags &= ~2;
}
void scnLgtSetParamIdle(CScnEnvLgtCtrlResList* self, int flag) {
    u8* obj = (u8*)self->field_0x30;
    if (obj == 0) return;
    if (flag != 0)
        obj[0x64] |= 1;
    else
        obj[0x64] &= ~1;
}
// scnLgtStepLightItems (us-804c5400): advance every light item's frame delta
// (CScn::getFrameDelta on the shared view) and dispatch vtable slot 3 (0x0C).
// Sets +0x00 bit 0x100 when any item was visited, clears it otherwise, and
// returns whether the ring was non-empty.
u32 scnLgtStepLightItems(CScnEnvLgtCtrlResList* self) {
    u32 ret = 0;
    CScnEnvLgtCtrlListNode* sentinel = self->base.mStartNodePtr;
    CScnEnvLgtCtrlListNode* node = sentinel->mNext;
    // Guard + do-while with a single post-loop `ret = 1`: keeping the flag
    // definition after both calls lets MWCC color ret into r3 (matching
    // retail); an in-loop `ret = 1` gets hoisted into a callee-saved reg
    // instead, rotating the whole allocation away from retail.
    if (node != sentinel) {
        do {
            f32 delta = reinterpret_cast<CScn*>(self->mOwner)->getFrameDelta();
            node->mItem->scnLgtFrameStep(delta);
            node = node->mNext;
        } while (node != self->base.mStartNodePtr);
        ret = 1;
    }
    if (ret != 0) {
        self->flags |= 0x100;
    } else {
        self->flags &= ~0x100;
    }
    return ret;
}
// scnLgtDispatchEnv (us-804c5494): per-frame light-env dispatch. Resolves the
// camera item through the owner's +0x68 camera-work blob, re-inits the four
// CLightEnv slots (selectLightSlot + blendSlotAmbient with the AFD8/AFDC color
// pair + resetLightSlotIndex), then walks the light-item ring forward dispatching
// v9(env) plus the v12/v13 vec4 queries (applying results through
// scnVlApplyDir4C / scnVlApplyDir6C on the owner's +0x5C virtual-light manager
// when they return nonzero), and backward dispatching v10(env,
// &camItem->field_0x10C) on active items.
void scnLgtDispatchEnv(CScnVirtualLightSub* sub, CLightEnv* env) {
    CScnEnvLgtCtrlResList* self = (CScnEnvLgtCtrlResList*)sub;
    CScnCameraItem* camView =
        ((CScnEnvLgtCtrlOwnerLight*)self->mOwner)->field_0x68->findItem(
        ((CScnEnvLgtCtrlOwnerLight*)self->mOwner)->field_0x68->mCamId);
    ml::CVec4 v18;   // sp+0x18 ring-walk vec4 (declared first -> higher slot)
    ml::CVec4 v8;    // sp+0x8 slot color
    for (u32 i = 0; i < 4; i++) {
        selectLightSlot(env, i);
        v8.x = kLgtBlendZero;
        v8.y = kLgtBlendZero;
        v8.z = kLgtBlendZero;
        v8.w = kLgtBlendOne;
        blendSlotAmbient(env, (const ml::CVec3*)&v8);
        resetLightSlotIndex(env);
    }
    CScnEnvLgtCtrlListNode* node = self->base.mStartNodePtr->mNext;
    while (node != self->base.mStartNodePtr) {
        if (node->mItem->scnLgtIsStepping()) {
            node->mItem->scnLgtRebuildSlots(env);
            if (node->mItem->scnLgtReadLightDataWords((CScnEnvLgtCtrlLgtData*)&v18)) {
                scnVlApplyDir4C(((CScnEnvLgtCtrlOwnerLight*)self->mOwner)
                                  ->field_0x5C,
                              &v18, kLgtBlendOne);
            }
            if (node->mItem->scnLgtReadLightDataRaw(&v18)) {
                scnVlApplyDir6C(((CScnEnvLgtCtrlOwnerLight*)self->mOwner)
                                  ->field_0x5C,
                              &v18, kLgtBlendOne);
            }
        }
        node = node->mNext;
    }
    node = self->base.mStartNodePtr->mPrev;
    while (node != self->base.mStartNodePtr) {
        if (node->mItem->scnLgtIsStepping()) {
            node->mItem->scnLgtApplyAmbColor(env,
                                             (const u32*)&camView->mPos);
        }
        node = node->mPrev;
    }
}



// scnLgtGatherLights (us-804c565c): reset the light-data blob, then walk the
// light-object ring forward (v14 push) and backward (v15 query, accumulating
// the active-light count); finish with the post-update hook and store the
// count into CScnEnvLgtData::mActiveLightCount. The float param stays live
// across every virtual call (MWCC f31-save prologue).
void scnLgtGatherLights(CScnEnvLgtCtrlResList* self, CScnEnvLgtData* data, void* arg,
                   float f) {
    u32 count = 0;
    data->ClearLights();
    CScnEnvLgtCtrlListNode* node;
    for (node = self->base.mStartNodePtr->mNext; node != self->base.mStartNodePtr;
         node = node->mNext) {
        if (node->mItem->scnLgtIsStepping()) {
            node->mItem->scnLgtCopyAmbBase(data);
        }
    }
    for (node = self->base.mStartNodePtr->mPrev; node != self->base.mStartNodePtr;
         node = node->mPrev) {
        if (node->mItem->scnLgtIsStepping()) {
            count = node->mItem->scnLgtRefreshSlot((CScnEnvLgtCtrlLgtEnv484*)data,
                                                   (const u32*)arg, count, f);
        }
    }
    ScnEnvLgt_noopF940(data);
    data->mActiveLightCount = count;
}

// scnLgtBindLightArg (us-804c575c): walk the light-object ring at +0x0C and
// dispatch vtable slot 10 (0x28) on every item with `arg`; the arg is then
// remembered at +0x3C.
void scnLgtBindLightArg(CScnEnvLgtCtrlResList* self, void* arg) {
    CScnEnvLgtCtrlListNode* node = self->base.mStartNodePtr->mNext;
    while (node != self->base.mStartNodePtr) {
        node->mItem->scnLgtSetBound((u32)arg);
        node = node->mNext;
    }
    self->field_0x3C = arg;
}

// Fog-manager handle view: the byte at +0x28 is the fog control byte
// forwarded to light items by scnLgtApplyFogByte (full type unknown).
struct CScnFogManByteView {
    u8 _00[0x28];
    u8 fogByte;  // 0x28
};
// scnLgtApplyFogByte (us-804c57d0): set +0x00 bit 0x20 and clear bit 0x10, then
// walk the light-object ring; every active item (vtable 0x64) receives the
// scene root (getScnRootSlot10) plus the fog-manager byte at +0x28 through
// vtable slot 0x34.
void scnLgtApplyFogByte(CScnEnvLgtCtrlResList* self) {
    self->flags = (self->flags & ~0x10) | 0x20;
    CScnItemModelNw4rOwner* owner;  // declared before node: retail colors owner r31 / node r30
    CScnEnvLgtCtrlListNode* node = self->base.mStartNodePtr->mNext;
    while (node != self->base.mStartNodePtr) {
        if (node->mItem->scnLgtIsStepping()) {
            owner = self->mOwner;
            node->mItem->scnLgtRefreshFogList((nw4r::g3d::ScnRoot*)getScnRootSlot10(owner),
                                              ((CScnFogMan*)owner->field_0x78)->field_0x28);
        }
        node = node->mNext;
    }
}

extern "C" void LightManArmSelectedLight(void* a);
void scnLgtDeactLightMan(CScnEnvLgtCtrlResList* self, CScnItemModelNw4rEnvLight* lgt) {
    LightManArmSelectedLight(
        ((CScnEnvLgtCtrlOwnerLightMan*)self->mOwner)->field_0x64);
}

inline void scnLgtFogSetNearFar(nw4r::g3d::Fog& fog, f32 nearZ, f32 farZ) {
    if (fog.ptr() == NULL) {
        nw4r::db::Panic("g3d_fog.h", 0x57, "NW4R:Failed assertion IsValid()");
    }
    if (fog.ptr() != NULL) {
        fog.ptr()->nearz = nearZ;
        fog.ptr()->farz = farZ;
    }
}

// scnLgtRefreshLightMan (us-804c5888): refresh the scene's light manager
// (LightManDeactivateArmedLight on the owner's +0x64 slot), then clear +0x00 bit 0x40;
// unless bit 0x20 was set, walk the light-object ring and hand every active
// item (vtable 0x64) the scene root (getScnRootSlot10) through vtable slot
// 0x4C, then set bit 0x20 and clear bit 0x10 in +0x00. Finally, when bit
// 0x400 is set, push the fog constants into scene-root fog slot 0x1E: reset
// the type, copy the AFE0 color word byte-wise into FogData::color, and set
// startz/endz (AFE4/AFE8) plus nearz/farz (AFE4/AFE8).
void scnLgtRefreshLightMan(CScnEnvLgtCtrlResList* self) {
    LightManDeactivateArmedLight(
        ((CScnEnvLgtCtrlOwnerLightMan*)self->mOwner)->field_0x64);
    u32 flags = self->flags;
    self->flags = flags & ~0x40;
    if (!(flags & 0x20)) {
        CScnEnvLgtCtrlListNode* node = self->base.mStartNodePtr->mNext;
        while (node != self->base.mStartNodePtr) {
            if (node->mItem->scnLgtIsStepping()) {
                node->mItem->scnLgtPushFogView1((nw4r::g3d::ScnRoot*)getScnRootSlot10(self->mOwner));
            }
            node = node->mNext;
        }
        self->flags = (self->flags | 0x20) & ~0x10;
    }
    if (self->flags & 0x400) {
        // GXColor struct copy from the shared pool word; MWCC keeps the
        // loaded word live across the calls and member-copies the bytes
        // into FogData::color through a stack spill.
        GXColor col = sLgtFogColorWhite;
        nw4r::g3d::Fog fog =
            ((nw4r::g3d::ScnRoot*)getScnRootSlot10(self->mOwner))
                ->GetFog(0x1e);
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC00, 0x41, lbl_eu_8056EBE0);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->type = GX_FOG_NONE;
        }
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC60, 0x63, lbl_eu_8056EC40);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->color = col;
        }
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC30, 0x4b, lbl_eu_8056EC10);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->startz = kLgtFogNearDefault;
            fog.ptr()->endz = kLgtFogFarDefault;
        }
        scnLgtFogSetNearFar(fog, kLgtFogNearDefault, kLgtFogFarDefault);
    }
}

// scnLgtEnterMode10 (us-804c5a68): clear +0x00 bit 0x40; unless bit 0x10 was
// set, walk the light-object ring and hand every active item (vtable 0x64)
// the scene root through vtable slot 0x48, then set bit 0x10 and clear bit
// 0x20 in +0x00.
void scnLgtEnterMode10(CScnEnvLgtCtrlResList* self) {
    u32 flags = self->flags;
    self->flags = flags & ~0x40;
    if (!(flags & 0x10)) {
        CScnEnvLgtCtrlListNode* node = self->base.mStartNodePtr->mNext;
        while (node != self->base.mStartNodePtr) {
            if (node->mItem->scnLgtIsStepping()) {
                node->mItem->scnLgtPushFogView0((nw4r::g3d::ScnRoot*)getScnRootSlot10(self->mOwner));
            }
            node = node->mNext;
        }
        self->flags = (self->flags | 0x10) & ~0x20;
    }
}

// scnLgtEnterMode20 (us-804c5b14): clear +0x00 bit 0x40; unless bit 0x20 was
// set, walk the light-object ring and hand every active item (vtable 0x64)
// the scene root through vtable slot 0x4C, then set bit 0x20 and clear bit
// 0x10 in +0x00 (mirror image of scnLgtEnterMode10's bit dance).
extern "C" void scnLgtEnterMode20(CScnEnvLgtCtrlResList* self) {
    u32 flags = self->flags;
    self->flags = flags & ~0x40;
    if (!(flags & 0x20)) {
        CScnEnvLgtCtrlListNode* node = self->base.mStartNodePtr->mNext;
        while (node != self->base.mStartNodePtr) {
            if (node->mItem->scnLgtIsStepping()) {
                node->mItem->scnLgtPushFogView1((nw4r::g3d::ScnRoot*)getScnRootSlot10(self->mOwner));
            }
            node = node->mNext;
        }
        self->flags = (self->flags | 0x20) & ~0x10;
    }
}

// scnLgtPushFogNone (us-804c5bc0): clear +0x00 flag bits 0x30 unconditionally;
// when bit 0x40 was clear, set it and push fog slot 0 to GX - reset the fog
// type to GX_FOG_NONE and forward the scene root's fog 0 to G3DState.
void scnLgtPushFogNone(CScnEnvLgtCtrlResList* self) {
    u32 flags = self->flags;
    self->flags = flags & ~0x30;
    if (!(flags & 0x40)) {
        self->flags |= 0x40;
        nw4r::g3d::ScnRoot* root =
            (nw4r::g3d::ScnRoot*)getScnRootSlot10(self->mOwner);
        nw4r::g3d::Fog fog = root->GetFog(0);
        if (fog.ptr() == NULL) {
            nw4r::db::Panic(lbl_eu_8056EC00, 0x41, lbl_eu_8056EBE0);
        }
        if (fog.ptr() != NULL) {
            fog.ptr()->type = GX_FOG_NONE;
        }
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

// scnLgtScaleLgtRing (us-804c5c58): clear the +0x00 flag bits 0x70, then walk
// the light-object ring; every active item (vtable 0x64) gets the scene
// root (getScnRootSlot10) plus this function's float through vtable slot 0x50.
void scnLgtScaleLgtRing(CScnEnvLgtCtrlResList* self, float f) {
    self->flags &= ~0x70;
    CScnEnvLgtCtrlListNode* node = self->base.mStartNodePtr->mNext;
    while (node != self->base.mStartNodePtr) {
        if (node->mItem->scnLgtIsStepping()) {
            node->mItem->scnLgtPushFogSlot0((nw4r::g3d::ScnRoot*)getScnRootSlot10(self->mOwner), f);
        }
        node = node->mNext;
    }
}

// distance-style walk over the light-item ring; taking the iterators by
// value reproduces retail's four frame-spilled cursor slots.
static inline u32 LgtRingDistance(
    reslist<IScnEnvCtl*>::iterator last,
    reslist<IScnEnvCtl*>::iterator first) {
    u32 n = 0;
    while (first != last) {
        ++first;
        n++;
    }
    return n;
}

// scnLgtCreateEnvController (us-804c5cfc): create a new env-light controller through the
// 'STGL' factory (scnLgtFactoryCreate) on the scene owner's handle and attach it
// to the +0x1C node array (0xc-stride ring nodes linked into the +0x0C
// sentinel; the first slot whose mNext is null is reused). On success set
// +0x00 bit 1, and when the new controller reports "in use" (vtable 0x80)
// re-scan the ring: every idle item (vtable 0x7C) receives the teardown
// dispatch v25(1) (vtable 0x6C). Then refresh via scnLgtResetLightState and, when
// the ring holds exactly one item, push the teardown dispatch v37(1)
// (vtable 0x9C) on it. Returns the created controller.
extern "C" void* scnLgtCreateEnvController(CScnEnvLgtCtrlResList* self, const u32* data, void* arg) {
    reslist<IScnEnvCtl*>* list = &self->base;
    IScnEnvCtl* obj = scnLgtFactoryCreate(
        reinterpret_cast<CScn*>(self->mOwner)->getGroupHandle(), data, arg);
    if (obj != NULL) {
        list->push_back(obj);
        self->flags |= 2;
        if (obj->scnLgtGetFlag29()) {
            for (CScnEnvLgtCtrlListNode* n = self->base.mStartNodePtr->mNext;
                 n != self->base.mStartNodePtr; n = n->mNext) {
                if (n->mItem->scnLgtGetFlag28() == 0) {
                    n->mItem->scnLgtSetFlag30(1);
                }
            }
        }
    }
    scnLgtResetLightState(self);
    if (LgtRingDistance(list->end(), list->begin()) == 1) {
        for (CScnEnvLgtCtrlListNode* n = self->base.mStartNodePtr->mNext;
             n != self->base.mStartNodePtr; n = n->mNext) {
            n->mItem->scnLgtToggleItemBit(1);
        }
    }
    return obj;
}

// scnLgtRemoveLgtItem (us-804c5ed8): remove `target` from the light-item ring at
// +0x0C. If the removed item reported "in use" (v30), re-scan the ring: when
// every item is free, dispatch the teardown pass (v25(0)) on each. Finally,
// when the ring is empty, clear +0x00 bit 1 and refresh via scnLgtResetLightState.
extern "C" void scnLgtRemoveLgtItem(CScnEnvLgtCtrlResList* self, IScnEnvCtl* target) {
    CScnEnvLgtCtrlListNode* node;
    bool freed = false;
    if (target != NULL) {
        CScnEnvLgtCtrlListNode* sentinel = self->base.mStartNodePtr;
        node = sentinel->mNext;
        while (node != sentinel && node->mItem != target) {
            node = node->mNext;
        }
        if (node != sentinel) {
            if (node->mItem->scnLgtGetFlag29() != 0) {
                freed = true;
            }
            IScnEnvCtl* item = node->mItem;
            if (item != 0) {
                delete item;
                node->mItem = 0;
            }
            CScnEnvLgtCtrlListNode* prev = node->mPrev;
            CScnEnvLgtCtrlListNode* next = node->mNext;
            prev->mNext = next;
            next->mPrev = prev;
            node->mNext = 0;
        }
    }
    if (freed) {
        // Re-scan: if any item is still "in use", abort the teardown pass.
        node = self->base.mStartNodePtr->mNext;
        while (node != self->base.mStartNodePtr) {
            if (node->mItem->scnLgtGetFlag29() != 0) {
                freed = false;
                break;
            }
            node = node->mNext;
        }
        if (freed) {
            node = self->base.mStartNodePtr->mNext;
            while (node != self->base.mStartNodePtr) {
                node->mItem->scnLgtSetFlag30(0);
                node = node->mNext;
            }
        }
    }
    CScnEnvLgtCtrlListNode* n;
    int count;
    CScnEnvLgtCtrlListNode* sentinel = self->base.mStartNodePtr;
    n = sentinel->mNext;
    count = 0;
    while (n != sentinel) {
        n = n->mNext;
        count++;
    }
    if (count == 0) {
        self->flags &= ~2;
    }
    scnLgtResetLightState(self);
}

// scnLgtPushLgtValue (us-804c606c): walk the light-item ring and push the float
// value to every active item (v23 gate, vtable 0x60). The active pass
// (flag != 0) hands v22(f, 1, flag-1); the idle pass hands v22(f, 0, 0).
extern "C" void scnLgtPushLgtValue(CScnEnvLgtCtrlResList* self, s32 flag, float f) {
    if (flag != 0) {
        CScnEnvLgtCtrlListNode* node = self->base.mStartNodePtr->mNext;
        while (node != self->base.mStartNodePtr) {
            if (node->mItem->scnLgtIsStepping()) {
                node->mItem->scnLgtSetFlashSlot(1, flag - 1, f);
            }
            node = node->mNext;
        }
    } else {
        CScnEnvLgtCtrlListNode* node = self->base.mStartNodePtr->mNext;
        while (node != self->base.mStartNodePtr) {
            if (node->mItem->scnLgtIsStepping()) {
                node->mItem->scnLgtSetFlashSlot(0, 0, f);
            }
            node = node->mNext;
        }
    }
}

// scnLgtCallLightV26 (us-804c6170): same ring walk as scnLgtBindLightArg, dispatching
// vtable slot 28 (0x70) with two args on every item.
void CScnEnvLgtCtrlResList::CallLightV26(void* a, void* b) {
    CScnEnvLgtCtrlListNode* node = this->base.mStartNodePtr->mNext;
    while (node != this->base.mStartNodePtr) {
        node->mItem->scnLgtSetLightBit((int)a, (int)b);
        node = node->mNext;
    }
}

// scnLgtCallLightV27 (us-804c61f0): ring walk dispatching vtable slot 29 (0x74)
// with two args plus a float on every item; the float stays in f31 across
// the virtual calls (MWCC FPR-save prologue).
void CScnEnvLgtCtrlResList::CallLightV27(void* a, void* b, float f) {
    CScnEnvLgtCtrlListNode* node = this->base.mStartNodePtr->mNext;
    while (node != this->base.mStartNodePtr) {
        node->mItem->scnLgtStartFlash((int)a, (int)b, f);
        node = node->mNext;
    }
}

// scnLgtPushSlotBlend (us-804c6280): interpolate the +0x3C word against four
// .sdata bounds (signed) to pick a blend factor, then blend the +0x34/+0x38
// float pair toward it and push a 7-word color/scale block into the +0x28
// object (each float bit pattern lands as a u32 via the stfs-to-stack/lwz
// roundtrip) plus a direction selector at +0x5C (1 or 3).
void scnLgtPushSlotBlend(CScnEnvLgtCtrlResList* self, int flag) {
    int v = (int)self->field_0x3C;
    f32 f1;
    if (sLgtBlendRiseStart >= v || sLgtBlendFallEnd <= v || flag != 0) {
        f1 = kLgtBlendWeightHi;
    } else if (v > sLgtBlendRiseStart && v < sLgtBlendRiseEnd) {
        f32 vf = s32ToF_2((s32)v);
        f32 t = (vf - u32ToF_b0e8(sLgtBlendRiseStart)) / (u32ToF_b0e8(sLgtBlendRiseEnd) - u32ToF_b0e8(sLgtBlendRiseStart));
        f1 = kLgtBlendWeightLo * t + kLgtBlendWeightHi * (kLgtBlendOne - t);
    } else if (v > sLgtBlendFallStart && v < sLgtBlendFallEnd) {
        f32 vf = s32ToF_2((s32)v);
        f32 t = (vf - u32ToF_b0e8(sLgtBlendFallStart)) / (u32ToF_b0e8(sLgtBlendFallEnd) - u32ToF_b0e8(sLgtBlendFallStart));
        f1 = kLgtBlendWeightLo * (kLgtBlendOne - t) + kLgtBlendWeightHi * t;
    } else {
        f1 = kLgtBlendWeightLo;
    }
    f32 n38 = kLgtSmoothStep * (kLgtBlendHalf - self->field_0x38) +
              self->field_0x38;
    f32 n34 = kLgtSmoothStep * (f1 - self->field_0x34) + self->field_0x34;
    self->field_0x38 = n38;
    self->field_0x34 = n34;
    f32 f2;
    if (n38 < kLgtBlendZero) {
        ((CScnEnvLgtCtrlLgtSink*)self->field_0x28)->field_0x5C = 3;
        f2 = -self->field_0x38;
    } else {
        ((CScnEnvLgtCtrlLgtSink*)self->field_0x28)->field_0x5C = 1;
        f2 = self->field_0x38;
    }
    ((CScnEnvLgtCtrlLgtSink*)self->field_0x28)->field_0x38 =
        f32tou32(kLgtBlendOne);
    ((CScnEnvLgtCtrlLgtSink*)self->field_0x28)->field_0x3C =
        f32tou32(kLgtBlendOne);
    ((CScnEnvLgtCtrlLgtSink*)self->field_0x28)->field_0x40 = f32tou32(f2);
    ((CScnEnvLgtCtrlLgtSink*)self->field_0x28)->field_0x44 = f32tou32(f2);
    ((CScnEnvLgtCtrlLgtSink*)self->field_0x28)->field_0x48 =
        f32tou32(self->field_0x34);
    ((CScnEnvLgtCtrlLgtSink*)self->field_0x28)->field_0x4C =
        f32tou32(self->field_0x34);
    ((CScnEnvLgtCtrlLgtSink*)self->field_0x28)->field_0x50 =
        f32tou32(self->field_0x34);
}

// scnLgtUpdateSceneLights (us-804c644c): per-frame scene light update. Refreshes the
// fog manager / camera when flagged, runs the BE398 flash-request pipeline,
// then walks the light-item ring accumulating two virtual-call results and
// pushes the timeout word into the fog manager.
void scnLgtUpdateSceneLights(CScnEnvLgtCtrlResList* self) {
    // Declaration order pins MWCC's nonvolatile coloring: retail keeps flag
    // in r31, hitA r30, hitB r29 and the ring cursor r27.
    int flag;
    u32 hitA;
    u32 hitB;
    CScnEnvLgtCtrlListNode* node;
    if (self->flags & 0x100) {
        FogManSetValue08(
            (self->mOwner)->field_0x78, 2);
    }
    if (self->flags & 0x8) {
        CScnCameraMan* cam =
            ((CScnEnvLgtCtrlOwnerLight*)self->mOwner)->field_0x68;
        cam->findItem(cam->mCamId);
    }
    flag = 0;
    if (self->flags & 0x80) {
        CScnEnvLgtMgrView* mgr = (CScnEnvLgtMgrView*)(
            (CScnEnvLgtCtrlOwnerLight*)self->mOwner)->field_0x5C;
        if (mgr->field_0xD0 != 0) {
            ml::CVec3 v;
            ml::CVec3 base;
            base.x = kLgtBlendZero;
            base.y = kLgtBlendOne;
            base.z = kLgtBlendZero;
            v.x = mgr->field_0x10C[0] + base.x;
            v.y = mgr->field_0x10C[1] + base.y;
            v.z = mgr->field_0x10C[2] + base.z;
            ml::CVec3 req;
            req.x = v.x;
            req.y = v.y;
            req.z = v.z;
            if (ScnRes_VertRayForward_E398(&req, 0x6a01, 0, 0, kLgtRayBias)) {
                if (ScnRes_HasHighFlagEntry_E5AC()) {
                    flag = 1;
                    if (self->flags & 4) {
                        self->field_0x40 = 0;
                    } else {
                        u32 t = self->field_0x40;
                        self->field_0x40 = t + 1;
                        if (t <= 5) flag = 0;
                    }
                } else {
                    flag = 0;
                    if (self->flags & 4) {
                        u32 t = self->field_0x40;
                        self->field_0x40 = t + 1;
                        if (t <= 5) flag = 1;
                    } else {
                        self->field_0x40 = 0;
                    }
                }
            } else if (self->flags & 4) {
                flag = 1;
            }
            if (ScnRes_HasFlaggedEntry_E5A0(0x20)) {
                self->flags |= 0x200;
            } else {
                self->flags &= ~0x200;
            }
            if (flag != 0) {
                self->flags |= 4;
            } else {
                self->flags &= ~4;
            }
        } else {
            self->flags &= ~4;
        }
    }
    // Ring walk: the enable bit feeds three virtual dispatches whose results
    // fold into two sticky flags (retail re-reads the sentinel from self each
    // iteration).
    flag = (int)((self->flags >> 2) & 1);
    hitA = 0;
    hitB = 0;
    scnVlBlendStep(
        ((CScnEnvLgtCtrlOwnerLight*)self->mOwner)->field_0x5C, flag);
    u32 timeout = 0;
    node = self->base.mStartNodePtr->mNext;
    while (node != self->base.mStartNodePtr) {
        if (!node->mItem->scnLgtIsStepping()) {
            node = node->mNext;
            continue;
        }
        hitA = (hitA | (u32)node->mItem->scnLgtBindType1Entry((CScnEnvLgtCtrlLgtTarget*)self->field_0x28, flag)) != 0;
        hitB = (hitB | (u32)node->mItem->scnLgtBindType2Entry((CScnEnvLgtCtrlLgtTarget*)self->field_0x2C, flag)) != 0;
        node->mItem->scnLgtGetFogCount(&timeout, flag);
        node = node->mNext;
    }
    if (flag == 0) {
        timeout = 0;
    }
    if (self->flags & 0x400) {
        timeout = 0x1e;
    }
    ((CScnFogMan*)(self->mOwner)->field_0x78)
        ->field_0x24 = timeout;
    if (hitB == 0) {
        self->field_0x2C->mFlags &= ~2;
    }
    if (hitA == 0 && (self->flags & 0x80)) {
        scnLgtPushSlotBlend(self, flag);
        hitA = 1;
    }
    if (hitA == 0) {
        self->field_0x28->mFlags &= ~2;
    }
}

// scnLgtBindCamera (us-804c67b0): resolve the active camera item through the
// scene's camera-work blob (CScn+0x68) and walk the light-object ring;
// every active item (vtable 0x64) receives the camera data at +0x10c of
// the camera item through vtable slot 0x10.
void scnLgtBindCamera(CScnEnvLgtCtrlResList* self) {
    CScnCameraMan* cam = ((CScnEnvLgtCtrlOwnerLight*)self->mOwner)->field_0x68;
    CScnCameraItem* camView = cam->findItem(cam->mCamId);
    CScnEnvLgtCtrlListNode* node = self->base.mStartNodePtr->mNext;
    while (node != self->base.mStartNodePtr) {
        if (node->mItem->scnLgtIsStepping()) {
            node->mItem->scnLgtBlendCurveSlots((const CScnEnvLgtCtrlLgtVec3*)&camView->mPos);
        }
        node = node->mNext;
    }
}

// scnLgtResetLightState (us-804c684c): reset the light-param control (+0x30), the
// bit-array object (+0x28) and the secondary object (+0x2C) to their default
// state, gated by +0x00 bit 0x8. Float constants land as raw words via stack
// temps (f32tou32 union form); the +0x24 fields keep direct float stores. The base
// pointers are re-read from self per statement (retail reloads 0x30(r3) /
// 0x28(r26) / 0x2C(r26) between store groups), and the small int constants
// stay live in nonvolatiles across both waves (retail r27..r31).
void scnLgtResetLightState(CScnEnvLgtCtrlResList* self) {
    if (!(self->flags & 0x8)) {
        return;
    }
    // Non-const so MWCC keeps each in a dedicated nonvolatile (retail
    // r27..r31) instead of folding them back to immediates.
    u32 one = 1;
    u32 maskF = 0xf;
    u32 valEB = 0xeb;
    u32 four = 4;
    u32 zero = 0;

    // Wave A: reset the +0x30 control blob (float-bit quads, then scalars).
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x00[0] =
        f32tou32b(kLgtBlendOne);
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x00[1] =
        f32tou32b(kLgtBlendOne);
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x00[2] =
        f32tou32b(kLgtBlendOne);
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x00[3] =
        f32tou32b(kLgtBlendOne);
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x68[0] =
        f32tou32b(kLgtBlendOne);
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x68[1] =
        f32tou32b(kLgtBlendOne);
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x68[2] =
        f32tou32b(kLgtBlendOne);
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x68[3] =
        f32tou32b(kLgtBlendOne);
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x78[0] =
        f32tou32b(kLgtBlendHalf);
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x78[1] =
        f32tou32b(kLgtBlendHalf);
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x78[2] =
        f32tou32b(kLgtBlendHalf);
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x64 &= ~4;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x20 = one;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x24 = kLgtTwo;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x21 = 3;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x10 = maskF;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x11 = valEB;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x34 = one;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x38 = four;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x3C = one;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x40 = zero;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x84[0] = one;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x84[1] = four;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x84[2] = one;
    ((CScnEnvLgtCtrlParamInit*)self->field_0x30)->field_0x84[3] = zero;

    // Wave B: defaults for the bit-array float septet and the +0x2C object.
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x5C = one;
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x60 = four;
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x64 = one;
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x68 = zero;
    func_80498D98((CScnEnvLgtCtrlBits28*)self->field_0x28);
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x58 = four;
    Blend_SetFlag2((u8*)((CScnEnvLgtCtrlBits28*)self->field_0x28), 1);
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x38[0] =
        f32tou32b(kLgtBlendOne);
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x38[1] =
        f32tou32b(kLgtBlendOne);
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x38[2] =
        f32tou32b(kLgtBlendOne);
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x38[3] =
        f32tou32b(kLgtBlendHalf);
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x38[4] =
        f32tou32b(kLgtBlendWeightLo);
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x38[5] =
        f32tou32b(kLgtBlendWeightLo);
    ((CScnEnvLgtCtrlBits28*)self->field_0x28)->field_0x38[6] =
        f32tou32b(kLgtBlendWeightLo);

    CScnEnvLgtCtrlBits2C* obj2 = (CScnEnvLgtCtrlBits2C*)self->field_0x2C;
    obj2->field_0x34 = one;
    obj2->field_0x38 = four;
    obj2->field_0x3C = one;
    obj2->field_0x40 = zero;
    obj2->field_0x14 = four;
    obj2->field_0x28 = four;
    obj2->field_0x44 = 8;
    obj2->field_0x20 = zero;
    obj2->field_0x21 = 2;
    obj2->field_0x24 = kLgtOneAndHalf[0];
    obj2->field_0x00[0] = f32tou32b(kLgtBlendOne);
    obj2->field_0x00[1] = f32tou32b(kLgtBlendOne);
    obj2->field_0x00[2] = f32tou32b(kLgtBlendOne);
    obj2->field_0x00[3] = f32tou32b(kLgtBlendOne);
    obj2->field_0x10 = maskF;
    obj2->field_0x11 = valEB;
}



// [.sdata] 0x80663AE8-0x80663B08: 4 blend bounds + compiler-emitted reslist RTTI.
extern "C" u32 sLgtBlendRiseStart = 0x00004650;
extern "C" u32 sLgtBlendRiseEnd = 0x00005460;
extern "C" u32 sLgtBlendFallStart = 0x00010428;
extern "C" u32 sLgtBlendFallEnd = 0x00010B30;

// [.sdata2] 0x8066AFD0-0x8066B010
const float kLgtBlendWeightLo = 0.4000000059604645f;
const float kLgtBlendHalf = 0.5f;
const float kLgtBlendZero = 0.0f;
const float kLgtBlendOne = 1.0f;
const GXColor sLgtFogColorWhite = {0xFF, 0xFF, 0xFF, 0xFF};
const float kLgtFogNearDefault = 1000000.0f;
const float kLgtFogFarDefault = 1000001.0f;
const float kLgtSmoothStep = 0.05999999865889549f;
const float kLgtBlendWeightHi = 0.15000000596046448f;
const f64 kSignedIntToF64Magic = 4503601774854144.0;
const float kLgtRayBias = -20.0f;
const float kLgtTwo = 2.0f;
const f32 kLgtOneAndHalf[2] = {1.5f, 0.0f};
