#pragma once
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/menu/CMenuArtsSelectApi.hpp"

// Declarations that only CTaskGame.cpp uses.

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

#include "monolib/core.hpp"
#include "monolib/scn.hpp"
#include "monolib/coli/CTaskColiManager.hpp"
#include "monolib/util.hpp"
#include "monolib/work.hpp"
#include "monolib/lib/CLibHbm.hpp"

namespace nw4r {
namespace lyt {
class DrawInfo;
}
}

namespace cf {
class CfObject; // reslist<cf::CfObject*> instantiation in CTaskGame.cpp
class CfObjEnumList; // enum list holder target (CfObjectEnumList.hpp)
class CTaskGameCf; // task created by CTaskGame::moveStartMission (create__Q22cf11CTaskGameCfFv)
}

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CUICfManager.hpp"

#include "kyoshin/CfEnumListHolder.hpp"

class CUIErrMesWin;
extern CUIErrMesWin* spErrMesWin;

class CTaskGameEff;
void noopGameEffTask();
class UnkClass_805764CC;
extern UnkClass_805764CC* getInstance();

// Picks the mode that movePrepFade starts.
extern u8 gMoveHookFlag;

int formatVoiceFilePath(ml::FixStr<32>& path, int index, int value);

class CLoad;
class CBattery;
extern CLoad* gLoadScreen;
extern CBattery* gBatteryDisplay;
extern s32 gLoadStep;
extern s32 gLoadIdleCounter;
extern s32 gLoadTimeoutCounter;
extern s32 gLoadDelayCounter;

class CTaskGameEvt;
class CTaskGamePic;
// Hands the scene to the resource loader.
class CScn;

