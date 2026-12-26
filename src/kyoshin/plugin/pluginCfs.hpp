#pragma once

#include "monolib/vm/yvm2.h"
#include "kyoshin/cf/object/CfObjectMove.hpp"

// The script functions of the plugin "cfs": the party, items, the clock, the map and other parts of the game.
// pluginCfsRegist registers them.

void pluginCfsRegist();

namespace ml {
struct CVec3;
} // namespace ml



// Item-impl virtual interface returned by CItemData::getImpl (owner).
#include "kyoshin/cf/CItemImpl.hpp"

