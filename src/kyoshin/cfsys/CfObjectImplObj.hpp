#pragma once

#include <types.h>
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CPartsChange.hpp"

// cf::CfObjectImplObj itself is declared in kyoshin/cfsys/CfObjectImpl.hpp.

struct PartsChangeIf;

// C-ABI imports (retail symbols are unmangled - keep linkage/signatures
// verbatim; same scheme as CfObjectImplPc.hpp / CfObjectImplEne.hpp).
extern "C" {
void CharEffInit(void* a, void* b, void* c);
void CPartsChange_ResolveSlotNames(cf::CPartsChange* self, u8 r4, PartsChangeIf* obj);
int atoi(const char* str);
}
