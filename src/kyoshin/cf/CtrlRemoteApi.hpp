#pragma once

// Canonical C++ declarations for the helpers defined in CtrlRemote.cpp.
// Kept lean: callers that only need these functions do not have to include
// the full CtrlRemote view header.

#include <types.h>

// Defined in CtrlRemote.cpp. config/jp/symbols.txt records the retail name
// CtrlRemote_TouchBitByArg__Fi (C++ int parameter); US/EU relocations use the
// plain C name. r3 is the shared-buffer index and the value returned in r3 is
// consumed by callers (e.g. checkArtsFull compares it against 0x108/0x116).
extern "C" u32 CtrlRemote_TouchBitByArg(int arg);

// Whether a shared bit is set. Name-guess: retail expands the bool conversion
// (neg/or/srwi) inside larger conditions, which only an inline function gives.
inline bool isSharedBitSet(int bit) { return CtrlRemote_TouchBitByArg(bit) != 0; }

// Skill charts stay locked until shared bit 0x3356 is set.
// The result is an int: rebuildPartySelect's registers do not fit a bool.
inline int isSkillLocked() { return CtrlRemote_TouchBitByArg(0x3356) == 0; }

struct CtrlRemoteBuf;

u32 CtrlRemote_DispatchBufOp(void* dest, CtrlRemoteBuf* src, s32 type, u32 arg);
u32* CtrlRemote_GetSharedBufPtr();
int CtrlRemote_GetFixedSize1214();
u32* CtrlRemote_FetchSharedBufPtr();
void CtrlRemote_ResetSlotArrayObj(void* obj);
void CtrlRemote_ResetSlotArrayByIndex(u32 index);
extern "C" void CtrlRemote_InitSharedBufVoid();
extern "C" void CtrlRemote_SetSharedBit(u32 destination, u32 value);
namespace cf {
struct CtrlObjectParamWork;
}
// File-event id block (spCtrlObjectParamWork).
extern "C" cf::CtrlObjectParamWork* CtrlRemote_GetFileEventIds();
