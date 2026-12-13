#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"  // ml::CVec3 (light position vec, returned by value)
#include "PowerPC_EABI_Support/Runtime/MWCPlusLib.h"  // ConstructorDestructor (__construct_new_array)
#include "monolib/scn/CScnVirtualLight.hpp"
#include "monolib/scn/CScnRoot.hpp"

struct CScnEnvLgtCtrlResList;

// Retail-owned data referenced by sinit_80494300 (monolib bss / sdata2 slice).
extern ml::CCol4 sVlBlendVec;  // name-guess: bss vec4 used by scnVlMakeAmb4C/2C/6C

// Vec4 scale helper (defined in kyoshin/cf/CTaskEnvironment.cpp, flat-name
// symbol): out = in * s with w unscaled.
namespace ml {
struct CVec4;  // full definition in monolib/math/CVec4.hpp
}
void Env_ScaleVec4(ml::CVec4* out, const ml::CVec4* in, float s);

// Single-float math helpers used by scnVlDirFromVec's direction-vector to
// dir-light-angle conversion (flat-name retail symbols; not yet decompiled).
// atan2AnimFIdx takes two args (y, x) like the libc atan2f wrapper: the
// kyoshin sibling (CActParamAnim, FULL_MATCH us-8004D2D8) and the CfCam
// cfCam_vecToAngles family (atan2AnimFIdx(tmp.y, r)) both pass two.
extern "C" f32 atan2AnimFIdx(f32 y, f32 x);
extern "C" f32 cfCam_mulSda2Const(f32 value);
extern "C" f32 safeFSqrt(f32 value);

// Word-array copy helper (CTaskEnvironment.cpp, flat-name symbol). Returns
// the destination pointer (retail scnVlInitLights threads the result).
u32* copyWord4(u32* dst, const u32* src);

// Same-TU vec4-add helper (defined in CScnVirtualLight.cpp): re-declared with
// C linkage so scnVlBlendStep's call reloc stays flat.
extern "C" void scnVlVec4Add(f32* a, const f32* b);

// Retail vtable data for the reslist<CVirtualLightObjPtr> family. The
// flattened ctors below store them manually (compiler vtables would emit
// __vt__ relocs the retail lacks; cf. CScnFilterMan.cpp).
extern u8 lbl_eu_80526430[];  // reslist<CVirtualLightObjPtr> vtable
// _reslist_base<CVirtualLightObjPtr> vtable
extern u8 lbl_eu_80526448[];

struct CScnVirtualLightData {
    u32 value00;
    u8 _04[4];
    u32 value08;
    u8 _0C[8];
    f32 value14;
    u8 _18[0x14];
    u32 value2C;
    u32 value30;   // flags word (tested by the testFlagMask flag helper)
    f32 value34;
    f32 value38;
    f32 value3C;
    f32 value40;
    f32 value44;
    f32 value48;
    f32 value4C;
    u8 _50[0x14];
    u32 value64;
    u32 value68;
    u8 _6C[0x20];
    f32 field_0x8C[4];  // vec4 (blend target)
    f32 field_0x9C[4];  // vec4 (blend start)
    f32 field_0xAC[4];  // vec4 (blend current, += result)
    f32 field_0xBC;     // blend factor, advanced/clamped by scnVlBlendStep
    u8 _C0[0x10];
    u8 enabled;
    u8 _D1[0x3];
    f32 valueD4;
    u8 _D8[0x3A8];
    u32 value480;
    u32 value484;
};

// Value-source node for the scnVlLoadValue / scnVlCopyValue value wrappers:
// scnVlLoadValue reads the value through one pointer hop at +0x04.
struct CScnVirtualLightValueSrc {
    u32 field_00;
    u32* mValue;   // +0x04
};

class CScnCameraMan;

// Camera-item lookup is the CScnCameraMan member findItem(s32) (declared in
// libs/monolib/src/scn/CScnCameraMan.hpp); this TU's scnVlGetCamId calls it
// through the camera-work object. CScnCameraMan is only forward-declared here
// because the full class is not needed by this header.

// Light reset (defined in CLight.cpp): writes `value` to the light's +0x2C
// field. Flat-name import; declared here (CScnVirtualLight.hpp) because the
// declaring header CVirtualLightObj.hpp pulls CLight.hpp whose real class
// conflicts with this TU's stub CLight/CVirtualLightObj dtors.
extern "C" void LightCtlSetAttnMode(u8* light, int value);

// TU-local views of the derived lights (real classes in CVirtualLightAmb.hpp /
// monolib/scn/CVirtualLightDir.hpp; those derive from the full
// CVirtualLightObj, which conflicts with this TU's dtor-only CVirtualLightObj
// view). Only the ctor and allocation size are needed here.
class CVirtualLightAmb {
public:
    CVirtualLightAmb();
    u8 _00[0x34];
};
class CVirtualLightDir {
public:
    CVirtualLightDir();
    u8 _00[0x3C];
};

// Dir-light factory (defined later in CScnVirtualLight.cpp). Declared with C
// linkage here so scnVlDirFromVec's call reloc stays flat (retail scnVlCreateDir);
// the plain definition below inherits the linkage.
extern "C" CVirtualLightDir* scnVlCreateDir(CScnVirtualLightData* lightData, u8* field,
                                           const ml::CCol4& data, f32 val1,
                                           f32 val2, f32 val3);

// Two-float setter on the dir light (CVirtualLightDir.cpp, flat-name symbol):
// writes the +0x34/+0x38 fields.
void VirtLight_SetPair(CVirtualLightDir* dirLight, float a, float b);

// Word-array copy helper (kyoshin CTaskEnvironment.cpp, flat-name symbol).
void copyWord4Offset(u32* dst, const u32* src);

// Same-TU helpers re-declared with C linkage so the flat retail call relocs
// (scnVlCreateAmb / scnVlDirFromVec call sites) stay byte-identical; the
// definitions below inherit the linkage and keep emitting the flat symbol.
extern "C" void scnVlInsertItem(CScnVirtualLightData* lightData, u32 arg2);
extern "C" void scnVlSetIntens(CScnVirtualLightData* lightData, float val);

// Value-compare helper (defined in CScnVirtualLight.cpp): != on two words.
// Same-TU C-linkage redeclaration keeps scnVlFindNode's call reloc flat.
extern "C" u32 scnVlWordsNe(const u32* a, const u32* b);

// Ring-walk helpers (defined in CScnVirtualLight.cpp, flat-name symbols):
// scnVlNodeItem returns the next node (+8 of *node), scnVlAdvance advances
// a node to its successor, scnVlCopyWord copies one word. Declared here so
// scnVlFindNode (defined before them in the TU) can call them with flat
// relocs.
class CVirtualLightObj; CVirtualLightObj** scnVlNodeItem(void* node);
void scnVlAdvance(u32* cursor);
int* scnVlCopyWord(int* dst, int* src);  // returns dst (retail keeps r3)

// Reslist iterator helpers used by the dir-light apply loops (scnVlApplyDir6C /
// scnVlApplyDir4C). Declared with C linkage so those call relocs stay flat
// (retail flat names); the plain definitions below inherit the linkage.
extern "C" void scnVlLoadValue(CScnVirtualLightData* lightData, CScnVirtualLightValueSrc* src);
void scnVlCopyValue(void* lightData, void* src);
extern "C" s32 scnVlGetType(CScnVirtualLightData* lightData);
extern "C" s32 scnVlIterNe(const u32* a, const u32* b);
int* scnVlCopyInt(int* dst, int* src);
CVirtualLightObj** scnVlIterItem(void* node);
void scnVlIterNext(u32* cursor);

// Same-TU helpers used by the ctor / light-init walks / per-frame update
// (scnVlInitLights, scnVlInitLights2, scnVlDispatchNode, scnVlUpdate). Declared
// with C linkage so those call relocs stay flat (retail flat names); the
// plain definitions below inherit the linkage.
class CScnVirtualLight;  // full definition below
struct CScnVirtualLightNode;  // full definition below
class CLightEnv;       // full definition in CVirtualLightObj.hpp
class CLight;        // full definition below
class CScnEnvLgtData;  // full definition in code_804BF59C.hpp
void scnVlInitVec4(void* vec);
void scnVlReserve(void* list, u32 handle, int capacity);
void scnVlInitLights(CScnVirtualLight* lightMgr);
extern "C" void scnVlInitLights2(CScnVirtualLight* lightMgr);
extern "C" void scnVlMakeAmb0C(CScnVirtualLightData* lightData, const ml::CCol4& arg, f32 val);
extern "C" void scnVlMakeDir0C(CScnVirtualLightData* lightData, const ml::CCol4& arg,
                              const ml::CVec3* val, f32 value);
extern "C" void scnVlMakeAmb4C(CScnVirtualLightData* lightData, const ml::CCol4& arg, f32 val);
extern "C" void scnVlMakeAmb2C(CScnVirtualLightData* lightData, const ml::CCol4& arg, f32 val);
extern "C" void scnVlMakeDir2C(CScnVirtualLightData* lightData, const ml::CCol4& arg,
                              const ml::CVec3* val, f32 value);
extern "C" void scnVlMakeAmb6C(CScnVirtualLightData* lightData, const ml::CCol4& arg, f32 val);
extern "C" s32 scnVlTestArmed(CScnVirtualLightData* lightData);
extern "C" s32 scnVlTestFlags(CScnVirtualLightData* lightData, u32 flags);
extern "C" void scnVlVecSub(Vec* a, Vec* out, const Vec* b);
extern "C" u8* scnVlGetPad04(CScnVirtualLightData* lightData);
Vec* scnVlGetOff10C(void* lightData);
extern "C" float scnVlGetRange(CScnVirtualLightData* lightData);
extern "C" int scnVlGetCamId(CScnCameraMan* cam);
extern "C" u32 scnVlGetVal68(CScnVirtualLightData* lightData);
u32 scnVlGetSlotFld(void* env, u32 idx);
u32 scnVlGetSlotCnt(void* env, u32 idx);
u32 scnVlGetSlotPtr(void* env, u32 idx);
void scnVlSetSlotFld(void* env, u32 val, u32 idx);
void scnVlUpdate(CScnVirtualLight* lightMgr, CScnEnvLgtData* data,
                               const ml::CVec3* vec, int mode, f32 f1);
void scnVlDispatchNode(void* unused, CLightEnv* env, CScnVirtualLightNode* node);
extern "C" float scnVlGetFade(CScnVirtualLightData* lightData);
extern "C" u32 scnVlGetEnabled(CScnVirtualLightData* lightData);
extern "C" f32* scnVlPtrVal14(CScnVirtualLightData* lightData);
extern "C" u32 scnVlGetHandle(CScnVirtualLightData* lightData);
extern "C" u32 scnVlGetVal64(CScnVirtualLightData* lightData);
extern "C" s32 scnVlTestBit0(CScnVirtualLightData* lightData);
extern "C" u32 scnVlGetCount(CScnVirtualLightData* lightData);
CLight* scnVlSlotAt(void* envData, u32 idx);
extern "C" float scnVlGetAngleX(CScnVirtualLightData* lightData);
extern "C" float scnVlGetAngleY(CScnVirtualLightData* lightData);
Vec* scnVlPtrDir(void* lightData);
float scnVlGetColor(void* lightData);
float scnVlGetSpotD(void* lightData);
float scnVlGetSpotC(void* lightData);
Vec* scnVlPtrSpotDir(void* lightData);
float scnVlGetSpotB(void* lightData);
float scnVlGetSpotA(void* lightData);

// --- Cross-TU light-env / pool imports (flat retail names) ---
class CLight;  // full definition below
namespace nw4r {
namespace g3d {
class LightObj;  // full definition below
}
}

// Scene getters (CScnItemPool.cpp / CTaskEnvironment.cpp, flat names): the
// scene root (CScn::mRoot) and the env-light list (CScn::mLgtCtrl).
extern "C" CScnRoot* CScnItemPool_resolveScene(CScn* scene);
extern "C" CScnEnvLgtCtrlResList* getSubField7C(CScn* scene);
extern "C" u32 checkBitFlag(CScnEnvLgtCtrlResList* list);

// Light-slot selection / env-state helpers used by scnVlPushFrame's per-frame
// environment push (CVirtualLightObj.cpp / CScnEnvLgtCtrl.cpp flat-name
// imports). scnLgtDispatchEnv's definition is a no-arg catalog stub; the retail
// call site passes (sub, env), so the full ABI pair is declared here.
void selectLightSlot(CLightEnv* env, u32 idx);
void resetLightSlotIndex(CLightEnv* env);

// Runtime array constructor (retail __construct_new_array; block layout
// includes the size/count header). ctor/dtor take MWCC ConstructorDestructor
// (void*) - constructor/destructor addresses convert to it via the compiler
// extension (MWCPlusLib.h).
extern "C" void* __construct_new_array(void* block, ConstructorDestructor ctor,
                                       ConstructorDestructor dtor, u32 size,
                                       u32 count);

// Light-setup imports (CLight.cpp / CVirtualLightObj.cpp / CScnEnvLgtCtrl.cpp).
// This TU's CLight is a size-only stub, so the canonical CLight.hpp cannot be
// included; declare the real C++ linkage here.
void LightCtlSetObj(CLight* light, int lightObjPtr);
extern "C" void LightCtlCopyObj(CLight* light, u32 value);
extern "C" void LightCtlScaleColor(CLight* light, f32 intensity);
struct CScnEnvLgtCtrlResList;
void scnLgtGatherLights(CScnEnvLgtCtrlResList* ctrlList, CScnEnvLgtData* data, void* arg,
                                   f32 f);
extern "C" void blendSlotAmbient(CLightEnv* env, const ml::CVec3* v);
void bindOrientedLight(CLightEnv* env, u32 a, f32 f1, f32 f2);
void bindAttenuatedLight(CLightEnv* env, u32 a, u32 b, f32 f);
extern "C" void bindSpotLight(CLightEnv* env, f32 a, f32 b, void* c, void* d,
                               f32 e, f32 f);
void exportSlotLights(CLightEnv* env, CScnEnvLgtData* data, int slot);

// Scene light-data update imports (code_804BF59C.cpp). The 5-arg shape is
// the retail call seen at the scnVlUpdate call site (reset in r6, float
// in f1); the code_804BF59C.hpp declaration is a 4-arg stub.
extern "C" void scnVlUpdateShape(CScnEnvLgtData* envData, const ml::CVec3* vec, int mode,
                              int reset, f32 f);
extern "C" void scnVlUpdateColor(CScnEnvLgtData* envData);

// Vector builders (retail 3-float setter / vec3 copy / vec helpers).
extern "C" ml::CVec3* writeVec3f(ml::CVec3* out, f32 x, f32 y, f32 z);
extern "C" ml::CVec3* scaleVec3f(ml::CVec3* out, const ml::CVec3* in, f32 f);
extern "C" void noopAnimVec3(void*);
extern "C" f32 cfCam_vecLenSq(const ml::CVec3* v);

class CVirtualLightObj;  // full definition below


class CLight {
public:
    ~CLight();
    u8 _pad[0x40];   // size 0x40 (retail CLight stride; only the dtor is real here)
};

class CVirtualLightObj {
public:
    ~CVirtualLightObj();
};

// Addresses of the CLight / nw4r LightObj constructors and destructors for
// __construct_new_array (retail reloc names __ct__6CLightFv /
// __dt__6CLightFv / __ct__Q34nw4r3g3d8LightObjFv /
// __dt__Q34nw4r3g3d8LightObjFv). MWCC cannot take &Class::Class, so the
// symbols are referenced through their flat emitted names (cf. CNand.cpp).
extern "C" void __ct__6CLightFv(void* obj);
extern "C" void __dt__6CLightFv(void* obj, int flag);
extern "C" void __ct__Q34nw4r3g3d8LightObjFv(void* obj);
extern "C" void __dt__Q34nw4r3g3d8LightObjFv(void* obj, int flag);

// Virtual-dispatch view of the light object (CVirtualLightObj-derived) used
// by scnVlDispatchNode: slot +0x0C returns the light's position as ml::CVec3 by
// value. Declared-only / abstract; never instantiated (the retail object's
// own vtable is dispatched through). MWCC emits two vtable header slots, so
// the dtor lands at +0x08 and the first user virtual at +0x0C.
class CVirtualLightDispatch {
public:
    virtual ~CVirtualLightDispatch() = 0;   // +0x08
    virtual ml::CVec3 GetPosition() = 0;    // +0x0C
};


// Minimal view of nw4r::g3d::LightObj for the CScnVirtualLight dtor's
// `delete[] mLightObjs` (the retail emits __destroy_new_array with the
// out-of-line dtor __dt__Q34nw4r3g3d8LightObjFv). Declared-only here so MWCC
// treats the dtor as non-trivial without emitting a local copy.
namespace nw4r {
namespace g3d {
class LightObj {
public:
    ~LightObj();
    u8 _pad[0x44];   // size 0x44 (retail LightObj stride; only the dtor is real here)
};
}
}


// reslist<CVirtualLightObj> teardown (nw4r library, flat-name symbol): called
// explicitly with flag -1 for each reslist member at the end of the
// CScnVirtualLight dtor.
extern "C" void* __dt__reslist_CVirtualLightObj(void* obj, int mode);

// Scene-light reset helper (defined later in CScnVirtualLight.cpp; retail
// scnVlResetMgr, a large init walk). Called by the dtor with a 0 flag.
extern "C" void scnVlResetMgr(CScnVirtualLight* lightMgr, int arg);

// One slot of the virtual-light pool (0x40-byte stride). Content is opaque
// here; the pool only allocates/frees whole slots.
struct CScnVirtualLightPoolSlot {
    u8 data[0x40];
};

// Pool backing CScnVirtualLight's 128-slot light array (the object CETrail
// passes as CResHolder::m_res / light allocation source): record array
// (+0xC0, 0x40-byte stride), parallel handle array (+0xC4) and slot count
// (+0xCC). scnVlAllocSlot allocates a free slot, scnVlFreeSlot frees one.
struct CScnVirtualLightPool {
    u8 _00[0xC0];
    CScnVirtualLightPoolSlot* mRecords;  // +0xC0
    CScnVirtualLightPoolSlot** mHandles; // +0xC4
    u8 _C8[0x04];
    u32 mCount;                          // +0xCC
};
