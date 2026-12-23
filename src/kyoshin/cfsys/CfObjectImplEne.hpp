#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include <types.h>
#include "monolib/util/FixStr.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

// cf::CfObjectImplEne itself is declared in kyoshin/cfsys/CfObjectImpl.hpp.

// ---------------------------------------------------------------------------
// C-ABI imports (retail symbols are unmangled).
// ---------------------------------------------------------------------------
extern "C" {
int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);
}
void CfObjectMove_setRegionAttached(void* obj, int flag);

// C++-mangled imports (declared so MWCC emits the retail mangled names).

// findObjectById__Fi is declared (void* return) by code_802B8A3C.hpp via
// CBattleManager.hpp - same mangled name, do not redeclare here.

