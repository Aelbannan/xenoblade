#pragma once

#include <types.h>
#include "kyoshin/KyoshinHeap.hpp"

namespace cf {
struct CtrlObjectParamArtsList;  // defined in src/kyoshin/cf/CtrlObjectParam.hpp
}

// ---------------------------------------------------------------------------
// C-linkage imports
// ---------------------------------------------------------------------------

class KyoshinHeap;

// ---------------------------------------------------------------------------
// Data objects referenced from this TU (unmangled global names; plain extern
// at global scope -- MWCC does not mangle global variable names)
// ---------------------------------------------------------------------------
// Each stage table holds 14 byte offsets (indexed by the callers).
struct LblPtrTable {
    u32 slots[14];
};

// External runtime / game functions (retail-unmangled symbols)
extern "C" void CtrlObjectParam_MergeArtsListNode(void*, void*);
extern "C" int func_800A3594(void*, int, int);
extern "C" int func_800A36A4(void*, int, int);
extern "C" void KyoshinHeap_Free78(void* p);
extern "C" u32 CtrlObjectParam_GetArtsListTotalSize(void*);
void KyoshinHeap_CreateRegions(KyoshinHeap*);
extern "C" int func_800A39E8(void*, void*, void*, void*);
extern "C" void CtrlObjectParam_InitArtsListEntry(void*, int, int, int);
extern "C" void* __register_global_object(void* object, void* destructor, void* registration);

