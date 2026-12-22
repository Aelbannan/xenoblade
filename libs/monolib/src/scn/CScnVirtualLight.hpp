#pragma once

#include "monolib/scn/CScnItemPool.hpp"

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"  // ml::CVec3 (light position vec, returned by value)
#include "PowerPC_EABI_Support/Runtime/MWCPlusLib.h"  // ConstructorDestructor (__construct_new_array)
#include "monolib/scn/CScnVirtualLight.hpp"
#include "monolib/scn/CScnRoot.hpp"
#include "libs/monolib/src/scn/CVirtualLightAmb.hpp"
#include "monolib/scn/code_804BF59C.hpp"
#include "monolib/scn/CVirtualLightDir.hpp"
#include "monolib/scn/CVirtualLightPoint.hpp"
#include "monolib/scn/CVirtualLightSpot.hpp"
#include "libs/monolib/src/scn/CVirtualLightObj.hpp"  // CLight, CVirtualLightObj, nw4r::g3d::LightObj, CLightEnv

struct CScnEnvLgtCtrlResList;

// Retail-owned data initialized by this TU's static initializer (monolib bss).
extern ml::CCol4 sVlBlendVec;  // name-guess: bss vec4 used by CScnVirtualLight::addAmb4C/2C/6C


// Single-float math helpers used by scnVlDirFromVec's direction-vector to
// dir-light-angle conversion (flat-name retail symbols; not yet decompiled).
// atan2AnimFIdx takes two args (y, x) like the libc atan2f wrapper: the
// kyoshin sibling (CActParamAnim, FULL_MATCH us-8004D2D8) and the CfCam
// cfCam_vecToAngles family (atan2AnimFIdx(tmp.y, r)) both pass two.
extern "C" f32 atan2AnimFIdx(f32 y, f32 x);
extern "C" f32 cfCam_mulSda2Const(f32 value);
extern "C" f32 safeFSqrt(f32 value);


// Same-TU vec4-add helper (defined in CScnVirtualLight.cpp), called out of line
// by CScnVirtualLight::blendStep.
void scnVlCol4Add(ml::CCol4* a, const ml::CCol4* b);

class CScnCameraMan;

// Camera-item lookup is the CScnCameraMan member findItem(s32) (declared in
// libs/monolib/src/scn/CScnCameraMan.hpp); this TU's scnVlGetCamId calls it
// through the camera-work object. CScnCameraMan is only forward-declared here
// because the full class is not needed by this header.

// Two-float setter on the dir light (CVirtualLightDir.cpp, flat-name symbol):
// writes the +0x34/+0x38 fields.
void VirtLight_SetPair(CVirtualLightDir* dirLight, float a, float b);


// Same-TU helpers used by the ctor / light-init walks / per-frame update
// (CScnVirtualLight::initLights, CScnVirtualLight::initLights2, CScnVirtualLight::dispatchNode, CScnVirtualLight::update),
// declared ahead of their definitions.
class CScnVirtualLight;  // full definition below
class CLightEnv;       // full definition in CVirtualLightObj.hpp
class CLight;        // full definition below
class CScnEnvLgtData;  // full definition in code_804BF59C.hpp
s32 scnVlTestArmed(CLight* light);
s32 scnVlTestFlags(CLight* light, u32 flags);
void scnVlVecSub(Vec* a, Vec* out, const Vec* b);
ml::CVec3* scnVlGetPad04(CLight* light);
Vec* scnVlGetOff10C(void* lightData);
float scnVlGetRange(CLight* light);
int scnVlGetCamId(CScnCameraMan* cam);
CScnCameraMan* scnVlGetVal68(CScn* scene);
u32 scnVlGetSlotFld(CLightEnv* env, u32 idx);
u32 scnVlGetSlotCnt(CLightEnv* env, u32 idx);
CLight* scnVlGetSlotPtr(CLightEnv* env, u32 idx);
void scnVlSetSlotFld(CLightEnv* env, u32 val, u32 idx);
class CScnItemLight;
class CScnLightMan;
CLightEnv* scnVlPtrVal14(CScnItemLight* light);
CScnItemLight* scnVlGetHandle(CScnLightMan* lightMan);
CScnLightMan* scnVlGetVal64(CScn* scene);
s32 scnVlTestBit0(CScnEnvLgtData* data);
u32 scnVlGetCount(CScnEnvLgtData* data);
CLight* scnVlSlotAt(CScnEnvLgtData* data, u32 idx);
float scnVlGetAngleX(CVirtualLightDir* light);
float scnVlGetAngleY(CVirtualLightDir* light);
ml::CVec3* scnVlPtrPointPos(CVirtualLightPoint* light);
float scnVlGetPointDist(CVirtualLightPoint* light);
float scnVlGetSpotAngleX(CVirtualLightSpot* light);
float scnVlGetSpotAngleY(CVirtualLightSpot* light);
ml::CVec3* scnVlPtrSpotPos(CVirtualLightSpot* light);
float scnVlGetSpotDist(CVirtualLightSpot* light);
float scnVlGetSpotCutoff(CVirtualLightSpot* light);

// --- Cross-TU light-env / pool imports (flat retail names) ---
class CLight;  // full definition below
namespace nw4r {
namespace g3d {
class LightObj;  // full definition below
}
}

// Scene getter (CTaskEnvironment.cpp, flat name): the env-light list
// (CScn::mLgtCtrl). The scene-root getter CScnItemPool_resolveScene is
// declared in monolib/scn/CScnItemPool.hpp.
extern "C" CScnEnvLgtCtrlResList* getSubField7C(CScn* scene);
extern "C" u32 checkBitFlag(CScnEnvLgtCtrlResList* list);

// Light-slot selection / env-state helpers used by CScnVirtualLight::pushFrame's per-frame
// environment push (CVirtualLightObj.cpp / CScnEnvLgtCtrl.cpp flat-name
// imports). scnLgtDispatchEnv's definition is a no-arg catalog stub; the retail
// call site passes (sub, env), so the full ABI pair is declared here.

// Runtime array constructor (retail __construct_new_array; block layout
// includes the size/count header). ctor/dtor take MWCC ConstructorDestructor
// (void*) - constructor/destructor addresses convert to it via the compiler
// extension (MWCPlusLib.h).
extern "C" void* __construct_new_array(void* block, ConstructorDestructor ctor,
                                       ConstructorDestructor dtor, u32 size,
                                       u32 count);

// Light-setup imports (CScnEnvLgtCtrl.cpp / CVirtualLightObj.cpp).
struct CScnEnvLgtCtrlResList;

// Vector builders. These are the ml::CVec3 inlines (CVec3(), CVec3(x,y,z),
// operator*) whose kept retail copies live in kyoshin/action/CActParamAnim.cpp
// under these flat names; every other caller still uses the flat names, so
// this TU calls them on plain Vec storage too (a real ml::CVec3 local would
// emit this TU's own weak CVec3 ctor under -inline off).
extern "C" ml::CVec3* writeVec3f(Vec* out, f32 x, f32 y, f32 z);
// scaleVec3f returns its product by value (hidden result slot in r3), so the
// caller passes the address of that temporary on.
extern "C" ml::CVec3 scaleVec3f(const ml::CVec3* in, f32 f);
extern "C" void noopAnimVec3(void*);
extern "C" f32 cfCam_vecLenSq(const Vec* v);
