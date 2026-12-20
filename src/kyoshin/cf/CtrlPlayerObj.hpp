#pragma once
// Shared views for the cf::CtrlPc family: the helpers and data views its pad
// handlers use. The player actor at CtrlAct+0x5C is the real cf::CfObjectPc
// (called through cf::CfObjectActor). Kept apart from CtrlPc.hpp so
// CtrlAct.hpp can use them before cf::CtrlPc is defined (CtrlPc derives from
// CtrlAct).
#include "kyoshin/menu/CMenuZeal.hpp"
#include <types.h>
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

namespace cf { class CtrlMovePC; }
// Declared fully in CtrlMovePC.hpp (not includable here - conflicting views);
// retail C-ABI names for the CtrlMovePC tick helpers used by CtrlPc_UpdatePadState.

// ---------------------------------------------------------------------------
// Small layout views shared by the pad-handler functions (defined before the
// cf namespace so CtrlPc can use them as member/return types).
// ---------------------------------------------------------------------------



namespace cf {
class CtrlPc;
class CtrlRemote;
class CtrlPad;
} // namespace cf

// CBattleManager view for the fields this TU touches. Named distinctly from
// include/kyoshin/cf/CfGameManager.hpp's CBattleManagerView (different field
// set); cast the shared getInstance result to this at the use sites.
struct CBattleManagerViewPc {
    u8 _00[0x1A8];
    u8 mField1A8;            // 0x1A8 chain region (handed to CChain_TryActivateChain)
    u8 _1A9[0x1AA - 0x1A9];
    u8 mField1AA;            // 0x1AA battle-state byte
    u8 _1AB[0x20C8 - 0x1AB];
    s16 mField20C8;          // 0x20C8 chain/timer state (signed)
};

// CfObjEnumList stack-holder helpers (retail C-ABI names).
// CBattleManager singleton + actor-id query helper (retail C-ABI names).
// Voice/AI-action helpers + C-ABI imports used by the pad-handler funcs.
// (testActorStatus comes from CtrlMovePC.hpp.)
// Declared by kyoshin/CMainMenu.hpp.
// (getCfObjectPc(cf::CfObjectMove*) is declared by
// kyoshin/cf/object/CfObjectObj.hpp, returning the real cf::CfObjectPc*.)


// Retail CtrlPc_HandleMenuSelect / CtrlPc_InstallArtsAction imports.
// GetZealObjPtr result view: selector word at +0xB8.
struct Fd44State {
    u8 _00[0xB8];
    u32 mFieldB8;
};

extern "C" int GetZealResult(Fd44State* state);
struct ArtsSelStateViewPc {
    s8 byte0;   // 0x00
    s8 byte1;   // 0x01
    s8 byte2;   // 0x02
};
ArtsSelStateViewPc* CMenuArtsSelect_getSelectState(void);


namespace cf { class CAttackParam; }

// ---------------------------------------------------------------------------
// Helper views used by the pad-handler functions in this TU.
// ---------------------------------------------------------------------------


