#pragma once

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
// Actor reference used by CfCmd_PickChain (both the queried actor and the
// enum-list candidates share this layout prefix).
struct FuncActorRef {
    u8 _00[0x4];
    u8* stateWordSubObject;           // +0x04 state-word sub-object (vf30)
    u8* tagListSubObject;             // +0x08 tag-list sub-object
    u8 _0c[0x3388 - 0xc];
    volatile u16 statusBits;          // +0x3388 status bits (bit 28 probed)
    u8 _338a[0x3e9c - 0x338a];
    u8* positionSubObject;            // +0x3E9C position sub-object
    u8 _3ea0[0x3f28 - 0x3ea0];
    volatile u16 stateWord;           // +0x3F28 state word
    u8 _3f2a[0x3f60 - 0x3f2a];
    cf::CActParamAnimGame* primaryAnimTarget; // +0x3F60 primary anim target (CfObjectMove::mTarget[0])
    u8 _3f64[0x44d8 - 0x3f64];
    float distanceBias;               // +0x44D8 distance bias
};

// Result record written by CfCmd_PickChain (first argument).
struct FuncResultRef {
    u8 _00[0x4];
    volatile u32 resultCode;                  // +0x04 result code
    volatile u32 secondaryFlag;                  // +0x08 secondary flag
    FuncActorRef* chosenActor;         // +0x0C chosen actor
};

// Battle-manager view for CfCmd_PickChain.
struct BmView90940 {
    u8 _0[0x194];
    volatile u32 progressCounter;                 // +0x194 progress counter
    u8 _198[0x1aa - 0x198];
    volatile u8 battleActive;                  // +0x1AA battle-active byte
};
struct BmByte261A4 {
    u8 _0[0x261a4];
    volatile u8 field_0x261a4;
};

// Sub-object at talk/state pointer +0x374.
// Enum list view used by CfCmd_PickChain's candidate sweep.
struct CfEnumList90940 {
    u8 _0[0x620];
    volatile u32 count;               // +0x620 element count
};


// --- imports used by the Move / dispatcher functions ---------------------

// u16 pair tables read at element [1] by CfCmd_PartyMenuDisp's cmd-0x19 path.
// Sized [2]: MWCC only assumes .sbss small-data addressing (sda21 reloc)
// for extern arrays whose bounds are visible.
extern u16 gmFlagPairs48[2];
extern u16 gmFlagPairs4C[2];

// Object id looked up by CfCmd_PartyRebuild through func_8007FF6C (.sdata halfword).
extern const u16 gmInitArg;


// CfGameManager pre-mangled imports (same convention as CPartyStateWin.hpp:
// verbatim retail symbols, real argument shapes observed at call sites).
extern "C" cf::CfObjectMove* func_8007FF6C__Q22cf13CfGameManagerFv(u16 objectId,
                                                                    void* obj,
                                                                    u32 selector,
                                                                    float amount);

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
extern "C" void CfScript_LoadSlot0(const char* name);
int CfRes_tryRefreshSlot16C(int a, int b);
extern "C" void runMgrTeardownSeq();
extern "C" int CfRes_tryDelegateLoad1(int a, int b);
char* CfRes_getInstPtr170();
int CfRes_resolveSelfPacked(void* self, int arg2);
extern "C" void CTaskGame_setLoadScreen(int a, int b);
extern u16 gmGlobalFlag46;
extern u16 gmGlobalFlag42;  // current area id (reloadMapSection)
extern u16 gmGlobalFlag44;  // current area sub-id (reloadMapSection)
u32 CfTFile_TestField828(u8* self);
void CfRes_runUpdatePipeline();
void loadLayoutScales();
int CfRes_tryRefreshByBits(int a, int b);
extern "C" void CfScript_FlagSlot0();
extern "C" void updateReloadTypeState(u32 a, u32 b);
void scanTboxByXY();  // code_800B06A4.cpp (C++ linkage)
