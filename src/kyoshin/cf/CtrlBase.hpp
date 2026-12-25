#pragma once

namespace cf { class CfObjectMove; }
#include <types.h>
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/action/CActInput.hpp"


namespace cf {

class CfObjectMove;

// Root of the cf controllers (CtrlAct, CtrlEnemy, CtrlNpc, CtrlPc, ...).
// Adds the owner's move object and the out-of-line isMoveAngleAbsolute/isTurnAllowed bodies.
// isMoveAngleAbsolute (the key function) is defined in CtrlNpc.cpp, which therefore
// emits this vtable (US .data 0x80527BB0); isTurnAllowed sits in CActParamAnim.cpp.
// Size 0x30.
class CtrlBase : public CActInput {
public:
    CtrlBase(void* owner) {
        mMoveObj = getMoveObject(static_cast<CfObject*>(owner));
        mCtrlFlags = 0;
    }
    virtual ~CtrlBase() {}
    virtual int isMoveAngleAbsolute(); // 0x10
    virtual u32 isTurnAllowed(); // 0x14

    // Set the direction to move in and hand it to the object (CtrlNpc.cpp).
    void commitHeadAngle(f32 f);

    // name-guess: the owner's move object. Retail numbers it like a call result (UpdateCircleWander, where getMoveRate
    // reads it the same way).
    CfObjectMove* getMove() { return mMoveObj; }

    // Both name-guess.
    CfObjectMove* mMoveObj;       // 0x28 object that is controlled
    u32 mCtrlFlags;               // 0x2C meaning per derived class
};

} // namespace cf
