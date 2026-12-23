#pragma once

namespace cf { class CfObjectMove; }
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/code_802405F4.hpp" // FxParams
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
#include "kyoshin/cf/CfCamUtil.hpp"


namespace cf {
class CfCamFollow; // fwd decl for extern-C imports below (full layout later)
class CfObject;     // active camera-state object (cfCam_getActiveObj return)
class CfObjectActor;
} // namespace cf

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

// Copies a 12-byte vector (dst, src); returns dst (retail: CVec3::operator= leaves
// its first arg in r3). C linkage so call relocs keep the unmangled retail
// symbol name (MWCC mangles plain C++ global declarations).
extern float cfCamTuneRatesC[];
extern float cfCamFollowDistance;     // .sbss float (retail 0x80663DE4)
extern float cfCamFollowDistanceMirror;     // .sbss float (retail 0x80663DE8)
extern ml::CVec3 cfCamFollowRelativePos;  // .bss vec3 (retail 0x80570A38)
// .bss float (retail 0x80570A44). Sized >8B so MWCC uses full lis/@l addressing
// (SDA threshold) - only [0] is ever referenced.
extern ml::CVec3 cfCamFollowRelativePosMirror;
extern ml::CVec3 cfCamProbeVec;  // .bss vec3 (retail 0x80570A50)
extern ml::CVec3 cfCamProbeNormal;  // .bss (retail 0x80570A5C): probe hit normal
u32 CfRes_getHeapHandle();                          // mtl heap handle for cf allocations
// CfCamFollow::selectCamTarget callees (flat retail names, same naming class)
extern "C" int cfCam_getE28Bit24();

// cfCam_zeroUnk04 -> cf::CfCamFollow::zeroUnk04
extern "C" void cfCam_storeZeroU32(u32* p);
// .data lookup tables (retail 0x80527208 / 0x8052721C, 20 bytes each). Sized
// >8B so MWCC uses full lis/@l addressing (SDA threshold).
extern float cfCamTuneRatesA[5];
extern float cfCamTuneRatesB[5];
// .sdata floats (retail 0x80661B3C, 0x80661B40, 0x80661B44, 0x80661B48,
// 0x80661B74). Scalar stores - only the .data tables below are indexed.
extern u8 cfCamInitGate;        // .sdata byte gate (retail 0x80663DE0)
// extern-C-only views of in-TU C++ definitions (differing signature keeps the bl):
extern "C" void cfCam_loadTuneTbl();
// Flat retail C names (same naming class as lbl_* symbols) - CfCam cross-TU
// callees and siblings:
// Call-through-overload views of in-TU bodies (differing signatures keep the
// bl instead of letting MWCC inline the local definition):
extern "C" f32 wrapAnglePi(f32 value);   // wrap angle into [-pi, pi) (retail 0x8004C300)
// frameDriver cross-TU imports (flat retail names).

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

} // namespace cf

// Additional retail C-ABI imports used by CfCam call sites (same naming
// class as the block above: unmangled func_* reloc names + lbl_eu_* data
// constants, so call relocs keep the retail symbol verbatim).
class CTaskColiManager;
extern "C" {
void cfCam_seedProbeVec(ml::CVec3* a, ml::CVec3* b);      // in-unit (retail 0x800711B0)
void cfCam_dirToAngles(const ml::CVec3* a, const ml::CVec3* b, ml::CVec3* out, int flag2, int flag3, f32 heading); // in-TU def (defined below its first use); retail callers pass self->unk244 in f1 - body ignores it
// cfCam_applyRelPos/nop07C0/correctCamGround -> cf::CfCamFollow methods



CTaskColiManager* cfCam_getColiManager();                       // retail 0x80072708
ml::CVec3* cfCam_getColiAabbMin(CTaskColiManager* coli);        // retail 0x80072710

// ColiQuerySegment: declared in monolib/coli/CTaskColiManager.hpp.
// Scene ground-probe result-list walkers (retail C-ABI; same shape as
// CtrlAct.hpp / CPartsChange.hpp).

extern ml::CVec3 sCameraDefaults; // default look-at offset (0x80570A20)
extern const char* cfCamJointNamePtrTable[7];               // .data joint-name table (retail 0x80527244)
extern ml::CVec3 cfCamDebugVecA;                            // .bss vec3 (retail 0x80570A74)
extern ml::CVec3 cfCamDebugVecB;                            // .bss vec3 (retail 0x80570A80)
// cf::CfGameManager::getActiveCameraObject: static member (kyoshin/cf/CfGameManager.hpp) (retail 0x80082BA0)
// Default shake parameters. The vectors are filled by the static initialiser; the scalars are static.
extern FxParams sCamShakeParamsA;
extern FxParams sCamShakeParamsB;
extern FxParams sCamShakeParamsC;
extern const char* sCamBdatTableNameTable[];                // .data bdat-table-name entries (retail 0x805271FC)
// Call-through-overload views of in-TU bodies (differing signatures keep the
// retail flat-name bl instead of a C++-mangled reloc).
}
class CScn;
CScn* CfRes_getScene();
void CmText_VariadicNoop(...);                             // retail 0x800C2838 (variadic callback prologue)

class CfCamEventManager;

// CfCam sibling imports used by CfCamFollow::getFollowSrc / cfCam_syncCamFlags / CfCamFollow::advanceFollowCam
// / cfCam_pushStateToActive (same naming class as the blocks above: unmangled retail
// func_* names + lbl_eu_* data, so call relocs keep the retail symbol).
extern "C" {
void cfCam_copyWordA(u32* dst, const u32* src);         // CfCam sibling block copy (dst, src)
void cfCam_copyWordB(u32* dst, const u32* src);         // CfCam sibling word copy (dst, src)
void cfCam_copyHalf(u16* dst, const u16* src);         // CfCam sibling halfword copy (dst, src)

extern ml::CVec3 cfCamTuneScaledVec;                 // .bss vec3 (retail 0x80570A2C)
extern cf::CfCamSaveState cfCamStateBackupBuffer;                   // .bss fallback camera-state buffer
// In-TU definitions (CfCam.cpp) whose differing signatures keep the bl at
// call sites (see the extern-C-only-views pattern above).
// cfCam_queryVoxArts -> cf::CfObjectActor::queryVoxArts
}

// Imports used by CfCamFollow::updateFollowCam / cfCam_recomputeEyeTarget / CfCamFollow::syncFollowSnapshot /
// CfCamFollow::updateCamHeading (flat retail names).
namespace cf { class CfObjectSelectorData; }
extern "C" {
// cfCam_getInt90E4 -> cf::CfObjectSelectorData::getPrimaryResult
float cfCam_mulSda2Const(float x);
}
