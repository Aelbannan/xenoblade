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
    float v = 0.0f;
    mVal0 = v;
    mVal1 = v;
}

// Clears both values; above 1.0 both become 2 * (value - 1) - 1.
void CChainGauge::set(float value) {
    float b;
    float a = 1.0f;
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
