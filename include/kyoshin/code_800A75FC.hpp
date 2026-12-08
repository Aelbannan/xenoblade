#pragma once

#include <types.h>
#include "kyoshin/KyoshinHeap.hpp"

class KyoshinHeap;

// Each stage table holds 14 byte offsets (indexed by the callers).
struct LblPtrTable {
    u32 slots[14];
};

void KyoshinHeap_CreateRegions(KyoshinHeap*);
extern "C" void* __register_global_object(void* object, void* destructor, void* registration);
