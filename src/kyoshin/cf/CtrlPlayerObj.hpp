#pragma once
// Shared views for the cf::CtrlPc family: the helpers and data views its pad
// handlers use. The player actor at CtrlAct+0x5C is the real cf::CfObjectPc
// (called through cf::CfObjectActor). Kept apart from CtrlPc.hpp so
// CtrlAct.hpp can use them before cf::CtrlPc is defined (CtrlPc derives from
// CtrlAct).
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

// Helper views used by the pad-handler functions in this TU.

