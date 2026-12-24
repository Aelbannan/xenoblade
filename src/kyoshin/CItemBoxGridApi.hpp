#pragma once

#include <types.h>

struct CItemData;

// Free helpers that the item-box and menu units share. CItemBoxGrid.hpp includes
// it; units whose include closure cannot take CItemBoxGrid.hpp include this instead.

// Round to the nearest integer, ties away from zero.
inline s32 RoundHalfAway0(float f) {
    return f + (f > 0.0f ? 0.5 : -0.5);
}
