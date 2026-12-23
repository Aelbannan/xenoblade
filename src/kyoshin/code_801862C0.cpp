#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/cf/object/CfObject.hpp"

// Returned singleton object backing ArtsSelect_GetContainer's accessor.
// Sized to land in normal .bss (not SDA) so its address materializes as lis+addi.
CArtsSelectContainer sArtsContainerStorage;
s8 sArtsContainerInitFlag;

/* One-time init guard: set the SDA flag on first call, then hand out the
   singleton object's address. Sign-extension in retail matches a signed byte. */
CArtsSelectContainer* ArtsSelect_GetContainer() {
    if (sArtsContainerInitFlag == 0) {
        sArtsContainerInitFlag = 1;
    }
    return &sArtsContainerStorage;
}

/* Clears the whole arts-select container: all 16 hash buckets (46 slots of
   (id, ptr) each) and the fast-path cache pair at 0x1700/0x1704. Returns no value.
   Note: tbl/bucket declared before i/j pins register colors (bucket=r6,
   counter=r7). */
void ArtsSelect_Clear(CArtsSelectContainer* tbl) {
    CArtsSelectBucket* bucket = tbl->buckets;
    int i;
    int j;
    for (i = 0; i < 16; i++, bucket++) {
        for (j = 0; j < 46; j++) {
            bucket->slots[j].unk00 = 0;
            bucket->slots[j].unk04 = NULL;
        }
    }
    tbl->field_1700 = 0;
    tbl->field_1704 = NULL;
    // Clears in place; there is no result to hand back.
}

// Insert (id, src) into the first free slot of bucket id % 16.
// OPEN ITEM: retail colors off/bucket as r8/r6 (ours r6/r8); 98.9%.
u32 ArtsSelect_Insert(CArtsSelectContainer* tbl, cf::CfObject* obj) {
    s32 id = obj->field_0x74;
    CArtsSelectBucket* bucket = &tbl->buckets[id % 16];
    for (int i = 0; i < 46; i++) {
        if (bucket->slots[i].unk00 == 0) {
            bucket->slots[i].unk00 = id;
            tbl->buckets[id % 16].slots[i].unk04 = obj;
            return id;
        }
    }
    return id;
}

u32 ArtsSelect_CacheEntry(CArtsSelectContainer* container, cf::CfObject* obj) {
    u32 id = obj->field_0x74;
    container->field_1700 = id;
    container->field_1704 = obj;
    return id;
}

// Remove the entry registered for obj (its id at +0x74) from bucket id % 16.
void ArtsSelect_Remove(CArtsSelectContainer* tbl, cf::CfObject* obj) {
    s32 id = obj->field_0x74;
    for (int i = 0; i < 46; i++) {
        CArtsSelectSlot* slot = &tbl->buckets[id % 16].slots[i];
        if (slot->unk00 == id) {
            tbl->buckets[id % 16].slots[i].unk00 = 0;
            tbl->buckets[id % 16].slots[i].unk04 = NULL;
            return;
        }
    }
}

// ArtsSelect_Lookup: widget id lookup. Fast path: the last-hit id returns
// its cached object; otherwise search bucket (id % 16); a miss falls back to
// findObjectById(id).
cf::CfObject* ArtsSelect_Lookup(CArtsSelectContainer* tbl, int slot) {
    if (tbl->field_1700 == slot) {
        return tbl->field_1704;
    }
    for (int j = 0; j < 46; j++) {
        CArtsSelectSlot* e = &tbl->buckets[slot % 16].slots[j];
        if (e->unk00 == slot) {
            return tbl->buckets[slot % 16].slots[j].unk04;
        }
    }
    cf::CfObject* r = findObjectById(slot);
    if (r) {
        return r;
    }
    return NULL;
}
