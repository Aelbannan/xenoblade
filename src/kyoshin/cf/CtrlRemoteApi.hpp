#pragma once

// The shared bits and values of the save data and the listeners told about their
// changes.

#include <types.h>

// Reads the shared value with this index.
extern "C" u32 CtrlRemote_TouchBitByArg(int arg);

// name-guess: whether a shared bit is set.
inline bool isSharedBitSet(int bit) { return CtrlRemote_TouchBitByArg(bit) != 0; }

// Skill charts stay locked until shared bit 0x3356 is set.
inline int isSkillLocked() { return CtrlRemote_TouchBitByArg(0x3356) == 0; }

struct CtrlRemoteBuf;
namespace cf {
class IFlagEvent;
struct CtrlObjectParamWork;
}

u32 CtrlRemote_DispatchBufOp(void* dest, CtrlRemoteBuf* src, s32 type, u32 arg);
u32* CtrlRemote_GetSharedBufPtr();
int CtrlRemote_GetFixedSize1214();
u32* CtrlRemote_FetchSharedBufPtr();
void CtrlRemote_AddFlagEvent(cf::IFlagEvent* event);
void CtrlRemote_RemoveFlagEvent(cf::IFlagEvent* event);
void CtrlRemote_InitSharedBufVoid();
extern "C" void CtrlRemote_SetSharedBit(u32 destination, u32 value);
// File-event id block (spCtrlObjectParamWork).
extern "C" cf::CtrlObjectParamWork* CtrlRemote_GetFileEventIds();
