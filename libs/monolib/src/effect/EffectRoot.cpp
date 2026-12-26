// EffectRoot: the effect-system singleton (startup, scene binding, render passes).

#include "monolib/scn/CScn.hpp"
#include <types.h>
#include "monolib/scn/ScnColi.hpp"

#include <revolution/GX.h>
#include <revolution/os/OSFastCast.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/core/CResEntry.hpp"
#include "monolib/core/ScheduleList.hpp"
#include "monolib/core/CEffectPool.hpp"
#include "monolib/effect/CERand.hpp"

#include "monolib/effect/EffectScene.hpp"
#include "libs/monolib/src/effect/CETrailLight.hpp"
#include "monolib/core/TexMtxSrc.hpp"
#include <revolution/MTX.h>
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/effect/CESinCos.hpp"

void EffRender_SetupGX();

// name-guess: the shared effect-system work object (0x88 B), driven by
// CTaskGameEff and read by the schedule/trail/resource code.
EffectRoot gEffectSystem;

u32 EffSys_GetPoolSize() { return 0x2FDA00; }

// Starts the effect system: the pools at `memAlloc`, the fast casts, the sine table, the random
// numbers and the effect heap.
void EffectRoot::startup(void* memAlloc, u32 size) {
    u32 p = (u32)memAlloc;
    p = SchedRes_AllocEntries(p, 0x80);
    p = SchedItem_AllocPool(p, 0x200);
    p = SchedFx_AllocPool(p, 0x200);
    p = SchedNode_AllocPool(p, 0xc80);
    OSInitFastCast();
    CEBuildSinCos();
    CERand::init();
    this->mFlags.mEnabled = 1;
    this->mFlags.mActive = 1;
    this->allocHandle = mtl::MemManager::create(mtl::MemManager::getHandleMEM1(), 0x60000, "CEffectHeap");
}

// Binds a scene: allocates the draw list, creates the main schedule list and takes over the fog.
void EffectRoot::initScene(CScn* scene, u32 callerOwnsRes) {
    if (this->mFlags.mEnabled) {
        this->mFlags.mHasScene = 1;
        this->mFlags.mOwnsRes = (callerOwnsRes == 0);
        EffDrawList_Alloc(SchedFx_CountTotal());
        SchedList_CreateList(0);
        SchedRes_ReleaseEntries(nullptr);
        Trail_SnapFog(scene);
        EffCtl_OnInitScene(scene);
    }
}

// Advances the random numbers and all schedules by the frame time.
void EffectRoot::step(f32 time) {
    if (this->mFlags.mHasScene || this->mFlags.mAlternate) {
        CERand::execute(time);
        SchedList_StepBoth(time);
    }
}

// Updates the nodes of all schedules, then takes over a change of the fog.
void EffectRoot::updateNodes() {
    SchedList_UpdateNodesBoth();
    Trail_RestoreFog();
}

// Prepares the drawing of one frame of `scene`: fills the draw list with its effects and builds the
// two projections for the render passes.
void EffectRoot::prepareFrame(CScn* scene) {
    if (this->mFlags.mActive) {
        if (this->mFlags.mHasScene || this->mFlags.mAlternate) {
            u32 a = SchedList_TallyBoth();
            u32 b = SchedFx_CountActive();
            if (a != 0 && b != 0) {
                EffDrawList_Clear();
                SchedList_AddToDrawListBoth(scene);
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

// Draws the nodes that are in the scene, in the perspective view.
void EffectRoot::renderBase() {
    if (!this->mFlags.mReady) return;
    if (sEffectDrawList == nullptr) return;
    EffRender_SetupGX();
    DbgPushPerspective(this->mProjMtx.mtx);
    CEffectDrawNode* c;
    CEffectDrawGroup* n;
    for (n = sEffectDrawList; n != nullptr; n = n->mNext) {
        for (c = n->mNodes; c != nullptr; c = c->mNext) {
            c->mObj->renderBase();
        }
    }
}

// Draws the groups that hold screen effects in the orthographic view, then goes back to the
// perspective one.
void EffectRoot::renderInScene() {
    if (!this->mFlags.mReady) return;
    if (sEffectDrawList == nullptr) return;
    EffRender_SetupGX();
    DbgPushOrtho(this->mOrthoMtx.mtx);
    CEffectDrawNode* c;
    CEffectDrawGroup* n;
    for (n = sEffectDrawList; n != nullptr; n = n->mNext) {
        if (n->mScreenCount == 0) continue;
        for (c = n->mNodes; c != nullptr; c = c->mNext) {
            c->mObj->renderInScene();
        }
    }
    DbgPushPerspective(this->mProjMtx.mtx);
}

// Draws the effects that draw the view again (TYPE_VIEW_ kinds and the like) in the orthographic view,
// then goes back to the perspective one.
void EffectRoot::renderViewEffects() {
    if (!this->mFlags.mReady) return;
    if (sEffectDrawList == nullptr) return;
    EffRender_SetupGX();
    DbgPushOrtho(this->mOrthoMtx.mtx);
    CEffectDrawNode* c;
    CEffectDrawGroup* n;
    for (n = sEffectDrawList; n != nullptr; n = n->mNext) {
        for (c = n->mNodes; c != nullptr; c = c->mNext) {
            c->mObj->renderViewEffects();
        }
    }
    DbgPushPerspective(this->mProjMtx.mtx);
}

// The same for the screen effects that go over everything.
void EffectRoot::renderOnTop() {
    if (!this->mFlags.mReady) return;
    if (sEffectDrawList == nullptr) return;
    EffRender_SetupGX();
    DbgPushOrtho(this->mOrthoMtx.mtx);
    CEffectDrawNode* c;
    CEffectDrawGroup* n;
    for (n = sEffectDrawList; n != nullptr; n = n->mNext) {
        if (n->mScreenCount == 0) continue;
        for (c = n->mNodes; c != nullptr; c = c->mNext) {
            c->mObj->renderOnTop();
        }
    }
    DbgPushPerspective(this->mProjMtx.mtx);
}

void EffectRoot::onRenderEnd() { EffCtl_OnRenderEnd(); }

// name-guess
const GXColor sEffectAmbientColor = { 0x60, 0x60, 0x60, 0xff };

// The GX state all effect render passes start from.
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
    SchedTex_ClearCache();
}

// Ends the frame: empties the draw list and sets the alpha compare back.
void EffectRoot::endFrame() {
    EffDrawList_Reset();
    this->mFlags.mReady = 0;
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_GREATER, 0);
}

// Unbinds the scene: frees the lists, the resources and the effect heap.
void EffectRoot::teardown() {
    if (this->mFlags.mHasScene) {
        EffDrawList_Free();
        SchedList_TeardownAll(0);
        SchedRes_ReleaseEntries(nullptr);
        EffCtl_OnTeardown();
        this->mFlags.mHasScene = 0;
        mtl::MemManager::erase(this->allocHandle);
        this->allocHandle = 0xFFFFFFFF;
    }
}

// Loads a resource file; 0 while the effect system is off.
s32 EffectRoot::loadRes(SchedResData* res) {
    if (this->mFlags.mEnabled) {
        return SchedRes_FindOrClaim(res);
    }
    return 0;
}

s32 EffectRoot::releaseRes(SchedResData* res) {
    if (this->mFlags.mEnabled) {
        return SchedRes_ReleaseEntries(res);
    }
    return 0;
}

// Starts effect `index` of a resource file. Null when no scene is bound or the entry has no data.
CSchedule* EffectRoot::addSchedReq(SchedResData* res, CScn* scene, u32 index, u32 autoDelete, u32 mainList) {
    if (!this->mFlags.mHasScene && !this->mFlags.mAlternate) return nullptr;
    CResEntry* entry;
    ScheduleEntry* entries;
    if (SchedRes_FindEntryValue(&entry, &entries, res, index) == 0) return nullptr;
    if (entries->mOffset == 0) return nullptr;
    return SchedList_RouteAddReq(entries, entries->mOffset ? (u8*)entries + entries->mOffset : nullptr, entry, autoDelete, mainList, scene);
}

void EffectRoot::resetSchedules() { SchedList_ResetBoth(); }
