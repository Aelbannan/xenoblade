#pragma once

// CArtsParam/CAttackParam are defined in CArtsSet.hpp (included by the cpp).

#include <types.h>

namespace cf {
class CAttackParam;
class CArtsParam;
class CArtsSet;
class CfObjectActor;
}

// Flat index of an arts slot, the inverse of CArtsSet::getSlotByFlatIdx (name-guess).
static inline s32 artsFlatIndex(s16 row, s16 col) { return col + row * 8; }

int getArtsTier(int level);
