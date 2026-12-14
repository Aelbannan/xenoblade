#pragma once

#include "monolib/vm/yvm2.h"
#include "kyoshin/cf/object/CfObjectMove.hpp"

// Plugin script functions for the CFS (Common File System / script) subsystem.
// These are registered via pluginCfsRegist() and called from the VM.

extern "C" void pluginCfsRegist();

// ml::CVec3 is already complete when the catalog include closure pulled
// monolib/math; a second body here is a MWCC redefinition. Pointer uses
// only need a forward declaration (zero__Q22ml5CVec3 lives on the math type).
namespace ml {
struct CVec3;
} // namespace ml



// Item-impl virtual interface returned by CItem_initItemImplInstances (owner).
#include "kyoshin/cf/CItemImpl.hpp"

