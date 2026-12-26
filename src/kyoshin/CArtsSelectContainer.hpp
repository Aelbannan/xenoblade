#pragma once

#include <types.h>
#include "kyoshin/cf/CfObjectManager.hpp"
#include "monolib/vm/yvm2.h"
#include "kyoshin/plugin/ocBdat.hpp"

namespace cf { class CfObject; }

struct CScriptObjectSlot {
    u32 mObjectId;            // +0x00, 0 when free
    cf::CfObject* mObject;  // +0x04
};

// One hash bucket: 46 entries x 8 bytes = 0x170 stride.
class CScriptObjectBucket {
public:
    CScriptObjectSlot slots[46];
};

// The objects that the scripts hold, by their id: 16 buckets of 46, and one more that is held without a place in them.
// name-guess
class CScriptObjectTable {
public:

    static CScriptObjectTable* getInstance();
    void clear();
    u32 insert(cf::CfObject* obj);
    u32 cacheEntry(cf::CfObject* obj);
    void remove(cf::CfObject* obj);
    cf::CfObject* lookup(int id);
    CScriptObjectBucket buckets[16]; // 0x000..0x16FF
    u32 mCachedId;
    cf::CfObject* mCachedObject;
};

#include "kyoshin/cf/CfMapObjList.hpp"
#include <cstring>

extern s8 sScriptObjectTableInit;

#include "kyoshin/cf/CfGameManagerData.hpp"

#include "monolib/math/CVec3.hpp"

