#pragma once

#include <harness_catalog.h>
#include "monolib/coli/code_804B59C8.hpp"
#include "monolib/coli/CColiMoverState.hpp"

// Scene-handle accessor (getScnHandle__Fv), defined in code_804BC9EC.cpp.
void* getScnHandle();

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// Forward-declared instead of including NMWException.h (which conflicts with
// __ppc_eabi_init.h's _stack_addr declaration).
extern "C" void* __register_global_object(void* object, void* destructor, void* registration);
struct ScnRmObj;
void* __dt__804BD8E8(ScnRmObj* obj, s32 flags);

// The global sColiMoverState is the collision mover state (defined in
// code_804BC9EC.cpp).
extern "C" {
CColiMoverState* Coli_GetOutMatrix_80A4(CColiMoverState* self, int index);
void Coli_ClearOutFlag_8078(CColiMoverState* self, int index);
void getMoverEntry(CColiMoverState* self);

void setSeenBitTbl(CColiMoverState*);
}
void clrSeenBitTbl(int, int);
