#pragma once

#include <types.h>
#include "kyoshin/cf/IFlagEvent.hpp"

namespace cf {

// Empty base: the RTTI of CfAward lists only this class.
class CAwardBase {
};

// Listens for flag events and checks the affinity awards again. IFlagEvent is a private base: it is not in the RTTI
// base list.
class CfAward : public CAwardBase, private IFlagEvent {
public:
    CfAward();
    virtual ~CfAward();
    virtual void FlagEvent1(int id, int value, int oldValue);
};

} // namespace cf

// Award / achievement helpers (bodies in CfAward.cpp). Each one bumps or
// tests story/collection flags and queues the matching SysWinLog award event.

void awardNamedCount(int val);
// Counts a talk with an NPC, and a reply in a talk between party members. name-guess
void awardCountTalk();
void awardCountReply();
void awardQuestFlags();
void awardAffinity();
int isNamedId(int v);
u32 chkAwardFlags98();
u32 chkAwardFlags99();
u32 chkAwardFlags9A();
u32 chkAwardFlags9B();
u32 chkAwardFlags9C();
u32 chkAwardFlags9D();
s32 countNamedDefeated();
