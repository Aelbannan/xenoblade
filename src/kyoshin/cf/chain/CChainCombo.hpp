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

/* Counts arts of one colour in a row. Size 0x18. Polymorphic after its members, so the
   vptr sits at 0x14; the dtor is inline (retail keeps only a weak copy) and
   the 0xC-byte vtable is emitted here, next to the out-of-line constructor. */
struct CChainCombo {
    int mArtsType;   // 0x0 colour of the last art (CAttackParam::mChainType, 0..8)
    int mComboCount; // 0x4 up to 5
    bool mPending;   // 0x8 - set externally; consumed by payout
    u8 pad9[3];
    CChainGauge mGauge; // 0xC - chain gauge pair

    CChainCombo();
    virtual ~CChainCombo() {}
    void reset(); // name-guess
    // name-guess: update. Counts consecutive arts of one category (up to 5)
    // and sets the gauge from the count.
    void update(CfObjectActor* actor);
    // name-guess: payout. When one is pending, adds a random amount to the faint
    // gauge of the actor's target.
    void payout(CfObjectActor* actor);
};

} // namespace cf

