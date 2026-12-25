#pragma once

#include <types.h>
#include "kyoshin/code_800B06A4Api.hpp"
#include "monolib/vm/yvm2.h"
#include "kyoshin/plugin/ocBdat.hpp"

namespace cf { class CfObject; }

struct CArtsSelectSlot {
    u32 mObjectId;            // +0x00, 0 when free
    cf::CfObject* mObject;  // +0x04
};

// One hash bucket: 46 entries x 8 bytes = 0x170 stride.
class CArtsSelectBucket {
public:
    CArtsSelectSlot slots[46];
};

// Objects by their id: 16 buckets of 46, and the one found last.
class CArtsSelectContainer {
public:

    static CArtsSelectContainer* getInstance();
    void clear();
    u32 insert(cf::CfObject* obj);
    u32 cacheEntry(cf::CfObject* obj);
    void remove(cf::CfObject* obj);
    cf::CfObject* lookup(int slot);
    CArtsSelectBucket buckets[16]; // 0x000..0x16FF
    u32 mCachedId;                // cached id
    cf::CfObject* mCachedObject;      // cached object
};

#include "kyoshin/cf/CfMapObjList.hpp"
#include <cstring>

extern s8 sArtsContainerInitFlag;

#include "kyoshin/cf/CfGameManagerData.hpp"

struct Vec3f {
    f32 x;
    f32 y;
    f32 z;
};

#include "monolib/math/CVec3.hpp"

