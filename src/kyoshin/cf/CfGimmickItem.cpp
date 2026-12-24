/**
 * @file CfGimmickItem.cpp
 * @brief Translation unit for cf::CfGimmickItem (item gimmick).
 *
 * Functions decompiled from the retail ASM at build/us/asm/kyoshin/cf/.
 * cf::CfGimmickItem derives from cf::CfGimmick; the PTMF state table is
 * referenced as a data symbol.
 */

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CfGimmickItem.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

// BDAT column result: the raw call result lives in a word frame slot and is
// narrowed on use (lbz/lhz); the word union models that storage.

// ---------------------------------------------------------------------------
// Constructor / Destructor
// ---------------------------------------------------------------------------

enum {
    kItemFlagWork = 0x10,   // "working" flag set/cleared during the move step
    kItemFlagBusy = 0x20,   // actor busy flag (spawned/attached)
};

// Indexed by the current state (field_9E).
cf::CfGimmickItem::StateFunc cf::CfGimmickItem::sStateFuncs[6] = {
    &cf::CfGimmickItem::workFrameUpdate,
    &cf::CfGimmickItem::busyActivate,
    &cf::CfGimmickItem::lodFxUpdate,
    &cf::CfGimmickItem::collectScan,
    &cf::CfGimmickItem::placeDispatch,
    &cf::CfGimmickItem::noop,
};

cf::CfGimmickItem::CfGimmickItem(int rowId) {
    // Per-slot column names; the leading letter is rewritten for each slot
    // ('A'..'C'). Function scope matters: MWCC lets stores through a pointer
    // alias a file-scope table, but not a local static, and retail keeps both
    // name pointers live across the letter stores.
    static char* sGimmickBdatColumnNames[2] = { "A_Item", "A_Lost" };

    this->field_82 = 6;

    void* mgr = Bdat_GetTable_AA34();
    // Retail keeps the bdat table handle in a dedicated frame slot and
    // reloads it for every column read (its address escapes below).
    BdatHeader* bdat = ::cf::CfBdat::spCurItemGmFileData;
    this->field_64 = rowId;

    // Area position / extents (collider view) / rotation.
    LoadBdatAreaPos(&this->field_04.x, mgr, &bdat);
    LoadBdatAreaExtents(&this->mCollider, mgr, &bdat);
    LoadBdatAreaRotation(&this->field_10.x, mgr, &bdat);

    this->field_66 = getBdatStringColumnValue(bdat, "rectype", rowId).b;
    for (int i = 0; i < 3; ++i) {
        sGimmickBdatColumnNames[0][0] = sGimmickBdatColumnNames[1][0] = 'A' + i;
        this->field_84[i] = getBdatStringColumnValue(bdat, sGimmickBdatColumnNames[0], rowId).h;
        if (getBdatStringColumnValue(bdat, sGimmickBdatColumnNames[1], rowId).b != 0) {
            this->field_74 |= (1u << i);
        }
    }

    this->field_8A = getBdatStringColumnValue(bdat, "geItem", rowId).h;
    this->field_6A = getBdatStringColumnValue(bdat, "MSG1", rowId).h;
    this->field_8C = getBdatStringColumnValue(bdat, "MSG2", rowId).h;
    this->field_98 = getBdatStringColumnValue(bdat, "time", rowId).b;
    this->mLod[0] = getBdatStringColumnValue(bdat, "LODObj", rowId).b;
    this->field_99 = getBdatStringColumnValue(bdat, "LODSub", rowId).b;
    this->field_9A = getBdatStringColumnValue(bdat, "LODType", rowId).b;
    this->field_9B = getBdatStringColumnValue(bdat, "EFF", rowId).b;
    this->field_92 = getBdatStringColumnValue(bdat, "camID", rowId).h;
    this->field_8E = getBdatStringColumnValue(bdat, "swtSE", rowId).h;
    this->field_90 = getBdatStringColumnValue(bdat, "finSE", rowId).h;
    this->field_9C = getBdatStringColumnValue(bdat, "ct", rowId).b;
    this->field_6C = getBdatStringColumnValue(bdat, gGimmickBdatColumns[13], rowId).h;
    this->field_6E = getBdatStringColumnValue(bdat, gGimmickBdatColumns[14], rowId).h;
    this->field_94 = getBdatStringColumnValue(bdat, gGimmickBdatColumns[15], rowId).h;
    this->field_96 = getBdatStringColumnValue(bdat, "quest_Max", rowId).b;
    this->field_97 = getBdatStringColumnValue(bdat, "quest_Min\0\0\0", rowId).b;

    CfGimmick_UpdateColliderMatrix();

    this->field_9E = 0;
    this->field_A0 = 0;
    if (this->mLod[0] != 0) {
        CTaskLOD::attachLODObject(this->mLod[0], 0);
        CTaskLOD::removeLODEntry(this->mLod[0], 0.0f);
    }

    if (CfGimmick_CheckStateFlag2CC8(this->field_64) != 0 && this->field_9C == 3) {
        this->field_9E = 5;
    }
}

cf::CfGimmickItem::~CfGimmickItem() {
    clearManagerBinding();
    this->field_7C.UnregisterSpawnedObject();
}

void cf::CfGimmickItem::CfGimmick_Update() {
    // Dispatch the current state through the 12-byte PTMF table.
    (this->*sStateFuncs[field_9E])();

    if (field_74 & kItemFlagWork) {
        if (field_66 & 1) {
            // Attach an item object at the placement point while working.
            field_7C.UpdateProximity(&field_04, field_6A,
                          5.0f, 0, 0);
        }
        field_74 &= ~kItemFlagWork;
    } else {
        field_7C.UnregisterSpawnedObject();
    }
}

void cf::CfGimmickItem::workFrameUpdate() {
    // Only run while the current sequence counter sits inside the item's
    // active window [field_6C, field_6E] (either bound non-zero enables it).
    if (field_6C != 0 || field_6E != 0) {
        u32 seq = cf::CfGameManager::getQueuedFileEventCount();
        if (field_6C > seq || seq > field_6E)
            return;
    }

    // Respawn-gate: when field_94 is set, the current count must sit inside
    // the [field_96, field_97] window or the spawn is skipped.
    if (field_94 != 0) {
        int count = (int)cf::CfGameManager::getResourceFromTable(field_94);
        if (field_97 > count || field_96 < count)
            return;
    }

    field_74 |= 0x10;
    if (CfGimmick_CheckTriggerGated((u32)field_66, &mCollider, &field_04,
                      &field_10.x, field_7C.field_00) == 0)
        return;

    // Every non-empty item slot must be collectible, otherwise abort.
    int ok = 0;
    for (int i = 0; i < 3; ++i) {
        if (field_84[i] != 0) {
            if (CItem_findRecByFamily(field_84[i]) == 0) {
                ok = 0;
                break;
            }
            ok = 1;
        }
    }

    // While toggled-on, fire the per-frame effect at the placement point.
    if (field_66 & 1) {
        if (field_8E != 0) {
            CfGimmick_PlaySoundAtPos(field_8E, &field_04);
        }
    }

    if (ok) {
        field_9E = 2;
    } else {
        field_9E = 1;
    }
}

void cf::CfGimmickItem::busyActivate() {
    CfGimmick_SetGlobalFlagC0042();

    // a busy actor only stays when CfGimmick_IsMessageSystemBusy still reports work, and an
    // idle one is (re)spawned via CfGimmick_PostGimmickName + busy bit.  The two fail
    // paths branch to the shared `zero` merge (single `li r3,0`); the ready
    // paths set ok=1 and jump straight to the test.
    u32 ok;
    if ((ok = field_6A) == 0) {
        goto st4;
    }
    if (field_74 & kItemFlagBusy) {
        if (CfGimmick_IsMessageSystemBusy() != 0) {
            ok = 1;
        } else {
            field_74 &= ~kItemFlagBusy;
            goto zero;
        }
    } else {
        CfGimmick_PostGimmickName(field_6A);
        field_74 |= kItemFlagBusy;
        ok = 1;
    }
    goto test;

zero:
    ok = 0;
test:
    if (ok == 0) {
st4:
        field_9E = 4;
    }
}

void cf::CfGimmickItem::lodFxUpdate() {
    CfGimmick_SetGlobalFlagC0042();

    // While the 0x8 busy flag is clear, run the per-frame LOD filters, fire
    // the field_90 effect, link the area manager and play the field_92 sound.
    if ((field_74 & 8) == 0) {
        u8 fc;
        u8 lod;
        if ((lod = mLod[0]) != 0 && (fc = field_9C) != 0) {
            // Mode bits 0..3 select the CTaskLOD filter calls (same shape as
            // the CfGimmickEne per-LOD filter block).
            if ((fc & 4) != 0) {
                if ((fc & 2) != 0) {
                    CTaskLOD::removeLODEntry(lod, 0.0f);
                } else {
                    CTaskLOD::clearLODEntry(lod);
                }
                CTaskLOD::attachLODObject(lod, 0);
            } else if ((fc & 1) != 0) {
                CTaskLOD::detachLODObject(lod, 0);
                CTaskLOD::attachLODObject(lod, 1);
            } else if ((fc & 2) != 0) {
                CTaskLOD::detachLODObject(lod, 1);
                CTaskLOD::attachLODObject(lod, 1);
            }
            if ((fc & 8) != 0) {
                CTaskLOD::addLODEntry(lod, 0);
            } else {
                CTaskLOD::addLODEntry(lod, 1);
            }
            CTaskLOD::setLODObject(lod, field_99);
        }

        field_74 |= 8;
        if (field_90 != 0) {
            CfGimmick_PlaySoundAtPos(field_90, &field_04);
        }

        if (field_9B != 0) {
            cf::CfObjectEff* obj =
                static_cast<cf::CfObjectEff*>(cf::CfGameManager::createBattleActor(field_9B, 0));
            field_78 = obj;
            if (obj != 0) {
                obj->mFieldB0 = this;
            }
        }

        if (field_92 != 0) {
            CamEvtProgramEventCam(field_92);
        }
    }

    // Countdown: while field_A0 < field_98 just increment; once the window
    // expires, keep the item alive only if a busy actor still reports work
    // (same ok/zero merge as busyActivate), otherwise reset to state 3.
    if (field_A0 < field_98) {
        field_A0++;
    } else {
        int ok;
        if (field_8C == 0) {
            goto rst;
        }
        if (field_74 & kItemFlagBusy) {
            if (CfGimmick_IsMessageSystemBusy() != 0) {
                ok = 1;
            } else {
                field_74 &= ~kItemFlagBusy;
                goto zero;
            }
        } else {
            CfGimmick_PostGimmickName(field_8C);
            field_74 |= kItemFlagBusy;
            ok = 1;
        }
        goto test;
    zero:
        ok = 0;
    test:
        if (ok == 0) {
    rst:
            field_74 &= ~8;
            field_A0 = 0;
            field_9E = 3;
        }
    }
}

void cf::CfGimmickItem::collectScan() {
    for (int i = 0; i < 3; ++i) {
        if (field_84[i] != 0 && (field_74 & (1 << i))) {
            CItem_consumeFamilyCnt(field_84[i], 1);
        }
    }

    if (field_8A != 0) {
        CItem_thunkAllocRecord(field_8A, 1);
    }

    if (field_9C == 3) {
        field_9E = 5;
    } else if (field_9C == 2) {
        field_9E = 5;
    } else {
        field_9E = 4;
    }

    if (field_64 != 0) {
        CfGimmick_TriggerSound2CC8(field_64, 1);
    }
}

void cf::CfGimmickItem::placeDispatch() {
    if ((field_66 & 1) != 0 ||
        jumptable_eu_80535830[mCollider.kind](
            &mCollider, &gGimmickAnchorPoint, &field_04) == 0) {
        field_9E = 0;
    }
}

void cf::CfGimmickItem::noop() {}
