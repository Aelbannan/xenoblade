#pragma once

#include <types.h>

// Resource-gating table: 8x8 s8 row/col lookup used by
// cf::CfGameManager::getAffinityIndex (see CfGameManagerUnityHelpers.hpp).
struct ResourceIndexTable {
    s8 values[8][8];
};
