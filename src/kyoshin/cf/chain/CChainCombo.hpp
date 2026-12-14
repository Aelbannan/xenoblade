#pragma once

#include <types.h>

namespace cf {

// Two-float chain gauge at CChainCombo+0xC. Its out-of-line constructor,
// reset and set live in their own small TU (code_80296E20.cpp).
struct CChainGauge {
    float mVal0; // 0x0
    float mVal1; // 0x4

    CChainGauge();
    void reset();
    // name-guess: set. Clears both values, then above 1.0 stores 2*(v-1)-1.
    void set(float value);
};

} // namespace cf

// __vt__Q22cf11CChainCombo (retail .data:0x80538994, dtor-only): emitted here
// by the compiler, next to the out-of-line constructor in CChainCombo.cpp.

namespace cf {

class CfObjectActor;

/* Chain arts combo tracker. Size 0x18. Polymorphic after its members, so the
   vptr sits at 0x14; the dtor is inline (retail keeps only a weak copy) and
   the 0xC-byte vtable is emitted here, next to the out-of-line constructor. */
struct CChainCombo {
    int mArtsType;   // 0x0 - last arts category byte (0..8)
    int mComboCount; // 0x4 - steps 0..5
    bool mPending;   // 0x8 - set externally; consumed by payout
    u8 pad9[3];
    CChainGauge mGauge; // 0xC - chain gauge pair

    CChainCombo();
    virtual ~CChainCombo() {}
    void func1();
    // name-guess: update. Counts consecutive arts of one category (up to 5)
    // and sets the gauge from the count.
    void update(CfObjectActor* actor);
    // name-guess: payout. Pays a random second-gauge bonus to the actor's
    // owner when a payout is pending.
    void payout(CfObjectActor* actor);
};

} // namespace cf

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)


// TU-private imports for kyoshin/cf/chain/CChainCombo.cpp (moved out of the public
// CChainCombo.hpp, which keeps the classes).

extern "C" void UIWin_CreateAA2A0Win();
