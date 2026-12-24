#pragma once

/**
 * Object-container / unit plugin + CfObject virtuals that live in this TU.
 * Class layouts and virtuals come from the recovered cf object headers.
 */

#include <cstring>
#include "kyoshin/CUIWindowManager.hpp"

#include "monolib/vm/yvm2.h"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

#include "kyoshin/cf/object/CfObjectColl.hpp"  // CfObjectColl::loadResourceTimed

// Moves an object to pos with the given angle, relative to its move object.
// Also defined in CfObjectColl.cpp.

// Fake vtables removed - all slots folded onto owning classes
// cf::CfObject / cf::CfObjectMove / cf::CActorParam etc. See headers for real virtuals.

// Script/OC instance helpers (ArtsSelect_*, code_801862C0.cpp);
// getBdatStringColumnValue has a single canonical declaration on
// kyoshin/plugin/ocBdat.hpp.
#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// Flag words of the objects returned by the OC spawn/lookup plugin
// unit (bdat-name dispatch): CfObject::mKindFlags (0x64) and
// CfObject::mObjectFlags (0x68), spelled through the real class now.



#ifdef __cplusplus
extern "C" {
#endif
// Retail caller compares the raw register (cmpwi), so declare as int, not u8.

// VM array element accessor (defined in libs/monolib/src/vm/yvm2.c).
VMArg* vmArrayGet(VMThread* pThread, VMArg* pArray, int index);

// CfGameManager spawn/lookup helpers called by func_800BD7C-style plugins
// (retail mangled symbols; member declarations in CfGameManager.hpp carry
// placeholder signatures).

#ifdef __cplusplus
}
#endif
void ocUnitRegist();

// C++-linkage plugin exports owned by kyoshin/plugin/ocUnit (the retail
// symbols carry MWCC's mangled names).
bool isValid();
int walkR(VMThread* pThread, int handle);
int onEvent(VMThread* pThread, int handle);
