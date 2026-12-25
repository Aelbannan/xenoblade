// Auto-scaffolded catalog TU for kyoshin/CEquipItemBox
// Replace stubs with high-level C/C++ during decomp.

#include <stdio.h>
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/CEquipItemBox.hpp"
#include "kyoshin/CItemBoxLine.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/CBaseCur.hpp"
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include <nw4r/math/math_types.h>
#include "nw4r/lyt/lyt_pane.h"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// --- referenced retail symbols (C linkage: plain symbol names) ---
// KEEP (blockers-A 2026-10-23): BdatGetU16Direct is declared int here
// (retail getEIBProgress defers narrowing, no clrlwi after the call); the
// canonical u16 form lives in kyoshin/code_80135FDC_Bdat.hpp.


// varargs name formatter (MWCC keeps the unmangled library name).
// SysWin name probe + pane-position reader (updateEIBCursorPos tail).

// Initialise a full item grid: clear every cell and reset the header fields.
CEquipItemGrid::CEquipItemGrid() {
    count = 0;
    cat = 0;
    mPageCount = 0;
    idx = 0;
    mPcId = 0;
    // Repopulate every cell from a cleared local (round-trips through copy).
    u32 i = 0;
    do {
        mItems[(u16)i] = CEquipItemData();
        i++;
    } while (i < 0x400);
}

CEquipItemGrid::~CEquipItemGrid() {}

// Rebuild the equip grid for a page: clear all 0x400 cells (per-cell byte 6),
// then walk the page's items and populate the cells with their slot state.
// Category 3 cross-references the six equipment categories; the general path
// (categories 2 and 4..8) matches item slots directly. Ends by recomputing the
// page count and dispatching sortEIBGridByPage.
void CEquipItemGrid::rebuildEIBGridPage(u8 v, u8 b, u8 hi) {
    count = 0;
    mPcId = b;
    for (u16 i = 0; i < 0x400; i++) {
        mItems[i] = CEquipItemData();
        mPageRows[i] = 6;
    }
    int total = CItemBlock_countKindSlots(v);
    u16 id = 0;
    for (; id < total; id++) {
        CItemData* obj = CItem_kindPtr(v, id);
        if (obj == NULL || obj->field_00 == 0) continue;
        CEquipItemData* cell = &mItems[count++];
        cell->id = id;
        if (v == 3) {
            // A crystal: find the equipment it is set in and who wears that.
            u32 cats[6] = {2, 4, 5, 6, 7, 8};
            for (u8 k = 0; k < 6; k++) {
                u8 slotCat = cats[k];
                u16 slotCount = CItemBlock_countKindSlots(slotCat);
                for (u16 m = 0; m < slotCount; m++) {
                    CItemData* equip = CItem_kindPtr(slotCat, m);
                    if (equip != NULL && equip->field_00 != 0) {
                        int numSlots = CItem_initItemImplInstances(equip)->getSlotNum(equip);
                        for (u8 p = 0; p < numSlots; p++) {
                            s16 gemId = CItem_initItemImplInstances(equip)->getSlotGemId(equip, p);
                            if (gemId != -1 && gemId == cell->id) {
                                cell->mEquipped = 2;
                                for (u8 q = 0; q < getPartyCount(); q++) {
                                    u8 pc = getPartyPcId(q);
                                    cf::CtrlObjectParamEntry* chara = CtrlObjectParam_GetCharEntry(pc);
                                    s16 equipCheck = 0;
                                    switch (slotCat) {
                                    case 2: equipCheck = chara->equip.items[5]; break;
                                    case 4: equipCheck = chara->equip.items[0]; break;
                                    case 5: equipCheck = chara->equip.items[1]; break;
                                    case 6: equipCheck = chara->equip.items[2]; break;
                                    case 7: equipCheck = chara->equip.items[3]; break;
                                    case 8: equipCheck = chara->equip.items[4]; break;
                                    }
                                    if (equipCheck == m) {
                                        cell->mOwnerPc = pc;
                                        cell->mEquipped = 1;
                                        // Position in the panel: the weapon's own slots, then one per armor.
                                        if (k == 0) {
                                            cell->mGemSlot = p + 1;
                                        } else {
                                            cell->mGemSlot = k + 3;
                                        }
                                        break;
                                    }
                                }
                                break;
                            }
                        }
                    }
                    if (cell->mEquipped != 0) break;
                }
                if (cell->mEquipped != 0) break;
            }
            cell->mEquipable = 1;
            // "attach" 1: weapons only, 2: armor only.
            switch (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", obj->getSkillId())) {
            case 1:
                if (hi != 2) cell->mEquipable = 0;
                break;
            case 2:
                if (hi == 2) cell->mEquipable = 0;
                break;
            }
        } else if (2 <= v && v <= 8) {
            if (b != 0) {
                BdatHeader* table = NULL;
                switch (v) {
                case 2: table = ::cf::CfBdat::spItmWpnListFileData; break;
                case 4: table = ::cf::CfBdat::spItmEquipListFileData; break;
                case 5: table = ::cf::CfBdat::spItmEquipListFileData; break;
                case 6: table = ::cf::CfBdat::spItmEquipListFileData; break;
                case 7: table = ::cf::CfBdat::spItmEquipListFileData; break;
                case 8: table = ::cf::CfBdat::spItmEquipListFileData; break;
                }
                char buf[0x20];
                if (v == 2) {
                    sprintf(buf, "equip_pc%d", b);
                } else {
                    sprintf(buf, "pc%d", b);
                }
                if (BdatGetU8Direct(table, buf, BdatGetItemId(obj->field_00 >> 20)) != 0) cell->mEquipable = 1;
                if (v == 2 && b == 0xb && (obj->field_00 >> 20) == 0x4c) cell->mEquipable = 1;
                if (v != 2) {
                    // Heavy and medium armor need their equip skill.
                    BdatHeader* armors = ::cf::CfBdat::spItmEquipListFileData;
                    u8 armType = BdatGetU8Direct(armors, "arm_type", BdatGetItemId(obj->field_00 >> 20));
                    cf::CActorParamStatusTable* status = &CtrlObjectParam_GetCharEntry(b)->mStatusTable;
                    if (armType == 3) {
                        if (!status->TestBit(0x85)) cell->mEquipable = 0;
                    } else if (armType == 2) {
                        if (!status->TestBit(0x84)) cell->mEquipable = 0;
                    }
                }
            }
            for (u8 q = 0; q < getPartyCount(); q++) {
                u8 pc = getPartyPcId(q);
                cf::CtrlObjectParamEntry* chara = CtrlObjectParam_GetCharEntry(pc);
                s16 equipCheck = 0;
                switch (v) {
                case 2: equipCheck = chara->equip.items[5]; break;
                case 4: equipCheck = chara->equip.items[0]; break;
                case 5: equipCheck = chara->equip.items[1]; break;
                case 6: equipCheck = chara->equip.items[2]; break;
                case 7: equipCheck = chara->equip.items[3]; break;
                case 8: equipCheck = chara->equip.items[4]; break;
                }
                if (equipCheck == cell->id) {
                    cell->mEquipped = 1;
                    cell->mOwnerPc = pc;
                    break;
                }
            }
        }
        cell->mKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep", obj->field_00 >> 20) == 1 ? 1 : 0;
        if (getGameFlag(FLAG_GAME_CLEAR)) cell->mKeep = 0;
    }
    // Page count = items / 30 rounded up, at least one page.
    if (cat != v) {
        float fdiv = (float)count / 30.0f;
        cat = v;
        int rows = (int)fdiv;
        float frac = fdiv - (float)rows;
        if (0.0f != frac) rows++;
        mPageCount = rows;
        if (mPageCount == 0) mPageCount = 1;
        idx = 0;
    }
    if (v == 2 || v == 3 || v == 4 || v == 5 || v == 6 || v == 7 || v == 8) {
        // Mark the slots over the category's limit and set the visible rows of
        // the last page.
        int slots = CItemBlock_countKindSlots(v);
        int cap = CItem_slotCnt(v);
        for (int k = slots - 1; k >= slots - cap; k--) {
            mItems[k].mOverLimit = 1;
        }
        int threshold = (int)(0.2f * slots);
        for (u8 j = 0;; j++) {
            int rest = threshold - (j + 1) * 6;
            if (rest < 0) {
                mPageRows[j] = rest + 6;
                break;
            }
        }
    }
    sortEIBGridByPage();
}

// Page count for the current category: min(10, ceil(count / pagesize)).
// The (f32)(int) casts produce retail's 0x4330/xoris/lfd/fsubs s32->f32
// magic idiom; the named temp 'frac' is required to get retail's register
// allocation (constant into f0, conversion chain into f1).
u8 CEquipItemGrid::countEIBPages() {
    f32 pages = (f32)(int)CItemBlock_countKindSlots(cat);
    if (pages >= 200.0f) {
        return 10;
    }
    f32 q = pages / 30.0f;
    int n = (int)q;
    f32 frac = q - (f32)n;
    if (0.0f != frac) {
        n = n + 1;
    }
    return (u8)n;
}


// Next page; the first after the last.
void CEquipItemGrid::eibGridNext() {
    idx++;
    if (idx >= mPageCount) {
        idx = 0;
    }
}

// Step this cursor index backwards; wrap to (count-1) when it goes below 0.
void CEquipItemGrid::eibGridPrev() {
    idx--;
    if (idx < 0) {
        idx = mPageCount - 1;
    }
}

// Return the stored item short for a valid this cell, or -1.
s16 CEquipItemGrid::getEIBItemId(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        u32* obj = (u32*)CItem_kindPtr(cat, item->id);
        if (obj && *obj) {
            return item->id;
        }
    }
    return -1;
}

// Return the item kind (word >> 20) for the this element, or 0.
u16 CEquipItemGrid::getEIBItemKind(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        u32* obj = (u32*)CItem_kindPtr(cat, mItems[offset].id);
        if (obj && *obj) {
            return *obj >> 20;
        }
    }
    return 0;
}

// Look up a grid element and return the item object pointer when present.
CItemData* CEquipItemGrid::getEIBItemObj(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CItemData* obj = CItem_kindPtr(cat, mItems[offset].id);
        if (obj && obj->field_00) {
            return obj;
        }
    }
    return 0;
}

// Validate the this cell selected by (cursor row * 30 + param): for the
// equippable categories (2 and 4..8) scan the item's instance list for a
// "full" slot (slot id -1 with its flag bit 0 set -> return -3); an empty
// instance list and category 3 fall back to the cell's byte-3 clamp
// (-1 when the cell holds any count, else 0).
s8 CEquipItemGrid::chkEIBEquip(u16 param) {
    u16 offset = idx * 0x1e + param;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItem_kindPtr(cat, item->id);
        if (obj != 0 && obj->field_00 != 0) {
            int cat = this->cat;
            switch (cat) {
            case 2:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8: {
                u8 count = (u8)CItem_initItemImplInstances(obj)->getSlotNum(obj);
                if (count != 0) {
                    for (u8 i = 0; i < count; i++) {
                        if ((s16)CItem_initItemImplInstances(obj)->getSlotGemId(obj, i) == -1) {
                            CItemRec* entry = CItem_initItemImplInstances(obj)->getSlotGem(obj, i);
                            if (entry != 0 && (entry->field_04 & 1) != 0) {
                                return -3;
                            }
                        }
                    }
                    return -2;
                }
                return item->mEquipped ? -1 : 0;
            }
            case 3:
                return item->mEquipped ? -1 : 0;
            }
        }
    }
    return 0;
}

// Return the this cell's byte 3 when its item object is valid, else 0.
u8 CEquipItemGrid::getEIBEquipped(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        u32* obj = (u32*)CItem_kindPtr(cat, item->id);
        if (obj && *obj) {
            return item->mEquipped;
        }
    }
    return 0;
}

// Return the this cell's byte 4 when its item object is valid, else 0.
u8 CEquipItemGrid::getEIBGemSlot(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        u32* obj = (u32*)CItem_kindPtr(cat, item->id);
        if (obj && *obj) {
            return item->mGemSlot;
        }
    }
    return 0;
}

// Return the this cell's byte 6 when its item object is valid, else 0.
u32 CEquipItemGrid::getEIBEquipable(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        u32* obj = (u32*)CItem_kindPtr(cat, item->id);
        if (obj && *obj) {
            return item->mEquipable;
        }
    }
    return 0;
}

// Return the this cell's byte 7 (mOverLimit) value, or 0 when out of range.
u32 CEquipItemGrid::getEIBOverLimit(u32 param) {
    u16 off = idx * 30 + (int)param;
    if (off < 0x400) {
        return mItems[off].mOverLimit;
    }
    return 0;
}

// Rows with entries on the page shown.
u8 CEquipItemGrid::getEIBPageRows() {
    s8 idx = this->idx;
    if (idx >= 0x400) return 0;
    return mPageRows[idx];
}

// Return the this cell's byte 2 when its item object is valid, else 0.
u8 CEquipItemGrid::getEIBOwner(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        u32* obj = (u32*)CItem_kindPtr(cat, item->id);
        if (obj && *obj) {
            return item->mOwnerPc;
        }
    }
    return 0;
}

// Format the this cell's item name into the this's name buffer (this+0x2006);
// the cat-3 path appends a per-slot count string via a second sprintf.
// Returns the buffer, or 0 when the cell is out of range / empty.
char* CEquipItemGrid::fmtEIBItemName(u32 param) {
    u16 offset = idx * 0x1e + param;
    if (offset < count) {
        CItemData* obj = CItem_kindPtr(cat, mItems[offset].id);
        if (obj != 0) {
            if (obj->field_00 != 0) {
                sprintf(&mCellName[0], "%s",
                        CItem_initItemImplInstances(obj)->getName(obj));
                if (cat == 3) {
                    // Retail re-fetches the impl accessor before the slot probe
                    // and keeps v unmasked until the count expression.
                    u32 v = CItem_initItemImplInstances(obj)->getRank(obj);
                    char* str = BdatTouchStringCell("MNU_item", "name", 0x1e - ((u8)v - 1));
                    sprintf(&mCellName[0], "%s%s", &mCellName[0], str);
                }
                return &mCellName[0];
            }
        }
    }
    return 0;
}

// Dispatch the equip-box this sort/refresh by category and page: categories
// 4..8 use the page-indexed sort chain, category 2 the flag-scan chain, and
// category 3 the name-byte chain (page 3..0xB special-cases re-sort after a
// category rebuild). -O4,s selects retail's stmw r30 prologue.
void CEquipItemGrid::sortEIBGridByPage() {
    sortEIBGridByCat(this->cat);
    u8 page = (u8)CItemBlock_getFlag120EC(this->cat);
    switch (this->cat) {
    case 2:
        sortEIBByFlags();
        switch (page) {
        case 0:
            sortEIBByNameMode(1);
            break;
        case 1:
            sortEIBFlagAsc(); sortEIBByVf30(); sortEIBByProg();
            sortEIBByNameMode(1);
            break;
        case 2:
            sortEIBFlagAsc(); sortEIBByVf30(); sortEIBByProg();
            sortEIBByAttLev(); sortEIBByNameMode(1);
            break;
        case 3:
            sortEIBFlagAsc(); sortEIBByVf30(); sortEIBByProg();
            sortEIBByGrdRate(); sortEIBByNameMode(1);
            break;
        case 4:
            sortEIBByProg(); sortEIBByVf30(); sortEIBFlagDesc();
            sortEIBByNameMode(1);
            break;
        case 5:
            sortEIBByProg(); sortEIBByVf30(); sortEIBFlagAsc();
            sortEIBByNameMode(1);
            break;
        case 6:
            sortEIBByCount();
            break;
        }
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        sortEIBByFlags();
        switch (page) {
        case 1:
            sortEIBByArmType(1); sortEIBByArmType(2); sortEIBByArmType(3);
            sortEIBFlagAsc(); sortEIBByVf30(); sortEIBByArmPhy();
            break;
        case 2:
            sortEIBByArmType(1); sortEIBByArmType(2); sortEIBByArmType(3);
            sortEIBFlagAsc(); sortEIBByVf30(); sortEIBByArmEth();
            break;
        case 3:
            sortEIBFlagAsc(); sortEIBByVf30(); sortEIBByArmPhy();
            sortEIBByArmType(3); sortEIBByArmType(2); sortEIBByArmType(1);
            break;
        case 4:
            sortEIBFlagAsc(); sortEIBByVf30(); sortEIBByArmPhy();
            sortEIBByArmType(3); sortEIBByArmType(1); sortEIBByArmType(2);
            break;
        case 5:
            sortEIBFlagAsc(); sortEIBByVf30(); sortEIBByArmPhy();
            sortEIBByArmType(2); sortEIBByArmType(1); sortEIBByArmType(3);
            break;
        case 6:
            sortEIBByArmType(1); sortEIBByArmType(2); sortEIBByArmType(3);
            sortEIBByArmPhy(); sortEIBFlagAsc(); sortEIBByVf30();
            sortEIBByEvaRate();
            break;
        case 7:
            sortEIBByArmType(1); sortEIBByArmType(2); sortEIBByArmType(3);
            sortEIBByArmPhy(); sortEIBByVf30(); sortEIBFlagDesc();
            break;
        case 8:
            sortEIBByArmType(1); sortEIBByArmType(2); sortEIBByArmType(3);
            sortEIBByArmPhy(); sortEIBByVf30(); sortEIBFlagAsc();
            break;
        case 9:
            sortEIBByCount();
            break;
        }
        break;
    case 3:
        switch (page) {
        case 0:
            sortEIBByFlags();
            break;
        case 1:
            sortEIBByVf90(); sortEIBGridByCat(cat); sortEIBByVf08();
            break;
        case 2:
            sortEIBGridByCat(cat); sortEIBByVf90(); sortEIBByVf08();
            sortEIBBySkillAttach(2); sortEIBBySkillAttach(0); sortEIBBySkillAttach(1);
            break;
        case 3:
            sortEIBGridByCat(cat); sortEIBByVf90(); sortEIBByVf08();
            sortEIBBySkillAttach(1); sortEIBBySkillAttach(0); sortEIBBySkillAttach(2);
            break;
        case 4:
            sortEIBGridByCat(cat); sortEIBByVf90(); sortEIBByVf08();
            sortEIBBySkillAttach(2); sortEIBBySkillAttach(1); sortEIBBySkillAttach(0);
            break;
        case 5:
            sortEIBBySkillAttach(2); sortEIBBySkillAttach(1); sortEIBBySkillAttach(0);
            sortEIBByVf90(); sortEIBByVf08(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(1);
            break;
        case 6:
            sortEIBBySkillAttach(2); sortEIBBySkillAttach(1); sortEIBBySkillAttach(0);
            sortEIBByVf90(); sortEIBByVf08(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(2);
            break;
        case 7:
            sortEIBBySkillAttach(2); sortEIBBySkillAttach(1); sortEIBBySkillAttach(0);
            sortEIBByVf90(); sortEIBByVf08(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(3);
            break;
        case 8:
            sortEIBBySkillAttach(2); sortEIBBySkillAttach(1); sortEIBBySkillAttach(0);
            sortEIBByVf90(); sortEIBByVf08(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(4);
            break;
        case 9:
            sortEIBBySkillAttach(2); sortEIBBySkillAttach(1); sortEIBBySkillAttach(0);
            sortEIBByVf90(); sortEIBByVf08(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(5);
            break;
        case 10:
            sortEIBBySkillAttach(2); sortEIBBySkillAttach(1); sortEIBBySkillAttach(0);
            sortEIBByVf90(); sortEIBByVf08(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(6);
            break;
        case 11:
            sortEIBByCount();
            break;
        }
        break;
    }
}

// name-guess: exchange two grid cells. Inlined into every sort below; retail keeps no copy,
// but the three temporaries stand in inline order in each frame and the copy constructor is
// emitted here, ahead of calcEIBCountKey.
static void swapEIBCells(CEquipItemData& a, CEquipItemData& b) {
    CEquipItemData tmp(a);
    a = CEquipItemData(b);
    b = CEquipItemData(tmp);
}

// name-guess: price factor of a crystal's rank. Inline: the table stands once in the
// file, at this place in .rodata, for all its uses.
inline float getCrystalRankRate(u8 rank) {
    float rates[7] = {0.0f, 1.0f, 1.2f, 1.5f, 1.8f, 2.0f, 2.5f};
    return rates[rank];
}

// Per-item display-count key: category band selects the computation -
// cat 3 scales the bdat count by the rank multiplier, cat 9 accumulates a
// quarter of each socketed gem's scaled count, equipment (2..8) multiplies
// by 1.0 + 0.2 per gem slot, anything else takes the raw count. Result *10.
u32 CEquipItemGrid::calcEIBCountKey(CItemData* item) {
    u16 kind = item->getId();
    u16 type = item->getKind();
    u16 key = BdatGetItemId(kind);
    u32 result = 0;

    if (type == 3) {
        key = item->getSkillId();
        u8 rank = item->getRank();
        u32 price = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "money", key);
        float rate = getCrystalRankRate(rank);
        result = price * rate;
    } else if (type == 9) {
        u8 rank = item->getRank();
        for (u8 i = 0; i < 4; i++) {
            u16 skill = CItem_initItemImplInstances(item)->getSlotSkillId(item, i);
            if (skill != 0) {
                u16 price = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "money", skill);
                float rate = getCrystalRankRate(rank);
                result += 0.25f * (price * rate);
            }
        }
    } else if (2 <= type && type <= 8) {
        result = BdatGetU16Direct(LookupItemTypeTable(kind), "money", key);
        float scale = 1.0f;
        u8 count = CItem_initItemImplInstances(item)->getSlotNum(item);
        while (count-- != 0) scale += 0.2f;
        result *= scale;
    } else {
        result = BdatGetU16Direct(LookupItemTypeTable(kind), "money", key);
    }
    return result * 10;
}

// name-guess: CEquipItemGrid::getEIBJewelKey
// Dead-stripped from retail (no .text): its two bdat column names "rankType"
// and "jwl_slot" survive in the unit's string pool between calcEIBCountKey's
// "money" and sortEIBBySkillCategory's "category". Sort key over the item's rank type
// and its gem-slot count.
u32 CEquipItemGrid::getEIBJewelKey(CItemData* item) {
    u32 word = item->field_00;
    u8 rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", word >> 20);
    u8 slots = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "jwl_slot", BdatGetItemId(word >> 20));
    return rank * 10 + slots;
}

// Category-dispatching bubble sort over the this entries (the shared first
// pass of the page sort chain): cat 3 sorts descending by the vf54 name key,
// cat 9 by slot occupancy / byte-7 clamp, everything else by the raw kind.
void CEquipItemGrid::sortEIBGridByCat(u32 cat) {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            u16 kindB;
            CItemData* objA = CItem_kindPtr(this->cat, a->id);
            CItemData* objB = CItem_kindPtr(this->cat, b->id);
            if (cat == 3) {
                // Descending vf54 name-key sort.
                u16 keyB = CItem_initItemImplInstances(objB)->getSkillId(objB);
                u16 keyA = CItem_initItemImplInstances(objA)->getSkillId(objA);
                if (keyA > keyB) {
                    swapEIBCells(*a, *b);
                    swapped = 1;
                }
            } else if (cat == 9) {
                // Gems: skill gems (unless vf80 marks them) sort by kind,
                // the rest by the rank bits of byte 7.
                u32 kA = objA->IsKind9State2();
                u32 kB = objB->IsKind9State2();
                if ((u16)CItem_initItemImplInstances(objA)->isCylinder(objA) != 0) {
                    kA = 0;
                }
                if ((u16)CItem_initItemImplInstances(objB)->isCylinder(objB) != 0) {
                    kB = 0;
                }
                if (kA != 0 || kB != 0) {
                    if (kA > kB) {
                        swapEIBCells(*a, *b);
                        swapped = 1;
                    }
                } else if ((u32)((objA->field_07 >> 2) & 0x3F) > (u32)((objB->field_07 >> 2) & 0x3F)) {
                    swapEIBCells(*a, *b);
                    swapped = 1;
                }
            } else {
                // Default: ascending item id.
                kindB = objB->field_00 >> 20;
                int idA = BdatGetItemId(objA->field_00 >> 20);
                if (idA > BdatGetItemId(kindB)) {
                    swapEIBCells(*a, *b);
                    swapped = 1;
                }
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort the this entries ascending by the item record's +4 flag
// halfword (sort key). Sibling of sortEIBByEvaRate's name-byte sort.
void CEquipItemGrid::sortEIBByFlags() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            if (objA->mHalf04 > objB->mHalf04) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort the this entries ascending by calcEIBCountKey's per-item key
// (unsigned compare). Same 5-copy chained swap as sortEIBByFlags.
void CEquipItemGrid::sortEIBByCount() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            if (calcEIBCountKey(objA) < calcEIBCountKey(objB)) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort the this entries ascending by the item impl's slot-0x08 key
// (u16 compare). Same 3-temp chained copy swap as sortEIBByFlags.
void CEquipItemGrid::sortEIBByVf08() {
    CItemData* objB;  // born early so its web claims a high saved register (retail r29)
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            objB = CItem_kindPtr(cat, b->id);
            u16 keyB = objB->getRank();
            if (objA->getRank() < keyB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort so items whose skill (vf54) has BTL_skilllist "category" ==
// param move to the front (ascending equality flag).
void CEquipItemGrid::sortEIBBySkillCategory(int param) {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            u16 keyA = CItem_initItemImplInstances(objA)->getSkillId(objA);
            u16 keyB = CItem_initItemImplInstances(objB)->getSkillId(objB);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", keyA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", keyB);
            u32 eqA = (valA == param);
            u32 eqB = (valB == param);
            if (eqA < eqB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort so items whose skill (vf54) has BTL_skilllist "attach" ==
// param move to the front (ascending equality flag).
void CEquipItemGrid::sortEIBBySkillAttach(int param) {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            u16 keyA = CItem_initItemImplInstances(objA)->getSkillId(objA);
            u16 keyB = CItem_initItemImplInstances(objB)->getSkillId(objB);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", keyA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", keyB);
            u32 eqA = (valA == param);
            u32 eqB = (valB == param);
            if (eqA < eqB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort the this entries by getEIBProgress's scaled item-progress key
// (double compare, swap when the left key is smaller so higher-progress
// entries bubble to the front). Same 3-temp chained copy swap.
void CEquipItemGrid::sortEIBByProg() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            double keyA = getEIBProgress(objA);
            double keyB = getEIBProgress(objB);
            if (keyA < keyB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort the this entries ascending by the item impl's slot-0x30 key
// (u16 compare applied at the compare site). Same 3-temp chained copy swap.
void CEquipItemGrid::sortEIBByVf30() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        CItemData* objB;  // born early so its web claims a high saved register (retail r29)
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            objB = CItem_kindPtr(cat, b->id);
            u16 keyB = CItem_initItemImplInstances(objB)->getSlotNum(objB);
            u16 keyA = CItem_initItemImplInstances(objA)->getSlotNum(objA);
            if (keyA < keyB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort the this entries by hasEIBSlotFlag's flag-scan key (unsigned
// compare, swap when the left key is smaller so flag-set entries bubble to
// the front). Same 3-temp chained copy swap as sortEIBByFlags.
void CEquipItemGrid::sortEIBFlagAsc() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            u32 keyA = hasEIBSlotFlag(objA);
            u32 keyB = hasEIBSlotFlag(objB);
            if (keyA < keyB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Destructor clone: free object memory when this is non-null and delete flag set.

// Bubble-sort the this entries by hasEIBSlotFlag's flag-scan key (unsigned
// compare, swap when the left key is larger; descending sibling of
// sortEIBFlagAsc). Same 3-temp chained copy swap.
void CEquipItemGrid::sortEIBFlagDesc() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            u32 keyA = hasEIBSlotFlag(objA);
            u32 keyB = hasEIBSlotFlag(objB);
            if (keyA > keyB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Dual-mode bubble sort over the this entries keyed by getEIBNameKey's
// name-table key. mode 0: ascending u8-key sort; other: move entries whose
// key equals the this's mPcId byte toward the front (one swap per pass).
void CEquipItemGrid::sortEIBByNameMode(u32 mode) {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            u8 keyA = getEIBNameKey(objA);
            u8 keyB = getEIBNameKey(objB);
            if (mode != 0) {
                u8 g = mPcId;
                if ((keyA == g) < (keyB == g)) {
                    swapEIBCells(*a, *b);
                    swapped = 1;
                }
            } else {
                if (keyA > keyB) {
                    swapEIBCells(*a, *b);
                    swapped = 1;
                }
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort descending by the weapon's ITM_wpnlist "att_lev".
void CEquipItemGrid::sortEIBByAttLev() {
    BdatHeader* wpn;
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levA = BdatGetU8Direct(wpn, "att_lev", BdatGetItemId(objA->field_00 >> 20));
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levB = BdatGetU8Direct(wpn, "att_lev", BdatGetItemId(objB->field_00 >> 20));
            if (levA < levB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort descending by the weapon's ITM_wpnlist "grd_rate".
void CEquipItemGrid::sortEIBByGrdRate() {
    BdatHeader* wpn;
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levA = BdatGetU8Direct(wpn, "grd_rate", BdatGetItemId(objA->field_00 >> 20));
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levB = BdatGetU8Direct(wpn, "grd_rate", BdatGetItemId(objB->field_00 >> 20));
            if (levA < levB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort descending by the armour's ITM_equiplist "arm_phy".
void CEquipItemGrid::sortEIBByArmPhy() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            u16 kindA = BdatGetItemId(objA->field_00 >> 20);
            u16 kindB = BdatGetItemId(objB->field_00 >> 20);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_phy", kindA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_phy", kindB);
            if (valA < valB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort descending by the armour's ITM_equiplist "arm_eth".
void CEquipItemGrid::sortEIBByArmEth() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            u16 kindA = BdatGetItemId(objA->field_00 >> 20);
            u16 kindB = BdatGetItemId(objB->field_00 >> 20);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_eth", kindA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_eth", kindB);
            if (valA < valB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort so armour whose ITM_equiplist "arm_type" == key moves to the
// front (ascending equality flag).
void CEquipItemGrid::sortEIBByArmType(int key) {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            u16 kindA = BdatGetItemId(objA->field_00 >> 20);
            u16 kindB = BdatGetItemId(objB->field_00 >> 20);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", kindA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", kindB);
            u32 eqA = (valA == key);
            u32 eqB = (valB == key);
            if (eqA < eqB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort ascending by the armour's ITM_equiplist "eva_rate".
void CEquipItemGrid::sortEIBByEvaRate() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            u16 kindA = BdatGetItemId(objA->field_00 >> 20);
            u16 kindB = BdatGetItemId(objB->field_00 >> 20);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "eva_rate", kindA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "eva_rate", kindB);
            if (valA > valB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort the this entries ascending by the item impl's slot-0x90 key
// (u8 compare applied at the compare site). Same 3-temp chained copy swap.
void CEquipItemGrid::sortEIBByVf90() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        CItemData* objA;  // born early so its web claims a high saved register (retail r29)
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            objA = CItem_kindPtr(cat, a->id);
            CItemData* objB = CItem_kindPtr(cat, b->id);
            u32 keyA = CItem_initItemImplInstances(objA)->getSkillValue(objA);
            u32 keyB = CItem_initItemImplInstances(objB)->getSkillValue(objB);
            if ((u8)keyA < (u8)keyB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Scaled item-progress reader: look up the item's stored count and the row's
// flag word; when bit 4 is set, rescale the count by the drop-rate table and
// Scaled item-progress reader: look up the item's stored count and the row's
// flag word; when bit 4 is set, rescale the count by the drop-rate table and
// clamp the result at 999. All FP math is single precision: the (f32) casts
// make MWCC emit its own 0x4330/lfd/fsubs s32->f32 magic.
double CEquipItemGrid::getEIBProgress(CItemData* item) {
    u32 word = item->field_00;
    BdatHeader* g = ::cf::CfBdat::spItmWpnListFileData;
    u16 kind = BdatGetItemId(word >> 20);
    u16 result = BdatGetU16Direct(g, "dmg_hi", kind);
    u8 v2 = BdatGetU8Direct(g, "flag", kind);
    if (v2 & 4) {
        cf::CtrlObjectParamEntry* obj = CtrlObjectParam_GetCharEntry(1);
        u16 n = obj->getArtsDataWord();
        result = 1.5f * (f32)(int)(result * n);
        if (result >= 0x3E7) result = 0x3E7;
    }
    return (f32)result;
}

// Scan the item instance list: return 1 when any entry's flag word bit 0 is
// set, else 0. The instance accessor is re-fetched per iteration (retail
// shape); vtable slots [12]/[11] are the count and get-item methods.
u32 CEquipItemGrid::hasEIBSlotFlag(CItemData* item) {
    u16 count = CItem_initItemImplInstances(item)->getSlotNum(item);
    for (u8 i = 0; i < count; i++) {
        CItemRec* entry =
                CItem_initItemImplInstances(item)->getSlotGem(item, i);
        if (entry != 0 && (entry->field_04 & 1) != 0) {
            return 1;
        }
    }
    return 0;
}

// Name-table scan: build a 1..10 name key, look it up; the hit index is the
// result. A miss falls back to 0xB when the kind is at most 0x4C, else 0.
u8 CEquipItemGrid::getEIBNameKey(CItemData* item) {
    u32 word = item->field_00;
    BdatHeader* v = ::cf::CfBdat::spItmWpnListFileData;
    u16 kind = BdatGetItemId(word >> 20);
    for (u8 i = 1; i <= 10; i++) {
        char buf[0x28];
        sprintf(buf, "equip_pc%d", i);
        if (BdatGetU8Direct(v, (const char*)buf, kind)) {
            return i;
        }
    }
    // Miss fallback: MWCC lowers the equality test as a subi/subic/subfe
    // carry chain masked with 0xB.
    return (kind == 0x4C) ? 0xB : 0;
}

CEIBCur::CEIBCur(nw4r::lyt::ArcResourceAccessor* arcResAcc)
    : mArcResAcc(arcResAcc), mpLayout(0), mpAnimTrans0(0), mpAnimTrans1(0), mActive(0), mVisible(0) {}

// Empty destructor (retail __dt__7CEIBCurFv); auto-inlined into the
// CEquipItemBox dtor, kept out of line for the ctor's DESTROYMEMBER action.
CEIBCur::~CEIBCur() {}

// setupEIBCur (us-80287e18): layout-cursor setup. Retail calls (relocs now
// resolved -- the old comment's "MetroTRK/undecompiled-TU" blocker is stale):
//   1. buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs07.brlyt")
//   2. bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "..._roop.brlan")
//   3. bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "..._on.brlan")
//   4. virtual slot 36 (vtable offset 0x24) on mpLayout
//   5. cur->Idle()
void CEIBCur::initLayout() {
    buildLayout(&mpLayout,
                  mArcResAcc,
                  "mf00_reg00_curs07.brlyt");
    bindLayoutAnimTransform(mpLayout,
                  &mpAnimTrans0,
                  mArcResAcc,
                  "mf00_reg00_curs07_roop.brlan");
    bindLayoutAnimTransform(mpLayout,
                  &mpAnimTrans1,
                  mArcResAcc,
                  "mf00_reg00_curs07_on.brlan");
    (mpLayout)->UnbindAllAnimation();
    Idle();
}

// Per-frame cursor update: play the entry animation (mpAnimTrans0) when idle,
// advance the page-cursor state when active, then animate the layout.
void CEIBCur::Update() {
    if (mpLayout == nullptr) return;
    switch (mVisible) {
    case 0:
        advanceAnimTransform(mpAnimTrans0, 1.0f);
        break;
    case 1:
        StepAnim();
        break;
    }
    (mpLayout)->Animate(0);
}

void CEIBCur::Draw(nw4r::lyt::DrawInfo* drawInfo) {
    nw4r::lyt::Layout* layout = mpLayout;
    if (layout == nullptr) return;
    if (mActive == 0) return;
    drawLayout(layout, drawInfo, 0, 1);
}

// Reset a cursor object: stop it, clear its animation transforms, and release
// the bound layout if one is present.
// delete layout (not ~Layout()): the retail passes the deleting flag 1 to the
// virtual dtor; the delete's own null-check is the retail's dead second beq
// (beq skip-all from the guard, beq mpLayout-zero block from the delete).
void CEIBCur::Reset() {
    nw4r::lyt::Layout* layout = mpLayout;
    mActive = 0;
    mpAnimTrans0 = 0;
    mpAnimTrans1 = 0;
    if (layout != 0) {
        delete layout;
        mpLayout = 0;
    }
}

// Retail compiled getEIBOwner/80285B24/80285B70 as separate functions; keep
// them out-of-line so callers reproduce the retail `bl` (sibling-TU pattern).
void CEIBCur::StepAnim() {
    // Advance the layout's animation; when the animation finishes, hide the
    // cursor and update the page state.
    if (advanceAnimTransform(mpAnimTrans1, 1.0f) != 0) {
        mVisible = 0;
        Idle();
    }
}

// Deactivate the cursor layout: unbind the second animation transform, bind
// the entry transform with playback enabled, reset its frame to 0 and step
// the layout animation.
void CEIBCur::Idle() {
    (mpLayout)->UnbindAnimation(mpAnimTrans1);
    (mpLayout)->BindAnimation(mpAnimTrans0);
    (mpLayout)->SetAnimationEnable(mpAnimTrans0, true);
    (mpAnimTrans0)->SetFrame(0.0f);
    (mpLayout)->Animate(0);
}


CEIBPageCur::CEIBPageCur(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CEIBCur(arcResAcc) {}

// Destructor clone: free object memory when this is non-null and delete flag set.
// sites (mode -1) and would be elided entirely -- the retail keeps the `bl`.
CEIBPageCur::~CEIBPageCur() {}

// Bind the cursor's layout and entry animation (buildLayout/F08), position
// the two named panes at their .sdata2 offsets, unbind all layout animations,
// then hand the cursor to the deactivation helper (idleEIBCur).
void CEIBPageCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs09.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs09_roop.brlan");

    nw4r::math::VEC3 vec1(368.0f, -17.0f, 0.0f);
    nw4r::lyt::Pane* pane1 =
        (mpLayout)->GetRootPane()->FindPaneByName("pic_pgarw_r", true);
    pane1->SetTranslate(vec1);

    nw4r::math::VEC3 vec2(129.0f, -17.0f, 0.0f);
    nw4r::lyt::Pane* pane2 =
        (mpLayout)->GetRootPane()->FindPaneByName("pic_pgarw_l", true);
    pane2->SetTranslate(vec2);

    (mpLayout)->UnbindAllAnimation();
    Idle();
}

// Construct every embedded sub-object in retail order: vtable, the two
// memory regions, the zeroed handle/layout/state fields, the three cursors,
// sort menu and both system windows. The member CSortMenu is re-assigned from
// a temporary, as are both
// system windows (via InfoCfCopySysWin). The grid is initialized in place and
// then overwritten with a fresh stack grid via a whole-struct assignment;
// finally seven CItemBlock_setFlag120EC preload calls run.
CEquipItemBox::CEquipItemBox()
    : mArcFile(0), mIconFile(0), mMesBdatFile(0), mArcResAcc(0), mIconArcResAcc(0), mpLayout(0), mAnimIn(0),
      mOpen(0), mState(EIB_STATE_IDLE), mReady(0), mIdle(1), mCellCur(0), mPageCur(0), mSelectCur(0), mSysWin1(0),
      mSysWin2(0), mCursorCol(0), mCursorRow(0), unk_1f6(0), unk_1fa(0), mEquipTarget(0), mEquipChanged(0), mpItemBoxInfo(0),
      mTabCount(0), mTabIndex(0), mSysWinChoice(0), mInSlotSelect(0), mSlotRow(0), mSlotCol(0), unk_378(0), mSortCursor(0),
      mSortTop(0), mDrawCursor(1), mIsEquipKept(0), mFocusItem(0) {
    memset(mTabCategories, 0, 6);
    mSortMenu = CSortMenu();
    {
        CSysWin temp(2);
        mSysWin1 = temp;
    }
    {
        CSysWin temp(0);
        mSysWin2 = temp;
    }
    ItemBlockSetDefaultFlags();
    mGrid = CEquipItemGrid();
    equipItemBoxEquipListFilePtr = 0;
    CItemBlock_setFlag120EC(2, 0);
    CItemBlock_setFlag120EC(4, 0);
    CItemBlock_setFlag120EC(5, 0);
    CItemBlock_setFlag120EC(6, 0);
    CItemBlock_setFlag120EC(7, 0);
    CItemBlock_setFlag120EC(8, 0);
    CItemBlock_setFlag120EC(3, 0);
}

// Destroy the embedded sub-objects in reverse construction order (retail
// __dt__13CEquipItemBoxFv): syswins, sort menu, cursors, then the two memory
// regions. MWCC supplies the this-null guard, the member-dtor dispatch and
// the flags>0 operator-delete tail from the dtor shape itself.
CEquipItemBox::~CEquipItemBox() {}

// Load the three equip-box bind files (two CDeviceFile reads + one common
// archive read) into the file-handle slots, initialise the sort menu at +0x8C,
// then dispatch the layout-build virtual on both embedded system windows.
void CEquipItemBox::loadEIBFiles() {
    mArcFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                           "menu/jp/EquipItemBox.arc",
                                           this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mArcFile);
    mIconFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                           "menu/jp/tpl/ItemIcon.arc",
                                           this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mIconFile);
    mMesBdatFile = CDeviceFile::readCommonArchiveFile(KyoshinHeap::getMenuBdatBuffer(),
                                                        "common/jp/bdat_menu_mes.bin",
                                                        this, 0, 0);
    mSortMenu.Init();
    mSysWin1.loadSystemArc();
    mSysWin2.loadSystemArc();
}

// Per-frame update of the equip box: dispatch the entry-state machine by
// mState, animate the layout, then step all embedded cursors and windows.
void CEquipItemBox::updateEIBBox() {
    if (mOpen != 0 && mState != EIB_STATE_IDLE) {
        switch (mState) {
        case EIB_STATE_ENTRY:
            eibPlayEntry();
            break;
        case EIB_STATE_CLOSING:
            eibCloseAnim();
            break;
        case EIB_STATE_CONFIRM:
            eibSysWin1Done();
            break;
        case EIB_STATE_WAIT_SYSWIN1:
            if (mSysWin1.isActive() != 0) {
                mState = EIB_STATE_ACTIVE;
            }
            break;
        }
        mpLayout->Animate(0);
        mCellCur.Update();
        mPageCur.Update();
        mSelectCur.Update();
        mSortMenu.Move();
        mSysWin1.dispatchPhase();
        mSysWin2.dispatchPhase();
    }
}

// Draw the equip box: layout + sort menu first, then the page cursor (when
// the grid spans more than one page), both system windows, and the selection
// cursor when every window is idle.
void CEquipItemBox::drawEIBBox(nw4r::lyt::DrawInfo* drawInfo) {
    if (mOpen == 0) return;
    if (mState == EIB_STATE_IDLE) return;
    drawLayout(mpLayout, drawInfo, 0, 1);
    mSortMenu.Draw(drawInfo);
    u8 v = mGrid.mPageCount;
    u8 x = (v != 0) ? v : 1;
    if (x > 1) {
        mPageCur.Draw(drawInfo);
    }
    mSysWin1.drawLayout(drawInfo);
    if (mDrawCursor != 0 && mSysWin2.isOpened() == 0) {
        mCellCur.Draw(drawInfo);
    }
    if (mSysWin2.isOpened() == 0) {
        if (mSortMenu.IsOpen() != 0 ||
            mSysWin1.isOpened() != 0 ||
            mInSlotSelect != 0) {
            mSelectCur.DrawLayout(drawInfo);
        }
    }
    mSysWin2.drawLayout(drawInfo);
}


// Close/release the equip-item box: unload bdat, free the three file handles,
// delete the layout object, release the arc accessors and both memory regions,
// then tear down the embedded cursors, sort menu and both system windows.
void CEquipItemBox::closeEIBBox() {
    CBdat::clearEntry(5);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    closeFileHandle(&mMesBdatFile);
    mOpen = 0;
    if (mpLayout) {
        delete mpLayout;
        mpLayout = 0;
    }
    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mIconArcResAcc);
    mMemRegion.deleteRegion();
    mIconMemRegion.deleteRegion();
    mCellCur.Reset();
    mPageCur.Reset();
    mSelectCur.cleanup();
    mSortMenu.Term();
    mSysWin1.termLayout();
    mSysWin2.termLayout();
}

// Check the sort menu and both system windows are ready; return mReady.
int CEquipItemBox::eibWindowsReady() {
    if (mSortMenu.IsReady() == 0) return 0;
    if (mSysWin1.isReady() == 0) return 0;
    // Inverted form: retail's last check falls through to the mReady return
    // and branches to the li 0 block (beq -> li0; fall -> lbz).
    if (mSysWin2.isReady() != 0) return mReady;
    return 0;
}

int CEquipItemBox::getEIBOpenFlag() { return mOpen; }


int CEquipItemBox::isEIBIdle() { return mIdle; }

// Return whether the equip box may be interacted with: a busy system window,
// an open cursor animation, or an active name pane all block further input.
int CEquipItemBox::eibInputBlocked() {
    if (mSysWin1.isOpened() != 0) return 1;
    if (mInSlotSelect != 0) return 1;
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    if (pane != 0 && pane->IsVisible() != 0) return 1;
    return mSortMenu.IsOpen();
}

int CEquipItemBox::eibMenuBusy() {
    if (mSysWin1.isOpened() != 0) {
        return 1;
    }
    return mSortMenu.IsOpen();
}

int CEquipItemBox::isEIBInSlotSelect() { return mInSlotSelect; }

// Returns 1 when the first system window is active, otherwise queries the
// sort menu window's state.
int CEquipItemBox::eibSysWinBusy() {
    if (mSysWin1.isOpened() != 0) {
        return 1;
    }
    return mSysWin2.isOpened();
}

// Initialise the equip item box state (idempotent via mState guard).
void CEquipItemBox::openEIBBox() {
    if (mState != EIB_STATE_IDLE) return;
    mState = EIB_STATE_ENTRY;
    mIdle = 0;
    mEquipChanged = 0;
    fillEIBSortMenu();
    mOpen = 1;
    playUISound(0x6d);
}

// Close the box when the entry animation (mState == 2) has finished: reset
// the state bytes, hide the name pane and stop the sort-menu sound effects.
void CEquipItemBox::finishEIBEntry() {
    if (mState != EIB_STATE_ACTIVE) return;
    if (mSortMenu.IsOpen() != 0) return;
    mState = EIB_STATE_CLOSING;
    mIdle = 0;
    mCellCur.mActive = 0;
    mPageCur.mActive = 0;
    playUISound(0x6);
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    if (pane != 0) {
        pane->SetVisible(false);
        unk_378 = 0;
    }
}

void CEquipItemBox::eibNavLeft() {
    if (mSysWin2.isOpened() != 0) return;

    if (mSysWin1.isOpened() != 0) {
        // Syswin1 active: decrement page, wrap, rebuild cursor
        if (mSysWin1.isActive() == 0) return;
        mSysWinChoice--;
        if (mSysWinChoice < 0) mSysWinChoice = 1;
        updateEIBCursorPos();
        playUISound(1);
        return;
    }

    // Syswin1 not active: check sort menu
    if (mSortMenu.IsOpen() != 0) {
        // Sort menu busy: close it and move cursor
        if (mSortMenu.IsIdle() == 0) return;
        mSortMenu.CursorUp();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mSelectCur.setRootPaneTranslate(&pos);
    } else {
        // Sort menu idle: retail dispatches on mInSlotSelect FIRST -- no sel==-1
        // gate here; that check happens in the caller/dispatch above.
        if (mInSlotSelect != 0) {
            // Scan backward for next non-empty page. On a hit retail stores
            // pg back into mSlotCol INSIDE the loop, and the cursor lookup
            // below uses the combined index mSlotRow*4 + mSlotCol.
            CItemBoxPage* arr = mpItemBoxInfo->getPage();
            s8 pg = mSlotCol - 1;
            while (pg != mSlotCol) {
                if (pg < 0) pg = 3;
                if (arr->GetItemId((u8)(mSlotRow * 4 + pg)) != 0) {
                    mSlotCol = pg;
                    break;
                }
                pg--;
            }
            nw4r::math::VEC3 tmp = arr->GetPos((u8)(mSlotRow * 4 + mSlotCol));
            mSelectCur.setRootPaneTranslate(&tmp);
        } else {
            // Decrement mCursorRow with wrap
            CEquipItemGrid* grid = &mGrid;
            mCursorRow--;
            if (mCursorRow < -1)
                mCursorRow = grid->getEIBPageRows() - 1;
            updateEIBCursorPos();
            refreshEIBItemList();
        }
    }
    playUISound(1);
}

// Down/confirm handler: page the syswin sub-window forward, finish the sort
// menu scroll, advance the name-pane column selection, or move the row
// cursor down (wrapping at 5 with a grid-page step when it wraps).
void CEquipItemBox::eibNavDown() {
    if (mSysWin2.isOpened() != 0) return;
    if (mSysWin1.isOpened() != 0) {
        if (mSysWin1.isActive() != 0) {
            mSysWinChoice++;
            if (mSysWinChoice > 1) mSysWinChoice = 0;
            updateEIBCursorPos();
            playUISound(1);
        }
        return;
    }
    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() == 0) return;
        mSortMenu.CursorDown();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mSelectCur.setRootPaneTranslate(&pos);
    } else if (mInSlotSelect != 0) {
        // Name pane is up: scan the item list forward for the next column
        // (of 4) whose first entry is non-empty and move the cursor there.
        CItemBoxPage* arr = mpItemBoxInfo->getPage();
        s8 i = mSlotCol + 1;
        while (i != mSlotCol) {
            if (i >= 4) i = 0;
            if (arr->GetItemId((u8)(i + mSlotRow * 4)) != 0) {
                mSlotCol = i;
                break;
            }
            i++;
        }
        nw4r::math::VEC3 tmp2 = arr->GetPos((u8)(mSlotCol + mSlotRow * 4));
        mSelectCur.setRootPaneTranslate(&tmp2);
    } else {
        mCursorRow++;
        if (mCursorRow >= mGrid.getEIBPageRows()) {
            mCursorRow = -1;
        }
        updateEIBCursorPos();
        refreshEIBItemList();
    }
    playUISound(1);
}

// Up/back handler
// syswin window / sort menu scroll / name-pane columns / row cursor.
void CEquipItemBox::eibNavUp() {
    if (mSysWin2.isOpened() != 0) return;
    if (mSysWin1.isOpened() != 0) return;
    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() != 0) {
            mSortMenu.PageUp();
            nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
            mSelectCur.setRootPaneTranslate(&pos);
            playUISound(1);
        }
        return;
    }
    if (mInSlotSelect != 0) {
        // Name pane is up: scan the item list backward for the previous
        // non-empty column (of 3) and move the cursor there.
        CItemBoxPage* arr = mpItemBoxInfo->getPage();
        s8 j = mSlotRow - 1;
        while (j != mSlotRow) {
            if (j < 0) j = 2;
            if (arr->GetItemId((u8)(mSlotCol + j * 4)) != 0) {
                mSlotRow = j;
                break;
            }
            j--;
        }
        nw4r::math::VEC3 tmp2 = arr->GetPos((u8)(mSlotCol + mSlotRow * 4));
        mSelectCur.setRootPaneTranslate(&tmp2);
        playUISound(1);
        return;
    }
    if (mCursorRow == -1) {
        if (mTabCount > 1) {
            eibSortPagePrev();
            updateEIBCursorPos();
        }
        return;
    }
    if (mCursorCol == 0) {
        mCursorCol = 4;
        eibPagePrev();
        updateEIBCursorPos();
    } else {
        mCursorCol--;
        if (mCursorCol < 0) mCursorCol = 4;
        updateEIBCursorPos();
        refreshEIBItemList();
    }
    playUISound(1);
}

// Equip-box button dispatch (down/confirm handler): while both system windows
// are idle, either finish the sort-menu scroll (move the selection cursor to
// the menu state and play the confirm sound), page forward through the item
// list when the name pane is up, step the sort-menu page when mCursorRow is -1,
// or advance the row/column selection and refresh the list.
void CEquipItemBox::eibNavRight() {
    if (mSysWin2.isOpened() != 0) return;
    if (mSysWin1.isOpened() != 0) return;
    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() == 0) return;
        mSortMenu.PageDown();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mSelectCur.setRootPaneTranslate(&pos);
        playUISound(1);
        return;
    }
    if (mInSlotSelect != 0) {
        // Name pane is up: scan the item list forward for the next non-empty
        // page (wrapping at 3 pages) and move the selection cursor to it.
        CItemBoxPage* arr = mpItemBoxInfo->getPage();
        s8 i = mSlotRow + 1;
        while (i != mSlotRow) {
            if (i >= 3) i = 0;
            if (arr->GetItemId((u8)(mSlotCol + i * 4)) != 0) {
                mSlotRow = i;
                break;
            }
            i++;
        }
        nw4r::math::VEC3 tmp2 = arr->GetPos((u8)(mSlotCol + mSlotRow * 4));
        mSelectCur.setRootPaneTranslate(&tmp2);
        playUISound(1);
        return;
    }
    if (mCursorRow == -1) {
        if (mTabCount > 1) {
            eibSortPageNext();
            updateEIBCursorPos();
        }
        return;
    }
    if (mCursorCol == 4) {
        mCursorCol = 0;
        eibPageNext();
        updateEIBCursorPos();
    } else {
        mCursorCol++;
        if (mCursorCol >= 5) mCursorCol = 0;
        updateEIBCursorPos();
        refreshEIBItemList();
    }
    playUISound(1);
}

// Advance the equip-grid page cursor when the box is idle; wrap the page
// index at the grid extent and play the page-change sound for multi-page
// lists.
void CEquipItemBox::eibPageNext() {
    if (mSysWin1.isOpened() != 0) return;
    if (mSortMenu.IsOpen() != 0) return;
    CEquipItemGrid* grid = &mGrid;
    grid->eibGridNext();
    if (mCursorRow >= grid->getEIBPageRows()) {
        mCursorRow = grid->getEIBPageRows() - 1;
    }
    refreshEIBPageDisp();
    refreshEIBItemList();
    u8 c = grid->mPageCount;
    u8 v = (c != 0) ? c : 1;
    if (v != 1) {
        playUISound(0xa);
    }
}

// Step the equip-grid page cursor backward when the box is idle; wrap the
// page index at the grid extent and play the page-change sound for multi-page
// lists (backward mirror of eibPageNext).
void CEquipItemBox::eibPagePrev() {
    if (mSysWin1.isOpened() != 0) return;
    if (mSortMenu.IsOpen() != 0) return;
    CEquipItemGrid* grid = &mGrid;
    grid->eibGridPrev();
    if (mCursorRow >= grid->getEIBPageRows()) {
        mCursorRow = grid->getEIBPageRows() - 1;
    }
    refreshEIBPageDisp();
    refreshEIBItemList();
    u8 c = grid->mPageCount;
    u8 v = (c != 0) ? c : 1;
    if (v != 1) {
        playUISound(0xa);
    }
}

// Equip-box confirm: while the sort menu is busy, close the page state and
// re-open; otherwise move the sort menu to the cursor position and start its
// scroll (page 2 sound when the call came from the sub-page).
void CEquipItemBox::eibConfirmSort() {
    if (mSysWin1.isOpened() != 0) return;
    if (mInSlotSelect != 0) return;
    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() == 0) return;
        updateEIBCursorPos();
        mCellCur.mActive = 1;
        mSelectCur.SetVisible(0);
        mSortMenu.Close();
        playUISound(6);
        return;
    }
    if (mSortMenu.IsIdle() == 0) return;
    nw4r::lyt::Pane* root = mpLayout->GetRootPane();
    // Args evaluated right-to-left by MWCC: paneA's lookup runs first and its
    // result stays live across paneB's call (retail saves it to r31).
    nw4r::math::VEC3 result = ScalePaneWorldPos(
                  root->FindPaneByName("nul_sort", true),
                  root->FindPaneByName("nul_proportion", true),
                  root);
    mSortMenu.SetPos(&result);
    mSortMenu.SetSelect((u8)(mSortCursor + mSortTop));
    mCellCur.mActive = 0;
    nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
    mSelectCur.setRootPaneTranslate(&pos);
    mSelectCur.SetVisible(1);
    mSortMenu.Open();
    unk_1f6 = 0;
    playUISound(2);
}

// Equip-box sub-page handler: while the first system window is active switch
// to page 2 of the sort menu; otherwise with the second window active step it;
// with both idle either re-open the busy sort menu or hide the name pane, and
// play the confirm sound when the call had no explicit sound flag.
void CEquipItemBox::eibHandleSubPage(int param) {
    if (mState != EIB_STATE_ACTIVE) return;
    if (mSysWin1.isOpened() != 0) {
        if (mSysWin1.isActive() != 0) {
            mState = EIB_STATE_WAIT_SYSWIN1;
            mSysWin1.advancePhase3();
            mSelectCur.SetVisible(0);
            mCellCur.mActive = 1;
            mSysWinChoice = 0;
        }
        return;
    }
    if (mSysWin2.isOpened() != 0) {
        if (mSysWin2.isActive() != 0) {
            mSysWin2.advancePhase3();
        }
        return;
    }
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() == 0) return;
        updateEIBCursorPos();
        mCellCur.mActive = 1;
        mSelectCur.SetVisible(0);
        mSortMenu.Close();
    } else if (mInSlotSelect != 0) {
        mInSlotSelect = 0;
        mCellCur.mActive = 1;
        mSelectCur.SetVisible(0);
    } else if (pane->IsVisible() != 0) {
        pane->SetVisible(false);
        unk_378 = 0;
    }
    if (param == 0) {
        playUISound(6);
    }
}

// Main confirm-button handler (state 2, name pane down). Three top-level
// paths: (1) syswin1 open -> close it, optionally run useEIBSelectedItem;
// (2) sort menu open -> commit the sort selection and rebuild the page;
// (3) otherwise act on the selected grid cell: an owned cell either asks for
// confirmation (owner/slot mismatch) or is released via useEIBSelectedItem,
// a free cell is equipped on the current party member. Afterwards an
// all-slots-filled check feeds event counter 120.
void CEquipItemBox::handleEIBConfirm() {
    if (mState != EIB_STATE_ACTIVE) return;
    if (mInSlotSelect != 0) return;
    if (mSysWin1.isOpened() != 0) {
        if (mSysWin1.isActive() == 0) return;
        mState = EIB_STATE_WAIT_SYSWIN1;
        mSysWin1.advancePhase3();
        mSelectCur.SetVisible(0);
        mCellCur.mActive = 1;
        if (mSysWinChoice == 0) {
            useEIBSelectedItem();
        } else {
            return;
        }
    }
    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() == 0) return;
        CItemBlock_setFlag120EC(mTabCategories[mTabIndex], (u8)mSortMenu.GetSelect());
        mSortCursor = mSortMenu.GetCursor();
        mSortTop = mSortMenu.GetTop();
        eibHandleSubPage(1);
        mCursorCol = 0;
        if (mCursorRow > 0) {
            mCursorRow = 0;
        }
        updateEIBCursorPos();
        mGrid.idx = 0;
        rebuildEIBPage(0);
        playUISound(3);
        return;
    }
    if (mCursorRow == -1) return;
    CEquipItemGrid* grid = &mGrid;
    u8 idx = (u8)(mCursorCol + (u8)mCursorRow * 5);
    u8 owned = grid->getEIBEquipped(idx);
    if (owned != 0 && mSysWin1.isOpened() == 0) {
        u8 member = (mEquipTarget >> 8) & 0xff;
        if (getPartyPcId(member) != grid->getEIBOwner(idx)) {
            // Held by another party member: ask before moving it.
            mState = EIB_STATE_CONFIRM;
            u32 msg0 = 134;
            u32 msg1 = 135;
            u32 msg2 = 136;
            if (mTabCategories[mTabIndex] == 3) {
                if (owned == 1) {
                    msg0 = 139;
                } else if (owned == 2) {
                    msg0 = 140;
                }
                msg1 = 141;
                msg2 = 142;
            }
            char* text0 = BdatTouchStringCell("MNU_item", "name", msg0);
            char* text1 = BdatTouchStringCell("MNU_item", "name", msg1);
            char* text2 = BdatTouchStringCell("MNU_item", "name", msg2);
            mSysWin1.setKindContent(text0, 0);
            mSysWin1.setTwoTextValues(text1, text2);
            mSysWin1.applyKind(0);
            mSysWin1.openPhase1();
            mCellCur.mActive = 0;
            mSysWinChoice = 0;
            return;
        }
        u32 slot = mEquipTarget & 0xf;
        if (mTabCategories[mTabIndex] == 3 && slot != grid->getEIBGemSlot(idx)) {
            // Gem set in another slot of the same member.
            mState = EIB_STATE_CONFIRM;
            char* text0 = BdatTouchStringCell("MNU_item", "name", 137);
            char* text1 = BdatTouchStringCell("MNU_item", "name", 141);
            char* text2 = BdatTouchStringCell("MNU_item", "name", 142);
            mSysWin1.setKindContent(text0, 0);
            mSysWin1.setTwoTextValues(text1, text2);
            mSysWin1.applyKind(0);
            mSysWin1.openPhase1();
            mCellCur.mActive = 0;
            mSysWinChoice = 0;
            return;
        }
        if (useEIBSelectedItem() != 0) {
            mEquipChanged = 1;
            playUISound(118);
        }
        return;
    }
    s16 itemId = grid->getEIBItemId(idx);
    u16 kind = grid->getEIBItemKind(idx);
    if (kind == 0) return;
    u16 type = BdatGetItemType(kind);
    BdatGetItemId(kind);
    u8 member = (mEquipTarget >> 8) & 0xff;
    u8 slot = mEquipTarget & 0xf;
    u8 gemSlot;
    u8 cat = (mEquipTarget >> 4) & 0xf;
    switch (slot) {
    case 1:
    case 2:
    case 3:
        cat = 2;
        break;
    case 4:
        cat = 4;
        break;
    case 5:
        cat = 5;
        break;
    case 6:
        cat = 6;
        break;
    case 7:
        cat = 7;
        break;
    case 8:
        cat = 8;
        break;
    }
    if (slot == 2) {
        gemSlot = 1;
    } else if (slot == 3) {
        gemSlot = 2;
    } else {
        gemSlot = 0;
    }
    cf::CtrlObjectParamEntry* entry =
        CtrlObjectParam_GetCharEntry(getPartyPcId(member));
    if (member < 3) {
        u32 searchTypes[3] = {0x10, 0x100000, 0x200000};
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(searchTypes[member], 0);
        if (holder.get()->mObjList.mCount >= 1) {
            cf::CfObjEnumList::sObjInfo* info =
                static_cast<cf::CfObjEnumList::sObjInfo*>(holder.get()->getEntryAt(0));
            if (info->object != 0) {
                getCfObjectPc(static_cast<cf::CfObjectMove*>(info->object));
                if (type != 3) {
                    switch (type) {
                    case 2:
                        entry->setEquipSlot5(itemId);
                        break;
                    case 4:
                        entry->setEquipSlot0(itemId);
                        break;
                    case 5:
                        entry->setEquipSlot1(itemId);
                        break;
                    case 6:
                        entry->setEquipSlot2(itemId);
                        break;
                    case 7:
                        entry->setEquipSlot3(itemId);
                        break;
                    case 8:
                        entry->setEquipSlot4(itemId);
                        break;
                    }
                    entry->syncParamFromActor();
                    playUISound(18);
                    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
                    if (pane != 0) {
                        pane->SetVisible(false);
                        unk_378 = 0;
                    }
                } else {
                    s16 pieceId = -1;
                    switch (cat) {
                    case 2:
                        pieceId = entry->equip.items[5];
                        break;
                    case 4:
                        pieceId = entry->equip.items[0];
                        break;
                    case 5:
                        pieceId = entry->equip.items[1];
                        break;
                    case 6:
                        pieceId = entry->equip.items[2];
                        break;
                    case 7:
                        pieceId = entry->equip.items[3];
                        break;
                    case 8:
                        pieceId = entry->equip.items[4];
                        break;
                    }
                    CItemData* piece = CItem_kindPtr(cat, pieceId);
                    if (piece != 0 && piece->field_00 != 0) {
                        CItem_initItemImplInstances(piece)->setSlotGemId(piece, gemSlot, itemId);
                    }
                    playUISound(20);
                    countPlayAward(119);
                }
                mEquipChanged = 1;
            }
        }
    } else {
        if (type != 3) {
            switch (type) {
            case 2:
                entry->setEquipSlot5(itemId);
                break;
            case 4:
                entry->setEquipSlot0(itemId);
                break;
            case 5:
                entry->setEquipSlot1(itemId);
                break;
            case 6:
                entry->setEquipSlot2(itemId);
                break;
            case 7:
                entry->setEquipSlot3(itemId);
                break;
            case 8:
                entry->setEquipSlot4(itemId);
                break;
            }
            entry->syncParamFromActor();
            playUISound(18);
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
            if (pane != 0) {
                pane->SetVisible(false);
                unk_378 = 0;
            }
        } else {
            s16 pieceId = -1;
            switch (cat) {
            case 2:
                pieceId = entry->equip.items[5];
                break;
            case 4:
                pieceId = entry->equip.items[0];
                break;
            case 5:
                pieceId = entry->equip.items[1];
                break;
            case 6:
                pieceId = entry->equip.items[2];
                break;
            case 7:
                pieceId = entry->equip.items[3];
                break;
            case 8:
                pieceId = entry->equip.items[4];
                break;
            }
            CItemData* piece = CItem_kindPtr(cat, pieceId);
            if (piece != 0 && piece->field_00 != 0) {
                CItem_initItemImplInstances(piece)->setSlotGemId(piece, gemSlot, itemId);
            }
            playUISound(20);
            countPlayAward(119);
        }
        mEquipChanged = 1;
    }
    if (getGameFlag(FLAG_AWARD + 120) == 0) {
        // Count the filled equipment and gem slots of the current member.
        u8 cats[6] = {2, 4, 5, 6, 7, 8};
        s16 ids[6] = {entry->equip.items[5], entry->equip.items[0], entry->equip.items[1],
                      entry->equip.items[2], entry->equip.items[3], entry->equip.items[4]};
        u8 filled = 0;
        for (u8 i = 0; i < 6; i++) {
            CItemData* item = CItem_kindPtr(cats[i], ids[i]);
            if (item == 0) break;
            u8 n = CItem_initItemImplInstances(item)->getSlotNum(item);
            for (u8 k = 0; k < n; k++) {
                if ((s16)CItem_initItemImplInstances(item)->getSlotGemId(item, k) != -1) {
                    filled++;
                } else {
                    CItemRec* rec = CItem_initItemImplInstances(item)->getSlotGem(item, k);
                    if (rec != 0 && (rec->field_04 & 1)) {
                        filled++;
                    }
                }
            }
        }
        if (filled == 8) {
            countPlayAward(120);
        }
    }
}

// Advance page-2 system-window state while it is visible and active.
void CEquipItemBox::stepEIBSysWin2() {
    if (mInSlotSelect != 0 && mSysWin2.isOpened() != 0
        && mSysWin2.isActive() != 0) {
        mSysWin2.advancePhase3();
    }
}

// Rebuild the sort-menu page list: stash the input value/count, pick the
// current page byte (cursor page when flag is set, else the value's bits 4-7),
// reset the page list, then repopulate it (page 3 alone, otherwise pages
// 2 + 4..8) and restore the page cursor for the 4..8 band.
void CEquipItemBox::eibOpenPages(u32 v, void* w, int flag) {
    mEquipTarget = v;
    mFocusItem = w;
    u32 raw;
    if (flag != 0) {
        raw = mTabCategories[mTabIndex];
    } else {
        raw = (v >> 4) & 0xF;
    }
    u8 x = (u8)raw;
    clearEIBCatList();
    if (x == 3) {
        pushEIBCatList(3);
    } else {
        pushEIBCatList(2);
        pushEIBCatList(4);
        pushEIBCatList(5);
        pushEIBCatList(6);
        pushEIBCatList(7);
        pushEIBCatList(8);
        switch (x) {
        case 4: mTabIndex = 1; break;
        case 5: mTabIndex = 2; break;
        case 6: mTabIndex = 3; break;
        case 7: mTabIndex = 4; break;
        case 8: mTabIndex = 5; break;
        }
    }
    refreshEIBSortTabs();
    rebuildEIBPage(1);
}

int CEquipItemBox::takeEIBAction() {
    u8 val = mEquipChanged;
    mEquipChanged = 0;
    return val;
}

void CEquipItemBox::setEIBBoxInfo(CItemBoxInfo* info) { mpItemBoxInfo = info; }

// Advance the equip-grid selection: map the low nibble of mEquipTarget to a window
// kind (2..8), then hand the page grid, the selected page byte, the input
// category and the kind to rebuildEIBGridPage and refresh the page list.
void CEquipItemBox::eibApplySelect(u32 param, void* item) {
    u8 arg = (param >> 8) & 0xFF;
    u8 b = (param != 0) ? getPartyPcId(arg) : 0;
    CEquipItemGrid* grid = &mGrid;
    u8 lo = mEquipTarget & 0xF;
    u8 hi = (mEquipTarget >> 4) & 0xF;
    switch (lo) {
    case 1:
    case 2:
    case 3:
        hi = 2;
        break;
    case 4: hi = 4; break;
    case 5: hi = 5; break;
    case 6: hi = 6; break;
    case 7: hi = 7; break;
    case 8: hi = 8; break;
    }
    grid->rebuildEIBGridPage(mTabCategories[mTabIndex], b, hi);
    refreshEIBPageDisp();
}

// Name-pane confirm handler (entry states 2/4): with the name pane visible,
// either page the second system window or jump the item-box selection to the
// column chosen by mSlotRow/mSlotCol; otherwise reveal the pane and pick the
// first non-empty list column (column 8 preferred when populated).
void CEquipItemBox::handleEIBNamePane() {
    if (mState != EIB_STATE_ACTIVE && mState != EIB_STATE_CONFIRM) return;
    if (mSysWin1.isOpened() != 0) return;
    if (mSortMenu.IsOpen() != 0) return;
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    if (pane == 0) return;
    // Retail dispatches the VISIBLE-pane cases immediately and defers the
    // invisible-pane handler to a tail block after them.
    if (pane->IsVisible() != 0) {
        if (mInSlotSelect != 0) {
            // Name pane up: close the sub-window or commit its selection.
            if (mSysWin2.isOpened() != 0) {
                if (mSysWin2.isActive() != 0) {
                    mSysWin2.advancePhase3();
                }
                return;
            }
            u8 idx = (u8)(mSlotCol + mSlotRow * 4);
            CItemBoxPage* list = mpItemBoxInfo->getPage();
            u16 v = list->GetItemId(idx);
            if (v == 0) return;
            char* text;
            if (list->GetKind(idx) == 3) {
                text = list->GetItemName(idx);
            } else {
                text = BdatGetPtrDirect(equipItemBoxEquipListFilePtr,
                                     "help", v);
            }
            mSysWin2.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mSysWin2.setKindContent(text, 0);
            mSysWin2.applyKind(1);
            mSysWin2.openPhase1();
            mCellCur.mActive = 0;
            return;
        }
        // List-selection refresh: pick the first non-empty column (column 8
        // wins whenever it holds any item), scale the row into a page/column
        // pair via the 0x4330 magic, move the cursor, mark state.
        if (mSysWin2.isOpened() != 0) return;
        CItemBoxPage* list =
            mpItemBoxInfo->getPage();
        if (list->SelectFirstSlot()) {
            u8 sel = list->getSelSlot();
            mInSlotSelect = 1;
            mSlotRow = sel * 0.25f;
            mSlotCol = (u8)(sel - mSlotRow * 4);
            mCellCur.mActive = 0;
            mSelectCur.SetVisible(1);
            nw4r::math::VEC3 tmp = list->GetPos(sel);
            mSelectCur.setRootPaneTranslate(&tmp);
            unk_378 = 1;
            playUISound(2);
        } else {
            playUISound(5);
        }
        return;
    }
    // Invisible pane: show it (unless syswin2 is busy), then sound state 2.
    if (mSysWin2.isOpened() != 0) return;
    pane->SetVisible(true);
    playUISound(2);
}

// Arm-check for the "register/equip item" action: clear the armed flag
// (mIsEquipKept), then run the gate chain - sort menu closed, current cell has an
// item with a kind and a category, category < 9, not the page-2 same-category
// case. When all pass, build the per-page slot table from the item view's
// six slot-id shorts, look up the selected page's entry, resolve its item,
// check its name-table kind is not 1 and that sound 0x3508 is not playing;
// only then set mIsEquipKept = 1. Returns 1 = action blocked, 0 = ok/armed.
int CEquipItemBox::isEIBSelectBlocked() {
    mIsEquipKept = 0;
    if (mSortMenu.IsOpen() == 0) {
        u8 idx = (u8)(mCursorCol + mCursorRow * 5);
        CEquipItemGrid* grid = &mGrid;
        if (grid->getEIBEquipable(idx) == 0) return 0;
        if (grid->getEIBItemKind(idx) == 0) return 0;
        u16 member = getPartyPcId((mEquipTarget >> 8) & 0xff);
        cf::CtrlObjectParamEntry* entry = CtrlObjectParam_GetCharEntry(member);
        if (member >= 9) return 0;
        if (mTabCategories[mTabIndex] == 2 && member == grid->getEIBOwner(idx)) return 0;

        // Equipped item id per equipment category (2 = weapon, 4..8 = armour).
        s16 equipped[14] = {0};
        equipped[2] = entry->equip.items[5];
        equipped[4] = entry->equip.items[0];
        equipped[5] = entry->equip.items[1];
        equipped[6] = entry->equip.items[2];
        equipped[7] = entry->equip.items[3];
        equipped[8] = entry->equip.items[4];
        CItemData* item = 0;
        s16 id = equipped[mTabCategories[mTabIndex]];
        if (id != -1) {
            item = CItem_kindPtr(mTabCategories[mTabIndex], id);
        }
        if (item != 0 && item->field_00 != 0) {
            bool keep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData,
                                        "item_keep", item->field_00 >> 20) == 1;
            if (keep && getGameFlag(FLAG_GAME_CLEAR) == 0) {
                mIsEquipKept = 1;
                return 0;
            }
        }
    }
    return 1;
}

// Test the equip-grid cursor row: return 1 when the selected cell holds the
// expected item category (kind >= 3) at the current page, else 0.
int CEquipItemBox::eibRowMatches() {
    u8 idx;
    CEquipItemGrid* grid = &mGrid;
    idx = (u8)(mCursorCol + mCursorRow * 5);
    if (grid->getEIBEquipped(idx) == 0) return 0;
    u8 cat = (u8)((mEquipTarget >> 8) & 0xff);
    u8 b = getPartyPcId(cat);
    u8 a = (u8)grid->getEIBOwner(idx);
    if (b != a) return 0;
    u16 kind = grid->getEIBItemKind(idx);
    u8 v = (u8)BdatGetItemType(kind);
    return (v - 2) != 0;
}

int CEquipItemBox::getEIBSelCat() {
    s8 idx = mTabIndex;
    return mTabCategories[idx];
}

// Scan the 6 equipment slots for the item that owns the slot id selected by
// the current grid row. For each category definition, look up the item
// object, then walk its instance list for a slot whose id matches the grid
// row's item; the result is the global slot number (per-category base byte +
// instance index), or 0 when no slot matches.
u32 CEquipItemBox::findEIBEquipSlot() {
    s16 target;  // declared before items so MWCC colors it r31 (retail order)
    cf::CtrlObjectParamEntry* items;
    items = CtrlObjectParam_GetCharEntry(getPartyPcId((mEquipTarget >> 8) & 0xFF));
    u8 idx = (u8)((u8)mCursorRow * 5 + mCursorCol);
    target = mGrid.getEIBItemId(idx);
    CEquipItemBoxSlotDef slots[6] = {
        {2, 0, 0, 1}, {4, 0, 0, 4}, {5, 0, 0, 5},
        {6, 0, 0, 6}, {7, 0, 0, 7}, {8, 0, 0, 8},
    };
    slots[0].item = items->equip.items[5];
    slots[1].item = items->equip.items[0];
    slots[2].item = items->equip.items[1];
    slots[3].item = items->equip.items[2];
    slots[4].item = items->equip.items[3];
    slots[5].item = items->equip.items[4];
    for (u8 e = 0; e < 6; e++) {
        s16 item = slots[e].item;
        if (item == -1) continue;
        CItemData* obj = CItem_kindPtr(slots[e].cat, item);
        if (obj == 0) continue;
        if (obj->field_00 == 0) continue;
        u8 count = (u8)CItem_initItemImplInstances(obj)->getSlotNum(obj);
        for (u8 i = 0; i < count; i++) {
            int slot = (s16)CItem_initItemImplInstances(obj)
                           ->getSlotGemId(obj, i);
            if (slot == -1) continue;
            if (slot == target) return (u8)(i + slots[e].extra);
        }
    }
    return 0;
}

// us-8028ab5c: guarded teardown -- skips while the sort/syswin sub-objects are
// busy; on success flags mCursorRow = -1 and runs the close sequence
// (updateEIBCursorPos, refreshEIBItemList, playUISound(2)).
void CEquipItemBox::eibTryCloseRow() {
    if (mCursorRow == -1) return;
    if (mInSlotSelect != 0) return;
    if (mSortMenu.IsOpen() != 0) return;
    if (mSysWin2.isOpened() != 0) return;
    if (mSysWin1.isOpened() != 0) return;
    mCursorRow = -1;
    updateEIBCursorPos();
    refreshEIBItemList();
    playUISound(2);
}

// State probe used by the HUD/button layer: returns a code describing what
// the equip box is currently showing (idle/menu/name-pane combinations plus
// the pane visibility of the confirm label and the getByte gate).
int CEquipItemBox::eibHudPrompt() {
    if (mSysWin1.isOpened() != 0) return 0;
    if (mSysWin2.isOpened() != 0) return 0;
    // MWCC lowers both flags via the subfic/srwi / bool-move idioms.
    bool manyParty = getPartyCount() > 1;
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    bool vis = pane->IsVisible();
    if (mSortMenu.IsOpen() != 0) return 0x2b;
    if (mInSlotSelect != 0) return 0x22;
    if (mCursorRow == -1) {
        u32 cat = mTabCategories[mTabIndex];
        if (cat == 3) {
            if (vis) {
                if (manyParty) return 0x28;
                return 0x2a;
            }
            if (manyParty) return 0x27;
            return 0x29;
        }
        if (vis) {
            if (manyParty) return 0x24;
            return 0x26;
        }
        if (manyParty) return 0x23;
        return 0x25;
    } else {
        u32 cat = mTabCategories[mTabIndex];
        // Adjacent (diff-1) constant pairs go through a named local: a direct
        // "if (c) return K; return K+1;" gets lowered to branchless
        // addic/subfe select which retail does not do.
        int ret;
        if (cat == 3) {
            ret = 0x1c;
            if (vis) ret = 0x1d;
            return ret;
        }
        if (cat == 2) {
            if (vis) {
                ret = 0x21;
                if (manyParty) ret = 0x20;
                return ret;
            }
            // Retail bytes: many->0x1e, !many->0x1f (the old source had
            // this pair reversed).
            ret = 0x1f;
            if (manyParty) ret = 0x1e;
            return ret;
        }
        if (vis) {
            ret = 0x1b;
            if (manyParty) ret = 0x1a;
        } else {
            // Retail bytes: many->0x18, !many->0x19.
            ret = 0x19;
            if (manyParty) ret = 0x18;
        }
        return ret;
    }
}

// Returns 1 when the lookup byte of the grid cell selected by (mCursorRow) equals
// getPartyPcId's category byte; an mCursorRow of -1 always returns 0.
int CEquipItemBox::isEIBCatMatch() {
    u32 a;
    u8 row = (u8)mCursorRow;
    if ((s8)row == -1) return 0;
    row = row * 5 + mCursorCol;
    u32 cat = (mEquipTarget >> 8) & 0xff;
    CEquipItemGrid* grid = &mGrid;
    a = grid->getEIBOwner(row);
    u32 b = getPartyPcId(cat);
    return b == a;
}

// Play the entry animation at 0x3C; when it completes mark the cursors active.
void CEquipItemBox::eibPlayEntry() {
    float f = 1.0f;
    if (advanceAnimTransform(mAnimIn, f) != 0) {
        mState = EIB_STATE_ACTIVE;
        mIdle = 1;
        mCellCur.mActive = 1;
        mPageCur.mActive = 1;
        updateEIBCursorPos();
    }
}

// Playback of the layout animation at 0x3C; when it finishes reset the state
// bytes 0x40-0x43 (mIdle=active-mark, mState/mOpen cleared).
void CEquipItemBox::eibCloseAnim() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = EIB_STATE_IDLE;
        mOpen = 0;
    }
}

// When the first system window is active, switch page-cursor state and refresh.
void CEquipItemBox::eibSysWin1Done() {
    if (mSysWin1.isActive() != 0) {
        mState = EIB_STATE_ACTIVE;
        mSelectCur.SetVisible(1);
        updateEIBCursorPos();
    }
}

// If both pointer fields 0x34 and 0x38 are non-null, clear the sort menu
// (passing this) and set mReady; retail callers (OnFileEvent) emit a `bl`
// to the unmangled retail name.
void CEquipItemBox::closeEIBSortMenu() {
    if (mpLayout == 0 || mIconArcResAcc == 0) return;
    updatePartyList(0);
    mReady = 1;
}

// Per-cell texture bind: kind-3 items resolve an id-keyed icon first, then
// the generic kind lookup; the b7 flag finally overrides with one of two
// fixed textures selected by the current sort page.
void CEquipItemBox::bindEIBCellTexture(u16 kind, CItemData* itemPtr,
                                                   u8 i, u32 b7) {
    char buf[0x20];
    CItemData* obj = itemPtr != 0 ? itemPtr : 0;
    void* res = 0;
    if (obj != 0 && (((obj)->field_00 >> 16) & 0xF) == 3) {
        // Gem items: the attribute type picks a fixed gem texture.
        char* name = 0;
        u16 id = CItem_initItemImplInstances(obj)->getSkillId(obj);
        switch (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", id)) {
        case 4: name = MakeTplNameSysFile(0x144); break;
        case 5: name = MakeTplNameSysFile(0x145); break;
        case 6: name = MakeTplNameSysFile(0x146); break;
        case 7: name = MakeTplNameSysFile(0x147); break;
        case 8: name = MakeTplNameSysFile(0x148); break;
        case 9: name = MakeTplNameSysFile(0x149); break;
        }
        if (name != 0) {
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0);
        } else {
            res = mArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
        }
    }
    if (res == 0) {
        if (kind != 0) {
            res = MakeTplNameSysFile(
                BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon_base", kind));
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, (char*)res, 0);
            if (res == 0) {
                res = mArcResAcc->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_com00_dmy.tpl", 0);
            }
        } else {
            res = mArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
        }
    }
    if (b7 != 0) {
        // b7 override: page 3 uses the alternate texture unconditionally.
        if (mTabCategories[mTabIndex] == 3) {
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg10_base21.tpl", 0);
        } else {
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg10_base20.tpl", 0);
        }
    }
    if (res != 0) {
        sprintf(buf, "pic_btnbs%02d", i + 1);
        PaneSetTexPaletteByName(mpLayout, (const char*)buf, static_cast<TPLPalette*>(res));
    }
}

void CEquipItemBox::bindEIBCellIcon(u16 kind, CItemData* item, u8 i) {
    // Pick the icon texture for the grid cell: item-kind-specific icons first
    // (vf08 select), falling back to the generic name lookup by kind.
    CItemData* obj = item != 0 ? item : 0;
    void* res = 0;
    if (obj != 0) {
        if ((((obj)->field_00 >> 16) & 0xF) == 3) {
            char* name = 0;
            u16 id =
                obj->getRank();
            switch (id) {
            case 1: name = MakeTplNameSysFile(0x197); break;
            case 2: name = MakeTplNameSysFile(0x196); break;
            case 3: name = MakeTplNameSysFile(0x195); break;
            case 4: name = MakeTplNameSysFile(0x194); break;
            case 5: name = MakeTplNameSysFile(0x193); break;
            case 6: name = MakeTplNameSysFile(0x192); break;
            }
            if (name != 0) {
                res = mIconArcResAcc->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0);
            } else {
                res = mArcResAcc->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_com00_dmy.tpl", 0);
            }
        } else {
            int check = obj->IsKind9State2();
            if (check == 0) {
                int flag = 0;
                if ((((obj)->field_00 >> 16) & 0xF) == 9 &&
                    (((u32)(obj)->field_07) & 3) == 1) {
                    flag = 1;
                }
                if (flag == 0) {
                    goto after_switch;
                }
            }
            {
                char* name = 0;
                u16 id =
                    obj->getRank();
                switch (id) {
                case 1: name = MakeTplNameSysFile(0x191); break;
                case 2: name = MakeTplNameSysFile(0x190); break;
                case 3: name = MakeTplNameSysFile(0x18f); break;
                case 4: name = MakeTplNameSysFile(0x18e); break;
                case 5: name = MakeTplNameSysFile(0x18d); break;
                }
                if (name != 0) {
                    res = mIconArcResAcc->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0);
                } else {
                    res = mArcResAcc->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_com00_dmy.tpl", 0);
                }
            }
        after_switch:;
        }
    }
    if (res == 0) {
        if (kind != 0) {
            char* name = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", kind));
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0);
            if (res == 0) {
                res = mArcResAcc->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_com00_dmy.tpl", 0);
            }
        } else {
            res = mArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_dmy.tpl", 0);
        }
    }
    if (res != 0) {
        char buf[0x20];
        sprintf(buf, "pic_icon%02d", i + 1);
        PaneSetTexPaletteByName(mpLayout, (const char*)buf, static_cast<TPLPalette*>(res));
    }
}

// Item-kind refresh helper: format the textbox pane name for cell i, then
// build its text - items of kind 3/9 append a per-slot count suffix, positive
// cell states show the carry-count string, negative states show error text.
// bufName lands at sp+0x28 and bufText at sp+0x8 in retail (declaration order).
void CEquipItemBox::refreshEIBCellText(s8 v,
                                                   CItemData* item, u8 i) {
    char bufName[0x20];
    char bufText[0x20];
    // Retail evaluates the null check before any buffer setup, but defers
    // the item->field_00 load until after the name sprintf.
    CItemData* p = (item != 0) ? item : 0;
    sprintf(bufName, "txt_num%02d", i + 1);
    u8 kind = (p != 0) ? ((p->field_00 >> 16) & 0xF) : 0;
    if (kind == 3 || kind == 9) {
        CItemImpl* impl = CItem_initItemImplInstances(p);
        u32 n = impl->getRank(p);
        char* str = BdatTouchStringCell("MNU_item", "name",
                                  0x1e - ((u8)n - 1));
        sprintf(bufText, "%s", str);
        PaneMatSetTevColorsByName(mpLayout, bufName, &equipItemBox_sortOptionLabelNeutralTop, &equipItemBox_sortOptionLabelNeutralBottom);
    } else if (v > 0) {
        sprintf(bufText, "%d", v);
        PaneMatSetTevColorsByName(mpLayout, bufName, &equipItemBox_sortOptionLabelNeutralTop, &equipItemBox_sortOptionLabelNeutralBottom);
    } else if (v == 0) {
        sprintf(bufText, "");
    } else if (v == -2) {
        sprintf(bufText, getErrMesText16());
        PaneMatSetTevColorsByName(mpLayout, bufName, &equipItemBox_sortOptionLabelSelectedTop, &equipItemBox_sortOptionLabelSelectedBottom);
    } else if (v == -3) {
        sprintf(bufText, getErrMesText15());
        PaneMatSetTevColorsByName(mpLayout, bufName, &equipItemBox_sortOptionLabelAltTop, &equipItemBox_sortOptionLabelAltBottom);
    } else {
        sprintf(bufText, "");
    }
    LayoutSetTextBoxText(mpLayout, bufName, bufText, 0);
}

// Equip-box flavour handler: (re)bind the item texture named by the current
// page/state into the layout, set its visibility pane, and refresh the
// name-pane text. mode 1 picks a per-flag texture, mode 2 a fixed one;
// otherwise the default page texture is used.
void CEquipItemBox::bindEIBCellMark(u8 mode, int num, int flag, u32 show) {
    char buf[0x20];
    int n = num + 1;
    sprintf(buf, "pic_eq%02d", n);
    void* res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
    if (mode == 1) {
        if (flag != 0) {
            res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", 0);
        } else {
            res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", 0);
        }
    } else if (mode == 2) {
        res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq03.tpl", 0);
    }
    if (res != 0) {
        PaneSetTexPaletteByName(mpLayout, (const char*)buf, static_cast<TPLPalette*>(res));
    }
    sprintf(buf, "pic_off%02d", n);
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    pane->SetVisible(show == 0 ? 1 : 0);
}

// Rebuild the equip item box for a page change: map the selection window kind
// from mEquipTarget's low nibble, dispatch the grid rebuild, and when the caller
// asks (a != 0) and a target item is pending (mFocusItem), scan the 5x6 grid
// for that item (advancing the page cursor and rescanning when absent), then
// refresh the list, layout text and item-box selection.
void CEquipItemBox::rebuildEIBPage(int a) {
    CEquipItemGrid* grid = &mGrid;
    u8 page = mTabCategories[mTabIndex];
    u8 b;
    u8 cat = (u8)((mEquipTarget >> 8) & 0xFF);
    if (mEquipTarget != 0) b = (u8)getPartyPcId(cat);
    else b = 0;
    u8 lo = (u8)(mEquipTarget & 0xF);
    u8 hi = (u8)((mEquipTarget >> 4) & 0xF);
    switch (lo) {
    case 1:
    case 2:
    case 3:
        hi = 2;
        break;
    case 4: hi = 4; break;
    case 5: hi = 5; break;
    case 6: hi = 6; break;
    case 7: hi = 7; break;
    case 8: hi = 8; break;
    }
    grid->rebuildEIBGridPage(page, b, hi);
    if (a != 0 && mFocusItem != 0) {
        grid->idx = 0;
        int found = 0;
        mCursorCol = 0;
        mCursorRow = 0;
        do {
            for (u8 r = 0; r < 5; r++) {
                for (u8 c = 0; c < 6; c++) {
                    void* item = grid->getEIBItemObj((u8)(r + c * 5));
                    if (mFocusItem == item) {
                        mCursorCol = r;
                        found = 1;
                        mCursorRow = c;
                        break;
                    }
                }
                if (found) break;
            }
            if (found) break;
            u8 v = grid->mPageCount;
            u8 next = (u8)(grid->idx + 1);
            u8 limit = (v != 0) ? v : 1;
            if (next >= limit) break;
            grid->eibGridNext();
        } while (1);
        mFocusItem = 0;
    }
    u8 idx2 = (u8)(mCursorCol + mCursorRow * 5);
    CItemData* item2 = grid->getEIBItemObj(idx2);
    mpItemBoxInfo->SetItem(mEquipTarget, item2, 1);
    mpItemBoxInfo->SetNamedText(1, grid->fmtEIBItemName(idx2));
    u32 x = grid->countEIBPages();
    setLayoutTextBoxNumber(mpLayout, "txt_pg01", (u8)x);
    refreshEIBPageDisp();
    refreshEIBItemList();
    fillEIBSortMenu();
    if (mpItemBoxInfo->GetState() != 0) {
        mpItemBoxInfo->HidePanes(page);
    }
}

// Refresh the equip-box page display: for multi-page grids bind the page
// cursor name panes (10 per page) with the first `pages` visible, move the
// cursor pane next to the current row, then refresh the 6 column panes and
// dispatch the per-cell refresh helpers for the whole 5x6 grid.
void CEquipItemBox::refreshEIBPageDisp() {
    char buf1[0x20];
    char buf2[0x20];
    u8 b = getPartyPcId((mEquipTarget >> 8) & 0xFF);
    CEquipItemGrid* grid = &mGrid;
    u8 pages = grid->countEIBPages();
    if (pages > 1) {
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName("nul_pg", true);
        pane->SetVisible(true);
        for (u8 i = 0; i < 10; i++) {
            sprintf(buf1, "pic_pghole%02d", i + 1);
            nw4r::lyt::Pane* p = mpLayout->GetRootPane()->FindPaneByName(buf1, true);
            p->SetVisible((u8)i < pages);
        }
        setLayoutTextBoxNumber(mpLayout, "txt_pg00", (u8)((u8)grid->idx + 1));
        nw4r::lyt::Pane* cur =
            mpLayout->GetRootPane()->FindPaneByName("pic_pghole_on", true);
        // Move the cursor pane: start from the pic_pghole10 base position and
        // shift x by 11 * ((10 - pages) + current page index).
        nw4r::math::VEC3 vec = mPgHolePos;
        vec.x += 11.0f * (f32)(u8)(10 - pages) + 11.0f * (f32)((u8)((u8)grid->idx + 1) - 1);
        cur->SetTranslate(vec);
    } else {
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName("nul_pg", true);
        pane->SetVisible(false);
    }
    for (u8 i = 0; i < 6; i++) {
        sprintf(buf2, "pic_hole%02d", i + 1);
        nw4r::lyt::Pane* p = mpLayout->GetRootPane()->FindPaneByName(buf2, true);
        if (p != 0) {
            p->SetVisible((u8)i < grid->getEIBPageRows());
        }
    }
    for (u8 i = 0; i < 30; i++) {
        u16 kind = grid->getEIBItemKind(i);
        CItemData* item = grid->getEIBItemObj(i);
        bindEIBCellTexture(kind, item, i, grid->getEIBOverLimit(i));
        bindEIBCellIcon(kind, item, i);
        refreshEIBCellText(grid->chkEIBEquip(i), item, i);
        u32 show;
        if (kind != 0) {
            show = grid->getEIBEquipable(i);
        } else {
            show = 1;
        }
        bindEIBCellMark(grid->getEIBEquipped(i), i, grid->getEIBOwner(i) == b, show);
    }
}

// Refresh the equip item box list: bind the current selection's name into the
// layout, re-dispatch the interaction for the selected grid cell, then copy
// the per-page item ids/records into the item-box info list (+0xB0 region).
void CEquipItemBox::refreshEIBItemList() {
    u8 idx = (u8)(mCursorCol + mCursorRow * 5);
    CEquipItemGrid* grid = &mGrid;
    if (mCursorRow == -1) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", getEIBPageHint(), 0);
    } else {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", grid->fmtEIBItemName(idx), 0);
    }
    if (mpItemBoxInfo->GetState() == 0) return;
    mpItemBoxInfo->SetItem(mEquipTarget, mCursorRow == -1 ? 0 : grid->getEIBItemObj(idx), grid->getEIBEquipable(idx));
    mpItemBoxInfo->SetNamedText(1, grid->fmtEIBItemName(idx));
    dispatchEIBKind(mCursorRow == -1 ? 0 : grid->getEIBItemKind(idx), mCursorRow == -1 ? 0 : grid->getEIBItemObj(idx));
    mpItemBoxInfo->SetPage(mPage);
}

// Rebuild the cursor target after a page/item change. With no active syswin
// window the cursor receives the current window name directly; otherwise a
// page-/item-name string is formatted, its pane position is read and scaled
// by the anchor pane's scale, and the result is written into the anim target
// hanging off this+0x4C (sub-view +0x2C slot). The tail is duplicated per
// branch in retail (no shared helper), so keep both copies textual.
void CEquipItemBox::updateEIBCursorPos() {
    char pageName[0x28];
    char itemName[0x20];
    // Polarity per retail: menu OPEN (!= 0) takes the win-name path.
    if (mSysWin1.isOpened() != 0) {
        mSelectCur.setRootPaneTranslate(&CSysWin::getPaneScreenPos(&mSysWin1, mSysWinChoice));
    } else {
        s8 sel = mCursorRow;
        if (sel == -1) {
            sprintf(pageName, "pic_cat%02d", mTabIndex + 1);
            nw4r::lyt::Pane* pane =
                mpLayout->GetRootPane()
                    ->FindPaneByName(pageName, true);
            nw4r::math::VEC3 pagePos = AccumPaneWorldPos(pane);
            pane = mpLayout->GetRootPane()
                       ->FindPaneByName("nul_proportion", true);
            pagePos.x *= pane->GetScale().x;
            mCellCur.mpLayout->GetRootPane()->SetTranslate(pagePos);
        } else {
            sprintf(itemName, "pic_icon%02d", mCursorCol + sel * 5 + 1);
            nw4r::lyt::Pane* pane =
                mpLayout->GetRootPane()
                    ->FindPaneByName(itemName, true);
            nw4r::math::VEC3 itemPos = AccumPaneWorldPos(pane);
            pane = mpLayout->GetRootPane()
                       ->FindPaneByName("nul_proportion", true);
            itemPos.x *= pane->GetScale().x;
            mCellCur.mpLayout->GetRootPane()->SetTranslate(itemPos);
        }
    }
}

// Rebuild the sort-menu page-list contents for the current page (mTabCategories
// entry selected by mTabIndex): feed the page value to the sort menu, fill a
// per-page sound-key table (7/12/10 entries for pages 2/3/4..8), bind the
// page sound name into the layout, then re-add every entry whose key is
// positive and refresh the page-list cursor position.
void CEquipItemBox::fillEIBSortMenu() {
    u8 page = mTabCategories[mTabIndex];
    // The 3rd/4th args are the two count bytes this function later re-reads;
    // MWCC hoists their address constants (r5/r6) into the prologue.
    mSortMenu.CalcSelect(page, &mSortCursor, &mSortTop);
    int buf[12];
    memset(buf, 0, 0x30);
    switch (page) {
    case 2:
        buf[0] = 0x44; buf[1] = 0x46; buf[2] = 0x55; buf[3] = 0x56;
        buf[4] = 0x47; buf[5] = 0x48; buf[6] = 0x45;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        buf[0] = 0x44; buf[1] = 0x49; buf[2] = 0x4a; buf[3] = 0x4b;
        buf[4] = 0x4c; buf[5] = 0x4d; buf[6] = 0x54; buf[7] = 0x47;
        buf[8] = 0x4f; buf[9] = 0x45;
        break;
    case 3:
        buf[0] = 0x44; buf[1] = 0x59; buf[2] = 0x5a; buf[3] = 0x5b;
        buf[4] = 0x5c; buf[5] = 0x5d; buf[6] = 0x5e; buf[7] = 0x5f;
        buf[8] = 0x60; buf[9] = 0x61; buf[10] = 0x62; buf[11] = 0x45;
        break;
    }
    u16 idx = CItemBlock_getFlag120EC(page);
    char* name = BdatTouchStringCell("MNU_item", "name", buf[idx]);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", name, 0);
    if (mSortMenu.IsReady() != 0) {
        mSortMenu.Clear();
        u8 i = 0;
        while (1) {
            if ((int)buf[i] <= 0) break;
            mSortMenu.Add(BdatTouchStringCell("MNU_item", "name", buf[i]));
            i++;
        }
        mSortMenu.SetSelect((u8)(mSortCursor + mSortTop));
    }
}

void CEquipItemBox::clearEIBCatList() {
    memset(mTabCategories, 0, 6);
    mTabCount = 0;
    mTabIndex = 0;
}

void CEquipItemBox::pushEIBCatList(u8 val) {
    u8 idx = mTabCount;
    if (idx >= 6) return;
    mTabCategories[idx] = val;
    mTabCount = idx + 1;
}

// Step the sort-menu page selection backwards (wrapping from the first page to
// the last) with the current page stored in mTabIndex.
void CEquipItemBox::eibSortPageNext() {
    if (mSortMenu.IsOpen() != 0) return;
    u8 v = mTabIndex + 1;
    mTabIndex = v;
    if ((int)(s8)v >= mTabCount) {
        mTabIndex = 0;
    }
    refreshEIBSortPages(0);
    rebuildEIBPage(0);
    playUISound(0x70);
}

// Step the sort-menu page selection forwards (wrapping back to page 0 after the
// last page) with the current page stored in mTabIndex.
void CEquipItemBox::eibSortPagePrev() {
    if (mSortMenu.IsOpen() != 0) return;
    u8 v = mTabIndex - 1;
    mTabIndex = v;
    if ((s8)v < 0) {
        mTabIndex = mTabCount - 1;
    }
    refreshEIBSortPages(1);
    rebuildEIBPage(0);
    playUISound(0x70);
}

// Rebuild the sort-menu page list after a page change: for each of the 6 page
// slots, format its two pane names, set the pane colours (a highlighted pair
// when the slot is the current page, an idle pair otherwise), look the panes
// up by name and toggle their visibility, then hand the slot value to the
// page handler. Finally refresh the current-page cursor and the page list.
void CEquipItemBox::refreshEIBSortTabs() {
    for (u8 i = 0; i < 6; i++) {
        char buf1[0x20];
        char buf2[0x20];
        sprintf(buf1, "pic_tbbcon%02d", i + 1);
        sprintf(buf2, "pic_tbbcof%02d", i + 1);
        bool flagA = false;
        bool flagB = false;
        u8 v = mTabCategories[i];
        if (v != 0) {
            if (i == mTabIndex) {
                flagA = true;
                flagB = false;
            } else {
                flagA = false;
                flagB = true;
            }
            if ((u32)(v - 4) <= 4 || (int)v == 2 || (int)v == 0xb) {
                PaneMatSetTevColorsByName(mpLayout, buf1, &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
                PaneMatSetTevColorsByName(mpLayout, buf2, &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
            } else {
                PaneMatSetTevColorsByName(mpLayout, buf1, &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
                PaneMatSetTevColorsByName(mpLayout, buf2, &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
            }
        }
        nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName(buf1, true);
        pane1->SetVisible(flagA);
        nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName(buf2, true);
        pane2->SetVisible(flagB);
        bindEIBPageTexture(v, i);
    }
    refreshEIBSortPages((u8)mTabIndex);
    rebuildEIBPage(0);
}

// Per-page texture bind: build the page's texture name from the per-kind
// format-string table, fetch the 'timg' resource via the layout's arc
// accessor (falling back to the shared accessor's default name), then bind
// it to the pane named by the page index.
void CEquipItemBox::bindEIBPageTexture(u8 v, u8 i) {
    char texName[0x20];
    char paneName[0x20];
    void* tex;
    if (v != 0) {
        switch (v) {
        case 2: sprintf(texName, "mf00_reg20_cat00.tpl"); break;
        case 3: sprintf(texName, "mf00_reg20_cat07.tpl"); break;
        case 4: sprintf(texName, "mf00_reg20_cat01.tpl"); break;
        case 5: sprintf(texName, "mf00_reg20_cat02.tpl"); break;
        case 6: sprintf(texName, "mf00_reg20_cat03.tpl"); break;
        case 7: sprintf(texName, "mf00_reg20_cat04.tpl"); break;
        case 8: sprintf(texName, "mf00_reg20_cat05.tpl"); break;
        case 9: sprintf(texName, "mf00_reg20_cat06.tpl"); break;
        case 10: sprintf(texName, "mf00_reg20_cat09.tpl"); break;
        case 11: sprintf(texName, "mf00_reg20_cat10.tpl"); break;
        case 12: sprintf(texName, "mf00_reg20_cat11.tpl"); break;
        case 13: sprintf(texName, "mf00_reg20_cat08.tpl"); break;
        }
        tex = mIconArcResAcc->GetResource(0x74696D67, texName, 0);
        if (tex == 0) {
            tex = mArcResAcc->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0);
        }
    } else {
        tex = mArcResAcc->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0);
    }
    if (tex != 0) {
        sprintf(paneName, "pic_cat%02d", i + 1);
        PaneSetTexPaletteByName(mpLayout, (const char*)paneName, static_cast<TPLPalette*>(tex));
    }
}

// Rebuild the sort-page selection display: step the page cursor (next/prev
// page around mTabIndex, clamped to the page range), toggle the two pane names
// per page slot, then recolour the 15 page-name panes (highlighted pair for
// pages 2/4..8/0xB, idle pair otherwise).
void CEquipItemBox::refreshEIBSortPages(int a) {
    s8 buf[2];
    buf[0] = mTabIndex;
    buf[1] = a != 0 ? mTabIndex + 1 : mTabIndex - 1;
    if (buf[1] < 0) {
        buf[1] = mTabCount - 1;
    } else if (buf[1] >= mTabCount) {
        buf[1] = 0;
    }
    for (u32 i = 0; i < 2; i++) {
        char name1[0x20];
        char name2[0x20];
        sprintf(name1, "pic_tbbcon%02d", buf[(u8)i] + 1);
        sprintf(name2, "pic_tbbcof%02d", buf[(u8)i] + 1);
        bool flagA = false;
        s32 b = buf[(u8)i];
        bool flagB = false;
        if (mTabCategories[b] != 0) {
            if (b == mTabIndex) {
                flagA = true;
                flagB = false;
            } else {
                flagA = false;
                flagB = true;
            }
        }
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(name1, true);
        pane->SetVisible(flagA);
        pane = mpLayout->GetRootPane()->FindPaneByName(name2, true);
        pane->SetVisible(flagB);
    }
    u8 v2 = mTabCategories[mTabIndex];
    if ((u32)(v2 - 4) <= 4 || (int)v2 == 2 || (int)v2 == 0xb) {
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco00", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco01", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco02", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco03", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco04", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco05", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco06", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco07", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco08", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole01", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole02", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole03", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole04", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole05", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole06", &equipItemBox_sortMenuTabSelectedTop, &equipItemBox_sortMenuTabSelectedBottom);
    } else {
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco00", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco01", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco02", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco03", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco04", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco05", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco06", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco07", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco08", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole01", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole02", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole03", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole04", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole05", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole06", &equipItemBox_sortMenuTabNeutralTop, &equipItemBox_sortMenuTabNeutralBottom);
    }
}


// Dispatch an equip-box interaction by the window kind byte: kinds 2/3 and
// the 4..8 band go to their dedicated handlers, anything else is ignored.
void CEquipItemBox::dispatchEIBKind(u16 a, CItemData* b) {
    resetEIBPageView();
    int v = (u8)BdatGetItemType(a);
    switch (v) {
    case 2:
        rebuildEIBEquipPage(a, b);
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        rebuildEIBKind48Page(a, b);
        break;
    case 3:
        rebuildEIBKind3Page(a, b);
        break;
    }
}

// Reset the per-page item state: clear the 12 item-id shorts at +0x210 and
// zero the 12 page-position VEC3 records at +0x228, then hide every one of
// the 30 equip-item panes in the layout (string base hoisted into a saved
// register like retail's r31). -O4,s selects retail's
// _savegpr_29 prologue for this 3-saved-reg frame.
void CEquipItemBox::resetEIBPageView() {
    for (u8 i = 0; i < 0xc; i++) {
        mPage.mItemIds[i] = 0;
        static_cast<nw4r::math::VEC3&>(mPage.mPos[i]) = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    }
    mpLayout->GetRootPane()->FindPaneByName("nul_para_01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para04", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para08", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para10", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para11", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para22", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para23", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para24", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para25", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value02", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value04", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value07", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value08", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value09", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value22", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("pic_ethcol01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("pic_ethcol02", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("pic_ethcol03", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_eth01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_eth02", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_eth03", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_ethvalue01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_ethvalue02", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_ethvalue03", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para50", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para51", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value50", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value51", true)->SetVisible(false);
}

// Kind-2 (equipment) rebuild handler: show the 24 item panes, read the item's
// stat/name tables (bdat lookups keyed by the kind word), scale the two
// drop-rate counters by the RNG when the flag word says so, then bind the
// computed texts (0x522/0x546/0x552/0x52e/0x53a), re-tint the stat panes and
// hand the box to the per-cell grid rebuild (rebuildEIBKind2Cells). -O4,s
// selects retail's _savegpr prologue for this 13-saved-reg frame.
void CEquipItemBox::rebuildEIBEquipPage(u16 a, CItemData* b) {
    char nb[0x20];
    char buf[0x20];
    mpLayout->GetRootPane()->FindPaneByName("nul_para_01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para04", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para08", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para10", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para11", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para22", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para23", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para24", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para25", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value02", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value04", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value07", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value08", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value09", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("pic_ethcol01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("pic_ethcol02", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("pic_ethcol03", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_eth01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_eth02", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_eth03", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_ethvalue01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_ethvalue02", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_ethvalue03", true)->SetVisible(true);
    BdatHeader* g = ::cf::CfBdat::spItmWpnListFileData;
    BdatGetItemType(a);
    u16 kind2 = BdatGetItemId(a);
    u16 rateA = BdatGetU16Direct(g, "dmg_low", kind2);
    u16 rateB = BdatGetU16Direct(g, "dmg_hi", kind2);
    u8 name72 = BdatGetU8Direct(g, "arm_phy", kind2);
    u8 name7a = BdatGetU8Direct(g, "arm_eth", kind2);
    u8 name61 = BdatGetU8Direct(g, "att_lev", kind2);
    float f = (f32)BdatGetU8Direct(g, "speed", kind2) / 10.0f;
    u8 name69 = BdatGetU8Direct(g, "grd_rate", kind2);
    u8 flag92 = BdatGetU8Direct(g, "flag", kind2);
    if (flag92 & 4) {
        cf::CtrlObjectParamEntry* obj = CtrlObjectParam_GetCharEntry(1);
        rateA = 1.4f * (f32)(rateA * (u16)obj->getArtsDataWord());
        rateB = 1.5f * (f32)(rateB * (u16)obj->getArtsDataWord());
        if (rateA >= 0x3e7) rateA = 0x3e7;
        if (rateB >= 0x3e7) rateB = 0x3e7;
    }
    for (u8 i = 1; i <= 10; i++) {
        sprintf(nb, "equip_pc%d", i);
        if (BdatGetU8Direct(g, (const char*)nb, kind2)) {
            f += getAttackInterval(i);
            break;
        }
    }
    calcDamageRate(rateA, rateB, 0, f);
    char* str = BdatTouchStringCell("MNU_item", "name", 0xb);
    sprintf(buf, "%d%s%d", rateA, str, rateB);
    LayoutSetTextBoxText(mpLayout, "txt_value02", buf, 0);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", name72);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", name7a);
    char* n1 = BdatTouchStringCell("MNU_item", "name", 0x7f);
    char* n2 = BdatTouchStringCell("MNU_item", "name", 0x80);
    if (name61) {
        sprintf(buf, "%s%d%s", n1, name61, n2);
    } else {
        sprintf(buf, "%d%s", name61, n2);
    }
    LayoutSetTextBoxText(mpLayout, "txt_value04", buf, 0);
    n1 = BdatTouchStringCell("MNU_item", "name", 0x7f);
    n2 = BdatTouchStringCell("MNU_item", "name", 0x80);
    if (name69) {
        sprintf(buf, "%s%d%s", n1, name69, n2);
    } else {
        sprintf(buf, "%d%s", name69, n2);
    }
    LayoutSetTextBoxText(mpLayout, "txt_value07", buf, 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", 0);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &equipItemBox_cellLabelNeutralTop, &equipItemBox_cellLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &equipItemBox_cellLabelNeutralTop, &equipItemBox_cellLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &equipItemBox_cellLabelNeutralTop, &equipItemBox_cellLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &equipItemBox_cellLabelNeutralTop, &equipItemBox_cellLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &equipItemBox_cellLabelNeutralTop, &equipItemBox_cellLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &equipItemBox_cellLabelMutedTop, &equipItemBox_cellLabelMutedBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &equipItemBox_cellLabelMutedTop, &equipItemBox_cellLabelMutedBottom);
    rebuildEIBKind2Cells(a, b);
}

// Rebuild the equip-box panes for a window kind in the 4..8 band: show the 22
// item cells, bind the 3 name texts (0x72/0x7a/0x82 bdat lookups), pick the
// sort-menu sound by the name byte, recolour the 7 stat panes, then hand the
// box to the kind-specific helper. -O4,s selects retail's stmw
// r24 prologue for this 8-saved-reg frame.
void CEquipItemBox::rebuildEIBKind48Page(u16 kind, CItemData* item) {
    u16 kind2;
    u8 nameA, nameB, nameC;
    mpLayout->GetRootPane()->FindPaneByName("nul_para_01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para04", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para08", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para10", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para11", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para22", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para23", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para24", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para25", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value08", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value09", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value22", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("pic_ethcol01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("pic_ethcol02", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("pic_ethcol03", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_eth01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_eth02", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_eth03", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_ethvalue01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_ethvalue02", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_ethvalue03", true)->SetVisible(true);
    // Loaded into a register only here (retail keeps it live across the
    // bdat-name lookups below).
    BdatHeader* g = ::cf::CfBdat::spItmEquipListFileData;
    BdatGetItemType(kind);
    kind2 = BdatGetItemId(kind);
    nameA = BdatGetU8Direct(g, "arm_phy", kind2);
    nameB = BdatGetU8Direct(g, "arm_eth", kind2);
    nameC = BdatGetU8Direct(g, "eva_rate", kind2);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", (u8)nameA);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", (u8)nameB);
    setLayoutTextBoxNumber(mpLayout, "txt_value22", (u8)nameC);
    // Retail reloads ::cf::CfBdat::spItmEquipListFileData here: the three setLayoutTextBoxNumber calls
    // above are opaque, so the global must not be cached across them.
    BdatHeader* g2 = ::cf::CfBdat::spItmEquipListFileData;
    u8 v = BdatGetU8Direct(g2, "arm_type", BdatGetItemId(kind));
    char* str;
    switch (v) {
    case 3: str = BdatTouchStringCell("MNU_item", "name", 0x32); break;
    case 2: str = BdatTouchStringCell("MNU_item", "name", 0x31); break;
    case 1: str = BdatTouchStringCell("MNU_item", "name", 0x30); break;
    case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13:
        str = BdatTouchStringCell("MNU_item", "name", 0x2e);
        break;
    default: str = 0; break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", str, 0);
    u8 b2 = (u8)v;
    char* str2 = 0;
        switch (b2) {
        case 4: str2 = BdatTouchStringCell("pc_arts", "name", 0x77); break;
        case 5: str2 = BdatTouchStringCell("pc_arts", "name", 0x78); break;
        case 6: str2 = BdatTouchStringCell("pc_arts", "name", 0x79); break;
        case 7: str2 = BdatTouchStringCell("pc_arts", "name", 0x7a); break;
        case 8: str2 = BdatTouchStringCell("pc_arts", "name", 0x7b); break;
        case 9: str2 = BdatTouchStringCell("pc_arts", "name", 0x7c); break;
        case 10: str2 = BdatTouchStringCell("pc_arts", "name", 0x7d); break;
        case 11: str2 = BdatTouchStringCell("pc_arts", "name", 0x7e); break;
        case 12: str2 = BdatTouchStringCell("pc_arts", "name", 0x7f); break;
        }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", str2, 0);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &equipItemBox_cellLabelMutedTop, &equipItemBox_cellLabelMutedBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &equipItemBox_cellLabelNeutralTop, &equipItemBox_cellLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &equipItemBox_cellLabelNeutralTop, &equipItemBox_cellLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &equipItemBox_cellLabelMutedTop, &equipItemBox_cellLabelMutedBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &equipItemBox_cellLabelMutedTop, &equipItemBox_cellLabelMutedBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &equipItemBox_cellLabelNeutralTop, &equipItemBox_cellLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &equipItemBox_cellLabelNeutralTop, &equipItemBox_cellLabelNeutralBottom);
    rebuildEIBKind2Cells(kind, item);
}

// Kind-3 rebuild handler: reveal the five detail panes, bind the item's
// count/name/detail texts, position the cursor anchor between the detail and
// anchor panes, then store the selection into the page tables (+0x220 kind,
// +0x2c0 state byte 3, +0x2cc count byte) and the embedded item-box index.
void CEquipItemBox::rebuildEIBKind3Page(u16 kind, CItemData* item) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para51", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value51", true)->SetVisible(true);
    BdatGetItemType(kind);
    BdatGetItemId(kind);
    u16 key = item->getSkillId();
    // Rank text.
    u8 rank = item->getRank();
    char* str = BdatTouchStringCell("MNU_item", "name", 0x1e - (rank - 1));
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value50", str, 0);
    // Skill name.
    char* name = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", item->getSkillId());
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para51", name, 0);
    // Skill value: rvs_type 3 and 4 are percentages.
    if (item->getSkillValue() == 0) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", "", 0);
    } else {
        char buf[0x20];
        u8 type = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "rvs_type", key);
        if (type != 0) {
            if (type == 3 || type == 4) {
                char* unit = BdatTouchStringCell("MNU_item", "name", 0x21);
                sprintf(buf, "%d%s", item->getSkillValue(), unit);
            } else {
                sprintf(buf, "%d ", item->getSkillValue());
            }
        } else {
            sprintf(buf, "%d ", item->getSkillValue());
        }
        LayoutSetTextBoxText(mpLayout, "txt_value51", buf, 0);
    }
    // Where the crystal can be set.
    u8 attach = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", key);
    char* str3 = BdatTouchStringCell("MNU_item", "name", attach + 0x15);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para52", str3, 0);
    nw4r::lyt::Pane* paneDetail = mpLayout->GetRootPane()->FindPaneByName("txt_para51", true);
    nw4r::lyt::Pane* paneAnchor = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(paneDetail, paneAnchor, mpLayout->GetRootPane());
    mPage.mItemIds[8] = key;
    mPage.mBytesA8[8] = 3;
    mPage.mBytesB4[8] = item->getRank();
    mPage.SetValue(8, item->getSkillValue());
    mPage.SetPos(8, pos);
}


// Fill the three gem-slot rows of the equipment detail panel: icon, skill value
// and name for a set crystal, for a fixed skill, or for an empty slot. The row's
// skill, rank, value and pane position go to page slots 8..10.
void CEquipItemBox::rebuildEIBKind2Cells(u16 id, CItemData* equip) {
    const CItemData* piece = equip;
    if (piece == NULL) return;
    if (piece->field_00 == 0) return;
    int count = piece->getGemSlotNum();
    for (u8 i = 0; i < 3; i++) {
        char text[0x20];
        char name[0x20];
        sprintf(name, "pic_ethcol%02d", (i + 1));
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(name, true);
        u16 setId = 0;
        u8 rank = 0;
        s16 value = 0;
        if (i < count) {
            pane->SetVisible(true);
            void* icon = NULL;
            s16 gemId = piece->getGemSlotId(i);
            if (gemId != -1) {
                // A crystal item is set in the slot.
                CItemData* item = CItem_kindPtr(3, gemId);
                BdatHeader* skills = ::cf::CfBdat::getBtlSkillList();
                u32 skillId = item->getSkillId();
                char* rankText = BdatTouchStringCell("MNU_item", "name", 0x1e - (item->getRank() - 1));
                switch (BdatGetU8Direct(skills, "atr_type", skillId)) {
                case 0: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", 0); break;
                case 4: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", 0); break;
                case 5: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", 0); break;
                case 6: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", 0); break;
                case 7: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", 0); break;
                case 8: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", 0); break;
                case 9: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", 0); break;
                }
                if (item->getSkillValue() == 0) {
                    sprintf(name, "txt_ethvalue%02d", (i + 1));
                    LayoutSetTextBoxFmtValue(mpLayout, name, "", 0);
                } else {
                    u8 type = BdatGetU8Direct(skills, "rvs_type", skillId);
                    if (type != 0) {
                        if (type == 3 || type == 4) {
                            char* unit = BdatTouchStringCell("MNU_item", "name", 0x21);
                            sprintf(text, "%d%s", item->getSkillValue(), unit);
                        } else {
                            sprintf(text, "%d ", item->getSkillValue());
                        }
                    } else {
                        sprintf(text, "%d ", item->getSkillValue());
                    }
                    sprintf(name, "txt_ethvalue%02d", (i + 1));
                    LayoutSetTextBoxText(mpLayout, name, text, 0);
                }
                sprintf(text, "%s%s", BdatGetPtrDirect(skills, "name", skillId), rankText);
                setId = skillId;
                rank = item->getRank();
                value = item->getSkillValue();
            } else {
                const CItemRec* gem = piece->getGemSlot(i);
                if (gem != NULL && gem->mSlot.lo) {
                    // The slot carries a fixed skill.
                    BdatHeader* skills = ::cf::CfBdat::getBtlSkillList();
                    u32 skillId = gem->mSlot.hi;
                    char* rankText = BdatTouchStringCell("MNU_item", "name", 0x1e - (gem->mWord.mC - 1));
                    switch (BdatGetU8Direct(skills, "atr_type", skillId)) {
                    case 0: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", 0); break;
                    case 4: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", 0); break;
                    case 5: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", 0); break;
                    case 6: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", 0); break;
                    case 7: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", 0); break;
                    case 8: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", 0); break;
                    case 9: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", 0); break;
                    }
                    if ((s16)gem->mWord.mB == 0) {
                        sprintf(name, "txt_ethvalue%02d", (i + 1));
                        LayoutSetTextBoxFmtValue(mpLayout, name, "", 0);
                    } else {
                        u8 type = BdatGetU8Direct(skills, "rvs_type", skillId);
                        if (type != 0) {
                            if (type == 3 || type == 4) {
                                char* unit = BdatTouchStringCell("MNU_item", "name", 0x21);
                                sprintf(text, "%d%s", (s16)gem->mWord.mB, unit);
                            } else {
                                sprintf(text, "%d ", (s16)gem->mWord.mB);
                            }
                        } else {
                            sprintf(text, "%d ", (s16)gem->mWord.mB);
                        }
                        sprintf(name, "txt_ethvalue%02d", (i + 1));
                        LayoutSetTextBoxText(mpLayout, name, text, 0);
                    }
                    sprintf(text, "%s%s", BdatGetPtrDirect(skills, "name", skillId), rankText);
                    setId = skillId;
                    rank = gem->mWord.mC;
                    value = gem->mWord.mB;
                } else {
                    // Empty slot.
                    icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", 0);
                    sprintf(name, "txt_ethvalue%02d", (i + 1));
                    LayoutSetTextBoxFmtValue(mpLayout, name, "", 0);
                    sprintf(text, "%s", BdatTouchStringCell("MNU_item", "name", 0x2a));
                }
            }
            sprintf(name, "txt_eth%02d", (i + 1));
            LayoutSetTextBoxText(mpLayout, name, text, 0);
            if (icon != NULL) {
                PaneSetTexPalette(pane, static_cast<TPLPalette*>(icon));
            }
        } else {
            pane->SetVisible(false);
            sprintf(name, "txt_ethvalue%02d", (i + 1));
            LayoutSetTextBoxFmtValue(mpLayout, name, "", 0);
            sprintf(name, "txt_eth%02d", (i + 1));
            LayoutSetTextBoxFmtValue(mpLayout, name, "", 0);
        }
        nw4r::lyt::Pane* anchor = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, anchor, mpLayout->GetRootPane());
        u8 slot = i + 8;
        if (slot < 12) mPage.mItemIds[slot] = setId;
        if (slot < 12) mPage.mBytesA8[slot] = 3;
        if (slot < 12) mPage.mBytesB4[slot] = rank;
        if (slot < 12) mPage.mValues[slot] = value;
        mPage.SetPos(slot, pos);
    }
}

// Release the grid item selected by (mCursorCol + mCursorRow*5) from its owner.
// Weapons/armour (types 2, 4..8) clear the owning member's equipment slot;
// gems (type 3) are pried out of whichever equipment piece holds them. When
// the owner is one of the three on-field members, the on-field object is
// looked up first and its frame state refreshed. Returns 0 when the item type
// cannot be released (type 2 or an unowned weapon/armour), else 1.
int CEquipItemBox::useEIBSelectedItem() {
    u8 idx = (u8)(mCursorCol + (u8)mCursorRow * 5);
    CEquipItemGrid* grid = &mGrid;
    s16 itemId = grid->getEIBItemId(idx);
    u16 kind = grid->getEIBItemKind(idx);
    if (kind != 0) {
        u16 type = BdatGetItemType(kind);
        BdatGetItemId(kind);
        if (type == 2) {
            return 0;
        }
        u8 member = 0;
        if (type != 3) {
            for (u8 i = 0; i < getPartyCount(); i++) {
                u8 owner = getPartyPcId(i);
                if (owner == grid->getEIBOwner(idx)) {
                    member = i + 1;
                    break;
                }
            }
            if (member == 0) {
                return 0;
            }
            member--;
        }
        if (member < 3) {
            u32 searchTypes[3] = {0x10, 0x100000, 0x200000};
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(searchTypes[member], 0);
            if (holder.get()->mObjList.mCount >= 1) {
                cf::CfObjEnumList::sObjInfo* info =
                    static_cast<cf::CfObjEnumList::sObjInfo*>(holder.get()->getEntryAt(0));
                if (info->object != 0) {
                    cf::CfObjectPc* pc =
                        getCfObjectPc(static_cast<cf::CfObjectMove*>(info->object));
                    if (type != 3) {
                        cf::CtrlObjectParamEntry* owner = CtrlObjectParam_GetCharEntry(getPartyPcId(member));
                        switch (type) {
                        case 2:
                            owner->setEquipSlot5(-1);
                            break;
                        case 4:
                            owner->setEquipSlot0(-1);
                            break;
                        case 5:
                            owner->setEquipSlot1(-1);
                            break;
                        case 6:
                            owner->setEquipSlot2(-1);
                            break;
                        case 7:
                            owner->setEquipSlot3(-1);
                            break;
                        case 8:
                            owner->setEquipSlot4(-1);
                            break;
                        }
                        owner->syncParamFromActor();
                        pc->setupFrame(0);
                    } else {
                        u8 cats[6] = {2, 4, 5, 6, 7, 8};
                        int found = 0;
                        for (u8 c = 0; c < 6; c++) {
                            u8 cat = cats[c];
                            u16 n = CItemBlock_countKindSlots(cat);
                            for (u16 j = 0; j < n; j++) {
                                CItemData* piece = CItem_kindPtr(cat, j);
                                if (piece != 0 && piece->field_00 != 0) {
                                    u8 slots = CItem_initItemImplInstances(piece)->getSlotNum(piece);
                                    for (u8 k = 0; k < slots; k++) {
                                        s16 gem = CItem_initItemImplInstances(piece)->getSlotGemId(piece, k);
                                        if (gem == itemId) {
                                            CItem_initItemImplInstances(piece)->setSlotGemId(piece, k, -1);
                                            found = 1;
                                            break;
                                        }
                                    }
                                }
                                if (found) break;
                            }
                            if (found) break;
                        }
                    }
                }
            }
        } else if (type != 3) {
            cf::CtrlObjectParamEntry* owner = CtrlObjectParam_GetCharEntry(getPartyPcId(member));
            switch (type) {
            case 2:
                owner->setEquipSlot5(-1);
                break;
            case 4:
                owner->setEquipSlot0(-1);
                break;
            case 5:
                owner->setEquipSlot1(-1);
                break;
            case 6:
                owner->setEquipSlot2(-1);
                break;
            case 7:
                owner->setEquipSlot3(-1);
                break;
            case 8:
                owner->setEquipSlot4(-1);
                break;
            }
            owner->syncParamFromActor();
        } else {
            u8 cats[6] = {2, 4, 5, 6, 7, 8};
            int found = 0;
            for (u8 c = 0; c < 6; c++) {
                u8 cat = cats[c];
                u16 n = CItemBlock_countKindSlots(cat);
                for (u16 j = 0; j < n; j++) {
                    CItemData* piece = CItem_kindPtr(cat, j);
                    if (piece != 0 && piece->field_00 != 0) {
                        u8 slots = CItem_initItemImplInstances(piece)->getSlotNum(piece);
                        for (u8 k = 0; k < slots; k++) {
                            s16 gem = CItem_initItemImplInstances(piece)->getSlotGemId(piece, k);
                            if (gem == itemId) {
                                CItem_initItemImplInstances(piece)->setSlotGemId(piece, k, -1);
                                found = 1;
                                break;
                            }
                        }
                    }
                    if (found) break;
                }
                if (found) break;
            }
        }
    }
    return 1;
}

// Return the MNU_item name of the current tab's item category (mTabCategories[mTabIndex],
// 2-13; same map as CItemBoxGrid::GetCatLabelMsg), or 0 for categories 0 and 1.
char* CEquipItemBox::getEIBPageHint() {
    u32 val = 0;
    u8 v = mTabCategories[mTabIndex];
    switch (v) {
    case 0x02: val = 0x33; break;
    case 0x03: val = 0x3c; break;
    case 0x04: val = 0x34; break;
    case 0x05: val = 0x35; break;
    case 0x06: val = 0x36; break;
    case 0x07: val = 0x37; break;
    case 0x08: val = 0x38; break;
    case 0x09: val = 0x3d; break;
    case 0x0a: val = 0x3e; break;
    case 0x0b: val = 0x39; break;
    case 0x0c: val = 0x3b; break;
    case 0x0d: val = 0x3a; break;
    }
    if (val != 0) {
        return BdatTouchStringCell("MNU_item", "name", val);
    }
    return 0;
}

// File-event handler: the three bind files (mArcFile box layout, mIconFile arc
// accessor, mMesBdatFile bdat) report completion through this callback. Each
// branch tears down the completed file's region and rebuilds the affected
// subsystem (layout/accessors for file 1, the second accessor for file 2, the
// bdat table for file 3); returns 1 when the handle matched, else 0.
bool CEquipItemBox::OnFileEvent(CEventFile* ev) {
    CFileHandle* h = ev->mFileHandle;
    if (mArcFile == h) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x20000, "CEquipItemBox", 1);
        CLayoutRegionScope host(&mMemRegion);
        void* buf = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(buf, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf02_eqbox.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf02_eqbox_box_in.brlan");
        ApplyFontToTxtPanes(mpLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());
        nw4r::ut::PackedFont* font60 = getBattleFont01();
        setLayoutTextBoxFont(mpLayout, "txt_pg00", font60);
        setLayoutTextBoxFont(mpLayout, "txt_pg01", font60);
        nw4r::ut::PackedFont* font9C = getBattleFont02();
        for (u8 i = 1; i <= 0x1e; i++) {
            char buf2[0x20];
            sprintf(buf2, "txt_num%02d", i);
            setLayoutTextBoxFont(mpLayout, buf2, font9C);
        }
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mpLayout->Animate(0);
        char* s4 = BdatTouchStringCell("MNU_item", "name", 4);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soattit", s4, 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", "", 0);
        const char* name = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
        u16 key = BdatGetU16ByTableKey("MNU_kyeassign", name, 0x49);
        char* texName = MakeTplNameSysFile(key);
        nw4r::lyt::ArcResourceAccessor* acc2 = CUICfManager_getArcResourceAccessor();
        TPLPalette* tex = static_cast<TPLPalette*>(acc2->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, 0));
        if (tex != 0) {
            PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", tex);
            u16 width = tex->descriptorArray->textureHeader->width;
            u16 height = tex->descriptorArray->textureHeader->height;
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("pic_soatbtn", true);
            if (pane != 0) pane->SetSize(nw4r::lyt::Size(width, height));
        }
        nw4r::lyt::Pane* posPane =
            mpLayout->GetRootPane()->FindPaneByName("pic_pghole10", true);
        mPgHolePos = posPane->GetTranslate();
        equipItemBox_sortMenuColorSrcTop = PaneMatGetS16QuadByName(mpLayout, "pic_tbbcof01", 0);
        equipItemBox_sortMenuColorSrcBottom = PaneMatGetS16QuadByName(mpLayout, "pic_tbbcof01", 1);
        equipItemBox_sortMenuTabNeutralTop.a = equipItemBox_sortMenuColorSrcTop.a;
        equipItemBox_sortMenuTabNeutralBottom.a = equipItemBox_sortMenuColorSrcBottom.a;
        equipItemBox_sortMenuTabSelectedTop.a = equipItemBox_sortMenuColorSrcTop.a;
        equipItemBox_sortMenuTabSelectedBottom.a = equipItemBox_sortMenuColorSrcBottom.a;
        equipItemBox_sortMenuTabColor2Top.a = equipItemBox_sortMenuColorSrcTop.a;
        equipItemBox_sortMenuTabColor2Bottom.a = equipItemBox_sortMenuColorSrcBottom.a;
        equipItemBox_sortMenuTabColor3Top.a = equipItemBox_sortMenuColorSrcTop.a;
        equipItemBox_sortMenuTabColor3Bottom.a = equipItemBox_sortMenuColorSrcBottom.a;
        // Cursor objects: construct stack temps and assign them (the implicit
        // CEIBCur::operator= is called out of line, weak in CPartyStateWin), then
        // dispatch initLayout (CEIBCur's empty dtor inlines away; the
        // page-cur temp keeps its out-of-line dtor call).
        mCellCur = CEIBCur(mArcResAcc);
        mCellCur.initLayout();
        mPageCur = CEIBPageCur(mArcResAcc);
        mPageCur.initLayout();
        mSelectCur = CCur18(CUICfManager_getArcResourceAccessor());
        mSelectCur.initLayout();
        nw4r::ut::PackedFont* labelFont = getBattleFont02();
        setLayoutTextBoxFont(mpLayout, "txt_value02", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value08", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value09", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value04", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value07", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value22", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value50", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value51", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_ethvalue01", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_ethvalue02", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_ethvalue03", labelFont);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para01", BdatTouchStringCell("MNU_item", "name", 0xa), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para04", BdatTouchStringCell("MNU_item", "name", 0xd), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para08", BdatTouchStringCell("MNU_item", "name", 0x11), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para10", BdatTouchStringCell("MNU_item", "name", 0x12), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para11", BdatTouchStringCell("MNU_item", "name", 0xc), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para22", BdatTouchStringCell("MNU_item", "name", 0x13), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para50", BdatTouchStringCell("MNU_item", "name", 0x18), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para23", BdatTouchStringCell("MNU_item", "name", 0x2f), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth01", "", 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth02", "", 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth03", "", 0);
        nw4r::lyt::Pane* paneB =
            mpLayout->GetRootPane()->FindPaneByName("txt_para01", true);
        equipItemBox_cellLabelNeutralTop = PaneMatGetS16Quad(paneB, 0);
        equipItemBox_cellLabelNeutralBottom = PaneMatGetS16Quad(paneB, 1);
        equipItemBox_cellLabelMutedTop.a = equipItemBox_cellLabelNeutralTop.a;
        equipItemBox_cellLabelMutedBottom.a = equipItemBox_cellLabelNeutralBottom.a;
        nw4r::lyt::Pane* pane5 =
            mpLayout->GetRootPane()->FindPaneByName("txt_value02", true);
        equipItemBox_kind48LabelNeutralTop = PaneMatGetS16Quad(pane5, 0);
        equipItemBox_kind48LabelNeutralBottom = PaneMatGetS16Quad(pane5, 1);
        equipItemBox_kind48LabelMutedTop.a = equipItemBox_kind48LabelNeutralTop.a;
        equipItemBox_kind48LabelMutedBottom.a = equipItemBox_kind48LabelNeutralBottom.a;
        nw4r::lyt::Pane* pane79 =
            mpLayout->GetRootPane()->FindPaneByName("txt_num01", true);
        equipItemBox_sortOptionLabelNeutralTop = PaneMatGetS16Quad(pane79, 0);
        equipItemBox_sortOptionLabelNeutralBottom = PaneMatGetS16Quad(pane79, 1);
        equipItemBox_sortOptionLabelSelectedTop.a = equipItemBox_sortOptionLabelNeutralTop.a;
        equipItemBox_sortOptionLabelSelectedBottom.a = equipItemBox_sortOptionLabelNeutralBottom.a;
        equipItemBox_sortOptionLabelAltTop.a = equipItemBox_sortOptionLabelNeutralTop.a;
        equipItemBox_sortOptionLabelAltBottom.a = equipItemBox_sortOptionLabelNeutralBottom.a;
        closeEIBSortMenu();
        mArcFile = 0;
        mMemRegion.validateHeap();
        return 1;
    }
    if (mIconFile == h) {
        mIconMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100, "CEquipItemBoxTex", 1);
        CLayoutRegionScope host(&mIconMemRegion);
        void* buf2 = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mIconArcResAcc = CLibLayout::createArcResourceAccessor();
        mIconArcResAcc->Attach(buf2, "arc");
        closeEIBSortMenu();
        mIconFile = 0;
        mIconMemRegion.validateHeap();
        return 1;
    }
    if (mMesBdatFile == h) {
        void* buf3 = mMesBdatFile->getData();
        CBdat::getInstance();  // retail passes no args (r3 stale from the mMesBdatFile load)
        if (CBdat::getFP("MNU_skill") == 0) {
            CBdat::setBdatEntry(5, buf3);
        }
        equipItemBoxEquipListFilePtr = CBdat::getFP("MNU_skill");
        closeEIBSortMenu();
        mMesBdatFile = 0;
        return 1;
    }
    return 0;
}

// .sbss 0x80664920: the 24 sort-menu colour quads owned by this TU,
// in retail address order.
CColorS10 equipItemBox_sortMenuColorSrcTop(0);
CColorS10 equipItemBox_sortMenuColorSrcBottom(0);
CColorS10 equipItemBox_sortMenuTabNeutralTop(0x79, 0x49, 0x7, 0x0);
CColorS10 equipItemBox_sortMenuTabNeutralBottom(0xed, 0xcd, 0x83, 0x0);
CColorS10 equipItemBox_sortMenuTabSelectedTop(0x1a, 0x43, 0x53, 0x0);
CColorS10 equipItemBox_sortMenuTabSelectedBottom(0xc4, 0xe8, 0xeb, 0x0);
CColorS10 equipItemBox_sortMenuTabColor2Top(0x74, 0x54, 0x1d, 0x0);
CColorS10 equipItemBox_sortMenuTabColor2Bottom(0xd5, 0xb9, 0x78, 0x0);
CColorS10 equipItemBox_sortMenuTabColor3Top(0x3d, 0x68, 0x78, 0x0);
CColorS10 equipItemBox_sortMenuTabColor3Bottom(0xc4, 0xe8, 0xeb, 0x0);
CColorS10 equipItemBox_cellLabelNeutralTop(0);
CColorS10 equipItemBox_cellLabelNeutralBottom(0);
CColorS10 equipItemBox_cellLabelMutedTop(0x80, 0x80, 0x80, 0x0);
CColorS10 equipItemBox_cellLabelMutedBottom(0x80, 0x80, 0x80, 0x0);
CColorS10 equipItemBox_kind48LabelNeutralTop(0);
CColorS10 equipItemBox_kind48LabelNeutralBottom(0);
CColorS10 equipItemBox_kind48LabelMutedTop(0xff, 0xff, 0xfa, 0x0);
CColorS10 equipItemBox_kind48LabelMutedBottom(0x80, 0x80, 0x80, 0x0);
CColorS10 equipItemBox_sortOptionLabelNeutralTop(0);
CColorS10 equipItemBox_sortOptionLabelNeutralBottom(0);
CColorS10 equipItemBox_sortOptionLabelSelectedTop(0x12, 0xa3, 0xe7, 0x0);
CColorS10 equipItemBox_sortOptionLabelSelectedBottom(0xff, 0xff, 0xff, 0x0);
CColorS10 equipItemBox_sortOptionLabelAltTop(0xb3, 0x9, 0xc0, 0x0);
CColorS10 equipItemBox_sortOptionLabelAltBottom(0xff, 0xff, 0xff, 0x0);
BdatHeader* equipItemBoxEquipListFilePtr;
