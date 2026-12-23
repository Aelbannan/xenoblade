#include "kyoshin/cf/CfMapObjList.hpp"

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfMapMineManager.hpp" // lookupWorkAtAddr / gmFileObject
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/Utility.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

cf::CfMapObjList* cf::CfMapObjList::spInstance;

// Constructor: clears structure and stores this pointer to singleton
cf::CfMapObjList::CfMapObjList() {
    spInstance = this;
    memset(mObjects, 0, sizeof(mObjects));
    memset(mStates, 0, sizeof(mStates));
}

// Release every spawned object and drop the singleton.
cf::CfMapObjList::~CfMapObjList() {
    freeSlots();
    spInstance = NULL;
}

// Release every spawned object; its pointer and state are cleared with it.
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

// Spawn the object of one map-object row and place it. Positions are stored in
// 1/10000 units, rotations in hundredths of a degree, the scale in tenths.
void cf::CfMapObjList::spawnRow(int row) {
    // Refresh the bdat manager (result unused; it populates spCurMapObjListFileData).
    Bdat_GetTable_AA34();
    BdatHeader* bdat = ::cf::CfBdat::spCurMapObjListFileData;

    u8 model = BdatValue::toU8(getBdatStringColumnValue(bdat, "model", row));
    u8 motion = BdatValue::toU8(getBdatStringColumnValue(bdat, "motion", row));
    mObjects[row] = cf::CfGameManager::createPlayerEffectInstance(model, motion);
    if (mObjects[row] == NULL) {
        return;
    }

    ml::CVec3 pos;
    pos.x = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posX", row);
    pos.y = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posY", row);
    pos.z = 0.0001f * (s32)getBdatStringColumnValue(bdat, "posZ", row);

    // Rotations are hundredths of a degree.
    ml::CVec3 rotDeg;
    rotDeg.x = 0.01f * BdatValue::toS16(getBdatStringColumnValue(bdat, "rotX", row));
    rotDeg.y = 0.01f * BdatValue::toS16(getBdatStringColumnValue(bdat, "rotY", row));
    rotDeg.z = 0.01f * BdatValue::toS16(getBdatStringColumnValue(bdat, "rotZ", row));

    u8 ground = BdatValue::toU8(getBdatStringColumnValue(bdat, "ground", row));
    int gravity = BdatValue::toU8(getBdatStringColumnValue(bdat, "gravity", row));
    f32 scale = 0.1f * BdatValue::toU16(getBdatStringColumnValue(bdat, "scale", row));

    ml::CVec3 rot;
    rot.x = ml::math::degToRad(rotDeg.x);
    rot.y = ml::math::degToRad(rotDeg.y);
    rot.z = ml::math::degToRad(rotDeg.z);
    if (ground != 0) {
        mObjects[row]->CfObject_applyMoveOffset(&pos, 1000.0f);
    } else {
        mObjects[row]->CfObject_syncMoveTarget(&pos);
    }
    // Retail copies the current position out and never uses it.
    ml::CVec3 curPos = *mObjects[row]->CfObject_getPosVector();
    mObjects[row]->CfObject_setRotVec(&rot);
    mObjects[row]->CfObject_setObjScale(scale);
    int visible = (gravity == 0);
    mObjects[row]->CfObject_setMoveBusyState(visible);
    mObjects[row]->CfObject_setMoveReadyFlag(visible);

    u8 disp = BdatValue::toU8(getBdatStringColumnValue(bdat, "disp", row));
    cf::CfObject* obj = mObjects[row];
    if (disp != 0) {
        obj->field_0x6C |= 0x10000000;
    } else {
        obj->field_0x6C &= ~0x10000000;
    }
}

/* Availability check for row `row` of the map-object table. Reads seven columns (c1..c7): if c1 is non-zero it must fall inside
   the [c2,c3] window around the cf game manager resource counter
   (getResourceFromTable); otherwise a second counter (getQueuedFileEventCount) must fall in
   either the [c4,c5] or [c6,c7] window (a zero upper bound disables a
   window). Returns 1 when any applicable window contains the counter. */
int cf::CfMapObjList::checkAvail(s32 row, const char* c1, const char* c2,
                  const char* c3, const char* c4, const char* c5,
                  const char* c6, const char* c7) {
    BdatHeader* bdat;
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

// Look up the spawned object of row `id` in the object
// array, restricted to the bdat table's valid row range
// [rowBase, rowBase + rowCount). Returns NULL when the container singleton,
// the requested index, or the slot itself is absent.
cf::CfObject* cf::CfMapObjList::getEntry(int id) {
    BdatHeader* bdat;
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

// Pass the enable state on to the model of every spawned object.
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
            CScnItemModelNw4r* model = static_cast<cf::CfObjectModel*>(widget)->mSubObj98;
            if (model == NULL) {
                continue;
            }
            int armed = 0;
            u32 flag6C = widget->field_0x6C;
            if ((flag6C & 0x10000000) != 0 && enable != 0) {
                armed = 1;
            }
            model->vfunc88(armed);
        }
    }
}

// Apply the row's visibility and action columns to its spawned object. The
// column names sit in the string pool ahead of syncRows' own, so retail had
// this as a separate function that got inlined below.
void cf::CfMapObjList::updateRow(int row) {
    // Same 0x02000400 game-flag mask CUICfManager tests.
    u32 action;
    bool flag = (gmGameFlags & 0x02000400) != 0;
    BdatHeader* bdat = ::cf::CfBdat::spCurMapObjListFileData;
    if (BdatValue::toU8(getBdatStringColumnValue(bdat, "erase", row)) != 0) {
        mObjects[row]->setPointEnabled(!flag);
    }
    // While flagged, the action refresh only runs with bit 24 of the second
    // flag word set.
    if (!flag || (gmPauseFlags & 0x01000000) != 0) {
        action = BdatValue::toU8(getBdatStringColumnValue(bdat, "action", row));
        if (action != 0 &&
            checkAvail(row, "act_questID", "act_qst_sflg", "act_qst_eflg", "act_sflg1",
                             "act_eflg1", "act_sflg2", "act_eflg2") != 0 &&
            action != mStates[row]) {
            static_cast<cf::CfObjectMove*>(mObjects[row])->setAnimModeArgs(action, 1, -1, 1);
            mStates[row] = action;
        }
    }
}

// Sync every row of the map-object table: spawn the object when it became
// available, retire it when it no longer is, and refresh the ones that exist.
void cf::CfMapObjList::syncRows() {
    BdatHeader* bdat = ::cf::CfBdat::spCurMapObjListFileData;
    int start = Bdat_GetRowBase_B41C(bdat);
    int end = start + Bdat_GetMaxRow_B1EC(bdat);
    for (int row = start; row < end; row++) {
        int avail = checkAvail(row, "pos_questID", "pos_qst_sflg", "pos_qst_eflg", "pos_sflg1",
                               "pos_eflg1", "pos_sflg2", "pos_eflg2");
        cf::CfObject* entry = mObjects[row];
        if (entry == NULL && avail != 0) {
            spawnRow(row);
        } else if (entry != NULL && avail == 0) {
            entry->mFlags68 |= 0x40;
            mObjects[row] = NULL;
            mStates[row] = 0;
        }
        if (mObjects[row] != NULL) {
            updateRow(row);
        }
    }
}
