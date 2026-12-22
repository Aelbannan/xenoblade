// Auto-scaffolded catalog TU for kyoshin/code_801862C0
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfMapMineManager.hpp" // lookupWorkAtAddr / gmFileObject
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "monolib/math/CVec3.hpp"

// CArtsSelectSlot / CArtsSelectBucket are defined in code_801862C0.hpp.

// Returned singleton object backing ArtsSelect_GetContainer's accessor.
// Sized to land in normal .bss (not SDA) so its address materializes as lis+addi.
CArtsSelectContainer sArtsContainerStorage;
s8 sArtsContainerInitFlag;
cf::CfMapObjList* cf::CfMapObjList::spInstance;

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

// Remove the entry registered for obj (its id at +0x74) from bucket id % 16:
// both words are cleared and the slot is returned; a miss returns the
// container itself.
void* ArtsSelect_Remove(CArtsSelectContainer* tbl, cf::CfObject* obj) {
    s32 id = obj->field_0x74;
    CArtsSelectBucket* bucket = &tbl->buckets[id % 16];
    for (int i = 0; i < 46; i++) {
        if (bucket->slots[i].unk00 == id) {
            bucket->slots[i].unk00 = 0;
            CArtsSelectSlot* hit = &tbl->buckets[id % 16].slots[i];
            hit->unk04 = NULL;
            return hit;
        }
    }
    return tbl;
}

// Constructor: clears structure and stores this pointer to singleton
cf::CfMapObjList::CfMapObjList() {
    spInstance = this;
    memset(mObjects, 0, sizeof(mObjects));
    memset(mStates, 0, sizeof(mStates));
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

// Destructor for the arts-select container: same teardown walk as
// ArtsSelect_FreeSlots (free armed slots, clear pointer + halfword flag at
// +0x100), then clear the singleton pointer and delete the object when the
// scalar-deleting flag is set (> 0). Body guarded by a null-this check.

cf::CfMapObjList::~CfMapObjList() {
    freeSlots();
    spInstance = NULL;
}

// ArtsSelect_FreeSlots (recovered): teardown loop over 64 widget slots.  For each
// armed slot: run the check helper (lookupWorkAtAddr) and, when it passes, the
// free helper (gmFileObject); both the slot pointer and the slot's halfword
// flag at +0x100 are cleared on the armed path only.
void cf::CfMapObjList::freeSlots() {
    // Retail clears the state only when the slot was armed (the null branch
    // skips both stores).
    for (s32 i = 0; i < 64; i++) {
        if (mObjects[i] != 0) {
            if (lookupWorkAtAddr(mObjects[i]) != 0) {
                gmFileObject(mObjects[i]);
                mObjects[i] = NULL;
            }
            mObjects[i] = NULL;
            mStates[i] = 0;
        }
    }
}

/* ArtsSelect_SpawnRow: spawn one map object from the bdat "map" table row `row`
   and configure it. Column order (lbl_eu_805038C8 pool): model, motion,
   posX/Y/Z, rotX/Y/Z, ground, gravity, scale, disp. Position uses a 0.0001
   fixed-point scale; rotations are hundredths of a degree converted to
   radians; the scale column is tenths. The gravity column doubles as an
   invert-visibility flag, and the disp column sets/clears state bits in the
   object's 0x6C flag word. */
void cf::CfMapObjList::spawnRow(int row) {
    cf::CfObject** objects = mObjects;
    // Refresh the bdat manager (result unused; it populates ::cf::CfBdat::spCurMapObjListFileData).
    Bdat_GetTable_AA34();
    const char* cols = (const char*)lbl_eu_805038C8;
    void* bdat = ::cf::CfBdat::spCurMapObjListFileData;

    // Column values stay memory-resident in u32 slots; the narrow reads
    // (lbz/lha/lhz through the slot) match retail's store/reload shape.
    BdatValue modelCol;
    modelCol.w = getBdatStringColumnValue(bdat, cols + 0x00, row);
    BdatValue motionCol;
    motionCol.w = getBdatStringColumnValue(bdat, cols + 0x06, row);
    objects[row] =
        cf::CfGameManager::createPlayerEffectInstance(modelCol.b, motionCol.b);
    if (objects[row] == NULL) {
        return;
    }

    Vec3f pos;
    pos.x = 0.0001f * (f32)(s32)getBdatStringColumnValue(bdat, cols + 0x0d, row);
    pos.y = 0.0001f * (f32)(s32)getBdatStringColumnValue(bdat, cols + 0x12, row);
    pos.z = 0.0001f * (f32)(s32)getBdatStringColumnValue(bdat, cols + 0x17, row);

    // Rotations are hundredths of a degree (s16 column) times 0.01; volatile
    // keeps them in stack slots across the intervening bdat calls.
    volatile f32 rotX;
    volatile f32 rotY;
    volatile f32 rotZ;
    u32 rotXCol = getBdatStringColumnValue(bdat, cols + 0x1c, row);
    rotX = 0.01f * (f32)(s16)rotXCol;
    u32 rotYCol = getBdatStringColumnValue(bdat, cols + 0x21, row);
    rotY = 0.01f * (f32)(s16)rotYCol;
    u32 rotZCol = getBdatStringColumnValue(bdat, cols + 0x26, row);
    rotZ = 0.01f * (f32)(s16)rotZCol;

    BdatValue airCol;
    airCol.w = getBdatStringColumnValue(bdat, cols + 0x2b, row);
    BdatValue groundCol;
    groundCol.w = getBdatStringColumnValue(bdat, cols + 0x32, row);
    // Narrowed immediately into a register-held scalar (retail keeps this
    // byte live in a callee-saved register until the setVisible calls).
    int ground = groundCol.b;
    u32 scaleCol = getBdatStringColumnValue(bdat, cols + 0x3a, row);
    f32 scale = 0.1f * (f32)(u16)scaleCol;

    Vec3f rot;
    rot.x = rotX * ml::deg2rad;
    rot.y = rotY * ml::deg2rad;
    rot.z = rotZ * ml::deg2rad;
    if (airCol.b == 0) {
        objects[row]->CfObject_syncMoveTarget(reinterpret_cast<ml::CVec3*>(&pos));
    } else {
        objects[row]->CfObject_applyMoveOffset(reinterpret_cast<ml::CVec3*>(&pos), 1000.0f);
    }
    // Retail copies the current position out (result unused) - keep it.
    Vec3f curPos = *reinterpret_cast<Vec3f*>(objects[row]->CfObject_getPosVector());
    objects[row]->CfObject_setRotVec(reinterpret_cast<ml::CVec3*>(&rot));
    objects[row]->CfObject_setObjScale(scale);
    int visible = (ground == 0);
    objects[row]->CfObject_setMoveBusyState(visible);
    objects[row]->CfObject_setMoveReadyFlag(visible);

    // Re-derive the column-pool address here (retail rematerializes it for
    // the final call instead of keeping the pointer live past setVisible).
    BdatValue dispCol;
    dispCol.w = getBdatStringColumnValue(bdat, (const char*)lbl_eu_805038C8 + 0x40, row);
    if (dispCol.b != 0) {
        objects[row]->field_0x6C |= 0x1000;
    } else {
        objects[row]->field_0x6C &= ~0x8;
    }
}

/* ArtsSelect_CheckAvail: arts-availability check for row `row` of the current bdat
   table. Reads seven columns (c1..c7): if c1 is non-zero it must fall inside
   the [c2,c3] window around the cf game manager resource counter
   (getResourceFromTable); otherwise a second counter (getQueuedFileEventCount) must fall in
   either the [c4,c5] or [c6,c7] window (a zero upper bound disables a
   window). Returns 1 when any applicable window contains the counter. */
int cf::CfMapObjList::checkAvail(s32 row, const char* c1, const char* c2,
                  const char* c3, const char* c4, const char* c5,
                  const char* c6, const char* c7) {
    BdatFileData* bdat;
    BdatValue v1;
    u32 v2;
    u32 v3;
    BdatValue v4;
    BdatValue v5;
    BdatValue v6;
    BdatValue v7;
    u16 cur;
    bdat = ::cf::CfBdat::spCurMapObjListFileData;
    v1.w = getBdatStringColumnValue(bdat, c1, row);
    // Narrow reads go through the value's storage (not casts) so MWCC keeps
    // the column values memory-resident like retail (stw + lhz/lbz).
    if (v1.h != 0) {
        // Resource id gate: must sit inside the closed [lo,hi] byte window
        // around the cf game manager resource counter.
        cur = cf::CfGameManager::getResourceFromTable(v1.h);
        v2 = getBdatStringColumnValue(bdat, c2, row);
        v3 = getBdatStringColumnValue(bdat, c3, row);
        // lo/hi read through the word storage: the union-member form
        // defers the hi load past the first compare (retail loads both first).
        u8 lo = *(u8*)&v2;
        u8 hi = *(u8*)&v3;
        if ((u32)cur < lo || (u32)cur > hi) {
            return 0;
        }
    }
    cur = cf::CfGameManager::getQueuedFileEventCount();
    v4.w = getBdatStringColumnValue(bdat, c4, row);
    v5.w = getBdatStringColumnValue(bdat, c5, row);
    v6.w = getBdatStringColumnValue(bdat, c6, row);
    v7.w = getBdatStringColumnValue(bdat, c7, row);
    // Sequence counter must land in either halfword window; a zero upper
    // bound disables its window.
    if (((u32)cur >= v4.h && (u32)cur <= v5.h && v5.h != 0) ||
        ((u32)cur >= v6.h && (u32)cur <= v7.h && v7.h != 0)) {
        return 1;
    }
    return 0;
}

// ArtsSelect_GetEntry: look up entry `id` in the arts-select container's entry
// array, restricted to the bdat table's valid row range
// [rowBase, rowBase + rowCount). Returns NULL when the container singleton,
// the requested index, or the slot itself is absent.
cf::CfObject* cf::CfMapObjList::getEntry(int id) {
    BdatFileData* bdat;
    cf::CfObject** entries;
    int rowBase;
    int rowCount;
    int i;
    if (spInstance != NULL && id != 0) {
        bdat = ::cf::CfBdat::spCurMapObjListFileData;
        rowBase = (int)Bdat_GetRowBase_B41C(bdat);
        rowCount = (int)Bdat_GetMaxRow_B1EC(bdat) + rowBase;
        entries = spInstance->mObjects;
        for (i = rowBase; i < rowCount; i++) {
            if (entries[i] != NULL && i == id) {
                return entries[i];
            }
        }
    }
    return 0;
}

// ArtsSelect_NotifyAll: notify every armed widget in the arts-select container.
// For each of the 64 slots: if the slot holds a widget with a notifier, call
// the notifier's vtable+0x88 entry with 1 when the widget's 0x6C flag bit
// 0x10000000 is set AND the argument is non-zero, else 0. The container
// pointer is re-read from the singleton each iteration (retail reloads it;
// the virtual call may mutate it).
void cf::CfMapObjList::notifyAll(int enable) {
    if (spInstance != NULL) {
        s32 i;
        for (i = 0; i < 64; i++) {
            cf::CfObject** entries = spInstance->mObjects;
            cf::CfObject* widget = entries[i];
            if (widget == NULL) {
                continue;
            }
            // Notifier at +0x98 is a CScnItemModel (vfunc88(int) at 0x88).
            CScnItemModel* notifier = reinterpret_cast<ArtsWidgetView*>(widget)->field_98;
            if (notifier == NULL) {
                continue;
            }
            int armed = 0;
            u32 flag6C = widget->field_0x6C;
            if ((flag6C & 0x10000000) != 0 && enable != 0) {
                armed = 1;
            }
            notifier->vfunc88(armed);
        }
    }
}

/* ArtsSelect_SyncRows: per-row sync of the arts-select container against the bdat
   table. For each valid row: run the availability check (ArtsSelect_CheckAvail);
   spawn the map object when the slot is empty and available, or tear down
   (flag + clear) when it is occupied but no longer available. Occupied rows
   then optionally apply a state id read from the bdat columns, gated on the
   global flag words gmGameFlags/28 and a second availability window. */
void cf::CfMapObjList::syncRows() {
    BdatFileData* bdat = ::cf::CfBdat::spCurMapObjListFileData;
    s32 row;
    s32 end;
    const char* cols;
    const char* gateCol;

    row = Bdat_GetRowBase_B41C(bdat);
    end = row + Bdat_GetMaxRow_B1EC(bdat);
    cols = (const char*)lbl_eu_805038C8;
    // Retail hoists the availability-check's last column pointer into a
    // callee-saved register ahead of the loop.
    gateCol = cols + 0xe4;
    for (; row < end; row++) {
        int avail = checkAvail(row, cols + 0xa0, cols + 0xac,
                                  cols + 0xb9, cols + 0xc6, cols + 0xd0,
                                  cols + 0xda, gateCol);
        cf::CfObject* entry = mObjects[row];
        if (entry == NULL && avail != 0) {
            spawnRow(row);
        } else if (entry != NULL && avail == 0) {
            entry->mFlags68 |= 0x40;
            mObjects[row] = NULL;
            mStates[row] = 0;
        }
        if (mObjects[row] != NULL) {
            // Same 0x02000400 game-flag mask CUICfManager tests.
            bool flag = (gmGameFlags & 0x02000400) != 0;
            void* curTable = ::cf::CfBdat::spCurMapObjListFileData;
            u8 hasName = BdatValue::toU8(getBdatStringColumnValue(curTable, cols + 0x45, row));
            if (hasName != 0) {
                mObjects[row]->setPointEnabled(!flag); // retail slot 0x158, takes !flag
            }
            // While flagged, the state refresh only runs with bit 24 of the
            // second flag word set.
            if (flag == 0 || (gmPauseFlags & 0x01000000) != 0) {
                u32 stateId = BdatValue::toU8(getBdatStringColumnValue(curTable, cols + 0x4b, row));
                if (stateId != 0 &&
                    checkAvail(row, cols + 0x52, cols + 0x5e,
                                  cols + 0x6b, cols + 0x78, cols + 0x82,
                                  cols + 0x8c, cols + 0x96) != 0 &&
                    stateId != mStates[row]) {
                    reinterpret_cast<cf::CfObjectMove*>(mObjects[row])->setAnimModeArgs(stateId, 1, -1, 1);
                    mStates[row] = stateId;
                }
            }
        }
    }
}

// ArtsSelect_NotifyAll: notify every armed widget in the arts-select container.
// For each of the 64 slots: if the slot holds a widget with a notifier, call
// the notifier's vtable+0x88 entry with 1 when the widget's 0x6C flag bit
// 0x10000000 is set AND the argument is non-zero, else 0. The container
// (retail leaves r3 untouched on return)
