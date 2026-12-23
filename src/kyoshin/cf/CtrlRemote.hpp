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

// Typed-parse helpers dispatched by CtrlRemote_DispatchBufOp (defined in
// CtrlRemote.cpp). C linkage keeps the retail unmangled reloc names.
extern "C" u32 CtrlRemote_DecodeLZSS(void* dest, CtrlRemoteBuf* buf, u32 arg);
extern "C" u32 CtrlRemote_RunWithHeapCtx(void* dest, CtrlRemoteBuf* buf, u32 arg);
extern "C" u32 CtrlRemote_DecodeDict(void* dest, CtrlRemoteBuf* buf, u32 arg);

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


#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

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


u32 CtrlRemote_TestSharedBit(u32* buffer, s32 index);
