#pragma once

namespace cf { class CfObjectMove; }
#include <types.h>
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/action/CActInput.hpp"


namespace cf {

class CfObjectMove;

// Base of the controllers (CtrlAct, CtrlEnemy, CtrlNpc, CtrlPc, ...): a CActInput that knows its object.
class CtrlBase : public CActInput {
public:
    CtrlBase(CfObject* owner) {
        mMoveObj = getMoveObject(owner);
        mCtrlFlags = 0;
    }
    virtual ~CtrlBase() {}
    virtual bool isMoveAngleAbsolute(); // 0x10
    virtual bool isTurnAllowed(); // 0x14

    // Set the direction to move in and hand it to the object (CtrlNpc.cpp).
    void commitHeadAngle(f32 f);

    // name-guess: the owner's move object.
    CfObjectMove* getMove() { return mMoveObj; }

    // Both name-guess.
    CfObjectMove* mMoveObj;       // 0x28 object that is controlled
    u32 mCtrlFlags;               // 0x2C meaning per derived class
};

} // namespace cf
