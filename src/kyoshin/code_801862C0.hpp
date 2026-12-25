#pragma once

/**
 * Script / OC instance helpers (unit kyoshin/code_801862C0).
 * Names are still placeholder ``func_*`` until symbol recovery; signatures
 * match observed call sites in plugin TUs (VMThread in, OC object out).
 */

#include <types.h>
#include "kyoshin/code_800B06A4Api.hpp"
#include "monolib/vm/yvm2.h"
#include "kyoshin/plugin/ocBdat.hpp"

namespace cf { class CfObject; }

// CArtsSelectSlot: one (object id, object) entry.
struct CArtsSelectSlot {
    u32 mObjectId;            // +0x00: object id (CfObject +0x74; 0 = free slot)
    cf::CfObject* mObject;  // +0x04: the registered object
};

// One hash bucket: 46 entries x 8 bytes = 0x170 stride.
class CArtsSelectBucket {
public:
    CArtsSelectSlot slots[46];
};

// Arts-select container: 16 hash buckets of 46 (id, ptr) slots plus a
// fast-path cache pair at 0x1700/0x1704.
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

// Imported data symbols (other splits) referenced by CArtsSelectContainer::getInstance
// One-time init guard flag in SDA.
extern s8 sArtsContainerInitFlag;

// Game-state flag words (CUICfManager .sbss) read by ArtsSelect_SyncRows.
#include "kyoshin/cf/CfGameManagerData.hpp"

// Bdat table pointer singleton (.sbss, set up by the bdat manager).

struct Vec3f {
    f32 x;
    f32 y;
    f32 z;
};

#include "monolib/math/CVec3.hpp"


// bdat column reader and table-state helpers (CBdat::getInstance,
// CBdat::getMaxRow, CBdat::getRowBase): plugin/ocBdat.hpp (above).

