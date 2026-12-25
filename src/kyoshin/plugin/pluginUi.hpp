#pragma once

// Script commands of the plugin "ui": windows, fades and messages.

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include <types.h>
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/vm/yvm2.h"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"


// name-guess: kinds of the three party members in the object lists.
struct CfSlotTable {
    u32 values[3];
};
extern const CfSlotTable pluginTrustEffectSlots;


void pluginUiRegist();

#include "kyoshin/cf/CfGameFlag.hpp"

int winTalkNoName(VMThread* pThread);
int fadeIn_1(VMThread* pThread);
int fadeOut_1(VMThread* pThread);
int fadeWait_1(VMThread* pThread);
int createCol6Sys(VMThread* pThread);
int createCol6Hint(VMThread* pThread);
int createCol6Invite(VMThread* pThread);
int createCol6Init(VMThread* pThread);
int checkCol6Bat(VMThread* pThread);
int simpleEventStart(VMThread* pThread);
int simpleEventEnd(VMThread* pThread);
int setTrust(VMThread* pThread);
int setItemMulti(VMThread* pThread);
int setKizunaTalk(VMThread* pThread);
int winSys(VMThread* pThread);
int winSysSelect(VMThread* pThread);
int mesGetArts(VMThread* pThread);
int pcTalk(VMThread* pThread);
int winTalkWait(VMThread* pThread);
int getSelectNum(VMThread* pThread);
int mesAddPT(VMThread* pThread);
int mesSubPT(VMThread* pThread);
int mesVisionON(VMThread* pThread);
int mesVisionOFF(VMThread* pThread);
int mesMonadoON(VMThread* pThread);
int mesMonadoOFF(VMThread* pThread);
int ptChangeNotice(VMThread* pThread);
int save(VMThread* pThread);
int kizunaTalkStart(VMThread* pThread);
int kizunaTalkEnd(VMThread* pThread);
int isPrioReq(VMThread* pThread);
int gameClear(VMThread* pThread);
int setLastTalkNpc(VMThread* pThread);
int isSETalkVoiceWait(VMThread* pThread);
int setSETalkVoiceWait(VMThread* pThread);
int clearSETalkVoiceWait(VMThread* pThread);
