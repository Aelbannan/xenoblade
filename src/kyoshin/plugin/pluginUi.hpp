#pragma once

// pluginUi -- UI-related plugin commands for the VM scripting system,
// registered by name through pluginCommandTable.

#include <types.h>
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/vm/yvm2.h"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager.hpp"


// ---------------------------------------------------------------------------
// Imports (the struct/label externs at global scope keep their plain names
// since MWCC does not mangle global variables).
// ---------------------------------------------------------------------------


namespace cf { class CfObject; }

// 3-entry u32 table (player-slot effect ids) copied onto the stack by setTrust.
struct CfSlotTable {
    u32 values[3];  // 0x0
};
extern CfSlotTable pluginTrustEffectSlots;

// The int->double conversion magic (lbl_eu_80665DC0) is planted as a TU-local

// pool entry with it (see the comment there).

// VM plugin command table (retail .data 0x80525D68, 38 name/function pairs).
// Defined in pluginUi.cpp as a typed pointer table; vmPluginRegist takes its
// address (decays identically for any array type, so call code is unchanged).
extern const void* pluginCommandTable[];


// Shared BDAT character-name table pointer (.sbss); resolved by
// BdatGetPtrDirect against the "name" key.

// Sub-object hanging off the player at +0x3ED4 (real owner:
// cf::CfObjectImplWalker, whose vf40 at +0x40 is the talk-busy probe used
// by winTalkWait); handed to CfObjectImplWalker::stepBattleArts (pcTalk).
namespace cf { class CfObjectImplWalker; }
struct PcBattleTalkObj {
    u8 _00[0x3ED4];
    cf::CfObjectImplWalker* walker; // +0x3ED4: player's walker impl (stepBattleArts in pcTalk; talk-busy flag in winTalkWait)
};

void pluginUiRegist();

class IUIWindow;

// Imports with unmangled retail symbols (owning TUs: CCol6System, CtrlRemote,
// CUICfManager, ocBdat).
extern "C" {
void InitCol6LodTables();
void CtrlRemote_SetSharedBit(u32 index, u32 value);
int CUICfManager_isUIBusy();
// Character-table row count (setLastTalkNpc).
u32 Bdat_GetMaxRow_B1EC(void* tbl);
// Retail keeps two file-local winTalk commands (this TU and ocUnit) under the
// same flat name; both stay C until the pair is split by address.
int winTalk(VMThread* pThread);
}

// VM plugin commands (registered through pluginCommandTable).
int winTalkNoName(VMThread* pThread);
int fadeIn_1(VMThread* pThread);
int fadeOut_1(VMThread* pThread);
int fadeWait_1(VMThread* pThread);
int createCol6Sys(VMThread* pThread);
int createCol6Hint(VMThread* pThread);
int createCol6Invite(VMThread* pThread);
int createCol6Init(VMThread* pThread);
int checkCol6Bat(VMThread* pThread);
int simpleEventStart(VMThread* pThread);
int simpleEventEnd(VMThread* pThread);
int setTrust(VMThread* pThread);
int setItemMulti(VMThread* pThread);
int setKizunaTalk(VMThread* pThread);
int winSys(VMThread* pThread);
int winSysSelect(VMThread* pThread);
int mesGetArts(VMThread* pThread);
int pcTalk(VMThread* pThread);
int winTalkWait(VMThread* pThread);
int getSelectNum(VMThread* pThread);
int mesAddPT(VMThread* pThread);
int mesSubPT(VMThread* pThread);
int mesVisionON();
int mesVisionOFF();
int mesMonadoON();
int mesMonadoOFF();
int ptChangeNotice();
int save();
int kizunaTalkStart();
int kizunaTalkEnd();
int isPrioReq(VMThread* pThread);
int gameClear(VMThread* pThread);
// Set the last-talked NPC by script index: find the row whose key equals
// the id and record its ordinal.
int setLastTalkNpc(VMThread* pThread);
int isSETalkVoiceWait(VMThread* pThread);
int uiSetSETalkVoiceWait(VMThread* pThread);
int uiClearSETalkVoiceWait(VMThread* pThread);
IUIWindow* UIWin_CreateSaveWin();
