#pragma once

// What only kyoshin/cf/CBattleManager.cpp needs.

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CUICfManager.hpp"

#include "kyoshin/cfsys/CfObjectImplMove.hpp"

// What an event does to the tension.
struct TensionEventEntry {
    u32 mWho;             // 0 the actor, 1 the other one, 2 both, 3 the party
    s16 mAmount;          // 999: the highest level
    s8 mAffinityBonus;    // more for each 1000 points of affinity between the two
    u8 pad_07;            // these two are not read
    u32 pad_08;
};

