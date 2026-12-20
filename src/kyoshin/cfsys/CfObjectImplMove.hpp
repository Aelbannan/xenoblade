#pragma once

namespace cf { class CfObjectMove; class CfObjectActor; }
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/code_802405F4.hpp" // FxParams
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
// CfSoundMan is included by the .cpp; keeping it out of this widely-included
// header avoids pulling real nw4r/ut headers into TU-local ut:: color views.

namespace cf { class CActParamAnimGame; }

// Forward views used by the class declarations below.
struct CfVf218Result;
struct CfBoundObj;

// Battle-state block behind CActorParam_UnkStruct1::unk50 (getBattleStats): kind byte at +0x43,
// count byte at +0x44.
struct CfMoveBattleState {
    u8 _00_42[0x43];              // 0x00-0x42
    u8 field_0x43;                // 0x43 (kind: 1 -> count from +0x44, 2 -> 1)
    u8 field_0x44;                // 0x44 (count value)
};

// Request parameter consumed by CfObjectImplMove::driveRequest: mode byte at +0xA, move id at
// +0xC, flag/type byte at +0xE (bit 7 = flag, low 7 bits = effect type), and
// a count byte at +0xF.
struct CfMoveParam {
    u8 _00_09[0xa];               // 0x00-0x09
    u8 field_0xA;                 // 0xa (mode: 0 = manager lookup, 1 = driver dispatch, 2 = manager pair)
    u8 _pad0B;                    // 0xb
    u16 field_0xC;                // 0xc (move id)
    u8 field_0xE;                 // 0xe (bit 7 = flag, low 7 bits = effect type)
    u8 field_0xF;                 // 0xf (count)
};

// 3-component float vector.
struct CfMoveVec3f {
    f32 x, y, z;
};

// Contact parameter block handed to CfObjectImplMove::groundProbeB.
struct CfMoveContact {
    u8 _00_09[0xa];
    u8 field_0xA;                 // 0xa (request mode byte)
    u8 _0B_0F[5];
    f32 field_10[3];              // 0x10 local-space contact point
    u8 field_1C;                  // 0x1c flag byte
    u8 _1D_20[3];
};



// Result of the embedded sub-object's slot 0x218 (CfObjectImplMove::driveTransition knockback
// scaling): signed halfword at +0x28.
struct CfVf218Result {
    u8 _00_27[0x28];                           // 0x00-0x27
    s16 field_28;                              // 0x28
};

// Object returned by the embedded sub-object's slot 0x110: its +0x18 is the
// bound move-driver object swapped by CfObjectImplMove::driveTransition's partner tail.
struct CfBoundObj {
    u8 _00_17[0x18];                           // 0x00-0x17
    void* field_0x18;                          // 0x18 (bound move object)
};

// Battle-manager gate view for CfObjectImplMove::dispatchRequest: battle-intro counter halfword
// at +0x20c8 suppresses the 0x27 request while non-zero.

// --- imports referenced by this TU (retail symbol names) ---



// isGlobalCamFlagSet__Fi: presentation/event flag-bit probe (mangled C++ match).

#include "kyoshin/cf/CfMapItemManager.hpp" // testActorStatus / requestItemLoad (owner decl)

// C-linkage imports (retail symbol names are unmangled - keep verbatim).
extern "C" {

void updatePosition(void* self);

// Enum-list helper family: canonical extern "C" void* forms (CVision.hpp).


extern "C" void stopVoiceA(void* self);
}
void CCharVoiceMan_EnqueueRebindVoice(void* actor, u32 oldId, u32 newId);

// Battle-manager helpers dispatched by CfObjectImplMove::driveTransition (retail symbols are
// unmangled; owners: CfObjectImplEne.cpp / CBattleManager.cpp).
// Voice-manager hook fired at the end of CfObjectImplMove::driveTransition's case 8 body.
void CCharVoiceMan_FlushPendingActorVoice(cf::CfObjectActor* actor);
// Battle-status add helper (CActParamAnimGame.cpp), used by CfObjectImplMove::driveTransition.


// getInstance__Q22cf14CBattleManagerFv: the one shared declaration lives in
// kyoshin/cf/CBattleManager.hpp (included at the top of this header).
// Parameter block for CfObjectImplMove::triggerCamShake: embedded shake data plus a distance
// threshold (0 means derive it from the event object's effect scale).
struct CfMoveCd460Arg {
    u8 _00_0B[0xc];
    FxParams shake;                 // 0x0c-0x3f (widths scaled by the distance falloff)
    f32 field_40;                   // 0x40 threshold override
};

// Move-target object view (position at +0x3a8, cf/object/CfObjectMove.hpp).
struct CfMoveCd460Target {
    u8 _00_3A7[0x3a8];
    CfMoveVec3f pos;                // 0x3a8
};

// Retail float constants (sdata2 pool) used by CfObjectImplMove::driveRequest.
extern const f32 lbl_eu_80666C68;   // move-distance base threshold
extern const f32 lbl_eu_80666C64;   // SetStepIntervals second argument

extern s32 sMoveImplEffectCooldown;
class CScn;  // monolib scene (canonical decl: cf/object/CfObjectMove.hpp)


namespace nw4r {
namespace db {
void Warning(const char* file, int line, const char* fmt, ...);
} // namespace db
} // namespace nw4r


// Volatile here: CfObjectImplMove::presentEffect performs a dead reload of this pointer
// (retail keeps the load), so the compiler must not elide it.
extern const char* sMoveNeckJoint;

// Presentation / sound / effect helpers used by the move-event dispatchers.
#include <string.h>
// Single shared flat-name form (CfGimmickEne/CfGimmickObject/CVision/
// CfMapMineManager/CPartsChange convention).
// Same form as CfResPcImpl/CfResReloadImpl/CfResObjImpl (single shared
// signature; retail function returns the sound id).
extern "C" int CfSoundMan_PlayActorParam(int a, int b, u8* c, float f1, float f2);
void* simGetLeafActData(void* object);
// CfObjectImplMove::groundProbeB shape: ground/screen probe writing the adjusted position and
// taking the source vector plus a float constant. The canonical BE398 declaration
// lives in CtrlMoveBase.hpp (included here); its int parameters match the other
// matched callers. Variant call ABIs cast through local fn-pointer typedefs
// (CfCam BE398Fn convention).
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
// (remaining helpers are declared by their owning headers)

// Sound parameter handed to the +0x1C slot (CfObjectImplMove::driveMoveSounds):
// play mode at +0xA (0 = plain, 1 = linked, 2 = relayed through the driver),
// percent volume at +0xB, two sound ids, a range and an optional bone name.
struct CfMoveSndParam {
    u8 _00_09[0xa];
    u8 mode;                      // 0x0a
    u8 volume;                    // 0x0b (percent)
    u16 relayId;                  // 0x0c
    u16 soundId;                  // 0x0e
    u16 range;                    // 0x10 (0 = default 30)
    char boneName[1];             // 0x12 (NUL-terminated)
};

// Request parameter handed to the +0x18 slot (CfObjectImplMove::dispatchRequest and
// the leaf overrides): mode byte at +0xA, an ASCII digit at +0x1C.
// CfMoveReqParam: defined with its interface in kyoshin/cf/IActParamEvent.hpp.
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
