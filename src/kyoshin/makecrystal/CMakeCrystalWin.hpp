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


// Imports used by this unit's window functions. The retail US reloc names for
// these callees are unmangled free functions (per config/us/symbols.txt), so
// they are declared extern "C" - C++ linkage would re-mangle them.
extern "C" {
CMCCrystalBox* __ct__13CMCCrystalBoxFUc(CMCCrystalBox* box, u8 parentType);
// The embedded objects' dtors are the real C++ declarations in their headers;
// only these ctors still need the flat retail names (placement new adds a
// null guard, and the model display class is abstract).
void __ct__21CModelDispMakeCrystalFP4CScn(CModelDispMakeCrystal* disp, CScn* scene);
}
void unregisterEffectScene(CScn* scene);


// DrawInfo setup helper (retail mangled name SetWideLocAdjust__FPQ34nw4r3lyt8DrawInfo).

// Global data imports (MWCC does not mangle global-scope data names).
extern u32 gmPauseFlags;      // render-gate mode bitfield (.sbss; bit 21 = busy)

