#include <stdio.h>
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/Award.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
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
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

// The slots of the equipment: SLOT_HEAD to SLOT_WEAPON.
typedef cf::CtrlObjectParamEquipStats EquipSlots;

CEquipItemGrid::CEquipItemGrid() {
    mCount = 0;
    mCategory = 0;
    mPageCount = 0;
    mPageIndex = 0;
    mPcId = 0;
    u32 i = 0;
    do {
        mItems[(u16)i] = CEquipItemData();
        i++;
    } while (i < 0x400);
}

CEquipItemGrid::~CEquipItemGrid() {}

// Fills the cells with the items of a category. For gems it also looks up the equipment they are set in and its
// owner, and whether they fit a piece of equipment of pieceKind; for weapons and armour whether the character can wear
// them.
void CEquipItemGrid::rebuild(u8 kind, u8 pcId, u8 pieceKind) {
    mCount = 0;
    mPcId = pcId;
    for (u16 i = 0; i < 0x400; i++) {
        mItems[i] = CEquipItemData();
        mPageRows[i] = 6;
    }
    int total = CItemBlock::countPlaces(kind);
    u16 id = 0;
    for (; id < total; id++) {
        CItemData* item = CItemBlock::getKindItem(kind, id);
        if (item == nullptr || item->mBits == 0) continue;
        CEquipItemData* cell = &mItems[mCount++];
        cell->id = id;
        if (kind == ITEM_KIND_GEM) {
            // A gem: find the equipment it is set in and who wears that.
            u32 pieceKinds[6] = {ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
            for (u8 k = 0; k < 6; k++) {
                u8 equipKind = pieceKinds[k];
                u16 slotCount = CItemBlock::countPlaces(equipKind);
                for (u16 equipIndex = 0; equipIndex < slotCount; equipIndex++) {
                    CItemData* equip = CItemBlock::getKindItem(equipKind, equipIndex);
                    if (equip != nullptr && equip->mBits != 0) {
                        int numSlots = equip->getImpl()->getSlotNum(equip);
                        for (u8 slot = 0; slot < numSlots; slot++) {
                            s16 gemId = equip->getImpl()->getSlotGemId(equip, slot);
                            if (gemId != -1 && gemId == cell->id) {
                                cell->mEquipped = 2;
                                for (u8 q = 0; q < getPartyCount(); q++) {
                                    u8 pc = getPartyPcId(q);
                                    cf::CtrlObjectParamEntry* chara = cf::CtrlObjectParamWork::getCharEntry(pc);
                                    s16 wornIndex = 0;
                                    switch (equipKind) {
                                    case ITEM_KIND_WEAPON: wornIndex = chara->equip.items[EquipSlots::SLOT_WEAPON]; break;
                                    case ITEM_KIND_HEAD: wornIndex = chara->equip.items[EquipSlots::SLOT_HEAD]; break;
                                    case ITEM_KIND_BODY: wornIndex = chara->equip.items[EquipSlots::SLOT_BODY]; break;
                                    case ITEM_KIND_ARM: wornIndex = chara->equip.items[EquipSlots::SLOT_ARM]; break;
                                    case ITEM_KIND_WAIST: wornIndex = chara->equip.items[EquipSlots::SLOT_WAIST]; break;
                                    case ITEM_KIND_LEGG: wornIndex = chara->equip.items[EquipSlots::SLOT_LEGG]; break;
                                    }
                                    if (wornIndex == equipIndex) {
                                        cell->mOwnerPc = pc;
                                        cell->mEquipped = 1;
                                        // Position in the panel: the weapon's own slots, then one per armor.
                                        if (k == 0) {
                                            cell->mGemSlot = slot + 1;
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
            switch (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", item->getSkillId())) {
            case SKILL_FITS_WEAPON:
                if (pieceKind != ITEM_KIND_WEAPON) cell->mEquipable = 0;
                break;
            case SKILL_FITS_ARMOUR:
                if (pieceKind == ITEM_KIND_WEAPON) cell->mEquipable = 0;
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
                char columnName[0x20];
                if (kind == ITEM_KIND_WEAPON) {
                    sprintf(columnName, "equip_pc%d", pcId);
                } else {
                    sprintf(columnName, "pc%d", pcId);
                }
                if (BdatGetU8Direct(table, columnName, BdatGetItemId(item->mWord.mId)) != 0) cell->mEquipable = 1;
                if (kind == ITEM_KIND_WEAPON && pcId == 0xb && item->mWord.mId == 0x4c) cell->mEquipable = 1;
                if (kind != ITEM_KIND_WEAPON) {
                    // Heavy and medium armor need their equip skill.
                    BdatHeader* armors = ::cf::CfBdat::spItmEquipListFileData;
                    u8 armType = BdatGetU8Direct(armors, "arm_type", BdatGetItemId(item->mWord.mId));
                    cf::CActorParamSkillTable* status = &cf::CtrlObjectParamWork::getCharEntry(pcId)->mSkillTable;
                    if (armType == ARM_TYPE_HEAVY) {
                        if (!status->TestBit(cf::SKILL_WEARS_HEAVY_ARMOUR)) cell->mEquipable = 0;
                    } else if (armType == ARM_TYPE_MEDIUM) {
                        if (!status->TestBit(cf::SKILL_WEARS_MEDIUM_ARMOUR)) cell->mEquipable = 0;
                    }
                }
            }
            for (u8 q = 0; q < getPartyCount(); q++) {
                u8 pc = getPartyPcId(q);
                cf::CtrlObjectParamEntry* chara = cf::CtrlObjectParamWork::getCharEntry(pc);
                s16 wornIndex = 0;
                switch (kind) {
                case ITEM_KIND_WEAPON: wornIndex = chara->equip.items[EquipSlots::SLOT_WEAPON]; break;
                case ITEM_KIND_HEAD: wornIndex = chara->equip.items[EquipSlots::SLOT_HEAD]; break;
                case ITEM_KIND_BODY: wornIndex = chara->equip.items[EquipSlots::SLOT_BODY]; break;
                case ITEM_KIND_ARM: wornIndex = chara->equip.items[EquipSlots::SLOT_ARM]; break;
                case ITEM_KIND_WAIST: wornIndex = chara->equip.items[EquipSlots::SLOT_WAIST]; break;
                case ITEM_KIND_LEGG: wornIndex = chara->equip.items[EquipSlots::SLOT_LEGG]; break;
                }
                if (wornIndex == cell->id) {
                    cell->mEquipped = 1;
                    cell->mOwnerPc = pc;
                    break;
                }
            }
        }
        cell->mKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep", item->mWord.mId) == 1 ? 1 : 0;
        if (getGameFlag(FLAG_GAME_CLEAR)) cell->mKeep = 0;
    }
    // A page for every 30 items, at least one.
    if (mCategory != kind) {
        float fdiv = (float)mCount / 30.0f;
        mCategory = kind;
        int pages = (int)fdiv;
        float frac = fdiv - (float)pages;
        if (0.0f != frac) pages++;
        mPageCount = pages;
        if (mPageCount == 0) mPageCount = 1;
        mPageIndex = 0;
    }
    if (kind == ITEM_KIND_WEAPON || kind == ITEM_KIND_GEM || kind == ITEM_KIND_HEAD || kind == ITEM_KIND_BODY || kind == ITEM_KIND_ARM ||
        kind == ITEM_KIND_WAIST || kind == ITEM_KIND_LEGG) {
        // The last places are taken by what CItemBlock holds for characters who are away. Then the visible rows of each page.
        int slots = CItemBlock::countPlaces(kind);
        int heldNum = CItemBlock::countHeld(kind);
        for (int k = slots - 1; k >= slots - heldNum; k--) {
            mItems[k].mIsHeld = 1;
        }
        int rowNum = (int)(0.2f * slots);
        for (u8 j = 0;; j++) {
            int rest = rowNum - (j + 1) * 6;
            if (rest < 0) {
                mPageRows[j] = rest + 6;
                break;
            }
        }
    }
    sort();
}

// Pages for the slots of the category, at most 10.
u8 CEquipItemGrid::countPages() {
    f32 places = (f32)(int)CItemBlock::countPlaces(mCategory);
    if (places >= 200.0f) {
        return 10;
    }
    f32 pages = places / 30.0f;
    int count = (int)pages;
    f32 frac = pages - (f32)count;
    if (0.0f != frac) {
        count = count + 1;
    }
    return (u8)count;
}

// Next page; the first after the last.
void CEquipItemGrid::nextPage() {
    mPageIndex++;
    if (mPageIndex >= mPageCount) {
        mPageIndex = 0;
    }
}

// Previous page; the last before the first.
void CEquipItemGrid::prevPage() {
    mPageIndex--;
    if (mPageIndex < 0) {
        mPageIndex = mPageCount - 1;
    }
}

// id of the item in the cell, -1 when it is empty.
s16 CEquipItemGrid::getItemId(u16 index) {
    u16 offset = mPageIndex * 30 + index;
    if (offset < mCount) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(mCategory, item->id);
        if (obj && obj->mBits) {
            return item->id;
        }
    }
    return -1;
}

// Item number of the cell, 0 when it is empty.
u16 CEquipItemGrid::getItemNo(u16 index) {
    u16 offset = mPageIndex * 30 + index;
    if (offset < mCount) {
        CItemData* obj = CItemBlock::getKindItem(mCategory, mItems[offset].id);
        if (obj && obj->mBits) {
            return obj->mWord.mId;
        }
    }
    return 0;
}

// The item of the cell, 0 when it is empty.
CItemData* CEquipItemGrid::getItem(u16 index) {
    u16 offset = mPageIndex * 30 + index;
    if (offset < mCount) {
        CItemData* obj = CItemBlock::getKindItem(mCategory, mItems[offset].id);
        if (obj && obj->mBits) {
            return obj;
        }
    }
    return nullptr;
}

// What the cell shows on its icon: -1 worn or set, -2 the item has gem slots, -3 one with a fixed gem,
// 0 nothing.
s8 CEquipItemGrid::getCellMark(u16 index) {
    u16 offset = mPageIndex * 30 + index;
    if (offset < mCount) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(mCategory, item->id);
        if (obj != nullptr && obj->mBits != 0) {
            switch (mCategory) {
            case ITEM_KIND_WEAPON:
            case ITEM_KIND_HEAD:
            case ITEM_KIND_BODY:
            case ITEM_KIND_ARM:
            case ITEM_KIND_WAIST:
            case ITEM_KIND_LEGG: {
                u8 slotNum = (u8)obj->getImpl()->getSlotNum(obj);
                if (slotNum != 0) {
                    for (u8 i = 0; i < slotNum; i++) {
                        if ((s16)obj->getImpl()->getSlotGemId(obj, i) == -1) {
                            CItemRec* entry = obj->getImpl()->getSlotGem(obj, i);
                            if (entry != nullptr && entry->mSlot.mEnabled != 0) {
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
u8 CEquipItemGrid::getEquipped(u16 index) {
    u16 offset = mPageIndex * 30 + index;
    if (offset < mCount) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(mCategory, item->id);
        if (obj && obj->mBits) {
            return item->mEquipped;
        }
    }
    return 0;
}

// mGemSlot of the cell, 0 when it is empty.
u8 CEquipItemGrid::getGemSlot(u16 index) {
    u16 offset = mPageIndex * 30 + index;
    if (offset < mCount) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(mCategory, item->id);
        if (obj && obj->mBits) {
            return item->mGemSlot;
        }
    }
    return 0;
}

// mEquipable of the cell, 0 when it is empty.
u32 CEquipItemGrid::getEquipable(u16 index) {
    u16 offset = mPageIndex * 30 + index;
    if (offset < mCount) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(mCategory, item->id);
        if (obj && obj->mBits) {
            return item->mEquipable;
        }
    }
    return 0;
}

// mIsHeld of the cell.
u32 CEquipItemGrid::getIsHeld(u32 index) {
    u16 off = mPageIndex * 30 + (int)index;
    if (off < 0x400) {
        return mItems[off].mIsHeld;
    }
    return 0;
}

// Rows with entries on the page shown.
u8 CEquipItemGrid::getPageRows() {
    s8 idx = mPageIndex;
    if (idx >= 0x400) return 0;
    return mPageRows[idx];
}

// mOwnerPc of the cell, 0 when it is empty.
u8 CEquipItemGrid::getOwner(u16 index) {
    u16 offset = mPageIndex * 30 + index;
    if (offset < mCount) {
        CEquipItemData* item = &mItems[offset];
        CItemData* obj = CItemBlock::getKindItem(mCategory, item->id);
        if (obj && obj->mBits) {
            return item->mOwnerPc;
        }
    }
    return 0;
}

// Name of the item, for gems with the rank behind it. 0 for an empty cell.
char* CEquipItemGrid::formatItemName(u32 index) {
    u16 offset = mPageIndex * 30 + index;
    if (offset < mCount) {
        CItemData* item = CItemBlock::getKindItem(mCategory, mItems[offset].id);
        if (item != nullptr) {
            if (item->mBits != 0) {
                sprintf(&mCellName[0], "%s",
                        item->getImpl()->getName(item));
                if (mCategory == ITEM_KIND_GEM) {
                    u32 rank = item->getImpl()->getRank(item);
                    char* rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - ((u8)rank - 1));
                    sprintf(&mCellName[0], "%s%s", &mCellName[0], rankName);
                }
                return &mCellName[0];
            }
        }
    }
    return nullptr;
}

// Sorts by the category's base order, then by the order picked in the sort menu.
void CEquipItemGrid::sort() {
    sortBase(mCategory);
    u8 sortType = (u8)CItemBlock::getSortType(mCategory);
    switch (mCategory) {
    case ITEM_KIND_WEAPON:
        sortByAge();
        switch (sortType) {
        case ITEM_SORT_AGE:
            sortByEquipPc(1);
            break;
        case WEAPON_SORT_DAMAGE:
            sortFixedGemFirst(); sortBySlotNum(); sortByMaxDamage();
            sortByEquipPc(1);
            break;
        case WEAPON_SORT_CRITICAL_RATE:
            sortFixedGemFirst(); sortBySlotNum(); sortByMaxDamage();
            sortByAttLev(); sortByEquipPc(1);
            break;
        case WEAPON_SORT_GUARD_RATE:
            sortFixedGemFirst(); sortBySlotNum(); sortByMaxDamage();
            sortByGrdRate(); sortByEquipPc(1);
            break;
        case WEAPON_SORT_FIXED_GEM_LAST:
            sortByMaxDamage(); sortBySlotNum(); sortFixedGemLast();
            sortByEquipPc(1);
            break;
        case WEAPON_SORT_FIXED_GEM_FIRST:
            sortByMaxDamage(); sortBySlotNum(); sortFixedGemFirst();
            sortByEquipPc(1);
            break;
        case WEAPON_SORT_PRICE:
            sortByPrice();
            break;
        }
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        sortByAge();
        switch (sortType) {
        case ARMOUR_SORT_PHYSICAL_DEFENCE:
            sortByArmType(ARM_TYPE_LIGHT);
            sortByArmType(ARM_TYPE_MEDIUM);
            sortByArmType(ARM_TYPE_HEAVY);
            sortFixedGemFirst(); sortBySlotNum(); sortByArmPhy();
            break;
        case ARMOUR_SORT_ETHER_DEFENCE:
            sortByArmType(ARM_TYPE_LIGHT);
            sortByArmType(ARM_TYPE_MEDIUM);
            sortByArmType(ARM_TYPE_HEAVY);
            sortFixedGemFirst(); sortBySlotNum(); sortByArmEth();
            break;
        case ARMOUR_SORT_LIGHT_FIRST:
            sortFixedGemFirst(); sortBySlotNum(); sortByArmPhy();
            sortByArmType(ARM_TYPE_HEAVY);
            sortByArmType(ARM_TYPE_MEDIUM);
            sortByArmType(ARM_TYPE_LIGHT);
            break;
        case ARMOUR_SORT_MEDIUM_FIRST:
            sortFixedGemFirst(); sortBySlotNum(); sortByArmPhy();
            sortByArmType(ARM_TYPE_HEAVY);
            sortByArmType(ARM_TYPE_LIGHT);
            sortByArmType(ARM_TYPE_MEDIUM);
            break;
        case ARMOUR_SORT_HEAVY_FIRST:
            sortFixedGemFirst(); sortBySlotNum(); sortByArmPhy();
            sortByArmType(ARM_TYPE_MEDIUM);
            sortByArmType(ARM_TYPE_LIGHT);
            sortByArmType(ARM_TYPE_HEAVY);
            break;
        case ARMOUR_SORT_WEIGHT:
            sortByArmType(ARM_TYPE_LIGHT);
            sortByArmType(ARM_TYPE_MEDIUM);
            sortByArmType(ARM_TYPE_HEAVY);
            sortByArmPhy(); sortFixedGemFirst(); sortBySlotNum();
            sortByEvaRate();
            break;
        case ARMOUR_SORT_FIXED_GEM_LAST:
            sortByArmType(ARM_TYPE_LIGHT);
            sortByArmType(ARM_TYPE_MEDIUM);
            sortByArmType(ARM_TYPE_HEAVY);
            sortByArmPhy(); sortBySlotNum(); sortFixedGemLast();
            break;
        case ARMOUR_SORT_FIXED_GEM_FIRST:
            sortByArmType(ARM_TYPE_LIGHT);
            sortByArmType(ARM_TYPE_MEDIUM);
            sortByArmType(ARM_TYPE_HEAVY);
            sortByArmPhy(); sortBySlotNum(); sortFixedGemFirst();
            break;
        case ARMOUR_SORT_PRICE:
            sortByPrice();
            break;
        }
        break;
    case ITEM_KIND_GEM:
        switch (sortType) {
        case ITEM_SORT_AGE:
            sortByAge();
            break;
        case GEM_SORT_RANK:
            sortBySkillValue(); sortBase(mCategory); sortByRank();
            break;
        case GEM_SORT_WEAPON_FIRST:
            sortBase(mCategory); sortBySkillValue(); sortByRank();
            sortBySkillAttach(SKILL_FITS_ARMOUR);
            sortBySkillAttach(SKILL_FITS_ALL);
            sortBySkillAttach(SKILL_FITS_WEAPON);
            break;
        case GEM_SORT_ARMOUR_FIRST:
            sortBase(mCategory); sortBySkillValue(); sortByRank();
            sortBySkillAttach(SKILL_FITS_WEAPON);
            sortBySkillAttach(SKILL_FITS_ALL);
            sortBySkillAttach(SKILL_FITS_ARMOUR);
            break;
        case GEM_SORT_BOTH_FIRST:
            sortBase(mCategory); sortBySkillValue(); sortByRank();
            sortBySkillAttach(SKILL_FITS_ARMOUR);
            sortBySkillAttach(SKILL_FITS_WEAPON);
            sortBySkillAttach(SKILL_FITS_ALL);
            break;
        case GEM_SORT_SKILL_1:
            sortBySkillAttach(SKILL_FITS_ARMOUR);
            sortBySkillAttach(SKILL_FITS_WEAPON);
            sortBySkillAttach(SKILL_FITS_ALL);
            sortBySkillValue(); sortByRank(); sortBase(mCategory);
            sortBySkillCategory(1);
            break;
        case GEM_SORT_SKILL_2:
            sortBySkillAttach(SKILL_FITS_ARMOUR);
            sortBySkillAttach(SKILL_FITS_WEAPON);
            sortBySkillAttach(SKILL_FITS_ALL);
            sortBySkillValue(); sortByRank(); sortBase(mCategory);
            sortBySkillCategory(2);
            break;
        case GEM_SORT_SKILL_3:
            sortBySkillAttach(SKILL_FITS_ARMOUR);
            sortBySkillAttach(SKILL_FITS_WEAPON);
            sortBySkillAttach(SKILL_FITS_ALL);
            sortBySkillValue(); sortByRank(); sortBase(mCategory);
            sortBySkillCategory(3);
            break;
        case GEM_SORT_SKILL_4:
            sortBySkillAttach(SKILL_FITS_ARMOUR);
            sortBySkillAttach(SKILL_FITS_WEAPON);
            sortBySkillAttach(SKILL_FITS_ALL);
            sortBySkillValue(); sortByRank(); sortBase(mCategory);
            sortBySkillCategory(4);
            break;
        case GEM_SORT_SKILL_5:
            sortBySkillAttach(SKILL_FITS_ARMOUR);
            sortBySkillAttach(SKILL_FITS_WEAPON);
            sortBySkillAttach(SKILL_FITS_ALL);
            sortBySkillValue(); sortByRank(); sortBase(mCategory);
            sortBySkillCategory(5);
            break;
        case GEM_SORT_SKILL_6:
            sortBySkillAttach(SKILL_FITS_ARMOUR);
            sortBySkillAttach(SKILL_FITS_WEAPON);
            sortBySkillAttach(SKILL_FITS_ALL);
            sortBySkillValue(); sortByRank(); sortBase(mCategory);
            sortBySkillCategory(6);
            break;
        case GEM_SORT_PRICE:
            sortByPrice();
            break;
        }
        break;
    }
}

// name-guess: exchanges two cells through three copies, as the original does in every sort.
static void swapCells(CEquipItemData& a, CEquipItemData& b) {
    CEquipItemData saved(a);
    a = CEquipItemData(b);
    b = CEquipItemData(saved);
}

// name-guess: price factor of the rank of a gem or a crystal.
inline float getRankPriceRate(u8 rank) {
    float rates[7] = {0.0f, 1.0f, 1.2f, 1.5f, 1.8f, 2.0f, 2.5f};
    return rates[rank];
}

// Price of an item: gems by skill and rank, crystals by a quarter of each of its four skills, weapons and
// armour with a fifth more for every gem slot.
u32 CEquipItemGrid::calcPrice(CItemData* item) {
    u16 itemNo = item->getId();
    u16 kind = item->getKind();
    u16 id = BdatGetItemId(itemNo);
    u32 result = 0;

    if (kind == ITEM_KIND_GEM) {
        id = item->getSkillId();
        u8 rank = item->getRank();
        u32 price = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "money", id);
        float rate = getRankPriceRate(rank);
        result = price * rate;
    } else if (kind == ITEM_KIND_CRYSTAL) {
        u8 rank = item->getRank();
        for (u8 i = 0; i < 4; i++) {
            u16 skill = item->getImpl()->getSlotSkillId(item, i);
            if (skill != 0) {
                u16 price = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "money", skill);
                float rate = getRankPriceRate(rank);
                result += 0.25f * (price * rate);
            }
        }
    } else if (ITEM_KIND_WEAPON <= kind && kind <= ITEM_KIND_LEGG) {
        result = BdatGetU16Direct(LookupItemTypeTable(itemNo), "money", id);
        float scale = 1.0f;
        u8 count = item->getImpl()->getSlotNum(item);
        while (count-- != 0) scale += 0.2f;
        result *= scale;
    } else {
        result = BdatGetU16Direct(LookupItemTypeTable(itemNo), "money", id);
    }
    return result * 10;
}

// name-guess: CEquipItemGrid::getRankSlotKey
// Not in the retail image (nothing calls it). Its two column names "rankType" and "jwl_slot" are left in the string pool
// between "money" of calcPrice and "category" of sortBySkillCategory. Sort key of rank type and gem slots.
u32 CEquipItemGrid::getRankSlotKey(CItemData* item) {
    u32 word = item->mBits;
    u8 rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", word >> 20);
    u8 slots = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "jwl_slot", BdatGetItemId(word >> 20));
    return rank * 10 + slots;
}

// Base order of a kind: gems by skill, crystals by kind and element, all others by item number.
void CEquipItemGrid::sortBase(u32 kind) {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            u16 itemNoB;
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            if (kind == ITEM_KIND_GEM) {
                u16 keyB = objB->getImpl()->getSkillId(objB);
                u16 keyA = objA->getImpl()->getSkillId(objA);
                if (keyA > keyB) {
                    swapCells(*a, *b);
                    swapped = 1;
                }
            } else if (kind == ITEM_KIND_CRYSTAL) {
                u32 kA = objA->isDropCrystal();
                u32 kB = objB->isDropCrystal();
                if ((u16)objA->getImpl()->isCylinder(objA) != 0) {
                    kA = 0;
                }
                if ((u16)objB->getImpl()->isCylinder(objB) != 0) {
                    kB = 0;
                }
                if (kA != 0 || kB != 0) {
                    if (kA > kB) {
                        swapCells(*a, *b);
                        swapped = 1;
                    }
                } else if ((u32)((objA->mAttrBits >> 2) & 0x3F) > (u32)((objB->mAttrBits >> 2) & 0x3F)) {
                    swapCells(*a, *b);
                    swapped = 1;
                }
            } else {
                // Default: ascending item id.
                itemNoB = objB->mWord.mId;
                int idA = BdatGetItemId(objA->mWord.mId);
                if (idA > BdatGetItemId(itemNoB)) {
                    swapCells(*a, *b);
                    swapped = 1;
                }
            }
        }
        if (swapped == 0) break;
    }
}

// Lowest age first.
void CEquipItemGrid::sortByAge() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            if (objA->mAge > objB->mAge) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest price first.
void CEquipItemGrid::sortByPrice() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            if (calcPrice(objA) < calcPrice(objB)) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest rank first.
void CEquipItemGrid::sortByRank() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            u16 keyB = objB->getRank();
            if (objA->getRank() < keyB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Puts the gems whose skill has this category first.
void CEquipItemGrid::sortBySkillCategory(int category) {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            u16 keyA = objA->getImpl()->getSkillId(objA);
            u16 keyB = objB->getImpl()->getSkillId(objB);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", keyA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", keyB);
            u32 eqA = (valA == category);
            u32 eqB = (valB == category);
            if (eqA < eqB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Puts the gems whose skill fits this place first.
void CEquipItemGrid::sortBySkillAttach(int attach) {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            u16 keyA = objA->getImpl()->getSkillId(objA);
            u16 keyB = objB->getImpl()->getSkillId(objB);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", keyA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", keyB);
            u32 eqA = (valA == attach);
            u32 eqB = (valB == attach);
            if (eqA < eqB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest damage first.
void CEquipItemGrid::sortByMaxDamage() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            double keyA = getMaxDamage(objA);
            double keyB = getMaxDamage(objB);
            if (keyA < keyB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Most gem slots first.
void CEquipItemGrid::sortBySlotNum() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            u16 keyB = objB->getImpl()->getSlotNum(objB);
            u16 keyA = objA->getImpl()->getSlotNum(objA);
            if (keyA < keyB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Items with a fixed gem first.
void CEquipItemGrid::sortFixedGemFirst() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            bool keyA = hasFixedGem(objA);
            bool keyB = hasFixedGem(objB);
            if (keyA < keyB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Items with a fixed gem last.
void CEquipItemGrid::sortFixedGemLast() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            bool keyA = hasFixedGem(objA);
            bool keyB = hasFixedGem(objB);
            if (keyA > keyB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Weapons of the character the list is for first, or with ownFirst 0 in the order of the characters.
void CEquipItemGrid::sortByEquipPc(u32 ownFirst) {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            u8 keyA = getEquipPc(objA);
            u8 keyB = getEquipPc(objB);
            if (ownFirst != 0) {
                if ((keyA == mPcId) < (keyB == mPcId)) {
                    swapCells(*a, *b);
                    swapped = 1;
                }
            } else {
                if (keyA > keyB) {
                    swapCells(*a, *b);
                    swapped = 1;
                }
            }
        }
        if (swapped == 0) break;
    }
}

// Highest "att_lev" first.
void CEquipItemGrid::sortByAttLev() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            BdatHeader* wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levA = BdatGetU8Direct(wpn, "att_lev", BdatGetItemId(objA->mWord.mId));
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levB = BdatGetU8Direct(wpn, "att_lev", BdatGetItemId(objB->mWord.mId));
            if (levA < levB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest "grd_rate" first.
void CEquipItemGrid::sortByGrdRate() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            BdatHeader* wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levA = BdatGetU8Direct(wpn, "grd_rate", BdatGetItemId(objA->mWord.mId));
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levB = BdatGetU8Direct(wpn, "grd_rate", BdatGetItemId(objB->mWord.mId));
            if (levA < levB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest "arm_phy" first.
void CEquipItemGrid::sortByArmPhy() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            u16 rowA = BdatGetItemId(objA->mWord.mId);
            u16 rowB = BdatGetItemId(objB->mWord.mId);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_phy", rowA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_phy", rowB);
            if (valA < valB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest "arm_eth" first.
void CEquipItemGrid::sortByArmEth() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            u16 rowA = BdatGetItemId(objA->mWord.mId);
            u16 rowB = BdatGetItemId(objB->mWord.mId);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_eth", rowA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_eth", rowB);
            if (valA < valB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Puts the armour of this ArmType first.
void CEquipItemGrid::sortByArmType(int armType) {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            u16 rowA = BdatGetItemId(objA->mWord.mId);
            u16 rowB = BdatGetItemId(objB->mWord.mId);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", rowA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", rowB);
            u32 eqA = (valA == armType);
            u32 eqB = (valB == armType);
            if (eqA < eqB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Lightest first: "eva_rate" is what the armour takes off the agility.
void CEquipItemGrid::sortByEvaRate() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            u16 rowA = BdatGetItemId(objA->mWord.mId);
            u16 rowB = BdatGetItemId(objB->mWord.mId);
            u8 valA = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "eva_rate", rowA);
            u8 valB = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "eva_rate", rowB);
            if (valA > valB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest skill value first.
void CEquipItemGrid::sortBySkillValue() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CEquipItemData* a = &mItems[j];
            CEquipItemData* b = &mItems[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            u32 keyA = objA->getImpl()->getSkillValue(objA);
            u32 keyB = objB->getImpl()->getSkillValue(objB);
            if ((u8)keyA < (u8)keyB) {
                swapCells(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest damage of the weapon. With WEAPON_GROWS it goes by the level of Shulk, up to 999.
double CEquipItemGrid::getMaxDamage(CItemData* item) {
    BdatHeader* weaponList = ::cf::CfBdat::spItmWpnListFileData;
    u16 row = BdatGetItemId(item->mWord.mId);
    u16 result = BdatGetU16Direct(weaponList, "dmg_hi", row);
    u8 flags = BdatGetU8Direct(weaponList, "flag", row);
    if (flags & cf::CtrlObjectParamItemStats::WEAPON_GROWS) {
        cf::CtrlObjectParamEntry* shulk = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
        u16 level = shulk->getTableLevel();
        result = 1.5f * (f32)(int)(result * level);
        if (result >= 999) result = 999;
    }
    return (f32)result;
}

// Whether one of the slots has a fixed gem.
bool CEquipItemGrid::hasFixedGem(CItemData* item) {
    u16 count = item->getImpl()->getSlotNum(item);
    for (u8 i = 0; i < count; i++) {
        CItemRec* entry =
                item->getImpl()->getSlotGem(item, i);
        if (entry != nullptr && entry->mSlot.mEnabled != 0) {
            return true;
        }
    }
    return false;
}

// Character that can use the item, from the columns "equip_pc1" to "equip_pc10".
u8 CEquipItemGrid::getEquipPc(CItemData* item) {
    BdatHeader* weaponTable = ::cf::CfBdat::spItmWpnListFileData;
    u16 row = BdatGetItemId(item->mWord.mId);
    for (u8 i = 1; i <= 10; i++) {
        char buf[0x28];
        sprintf(buf, "equip_pc%d", i);
        if (BdatGetU8Direct(weaponTable, buf, row)) {
            return i;
        }
    }
    // Weapon 0x4C belongs to character 11.
    return (row == 0x4C) ? 0xB : 0;
}

CEIBCur::CEIBCur(nw4r::lyt::ArcResourceAccessor* arcResAcc)
    : mArcResAcc(arcResAcc), mpLayout(nullptr), mpAnimLoop(nullptr), mpAnimOn(nullptr), mActive(0), mState(CUR_STATE_LOOP) {}

CEIBCur::~CEIBCur() {}

void CEIBCur::initLayout() {
    buildLayout(&mpLayout,
                  mArcResAcc,
                  "mf00_reg00_curs07.brlyt");
    bindLayoutAnimTransform(mpLayout,
                  &mpAnimLoop,
                  mArcResAcc,
                  "mf00_reg00_curs07_roop.brlan");
    bindLayoutAnimTransform(mpLayout,
                  &mpAnimOn,
                  mArcResAcc,
                  "mf00_reg00_curs07_on.brlan");
    mpLayout->UnbindAllAnimation();
    Idle();
}

// Moves the animation of the cursor on.
void CEIBCur::Update() {
    if (mpLayout == nullptr) return;
    switch (mState) {
    case CUR_STATE_LOOP:
        advanceAnimTransform(mpAnimLoop, 1.0f);
        break;
    case CUR_STATE_ON:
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
    mpAnimLoop = nullptr;
    mpAnimOn = nullptr;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

void CEIBCur::StepAnim() {
    if (advanceAnimTransform(mpAnimOn, 1.0f) != 0) {
        mState = CUR_STATE_LOOP;
        Idle();
    }
}

// Goes back to the loop animation.
void CEIBCur::Idle() {
    mpLayout->UnbindAnimation(mpAnimOn);
    mpLayout->BindAnimation(mpAnimLoop);
    mpLayout->SetAnimationEnable(mpAnimLoop, true);
    mpAnimLoop->SetFrame(0.0f);
    mpLayout->Animate(0);
}

CEIBPageCur::CEIBPageCur(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CEIBCur(arcResAcc) {}

CEIBPageCur::~CEIBPageCur() {}

// Creates the page arrows and puts them beside the grid.
void CEIBPageCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs09.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs09_roop.brlan");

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
      mOpen(false), mState(EIB_STATE_CLOSED), mReady(false), mIdle(true), mCellCur(nullptr), mPageCur(nullptr), mSelectCur(nullptr), mQuestionWin(0),
      mMessageWin(0), mCursorCol(0), mCursorRow(0), unk_1f6(0), unk_1fa(0), mEquipTarget(0), mEquipChanged(0), mpItemBoxInfo(nullptr),
      mTabCount(0), mTabIndex(0), mQuestionChoice(0), mInSlotSelect(false), mSlotCol(0), mSlotRow(0), unk_378(0), mSortCursor(0),
      mSortTop(0), mDrawCursor(1), mIsEquipKept(false), mFocusItem(nullptr) {
    memset(mTabCategories, 0, 6);
    mSortMenu = CSortMenu();
    {
        CSysWin sysWin(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
        mQuestionWin = sysWin;
    }
    {
        CSysWin sysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
        mMessageWin = sysWin;
    }
    SetDefaultItemSort();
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
void CEquipItemBox::load() {
    mArcFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                           "menu/jp/EquipItemBox.arc",
                                           this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mArcFile);
    mIconFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                           "menu/jp/tpl/ItemIcon.arc",
                                           this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mIconFile);
    mMesBdatFile = CDeviceFile::readFileToBuffer(KyoshinHeap::getMenuBdatBuffer(),
                                                        "common/jp/bdat_menu_mes.bin",
                                                        this, 0, 0);
    mSortMenu.Init();
    mQuestionWin.loadSystemArc();
    mMessageWin.loadSystemArc();
}

// Steps the state of the box, its cursors and its windows.
void CEquipItemBox::update() {
    if (mOpen && mState != EIB_STATE_CLOSED) {
        switch (mState) {
        case EIB_STATE_OPENING:
            stepOpening();
            break;
        case EIB_STATE_CLOSING:
            stepClosing();
            break;
        case EIB_STATE_QUESTION_OPENING:
            stepQuestionOpening();
            break;
        case EIB_STATE_QUESTION_CLOSING:
            if (mQuestionWin.isIdle()) {
                mState = EIB_STATE_OPEN;
            }
            break;
        }
        mpLayout->Animate(0);
        mCellCur.Update();
        mPageCur.Update();
        mSelectCur.Update();
        mSortMenu.Move();
        mQuestionWin.dispatchPhase();
        mMessageWin.dispatchPhase();
    }
}

// Draws the box, its sort menu, cursors and windows.
void CEquipItemBox::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mOpen) return;
    if (mState == EIB_STATE_CLOSED) return;
    drawLayout(mpLayout, drawInfo, 0, 1);
    mSortMenu.Draw(drawInfo);
    u8 pageCount = mGrid.mPageCount;
    u8 pages = (pageCount != 0) ? pageCount : 1;
    if (pages > 1) {
        mPageCur.Draw(drawInfo);
    }
    mQuestionWin.drawLayout(drawInfo);
    if (mDrawCursor != 0 && !mMessageWin.isOpened()) {
        mCellCur.Draw(drawInfo);
    }
    if (!mMessageWin.isOpened()) {
        if (mSortMenu.IsOpen() ||
            mQuestionWin.isOpened() ||
            mInSlotSelect) {
            mSelectCur.DrawLayout(drawInfo);
        }
    }
    mMessageWin.drawLayout(drawInfo);
}

void CEquipItemBox::unload() {
    CBdat::clearEntry(5);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    closeFileHandle(&mMesBdatFile);
    mOpen = false;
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
    mQuestionWin.termLayout();
    mMessageWin.termLayout();
}

// Whether the box and all its windows are loaded.
bool CEquipItemBox::isReady() {
    if (!mSortMenu.IsReady()) return false;
    if (!mQuestionWin.isReady()) return false;
    if (mMessageWin.isReady()) return mReady;
    return false;
}

bool CEquipItemBox::isOpen() { return mOpen; }

bool CEquipItemBox::isIdle() { return mIdle; }

// Whether something lies over the box: a question, the gem slots, the description or the sort menu.
bool CEquipItemBox::isCovered() {
    if (mQuestionWin.isOpened()) return true;
    if (mInSlotSelect) return true;
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    if (pane != nullptr && pane->IsVisible()) return true;
    return mSortMenu.IsOpen();
}

bool CEquipItemBox::isMenuOpen() {
    if (mQuestionWin.isOpened()) {
        return true;
    }
    return mSortMenu.IsOpen();
}

bool CEquipItemBox::isInSlotSelect() { return mInSlotSelect; }

// Whether a message window is open.
bool CEquipItemBox::isSysWinOpen() {
    if (mQuestionWin.isOpened()) {
        return true;
    }
    return mMessageWin.isOpened();
}

// Opens the item box.
void CEquipItemBox::open() {
    if (mState != EIB_STATE_CLOSED) return;
    mState = EIB_STATE_OPENING;
    mIdle = false;
    mEquipChanged = 0;
    fillSortMenu();
    mOpen = true;
    playUISound(0x6d);
}

// Starts to close the box, unless the sort menu is open.
void CEquipItemBox::close() {
    if (mState != EIB_STATE_OPEN) return;
    if (mSortMenu.IsOpen()) return;
    mState = EIB_STATE_CLOSING;
    mIdle = false;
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

// Moves the cursor one up: in the question, the sort menu, the gem slots or the grid.
void CEquipItemBox::cursorUp() {
    if (mMessageWin.isOpened()) return;

    if (mQuestionWin.isOpened()) {
        if (!mQuestionWin.isIdle()) return;
        mQuestionChoice--;
        if (mQuestionChoice < 0) mQuestionChoice = 1;
        refreshCursor();
        playUISound(1);
        return;
    }

    if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        mSortMenu.CursorUp();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mSelectCur.setRootPaneTranslate(&pos);
    } else {
        if (mInSlotSelect) {
            // The previous row whose slot holds a gem, going round at the end.
            CItemBoxPage* page = mpItemBoxInfo->getPage();
            s8 row = mSlotRow - 1;
            while (row != mSlotRow) {
                if (row < 0) row = 3;
                if (page->GetSkillId((u8)(mSlotCol * 4 + row)) != 0) {
                    mSlotRow = row;
                    break;
                }
                row--;
            }
            nw4r::math::VEC3 cursorPos = page->GetPos((u8)(mSlotCol * 4 + mSlotRow));
            mSelectCur.setRootPaneTranslate(&cursorPos);
        } else {
            CEquipItemGrid* grid = &mGrid;
            mCursorRow--;
            if (mCursorRow < -1)
                mCursorRow = grid->getPageRows() - 1;
            refreshCursor();
            refreshDetails();
        }
    }
    playUISound(1);
}

// Moves the cursor one down: in the question, the sort menu, the gem slots or the grid.
void CEquipItemBox::cursorDown() {
    if (mMessageWin.isOpened()) return;
    if (mQuestionWin.isOpened()) {
        if (mQuestionWin.isIdle()) {
            mQuestionChoice++;
            if (mQuestionChoice > 1) mQuestionChoice = 0;
            refreshCursor();
            playUISound(1);
        }
        return;
    }
    if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        mSortMenu.CursorDown();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mSelectCur.setRootPaneTranslate(&pos);
    } else if (mInSlotSelect) {
        // The next row whose slot holds a gem, going round at the end.
        CItemBoxPage* page = mpItemBoxInfo->getPage();
        s8 row = mSlotRow + 1;
        while (row != mSlotRow) {
            if (row >= 4) row = 0;
            if (page->GetSkillId((u8)(row + mSlotCol * 4)) != 0) {
                mSlotRow = row;
                break;
            }
            row++;
        }
        nw4r::math::VEC3 cursorPos = page->GetPos((u8)(mSlotRow + mSlotCol * 4));
        mSelectCur.setRootPaneTranslate(&cursorPos);
    } else {
        mCursorRow++;
        if (mCursorRow >= mGrid.getPageRows()) {
            mCursorRow = -1;
        }
        refreshCursor();
        refreshDetails();
    }
    playUISound(1);
}

// Moves the cursor one to the left: in the sort menu, the gem slots, the tabs or the grid, where it goes on to
// the previous page.
void CEquipItemBox::cursorLeft() {
    if (mMessageWin.isOpened()) return;
    if (mQuestionWin.isOpened()) return;
    if (mSortMenu.IsOpen()) {
        if (mSortMenu.IsIdle()) {
            mSortMenu.PageUp();
            nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
            mSelectCur.setRootPaneTranslate(&pos);
            playUISound(1);
        }
        return;
    }
    if (mInSlotSelect) {
        // The previous column whose slot holds a gem, going round at the end.
        CItemBoxPage* page = mpItemBoxInfo->getPage();
        s8 col = mSlotCol - 1;
        while (col != mSlotCol) {
            if (col < 0) col = 2;
            if (page->GetSkillId((u8)(mSlotRow + col * 4)) != 0) {
                mSlotCol = col;
                break;
            }
            col--;
        }
        nw4r::math::VEC3 cursorPos = page->GetPos((u8)(mSlotRow + mSlotCol * 4));
        mSelectCur.setRootPaneTranslate(&cursorPos);
        playUISound(1);
        return;
    }
    if (mCursorRow == -1) {
        if (mTabCount > 1) {
            prevTab();
            refreshCursor();
        }
        return;
    }
    if (mCursorCol == 0) {
        mCursorCol = 4;
        prevPage();
        refreshCursor();
    } else {
        mCursorCol--;
        if (mCursorCol < 0) mCursorCol = 4;
        refreshCursor();
        refreshDetails();
    }
    playUISound(1);
}

// Moves the cursor one to the right: in the sort menu, the gem slots, the tabs or the grid, where it goes on to
// the next page.
void CEquipItemBox::cursorRight() {
    if (mMessageWin.isOpened()) return;
    if (mQuestionWin.isOpened()) return;
    if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        mSortMenu.PageDown();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mSelectCur.setRootPaneTranslate(&pos);
        playUISound(1);
        return;
    }
    if (mInSlotSelect) {
        // The next column whose slot holds a gem, going round at the end.
        CItemBoxPage* page = mpItemBoxInfo->getPage();
        s8 col = mSlotCol + 1;
        while (col != mSlotCol) {
            if (col >= 3) col = 0;
            if (page->GetSkillId((u8)(mSlotRow + col * 4)) != 0) {
                mSlotCol = col;
                break;
            }
            col++;
        }
        nw4r::math::VEC3 cursorPos = page->GetPos((u8)(mSlotRow + mSlotCol * 4));
        mSelectCur.setRootPaneTranslate(&cursorPos);
        playUISound(1);
        return;
    }
    if (mCursorRow == -1) {
        if (mTabCount > 1) {
            nextTab();
            refreshCursor();
        }
        return;
    }
    if (mCursorCol == 4) {
        mCursorCol = 0;
        nextPage();
        refreshCursor();
    } else {
        mCursorCol++;
        if (mCursorCol >= 5) mCursorCol = 0;
        refreshCursor();
        refreshDetails();
    }
    playUISound(1);
}

// Goes to the next page.
void CEquipItemBox::nextPage() {
    if (mQuestionWin.isOpened()) return;
    if (mSortMenu.IsOpen()) return;
    CEquipItemGrid* grid = &mGrid;
    grid->nextPage();
    if (mCursorRow >= grid->getPageRows()) {
        mCursorRow = grid->getPageRows() - 1;
    }
    refreshPage();
    refreshDetails();
    u8 pageCount = grid->mPageCount;
    u8 pages = (pageCount != 0) ? pageCount : 1;
    if (pages != 1) {
        playUISound(0xa);
    }
}

// Goes to the previous page.
void CEquipItemBox::prevPage() {
    if (mQuestionWin.isOpened()) return;
    if (mSortMenu.IsOpen()) return;
    CEquipItemGrid* grid = &mGrid;
    grid->prevPage();
    if (mCursorRow >= grid->getPageRows()) {
        mCursorRow = grid->getPageRows() - 1;
    }
    refreshPage();
    refreshDetails();
    u8 pageCount = grid->mPageCount;
    u8 pages = (pageCount != 0) ? pageCount : 1;
    if (pages != 1) {
        playUISound(0xa);
    }
}

// Sort button: opens the sort menu with the cursor on the order in use, or closes it.
void CEquipItemBox::toggleSortMenu() {
    if (mQuestionWin.isOpened()) return;
    if (mInSlotSelect) return;
    if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        refreshCursor();
        mCellCur.mActive = 1;
        mSelectCur.SetVisible(0);
        mSortMenu.Close();
        playUISound(6);
        return;
    }
    if (!mSortMenu.IsIdle()) return;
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
void CEquipItemBox::cancel(int isSilent) {
    if (mState != EIB_STATE_OPEN) return;
    if (mQuestionWin.isOpened()) {
        if (mQuestionWin.isIdle()) {
            mState = EIB_STATE_QUESTION_CLOSING;
            mQuestionWin.close();
            mSelectCur.SetVisible(0);
            mCellCur.mActive = 1;
            mQuestionChoice = 0;
        }
        return;
    }
    if (mMessageWin.isOpened()) {
        if (mMessageWin.isIdle()) {
            mMessageWin.close();
        }
        return;
    }
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        refreshCursor();
        mCellCur.mActive = 1;
        mSelectCur.SetVisible(0);
        mSortMenu.Close();
    } else if (mInSlotSelect) {
        mInSlotSelect = false;
        mCellCur.mActive = 1;
        mSelectCur.SetVisible(0);
    } else if (pane->IsVisible()) {
        pane->SetVisible(false);
        unk_378 = 0;
    }
    if (isSilent == 0) {
        playUISound(6);
    }
}

// Confirm button: answers the question, picks the sort order, or puts the selected item on or takes it off. Asks
// first when the item is worn by another member or set elsewhere. With all slots filled, award 120 counts.
void CEquipItemBox::confirm() {
    if (mState != EIB_STATE_OPEN) return;
    if (mInSlotSelect) return;
    if (mQuestionWin.isOpened()) {
        if (!mQuestionWin.isIdle()) return;
        mState = EIB_STATE_QUESTION_CLOSING;
        mQuestionWin.close();
        mSelectCur.SetVisible(0);
        mCellCur.mActive = 1;
        if (mQuestionChoice == 0) {
            takeOffSelected();
        } else {
            return;
        }
    }
    if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        CItemBlock::setSortType(mTabCategories[mTabIndex], (u8)mSortMenu.GetSelect());
        mSortCursor = mSortMenu.GetCursor();
        mSortTop = mSortMenu.GetTop();
        cancel(1);
        mCursorCol = 0;
        if (mCursorRow > 0) {
            mCursorRow = 0;
        }
        refreshCursor();
        mGrid.mPageIndex = 0;
        rebuildGrid(0);
        playUISound(3);
        return;
    }
    if (mCursorRow == -1) return;
    CEquipItemGrid* grid = &mGrid;
    u8 idx = (u8)(mCursorCol + (u8)mCursorRow * 5);
    u8 owned = grid->getEquipped(idx);
    if (owned != 0 && !mQuestionWin.isOpened()) {
        u8 member = (mEquipTarget >> 8) & 0xff;
        if (getPartyPcId(member) != grid->getOwner(idx)) {
            // Held by another party member: ask before moving it.
            mState = EIB_STATE_QUESTION_OPENING;
            u32 questionRow = 134;
            u32 yesRow = 135;
            u32 noRow = 136;
            if (mTabCategories[mTabIndex] == ITEM_KIND_GEM) {
                if (owned == 1) {
                    questionRow = 139;
                } else if (owned == 2) {
                    questionRow = 140;
                }
                yesRow = 141;
                noRow = 142;
            }
            char* question = BdatGetStrByTableKey("MNU_item", "name", questionRow);
            char* yes = BdatGetStrByTableKey("MNU_item", "name", yesRow);
            char* no = BdatGetStrByTableKey("MNU_item", "name", noRow);
            mQuestionWin.setTexts(question, nullptr);
            mQuestionWin.setAnswers(yes, no);
            mQuestionWin.setButtonHelp(0);
            mQuestionWin.open();
            mCellCur.mActive = 0;
            mQuestionChoice = 0;
            return;
        }
        u32 slot = mEquipTarget & 0xf;
        if (mTabCategories[mTabIndex] == ITEM_KIND_GEM && slot != grid->getGemSlot(idx)) {
            // The gem is set in another slot of the same member.
            mState = EIB_STATE_QUESTION_OPENING;
            char* question = BdatGetStrByTableKey("MNU_item", "name", 137);
            char* yes = BdatGetStrByTableKey("MNU_item", "name", 141);
            char* no = BdatGetStrByTableKey("MNU_item", "name", 142);
            mQuestionWin.setTexts(question, nullptr);
            mQuestionWin.setAnswers(yes, no);
            mQuestionWin.setButtonHelp(0);
            mQuestionWin.open();
            mCellCur.mActive = 0;
            mQuestionChoice = 0;
            return;
        }
        if (takeOffSelected() != 0) {
            mEquipChanged = 1;
            playUISound(118);
        }
        return;
    }
    s16 itemIndex = grid->getItemId(idx);
    u16 itemNo = grid->getItemNo(idx);
    if (itemNo == 0) return;
    u16 kind = BdatGetItemType(itemNo);
    BdatGetItemId(itemNo);
    u8 member = (mEquipTarget >> 8) & 0xff;
    u8 slot = mEquipTarget & 0xf;
    u8 gemSlot;
    u8 pieceKind = (mEquipTarget >> 4) & 0xf;
    switch (slot) {
    case GEM_SLOT_WEAPON_1:
    case GEM_SLOT_WEAPON_2:
    case GEM_SLOT_WEAPON_3:
        pieceKind = ITEM_KIND_WEAPON;
        break;
    case GEM_SLOT_HEAD:
        pieceKind = ITEM_KIND_HEAD;
        break;
    case GEM_SLOT_BODY:
        pieceKind = ITEM_KIND_BODY;
        break;
    case GEM_SLOT_ARM:
        pieceKind = ITEM_KIND_ARM;
        break;
    case GEM_SLOT_WAIST:
        pieceKind = ITEM_KIND_WAIST;
        break;
    case GEM_SLOT_LEGG:
        pieceKind = ITEM_KIND_LEGG;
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
        u32 searchTypes[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2, cf::CfObjEnumList::ENUM_MEMBER_3};
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(searchTypes[member], 0);
        if (holder.get()->mObjList.mCount >= 1) {
            cf::CfObjEnumList::sObjInfo* info = holder.get()->getEntryAt(0);
            if (info->object != nullptr) {
                getCfObjectPc(info->object);
                if (kind != ITEM_KIND_GEM) {
                    switch (kind) {
                    case ITEM_KIND_WEAPON:
                        entry->setEquipWeapon(itemIndex);
                        break;
                    case ITEM_KIND_HEAD:
                        entry->setEquipHead(itemIndex);
                        break;
                    case ITEM_KIND_BODY:
                        entry->setEquipBody(itemIndex);
                        break;
                    case ITEM_KIND_ARM:
                        entry->setEquipArm(itemIndex);
                        break;
                    case ITEM_KIND_WAIST:
                        entry->setEquipWaist(itemIndex);
                        break;
                    case ITEM_KIND_LEGG:
                        entry->setEquipLeg(itemIndex);
                        break;
                    }
                    entry->copyParamToActor();
                    playUISound(18);
                    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
                    if (pane != nullptr) {
                        pane->SetVisible(false);
                        unk_378 = 0;
                    }
                } else {
                    s16 pieceId = -1;
                    switch (pieceKind) {
                    case ITEM_KIND_WEAPON:
                        pieceId = entry->equip.items[EquipSlots::SLOT_WEAPON];
                        break;
                    case ITEM_KIND_HEAD:
                        pieceId = entry->equip.items[EquipSlots::SLOT_HEAD];
                        break;
                    case ITEM_KIND_BODY:
                        pieceId = entry->equip.items[EquipSlots::SLOT_BODY];
                        break;
                    case ITEM_KIND_ARM:
                        pieceId = entry->equip.items[EquipSlots::SLOT_ARM];
                        break;
                    case ITEM_KIND_WAIST:
                        pieceId = entry->equip.items[EquipSlots::SLOT_WAIST];
                        break;
                    case ITEM_KIND_LEGG:
                        pieceId = entry->equip.items[EquipSlots::SLOT_LEGG];
                        break;
                    }
                    CItemData* piece = CItemBlock::getKindItem(pieceKind, pieceId);
                    if (piece != nullptr && piece->mBits != 0) {
                        piece->getImpl()->setSlotGemId(piece, gemSlot, itemIndex);
                    }
                    playUISound(20);
                    countPlayAward(AWARD_GEM_SET);
                }
                mEquipChanged = 1;
            }
        }
    } else {
        if (kind != ITEM_KIND_GEM) {
            switch (kind) {
            case ITEM_KIND_WEAPON:
                entry->setEquipWeapon(itemIndex);
                break;
            case ITEM_KIND_HEAD:
                entry->setEquipHead(itemIndex);
                break;
            case ITEM_KIND_BODY:
                entry->setEquipBody(itemIndex);
                break;
            case ITEM_KIND_ARM:
                entry->setEquipArm(itemIndex);
                break;
            case ITEM_KIND_WAIST:
                entry->setEquipWaist(itemIndex);
                break;
            case ITEM_KIND_LEGG:
                entry->setEquipLeg(itemIndex);
                break;
            }
            entry->copyParamToActor();
            playUISound(18);
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
            if (pane != nullptr) {
                pane->SetVisible(false);
                unk_378 = 0;
            }
        } else {
            s16 pieceId = -1;
            switch (pieceKind) {
            case ITEM_KIND_WEAPON:
                pieceId = entry->equip.items[EquipSlots::SLOT_WEAPON];
                break;
            case ITEM_KIND_HEAD:
                pieceId = entry->equip.items[EquipSlots::SLOT_HEAD];
                break;
            case ITEM_KIND_BODY:
                pieceId = entry->equip.items[EquipSlots::SLOT_BODY];
                break;
            case ITEM_KIND_ARM:
                pieceId = entry->equip.items[EquipSlots::SLOT_ARM];
                break;
            case ITEM_KIND_WAIST:
                pieceId = entry->equip.items[EquipSlots::SLOT_WAIST];
                break;
            case ITEM_KIND_LEGG:
                pieceId = entry->equip.items[EquipSlots::SLOT_LEGG];
                break;
            }
            CItemData* piece = CItemBlock::getKindItem(pieceKind, pieceId);
            if (piece != nullptr && piece->mBits != 0) {
                piece->getImpl()->setSlotGemId(piece, gemSlot, itemIndex);
            }
            playUISound(20);
            countPlayAward(AWARD_GEM_SET);
        }
        mEquipChanged = 1;
    }
    if (getGameFlag(FLAG_AWARD + 120) == 0) {
        // Count the filled equipment and gem slots of the current member.
        u8 cats[6] = {ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
        s16 ids[6] = {
            entry->equip.items[EquipSlots::SLOT_WEAPON], entry->equip.items[EquipSlots::SLOT_HEAD],
            entry->equip.items[EquipSlots::SLOT_BODY], entry->equip.items[EquipSlots::SLOT_ARM],
            entry->equip.items[EquipSlots::SLOT_WAIST], entry->equip.items[EquipSlots::SLOT_LEGG]
        };
        u8 filled = 0;
        for (u8 i = 0; i < 6; i++) {
            CItemData* item = CItemBlock::getKindItem(cats[i], ids[i]);
            if (item == nullptr) break;
            u8 slotNum = item->getImpl()->getSlotNum(item);
            for (u8 k = 0; k < slotNum; k++) {
                if ((s16)item->getImpl()->getSlotGemId(item, k) != -1) {
                    filled++;
                } else {
                    CItemRec* rec = item->getImpl()->getSlotGem(item, k);
                    if (rec != nullptr && rec->mSlot.mEnabled) {
                        filled++;
                    }
                }
            }
        }
        if (filled == 8) {
            countPlayAward(AWARD_GEMS_8);
        }
    }
}

// Closes the message shown over the gem slots.
void CEquipItemBox::closeMessage() {
    if (mInSlotSelect && mMessageWin.isOpened()
        && mMessageWin.isIdle()) {
        mMessageWin.close();
    }
}

// Fills the box for a place of the equipment: gems have one tab, equipment has six, and the tab of the place is
// shown, or with keepTab the one that was.
void CEquipItemBox::setTarget(u32 target, CItemData* focusItem, int keepTab) {
    mEquipTarget = target;
    mFocusItem = focusItem;
    u32 tabKind;
    if (keepTab != 0) {
        tabKind = mTabCategories[mTabIndex];
    } else {
        tabKind = (target >> 4) & 0xF;
    }
    u8 kind = (u8)tabKind;
    clearTabs();
    if (kind == ITEM_KIND_GEM) {
        addTab(ITEM_KIND_GEM);
    } else {
        addTab(ITEM_KIND_WEAPON);
        addTab(ITEM_KIND_HEAD);
        addTab(ITEM_KIND_BODY);
        addTab(ITEM_KIND_ARM);
        addTab(ITEM_KIND_WAIST);
        addTab(ITEM_KIND_LEGG);
        switch (kind) {
        case ITEM_KIND_HEAD: mTabIndex = 1; break;
        case ITEM_KIND_BODY: mTabIndex = 2; break;
        case ITEM_KIND_ARM: mTabIndex = 3; break;
        case ITEM_KIND_WAIST: mTabIndex = 4; break;
        case ITEM_KIND_LEGG: mTabIndex = 5; break;
        }
    }
    refreshTabs();
    rebuildGrid(1);
}

// Whether the equipment has changed since the last call.
int CEquipItemBox::takeEquipChanged() {
    u8 val = mEquipChanged;
    mEquipChanged = 0;
    return val;
}

void CEquipItemBox::setItemBoxInfo(CItemBoxInfo* info) { mpItemBoxInfo = info; }

// Fills the grid again for another party member.
void CEquipItemBox::refreshGrid(u32 target, CItemData* item) {
    u8 partyIndex = (target >> 8) & 0xFF;
    u8 pcId = (target != 0) ? getPartyPcId(partyIndex) : 0;
    CEquipItemGrid* grid = &mGrid;
    u8 gemSlot = mEquipTarget & 0xF;
    u8 pieceKind = (mEquipTarget >> 4) & 0xF;
    switch (gemSlot) {
    case GEM_SLOT_WEAPON_1:
    case GEM_SLOT_WEAPON_2:
    case GEM_SLOT_WEAPON_3:
        pieceKind = ITEM_KIND_WEAPON;
        break;
    case GEM_SLOT_HEAD: pieceKind = ITEM_KIND_HEAD; break;
    case GEM_SLOT_BODY: pieceKind = ITEM_KIND_BODY; break;
    case GEM_SLOT_ARM: pieceKind = ITEM_KIND_ARM; break;
    case GEM_SLOT_WAIST: pieceKind = ITEM_KIND_WAIST; break;
    case GEM_SLOT_LEGG: pieceKind = ITEM_KIND_LEGG; break;
    }
    grid->rebuild(mTabCategories[mTabIndex], pcId, pieceKind);
    refreshPage();
}

// Opens the description of the selected gem, or moves the cursor to the gem slots of the item.
void CEquipItemBox::showDescription() {
    if (mState != EIB_STATE_OPEN && mState != EIB_STATE_QUESTION_OPENING) return;
    if (mQuestionWin.isOpened()) return;
    if (mSortMenu.IsOpen()) return;
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    if (pane == nullptr) return;
    if (pane->IsVisible()) {
        if (mInSlotSelect) {
            // Shows the text of the slot, or closes it.
            if (mMessageWin.isOpened()) {
                if (mMessageWin.isIdle()) {
                    mMessageWin.close();
                }
                return;
            }
            u8 idx = (u8)(mSlotRow + mSlotCol * 4);
            CItemBoxPage* page = mpItemBoxInfo->getPage();
            u16 skillId = page->GetSkillId(idx);
            if (skillId == 0) return;
            char* text;
            if (page->GetKind(idx) == ITEM_KIND_GEM) {
                text = page->GetSkillText(idx);
            } else {
                text = BdatGetStrDirect(equipItemBoxSkillTextTable,
                                     "help", skillId);
            }
            mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mMessageWin.setTexts(text, nullptr);
            mMessageWin.setButtonHelp(1);
            mMessageWin.open();
            mCellCur.mActive = 0;
            return;
        }
        // Puts the cursor on the first filled slot; slot 8 wins when it is filled.
        if (mMessageWin.isOpened()) return;
        CItemBoxPage* page =
            mpItemBoxInfo->getPage();
        if (page->SelectFirstSlot()) {
            u8 sel = page->getSelSlot();
            mInSlotSelect = true;
            mSlotCol = sel * 0.25f;
            mSlotRow = (u8)(sel - mSlotCol * 4);
            mCellCur.mActive = 0;
            mSelectCur.SetVisible(1);
            nw4r::math::VEC3 cursorPos = page->GetPos(sel);
            mSelectCur.setRootPaneTranslate(&cursorPos);
            unk_378 = 1;
            playUISound(2);
        } else {
            playUISound(5);
        }
        return;
    }
    if (mMessageWin.isOpened()) return;
    pane->SetVisible(true);
    playUISound(2);
}

// Whether the confirm button does something: always in the sort menu, else only on an item that can be put on.
// mIsEquipKept says that the worn item is one that stays until the game is cleared.
bool CEquipItemBox::canConfirm() {
    mIsEquipKept = false;
    if (!mSortMenu.IsOpen()) {
        u8 idx = (u8)(mCursorCol + mCursorRow * 5);
        CEquipItemGrid* grid = &mGrid;
        if (grid->getEquipable(idx) == 0) return false;
        if (grid->getItemNo(idx) == 0) return false;
        u16 pcId = getPartyPcId((mEquipTarget >> 8) & 0xff);
        cf::CtrlObjectParamEntry* entry = cf::CtrlObjectParamWork::getCharEntry(pcId);
        if (pcId >= 9) return false;
        if (mTabCategories[mTabIndex] == ITEM_KIND_WEAPON && pcId == grid->getOwner(idx)) return false;

        // What the member wears, by the kind of the item.
        s16 equipped[14] = {0};
        equipped[ITEM_KIND_WEAPON] = entry->equip.items[EquipSlots::SLOT_WEAPON];
        equipped[ITEM_KIND_HEAD] = entry->equip.items[EquipSlots::SLOT_HEAD];
        equipped[ITEM_KIND_BODY] = entry->equip.items[EquipSlots::SLOT_BODY];
        equipped[ITEM_KIND_ARM] = entry->equip.items[EquipSlots::SLOT_ARM];
        equipped[ITEM_KIND_WAIST] = entry->equip.items[EquipSlots::SLOT_WAIST];
        equipped[ITEM_KIND_LEGG] = entry->equip.items[EquipSlots::SLOT_LEGG];
        CItemData* item = nullptr;
        s16 equipIndex = equipped[mTabCategories[mTabIndex]];
        if (equipIndex != -1) {
            item = CItemBlock::getKindItem(mTabCategories[mTabIndex], equipIndex);
        }
        if (item != nullptr && item->mBits != 0) {
            bool keep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData,
                                        "item_keep", item->mWord.mId) == 1;
            if (keep && getGameFlag(FLAG_GAME_CLEAR) == 0) {
                mIsEquipKept = true;
                return false;
            }
        }
    }
    return true;
}

// Whether the selected item is worn by the chosen character and is no weapon.
int CEquipItemBox::canTakeOff() {
    u8 idx;
    CEquipItemGrid* grid = &mGrid;
    idx = (u8)(mCursorCol + mCursorRow * 5);
    if (grid->getEquipped(idx) == 0) return 0;
    u8 member = (u8)((mEquipTarget >> 8) & 0xff);
    u8 pcId = getPartyPcId(member);
    u8 ownerPc = (u8)grid->getOwner(idx);
    if (pcId != ownerPc) return 0;
    u16 itemNo = grid->getItemNo(idx);
    u8 kind = (u8)BdatGetItemType(itemNo);
    return (kind - ITEM_KIND_WEAPON) != 0;
}

int CEquipItemBox::getTabCategory() {
    return mTabCategories[mTabIndex];
}

// Number of the gem slot that holds the selected gem: the first number of the equipment plus the slot, 0 for
// none.
u32 CEquipItemBox::findGemSlot() {
    cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId((mEquipTarget >> 8) & 0xFF));
    u8 idx = (u8)((u8)mCursorRow * 5 + mCursorCol);
    s16 target = mGrid.getItemId(idx);
    CEquipItemBoxSlotDef slots[6] = {
        {ITEM_KIND_WEAPON, 0, 0, GEM_SLOT_WEAPON_1}, {ITEM_KIND_HEAD, 0, 0, GEM_SLOT_HEAD},
        {ITEM_KIND_BODY, 0, 0, GEM_SLOT_BODY}, {ITEM_KIND_ARM, 0, 0, GEM_SLOT_ARM},
        {ITEM_KIND_WAIST, 0, 0, GEM_SLOT_WAIST}, {ITEM_KIND_LEGG, 0, 0, GEM_SLOT_LEGG},
    };
    slots[0].item = member->equip.items[EquipSlots::SLOT_WEAPON];
    slots[1].item = member->equip.items[EquipSlots::SLOT_HEAD];
    slots[2].item = member->equip.items[EquipSlots::SLOT_BODY];
    slots[3].item = member->equip.items[EquipSlots::SLOT_ARM];
    slots[4].item = member->equip.items[EquipSlots::SLOT_WAIST];
    slots[5].item = member->equip.items[EquipSlots::SLOT_LEGG];
    for (u8 e = 0; e < 6; e++) {
        s16 equipIndex = slots[e].item;
        if (equipIndex == -1) continue;
        CItemData* obj = CItemBlock::getKindItem(slots[e].kind, equipIndex);
        if (obj == nullptr) continue;
        if (obj->mBits == 0) continue;
        u8 count = (u8)obj->getImpl()->getSlotNum(obj);
        for (u8 i = 0; i < count; i++) {
            int gemIndex = (s16)obj->getImpl()
                           ->getSlotGemId(obj, i);
            if (gemIndex == -1) continue;
            if (gemIndex == target) return (u8)(i + slots[e].firstGemSlot);
        }
    }
    return 0;
}

// Moves the cursor up to the tabs.
void CEquipItemBox::cursorToTabs() {
    if (mCursorRow == -1) return;
    if (mInSlotSelect) return;
    if (mSortMenu.IsOpen()) return;
    if (mMessageWin.isOpened()) return;
    if (mQuestionWin.isOpened()) return;
    mCursorRow = -1;
    refreshCursor();
    refreshDetails();
    playUISound(2);
}

// Number of the button help for what is shown, 0 while a message window is open.
int CEquipItemBox::getHelpRow() {
    if (mQuestionWin.isOpened()) return 0;
    if (mMessageWin.isOpened()) return 0;
    bool manyParty = getPartyCount() > 1;
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("nul_inf", true);
    bool vis = pane->IsVisible();
    if (mSortMenu.IsOpen()) return 0x2b;
    if (mInSlotSelect) return 0x22;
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

// Whether the chosen character wears the selected item.
bool CEquipItemBox::isOwnItem() {
    u32 ownerPc;
    u8 idx = (u8)mCursorRow;
    if ((s8)idx == -1) return false;
    idx = idx * 5 + mCursorCol;
    u32 member = (mEquipTarget >> 8) & 0xff;
    CEquipItemGrid* grid = &mGrid;
    ownerPc = grid->getOwner(idx);
    u32 pcId = getPartyPcId(member);
    return pcId == ownerPc;
}

void CEquipItemBox::stepOpening() {
    float f = 1.0f;
    if (advanceAnimTransform(mAnimIn, f) != 0) {
        mState = EIB_STATE_OPEN;
        mIdle = true;
        mCellCur.mActive = 1;
        mPageCur.mActive = 1;
        refreshCursor();
    }
}

void CEquipItemBox::stepClosing() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = true;
        mState = EIB_STATE_CLOSED;
        mOpen = false;
    }
}

// The question is shown: goes on with its cursor.
void CEquipItemBox::stepQuestionOpening() {
    if (mQuestionWin.isIdle()) {
        mState = EIB_STATE_OPEN;
        mSelectCur.SetVisible(1);
        refreshCursor();
    }
}

// After each loaded file: once the layout and the icons are there, the box is ready. name-guess
void CEquipItemBox::onFileLoaded() {
    if (mpLayout == nullptr || mIconArcResAcc == nullptr) return;
    updatePartyList(0);
    mReady = true;
}

// Puts the plate behind the item on the cell: gems by element, other items by icon_base. A held place shows a
// fixed picture.
void CEquipItemBox::setCellBase(u16 itemNo, CItemData* item,
                                                   u8 i, u32 isHeld) {
    CItemData* cellItem = item != nullptr ? item : nullptr;
    void* res = nullptr;
    if (cellItem != nullptr && cellItem->mWord.mKind == ITEM_KIND_GEM) {
        // A gem has the plate for the element of its skill.
        char* name = nullptr;
        u16 skillId = cellItem->getImpl()->getSkillId(cellItem);
        switch (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", skillId)) {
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
        if (itemNo != 0) {
            char* name = MakeTplNameSysFile(
                BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon_base", itemNo));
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
    if (isHeld != 0) {
        if (mTabCategories[mTabIndex] == ITEM_KIND_GEM) {
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg10_base21.tpl", nullptr);
        } else {
            res = mIconArcResAcc->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg10_base20.tpl", nullptr);
        }
    }
    if (res != nullptr) {
        char paneName[0x20];
        sprintf(paneName, "pic_btnbs%02d", i + 1);
        PaneSetTexPaletteByName(mpLayout, paneName, static_cast<TPLPalette*>(res));
    }
}

void CEquipItemBox::setCellIcon(u16 itemNo, CItemData* item, u8 i) {
    // Gems and crystals have the icon of their rank, the others that of their item number.
    CItemData* cellItem = item != nullptr ? item : nullptr;
    void* res = nullptr;
    if (cellItem != nullptr) {
        if (cellItem->mWord.mKind == ITEM_KIND_GEM) {
            char* name = nullptr;
            u16 rank =
                cellItem->getRank();
            switch (rank) {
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
            if (cellItem->isDropCrystal() || cellItem->isListCrystal()) {
                char* name = nullptr;
                u16 rank =
                    cellItem->getRank();
                switch (rank) {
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
        if (itemNo != 0) {
            char* name = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", itemNo));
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
        char paneName[0x20];
        sprintf(paneName, "pic_icon%02d", i + 1);
        PaneSetTexPaletteByName(mpLayout, paneName, static_cast<TPLPalette*>(res));
    }
}

// Text on a cell: the rank of gems and crystals, a count, or the mark for gem slots or a fixed gem.
void CEquipItemBox::setCellText(s8 mark,
                                                   CItemData* item, u8 i) {
    CItemData* cellItem = (item != nullptr) ? item : nullptr;
    char bufName[0x20];
    sprintf(bufName, "txt_num%02d", i + 1);
    u8 kind = (cellItem != nullptr) ? cellItem->mWord.mKind : 0;
    char bufText[0x20];
    if (kind == ITEM_KIND_GEM || kind == ITEM_KIND_CRYSTAL) {
        CItemImpl* impl = cellItem->getImpl();
        u32 rank = impl->getRank(cellItem);
        char* rankName = BdatGetStrByTableKey("MNU_item", "name",
                                  0x1e - ((u8)rank - 1));
        sprintf(bufText, "%s", rankName);
        PaneSetTevColorsByName(mpLayout, bufName, &equipItemBox_cellTextBlack, &equipItemBox_cellTextWhite);
    } else if (mark > 0) {
        sprintf(bufText, "%d", mark);
        PaneSetTevColorsByName(mpLayout, bufName, &equipItemBox_cellTextBlack, &equipItemBox_cellTextWhite);
    } else if (mark == 0) {
        sprintf(bufText, "");
    } else if (mark == -2) {
        sprintf(bufText, getGemSlotMarkText());
        PaneSetTevColorsByName(mpLayout, bufName, &equipItemBox_gemSlotMarkBlack, &equipItemBox_gemSlotMarkWhite);
    } else if (mark == -3) {
        sprintf(bufText, getFixedGemMarkText());
        PaneSetTevColorsByName(mpLayout, bufName, &equipItemBox_fixedGemMarkBlack, &equipItemBox_fixedGemMarkWhite);
    } else {
        sprintf(bufText, "");
    }
    LayoutSetTextBoxText(mpLayout, bufName, bufText, nullptr);
}

// Shows the mark of a cell: worn, by this member or another, or set in equipment, and darkens it when it cannot be
// used.
void CEquipItemBox::setCellEquipMark(u8 equipped, int cell, int isOwn, u32 isUsable) {
    int cellNum = cell + 1;
    char paneName[0x20];
    sprintf(paneName, "pic_eq%02d", cellNum);
    void* res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
    if (equipped == 1) {
        if (isOwn != 0) {
            res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", nullptr);
        } else {
            res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr);
        }
    } else if (equipped == 2) {
        res = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq03.tpl", nullptr);
    }
    if (res != nullptr) {
        PaneSetTexPaletteByName(mpLayout, paneName, static_cast<TPLPalette*>(res));
    }
    sprintf(paneName, "pic_off%02d", cellNum);
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneName, true);
    pane->SetVisible(isUsable == 0 ? 1 : 0);
}

// Fills the grid for the current tab. With putsFocus the cursor goes to mFocusItem, on whatever page it is.
void CEquipItemBox::rebuildGrid(int putsFocus) {
    CEquipItemGrid* grid = &mGrid;
    u8 kind = mTabCategories[mTabIndex];
    u8 member = (u8)((mEquipTarget >> 8) & 0xFF);
    u8 pcId;
    if (mEquipTarget != 0) pcId = (u8)getPartyPcId(member);
    else pcId = 0;
    u8 gemSlot = (u8)(mEquipTarget & 0xF);
    u8 pieceKind = (u8)((mEquipTarget >> 4) & 0xF);
    switch (gemSlot) {
    case GEM_SLOT_WEAPON_1:
    case GEM_SLOT_WEAPON_2:
    case GEM_SLOT_WEAPON_3:
        pieceKind = ITEM_KIND_WEAPON;
        break;
    case GEM_SLOT_HEAD: pieceKind = ITEM_KIND_HEAD; break;
    case GEM_SLOT_BODY: pieceKind = ITEM_KIND_BODY; break;
    case GEM_SLOT_ARM: pieceKind = ITEM_KIND_ARM; break;
    case GEM_SLOT_WAIST: pieceKind = ITEM_KIND_WAIST; break;
    case GEM_SLOT_LEGG: pieceKind = ITEM_KIND_LEGG; break;
    }
    grid->rebuild(kind, pcId, pieceKind);
    if (putsFocus != 0 && mFocusItem != nullptr) {
        grid->mPageIndex = 0;
        int found = 0;
        mCursorCol = 0;
        mCursorRow = 0;
        do {
            for (u8 col = 0; col < 5; col++) {
                for (u8 row = 0; row < 6; row++) {
                    CItemData* item = grid->getItem((u8)(col + row * 5));
                    if (mFocusItem == item) {
                        mCursorCol = col;
                        found = 1;
                        mCursorRow = row;
                        break;
                    }
                }
                if (found) break;
            }
            if (found) break;
            u8 pages = grid->mPageCount;
            u8 next = (u8)(grid->mPageIndex + 1);
            u8 limit = (pages != 0) ? pages : 1;
            if (next >= limit) break;
            grid->nextPage();
        } while (1);
        mFocusItem = nullptr;
    }
    u8 idx2 = (u8)(mCursorCol + mCursorRow * 5);
    CItemData* item2 = grid->getItem(idx2);
    mpItemBoxInfo->SetItem(mEquipTarget, item2, 1);
    mpItemBoxInfo->SetNamedText(1, grid->formatItemName(idx2));
    u32 allPages = grid->countPages();
    setLayoutTextBoxNumber(mpLayout, "txt_pg01", (u8)allPages);
    refreshPage();
    refreshDetails();
    fillSortMenu();
    if (mpItemBoxInfo->IsReady() != 0) {
        mpItemBoxInfo->ShowPanes(kind);
    }
}

// Shows the page number and fills the 30 cells.
void CEquipItemBox::refreshPage() {
    u8 pcId = getPartyPcId((mEquipTarget >> 8) & 0xFF);
    CEquipItemGrid* grid = &mGrid;
    u8 pages = grid->countPages();
    if (pages > 1) {
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName("nul_pg", true);
        pane->SetVisible(true);
        for (u8 i = 0; i < 10; i++) {
            char holeName[0x20];
            sprintf(holeName, "pic_pghole%02d", i + 1);
            nw4r::lyt::Pane* holePane = mpLayout->GetRootPane()->FindPaneByName(holeName, true);
            holePane->SetVisible((u8)i < pages);
        }
        setLayoutTextBoxNumber(mpLayout, "txt_pg00", (u8)((u8)grid->mPageIndex + 1));
        nw4r::lyt::Pane* cur =
            mpLayout->GetRootPane()->FindPaneByName("pic_pghole_on", true);
        nw4r::math::VEC3 vec = mPageHoleBasePos;
        vec.x += 11.0f * (f32)(u8)(10 - pages) + 11.0f * (f32)((u8)((u8)grid->mPageIndex + 1) - 1);
        cur->SetTranslate(vec);
    } else {
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName("nul_pg", true);
        pane->SetVisible(false);
    }
    for (u8 i = 0; i < 6; i++) {
        char rowName[0x20];
        sprintf(rowName, "pic_hole%02d", i + 1);
        nw4r::lyt::Pane* holePane = mpLayout->GetRootPane()->FindPaneByName(rowName, true);
        if (holePane != nullptr) {
            holePane->SetVisible((u8)i < grid->getPageRows());
        }
    }
    for (u8 i = 0; i < 30; i++) {
        u16 itemNo = grid->getItemNo(i);
        CItemData* item = grid->getItem(i);
        setCellBase(itemNo, item, i, grid->getIsHeld(i));
        setCellIcon(itemNo, item, i);
        setCellText(grid->getCellMark(i), item, i);
        u32 isUsable;
        if (itemNo != 0) {
            isUsable = grid->getEquipable(i);
        } else {
            isUsable = 1;
        }
        setCellEquipMark(grid->getEquipped(i), i, grid->getOwner(i) == pcId, isUsable);
    }
}

// Shows name and details of the selected item and gives them to the info window.
void CEquipItemBox::refreshDetails() {
    u8 idx = (u8)(mCursorCol + mCursorRow * 5);
    CEquipItemGrid* grid = &mGrid;
    if (mCursorRow == -1) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", getTabName(), nullptr);
    } else {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", grid->formatItemName(idx), nullptr);
    }
    if (mpItemBoxInfo->IsReady() == 0) return;
    mpItemBoxInfo->SetItem(mEquipTarget, mCursorRow == -1 ? nullptr : grid->getItem(idx), grid->getEquipable(idx));
    mpItemBoxInfo->SetNamedText(1, grid->formatItemName(idx));
    showItem(mCursorRow == -1 ? 0 : grid->getItemNo(idx), mCursorRow == -1 ? nullptr : grid->getItem(idx));
    mpItemBoxInfo->SetPage(mPage);
}

// Puts the cursor on the selected answer, tab or cell.
void CEquipItemBox::refreshCursor() {
    if (mQuestionWin.isOpened()) {
        mSelectCur.setRootPaneTranslate(&CSysWin::getPaneScreenPos(&mQuestionWin, mQuestionChoice));
    } else {
        if (mCursorRow == -1) {
            char tabName[0x28];
            sprintf(tabName, "pic_cat%02d", mTabIndex + 1);
            nw4r::lyt::Pane* pane =
                mpLayout->GetRootPane()
                    ->FindPaneByName(tabName, true);
            nw4r::math::VEC3 tabPos = AccumPaneWorldPos(pane);
            pane = mpLayout->GetRootPane()
                       ->FindPaneByName("nul_proportion", true);
            tabPos.x *= pane->GetScale().x;
            mCellCur.mpLayout->GetRootPane()->SetTranslate(tabPos);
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
void CEquipItemBox::fillSortMenu() {
    u8 kind = mTabCategories[mTabIndex];
    mSortMenu.CalcSelect(kind, &mSortCursor, &mSortTop);
    int sortNames[12];
    memset(sortNames, 0, 0x30);
    switch (kind) {
    case ITEM_KIND_WEAPON:
        sortNames[0] = 0x44; sortNames[1] = 0x46; sortNames[2] = 0x55; sortNames[3] = 0x56;
        sortNames[4] = 0x47; sortNames[5] = 0x48; sortNames[6] = 0x45;
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        sortNames[0] = 0x44; sortNames[1] = 0x49; sortNames[2] = 0x4a; sortNames[3] = 0x4b;
        sortNames[4] = 0x4c; sortNames[5] = 0x4d; sortNames[6] = 0x54; sortNames[7] = 0x47;
        sortNames[8] = 0x4f; sortNames[9] = 0x45;
        break;
    case ITEM_KIND_GEM:
        sortNames[0] = 0x44; sortNames[1] = 0x59; sortNames[2] = 0x5a; sortNames[3] = 0x5b;
        sortNames[4] = 0x5c; sortNames[5] = 0x5d; sortNames[6] = 0x5e; sortNames[7] = 0x5f;
        sortNames[8] = 0x60; sortNames[9] = 0x61; sortNames[10] = 0x62; sortNames[11] = 0x45;
        break;
    }
    u16 sortType = CItemBlock::getSortType(kind);
    char* name = BdatGetStrByTableKey("MNU_item", "name", sortNames[sortType]);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", name, nullptr);
    if (mSortMenu.IsReady()) {
        mSortMenu.Clear();
        u8 i = 0;
        while (1) {
            if ((int)sortNames[i] <= 0) break;
            mSortMenu.Add(BdatGetStrByTableKey("MNU_item", "name", sortNames[i]));
            i++;
        }
        mSortMenu.SetSelect((u8)(mSortCursor + mSortTop));
    }
}

void CEquipItemBox::clearTabs() {
    memset(mTabCategories, 0, 6);
    mTabCount = 0;
    mTabIndex = 0;
}

void CEquipItemBox::addTab(u8 kind) {
    u8 idx = mTabCount;
    if (idx >= 6) return;
    mTabCategories[idx] = kind;
    mTabCount = idx + 1;
}

// Next tab; the first after the last.
void CEquipItemBox::nextTab() {
    if (mSortMenu.IsOpen()) return;
    u8 tab = mTabIndex + 1;
    mTabIndex = tab;
    if ((int)(s8)tab >= mTabCount) {
        mTabIndex = 0;
    }
    lightTab(0);
    rebuildGrid(0);
    playUISound(0x70);
}

// Previous tab; the last before the first.
void CEquipItemBox::prevTab() {
    if (mSortMenu.IsOpen()) return;
    u8 tab = mTabIndex - 1;
    mTabIndex = tab;
    if ((s8)tab < 0) {
        mTabIndex = mTabCount - 1;
    }
    lightTab(1);
    rebuildGrid(0);
    playUISound(0x70);
}

// Shows the six tabs, the current one lit.
void CEquipItemBox::refreshTabs() {
    for (u8 i = 0; i < 6; i++) {
        char currentName[0x20];
        sprintf(currentName, "pic_tbbcon%02d", i + 1);
        char otherName[0x20];
        sprintf(otherName, "pic_tbbcof%02d", i + 1);
        bool isCurTab = false;
        bool isOtherTab = false;
        u8 kind = mTabCategories[i];
        if (kind != 0) {
            if (i == mTabIndex) {
                isCurTab = true;
                isOtherTab = false;
            } else {
                isCurTab = false;
                isOtherTab = true;
            }
            if ((u32)(kind - ITEM_KIND_HEAD) <= ITEM_KIND_LEGG - ITEM_KIND_HEAD || (int)kind == ITEM_KIND_WEAPON || (int)kind == ITEM_KIND_MATERIAL) {
                PaneSetTevColorsByName(mpLayout, currentName, &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
                PaneSetTevColorsByName(mpLayout, otherName, &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
            } else {
                PaneSetTevColorsByName(mpLayout, currentName, &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
                PaneSetTevColorsByName(mpLayout, otherName, &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
            }
        }
        nw4r::lyt::Pane* currentTab = mpLayout->GetRootPane()->FindPaneByName(currentName, true);
        currentTab->SetVisible(isCurTab);
        nw4r::lyt::Pane* otherTab = mpLayout->GetRootPane()->FindPaneByName(otherName, true);
        otherTab->SetVisible(isOtherTab);
        setTabPicture(kind, i);
    }
    lightTab((u8)mTabIndex);
    rebuildGrid(0);
}

// Shows the picture of a tab.
void CEquipItemBox::setTabPicture(u8 kind, u8 i) {
    void* tex;
    if (kind != 0) {
        char texName[0x20];
        switch (kind) {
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

// Lights the current tab, darkens the one the cursor has left and colours the cells for the category. The cursor has
// come from the next tab with isBack, else from the previous one.
void CEquipItemBox::lightTab(int isBack) {
    s8 tabs[2];
    tabs[0] = mTabIndex;
    tabs[1] = isBack != 0 ? mTabIndex + 1 : mTabIndex - 1;
    if (tabs[1] < 0) {
        tabs[1] = mTabCount - 1;
    } else if (tabs[1] >= mTabCount) {
        tabs[1] = 0;
    }
    for (u32 i = 0; i < 2; i++) {
        char currentName[0x20];
        sprintf(currentName, "pic_tbbcon%02d", tabs[(u8)i] + 1);
        char otherName[0x20];
        sprintf(otherName, "pic_tbbcof%02d", tabs[(u8)i] + 1);
        bool isCurTab = false;
        s32 tab = tabs[(u8)i];
        bool isOtherTab = false;
        if (mTabCategories[tab] != ITEM_KIND_NONE) {
            if (tab == mTabIndex) {
                isCurTab = true;
                isOtherTab = false;
            } else {
                isCurTab = false;
                isOtherTab = true;
            }
        }
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(currentName, true);
        pane->SetVisible(isCurTab);
        pane = mpLayout->GetRootPane()->FindPaneByName(otherName, true);
        pane->SetVisible(isOtherTab);
    }
    u8 tabCategory = mTabCategories[mTabIndex];
    if ((u32)(tabCategory - ITEM_KIND_HEAD) <= ITEM_KIND_LEGG - ITEM_KIND_HEAD || (int)tabCategory == ITEM_KIND_WEAPON ||
        (int)tabCategory == ITEM_KIND_MATERIAL) {
        PaneSetTevColorsByName(mpLayout, "pic_bxbco00", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco01", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco02", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco03", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco04", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco05", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco06", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco07", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco08", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole01", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole02", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole03", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole04", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole05", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole06", &equipItemBox_tabEquipBlack, &equipItemBox_tabEquipWhite);
    } else {
        PaneSetTevColorsByName(mpLayout, "pic_bxbco00", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco01", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco02", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco03", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco04", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco05", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco06", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco07", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_bxbco08", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole01", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole02", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole03", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole04", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole05", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
        PaneSetTevColorsByName(mpLayout, "pic_hole06", &equipItemBox_tabOtherBlack, &equipItemBox_tabOtherWhite);
    }
}

// Shows the details of an item: weapon, armour or gem.
void CEquipItemBox::showItem(u16 itemNo, CItemData* item) {
    clearItem();
    int kind = (u8)BdatGetItemType(itemNo);
    switch (kind) {
    case ITEM_KIND_WEAPON:
        showWeapon(itemNo, item);
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        showArmour(itemNo, item);
        break;
    case ITEM_KIND_GEM:
        showGem(itemNo, item);
        break;
    }
}

// Clears the gem slots and hides the details.
void CEquipItemBox::clearItem() {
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

// Details of a weapon: damage, the two defences and the two rates. With WEAPON_GROWS the damage goes by the level of Shulk.
void CEquipItemBox::showWeapon(u16 itemNo, CItemData* item) {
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
    BdatHeader* weaponList = ::cf::CfBdat::spItmWpnListFileData;
    BdatGetItemType(itemNo);
    u16 row = BdatGetItemId(itemNo);
    u16 damageLow = BdatGetU16Direct(weaponList, "dmg_low", row);
    u16 damageHigh = BdatGetU16Direct(weaponList, "dmg_hi", row);
    u8 armPhy = BdatGetU8Direct(weaponList, "arm_phy", row);
    u8 armEth = BdatGetU8Direct(weaponList, "arm_eth", row);
    u8 attLev = BdatGetU8Direct(weaponList, "att_lev", row);
    float interval = (f32)BdatGetU8Direct(weaponList, "speed", row) / 10.0f;
    u8 grdRate = BdatGetU8Direct(weaponList, "grd_rate", row);
    u8 flags = BdatGetU8Direct(weaponList, "flag", row);
    if (flags & cf::CtrlObjectParamItemStats::WEAPON_GROWS) {
        cf::CtrlObjectParamEntry* shulk = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
        damageLow = 1.4f * (f32)(damageLow * (u16)shulk->getTableLevel());
        damageHigh = 1.5f * (f32)(damageHigh * (u16)shulk->getTableLevel());
        if (damageLow >= 999) damageLow = 999;
        if (damageHigh >= 999) damageHigh = 999;
    }
    for (u8 i = 1; i <= 10; i++) {
        char columnName[0x20];
        sprintf(columnName, "equip_pc%d", i);
        if (BdatGetU8Direct(weaponList, columnName, row)) {
            interval += getAttackInterval(i);
            break;
        }
    }
    calcDamageRate(damageLow, damageHigh, 0, interval);
    char* separator = BdatGetStrByTableKey("MNU_item", "name", 0xb);
    char text[0x20];
    sprintf(text, "%d%s%d", damageLow, separator, damageHigh);
    LayoutSetTextBoxText(mpLayout, "txt_value02", text, nullptr);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", armPhy);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", armEth);
    char* prefix = BdatGetStrByTableKey("MNU_item", "name", 0x7f);
    char* suffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
    if (attLev) {
        sprintf(text, "%s%d%s", prefix, attLev, suffix);
    } else {
        sprintf(text, "%d%s", attLev, suffix);
    }
    LayoutSetTextBoxText(mpLayout, "txt_value04", text, nullptr);
    prefix = BdatGetStrByTableKey("MNU_item", "name", 0x7f);
    suffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
    if (grdRate) {
        sprintf(text, "%s%d%s", prefix, grdRate, suffix);
    } else {
        sprintf(text, "%d%s", grdRate, suffix);
    }
    LayoutSetTextBoxText(mpLayout, "txt_value07", text, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", nullptr);
    PaneSetTevColorsByName(mpLayout, "txt_para01", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &equipItemBox_cellLabelMutedBlack, &equipItemBox_cellLabelMutedWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &equipItemBox_cellLabelMutedBlack, &equipItemBox_cellLabelMutedWhite);
    showGemSlots(itemNo, item);
}

// Details of a piece of armour: the two defences, its weight ("eva_rate") and its type.
void CEquipItemBox::showArmour(u16 itemNo, CItemData* item) {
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
    BdatHeader* armourList = ::cf::CfBdat::spItmEquipListFileData;
    BdatGetItemType(itemNo);
    u16 row = BdatGetItemId(itemNo);
    u8 defense = BdatGetU8Direct(armourList, "arm_phy", row);
    u8 etherDefense = BdatGetU8Direct(armourList, "arm_eth", row);
    u8 weight = BdatGetU8Direct(armourList, "eva_rate", row);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", (u8)defense);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", (u8)etherDefense);
    setLayoutTextBoxNumber(mpLayout, "txt_value22", (u8)weight);
    BdatHeader* equipList = ::cf::CfBdat::spItmEquipListFileData;
    u8 armType = BdatGetU8Direct(equipList, "arm_type", BdatGetItemId(itemNo));
    char* armTypeName;
    switch (armType) {
    case ARM_TYPE_HEAVY: armTypeName = BdatGetStrByTableKey("MNU_item", "name", 0x32); break;
    case ARM_TYPE_MEDIUM: armTypeName = BdatGetStrByTableKey("MNU_item", "name", 0x31); break;
    case ARM_TYPE_LIGHT: armTypeName = BdatGetStrByTableKey("MNU_item", "name", 0x30); break;
    case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13:
        armTypeName = BdatGetStrByTableKey("MNU_item", "name", 0x2e);
        break;
    default: armTypeName = nullptr; break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", armTypeName, nullptr);
    u8 artsType = (u8)armType;
    char* artsTypeName = nullptr;
    switch (artsType) {
    case 4: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x77); break;
    case 5: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x78); break;
    case 6: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x79); break;
    case 7: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7a); break;
    case 8: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7b); break;
    case 9: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7c); break;
    case 10: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7d); break;
    case 11: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7e); break;
    case 12: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7f); break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", artsTypeName, nullptr);
    PaneSetTevColorsByName(mpLayout, "txt_para01", &equipItemBox_cellLabelMutedBlack, &equipItemBox_cellLabelMutedWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &equipItemBox_cellLabelMutedBlack, &equipItemBox_cellLabelMutedWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &equipItemBox_cellLabelMutedBlack, &equipItemBox_cellLabelMutedWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &equipItemBox_cellLabelNeutralBlack, &equipItemBox_cellLabelNeutralWhite);
    showGemSlots(itemNo, item);
}

// Details of a gem: skill, value and what it can be set in.
void CEquipItemBox::showGem(u16 itemNo, CItemData* item) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para51", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value51", true)->SetVisible(true);
    BdatGetItemType(itemNo);
    BdatGetItemId(itemNo);
    u16 skillId = item->getSkillId();
    // Rank text.
    u8 rank = item->getRank();
    char* rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - (rank - 1));
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value50", rankName, nullptr);
    // Skill name.
    char* name = BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", item->getSkillId());
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para51", name, nullptr);
    // Skill value, with the unit of its type.
    if (item->getSkillValue() == 0) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", "", nullptr);
    } else {
        u8 valueType = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "rvs_type", skillId);
        char valueText[0x20];
        if (valueType != CItemBoxGemRec::VALUE_NONE) {
            if (valueType == CItemBoxGemRec::VALUE_PERCENT || valueType == CItemBoxGemRec::VALUE_PERCENT_2) {
                char* unit = BdatGetStrByTableKey("MNU_item", "name", 0x21);
                sprintf(valueText, "%d%s", item->getSkillValue(), unit);
            } else {
                sprintf(valueText, "%d ", item->getSkillValue());
            }
        } else {
            sprintf(valueText, "%d ", item->getSkillValue());
        }
        LayoutSetTextBoxText(mpLayout, "txt_value51", valueText, nullptr);
    }
    // Where the gem can be set.
    u8 attach = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", skillId);
    char* str3 = BdatGetStrByTableKey("MNU_item", "name", attach + 0x15);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para52", str3, nullptr);
    nw4r::lyt::Pane* paneDetail = mpLayout->GetRootPane()->FindPaneByName("txt_para51", true);
    nw4r::lyt::Pane* paneAnchor = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(paneDetail, paneAnchor, mpLayout->GetRootPane());
    mPage.SetSkillId(8, skillId);
    mPage.SetKind(8, ITEM_KIND_GEM);
    mPage.SetRank(8, item->getRank());
    mPage.SetValue(8, item->getSkillValue());
    mPage.SetPos(8, pos);
}

// Fills the three gem rows of the details: icon, value and name for a set gem, for a fixed skill, or for an
// empty slot. The same goes to slots 8 to 10 of the info window.
void CEquipItemBox::showGemSlots(u16 itemNo, CItemData* equip) {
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
                // A gem item is set in the slot.
                CItemData* item = CItemBlock::getKindItem(ITEM_KIND_GEM, gemId);
                BdatHeader* skills = ::cf::CfBdat::getBtlSkillList();
                u32 skillId = item->getSkillId();
                char* rankText = BdatGetStrByTableKey("MNU_item", "name", 0x1e - (item->getRank() - 1));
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
                    u8 valueType = BdatGetU8Direct(skills, "rvs_type", skillId);
                    if (valueType != CItemBoxGemRec::VALUE_NONE) {
                        if (valueType == CItemBoxGemRec::VALUE_PERCENT || valueType == CItemBoxGemRec::VALUE_PERCENT_2) {
                            char* unit = BdatGetStrByTableKey("MNU_item", "name", 0x21);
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
                sprintf(text, "%s%s", BdatGetStrDirect(skills, "name", skillId), rankText);
                setId = skillId;
                rank = item->getRank();
                value = item->getSkillValue();
            } else {
                const CItemRec* gem = piece->getGemSlot(i);
                if (gem != nullptr && gem->mSlot.mEnabled) {
                    // The slot carries a fixed skill.
                    BdatHeader* skills = ::cf::CfBdat::getBtlSkillList();
                    u32 skillId = gem->mSlot.mId;
                    char* rankText = BdatGetStrByTableKey("MNU_item", "name", 0x1e - (gem->mWord.mRank - 1));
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
                        u8 valueType = BdatGetU8Direct(skills, "rvs_type", skillId);
                        if (valueType != CItemBoxGemRec::VALUE_NONE) {
                            if (valueType == CItemBoxGemRec::VALUE_PERCENT || valueType == CItemBoxGemRec::VALUE_PERCENT_2) {
                                char* unit = BdatGetStrByTableKey("MNU_item", "name", 0x21);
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
                    sprintf(text, "%s%s", BdatGetStrDirect(skills, "name", skillId), rankText);
                    setId = skillId;
                    rank = gem->mWord.mRank;
                    value = gem->mWord.mValue;
                } else {
                    // Empty slot.
                    icon = mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg30_crys00.tpl", nullptr);
                    sprintf(name, "txt_ethvalue%02d", (i + 1));
                    LayoutSetTextBoxFmtValue(mpLayout, name, "", nullptr);
                    sprintf(text, "%s", BdatGetStrByTableKey("MNU_item", "name", 0x2a));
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
        mPage.SetSkillId(slot, setId);
        mPage.SetKind(slot, ITEM_KIND_GEM);
        mPage.SetRank(slot, rank);
        if (slot < 12) mPage.mValues[slot] = value;
        mPage.SetPos(slot, pos);
    }
}

// Takes the selected item from its owner: a gem out of the equipment it is set in, armour from the member that
// wears it. If the owner is one of the first three members its model changes. 0 when the item cannot be taken.
int CEquipItemBox::takeOffSelected() {
    u8 idx = (u8)(mCursorCol + (u8)mCursorRow * 5);
    CEquipItemGrid* grid = &mGrid;
    s16 itemIndex = grid->getItemId(idx);
    u16 itemNo = grid->getItemNo(idx);
    if (itemNo != 0) {
        u16 kind = BdatGetItemType(itemNo);
        BdatGetItemId(itemNo);
        if (kind == ITEM_KIND_WEAPON) {
            return 0;
        }
        u8 member = 0;
        if (kind != ITEM_KIND_GEM) {
            for (u8 i = 0; i < getPartyCount(); i++) {
                u8 owner = getPartyPcId(i);
                if (owner == grid->getOwner(idx)) {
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
            u32 searchTypes[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2, cf::CfObjEnumList::ENUM_MEMBER_3};
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(searchTypes[member], 0);
            if (holder.get()->mObjList.mCount >= 1) {
                cf::CfObjEnumList::sObjInfo* info = holder.get()->getEntryAt(0);
                if (info->object != nullptr) {
                    cf::CfObjectPc* pc = getCfObjectPc(info->object);
                    if (kind != ITEM_KIND_GEM) {
                        cf::CtrlObjectParamEntry* owner = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(member));
                        switch (kind) {
                        case ITEM_KIND_WEAPON:
                            owner->setEquipWeapon(-1);
                            break;
                        case ITEM_KIND_HEAD:
                            owner->setEquipHead(-1);
                            break;
                        case ITEM_KIND_BODY:
                            owner->setEquipBody(-1);
                            break;
                        case ITEM_KIND_ARM:
                            owner->setEquipArm(-1);
                            break;
                        case ITEM_KIND_WAIST:
                            owner->setEquipWaist(-1);
                            break;
                        case ITEM_KIND_LEGG:
                            owner->setEquipLeg(-1);
                            break;
                        }
                        owner->copyParamToActor();
                        pc->setupFrame(0);
                    } else {
                        u8 cats[6] = {ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
                        int found = 0;
                        for (u8 c = 0; c < 6; c++) {
                            u8 pieceKind = cats[c];
                            u16 places = CItemBlock::countPlaces(pieceKind);
                            for (u16 j = 0; j < places; j++) {
                                CItemData* piece = CItemBlock::getKindItem(pieceKind, j);
                                if (piece != nullptr && piece->mBits != 0) {
                                    u8 slots = piece->getImpl()->getSlotNum(piece);
                                    for (u8 k = 0; k < slots; k++) {
                                        s16 gem = piece->getImpl()->getSlotGemId(piece, k);
                                        if (gem == itemIndex) {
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
        } else if (kind != ITEM_KIND_GEM) {
            cf::CtrlObjectParamEntry* owner = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(member));
            switch (kind) {
            case ITEM_KIND_WEAPON:
                owner->setEquipWeapon(-1);
                break;
            case ITEM_KIND_HEAD:
                owner->setEquipHead(-1);
                break;
            case ITEM_KIND_BODY:
                owner->setEquipBody(-1);
                break;
            case ITEM_KIND_ARM:
                owner->setEquipArm(-1);
                break;
            case ITEM_KIND_WAIST:
                owner->setEquipWaist(-1);
                break;
            case ITEM_KIND_LEGG:
                owner->setEquipLeg(-1);
                break;
            }
            owner->copyParamToActor();
        } else {
            u8 cats[6] = {ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
            int found = 0;
            for (u8 c = 0; c < 6; c++) {
                u8 pieceKind = cats[c];
                u16 places = CItemBlock::countPlaces(pieceKind);
                for (u16 j = 0; j < places; j++) {
                    CItemData* piece = CItemBlock::getKindItem(pieceKind, j);
                    if (piece != nullptr && piece->mBits != 0) {
                        u8 slots = piece->getImpl()->getSlotNum(piece);
                        for (u8 k = 0; k < slots; k++) {
                            s16 gem = piece->getImpl()->getSlotGemId(piece, k);
                            if (gem == itemIndex) {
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

// Name of the kind of the tab, 0 for the kinds 0 and 1.
char* CEquipItemBox::getTabName() {
    u32 textRow = 0;
    u8 kind = mTabCategories[mTabIndex];
    switch (kind) {
    case ITEM_KIND_WEAPON: textRow = 0x33; break;
    case ITEM_KIND_GEM: textRow = 0x3c; break;
    case ITEM_KIND_HEAD: textRow = 0x34; break;
    case ITEM_KIND_BODY: textRow = 0x35; break;
    case ITEM_KIND_ARM: textRow = 0x36; break;
    case ITEM_KIND_WAIST: textRow = 0x37; break;
    case ITEM_KIND_LEGG: textRow = 0x38; break;
    case ITEM_KIND_CRYSTAL: textRow = 0x3d; break;
    case ITEM_KIND_COLLECT: textRow = 0x3e; break;
    case ITEM_KIND_MATERIAL: textRow = 0x39; break;
    case ITEM_KIND_VALUABLE: textRow = 0x3b; break;
    case ITEM_KIND_ARTS: textRow = 0x3a; break;
    }
    if (textRow != 0) {
        return BdatGetStrByTableKey("MNU_item", "name", textRow);
    }
    return nullptr;
}

// Three files: the main archive builds the windows, the icon archive and the text table follow.
bool CEquipItemBox::OnFileEvent(CEventFile* ev) {
    CFileHandle* handle = ev->mFileHandle;
    if (mArcFile == handle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x20000, "CEquipItemBox", 1);
        CLayoutRegionScope host(&mMemRegion);
        u8* data = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(data, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf02_eqbox.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf02_eqbox_box_in.brlan");
        ApplyFontToTxtPanes(mpLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());
        nw4r::ut::PackedFont* battleFont01 = CUICfManager::getBattleFont01();
        setLayoutTextBoxFont(mpLayout, "txt_pg00", battleFont01);
        setLayoutTextBoxFont(mpLayout, "txt_pg01", battleFont01);
        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        for (u8 i = 1; i <= 0x1e; i++) {
            char paneName[0x20];
            sprintf(paneName, "txt_num%02d", i);
            setLayoutTextBoxFont(mpLayout, paneName, battleFont02);
        }
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mpLayout->Animate(0);
        char* sortTitle = BdatGetStrByTableKey("MNU_item", "name", 4);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soattit", sortTitle, nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", "", nullptr);
        const char* name = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
        u16 picture = BdatGetU16ByTableKey("MNU_kyeassign", name, 0x49);
        char* texName = MakeTplNameSysFile(picture);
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
        mPageHoleBasePos = posPane->GetTranslate();
        equipItemBox_tabLayoutBlack = PaneGetTevColorByName(mpLayout, "pic_tbbcof01", 0);
        equipItemBox_tabLayoutWhite = PaneGetTevColorByName(mpLayout, "pic_tbbcof01", 1);
        equipItemBox_tabOtherBlack.a = equipItemBox_tabLayoutBlack.a;
        equipItemBox_tabOtherWhite.a = equipItemBox_tabLayoutWhite.a;
        equipItemBox_tabEquipBlack.a = equipItemBox_tabLayoutBlack.a;
        equipItemBox_tabEquipWhite.a = equipItemBox_tabLayoutWhite.a;
        equipItemBox_tabColor2Black.a = equipItemBox_tabLayoutBlack.a;
        equipItemBox_tabColor2White.a = equipItemBox_tabLayoutWhite.a;
        equipItemBox_tabColor3Black.a = equipItemBox_tabLayoutBlack.a;
        equipItemBox_tabColor3White.a = equipItemBox_tabLayoutWhite.a;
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
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para01", BdatGetStrByTableKey("MNU_item", "name", 0xa), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para04", BdatGetStrByTableKey("MNU_item", "name", 0xd), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para08", BdatGetStrByTableKey("MNU_item", "name", 0x11), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para10", BdatGetStrByTableKey("MNU_item", "name", 0x12), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para11", BdatGetStrByTableKey("MNU_item", "name", 0xc), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para22", BdatGetStrByTableKey("MNU_item", "name", 0x13), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para50", BdatGetStrByTableKey("MNU_item", "name", 0x18), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para23", BdatGetStrByTableKey("MNU_item", "name", 0x2f), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth01", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth02", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth03", "", nullptr);
        nw4r::lyt::Pane* labelPane =
            mpLayout->GetRootPane()->FindPaneByName("txt_para01", true);
        equipItemBox_cellLabelNeutralBlack = PaneGetTevColor(labelPane, 0);
        equipItemBox_cellLabelNeutralWhite = PaneGetTevColor(labelPane, 1);
        equipItemBox_cellLabelMutedBlack.a = equipItemBox_cellLabelNeutralBlack.a;
        equipItemBox_cellLabelMutedWhite.a = equipItemBox_cellLabelNeutralWhite.a;
        nw4r::lyt::Pane* valuePane =
            mpLayout->GetRootPane()->FindPaneByName("txt_value02", true);
        equipItemBox_valueNeutralBlack = PaneGetTevColor(valuePane, 0);
        equipItemBox_valueNeutralWhite = PaneGetTevColor(valuePane, 1);
        equipItemBox_valueMutedBlack.a = equipItemBox_valueNeutralBlack.a;
        equipItemBox_valueMutedWhite.a = equipItemBox_valueNeutralWhite.a;
        nw4r::lyt::Pane* cellTextPane =
            mpLayout->GetRootPane()->FindPaneByName("txt_num01", true);
        equipItemBox_cellTextBlack = PaneGetTevColor(cellTextPane, 0);
        equipItemBox_cellTextWhite = PaneGetTevColor(cellTextPane, 1);
        equipItemBox_gemSlotMarkBlack.a = equipItemBox_cellTextBlack.a;
        equipItemBox_gemSlotMarkWhite.a = equipItemBox_cellTextWhite.a;
        equipItemBox_fixedGemMarkBlack.a = equipItemBox_cellTextBlack.a;
        equipItemBox_fixedGemMarkWhite.a = equipItemBox_cellTextWhite.a;
        onFileLoaded();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    if (mIconFile == handle) {
        mIconMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100, "CEquipItemBoxTex", 1);
        CLayoutRegionScope host(&mIconMemRegion);
        u8* data = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mIconArcResAcc = CLibLayout::createArcResourceAccessor();
        mIconArcResAcc->Attach(data, "arc");
        onFileLoaded();
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }
    if (mMesBdatFile == handle) {
        u8* data = mMesBdatFile->getData();
        CBdat::getInstance();  // result not used
        if (CBdat::getFP("MNU_skill") == nullptr) {
            CBdat::setBdatEntry(5, data);
        }
        equipItemBoxSkillTextTable = CBdat::getFP("MNU_skill");
        onFileLoaded();
        mMesBdatFile = nullptr;
        return true;
    }
    return false;
}

// Black and white of the tabs, the details and the cells. name-guess
CColorS10 equipItemBox_tabLayoutBlack(0);
CColorS10 equipItemBox_tabLayoutWhite(0);
CColorS10 equipItemBox_tabOtherBlack(0x79, 0x49, 0x7, 0x0);
CColorS10 equipItemBox_tabOtherWhite(0xed, 0xcd, 0x83, 0x0);
CColorS10 equipItemBox_tabEquipBlack(0x1a, 0x43, 0x53, 0x0);
CColorS10 equipItemBox_tabEquipWhite(0xc4, 0xe8, 0xeb, 0x0);
CColorS10 equipItemBox_tabColor2Black(0x74, 0x54, 0x1d, 0x0);
CColorS10 equipItemBox_tabColor2White(0xd5, 0xb9, 0x78, 0x0);
CColorS10 equipItemBox_tabColor3Black(0x3d, 0x68, 0x78, 0x0);
CColorS10 equipItemBox_tabColor3White(0xc4, 0xe8, 0xeb, 0x0);
CColorS10 equipItemBox_cellLabelNeutralBlack(0);
CColorS10 equipItemBox_cellLabelNeutralWhite(0);
CColorS10 equipItemBox_cellLabelMutedBlack(0x80, 0x80, 0x80, 0x0);
CColorS10 equipItemBox_cellLabelMutedWhite(0x80, 0x80, 0x80, 0x0);
CColorS10 equipItemBox_valueNeutralBlack(0);
CColorS10 equipItemBox_valueNeutralWhite(0);
CColorS10 equipItemBox_valueMutedBlack(0xff, 0xff, 0xfa, 0x0);
CColorS10 equipItemBox_valueMutedWhite(0x80, 0x80, 0x80, 0x0);
CColorS10 equipItemBox_cellTextBlack(0);
CColorS10 equipItemBox_cellTextWhite(0);
CColorS10 equipItemBox_gemSlotMarkBlack(0x12, 0xa3, 0xe7, 0x0);
CColorS10 equipItemBox_gemSlotMarkWhite(0xff, 0xff, 0xff, 0x0);
CColorS10 equipItemBox_fixedGemMarkBlack(0xb3, 0x9, 0xc0, 0x0);
CColorS10 equipItemBox_fixedGemMarkWhite(0xff, 0xff, 0xff, 0x0);
BdatHeader* equipItemBoxSkillTextTable; // name-guess
