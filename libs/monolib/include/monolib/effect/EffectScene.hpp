#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/core/CSchedAnimItem.hpp"
#include "monolib/core/CLytBind.hpp"

// Master effect/scene object (0x338 bytes; the node pool in code_804DEDA8 is
// allocated in 0x338 strides). Field offsets are recovered from the retail
// accesses in code_804CC2B8 / code_804C8718.

struct CEffectObj;
struct CSchedule;
class CFBC8Target;   // EffFxApplySceneMatrix target (code_804CC2B8.cpp)
class CETrail;
struct CETrailLight;
class CERandomizerSimple;

// Transforms a point (the effect units pass the matrix as a plain Mtx here).
static inline ml::CVec3 EffFxMtxMulVec(const Mtx m, const ml::CVec3& v) {
    Vec out;
    PSMTXMultVec(m, v, &out);
    ml::CVec3 ret;
    ret.x = out.x;
    ret.y = out.y;
    ret.z = out.z;
    return ret;
}

// Emission packet: built by EffObj_EmitUpdate, applied to a node by
// EffFxSetupSceneXforms.
struct SrcMtx {
    ml::CVec3 mPos;       // 0x00: emit position
    ml::CVec3 mTarget;    // 0x0c: aim position
    ml::CVec3 mDir;       // 0x18: emit direction
    ml::CMat34 mPosMtx;   // 0x24: emitter matrix
    ml::CMat34 mTargetMtx; // 0x54: aim matrix
};

// Bitfield views of the u16 flag word at offset 0x06. MWCC allocates bitfields
// MSB-first, so the first declared member is bit 15 (0x8000). Reads emit the
// rotate-form rlwinm (extrwi) MWCC uses for bitfield access.
struct SceneFlagBits {
    u16 b15 : 1;   // bit 15
    u16 b14 : 1;   // 0x4000
    u16 b13 : 1;   // 0x2000
    u16 b12 : 1;   // 0x1000
    u16 b11 : 1;   // 0x0800
    u16 b10 : 1;   // 0x0400
    u16 b9 : 1;    // 0x0200
    u16 b8 : 1;    // 0x0100
    u16 b7 : 1;    // 0x0080
    u16 b6 : 1;    // 0x0040
    u16 : 4;       // bits 5..2
    u16 b1 : 1;    // 0x0002
    u16 : 1;       // bit 0

    bool isB15() const { return b15; }
    bool isB9() const { return b9; }
};


struct EffectScene {
    s16 mIndex;              // 0x00: pool index, stamped on claim (-1 = free)
    s16 field_0x02;
    union {
        struct {
            s16 field_0x04;
            union {
                u16 field_0x06;      // flags bitfield
                SceneFlagBits flags;
            };
        };
        struct {
            u32 : 16;
            u32 : 1;
            u32 b17 : 1;         // 0x06 bit 1, in a 0x04-based u32 container
            u32 : 14;
        };
    };
    CSchedule* mSchedule;    // 0x08: owning schedule
    CEffectObj* field_0x0c; // effect object the node was spawned from
    // The alignment is inferred: retail compiles most of its readers (EffObj_Update,
    // EffObj_EmitUpdate, EffFxInitSceneFromSrc) without the IR optimizer.
    f32 field_0x10 ALIGN(4); // 0x10 scene time
    f32 field_0x14;          // 0x14 time scale (randomized by the tone table)
    f32 field_0x18;
    f32 field_0x1c;          // 0x1c fade countdown
    f32 mSpawnTimers[32];    // 0x20: spawn countdown per child effect (CEffectObj::mTimerSlot)
    ml::CVec3 field_0xa0;    // 0xa0,0xa4,0xa8
    ml::CVec3 field_0xac;    // 0xac,0xb0,0xb4
    ml::CVec3 field_0xb8;    // 0xb8,0xbc,0xc0 (CVec3: PS-vector accumulate target)
    ml::CVec3 field_0xc4;    // 0xc4,0xc8,0xcc
    ml::CVec3 field_0xd0;    // 0xd0,0xd4,0xd8
    CLytBind mBind;          // 0xdc: spline-path bind (mMtx = bind transform)
    ml::CVec3 field_0x124;   // 0x124,0x128,0x12c
    ml::CMat34 field_0x130;  // 0x130..0x160 local matrix
    ml::CMat34 field_0x160;  // 0x160..0x190 target matrix
    Vec field_0x190;         // 0x190,0x194,0x198
    ml::CMat34 field_0x19c;  // 0x19c..0x1cc node matrix
    ml::CCol4 mCurColor;     // 0x1cc..0x1dc evaluated color
    ml::CMat34 field_0x1dc;  // 0x1dc..0x20c explicit bind matrix (CLytBind type 6)
    // Anim records driven by the node tick (EffFxAccumNodeWeight); see
    // CSchedAnimItem.hpp for the record layouts.
    CSchedAnimSpline mSpline;   // 0x20c: emitter path (mSplineData)
    CSchedAnimScalar mScalar;   // 0x238: scalar channel (mScalarData)
    CSchedAnimSlots mSlots;     // 0x24c: texture slots A/B (mSlotsData)
    CSchedAnimQuad mQuad;       // 0x25c: texture scroll, xy = texgen 0, zw = texgen 1
    CSchedAnimRandVec mRandVec; // 0x278: copied from the effect object when its blob is static
    CSchedAnimPosDir mPosDir;   // 0x2a8: mPos = rotation (radians) for EffFxSetupAxisRotation
    CSchedAnimColor mColor;     // 0x2e8
    CSchedAnimScale mScale;     // 0x310
    CETrail* field_0x328;            // trail (type 8)
    void* field_0x32c;
    CETrailLight* field_0x330;       // attached light (type 0xd)
    CERandomizerSimple* field_0x334; // randomizer (type 4)
    void EffFxSceneTickDispatch();
    void EffFxSetupSceneXforms(const SrcMtx* src);
    void EffFxApplySceneMatrix(CFBC8Target* obj, const ml::CMat34* a, Vec* d, const f32* c, bool flag);

    // Per-frame scene helpers (code_804CC2B8).
    void EffFxUpdateSceneAim();
    void EffFxAccumToneVec();
    void EffFxAccumSubObjDir(const ml::CVec3& prev);
    void EffFxTestSegmentRegionA(const ml::CVec3& from, const ml::CVec3& to);
    void EffFxTestSegmentRegionB(const ml::CVec3& from, const ml::CVec3& to);
    // Is `p` on the segment a..b, measured along its longest axis?
    s32 EffFxSegmentRegionTest(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& p);
    void EffFxCondClearFlag15();
    void EffFxNormalizeDirDelta(const ml::CVec3* a, const ml::CVec3* b);
    void EffFxSetupSceneMatrices(Vec* p1, Vec* p3);
    void EffFxDriveAttachedLight(Vec* p);
    void EffFxArmNodeFlag40();
    void EffFxTransformStoredDir(Vec* out);
    void EffFxSetupAxisRotation(ml::CMat34* a, u32 type, Vec* p3);
    void EffFxComputeInheritDir(Vec* out, u32 type);
    void EffFxSetupMatrixPair(ml::CMat34* a, ml::CMat34* b, s32 type, Vec* p1, ml::CMat34* spA, Vec* spB);
    void EffFxUpdateLightColor(f32* out, Vec* p1);
    void EffFxBuildScaleMatrix(f32* out, s32 i5, s32 i6, s32 i7);

    // Render-dispatch targets (called from renderDispatch, code_804D3F60).
    void EffFxRenderSceneQuad(void* res);
    void EffFxRenderChainStrip(s32 index);
    // Per-render-type node draws (code_804CC2B8), called per chain element.
    void EffFxRenderType8Trail(void* arg);
    void EffFxRenderTypeCWalk(void* res);
    void EffFxRenderType5Walk(void* res);
    void EffFxRenderType6Walk(void* res);
    void EffFxRenderType4Walk(void* res);
    void EffFxRenderType7Walk(void* res);
    s32 EffFxProjectWorldToScreen(Vec* outA, Vec* outB);
    void initStructLinks();
};

