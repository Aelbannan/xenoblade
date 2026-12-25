#pragma once

#include <types.h>
#include "kyoshin/cf/CfObjectEnumList.hpp"

// A list of objects from the pool of CTaskGame, given back by the destructor.
class CfEnumListHolder {
public:
    CfEnumListHolder();
    CfEnumListHolder(u32 type, u32 filter);
    ~CfEnumListHolder();
    cf::CfObjEnumList* get();
    // name-guess: queries on the held list. The arguments are evaluated before get().
    void rebuildByDistanceCone(ml::CVec3* pos, u32 flags, f32 range, f32 cone, f32 angle) {
        get()->rebuildByDistanceCone(pos, flags, range, cone, angle);
    }
    void filterInRange(ml::CVec3* pos, u32 flags, f32 range) { get()->filterInRange(pos, flags, range); }

    cf::CfObjEnumList* list; // +0x00
    u32 handle;              // +0x04
};
