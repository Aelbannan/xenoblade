#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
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

// Enemy action controller: the CtrlAct whose aim/probe slots forward to the
// embedded enemy move controller (CtrlMoveEne at +0x84). Size 0x224.
class CtrlEnemy : public CtrlAct {
public:
    CtrlEnemy(CfObjectMove* parent);
    virtual ~CtrlEnemy();
    virtual void updateInput();                                            // 0x0C
    virtual int vfunc10() { return 1; }                                    // 0x10
    virtual int computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* src,
                              int flag, int gate);                         // 0x64
    virtual int aimAtTarget(ml::CVec3* out, const ml::CVec3* pos);         // 0x68
    virtual int faceTargetVec(ml::CVec3* out);                             // 0x6C
    virtual int probeTargetReset(ml::CVec3* out, int flag);                // 0x70
    virtual int checkBlockedProbe();                         // 0x74
    virtual void decideAction();                                           // 0x8C

    // Target pickers for decideAction's re-selection chain.
    int pickNearestEnemy();
    int pickSameTypeEnemy();

    u8 _pad7C[0x80 - 0x7C];          // 0x7C-0x7F
    CfObjectActor* field_0x80;       // 0x80 (MapFx_ResolveOwner result, set by ctor)
    CtrlMoveEne mMove;               // 0x84-0x223 embedded enemy move controller (CfObjectMove allocates 0x224)
};

} // namespace cf



#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

// Enum-list helpers: C++ void* forms (match CfObjectImplMove.hpp / majority).
// The two flat retail names are C-linkage definitions in CfObjectEnumList.cpp.
#include "kyoshin/cf/CfObjectEnumList.hpp"  // rebuildByDistanceCone