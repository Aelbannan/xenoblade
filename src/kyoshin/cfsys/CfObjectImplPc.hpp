#pragma once
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"  // cf::CtrlObjectParamEntry (owner)
#include <types.h>
#include "kyoshin/cf/object/CfObjectObj.hpp"
namespace nw4r { namespace g3d { struct ResFileData; } }
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

namespace cf {

class CfObjectMove;  // forward decl (getCfObjectPc signature)
class CActParamAnimGame;

} // namespace cf

namespace cf { class CPcEffect07; }

namespace cf { class CfObjectPc; }
