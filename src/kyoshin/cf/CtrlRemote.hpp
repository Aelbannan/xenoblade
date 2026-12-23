#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include <types.h>
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp" // getObjectAt owner declaration
#include "kyoshin/cf/CfMapEffectManager.hpp" // MapFx_ResolveOwner owner declaration
#include "kyoshin/menu/CMenuZeal.hpp"


// Player-object state/event probe (retail unmangled C-ABI name; arg1 is the
// actor object + 0x8 state region, arg2 a probe id).
// NOTE: declared with void* to match CfObjectImplMove.hpp (both headers are
// included together in some TUs; extern "C" funcs cannot be overloaded).

// Global flag-bit probe on the game-manager state word. Retail symbol is the
// C++-mangled isGlobalCamFlagSet__Fi, so this is a plain global C++ declaration
// (CfCam.cpp defines it under C linkage with the same linker name).


namespace cf {
class CtrlRemote;
class CtrlPc;
}




// ---------------------------------------------------------------------------
// Imports / view types used by the CtrlRemote_MenuComboSweep pad-handler sweep.
// ---------------------------------------------------------------------------



// Voice/battle-list sweep helpers (retail unmangled C-ABI names).
// Retail call site passes no argument (r3 left over from the previous call);
// matches the CtrlPc.hpp declaration.


// Actor-state gate probe (retail unmangled C-ABI name; see CfCam.hpp).

// Voice-manager sweep helpers and the sudden-commu active check. Retail
// relocs are the unmangled C names, so these are extern "C" imports.
void CCharVoiceMan_EnqueueOrderVoice1();
void CCharVoiceMan_FlagPendingVoice();
void CCharVoiceMan_EnqueueOrderVoice0();
void CCharVoiceMan_EnqueueOrderVoice2();


#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

// nw4r math helpers and battle-manager chain probe (retail C-ABI names).
u32 SkipTimer_IsActiveFlag();

// Debug-assert strings pooled by the Warning call in func_80098EF8 (retail
// .data at 0x80526324 / 0x80526300).

// sdata2 float constant stored to the 32-float ring by CtrlRemote_FrameUpdate.
// const declaration so MWCC references the retail pool slot directly.

// ---------------------------------------------------------------------------
// Imports / views used by CtrlRemote_MenuBattleSweep.
// ---------------------------------------------------------------------------

// Selector-system helpers (retail C-ABI names; CfObjectSelectorObj.cpp).




// Second global flag word probed by func_80098EF8 (retail sda21 access).
#include "kyoshin/cf/CfGameManagerData.hpp"



// Menu base teardown/recreate (menu/CMenuArtsSelect.cpp; retail exports the
// unmangled C-ABI name).
extern "C" u32 CUICfManager_queueMoveBaseMenu();

// ---------------------------------------------------------------------------
// Imports / views used by CtrlRemote_ArtsWindowDispatch.
// ---------------------------------------------------------------------------


namespace cf {
class CChainState;
class CfObjectActor;
}  // namespace cf


