#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

namespace cf {

// One treasure-box record (0x1C): embedded in every CfObjectTbox at +0x720
// and copied into the object manager's tbox list. The CVec3 member's user
// ctor makes the pool array a cookie'd __construct_new_array (retail
// allocTboxPool).
struct TboxInfo {
    u32 field_00;       // box id (the object's +0x74 id)
    ml::CVec3 field_04; // position
    float field_10;
    u32 field_14;       // box tag
    u16 field_18;       // bdat row
    u8 field_1A;
    u8 field_1B;
};

} // namespace cf
