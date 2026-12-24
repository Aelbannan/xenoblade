#pragma once
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"  // cf::CtrlObjectParamEntry (owner)
#include <types.h>
namespace nw4r { namespace g3d { struct ResFileData; } }
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

namespace cf {

class CfObjectMove;  // forward decl (getCfObjectPc signature)
class CActParamAnimGame;

// vtable dispatch views (never instantiated; no vtables emitted).
// With -RTTI on, MWCC reserves two leading vtable slots (offset-to-top +
// typeinfo), so the virtual at declared index N sits at vtable offset (N+2)*4.


} // namespace cf

extern "C" void CfObjectMove_relaySubB0Slot58(void* sub, u32 a, u32 b);

namespace cf { class CPcEffect07; }
void dropPendingFx(cf::CPcEffect07* data);

u32 CfRes_getHeapHandle();
bool isBattleEventKind1(int id);

// C++-mangled imports (plain declarations let MWCC append the retail
// mangling from the parameter types).

namespace cf { class CfObjectPc; }
cf::CfObjectPc* getCfObjectPc(cf::CfObjectMove* objMove);  // getCfObjectPc__FPQ22cf12CfObjectMove
// (findObjectById__Fi is declared by kyoshin/cf/CfSoundMan.hpp)

// Handler-entry table copied to the stack by ObjPc_BattleEventCmdDispatch_75D4 (indexed by the
// battle id at +0x3F28) and the two typeinfo operands of its __dynamic_cast.

// String table (rodata) referenced by ObjPc_TickPlayer_A458 (substring at +0x3B).

namespace ml {
namespace math {
int mtRand(int n);                   // mtRand__Q22ml4mathFi
}
}


