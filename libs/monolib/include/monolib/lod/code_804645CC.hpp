#pragma once

#include <types.h>

typedef void (*LodTexCoordSetup)(s32, s32);
extern "C" LodTexCoordSetup sLodTexCoordSetupTable[];
