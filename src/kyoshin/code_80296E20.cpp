// The chain gauge. Its functions stand behind the thunks of CSysWinSave, which come last in a file, so they are
// another one.

#include <types.h>
#include "kyoshin/cf/chain/CChainCombo.hpp"

namespace cf {
CChainGauge::CChainGauge() {
    float v = 0.0f;
    mVal0 = v;
    mVal1 = v;
}

void CChainGauge::reset() {
    mVal0 = 0.0f;
    mVal1 = 0.0f;
}

// Clears both values; above 1.0 both become 2 * (value - 1) - 1.
void CChainGauge::set(float value) {
    mVal0 = 0.0f;
    mVal1 = 0.0f;
    if (1.0f < value) {
        value -= 1.0f;
        float r = 2.0f * value - 1.0f;
        mVal1 = r;
        mVal0 = r;
    }
}

} // namespace cf
