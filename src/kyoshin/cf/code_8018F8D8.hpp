#pragma once
#include "kyoshin/code_800B06A4Api.hpp"

#include <types.h>
#include <monolib/work/CProcess.hpp>
#include <monolib/scn/CScn.hpp>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfResBuffer.hpp"


// 4-float value type used by func_8008566C.
struct UnkFloat4 {
    float field_0x0;
    float field_0x4;
    float field_0x8;
    float field_0xC;
};


// (Fake vtable proxies removed: player slots now dispatch through real
// cf::CfObject virtuals - UVF22/30/31/33/9; flag word is CfObject::mFlags68.
// See code_8018F8D8.cpp.)

// (Fake actor/pos vtable proxies removed: slots now dispatch through real
// cf::CObjectState (0x30), cf::CActorParam (0x158/0x18C/0x190/0x2BC/0x308)
// and cf::CfObject (0x84/0xAC) virtuals. See code_8018F8D8.cpp.)
namespace cf { class CfObjectActor; }

#include "kyoshin/cf/CfChainPick.hpp"  // CfChainPickResult + CfCmd_PickChain



// --- imports used by the Move / dispatcher functions ---------------------

// u16 pair tables read at element [1] by CfCmd_PartyMenuDisp's cmd-0x19 path.
// Sized [2]: MWCC only assumes .sbss small-data addressing (sda21 reloc)
// for extern arrays whose bounds are visible.
extern u16 gmFlagPairs48[2];
extern u16 gmFlagPairs4C[2];

// Object id looked up by CfCmd_PartyRebuild through func_8007FF6C (.sbss halfword, owner CfGameManager.cpp).
extern u16 gmInitArg;



// (Fake char-data vtable proxy removed: +0x17C sub-object slots 0xA4/0xA8
// now dispatch through real cf::CActorParam virtuals Func4/Func5.
// See code_8018F8D8.cpp.)


// Command handler table dispatched by CfResBuffer::pumpCommands through
// member-function pointers.
typedef int (CfResBuffer::*MenuCmdHandler)(u16, u32, u32*, u32);


// Party-slot character-data lookups used by CfCmd_PartyRebuild.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

// CActParamAnim page-id query (retail unmangled name; same form as CtrlAct.hpp).

// Imports of the CfResBuffer map/file-event handlers at the head of this TU
// (defined in CfRes.cpp / CfTFile.cpp / CfScript.cpp / CtrlRemote.cpp /
// CfGameManager.cpp / code_800B06A4.cpp).
namespace cf { struct CtrlObjectParamWork; }
extern "C" cf::CtrlObjectParamWork* CtrlRemote_GetFileEventIds();
int CfRes_tryRefreshSlot16C(int a, int b);
extern "C" void CTaskGame_setLoadScreen(int a, int b);
extern u16 gmGlobalFlag46;
extern u16 gmGlobalFlag42;  // current area id (reloadMapSection)
extern u16 gmGlobalFlag44;  // current area sub-id (reloadMapSection)
void CfRes_runUpdatePipeline();
void loadLayoutScales();
int CfRes_tryRefreshByBits(int a, int b);
extern "C" void updateReloadTypeState(u16 areaId, u16 subId);
void scanTboxByXY();  // code_800B06A4.cpp (C++ linkage)
