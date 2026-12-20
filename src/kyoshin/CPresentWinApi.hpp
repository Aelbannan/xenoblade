#pragma once

#include <types.h>

namespace nw4r {
namespace math {
struct VEC3;
}
}

class CPresentWin;

// Free helper defined in CPresentWin.cpp (the rest are CPresentWin members).
// Takes the out vector first (r3), so it is not a member.
void getPresentPaneWorldPos(nw4r::math::VEC3* out, CPresentWin* src);
