// EffectRoot: the effect-system singleton (startup, scene binding, render passes).

#include "monolib/scn/CScn.hpp"
#include <harness_catalog.h>
#include "monolib/scn/code_804BD8E8.hpp"

#include <revolution/GX.h>
#include <revolution/os/OSFastCast.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/effect/CERand.hpp"

void SchedList_StepBoth(f32);
#include "monolib/effect/code_804CC2B8.hpp"
#include "libs/monolib/src/effect/CETrailLight.hpp"
#include "monolib/core/code_804F0258.hpp"
#include <revolution/MTX.h>
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/core/CSchedule.hpp"

// Registered-effect list used by the render passes: one node type is shared by
// both levels. Outer nodes chain by 0x00 with the child list head at 0x04;
// inner nodes chain by 0x00 with the effect object at 0x08.
// sSchedElemArray is the outer head.
struct EffectListNode {
    EffectListNode* next;       // 0x00
    EffectListNode* field_0x04; // 0x04 (child list head on outer nodes)
    CEffectObj* obj;            // 0x08 (effect object on inner nodes)
    u8 pad_0x0c[0x10 - 0x0c];
    u16 field_0x10;             // 0x10 (child-list enabled flag)
};

// Cross-TU imports.
void resolveEffectFog(void);
u32 SchedFx_CountActive(void);
void SchedRes_ReinitTables(void);
void SchedRes_ClearBuf60(void);
u32 SchedList_TallyBoth(void);
void SchedList_FindBoth(CScn* scene);

// ScheduleList.cpp (C++ linkage).
void SchedList_CreateList(int arg);
void SchedList_ResetBoth();

extern "C" {

void EffCtl_EmptyStub84(CScn* scene);

void CEBuildSinCos(void);

extern EffectListNode* sSchedElemArray;

}
void EffRender_SetupGX(void);
void EffCtl_EmptyStub8C(void);
void SchedRes_ClearLiveCount(void);
u32 SchedFx_CountTotal(void);
void SchedList_TeardownAll(u32 x);
CSchedule* SchedList_RouteAddReq(ScheduleEntry* entries, u8* p1, CResEntry* p2, u32 p3, u32 p4, CScn* scene);

// Defined in CETrailLight.cpp with C++ linkage.
void Trail_SnapFog(CScn* scene);

// name-guess: the shared effect-system work object (0x88 B), driven by
// CTaskGameEff (EffSys_*) and read by the schedule/trail/resource code.
EffectRoot gEffectSystem;

u32 EffSys_GetConstBase() { return 0x2FDA00; }

// EffSys_Startup: effect-system init. Reserves four schedule pools at the given
// arena base (each setup helper returns its input pointer for chaining), arms
// the GQR fast-cast registers, builds the sin/cos table, seeds the CE random
// generator, marks the 0x8800 flags, then creates the effect memory region.
void EffectRoot::EffSys_Startup(u32 memAlloc, u32 size) {
    u32 p = memAlloc;
    p = SchedRes_AllocEntries(p, 0x80);
    p = SchedItem_AllocPool(p, 0x200);
    p = SchedFx_AllocPool(p, 0x200);
    p = SchedNode_AllocPool(p, 0xc80);
    OSInitFastCast();
    CEBuildSinCos();
    CERand::init();
    this->mFlags.mEnabled = 1;
    this->mFlags.mActive = 1;
    this->allocHandle =
        mtl::MemManager::create(mtl::MemManager::getHandleMEM1(), 0x60000,
                                "CEffectHeap");
}

// EffSys_InitScene: when the 0x8000 flag is set, fold clz(noScene) into flag bit 10,
// set bit 13, then (re)initialize the schedule lists and scene snapshot.
void EffectRoot::EffSys_InitScene(CScn* scene, u32 noScene) {
    if (this->mFlags.mEnabled) {
        this->mFlags.mDirty = 1;
        this->mFlags.mNoScene = (noScene == 0);
        SchedRes_AllocElemTables(SchedFx_CountTotal());
        SchedList_CreateList(0);
        SchedRes_ReleaseEntries(0);
        Trail_SnapFog(scene);
        EffCtl_EmptyStub84(scene);
    }
}

// When a scene or resource bank is bound (0x2000 / 0x1000), run the shared
// randomizer execute (CERand::execute) and the anim driver with the frame time.
void EffectRoot::EffSys_DriveRandom(f32 time) {
    if (this->mFlags.mDirty || this->mFlags.mResBank) {
        CERand::execute(time);
        SchedList_StepBoth(time);
    }
}

// EffSys_StepSchedules: per-frame hook on the effect singleton (the body ignores
// the root) - advance the two global schedule lists, then restore
// the fog state (retail: two bare bl's in a 16-byte frame).
void Trail_RestoreFog(void);
void SchedList_AdvanceBoth(void);
void EffectRoot::EffSys_StepSchedules() {
    SchedList_AdvanceBoth();
    Trail_RestoreFog();
}

// EffSys_PrepareFrame: on the 0x800 flag (with 0x2000 or 0x1000 also set), rebind
// the active scene: hand it to both schedule lists, refresh the fog-enable
// byte from the current scene pointer, refresh the ortho projection (0x48)
// from the render mode, and set the 0x4000 flag. Always ends with the
// fog-state refresh.
void EffectRoot::EffSys_PrepareFrame(CScn* scene) {
    if (this->mFlags.mActive) {
        if (this->mFlags.mDirty || this->mFlags.mResBank) {
            u32 a = SchedList_TallyBoth();
            u32 b = SchedFx_CountActive();
            if (a != 0 && b != 0) {
                SchedRes_ReinitTables();
                SchedList_FindBoth(scene);
                sSceneIsActiveRoot = (scene == sActiveSceneRoot);
                DbgCopyCamProj(this->mProjMtx, scene);
                f32 h = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
                f32 w = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
                getProjMatrix(this->mOrthoMtx, 1, w, h);
                this->mFlags.mReady = 1;
            }
            resolveEffectFog();
        }
    }
}

// EffRender_PassFirst: first render pass. When the 0x4000 flag is set and the
// registered-effect list exists, refresh the projection from the 0x08 matrix,
// then run EffRender_PassBase over every registered effect.
void EffectRoot::EffRender_PassFirst() {
    if (!this->mFlags.mReady) return;
    if (sSchedElemArray == 0) return;
    EffRender_SetupGX();
    DbgPushPerspective(this->mProjMtx.mtx);
    EffectListNode* c;
    EffectListNode* n;
    for (n = sSchedElemArray; n != 0; n = n->next) {
        for (c = n->field_0x04; c != 0; c = c->next) {
            c->obj->EffRender_PassBase();
        }
    }
}

// EffRender_PassFilteredA: render pass over the registered effect list. Mirrors
// EffRender_PassSecond but skips outer nodes whose 0x10 child flag is clear and runs
// the bit-7-hide render path (EffRender_PassNoHide) per inner node.
void EffectRoot::EffRender_PassFilteredA() {
    if (!this->mFlags.mReady) return;
    if (sSchedElemArray == 0) return;
    EffRender_SetupGX();
    DbgPushOrtho(this->mOrthoMtx.mtx);
    EffectListNode* c;
    EffectListNode* n;
    for (n = sSchedElemArray; n != 0; n = n->next) {
        if (n->field_0x10 == 0) continue;
        for (c = n->field_0x04; c != 0; c = c->next) {
            (c->obj)->EffRender_PassNoHide();
        }
    }
    DbgPushPerspective(this->mProjMtx.mtx);
}

// EffRender_PassSecond: second render pass (EffRender_PassFlag5 over the registered list),
// with the projection refreshes in the opposite order (perspective at 0x48
// first, orthographic at 0x08 last).
void EffectRoot::EffRender_PassSecond() {
    if (!this->mFlags.mReady) return;
    if (sSchedElemArray == 0) return;
    EffRender_SetupGX();
    DbgPushOrtho(this->mOrthoMtx.mtx);
    EffectListNode* c;
    EffectListNode* n;
    for (n = sSchedElemArray; n != 0; n = n->next) {
        for (c = n->field_0x04; c != 0; c = c->next) {
            c->obj->EffRender_PassFlag5();
        }
    }
    DbgPushPerspective(this->mProjMtx.mtx);
}

// EffRender_PassFilteredB: render pass twin of EffRender_PassFilteredA, running the other hide
// path (EffRender_PassHideSet) per inner node over the same filtered list.
void EffectRoot::EffRender_PassFilteredB() {
    if (!this->mFlags.mReady) return;
    if (sSchedElemArray == 0) return;
    EffRender_SetupGX();
    DbgPushOrtho(this->mOrthoMtx.mtx);
    EffectListNode* c;
    EffectListNode* n;
    for (n = sSchedElemArray; n != 0; n = n->next) {
        if (n->field_0x10 == 0) continue;
        for (c = n->field_0x04; c != 0; c = c->next) {
            (c->obj)->EffRender_PassHideSet();
        }
    }
    DbgPushPerspective(this->mProjMtx.mtx);
}

void EffCtl_EmptyStub88();
void EffectRoot::EffSys_Thunk8688() { EffCtl_EmptyStub88(); }

// name-guess: retail .sdata2 word is the ambient colour 60 60 60 ff.
const GXColor sEffectAmbientColor = { 0x60, 0x60, 0x60, 0xff };

// EffRender_SetupGX: set up the GX vertex formats, TEV stage 1, channel/alpha
// state and ambient color used by the effect render passes.
void EffRender_SetupGX() {
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S8, 1);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZCompLoc(GX_FALSE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetClipMode(GX_CLIP_ENABLE);
    GXSetChanAmbColor(GX_COLOR0A0, sEffectAmbientColor);
    GXSetCurrentMtx(GX_PNMTX0);
    SchedRes_ClearBuf60();
}

// EffSys_ResetAlpha: reset the global alpha-compare state (GREATER/AND) and clear
// the 0x4000 flag on the effect singleton.
void EffectRoot::EffSys_ResetAlpha() {
    SchedRes_ClearLiveCount();
    this->mFlags.mReady = 0;
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_GREATER, 0);
}

// EffSys_Teardown: tear down the schedule lists and mem region when the 0x2000
// flag is set, then mark the alloc handle invalid.
void EffectRoot::EffSys_Teardown() {
    if (this->mFlags.mDirty) {
        SchedRes_FreeElemTables();
        SchedList_TeardownAll(0);
        SchedRes_ReleaseEntries(0);
        EffCtl_EmptyStub8C();
        this->mFlags.mDirty = 0;
        mtl::MemManager::erase(this->allocHandle);
        this->allocHandle = 0xFFFFFFFF;
    }
}

// EffSched_LookupA/804CC1D8: when the 0x8000 (bit 15) schedule flag is set,
// forward the key to the matching schedule-list lookup and tail-return its
// result; otherwise 0. The retail halfword is read once (lhz) and the flag
// extracted with rlwinm. r0,r0,17,31,31 ((flags0 >> 15) & 1).
s32 EffectRoot::EffSched_LookupA(void* key) {
    if (this->mFlags.mEnabled) {
        return SchedRes_FindOrClaim(key);
    }
    return 0;
}

s32 EffectRoot::EffSched_LookupB(void* key) {
    if (this->mFlags.mEnabled) {
        return SchedRes_ReleaseEntries(key);
    }
    return 0;
}

// EffRoot_AddSchedReq: add a schedule request. When either the 0x2000 or 0x1000
// flag is set, resolve an entry range via SchedRes_FindEntryValue and forward it to the
// schedule lists; returns 0 when no flag is set or the entry carries no data.
CSchedule* EffectRoot::EffRoot_AddSchedReq(void* key, CScn* scene, u32 index, u32 d, u32 e) {
    if (!this->mFlags.mDirty && !this->mFlags.mResBank) return 0;
    CResEntry* res;
    ScheduleEntry* entries;
    if (SchedRes_FindEntryValue(&res, &entries, key, index) == 0) return 0;
    if (entries->mOffset == 0) return 0;
    return SchedList_RouteAddReq(entries, entries->mOffset ? (u8*)entries + entries->mOffset : NULL, res, d, e, scene);
}

void EffectRoot::EffSys_Init4F9C() { SchedList_ResetBoth(); }
