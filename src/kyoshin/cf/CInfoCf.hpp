#pragma once

/**
 * cf::CInfoCf - Information/settings singleton.
 *
 * One global instance is created at boot; the constructor stores the
 * instance pointer in the global gpInfoCfInstance so any code in this TU
 * can reach it without passing ``this`` around.  Used by the menu / info
 * stack to query and toggle UI state flags.
 *
 * Field layout (MWCC big-endian 32-bit):
 *   0x00  vtable           - compiler-emitted __vt__Q22cf7CInfoCf (key function ~CInfoCf)
 *   0x04  u32   mFlags     - bitfield of state flags
 *   0x08  u32   mField08   - cached setting value (set by InfoCfRefreshSettings)
 *   0x0C  u32   mField0C   - runtime value 1 (set by InfoCfRefreshSettings)
 *   0x10  u32   mField10   - runtime value 2 (set by InfoCfRefreshSettings)
 */

#include <types.h>
#include "kyoshin/KyoshinHeap.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/CProcess.hpp"


namespace cf {

// Real polymorphic class: the out-of-line virtual destructor is the key
// function, so CInfoCf.o carries __vt__Q22cf7CInfoCf, the weak RTTI record and
// the type-name string, exactly as retail does. The ctor is out of line (the
// embedding cf::CTaskREvent ctor calls it).
class CInfoCf {
public:
    CInfoCf();
    virtual ~CInfoCf();

    void refreshSettings();

    u32 mFlags;     // 0x04
    u32 mField08;   // 0x08
    u32 mField0C;   // 0x0C
    u32 mField10;   // 0x10
};

} // namespace cf

// UI-state singleton pointer (sbss; stored by the ctor, cleared by the dtor).
extern cf::CInfoCf* gpInfoCfInstance;

extern "C" {
u32 InfoCfGetUiFlags();
void CfRes_getInstPtrBC();


}

void InfoCfNoopVirt();
void InfoCfSetBit2ClearBit1();
