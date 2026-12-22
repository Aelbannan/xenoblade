#pragma once

#include <types.h>
#include "kyoshin/cf/IFlagEvent.hpp"

namespace cf {

// Empty base: retail's RTTI list for CfAward names only this class.
class CAwardBase {
};

// Listens for flag events and re-checks the affinity awards. IFlagEvent is a
// private base (absent from the RTTI list); its vptr is at +0x00, and since
// CAwardBase has no virtuals the class keeps a second vptr of its own at +0x04.
class CfAward : public CAwardBase, private IFlagEvent {
public:
    CfAward();
    virtual ~CfAward();
    virtual void FlagEvent1(int val, int arg2, int arg3);
};

} // namespace cf

// Award / achievement helpers (bodies in CfAward.cpp). Each one bumps or
// tests story/collection flags and queues the matching SysWinLog award event.

void awardCollectCount(int val);
void awardCount8F();
void awardCount91();
void awardQuestFlags();
void awardAffinity();
int isCollepediaId(int v);
u32 chkAwardFlags98();
u32 chkAwardFlags99();
u32 chkAwardFlags9A();
u32 chkAwardFlags9B();
u32 chkAwardFlags9C();
u32 chkAwardFlags9D();
s32 countCollepedia();
