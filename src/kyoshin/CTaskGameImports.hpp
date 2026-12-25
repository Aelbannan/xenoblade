#pragma once
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/menu/CMenuArtsSelectApi.hpp"

// CTaskGame TU-private imports: retail flat-name callees, .data/.sdata labels and
// layout views used by CTaskGame.cpp. The class itself is in kyoshin/CTaskGame.hpp.

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/code_80135FDC_Lyt.hpp"

#include "monolib/core.hpp"
#include "monolib/scn.hpp"
#include "monolib/coli/CTaskColiManager.hpp"
#include "monolib/util.hpp"
#include "monolib/work.hpp"
// Full HBM class (owner: monolib/lib/CLibHbm.hpp). The former static-only
// minimal copy here clashed with every TU whose include closure also pulls
// the full class (e.g. via monolib/lib.hpp); one winning decl lives on the
// owner header now.
#include "monolib/lib/CLibHbm.hpp"

// nw4r layout forward decls (DrawInfo raw-storage helpers below).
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

// Error-window singleton creator: CUIErrMesWin::create, declared by CUIErrMesWin.hpp.

// Error-message-window active flag (.sdata); same symbol as CUIErrMesWin.hpp.
class CUIErrMesWin;
extern CUIErrMesWin* spErrMesWin;

class CTaskGameEff;
void noopGameEffTask();
// Object-factory singleton accessor (C++ linkage -> retail getInstance__Fv).
class UnkClass_805764CC;
extern UnkClass_805764CC* getInstance();

// .sdata flag byte (CTaskGame::movePrepFade branches on it to pick the move-hook).
extern u8 gMoveHookFlag;

int formatVoiceFilePath(char* buffer, int index, int value);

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
// Scene async-load kick + resource-flag setter.
class CScn;

// CLoad derives from IWorkEvent with a real virtual destructor; its deletes
// dispatch directly through the compiler-emitted __vt__5CLoad.
