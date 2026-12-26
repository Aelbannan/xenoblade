#pragma once

// What only the files of kyoshin/cf/chain need.

#include "kyoshin/cf/chain/CChain.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/chain/CChainActorListImports.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/chain/CChainCombo.hpp"

struct CBattleChainMenuState;
struct CChainCamera;
namespace cf { class CfObjectMove; }

#include "kyoshin/cf/CfTime.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

namespace cf { class CfObjectActor; }
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
int pickChainVoiceId(int mode, cf::CfObjectActor* from, cf::CfObjectActor* to);
void updateChainVoice();
void resetChainVoice();
void emitChainThresholdEvents(cf::CfObjectActor* actor);
void emitChainCountEvents(cf::CfObjectActor* actor);
void fillChainStock();
void discardChainVoice();
