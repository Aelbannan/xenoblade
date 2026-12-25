#pragma once

#include <types.h>

struct CItemData;

// Helpers shared by the item windows and the menus.

// Round to the nearest integer, ties away from zero.
inline s32 RoundHalfAway0(float f) {
    return f + (f > 0.0f ? 0.5 : -0.5);
}
