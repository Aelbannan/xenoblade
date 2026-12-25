
#include <stdio.h>
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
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
#include "kyoshin/CUICfManager.hpp"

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

// Fills the cells with the items of a category. For crystals it also looks up the equipment they are set in and its
// owner; for weapons and armour whether the character can wear them.
void CEquipItemGrid::rebuildEIBGridPage(u8 kind, u8 pcId, u8 hi) {
    count = 0;
    mPcId = pcId;
    for (u16 i = 0; i < 0x400; i++) {
        mItems[i] = CEquipItemData();
        mPageRows[i] = 6;
    }
    int total = CItemBlock::countKindSlots(kind);
    u16 id = 0;
    for (; id < total; id++) {
        CItemData* obj = CItemBlock::getKindItem(kind, id);
        if (obj == nullptr || obj->mBits == 0) continue;
        CEquipItemData* cell = &mItems[count++];
        cell->id = id;
        if (kind == ITEM_KIND_GEM) {
            // A crystal: find the equipment it is set in and who wears that.
            u32 cats[6] = {ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
            for (u8 k = 0; k < 6; k++) {
                u8 slotCat = cats[k];
                u16 slotCount = CItemBlock::countKindSlots(slotCat);
                for (u16 m = 0; m < slotCount; m++) {
                    CItemData* equip = CItemBlock::getKindItem(slotCat, m);
                    if (equip != nullptr && equip->mBits != 0) {
                        int numSlots = equip->getImpl()->getSlotNum(equip);
                        for (u8 p = 0; p < numSlots; p++) {
                            s16 gemId = equip->getImpl()->getSlotGemId(equip, p);
                            if (gemId != -1 && gemId == cell->id) {
                                cell->mEquipped = 2;
                                for (u8 q = 0; q < getPartyCount(); q++) {
                                    u8 pc = getPartyPcId(q);
                                    cf::CtrlObjectParamEntry* chara = cf::CtrlObjectParamWork::getCharEntry(pc);
                                    s16 equipCheck = 0;
                                    switch (slotCat) {
                                    case ITEM_KIND_WEAPON: equipCheck = chara->equip.items[5]; break;
                                    case ITEM_KIND_HEAD: equipCheck = chara->equip.items[0]; break;
                                    case ITEM_KIND_BODY: equipCheck = chara->equip.items[1]; break;
                                    case ITEM_KIND_ARM: equipCheck = chara->equip.items[2]; break;
                                    case ITEM_KIND_WAIST: equipCheck = chara->equip.items[3]; break;
                                    case ITEM_KIND_LEGG: equipCheck = chara->equip.items[4]; break;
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
            switch (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", obj->getSkillId())) {
            case SKILL_FITS_WEAPON:
                if (hi != ITEM_KIND_WEAPON) cell->mEquipable = 0;
                break;
            case SKILL_FITS_ARMOUR:
                if (hi == ITEM_KIND_WEAPON) cell->mEquipable = 0;
                break;
            }
        } else if (ITEM_KIND_WEAPON <= kind && kind <= ITEM_KIND_LEGG) {
            if (pcId != 0) {
                BdatHeader* table = nullptr;
                switch (kind) {
                case ITEM_KIND_WEAPON: table = ::cf::CfBdat::spItmWpnListFileData; break;
                case ITEM_KIND_HEAD: table = ::cf::CfBdat::spItmEquipListFileData; break;
                case ITEM_KIND_BODY: table = ::cf::CfBdat::spItmEquipListFileData; break;
                case ITEM_KIND_ARM: table = ::cf::CfBdat::spItmEquipListFileData; break;
                case ITEM_KIND_WAIST: table = ::cf::CfBdat::spItmEquipListFileData; break;
                case ITEM_KIND_LEGG: table = ::cf::CfBdat::spItmEquipListFileData; break;
                }
                char buf[0x20];
                if (kind == ITEM_KIND_WEAPON) {
                    sprintf(buf, "equip_pc%d", pcId);
                } else {
                    sprintf(buf, "pc%d", pcId);
                }
                if (BdatGetU8Direct(table, buf, BdatGetItemId(obj->mBits >> 20)) != 0) cell->mEquipable = 1;
                if (kind == ITEM_KIND_WEAPON && pcId == 0xb && (obj->mBits >> 20) == 0x4c) cell->mEquipable = 1;
                if (kind != ITEM_KIND_WEAPON) {
                    // Heavy and medium armor need their equip skill.
                    BdatHeader* armors = ::cf::CfBdat::spItmEquipListFileData;
                    u8 armType = BdatGetU8Direct(armors, "arm_type", BdatGetItemId(obj->mBits >> 20));
                    cf::CActorParamStatusTable* status = &cf::CtrlObjectParamWork::getCharEntry(pcId)->mStatusTable;
                    if (armType == ARM_TYPE_HEAVY) {
                        if (!status->TestBit(0x85)) cell->mEquipable = 0;
                    } else if (armType == ARM_TYPE_MEDIUM) {
                        if (!status->TestBit(0x84)) cell->mEquipable = 0;
                    }
                }
            }
            for (u8 q = 0; q < getPartyCount(); q++) {
                u8 pc = getPartyPcId(q);
                cf::CtrlObjectParamEntry* chara = cf::CtrlObjectParamWork::getCharEntry(pc);
                s16 equipCheck = 0;
                switch (kind) {
                case ITEM_KIND_WEAPON: equipCheck = chara->equip.items[5]; break;
                case ITEM_KIND_HEAD: equipCheck = chara->equip.items[0]; break;
                case ITEM_KIND_BODY: equipCheck = chara->equip.items[1]; break;
                case ITEM_KIND_ARM: equipCheck = chara->equip.items[2]; break;
                case ITEM_KIND_WAIST: equipCheck = chara->equip.items[3]; break;
                case ITEM_KIND_LEGG: equipCheck = chara->equip.items[4]; break;
                }
                if (equipCheck == cell->id) {
                    cell->mEquipped = 1;
                    cell->mOwnerPc = pc;
                    break;
                }
            }
        }
        cell->mKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep", obj->mBits >> 20) == 1 ? 1 : 0;
        if (getGameFlag(FLAG_GAME_CLEAR)) cell->mKeep = 0;
    }
    // Page count = items / 30 rounded up, at least one page.
    if (cat != kind) {
        float fdiv = (float)count / 30.0f;
        cat = kind;
        int rows = (int)fdiv;
        float frac = fdiv - (float)rows;
        if (0.0f != frac) rows++;
        mPageCount = rows;
        if (mPageCount == 0) mPageCount = 1;
        idx = 0;
    }
    if (kind == ITEM_KIND_WEAPON || kind == ITEM_KIND_GEM || kind == ITEM_KIND_HEAD || kind == ITEM_KIND_BODY || kind == ITEM_KIND_ARM ||
        kind == ITEM_KIND_WAIST || kind == ITEM_KIND_LEGG) {
        // Mark the slots over the limit and set the visible rows of each page.
        int slots = CItemBlock::countKindSlots(kind);
        int cap = CItemBlock::getSlotCount(kind);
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

// Pages for the slots of the category, at most 10.
u8 CEquipItemGrid::countEIBPages() {
    f32 pages = (f32)(int)CItemBlock::countKindSlots(cat);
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

// Previous page; the last before the first.
void CEquipItemGrid::eibGridPrev() {
    idx--;
    if (idx < 0) {
        idx = mPageCount - 1;
    }
}

// id of the item in the cell, -1 when it is empty.
s16 CEquipItemGrid::getEIBItemId(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(cat, item->id);
        if (obj && obj->mBits) {
            return item->id;
        }
    }
    return -1;
}

// Item number of the cell, 0 when it is empty.
u16 CEquipItemGrid::getEIBItemKind(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CItemData* obj = CItemBlock::getKindItem(cat, mItems[offset].id);
        if (obj && obj->mBits) {
            return obj->mBits >> 20;
        }
    }
    return 0;
}

// The item of the cell, 0 when it is empty.
CItemData* CEquipItemGrid::getEIBItemObj(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CItemData* obj = CItemBlock::getKindItem(cat, mItems[offset].id);
        if (obj && obj->mBits) {
            return obj;
        }
    }
    return nullptr;
}

// What the cell shows on its icon: -1 worn or set, -2 all crystal slots full, -3 a free crystal slot, 0 nothing.
s8 CEquipItemGrid::chkEIBEquip(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(cat, item->id);
        if (obj != nullptr && obj->mBits != 0) {
            switch (cat) {
            case ITEM_KIND_WEAPON:
            case ITEM_KIND_HEAD:
            case ITEM_KIND_BODY:
            case ITEM_KIND_ARM:
            case ITEM_KIND_WAIST:
            case ITEM_KIND_LEGG: {
                u8 count = (u8)obj->getImpl()->getSlotNum(obj);
                if (count != 0) {
                    for (u8 i = 0; i < count; i++) {
                        if ((s16)obj->getImpl()->getSlotGemId(obj, i) == -1) {
                            CItemRec* entry = obj->getImpl()->getSlotGem(obj, i);
                            if (entry != nullptr && (entry->mSlotBits & 1) != 0) {
                                return -3;
                            }
                        }
                    }
                    return -2;
                }
                return item->mEquipped ? -1 : 0;
            }
            case ITEM_KIND_GEM:
                return item->mEquipped ? -1 : 0;
            }
        }
    }
    return 0;
}

// mEquipped of the cell, 0 when it is empty.
u8 CEquipItemGrid::getEIBEquipped(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(cat, item->id);
        if (obj && obj->mBits) {
            return item->mEquipped;
        }
    }
    return 0;
}

// mGemSlot of the cell, 0 when it is empty.
u8 CEquipItemGrid::getEIBGemSlot(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(cat, item->id);
        if (obj && obj->mBits) {
            return item->mGemSlot;
        }
    }
    return 0;
}

// mEquipable of the cell, 0 when it is empty.
u32 CEquipItemGrid::getEIBEquipable(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(cat, item->id);
        if (obj && obj->mBits) {
            return item->mEquipable;
        }
    }
    return 0;
}

// mOverLimit of the cell.
u32 CEquipItemGrid::getEIBOverLimit(u32 index) {
    u16 off = idx * 30 + (int)index;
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

// mOwnerPc of the cell, 0 when it is empty.
u8 CEquipItemGrid::getEIBOwner(u16 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(cat, item->id);
        if (obj && obj->mBits) {
            return item->mOwnerPc;
        }
    }
    return 0;
}

// Name of the item, for crystals with the rank behind it. 0 for an empty cell.
char* CEquipItemGrid::fmtEIBItemName(u32 index) {
    u16 offset = idx * 0x1e + index;
    if (offset < count) {
        CItemData* obj = CItemBlock::getKindItem(cat, mItems[offset].id);
        if (obj != nullptr) {
            if (obj->mBits != 0) {
                sprintf(&mCellName[0], "%s",
                        obj->getImpl()->getName(obj));
                if (cat == ITEM_KIND_GEM) {
                    u32 v = obj->getImpl()->getRank(obj);
                    char* str = BdatTouchStringCell("MNU_item", "name", 0x1e - ((u8)v - 1));
                    sprintf(&mCellName[0], "%s%s", &mCellName[0], str);
                }
                return &mCellName[0];
            }
        }
    }
    return nullptr;
}

// Sorts by the category's base order, then by the order picked in the sort menu.
void CEquipItemGrid::sortEIBGridByPage() {
    sortEIBGridByCat(cat);
    u8 page = (u8)CItemBlock::getSortType(cat);
    switch (cat) {
    case ITEM_KIND_WEAPON:
        sortEIBByFlags();
        switch (page) {
        case ITEM_SORT_AGE:
            sortEIBByNameMode(1);
            break;
        case WEAPON_SORT_DAMAGE:
            sortEIBFlagAsc(); sortEIBBySlotNum(); sortEIBByProg();
            sortEIBByNameMode(1);
            break;
        case WEAPON_SORT_CRITICAL_RATE:
            sortEIBFlagAsc(); sortEIBBySlotNum(); sortEIBByProg();
            sortEIBByAttLev(); sortEIBByNameMode(1);
            break;
        case WEAPON_SORT_GUARD_RATE:
            sortEIBFlagAsc(); sortEIBBySlotNum(); sortEIBByProg();
            sortEIBByGrdRate(); sortEIBByNameMode(1);
            break;
        case WEAPON_SORT_GEMS_LAST:
            sortEIBByProg(); sortEIBBySlotNum(); sortEIBFlagDesc();
            sortEIBByNameMode(1);
            break;
        case WEAPON_SORT_GEMS_FIRST:
            sortEIBByProg(); sortEIBBySlotNum(); sortEIBFlagAsc();
            sortEIBByNameMode(1);
            break;
        case WEAPON_SORT_PRICE:
            sortEIBByCount();
            break;
        }
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        sortEIBByFlags();
        switch (page) {
        case ARMOUR_SORT_PHYSICAL_DEFENCE:
            sortEIBByArmType(ARM_TYPE_LIGHT);
            sortEIBByArmType(ARM_TYPE_MEDIUM);
            sortEIBByArmType(ARM_TYPE_HEAVY);
            sortEIBFlagAsc(); sortEIBBySlotNum(); sortEIBByArmPhy();
            break;
        case ARMOUR_SORT_ETHER_DEFENCE:
            sortEIBByArmType(ARM_TYPE_LIGHT);
            sortEIBByArmType(ARM_TYPE_MEDIUM);
            sortEIBByArmType(ARM_TYPE_HEAVY);
            sortEIBFlagAsc(); sortEIBBySlotNum(); sortEIBByArmEth();
            break;
        case ARMOUR_SORT_LIGHT_FIRST:
            sortEIBFlagAsc(); sortEIBBySlotNum(); sortEIBByArmPhy();
            sortEIBByArmType(ARM_TYPE_HEAVY);
            sortEIBByArmType(ARM_TYPE_MEDIUM);
            sortEIBByArmType(ARM_TYPE_LIGHT);
            break;
        case ARMOUR_SORT_MEDIUM_FIRST:
            sortEIBFlagAsc(); sortEIBBySlotNum(); sortEIBByArmPhy();
            sortEIBByArmType(ARM_TYPE_HEAVY);
            sortEIBByArmType(ARM_TYPE_LIGHT);
            sortEIBByArmType(ARM_TYPE_MEDIUM);
            break;
        case ARMOUR_SORT_HEAVY_FIRST:
            sortEIBFlagAsc(); sortEIBBySlotNum(); sortEIBByArmPhy();
            sortEIBByArmType(ARM_TYPE_MEDIUM);
            sortEIBByArmType(ARM_TYPE_LIGHT);
            sortEIBByArmType(ARM_TYPE_HEAVY);
            break;
        case ARMOUR_SORT_EVASION:
            sortEIBByArmType(ARM_TYPE_LIGHT);
            sortEIBByArmType(ARM_TYPE_MEDIUM);
            sortEIBByArmType(ARM_TYPE_HEAVY);
            sortEIBByArmPhy(); sortEIBFlagAsc(); sortEIBBySlotNum();
            sortEIBByEvaRate();
            break;
        case ARMOUR_SORT_GEMS_LAST:
            sortEIBByArmType(ARM_TYPE_LIGHT);
            sortEIBByArmType(ARM_TYPE_MEDIUM);
            sortEIBByArmType(ARM_TYPE_HEAVY);
            sortEIBByArmPhy(); sortEIBBySlotNum(); sortEIBFlagDesc();
            break;
        case ARMOUR_SORT_GEMS_FIRST:
            sortEIBByArmType(ARM_TYPE_LIGHT);
            sortEIBByArmType(ARM_TYPE_MEDIUM);
            sortEIBByArmType(ARM_TYPE_HEAVY);
            sortEIBByArmPhy(); sortEIBBySlotNum(); sortEIBFlagAsc();
            break;
        case ARMOUR_SORT_PRICE:
            sortEIBByCount();
            break;
        }
        break;
    case ITEM_KIND_GEM:
        switch (page) {
        case ITEM_SORT_AGE:
            sortEIBByFlags();
            break;
        case GEM_SORT_RANK:
            sortEIBBySkillValue(); sortEIBGridByCat(cat); sortEIBByRank();
            break;
        case GEM_SORT_WEAPON_FIRST:
            sortEIBGridByCat(cat); sortEIBBySkillValue(); sortEIBByRank();
            sortEIBBySkillAttach(SKILL_FITS_ARMOUR);
            sortEIBBySkillAttach(SKILL_FITS_ALL);
            sortEIBBySkillAttach(SKILL_FITS_WEAPON);
            break;
        case GEM_SORT_ARMOUR_FIRST:
            sortEIBGridByCat(cat); sortEIBBySkillValue(); sortEIBByRank();
            sortEIBBySkillAttach(SKILL_FITS_WEAPON);
            sortEIBBySkillAttach(SKILL_FITS_ALL);
            sortEIBBySkillAttach(SKILL_FITS_ARMOUR);
            break;
        case GEM_SORT_BOTH_FIRST:
            sortEIBGridByCat(cat); sortEIBBySkillValue(); sortEIBByRank();
            sortEIBBySkillAttach(SKILL_FITS_ARMOUR);
            sortEIBBySkillAttach(SKILL_FITS_WEAPON);
            sortEIBBySkillAttach(SKILL_FITS_ALL);
            break;
        case GEM_SORT_SKILL_1:
            sortEIBBySkillAttach(SKILL_FITS_ARMOUR);
            sortEIBBySkillAttach(SKILL_FITS_WEAPON);
            sortEIBBySkillAttach(SKILL_FITS_ALL);
            sortEIBBySkillValue(); sortEIBByRank(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(1);
            break;
        case GEM_SORT_SKILL_2:
            sortEIBBySkillAttach(SKILL_FITS_ARMOUR);
            sortEIBBySkillAttach(SKILL_FITS_WEAPON);
            sortEIBBySkillAttach(SKILL_FITS_ALL);
            sortEIBBySkillValue(); sortEIBByRank(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(2);
            break;
        case GEM_SORT_SKILL_3:
            sortEIBBySkillAttach(SKILL_FITS_ARMOUR);
            sortEIBBySkillAttach(SKILL_FITS_WEAPON);
            sortEIBBySkillAttach(SKILL_FITS_ALL);
            sortEIBBySkillValue(); sortEIBByRank(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(3);
            break;
        case GEM_SORT_SKILL_4:
            sortEIBBySkillAttach(SKILL_FITS_ARMOUR);
            sortEIBBySkillAttach(SKILL_FITS_WEAPON);
            sortEIBBySkillAttach(SKILL_FITS_ALL);
            sortEIBBySkillValue(); sortEIBByRank(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(4);
            break;
        case GEM_SORT_SKILL_5:
            sortEIBBySkillAttach(SKILL_FITS_ARMOUR);
            sortEIBBySkillAttach(SKILL_FITS_WEAPON);
            sortEIBBySkillAttach(SKILL_FITS_ALL);
            sortEIBBySkillValue(); sortEIBByRank(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(5);
            break;
        case GEM_SORT_SKILL_6:
            sortEIBBySkillAttach(SKILL_FITS_ARMOUR);
            sortEIBBySkillAttach(SKILL_FITS_WEAPON);
            sortEIBBySkillAttach(SKILL_FITS_ALL);
            sortEIBBySkillValue(); sortEIBByRank(); sortEIBGridByCat(cat);
            sortEIBBySkillCategory(6);
            break;
        case GEM_SORT_PRICE:
            sortEIBByCount();
            break;
        }
        break;
    }
}

// name-guess: exchanges two cells through three copies, as the original does in every sort.
static void swapEIBCells(CEquipItemData& a, CEquipItemData& b) {
    CEquipItemData saved(a);
    a = CEquipItemData(b);
    b = CEquipItemData(saved);
}

// name-guess: price factor of a crystal's rank.
inline float getCrystalRankRate(u8 rank) {
    float rates[7] = {0.0f, 1.0f, 1.2f, 1.5f, 1.8f, 2.0f, 2.5f};
    return rates[rank];
}

// Price of an item: crystals by skill and rank, category 9 by a quarter of each of its four skills, weapons and
// armour with a fifth more for every crystal slot.
u32 CEquipItemGrid::calcEIBCountKey(CItemData* item) {
    u16 kind = item->getId();
    u16 type = item->getKind();
    u16 key = BdatGetItemId(kind);
    u32 result = 0;

    if (type == ITEM_KIND_GEM) {
        key = item->getSkillId();
        u8 rank = item->getRank();
        u32 price = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "money", key);
        float rate = getCrystalRankRate(rank);
        result = price * rate;
    } else if (type == ITEM_KIND_CRYSTAL) {
        u8 rank = item->getRank();
        for (u8 i = 0; i < 4; i++) {
            u16 skill = item->getImpl()->getSlotSkillId(item, i);
            if (skill != 0) {
                u16 price = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "money", skill);
                float rate = getCrystalRankRate(rank);
                result += 0.25f * (price * rate);
            }
        }
    } else if (ITEM_KIND_WEAPON <= type && type <= ITEM_KIND_LEGG) {
        result = BdatGetU16Direct(LookupItemTypeTable(kind), "money", key);
        float scale = 1.0f;
        u8 count = item->getImpl()->getSlotNum(item);
        while (count-- != 0) scale += 0.2f;
        result *= scale;
    } else {
        result = BdatGetU16Direct(LookupItemTypeTable(kind), "money", key);
    }
    return result * 10;
}

// name-guess: CEquipItemGrid::getEIBJewelKey
// Not in the retail image (nothing calls it). Its two column names "rankType" and "jwl_slot" are left in the string pool
// between "money" of calcEIBCountKey and "category" of sortEIBBySkillCategory. Sort key of rank type and crystal slots.
u32 CEquipItemGrid::getEIBJewelKey(CItemData* item) {
    u32 word = item->mBits;
    u8 rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", word >> 20);
    u8 slots = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "jwl_slot", BdatGetItemId(word >> 20));
    return rank * 10 + slots;
}

// Base order of a category: crystals by skill, category 9 by kind and element, all others by item number.
void CEquipItemGrid::sortEIBGridByCat(u32 cat) {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            u16 kindB;
            CItemData* objA = CItemBlock::getKindItem(this->cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(this->cat, b->id);
            if (cat == ITEM_KIND_GEM) {
                u16 keyB = objB->getImpl()->getSkillId(objB);
                u16 keyA = objA->getImpl()->getSkillId(objA);
                if (keyA > keyB) {
                    swapEIBCells(*a, *b);
                    swapped = 1;
                }
            } else if (cat == ITEM_KIND_CRYSTAL) {
                u32 kA = objA->IsKind9State2();
                u32 kB = objB->IsKind9State2();
                if ((u16)objA->getImpl()->isCylinder(objA) != 0) {
                    kA = 0;
                }
                if ((u16)objB->getImpl()->isCylinder(objB) != 0) {
                    kB = 0;
                }
                if (kA != 0 || kB != 0) {
                    if (kA > kB) {
                        swapEIBCells(*a, *b);
                        swapped = 1;
                    }
                } else if ((u32)((objA->mAttrBits >> 2) & 0x3F) > (u32)((objB->mAttrBits >> 2) & 0x3F)) {
                    swapEIBCells(*a, *b);
                    swapped = 1;
                }
            } else {
                // Default: ascending item id.
                kindB = objB->mBits >> 20;
                int idA = BdatGetItemId(objA->mBits >> 20);
                if (idA > BdatGetItemId(kindB)) {
                    swapEIBCells(*a, *b);
                    swapped = 1;
                }
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort the entries ascending by the item record's +4 flag
// halfword (sort key). Sibling of sortEIBByEvaRate's name-byte sort.
void CEquipItemGrid::sortEIBByFlags() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            if (objA->mAge > objB->mAge) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort the entries ascending by calcEIBCountKey's per-item key
// (unsigned compare). Same 5-copy chained swap as sortEIBByFlags.
void CEquipItemGrid::sortEIBByCount() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            if (calcEIBCountKey(objA) < calcEIBCountKey(objB)) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest rank first.
void CEquipItemGrid::sortEIBByRank() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            u16 keyB = objB->getRank();
            if (objA->getRank() < keyB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Puts the gems whose skill has this category first.
void CEquipItemGrid::sortEIBBySkillCategory(int category) {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            u16 keyA = objA->getImpl()->getSkillId(objA);
            u16 keyB = objB->getImpl()->getSkillId(objB);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", keyA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", keyB);
            u32 eqA = (valA == category);
            u32 eqB = (valB == category);
            if (eqA < eqB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Puts the gems whose skill fits this place first.
void CEquipItemGrid::sortEIBBySkillAttach(int attach) {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            u16 keyA = objA->getImpl()->getSkillId(objA);
            u16 keyB = objB->getImpl()->getSkillId(objB);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", keyA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", keyB);
            u32 eqA = (valA == attach);
            u32 eqB = (valB == attach);
            if (eqA < eqB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Sorts by progress, highest first.
void CEquipItemGrid::sortEIBByProg() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            double keyA = getEIBMaxDamage(objA);
            double keyB = getEIBMaxDamage(objB);
            if (keyA < keyB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Most crystal slots first.
void CEquipItemGrid::sortEIBBySlotNum() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            u16 keyB = objB->getImpl()->getSlotNum(objB);
            u16 keyA = objA->getImpl()->getSlotNum(objA);
            if (keyA < keyB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Items with set crystals first.
void CEquipItemGrid::sortEIBFlagAsc() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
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

// Items with set crystals last.
void CEquipItemGrid::sortEIBFlagDesc() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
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

// Dual-mode bubble sort over the entries keyed by getEIBEquipChara's
// name-table key. mode 0: ascending u8-key sort; other: move entries whose
// key equals mPcId byte toward the front (one swap per pass).
void CEquipItemGrid::sortEIBByNameMode(u32 mode) {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            u8 keyA = getEIBEquipChara(objA);
            u8 keyB = getEIBEquipChara(objB);
            if (mode != 0) {
                if ((keyA == mPcId) < (keyB == mPcId)) {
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
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            BdatHeader* wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levA = BdatGetU8Direct(wpn, "att_lev", BdatGetItemId(objA->mBits >> 20));
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levB = BdatGetU8Direct(wpn, "att_lev", BdatGetItemId(objB->mBits >> 20));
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
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            BdatHeader* wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levA = BdatGetU8Direct(wpn, "grd_rate", BdatGetItemId(objA->mBits >> 20));
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levB = BdatGetU8Direct(wpn, "grd_rate", BdatGetItemId(objB->mBits >> 20));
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
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            u16 kindA = BdatGetItemId(objA->mBits >> 20);
            u16 kindB = BdatGetItemId(objB->mBits >> 20);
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
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            u16 kindA = BdatGetItemId(objA->mBits >> 20);
            u16 kindB = BdatGetItemId(objB->mBits >> 20);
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
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            u16 kindA = BdatGetItemId(objA->mBits >> 20);
            u16 kindB = BdatGetItemId(objB->mBits >> 20);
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
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            u16 kindA = BdatGetItemId(objA->mBits >> 20);
            u16 kindB = BdatGetItemId(objB->mBits >> 20);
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

// Highest skill value first.
void CEquipItemGrid::sortEIBBySkillValue() {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(cat, a->id);
            CItemData* objB = CItemBlock::getKindItem(cat, b->id);
            u32 keyA = objA->getImpl()->getSkillValue(objA);
            u32 keyB = objB->getImpl()->getSkillValue(objB);
            if ((u8)keyA < (u8)keyB) {
                swapEIBCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest damage of the weapon. With flag 4 it grows with the level of character 1, up to 999.
double CEquipItemGrid::getEIBMaxDamage(CItemData* item) {
    BdatHeader* g = ::cf::CfBdat::spItmWpnListFileData;
    u16 kind = BdatGetItemId(item->mBits >> 20);
    u16 result = BdatGetU16Direct(g, "dmg_hi", kind);
    u8 flags = BdatGetU8Direct(g, "flag", kind);
    if (flags & 4) {
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
        u16 n = obj->getTableLevel();
        result = 1.5f * (f32)(int)(result * n);
        if (result >= 0x3E7) result = 0x3E7;
    }
    return (f32)result;
}

// Whether a crystal is set in one of the slots.
u32 CEquipItemGrid::hasEIBSlotFlag(CItemData* item) {
    u16 count = item->getImpl()->getSlotNum(item);
    for (u8 i = 0; i < count; i++) {
        CItemRec* entry =
                item->getImpl()->getSlotGem(item, i);
        if (entry != nullptr && (entry->mSlotBits & 1) != 0) {
            return 1;
        }
    }
    return 0;
}

// Character that can use the item, from the columns "equip_pc1" to "equip_pc10".
u8 CEquipItemGrid::getEIBEquipChara(CItemData* item) {
    BdatHeader* weaponTable = ::cf::CfBdat::spItmWpnListFileData;
    u16 kind = BdatGetItemId(item->mBits >> 20);
    for (u8 i = 1; i <= 10; i++) {
        char buf[0x28];
        sprintf(buf, "equip_pc%d", i);
        if (BdatGetU8Direct(weaponTable, buf, kind)) {
            return i;
        }
    }
    // Item 0x4C belongs to character 11.
    return (kind == 0x4C) ? 0xB : 0;
}

CEIBCur::CEIBCur(nw4r::lyt::ArcResourceAccessor* arcResAcc)
    : mArcResAcc(arcResAcc), mpLayout(nullptr), mpAnimTrans0(nullptr), mpAnimTrans1(nullptr), mActive(0), mVisible(0) {}

CEIBCur::~CEIBCur() {}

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
    mpLayout->UnbindAllAnimation();
    Idle();
}

// Moves the animation of the cursor on.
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
    mpLayout->Animate(0);
}

void CEIBCur::Draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mpLayout == nullptr) return;
    if (mActive == 0) return;
    drawLayout(mpLayout, drawInfo, 0, 1);
}

void CEIBCur::Reset() {
    mActive = 0;
    mpAnimTrans0 = nullptr;
    mpAnimTrans1 = nullptr;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

void CEIBCur::StepAnim() {
    if (advanceAnimTransform(mpAnimTrans1, 1.0f) != 0) {
        mVisible = 0;
        Idle();
    }
}

// Goes back to the loop animation.
void CEIBCur::Idle() {
    mpLayout->UnbindAnimation(mpAnimTrans1);
    mpLayout->BindAnimation(mpAnimTrans0);
    mpLayout->SetAnimationEnable(mpAnimTrans0, true);
    mpAnimTrans0->SetFrame(0.0f);
    mpLayout->Animate(0);
}

CEIBPageCur::CEIBPageCur(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CEIBCur(arcResAcc) {}

CEIBPageCur::~CEIBPageCur() {}

// Creates the page arrows and puts them beside the grid.
void CEIBPageCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs09.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs09_roop.brlan");

    nw4r::math::VEC3 vec1(368.0f, -17.0f, 0.0f);
    nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName("pic_pgarw_r", true);
    pane1->SetTranslate(vec1);

    nw4r::math::VEC3 vec2(129.0f, -17.0f, 0.0f);
    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("pic_pgarw_l", true);
    pane2->SetTranslate(vec2);

    mpLayout->UnbindAllAnimation();
    Idle();
}

// Creates all windows closed and clears the sort order of the seven categories.
CEquipItemBox::CEquipItemBox()
    : mArcFile(nullptr), mIconFile(nullptr), mMesBdatFile(nullptr), mArcResAcc(nullptr), mIconArcResAcc(nullptr), mpLayout(nullptr), mAnimIn(nullptr),
      mOpen(0), mState(EIB_STATE_IDLE), mReady(0), mIdle(1), mCellCur(nullptr), mPageCur(nullptr), mSelectCur(nullptr), mSysWin1(0),
      mSysWin2(0), mCursorCol(0), mCursorRow(0), unk_1f6(0), unk_1fa(0), mEquipTarget(0), mEquipChanged(0), mpItemBoxInfo(nullptr),
      mTabCount(0), mTabIndex(0), mSysWinChoice(0), mInSlotSelect(0), mSlotRow(0), mSlotCol(0), unk_378(0), mSortCursor(0),
      mSortTop(0), mDrawCursor(1), mIsEquipKept(0), mFocusItem(nullptr) {
    memset(mTabCategories, 0, 6);
    mSortMenu = CSortMenu();
    {
        CSysWin sysWin(2);
        mSysWin1 = sysWin;
    }
    {
        CSysWin sysWin(0);
        mSysWin2 = sysWin;
    }
    ItemBlockSetDefaultFlags();
    mGrid = CEquipItemGrid();
    equipItemBoxSkillTextTable = nullptr;
    CItemBlock::setSortType(ITEM_KIND_WEAPON, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_HEAD, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_BODY, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_ARM, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_WAIST, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_LEGG, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_GEM, ITEM_SORT_AGE);
}

CEquipItemBox::~CEquipItemBox() {}

// Loads the two archives and the text table.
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

// Steps the state of the box, its cursors and its windows.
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
            if (mSysWin1.isIdle() != 0) {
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

// Draws the box, its sort menu, cursors and windows.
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

void CEquipItemBox::closeEIBBox() {
    CBdat::clearEntry(5);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    closeFileHandle(&mMesBdatFile);
    mOpen = 0;
    if (mpLayout) {
        delete mpLayout;
        mpLayout = nullptr;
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

// Whether the box and all its windows are loaded.
int CEquipItemBox::eibWindowsReady() {
    if (mSortMenu.IsReady() == 0) return 0;
    if (mSysWin1.isReady() == 0) return 0;
    if (mSysWin2.isReady() != 0) return mReady;
    return 0;
}

int CEquipItemBox::getEIBOpenFlag() { return mOpen; }

int CEquipItemBox::isEIBIdle() { return mIdle; }

// Whether something lies over the box: a question, the crystal slots, the description or the sort menu.
int CEquipItemBox::eibInputBlocked() {
    if (mSysWin1.isOpened() != 0) return 1;
    if (mInSlotSelect != 0) return 1;
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    if (pane != nullptr && pane->IsVisible() != 0) return 1;
    return mSortMenu.IsOpen();
}

int CEquipItemBox::eibMenuBusy() {
    if (mSysWin1.isOpened() != 0) {
        return 1;
    }
    return mSortMenu.IsOpen();
}

int CEquipItemBox::isEIBInSlotSelect() { return mInSlotSelect; }

// Whether a message window is open.
int CEquipItemBox::eibSysWinBusy() {
    if (mSysWin1.isOpened() != 0) {
        return 1;
    }
    return mSysWin2.isOpened();
}

// Opens the item box.
void CEquipItemBox::openEIBBox() {
    if (mState != EIB_STATE_IDLE) return;
    mState = EIB_STATE_ENTRY;
    mIdle = 0;
    mEquipChanged = 0;
    fillEIBSortMenu();
    mOpen = 1;
    playUISound(0x6d);
}

// Starts to close the box, unless the sort menu is open.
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
    if (pane != nullptr) {
        pane->SetVisible(false);
        unk_378 = 0;
    }
}

void CEquipItemBox::eibNavLeft() {
    if (mSysWin2.isOpened() != 0) return;

    if (mSysWin1.isOpened() != 0) {
        if (mSysWin1.isIdle() == 0) return;
        mSysWinChoice--;
        if (mSysWinChoice < 0) mSysWinChoice = 1;
        updateEIBCursorPos();
        playUISound(1);
        return;
    }

    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() == 0) return;
        mSortMenu.CursorUp();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mSelectCur.setRootPaneTranslate(&pos);
    } else {
        if (mInSlotSelect != 0) {
            // The previous column whose slot holds a crystal, going round at the end.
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
            nw4r::math::VEC3 cursorPos = arr->GetPos((u8)(mSlotRow * 4 + mSlotCol));
            mSelectCur.setRootPaneTranslate(&cursorPos);
        } else {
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
        if (mSysWin1.isIdle() != 0) {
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
        nw4r::math::VEC3 cursorPos = arr->GetPos((u8)(mSlotCol + mSlotRow * 4));
        mSelectCur.setRootPaneTranslate(&cursorPos);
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
        nw4r::math::VEC3 cursorPos = arr->GetPos((u8)(mSlotCol + mSlotRow * 4));
        mSelectCur.setRootPaneTranslate(&cursorPos);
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

// Moves the cursor one to the right: in the sort menu, the crystal slots, the tabs or the grid, where it goes on to
// the next page.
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
        nw4r::math::VEC3 cursorPos = arr->GetPos((u8)(mSlotCol + mSlotRow * 4));
        mSelectCur.setRootPaneTranslate(&cursorPos);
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

// Goes to the previous page.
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

// Cancel button: closes the window on top. Without a sound when the caller has played one.
void CEquipItemBox::eibHandleSubPage(int isSilent) {
    if (mState != EIB_STATE_ACTIVE) return;
    if (mSysWin1.isOpened() != 0) {
        if (mSysWin1.isIdle() != 0) {
            mState = EIB_STATE_WAIT_SYSWIN1;
            mSysWin1.close();
            mSelectCur.SetVisible(0);
            mCellCur.mActive = 1;
            mSysWinChoice = 0;
        }
        return;
    }
    if (mSysWin2.isOpened() != 0) {
        if (mSysWin2.isIdle() != 0) {
            mSysWin2.close();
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
    if (isSilent == 0) {
        playUISound(6);
    }
}

// Confirm button: answers the question, picks the sort order, or puts the selected item on or takes it off. Asks
// first when the item is worn by another member or set elsewhere. With all slots filled, award 120 counts.
void CEquipItemBox::handleEIBConfirm() {
    if (mState != EIB_STATE_ACTIVE) return;
    if (mInSlotSelect != 0) return;
    if (mSysWin1.isOpened() != 0) {
        if (mSysWin1.isIdle() == 0) return;
        mState = EIB_STATE_WAIT_SYSWIN1;
        mSysWin1.close();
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
        CItemBlock::setSortType(mTabCategories[mTabIndex], (u8)mSortMenu.GetSelect());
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
            if (mTabCategories[mTabIndex] == ITEM_KIND_GEM) {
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
            mSysWin1.setKindContent(text0, nullptr);
            mSysWin1.setTwoTextValues(text1, text2);
            mSysWin1.applyKind(0);
            mSysWin1.open();
            mCellCur.mActive = 0;
            mSysWinChoice = 0;
            return;
        }
        u32 slot = mEquipTarget & 0xf;
        if (mTabCategories[mTabIndex] == ITEM_KIND_GEM && slot != grid->getEIBGemSlot(idx)) {
            // The crystal is set in another slot of the same member.
            mState = EIB_STATE_CONFIRM;
            char* text0 = BdatTouchStringCell("MNU_item", "name", 137);
            char* text1 = BdatTouchStringCell("MNU_item", "name", 141);
            char* text2 = BdatTouchStringCell("MNU_item", "name", 142);
            mSysWin1.setKindContent(text0, nullptr);
            mSysWin1.setTwoTextValues(text1, text2);
            mSysWin1.applyKind(0);
            mSysWin1.open();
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
    case GEM_SLOT_WEAPON_1:
    case GEM_SLOT_WEAPON_2:
    case GEM_SLOT_WEAPON_3:
        cat = ITEM_KIND_WEAPON;
        break;
    case GEM_SLOT_HEAD:
        cat = ITEM_KIND_HEAD;
        break;
    case GEM_SLOT_BODY:
        cat = ITEM_KIND_BODY;
        break;
    case GEM_SLOT_ARM:
        cat = ITEM_KIND_ARM;
        break;
    case GEM_SLOT_WAIST:
        cat = ITEM_KIND_WAIST;
        break;
    case GEM_SLOT_LEGG:
        cat = ITEM_KIND_LEGG;
        break;
    }
    if (slot == GEM_SLOT_WEAPON_2) {
        gemSlot = 1;
    } else if (slot == GEM_SLOT_WEAPON_3) {
        gemSlot = 2;
    } else {
        gemSlot = 0;
    }
    cf::CtrlObjectParamEntry* entry =
        cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(member));
    if (member < 3) {
        u32 searchTypes[3] = {0x10, 0x100000, 0x200000};
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(searchTypes[member], 0);
        if (holder.get()->mObjList.mCount >= 1) {
            cf::CfObjEnumList::sObjInfo* info = holder.get()->getEntryAt(0);
            if (info->object != nullptr) {
                getCfObjectPc(info->object);
                if (type != ITEM_KIND_GEM) {
                    switch (type) {
                    case ITEM_KIND_WEAPON:
                        entry->setEquipSlot5(itemId);
                        break;
                    case ITEM_KIND_HEAD:
                        entry->setEquipSlot0(itemId);
                        break;
                    case ITEM_KIND_BODY:
                        entry->setEquipSlot1(itemId);
                        break;
                    case ITEM_KIND_ARM:
                        entry->setEquipSlot2(itemId);
                        break;
                    case ITEM_KIND_WAIST:
                        entry->setEquipSlot3(itemId);
                        break;
                    case ITEM_KIND_LEGG:
                        entry->setEquipSlot4(itemId);
                        break;
                    }
                    entry->syncParamFromActor();
                    playUISound(18);
                    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
                    if (pane != nullptr) {
                        pane->SetVisible(false);
                        unk_378 = 0;
                    }
                } else {
                    s16 pieceId = -1;
                    switch (cat) {
                    case ITEM_KIND_WEAPON:
                        pieceId = entry->equip.items[5];
                        break;
                    case ITEM_KIND_HEAD:
                        pieceId = entry->equip.items[0];
                        break;
                    case ITEM_KIND_BODY:
                        pieceId = entry->equip.items[1];
                        break;
                    case ITEM_KIND_ARM:
                        pieceId = entry->equip.items[2];
                        break;
                    case ITEM_KIND_WAIST:
                        pieceId = entry->equip.items[3];
                        break;
                    case ITEM_KIND_LEGG:
                        pieceId = entry->equip.items[4];
                        break;
                    }
                    CItemData* piece = CItemBlock::getKindItem(cat, pieceId);
                    if (piece != nullptr && piece->mBits != 0) {
                        piece->getImpl()->setSlotGemId(piece, gemSlot, itemId);
                    }
                    playUISound(20);
                    countPlayAward(119);
                }
                mEquipChanged = 1;
            }
        }
    } else {
        if (type != ITEM_KIND_GEM) {
            switch (type) {
            case ITEM_KIND_WEAPON:
                entry->setEquipSlot5(itemId);
                break;
            case ITEM_KIND_HEAD:
                entry->setEquipSlot0(itemId);
                break;
            case ITEM_KIND_BODY:
                entry->setEquipSlot1(itemId);
                break;
            case ITEM_KIND_ARM:
                entry->setEquipSlot2(itemId);
                break;
            case ITEM_KIND_WAIST:
                entry->setEquipSlot3(itemId);
                break;
            case ITEM_KIND_LEGG:
                entry->setEquipSlot4(itemId);
                break;
            }
            entry->syncParamFromActor();
            playUISound(18);
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
            if (pane != nullptr) {
                pane->SetVisible(false);
                unk_378 = 0;
            }
        } else {
            s16 pieceId = -1;
            switch (cat) {
            case ITEM_KIND_WEAPON:
                pieceId = entry->equip.items[5];
                break;
            case ITEM_KIND_HEAD:
                pieceId = entry->equip.items[0];
                break;
            case ITEM_KIND_BODY:
                pieceId = entry->equip.items[1];
                break;
            case ITEM_KIND_ARM:
                pieceId = entry->equip.items[2];
                break;
            case ITEM_KIND_WAIST:
                pieceId = entry->equip.items[3];
                break;
            case ITEM_KIND_LEGG:
                pieceId = entry->equip.items[4];
                break;
            }
            CItemData* piece = CItemBlock::getKindItem(cat, pieceId);
            if (piece != nullptr && piece->mBits != 0) {
                piece->getImpl()->setSlotGemId(piece, gemSlot, itemId);
            }
            playUISound(20);
            countPlayAward(119);
        }
        mEquipChanged = 1;
    }
    if (getGameFlag(FLAG_AWARD + 120) == 0) {
        // Count the filled equipment and crystal slots of the current member.
        u8 cats[6] = {ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
        s16 ids[6] = {entry->equip.items[5], entry->equip.items[0], entry->equip.items[1],
                      entry->equip.items[2], entry->equip.items[3], entry->equip.items[4]};
        u8 filled = 0;
        for (u8 i = 0; i < 6; i++) {
            CItemData* item = CItemBlock::getKindItem(cats[i], ids[i]);
            if (item == nullptr) break;
            u8 n = item->getImpl()->getSlotNum(item);
            for (u8 k = 0; k < n; k++) {
                if ((s16)item->getImpl()->getSlotGemId(item, k) != -1) {
                    filled++;
                } else {
                    CItemRec* rec = item->getImpl()->getSlotGem(item, k);
                    if (rec != nullptr && (rec->mSlotBits & 1)) {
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

// Closes the message shown over the crystal slots.
void CEquipItemBox::stepEIBSysWin2() {
    if (mInSlotSelect != 0 && mSysWin2.isOpened() != 0
        && mSysWin2.isIdle() != 0) {
        mSysWin2.close();
    }
}

// Opens the box for an equipment slot: crystals have one tab, equipment has six, and the tab of the slot is shown.
void CEquipItemBox::eibOpenPages(u32 v, CItemData* focusItem, int flag) {
    mEquipTarget = v;
    mFocusItem = focusItem;
    u32 raw;
    if (flag != 0) {
        raw = mTabCategories[mTabIndex];
    } else {
        raw = (v >> 4) & 0xF;
    }
    u8 x = (u8)raw;
    clearEIBCatList();
    if (x == 3) {
        pushEIBCatList(ITEM_KIND_GEM);
    } else {
        pushEIBCatList(ITEM_KIND_WEAPON);
        pushEIBCatList(ITEM_KIND_HEAD);
        pushEIBCatList(ITEM_KIND_BODY);
        pushEIBCatList(ITEM_KIND_ARM);
        pushEIBCatList(ITEM_KIND_WAIST);
        pushEIBCatList(ITEM_KIND_LEGG);
        switch (x) {
        case ITEM_KIND_HEAD: mTabIndex = 1; break;
        case ITEM_KIND_BODY: mTabIndex = 2; break;
        case ITEM_KIND_ARM: mTabIndex = 3; break;
        case ITEM_KIND_WAIST: mTabIndex = 4; break;
        case ITEM_KIND_LEGG: mTabIndex = 5; break;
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

// Fills the grid again for another party member.
void CEquipItemBox::eibApplySelect(u32 target, CItemData* item) {
    u8 partyIndex = (target >> 8) & 0xFF;
    u8 pcId = (target != 0) ? getPartyPcId(partyIndex) : 0;
    CEquipItemGrid* grid = &mGrid;
    u8 lo = mEquipTarget & 0xF;
    u8 hi = (mEquipTarget >> 4) & 0xF;
    switch (lo) {
    case GEM_SLOT_WEAPON_1:
    case GEM_SLOT_WEAPON_2:
    case GEM_SLOT_WEAPON_3:
        hi = ITEM_KIND_WEAPON;
        break;
    case GEM_SLOT_HEAD: hi = ITEM_KIND_HEAD; break;
    case GEM_SLOT_BODY: hi = ITEM_KIND_BODY; break;
    case GEM_SLOT_ARM: hi = ITEM_KIND_ARM; break;
    case GEM_SLOT_WAIST: hi = ITEM_KIND_WAIST; break;
    case GEM_SLOT_LEGG: hi = ITEM_KIND_LEGG; break;
    }
    grid->rebuildEIBGridPage(mTabCategories[mTabIndex], pcId, hi);
    refreshEIBPageDisp();
}

// Opens the description of the selected crystal, or moves the cursor to the crystal slots of the item.
void CEquipItemBox::handleEIBNamePane() {
    if (mState != EIB_STATE_ACTIVE && mState != EIB_STATE_CONFIRM) return;
    if (mSysWin1.isOpened() != 0) return;
    if (mSortMenu.IsOpen() != 0) return;
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    if (pane == nullptr) return;
    if (pane->IsVisible() != 0) {
        if (mInSlotSelect != 0) {
            // Name pane up: close the sub-window or commit its selection.
            if (mSysWin2.isOpened() != 0) {
                if (mSysWin2.isIdle() != 0) {
                    mSysWin2.close();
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
                text = BdatGetPtrDirect(equipItemBoxSkillTextTable,
                                     "help", v);
            }
            mSysWin2.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mSysWin2.setKindContent(text, nullptr);
            mSysWin2.applyKind(1);
            mSysWin2.open();
            mCellCur.mActive = 0;
            return;
        }
        // Puts the cursor on the first filled slot; slot 8 wins when it is filled.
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
            nw4r::math::VEC3 cursorPos = list->GetPos(sel);
            mSelectCur.setRootPaneTranslate(&cursorPos);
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

// Whether the confirm button does something: always in the sort menu, else only on an item that can be put on.
// mIsEquipKept says that the worn item is one that stays until the game is cleared.
int CEquipItemBox::canConfirmEIB() {
    mIsEquipKept = 0;
    if (mSortMenu.IsOpen() == 0) {
        u8 idx = (u8)(mCursorCol + mCursorRow * 5);
        CEquipItemGrid* grid = &mGrid;
        if (grid->getEIBEquipable(idx) == 0) return 0;
        if (grid->getEIBItemKind(idx) == 0) return 0;
        u16 member = getPartyPcId((mEquipTarget >> 8) & 0xff);
        cf::CtrlObjectParamEntry* entry = cf::CtrlObjectParamWork::getCharEntry(member);
        if (member >= 9) return 0;
        if (mTabCategories[mTabIndex] == ITEM_KIND_WEAPON && member == grid->getEIBOwner(idx)) return 0;

        // Equipped item id per equipment category (2 = weapon, 4..8 = armour).
        s16 equipped[14] = {0};
        equipped[2] = entry->equip.items[5];
        equipped[4] = entry->equip.items[0];
        equipped[5] = entry->equip.items[1];
        equipped[6] = entry->equip.items[2];
        equipped[7] = entry->equip.items[3];
        equipped[8] = entry->equip.items[4];
        CItemData* item = nullptr;
        s16 id = equipped[mTabCategories[mTabIndex]];
        if (id != -1) {
            item = CItemBlock::getKindItem(mTabCategories[mTabIndex], id);
        }
        if (item != nullptr && item->mBits != 0) {
            bool keep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData,
                                        "item_keep", item->mBits >> 20) == 1;
            if (keep && getGameFlag(FLAG_GAME_CLEAR) == 0) {
                mIsEquipKept = 1;
                return 0;
            }
        }
    }
    return 1;
}

// Whether the selected item is worn by the chosen character and is no weapon.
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
    return mTabCategories[mTabIndex];
}

// Number of the crystal slot that holds the selected crystal: the first number of the equipment plus the slot, 0 for
// none.
u32 CEquipItemBox::findEIBEquipSlot() {
    cf::CtrlObjectParamEntry* items = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId((mEquipTarget >> 8) & 0xFF));
    u8 idx = (u8)((u8)mCursorRow * 5 + mCursorCol);
    s16 target = mGrid.getEIBItemId(idx);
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
        CItemData* obj = CItemBlock::getKindItem(slots[e].cat, item);
        if (obj == nullptr) continue;
        if (obj->mBits == 0) continue;
        u8 count = (u8)obj->getImpl()->getSlotNum(obj);
        for (u8 i = 0; i < count; i++) {
            int slot = (s16)obj->getImpl()
                           ->getSlotGemId(obj, i);
            if (slot == -1) continue;
            if (slot == target) return (u8)(i + slots[e].extra);
        }
    }
    return 0;
}

// Moves the cursor up to the tabs.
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

// Number of the button help for what is shown, 0 while a message window is open.
int CEquipItemBox::eibHudPrompt() {
    if (mSysWin1.isOpened() != 0) return 0;
    if (mSysWin2.isOpened() != 0) return 0;
    bool manyParty = getPartyCount() > 1;
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    bool vis = pane->IsVisible();
    if (mSortMenu.IsOpen() != 0) return 0x2b;
    if (mInSlotSelect != 0) return 0x22;
    if (mCursorRow == -1) {
        u32 cat = mTabCategories[mTabIndex];
        if (cat == ITEM_KIND_GEM) {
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
        // The number goes through a local: two returns with neighbouring numbers become code without a branch.
        int ret;
        if (cat == ITEM_KIND_GEM) {
            ret = 0x1c;
            if (vis) ret = 0x1d;
            return ret;
        }
        if (cat == ITEM_KIND_WEAPON) {
            if (vis) {
                ret = 0x21;
                if (manyParty) ret = 0x20;
                return ret;
            }
            ret = 0x1f;
            if (manyParty) ret = 0x1e;
            return ret;
        }
        if (vis) {
            ret = 0x1b;
            if (manyParty) ret = 0x1a;
        } else {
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

void CEquipItemBox::eibCloseAnim() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = EIB_STATE_IDLE;
        mOpen = 0;
    }
}

// The question is shown: goes on with its cursor.
void CEquipItemBox::eibSysWin1Done() {
    if (mSysWin1.isIdle() != 0) {
        mState = EIB_STATE_ACTIVE;
        mSelectCur.SetVisible(1);
        updateEIBCursorPos();
    }
}

// After each loaded file: once the layout and the icons are there, the box is ready. name-guess
void CEquipItemBox::onEIBFileLoaded() {
    if (mpLayout == nullptr || mIconArcResAcc == nullptr) return;
    updatePartyList(0);
    mReady = 1;
}

// Puts the picture of the item on the cell, or with useFixedPicture a fixed picture instead.
void CEquipItemBox::bindEIBCellTexture(u16 kind, CItemData* itemPtr,
                                                   u8 i, u32 useFixedPicture) {
    CItemData* obj = itemPtr != nullptr ? itemPtr : nullptr;
    void* res = nullptr;
    if (obj != nullptr && ((obj->mBits >> 16) & 0xF) == 3) {
        // A crystal has the picture for the kind of its skill.
        char* name = nullptr;
        u16 id = obj->getImpl()->getSkillId(obj);
        switch (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", id)) {
        case cf::ELEMENT_FIRE: name = MakeTplNameSysFile(0x144); break;
        case cf::ELEMENT_WATER: name = MakeTplNameSysFile(0x145); break;
        case cf::ELEMENT_ELECTRIC: name = MakeTplNameSysFile(0x146); break;
        case cf::ELEMENT_ICE: name = MakeTplNameSysFile(0x147); break;
        case cf::ELEMENT_WIND: name = MakeTplNameSysFile(0x148); break;
        case cf::ELEMENT_EARTH: name = MakeTplNameSysFile(0x149); break;
        }
        if (name != nullptr) {
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
        } else {
            res = mArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        }
    }
    if (res == nullptr) {
        if (kind != 0) {
            char* name = MakeTplNameSysFile(
                BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon_base", kind));
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
            if (res == nullptr) {
                res = mArcResAcc->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_com00_dmy.tpl", nullptr);
            }
        } else {
            res = mArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        }
    }
    if (useFixedPicture != 0) {
        if (mTabCategories[mTabIndex] == ITEM_KIND_GEM) {
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg10_base21.tpl", nullptr);
        } else {
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg10_base20.tpl", nullptr);
        }
    }
    if (res != nullptr) {
        char buf[0x20];
        sprintf(buf, "pic_btnbs%02d", i + 1);
        PaneSetTexPaletteByName(mpLayout, buf, static_cast<TPLPalette*>(res));
    }
}

void CEquipItemBox::bindEIBCellIcon(u16 kind, CItemData* item, u8 i) {
    // Some kinds have their own icon, the others take the one of their kind.
    CItemData* obj = item != nullptr ? item : nullptr;
    void* res = nullptr;
    if (obj != nullptr) {
        if (((obj->mBits >> 16) & 0xF) == 3) {
            char* name = nullptr;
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
            if (name != nullptr) {
                res = mIconArcResAcc->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
            } else {
                res = mArcResAcc->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_com00_dmy.tpl", nullptr);
            }
        } else {
            if (obj->IsKind9State2() || obj->IsKind9State1()) {
                char* name = nullptr;
                u16 id =
                    obj->getRank();
                switch (id) {
                case 1: name = MakeTplNameSysFile(0x191); break;
                case 2: name = MakeTplNameSysFile(0x190); break;
                case 3: name = MakeTplNameSysFile(0x18f); break;
                case 4: name = MakeTplNameSysFile(0x18e); break;
                case 5: name = MakeTplNameSysFile(0x18d); break;
                }
                if (name != nullptr) {
                    res = mIconArcResAcc->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
                } else {
                    res = mArcResAcc->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_com00_dmy.tpl", nullptr);
                }
            }
        }
    }
    if (res == nullptr) {
        if (kind != 0) {
            char* name = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", kind));
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
            if (res == nullptr) {
                res = mArcResAcc->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_com00_dmy.tpl", nullptr);
            }
        } else {
            res = mArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_dmy.tpl", nullptr);
        }
    }
    if (res != nullptr) {
        char buf[0x20];
        sprintf(buf, "pic_icon%02d", i + 1);
        PaneSetTexPaletteByName(mpLayout, buf, static_cast<TPLPalette*>(res));
    }
}

// Text on a cell: the rank of crystals and category 9, a count, or the mark for free or full crystal slots.
void CEquipItemBox::refreshEIBCellText(s8 v,
                                                   CItemData* item, u8 i) {
    CItemData* p = (item != nullptr) ? item : nullptr;
    char bufName[0x20];
    sprintf(bufName, "txt_num%02d", i + 1);
    u8 kind = (p != nullptr) ? ((p->mBits >> 16) & 0xF) : 0;
    char bufText[0x20];
    if (kind == ITEM_KIND_GEM || kind == ITEM_KIND_CRYSTAL) {
        CItemImpl* impl = p->getImpl();
        u32 n = impl->getRank(p);
        char* str = BdatTouchStringCell("MNU_item", "name",
                                  0x1e - ((u8)n - 1));
        sprintf(bufText, "%s", str);
        PaneMatSetTevColorsByName(mpLayout, bufName, &equipItemBox_sortOptionLabelNeutralBlack, &equipItemBox_sortOptionLabelNeutralWhite);
    } else if (v > 0) {
        sprintf(bufText, "%d", v);
        PaneMatSetTevColorsByName(mpLayout, bufName, &equipItemBox_sortOptionLabelNeutralBlack, &equipItemBox_sortOptionLabelNeutralWhite);
    } else if (v == 0) {
        sprintf(bufText, "");
    } else if (v == -2) {
        sprintf(bufText, getGemSlotMarkText());
        PaneMatSetTevColorsByName(mpLayout, bufName, &equipItemBox_sortOptionLabelSelectedBlack, &equipItemBox_sortOptionLabelSelectedWhite);
    } else if (v == -3) {
        sprintf(bufText, getFixedGemMarkText());
        PaneMatSetTevColorsByName(mpLayout, bufName, &equipItemBox_sortOptionLabelAltBlack, &equipItemBox_sortOptionLabelAltWhite);
    } else {
        sprintf(bufText, "");
    }
    LayoutSetTextBoxText(mpLayout, bufName, bufText, nullptr);
}

// Shows the mark of a cell: worn, by this member or another, or set in equipment, and darkens it when it cannot be
// used.
void CEquipItemBox::bindEIBCellMark(u8 mode, int num, int flag, u32 show) {
    int n = num + 1;
    char buf[0x20];
    sprintf(buf, "pic_eq%02d", n);
    void* res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
    if (mode == 1) {
        if (flag != 0) {
            res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", nullptr);
        } else {
            res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr);
        }
    } else if (mode == 2) {
        res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq03.tpl", nullptr);
    }
    if (res != nullptr) {
        PaneSetTexPaletteByName(mpLayout, buf, static_cast<TPLPalette*>(res));
    }
    sprintf(buf, "pic_off%02d", n);
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    pane->SetVisible(show == 0 ? 1 : 0);
}

// Fills the grid for the current tab and puts the cursor on the worn item, on whatever page it is.
void CEquipItemBox::rebuildEIBPage(int a) {
    CEquipItemGrid* grid = &mGrid;
    u8 page = mTabCategories[mTabIndex];
    u8 cat = (u8)((mEquipTarget >> 8) & 0xFF);
    u8 b;
    if (mEquipTarget != 0) b = (u8)getPartyPcId(cat);
    else b = 0;
    u8 lo = (u8)(mEquipTarget & 0xF);
    u8 hi = (u8)((mEquipTarget >> 4) & 0xF);
    switch (lo) {
    case GEM_SLOT_WEAPON_1:
    case GEM_SLOT_WEAPON_2:
    case GEM_SLOT_WEAPON_3:
        hi = ITEM_KIND_WEAPON;
        break;
    case GEM_SLOT_HEAD: hi = ITEM_KIND_HEAD; break;
    case GEM_SLOT_BODY: hi = ITEM_KIND_BODY; break;
    case GEM_SLOT_ARM: hi = ITEM_KIND_ARM; break;
    case GEM_SLOT_WAIST: hi = ITEM_KIND_WAIST; break;
    case GEM_SLOT_LEGG: hi = ITEM_KIND_LEGG; break;
    }
    grid->rebuildEIBGridPage(page, b, hi);
    if (a != 0 && mFocusItem != nullptr) {
        grid->idx = 0;
        int found = 0;
        mCursorCol = 0;
        mCursorRow = 0;
        do {
            for (u8 r = 0; r < 5; r++) {
                for (u8 c = 0; c < 6; c++) {
                    CItemData* item = grid->getEIBItemObj((u8)(r + c * 5));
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
        mFocusItem = nullptr;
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

// Shows the page number and fills the 30 cells.
void CEquipItemBox::refreshEIBPageDisp() {
    u8 b = getPartyPcId((mEquipTarget >> 8) & 0xFF);
    CEquipItemGrid* grid = &mGrid;
    u8 pages = grid->countEIBPages();
    if (pages > 1) {
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName("nul_pg", true);
        pane->SetVisible(true);
        for (u8 i = 0; i < 10; i++) {
            char buf1[0x20];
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
        char buf2[0x20];
        sprintf(buf2, "pic_hole%02d", i + 1);
        nw4r::lyt::Pane* p = mpLayout->GetRootPane()->FindPaneByName(buf2, true);
        if (p != nullptr) {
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

// Shows name and details of the selected item and gives them to the info window.
void CEquipItemBox::refreshEIBItemList() {
    u8 idx = (u8)(mCursorCol + mCursorRow * 5);
    CEquipItemGrid* grid = &mGrid;
    if (mCursorRow == -1) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", getEIBPageHint(), nullptr);
    } else {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", grid->fmtEIBItemName(idx), nullptr);
    }
    if (mpItemBoxInfo->GetState() == 0) return;
    mpItemBoxInfo->SetItem(mEquipTarget, mCursorRow == -1 ? nullptr : grid->getEIBItemObj(idx), grid->getEIBEquipable(idx));
    mpItemBoxInfo->SetNamedText(1, grid->fmtEIBItemName(idx));
    dispatchEIBKind(mCursorRow == -1 ? 0 : grid->getEIBItemKind(idx), mCursorRow == -1 ? nullptr : grid->getEIBItemObj(idx));
    mpItemBoxInfo->SetPage(mPage);
}

// Puts the cursor on the selected answer, tab or cell.
void CEquipItemBox::updateEIBCursorPos() {
    if (mSysWin1.isOpened() != 0) {
        mSelectCur.setRootPaneTranslate(&CSysWin::getPaneScreenPos(&mSysWin1, mSysWinChoice));
    } else {
        if (mCursorRow == -1) {
            char pageName[0x28];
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
            char itemName[0x20];
            sprintf(itemName, "pic_icon%02d", mCursorCol + mCursorRow * 5 + 1);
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

// Fills the sort menu with the orders of the current category.
void CEquipItemBox::fillEIBSortMenu() {
    u8 page = mTabCategories[mTabIndex];
    mSortMenu.CalcSelect(page, &mSortCursor, &mSortTop);
    int buf[12];
    memset(buf, 0, 0x30);
    switch (page) {
    case ITEM_KIND_WEAPON:
        buf[0] = 0x44; buf[1] = 0x46; buf[2] = 0x55; buf[3] = 0x56;
        buf[4] = 0x47; buf[5] = 0x48; buf[6] = 0x45;
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        buf[0] = 0x44; buf[1] = 0x49; buf[2] = 0x4a; buf[3] = 0x4b;
        buf[4] = 0x4c; buf[5] = 0x4d; buf[6] = 0x54; buf[7] = 0x47;
        buf[8] = 0x4f; buf[9] = 0x45;
        break;
    case ITEM_KIND_GEM:
        buf[0] = 0x44; buf[1] = 0x59; buf[2] = 0x5a; buf[3] = 0x5b;
        buf[4] = 0x5c; buf[5] = 0x5d; buf[6] = 0x5e; buf[7] = 0x5f;
        buf[8] = 0x60; buf[9] = 0x61; buf[10] = 0x62; buf[11] = 0x45;
        break;
    }
    u16 idx = CItemBlock::getSortType(page);
    char* name = BdatTouchStringCell("MNU_item", "name", buf[idx]);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", name, nullptr);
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

// Previous tab; the last before the first.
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

// Next tab; the first after the last.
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

// Shows the six tabs, the current one lit.
void CEquipItemBox::refreshEIBSortTabs() {
    for (u8 i = 0; i < 6; i++) {
        char buf1[0x20];
        sprintf(buf1, "pic_tbbcon%02d", i + 1);
        char buf2[0x20];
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
            if ((u32)(v - ITEM_KIND_HEAD) <= ITEM_KIND_LEGG - ITEM_KIND_HEAD || (int)v == ITEM_KIND_WEAPON || (int)v == ITEM_KIND_MATERIAL) {
                PaneMatSetTevColorsByName(mpLayout, buf1, &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
                PaneMatSetTevColorsByName(mpLayout, buf2, &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
            } else {
                PaneMatSetTevColorsByName(mpLayout, buf1, &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
                PaneMatSetTevColorsByName(mpLayout, buf2, &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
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

// Shows the picture of a tab.
void CEquipItemBox::bindEIBPageTexture(u8 v, u8 i) {
    void* tex;
    if (v != 0) {
        char texName[0x20];
        switch (v) {
        case ITEM_KIND_WEAPON: sprintf(texName, "mf00_reg20_cat00.tpl"); break;
        case ITEM_KIND_GEM: sprintf(texName, "mf00_reg20_cat07.tpl"); break;
        case ITEM_KIND_HEAD: sprintf(texName, "mf00_reg20_cat01.tpl"); break;
        case ITEM_KIND_BODY: sprintf(texName, "mf00_reg20_cat02.tpl"); break;
        case ITEM_KIND_ARM: sprintf(texName, "mf00_reg20_cat03.tpl"); break;
        case ITEM_KIND_WAIST: sprintf(texName, "mf00_reg20_cat04.tpl"); break;
        case ITEM_KIND_LEGG: sprintf(texName, "mf00_reg20_cat05.tpl"); break;
        case ITEM_KIND_CRYSTAL: sprintf(texName, "mf00_reg20_cat06.tpl"); break;
        case ITEM_KIND_COLLECT: sprintf(texName, "mf00_reg20_cat09.tpl"); break;
        case ITEM_KIND_MATERIAL: sprintf(texName, "mf00_reg20_cat10.tpl"); break;
        case ITEM_KIND_VALUABLE: sprintf(texName, "mf00_reg20_cat11.tpl"); break;
        case ITEM_KIND_ARTS: sprintf(texName, "mf00_reg20_cat08.tpl"); break;
        }
        tex = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
        if (tex == nullptr) {
            tex = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        }
    } else {
        tex = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
    }
    if (tex != nullptr) {
        char paneName[0x20];
        sprintf(paneName, "pic_cat%02d", i + 1);
        PaneSetTexPaletteByName(mpLayout, paneName, static_cast<TPLPalette*>(tex));
    }
}

// Goes to the next or the previous tab and colours the cells for its category.
void CEquipItemBox::refreshEIBSortPages(int isNext) {
    s8 buf[2];
    buf[0] = mTabIndex;
    buf[1] = isNext != 0 ? mTabIndex + 1 : mTabIndex - 1;
    if (buf[1] < 0) {
        buf[1] = mTabCount - 1;
    } else if (buf[1] >= mTabCount) {
        buf[1] = 0;
    }
    for (u32 i = 0; i < 2; i++) {
        char name1[0x20];
        sprintf(name1, "pic_tbbcon%02d", buf[(u8)i] + 1);
        char name2[0x20];
        sprintf(name2, "pic_tbbcof%02d", buf[(u8)i] + 1);
        bool flagA = false;
        s32 b = buf[(u8)i];
        bool flagB = false;
        if (mTabCategories[b] != ITEM_KIND_NONE) {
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
    u8 tabCategory = mTabCategories[mTabIndex];
    if ((u32)(tabCategory - ITEM_KIND_HEAD) <= ITEM_KIND_LEGG - ITEM_KIND_HEAD || (int)tabCategory == ITEM_KIND_WEAPON ||
        (int)tabCategory == ITEM_KIND_MATERIAL) {
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco00", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco01", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco02", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco03", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco04", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco05", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco06", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco07", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco08", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole01", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole02", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole03", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole04", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole05", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole06", &equipItemBox_sortMenuTabSelectedBlack, &equipItemBox_sortMenuTabSelectedWhite);
    } else {
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco00", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco01", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco02", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco03", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco04", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco05", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco06", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco07", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_bxbco08", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole01", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole02", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole03", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole04", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole05", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
        PaneMatSetTevColorsByName(mpLayout, "pic_hole06", &equipItemBox_sortMenuTabNeutralBlack, &equipItemBox_sortMenuTabNeutralWhite);
    }
}

// Shows the details of an item for its kind: weapon, armour or gem.
void CEquipItemBox::dispatchEIBKind(u16 itemId, CItemData* item) {
    resetEIBPageView();
    int v = (u8)BdatGetItemType(itemId);
    switch (v) {
    case ITEM_KIND_WEAPON:
        rebuildEIBEquipPage(itemId, item);
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        rebuildEIBKind48Page(itemId, item);
        break;
    case ITEM_KIND_GEM:
        rebuildEIBKind3Page(itemId, item);
        break;
    }
}

// Clears the crystal slots and hides the details.
void CEquipItemBox::resetEIBPageView() {
    mPage.Clear();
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

// Details of a weapon: damage, defence, levels and speed. With flag 4 the damage grows with the level.
void CEquipItemBox::rebuildEIBEquipPage(u16 itemId, CItemData* item) {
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
    BdatGetItemType(itemId);
    u16 kind2 = BdatGetItemId(itemId);
    u16 rateA = BdatGetU16Direct(g, "dmg_low", kind2);
    u16 rateB = BdatGetU16Direct(g, "dmg_hi", kind2);
    u8 armPhy = BdatGetU8Direct(g, "arm_phy", kind2);
    u8 armEth = BdatGetU8Direct(g, "arm_eth", kind2);
    u8 attLev = BdatGetU8Direct(g, "att_lev", kind2);
    float f = (f32)BdatGetU8Direct(g, "speed", kind2) / 10.0f;
    u8 grdRate = BdatGetU8Direct(g, "grd_rate", kind2);
    u8 flags = BdatGetU8Direct(g, "flag", kind2);
    if (flags & 4) {
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
        rateA = 1.4f * (f32)(rateA * (u16)obj->getTableLevel());
        rateB = 1.5f * (f32)(rateB * (u16)obj->getTableLevel());
        if (rateA >= 0x3e7) rateA = 0x3e7;
        if (rateB >= 0x3e7) rateB = 0x3e7;
    }
    for (u8 i = 1; i <= 10; i++) {
        char nb[0x20];
        sprintf(nb, "equip_pc%d", i);
        if (BdatGetU8Direct(g, nb, kind2)) {
            f += getAttackInterval(i);
            break;
        }
    }
    calcDamageRate(rateA, rateB, 0, f);
    char* str = BdatTouchStringCell("MNU_item", "name", 0xb);
    char buf[0x20];
    sprintf(buf, "%d%s%d", rateA, str, rateB);
    LayoutSetTextBoxText(mpLayout, "txt_value02", buf, nullptr);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", armPhy);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", armEth);
    char* prefix = BdatTouchStringCell("MNU_item", "name", 0x7f);
    char* suffix = BdatTouchStringCell("MNU_item", "name", 0x80);
    if (attLev) {
        sprintf(buf, "%s%d%s", prefix, attLev, suffix);
    } else {
        sprintf(buf, "%d%s", attLev, suffix);
    }
    LayoutSetTextBoxText(mpLayout, "txt_value04", buf, nullptr);
    prefix = BdatTouchStringCell("MNU_item", "name", 0x7f);
    suffix = BdatTouchStringCell("MNU_item", "name", 0x80);
    if (grdRate) {
        sprintf(buf, "%s%d%s", prefix, grdRate, suffix);
    } else {
        sprintf(buf, "%d%s", grdRate, suffix);
    }
    LayoutSetTextBoxText(mpLayout, "txt_value07", buf, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", nullptr);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &equipItemBox_cellLabelMutedBlack, &equipItemBox_cellLabelMutedWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &equipItemBox_cellLabelMutedBlack, &equipItemBox_cellLabelMutedWhite);
    rebuildEIBKind2Cells(itemId, item);
}

// Details of a piece of armour: defence, evasion rate and armour type.
void CEquipItemBox::rebuildEIBKind48Page(u16 itemId, CItemData* item) {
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
    BdatHeader* g = ::cf::CfBdat::spItmEquipListFileData;
    BdatGetItemType(itemId);
    u16 kind2 = BdatGetItemId(itemId);
    u8 nameA = BdatGetU8Direct(g, "arm_phy", kind2);
    u8 nameB = BdatGetU8Direct(g, "arm_eth", kind2);
    u8 nameC = BdatGetU8Direct(g, "eva_rate", kind2);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", (u8)nameA);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", (u8)nameB);
    setLayoutTextBoxNumber(mpLayout, "txt_value22", (u8)nameC);
    BdatHeader* equipList = ::cf::CfBdat::spItmEquipListFileData;
    u8 armType = BdatGetU8Direct(equipList, "arm_type", BdatGetItemId(itemId));
    char* armTypeName;
    switch (armType) {
    case ARM_TYPE_HEAVY: armTypeName = BdatTouchStringCell("MNU_item", "name", 0x32); break;
    case ARM_TYPE_MEDIUM: armTypeName = BdatTouchStringCell("MNU_item", "name", 0x31); break;
    case ARM_TYPE_LIGHT: armTypeName = BdatTouchStringCell("MNU_item", "name", 0x30); break;
    case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13:
        armTypeName = BdatTouchStringCell("MNU_item", "name", 0x2e);
        break;
    default: armTypeName = nullptr; break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", armTypeName, nullptr);
    u8 armKind = (u8)armType;
    char* artsTypeName = nullptr;
        switch (armKind) {
        case 4: artsTypeName = BdatTouchStringCell("pc_arts", "name", 0x77); break;
        case 5: artsTypeName = BdatTouchStringCell("pc_arts", "name", 0x78); break;
        case 6: artsTypeName = BdatTouchStringCell("pc_arts", "name", 0x79); break;
        case 7: artsTypeName = BdatTouchStringCell("pc_arts", "name", 0x7a); break;
        case 8: artsTypeName = BdatTouchStringCell("pc_arts", "name", 0x7b); break;
        case 9: artsTypeName = BdatTouchStringCell("pc_arts", "name", 0x7c); break;
        case 10: artsTypeName = BdatTouchStringCell("pc_arts", "name", 0x7d); break;
        case 11: artsTypeName = BdatTouchStringCell("pc_arts", "name", 0x7e); break;
        case 12: artsTypeName = BdatTouchStringCell("pc_arts", "name", 0x7f); break;
        }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", artsTypeName, nullptr);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &equipItemBox_cellLabelMutedBlack, &equipItemBox_cellLabelMutedWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &equipItemBox_cellLabelMutedBlack, &equipItemBox_cellLabelMutedWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &equipItemBox_cellLabelMutedBlack, &equipItemBox_cellLabelMutedWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    rebuildEIBKind2Cells(itemId, item);
}

// Details of a crystal: skill, value and what it can be set in.
void CEquipItemBox::rebuildEIBKind3Page(u16 itemId, CItemData* item) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para51", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value51", true)->SetVisible(true);
    BdatGetItemType(itemId);
    BdatGetItemId(itemId);
    u16 key = item->getSkillId();
    // Rank text.
    u8 rank = item->getRank();
    char* str = BdatTouchStringCell("MNU_item", "name", 0x1e - (rank - 1));
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value50", str, nullptr);
    // Skill name.
    char* name = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", item->getSkillId());
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para51", name, nullptr);
    // Skill value: rvs_type 3 and 4 are percentages.
    if (item->getSkillValue() == 0) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", "", nullptr);
    } else {
        u8 type = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "rvs_type", key);
        char buf[0x20];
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
        LayoutSetTextBoxText(mpLayout, "txt_value51", buf, nullptr);
    }
    // Where the crystal can be set.
    u8 attach = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", key);
    char* str3 = BdatTouchStringCell("MNU_item", "name", attach + 0x15);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para52", str3, nullptr);
    nw4r::lyt::Pane* paneDetail = mpLayout->GetRootPane()->FindPaneByName("txt_para51", true);
    nw4r::lyt::Pane* paneAnchor = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(paneDetail, paneAnchor, mpLayout->GetRootPane());
    mPage.SetItemId(8, key);
    mPage.SetKind(8, ITEM_KIND_GEM);
    mPage.SetRank(8, item->getRank());
    mPage.SetValue(8, item->getSkillValue());
    mPage.SetPos(8, pos);
}

// Fills the three crystal rows of the details: icon, value and name for a set crystal, for a fixed skill, or for an
// empty slot. The same goes to slots 8 to 10 of the info window.
void CEquipItemBox::rebuildEIBKind2Cells(u16 id, CItemData* equip) {
    const CItemData* piece = equip;
    if (piece == nullptr) return;
    if (piece->mBits == 0) return;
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
            void* icon = nullptr;
            s16 gemId = piece->getGemSlotId(i);
            if (gemId != -1) {
                // A crystal item is set in the slot.
                CItemData* item = CItemBlock::getKindItem(ITEM_KIND_GEM, gemId);
                BdatHeader* skills = ::cf::CfBdat::getBtlSkillList();
                u32 skillId = item->getSkillId();
                char* rankText = BdatTouchStringCell("MNU_item", "name", 0x1e - (item->getRank() - 1));
                switch (BdatGetU8Direct(skills, "atr_type", skillId)) {
                case cf::ELEMENT_NONE: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", nullptr); break;
                case cf::ELEMENT_FIRE: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", nullptr); break;
                case cf::ELEMENT_WATER: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", nullptr); break;
                case cf::ELEMENT_ELECTRIC: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", nullptr); break;
                case cf::ELEMENT_ICE: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", nullptr); break;
                case cf::ELEMENT_WIND: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", nullptr); break;
                case cf::ELEMENT_EARTH: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", nullptr); break;
                }
                if (item->getSkillValue() == 0) {
                    sprintf(name, "txt_ethvalue%02d", (i + 1));
                    LayoutSetTextBoxFmtValue(mpLayout, name, "", nullptr);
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
                    LayoutSetTextBoxText(mpLayout, name, text, nullptr);
                }
                sprintf(text, "%s%s", BdatGetPtrDirect(skills, "name", skillId), rankText);
                setId = skillId;
                rank = item->getRank();
                value = item->getSkillValue();
            } else {
                const CItemRec* gem = piece->getGemSlot(i);
                if (gem != nullptr && gem->mSlot.mEnabled) {
                    // The slot carries a fixed skill.
                    BdatHeader* skills = ::cf::CfBdat::getBtlSkillList();
                    u32 skillId = gem->mSlot.mId;
                    char* rankText = BdatTouchStringCell("MNU_item", "name", 0x1e - (gem->mWord.mRank - 1));
                    switch (BdatGetU8Direct(skills, "atr_type", skillId)) {
                    case cf::ELEMENT_NONE: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", nullptr); break;
                    case cf::ELEMENT_FIRE: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys01.tpl", nullptr); break;
                    case cf::ELEMENT_WATER: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys02.tpl", nullptr); break;
                    case cf::ELEMENT_ELECTRIC: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys03.tpl", nullptr); break;
                    case cf::ELEMENT_ICE: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys04.tpl", nullptr); break;
                    case cf::ELEMENT_WIND: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys05.tpl", nullptr); break;
                    case cf::ELEMENT_EARTH: icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys06.tpl", nullptr); break;
                    }
                    if ((s16)gem->mWord.mValue == 0) {
                        sprintf(name, "txt_ethvalue%02d", (i + 1));
                        LayoutSetTextBoxFmtValue(mpLayout, name, "", nullptr);
                    } else {
                        u8 type = BdatGetU8Direct(skills, "rvs_type", skillId);
                        if (type != 0) {
                            if (type == 3 || type == 4) {
                                char* unit = BdatTouchStringCell("MNU_item", "name", 0x21);
                                sprintf(text, "%d%s", (s16)gem->mWord.mValue, unit);
                            } else {
                                sprintf(text, "%d ", (s16)gem->mWord.mValue);
                            }
                        } else {
                            sprintf(text, "%d ", (s16)gem->mWord.mValue);
                        }
                        sprintf(name, "txt_ethvalue%02d", (i + 1));
                        LayoutSetTextBoxText(mpLayout, name, text, nullptr);
                    }
                    sprintf(text, "%s%s", BdatGetPtrDirect(skills, "name", skillId), rankText);
                    setId = skillId;
                    rank = gem->mWord.mRank;
                    value = gem->mWord.mValue;
                } else {
                    // Empty slot.
                    icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", nullptr);
                    sprintf(name, "txt_ethvalue%02d", (i + 1));
                    LayoutSetTextBoxFmtValue(mpLayout, name, "", nullptr);
                    sprintf(text, "%s", BdatTouchStringCell("MNU_item", "name", 0x2a));
                }
            }
            sprintf(name, "txt_eth%02d", (i + 1));
            LayoutSetTextBoxText(mpLayout, name, text, nullptr);
            if (icon != nullptr) {
                PaneSetTexPalette(pane, static_cast<TPLPalette*>(icon));
            }
        } else {
            pane->SetVisible(false);
            sprintf(name, "txt_ethvalue%02d", (i + 1));
            LayoutSetTextBoxFmtValue(mpLayout, name, "", nullptr);
            sprintf(name, "txt_eth%02d", (i + 1));
            LayoutSetTextBoxFmtValue(mpLayout, name, "", nullptr);
        }
        nw4r::lyt::Pane* anchor = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, anchor, mpLayout->GetRootPane());
        u8 slot = i + 8;
        mPage.SetItemId(slot, setId);
        mPage.SetKind(slot, ITEM_KIND_GEM);
        mPage.SetRank(slot, rank);
        if (slot < 12) mPage.mValues[slot] = value;
        mPage.SetPos(slot, pos);
    }
}

// Takes the selected item from its owner: a crystal out of the equipment it is set in, armour from the member that
// wears it. If the owner is one of the first three members its model changes. 0 when the item cannot be taken.
int CEquipItemBox::useEIBSelectedItem() {
    u8 idx = (u8)(mCursorCol + (u8)mCursorRow * 5);
    CEquipItemGrid* grid = &mGrid;
    s16 itemId = grid->getEIBItemId(idx);
    u16 kind = grid->getEIBItemKind(idx);
    if (kind != 0) {
        u16 type = BdatGetItemType(kind);
        BdatGetItemId(kind);
        if (type == ITEM_KIND_WEAPON) {
            return 0;
        }
        u8 member = 0;
        if (type != ITEM_KIND_GEM) {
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
                cf::CfObjEnumList::sObjInfo* info = holder.get()->getEntryAt(0);
                if (info->object != nullptr) {
                    cf::CfObjectPc* pc = getCfObjectPc(info->object);
                    if (type != ITEM_KIND_GEM) {
                        cf::CtrlObjectParamEntry* owner = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(member));
                        switch (type) {
                        case ITEM_KIND_WEAPON:
                            owner->setEquipSlot5(-1);
                            break;
                        case ITEM_KIND_HEAD:
                            owner->setEquipSlot0(-1);
                            break;
                        case ITEM_KIND_BODY:
                            owner->setEquipSlot1(-1);
                            break;
                        case ITEM_KIND_ARM:
                            owner->setEquipSlot2(-1);
                            break;
                        case ITEM_KIND_WAIST:
                            owner->setEquipSlot3(-1);
                            break;
                        case ITEM_KIND_LEGG:
                            owner->setEquipSlot4(-1);
                            break;
                        }
                        owner->syncParamFromActor();
                        pc->setupFrame(0);
                    } else {
                        u8 cats[6] = {ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
                        int found = 0;
                        for (u8 c = 0; c < 6; c++) {
                            u8 cat = cats[c];
                            u16 n = CItemBlock::countKindSlots(cat);
                            for (u16 j = 0; j < n; j++) {
                                CItemData* piece = CItemBlock::getKindItem(cat, j);
                                if (piece != nullptr && piece->mBits != 0) {
                                    u8 slots = piece->getImpl()->getSlotNum(piece);
                                    for (u8 k = 0; k < slots; k++) {
                                        s16 gem = piece->getImpl()->getSlotGemId(piece, k);
                                        if (gem == itemId) {
                                            piece->getImpl()->setSlotGemId(piece, k, -1);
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
        } else if (type != ITEM_KIND_GEM) {
            cf::CtrlObjectParamEntry* owner = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(member));
            switch (type) {
            case ITEM_KIND_WEAPON:
                owner->setEquipSlot5(-1);
                break;
            case ITEM_KIND_HEAD:
                owner->setEquipSlot0(-1);
                break;
            case ITEM_KIND_BODY:
                owner->setEquipSlot1(-1);
                break;
            case ITEM_KIND_ARM:
                owner->setEquipSlot2(-1);
                break;
            case ITEM_KIND_WAIST:
                owner->setEquipSlot3(-1);
                break;
            case ITEM_KIND_LEGG:
                owner->setEquipSlot4(-1);
                break;
            }
            owner->syncParamFromActor();
        } else {
            u8 cats[6] = {ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
            int found = 0;
            for (u8 c = 0; c < 6; c++) {
                u8 cat = cats[c];
                u16 n = CItemBlock::countKindSlots(cat);
                for (u16 j = 0; j < n; j++) {
                    CItemData* piece = CItemBlock::getKindItem(cat, j);
                    if (piece != nullptr && piece->mBits != 0) {
                        u8 slots = piece->getImpl()->getSlotNum(piece);
                        for (u8 k = 0; k < slots; k++) {
                            s16 gem = piece->getImpl()->getSlotGemId(piece, k);
                            if (gem == itemId) {
                                piece->getImpl()->setSlotGemId(piece, k, -1);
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

// Name of the category of the tab, 0 for categories 0 and 1.
char* CEquipItemBox::getEIBPageHint() {
    u32 val = 0;
    u8 v = mTabCategories[mTabIndex];
    switch (v) {
    case ITEM_KIND_WEAPON: val = 0x33; break;
    case ITEM_KIND_GEM: val = 0x3c; break;
    case ITEM_KIND_HEAD: val = 0x34; break;
    case ITEM_KIND_BODY: val = 0x35; break;
    case ITEM_KIND_ARM: val = 0x36; break;
    case ITEM_KIND_WAIST: val = 0x37; break;
    case ITEM_KIND_LEGG: val = 0x38; break;
    case ITEM_KIND_CRYSTAL: val = 0x3d; break;
    case ITEM_KIND_COLLECT: val = 0x3e; break;
    case ITEM_KIND_MATERIAL: val = 0x39; break;
    case ITEM_KIND_VALUABLE: val = 0x3b; break;
    case ITEM_KIND_ARTS: val = 0x3a; break;
    }
    if (val != 0) {
        return BdatTouchStringCell("MNU_item", "name", val);
    }
    return nullptr;
}

// Three files: the main archive builds the windows, the icon archive and the text table follow.
bool CEquipItemBox::OnFileEvent(CEventFile* ev) {
    CFileHandle* h = ev->mFileHandle;
    if (mArcFile == h) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x20000, "CEquipItemBox", 1);
        CLayoutRegionScope host(&mMemRegion);
        u8* buf = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(buf, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf02_eqbox.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf02_eqbox_box_in.brlan");
        ApplyFontToTxtPanes(mpLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());
        nw4r::ut::PackedFont* battleFont01 = CUICfManager::getBattleFont01();
        setLayoutTextBoxFont(mpLayout, "txt_pg00", battleFont01);
        setLayoutTextBoxFont(mpLayout, "txt_pg01", battleFont01);
        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        for (u8 i = 1; i <= 0x1e; i++) {
            char buf2[0x20];
            sprintf(buf2, "txt_num%02d", i);
            setLayoutTextBoxFont(mpLayout, buf2, battleFont02);
        }
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mpLayout->Animate(0);
        char* sortTitle = BdatTouchStringCell("MNU_item", "name", 4);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soattit", sortTitle, nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", "", nullptr);
        const char* name = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
        u16 key = BdatGetU16ByTableKey("MNU_kyeassign", name, 0x49);
        char* texName = MakeTplNameSysFile(key);
        nw4r::lyt::ArcResourceAccessor* acc2 = CUICfManager::getArcResourceAccessor();
        TPLPalette* tex = static_cast<TPLPalette*>(acc2->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", tex);
            u16 width = tex->descriptorArray->textureHeader->width;
            u16 height = tex->descriptorArray->textureHeader->height;
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("pic_soatbtn", true);
            if (pane != nullptr) pane->SetSize(nw4r::lyt::Size(width, height));
        }
        nw4r::lyt::Pane* posPane =
            mpLayout->GetRootPane()->FindPaneByName("pic_pghole10", true);
        mPgHolePos = posPane->GetTranslate();
        equipItemBox_sortMenuColorSrcBlack = PaneMatGetS16QuadByName(mpLayout, "pic_tbbcof01", 0);
        equipItemBox_sortMenuColorSrcWhite = PaneMatGetS16QuadByName(mpLayout, "pic_tbbcof01", 1);
        equipItemBox_sortMenuTabNeutralBlack.a = equipItemBox_sortMenuColorSrcBlack.a;
        equipItemBox_sortMenuTabNeutralWhite.a = equipItemBox_sortMenuColorSrcWhite.a;
        equipItemBox_sortMenuTabSelectedBlack.a = equipItemBox_sortMenuColorSrcBlack.a;
        equipItemBox_sortMenuTabSelectedWhite.a = equipItemBox_sortMenuColorSrcWhite.a;
        equipItemBox_sortMenuTabColor2Black.a = equipItemBox_sortMenuColorSrcBlack.a;
        equipItemBox_sortMenuTabColor2White.a = equipItemBox_sortMenuColorSrcWhite.a;
        equipItemBox_sortMenuTabColor3Black.a = equipItemBox_sortMenuColorSrcBlack.a;
        equipItemBox_sortMenuTabColor3White.a = equipItemBox_sortMenuColorSrcWhite.a;
        mCellCur = CEIBCur(mArcResAcc);
        mCellCur.initLayout();
        mPageCur = CEIBPageCur(mArcResAcc);
        mPageCur.initLayout();
        mSelectCur = CCur18(CUICfManager::getArcResourceAccessor());
        mSelectCur.initLayout();
        nw4r::ut::PackedFont* labelFont = CUICfManager::getBattleFont02();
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
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para01", BdatTouchStringCell("MNU_item", "name", 0xa), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para04", BdatTouchStringCell("MNU_item", "name", 0xd), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para08", BdatTouchStringCell("MNU_item", "name", 0x11), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para10", BdatTouchStringCell("MNU_item", "name", 0x12), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para11", BdatTouchStringCell("MNU_item", "name", 0xc), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para22", BdatTouchStringCell("MNU_item", "name", 0x13), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para50", BdatTouchStringCell("MNU_item", "name", 0x18), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para23", BdatTouchStringCell("MNU_item", "name", 0x2f), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth01", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth02", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth03", "", nullptr);
        nw4r::lyt::Pane* paneB =
            mpLayout->GetRootPane()->FindPaneByName("txt_para01", true);
        equipItemBox_cellLabelNeutralBlack = PaneMatGetS16Quad(paneB, 0);
        equipItemBox_cellLabelNeutralWhite = PaneMatGetS16Quad(paneB, 1);
        equipItemBox_cellLabelMutedBlack.a = equipItemBox_cellLabelNeutralBlack.a;
        equipItemBox_cellLabelMutedWhite.a = equipItemBox_cellLabelNeutralWhite.a;
        nw4r::lyt::Pane* pane5 =
            mpLayout->GetRootPane()->FindPaneByName("txt_value02", true);
        equipItemBox_kind48LabelNeutralBlack = PaneMatGetS16Quad(pane5, 0);
        equipItemBox_kind48LabelNeutralWhite = PaneMatGetS16Quad(pane5, 1);
        equipItemBox_kind48LabelMutedBlack.a = equipItemBox_kind48LabelNeutralBlack.a;
        equipItemBox_kind48LabelMutedWhite.a = equipItemBox_kind48LabelNeutralWhite.a;
        nw4r::lyt::Pane* labelPane =
            mpLayout->GetRootPane()->FindPaneByName("txt_num01", true);
        equipItemBox_sortOptionLabelNeutralBlack = PaneMatGetS16Quad(labelPane, 0);
        equipItemBox_sortOptionLabelNeutralWhite = PaneMatGetS16Quad(labelPane, 1);
        equipItemBox_sortOptionLabelSelectedBlack.a = equipItemBox_sortOptionLabelNeutralBlack.a;
        equipItemBox_sortOptionLabelSelectedWhite.a = equipItemBox_sortOptionLabelNeutralWhite.a;
        equipItemBox_sortOptionLabelAltBlack.a = equipItemBox_sortOptionLabelNeutralBlack.a;
        equipItemBox_sortOptionLabelAltWhite.a = equipItemBox_sortOptionLabelNeutralWhite.a;
        onEIBFileLoaded();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return 1;
    }
    if (mIconFile == h) {
        mIconMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100, "CEquipItemBoxTex", 1);
        CLayoutRegionScope host(&mIconMemRegion);
        u8* buf2 = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mIconArcResAcc = CLibLayout::createArcResourceAccessor();
        mIconArcResAcc->Attach(buf2, "arc");
        onEIBFileLoaded();
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return 1;
    }
    if (mMesBdatFile == h) {
        u8* buf3 = mMesBdatFile->getData();
        CBdat::getInstance();  // result not used
        if (CBdat::getFP("MNU_skill") == nullptr) {
            CBdat::setBdatEntry(5, buf3);
        }
        equipItemBoxSkillTextTable = CBdat::getFP("MNU_skill");
        onEIBFileLoaded();
        mMesBdatFile = nullptr;
        return 1;
    }
    return 0;
}

// Black and white of the sort menu, the tabs and the cells. name-guess
CColorS10 equipItemBox_sortMenuColorSrcBlack(0);
CColorS10 equipItemBox_sortMenuColorSrcWhite(0);
CColorS10 equipItemBox_sortMenuTabNeutralBlack(0x79, 0x49, 0x7, 0x0);
CColorS10 equipItemBox_sortMenuTabNeutralWhite(0xed, 0xcd, 0x83, 0x0);
CColorS10 equipItemBox_sortMenuTabSelectedBlack(0x1a, 0x43, 0x53, 0x0);
CColorS10 equipItemBox_sortMenuTabSelectedWhite(0xc4, 0xe8, 0xeb, 0x0);
CColorS10 equipItemBox_sortMenuTabColor2Black(0x74, 0x54, 0x1d, 0x0);
CColorS10 equipItemBox_sortMenuTabColor2White(0xd5, 0xb9, 0x78, 0x0);
CColorS10 equipItemBox_sortMenuTabColor3Black(0x3d, 0x68, 0x78, 0x0);
CColorS10 equipItemBox_sortMenuTabColor3White(0xc4, 0xe8, 0xeb, 0x0);
CColorS10 equipItemBox_cellLabelNeutralBlack(0);
CColorS10 equipItemBox_cellLabelNeutralWhite(0);
CColorS10 equipItemBox_cellLabelMutedBlack(0x80, 0x80, 0x80, 0x0);
CColorS10 equipItemBox_cellLabelMutedWhite(0x80, 0x80, 0x80, 0x0);
CColorS10 equipItemBox_kind48LabelNeutralBlack(0);
CColorS10 equipItemBox_kind48LabelNeutralWhite(0);
CColorS10 equipItemBox_kind48LabelMutedBlack(0xff, 0xff, 0xfa, 0x0);
CColorS10 equipItemBox_kind48LabelMutedWhite(0x80, 0x80, 0x80, 0x0);
CColorS10 equipItemBox_sortOptionLabelNeutralBlack(0);
CColorS10 equipItemBox_sortOptionLabelNeutralWhite(0);
CColorS10 equipItemBox_sortOptionLabelSelectedBlack(0x12, 0xa3, 0xe7, 0x0);
CColorS10 equipItemBox_sortOptionLabelSelectedWhite(0xff, 0xff, 0xff, 0x0);
CColorS10 equipItemBox_sortOptionLabelAltBlack(0xb3, 0x9, 0xc0, 0x0);
CColorS10 equipItemBox_sortOptionLabelAltWhite(0xff, 0xff, 0xff, 0x0);
BdatHeader* equipItemBoxSkillTextTable; // name-guess
