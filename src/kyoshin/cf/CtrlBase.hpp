#pragma once

namespace cf { class CfObjectMove; }
#include <types.h>
#include "kyoshin/action/CActInput.hpp"

extern "C" cf::CfObjectMove* func_800BBC0C(void* objParam);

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
        mField28 = (CfObjectMove*)func_800BBC0C(owner);
        mField2C = 0;
    }
    virtual ~CtrlBase() {}
    virtual int vfunc10(); // 0x10
    virtual u32 vfunc14(); // 0x14

    CfObjectMove* mField28;     // 0x28 owner's move object
    u32 mField2C;               // 0x2C
};

} // namespace cf
