#pragma once
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/CUIWindowManager.hpp"

// Imports shared by CChainActorList.cpp, CChainChance.cpp and CChainList.cpp (moved out of the public
// CChainActorList.hpp, which keeps the classes).

#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
#include "kyoshin/code_800B06A4Api.hpp"
// CfGameManager pair-value query (retail Fv-form symbol; call sites pass
// two ids even though the suffix does not reflect them) and the tuning-value
// accessor (owner: code_8025FB10.cpp). Single winning decls: extern "C" s32
// form matches CfGameManagerUnityHelpers.hpp; int(void*,u32) form matches
// CChainTimer.hpp so both headers co-exist without rename guards.
namespace cf { class CfObjectActor; }

// Reports the chain tally thresholds (CChainChance.cpp).
void Chain_EmitTallyEvents(unsigned int tally);

#include "kyoshin/code_8028130C.hpp"

// (Former CChainSub4/CChainVoiceSub pads removed: +0x30 is
// cf::CObjectState::getStateData() on CActorState::mObjectState, +0x4C is
// cf::CObjectParam::CObjectParam_getTargetId() on the actor's
// CfObjectMove base.)


