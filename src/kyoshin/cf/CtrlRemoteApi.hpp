#pragma once

// The game flags of the save data and the listeners told about their
// changes.

#include <types.h>
#include "kyoshin/cf/CfGameFlag.hpp"

// Skill charts stay locked until their tutorial was shown.
inline int isSkillLocked() { return getGameFlag(FLAG_TUTORIAL_PASSIVE_SKILL) == 0; }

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
// File-event id block (spCtrlObjectParamWork).
extern "C" cf::CtrlObjectParamWork* CtrlRemote_GetFileEventIds();
