#pragma once
// What the pad functions of cf::CtrlPc use. Apart from CtrlPc.hpp, so that CtrlAct.hpp can include it.
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/menu/CMenuArtsSelectApi.hpp"
#include <types.h>
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

namespace cf { class CtrlMovePC; }

// Small layout views shared by the pad-handler functions (defined before the
// cf namespace so CtrlPc can use them as member/return types).

namespace cf {
class CtrlPc;
class CtrlRemote;
class CtrlPad;
} // namespace cf

namespace cf { class CAttackParam; }

