#pragma once

#include <types.h>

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
