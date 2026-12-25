#pragma once

// The game flags of the save data and the listeners told about their
// changes.

#include <types.h>
#include "kyoshin/cf/CfGameFlag.hpp"

// Skill charts stay locked until their tutorial was shown.
inline int isSkillLocked() { return getGameFlag(FLAG_TUTORIAL_PASSIVE_SKILL) == 0; }

// A packed file: an 8-byte header and the payload.
struct CtrlRemoteBuf {
    char mKind[4];  // 0x00 - kind of the file, "map" or "lgt" for example (map archives)
    u32 mSize;      // 0x04 - unpacked size
    u8 mData[4];    // 0x08
};

namespace cf {
class IFlagEvent;
struct CtrlObjectParamWork;
}

u32 decodeBuffer(void* dest, CtrlRemoteBuf* src, s32 type, u32 packedSize);
u32* getGameFlagData();
int getGameFlagDataSize();
u32* fetchGameFlagData();
void addFlagEvent(cf::IFlagEvent* event);
void removeFlagEvent(cf::IFlagEvent* event);
void clearGameFlagData();
