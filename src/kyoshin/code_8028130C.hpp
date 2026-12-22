#pragma once

#include <types.h>

namespace cf { struct CtrlObjectParamArtsRow; }

// Scenario-log helpers defined in kyoshin/code_8028130C.cpp (C++ linkage;
// retail emits their mangled names). The argument record types are declared
// with their owning header, CSysWinScenarioLog.hpp; only pointers cross this
// boundary here.
namespace cf { class CfObjectActor; class CActorParam; class CActorParamStatusTable; struct CActorParam_UnkStruct1; }

void SysWinLog_PollBattleEnd();
void SysWinLog_ResetState();
void SysWinLog_PollBattleStart();
void SysWinLog_PollSequenceProgress(cf::CfObjectActor* owner, s32 value,
                                    cf::CActorParam_UnkStruct1* arg);
void SysWinLog_DrivePair(cf::CfObjectActor* first, cf::CfObjectActor* second);
void SysWinLog_LatchOneShot(cf::CActorParam* device);
void SysWinLog_GateDevice(cf::CActorParam* device);
void SysWinLog_GateOwner(cf::CfObjectActor* owner);
void SysWinLog_AdvanceTiers(s32 value);
void SysWinLog_ScanGrid(cf::CtrlObjectParamArtsRow* rows);
void SysWinLog_ScanSegmentSlots(cf::CActorParamStatusTable* table);
extern "C" void SysWinLog_AdvanceOwnerLadder(cf::CfObjectActor* owner);

// Retail-unmangled scenario-counter entry points defined in code_8028130C.
// Callers include this header instead of repeating a TU-local declaration.
// The mangled scenario helpers (PollBattleStart etc.) are declared with their
// real C++ linkage in code_8028130C.hpp.
void SysWinLog_CheckOpenGate();
void SysWinLog_TickCounter0B(void* flagObj);
void SysWinLog_TickCounter2C(s32 value);
void SysWinLog_TickCounter23();
void SysWinLog_TickCounter29();
void SysWinLog_TickCounter5A();
