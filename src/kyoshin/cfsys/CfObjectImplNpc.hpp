#pragma once

#include <types.h>
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"

// cf::CfObjectImplNpc itself is declared in kyoshin/cfsys/CfObjectImpl.hpp.

// C-ABI imports (retail symbols are unmangled - keep linkage/signatures
// verbatim; same scheme as CfObjectImplPc.hpp / CfObjectImplEne.hpp).
extern "C" {

char* Tok_FormatRes(void* handle);
}
