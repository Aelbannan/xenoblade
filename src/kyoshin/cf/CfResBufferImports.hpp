#pragma once
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CfWeather.hpp"

#include <types.h>
#include <monolib/work/CProcess.hpp>
#include <monolib/scn/CScn.hpp>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfResBuffer.hpp"

// --- imports used by the Move / dispatcher functions ---------------------

// Effects and sounds of the leader's jump in and out; CfResBuffer::finishGimmickJump uses the second pair.
extern u16 gmJumpEffects[2];
extern u16 gmJumpSounds[2];

// Character id of the leader.
extern u16 gmLeaderId;

// Command handler table dispatched by CfResBuffer::pumpCommands through
// member-function pointers.
typedef int (CfResBuffer::*MenuCmdHandler)(u16, u32, u32*, u32);

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

// Functions and variables of other files that CfResBuffer uses.
namespace cf { struct CtrlObjectParamWork; }
extern u16 gmEnemyHoldFrames;
void loadMapDispRange();
void createAreaTboxes();  // CfObjectManager.cpp (C++ linkage)
