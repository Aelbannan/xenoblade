#pragma once

#include "kyoshin/code_800AA008.hpp"
#include <stdio.h>
#include "kyoshin/CPartyMemBudget.hpp"
#include "monolib/core/CSchedule.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include <types.h>
namespace nw4r { namespace g3d { struct ResFileData; } }
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>

#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/math/MTRand.hpp"
#include "monolib/scn/CScnItemCamera.hpp"

#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"  // getCfObjectPc (owner)
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/menu/parts/CModelDispEquipClass.hpp"

namespace cf { class CActParamAnimGame; class CfObjectMove; }

// The shown model with its animations, weapon models and effects.

#include "monolib/effect/EffectRoot.hpp"

#include <cstdlib>

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CMcaFile.hpp"

