#pragma once

namespace cf { class CfObjectMove; }
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/code_8025FB10.hpp"  // Counter_TestBit (owner)
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/CTaskGameEff.hpp"
#include <monolib/math/CVec3.hpp>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

#include "kyoshin/cfsys/CfWalkerCore.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/CUICfManager.hpp"

namespace cf {

// ---------------------------------------------------------------------------
// vtable dispatch views (never instantiated; no vtables emitted).
// ---------------------------------------------------------------------------


// CBattleMan_FetchVisionObj result (battle-target record): ids at +0x0/+0x4.
struct CfWalkEA444 {
    u32 field_0;                               // 0x00
    u32 field_4;                               // 0x04
};

// Battle-effect spawn record built on the stack by Walker_FanfareBattleStart
// (memset to zero over the full 0x34 bytes, then three fields written).
struct CfWalkSpawnRec {
    u8 _00[0xC];                               // 0x00-0x0B
    u16 field_C;                               // 0x0C (effect id halfword)
    u32 field_10;                              // 0x10 (source value)
    u8 _14[0x20 - 0x14];                       // 0x14-0x1F
    f32 field_20;                              // 0x20 (float param)
    u8 _24[0x34 - 0x24];                       // 0x24-0x33
};

// Walker field_04 target: vtable slot 0x74 returns a status word.
class CfWalkField04 {
public:
    virtual void f00();                        // index 0
    virtual void f04();                        // index 1
    virtual void f08();                        // index 2
    virtual void f0C();                        // index 3
    virtual void f10();                        // index 4
    virtual void f14();                        // index 5
    virtual void f18();                        // index 6
    virtual void f1C();                        // index 7
    virtual void f20();                        // index 8
    virtual void f24();                        // index 9
    virtual void f28();                        // index 10
    virtual void f2C();                        // index 11
    virtual void f30();                        // index 12
    virtual void f34();                        // index 13
    virtual void f38();                        // index 14
    virtual void f3C();                        // index 15
    virtual void f40();                        // index 16
    virtual void f44();                        // index 17
    virtual void f48();                        // index 18
    virtual void f4C();                        // index 19
    virtual void f50();                        // index 20
    virtual void f54();                        // index 21
    virtual void f58();                        // index 22
    virtual void f5C();                        // index 23
    virtual void f60();                        // index 24
    virtual void f64();                        // index 25
    virtual void f68();                        // index 26
    virtual u32 vf74();                        // index 27 -> vtable 0x74
};

// Walker field_14 target: status word at +0x90.
struct CfWalkField14 {
    u8 _pad00[0x90];                           // 0x00-0x8F
    u32 field_90;                              // 0x90
};

// vfE4() result: vtable slot 0x10 called with no args.
class CfWalkFieldE4 {
public:
    virtual void e00();                        // index 0
    virtual void e04();                        // index 1
    virtual void e10();                        // index 2 -> vtable 0x10
};

// ---------------------------------------------------------------------------
// Phantom vtable views / record types for this unit's call sites. Never
// instantiated; only cast + call a slot, so no vtable is emitted.
// ---------------------------------------------------------------------------

// Battle sub-object (CfWalkActorObj::field_C4): position query virtuals.
class CfWalkSubC4 {
public:
    virtual void f0();                       // index 0
    virtual f32 vf0C();                      // index 1 -> vtable 0xC
    virtual void f2();                       // index 2
    virtual f32 vf14();                      // index 3 -> vtable 0x14
};

// Actor object from findObjectById (id -> object): flags at +0x64, move handle
// at +0x74, sub-object pointer at +0x98, battle sub-object at +0xC4, area
// id/step at +0x734/+0x738.
class CfWalkActorObj {
public:
    u8 _pad00[0x64];                       // 0x00-0x63 (vtable at 0)
    u32 field_64;                          // 0x64 flags
    u8 _pad68[0x74 - 0x68];                // 0x68-0x73
    void* field_74;                        // 0x74
    u8 _pad78[0x98 - 0x78];                // 0x78-0x97
    void* field_98;                        // 0x98
    u8 _pad9C[0xC4 - 0x9C];                // 0x9C-0xC3
    CfWalkSubC4* field_C4;                 // 0xC4 battle sub-object
    u8 _padC8[0x734 - 0xC8];               // 0xC8-0x733
    s32 field_734;                         // 0x734 area id
    u16 field_738;                         // 0x738 step
};


// Phantom vtable for actor sub-objects: slot 0x88 called with a flag.
class CfWalkSub88 {
public:
    virtual void f0();   virtual void f1();   virtual void f2();   virtual void f3();
    virtual void f4();   virtual void f5();   virtual void f6();   virtual void f7();
    virtual void f8();   virtual void f9();   virtual void f10();  virtual void f11();
    virtual void f12();  virtual void f13();  virtual void f14();  virtual void f15();
    virtual void f16();  virtual void f17();  virtual void f18();  virtual void f19();
    virtual void f20();  virtual void f21();  virtual void f22();  virtual void f23();
    virtual void f24();  virtual void f25();  virtual void f26();  virtual void f27();
    virtual void f28();  virtual void f29();  virtual void f30();  virtual void f31();
    virtual void vf88(u32 a);                // index 32 -> vtable 0x88
};

// Phantom vtable for actor objects: slot 0xAC returns the arts/action id.
class CfWalkObjAC {
public:
    virtual void f0();   virtual void f1();   virtual void f2();   virtual void f3();
    virtual void f4();   virtual void f5();   virtual void f6();   virtual void f7();
    virtual void f8();   virtual void f9();   virtual void f10();  virtual void f11();
    virtual void f12();  virtual void f13();  virtual void f14();  virtual void f15();
    virtual void f16();  virtual void f17();  virtual void f18();  virtual void f19();
    virtual void f20();  virtual void f21();  virtual void f22();  virtual void f23();
    virtual void f24();  virtual void f25();  virtual void f26();  virtual void f27();
    virtual void f28();  virtual void f29();  virtual void f30();  virtual void f31();
    virtual void f32();  virtual void f33();  virtual void f34();  virtual void f35();
    virtual void f36();  virtual void f37();  virtual void f38();  virtual void f39();
    virtual void f40();
    virtual void* vfAC();                    // index 41 -> vtable 0xAC
};

// vf2A4() result: battle-status flags at +0x78.
struct CfWalkVf2A4Result {
    u8 _00[0x78];                            // 0x00-0x77
    u32 field_78;                            // 0x78 flags
};

// Talk-source object (func_800BBC0C result): vtable slot 0x160, flags at +0x64.
class CfWalkTalkSrc {
public:
    virtual void t00(u32 a);                   // index 0 -> vtable 0x8
    virtual u32 t04(u32 a);                    // index 1 -> vtable 0xC
    virtual void t08(u32 a);                   // index 2 -> vtable 0x10
    virtual void t0C();                        // index 3
    virtual void t10(u32 a);                   // index 4 -> vtable 0x18
    virtual void t14();                        // index 5
    virtual void t18();                        // index 6
    virtual u32 t1C(u32 a);                    // index 7 -> vtable 0x24
    virtual void t20();                        // index 8
    virtual void t24();                        // index 9
    virtual void t28();                        // index 10
    virtual void t2C();                        // index 11
    virtual void t30();                        // index 12
    virtual void t34();                        // index 13
    virtual void t38();                        // index 14
    virtual void t3C();                        // index 15
    virtual void t40();                        // index 16
    virtual void t44();                        // index 17
    virtual void t48(u32 a);                   // index 18 -> vtable 0x50
    virtual void t4C();                        // index 19
    virtual void t50();                        // index 20
    virtual void t54();                        // index 21
    virtual void t58();                        // index 22
    virtual void t5C();                        // index 23
    virtual void t60();                        // index 24
    virtual void t64();                        // index 25
    virtual void t68();                        // index 26
    virtual void t6C();                        // index 27
    virtual void t70();                        // index 28
    virtual void t74();                        // index 29
    virtual void t78();                        // index 30
    virtual void t7C();                        // index 31
    virtual void t80();                        // index 32
    virtual void t84();                        // index 33
    virtual void t88();                        // index 34
    virtual void t8C();                        // index 35
    virtual void t90();                        // index 36
    virtual void t94();                        // index 37
    virtual void t98();                        // index 38
    virtual void t9C();                        // index 39
    virtual void tA0();                        // index 40
    virtual void tA4();                        // index 41
    virtual void tA8();                        // index 42
    virtual void tAC();                        // index 43
    virtual void tB0();                        // index 44
    virtual void tB4();                        // index 45
    virtual void tB8();                        // index 46
    virtual void tBC();                        // index 47
    virtual void tC0();                        // index 48
    virtual void tC4();                        // index 49
    virtual void tC8();                        // index 50
    virtual void tCC();                        // index 51
    virtual void tD0();                        // index 52
    virtual void tD4();                        // index 53
    virtual void tD8();                        // index 54
    virtual void tDC();                        // index 55
    virtual void tE0();                        // index 56
    virtual void tE4();                        // index 57
    virtual void tE8();                        // index 58
    virtual void tEC();                        // index 59
    virtual void tF0();                        // index 60
    virtual void tF4();                        // index 61
    virtual void tF8();                        // index 62
    virtual void tFC();                        // index 63
    virtual void t100();                       // index 64
    virtual void t104();                       // index 65
    virtual void t108();                       // index 66
    virtual void t10C();                       // index 67
    virtual void t110();                       // index 68
    virtual void t114();                       // index 69
    virtual void t118();                       // index 70
    virtual void t11C();                       // index 71
    virtual void t120();                       // index 72
    virtual void t124();                       // index 73
    virtual void t128();                       // index 74
    virtual void t12C();                       // index 75
    virtual void t130();                       // index 76
    virtual void t134();                       // index 77
    virtual void t138();                       // index 78
    virtual void t13C();                       // index 79
    virtual void t140();                       // index 80
    virtual void t144();                       // index 81
    virtual void t148();                       // index 82
    virtual void t14C();                       // index 83
    virtual void t150();                       // index 84
    virtual void t154();                       // index 85
    virtual void* t160();                      // index 86 -> vtable 0x160
    virtual u32 t164();                        // index 87 -> vtable 0x164
    virtual void t168();                       // index 88
    virtual f32 t16C();                        // index 89 -> vtable 0x16C
    virtual void t170();                       // index 90
    virtual f32 vf174();                       // index 91 -> vtable 0x174 (battle progress)
    virtual void t178();                       // index 92
    virtual void t17C();                       // index 93
    virtual void t180();                       // index 94
    virtual void t184();                       // index 95
    virtual void t188();                       // index 96
    virtual void t18C();                       // index 97
    virtual void t190();                       // index 98
    virtual void t194();                       // index 99
    virtual void t198();                       // index 100
    virtual void t19C();                       // index 101
    virtual void t1A0();                       // index 102
    virtual void t1A4();                       // index 103
    virtual void t1A8();                       // index 104
    virtual void t1AC(u32 a, const char* b);   // index 105 -> vtable 0x1AC
    virtual void t1B0();                       // index 106
    virtual void t1B4();                       // index 107
    virtual void t1B8();                       // index 108
    virtual void t1BC();                       // index 109
    virtual void t1C0();                       // index 110
    virtual void t1C4();                       // index 111
    virtual void t1C8();                       // index 112
    virtual void t1CC();                       // index 113
    virtual void t1D0();                       // index 114
    virtual void t1D4();                       // index 115
    virtual void t1D8();                       // index 116
    virtual void t1DC();                       // index 117
    virtual void t1E0();                       // index 118
    virtual void t1E4();                       // index 119
    virtual void t1E8();                       // index 120
    virtual void t1EC();                       // index 121
    virtual void t1F0();                       // index 122
    virtual void t1F4();                       // index 123
    virtual void t1F8();                       // index 124
    virtual void t1FC();                       // index 125
    virtual void t200();                       // index 126
    virtual void t204();                       // index 127
    virtual void t208();                       // index 128
    virtual void t20C();                       // index 129
    virtual void t210();                       // index 130
    virtual void t214();                       // index 131
    virtual void t218();                       // index 132
    virtual void t21C();                       // index 133
    virtual void t220();                       // index 134
    virtual void t224();                       // index 135
    virtual u32 vf228();                       // index 136 -> vtable 0x228 (state id)
    virtual u32 vf22C();                       // index 137 -> vtable 0x22C

    u8 _pad04[0x64 - 0x04];                    // 0x04-0x63
    u32 field_64;                              // 0x64 (flags)
    u32 field_68;                              // 0x68 (flags)
    u8 _pad6C[0x74 - 0x6C];                    // 0x6C-0x73
    u32 field_74;                              // 0x74
    u8 _pad78[0x8C - 0x78];                    // 0x78-0x8B
    u16 field_8C;                              // 0x8C
    u8 _pad8E[0x98 - 0x8E];                    // 0x8E-0x97
    u32 field_98;                              // 0x98
    u8 _pad9C[0xC4 - 0x9C];                    // 0x9C-0xC3
    u32 field_C4;                              // 0xC4
};



// Stack CRect view filled by insetRectToView; a signed 16-bit value is read
// back from +0x4.
struct CfWalkRect4 {
    u8 _00[0x04];                              // 0x00-0x03
    s16 field_4;                               // 0x4
    u8 _06[0x02];                              // 0x6-0x7
};

// Object behind the move sub-object's field_38 (battle object +0x3ED4):
// vtable slot 0x40 returns a status word.
class CfWalkField3ED4 {
public:
    virtual void f0();   virtual void f1();   virtual void f2();   virtual void f3();
    virtual void f4();   virtual void f5();   virtual void f6();   virtual void f7();
    virtual void f8();   virtual void f9();   virtual void f10();  virtual void f11();
    virtual void f12();  virtual void f13();
    virtual u32 vf40();                      // index 14 -> vtable 0x40
};


// Battle sub-object (talk-source field_C4): flags at +0x270 and +0x4EC.
struct CfWalkBattleSubC4 {
    u8 _00[0x270];                           // 0x00-0x26F
    u32 field_270;                           // 0x270
    u8 _274[0x4EC - 0x274];                  // 0x274-0x4EB
    u32 field_4EC;                           // 0x4EC
};

// Dynamic-cast result status bytes at +0x90/+0x91.
struct CfWalkCastFlags {
    u8 _00[0x90];                            // 0x00-0x8F
    u8 field_90;                             // 0x90
    u8 field_91;                             // 0x91
};

// Art/action record (UIWin_BuildFlagBufBySlot / UIWin_BuildFlagBufCanShow result): id word at +0x4.
struct CfWalkArtRec {
    u8 _00[0x4];                             // 0x00-0x03
    u32 field_4;                             // 0x4
};

} // namespace cf

// Singly-linked chain node (next pointer at +0); battle lists hang off the
// battle manager's head node.
struct CfWalkChainNode {
    CfWalkChainNode* next;                     // 0x0
};

// cf::CfGameManager view (getInstance__Q22cf13CfGameManagerFv result): the
// walker's battle-object handle lives at +0x80.
class CfWalkGameMgr {
public:
    u8 _pad00[0x80];                           // 0x00-0x7F
    void* field_80;                            // 0x80 battle-object handle
};

// Minimal view of cf::CBattleManager for the vtable slots this TU calls
// (setPartyMaskFlag at 0x1c). The real class lives in CBattleManager.hpp, which
// is not included here: its CChainActorList.hpp/CSuddenCommu.hpp chain
// conflicts on the testActorStatus extern "C" declaration. With -RTTI on,
// declared index N -> vtable offset (N+2)*4.
class CfWalkBMView {
public:
    virtual void vf08();                    // index 0 -> vtable 0x8
    virtual void vf0C();                    // index 1
    virtual void vf10();                    // index 2 -> vtable 0x10
    virtual void vf14();                    // index 3
    virtual void vf18();                    // index 4
    virtual void setPartyMaskFlag(u32 a, u32 b);  // index 5 -> vtable 0x1c
    virtual void vf20();                    // index 6
    virtual void vf24();                    // index 7
    virtual u32 vf28(u32 a);                // index 8 -> vtable 0x28

    u8 _pad04[0x08 - 0x04];                    // 0x04-0x07
    CfWalkChainNode* field_08;                 // 0x08 battle list head
    u8 _pad0C[0x28 - 0x0C];                    // 0x0C-0x27
    CfWalkChainNode* field_28;                 // 0x28 battle list head
    u8 _pad2C[0x48 - 0x2C];                    // 0x2C-0x47
    CfWalkChainNode* field_48;                 // 0x48 battle list head (walk sweep)
    u8 _pad4C[0x194 - 0x4C];                   // 0x4C-0x193
    s32 field_194;                             // 0x194 live-battle count/turn frame
    u8 _pad198[0x1AA - 0x198];                 // 0x198-0x1A9
    u8 field_1AA;                              // 0x1AA (battle-state flag)
    u8 _pad1AB[0x20C8 - 0x1AB];                // 0x1AB-0x20C7
    s16 field_20C8;                            // 0x20C8
};

// C++-mangled import (retail symbol findObjectById__Fi; declared here so MWCC
// emits the mangled reloc name).
extern void* findObjectById(int id);

// isGlobalCamFlagSet__Fi: presentation/event flag-bit probe (mangled C++ match).


// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)

extern "C" {
extern "C" void updatePosition(void* self);
void UIWin_BuildFlagBufRec(u32 a, u32 b, u32 c);
bool QstCnt_HasInstance_6B94(void);

u32 getControllerWordA33C__Q22cf13CfGameManagerFv();
u32 getControllerWordA37C__Q22cf13CfGameManagerFv();
int isQuestLogMenuActive(void);
int KizunagramIsCreated(void);
int CMenuTutorialList_IsActive(void);
void MenuUpdate_SignalGlobalField64(void);
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
void CfObjectMove_relaySubB0Slot58(void* sub, u32 a, u32 b, u32 c); // 3-arg form: this TU passes st in r6 (retail 800C5850); CfObjectImplPc passes 2, so the relay stays a free function
// Shop-exchange flag (CMenuItemExchange.cpp): bare retail symbol, so C linkage.
// Defined in CMenuItemExchange.cpp (C++ linkage).
// Enum-list helpers: get__16CfEnumListHolderFv is the extern "C" void* form
// from CVision.hpp / CtrlPc.hpp (already in scope); the rest are TU-local.
cf::CfObjectMove* func_800BBC0C(void* objParam);
int UIWin_HasPendingUpdate(int v);
void* getPlayer__Q22cf13CfGameManagerFi(int index);
void CfObjectTbox_ForwardToImpl(void* obj, int flag);
void UIWin_ControlWindowLists(u32 a, u32 b);
void cfCam_setClear04(void* obj, u32 mask, int flag);

void simSetLeafAnimTag(void* obj, u32 flags);
void CItem_openAreaEventBox(u32 a, u32 b);
extern "C" void handleFieldTransition__Q22cf13CfGameManagerFv(); // CfGameManagerUnityHelpers.hpp (stub def)
void* __dynamic_cast(void* obj, long offset, const void* srcType, const void* dstType, void* tmp);

// Enum-list / selector helpers (CfObjectEnumList + selector subsystem).

// Bdat table helpers.
void* Bdat_GetTable_AA34(void);
u32 Bdat_GetMaxRow_B1EC(void* bdat);
void UIWin_CreateTalkWin(u32 obj, const char* str, int flag);
int UIWin_PackHiLo(u32 a, int b);
void awardCount91(void);
void awardCount8F(void);
int rand(void);

// Battle-manager effect/party helpers.
void CCharVoiceMan_EnqueueBattleBeginVoice(void* obj);
u32 func_80084654__Q22cf13CfGameManagerFv(int flag);
// NOTE: real decl below returns cf::CfWalkEA444* via overload-free rename.

// Action/art play + system helpers.
void insetRectToView__5CViewFRQ22ml5CRectP5CView(void* rect, void* view);

// cf::CfGameManager::isAnyFieldFlagSet (retail mangled C++ name).
int CtrlNpcIsActive(void);
// getInstance__11CSysWinBuffFv is declared in CMainMenu.hpp (already in scope).
int TalkWin_IsActive_CD24(void);
void UIWin_ShowTalkWindow(void* obj);
void CtrlRemote_SetSharedBit(u32 destination, u32 value);
void awardQuestFlags(void);
void CtrlObjectParam_SetWorkTailValue(u32 id);
void* UIWin_BuildFlagBufBySlot(u32 id);
void* UIWin_BuildFlagBufCanShow(u32 id);
void UIWin_ThunkFlagBufReset(void* obj);
void UIWin_FlagBufReset(void* obj);
int UIWin_GetTimer(void);
void UIWin_ClearTimer(void);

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
// RTTI typeinfo labels for the move sub-object dynamic_cast. Declared as
// 4-byte pointers so MWCC treats them as sdata2 (emits li @sda21, not lis/addi).
extern const void* lbl_eu_80661CB0;
extern const void* __RTTI__Q22cf8CfObject;
extern char lbl_eu_80573E18[];  // .data CItemFour block (non-SDA)

// Random helper (C++ linkage; mangles to retail mtRand__Q22ml4mathFi).
namespace ml {
namespace math {
int mtRand(int n);
}
}
