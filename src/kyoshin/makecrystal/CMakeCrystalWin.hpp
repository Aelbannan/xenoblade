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




CMCCrystalBox* __ct__13CMCCrystalBoxFUc(CMCCrystalBox* self, u8 parentType);
// The embedded objects' dtors are the real C++ declarations in their headers;
// only these ctors still need the flat retail names (placement new adds a
// null guard, and the model display class is abstract).
void __ct__21CModelDispMakeCrystalFP4CScn(CModelDispMakeCrystal* self, CScn* scene);
}
void MakeCrystal_UnlinkFileSlot(CModelDispMakeCrystal* self, u8 a, u8 b);
void unregisterEffectScene(CScn* scene);

// C-linkage imports. The retail DOL symbols are unmangled (per the retail
// relocs), so C++-linkage declarations would re-mangle the reloc names.
void MakeCrystal_StartCharge(CModelDispMakeCrystal* self);

// State-copy helpers defined in CMenuMakeCrystal.cpp. Retail uses the plain
// C names at both call sites (config/us/symbols.txt).
extern "C" void MakeCrystalCopyDispArea(u8* dst, const u8* src);
extern "C" void MakeCrystalCopyBox(CMCCrystalBox* self, const CMCCrystalBox* src);

// DrawInfo setup helper (retail mangled name SetWideLocAdjust__FPQ34nw4r3lyt8DrawInfo).

// Global data imports (MWCC does not mangle global-scope data names).
extern u32 gmPauseFlags;      // render-gate mode bitfield (.sbss; bit 21 = busy)

// Free functions defined in this TU (real C++ linkage, retail-mangled names).
u32 mkCrystalGetFlag4361(void* self);
u32 mkCrystalGetWord10(void* self);
void mkCrystalDismissToState1(CMakeCrystalWin* self);
void mkCrystalToState2Idle(CMakeCrystalWin* self);
void mkCrystalToState3Box(CMakeCrystalWin* self);
void mkCrystalSetFlag4361(CMakeCrystalWin* self);
void mkCrystalToState5Banner(CMakeCrystalWin* self);
void mkCrystalToState6Box(CMakeCrystalWin* self);
void mkCrystalToState2Banner(CMakeCrystalWin* self);
void mkCrystalToState8Box(CMakeCrystalWin* self);
void mkCrystalToState9Ready(CMakeCrystalWin* self);
void mkCrystalToStateAReady(CMakeCrystalWin* self);
void mkCrystalToStateBCharge(CMakeCrystalWin* self);
void mkCrystalRebuildOnChargeC(CMakeCrystalWin* self);
