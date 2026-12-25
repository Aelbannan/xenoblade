#pragma once
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/CUIWindowManager.hpp"

// Imports shared by CChainActorList.cpp, CChainChance.cpp and CChainList.cpp (moved out of the public
// CChainActorList.hpp, which keeps the classes).

#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
namespace cf { class CfObjectActor; }

// Reports the chain tally thresholds (CChainChance.cpp).
void emitChainTallyEvents(unsigned int tally);

#include "kyoshin/code_8028130C.hpp"

