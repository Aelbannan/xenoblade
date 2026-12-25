#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include <types.h>
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"



namespace cf {
class CtrlRemote;
class CtrlPc;
class CChainState;
class CfObjectActor;
}

void CCharVoiceMan_EnqueueOrderVoice1();
void CCharVoiceMan_FlagPendingVoice();
void CCharVoiceMan_EnqueueOrderVoice0();
void CCharVoiceMan_EnqueueOrderVoice2();

#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
