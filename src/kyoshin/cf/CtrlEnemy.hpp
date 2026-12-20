#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include <nw4r/math/math_types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObjectActor.hpp"

#include "kyoshin/cf/CtrlAct.hpp"
#include "kyoshin/cf/CtrlMoveEne.hpp"

namespace ml {
struct CVec3;
}

namespace cf {

class CtrlMoveBase;

// 16-byte position block returned by sub-object vtable slot 0xAC (paired
// (x,y) then (z,w) - PS math reads the full 16 bytes).
struct CtrlEnemyPos4 {
    f32 e0, e1, e2, e3;            // +0, +4, +8, +C
};

 
// Battle-actor +0x3F60 target: u16 flag word at +0x530 (bit 0 probed).
struct CtrlEnemySubFlag {
    u8 _pad00[0x530];                // 0x00-0x52F
    u16 field_530;                   // 0x530
};

// Enemy action controller: the CtrlAct whose aim/probe slots forward to the
// embedded enemy move controller (CtrlMoveEne at +0x84). Size 0x224.
class CtrlEnemy : public CtrlAct {
public:
    CtrlEnemy(void* parent);
    virtual ~CtrlEnemy();
    virtual void updateInput();                                            // 0x0C
    virtual int vfunc10() { return 1; }                                    // 0x10
    virtual int computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* src,
                              int flag, int gate);                         // 0x64
    virtual int aimAtTarget(ml::CVec3* out, const CVoicePos* pos);         // 0x68
    virtual int faceTargetVec(ml::CVec3* out);                             // 0x6C
    virtual int probeTargetReset(ml::CVec3* out, int flag);                // 0x70
    virtual int checkBlockedProbe(ml::CVec3* out);                         // 0x74
    virtual void decideAction();                                           // 0x8C

    u8 _pad7C[0x80 - 0x7C];          // 0x7C-0x7F
    CfObjectActor* field_0x80;       // 0x80 (MapFx_ResolveOwner result, set by ctor)
    CtrlMoveEne mMove;               // 0x84-0x223 embedded enemy move controller (CfObjectMove allocates 0x224)
};

} // namespace cf

// C++-linkage imports (mangle to the retail __Fi forms).
void* findObjectById(int id);       // findObjectById__Fi


// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" {
// getInstance__Q22cf14CBattleManagerFv is declared by
// kyoshin/cf/CBattleManager.hpp (via cf/CtrlPc.hpp's include chain).
// CfGameManager::getInstance / getPlayer are declared by kyoshin/cf/CfGameManager.hpp.
}
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

// Enum-list helpers: C++ void* forms (match CfObjectImplMove.hpp / majority).
// The two flat retail names are C-linkage definitions in CfObjectEnumList.cpp.
#include "kyoshin/cf/CfObjectEnumList.hpp"  // rebuildByDistanceCone