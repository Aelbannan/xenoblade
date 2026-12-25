#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/cf/object/CfObject.hpp"

// Returned singleton object backing CArtsSelectContainer::getInstance's accessor.
// Sized to land in normal .bss (not SDA) so its address materializes as lis+addi.
CArtsSelectContainer sArtsContainerStorage;
s8 sArtsContainerInitFlag;

/* One-time init guard: set the SDA flag on first call, then hand out the
   singleton object's address. Sign-extension in retail matches a signed byte. */
CArtsSelectContainer* CArtsSelectContainer::getInstance() {
    if (sArtsContainerInitFlag == 0) {
        sArtsContainerInitFlag = 1;
    }
    return &sArtsContainerStorage;
}

/* Clears the whole arts-select container: all 16 hash buckets (46 slots of
   (id, ptr) each) and the fast-path cache pair at 0x1700/0x1704. */
void CArtsSelectContainer::clear() {
    CArtsSelectBucket* bucket = buckets;
    int i;
    int j;
    for (i = 0; i < 16; i++, bucket++) {
        for (j = 0; j < 46; j++) {
            bucket->slots[j].mObjectId = 0;
            bucket->slots[j].mObject = NULL;
        }
    }
    mCachedId = 0;
    mCachedObject = NULL;
    // Clears in place; there is no result to hand back.
}

// Insert (id, obj) into the first free slot of bucket id % 16. The id is hashed as a signed number.
u32 CArtsSelectContainer::insert(cf::CfObject* obj) {
    u32 id = obj->getObjectId();
    for (int i = 0; i < 46; i++) {
        CArtsSelectSlot* slot = &buckets[(s32)id % 16].slots[i];
        if (slot->mObjectId == 0) {
            buckets[(s32)id % 16].slots[i].mObjectId = id;
            buckets[(s32)id % 16].slots[i].mObject = obj;
            return id;
        }
    }
    return id;
}

u32 CArtsSelectContainer::cacheEntry(cf::CfObject* obj) {
    u32 id = obj->getObjectId();
    mCachedId = id;
    mCachedObject = obj;
    return id;
}

// Remove the entry registered for obj (its id at +0x74) from bucket id % 16.
void CArtsSelectContainer::remove(cf::CfObject* obj) {
    s32 id = obj->getObjectId();
    for (int i = 0; i < 46; i++) {
        CArtsSelectSlot* slot = &buckets[id % 16].slots[i];
        if (slot->mObjectId == id) {
            buckets[id % 16].slots[i].mObjectId = 0;
            buckets[id % 16].slots[i].mObject = NULL;
            return;
        }
    }
}

// Widget id lookup. Fast path: the last-hit id returns
// its cached object; otherwise search bucket (id % 16); a miss falls back to
// findObjectById(id).
cf::CfObject* CArtsSelectContainer::lookup(int slot) {
    if (mCachedId == slot) {
        return mCachedObject;
    }
    for (int j = 0; j < 46; j++) {
        CArtsSelectSlot* e = &buckets[slot % 16].slots[j];
        if (e->mObjectId == slot) {
            return buckets[slot % 16].slots[j].mObject;
        }
    }
    cf::CfObject* r = findObjectById(slot);
    if (r) {
        return r;
    }
    return NULL;
}
