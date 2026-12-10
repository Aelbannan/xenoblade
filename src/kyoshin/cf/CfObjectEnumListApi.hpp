#pragma once

#include <types.h>

namespace ml { struct CVec3; }

// Entry points of the object-enumeration list, defined in CfObjectEnumList.cpp.
// The retail linker names are flat (config/us/symbols.txt), so these are C
// functions with one canonical declaration for every caller. The list itself is
// opaque to callers; CfObjectEnumList.hpp supplies the concrete class view to
// the owning TU.
extern "C" void startEnumObjects(void* list, u32 type, u32 filter);
extern "C" void* getObjectIdAt(void* list, int index);
extern "C" void rebuildByDistanceCone(void* list, ml::CVec3* spot, u32 flags,
                                      float range, float cone, float angleOffset);
