#pragma once

namespace cf { class CfObjectMove; class CtrlBase; }
#include "kyoshin/cf/CfAward.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/menu/CMenuKizunagram.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/code_8025FB10.hpp"  // owner->TestBit()
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/CTaskGameEff.hpp"
#include <monolib/math/CVec3.hpp>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

#include "kyoshin/cfsys/CfWalkerCore.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>


// isGlobalCamFlagSet__Fi: presentation/event flag-bit probe (mangled C++ match).


// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)

int QstCnt_HasInstance_6B94();  // owner: CMenuQstCnt.hpp
extern "C" {

int CMenuTutorialList_IsActive(void);
void MenuUpdate_SignalGlobalField64(void);
void CfObjectMove_relaySubB0Slot58(void* sub, u32 a, u32 b, u32 c); // 3-arg form: this TU passes st in r6 (retail 800C5850); CfObjectImplPc passes 2, so the relay stays a free function


// Enum-list / selector helpers (CfObjectEnumList + selector subsystem).

// Bdat table helpers.


// cf::CfGameManager::isAnyFieldFlagSet (retail mangled C++ name).
// getInstance__11CSysWinBuffFv is declared in CMainMenu.hpp (already in scope).
int TalkWin_IsActive_CD24(void);
void CtrlRemote_SetSharedBit(u32 destination, u32 value);

// Enum-list constructors (decompiler placeholder addresses; same pattern as
// __dt__16CfEnumListHolderFv).

}
u8 ItemEx_GetFlagByte(); // CMenuItemExchange.cpp

// sdata2 literals referenced by this unit (global scope: not mangled).
// const so MWCC treats the load as a constant and hoists it to the top of
// the store block (retail Walker_ResetBattleHook shape; MWCC_CASES §extern const
// float hoist).
extern const f32 lbl_eu_80666B84;
extern f32 lbl_eu_80666BA4;

// Global-scope data symbols (MWCC does not mangle global variable names).
extern u32 gmPauseFlags;   // presentation bitfield 2 (.sbss)
extern f32 lbl_eu_80666B8C;   // sdata2 constant
extern const f32 lbl_eu_80666B88;  // sdata2 constant (0.5f)
extern char lbl_eu_804FC694[];  // .rodata string/buffer

// Random helper (C++ linkage; mangles to retail mtRand__Q22ml4mathFi).
namespace ml {
namespace math {
int mtRand(int n);
}
}
