#pragma once

#include "monolib/vm/yvm2.h"
#include "kyoshin/cf/object/CfObjectMove.hpp"

// Plugin script functions for the CFS (Common File System / script) subsystem.
// These are registered via pluginCfsRegist() and called from the VM.

void pluginCfsRegist();

namespace ml {
struct CVec3;
} // namespace ml



// Item-impl virtual interface returned by CItemData::getImpl (owner).
#include "kyoshin/cf/CItemImpl.hpp"

