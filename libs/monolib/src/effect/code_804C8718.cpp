// Auto-scaffolded catalog TU for monolib/src/effect/code_804C8718
// Replace stubs with high-level C/C++ during decomp.

#include "monolib/scn/CScn.hpp"
#include <harness_catalog.h>
#include "monolib/scn/code_804BD8E8.hpp"

#include <revolution/GX.h>
#include <revolution/os/OSFastCast.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/effect/CERand.hpp"

void SchedList_StepBoth(f32);
#include "monolib/effect/code_804CC2B8.hpp"
#include <revolution/MTX.h>
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

extern "C" void sinit_804CC2B4(void) {}

// ---------------------------------------------------------------------------
// Effect-manager singleton (gEffectSystem) partial layout. The retail class
// is anonymous (plain C free functions), so unknown fields keep field_0xNN
// names. Only fields touched by the targets below are declared.
// ---------------------------------------------------------------------------

#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/core/CSchedule.hpp"

// EffectRoot (the gEffectSystem singleton) lives in monolib/effect/EffectRoot.hpp.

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

// Object returned by CScn::findCamera: view matrix at +0xcc, depth scale at +0x1f0.
struct SceneViewObj {
    u8 pad_0x00[0xcc];
    Mtx field_0xcc;         // 0xcc view matrix
    u8 pad_0xfc[0x10c - 0xfc];
    f32 field_0x10c[2];     // 0x10c projection-center xy
    f32 field_0x114[2];     // 0x114 projection z reference
    u8 pad_0x11c[0x1f0 - 0x11c];
    f32 field_0x1f0;        // 0x1f0 depth scale
};

// Init blob (the `data` parameter of CEffectObj::Obj_Construct): two u16
// offsets into the resource base select the offset tables read for the entry
// pointers at 0xdc.
struct EffInitBlob {
    s16 field_0x00;          // 0x00
    s16 field_0x02;          // 0x02
    u16 field_0x04;          // 0x04
    u16 field_0x06;          // 0x06
    u8 field_0x08;           // 0x08 (2 flag bits -> flags1 bits 8-9)
    u8 pad_0x09[0x0d - 0x09];
    u8 field_0x0d;           // 0x0d
    u8 field_0x0e;           // 0x0e (bit -> flags1 bit 7)
    u8 field_0x0f;           // 0x0f (bit -> flags1 bit 6)
    u16 field_0x10;          // 0x10
    u16 field_0x12;          // 0x12
};

// u16 offset table read through the resolved p04/p06 pointers.
struct EffOffList {
    u16 field_0x00;          // 0x00
    u16 field_0x02;          // 0x02
    u16 field_0x04;          // 0x04
    u16 field_0x06;          // 0x06
    u16 field_0x08;          // 0x08
    u16 field_0x0a;          // 0x0a
    u16 field_0x0c;          // 0x0c
    u16 field_0x0e;          // 0x0e
    u16 field_0x10;          // 0x10
    u16 field_0x12;          // 0x12
    u16 field_0x14;          // 0x14
};
// Cross-TU imports for the targets below (the shared headers are read-only
// in this session, so the declarations live here next to the existing block).
extern "C" {




void DbgCopyCamProj(void* obj, void* arg);
void getProjMatrix(void* obj, int flag, f32 w, f32 h);


void cerandRandDir(ml::CVec3* out, const ml::CVec3* a, const ml::CVec3* b, double radius);
void cerandRandBox(ml::CVec3* out, const ml::CVec3* a, const ml::CVec3* b, double radius);
void cerandRandCylinder(ml::CVec3* out, const ml::CVec3* a, const ml::CVec3* b, double radius);
void cerandRandArc(ml::CVec3* out, const ml::CVec3* a, const ml::CVec3* b);
}
void resolveEffectFog(void);
u32 SchedFx_CountActive(void);
void SchedRes_ReinitTables(void);
void SchedRes_ClearBuf60(void);
u32 SchedList_TallyBoth(void);
void SchedList_FindBoth(CScn* scene);

struct CScnRootEnv;
extern CScnRootEnv* sActiveSceneRoot;
extern bool sSceneIsActiveRoot; // scene-is-active-root flag (bool store: cntlzw/srwi)
extern const GXColor sEffectAmbientColor;

// u16 -> float.
inline f32 u16ToF_b0c8(u16 v) {
    return (f32)v;
}

// Signed value -> float.
inline f32 s32ToF_b0b0(u32 v) {
    return (f32)(s32)v;
}

// Cross-TU imports + in-TU C-linkage declarations (retail symbol names -
// extern "C" keeps the unmangled reloc names; the definitions further down
// inherit this linkage so their symbols match the retail names).
// __dt__804DF744 is a C++ free function (mangled __Fv); see the declaration
// below the C-linkage block.
void __dt__804DF744();

// ScheduleList.cpp (C++ linkage).
void __ct__804E4B64(int arg);
void __ct__804E4F9C();

extern "C" {



void EffCtl_EmptyStub84(void* scene);

// (memberized: EffFxInitNodeHead -> EffectInit::EffFxInitNodeHead; declaration moved into class EffectInit)
void DbgPushPerspective(void* mtx);
void DbgPushOrtho(void* mtx);
void EffRender_PassFirst(EffectRoot* root);
void EffRender_PassSecond(EffectRoot* root);
// (memberized: EffFxReleaseNodeChain -> EffectNode::EffFxReleaseNodeChain; declaration moved into class EffectNode)
void CEBuildSinCos(void);


extern EffectListNode* sSchedElemArray;
// Only the two mixed float/double expressions below still need the named pool
// slots; writing a float literal there makes MWCC emit an extra 0.0/1.0 double.

int CERot_RemapIndex(int val);
// (memberized: EffFxStoreNodeParams -> EffectStruct::EffFxStoreNodeParams; declaration moved into class EffectStruct)

// Scene-list iteration helpers (defined in code_804CC2B8.cpp).
// (memberized: EffFxSceneTickDispatch -> EffectScene::EffFxSceneTickDispatch; declaration moved into class EffectScene)
// (memberized: EffFxStepNextNode -> EffectNode::EffFxStepNextNode; declaration moved into class EffectNode)
// (memberized: EffFxFetchHeadNode -> EffectNode::EffFxFetchHeadNode; declaration moved into class EffectNode)
// (memberized: EffFxProcessNodeChain -> EffectNode::EffFxProcessNodeChain; declaration moved into class EffectNode)
// (memberized: EffFxAppendChainNode -> EffectNode::EffFxAppendChainNode; declaration moved into class EffectNode)
// (memberized: EffFxSetupSceneXforms -> EffectScene::EffFxSetupSceneXforms; declaration moved into class EffectScene)

// Scene/resource helpers (defined in code_804BD8E8.cpp).

void EffObj_EmitUpdate(CEffectObj* obj, EffectNode* node, const Mtx* m1,
                   const Mtx* m2, const ml::CMat34* m3, const ml::CMat34* m4);

// Emission packet built by EffObj_EmitUpdate and passed to EffFxSetupSceneXforms as a
// SrcMtx (first 0x54 bytes: three vectors + one matrix); the trailing matrix
// is copied along but not part of SrcMtx.
struct EmitData {
    ml::CVec3 va;            // 0x00
    ml::CVec3 vb;            // 0x0c
    ml::CVec3 d;             // 0x18
    ml::CMat34 m3;           // 0x24
    ml::CMat34 m4;           // 0x54
};
}
void EffRender_SetupGX(void);
void EffRender_PassBase(CEffectObj* obj);
void EffRender_PassFlag5(CEffectObj* obj);
void func_804D401C(EffectNode* a, f32 f);
void EffCtl_EmptyStub8C(void);
void SchedRes_ClearLiveCount(void);
u32 SchedFx_CountTotal(void);
u32 SchedRes_AllocEntries(u32 p, u32 size);
CEffectObj* SchedFx_FetchByHandle(s16 handle);
void SchedList_TeardownAll(u32 x);
u32 SchedList_RouteAddReq(u32 p0, u32 p1, u32 p2, u32 p3, u32 p4, u32 p5);

// Defined in CETrail.cpp with C++ linkage.
void Trail_SnapFog(CScnRootEnv* scene);

// name-guess: effect memory-region name; array length matches the retail slot.
static __declspec(align(8)) const char sEffectHeapName[0x20] = "CEffectHeap";

// EffSys_AdvanceChain: advance the per-effect node chain head (0x24) using the
// accumulated frame fraction at 0x14.
void EffSys_AdvanceChain(CEffectObj* obj) {
    func_804D401C(&obj->mNodeHead, obj->mFrameDelta);
}

// EffSys_InitRoot: effect-object initializer, run over every pool element.
// Clear the entry pointers (0xdc..0x11c), set the per-effect defaults (spawn
// timer, -1 pool slot / parent pair, rotation order 4), then chain-init the
// node head at 0x24 via tail call.
void EffSys_InitRoot(CEffectObj* obj) {
    f32 f = 0.0f;
    u32 zero = 0;
    s16 neg = -1;
    u32 four = 4;
    obj->mRangeTable = NULL;
    obj->mExtraData = NULL;
    obj->mAnimAData = NULL;
    obj->mAnimAExt = NULL;
    obj->mAnimBData = NULL;
    obj->mSpawnData = NULL;
    obj->mToneTable = NULL;
    obj->mSplineData = NULL;
    obj->mScalarData = NULL;
    obj->mSampleData = NULL;
    obj->mSlotsData = NULL;
    obj->mQuadData = NULL;
    obj->mPosDirData = NULL;
    obj->mRandVecData = NULL;
    obj->mColorData = NULL;
    obj->mScaleData = NULL;
    obj->flags1 = zero;
    obj->mStartFrame = zero;
    obj->mEndFrame = zero;
    obj->mSpawnTimer = f;
    obj->mPoolSlot = neg;
    obj->mField20 = neg;
    obj->mPriority = zero;
    obj->mRotOrder = four;
    ((EffectInit*)&obj->mNodeHead)->EffFxInitNodeHead();
}

// EffRoot_InitDefaults: effect-object release. Releases the node chain head
// (0x24), clears the entry pointers (0xdc..0x11c), then resets the per-effect
// defaults (time 1.0, spawn timer 0, -1 pool slot / parent pair, cleared
// priority byte).
void EffRoot_InitDefaults(CEffectObj* obj) {
    obj->mNodeHead.EffFxReleaseNodeChain();
    obj->mRangeTable = NULL;
    obj->mExtraData = NULL;
    obj->mAnimAData = NULL;
    obj->mAnimAExt = NULL;
    obj->mAnimBData = NULL;
    obj->mSpawnData = NULL;
    obj->mToneTable = NULL;
    obj->mSplineData = NULL;
    obj->mScalarData = NULL;
    obj->mSampleData = NULL;
    obj->mSlotsData = NULL;
    obj->mQuadData = NULL;
    obj->mPosDirData = NULL;
    obj->mRandVecData = NULL;
    obj->mColorData = NULL;
    obj->mScaleData = NULL;
    obj->flags1 = 0;
    obj->mTime = 1.0f;
    obj->mStartFrame = 0;
    obj->mEndFrame = 0;
    obj->mSpawnTimer = 0.0f;
    obj->mPoolSlot = -1;
    obj->mField20 = -1;
    obj->mPriority = 0;
}

// EffRender_PassNoHide: bind-linked render pass. Requires both links, bits 5 and 10
// of flags1 clear and bit 11 set; skips the render when bit 7 is set on
// either the effect or its owning schedule.
void CEffectObj::EffRender_PassNoHide() {
    if (lytBindCanResolveTarget(&this->mLink0) == 0) return;
    if (lytBindCanResolveTarget(&this->mLink1) == 0) return;
    u16 flags = this->flags1;
    if (this->mObjFlags.mBit10) return;
    if (this->mObjFlags.mTypeSet) return;
    if (!this->mObjFlags.mEmitType) return;
    u32 hide = this->mObjFlags.mBlob0E || this->mSchedule->field_0x00.b7;
    if (hide != 0) return;
    EffFxRenderDispatch((EffectInit*)&this->mNodeHead, this->mSchedule->field_0x0c);
}

// EffRender_PassHideSet: mirror of EffRender_PassNoHide - render only when the bit-7 hide
// flag is clear on both the effect and its owning schedule.
void CEffectObj::EffRender_PassHideSet() {
    if (lytBindCanResolveTarget(&this->mLink0) == 0) return;
    if (lytBindCanResolveTarget(&this->mLink1) == 0) return;
    u16 flags = this->flags1;
    if (this->mObjFlags.mBit10) return;
    if (this->mObjFlags.mTypeSet) return;
    if (!this->mObjFlags.mEmitType) return;
    u32 hide = this->mObjFlags.mBlob0E || this->mSchedule->field_0x00.b7;
    if (hide == 0) return;
    EffFxRenderDispatch((EffectInit*)&this->mNodeHead, this->mSchedule->field_0x0c);
}

s32 EffObj_GetPriority(CEffectObj* obj) {
    // Direct-priority path: return the signed priority byte unchanged.
    if (obj->mObjFlags.mEmitType) {
        return obj->mPriority;
    }

    Vec pos;
    pos.x = obj->mAnimA.mVecScale.x;
    pos.y = obj->mAnimA.mVecScale.y;
    pos.z = obj->mAnimA.mVecScale.z;

    // Chained identity-matrix test over all 12 elements: flag k is only
    // computed when flag k-1 passed; all eleven flags stay live in registers.
    // Declaration order controls MWCC's flag->register assignment (alloc is
    // in declaration order over [r0, r29, r30, r12..r5]); c11 leads so the
    // chain lands in the retail registers.
    s32 c11 = 0;
    s32 c1 = 0;
    s32 c2 = 0;
    s32 c3 = 0;
    s32 c4 = 0;
    s32 c5 = 0;
    s32 c6 = 0;
    s32 c7 = 0;
    s32 c8 = 0;
    s32 c9 = 0;
    s32 c10 = 0;

    c1 = ml::epsilon >= __fabs(obj->mLink0.mMtx.m[0][0] - ml::CMat34::identity.m[0][0]) &&
         ml::epsilon >= __fabs(obj->mLink0.mMtx.m[0][1] - ml::CMat34::identity.m[0][1]);
    if (c1 && ml::epsilon >= __fabs(obj->mLink0.mMtx.m[0][2] - ml::CMat34::identity.m[0][2])) c2 = 1;
    if (c2 && ml::epsilon >= __fabs(obj->mLink0.mMtx.m[0][3] - ml::CMat34::identity.m[0][3])) c3 = 1;
    if (c3 && ml::epsilon >= __fabs(obj->mLink0.mMtx.m[1][0] - ml::CMat34::identity.m[1][0])) c4 = 1;
    if (c4 && ml::epsilon >= __fabs(obj->mLink0.mMtx.m[1][1] - ml::CMat34::identity.m[1][1])) c5 = 1;
    if (c5 && ml::epsilon >= __fabs(obj->mLink0.mMtx.m[1][2] - ml::CMat34::identity.m[1][2])) c6 = 1;
    if (c6 && ml::epsilon >= __fabs(obj->mLink0.mMtx.m[1][3] - ml::CMat34::identity.m[1][3])) c7 = 1;
    if (c7 && ml::epsilon >= __fabs(obj->mLink0.mMtx.m[2][0] - ml::CMat34::identity.m[2][0])) c8 = 1;
    if (c8 && ml::epsilon >= __fabs(obj->mLink0.mMtx.m[2][1] - ml::CMat34::identity.m[2][1])) c9 = 1;
    if (c9 && ml::epsilon >= __fabs(obj->mLink0.mMtx.m[2][2] - ml::CMat34::identity.m[2][2])) c10 = 1;
    if (c10 && ml::epsilon >= __fabs(obj->mLink0.mMtx.m[2][3] - ml::CMat34::identity.m[2][3])) c11 = 1;

    if (c11 == 0) {
        // Non-identity rotation: transform the world position by the object matrix.
        ml::CVec3 out;
        PSMTXMultVec(obj->mLink0.mMtx.mtx, &pos, (Vec*)&out);
        pos = *(Vec*)&out;
    }

    // Project through the bound scene's view matrix.
    SceneViewObj* view = (SceneViewObj*)obj->mSchedule->field_0x10->findCamera(-1);
    ml::CVec3 out2;
    PSMTXMultVec(view->field_0xcc, &pos, (Vec*)&out2);
    pos = *(Vec*)&out2;

    SceneViewObj* view2 = (SceneViewObj*)obj->mSchedule->field_0x10->findCamera(-1);
    // Depth = projected z + priority byte scaled by the scene depth scale.
    f32 depth = s32ToF_b0b0((u32)(s32)obj->mPriority) * view2->field_0x1f0 + pos.z;
    return (s32)depth;
}

void* EffSys_GetConstBase(void){ return (void*)0x2FDA00; }

// EffSys_Startup: effect-system init. Reserves four schedule pools at the given
// arena base (each setup helper returns its input pointer for chaining), arms
// the GQR fast-cast registers, builds the sin/cos table, seeds the CE random
// generator, marks the 0x8800 flags, then creates the effect memory region.
extern "C" void EffSys_Startup(EffectRoot* root, u32 memAlloc, u32 size2) {
    u32 p = memAlloc;
    p = SchedRes_AllocEntries(p, 0x80);
    p = SchedItem_AllocPool(p, 0x200);
    p = SchedFx_AllocPool(p, 0x200);
    p = (u32)SchedNode_AllocPool(p, 0xc80);
    OSInitFastCast();
    CEBuildSinCos();
    CERand::init();
    root->mFlags.mEnabled = 1;
    root->mFlags.mBit11 = 1;
    root->allocHandle =
        mtl::MemManager::create(mtl::MemManager::getHandleMEM1(), 0x60000,
                                sEffectHeapName);
}

// EffSys_InitScene: when the 0x8000 flag is set, fold clz(arg) into flag bit 10,
// set bit 13, then (re)initialize the schedule lists and scene snapshot.
extern "C" void EffSys_InitScene(EffectRoot* root, CScnRootEnv* scene, u32 arg) {
    if (root->mFlags.mEnabled) {
        root->mFlags.mDirty = 1;
        root->mFlags.mNoScene = (arg == 0);
        SchedRes_AllocElemTables(SchedFx_CountTotal());
        __ct__804E4B64(0);
        SchedRes_ReleaseEntries(0);
        Trail_SnapFog(scene);
        EffCtl_EmptyStub84(scene);
    }
}

// When bit 12 or bit 11 of the u16 flag is set, run the shared randomizer
// execute (CERand::execute) and the anim driver with the incoming float.
extern "C" void EffSys_DriveRandom(u16* flags, f32 f1) {
    u16 flag = *flags;
    if (((flag >> 13) & 1) != 0 || ((flag >> 12) & 1) != 0) {
        CERand::execute(f1);
        SchedList_StepBoth(f1);
    }
}

// EffSys_StepSchedules: per-frame hook on the effect singleton (callers pass it in
// r3; the body ignores it) - advance the two global schedule lists, then restore
// the fog state (retail: two bare bl's in a 16-byte frame).
void Trail_RestoreFog(void);
void SchedList_AdvanceBoth(void);
void EffSys_StepSchedules(void*) {
    SchedList_AdvanceBoth();
    Trail_RestoreFog();
}

// func_804CBB84: on the 0x800 flag (with 0x2000 or 0x1000 also set), rebind
// the active scene: hand it to both schedule lists, refresh the fog-enable
// byte from the current scene pointer, refresh the ortho projection (0x48)
// from the render mode, and set the 0x4000 flag. Always ends with the
// fog-state refresh.
extern "C" void func_804CBB84(EffectRoot* self, void* scene) {
    if (self->mFlags.mBit11) {
        if (self->mFlags.mDirty || self->mFlags.mResBank) {
            u32 a = SchedList_TallyBoth();
            u32 b = SchedFx_CountActive();
            if (a != 0 && b != 0) {
                SchedRes_ReinitTables();
                SchedList_FindBoth((CScn*)scene);
                sSceneIsActiveRoot = (scene == sActiveSceneRoot);
                DbgCopyCamProj(self->mProjMtx, scene);
                f32 h = u16ToF_b0c8(CDeviceVI::getRenderModeObj()->efbHeight);
                f32 w = u16ToF_b0c8(CDeviceVI::getRenderModeObj()->fbWidth);
                getProjMatrix(self->mOrthoMtx, 1, w, h);
                self->mFlags.mReady = 1;
            }
            resolveEffectFog();
        }
    }
}

// EffRender_PassFirst: first render pass. When the 0x4000 flag is set and the
// registered-effect list exists, refresh the projection from the 0x08 matrix,
// then run EffRender_PassBase over every registered effect.
void EffRender_PassFirst(EffectRoot* root) {
    if (!root->mFlags.mReady) return;
    if (sSchedElemArray == 0) return;
    EffRender_SetupGX();
    DbgPushPerspective(root->mProjMtx);
    EffectListNode* c;
    EffectListNode* n;
    for (n = sSchedElemArray; n != 0; n = n->next) {
        for (c = n->field_0x04; c != 0; c = c->next) {
            EffRender_PassBase(c->obj);
        }
    }
}

// EffRender_PassBase: bind-linked render pass. Runs only when both CLytBind links
// resolve and flags1 has bits 5, 10 and 11 all clear. Kept outlined
// (): retail calls it via bl (different original TU), but
// -ipa file would inline this same-cpp body into EffRender_PassFirst.
void EffRender_PassBase(CEffectObj* obj) {
    if (lytBindCanResolveTarget(&obj->mLink0) == 0) return;
    if (lytBindCanResolveTarget(&obj->mLink1) == 0) return;
    u16 flags = obj->flags1;
    if (obj->mObjFlags.mBit10) return;
    if (obj->mObjFlags.mTypeSet) return;
    if (obj->mObjFlags.mEmitType) return;
    EffFxRenderDispatch((EffectInit*)&obj->mNodeHead, obj->mSchedule->field_0x0c);
}

// EffRender_PassFilteredA: render pass over the registered effect list. Mirrors
// EffRender_PassSecond but skips outer nodes whose 0x10 child flag is clear and runs
// the bit-7-hide render path (EffRender_PassNoHide) per inner node.
extern "C" void EffRender_PassFilteredA(EffectRoot* root) {
    if (!root->mFlags.mReady) return;
    if (sSchedElemArray == 0) return;
    EffRender_SetupGX();
    DbgPushOrtho(root->mOrthoMtx);
    EffectListNode* c;
    EffectListNode* n;
    for (n = sSchedElemArray; n != 0; n = n->next) {
        if (n->field_0x10 == 0) continue;
        for (c = n->field_0x04; c != 0; c = c->next) {
            (c->obj)->EffRender_PassNoHide();
        }
    }
    DbgPushPerspective(root->mProjMtx);
}

// EffRender_PassSecond: second render pass (EffRender_PassFlag5 over the registered list),
// with the projection refreshes in the opposite order (perspective at 0x48
// first, orthographic at 0x08 last).
void EffRender_PassSecond(EffectRoot* root) {
    if (!root->mFlags.mReady) return;
    if (sSchedElemArray == 0) return;
    EffRender_SetupGX();
    DbgPushOrtho(root->mOrthoMtx);
    EffectListNode* c;
    EffectListNode* n;
    for (n = sSchedElemArray; n != 0; n = n->next) {
        for (c = n->field_0x04; c != 0; c = c->next) {
            EffRender_PassFlag5(c->obj);
        }
    }
    DbgPushPerspective(root->mProjMtx);
}

// EffRender_PassFlag5: bind-linked render pass. Runs when both links resolve and
// flags1 has bit 5 set and bit 10 clear. Kept outlined ()
// like EffRender_PassBase - retail calls it via bl.
void EffRender_PassFlag5(CEffectObj* obj) {
    if (lytBindCanResolveTarget(&obj->mLink0) == 0) return;
    if (lytBindCanResolveTarget(&obj->mLink1) == 0) return;
    u16 flags = obj->flags1;
    if (obj->mObjFlags.mBit10) return;
    if (!obj->mObjFlags.mTypeSet) return;
    EffFxRenderDispatch((EffectInit*)&obj->mNodeHead, obj->mSchedule->field_0x0c);
}

// EffRender_PassFilteredB: render pass twin of EffRender_PassFilteredA, running the other hide
// path (EffRender_PassHideSet) per inner node over the same filtered list.
extern "C" void EffRender_PassFilteredB(EffectRoot* root) {
    if (!root->mFlags.mReady) return;
    if (sSchedElemArray == 0) return;
    EffRender_SetupGX();
    DbgPushOrtho(root->mOrthoMtx);
    EffectListNode* c;
    EffectListNode* n;
    for (n = sSchedElemArray; n != 0; n = n->next) {
        if (n->field_0x10 == 0) continue;
        for (c = n->field_0x04; c != 0; c = c->next) {
            (c->obj)->EffRender_PassHideSet();
        }
    }
    DbgPushPerspective(root->mProjMtx);
}

void EffCtl_EmptyStub88();
extern "C" void EffSys_Thunk8688(void) { EffCtl_EmptyStub88(); }

// EffRender_SetupGX: set up the GX vertex formats, TEV stage 1, channel/alpha
// state and ambient color used by the effect render passes. noinline keeps
// callers emitting a real bl (retail calls it) instead of inlining.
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
extern "C" void EffSys_ResetAlpha(EffectRoot* root) {
    SchedRes_ClearLiveCount();
    root->mFlags.mReady = 0;
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_GREATER, 0);
}

// EffSys_Teardown: tear down the schedule lists and mem region when the 0x2000
// flag is set, then mark the alloc handle invalid.
extern "C" void EffSys_Teardown(EffectRoot* root) {
    if (root->mFlags.mDirty) {
        __dt__804DF744();
        SchedList_TeardownAll(0);
        SchedRes_ReleaseEntries(0);
        EffCtl_EmptyStub8C();
        root->mFlags.mDirty = 0;
        mtl::MemManager::erase(root->allocHandle);
        root->allocHandle = 0xFFFFFFFF;
    }
}

// EffSched_LookupA/804CC1D8: when the 0x8000 (bit 15) schedule flag is set,
// forward the key to the matching schedule-list lookup and tail-return its
// result; otherwise 0. The retail halfword is read once (lhz) and the flag
// extracted with rlwinm. r0,r0,17,31,31 ((flags0 >> 15) & 1).
extern "C" u32 EffSched_LookupA(EffectRoot* root, u32 key) {
    if (root->mFlags.mEnabled) {
        return SchedRes_FindOrClaim(key);
    }
    return 0;
}

extern "C" u32 EffSched_LookupB(EffectRoot* root, u32 key) {
    if (root->mFlags.mEnabled) {
        return SchedRes_ReleaseEntries(key);
    }
    return 0;
}

// EffRoot_AddSchedReq: add a schedule request. When either the 0x2000 or 0x1000
// flag is set, resolve an entry range via SchedRes_FindEntryValue and forward it to the
// schedule lists; returns 0 when no flag is set or the entry carries no data.
extern "C" u32 EffRoot_AddSchedReq(EffectRoot* self, u32 a, u32 b, u32 c, u32 d, u32 e) {
    if (!self->mFlags.mDirty && !self->mFlags.mResBank) return 0;
    CResEntry* res;
    u32 value;
    if (SchedRes_FindEntryValue(&res, &value, a, c) == 0) return 0;
    CScheduleEntryData* entry = (CScheduleEntryData*)value;
    u16 off = entry->mOffset;
    u32 end = off ? (u32)entry + off : 0;
    if (off == 0) return 0;
    return SchedList_RouteAddReq(value, end, (u32)res, d, e, b);
}

extern "C" void EffSys_Init4F9C(void) { __ct__804E4F9C(); }

// --- hard-symbol stubs (scaffold_hard_symbols) ---

// CEffectObj::Obj_Construct: effect-object constructor. Resolves the u16
// offset tables selected by `data` against `base` into the entry pointers at
// 0xdc, binds the six embedded anim records (0x11c/0x14c/0x17c/0x194/0x1c4/
// 0x204), builds flags1 from the data byte fields plus the sign of `parent`,
// then wires the two scene links and the node head. Returns 1 on success, 0
// when the data is empty.
s32 CEffectObj::Obj_Construct(u8* base, const EffInitBlob* data, CSchedule* sched, s32 parent, u8 timerSlot) {
    if (data->field_0x04 == 0) return 0;
    if (data->field_0x06 == 0) return 0;
    const EffOffList* l04 = data->field_0x04 ? (const EffOffList*)(base + data->field_0x04) : 0;
    const EffOffList* l06 = data->field_0x06 ? (const EffOffList*)(base + data->field_0x06) : 0;

    u32 zero = 0;
    this->flags1 = (u16)zero;
    u16 f12 = data->field_0x12;
    u32 two = 2;
    u16 w = l06->field_0x14;
    u32 four = 4;
    f32 fA0 = 0.0f;
    f32 fA4 = 1.0f;
    s16 s0 = data->field_0x00;
    s16 s2 = data->field_0x02;
    u8 bD = data->field_0x0d;

    this->mType = w;
    this->mBlendMode = two;
    this->mTime = fA4;
    this->mFrameDelta = fA0;
    this->mStartFrame = s0;
    this->mEndFrame = s2;
    this->mSpawnTimer = fA0;
    this->mField20 = parent;
    this->mPriority = bD;
    this->mTimerSlot = timerSlot;
    this->mSchedule = sched;
    this->mRotOrder = four;
    this->mTexWrap0 = zero;
    this->mTexWrap1 = zero;
    this->mRangeTable = f12 ? (EffRangeTable*)(base + f12) : 0;
    this->mExtraData = data->field_0x10 ? base + data->field_0x10 : 0;

    this->mAnimAData = l04->field_0x00 ? base + l04->field_0x00 : 0;
    this->mAnimBData = l04->field_0x02 ? base + l04->field_0x02 : 0;
    this->mSpawnData = l04->field_0x04 ? base + l04->field_0x04 : 0;
    this->mToneTable = l06->field_0x00 ? (ToneTable*)(base + l06->field_0x00) : 0;
    this->mSplineData = l06->field_0x02 ? base + l06->field_0x02 : 0;
    this->mScalarData = l06->field_0x04 ? base + l06->field_0x04 : 0;
    this->mSampleData = l06->field_0x06 ? base + l06->field_0x06 : 0;
    this->mSlotsData = l06->field_0x0a ? base + l06->field_0x0a : 0;
    this->mPosDirData = l06->field_0x0c ? base + l06->field_0x0c : 0;
    this->mRandVecData = l06->field_0x0e ? base + l06->field_0x0e : 0;
    this->mColorData = l06->field_0x10 ? base + l06->field_0x10 : 0;
    this->mScaleData = l06->field_0x12 ? base + l06->field_0x12 : 0;

    u8* animA = this->mAnimAData;
    if (animA != 0) {
        u16 off = *(const u16*)(animA - 0xa);
        this->mAnimAExt = off ? base + off : 0;
    }
    u8* slots = this->mSlotsData;
    if (slots != 0) {
        u16 off = *(const u16*)(slots - 0x4);
        this->mQuadData = off ? base + off : 0;
    }

    this->mAnimA.InitVec28(this->mAnimAData);
    this->mAnimB.InitVec28B(this->mAnimBData);
    this->mSpawn.RerollSlots(this->mSpawnData);
    this->mRandVec.InitRand3Ch(this->mRandVecData);
    this->mPosDir.InitPosDir(this->mPosDirData, 0);
    this->mColor.InitColor10(this->mColorData);

    // Pack flags1: 0xC000 base plus sign/type/select bits from the blob via
    // rlwimi inserts (operand order mirrors retail).
    this->mObjFlags.mAlive = 1;
    this->mObjFlags.mActive = 1;
    this->mObjFlags.mSigned = (parent >= 0);
    this->mObjFlags.mSelect = data->field_0x08;
    this->mObjFlags.mBlob0E = data->field_0x0e;
    this->mObjFlags.mBlob0F = data->field_0x0f;
    s32 type = this->mType;
    if (type == 0xc || type == 4 || type == 5 || type == 6 || type == 7) {
        this->mObjFlags.mTypeSet = 1;
    } else {
        this->mObjFlags.mTypeSet = 0;
    }

    u8* animA2 = this->mAnimAData;
    if (animA2 != 0) {
        u32 v = animA2 ? animA2[-0x10] : 0;
        s32 b = (s32)v >= 0x10 && (s32)v <= 0x14;
        this->mObjFlags.mEmitType = b;
    }

    if (this->mType == 8) {
        this->mObjFlags.mSelect = 3;
    }

    lytBindSetupForPane(&this->mLink0, sched,
                  this->mAnimAData ? this->mAnimAData[-0x10] : 0,
                  this->mAnimAData ? this->mAnimAData - 8 : 0,
                  this->mType == 0xe);
    lytBindSetupForPane(&this->mLink1, sched,
                  this->mAnimBData ? this->mAnimBData[-0x10] : 0,
                  this->mAnimBData ? this->mAnimBData - 8 : 0,
                  this->mType == 0xe);

    u8* slots2 = this->mSlotsData;
    if (slots2 != 0) {
        this->mBlendMode = slots2[-1];
    }
    if (this->mBlendMode >= 6 && this->mBlendMode <= 10) {
        this->mObjFlags.mBit10 = 1;
    }
    if (this->mType == 1) {
        this->mBlendMode = 2;
    }
    if (this->mType == 6) {
        if (this->mStartFrame > 0) this->mEndFrame = this->mStartFrame + 1;
    }
    u8* posDir = this->mPosDirData;
    if (posDir != 0) {
        this->mRotOrder = CERot_RemapIndex(posDir ? posDir[-0x1c] : 2);
    }
    u8* quad = this->mQuadData;
    if (quad != 0) {
        this->mTexWrap0 = quad ? quad[-8] : 0;
        u8* quad2 = this->mQuadData;
        if (quad2 != 0) this->mTexWrap1 = quad2[-7];
    }
    ((EffectStruct*)&this->mNodeHead)->EffFxStoreNodeParams((u32)sched, (u32)this);
    return 1;
}

// EffObj_Update: per-frame effect-object update. Refreshes the six bound
// anim records with the current lifetime value (delta), clears stale flags
// based on the field_0x08 bitmask / parent handle / lifetime, then when the
// 0x4000 flag is set runs the spawn loop: computes the remaining-duration
// count, spawns nodes via EffFxAppendChainNode, refreshes the 0x17c region and the
// per-node alpha position, advancing through EffFxStepNextNode.
// u16 -> float.
inline f32 u16ToF_b0b8(u16 v) {
    return (f32)v;
}

static inline double s32ToF64_b0b0(s32 v);
// Spawn argument built on the stack for EffFxAppendChainNode.
struct SpawnArg {
    CSchedule* scene;
    CEffectObj* obj;
    u16 type;
    u8 b0;
};

// Identity-rotation test shared by both update paths: chained element-wise
// comparison of the object matrix against ml::CMat34::identity. Declaration
// order controls MWCC's flag->register assignment (same shape as
// EffObj_GetPriority). Kept inline: retail duplicates this block textually at both
// sites.
static inline s32 EffMtxNearIdentity(CEffectObj* eo) {
    s32 c11 = 0;
    s32 c1 = 0;
    s32 c2 = 0;
    s32 c3 = 0;
    s32 c4 = 0;
    s32 c5 = 0;
    s32 c6 = 0;
    s32 c7 = 0;
    s32 c8 = 0;
    s32 c9 = 0;
    s32 c10 = 0;

    c1 = ml::epsilon >= __fabs(eo->mLink0.mMtx.m[0][0] - ml::CMat34::identity.m[0][0]) &&
         ml::epsilon >= __fabs(eo->mLink0.mMtx.m[0][1] - ml::CMat34::identity.m[0][1]);
    if (c1 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[0][2] - ml::CMat34::identity.m[0][2])) c2 = 1;
    if (c2 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[0][3] - ml::CMat34::identity.m[0][3])) c3 = 1;
    if (c3 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[1][0] - ml::CMat34::identity.m[1][0])) c4 = 1;
    if (c4 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[1][1] - ml::CMat34::identity.m[1][1])) c5 = 1;
    if (c5 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[1][2] - ml::CMat34::identity.m[1][2])) c6 = 1;
    if (c6 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[1][3] - ml::CMat34::identity.m[1][3])) c7 = 1;
    if (c7 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[2][0] - ml::CMat34::identity.m[2][0])) c8 = 1;
    if (c8 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[2][1] - ml::CMat34::identity.m[2][1])) c9 = 1;
    if (c9 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[2][2] - ml::CMat34::identity.m[2][2])) c10 = 1;
    if (c10 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[2][3] - ml::CMat34::identity.m[2][3])) c11 = 1;
    return c11;
}

// Depth interpolation against the bound scene's projection center: ratio from
// entry f0, clamped/lerped between entries f2/f4 by the projected distance.
// Inline: retail duplicates it at both spawn paths.
static inline f32 EffDepthFactor(CEffectObj* obj, Vec* pos) {
    f32 factor = 1.0f;
    if (obj->mRangeTable == 0) {
        return factor;
    }
    SceneViewObj* view = (SceneViewObj*)obj->mSchedule->field_0x10->findCamera(-1);
    ml::CVec3 diff;
    diff.x = pos->x - view->field_0x10c[0];
    diff.y = pos->y - view->field_0x10c[1];
    diff.z = pos->z - view->field_0x114[0];
    f32 mag = PSVECMag((Vec*)&diff);
    EffRangeTable* dd = obj->mRangeTable;
    f32 v0 = u16ToF_b0b8(dd->mPercent);
    f32 ratio = v0 / 100.0f;
    f32 v2 = u16ToF_b0b8(dd->mFar);
    if (v2 <= mag) {
        factor = ratio;
    } else {
        f32 v1 = u16ToF_b0b8(dd->mNear);
        if (v1 < mag) {
            factor = (1.0f - ratio) * (1.0f - (mag - v1) / (v2 - v1)) + ratio;
        }
    }
    return factor;
}

void EffObj_Update(CEffectObj* obj, f32 delta) {

    if (obj->mTime <= 1.0f) {
        obj->EffSys_RebindSceneLinks(1, 0);
    }
    obj->mFrameDelta = delta;
    if ((f32)delta <= 0.0f) {
        return;
    }

    if (obj->mObjFlags.mActive) {
        // Stale-flag sweep for the 0x4000 bit.
        if (obj->mSchedule->field_0x00.b6) {
            obj->mObjFlags.mActive = 0;
        }
        if (!obj->mObjFlags.mSigned) {
            if (obj->mEndFrame > 0) {
                // Lifetime gate: clear once field_0x12 passes into the object lifetime.
                double t = s32ToF64_b0b0(obj->mEndFrame);
                if (0.0f < t && t <= (double)obj->mTime) {
                    obj->mObjFlags.mActive = 0;
                }
            }
            if (obj->mSpawn.mFlags.mFinished) {
                if (obj->mSpawn.mSlot0E == 0) {
                    obj->mObjFlags.mActive = 0;
                }
            }
        } else {
            CEffectObj* parent = SchedFx_FetchByHandle(obj->mField20);
            if (parent != 0 && !parent->mObjFlags.mAlive) {
                obj->mObjFlags.mActive = 0;
            }
        }
    }
    if (!obj->mObjFlags.mActive) {
        if (obj->mNodeHead.field_0x0a <= 0) {
            obj->mObjFlags.mAlive = 0;
        }
    }

    if (!obj->mObjFlags.mSigned) {
        // ---- main path (bit 0x1000 clear): refresh regions, then self-spawn ----
        s32 ok;
        if (obj->mStartFrame <= 0) {
            ok = 1;
        } else if (obj->mTime - 1.0f >= s32ToF64_b0b0(obj->mStartFrame)) {
            ok = 1;
        } else {
            ok = 0;
        }
        if (ok) {
            obj->mAnimA.AdvanceVec28(obj->mAnimAData,
                          obj->mFrameDelta, obj->mSchedule);
            obj->mAnimB.AdvanceVec28B(obj->mAnimBData,
                          obj->mFrameDelta, obj->mSchedule);
            obj->mSpawn.AdvanceColor8(obj->mSpawnData,
                          obj->mFrameDelta, obj->mSchedule);
            if (obj->mRandVecData ? obj->mRandVecData[-0x1c] : 0) {
                obj->mRandVec.LerpVec24(obj->mRandVecData,
                              obj->mFrameDelta, obj->mSchedule);
            }
            if (obj->mPosDirData ? obj->mPosDirData[-0x19] : 0) {
                obj->mPosDir.AdvanceQuad(obj->mPosDirData,
                              obj->mFrameDelta, obj->mSchedule);
            }
            if (obj->mColorData ? obj->mColorData[-0x18] : 0) {
                obj->mColor.AdvanceColor10(obj->mColorData,
                              obj->mFrameDelta, obj->mSchedule);
            }
        }

        if (!obj->mObjFlags.mActive) {
            return;
        }
        if (obj->mStartFrame > 0 && s32ToF64_b0b0(obj->mStartFrame) > obj->mTime) {
            return;
        }
        if (obj->mEndFrame > 0 && s32ToF64_b0b0(obj->mEndFrame) <= obj->mTime) {
            return;
        }
        {
            // Burn-down of field_0x18; only spawn once it hits zero.
            f32 old = obj->mSpawnTimer;
            if (!(old <= 0.0f)) {
                old = old - obj->mFrameDelta;
                obj->mSpawnTimer = old;
                if (!(old <= 0.0f)) {
                    return;
                }
            }
        }
        if (obj->EffSys_RebindSceneLinks(0, 0) == 0) {
            return;
        }

        Vec pos;
        pos.x = obj->mAnimA.mVecScale.x;
        pos.y = obj->mAnimA.mVecScale.y;
        pos.z = obj->mAnimA.mVecScale.z;
        if (!EffMtxNearIdentity(obj)) {
            ml::CVec3 out;
            PSMTXMultVec(ml::CMat34::identity.mtx, &pos, (Vec*)&out);
            pos = *(Vec*)&out;
        }

        f32 factor = EffDepthFactor(obj, &pos);

        s32 count = (s32)(u16ToF_b0b8(obj->mSpawn.mSlot0C) * delta);
        u8 mode = obj->mAnimAData ? obj->mAnimAData[-0xe] : 0;
        int isB = (mode == 7);
        for (u16 i = 0; i < (u16)count; i++) {
            SpawnArg arg;
            arg.scene = obj->mSchedule;
            arg.obj = obj;
            arg.type = (u16)-1;
            arg.b0 = 0;
            obj->mNodeHead.EffFxAppendChainNode((const EffSrc3*)&arg);
            if (isB) {
                arg.b0 = 1;
                obj->mNodeHead.EffFxAppendChainNode((const EffSrc3*)&arg);
            }
        }
        obj->mSpawn.BlendFrameU16(obj->mSpawnData);
        obj->mSpawnTimer = (f32)u16ToF_b0b8(obj->mSpawn.mSlot0C);
    } else {
        // ---- alternate path (bit 0x1000 set): walk the parent effect's node chain ----
        if (!obj->mObjFlags.mActive) {
            return;
        }
        CEffectObj* parent = SchedFx_FetchByHandle(obj->mField20);
        EffectNode* node = parent->mNodeHead.EffFxFetchHeadNode();
        while (node != 0) {
            s16 idx = obj->mStartFrame;
            f32 nt = node->mTime;
            int go = 1;
            if (idx == -1) {
                go = ((node->field_0x06 >> 6) & 1);
            } else {
                if (!(node->field_0x06 & 0x8000)) {
                    go = 0;
                } else if (idx > 0 && nt < s32ToF64_b0b0(idx)) {
                    go = 0;
                } else if (obj->mEndFrame > 0 && s32ToF64_b0b0(obj->mEndFrame) > nt) {
                    go = 0;
                } else {
                    // Per-node spawn-timer slot burn-down (f32 slot mTimerSlot of the node).
                    f32* slot = &((f32*)node)[obj->mTimerSlot];
                    f32 nv = *slot;
                    if (0.0f < nv) {
                        nv = nv - obj->mFrameDelta;
                        *slot = nv;
                        if (0.0f < nv) {
                            go = 0;
                        }
                    }
                }
            }
            if (go) {
                f32 d = nt - 1.0f;
                obj->mAnimA.mField00 = d;
                obj->mAnimA.AdvanceVec28(obj->mAnimAData,
                              1.0f, obj->mSchedule);
                obj->mAnimB.mField00 = d;
                obj->mAnimB.AdvanceVec28B(obj->mAnimBData,
                              1.0f, obj->mSchedule);
                obj->mSpawn.mField00 = d;
                obj->mSpawn.AdvanceColor8(obj->mSpawnData,
                              1.0f, obj->mSchedule);
                if (obj->mRandVecData ? obj->mRandVecData[-0x1c] : 0) {
                    obj->mRandVec.mField00 = d;
                    obj->mRandVec.LerpVec24(obj->mRandVecData,
                                  1.0f, obj->mSchedule);
                }
                if (obj->mPosDirData ? obj->mPosDirData[-0x19] : 0) {
                    obj->mPosDir.mField00 = d;
                    obj->mPosDir.AdvanceQuad(obj->mPosDirData,
                                  1.0f, obj->mSchedule);
                }
                if (obj->mColorData ? obj->mColorData[-0x18] : 0) {
                    obj->mColor.mField00 = d;
                    obj->mColor.AdvanceColor10(obj->mColorData,
                                  1.0f, obj->mSchedule);
                }
                if (obj->EffSys_RebindSceneLinks(1, node) != 0) {
                    Vec pos;
                    pos.x = obj->mAnimA.mVecScale.x;
                    pos.y = obj->mAnimA.mVecScale.y;
                    pos.z = obj->mAnimA.mVecScale.z;
                    if (!EffMtxNearIdentity(obj)) {
                        ml::CVec3 out;
                        PSMTXMultVec(ml::CMat34::identity.mtx, &pos, (Vec*)&out);
                        pos = *(Vec*)&out;
                    }

                    f32 factor = EffDepthFactor(obj, &pos);

                    s32 count = (s32)(u16ToF_b0b8(obj->mSpawn.mSlot0C) * factor);
                    u8 mode = obj->mAnimAData ? obj->mAnimAData[-0xe] : 0;
                    int isB = (mode == 7);
                    for (u16 i = 0; i < (u16)count; i++) {
                        SpawnArg arg;
                        arg.scene = obj->mSchedule;
                        arg.obj = obj;
                        arg.type = (u16)node->field_0x00;
                        arg.b0 = 0;
                        obj->mNodeHead.EffFxAppendChainNode((const EffSrc3*)&arg);
                        if (isB) {
                            arg.b0 = 1;
                            obj->mNodeHead.EffFxAppendChainNode((const EffSrc3*)&arg);
                        }
                    }
                    obj->mSpawn.BlendFrameU16(obj->mSpawnData);
                    ((f32*)node)[obj->mTimerSlot] = (f32)u16ToF_b0b8(obj->mSpawn.mSlot0C);
                }
            }
            node = parent->mNodeHead.EffFxStepNextNode();
        }
    }
}
// (memberized: EffFxFetchHeadNode -> EffectNode::EffFxFetchHeadNode; declaration moved into class EffectNode)
// (memberized: EffFxSceneTickDispatch -> EffectScene::EffFxSceneTickDispatch; declaration moved into class EffectScene)

// Build one emission transform pair for the 0x64 (anchor 0x140, position
// 0x128) or 0xac (anchor 0x170, vector 0x158) matrices: negate the anchor
// column, build a matrix with CERotEulerOrder, add the (optionally scaled)
// position, then concatenate. When the bound scene's 0x800 flag is clear the
// scaled variant is just a copy of the unscaled result.
// NOTE: deliberately NOT a helper - retail duplicates this block textually at
// four sites so each instance owns distinct stack slots.
#define EFF_BUILD_PAIR(emMain, emAlt, mtxObj, anchorSrc, addSrc) \
    { \
        Vec neg; \
        ml::CMat34 anchor; \
        neg.x = -(anchorSrc).x; \
        neg.y = -(anchorSrc).y; \
        neg.z = -(anchorSrc).z; \
        CERotEulerOrder(&anchor.mtx, &neg, obj->mRotOrder); \
        (emMain) = anchor; \
        (emMain).m[0][3] += (addSrc).x; \
        (emMain).m[1][3] += (addSrc).y; \
        (emMain).m[2][3] += (addSrc).z; \
        ml::CMat34 tmp; \
        PSMTXConcat((mtxObj).mtx, (emMain).mtx, tmp.mtx); \
        (emMain) = tmp; \
        if (!obj->mSchedule->field_0x00.b11) { \
            (emAlt) = (emMain); \
        } else { \
            (emAlt) = anchor; \
            (emAlt).m[0][3] += (addSrc).x * obj->mSchedule->mScale.x; \
            (emAlt).m[1][3] += (addSrc).y * obj->mSchedule->mScale.y; \
            (emAlt).m[2][3] += (addSrc).z * obj->mSchedule->mScale.z; \
            ml::CMat34 tmp2; \
            PSMTXConcat((mtxObj).mtx, (emAlt).mtx, tmp2.mtx); \
            (emAlt) = tmp2; \
        } \
    }

// EffFrame_Update: per-frame effect-object update. When the lifetime (0x2e) is
// positive, builds the two emission transforms (negated anchor columns via
// CERotEulerOrder, position added, concatenated with the 0x64/0xac matrices;
// optionally rescaled by the bound scene's 0x34 factors) once up front and
// again per node inside the chain walk, calling EffObj_EmitUpdate and folding the
// resulting matrices back into each node.
void EffFrame_Update(CEffectObj* obj) {
    f32 cZero;
    if (obj->mNodeHead.field_0x0a <= 0) return;
    s32 ok = 0;

    ml::CMat34 em68;            // transform pair 1: main / scaled
    ml::CMat34 em98;
    ml::CMat34 emC8;            // transform pair 2
    ml::CMat34 emF8;

    if (!obj->mObjFlags.mSigned) {
        cZero = 1.0f;
        if (obj->EffSys_RebindSceneLinks(obj->mTime <= cZero, 0) != 0) {
            // Emission transform 1: negated 0x140 anchor + position 0x128,
            // concatenated with the 0x64 matrix.
            EFF_BUILD_PAIR(em98, em68, obj->mLink0.mMtx, obj->mAnimA.mVecColor, obj->mAnimA.mVecScale)
            // Emission transform 2: negated 0x170 anchor + vector 0x158 with
            // the 0xac matrix.
            EFF_BUILD_PAIR(emF8, emC8, obj->mLink1.mMtx, obj->mAnimB.mVecColor, obj->mAnimB.mVecScale)
            ok = 1;
        }
    }

    EffectNode* node = obj->mNodeHead.EffFxFetchHeadNode();
    while (node != 0) {
        if (!obj->mObjFlags.mSigned) {
            s32 ok2;
            if (node->field_0x04 >= 0) {
                // Node references another effect node by index: both must be
                // active before the emission update runs for this node.
                EffectNode* ref = SchedNode_FetchByIndex(node->field_0x04);
                if (ref == 0 || ref->field_0x00 < 0) {
                    ok2 = 0;
                } else {
                    ok2 = obj->EffSys_RebindSceneLinks(1, ref);
                }
            } else {
                ok2 = obj->EffSys_RebindSceneLinks(obj->mTime <= cZero, 0);
            }
            if (ok2) {
                // Per-node rebuild of both emission transforms (same shape as
                // the pre-loop build).
                EFF_BUILD_PAIR(em98, em68, obj->mLink0.mMtx, obj->mAnimA.mVecColor, obj->mAnimA.mVecScale)
                EFF_BUILD_PAIR(emF8, emC8, obj->mLink1.mMtx, obj->mAnimB.mVecColor, obj->mAnimB.mVecScale)
                ok = 1;
            }
        }
        if (ok != 0) {
            if (((node->field_0x06 >> 11) & 1) == 0) {
                EffObj_EmitUpdate(obj, node,
                              &em68.mtx, &emC8.mtx, &em98,
                              &emF8);
            }
            // Fold the emission transforms back into the node's two matrix
            // slots: wide (whole-matrix) copies for effect types 9-11, else
            // sparse copies of the translation column (slot A) and the 3x3
            // rotation block (slot A again).
            EffectScene* sink = (EffectScene*)node;
            u32 fl = obj->mObjFlags.mSelect;
            if (fl != 0) {
                if ((u32)(obj->mType - 9) <= 2) {
                    if ((fl & 1) != 0) sink->field_0x130 = em98;
                    if ((fl & 2) != 0) sink->field_0x160 = emF8;
                } else {
                    if ((fl & 1) != 0) {
                        sink->field_0x130.m[0][3] = em98.m[0][3];
                        sink->field_0x130.m[1][3] = em98.m[1][3];
                        sink->field_0x130.m[2][3] = em98.m[2][3];
                    }
                    if ((fl & 2) != 0) {
                        sink->field_0x130.m[0][0] = emF8.m[0][0];
                        sink->field_0x130.m[0][1] = emF8.m[0][1];
                        sink->field_0x130.m[0][2] = emF8.m[0][2];
                        sink->field_0x130.m[1][0] = emF8.m[1][0];
                        sink->field_0x130.m[1][1] = emF8.m[1][1];
                        sink->field_0x130.m[1][2] = emF8.m[1][2];
                        sink->field_0x130.m[2][0] = emF8.m[2][0];
                        sink->field_0x130.m[2][1] = emF8.m[2][1];
                        sink->field_0x130.m[2][2] = emF8.m[2][2];
                    }
                }
            }
        }
        ((EffectScene*)node)->EffFxSceneTickDispatch();
        node = obj->mNodeHead.EffFxStepNextNode();
    }
}
void EffObj_StepNode(CEffectObj* obj) {
    obj->mNodeHead.EffFxProcessNodeChain();
    obj->mTime += obj->mFrameDelta;
}
// EffObj_EmitUpdate: effect-object emission update. When the scene node index is
// valid, refreshes the six anim records with (nodeTime - 1.0), then
// emits two emission vectors (mode/scale from the anim A/B entry headers), builds a
// direction vector (either the difference of the two matrix translations or
// of the emission vectors), normalizes it, and hands the packet to
// EffFxSetupSceneXforms.
void EffObj_EmitUpdate(CEffectObj* obj, EffectNode* node, const Mtx* m1,
                   const Mtx* m2, const ml::CMat34* m3, const ml::CMat34* m4) {
    f32 f31;
    if (node->field_0x04 >= 0) {
        EffectNode* ref = SchedNode_FetchByIndex(node->field_0x04);
        if (ref == 0) return;
        f31 = ref->mTime;
        obj->mAnimA.mField00 = f31 - 1.0f;
        obj->mAnimA.AdvanceVec28(obj->mAnimAData, 0.0f, obj->mSchedule);
        obj->mAnimB.mField00 = f31 - 1.0f;
        obj->mAnimB.AdvanceVec28B(obj->mAnimBData, 0.0f, obj->mSchedule);
        obj->mSpawn.mField00 = f31 - 1.0f;
        obj->mSpawn.AdvanceColor8(obj->mSpawnData, 0.0f, obj->mSchedule);
        if ((obj->mRandVecData ? obj->mRandVecData[-0x1c] : 0) != 0) {
            obj->mRandVec.mField00 = f31 - 1.0f;
            obj->mRandVec.LerpVec24(obj->mRandVecData, 0.0f, obj->mSchedule);
        }
        if ((obj->mPosDirData ? obj->mPosDirData[-0x19] : 0) != 0) {
            obj->mPosDir.mField00 = f31 - 1.0f;
            obj->mPosDir.AdvanceQuad(obj->mPosDirData, 0.0f, obj->mSchedule);
        }
        if ((obj->mColorData ? obj->mColorData[-0x18] : 0) != 0) {
            obj->mColor.mField00 = f31 - 1.0f;
            obj->mColor.AdvanceColor10(obj->mColorData, 0.0f, obj->mSchedule);
        }
    }

    EmitData data;
    u32 isE = (obj->mType == 0xe);
    u8* animA = obj->mAnimAData;
    u32 mode1 = animA ? animA[-0xe] : 0;
    u32 scale1 = animA ? *(const u16*)(animA - 0xc) : 100;
    ml::CVec3 out1;
    obj->PickEmitVec(&out1, mode1, scale1, &obj->mAnimA.mVecPos, &obj->mSchedule->mScale);
    Vec tmp1;
    PSMTXMultVec(&(*m1)[0], (const Vec*)&out1, &tmp1);
    data.va = ml::CVec3(tmp1.x, tmp1.y, tmp1.z);
    if (isE) {
        if (mode1 != 0) {
            f31 = obj->mAnimA.mVecPos.y;
        } else {
            f31 = 2.0f * out1.y;
        }
        if (ScnRes_VertRayForward_E398((Vec*)&data.va, 0x4801, 0, 0, -f31, 0.0f) != 0) {
            ScnRes_CopyEntryHead(&data.va, 0);
        } else {
            data.va.y -= f31;
        }
    }
    u8* animB = obj->mAnimBData;
    u32 mode2 = animB ? animB[-0xe] : 0;
    u32 scale2 = animB ? *(const u16*)(animB - 0xc) : 100;
    ml::CVec3 out2;
    obj->PickEmitVec(&out2, mode2, scale2, &obj->mAnimB.mVecPos, &obj->mSchedule->mScale);
    Vec tmp2;
    PSMTXMultVec(&(*m2)[0], (const Vec*)&out2, &tmp2);
    data.vb = ml::CVec3(tmp2.x, tmp2.y, tmp2.z);
    u32 emode = obj->mAnimBData ? obj->mAnimBData[-0xe] : 0;
    if (emode == 1) {
        ml::CVec3 a((*m1)[0][3], (*m1)[1][3], (*m1)[2][3]);
        ml::CVec3 b((*m2)[0][3], (*m2)[1][3], (*m2)[2][3]);
        data.d = b - a;
    } else {
        data.d = data.vb - data.va;
    }
    u32 bxy = (__fabs(data.d.x) <= ml::epsilon) && (__fabs(data.d.y) <= ml::epsilon);
    if (bxy && (__fabs(data.d.z) <= ml::epsilon)) {
    } else if (data.d.x * data.d.x + data.d.y * data.d.y + data.d.z * data.d.z == 0.0f) {
        data.d = ml::CVec3::zero;
    } else {
        PSVECNormalize((const Vec*)&data.d, (Vec*)&data.d);
    }
    data.m3 = *m3;
    data.m4 = *m4;
    ((EffectScene*)node)->EffFxSetupSceneXforms((const SrcMtx*)&data);
}

// EffSys_RebindSceneLinks: update both scene-bind links (0x4c and 0x94) for a scene
// change. The per-link state is a flag byte 0xd before the bound entry
// blob (mAnimAData / mAnimBData): forced to 3 when `force` is set, bit 1 selects lytBindRefreshMatrix, bit 0 selects lytBindRefreshTrans, and
// a non-positive mFrameDelta clears the second link's state. Returns 1 when
// both links resolve.
// name-guess: node is the EffectNode handed to the lytBind refresh helpers (cf. EffFxAccumSubObjDir in code_804CC2B8.cpp, and the in-TU callers passing EffectNode*).
s32 CEffectObj::EffSys_RebindSceneLinks(u32 force, EffectNode* node) {
    s32 state;
    u8* bound = this->mAnimAData;
    if (bound != 0) {
        state = bound[-0xd];
    } else {
        state = 0;
    }
    if (force != 0) state = 3;
    lytBindRefreshPlayer(&this->mLink0);
    if (state & 2) lytBindRefreshMatrix(&this->mLink0, node);
    if (state & 1) lytBindRefreshTrans(&this->mLink0, node);

    bound = this->mAnimBData;
    if (bound != 0) {
        state = bound[-0xd];
    } else {
        state = 0;
    }
    if (this->mFrameDelta <= 0.0f) state = 0;
    if (force != 0) state = 3;
    lytBindRefreshPlayer(&this->mLink1);
    if (state & 2) lytBindRefreshMatrix(&this->mLink1, node);
    if (state & 1) lytBindRefreshTrans(&this->mLink1, node);

    s32 result = 0;
    if (lytBindCanResolveTarget(&this->mLink0) != 0 && lytBindCanResolveTarget(&this->mLink1) != 0) {
        result = 1;
    }
    return result;
}

// s32 -> f64 (no frsp - result stays double).
static inline double s32ToF64_b0b0(s32 v) {
    return (double)v;
}

// EffType_PickEmitVec: fill `out` with a random emission vector selected by `mode`
// (7/1 = zero, 0 = direction, 2 = box, 4 = arc, 3 = cylinder). The radius
// (1.0 - r6/maxScale) is computed up front and stays in f1 as the 4th
// argument of the 4-arg callees (cerandRandArc ignores it). When the object
// type is 0xe the y component is post-processed.
void CEffectObj::PickEmitVec(ml::CVec3* out, s32 mode, s32 emitScale, const ml::CVec3* in, const ml::CVec3* refPos) {
    // Radius stays in double precision end-to-end (no frsp); the signed
    // argument converts through the shared 2^52+2^31 magic (helper above).
    double t = s32ToF64_b0b0(emitScale);
    double div = t / 100.0f;
    double radius = 1.0f - div;
    switch (mode) {
    case 7:
    case 1:
        *out = ml::CVec3::zero;
        break;
    case 0:
        cerandRandDir(out, in, refPos, radius);
        if (this->mType == 0xe) out->y = __fabs(out->y);
        break;
    case 2:
        cerandRandBox(out, in, refPos, radius);
        if (this->mType == 0xe) out->y = __fabs(in->y) * 0.5f;
        break;
    case 4:
        cerandRandArc(out, in, refPos);
        break;
    case 3:
        cerandRandCylinder(out, in, refPos, radius);
        if (this->mType == 0xe) out->y = __fabs(in->y) * 0.5f;
        break;
    }
}
// name-guess: retail .sdata2 word is the ambient colour 60 60 60 ff.
const GXColor sEffectAmbientColor = { 0x60, 0x60, 0x60, 0xff };
