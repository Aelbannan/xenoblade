#pragma once

namespace cf { class CfObjectMove; }
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include <types.h>
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <monolib/math/CVec3.hpp>
#include <monolib/math/CMat33.hpp>
#include <monolib/math/CQuat.hpp>
#include <monolib/math/CCol4.hpp>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/cf/object/CfObject.hpp"  // owner of the 0x74/0xAC/0xCC/0x120/0x128/0x12C slots (unk164 / 73DDC / 74090 / 74230)
#include "kyoshin/cf/CfCamBase.hpp"
#include <monolib/scn/CScnItemCamera.hpp>
#include "kyoshin/cf/CfMapEffectManager.hpp"


namespace cf {
class CfCamFollow; // fwd decl for extern-C imports below (full layout later)
class CfObject;     // active camera-state object (cfCam_getActiveObj return)
class CfObjectActor;
} // namespace cf

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

extern "C" u32 cfCam_loadUnk08(void* self);                          // CfCam sibling gate
extern "C" int cfCam_testUnk04M(int controllerId, int unk); // CfCam sibling pad check
// Copies a 12-byte vector (dst, src); returns dst (retail: copyVec3Words leaves
// its first arg in r3). C linkage so call relocs keep the unmangled retail
// symbol name (MWCC mangles plain C++ global declarations).
extern "C" void* copyVec3Words(void* dst, const void* src);
extern "C" int cfCam_bit1At0x64(void* arg);           // CfCam sibling (FULL_MATCH us-8006cc08)
extern "C" void cfCam_reloadDefaults(int arg1, int arg2); // CfCam sibling (us-8006c178)
extern "C" float cfCamTuneRatesC[];
extern "C" float cfCamFollowDistance;     // .sbss float (retail 0x80663DE4)
extern "C" float cfCamFollowDistanceMirror;     // .sbss float (retail 0x80663DE8)
extern "C" float cfCamFollowRelativePos[3];  // .bss vec3 (retail 0x80570A38)
// .bss float (retail 0x80570A44). Sized >8B so MWCC uses full lis/@l addressing
// (SDA threshold) - only [0] is ever referenced.
extern "C" float cfCamFollowRelativePosMirror[3];
extern "C" float cfCamProbeVec[3];  // .bss vec3 (retail 0x80570A50)
extern "C" float cfCamProbeWeights[6];  // .bss 6 floats (retail 0x80570A5C, size 0x18)
extern "C" void copyVec3f(ml::CVec3* out, const ml::CVec3* src); // owner: kyoshin/action/CActParamAnim.hpp
float scaleByGlobal(float val);
u32 CfRes_getHeapHandle();                          // mtl heap handle for cf allocations
// CfCamFollow::selectCamTarget callees (flat retail names, same naming class)
extern "C" int cfCam_testPad100(void* self);
extern "C" int cfCam_getE28Bit24();

extern "C" int cfCam_maskUnk1D4(int self, int mask);        // CfCam sibling flag probe (0x1D4 word)
extern "C" u8* cfCam_vec3AtIndex(u8*, int); // CfCam sibling (retail 0x8006BF14), body at bottom of CfCam.cpp; noinline keeps the retail bl at call sites
// In-TU ctor helpers whose bodies MWCC would otherwise inline; noinline keeps
// the retail `bl func_8006BE*` calls in the CfCamFollow ctor.
extern "C" void cfCam_nopBef8(void* self);
extern "C" void cfCam_nopCtorSlot(void* self);
extern "C" void cfCam_zeroUnk04(cf::CfCamFollow* self);
extern "C" void cfCam_storeZeroU32(void* self);
extern "C" void cfCam_storeZeroU16(u16* self);
// .data lookup tables (retail 0x80527208 / 0x8052721C, 20 bytes each). Sized
// >8B so MWCC uses full lis/@l addressing (SDA threshold).
extern "C" float cfCamTuneRatesA[5];
extern "C" float cfCamTuneRatesB[5];
// .sdata floats (retail 0x80661B3C, 0x80661B40, 0x80661B44, 0x80661B48,
// 0x80661B74). Scalar stores - only the .data tables below are indexed.
extern "C" u8 cfCamInitGate;        // .sdata byte gate (retail 0x80663DE0)
extern "C" void Env_BuildRotY(void*, float);        // retail 0x80059C78
extern "C" void cfCam_setClear04(void* obj, u32 mask, int flag); // CfCam sibling flag set (retail 0x8006BBF4)
extern "C" void cfCam_refreshBA8();                              // CfCam sibling (retail 0x8006B948)
extern "C" void cfCam_nopCtorSlot(void* self);                    // CfCam sibling no-op (retail 0x8006BEC0)
extern "C" void cfCam_getFollowSrc(ml::CVec3* out, cf::CfCamFollow* self); // CfCam sibling (retail 0x8006CA1C); same signature as the in-TU def so call sites keep the unmangled bl
extern "C" void cfCam_offsetFromDir(ml::CVec3* a, cf::CfCamFollow* b, ml::CVec3* c, const f32* d, float f); // (retail 0x80073C7C)
extern "C" float* cfCam_makeYRotMtx(float* mtx, float scale);       // CfCam sibling (retail 0x800742FC)
extern "C" void cfCam_setTransCol(float* mtx, const float* v);    // CfCam sibling (retail 0x800743A4)
// extern-C-only views of in-TU C++ definitions (differing signature keeps the bl):
extern "C" void cfCam_multMtxVec(void* dst, const Mtx mtx, const void* src); // in-TU def
extern "C" void cfCam_invertRigid(nw4r::math::MTX34* mtx);
extern "C" void cfCam_loadTuneTbl();
extern "C" void Env_MtxMulVec(void*, void*, void*); // retail 0x80059F10
extern "C" void nopFunc(void*);                     // retail 0x80059C74 (no-op stub)
// Flat retail C names (same naming class as lbl_* symbols) - CfCam cross-TU
// callees and siblings:
extern "C" float cfCam_absFloat(const f32* self); // CfCam sibling (retail 0x8006C548)
extern "C" float cfCam_yawFromVec(const ml::CVec3* v);      // CfCam sibling (retail 0x8006DE28); yaw from x/z
// Call-through-overload views of in-TU bodies (differing signatures keep the
// bl instead of letting MWCC inline the local definition):
extern "C" float cfCam_acosF32(float x);       // acos wrapper (retail 0x8006D41C)
extern "C" float cfCam_vecLength(const void* v); // CfCam sibling (retail 0x8006C558): `b PSVECMag` tail call
extern "C" void subVec3f(f32* out, const f32* a, const f32* b); // vec3 subtract out = a - b (retail 0x8004CB80)
extern "C" f32 atan2AnimFIdx(f32 a, f32 b); // sin wrapper; CfCam call sites pass 2 args (retail 0x8004D2D8)
extern "C" f32 wrapAnglePi(f32 value);   // wrap angle into [-pi, pi) (retail 0x8004C300)
// frameDriver cross-TU imports (flat retail names).
extern "C" void cfCam_nopVirtFloat(void* self, float f);
extern "C" ml::CMat34* cfCam_getScnLocalMat(CScnItemCamera* cam);  // &cam->mTransform.mLocalMat
extern "C" void* cfCam_getPlus3D8(void* obj);  // sub-object getter (+4 vec)

namespace cf {

// NOTE: everything type-y lives in THIS single namespace block. MWCC 10140
// breaks qualified lookups (cf::X -> "undefined identifier") when types are
// declared across multiple re-openings of namespace cf, so later blocks were
// merged here on purpose.
class CfCamFollow; // fwd decl for extern-C imports below (full layout later)
class CfObject;     // active camera-state object (cfCam_getActiveObj return)
// cf::CfCam (base camera object) is defined in kyoshin/cf/CfCamBase.hpp.

// cf::CfCamFollow is defined in kyoshin/cf/CfCamBase.hpp.

// Scene camera rotation (weak; emitted at the end of CfCam.o).
inline ml::CVec3* CfCam::getDir() {
    return &mCamera->mTransform.mPrevRot;
}


// cf::CfCamEvent - camera event state. Full definition lives in
// CfCamEvent.hpp (which includes this header); keep only the forward
// declaration here to avoid a redefinition in TUs that include both.
class CfCamEvent;

// Row-id halfword view of the active camera object (read at +0x8C).
struct CfCamRowView {
    u8 field_0x00[0x8C];
    u16 rowId; // +0x8C
};

} // namespace cf

// Additional retail C-ABI imports used by CfCam call sites (same naming
// class as the block above: unmangled func_* reloc names + lbl_eu_* data
// constants, so call relocs keep the retail symbol verbatim).
class CTaskColiManager;
extern "C" {
void cfCam_seedProbeVec(ml::CVec3* a, ml::CVec3* b);      // in-unit (retail 0x800711B0)
ml::CVec3* normVec3(ml::CVec3* vec);            // retail 0x8004D260 (normalize)
void scaleVec3f(float* destination, const float* source, float scale); // retail 0x8004BE34
void addVec3f(float* destination, const float* source);              // retail 0x8004BE10
f32 sinAnimFIdx(f32 angle);                        // retail 0x8004D300 (SinFIdx wrapper)
f32 cosAnimFIdx(f32 angle);                        // retail 0x8004D30C (CosFIdx wrapper)
extern "C" float cfCam_xzLength(const ml::CVec3* v);        // in-TU def
void cfCam_dirToAngles(const ml::CVec3* a, const ml::CVec3* b, f32* out, int flag2, int flag3, f32 heading); // in-TU def (defined below its first use); retail callers pass self->unk244 in f1 - body ignores it
void cfCam_buildOffset(ml::CVec3* out, cf::CfCamFollow* self, const ml::CVec3* dir,
                   const f32* angles, float f); // in-TU def (defined below its first use)
void cfCam_copyBlock16(ml::CCol4* dst, const ml::CCol4* src); // retail 0x8007215C (CCol4 copy)
void cfCam_applyRelPos(cf::CfCamFollow* self, void* a, void* b, int c, float f1, float f2); // in-TU stub (defined below its first use)
void cfCam_nop07C0(cf::CfCamFollow* self, ml::CVec3* a, ml::CVec3* b); // in-TU def (defined below its first use)
// in-TU def (defined below cfCam_nop07C0); retail callers pass pos/reset in r6/r7, the body ignores them
int cfCam_correctCamGround(cf::CfCamFollow* self, ml::CVec3* arg2, ml::CVec3* out, ml::CVec3* pos, int reset);


void cfCam_prepFollowVec(void* out, cf::CfCamFollow* self, void* dir, int sel); // follow-cam vector prep

int cfCam_getSignBit04(void* self);                           // CfCam sibling (retail 0x8006D374)
CTaskColiManager* cfCam_getColiManager();                       // retail 0x80072708
ml::CVec3* cfCam_getColiAabbMin(CTaskColiManager* coli);        // retail 0x80072710
f32* cfCam_getColiAabbMax(CTaskColiManager* coli);              // retail 0x80072718, in-TU body at bottom of CfCam.cpp

// ColiQuerySegment: declared in monolib/coli/CTaskColiManager.hpp.
// Scene ground-probe result-list walkers (retail C-ABI; same shape as
// CtrlAct.hpp / CPartsChange.hpp).

extern float lbl_eu_8066AF20;                               // owned elsewhere (not this split)
// The CfCam_ps.inl kernel body is visible in this TU; MWCC would otherwise
// inline it. noinline keeps the retail `bl cfCam_psAddVec3` at call sites.
extern "C" void cfCam_psAddVec3(nw4r::math::VEC3* out,
                                                    const nw4r::math::VEC3* a,
                                                    const nw4r::math::VEC3* b);
// In-TU definition (CfCam.cpp) whose nw4r VEC3LenSq body MWCC would inline;
// noinline keeps the retail `bl cfCam_vecLenSq` at call sites.
extern "C" f32 cfCam_vecLenSq(const nw4r::math::VEC3* vector);
// .bss camera-defaults block (retail 0x80570A20): nine vec3 slots followed by
// trailing state words zeroed by the sinit.
struct CamDefaultsBlock {
    ml::CVec3 dir[9]; // 0x00..0x6c
    u8 rest[0x194];   // 0x6c..0x200
};
// Owned by another TU (CfScript.o defines the 0xC bss instance); this TU
// only references it, so declare extern (a tentative here would wrongly
// emit 0x200 into this TU's .bss).
extern CamDefaultsBlock sCameraDefaults;
extern const char* cfCamJointNamePtrTable[7];               // .data joint-name table (retail 0x80527244)
float cfCamDebugVecA[3];                            // .bss vec3 (retail 0x80570A74)
float cfCamDebugVecB[3];                            // .bss vec3 (retail 0x80570A80)
extern const char lbl_eu_804FB4F0[];                       // .rodata message string (retail 0x804FB4F0)
int cfCam_testWordMask(void* obj, u32 mask);              // CfCam sibling pad-action dispatcher (retail 0x80075568)
// cf::CfGameManager::getActiveCameraObject: static member (kyoshin/cf/CfGameManager.hpp) (retail 0x80082BA0)
// Per-camera-id default entry (retail .data 0x80527160, stride 0x34). The
// vec3s are filled by the sinit; the scalars are static.
struct CamDefEntry {
    f32 field_0x00;
    ml::CVec3 unk04;
    ml::CVec3 unk10;
    f32 field_0x1C;
    f32 field_0x20;
    f32 field_0x24;
    f32 field_0x28;
    f32 field_0x2C;
    f32 field_0x30;
};
extern CamDefEntry sCamDefaultTable[3];
extern const char* sCamBdatTableNameTable[];                // .data bdat-table-name entries (retail 0x805271FC)
CScn* cfCam_getScnParent(CScnItem* item);              // item->mParent
float cfCam_getScnFovY(CScnItemCamera* cam);           // cam->mFovY
void cfCam_setBit9_04(void* self);                      // CfCam sibling (retail 0x8006D440)
// Call-through-overload views of in-TU bodies (differing signatures keep the
// retail flat-name bl instead of a C++-mangled reloc).
extern "C" void cfCam_updateHead(void* self, const void* arg2, float* out1,
                   float* out2, int flag, float dist);
extern "C" void cfCam_updateYaw(void* self, const void* arg2, float* out1,
                   float* out2, int flag);
}
class CScn;
CScn* CfRes_getScene();
void CmText_VariadicNoop(...);                             // retail 0x800C2838 (variadic callback prologue)

class CfCamEventManager;

// CfCam sibling imports used by cfCam_getFollowSrc / cfCam_syncCamFlags / CfCamFollow::advanceFollowCam
// / cfCam_pushStateToActive (same naming class as the blocks above: unmangled retail
// func_* names + lbl_eu_* data, so call relocs keep the retail symbol).
extern "C" {
void cfCam_copyWordA(void*, void*);         // CfCam sibling block copy (dst, src)
int cfCam_histCount(void* self);            // CfCam sibling count (ignores its arg)
void cfCam_copyWordB(void*, void*);         // CfCam sibling word copy (dst, src)
void cfCam_copyHalf(void*, void*);         // CfCam sibling halfword copy (dst, src)

cf::CfObjectMove* func_800BBC0C(void* obj);           // talk-source getter (takes an arg here)
void* cfCam_loadUnkC4(void* obj);           // CfCam sibling
int cfCam_testBit0530(void* self);            // CfCam sibling: bit 0 of the +0x530 halfword
int cfCam_testBitsC530(void* self);           // CfCam sibling: bits 0xC of the +0x530 halfword
int cfCam_testBits30530(void* self);          // CfCam sibling: bits 0x30 of the +0x530 halfword
void cfCam_mtxGetTrans(float* dst, const float* src); // CfCam sibling: 3x4 matrix translation
extern "C" unsigned int cfCam_getBit1_4EC(const void* self); // CfCam sibling (in-TU def typed)
void cfCam_andcUnk04(void* self, int mask); // CfCam sibling flag clear
int cfCam_getBit12_04(void* self);            // CfCam sibling
void cfCam_clearBits1200(void* self);            // CfCam sibling
int cfCam_getBit9_04(void* self);            // CfCam sibling gate
int cfCam_getBit26_4EC(void* x);               // CfCam sibling probes
int cfCam_getBit24_4EC(void* x);
int cfCam_testMask4EC(void* x, u32 mask);
int cfCam_getBit25_4EC(void* x);
int cfCam_getBit23_4EC(void* x);
float cfCam_getFloat4FC(void* x);
float cfCam_getFloat4F8(void* x);
float cfCam_getFloat508(void* x);
int cfCam_getBit13_4EC(void* x);
int testAnimMoveBit(void* x);               // vec helper probe
void noopAnimQuat(void* v);              // vec helper
float cfCamTuneScaledVec[3];                 // .bss vec3 (retail 0x80570A2C)
u8 cfCamStateBackupBuffer[];                     // .bss fallback camera-state buffer
// In-TU definitions (CfCam.cpp) whose differing signatures keep the bl at
// call sites (see the extern-C-only-views pattern above).
extern "C" void cfCam_quatSlerp(Quaternion* out, const Quaternion* a, const Quaternion* b, float t);
extern "C" Quaternion* cfCam_normQuat(void* q);                       // in-TU def
extern "C" int cfCam_queryVoxArts(cf::CfObjectActor* self, int flags);     // in-TU def (defined below its first use)
extern "C" void cfCam_quatToMat33(ml::CMat33* out, const ml::CQuat* q); // in-TU def: quat -> 3x3 rotation matrix (mixed linkage keeps the unmangled bl)
}
int lookupWorkAtAddr(void* obj);             // follow-target liveness probe

// Imports used by CfCamFollow::updateFollowCam / cfCam_recomputeEyeTarget / CfCamFollow::syncFollowSnapshot /
// CfCamFollow::updateCamHeading (flat retail names).
namespace cf { class CfObjectSelectorData; }
extern "C" {
int cfCam_getBit2_64(void* obj);
int cfCam_artsGateClr(void* obj); // in-TU def (follow-cam arts gate)
int testResInfoFlag(unsigned int mask);
u32 cfCam_getInt90E4(cf::CfObjectSelectorData* selector);
int findObjectById__Fi(int arg);
int cfCam_getBit27_64(void* obj);
float dotVec3f(const f32* a, const f32* b); // vec dot product
float cfCam_mulSda2Const(float x);
}


// .sdata2 pool code symbols (added postprocess by UnitRules; storage lives
// in CfCam.cpp as const cam_ objects so values never fold, while these
// extern-const decls compile code loads with CSE like retail).
