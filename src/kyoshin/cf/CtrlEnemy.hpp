#pragma once
#include <types.h>
#include <nw4r/math/math_types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

#include "kyoshin/cf/CtrlAct.hpp"
#include "kyoshin/cf/CtrlMoveEne.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"  // filterInCone

namespace ml {
struct CVec3;
}

namespace cf {

// The controller of an enemy.
class CtrlEnemy : public CtrlAct {
public:
    CtrlEnemy(CfObjectMove* parent);
    virtual ~CtrlEnemy();
    virtual void updateInput();                                            // 0x0C
    virtual bool isMoveAngleAbsolute() { return true; }                                    // 0x10
    virtual int computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* goal,
                              int lerp, int straight);                         // 0x64
    virtual int findRoute(ml::CVec3* out, const ml::CVec3* pos);         // 0x68
    virtual int calcSwayDir(ml::CVec3* out);                             // 0x6C
    virtual bool canWalkTo(ml::CVec3* out, int flag);                // 0x70
    virtual bool canUseRoutes();                         // 0x74
    virtual void decideAction();                                           // 0x8C

    // Target pickers for decideAction's re-selection chain.
    int pickNearestEnemy();
    int pickSameTypeEnemy();

    u8 _pad7C[0x80 - 0x7C];          // 0x7C-0x7F
    CfObjectActor* mEnemy;       // 0x80 (getObjectActor result, set by ctor)
    CtrlMoveEne mMove;               // 0x84-0x223 embedded enemy move controller (CfObjectMove allocates 0x224)
};

} // namespace cf
