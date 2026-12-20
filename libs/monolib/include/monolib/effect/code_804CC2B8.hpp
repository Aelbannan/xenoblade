#pragma once

#include <types.h>
#include "monolib/core/code_804DEDA8.hpp"
#include <revolution/MTX.h>
#include <nw4r/math/math_types.h>
#include "monolib/effect/EffectNode.hpp"
struct CLytBind;
struct CSchedule;

// Partial layouts for cross-TU data/helpers declared below (retail C-linkage
// pseudo-imports relocated from code_804CC2B8.cpp). Keep signatures/linkage
// identical - the names are the retail symbol names.
#include "monolib/effect/CETrail.hpp"

struct U16Pair {
    u16 a;
    u16 b;
};

struct EffectScene;
struct EffectInit;

// Real C++ entry points defined in code_804CC2B8.cpp.
void EffFxInitStructLinks(EffectScene* self);
void EffFxRenderDispatch(EffectInit* self, void* arg);
void EffFxEmptyStub();

// C-linkage imports
extern "C" f32 lbl_eu_8066B0D8;
// .sdata2 pools: code_804CC2B8 owns 0x8066B0D8..0x8066B140, code_804D3F60
// 0x8066B140..0x8066B158; 0x8066B158.. is CETrail's (all literals).
extern "C" const u8 sEffectPosPalette0[];
extern "C" const u8 sEffectPosPalette1[];
extern "C" s32 sCachedZMode;
extern "C" s32 sCachedTevMode;
extern "C" s32 sCachedMatColor;
extern "C" s32 sCachedTexGenCount;
extern "C" void __dt__12CETrailLightFv(void* p, int flag);
EffectNode* SchedNode_FetchByIndex(s32 index);
void SchedNode_ReleaseHandle(s16 index);
u32 SchedNode_CountTotal(void);
extern "C" void cfCam_nopCtorSlot(nw4r::math::MTX34* self);
extern "C" void noopAnimVec3(void*);
// Layout-bind helpers (core/code_804EE558.cpp).
extern "C" void lytBindRefreshPlayer(CLytBind* bind);
extern "C" void lytBindRefreshMatrix(CLytBind* bind, EffectNode* node);
extern "C" void lytBindRefreshTrans(CLytBind* bind, EffectNode* node);
extern "C" void lytBindSetupForPane(CLytBind* bind, CSchedule* sched, s32 type, u8* data, BOOL flag);
extern "C" u32 lytBindCanResolveTarget(CLytBind* bind);
extern "C" void CERotZMatrix(Mtx mtx, f32 rad);
extern "C" void CERotEulerOrder(Mtx* out, const Vec* p, s32 field);
extern "C" void CERotEulerXYZ(Mtx* out, const Vec* angles);

// Active scene root cached by the effect system (defined in this unit's .sbss).
struct CScnRootEnv;
extern "C" CScnRootEnv* sActiveSceneRoot;
