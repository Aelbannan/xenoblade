#pragma once

#include <types.h>

// Counters for the awards of battles, chains and hits.
namespace cf { class CfObjectActor; class CActorParam; class CActorParamStatusTable; struct CActorMove; }

u32 addAwardProgress(u32 id, u32 amount);
void raiseAward(u32 id);

void pollAwardBattleEnd();
void resetAwardState();
void pollAwardBattleStart();
void pollAwardSequence(cf::CfObjectActor* owner, s32 value,
                                    cf::CActorMove* arg);
void driveAwardPair(cf::CfObjectActor* first, cf::CfObjectActor* second);
void latchAwardOneShot(cf::CActorParam* device);
void gateAwardDevice(cf::CActorParam* device);
void scanAwardDeviceOwners(cf::CActorParam* device);
void gateAwardOwner(cf::CfObjectActor* owner);
void advanceAwardOwnerLadder(cf::CfObjectActor* owner);
void checkAwardOpenGate();
void tickAwardCounter0B(cf::CfObjectActor* actor);
void tickAwardCounter2C(s32 value);
void tickAwardCounter23();
void tickAwardCounter29();
void tickAwardCounter5A();

// code_80283188.cpp
void advanceAwardTiers(s32 value);
void scanAwardSegmentSlots(cf::CActorParamStatusTable* table);
void sweepAwardSlotPressure();
