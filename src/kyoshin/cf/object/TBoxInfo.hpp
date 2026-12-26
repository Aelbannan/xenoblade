#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

namespace cf {

// Data of a treasure box; the object manager keeps a copy so that the box comes back when the player returns.
// name-guess: members named by use.
struct TboxInfo {
    u32 mObjectId;  // 0x00 id of the object, 0 while there is none
    ml::CVec3 mPos; // 0x04
    float mRotY;    // 0x10
    s32 mRank;      // 0x14 an ItemDrop, selects the model and what is in it
    u16 mRow;       // 0x18 row of the contents
    u8 mMapId;      // 0x1A
    u8 mAreaId;     // 0x1B
};

} // namespace cf
