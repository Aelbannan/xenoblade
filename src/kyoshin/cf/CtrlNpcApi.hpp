#pragma once

// Canonical C++ declarations for the free helpers defined in CtrlNpc.cpp.
// The concrete CtrlNpc types stay in CtrlNpc.hpp; this lean header lets
// callers emit the real mangled relocs without pulling in that heavy header.

#include <types.h>

namespace cf {
class CtrlNpc;
}

namespace ml {
struct CVec3;
}

void CtrlNpcInitMoveWindow(cf::CtrlNpc* self, u32 a, u32 b, int count,
                           const ml::CVec3* src, f32 f);
