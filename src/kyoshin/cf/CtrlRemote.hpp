#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include <types.h>
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp" // getObjectAt owner declaration
#include "kyoshin/cf/CfMapEffectManager.hpp" // MapFx_ResolveOwner owner declaration
#include "kyoshin/menu/CMenuZeal.hpp"
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
u32 CfRes_getHeapHandle();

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




// Serialized control-data buffer parsed by CtrlRemote_DispatchBufOp:
// [0x00 u32 kind][0x04 u32 payload size][0x08 payload bytes].
struct CtrlRemoteBuf {
    u32 field_00;   // 0x00
    u32 mSize;      // 0x04
    u8 mData[4];    // 0x08 (payload follows the 8-byte header)
};

// Typed-parse helpers dispatched by CtrlRemote_DispatchBufOp. Retail bodies live in the
// retail binary (not decompiled in this TU) - declare only so the call sites
// emit real `bl` relocs instead of inlining. C linkage keeps the retail
// unmangled reloc names.
extern "C" u32 CtrlRemote_DecodeLZSS(cf::CtrlRemote* dest, CtrlRemoteBuf* buf, u32 arg);
extern "C" u32 CtrlRemote_RunWithHeapCtx(cf::CtrlRemote* dest, CtrlRemoteBuf* buf, u32 arg);
extern "C" u32 CtrlRemote_DecodeDict(cf::CtrlRemote* dest, CtrlRemoteBuf* buf, u32 arg);

// zlib heap alloc/free callbacks installed into the inflate z_stream (zalloc/
// zfree); defined in this TU (C linkage so the address-of relocs match retail).
extern "C" void* CtrlRemote_AllocZeroed(void* opaque, unsigned int items, unsigned int size);
extern "C" void CtrlRemote_FreeBuffer(void* opaque, void* ptr);

// Object stored in the shared control-data slots (buf + 0x1234 + 4*i);
// vtable slot 3 (offset 0x0C) receives (index, clamped value, extracted bits)
// when CtrlRemote_WriteBufBits writes a control-data field.
class CtrlDataSlotObj {
public:
    virtual void vf00();
    virtual void vf03(u32 index, u32 value, u32 bits);
};

// Retail bit-setter over the control-data buffer; defined in this TU.
extern "C" void CtrlRemote_WriteBufBits(u32* buffer, u32 index, u32 value);

// Control-index -> (word pointer, type, sub-index) mapper; defined in this TU.
extern "C" u32* CtrlRemote_MapDataIndex(u32* buffer, s32 index, s32* typeOut, s32* idxOut);

// External data (retail linker symbols)
extern "C" u32 sCtrlRemoteSharedBuf[];
extern "C" u8 sCtrlRemoteBufInitialized;
extern u32 sCtrlRemoteHalfMasks[2];
extern "C" u32 sCtrlRemoteByteMasks[4];
extern "C" u32 sCtrlRemoteBitMasks[32];

// CtrlObjectParam work buffer; CtrlRemote_GetFileEventIds returns it (retail: lwz r3, spCtrlObjectParamWork@sda21).
namespace cf { struct CtrlObjectParamWork; }
extern cf::CtrlObjectParamWork* spCtrlObjectParamWork;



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


// findObjectById result view for CtrlRemote_MenuComboSweep: combo/target id at +0x74.
struct CtrlVoiceSweepView {
    u8 _00[0x74];
    u32 mField74;               // 0x74
};



// Sub-object pointed to by the voice-owner interface data field at +0xC4
// (func_80098EF8): flag words at 0x270/0x274 and a u16 at 0x530.
struct CtrlVoiceSubC4 {
    u8 _00[0x270];
    u32 mField270;              // 0x270
    u32 mField274;              // 0x274
    u8 _278[0x530 - 0x278];
    u16 mField530;              // 0x530
};

// Embedded voice-owner interface at player+0x3E9C: data pointer at +0xC4
// (the cf::CfObjectMove base of the player actor).
struct CtrlVoiceOwnerC4View {
    u8 _00[0xC4];
    CtrlVoiceSubC4* mFieldC4;   // 0xC4
};

#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

// Result of the game-manager sub-object's vf05() (vtable slot 0x1C): float
// at +0x04.
struct CtrlGm8Vf1CRes {
    u8 _00[0x04];
    f32 mField4;                // 0x04
};

// Game-manager sub-object view exposing vf05 at slot 0x1C with a result
// pointer (the UnkClass_800821F8View decl in CtrlPc.hpp declares it void).
class CtrlGm8Vf1C {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual CtrlGm8Vf1CRes* vf05();  // vtable slot 0x1C
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09(void* arg);    // 0x2C
    u32 mField4;                     // 0x04
};

// nw4r math helpers and battle-manager chain probe (retail C-ABI names).
u32 SkipTimer_IsActiveFlag();

// Debug-assert strings pooled by the Warning call in func_80098EF8 (retail
// .data at 0x80526324 / 0x80526300).

// sdata2 float constant stored to the 32-float ring by CtrlRemote_FrameUpdate.
// const declaration so MWCC references the retail pool slot directly.
extern const f32 lbl_eu_80666748;

// ---------------------------------------------------------------------------
// Imports / views used by CtrlRemote_MenuBattleSweep.
// ---------------------------------------------------------------------------

// Selector-system helpers (retail C-ABI names; CfObjectSelectorObj.cpp).




// Second global flag word probed by func_80098EF8 (retail sda21 access).
extern u32 gmPauseFlags;



// Menu base teardown/recreate (menu/CMenuArtsSelect.cpp; retail exports the
// unmangled C-ABI name).
extern "C" u32 CUICfManager_queueMoveBaseMenu();

// Circular list node used by the +0x28 head (next at +0x00).
struct CtrlSweepNode {
    CtrlSweepNode* mNext;       // 0x00
};

// Battle-manager view for CtrlRemote_MenuComboSweep's list sweep: +0x28 circular list head
// (next link at +0x00), +0x1AA battle-state byte, +0x20C8 signed timer word.
struct CtrlBmSweepView {
    u8 _00[0x28];
    CtrlSweepNode* mField28;    // 0x28 list head
    u8 _2C[0x1AA - 0x2C];
    u8 mField1AA;               // 0x1AA
    u8 _1AB[0x20C8 - 0x1AB];
    s16 mField20C8;             // 0x20C8
};

// MapFx_ResolveOwner result view for CtrlRemote_MenuComboSweep's sweep: u16 state word at
// +0x3388 (bit 0x10) and u32 combo word at +0x3E98, with the opaque voice-
// owner region at +0x3E9C.
struct CtrlAccSweepView {
    u8 _00[0x3388];
    u16 mField3388;             // 0x3388
    u8 _338A[0x3E98 - 0x338A];
    u32 mField3E98;             // 0x3E98
    u8 mOwner3E9C[0x10];        // 0x3E9C voice-owner region (opaque)
};

// Enum-list view with CtrlRemote_MenuComboSweep's counter word at +0x3030.
struct CtrlEnumListSweep {
    u8 _00[0x620];
    u32 count;                  // 0x620
    u8 _624[0x3030 - 0x624];
    u32 mField3030;             // 0x3030
};

// ---------------------------------------------------------------------------
// Imports / views used by CtrlRemote_ArtsWindowDispatch.
// ---------------------------------------------------------------------------


namespace cf {
class CChainState;
class CfObjectActor;
}  // namespace cf


u32 CtrlRemote_TestSharedBit(u32* buffer, s32 index);
