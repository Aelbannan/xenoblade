// Translation unit: monolib/src/coli/CColiProcBase
//
// CColiProc's constructor and vtable. Its own file in retail: every static
// initialiser that builds a derived object calls the constructor out of line, also
// kyoshin's CtrlMoveBase, which is linked first and would keep a weak copy. The
// vtable lies between those of the neighbouring units.

#include <types.h>
#include "monolib/coli/CColiProc.hpp"

CColiProc::CColiProc() {
    field_0x4 = 0;
}
