#pragma once

#include <types.h>

namespace cf {
class CfObjectMove;
}

// Real C++ linkage helpers defined in CfObjectMove.cpp (retail symbols carry
// these manglings). Callers include this owning header instead of keeping
// per-TU extern "C" copies with invented call shapes.
const char* CfObjectMove_getBdatNameCol7(cf::CfObjectMove* self, u32 index);
const char* CfObjectMove_getBdatNameCol11(cf::CfObjectMove* self, u32 index);
