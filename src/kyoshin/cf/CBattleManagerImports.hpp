#pragma once

// TU-private imports and layout views for kyoshin/cf/CBattleManager.cpp
// (moved out of the public CBattleManager.hpp so that header stays lean).

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CUICfManager.hpp"

#include "kyoshin/cfsys/CfObjectImplMove.hpp"  // canonical extern "C" evalBattleTarget

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------

// Battle event dispatch table entry for sBattleEventTable (12 bytes each)
struct BattleTableEntry {
    u32 selector;
    s16 val;
    s8 byteVal;
    u8 pad_07;
    u32 pad_08;
};



// Same-TU / shared battle helpers with retail-unmangled names (declared in
// CBattleManager.hpp so call sites in this unit emit the retail reloc names
// instead of a namespace-mangled C++ form).
extern "C" void CChain_ForwardVoiceClear(cf::CChain* chain);


// Formerly reached through kyoshin/cf/CVisionImports.hpp.
