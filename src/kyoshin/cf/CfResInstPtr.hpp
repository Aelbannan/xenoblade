#pragma once

#include <types.h>

#include "kyoshin/cf/IResInfo.hpp"

// Files of the current map in the resource table (null when no CfRes exists):
// the map, its preloaded part, the .id file and the .lod file.
ResInfoEntry* CfRes_getMapEntry();
ResInfoEntry* CfRes_getPreloadMapEntry();
ResInfoEntry* CfRes_getMapIdEntry();
ResInfoEntry* CfRes_getMapLodEntry();
