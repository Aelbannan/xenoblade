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

// Object id looked up by CfResBuffer::partyRebuild through spawnParty.
extern u16 gmLeaderId;

// (Fake char-data vtable proxy removed: +0x17C sub-object slots 0xA4/0xA8
// now dispatch through real cf::CActorParam virtuals Func4/Func5.
// See CfResBuffer.cpp.)

// Command handler table dispatched by CfResBuffer::pumpCommands through
// member-function pointers.
typedef int (CfResBuffer::*MenuCmdHandler)(u16, u32, u32*, u32);

// Party-slot character-data lookups used by CfResBuffer::partyRebuild.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

// Imports of the CfResBuffer map/file-event handlers at the head of this TU
// (defined in CfRes.cpp / CfTFile.cpp / CfScript.cpp / CtrlRemote.cpp /
// CfGameManager.cpp / CfObjectManager.cpp).
namespace cf { struct CtrlObjectParamWork; }
extern u16 gmEnemyHoldFrames;
extern u16 gmMapId;  // current area id (reloadMapSection)
extern u16 gmAreaId;  // current area sub-id (reloadMapSection)
void loadMapDispRange();
void createAreaTboxes();  // CfObjectManager.cpp (C++ linkage)
