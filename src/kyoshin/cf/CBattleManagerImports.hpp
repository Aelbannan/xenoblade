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

// Battle event dispatch table entry for sBattleEventTable (12 bytes each)
struct BattleTableEntry {
    u32 selector;
    s16 val;
    s8 byteVal;
    u8 pad_07;
    u32 pad_08;
};

// Formerly reached through kyoshin/cf/CVisionImports.hpp.
