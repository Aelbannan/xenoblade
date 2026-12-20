#pragma once

#include <types.h>

struct CItemData;

// Thin owner-API header for the free helpers defined in kyoshin/CItemBoxGrid.cpp
// that other item-box/menu units call. CItemBoxGrid.hpp includes it; units
// whose include closure cannot take CItemBoxGrid.hpp include this instead.

// Bounds-checked read of a 12-entry page-slot word table (0 past the end).
u16 ArrayGet12(const u16* p, u8 i);
// Round to the nearest integer, ties away from zero.
s32 RoundHalfAway0(float f);
// Crystal (kind 9) items whose low state bits read 2 (skill crystals).
int IsSkillItem(CItemData* item);
