#pragma once
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CfWeather.hpp"

#include <types.h>
#include <monolib/work/CProcess.hpp>
#include <monolib/scn/CScn.hpp>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfResBuffer.hpp"

// (Fake vtable proxies removed: player slots now dispatch through real
// cf::CfObject virtuals - UVF22/30/31/33/9; flag word is CfObject::mObjectFlags.
// See CfResBuffer.cpp.)

// (Fake actor/pos vtable proxies removed: slots now dispatch through real
// cf::CObjectState (0x30), cf::CActorParam (0x158/0x18C/0x190/0x2BC/0x308)
// and cf::CfObject (0x84/0xAC) virtuals. See CfResBuffer.cpp.)
// --- imports used by the Move / dispatcher functions ---------------------

// u16 pair tables read at element [1] by CfCmd_PartyMenuDisp's cmd-0x19 path.
// Sized [2]: MWCC only assumes .sbss small-data addressing (sda21 reloc)
// for extern arrays whose bounds are visible.
extern u16 gmJumpEffects[2];
extern u16 gmJumpSounds[2];

// Object id looked up by CfCmd_PartyRebuild through spawnParty (.sbss halfword, owner CfGameManager.cpp).
extern u16 gmLeaderId;

// (Fake char-data vtable proxy removed: +0x17C sub-object slots 0xA4/0xA8
// now dispatch through real cf::CActorParam virtuals Func4/Func5.
// See CfResBuffer.cpp.)

// Command handler table dispatched by CfResBuffer::pumpCommands through
// member-function pointers.
typedef int (CfResBuffer::*MenuCmdHandler)(u16, u32, u32*, u32);

// Party-slot character-data lookups used by CfCmd_PartyRebuild.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

// Imports of the CfResBuffer map/file-event handlers at the head of this TU
// (defined in CfRes.cpp / CfTFile.cpp / CfScript.cpp / CtrlRemote.cpp /
// CfGameManager.cpp / CfObjectManager.cpp).
namespace cf { struct CtrlObjectParamWork; }
extern u16 gmGlobalFlag46;
extern u16 gmMapId;  // current area id (reloadMapSection)
extern u16 gmAreaId;  // current area sub-id (reloadMapSection)
void loadMapDispRange();
void createAreaTboxes();  // CfObjectManager.cpp (C++ linkage)
