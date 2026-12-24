#pragma once

namespace cf { class CfObjectMove; }
#include <types.h>
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/action/CActInput.hpp"


namespace cf {

class CfObjectMove;

// Root of the cf controllers (CtrlAct, CtrlEnemy, CtrlNpc, CtrlPc, ...).
// Adds the owner's move object and the out-of-line vfunc10/vfunc14 bodies.
// vfunc10 (the key function) is defined in CtrlNpc.cpp, which therefore
// emits this vtable (US .data 0x80527BB0); vfunc14 sits in CActParamAnim.cpp.
// Size 0x30.
class CtrlBase : public CActInput {
public:
    CtrlBase(void* owner) {
        mField28 = getMoveObject(static_cast<CfObject*>(owner));
        mField2C = 0;
    }
    virtual ~CtrlBase() {}
    virtual int vfunc10(); // 0x10
    virtual u32 vfunc14(); // 0x14

    // Stores a heading value and forwards it to the move object (CtrlNpc.cpp).
    void commitHeadAngle(f32 f);

    // name-guess: the owner's move object. Retail numbers it like a call result (UpdateFleeWander, where getMoveRate
    // reads it the same way).
    CfObjectMove* getMove() { return mField28; }

    CfObjectMove* mField28;     // 0x28 owner's move object
    u32 mField2C;               // 0x2C
};

} // namespace cf
