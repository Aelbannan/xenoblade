// Auto-scaffolded catalog TU for monolib/src/effect/code_804CC2B8
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/scn/CScn.hpp"

#include <math.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CMat44.hpp"
#include "monolib/core/code_804F0258.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/effect/CERand.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include <new>
#include "monolib/effect/CETrail.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/effect/code_804CC2B8.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/effect/code_804D854C.hpp"
#include "monolib/core/code_804DEDA8.hpp"

// Float constant 0.0f and the 0x4330000000000000 double magic, shared in this TU
extern f32 lbl_eu_8066B0DC;
// Quad-render scale/divisor constants and cross-TU helpers used by the
// EffFxRenderSceneQuad / EffFxRenderChainStrip render pair (retail C-linkage names).
void* SchedNode_FetchSlotPtr(s32 arg);
struct CTexLoader;
void SysCacheStoreIdentityMat(ml::CMat34* out);
extern "C" void cerandRotateX90Wrapper(Mtx mtx);
extern "C" void cerandTransposeObjCC(Mtx mtx, const void* obj);
extern "C" void cerandAimMatrix(Mtx mtx, const u8* obj);
#include "monolib/math/FloatUtils.hpp"

// Node view used by the quad-render functions (EffFxRenderSceneQuad / EffFxRenderChainStrip):
// a position matrix at 0x00 and an RGBA color word at 0x30.
struct RenderNode {
    ml::CMat34 mtx; // 0x00..0x2f
    GXColor col;    // 0x30
};


// Light/material processor blocks driven by EffFxUpdateNodeToneLight (one call per block).


// Object behind EffectScene::field_0x32c whose slot-5 virtual applies the
// accumulated direction weight (called at the end of EffFxUpdateNodeToneLight).
struct CCA64VirtObj {
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void apply(f32); // vtable +0x14 (RTTI-on vtable model shifts by 8)
};

// Integer-word views of a Vec; retail copies vectors with lwz/stw pairs.
struct IVec3 {
    u32 x, y, z;
};
// Split word/double-word view: member-wise copy emits the pipelined
// load-x, load-y/z, store order seen in EffFxTransformStoredDir.
struct VecWords {
    u32 x;
    u64 yz;
};

// EffFxUpdateLightColor helper imports (retail C-linkage names; no shared header
// declares them). Color scale + falloff constants and light-source helpers.

// u32 view of the flag word pair at 0x04/0x06; the 0x06 halfword's bits are
// bits 16..31 of this container.
struct SceneFlags32 {
    u32 pad_04 : 16;
    u32 b16 : 1;
    u32 b17 : 1;
    u32 : 14;
};

// s32 -> float through the shared 0x4330000000000000 magic constant.
inline f32 s32ToF_b170(s32 v) {
    return (f32)v;
}

// s16 -> float through the magic constant 0x4330000080000000 (2^52 + 2^31,
// the signed-conversion pool entry). Retail EffFxAccumToneVec references
// that pool entry for its s16 tone-node conversions.
inline f32 s16ToF_b0f0(s16 v) {
    return (f32)(s32)v;
}

// u8/u32 -> float through the 2^52 magic constant.
// Used by EffFxBuildScaleMatrix's byte-scale fallback conversions.
inline f32 u8ToF_b0e8(u32 v) {
    return (f32)v;
}

// s32 -> float through the 2^52 + 2^31 magic constant.
// (EffFxBuildScaleMatrix converts its i5/i6 params with this entry.)
inline f32 s32ToF_b0f0(s32 v) {
    return (f32)v;
}

// u16 -> float through the shared 0x4330000000000000 magic constant.
inline f32 u16ToF_b0e8(u16 v) {
    return (f32)(u32)v;
}


// Sub-object referenced by field_0x328: its dispatch pointer sits at
// +0x184 (base padding followed by the derived object's own vptr).
struct EffectSubBase {
    u8 pad_0x00[0x184];
};

struct EffectVirtObj : EffectSubBase {
    virtual void release(int);
};



// C-ABI light driver defined in CETrail.cpp (its light/param types are defined
// there). Local forward declarations kept here because this TU cannot include
// the CETrail header from its current writable scope; move to CETrail.hpp
// (or a shared header) when scope allows.
// TU-local view of CETrailLight (defined in CETrail.cpp): only the
// memberized Drive declaration is needed at the call site.
struct CETrailLightParam;
struct CResHolder;
struct CETrailLight {
    void Drive(void* arg, s32 mode, CETrailLightParam* p, f32 f1, f32 f2);
    CETrailLight* Init(CResHolder* parent);
};
// (memberized: TrailLight_Drive -> CETrailLight::Drive; declaration moved into class CETrailLight)
//

// 3D segment-vs-region test used by EffFxTestSegmentRegionB / EffFxTestSegmentRegionA.
s32 EffFxSegmentRegionTest(void* scene, Vec* a, Vec* b, Vec* c);

// Per-node quad emit used by the type-0xc walker (matrix/color payload draw).
// Marker draw entry point (defined in code_804EE558.cpp).
extern "C" void drawScreenMarker(void* desktop, const ml::CVec3* pos, const f32* color,
                                 const ml::CVec3* size, s32 clamp, s32 material,
                                 TexMtxSrc* mtxSrc, f32 angleDeg, f32 alpha, f32 vertRot);

void EffFxAccumNodeWeight(EffectScene* scene);

// Larger scene/effect layout used by targets 3, 8, 9, 10. Only fields touched
// by the reconstructed functions are declared.


// Master effect/scene object shared across most of this TU. Field offsets are
// recovered from the retail accesses. Many ranges are typed-punned (a matrix
// region is also used as vectors), so several sub-ranges overlap in meaning.




// Scene class of a sub-object, read as a signed value for the class switches.
// The u32 read keeps MWCC from folding the 9..11 class range into one
// unsigned compare (retail tests 9 and 11 separately).
static inline s32 EffFxSubClass(const CEffectObj* sub) { return (u32)sub->mType; }

// Sub-object flag word (field_0x1c) bit 11: draw in screen space.
static inline bool EffFxSubScreenSpace(const CEffectObj* sub) {
    return sub->mObjFlags.mEmitType;
}

// Sub-object flag word bit 10: the scene binds an animation target
// (field_0x32c) that supplies its matrix, so no camera concat is applied.
static inline bool EffFxSubHasTarget(const CEffectObj* sub) {
    return sub->mObjFlags.mBit10;
}

// Sample/tone table node for EffFxAccumToneVec (r8): s16 values, a u8 flag and a f32 scale.
struct ToneNode {
    s16 field_0x00;
    s16 field_0x02;
    s16 field_0x04;
    u8 field_0x06;
    u8 pad_0x07;
    f32 field_0x08;
};
// Target 5: accumulate a scaled tone/dir vector into field_0xb8.
// name-guess: EffFxAccumToneVec accumulates the scaled ToneNode s16 triple.
// Classes 9..11 aim between two anchor points (see EffFxUpdateSceneAim).
static inline BOOL EffFxIsAimClass(const CEffectObj* sub) {
    s32 cls = sub->mType;
    if (cls == 9 || cls == 10 || cls == 11) {
        return TRUE;
    }
    return FALSE;
}

static inline ml::CVec3 EffFxMtxMulVec(const Mtx m, const ml::CVec3& v) {
    Vec out;
    PSMTXMultVec(m, v, &out);
    ml::CVec3 ret;
    ret.x = out.x;
    ret.y = out.y;
    ret.z = out.z;
    return ret;
}



// Source object for target 10: a Vec at 0, a Vec at 0xc, a Vec at 0x18 and two
// input matrices at 0x24 and 0x54 (retail copies both 48-byte blocks out).
struct SrcMtx {
    ml::CVec3 field_0x00; // position
    ml::CVec3 field_0x0c; // target position
    ml::CVec3 field_0x18; // direction
    ml::CMat34 field_0x24;
    ml::CMat34 field_0x54;
};

// 48-byte copyable wrapper over a matrix as six named u64 members; MWCC
// emits per-pair lwz/stw chunks (hi-before-lo) for member-wise 64-bit copies.
typedef union MtxCopy {
    Mtx m;
    u64 w0, w1, w2, w3, w4, w5;
} MtxCopy;

// Rotation-matrix builders used by EffFxUpdateSceneAim's aim-matrix step.
extern "C" void CERotXMatrix(Mtx mtx, f32 rad);
extern "C" void CERotYConcat(ml::CMat34* mtx, f32 rad);

// Forward decls for the target-3 frame pipeline. The retail functions are
// unmangled linker names, so they need C linkage (the map names them func_*).
// (memberized: EffFxApplySceneMatrix -> EffectScene::EffFxApplySceneMatrix; declaration moved into class EffectScene)







// Forward decls used by EffFxSetupSceneMatrices and EffFxSceneTickDispatch.

// (memberized: EffFxApplySceneMatrix -> EffectScene::EffFxApplySceneMatrix; declaration moved into class EffectScene)



// Parameter byte stored in the header just before a resource block.
static inline int EffResParam(const u8* res, int ofs, int dflt) {
    return res != NULL ? res[ofs] : dflt;
}

// Boolean flag byte stored in the header just before a resource block
// (false when the block is absent).
static inline bool EffResFlag(const u8* res, int ofs) {
    return res != NULL ? res[ofs] != 0 : false;
}

// Float parameter stored in the header just before a resource block.
static inline f32 EffResParamF(const u8* res, int ofs, f32 dflt) {
    return res != NULL ? *(const f32*)(res + ofs) : dflt;
}

// Tilt to the ground under the node: cast a ray down from `pos` and aim the
// matrix along the hit surface. FALSE when the sub-object has no ground
// alignment set up or the ray hits nothing.
static inline BOOL EffFxAlignToGround(const CEffectObj* sub, Vec* pos, Mtx* out) {
    if (sub->mPosDirData == NULL) return FALSE;
    if (sub->mRandVecData == NULL) return FALSE;
    if (EffResParam(sub->mPosDirData, -0x1a, 0) == 0) return FALSE;
    f32 reach = EffResParamF(sub->mRandVecData, -0x18, 1.0f);
    if (!ScnRes_VertRayForward_E398(pos, 0x4801, 0, 0, -reach, lbl_eu_8066B0DC)) return FALSE;
    ml::CVec3 hit;
    ScnRes_CopyEntryMid(&hit, 0);
    Vec ang;
    f32 yaw = atan2f(hit.x, hit.z);
    f32 lenSq = hit.x * hit.x + hit.z * hit.z;
    ang.y = yaw;
    f32 len = sqrt(lenSq);
    f32 pitch = atan2f(hit.y, len);
    ang.x = 1.57f + -pitch;
    ang.z = lbl_eu_8066B0DC;
    CERotEulerXYZ(out, &ang);
    return TRUE;
}

// Camera-facing basis for billboard types 0/6 (transposed view) and 1/7 (aim).
static inline BOOL EffFxCameraBasis(EffectScene* scene, s32 type, Mtx out) {
    switch (type) {
    case 0:
    case 6:
        cerandTransposeObjCC(out, scene->mSchedule->field_0x10->findCamera(-1));
        return TRUE;
    case 1:
    case 7:
        cerandAimMatrix(out, (const u8*)scene->mSchedule->field_0x10->findCamera(-1));
        return TRUE;
    }
    return FALSE;
}

// Types 4, 5 and 10 keep their own orientation in the local frame.
static inline bool EffFxTypeKeepsLocal(s32 type) {
    return type == 4 || type == 5 || type == 10;
}

static inline bool EffFxMtxIsIdentity(const Mtx m) {
    bool t11 = false;
    bool t10 = false;
    bool t9 = false;
    bool t8 = false;
    bool t7 = false;
    bool t6 = false;
    bool t5 = false;
    bool t4 = false;
    bool t3 = false;
    bool t2 = false;
    bool t1 = false;
    if (ml::math::abs(m[0][0] - ml::CMat34::identity.m[0][0]) <= ml::epsilon && ml::math::abs(m[0][1] - ml::CMat34::identity.m[0][1]) <= ml::epsilon) t1 = true;
    if (t1 && ml::math::abs(m[0][2] - ml::CMat34::identity.m[0][2]) <= ml::epsilon) t2 = true;
    if (t2 && ml::math::abs(m[0][3] - ml::CMat34::identity.m[0][3]) <= ml::epsilon) t3 = true;
    if (t3 && ml::math::abs(m[1][0] - ml::CMat34::identity.m[1][0]) <= ml::epsilon) t4 = true;
    if (t4 && ml::math::abs(m[1][1] - ml::CMat34::identity.m[1][1]) <= ml::epsilon) t5 = true;
    if (t5 && ml::math::abs(m[1][2] - ml::CMat34::identity.m[1][2]) <= ml::epsilon) t6 = true;
    if (t6 && ml::math::abs(m[1][3] - ml::CMat34::identity.m[1][3]) <= ml::epsilon) t7 = true;
    if (t7 && ml::math::abs(m[2][0] - ml::CMat34::identity.m[2][0]) <= ml::epsilon) t8 = true;
    if (t8 && ml::math::abs(m[2][1] - ml::CMat34::identity.m[2][1]) <= ml::epsilon) t9 = true;
    if (t9 && ml::math::abs(m[2][2] - ml::CMat34::identity.m[2][2]) <= ml::epsilon) t10 = true;
    if (t10 && ml::math::abs(m[2][3] - ml::CMat34::identity.m[2][3]) <= ml::epsilon) t11 = true;
    return t11;
}

// Light tint under `pos`: probe the scene's light grid, scale by the
// material's tint strength, double it and clamp to [0, 1]. FALSE when the
// sub-object has no light resource or the probe finds nothing.
static inline bool EffFxSampleLightTint(EffectScene* scene, Vec* pos, ml::CVec3* tint) {
    u8* res = scene->field_0x0c->mRandVecData;
    if (res == NULL) return false;
    if (!ScnRes_VertRayForward_E398(pos, 0x4801, 0, 0, -EffResParamF(res, -0x18, 1.0f), 0.0f)) {
        return false;
    }
    if (ScnRes_ProjThunk_E538(tint)) {
        u8* mat = scene->field_0x0c->mColorData;
        if (mat != NULL) {
            f32 s = EffResParamF(mat, -4, 0.9f);
            tint->x *= s;
            tint->y *= s;
            tint->z *= s;
        }
        tint->x *= 2.0f;
        tint->y *= 2.0f;
        tint->z *= 2.0f;
        if (tint->x > 1.0f) tint->x = 1.0f;
        if (tint->y > 1.0f) tint->y = 1.0f;
        if (tint->z > 1.0f) tint->z = 1.0f;
        if (tint->x < 0.0f) tint->x = 0.0f;
        if (tint->y < 0.0f) tint->y = 0.0f;
        if (tint->z < 0.0f) tint->z = 0.0f;
        return true;
    }
    return false;
}

// Distance fade on alpha: it rises over the near band and falls over the far
// band of the sub-object's tone-range table. Screen-space and class-4
// effects, and effects without a table, don't fade.
static inline s32 EffFxFadeAlpha(EffectScene* scene, const Vec* pos, s32 alpha) {
    EffRangeTable* tr;
    CEffectObj* sub = scene->field_0x0c;
    tr = sub->mRangeTable;
    if (EffFxSubScreenSpace(sub)) return alpha;
    if (tr == NULL) return alpha;
    if (EffFxSubClass(sub) == 4) return alpha;
    CScnCameraItem* cam =
        (CScnCameraItem*)scene->mSchedule->field_0x10->findCamera(-1);
    ml::CVec3 diff = *(const ml::CVec3*)pos - cam->mPos;
    f32 dist = PSVECMag(diff);
    f32 range = (s32)(tr->mPercent - tr->mNear);
    if (0.0f < range && dist <= tr->mPercent) {
        f32 t = (dist - tr->mNear) / range;
        t = t > 0.0f ? t : 0.0f;
        return (u8)alpha * t;
    }
    range = (s32)(tr->mField06 - tr->mFar);
    if (0.0f < range && tr->mFar <= dist) {
        f32 t = 1.0f - (dist - tr->mFar) / range;
        t = t > 0.0f ? t : 0.0f;
        return (u8)alpha * t;
    }
    return alpha;
}

// Polymorphic render target driven by EffFxApplySceneMatrix. Vtable slots recovered
// from the retail indirect calls (offsets 0x18/0x1c/0x20/0x24/0x28/0x5c).
// Transform slots the target exposes for the scene to fill.
struct EffTargetXform {
    ml::CVec3 pos;
    ml::CVec3 rot;
};

class CFBC8Target {
public:
    // MWCC emits slot index k at vtable byte offset 4k+8 (see __dt__804CC2E4's
    // +8 release slot), so the retail offsets below are index-2.
    virtual void unk08();
    virtual void unk0C();
    virtual void unk10();
    virtual void unk14();
    virtual void setFlag(bool flag);      // +0x18
    virtual void unk1C(u32 arg);          // +0x1c
    virtual void setAlpha(f32 alpha);     // +0x20
    virtual EffTargetXform* getXform();   // +0x24 transform slots to fill
    virtual void applyDir(Vec* dir);      // +0x28
    virtual void unk2C();
    virtual void unk30();
    virtual void unk34();
    virtual void unk38();
    virtual void unk3C();
    virtual void unk40();
    virtual void unk44();
    virtual void unk48();
    virtual void unk4C();
    virtual void unk50();
    virtual void unk54();
    virtual void unk58();
    virtual void finish();                // +0x5c
};







// Target 7: compute the inherited/dir vector `out` for a node from scene position
// and scale by per-sub-node u16 factors based on its type. Signed integers are
// converted with ordinary casts; MWCC emits the conversion constant.
static inline f32 fconvS32(u32 w) {
    return (f32)(s32)w;
}

// MSB-first bitfield view of a u16 flag word for EffFxComputeInheritDir:
// b10 (0x0400) must be set and b9 (0x0200) clear.



// Draw gate shared by the node-walk renderers: non-type-5 scenes need the
// master (bit 15) and enable (bit 10) flags; every scene then needs bit 11
// and a resolvable layout bind.
static inline bool EffFxSceneCanDraw(EffectScene* scene) {
    // Class held in a local: retail colors it after the 0x4330 conversion
    // constant (r5, constant in r0).
    s32 type = scene->field_0x0c->mBlendMode;
    if (type != 5) {
        if (!((SceneFlagBits*)&scene->field_0x06)->b15) return false;
        if (!((SceneFlagBits*)&scene->field_0x06)->b10) return false;
    }
    if (!((SceneFlagBits*)&scene->field_0x06)->b11) return false;
    if (!lytBindCanResolveTarget(&scene->mBind)) return false;
    return true;
}

// Node slot color, passed by value. Each render walk builds the scene color in
// a word-aligned local and hands it over by value: retail builds it at sp+0xc
// and copies it to sp+0x8 before the byte stores into the slot, which only a
// walk-local aggregate copied through a by-value parameter reproduces. (An
// inlined builder works only when the call itself sits in an inline, as in
// EffFxSnapshotRenderNode: its temporaries are then allocated after the
// caller's.) The
// alignment itself is inferred, not recovered: an alignment attribute disables
// MWCC's IR optimizer for the function, which reproduces retail's render-walk
// shapes (unmerged switch cases, reloads across joins, branchy bool tails).
// See docs/orchestrator_followups.md (ApplyNodeSpace case-8 pivot).
static inline void EffFxSetNodeColor(RenderNode* node, GXColor col) { node->col = col; }

// Scene color (field_0x1cc RGBA floats) as a byte color, built in a
// word-aligned local like the walks' own color (see EffFxSetNodeColor).
static inline GXColor EffFxSceneColor(const EffectScene* scene) {
    GXColor col ALIGN(4) = {(u8)(255.0f * scene->field_0x1cc), (u8)(255.0f * scene->field_0x1d0),
                   (u8)(255.0f * scene->field_0x1d4), (u8)(255.0f * scene->field_0x1d8)};
    return col;
}


// Moves the freshly copied node matrix into its draw space: world-space
// classes are concatenated with the camera view; screen-space ones get the
// framebuffer aspect correction their resource asks for.
static inline void EffFxApplyNodeSpace(EffectScene* scene, RenderNode* node) {
    switch (EffFxSubClass(scene->field_0x0c)) {
    case 0:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
    case 11:
    case 12:
        if (!EffFxSubScreenSpace(scene->field_0x0c) && !EffFxSubHasTarget(scene->field_0x0c)) {
            Mtx world;
            Mtx view;
            CScnCameraItem* cam = (CScnCameraItem*)scene->mSchedule->field_0x10->findCamera(-1);
            PSMTXConcat(cam->mMtx, node->mtx.mtx, view);
            *(MtxCopy*)&world = *(MtxCopy*)&view;
            *(MtxCopy*)&node->mtx = *(MtxCopy*)&world;
        } else if (EffFxSubScreenSpace(scene->field_0x0c)) {
            if (EffResParam(scene->field_0x0c->mAnimAData, -0x10, 0) == 0x10) {
                f32 ratio = (f32)CDeviceVI::getRenderModeObj()->fbWidth / 854.0f;
                node->mtx.m[0][3] *= ratio;
            } else if (EffResParam(scene->field_0x0c->mAnimAData, -0x10, 0) == 0x11) {
                f32 ratio = (f32)CDeviceVI::getRenderModeObj()->fbWidth / 854.0f;
                Vec scale = {ratio, lbl_eu_8066B0D8, lbl_eu_8066B0D8};
                // Destination through its own reference: retail moves it into r4
                // before the source into r3.
                ml::CMat34& out = node->mtx;
                PSMTXScaleApply(node->mtx.mtx, out.mtx, scale.x, scale.y, scale.z);
            }
        }
        break;
    }
}

// Texture-matrix source for a scene's resource: identity scroll/scale unless
// the sub-object carries a texture-animation block.
static inline void EffFxInitTexMtxSrc(EffectScene* scene, TexMtxSrc* src, void* res) {
    src->init((CTexLoader*)res, scene->mSlots.mSlot0E);
    if (scene->field_0x0c->mQuadData != NULL) {
        src->mWrap = (GXTexWrapMode)EffResParam(scene->field_0x0c->mQuadData, -7, 0);
        src->setTrans(&scene->mQuad.mQuad.z);
        src->mScale.set((u8)EffResParam(scene->field_0x0c->mQuadData, -2, 1),
                        (u8)EffResParam(scene->field_0x0c->mQuadData, -1, 1), 0.0f);
    }
}


// Target 5: us-804d4c28 - twin of EffFxRenderSceneQuad but draws a 6-vertex strip
// per chain node: copy the root node matrix/color, optionally concat/scale it
// to the framebuffer width, load the two texture matrices selected by the
// 0x258/0x25a indices, then walk the node chain (field_0x02 links) emitting a
// triangle strip that interpolates the previous vertex state with each node's
// transformed position/direction and byte-scaled color.
// One edge of the chain strip: the two side points and the centre of a
// node's matrix, in world space.
struct EffStripEdge {
    ml::CVec3 left;
    ml::CVec3 center;
    ml::CVec3 right;
};

// Matrix * point through ml::CMat34::mul (both PSMTXMultVec pointers come from
// inline conversions, so retail sets up the output pointer first), returned
// through a member-wise copy.
static inline ml::CVec3 EffFxMulPoint(const ml::CMat34& m, const ml::CVec3& v) {
    ml::CVec3 out;
    m.mul(out, v);
    ml::CVec3 ret;
    ret.x = out.x;
    ret.y = out.y;
    ret.z = out.z;
    return ret;
}

static inline void EffFxStripEdgeFrom(EffStripEdge* edge, EffectScene* scene) {
    edge->left = EffFxMulPoint(scene->field_0x19c, ml::CVec3(-0.5f, 0.0f, 0.0f));
    edge->center = scene->field_0x19c.getTranslation();
    edge->right = EffFxMulPoint(scene->field_0x19c, ml::CVec3(0.5f, 0.0f, 0.0f));
}

// Source node: +0/+0x4 u32s, +0x8 s16, +0xa u8 flag selector. The +4 word is
// aliased as both an integer and a sub-object pointer; the distinct access
// types keep MWCC from merging the two reads.
struct EffSrc3 {
    CSchedule* mSchedule;
    union {
        u32 field_0x04;
        CEffectObj* sub;
    };
    s16 field_0x08;
    u8 field_0x0a;
};

// Anim-item initializers and lookup helpers (defined in code_804DEDA8.cpp).
// Resource lookup query (code_804DEDA8.cpp).
// Light attachment init (CETrail.cpp).
// (memberized: TrailLight_Init -> CETrailLight::Init; declaration moved into class CETrailLight)

// Target 3: initialise an effect scene from a source node entry. Seeds the
// flag word (two fixed bits, one bit from the source entry, one random bit),
// zeroes the body, fills the identity matrices / white color, builds the eight
// animation blocks from the sub-object resource pointers, then runs the
// per-class allocation paths (trail / light / randomizer) and the tone-scale
// randomization tail.


// Common prologue shared by the per-type node-walk renderers (targets
// us-804d6804/7790/6cd4/720c): visibility gate, render-node matrix/color
// snapshot, and the per-class tone/framebuffer scaling.





// Node type used by EffFxUpdateNodeToneLight (per-node update state; float sub-fields at
// 0x10..0x1c), s16 flags/links at 0x00..0x0e, pointers at 0x08/0x0c.
struct EffectNode7 {
    u8 pad_0x00[0x06];
    u16 field_0x06;
    u32 field_0x08;
    u32 field_0x0c;
    f32 field_0x10;
    f32 field_0x14;
    f32 field_0x18;
    f32 field_0x1c;
};







// Screen-space output position: x/y/z at 0x00/0x04/0x08 (also read as raw
// words by the word-wise copy).
struct ScreenPos {
    Vec pos;
};

// Project a world position to screen space: transform by the camera matrix,
// apply the perspective divide (1/-z) to x/y, then scale by the framebuffer
// dimensions. Returns 0 when the depth is negative. Note the asymmetric
// mapping: outA gets the centered (*half + half) viewport map while outB is
// only scaled by the raw framebuffer size.
// p = m * p (affine 3x4 transform, written back word-wise).
static inline void EffFxXformPoint(const Mtx m, Vec* p) {
    ml::CVec3 v(p->x * m[0][0] + p->y * m[0][1] + p->z * m[0][2] + m[0][3],
                p->x * m[1][0] + p->y * m[1][1] + p->z * m[1][2] + m[1][3],
                p->x * m[2][0] + p->y * m[2][1] + p->z * m[2][2] + m[2][3]);
    *(ml::CVec3*)p = v;
}


// [.sbss] 0x806659A8-0x806659BC (0x14 = 20B): 5 cache-state words.
struct CScnRootEnv;
extern "C" { s32 sCachedZMode; s32 sCachedTevMode; s32 sCachedMatColor;
              s32 sCachedTexGenCount; CScnRootEnv* sActiveSceneRoot; }

// Target 4: us-804d0414 - init: set first three fields to -1, rest to 0
void EffFxInitStructLinks(EffectScene* scene) {
    scene->mIndex = -1;
    scene->field_0x02 = -1;
    scene->field_0x04 = -1;
    scene->field_0x06 = 0;
    scene->field_0x328 = 0;
    scene->field_0x32c = 0;
    scene->field_0x330 = 0;
    scene->field_0x334 = 0;
}

// Retail linker name __dt__804CC2E4 (unmangled C symbol); defined as a free
// function so the object emits the exact retail name.
extern "C" void __dt__804CC2E4(EffectScene* scene) {
    void* saved = scene->field_0x32c;
    if (saved != 0) {
        scene->mSchedule->field_0x10->releaseItem((IEffectAct*)saved);
        scene->field_0x32c = 0;
    }
    if (scene->field_0x328) {
        if (scene->field_0x328) {
            ((EffectVirtObj*)scene->field_0x328)->release(1);
        }
        scene->field_0x328 = 0;
    }
    if (scene->field_0x330) {
        __dt__12CETrailLightFv(scene->field_0x330, 1);
        scene->field_0x330 = 0;
    }
    if (scene->field_0x334) {
        operator delete(scene->field_0x334);
        scene->field_0x334 = 0;
    }
    scene->mIndex = -1;
    scene->field_0x02 = -1;
    scene->field_0x04 = -1;
    scene->field_0x06 = 0;
}

extern "C" void EffFxInitSceneFromSrc(EffectScene* out, const EffSrc3* src) {
    s32 type = EffFxSubClass(src->sub);
    out->field_0x04 = src->field_0x08;
    out->field_0x06 = 0;
    out->flags.b15 = 1;
    out->flags.b14 = 1;
    out->flags.b13 = src->field_0x0a;
    // one random bit decides the draw parity
    out->flags.b7 = ml::math::mtRand();
    out->mSchedule = src->mSchedule;
    out->field_0x0c = src->sub;
    out->field_0x10 = 1.0f;
    out->field_0x14 = 1.0f;
    out->field_0x18 = 0.0f;
    out->field_0x1c = 0.0f;
    memset((u8*)out + 0x20, 0, 0x80);

    out->field_0x19c = ml::CMat34::identity;
    *(ml::CCol4*)&out->field_0x1cc = ml::CCol4::white;
    out->field_0x190.x = 0.0f;
    out->field_0x190.y = 0.0f;
    out->field_0x190.z = 1.0f;
    *(ml::CMat34*)out->field_0x1dc = ml::CMat34::identity;

    // Eight anim blocks built from the sub-object's resource pointers.
    out->mSpline.InitRandDir14(out->field_0x0c->mSplineData,
                  type);
    out->mScalar.InitRand08(out->field_0x0c->mScalarData);
    out->mSlots.InitSlots(out->field_0x0c->mSlotsData);
    out->mQuad.InitQuad14(out->field_0x0c->mQuadData);
    out->mRandVec.InitRand3Ch(out->field_0x0c->mRandVecData);
    out->mColor.InitColor10(out->field_0x0c->mColorData);
    out->mPosDir.InitPosDir(out->field_0x0c->mPosDirData,
                  EffFxSubScreenSpace(out->field_0x0c));
    out->mScale.InitVec10(out->field_0x0c->mScaleData);

    if (type == 0xe) {
        // class 0xe never fades
        out->flags.b14 = 0;
    }
    if (EffFxSubHasTarget(out->field_0x0c)) {
        CSchedule* obj = out->mSchedule;
        CScn* scn = obj->field_0x10;
        out->field_0x32c = SchedRes_ResetAnimViaTable((CResEntry*)obj->field_0x0c, scn, (s32)out->mSlots.mSlot0C);
    }

    if (type == 8) {
        // Trail allocation: only when the effect heap can hold both the
        // arena guard (0x8000) and the trail block itself.
        if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) > 0x8000) {
            CETrail* trail;
            if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) >= sizeof(CETrail)) {
                trail = new (gEffectSystem.allocHandle) CETrail((s32)out->mRandVec.mVec.y,
                                                       (s32)out->mRandVec.mVec.z, out->mSchedule,
                                                       out->field_0x0c->mAnimAData,
                                                       out->field_0x0c->mAnimAExt, out->flags.b13, 0);
            } else {
                trail = NULL;
            }
            out->field_0x328 = trail;
        }
    }
    if (type == 0xd) {
        CETrailLight* light;
        if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) >= 8) {
            light = (CETrailLight*)mtl::MemManager::allocate(8, gEffectSystem.allocHandle);
            if (light != NULL) {
                light = light->Init((CResHolder*)out->mSchedule->field_0x10);
            }
        } else {
            light = NULL;
        }
        out->field_0x330 = light;
    }
    if (type == 4) {
        CERandomizerSimple* rnd;
        if (mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle) >= sizeof(CERandomizerSimple)) {
            rnd = new (gEffectSystem.allocHandle) CERandomizerSimple();
        } else {
            rnd = NULL;
        }
        out->field_0x334 = rnd;
        rnd->create(-1);
    }

    // Tone-scale tail driven by the sub-object's tone table.
    ToneTable* tbl = out->field_0x0c->mToneTable;
    if (tbl != NULL) {
        out->field_0x1c = u16ToF_b0e8(tbl->mFadeFrames);
        if (0.0f < out->field_0x1c) {
            out->flags.b14 = 0;
        }
        ToneTable* tb = out->field_0x0c->mToneTable;
        f32 rnd = s32ToF_b0f0((s32)ml::math::mtRand()) / 2147483600.0f - 0.5f;
        out->field_0x14 = rnd * tb->mScaleSpread + 1.0f;
        // a non-positive scale falls back to 1
        if (out->field_0x14 <= 0.0f) {
            out->field_0x14 = 1.0f;
        }
    }
}

// Retail: lwz r3,0(r3); blr  - the effect type, read for the class switches.
s32 CEffectObj::GetType() const { return mType; }

// Target 10: copy + invert a source matrix, transform several source vectors
// and stash them across the scene, then feed the sub-object helper and zero the
// local dir vector.
void EffectScene::EffFxSetupSceneXforms(const SrcMtx* src) {
    this->field_0x130 = src->field_0x24;
    this->field_0x160 = src->field_0x54;
    Mtx inv;
    PSMTXInverse(this->field_0x130.mtx, inv);
    ml::CVec3 pos = EffFxMtxMulVec(inv, src->field_0x00);
    this->field_0xa0 = pos;
    this->field_0xac = pos;
    this->field_0x124 = pos;
    // Direction: rotate only.
    inv[0][3] = inv[1][3] = inv[2][3] = 0.0f;
    this->field_0xd0 = EffFxMtxMulVec(inv, src->field_0x18);
    PSMTXInverse(this->field_0x160.mtx, inv);
    this->field_0xc4 = EffFxMtxMulVec(inv, src->field_0x0c);
    CEffectObj* sub = this->field_0x0c;
    u8* pf = sub->mSplineData;
    u8* c = pf ? pf - 8 : 0;
    s32 b = pf ? *(pf - 0x10) : 0;
    lytBindSetupForPane(&this->mBind, this->mSchedule, b, c, 0);
    this->field_0xb8 = ml::CVec3::zero;
    this->field_0x06 = (u16)(this->field_0x06 | 0x800);
}

// Target 7: per-node per-frame update. Only the head (visible frame-advance) is
// reconstructed; the sprite/sub-effect emission body is elided from the brief.
// Target 7: per-node per-frame update. Scales the frame delta into the
// node's accumulated weight, refreshes the tone-table state, then drives the
// five light/material processor blocks and the attached virtual applier.
void EffFxUpdateNodeToneLight(void* nodeptr, f32 f) {
    EffectScene* node = (EffectScene*)nodeptr;
    node->field_0x18 = f * node->field_0x14;

    // Scenes without the live bit only advance their delta.
    if (!node->flags.b15) {
        return;
    }

    // Tone-gate refresh: when the owner's 0x40 flag (restart tone countdown)
    // is set, release the gate and reset the accumulated value.
    bool restart = node->mSchedule->field_0x00.b6;
    if (restart) {
        node->flags.b14 = 0;
        node->field_0x1c = 0.0f;
    }

    // Per-material random-phase reseed: the gate byte selects a bit from the
    // signed shift count in the material object.
    u8 sel;
    CEffectObj* sub = node->field_0x0c;
    if (sub->mToneTable != 0) {
        sel = sub->mToneTable->mReseedMask;
        if (sel != 0 && !node->flags.b12) {
            s8 cnt = node->mSchedule->field_0x59;
            if (cnt > 0 && ((1 << (cnt - 1)) & sel)) {
                node->flags.b14 = 0;
                node->field_0x1c = u16ToF_b0e8(sub->mToneTable->mReseedFrames);
                node->flags.b12 = 1;
            }
        }
    }

    if (!node->flags.b14) {
        node->field_0x1c -= node->field_0x18;
    }

    s32 clamped = (node->field_0x10 <= 1.0f);
    f32 val = node->field_0x18;
    f32 lim = CDeviceVI::isTvFormatPal() ? 1.2f : 1.0f;
    if (lim < val) {
        if (clamped) {
            clamped = 0;
            val -= lim;
        }
    }

    if (!clamped) {
        // Five guarded processor blocks; each fires while its active bit is
        // set, passing its own storage block and the current weight.
        CSchedAnimFlags f = node->mSpline.mFlags;
        if (f.isActive() || f.mMode != 0) {
            node->mSpline.UpdateSpline14(node->field_0x0c->mSplineData,
                                     val, node->mSchedule);
        }
        if (node->mScalar.mFlags.isActive()) {
            node->mScalar.AdvanceCursor(node->field_0x0c->mScalarData,
                                    val, node->mSchedule);
        }
        if (node->mSlots.mFlags.isActive()) {
            node->mSlots.RefreshSlotHandles(node->field_0x0c->mSlotsData,
                                         val, node->mSchedule);
        }
        if (node->mQuad.mFlags.isActive()) {
            node->mQuad.AdvanceScale4(node->field_0x0c->mQuadData,
                                    val, node->mSchedule);
        }
        if (node->mScale.mFlags.isActive()) {
            node->mScale.RefreshScaleVec(node->field_0x0c->mScaleData,
                                      val, node->mSchedule);
        }
    }

    // First tone block: either run the processor or snapshot the
    // material's tone state into node+0x278..0x2a7.
    if (EffResParam(node->field_0x0c->mRandVecData, -0x1c, 0) == 0) {
        if (!clamped && node->mRandVec.mFlags.isActive()) {
            node->mRandVec.LerpVec24(node->field_0x0c->mRandVecData,
                                val, node->mSchedule);
        }
    } else {
        CEffectObj* sub = node->field_0x0c;
        node->mRandVec.mField00 = sub->mRandVec.mField00;
        node->mRandVec.mFlags = sub->mRandVec.mFlags;
        node->mRandVec.mField05 = sub->mRandVec.mField05;
        node->mRandVec.mField06 = sub->mRandVec.mField06;
        node->mRandVec.mField07 = sub->mRandVec.mField07;
        node->mRandVec.mScale = sub->mRandVec.mScale;
        node->mRandVec.mRate = sub->mRandVec.mRate;
        node->mRandVec.mVec = sub->mRandVec.mVec;
    }

    // Second tone block (node+0x2a8..0x2e7), gated by the 0x10c resource.
    if (EffResParam(node->field_0x0c->mPosDirData, -0x19, 0) == 0) {
        if (!clamped && node->mPosDir.mFlags.isActive()) {
            node->mPosDir.AdvanceQuad(node->field_0x0c->mPosDirData,
                                  val, node->mSchedule);
        }
    } else {
        CEffectObj* sub = node->field_0x0c;
        node->mPosDir.mField00 = sub->mPosDir.mField00;
        node->mPosDir.mFlags = sub->mPosDir.mFlags;
        node->mPosDir.mField05 = sub->mPosDir.mField05;
        node->mPosDir.mField06 = sub->mPosDir.mField06;
        node->mPosDir.mField07 = sub->mPosDir.mField07;
        node->mPosDir.mNegate = sub->mPosDir.mNegate;

        node->mPosDir.mVel = sub->mPosDir.mVel;
        node->mPosDir.mRange = sub->mPosDir.mRange;
        node->mPosDir.mPos = sub->mPosDir.mPos;
        node->mPosDir.mMul = sub->mPosDir.mMul;
    }

    // Third tone block (node+0x2e8..0x30f).
    if (EffResParam(node->field_0x0c->mColorData, -0x18, 0) == 0) {
        if (!clamped && node->mColor.mFlags.isActive()) {
            node->mColor.AdvanceColor10(node->field_0x0c->mColorData,
                                     val, node->mSchedule);
        }
    } else {
        CEffectObj* sub = node->field_0x0c;
        node->mColor.mField00 = sub->mColor.mField00;
        node->mColor.mFlags = sub->mColor.mFlags;
        node->mColor.mField05 = sub->mColor.mField05;
        node->mColor.mField06 = sub->mColor.mField06;
        node->mColor.mField07 = sub->mColor.mField07;
        node->mColor.mKey = sub->mColor.mKey;
        node->mColor.mAlpha = sub->mColor.mAlpha;
        node->mColor.mGain = sub->mColor.mGain;
    }

    // Apply the accumulated weight through the attached object's slot-5
    // virtual when the target gate and the object pointer are live.
    if (EffFxSubHasTarget(node->field_0x0c) && node->field_0x32c != NULL) {
        ((CCA64VirtObj*)node->field_0x32c)->apply(node->field_0x18);
    }
}

// Target 3: process a frame of the firework/placer scene if the b11 flag is set.
void EffectScene::EffFxSceneTickDispatch() {
    if (!((SceneFlagBits*)&this->field_0x06)->b11) return;
    s32 type = this->field_0x0c->GetType();
    Vec stackA;
    Vec stackB;
    noopAnimVec3(&stackA);
    noopAnimVec3(&stackB);
    ((SceneFlagBits*)&this->field_0x06)->b9 = 0;
    this->EffFxTransformStoredDir(&stackB);
    this->EffFxUpdateSceneAim();
    this->EffFxAccumToneVec();
    this->EffFxAccumSubObjDir(&stackB);
    this->EffFxTransformStoredDir(&stackA);
    if (lbl_eu_8066B0D8 < *(const f32*)&this->field_0x10) {
        this->EffFxTestSegmentRegionA(&stackB, &stackA);
        this->EffFxTestSegmentRegionB(&stackB, &stackA);
    }
    if (!((SceneFlagBits*)&this->field_0x06)->b14) {
        this->EffFxCondClearFlag15();
    }
    this->EffFxNormalizeDirDelta((const ml::CVec3*)&stackB, (const ml::CVec3*)&stackA);
    this->EffFxSetupSceneMatrices(&stackA, &this->field_0x190);
    if (type == 0xd) this->EffFxDriveAttachedLight(&stackA);
    if (type == 0x8) this->EffFxArmNodeFlag40();
}

// Target 3: us-804d1218 - if bits 0x0800 and 0x8000 of field_0x06 are set, add field_0x18 to field_0x10
void EffFxAccumNodeWeight(EffectScene* scene) {
    u32 flags = scene->field_0x06;
    if (!((flags >> 11) & 1)) return;
    if (!((flags >> 15) & 1)) return;
    scene->field_0x10 += scene->field_0x18;
}

// Pull the nearer anchor onto the far anchor's distance from the current
// center, so the center splits the span by `blend`.
static inline void EffFxPullAnchors(EffectScene* scene, ml::CVec3& vecA, ml::CVec3& vecB, f32 blend) {
    ml::CVec3 toA = scene->field_0x124 - vecA;
    ml::CVec3 toB = vecB - scene->field_0x124;
    f32 lenA = PSVECMag(toA);
    f32 lenB = PSVECMag(toB);
    if (blend * (lenA + lenB) < lenA) {
        if (!toA.isZero()) {
            toA.normalizeSub();
            vecB = scene->field_0x124 + toA * lenB;
        }
    } else {
        if (!toB.isZero()) {
            toB.normalizeSub();
            vecA = scene->field_0x124 - toB * lenA;
        }
    }
}

// Aim-class update: transform the two anchors through the scene matrices, then
// either aim along the anchor delta (blend factor field_0x224) or ease toward
// vecB, finally re-expressing field_0xac in the inverse local matrix.
static inline void EffFxAimScene(EffectScene* scene) {
    ml::CVec3 vecA = EffFxMulPoint(scene->field_0x130, scene->field_0xa0);
    ml::CVec3 vecB = EffFxMulPoint(scene->field_0x160, scene->field_0xc4);
    if (scene->field_0x0c->mSplineData != NULL) {
        ml::CVec3 diff = vecB - vecA;
        f32 blend = scene->mSpline.mPos.z;
        if (!(blend <= lbl_eu_8066B0DC || lbl_eu_8066B0D8 <= blend)) {
            EffFxPullAnchors(scene, vecA, vecB, blend);
        }
        scene->field_0x124 = (vecB - vecA) * blend + vecA;
        ml::CVec3 ofs;
        ofs.x = scene->mSpline.mPos.x * scene->mSpline.mValue;
        ofs.y = scene->mSpline.mPos.y * scene->mSpline.mValue;
        ofs.z = lbl_eu_8066B0DC;
        ml::CVec3 ang;
        ang.y = -(nw4r::math::Atan2FIdx(diff.x, -diff.z) * 0.024543693f);
        ang.x = nw4r::math::Atan2FIdx(diff.y, nw4r::math::FSqrt(diff.x * diff.x + diff.z * diff.z)) *
                    0.024543693f;
        ml::CMat34 rot;
        CERotXMatrix(rot.mtx, ang.x);
        CERotYConcat(&rot, ang.y);
        ofs = EffFxMulPoint(rot, ofs);
        scene->field_0xac = scene->field_0x124 + ofs;
    } else {
        // No aim object: ease from vecA to vecB over the table's frame count.
        ToneTable* tbl = scene->field_0x0c->mToneTable;
        if (tbl != NULL) {
            if (lbl_eu_8066B0DC < scene->field_0x1c && tbl->mFadeFrames != 0) {
                f32 t = scene->field_0x1c / u16ToF_b0e8(tbl->mFadeFrames);
                scene->field_0xac = (vecB - vecA) * (lbl_eu_8066B0D8 - t) + vecA;
            } else {
                scene->field_0xac = vecB;
            }
        } else {
            scene->field_0xac = vecB;
        }
    }

    // Re-express the result in the inverse of the local matrix.
    ml::CMat34 inv;
    scene->field_0x130.invert(&inv);
    scene->field_0xac = EffFxMulPoint(inv, scene->field_0xac);
}

// Non-aim update: accumulate the scaled sub-object direction into field_0xac.
static inline void EffFxDriftScene(EffectScene* scene) {
    f32 scale = scene->mScalar.mValue * scene->field_0x18;
    if (scale != lbl_eu_8066B0DC) {
        CSchedule* mf = scene->mSchedule;
        ml::CVec3 v = scene->field_0xd0 * scale;
        if (mf->HasScale()) {
            v.x *= mf->mScale.x;
            v.y *= mf->mScale.y;
            v.z *= mf->mScale.z;
        }
        nw4r::math::VEC3Add(scene->field_0xac, scene->field_0xac, v);
    }
}

// Target 4: per-frame position update. Both branches are inline helpers in
// retail: their locals sit in ascending declaration order at the bottom of the
// frame (vecA 0x8, vecB 0x14, diff 0x20, ofs 0x2c, ang 0x38), the layout MWCC
// gives inlined callee locals, while the pull block's toA/toB land with the
// nested-inline temporaries.
void EffectScene::EffFxUpdateSceneAim() {
    CEffectObj* sub = this->field_0x0c;
    if (!EffFxIsAimClass(sub)) {
        EffFxDriftScene(this);
        return;
    }

    EffFxAimScene(this);
}
void EffectScene::EffFxAccumToneVec() {
    CEffectObj* sub = this->field_0x0c;
    ToneNode* t = (ToneNode*)sub->mSampleData;
    if (t) {
        f32 scale = this->field_0x18 * (t->field_0x08 / 30.0f);
        if (scale != lbl_eu_8066B0DC) {
            ml::CVec3 v;
            u32 c1, c2, c3;
            c1 = (u32)(s32)t->field_0x00 ^ 0x80000000u;
            v.x = scale * (f32)(s32)(c1 ^ 0x80000000u);
            c2 = (u32)(s32)t->field_0x02 ^ 0x80000000u;
            v.y = scale * (f32)(s32)(c2 ^ 0x80000000u);
            c3 = (u32)(s32)t->field_0x04 ^ 0x80000000u;
            v.z = scale * (f32)(s32)(c3 ^ 0x80000000u);
            if (t->field_0x06 == 0) {
                nw4r::math::VEC3Scale((nw4r::math::VEC3*)&v, (nw4r::math::VEC3*)&v,
                                      this->field_0x10);
            }
            // retail materializes (bit != 0) as -bit|bit >> 31 (neg/or/srwi)
            u32 bit;
            CSchedule* m = this->mSchedule;
            bit = m->field_0x00.b11;
            u32 cond = (u32)(-bit | bit) >> 31;
            if (cond) {
                v.x *= m->mScale.x;
                v.y *= m->mScale.y;
                v.z *= m->mScale.z;
            }
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&this->field_0xb8,
                                (nw4r::math::VEC3*)&this->field_0xb8,
                                (nw4r::math::VEC3*)&v);
        }
    }
}

// Target 9: pull a sub-object's aligned direction, scale it and fold into b8.
void EffectScene::EffFxAccumSubObjDir(Vec* p1) {
    // Declared first (C style): retail gives the node r30 and the refresh mode r29.
    EffectNode* node;
    CEffectObj* sub = this->field_0x0c;
    if (EffFxIsAimClass(sub)) return;
    u8* pf = sub->mSplineData;
    if (!pf) return;
    u8 r = pf ? *(volatile u8*)(pf - 0xf) : 0;
    if (this->field_0x18 <= lbl_eu_8066B0DC) r = 0;
    if (this->field_0x10 <= lbl_eu_8066B0D8) r = 3;
    lytBindRefreshPlayer(&this->mBind);
    if (r != 0) {
        node = SchedNode_FetchByIndex((s16)this->field_0x04);
        if (r & 2) lytBindRefreshMatrix(&this->mBind, node);
        if (r & 1) lytBindRefreshTrans(&this->mBind, node);
    }
    f32 gain = this->mSpline.mValue * this->field_0x18;
    if (gain == lbl_eu_8066B0DC) return;
    ml::CVec3 pos = EffFxMtxMulVec(this->mBind.mMtx.mtx, this->mSpline.mPos);
    const ml::CVec3& prev = *(const ml::CVec3*)p1;
    if (pos == prev) return;
    ml::CVec3 step;
    ml::CVec3 dir = pos - prev;
    // Through a reference: retail keeps &dir in a saved register across the
    // normalize call and reuses it for the scale.
    ml::CVec3& d = dir;
    d.normalizeSub();
    ml::CVec3::scale(step, d, gain);
    nw4r::math::VEC3Add(this->field_0xb8, this->field_0xb8, step);
}
void EffectScene::EffFxTestSegmentRegionA(const Vec* p2, const Vec* p3) {
    if (((SceneFlagBits*)&this->field_0x06)->b8) return;
    Vec res;
    Vec out;
    PSMTXMultVec(this->field_0x160.mtx, this->field_0xc4, &out);
    res = out;
    if (!EffFxSegmentRegionTest((void*)this, (Vec*)p2, (Vec*)p3, &res)) return;
    this->field_0x06 = (u16)(this->field_0x06 | 0x300);
    u32* sub = (u32*)this->field_0x0c;
    u8* fo = (u8*)(sub[0x3b]);
    if (fo == 0) return;
    s32 v = (fo != 0) ? *(fo - 0xa) : 0;
    if (v == 0) return;
    // Volatile stores pin the constant float load ahead of the flag update
    // (retail order: lhz, lfs, rlwinm, sth, stfs); clears 0x4000.
    u16 flags = this->field_0x06;
    f32 z = lbl_eu_8066B0DC;
    *(volatile u16*)&this->field_0x06 = (u16)(flags & ~0x4000);
    *(volatile f32*)&this->field_0x1c = z;
}
void EffectScene::EffFxTestSegmentRegionB(const Vec* p2, const Vec* p3) {
    CEffectObj* sub = this->field_0x0c;
    if (EffFxIsAimClass(sub)) return;
    u8* fo = sub->mSplineData;
    if (fo == 0) return;
    u8 b = fo ? *(fo - 0xd) : 0;
    if (!b) return;
    Vec res;
    Vec out;
    PSMTXMultVec(this->mBind.mMtx.mtx, this->mSpline.mPos, &out);
    res.x = out.x;
    res.y = out.y;
    res.z = out.z;
    if (!EffFxSegmentRegionTest((void*)this, (Vec*)p2, (Vec*)p3, &res)) return;
    // Volatile stores pin the flag update between the constant load and the
    // final float store (retail order: lhz, lfs, rlwinm, sth, stfs).
    u16 flags = this->field_0x06;
    f32 z = lbl_eu_8066B0DC;
    *(volatile u16*)&this->field_0x06 = (u16)(flags & ~0x4000);
    *(volatile f32*)&this->field_0x1c = z;
}

// Segment-vs-point containment: when a == b the segment degenerates to the
// point a and the test is a radius check (squared distance vs threshold).
// Otherwise pick the dominant axis of |b - a| and range-test c along it.
s32 EffFxSegmentRegionTest(void* scene, Vec* a, Vec* b, Vec* c) {
    ml::CVec3 len;
    if (*(const ml::CVec3*)a == *(const ml::CVec3*)b) {
        ml::CVec3 diff;
        ml::CVec3::sub(diff, *(const ml::CVec3*)a, *(const ml::CVec3*)c);
        return nw4r::math::VEC3LenSq((const nw4r::math::VEC3*)&diff) <= 0.05f;
    }
    len.x = ml::math::abs(b->x - a->x);
    len.y = ml::math::abs(b->y - a->y);
    len.z = ml::math::abs(b->z - a->z);
    if (len.y < len.x) {
        if (len.z < len.x) {
            // X dominant
            if (a->x <= c->x && c->x <= b->x) return 1;
            if (b->x <= c->x && c->x <= a->x) return 1;
            return 0;
        }
    } else if (len.z < len.y) {
        // Y dominant
        if (a->y <= c->y && c->y <= b->y) return 1;
        if (b->y <= c->y && c->y <= a->y) return 1;
        return 0;
    }
    // Z dominant
    if (a->z <= c->z && c->z <= b->z) return 1;
    if (b->z <= c->z && c->z <= a->z) return 1;
    return 0;
}

// Target 2: us-804d22b4 - if field_0x1c <= 0.0f, clear bit 15 (0x8000) of field_0x06
// A bitfield clear reproduces the exact wrap mask (same pattern as
// CScheduleFlags::b15 in code_804E36DC.cpp).
void EffectScene::EffFxCondClearFlag15() {
    if (lbl_eu_8066B0DC < this->field_0x1c) return;
    ((EffectSceneFlags*)&this->field_0x06)->b15 = 0;
}

// us-804d22d4
void EffectScene::EffFxNormalizeDirDelta(const ml::CVec3* a, const ml::CVec3* b) {
    // Direction b - a. If every component already lies inside [c1, c2] the
    // stored direction is left untouched; otherwise it is renormalized (or
    // zeroed when it has no length) and written to field_0x190.
    ml::CVec3 out = *b - *a;
    if (out.x < -0.0001f || 0.0001f < out.x ||
        out.y < -0.0001f || 0.0001f < out.y ||
        out.z < -0.0001f || 0.0001f < out.z) {
        if (out.x * out.x + out.y * out.y + out.z * out.z == lbl_eu_8066B0DC) {
            out = ml::CVec3::zero;
        } else {
            PSVECNormalize((const Vec*)&out, (Vec*)&out);
        }
        *(ml::CVec3*)&this->field_0x190 = out;
    }
}

// TK EffFxSetupSceneMatrices: builds a stack matrix + vector, feeds child position/type
// helpers, sets a flag bit from field_0x1d8, then posts updates.
// name-guess: sets up axis rotation, inherit dir, light colour and the matrix pair.
void EffectScene::EffFxSetupSceneMatrices(Vec* p1, Vec* p3) {
    u32 type = this->field_0x0c->GetBlendMode();
    nw4r::math::MTX34 stackA;
    Vec stackB;
    cfCam_nopCtorSlot(&stackA);
    noopAnimVec3(&stackB);
    this->EffFxSetupAxisRotation(&stackA.mtx, type, p3);
    this->EffFxComputeInheritDir(&stackB, type);
    this->EffFxUpdateLightColor(&this->field_0x1cc, p1);
    ((SceneFlagBits*)&this->field_0x06)->b10 = this->field_0x1d8 != lbl_eu_8066B0DC;
    this->EffFxSetupMatrixPair(&this->field_0x19c.mtx, &this->field_0x1dc, type, p1,
                  &stackA.mtx, &stackB);
    if (this->field_0x32c) {
        this->EffFxApplySceneMatrix((CFBC8Target*)this->field_0x32c, &this->field_0x19c, &stackB, (const f32*)&this->field_0x1cc, (this->mSchedule)->GetField5C() != 0);
    }
}

// The retail calls these as real functions; -inline auto would otherwise fold
// the stub bodies into the callers (the retail never inlines them).
s32 CEffectObj::GetBlendMode() const {
    return mBlendMode;
}

u32 CSchedule::GetField5C() const { return field_0x5c; }

// Target 2: us-804d24fc - drive the attached light (field_0x330) when the
// sub-object has a tone table (field_0x110). The 0x29c/0x2a0/0x2a4 values are
// type-punned floats; 0x2a4 is truncated to an int mode.
void EffectScene::EffFxDriveAttachedLight(Vec* p) {
    if (this->field_0x330 != 0 && this->field_0x0c->mRandVecData != 0) {
        ((CETrailLight*)this->field_0x330)->Drive(p, (s32)this->mRandVec.mVec.z, (CETrailLightParam*)&this->field_0x1cc, this->mRandVec.mVec.x, this->mRandVec.mVec.y);
    }
}

// Target 5: us-804d255c - if field_0x328 != 0 and field_0x18 > 0.0f, set bit 6 (0x40) of field_0x06
void EffectScene::EffFxArmNodeFlag40() {
    if (this->field_0x328 == 0) return;
    if (this->field_0x18 <= lbl_eu_8066B0DC) return;
    this->field_0x06 |= 0x40;
}
void EffectScene::EffFxTransformStoredDir(Vec* out) {
    // Volatile pins the word load order (x then y) and keeps z's load after
    // the first two stores, matching retail's pipelined copy.
    u32 vx = *(u32*)&this->field_0xac.x;
    u32 vy = *(u32*)&this->field_0xac.y;
    ((IVec3*)out)->y = vy;
    ((IVec3*)out)->x = vx;
    ((IVec3*)out)->z = *(u32*)&this->field_0xac.z;
    Vec shifted;
    Vec res;
    PSMTXMultVec(this->field_0x130.mtx, out, &res);
    shifted.x = res.x;
    shifted.y = res.y;
    shifted.z = res.z;
    *(IVec3*)out = *(const IVec3*)&shifted;
    nw4r::math::VEC3Add((nw4r::math::VEC3*)out, (const nw4r::math::VEC3*)out,
                        (const nw4r::math::VEC3*)&this->field_0xb8);
}

// out = m * out, through a temporary (PSMTXConcat cannot write its input).
static inline void EffFxPreConcat(Mtx out, const Mtx m) {
    Mtx conc;
    PSMTXConcat(m, out, conc);
    *(MtxCopy*)out = *(MtxCopy*)conc;
}

// Target 2: identity-fill then per-type axis/rotation setup from the sub-object.
void EffectScene::EffFxSetupAxisRotation(Mtx* a, u32 type, Vec* p3) {
    Mtx& out = *a;
    // Direct global→out copy; retail emits the chunked lwz/stw pair pattern.
    *(ml::CMat34*)&out = ml::CMat34::identity;
    switch (type) {
    case 0:
    case 1:
    case 6:
    case 7:
        if (this->mPosDir.mPos.z) CERotZMatrix(out, this->mPosDir.mPos.z);
        break;
    case 2:
    case 3:
    case 8:
    case 9:
        CERotEulerOrder(&out, this->mPosDir.mPos, this->field_0x0c->mRotOrder);
        break;
    case 4:
    case 10: {
        Vec v;
        v.x = this->mPosDir.mPos.x;
        v.y = 1.57f + this->mPosDir.mPos.y;
        v.z = this->mPosDir.mPos.z;
        CERotEulerOrder(&out, &v, this->field_0x0c->mRotOrder);
        f32 yaw = atan2f(p3->x, p3->z);
        f32 lenSq = p3->x * p3->x + p3->z * p3->z;
        v.y = yaw;
        f32 len = sqrt(lenSq);
        f32 pitch = atan2f(p3->y, len);
        v.z = 0.0f;
        v.x = -pitch;
        Mtx m2;
        CERotEulerXYZ(&m2, &v);
        EffFxPreConcat(out, m2);
        break;
    }
    case 5: {
        ml::CVec3 v;
        v = this->mPosDir.mPos;
        CERotEulerOrder(&out, v, this->field_0x0c->mRotOrder);
        f32 yaw = atan2f(p3->x, p3->z);
        f32 lenSq = p3->x * p3->x + p3->z * p3->z;
        v.y = yaw;
        f32 len = sqrt(lenSq);
        f32 pitch = atan2f(p3->y, len);
        v.z = 0.0f;
        v.x = -pitch;
        Mtx m2;
        CERotEulerXYZ(&m2, v);
        EffFxPreConcat(out, m2);
        break;
    }
    }
}
void EffectScene::EffFxComputeInheritDir(Vec* out, u32 type) {
    // Retail copies the punned float words y-before-x.
    *(ml::CVec3*)out = this->mRandVec.mVec;
    switch (EffFxSubClass(this->field_0x0c)) {
    case 0:
    case 9:
    case 10:
    case 11: {
        CEffectObj* sub = this->field_0x0c;
        if (!sub->mObjFlags.mBit10 && sub->mObjFlags.mEmitType) {
            if (this->mSlots.mSlot0C >= 0) {
                U16Pair* p = (U16Pair*)SchedRes_EntryByIndex((CResEntry*)this->mSchedule->field_0x0c,
                                                              this->mSlots.mSlot0C);
                s32 ib = p->b;
                s32 ia = p->a;
                out->x = out->x * (f32)ib;
                out->y = out->y * (f32)ia;
            } else if (this->mSlots.mSlot0E >= 0) {
                U16Pair* p = (U16Pair*)SchedRes_EntryByIndex((CResEntry*)this->mSchedule->field_0x0c,
                                                              this->mSlots.mSlot0E);
                s32 ib = p->b;
                s32 ia = p->a;
                out->x = out->x * (f32)ib;
                out->y = out->y * (f32)ia;
            }
            out->z = lbl_eu_8066B0DC;
        }
        break;
    }
    case 8: {
        // One constant load, three stores (retail CSEs the lfs).
        f32 v = lbl_eu_8066B0D8;
        out->x = v;
        out->y = v;
        out->z = v;
        break;
    }
    }
    if ((u32)(type - 3) <= 2 || (u32)(type - 9) <= 1) {
        // Swap y/z; retail stores the y slot first.
        f32 fy = out->y;
        out->y = out->z;
        out->z = fy;
    }
    CSchedule* mat = this->mSchedule;
    if (mat->HasScale()) {
        u8* m = this->field_0x0c->mAnimAData;
        s32 b = m ? m[-0xe] : 0;
        if (b != 0xb) {
            out->x *= mat->mScale.x;
            out->y *= mat->mScale.y;
            out->z *= mat->mScale.z;
        }
    }
}

// The node is oriented by the ground tilt or the camera basis. Inline: retail
// materialises this result before the keep-local || (its `li 1` sits in the
// first block of the test).
static inline bool EffFxIsOriented(BOOL grounded, BOOL faceCamera) {
    return grounded || faceCamera;
}
void EffectScene::EffFxSetupMatrixPair(Mtx* a, Mtx* b, s32 type, Vec* p1,
                   Mtx* spA, Vec* spB) {
    // Builds the node's local matrix `a` (basis * scale, parent, ground tilt,
    // camera basis, this-local inverse, offset) and the parent-combined `b`.
    EffObjFlags fb = this->field_0x0c->mObjFlags;
    if (fb.mEmitType) {
        type = fb.mBit10 ? 8 : 2;
    }
    Mtx ground;
    BOOL grounded = EffFxAlignToGround(this->field_0x0c, p1, &ground);
    Mtx camBasis;
    BOOL faceCamera = EffFxCameraBasis(this, type, camBasis);
    BOOL local = TRUE;
    bool keep = EffFxIsOriented(grounded, faceCamera) || EffFxTypeKeepsLocal(type);
    if (!keep && EffFxSubClass(this->field_0x0c) != 1) {
        local = FALSE;
    }
    // Base orientation: identity for the camera/ground types, a 90-degree X
    // turn for the lying types (signed compare ladder on the s32 type).
    switch (type) {
    case 0:
    case 1:
    case 2:
    case 6:
    case 7:
    case 8:
        SysCacheStoreIdentityMat((ml::CMat34*)a);
        break;
    case 3:
    case 4:
    case 5:
    case 9:
    case 10:
        cerandRotateX90Wrapper(*a);
        break;
    }
    PSMTXScaleApply(*a, *a, spB->x, spB->y, spB->z);
    if (this->mScale.mFlags.mMode != 0) {
        Vec ofs;
        ofs.x = this->mScale.mVecScale.x;
        ofs.y = this->mScale.mVecScale.y;
        ofs.z = this->mScale.mVecScale.z;
        if (EffResParam(this->field_0x0c->mScaleData, -4, 0) == 0) {
            CSchedule* mat = this->mSchedule;
            if (mat->field_0x00.b11 &&
                EffResParam(this->field_0x0c->mAnimAData, -0xe, 0) != 0xb) {
                ofs.x *= mat->mScale.x;
                ofs.y *= mat->mScale.y;
                ofs.z *= mat->mScale.z;
            }
        } else {
            ofs.x *= spB->x;
            ofs.y *= spB->y;
            ofs.z *= spB->z;
        }
        (*a)[0][3] += ofs.x;
        (*a)[1][3] += ofs.y;
        (*a)[2][3] += ofs.z;
    }
    if (!EffFxMtxIsIdentity(*spA)) {
        Mtx tmp;
        PSMTXConcat(*spA, *a, tmp);
        *(MtxCopy*)a = *(MtxCopy*)&tmp;
    }
    if (grounded && !EffFxMtxIsIdentity(ground)) {
        Mtx tmp;
        PSMTXConcat(ground, *a, tmp);
        *(MtxCopy*)a = *(MtxCopy*)&tmp;
    }
    if (faceCamera) {
        Mtx tmp;
        PSMTXConcat(camBasis, *a, tmp);
        *(MtxCopy*)a = *(MtxCopy*)&tmp;
    }
    if (local) {
        // Rotate into the this-local frame (inverse of field_0x130's basis).
        Mtx tmp;
        Mtx rot;
        *(MtxCopy*)&rot = *(MtxCopy*)&this->field_0x130;
        rot[0][3] = rot[1][3] = rot[2][3] = 0.0f;
        PSMTXInverse(rot, rot);
        PSMTXConcat(rot, *a, tmp);
        *(MtxCopy*)a = *(MtxCopy*)&tmp;
    }
    (*a)[0][3] += this->field_0xac.x;
    (*a)[1][3] += this->field_0xac.y;
    (*a)[2][3] += this->field_0xac.z;
    Mtx world;
    PSMTXConcat(this->field_0x130.mtx, *a, world);
    *(MtxCopy*)a = *(MtxCopy*)&world;
    (*a)[0][3] += this->field_0xb8.x;
    (*a)[1][3] += this->field_0xb8.y;
    (*a)[2][3] += this->field_0xb8.z;
    // A this-local node already carries the this basis in `a`, so the parent
    // matrix is taken as is; otherwise it is moved into the this frame.
    if (!local) {
        Mtx parent;
        PSMTXConcat(this->field_0x130.mtx, *spA, parent);
        *(MtxCopy*)b = *(MtxCopy*)&parent;
    } else {
        *(MtxCopy*)b = *(MtxCopy*)spA;
    }
    (*b)[0][3] = ((ml::CMat34*)a)->getTranslation().x;
    (*b)[1][3] = ((ml::CMat34*)a)->getTranslation().y;
    (*b)[2][3] = ((ml::CMat34*)a)->getTranslation().z;
}
void EffectScene::EffFxUpdateLightColor(f32* out, Vec* p1) {
    // Final RGBA (0..1) for the node: base colour, tinted by the light under
    // the node, run through the colour animation, with a distance fade on alpha.
    CSchedule* obj = this->mSchedule;
    // Retail materializes the gate bit as -bit|bit >> 31 before branching.
    u32 gbit = obj->field_0x00.b14;
    u32 gate = (u32)(-(s32)gbit | gbit) >> 31;
    if (!gate) {
        out[0] = 0.0f;
        out[1] = 0.0f;
        out[2] = 0.0f;
        out[3] = 0.0f;
        return;
    }
    ml::CCol4 base = obj->mColor;
    u8* mat = this->field_0x0c->mColorData;
    if (mat != NULL && EffResParam(mat, -0x1b, 0) != 0) {
        ml::CVec3 tint;
        if (EffFxSampleLightTint(this, p1, &tint)) {
            base.r *= tint.x;
            base.g *= tint.y;
            base.b *= tint.z;
        }
    }
    GXColor col ALIGN(4) = *this->mColor.TintColor(&base); // word-aligned: see EffFxSetNodeColor
    base.set(col.r, col.g, col.b, col.a);
    s32 alpha = base.a;

    alpha = EffFxFadeAlpha(this, p1, alpha);
    base.a = (u8)alpha;
    ((ml::CCol4*)out)->set(base.r / 255.0f, base.g / 255.0f, base.b / 255.0f, base.a / 255.0f);
}

// Applies the scene matrix `a` to the target: pushes color/alpha/flag state,
// decomposes the matrix (translation + normalized columns + euler rotation)
// and feeds each piece to the target through its virtual interface.
// Rotation of a placement matrix: strip scale from a non-identity matrix by
// normalizing each basis column, clamp the asin input of the decomposition into
// [-1, 1] and read the XYZ euler angles.
static inline void EffFxNormalizeColumns(ml::CMat34& m) {
    for (s32 i = 0; i < 3; i++) {
        nw4r::math::VEC3 col ALIGN(4)(m.m[0][i], m.m[1][i], m.m[2][i]);
        f32 sq = nw4r::math::VEC3LenSq(&col);
        if (sq) {
            nw4r::math::VEC3Scale(&col, &col, 1.0f / nw4r::math::FSqrt(sq));
            m.m[0][i] = col.x;
            m.m[1][i] = col.y;
            m.m[2][i] = col.z;
        }
    }
}

static inline void EffFxMtxToRot(const ml::CMat34* a, ml::CVec3& rot) {
    ml::CMat34 m = *a;
    if (!EffFxMtxIsIdentity(m.mtx)) {
        EffFxNormalizeColumns(m);
    }
    if (m.m[2][0] > 1.0f || m.m[2][0] < -1.0f) {
        m.m[2][0] = (1.0f - ml::epsilon) * (f32)(s32)m.m[2][0];
    }
    m.getRotXYZ(rot);
}

void EffectScene::EffFxApplySceneMatrix(CFBC8Target* obj, const ml::CMat34* a, Vec* d, const f32* c, bool flag) {
    obj->setFlag(c[3]);
    obj->setAlpha(1.0f - c[3]);
    obj->unk1C(flag);

    ml::CVec3 rot;
    ml::CVec3 trans = a->getTranslation();
    obj->getXform()->pos = trans;
    EffFxMtxToRot(a, rot);
    obj->getXform()->rot = rot;
    obj->applyDir(d);
    obj->finish();
}

// Target 6: us-804d4308 - reset two placer color globals, set channel 0 material
// color to opaque white, then reset two more globals to -1.
void EffFxResetPlacerColors() {
    GXColor white = {0xff, 0xff, 0xff, 0xff};
    sCachedZMode = -1;
    sCachedTevMode = -1;
    GXSetChanMatColor(GX_COLOR0A0, white);
    sCachedMatColor = -1;
    sCachedTexGenCount = -1;
}

// Target 1: us-804d4354 - render the scene's quad: copy the node matrix and
// RGBA color from the scene, then depending on the sub-object class either
// concat the node matrix with the material matrix or (for tone-set classes)
// scale it to the framebuffer width; finally load texture matrices selected
// by the 0x258/0x25a texgen indices and emit a 4-vertex quad with byte-scaled
// UVs.
// Binds the scene's two texture slots (0x258 / 0x25a) with their scroll
// matrices; returns the number of texture coordinates in use.
static inline u8 EffFxLoadSceneTextures(EffectScene* scene, CTexLoader* loader) {
    u8 texgens = 0;
    if (scene->mSlots.mSlot0C >= 0) {
        SchedTexLoadCached(loader, scene->mSlots.mSlot0C, GX_TEXMAP0, (GXTexWrapMode)scene->field_0x0c->mTexWrap0);
        ml::CMat44 m = ml::CMat44::identity;
        if (scene->mQuad.mFlags.mMode & 1) {
            m.m[0][3] = scene->mQuad.mQuad.x;
            m.m[1][3] = scene->mQuad.mQuad.y;
        }
        GXLoadTexMtxImm((const float(*)[4])&m, GX_TEXMTX0, GX_MTX_2x4);
        texgens = 1;
    }
    if (scene->mSlots.mSlot0E >= 0) {
        SchedTexLoadCached(loader, scene->mSlots.mSlot0E, GX_TEXMAP1, (GXTexWrapMode)scene->field_0x0c->mTexWrap1);
        ml::CMat44 m2 = ml::CMat44::identity;
        if (scene->mQuad.mFlags.mMode & 2) {
            m2.m[0][3] = scene->mQuad.mQuad.z;
            m2.m[1][3] = scene->mQuad.mQuad.w;
        }
        GXLoadTexMtxImm((const float(*)[4])&m2, GX_TEXMTX1, GX_MTX_2x4);
        texgens++;
    }
    return texgens;
}
void EffectScene::EffFxRenderSceneQuad(void* res) {
    u32 convA;
    u32 convB;
    u8 texgens;

    if (!EffFxSceneCanDraw(this)) return;

    RenderNode* node = (RenderNode*)SchedNode_FetchSlotPtr(this->mIndex);
    node->mtx = this->field_0x19c;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * this->field_0x1cc), (u8)(255.0f * this->field_0x1d0),
                            (u8)(255.0f * this->field_0x1d4), (u8)(255.0f * this->field_0x1d8)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(this, node);

    RenderNode* node2 = (RenderNode*)SchedNode_FetchSlotPtr(this->mIndex);
    f32 c0 = lbl_eu_8066B0D8;
    f32 c1 = lbl_eu_8066B0D8;
    f32 c2 = lbl_eu_8066B0D8;
    f32 c3 = lbl_eu_8066B0D8;
    texgens = EffFxLoadSceneTextures(this, (CTexLoader*)res);
    if (texgens == 0) return;

    // Material tint bytes: retail reloads the sub-object pointer and
    // null-checks before every byte read, defaulting to 1.
    u8* pb = this->field_0x0c->mQuadData;
    if (pb) {
        u8* q = this->field_0x0c->mQuadData;
        convA = q ? q[-4] : 1;
        c0 = (f32)(u32)convA;
        q = this->field_0x0c->mQuadData;
        convB = q ? q[-3] : 1;
        c1 = (f32)(u32)convB;
        q = this->field_0x0c->mQuadData;
        convA = q ? q[-2] : 1;
        c2 = (f32)(u32)convA;
        q = this->field_0x0c->mQuadData;
        convB = q ? q[-1] : 1;
        c3 = (f32)(u32)convB;
    }

    if (sCachedTexGenCount != (s32)texgens) {
        GXSetNumTexGens(texgens);
        GXSetNumTevStages(texgens ? texgens : 1);
        switch (texgens) {
        case 0:
            GXSetVtxDesc(GX_VA_TEX0, GX_NONE);
            GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
            break;
        case 1:
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
            break;
        case 2:
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
            break;
        }
        sCachedTexGenCount = (s32)texgens;
    }
    u32 zbit = this->field_0x0c->mObjFlags.mBlob0E;
    u32 zb = (u32)(-(s32)zbit | zbit) >> 31;
    if ((s32)zb != sCachedZMode) {
        if (zb) {
            GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        } else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
        sCachedZMode = (s32)zb;
    }
    if (sCachedTevMode != 1) {
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        sCachedTevMode = 1;
    }
    if (*(u32*)&node2->col != sCachedMatColor) {
        const GXColor& color = node2->col;
        GXSetChanMatColor(GX_COLOR0A0, color);
        sCachedMatColor = *(u32*)&node2->col;
    }
    GXLoadPosMtxImm(node2->mtx.mtx, 0);
    switch (texgens) {
    case 1:
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition1x8(0);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition1x8(1);
        GXTexCoord2f32(c0, 0.0f);
        GXPosition1x8(2);
        GXTexCoord2f32(c0, c1);
        GXPosition1x8(3);
        GXTexCoord2f32(0.0f, c1);
        break;
    case 2:
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        GXPosition1x8(0);
        GXTexCoord2f32(0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition1x8(1);
        GXTexCoord2f32(c0, 0.0f);
        GXTexCoord2f32(c2, 0.0f);
        GXPosition1x8(2);
        GXTexCoord2f32(c0, c1);
        GXTexCoord2f32(c2, c3);
        GXPosition1x8(3);
        GXTexCoord2f32(0.0f, c1);
        GXTexCoord2f32(0.0f, c3);
        break;
    }
}

// Render-node snapshot for the chain strip: copy the scene matrix and byte
// color into the scene's render slot. Retail allocates the color temporaries
// after the strip's own colour temporaries, which puts this block in an inline.
static inline RenderNode* EffFxSnapshotRenderNode(EffectScene* scene) {
    RenderNode* node = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
    node->mtx = scene->field_0x19c;
    EffFxSetNodeColor(node, EffFxSceneColor(scene));
    return node;
}
void EffectScene::EffFxRenderChainStrip(s32 index) {

    if (!EffFxSceneCanDraw(this)) return;

    RenderNode* node = EffFxSnapshotRenderNode(this);
    EffFxApplyNodeSpace(this, node);

    SchedNode_FetchSlotPtr(this->mIndex);
    u8 texgens = EffFxLoadSceneTextures(this, (CTexLoader*)index);
    if (texgens == 0) return;

    if (sCachedTexGenCount != (s32)texgens) {
        GXSetNumTexGens(texgens);
        GXSetNumTevStages(texgens ? texgens : 1);
        switch (texgens) {
        case 0:
            GXSetVtxDesc(GX_VA_TEX0, GX_NONE);
            GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
            break;
        case 1:
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
            break;
        case 2:
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
            break;
        }
        sCachedTexGenCount = (s32)texgens;
    }
    u32 zbit = this->field_0x0c->mObjFlags.mBlob0E;
    u32 zb = (u32)(-zbit | zbit) >> 31;
    if ((s32)zb != sCachedZMode) {
        if (zb) {
            GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        } else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
        sCachedZMode = (s32)zb;
    }
    if (sCachedTevMode != 1) {
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        sCachedTevMode = 1;
    }

    // Walk the chain: each node adds one strip segment from the previous
    // edge to the node's edge, with texture coordinates from the scale
    // matrices.
    s16 count = this->field_0x0c->mNodeHead.field_0x0a;
    EffectScene* walk = this;
    // Function-scope locals: retail's frame holds one pair of coordinate
    // arrays shared by both cases, below the two edges, which sit together in
    // the arrays' size class as one 72-byte object.
    EffStripEdge edges[2]; // [0] previous node, [1] current node
    GXColor prevCol;
    GXColor nodeCol;
    f32 texA[18];
    f32 texB[18];
    EffFxStripEdgeFrom(&edges[0], this);
    prevCol = EffFxSceneColor(this);
    for (s16 i = 0; i < count; i++) {
        walk = (EffectScene*)SchedNode_FetchByIndex((s16)walk->field_0x02);
        if (walk == NULL) return;
        EffFxStripEdgeFrom(&edges[1], walk);
        nodeCol = EffFxSceneColor(walk);
        // Colours read through references: retail loads the red bytes as
        // plain temporaries and only green/blue/alpha through GXColor4u8's
        // parameters.
        const GXColor& from = prevCol;
        const GXColor& to = nodeCol;
        switch (texgens) {
        case 1:
            this->EffFxBuildScaleMatrix(texA, i, count, 0);
            GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT1, 6);
            GXPosition3f32(edges[0].left.x, edges[0].left.y, edges[0].left.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[0], texA[1]);
            GXPosition3f32(edges[1].left.x, edges[1].left.y, edges[1].left.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[9], texA[10]);
            GXPosition3f32(edges[0].center.x, edges[0].center.y, edges[0].center.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[3], texA[4]);
            GXPosition3f32(edges[1].center.x, edges[1].center.y, edges[1].center.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[12], texA[13]);
            GXPosition3f32(edges[0].right.x, edges[0].right.y, edges[0].right.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[6], texA[7]);
            GXPosition3f32(edges[1].right.x, edges[1].right.y, edges[1].right.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[15], texA[16]);
            break;
        case 2:
            this->EffFxBuildScaleMatrix(texA, i, count, 0);
            this->EffFxBuildScaleMatrix(texB, i, count, 1);
            GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT1, 6);
            GXPosition3f32(edges[0].left.x, edges[0].left.y, edges[0].left.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[0], texA[1]);
            GXTexCoord2f32(texB[0], texB[1]);
            GXPosition3f32(edges[1].left.x, edges[1].left.y, edges[1].left.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[9], texA[10]);
            GXTexCoord2f32(texB[9], texB[10]);
            GXPosition3f32(edges[0].center.x, edges[0].center.y, edges[0].center.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[3], texA[4]);
            GXTexCoord2f32(texB[3], texB[4]);
            GXPosition3f32(edges[1].center.x, edges[1].center.y, edges[1].center.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[12], texA[13]);
            GXTexCoord2f32(texB[12], texB[13]);
            GXPosition3f32(edges[0].right.x, edges[0].right.y, edges[0].right.z);
            GXColor4u8(from.r, from.g, from.b, from.a);
            GXTexCoord2f32(texA[6], texA[7]);
            GXTexCoord2f32(texB[6], texB[7]);
            GXPosition3f32(edges[1].right.x, edges[1].right.y, edges[1].right.z);
            GXColor4u8(to.r, to.g, to.b, to.a);
            GXTexCoord2f32(texA[15], texA[16]);
            GXTexCoord2f32(texB[15], texB[16]);
            break;
        }
        edges[0] = edges[1];
        prevCol = nodeCol;
    }
}

// Per-type node-walk advance helpers (retail C-linkage names). Each advances
// the node chain one step; the render-dispatch (EffFxRenderDispatch) calls them with
// (node, arg). Stub bodies - separate targets (us-804d5a10 / 6260 / 6804 /
// 6cd4 / 720c / 7790).
// Trail-draw entry: same visibility gate as the other node-walk renderers,
// then optionally refresh the attached trail (field_0x328) from the scene
// matrix when the 0x200 flag is set, copy the node matrix/color and apply the
// material/framebuffer transforms, load texture matrices and sync GX state.
void EffectNode::EffFxRenderType8Trail(void* arg) {
    EffectScene* scene = (EffectScene*)this;

    if (!EffFxSceneCanDraw(scene)) return;
    if (scene->field_0x328 == 0) return;

    // Retail re-tests the trail pointer here (a second branch on the same compare).
    if (scene->field_0x328 != 0 && ((SceneFlagBits*)&scene->field_0x06)->b6) {
        // Rebuild the trail from four tone bytes hanging before the sample
        // table (each converted to float minus one), evaluated last to first.
        f32 w = (f32)(u8)EffResParam(scene->field_0x0c->mQuadData, -1, 1) - lbl_eu_8066B0D8;
        f32 z = (f32)(u8)EffResParam(scene->field_0x0c->mQuadData, -2, 1) - lbl_eu_8066B0D8;
        f32 y = (f32)(u8)EffResParam(scene->field_0x0c->mQuadData, -3, 1) - lbl_eu_8066B0D8;
        f32 x = (f32)(u8)EffResParam(scene->field_0x0c->mQuadData, -4, 1) - lbl_eu_8066B0D8;
        ml::CVec4 v(x, y, z, w);
        Trail_ReleaseLinks((CETrail*)scene->field_0x328);
        Trail_UpdateGeom((CETrail*)scene->field_0x328, &scene->field_0x19c.mtx,
                         &scene->mQuad.mQuad, &v, scene->mRandVec.mVec.x);
        ((SceneFlagBits*)&scene->field_0x06)->b6 = 0;
    }

    RenderNode* node = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
    node->mtx = scene->field_0x19c;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * scene->field_0x1cc), (u8)(255.0f * scene->field_0x1d0),
                            (u8)(255.0f * scene->field_0x1d4), (u8)(255.0f * scene->field_0x1d8)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(scene, node);

    u8 texgens = EffFxLoadSceneTextures(scene, (CTexLoader*)arg);

    // Z-mode cache: sub-object bit 0x100 disables the depth compare.
    u32 zbit = scene->field_0x0c->mObjFlags.mBlob0E;
    u32 zb = (u32)(-zbit | zbit) >> 31;
    if ((s32)zb != sCachedZMode) {
        if (zb) {
            GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        } else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
        sCachedZMode = (s32)zb;
    }

    switch ((u8)texgens) {
    case 0:
        if (sCachedTevMode != 0) {
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
            GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
            sCachedTevMode = 0;
        }
        if (sCachedTexGenCount != 0) {
            GXSetNumTexGens(0);
            GXSetNumTevStages(1);
            GXSetVtxDesc(GX_VA_TEX0, GX_NONE);
            GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
            sCachedTexGenCount = 0;
        }
        break;
    case 1:
        if (sCachedTevMode != 1) {
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
            GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
            sCachedTevMode = 1;
        }
        if (sCachedTexGenCount != 1) {
            GXSetNumTexGens(1);
            GXSetNumTevStages(1);
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
            sCachedTexGenCount = 1;
        }
        break;
    case 2:
        if (sCachedTevMode != 1) {
            GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
            GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
            sCachedTevMode = 1;
        }
        if (sCachedTexGenCount != 2) {
            GXSetNumTexGens(2);
            GXSetNumTevStages(2);
            GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
            GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
            sCachedTexGenCount = 2;
        }
        break;
    default:
        break;
    }

    RenderNode* node2 = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
    Trail_DrawStrip((CETrail*)scene->field_0x328, texgens, &node2->col.r);
}
void EffectNode::EffFxRenderTypeCWalk(void* res) {
    EffectScene* scene = (EffectScene*)this;
    if (!EffFxSceneCanDraw(scene)) return;

    RenderNode* node = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
    node->mtx = scene->field_0x19c;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * scene->field_0x1cc), (u8)(255.0f * scene->field_0x1d0),
                            (u8)(255.0f * scene->field_0x1d4), (u8)(255.0f * scene->field_0x1d8)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(scene, node);

    RenderNode* drawn = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
    ml::CVec3 pos = drawn->mtx.getTranslation();
    ml::CVec3 size;
    size.x = scene->mRandVec.mVec.x;
    size.y = scene->mRandVec.mVec.y;
    size.z = scene->mRandVec.mVec.z;
    if (!EffFxSubScreenSpace(scene->field_0x0c)) {
        if (!this->EffFxProjectWorldToScreen(pos, size)) return;
    }

    // Spin angle from the scene time, wrapped into [0, 360).
    f32 ang;
    if (((SceneFlagBits*)&scene->field_0x06)->b7) {
        ang = 3.0f * scene->field_0x10;
    } else {
        ang = -3.0f * scene->field_0x10;
    }
    while (ang < lbl_eu_8066B0DC) ang += 360.0f;
    while (360.0f <= ang) ang -= 360.0f;

    s32 additive = EffResFlag(scene->field_0x0c->mSlotsData, -2);

    TexMtxSrc src;
    EffFxInitTexMtxSrc(scene, &src, res);
    CSchedule* mat = scene->mSchedule;
    drawScreenMarker(mat->field_0x10, &pos, &scene->field_0x1cc, &size,
                     !EffFxSubScreenSpace(scene->field_0x0c), additive, &src, ang,
                     scene->mRandVec.mVec.z, scene->mPosDir.mPos.z);
}
void EffectNode::EffFxRenderType5Walk(void* res) {
    EffectScene* scene = (EffectScene*)this;
    if (!EffFxSceneCanDraw(scene)) return;

    RenderNode* node = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
    node->mtx = scene->field_0x19c;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * scene->field_0x1cc), (u8)(255.0f * scene->field_0x1d0),
                            (u8)(255.0f * scene->field_0x1d4), (u8)(255.0f * scene->field_0x1d8)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(scene, node);

    s32 additive = EffResFlag(scene->field_0x0c->mSlotsData, -2);
    TexMtxSrc src;
    EffFxInitTexMtxSrc(scene, &src, res);
    ml::CVec3 pos = scene->field_0x19c.getTranslation();
    drawGradBands(scene->mSchedule->field_0x10, &pos, &scene->mRandVec.mVec,
                  (TexDrawSize*)&scene->field_0x1cc, (void*)additive, &src);
}
void EffectNode::EffFxRenderType6Walk(void* res) {
    EffectScene* scene = (EffectScene*)this;
    if (!EffFxSceneCanDraw(scene)) return;

    RenderNode* node = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
    node->mtx = scene->field_0x19c;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * scene->field_0x1cc), (u8)(255.0f * scene->field_0x1d0),
                            (u8)(255.0f * scene->field_0x1d4), (u8)(255.0f * scene->field_0x1d8)};
    EffFxSetNodeColor(node, col);

    EffFxApplyNodeSpace(scene, node);

    RenderNode* drawn = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
    f32 alpha = scene->mRandVec.mVec.x;
    f32 alphaMax = scene->mRandVec.mVec.y;
    ml::CVec3 pos = drawn->mtx.getTranslation();
    if (!EffFxSubScreenSpace(scene->field_0x0c)) {
        if (!this->EffFxProjectWorldToScreen(pos, NULL)) return;
    }
    s32 additive = EffResFlag(scene->field_0x0c->mSlotsData, -2);

    TexMtxSrc src;
    EffFxInitTexMtxSrc(scene, &src, res);
    blitTexQuad(scene->mSchedule->field_0x10, &pos,
                (TexDrawSize*)&scene->field_0x1cc, alpha, alphaMax, (void*)additive, &src);
}
void EffectNode::EffFxRenderType4Walk(void* res) {
    EffectScene* scene = (EffectScene*)this;
    if (!EffFxSceneCanDraw(scene)) return;

    // Drive the attached randomizer with the normalized scene time while a
    // tone table is bound.
    if (scene->field_0x334 != NULL && scene->field_0x0c->mRandVecData != NULL) {
        f32 t = scene->field_0x18;
        if (lbl_eu_8066B0DC < scene->mRandVec.mVec.z) {
            t = t / scene->mRandVec.mVec.z;
        }
        ((CERandomizerSimple*)scene->field_0x334)->execute(t);
    }

    RenderNode* node = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
    node->mtx = scene->field_0x19c;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * scene->field_0x1cc), (u8)(255.0f * scene->field_0x1d0),
                            (u8)(255.0f * scene->field_0x1d4), (u8)(255.0f * scene->field_0x1d8)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(scene, node);

    if (scene->field_0x0c->mRandVecData != NULL) {
        RenderNode* drawn = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
        f32 alpha = scene->mRandVec.mVec.x;
        s32 mode = (s32)scene->mRandVec.mVec.y;
        ml::CVec3 pos = drawn->mtx.getTranslation();
        if (!EffFxSubScreenSpace(scene->field_0x0c)) {
            if (!this->EffFxProjectWorldToScreen(pos, NULL)) return;
        }
        s32 additive = EffResFlag(scene->field_0x0c->mSlotsData, -2);
        TexMtxSrc src;
        EffFxInitTexMtxSrc(scene, &src, res);
        drawMarkerEntry(scene->mSchedule->field_0x10, alpha, &pos,
                        (const TexDrawSize*)&scene->field_0x1cc, (const f32*)(s16)mode,
                        (void*)additive, &src, scene->field_0x334);
    }
}
void EffectNode::EffFxRenderType7Walk(void* res) {
    EffectScene* scene = (EffectScene*)this;
    if (!EffFxSceneCanDraw(scene)) return;

    RenderNode* node = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
    node->mtx = scene->field_0x19c;
    // Word-aligned color local: see EffFxSetNodeColor.
    GXColor col ALIGN(4) = {(u8)(255.0f * scene->field_0x1cc), (u8)(255.0f * scene->field_0x1d0),
                            (u8)(255.0f * scene->field_0x1d4), (u8)(255.0f * scene->field_0x1d8)};
    EffFxSetNodeColor(node, col);
    EffFxApplyNodeSpace(scene, node);

    // Gradient quad: only while a tone table is bound.
    if (scene->field_0x0c->mRandVecData != NULL) {
        RenderNode* drawn = (RenderNode*)SchedNode_FetchSlotPtr(scene->mIndex);
        if (drawn != NULL) {
            s32 mode = (s32)scene->mRandVec.mVec.x;
            ml::CVec3 pos = drawn->mtx.getTranslation();
            s32 additive = EffResFlag(scene->field_0x0c->mSlotsData, -2);
            TexMtxSrc src;
            EffFxInitTexMtxSrc(scene, &src, res);
            drawGradQuad(scene->mSchedule->field_0x10, (DrawQuad*)&scene->field_0x1cc,
                         mode, (void*)additive, &src);
        }
    }
}

// Projects a node's view-space point (and optional extent) to screen pixels
// through its scene's camera; takes the node as the walkers receive it.
s32 EffectNode::EffFxProjectWorldToScreen(Vec* outA, Vec* outB) {
    EffectScene* scene = (EffectScene*)this;
    // Points at or behind the camera plane (z >= 0 in view space) are culled.
    if (0.0f <= outA->z) return 0;
    f32 s = 1.0f / -outA->z;
    Mtx44 m;
    scene->mSchedule->field_0x10->copyProjMtx(m, -1);

    EffFxXformPoint(m, outA);
    outA->x *= s;
    outA->y *= s;
    f32 w = CDeviceVI::getRenderModeObj()->fbWidth;
    outA->x = (outA->x * 0.5f + 0.5f) * w;
    f32 y = (outA->y * -0.5f + 0.5f) * (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    outA->z = 0.0f;
    outA->y = y;

    if (outB != NULL) {
        EffFxXformPoint(m, outB);
        outB->x *= s;
        outB->y *= s;
        f32 w2 = CDeviceVI::getRenderModeObj()->fbWidth;
        outB->x = outB->x * w2;
        f32 y2 = outB->y * (f32)CDeviceVI::getRenderModeObj()->efbHeight;
        outB->z = 0.0f;
        outB->y = y2;
    }
    return 1;
}

// Target 6: build an 18-float matrix from two scale bytes (selected by i7)
// and two ints. A scales the B0E4 constant terms; B weights the direction
// terms built from i5 and the reciprocal of i6. Both 0x4330 conversion slots
// are initialized up front (retail stores the magic twice in the prologue).
void EffectScene::EffFxBuildScaleMatrix(f32* out, s32 i5, s32 i6, s32 i7) {
    u32 cB, cA;
    f32 A = 1.0f;
    f32 B = 1.0f;
    u8* p = this->field_0x0c->mQuadData;
    if (p != NULL) {
        if (i7 == 0) {
            cA = (u32)(p ? p[-4] : 1);
            A = (f32)(u32)cA;
            cB = (u32)(p ? p[-3] : 1);
            B = (f32)(u32)cB;
        } else {
            cA = (u32)(p ? p[-2] : 1);
            A = (f32)(u32)cA;
            cB = (u32)(p ? p[-1] : 1);
            B = (f32)(u32)cB;
        }
    }
    f32 inv = 1.0f / (f32)i6;
    out[0] = 0.0f;
    out[1] = B * ((f32)i5 * inv);
    out[2] = 0.0f;
    out[3] = 0.5f * A;
    out[4] = B * ((f32)i5 * inv);
    out[5] = 0.0f;
    out[6] = A;
    out[7] = B * ((f32)i5 * inv);
    out[8] = 0.0f;
    out[9] = 0.0f;
    out[10] = B * ((f32)i5 * inv + inv);
    out[11] = 0.0f;
    out[12] = 0.5f * A;
    out[13] = B * ((f32)i5 * inv + inv);
    out[14] = 0.0f;
    out[15] = A;
    out[16] = B * ((f32)i5 * inv + inv);
    out[17] = 0.0f;
}
