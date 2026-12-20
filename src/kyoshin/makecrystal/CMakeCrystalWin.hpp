#pragma once

#include <types.h>
#include "kyoshin/makecrystal/CMakeCrystalWinClass.hpp"

#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CLoad.hpp"
#include "kyoshin/makecrystal/CMCCrystalBox.hpp"
#include "kyoshin/makecrystal/CModelDispMakeCrystal.hpp"

#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/CWorkThread.hpp"
#include "monolib/core/CProc.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"


void unregisterEffectScene(CScn* scene);


// DrawInfo setup helper (retail mangled name SetWideLocAdjust__FPQ34nw4r3lyt8DrawInfo).

// Global data imports (MWCC does not mangle global-scope data names).
extern u32 gmPauseFlags;      // render-gate mode bitfield (.sbss; bit 21 = busy)

