#pragma once

// TU-private imports for kyoshin/cf/object/CfObjectMove.cpp (moved out of the
// public CfObjectMove.hpp, which keeps the class, so includers that only need
// the class do not inherit these C-linkage call forms).

#include "kyoshin/cf/object/CfObjectMove.hpp"

// Scene/manager queries used by CfObjectMove_testMoveProximity / CfObjectMove_resetMoveTarget / CfObjectMove_initAnimTarget.
int CfRes_getD80Flag();
extern "C" void* Scn_FindCamItem(void* obj, int index);
// Camera-block getter (retail getCameraDataBlock__Q22cf13CfGameManagerFv,
// 0x80082B7C; returns the CfCamEventSlot-family object at CfGameManager+0xB0
// - see CamEvtCreateSlotObj in CfCamEvent_1.cpp, which returns manager->slots[idx]).
// Single winning decl lives in kyoshin/cf/CfGameManagerApi.hpp (included
// above); the old per-TU func_800821F8 placeholder name was a stale alias
// for this same symbol (hexdiff reloc drift in CfObjectMove_testMoveProximity).
// Region-library helper used by CfObjectMove_testMoveProximity (region, target, flags, dist).
extern "C" int ColiCheckMoveRadius(void* region, void* target, int arg2, int arg3, f32 dist);
// +0x98 sub-object flag query (CfObjectModel.cpp, retail unmangled name) used
// by CfObject_UnkVirtualFunc4.
u32 CfModel_GetFlag7A8(cf::CfObjectModel* moveObj);
// CActParamAnim helpers (defined in kyoshin/cf/CActParamAnimGame.cpp,
// retail unmangled names). tickAnimFrame releases a +0xC8 target;
// pushAnimNode / attachAnimObj attach model lists to the +0xC4 target;
// startAnimModeA family drives the +0xC4 target's page state (CfObjectMove_initAnimTarget).
extern "C" void tickAnimFrame(void* moveObj);
extern "C" void pushAnimNode(void* moveObj, void* a, void* b);
extern "C" void startAnimModeA(void* moveObj);
extern "C" void startAnimModeA2(void* moveObj);
extern "C" void startAnimModeC(void* moveObj);
extern "C" void startAnimModeB(void* moveObj);
// Region-library helpers used by CfObjectMove_resetMoveTarget / CfObjectMove_initAnimTarget.
extern "C" void ColiNodeSetWord8Rebuild(void* region);
extern "C" void ColiResolveNodeMove(void* region, void* out, const void* vec, void* out2);
// Collision/position stepper (defined in kyoshin/cf/CActParamAnimGame.cpp,
// retail unmangled name): 6 int-ish args + 5 float args.
extern "C" u32 ScnRes_ResolveGroundHeight(void* a, void* b, u32 c, u32 d, u32 e, u32 f,
                              f32 g, f32 h, f32 i, f32 j, f32 k);
// CfObjectMove_initAnimTarget's bdat-flag tail calls ScnEnvLgt_EnableFlag100
// (monolib/scn/code_804BF59C.hpp, via CScnItemModel.hpp) on the model's
// env-light block.
// Region position sync + model sub-object helpers used by CfObjectMove_refreshPosition /
// CfObjectMove_resetMoveTarget (ColiSetAxisBlockInverse) and CfObjectMove_initAnimTarget (simSetLeafDist7B0).
extern "C" void ColiSetAxisBlockInverse(void* region, const float* vec);
// nw4r math sweep functions come from <nw4r/math.h>; the real C++ declarations
// emit the retail mangled symbols.
// Enemy-state query (mangled global C++ symbol func_800AD860__FPv; defined
// outside this repo's src tree) used by CfObjectMove_resetMoveTarget.
void* getEffOwner(void* obj);
// vtable +0x14C flag-word bit queries (defined in CfObjectModel.cpp as plain
// global C++ functions) used by CfObjectMove_initAnimTarget's dispatch tail. extern "C":
// the retail symbols are the unmangled names.

// bdat column lookup helper (defined in kyoshin/cf/CfBdat.cpp, retail
// unmangled name). Declared here because the canonical CModelDispEquip.hpp
// declaration conflicts with CfObjectModel.hpp's Scn_IsAnimActiveOrNull (C-linkage
// overload) and CfBdat.hpp (read-only) does not declare it.
extern "C" u32 bdatBitFromCol(u32 param1, const char* column, u32 param3);

// Retail unmangled import used by the CfObjectMove wrappers: voice-request
// helper (defined in kyoshin/cf/voice/CCharVoice.cpp). The CCharVoice member
// declaration takes three args; retail func_800BE898 forwards only `this`
// (addi r3,+0x28; b), so a one-arg C-ABI form is declared here to
// reproduce the call site exactly.
extern "C" bool playGated(void* moveObj);
// One-arg call form of the CActParamAnim translation helper (defined 2-arg
// in kyoshin/action/CActParamAnim.cpp). Retail CfObject_UnkVirtualFunc22
// calls it with only r3 set - r4 is left as the incoming vec, which the
// base call below consumes (same scheme as the CfObjectModel setAnimSubPos
// use). C linkage keeps the call-site reloc at the unmangled retail name.

// One-arg call form of the camera-event flush helper (defined in
// kyoshin/cf/CfCamEvent.cpp, which declares it no-arg). Retail
// CfObject_UnkVirtualFunc22 calls it with the +0x98 sub-object in r3, so the
// arg-carrying form reproduces the null-check load landing in r3.
extern "C" void scnImN4DynStart(cf::CfObjectModelSub98* sub);
// EU-named camera-time helper (retail CfObject_syncModelRate calls it
// with the +0x38 sub-object's vtable +0xE4 query result in r3 and a float
// in f1); the US build keeps the EU name for this reloc.
extern "C" void CharEffSetSlotFloat(void* moveObj, float value);
// No-arg call form of the CCharEffect slot-release helper (defined in
// kyoshin/cf/CCharEffect.cpp with a self param). Retail
// CfObjectMove_flushEffectSlots calls it with the vtable query result
// leftover in r3 - the call site passes no argument.
// Two-arg call forms of the CCharEffect slot helpers (defined in
// kyoshin/cf/CCharEffect.cpp with (CCharEffect*, u32)). Retail
// CfObjectMove_setEffectSlotBit/18/20 pass the +0x38 sub-object's vtable
// +0xE4 query result leftover in r3 and the incoming r4 as the index; C
// linkage keeps the call relocs at the unmangled retail names (same scheme
// as the CharEffReleaseSlots0A10 no-arg form).
// Two-arg call forms of the CCharEffect slot helpers (defined in
// kyoshin/cf/CCharEffect.cpp). CharEffRemoveByPtr removes a pointer from the
// effect slot lists; CharEffIsSlotOccupied returns whether a slot is occupied.
// Retail CfObjectModel_UnkVirtualFunc18 / CfObjectMove_isEffectSlotUsed
// forward the +0x38 sub-object's vtable +0xE4 query result leftover in r3
// plus the incoming r4 (same scheme as the CharEffSetSlotBit family above).
namespace cf {
class CCharEffect;
}
bool CharEffIsSlotOccupied(cf::CCharEffect* moveObj, int idx);
// CCharEffect slot-detach helper (defined in kyoshin/cf/CCharEffect.cpp
// with (CCharEffect*, CCharEffectvtable*); CCharEffect.hpp is not
// included here, so the canonical typed form is not visible). C linkage
// keeps the call-site reloc at the plain retail name (same scheme as the
// CharEffSetSlotBit family above).
// Six-arg call form of the CCharEffect slot-register helper (defined in
// kyoshin/cf/CCharEffect.cpp with (CCharEffect*, u32, CCharEffectSlot*,
// u16, u16, u8); the call site only forwards register values, so the arg
// types below reproduce the retail call exactly - the s16 fourth arg emits
// the retail extsh at the call site).
// CActParamAnim helpers (defined in kyoshin/action/CActParamAnim.cpp,
// retail unmangled names). setTurnScale is the float-taking translation
// helper; startAnimSlot is declared in CActParamAnim.hpp.

// CActParamAnim-view helpers used by CfObjectMove::ensureAnimTargets (defined in
// kyoshin/action/CActParamAnim.cpp / CActParamAnimGame.cpp, retail
// unmangled names; the canonical CModelDispEquip.hpp declarations take
// CActParamAnimView* which is not visible here - CfObjectMove.hpp's
// Scn_IsAnimActiveOrNull C-linkage form conflicts with that header).
// AnimGame_SetStateFlags advances the view's animation model; attachAnimObj
// attaches a model list + state with a vtable-query parameter;
// getAnimModelId returns the C4 target's page id.
// Defined in kyoshin/cf/CActParamAnimGame.cpp with C++ linkage.
void AnimGame_SetStateFlags(cf::CActParamAnimGame* moveObj);
extern "C" void attachAnimObj(void* moveObj, void* object, void* state, u32 param);
extern "C" u32 getAnimModelId(void* moveObj);
// Heap query + MemManager allocate used by CfObjectMove::ensureAnimTargets's +0xC8 target
// construction (defined in CfRes.cpp / monolib; same declarations as
// CfCamEvent.hpp, which is not included here).
u32 CfRes_getHeapHandle();
// Model sub-object helper used by CfObjectMove::ensureAnimTargets's tail (defined in the
// monolib scene library, same family as simSetFlag2OnTree in
// CfObjectModel.hpp).
// CModelDisp release helper (defined in kyoshin/makecrystal/
// CModelDispMakeCrystal.cpp, retail unmangled name). Called by
// CfObjectMove_detachModelList for each +0xC8/+0xCC target while the
// +0x6D8 model list is present.
extern "C" void releaseAnimObj(void* moveObj, void* obj);
// CActParamAnim field setter (defined in kyoshin/action/CActParamAnim.cpp,
// retail unmangled name; the retail body is stw r4,0x8(r3); blr). C
// linkage keeps the call-site reloc at the plain retail name.
extern "C" void setAnimOwner(void* moveObj, void* value);
