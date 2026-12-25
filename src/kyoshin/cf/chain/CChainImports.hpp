#pragma once

// TU-private imports for the kyoshin/cf/chain TUs (moved out of the public
// CChain.hpp, which keeps the chain classes held by value in CBattleManager).

#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/chain/CChainActorListImports.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/chain/CChainCombo.hpp"

// Forward decls for the CChain tail overlays (full defs live in
// CMenuBattleChain.hpp / CUIErrMesWin.hpp; CChain_ResetChainState only passes their
// addresses through to the reset helpers).
struct CBattleChainMenuState;
struct CErrMesEntry;
namespace cf { class CfObjectMove; }

extern u8 visionSharedStateFlags;

// CfGameManager mode-flag word (.sbss; sda21 access).
#include "kyoshin/cf/CfGameManagerData.hpp"

namespace cf { class CfObjectActor; }
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
int pickChainVoiceId(int mode, cf::CfObjectActor* p1, cf::CfObjectActor* p2);
void retireChainVoice();
void resetChainVoice();
void emitChainThresholdEvents(cf::CfObjectActor* actor);
void emitChainCountEvents(cf::CfObjectActor* actor);
void fillChainStock();
void discardChainVoice();
