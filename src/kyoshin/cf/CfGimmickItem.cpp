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
        CTaskLOD::removeLODEntry(this->mLod[0], lbl_eu_80668448);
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
    (this->*((cf::CfGimmickItemState*)lbl_eu_80535A50)[field_9E])();

    if (field_74 & kItemFlagWork) {
        if (field_66 & 1) {
            // Attach an item object at the placement point while working.
            field_7C.UpdateProximity(&field_04, field_6A,
                          lbl_eu_8066844C, 0, 0);
        }
        field_74 &= ~kItemFlagWork;
    } else {
        field_7C.UnregisterSpawnedObject();
    }
}

void GimItem_WorkFrameUpdate(cf::CfGimmickItem* item) {
    // Only run while the current sequence counter sits inside the item's
    // active window [field_6C, field_6E] (either bound non-zero enables it).
    if (item->field_6C != 0 || item->field_6E != 0) {
        u32 seq = cf::CfGameManager::getQueuedFileEventCount();
        if (item->field_6C > seq || seq > item->field_6E)
            return;
    }

    // Respawn-gate: when field_94 is set, the current count must sit inside
    // the [field_96, field_97] window or the spawn is skipped.
    if (item->field_94 != 0) {
        int count = (int)cf::CfGameManager::getResourceFromTable(item->field_94);
        if (item->field_97 > count || item->field_96 < count)
            return;
    }

    item->field_74 |= 0x10;
    if (CfGimmick_CheckTriggerGated((u32)item->field_66, &item->mCollider, &item->field_04,
                      &item->field_10.x, item->field_7C.field_00) == 0)
        return;

    // Every non-empty item slot must be collectible, otherwise abort.
    int ok = 0;
    for (int i = 0; i < 3; ++i) {
        if (item->field_84[i] != 0) {
            if (CItem_findRecByFamily(item->field_84[i]) == 0) {
                ok = 0;
                break;
            }
            ok = 1;
        }
    }

    // While toggled-on, fire the per-frame effect at the placement point.
    if (item->field_66 & 1) {
        if (item->field_8E != 0) {
            CfGimmick_PlaySoundAtPos(item->field_8E, &item->field_04);
        }
    }

    if (ok) {
        item->field_9E = 2;
    } else {
        item->field_9E = 1;
    }
}

void GimItem_BusyActivate(cf::CfGimmickItem* item) {
    CfGimmick_SetGlobalFlagC0042();

    // a busy actor only stays when CfGimmick_IsMessageSystemBusy still reports work, and an
    // idle one is (re)spawned via CfGimmick_PostGimmickName + busy bit.  The two fail
    // paths branch to the shared `zero` merge (single `li r3,0`); the ready
    // paths set ok=1 and jump straight to the test.
    u32 ok;
    if ((ok = item->field_6A) == 0) {
        goto st4;
    }
    if (item->field_74 & kItemFlagBusy) {
        if (CfGimmick_IsMessageSystemBusy() != 0) {
            ok = 1;
        } else {
            item->field_74 &= ~kItemFlagBusy;
            goto zero;
        }
    } else {
        CfGimmick_PostGimmickName(item->field_6A);
        item->field_74 |= kItemFlagBusy;
        ok = 1;
    }
    goto test;

zero:
    ok = 0;
test:
    if (ok == 0) {
st4:
        item->field_9E = 4;
    }
}

void GimItem_LodFxUpdate(cf::CfGimmickItem* item) {
    CfGimmick_SetGlobalFlagC0042();

    // While the 0x8 busy flag is clear, run the per-frame LOD filters, fire
    // the field_90 effect, link the area manager and play the field_92 sound.
    if ((item->field_74 & 8) == 0) {
        u8 fc;
        u8 lod;
        if ((lod = item->mLod[0]) != 0 && (fc = item->field_9C) != 0) {
            // Mode bits 0..3 select the CTaskLOD filter calls (same shape as
            // the CfGimmickEne per-LOD filter block).
            if ((fc & 4) != 0) {
                if ((fc & 2) != 0) {
                    CTaskLOD::removeLODEntry(lod, lbl_eu_80668448);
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
            CTaskLOD::setLODObject(lod, item->field_99);
        }

        item->field_74 |= 8;
        if (item->field_90 != 0) {
            CfGimmick_PlaySoundAtPos(item->field_90, &item->field_04);
        }

        if (item->field_9B != 0) {
            cf::CfObjectEff* obj =
                static_cast<cf::CfObjectEff*>(cf::CfGameManager::createBattleActor(item->field_9B, 0));
            item->field_78 = obj;
            if (obj != 0) {
                obj->mFieldB0 = item;
            }
        }

        if (item->field_92 != 0) {
            CamEvtProgramEventCam(item->field_92);
        }
    }

    // Countdown: while field_A0 < field_98 just increment; once the window
    // expires, keep the item alive only if a busy actor still reports work
    // (same ok/zero merge as GimItem_BusyActivate), otherwise reset to state 3.
    if (item->field_A0 < item->field_98) {
        item->field_A0++;
    } else {
        int ok;
        if (item->field_8C == 0) {
            goto rst;
        }
        if (item->field_74 & kItemFlagBusy) {
            if (CfGimmick_IsMessageSystemBusy() != 0) {
                ok = 1;
            } else {
                item->field_74 &= ~kItemFlagBusy;
                goto zero;
            }
        } else {
            CfGimmick_PostGimmickName(item->field_8C);
            item->field_74 |= kItemFlagBusy;
            ok = 1;
        }
        goto test;
    zero:
        ok = 0;
    test:
        if (ok == 0) {
    rst:
            item->field_74 &= ~8;
            item->field_A0 = 0;
            item->field_9E = 3;
        }
    }
}

void GimItem_CollectScan(cf::CfGimmickItem* item) {
    for (int i = 0; i < 3; ++i) {
        if (item->field_84[i] != 0 && (item->field_74 & (1 << i))) {
            CItem_consumeFamilyCnt(item->field_84[i], 1);
        }
    }

    if (item->field_8A != 0) {
        CItem_thunkAllocRecord(item->field_8A, 1);
    }

    if (item->field_9C == 3) {
        item->field_9E = 5;
    } else if (item->field_9C == 2) {
        item->field_9E = 5;
    } else {
        item->field_9E = 4;
    }

    if (item->field_64 != 0) {
        CfGimmick_TriggerSound2CC8(item->field_64, 1);
    }
}

void GimItem_PlaceDispatch(cf::CfGimmickItem* item) {
    if ((item->field_66 & 1) != 0 ||
        jumptable_eu_80535830[item->mCollider.kind](
            &item->mCollider, &gGimmickAnchorPoint, &item->field_04) == 0) {
        item->field_9E = 0;
    }
}

void GimItem_Noop() {}

// ----- typified retail data (replaces copy_data_sections) -----
// .rodata: the RTTI class name "cf::CfGimmickItem" is compiler-emitted first.
// .rodata BDAT column-name pool: the ctor passes plain string literals
// ("rectype" .. "quest_Min"); MWCC pools them in first-use order, which
// reproduces the retail layout byte-exactly. A prior revision kept
// these bytes as a static pad + extern lbl_eu_805087AC refs; naming the pad
// reschedules the ctor (92.1% -> 21.4%, verified), and the label has no rule
// entry (frozen), so the honest original shape -- literals pooled by MWCC
// -- is used and the synthetic row dissolves (no references remain).
// MWCC does not pad section tails and named objects sort before the literal
// pool, so retail's three trailing zero bytes ride inside the last pooled
// literal ("quest_Min" + three explicit NULs; strcmp semantics identical).
// .data PTMF state table: 6 x (this-delta 0, -1 marker, func addr).
// Func slots are zero in-file (linker fills them); -1 words are immediates.
__declspec(section ".data") __attribute__((used, aligned(4)))
char lbl_eu_80535A50[0x48] = {
    0x00,0x00,0x00,0x00, 0xFF,0xFF,0xFF,0xFF, 0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00, 0xFF,0xFF,0xFF,0xFF, 0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00, 0xFF,0xFF,0xFF,0xFF, 0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00, 0xFF,0xFF,0xFF,0xFF, 0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00, 0xFF,0xFF,0xFF,0xFF, 0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00, 0xFF,0xFF,0xFF,0xFF, 0x00,0x00,0x00,0x00,
};
// .sdata2 float pool as four named non-const scalars (header declares them
// extern f32, so const would collide with 10563). Non-const cannot fold and
// __declspec(section) pins them to .sdata2; MWCC keeps the two 0.0f slots
// separate and codegen is unchanged (ctor stays 92.1%). Landed this wave;
// the struct + macro it replaces is gone.
#pragma section data_type ".sdata2" ".sdata2"
extern __declspec(section ".sdata2") f32 lbl_eu_80668448 = 0.0f;
extern __declspec(section ".sdata2") f32 lbl_eu_8066844C = 5.0f;
#pragma section data_type ".data" ".data"
// ----- end typified retail data -----
