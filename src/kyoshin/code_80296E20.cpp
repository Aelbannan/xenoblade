// kyoshin/code_80296E20 - chain gauge helpers (two-float gauge at CChainCombo+0xC).
//
// MWCC emits a TU's generated code - the static initialiser and the MI
// adjusting thunks - at the END of its .text, so retail's CSysWinSave .text
// stops right after [@108@__dt__ / @112@cbRenderBefore / @112@__dt__] at
// 0x80296E20. The three functions that follow (0x80296E20..0x80296E70) are
// this TU, and they own the whole .sdata2 pool at 0x80668BA0..0x80668BB0:
// retail's CSysWinSave .sdata2 is empty, and the five pool relocations that
// reference it come from these bodies (.text 0x86C/0x87C/0x88C/0x890/0x8A8 in
// the retail split object).
//
// The unit has no other data: CSysWinSave keeps the neighbouring .rodata
// (0x8050FD60..0x8050FD88), .data (0x805389A0..0x80538AA0), .sdata and .sbss
// slices, and the next unit starts at 0x80296E70 / 0x80668BB0.

#include <types.h>
#include "kyoshin/cf/chain/CChainCombo.hpp"

namespace cf {

CChainGauge::CChainGauge() {
    float v = 0.0f;
    mVal0 = v;
    mVal1 = v;
}

void CChainGauge::reset() {
    float v = 0.0f;
    mVal0 = v;
    mVal1 = v;
}

// Clears both values; above 1.0 both become 2 * (value - 1) - 1.
void CChainGauge::set(float value) {
    // Birth order b,a (Rule A: first-declared variable takes the lowest
    // FPR, so b lands f0 and a lands f2); assignment order keeps retail's
    // load sequence (BA4 into f2 before BA0 into f0).
    float b, a;
    a = 1.0f;
    b = 0.0f;
    mVal0 = b;
    mVal1 = b;
    if (a < value) {
        value -= a;
        float c = 2.0;
        float r = (c * value) - a;
        mVal1 = r;
        mVal0 = r;
    }
}

} // namespace cf
