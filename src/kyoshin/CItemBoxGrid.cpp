
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/makecrystal/CMenuMakeCrystal.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CNumSelect.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/CSortMenu.hpp"
#include <new>
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CExchangeWin.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceSC.hpp"

#include <stdio.h>
#include <string.h>
#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTagProcessorBase.hpp"
#include "kyoshin/CFlagBuffer.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

// Black and white of the cells, labels and values of the item box. name-guess
CColorS10 itemBoxGrid_slotLabelNeutralBlack(0);
CColorS10 itemBoxGrid_slotLabelNeutralWhite(0);
CColorS10 itemBoxGrid_slotLabelUpBlack(0x79, 0x49, 0x07, 0x00);
CColorS10 itemBoxGrid_slotLabelUpWhite(0xED, 0xCD, 0x83, 0x00);
CColorS10 itemBoxGrid_slotLabelDownBlack(0x1A, 0x43, 0x53, 0x00);
CColorS10 itemBoxGrid_slotLabelDownWhite(0xC4, 0xE8, 0xEB, 0x00);
CColorS10 itemBoxGrid_slotValueNeutralBlack(0x74, 0x54, 0x1D, 0x00);
CColorS10 itemBoxGrid_slotValueNeutralWhite(0xD5, 0xB9, 0x78, 0x00);
CColorS10 itemBoxGrid_slotValueUpBlack(0x3D, 0x68, 0x78, 0x00);
CColorS10 itemBoxGrid_slotValueUpWhite(0xC4, 0xE8, 0xEB, 0x00);
CColorS10 itemBoxGrid_shopLabelNeutralBlack(0);
CColorS10 itemBoxGrid_shopLabelNeutralWhite(0);
CColorS10 itemBoxGrid_shopLabelSelectedBlack(0x12, 0xA3, 0xE7, 0x00);
CColorS10 itemBoxGrid_shopLabelSelectedWhite(0xFF, 0xFF, 0xFF, 0x00);
CColorS10 itemBoxGrid_shopValueSelectedBlack(0xB3, 0x09, 0xC0, 0x00);
CColorS10 itemBoxGrid_shopValueSelectedWhite(0xFF, 0xFF, 0xFF, 0x00);
BdatHeader* itemBoxGrid_itemMesATable; // name-guess
BdatHeader* itemBoxGrid_itemMesBTable; // name-guess
BdatHeader* itemBoxGrid_skillTextTable; // name-guess
CItemBoxGridFull* CItemBoxGridFull::spInstance;

CQuestItem::~CQuestItem() {}

// Collects the items that the open quests still need: the condition items (type 2) of the current step.
void CQuestItem::Rebuild() {
    BdatHeader* tbl;
    u16 v;
    mCount = 0;
    for (u32 cat = 1; cat < 0x1b; cat++) {
        u16 id = getFirstQuestId((u16)cat);
        if (id == 0) continue;
        u16 end = getFirstQuestId((u16)(cat + 1));
        for (; id < end; id++) {
            u8 tp = getGameFlag(id + FLAG_QUEST);
            if (tp >= QUEST_STATE_FINISHED_A || tp == QUEST_STATE_NONE || tp == QUEST_STATE_CLOSED) continue;
            tbl = gQuestBdatTables[getQuestMapId(id)];
            if (BdatGetU8Direct(tbl, "type_succ_B1", id)) {
                // The item is the value of the column, not the row.
                #define XB_PUSH(tblArg, key) \
                do { \
                    v = BdatGetU16Direct((tblArg), key, id); \
                    if (v) PushUniqueItemId(v); \
                } while (0)
                if (tp == QUEST_STATE_ACCEPTED) {
                    // Both lookups are issued before either result is tested.
                    u8 typeA = BdatGetU8Direct(tbl, "type_succ_A1", id);
                    u8 typeB = BdatGetU8Direct(tbl, "type_succ_B1", id);
                    if (typeA == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A1");
                    if (typeB == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_B1");
                } else if (tp == QUEST_STATE_A1_DONE) {
                    if (BdatGetU8Direct(tbl, "type_succ_A2", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A2");
                } else if (tp == QUEST_STATE_A2_DONE) {
                    if (BdatGetU8Direct(tbl, "type_succ_A3", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A3");
                } else if (tp == QUEST_STATE_A3_DONE) {
                    if (BdatGetU8Direct(tbl, "type_succ_A4", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A4");
                } else if (tp == QUEST_STATE_B1_DONE) {
                    if (BdatGetU8Direct(tbl, "type_succ_B2", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_B2");
                } else if (tp == QUEST_STATE_B2_DONE) {
                    if (BdatGetU8Direct(tbl, "type_succ_B3", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_B3");
                } else if (tp == QUEST_STATE_B3_DONE) {
                    if (BdatGetU8Direct(tbl, "type_succ_B4", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_B4");
                }
            } else if (BdatGetU8Direct(tbl, "order_succ_A", id)) {
                if (tp == QUEST_STATE_ACCEPTED) {
                    if (BdatGetU8Direct(tbl, "type_succ_A1", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A1");
                } else if (tp == QUEST_STATE_A1_DONE) {
                    if (BdatGetU8Direct(tbl, "type_succ_A2", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A2");
                } else if (tp == QUEST_STATE_A2_DONE) {
                    if (BdatGetU8Direct(tbl, "type_succ_A3", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A3");
                } else if (tp == QUEST_STATE_A3_DONE) {
                    if (BdatGetU8Direct(tbl, "type_succ_A4", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A4");
                }
            } else {
                // Other steps: the conditions that are not met yet.
                CFlagBuffer* obj = CFlagBuffer::build(id);
                if (!obj->queryItemAvail(0, 0)) {
                    if (BdatGetU8Direct(tbl, "type_succ_A1", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A1");
                }
                if (!obj->queryItemAvail(0, 1)) {
                    if (BdatGetU8Direct(tbl, "type_succ_A2", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A2");
                }
                if (!obj->queryItemAvail(0, 2)) {
                    if (BdatGetU8Direct(tbl, "type_succ_A3", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A3");
                }
                if (!obj->queryItemAvail(0, 3)) {
                    if (BdatGetU8Direct(tbl, "type_succ_A4", id) == QUEST_GOAL_ITEM) XB_PUSH(tbl, "cnd_succ_A4");
                }
            }
        }
    }
}
void CQuestItem::PushUniqueItemId(u16 id) {
    if (HasSlotIdMatch(id)) return;
    u32 type = BdatGetItemType(id);
    if (type == ITEM_KIND_VALUABLE) return;
    mIds[mCount++] = (u16)id;
}

// Whether the list holds the item.
bool CQuestItem::HasSlotIdMatch(u16 id) {
    u16 i = 0;
    while (i < mCount) {
        if (mIds[i] == id) return true;
        i++;
    }
    return false;
}

CVisionItem::CVisionItem() {
}

CVisionItem::~CVisionItem() {
}

void CVisionItem::Rebuild() {
    BdatHeader* bdat = CBdat::getFP("MMU_questeve");
    if (!bdat) return;

    u16 count = (u16)CBdat::getMaxRow(bdat);
    for (u16 i = 1; i <= count; i++) {
        if (!getGameFlag((u32)(i + FLAG_QUEST_EVENT))) continue;

        u16 quest = BdatGetU16Direct(bdat, "questID", i);
        if (quest) {
            u8 val = getGameFlag(quest + FLAG_QUEST);
            if (val >= QUEST_STATE_FINISHED_A) continue;
            if (val > BdatGetU8Direct(bdat, "questval", i)) continue;
        } else {
            u8 col6 = BdatGetU8Direct(bdat, "col6ID", i);
            if (col6) {
                u8 need = BdatGetU8Direct(bdat, "col6val", i);
                if (need <= getGameFlag(col6 + FLAG_COL6_POINTS)) continue;
            }
        }

        u16 item = BdatGetU16Direct(bdat, "itemID", i);
        if (item) {
            PushUniqueItemId(item);
        }
    }
}

CArtsBookItem::CArtsBookItem() {
}

CArtsBookItem::~CArtsBookItem() {
}

void CArtsBookItem::Rebuild() {
    BdatHeader* bdat = ::cf::CfBdat::spItmArtsListFileData;
    s32 count = CBdat::getMaxRow(bdat);
    for (u8 i = 1; i <= count; i++) {
        u8 memoryType = BdatGetU8Direct(bdat, "memory_type", i);
        u8 pc = BdatGetU8Direct(bdat, "pc_type", i);
        u8 arts = BdatGetU8Direct(bdat, "get_arts", i);
        u8 slot = BdatGetU8ByTableKey("pc_arts", "idx", arts);
        // Learn state of the art in the character's current arts row.
        cf::CtrlObjectParamEntry* charData = cf::CtrlObjectParamWork::getCharEntry(pc);
        cf::CtrlObjectParamArtsState* cell =
            &charData->artsTable.rows[(u8)charData->getWeaponType()].arts[slot];
        switch (memoryType) {
        case CItemBoxSelRec::BOOK_LEARN:
            if (cell->mLevel != 0) {
                PushUniqueItemId(i);
            }
            break;
        case CItemBoxSelRec::BOOK_LEVEL_LIMIT:
            if ((cell->mFlags >> 7) & 1) {
                PushUniqueItemId(i);
            }
            break;
        case CItemBoxSelRec::BOOK_LEVEL_LIMIT_HIGH:
            if ((cell->mFlags >> 6) & 1) {
                PushUniqueItemId(i);
            }
            break;
        }
    }
}

CItemBoxGridFull::CItemBoxGridFull()
    : mCount(0), mCategory(ITEM_KIND_NONE), mPageCount(0), mPageIndex(0) {
    spInstance = this;
    for (u16 i = 0; i < 0x400; i++) {
        entries[i] = CItemBoxGridEntry(-1, 0, 0, 0, 0, 0, 0, 0);
    }
}

CItemBoxGridFull::~CItemBoxGridFull() {
    spInstance = nullptr;
}

void CItemBoxGridFull::PopulateGridEntries(u8 cat, int ownerIdx, u16 refItemId, int valueMode) {
    mCount = 0;
    // Refill the three lists.
    mVisionItems.Rebuild();
    mQuestItems.Rebuild();
    mArtsBookItems.Rebuild();
    // Empties all cells.
    for (u16 j = 0; j < 0x400; j++) {
        entries[j] = CItemBoxGridEntry(-1, 0, 0, 0, 0, 0, 0, 0);
        mPageRows[j] = 3;
    }
    GridFilter24 filterCopy;
    char nameBuf[32];
    int total = CItemBlock::countKindSlots(cat);
    u16 id = 0;
    GridFilter24 filterBuf = {{2, 4, 5, 6, 7, 8}};
    for (; id < total; id++) {
        CItemData* item = CItemBlock::getKindItem(cat, id);
        if (item == nullptr || item->mBits == 0) continue;
        if (refItemId) {
            u32 refValue = GetScaledItemValue(refItemId, nullptr, valueMode);
            if (refValue > GetScaledItemValue(item->mBits >> 20, item, valueMode)) continue;
        }
        CItemBoxGridEntry* entry = &entries[mCount++];
        entry->id = id;
        if (cat == ITEM_KIND_GEM) {
            // A crystal: look for the equipment it is set in, and for a wearer.
            filterCopy = filterBuf;
            for (u8 subCatIdx = 0; subCatIdx < 6; subCatIdx++) {
                u8 subCat = filterCopy.w[subCatIdx];
                u16 subCount = CItemBlock::countKindSlots(subCat);
                for (u16 subId = 0; subId < subCount; subId++) {
                    CItemData* subItem = CItemBlock::getKindItem(subCat, subId);
                    if (subItem != nullptr && subItem->mBits != 0) {
                        int numSlots = subItem->getImpl()->getSlotNum(subItem);
                        for (u8 slot = 0; slot < numSlots; slot++) {
                            s16 gemId = subItem->getImpl()->getSlotGemId(subItem, slot);
                            if (gemId != -1 && gemId == entry->id) {
                                entry->mEquipped = 2;
                                for (u8 partyIdx = 0; partyIdx < getPartyCount(); partyIdx++) {
                                    cf::CtrlObjectParamEntry* chara =
                                        cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(partyIdx));
                                    s16 equipCheck = 0;
                                    switch (subCat) {
                                        case ITEM_KIND_WEAPON: equipCheck = chara->equip.items[5]; break;
                                        case ITEM_KIND_HEAD: equipCheck = chara->equip.items[0]; break;
                                        case ITEM_KIND_BODY: equipCheck = chara->equip.items[1]; break;
                                        case ITEM_KIND_ARM: equipCheck = chara->equip.items[2]; break;
                                        case ITEM_KIND_WAIST: equipCheck = chara->equip.items[3]; break;
                                        case ITEM_KIND_LEGG: equipCheck = chara->equip.items[4]; break;
                                    }
                                    if (equipCheck == subId) {
                                        entry->mEquipped = 1;
                                        break;
                                    }
                                }
                                break;
                            }
                        }
                    }
                    if (entry->mEquipped != 0) break;
                }
                if (entry->mEquipped != 0) break;
            }
        } else if (ITEM_KIND_WEAPON <= cat && cat <= ITEM_KIND_LEGG) {
            if (ownerIdx) {
                BdatHeader* ownerTbl = nullptr;
                switch (cat) {
                    case ITEM_KIND_WEAPON: ownerTbl = ::cf::CfBdat::spItmWpnListFileData; break;
                    case ITEM_KIND_HEAD: ownerTbl = ::cf::CfBdat::spItmEquipListFileData; break;
                    case ITEM_KIND_BODY: ownerTbl = ::cf::CfBdat::spItmEquipListFileData; break;
                    case ITEM_KIND_ARM: ownerTbl = ::cf::CfBdat::spItmEquipListFileData; break;
                    case ITEM_KIND_WAIST: ownerTbl = ::cf::CfBdat::spItmEquipListFileData; break;
                    case ITEM_KIND_LEGG: ownerTbl = ::cf::CfBdat::spItmEquipListFileData; break;
                }
                if (cat == ITEM_KIND_WEAPON) {
                    sprintf(nameBuf, "equip_pc%d", ownerIdx);
                } else {
                    sprintf(nameBuf, "pc%d", ownerIdx);
                }
                if (BdatGetU8Direct(ownerTbl, nameBuf, BdatGetItemId(item->mBits >> 20)) == 0) {
                    // The character cannot equip it: take the cell back.
                    entry->id = -1;
                    mCount--;
                    continue;
                }
            }
            for (u8 partyIdx = 0; partyIdx < getPartyCount(); partyIdx++) {
                u8 pc = getPartyPcId(partyIdx);
                cf::CtrlObjectParamEntry* chara = cf::CtrlObjectParamWork::getCharEntry(pc);
                s16 equipCheck = 0;
                switch (cat) {
                    case ITEM_KIND_WEAPON: equipCheck = chara->equip.items[5]; break;
                    case ITEM_KIND_HEAD: equipCheck = chara->equip.items[0]; break;
                    case ITEM_KIND_BODY: equipCheck = chara->equip.items[1]; break;
                    case ITEM_KIND_ARM: equipCheck = chara->equip.items[2]; break;
                    case ITEM_KIND_WAIST: equipCheck = chara->equip.items[3]; break;
                    case ITEM_KIND_LEGG: equipCheck = chara->equip.items[4]; break;
                }
                if (equipCheck == entry->id) {
                    if (pc > 8) entry->mKeep = 1;
                    entry->mEquipped = 1;
                    entry->mMarked = true;
                    break;
                }
            }
        }
        if (cat != ITEM_KIND_GEM && cat != ITEM_KIND_CRYSTAL) {
            u16 kind = item->mBits >> 20;
            if (!entry->mKeep) {
                entry->mKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep", kind) != 0;
            }
            entry->mVision = mVisionItems.HasSlotIdMatch(kind);
            entry->mQuest = mQuestItems.HasSlotIdMatch(kind);
            if (cat == ITEM_KIND_ARTS) {
                u16 artsId = BdatGetItemId(kind);
                entry->mArtsBook = mArtsBookItems.HasSlotIdMatch(artsId);
            }
        }
    }
    // Page count = entries / 30 rounded up, at least one page.
    if (mCategory != cat) {
        mCategory = cat;
        float fdiv = (float)mCount / 30.0f;
        int rows = (int)fdiv;
        float frac = fdiv - (float)rows;
        if (0.0f != frac) rows++;
        mPageCount = rows;
        if (mPageCount == 0) mPageCount = 1;
        mPageIndex = 0;
    } else {
        float fdiv = (float)mCount / 30.0f;
        int rows = (int)fdiv;
        float frac = fdiv - (float)rows;
        if (0.0f != frac) rows++;
        mPageCount = rows;
        if (mPageCount == 0) mPageCount = 1;
        if (mPageIndex >= mPageCount) {
            mPageIndex = mPageCount - 1;
        }
    }
    // Equipment, crystals and category 11 have a limited number of slots: mark the slots over the limit and set the
    // visible rows of each page.
    if (cat == ITEM_KIND_WEAPON || cat == ITEM_KIND_GEM || cat == ITEM_KIND_HEAD ||
        cat == ITEM_KIND_BODY || cat == ITEM_KIND_ARM || cat == ITEM_KIND_WAIST || cat == ITEM_KIND_LEGG ||
        cat == ITEM_KIND_MATERIAL) {
        int cnt = CItemBlock::countKindSlots(cat);
        int cap = CItemBlock::getSlotCount(cat);
        for (int k = cnt - 1; k >= cnt - cap; k--) {
            entries[k].mOverLimit = 1;
        }
        int threshold = (int)(0.1f * cnt);
        for (u8 j = 0;; j++) {
            int rest = threshold - (j + 1) * 3;
            if (rest < 0) {
                mPageRows[j] = rest + 3;
                break;
            }
        }
    }
    ResortGridEntries();
}

// Pages for the items of the category, at most 10.
u8 CItemBoxGridFull::CalcPageCount() {
    u32 val = CItemBlock::countKindSlots(mCategory);
    float f = (float)(s32)val;
    if (f >= 200.0f) return 10;
    float div = f / 30.0f;
    s32 result = (s32)div;
    float frac = div - (float)result;
    if (0.0f != frac) result++;
    return result;
}

void CItemBoxGridFull::IncGridPageIndex() {
    mPageIndex++;
    if (mPageIndex >= mPageCount) {
        mPageIndex = 0;
    }
}

void CItemBoxGridFull::DecGridPageIndex() {
    mPageIndex--;
    if (mPageIndex < 0) {
        mPageIndex = mPageCount - 1;
    }
}

// Lookup the item id stored in a grid cell; -1 when the cell is out of
// range or the referenced item object is invalid.
s16 CItemBoxGridFull::GetCellItemId(u16 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset < mCount) {
        CItemData* obj = CItemBlock::getKindItem(mCategory, entries[offset].id);
        if (obj && obj->mBits) {
            return entries[offset].id;
        }
    }
    return -1;
}

// What the item brings when sold: a tenth of its price, half for books, the full price for category 11, plus the
// bonus of skill 0x93 of the party. 0 for an empty cell.
u32 CItemBoxGridFull::GetCellSellPrice(u16 idx) {
    u16 kind;
    cf::CActorParamStatusTable* counters;
    u16 offset = mPageIndex * 0x1e + idx;
    if (offset < mCount) {
        CItemData* obj = CItemBlock::getKindItem(mCategory, entries[offset].id);
        if (obj && obj->mBits) {
            kind = obj->mBits >> 20;
            LookupItemTypeTable(kind);
            u16 type = BdatGetItemType(kind);
            BdatGetItemId(kind);
            u32 price = GetItemBasePrice(obj);

            if (type == ITEM_KIND_MATERIAL) {
            } else if (type == ITEM_KIND_ARTS) {
                price *= 0.5f;
            } else {
                price *= 0.1f;
            }

            u32 rate = 100;
            u8 partyCount = getPartyCount();
            for (u32 i = 0; (u8)i < partyCount; i++) {
                u8 member = getPartyPcId((u8)i);
                cf::CtrlObjectParamEntry* charData = cf::CtrlObjectParamWork::getCharEntry(member);
                counters = &charData->mStatusTable;
                // Members with counter 0x93 add its summed values to the percentage.
                if (counters->TestBit(0x93)) {
                    rate += counters->SumValues(0x93);
                }
            }
            return RoundHalfAway0(0.01f * (float)(price * rate));
        }
    }
    return 0;
}

// What the item is worth in an exchange, plus the bonus of skill 0x8F of the party.
u32 CItemBoxGridFull::GetScaledItemValue(u16 id, CItemData* item, int reserved) {
    CItemData* obj = item ? item : nullptr;
    u16 cat;
    if (item) {
        cat = obj->mBits >> 20;
    } else {
        cat = id;
    }
    LookupItemTypeTable(cat);
    BdatGetItemType(cat);
    BdatGetItemId(cat);
    cf::CActorParamStatusTable* counters;
    u32 result = GetShopItemValue(cat, item);

    if (item) {
        u32 base = 0x64;
        u8 partyCount = getPartyCount();
        for (u8 i = 0; i < partyCount; i++) {
            u8 member = getPartyPcId(i);
            cf::CtrlObjectParamEntry* charData = cf::CtrlObjectParamWork::getCharEntry(member);
            counters = &charData->mStatusTable;
            // Members with counter 0x8F add its summed values to the percentage.
            if (counters->TestBit(0x8f)) {
                base += counters->SumValues(0x8f);
            }
        }
        result = (u32)RoundHalfAway0((float)(result * base) * 0.01f);
    }

    return result;
}

// Lookup entry, check category; return word >> 20 or 0.
u16 CItemBoxGridFull::GetCellKind(u16 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset < mCount) {
        s16 val = entries[offset].id;
        CItemData* obj = CItemBlock::getKindItem(mCategory, val);
        if (obj) {
            u32 w = obj->mBits;
            if (w) return w >> 20;
        }
    }
    return 0;
}

// Lookup entry, check category; return obj ptr or 0.
CItemData* CItemBoxGridFull::GetCellItemPtr(u16 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset < mCount) {
        s16 val = entries[offset].id;
        CItemData* obj = CItemBlock::getKindItem(mCategory, val);
        if (obj && obj->mBits) {
            return obj;
        }
    }
    return nullptr;
}

// What the cell shows on its icon: a count, -1 worn or set, -2 all crystal slots full, -3 a free crystal slot, 0
// nothing.
s8 CItemBoxGridFull::CheckCellState(u16 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset < mCount) {
        CItemBoxGridEntry* entry = &entries[offset];
        CItemData* obj = CItemBlock::getKindItem(mCategory, entry->id);
        if (obj && obj->mBits) {
            switch (mCategory) {
            case ITEM_KIND_WEAPON:
            case ITEM_KIND_HEAD:
            case ITEM_KIND_BODY:
            case ITEM_KIND_ARM:
            case ITEM_KIND_WAIST:
            case ITEM_KIND_LEGG:
                {
                    u8 n = (u8)obj->getImpl()->getSlotNum(obj);
                    if (n != 0) {
                        for (u8 j = 0; j < n; j++) {
                            if ((s16)obj->getImpl()->getSlotGemId(obj, j) == -1) {
                                CItemRec* res =
                                    obj->getImpl()->getSlotGem(obj, j);
                                if (res && (res->mSlotBits & 1)) return -3;
                            }
                        }
                        return -2;
                    }
                    // marked cell: -1, otherwise 0.
                    return entry->mEquipped ? -1 : 0;
                }
            case ITEM_KIND_GEM:
                // marked cell: -1, otherwise 0.
                return entry->mEquipped ? -1 : 0;
            case ITEM_KIND_CRYSTAL:
                return 0;
            case ITEM_KIND_COLLECT:
            case ITEM_KIND_MATERIAL:
            case ITEM_KIND_VALUABLE:
            case ITEM_KIND_ARTS:
                return obj->mNum;
            }
        }
    }
    return 0;
}

// mEquipped of the cell, 0 when it is empty.
u8 CItemBoxGridFull::GetCellEquipped(u16 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset < mCount) {
        CItemBoxGridEntry* entry = &entries[offset];
        CItemData* obj = CItemBlock::getKindItem(mCategory, entry->id);
        if (obj && obj->mBits) {
            return entry->mEquipped;
        }
    }
    return 0;
}

// mQuest of the cell, 0 when it is empty.
int CItemBoxGridFull::GetCellQuest(u16 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset < mCount) {
        CItemBoxGridEntry* entry = &entries[offset];
        CItemData* obj = CItemBlock::getKindItem(mCategory, entry->id);
        if (obj && obj->mBits) {
            return entry->mQuest;
        }
    }
    return 0;
}

// mVision of the cell, 0 when it is empty.
int CItemBoxGridFull::GetCellVision(u16 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset < mCount) {
        CItemBoxGridEntry* entry = &entries[offset];
        CItemData* obj = CItemBlock::getKindItem(mCategory, entry->id);
        if (obj && obj->mBits) {
            return entry->mVision;
        }
    }
    return 0;
}

// mKeep of the cell, 0 when it is empty.
int CItemBoxGridFull::GetCellKeep(u16 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset < mCount) {
        CItemBoxGridEntry* entry = &entries[offset];
        CItemData* obj = CItemBlock::getKindItem(mCategory, entry->id);
        if (obj && obj->mBits) {
            return entry->mKeep;
        }
    }
    return 0;
}

int CItemBoxGridFull::GetCellOverLimit(u16 idx) {
    s32 cellIndex = mPageIndex * 0x1e + idx;
    u32 offset = (u32)(u16)cellIndex;
    if (offset < 0x400) {
        return entries[offset].mOverLimit;
    }
    return 0;
}

bool CItemBoxGridFull::IsCellMarked(u16 idx) {
    s32 cellIndex = mPageIndex * 0x1e + idx;
    u32 offset = (u32)(u16)cellIndex;
    if (offset < 0x400) {
        return entries[offset].mMarked;
    }
    return false;
}

// Marks a cell or takes its mark off, up to the number GetCategoryCap() allows.
void CItemBoxGridFull::ToggleCellMark(u16 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset >= 0x400) return;
    u8 cap;
    CItemBoxGridEntry* entry = &entries[offset];
    if (!entry->mMarked) {
        cap = (u8)GetCategoryCap();
        if (CountMarkedCells() >= cap) return;
    }
    entry->mMarked ^= 1;
}

// Number of marked cells.
u8 CItemBoxGridFull::CountMarkedCells() {
    u16 result = 0;
    for (u16 i = 0; i < mCount; i++) {
        CItemBoxGridEntry* entry = &entries[i];
        if (entry->mMarked) {
            result++;
        }
    }
    return (u8)result;
}

// How many cells of the category can be marked at once.
u8 CItemBoxGridFull::GetCategoryCap() {
    switch (mCategory) {
    case ITEM_KIND_WEAPON:
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        return 0x1e;
    case ITEM_KIND_MATERIAL:
        return 0x3c;
    default:
        return 0;
    }
}

u8 CItemBoxGridFull::GetPageRows() {
    if (mPageIndex >= 0x400) return 0;
    return mPageRows[mPageIndex];
}

// Iterate entries and init item instances.
void CItemBoxGridFull::InitGridItems() {
    for (u16 i = 0; i < mCount; i++) {
        CItemBoxGridEntry* entry = &entries[i];
        if (entry->mMarked) continue;
        CItemData* obj = CItemBlock::getKindItem(mCategory, entry->id);
        if (!obj || !obj->mBits) continue;
        CItemImpl* inst = obj->getImpl();
        inst->clear(obj);
    }
}

// Name of the item, for crystals with the rank behind it. 0 for an empty cell.
char* CItemBoxGridFull::FormatCellName(u32 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset < mCount) {
        s16 val = entries[offset].id;
        CItemData* obj = CItemBlock::getKindItem(mCategory, val);
        if (obj && obj->mBits) {
            CItemImpl* inst = obj->getImpl();
            const char* name = inst->getName(obj);

            sprintf(mCellName, "%s", name);

            if (mCategory == ITEM_KIND_GEM) {
                CItemImpl* inst2 = obj->getImpl();
                u32 count = inst2->getRank(obj);
                u8 b = (u8)count;
                char* r = BdatTouchStringCell("MNU_item", "name", (u32)(0x1e - (b - 1)));
                sprintf(mCellName, "%s%s", mCellName, r);
            }

            return mCellName;
        }
    }
    return nullptr;
}

// Description of the item; for crystals the skill text with its tags $1 and $2 filled in. 0 for an empty cell.
char* CItemBoxGridFull::FormatCellItemName(u16 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset < mCount) {
        CItemData* item = CItemBlock::getKindItem(mCategory, entries[offset].id);
        if (item != nullptr && item->mBits != 0) {
            if (item->isDropCrystal()) {
                CItemImpl* inst = item->getImpl();
                u32 v = inst->isCylinder(item);
                const char* table = "MNU_item";
                const char* column = "name";
                int sel = 0x9d;
                if ((u16)v != 0) sel = 0x9e;
                char* msg = BdatTouchStringCell(table, column, sel);
                sprintf(mCellComment, "%s", msg);
            } else if (item->isMadeCrystal()) {
                char* msg = BdatTouchStringCell("MNU_item", "name", 0x9c);
                sprintf(mCellComment, "%s", msg);
            } else {
            u16 itemId = item->mBits >> 20;
            if (mCategory == ITEM_KIND_GEM) {
                BdatHeader* skills = ::cf::CfBdat::spBtlSkillListFileData;
                u16 skill = item->getImpl()->getSkillId(item);
                u8 rank = item->getImpl()->getRank(item);
                char buf[0x20];
                sprintf(buf, "%d", item->getImpl()->getSkillValue(item));
                u8 fmt = BdatGetU8Direct(skills, "rvs_type", (u16)skill);
                sprintf(mCellComment, "%s", BdatGetPtrDirect(skills, "rvs_caption", (u16)skill));
                bool spaced = IsPercentSpacedLanguage();
                char* scan = mCellComment;
                while (*scan) {
                    if (*scan == '$') {
                        char coloredText[0x20];
                        memset(coloredText, 0, sizeof(coloredText));
                        switch (*++scan) {
                        case '1':
                            scan++;
                            switch (fmt) {
                                case CItemBoxNameRecord::VALUE_NUMBER: sprintf(coloredText, "<col=red>%s<col=def2>", buf); break;
                                case CItemBoxNameRecord::VALUE_NUMBER_2: sprintf(coloredText, "<col=red>%s<col=def2>", buf); break;
                                case CItemBoxNameRecord::VALUE_PERCENT:
                                    if (spaced) sprintf(coloredText, "<col=red>%s %%<col=def2>", buf);
                                    else sprintf(coloredText, "<col=red>%s%%<col=def2>", buf);
                                    break;
                                case CItemBoxNameRecord::VALUE_PERCENT_2:
                                    if (spaced) sprintf(coloredText, "<col=red>%s %%<col=def2>", buf);
                                    else sprintf(coloredText, "<col=red>%s%%<col=def2>", buf);
                                    break;
                            }
                            break;
                        case '2': {
                            // The rank's percent column.
                            scan++;
                            const char* columns[7] = { "", "percent_E", "percent_D", "percent_C",
                                                       "percent_B", "percent_A", "percent_S" };
                            u8 r = BdatGetU8Direct(skills, columns[rank], (u16)skill);
                            if (spaced) sprintf(coloredText, "<col=red>%d %%<col=def2>", r);
                            else sprintf(coloredText, "<col=red>%d%%<col=def2>", r);
                            break;
                        }
                        }
                        // Replaces the tag by the text.
                        u32 len = 0;
                        while (coloredText[len++] != '\0') {}
                        char tailBuf[0x80];
                        sprintf(tailBuf, "%s", scan);
                        scan -= 2;
                        sprintf(scan, "%s", coloredText);
                        scan += len - 1;
                        sprintf(scan, "%s", tailBuf);
                    } else if ((0x81 <= *scan && *scan <= 0x9F) || (0xE0 <= *scan && *scan <= 0xEF)) {
                        scan += 2;
                    } else {
                        scan += 1;
                    }
                }
            } else {
                BdatHeader* table = itemBoxGrid_itemMesBTable;
                if ((((u32)mCategory + 0xFC) & 0xFF) <= 5 ||
                    mCategory == ITEM_KIND_WEAPON) table = itemBoxGrid_itemMesATable;
                u16 v = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "comment", itemId);
                sprintf(mCellComment, "%s", BdatGetPtrDirect(table, "comment", v));
            }
            }
            return mCellComment;
        }
    }
    return nullptr;
}

// Sorts by the category's base order, then by the order picked in the sort menu. The sorts keep equal cells in place,
// so the last one counts most.
void CItemBoxGridFull::ResortGridEntries() {
    SortGridEntries(mCategory);
    u8 v = (u8)CItemBlock::getSortType(mCategory);
    switch (mCategory) {
    case ITEM_KIND_WEAPON:
        SortByItemU16();
        switch (v) {
        case WEAPON_SORT_DAMAGE:
            SortByEquipAsc();
            SortBySlotNumDesc();
            SortGridByValue();
            SortGridBySlotStatus();
            break;
        case WEAPON_SORT_CRITICAL_RATE:
            SortByEquipAsc();
            SortBySlotNumDesc();
            SortGridByValue();
            SortGridByAttLev();
            SortGridBySlotStatus();
            break;
        case WEAPON_SORT_GUARD_RATE:
            SortByEquipAsc();
            SortBySlotNumDesc();
            SortGridByValue();
            SortGridByGrdRate();
            SortGridBySlotStatus();
            break;
        case WEAPON_SORT_GEMS_LAST:
            SortGridByValue();
            SortBySlotNumDesc();
            SortByEquipDesc();
            SortGridBySlotStatus();
            break;
        case WEAPON_SORT_GEMS_FIRST:
            SortGridByValue();
            SortBySlotNumDesc();
            SortByEquipAsc();
            SortGridBySlotStatus();
            break;
        case WEAPON_SORT_PRICE:
            SortByPriceDesc();
            break;
        }
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        SortByItemU16();
        switch (v) {
        case ARMOUR_SORT_PHYSICAL_DEFENCE:
            GroupByCapKey(ARM_TYPE_LIGHT);
            GroupByCapKey(ARM_TYPE_MEDIUM);
            GroupByCapKey(ARM_TYPE_HEAVY);
            SortByEquipAsc();
            SortBySlotNumDesc();
            SortByCapKeyAsc();
            break;
        case ARMOUR_SORT_ETHER_DEFENCE:
            GroupByCapKey(ARM_TYPE_LIGHT);
            GroupByCapKey(ARM_TYPE_MEDIUM);
            GroupByCapKey(ARM_TYPE_HEAVY);
            SortByEquipAsc();
            SortBySlotNumDesc();
            SortByCapKey2Asc();
            break;
        case ARMOUR_SORT_LIGHT_FIRST:
            SortByEquipAsc();
            SortBySlotNumDesc();
            SortByCapKeyAsc();
            GroupByCapKey(ARM_TYPE_HEAVY);
            GroupByCapKey(ARM_TYPE_MEDIUM);
            GroupByCapKey(ARM_TYPE_LIGHT);
            break;
        case ARMOUR_SORT_MEDIUM_FIRST:
            SortByEquipAsc();
            SortBySlotNumDesc();
            SortByCapKeyAsc();
            GroupByCapKey(ARM_TYPE_HEAVY);
            GroupByCapKey(ARM_TYPE_LIGHT);
            GroupByCapKey(ARM_TYPE_MEDIUM);
            break;
        case ARMOUR_SORT_HEAVY_FIRST:
            SortByEquipAsc();
            SortBySlotNumDesc();
            SortByCapKeyAsc();
            GroupByCapKey(ARM_TYPE_MEDIUM);
            GroupByCapKey(ARM_TYPE_LIGHT);
            GroupByCapKey(ARM_TYPE_HEAVY);
            break;
        case ARMOUR_SORT_EVASION:
            GroupByCapKey(ARM_TYPE_LIGHT);
            GroupByCapKey(ARM_TYPE_MEDIUM);
            GroupByCapKey(ARM_TYPE_HEAVY);
            SortByCapKeyAsc();
            SortByEquipAsc();
            SortBySlotNumDesc();
            SortByCapKeyDesc();
            break;
        case ARMOUR_SORT_GEMS_LAST:
            GroupByCapKey(ARM_TYPE_LIGHT);
            GroupByCapKey(ARM_TYPE_MEDIUM);
            GroupByCapKey(ARM_TYPE_HEAVY);
            SortByCapKeyAsc();
            SortBySlotNumDesc();
            SortByEquipDesc();
            break;
        case ARMOUR_SORT_GEMS_FIRST:
            GroupByCapKey(ARM_TYPE_LIGHT);
            GroupByCapKey(ARM_TYPE_MEDIUM);
            GroupByCapKey(ARM_TYPE_HEAVY);
            SortByCapKeyAsc();
            SortBySlotNumDesc();
            SortByEquipAsc();
            break;
        case ARMOUR_SORT_PRICE:
            SortByPriceDesc();
            break;
        }
        break;
    case ITEM_KIND_GEM:
        switch (v) {
        case ITEM_SORT_AGE:
            SortByItemU16();
            break;
        case GEM_SORT_RANK:
            SortBySkillValueDesc();
            SortGridEntries(mCategory);
            SortByRankDesc();
            break;
        case GEM_SORT_WEAPON_FIRST:
            SortGridEntries(mCategory);
            SortBySkillValueDesc();
            SortByRankDesc();
            GroupBySlotAlt(SKILL_FITS_ARMOUR);
            GroupBySlotAlt(SKILL_FITS_ALL);
            GroupBySlotAlt(SKILL_FITS_WEAPON);
            break;
        case GEM_SORT_ARMOUR_FIRST:
            SortGridEntries(mCategory);
            SortBySkillValueDesc();
            SortByRankDesc();
            GroupBySlotAlt(SKILL_FITS_WEAPON);
            GroupBySlotAlt(SKILL_FITS_ALL);
            GroupBySlotAlt(SKILL_FITS_ARMOUR);
            break;
        case GEM_SORT_BOTH_FIRST:
            SortGridEntries(mCategory);
            SortBySkillValueDesc();
            SortByRankDesc();
            GroupBySlotAlt(SKILL_FITS_ARMOUR);
            GroupBySlotAlt(SKILL_FITS_WEAPON);
            GroupBySlotAlt(SKILL_FITS_ALL);
            break;
        case GEM_SORT_SKILL_1:
            GroupBySlotAlt(SKILL_FITS_ARMOUR);
            GroupBySlotAlt(SKILL_FITS_WEAPON);
            GroupBySlotAlt(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortGridEntries(mCategory);
            GroupBySlotStat(1);
            break;
        case GEM_SORT_SKILL_2:
            GroupBySlotAlt(SKILL_FITS_ARMOUR);
            GroupBySlotAlt(SKILL_FITS_WEAPON);
            GroupBySlotAlt(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortGridEntries(mCategory);
            GroupBySlotStat(2);
            break;
        case GEM_SORT_SKILL_3:
            GroupBySlotAlt(SKILL_FITS_ARMOUR);
            GroupBySlotAlt(SKILL_FITS_WEAPON);
            GroupBySlotAlt(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortGridEntries(mCategory);
            GroupBySlotStat(3);
            break;
        case GEM_SORT_SKILL_4:
            GroupBySlotAlt(SKILL_FITS_ARMOUR);
            GroupBySlotAlt(SKILL_FITS_WEAPON);
            GroupBySlotAlt(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortGridEntries(mCategory);
            GroupBySlotStat(4);
            break;
        case GEM_SORT_SKILL_5:
            GroupBySlotAlt(SKILL_FITS_ARMOUR);
            GroupBySlotAlt(SKILL_FITS_WEAPON);
            GroupBySlotAlt(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortGridEntries(mCategory);
            GroupBySlotStat(5);
            break;
        case GEM_SORT_SKILL_6:
            GroupBySlotAlt(SKILL_FITS_ARMOUR);
            GroupBySlotAlt(SKILL_FITS_WEAPON);
            GroupBySlotAlt(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortGridEntries(mCategory);
            GroupBySlotStat(6);
            break;
        case GEM_SORT_PRICE:
            SortByPriceDesc();
            break;
        }
        break;
    case ITEM_KIND_CRYSTAL:
        switch (v) {
        case ITEM_SORT_AGE:
            SortByItemU16();
            break;
        case CRYSTAL_SORT_RANK:
            SortByRankDesc();
            break;
        case CRYSTAL_SORT_SKILL:
            SortByRankDesc();
            SortGridEntries(mCategory);
            break;
        case CRYSTAL_SORT_PRICE:
            SortByItemU16();
            SortByPriceDesc();
            break;
        }
        break;
    case ITEM_KIND_COLLECT:
        SortByItemU16();
        switch (v) {
        case COLLECT_SORT_TYPE:
            SortByKindNameD();
            break;
        case COLLECT_SORT_NUMBER:
            SortByItemByte6();
            break;
        case COLLECT_SORT_NEEDED:
            SortByCellFlags();
            break;
        case COLLECT_SORT_PRICE:
            SortByPriceDesc();
            break;
        }
        break;
    case ITEM_KIND_MATERIAL:
        SortByItemU16();
        switch (v) {
        case MATERIAL_SORT_NUMBER:
            SortByItemByte6();
            break;
        case MATERIAL_SORT_NEEDED:
            SortByCellFlags();
            break;
        case MATERIAL_SORT_PRICE:
            SortByPriceDesc();
            break;
        }
        break;
    case ITEM_KIND_VALUABLE:
        if (v == ITEM_SORT_AGE) {
            SortByItemU16();
        }
        break;
    case ITEM_KIND_ARTS:
        switch (v) {
        case ITEM_SORT_AGE:
            SortByItemU16();
            break;
        case ARTS_SORT_LEARNABLE_LAST:
            GroupByKindName(CItemBoxSelRec::BOOK_LEVEL_LIMIT_HIGH);
            GroupByKindName(CItemBoxSelRec::BOOK_LEVEL_LIMIT);
            GroupByKindName(CItemBoxSelRec::BOOK_LEARN);
            SortGridByMsgKeyDesc();
            SortByArtsBookDesc();
            break;
        case ARTS_SORT_LEARNABLE_FIRST:
            GroupByKindName(CItemBoxSelRec::BOOK_LEVEL_LIMIT_HIGH);
            GroupByKindName(CItemBoxSelRec::BOOK_LEVEL_LIMIT);
            GroupByKindName(CItemBoxSelRec::BOOK_LEARN);
            SortGridByMsgKeyDesc();
            SortByArtsBookAsc();
            break;
        case ARTS_SORT_PRICE:
            SortByItemU16();
            SortByPriceDesc();
            break;
        }
        break;
    }
}

// Moves empty cells to the end, then counts the pages again.
void CItemBoxGridFull::CompactGridEntries() {
    u16 count = mCount;
    for (u16 i = 0; i < count; i++) {
        CItemBoxGridEntry* e = &entries[i];
        if (e->mMarked) {
            *e = CItemBoxGridEntry(-1, 0, 0, 0, 0, 0, 0, 0);
            mCount--;
        }
    }
    for (u16 pass = 0; pass < 0x3FF; pass++) {
        u32 swapped = 0;
        for (u16 j = 0; j < 0x3FF - pass; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            // Empty cells go to the end.
            if ((entry->id != -1) >= (nextEntry->id != -1)) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (swapped == 0) break;
    }
    if (count != mCount) {
        // Row count = entries/row rounded up; page index resets.
        float fdiv = (float)mCount / 30.0f;
        int rows = (int)fdiv;
        float frac = fdiv - (float)rows;
        if (0.0f != frac) rows++;
        mPageCount = (u8)rows;
        if (!(u8)rows) mPageCount = 1;
        mPageIndex = 0;
    }
}

// name-guess: price factor of a crystal's rank.
inline float getCrystalRankRate(u8 rank) {
    float rates[7] = {0.0f, 1.0f, 1.2f, 1.5f, 1.8f, 2.0f, 2.5f};
    return rates[rank];
}

// Price of an item: crystals by skill and rank, category 9 by a quarter of each of its four skills, weapons and
// armour with a fifth more for every crystal slot.
u32 CItemBoxGridFull::GetItemBasePrice(CItemData* item) {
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
        // Round down to a multiple of ten.
        result *= 0.1f;
        result *= 10;
    } else if (ITEM_KIND_WEAPON <= type && type <= ITEM_KIND_LEGG) {
        result = BdatGetU16Direct(LookupItemTypeTable(kind), "money", key);
        u8 count = item->getImpl()->getSlotNum(item);
        float scale = 1.0f;
        while (count-- != 0) scale += 0.2f;
        result *= scale;
    } else {
        result = BdatGetU16Direct(LookupItemTypeTable(kind), "money", key);
    }
    return result * 10;
}

// The same price for the shop and the exchange. Crystals can be given by item number alone, category 9 is worth 0.
s32 CItemBoxGridFull::GetShopItemValue(u16 id, CItemData* item) {
    CItemData* obj = item ? item : nullptr;
    u16 kind;
    u32 rank;
    u32 result = 0;
    if (item) kind = obj->mWord.mId;
    else kind = id;
    u16 type;
    if (item) type = obj->mWord.mKind;
    else type = BdatGetItemType(kind);
    u16 key = BdatGetItemId(kind);
    if (type == ITEM_KIND_GEM) {
        if (item) key = obj->getSkillId();
        if (item) rank = obj->getRank();
        else rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", (u16)kind);
        u32 price = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "money", key);
        float rate = getCrystalRankRate(rank);
        result = price * rate;
    } else if (type == ITEM_KIND_CRYSTAL) {
    } else if (ITEM_KIND_WEAPON <= type && type <= ITEM_KIND_LEGG) {
        BdatHeader* table = LookupItemTypeTable((u16)kind);
        result = BdatGetU16Direct(table, "money", key);
        u8 count = item ? obj->getImpl()->getSlotNum(obj)
                        : BdatGetU8Direct(table, "jwl_slot", key);
        float scale = 1.0f;
        while (count-- != 0) scale += 0.2f;
        result *= scale;
    } else {
        result = BdatGetU16Direct(LookupItemTypeTable((u16)kind), "money", key);
    }
    return result * 10;
}

// Bubble-sort grid entries ascending under the selected comparison mode.
// A pass that performs no swap ends the sort early (i only advances on swap).
void CItemBoxGridFull::SortGridEntries(u32 mode) {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            u16 kind2;
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            if (mode == 3) {
                u16 key2 = nextItem->getImpl()->getSkillId(nextItem);
                u16 key1 = item->getImpl()->getSkillId(item);
                if ((u16)key1 > (u16)key2) {
                    CItemBoxGridEntry::Swap(*entry, *nextEntry);
                    swapped = 1;
                }
            } else if (mode == 9) {
                u32 a = item->isDropCrystal();
                u32 b = nextItem->isDropCrystal();
                if ((u16)item->getImpl()->isCylinder(item) != 0) a = 0;
                if ((u16)nextItem->getImpl()->isCylinder(nextItem) != 0) b = 0;
                if (a != 0 || b != 0) {
                    if (a > b) {
                        CItemBoxGridEntry::Swap(*entry, *nextEntry);
                        swapped = 1;
                    }
                } else {
                    // Neither is one: by bits 2 to 7 of mAttrBits.
                    if ((u32)(item->mAttrBits >> 2 & 0x3f) > (u32)(nextItem->mAttrBits >> 2 & 0x3f)) {
                        CItemBoxGridEntry::Swap(*entry, *nextEntry);
                        swapped = 1;
                    }
                }
            } else {
                kind2 = nextItem->mBits >> 20;
                int key1 = BdatGetItemId(item->mBits >> 20);
                if (key1 > BdatGetItemId(kind2)) {
                    CItemBoxGridEntry::Swap(*entry, *nextEntry);
                    swapped = 1;
                }
            }
        }
        if (!swapped) break;
    }
}

// Sorts by mAge, lowest first.
void CItemBoxGridFull::SortByItemU16() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            if (item->mAge <= nextItem->mAge) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Highest price first.
void CItemBoxGridFull::SortByPriceDesc() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u32 nextPrice = GetItemBasePrice(nextItem);
            u32 price = GetItemBasePrice(item);
            if (price >= nextPrice) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Lowest type first.
void CItemBoxGridFull::SortByKindNameD() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 itemId = BdatGetItemId(item->mBits >> 20);
            u16 nextItemId = BdatGetItemId(nextItem->mBits >> 20);
            u8 type = BdatGetU8Direct(::cf::CfBdat::spItmCollectListFileData, "type", itemId & 0xFFFF);
            u8 nextType = BdatGetU8Direct(::cf::CfBdat::spItmCollectListFileData, "type", nextItemId & 0xFFFF);
            if ((u32)type <= (u32)nextType) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Sorts by the byte at +6 of the item, highest first.
void CItemBoxGridFull::SortByItemByte6() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            if (item->mNum >= nextItem->mNum) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Items for a vision first; then the ones for a quest before all others.
void CItemBoxGridFull::SortByCellFlags() {
    u32 i;
    for (i = 0; (u16)i < mCount - 1; i++) {
        u32 i16 = (u16)i;
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (s32)i16; j++) {
            CItemBoxGridEntry* entry = &entries[(u16)j];
            CItemBoxGridEntry* nextEntry = &entries[(u16)j + 1];
            if ((u32)entry->mVision < (u32)nextEntry->mVision) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        u32 i16 = (u16)i;
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (s32)i16; j++) {
            CItemBoxGridEntry* entry = &entries[(u16)j];
            CItemBoxGridEntry* nextEntry = &entries[(u16)j + 1];
            if ((u32)entry->mQuest < (u32)nextEntry->mQuest) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Arts books that can be learned last.
void CItemBoxGridFull::SortByArtsBookDesc() {
    /* grid base viewed as entries/mCount (see CItemBoxGridFull). */
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            u16 jj = (u16)j;
            CItemBoxGridEntry* entry = &entries[jj];
            CItemBoxGridEntry* nextEntry = &entries[jj + 1];
            if (entry->mArtsBook > nextEntry->mArtsBook) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Arts books that can be learned first.
void CItemBoxGridFull::SortByArtsBookAsc() {
    /* grid base viewed as entries/mCount (see CItemBoxGridFull). */
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            u16 jj = (u16)j;
            CItemBoxGridEntry* entry = &entries[jj];
            CItemBoxGridEntry* nextEntry = &entries[jj + 1];
            if (entry->mArtsBook < nextEntry->mArtsBook) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Highest rank first.
void CItemBoxGridFull::SortByRankDesc() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 nextRank = nextItem->getRank();
            u16 rank = item->getRank();
            if (rank >= nextRank) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Crystals whose skill has this category first.
void CItemBoxGridFull::GroupBySlotStat(u32 target) {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            CItemBoxGridEntry* entry = &entries[(u16)j];
            CItemBoxGridEntry* nextEntry = &entries[(u16)j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 skillId = item->getImpl()->getSkillId(item);
            u16 nextSkillId = nextItem->getImpl()->getSkillId(nextItem);
            u8 category = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", (u16)skillId);
            u8 nextCategory = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", (u16)nextSkillId);
            u32 matches = category == target;
            u32 nextMatches = nextCategory == target;
            if (matches < nextMatches) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Crystals that fit this kind of equipment first.
void CItemBoxGridFull::GroupBySlotAlt(u32 target) {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            CItemBoxGridEntry* entry = &entries[(u16)j];
            CItemBoxGridEntry* nextEntry = &entries[(u16)j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 skillId = item->getImpl()->getSkillId(item);
            u16 nextSkillId = nextItem->getImpl()->getSkillId(nextItem);
            u8 attachType = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", (u16)skillId);
            u8 nextAttachType = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", (u16)nextSkillId);
            u32 matches = attachType == target;
            u32 nextMatches = nextAttachType == target;
            if (matches < nextMatches) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Highest damage first.
void CItemBoxGridFull::SortGridByValue() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            float value = GetItemValueFloat(item);
            float nextValue = GetItemValueFloat(nextItem);
            if (value < nextValue) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Most crystal slots first.
void CItemBoxGridFull::SortBySlotNumDesc() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 nextSlotNum = nextItem->getImpl()->getSlotNum(nextItem);
            u16 slotNum = item->getImpl()->getSlotNum(item);
            if (slotNum >= nextSlotNum) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Items with set crystals first.
void CItemBoxGridFull::SortByEquipAsc() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            bool equipped = HasEquippedSlot(item);
            bool nextEquipped = HasEquippedSlot(nextItem);
            if (equipped >= nextEquipped) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Items with set crystals last.
void CItemBoxGridFull::SortByEquipDesc() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            bool equipped = HasEquippedSlot(item);
            bool nextEquipped = HasEquippedSlot(nextItem);
            if (equipped <= nextEquipped) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// By the party member that can use the weapon.
void CItemBoxGridFull::SortGridBySlotStatus() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u8 kindIndex = FindKindPoolIdx(item);
            u8 nextKindIndex = FindKindPoolIdx(nextItem);
            if (kindIndex > nextKindIndex) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Bubble-sort the weapons descending by their ITM_wpnlist "att_lev" (a cell
// moves up when the next one's level is higher).
void CItemBoxGridFull::SortGridByAttLev() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* a = &entries[j];
            CItemBoxGridEntry* b = &entries[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            BdatHeader* wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levA = BdatGetU8Direct(wpn, "att_lev", BdatGetItemId(objA->mBits >> 20));
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levB = BdatGetU8Direct(wpn, "att_lev", BdatGetItemId(objB->mBits >> 20));
            if (levA < levB) {
                CItemBoxGridEntry::Swap(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Sorts weapons by "grd_rate".
void CItemBoxGridFull::SortGridByGrdRate() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* a = &entries[j];
            CItemBoxGridEntry* b = &entries[j + 1];
            CItemData* objA = CItemBlock::getKindItem(mCategory, a->id);
            CItemData* objB = CItemBlock::getKindItem(mCategory, b->id);
            BdatHeader* wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 rateA = BdatGetU8Direct(wpn, "grd_rate", BdatGetItemId(objA->mBits >> 20));
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 rateB = BdatGetU8Direct(wpn, "grd_rate", BdatGetItemId(objB->mBits >> 20));
            if (rateA < rateB) {
                CItemBoxGridEntry::Swap(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest physical defence first.
void CItemBoxGridFull::SortByCapKeyAsc() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 itemId = BdatGetItemId(item->mBits >> 20);
            u16 nextItemId = BdatGetItemId(nextItem->mBits >> 20);
            u8 defense = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_phy", itemId & 0xFFFF);
            u8 nextDefense = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_phy", nextItemId & 0xFFFF);
            if ((u32)defense >= (u32)nextDefense) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Highest ether defence first.
void CItemBoxGridFull::SortByCapKey2Asc() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 itemId = BdatGetItemId(item->mBits >> 20);
            u16 nextItemId = BdatGetItemId(nextItem->mBits >> 20);
            u8 etherDefense = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_eth", itemId & 0xFFFF);
            u8 nextEtherDefense = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_eth", nextItemId & 0xFFFF);
            if ((u32)etherDefense >= (u32)nextEtherDefense) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Armour of this type first.
void CItemBoxGridFull::GroupByCapKey(u32 target) {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        u32 swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (s32)(u16)i; j++) {
            CItemBoxGridEntry* entry = &entries[(u16)j];
            CItemBoxGridEntry* nextEntry = &entries[(u16)j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 itemId = BdatGetItemId(item->mBits >> 20);
            u16 nextItemId = BdatGetItemId(nextItem->mBits >> 20);
            u8 armorType = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", itemId & 0xFFFF);
            u8 nextArmorType = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", nextItemId & 0xFFFF);
            u32 nextMatches = (nextArmorType == target);
            u32 matches = (armorType == target);
            if (matches < nextMatches) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Lowest evasion rate first.
void CItemBoxGridFull::SortByCapKeyDesc() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 itemId = BdatGetItemId(item->mBits >> 20);
            u16 nextItemId = BdatGetItemId(nextItem->mBits >> 20);
            u8 weight = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "eva_rate", itemId & 0xFFFF);
            u8 nextWeight = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "eva_rate", nextItemId & 0xFFFF);
            if ((u32)weight <= (u32)nextWeight) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Highest skill value first.
void CItemBoxGridFull::SortBySkillValueDesc() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u32 skillValue = (u32)item->getImpl()->getSkillValue(item);
            u32 nextSkillValue = (u32)nextItem->getImpl()->getSkillValue(nextItem);
            if ((u8)skillValue >= (u8)nextSkillValue) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// By the character the arts book is for.
void CItemBoxGridFull::SortGridByMsgKeyDesc() {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            BdatHeader* tbl;
            CItemBoxGridEntry* entry = &entries[(u16)j];
            CItemBoxGridEntry* nextEntry = &entries[(u16)j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            tbl = ::cf::CfBdat::spItmArtsListFileData;
            u8 pcType = BdatGetU8Direct(tbl, "pc_type", BdatGetItemId(item->mBits >> 20));
            BdatHeader* nextTbl = ::cf::CfBdat::spItmArtsListFileData;
            u8 nextPcType = BdatGetU8Direct(nextTbl, "pc_type", BdatGetItemId(nextItem->mBits >> 20));
            if (pcType <= nextPcType) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Arts books of this memory type first.
void CItemBoxGridFull::GroupByKindName(u32 target) {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            CItemBoxGridEntry* entry = &entries[(u16)j];
            CItemBoxGridEntry* nextEntry = &entries[(u16)j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            BdatHeader* tbl = ::cf::CfBdat::spItmArtsListFileData;
            u8 memoryType = BdatGetU8Direct(tbl, "memory_type", BdatGetItemId(item->mBits >> 20));
            BdatHeader* nextTbl = ::cf::CfBdat::spItmArtsListFileData;
            u8 nextMemoryType = BdatGetU8Direct(nextTbl, "memory_type", BdatGetItemId(nextItem->mBits >> 20));
            u32 matches = memoryType == target;
            u32 nextMatches = nextMemoryType == target;
            if (matches < nextMatches) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Highest damage of the weapon. With flag 4 it grows with the level of character 1, up to 999.
float CItemBoxGridFull::GetItemValueFloat(CItemData* item) {
    BdatHeader* wpn = ::cf::CfBdat::spItmWpnListFileData;
    u16 id = BdatGetItemId(item->mBits >> 20);
    u16 val = BdatGetU16Direct(wpn, "dmg_hi", id);
    // Bit 2 of the weapon flags scales the damage by character 1's arts data
    // word (x1.5), capped at 999.
    if (BdatGetU8Direct(wpn, "flag", id) & 4) {
        int mul = val * (u16)cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK)->getTableLevel();
        val = 1.5f * mul;
        if (val >= 999) val = 999;
    }
    return val;
}

bool CItemBoxGridFull::HasEquippedSlot(CItemData* item) {
    CItemImpl* inst = item->getImpl();
    u16 count = (u16)inst->getSlotNum(item);
    for (u8 i = 0; i < count; i++) {
        CItemImpl* inst2 = item->getImpl();
        CItemRec* obj = inst2->getSlotGem(item, i);
        if (obj && (obj->mSlotBits & 1)) return true;
    }
    return false;
}

// First party member that can use the weapon, 0 for none.
u8 CItemBoxGridFull::FindKindPoolIdx(CItemData* item) {
    BdatHeader* obj = ::cf::CfBdat::spItmWpnListFileData;
    u16 kind = BdatGetItemId(item->mBits >> 20);
    for (u8 i = 1; i <= 10; i++) {
        char buf[40];
        sprintf(buf, "equip_pc%d", i);
        if (BdatGetU8Direct(obj, buf, (u16)kind)) return i;
    }
    return 0;
}

// The windows get their settings from temporaries; the exchange window only in the exchange.
CItemBoxGrid::CItemBoxGrid(u8 mode, u16 npcId, CScn* menuScene, u8 loadsBdat)
    : mMenuScene(menuScene),
      mArcFile(nullptr), mIconFile(nullptr), mItemBdatFile(nullptr), mMesBdatFile(nullptr), mMesBdat(nullptr),
      mArcResAcc(nullptr), mIconArcResAcc(nullptr), mpLayout(nullptr), mAnimIn(nullptr), mAnimInfoIn(nullptr), mAnimSelect(nullptr),
      mLoaded(0), mState(ITEM_GRID_STATE_CLOSED), mTagProcessor(nullptr), mReady(false), mIdle(true),
      mTabCount(0), mTabIndex(0),
      mInfo(0, 0),
      mNumSelect(1),
      mConfirmWin(0),
      mMessageWin(0),
      mCursorCol(0), mCursorRow(0), field_526(0), mMode(mode), mPopupOpen(0),
      mSelectCount(1), mNpcId(npcId), mExchanged(false), mGetsPresent(0), mExchangeItemId(0),
      field_530(0), mSysWinChoice(1), mGemsReturned(0), mNothingToExchange(false), mLoadsBdat(loadsBdat),
      mInSlotSelect(0), mSlotCol(0), mSlotRow(0), mSortCursor(0), mSortTop(0),
      mConfirmed(false) {
    memset(mTabCategories, 0, sizeof(mTabCategories));

    mSortMenu = CSortMenu();

    int infoKind = 0;
    if (mode == ITEM_GRID_SELL) infoKind = 1;
    else if (mode == ITEM_GRID_EXCHANGE) infoKind = 3;
    mInfo = CItemBoxInfo(infoKind, mNpcId);

    mNumSelect = CNumSelect(1);

    if (mode == ITEM_GRID_EXCHANGE) {
        mExchangeWin = CExchangeWin();
    }

    mConfirmWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
    mMessageWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);

    itemBoxGrid_itemMesATable = nullptr;
    itemBoxGrid_itemMesBTable = nullptr;
    itemBoxGrid_skillTextTable = nullptr;
    ItemBlockSetDefaultFlags();

    mGrid = CItemBoxGridFull();

    CItemBlock::setSortType(ITEM_KIND_WEAPON, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_HEAD, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_BODY, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_ARM, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_WAIST, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_LEGG, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_GEM, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_CRYSTAL, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_COLLECT, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_MATERIAL, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_VALUABLE, ITEM_SORT_AGE);
    CItemBlock::setSortType(ITEM_KIND_ARTS, ITEM_SORT_AGE);
}

CItemBoxGrid::~CItemBoxGrid() {
}

// Loads the archives and, when asked, the two menu tables.
void CItemBoxGrid::LoadItemBoxFiles() {
    mtl::ALLOC_HANDLE allocHandle = mtl::MemManager::getHandleMEM2();

    if (CMenuMakeCrystal::isCreated()) {
        if (mtl::MemManager::getMaxAllocSize(mtl::MemManager::getHandleMEM1()) >= 0x38000) {
            allocHandle = mtl::MemManager::getHandleMEM1();
        }
    }

    mArcFile = CDeviceFile::readFile(allocHandle, "menu/jp/ItemBoxGrid.arc", this, 0, 0);

    allocHandle = mtl::MemManager::getHandleMEM2();
    mIconFile = CDeviceFile::readFile(allocHandle, "menu/jp/tpl/ItemIcon.arc", this, 0, 0);

    if (mLoadsBdat) {
        mItemBdatFile = CDeviceFile::readCommonArchiveFile(KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_item.bin", this, 0, 0);

        allocHandle = mtl::MemManager::getHandleMEM2();
        mMesBdatFile = CDeviceFile::readFile(allocHandle, "common/jp/bdat_menu_mes.bin", this, 0, 0);
    } else {
        itemBoxGrid_itemMesATable = CBdat::getFP("MNU_item_mes_a");
        itemBoxGrid_itemMesBTable = CBdat::getFP("MNU_item_mes_b");
        itemBoxGrid_skillTextTable = CBdat::getFP("MNU_skill");
    }

    mSortMenu.Init();
    mInfo.LoadFiles();
    mNumSelect.LoadFiles();

    if (mMode == ITEM_GRID_EXCHANGE) {
        mExchangeWin.loadFile();
    }

    mConfirmWin.loadSystemArc();
    mMessageWin.loadSystemArc();
}

void CItemBoxGrid::UpdateItemBox() {
    if (!mLoaded) return;
    if (!mState) return;

    switch (mState) {
        case ITEM_GRID_STATE_OPENING:
            AdvanceOpenAnim();
            break;
        case ITEM_GRID_STATE_OPENING_INFO:
            FinishOpenAnim();
            break;
        case ITEM_GRID_STATE_OPEN:
            animateGameClear();
            break;
        case ITEM_GRID_STATE_CLOSING_INFO:
            AdvanceCloseAnim();
            break;
        case ITEM_GRID_STATE_CLOSING:
            FinishCloseAnim();
            break;
        case ITEM_GRID_STATE_SELL_OPENING:
            if (mNumSelect.IsIdle()) {
                mState = ITEM_GRID_STATE_SELL;
            }
            break;
        case ITEM_GRID_STATE_SELL_CLOSING:
            FinishNumSelect();
            break;
        case ITEM_GRID_STATE_SUBMENU_OPENING:
            ShowSubMenuCur();
            break;
        case ITEM_GRID_STATE_SUBMENU_CLOSING:
            DispatchSubmenuConfirm();
            break;
        case ITEM_GRID_STATE_NUM_SELECT_OPENING:
            if (mNumSelect.IsIdle()) {
                mState = ITEM_GRID_STATE_NUM_SELECT;
            }
            break;
        case ITEM_GRID_STATE_NUM_SELECT_CLOSING:
            if (mNumSelect.IsIdle()) {
                mState = ITEM_GRID_STATE_OPEN;
            }
            break;
        case ITEM_GRID_STATE_EXCHANGE_OPENING:
            ShowExchangeCur();
            break;
        case ITEM_GRID_STATE_EXCHANGE_CLOSING:
            FinishExchange();
            break;
        case ITEM_GRID_STATE_PRESENT_OPENING:
            ShowPresentCur();
            break;
        case ITEM_GRID_STATE_PRESENT_CLOSING:
            FinishPresent();
            break;
        case ITEM_GRID_STATE_CONFIRM_OPENING:
            OnSysWinOpen();
            break;
        case ITEM_GRID_STATE_CONFIRM_CLOSING:
            HandleSysWinOK();
            break;
        case ITEM_GRID_STATE_MESSAGE_OPENING:
            if (mMessageWin.isIdle()) {
                mState = ITEM_GRID_STATE_MESSAGE;
            }
            break;
        case ITEM_GRID_STATE_MESSAGE_CLOSING:
            FinishSysWin();
            break;
    }

    mpLayout->Animate(0);

    mCur07.Update();
    mCur09.Update();
    mCur18.Update();
    mCur16.Update();
    mCur11.Update();
    mSortMenu.Move();
    mInfo.UpdateAnims();
    mNumSelect.UpdateStates();
    mSubMenu.move();
    mExchangeWin.update();
    mPresentWin.update();
    mConfirmWin.dispatchPhase();
    mMessageWin.dispatchPhase();
}

// Draws the grid, then the windows over it.
void CItemBoxGrid::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mLoaded) return;
    if (!mState) return;

    mInfo.DrawLayout(drawInfo);
    drawLayout(mpLayout, drawInfo, 0, 1);

    u8 r = mGrid.mPageCount;
    u8 v = (r != 0) ? r : 1;
    if ((u32)v > 1) {
        mCur09.DrawLayout(drawInfo);
    }

    mSortMenu.Draw(drawInfo);
    mSubMenu.draw(drawInfo);
    mExchangeWin.draw(drawInfo);
    mConfirmWin.drawLayout(drawInfo);
    mMessageWin.drawLayout(drawInfo);
    mPresentWin.draw(drawInfo);
    mCur11.DrawLayout(drawInfo);
    mCur07.DrawLayout(drawInfo);
    mCur18.DrawLayout(drawInfo);
    mCur16.DrawLayout(drawInfo);
    mNumSelect.DrawLayout(drawInfo);
}

// Unloads the archives, the tables and all windows.
void CItemBoxGrid::UnloadItemBox() {
    if (mLoadsBdat) {
        CBdat::clearEntry(2);
        CBdat::clearEntry(5);
    }

    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    closeFileHandle(&mItemBdatFile);
    closeFileHandle(&mMesBdatFile);

    mLoaded = 0;
    if (mMesBdat) {
        mtl::MemManager::deallocate(mMesBdat);
        mMesBdat = nullptr;
    }

    if (mpLayout) {
        delete mpLayout;
        mpLayout = nullptr;
    }

    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mIconArcResAcc);

    if (mTagProcessor) {
        delete mTagProcessor;
        mTagProcessor = nullptr;
    }

    mMemRegion.deleteRegion();
    mIconMemRegion.deleteRegion();

    mCur07.cleanup();
    mCur09.cleanup();
    mCur18.cleanup();
    mCur16.cleanup();
    mCur11.cleanup();

    mSortMenu.Term();
    mInfo.UnloadFiles();
    mNumSelect.UnloadFiles();
    mSubMenu.termLayout();
    mExchangeWin.term();
    mPresentWin.term();
    mConfirmWin.termLayout();
    mMessageWin.termLayout();
}

// Whether the box and all its windows are loaded.
bool CItemBoxGrid::IsItemBoxReady() {
    if (!mSortMenu.IsReady()) return false;
    if (!mInfo.GetState()) return false;
    if (!mNumSelect.IsLoaded()) return false;
    if (!mExchangeWin.isLoaded()) return false;
    if (!mConfirmWin.isReady()) return false;
    if (mMessageWin.isReady()) return mReady;
    return false;
}

bool CItemBoxGrid::IsIdle() { return mIdle; }

// Whether something lies over the box: a window, the crystal slots or the sort menu.
bool CItemBoxGrid::IsItemBoxActive() {
    if (mPopupOpen) return true;
    if (mConfirmWin.isOpened()) return true;
    if (mMessageWin.isOpened()) return true;
    if (mInSlotSelect) return true;
    return mSortMenu.IsOpen();
}

bool CItemBoxGrid::HasNothingToExchange() {
    if (mMessageWin.isOpened()) return false;
    s32 state = (s32)mState;
    if (state != ITEM_GRID_STATE_OPEN) return false;
    return mNothingToExchange;
}

bool CItemBoxGrid::IsConfirmed() { return mConfirmed; }

// Whether a window is open.
bool CItemBoxGrid::IsSubWinActive() {
    if (mNumSelect.IsOpen()) return true;
    if (mSubMenu.isVisible()) return true;
    if (mExchangeWin.isOpen()) return true;
    if (mPresentWin.isActive()) return true;
    if (mConfirmWin.isOpened()) return true;
    return mMessageWin.isOpened();
}

// Opens the item box.
void CItemBoxGrid::InitItemDisplay() {
    if (mState) return;
    mState = ITEM_GRID_STATE_OPENING;
    mIdle = false;
    RefreshCategoryTabs();
    RefreshSortMenu();
    mInfo.Open();
    mInfo.HidePanes(mTabCategories[mTabIndex]);
    u8 idx = mCursorCol + mCursorRow * 10;
    CItemBoxGridFull* grid = &mGrid;
    mInfo.SetItem(grid->GetCellKind(idx), grid->GetCellItemPtr(idx), 1);
    mInfo.SetNamedText(1, grid->FormatCellName(idx));
    mCur16.SetVisible(0);
    mConfirmed = false;
    if (mMode == ITEM_GRID_GAME_CLEAR) mInfo.SetResultPane(1);
}

// Starts to close the item box, unless the sort menu is open.
void CItemBoxGrid::Close() {
    if ((s32)mState != ITEM_GRID_STATE_OPEN) return;
    if (mSortMenu.IsOpen()) return;
    mState = ITEM_GRID_STATE_CLOSING_INFO;
    mpLayout->SetAnimationEnable(mAnimSelect, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 0);
    mpLayout->SetAnimationEnable(mAnimInfoIn, 1);
    mIdle = false;
    mCur07.SetVisible(0);
    mCur09.SetVisible(0);
    mCur11.SetVisible(0);
    mCur16.SetVisible(0);
    mInfo.Close();
    if (!mExchanged) playUISound(6);
}

// Clears the tabs.
void CItemBoxGrid::ClearListSlots() {
    memset(mTabCategories, 0, 12);
    mTabCount = 0;
    mTabIndex = 0;
}

void CItemBoxGrid::PushToList(unsigned char val) {
    unsigned char count = mTabCount;
    if (count >= 0xc) {
        return;
    }
    mTabCategories[count] = val;
    mTabCount = count + 1;
}

// Increment list counter with wrap.
void CItemBoxGrid::IncListIndex() {
    if (mSortMenu.IsOpen()) return;
    if (mPopupOpen) return;
    mTabIndex++;
    if (mTabIndex >= mTabCount) {
        mTabIndex = 0;
    }
    MoveTabPage(0);
    RebuildGridCat();
    playUISound(0x70);
}

// Decrement a list counter with wrap.
void CItemBoxGrid::DecListIndex() {
    if (mSortMenu.IsOpen()) return;
    if (mPopupOpen) return;
    mTabIndex--;
    if (mTabIndex < 0) {
        mTabIndex = mTabCount - 1;
    }
    MoveTabPage(1);
    RebuildGridCat();
    playUISound(0x70);
}

// Moves the cursor up: in a question between the answers, in the crystal slots, or in the grid.
void CItemBoxGrid::GridMoveCursorUp() {
    if (mNothingToExchange) return;
    if (mConfirmWin.isOpened()) {
        if (mConfirmWin.isIdle()) {
            mSysWinChoice -= 1;
            if (mSysWinChoice < 0) mSysWinChoice = 1;
            UpdateCursors();
            playUISound(1);
        }
        return;
    }
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.isVisible()) {
        if (mSubMenu.isOpened()) {
            mSubMenu.selectPrev();
            nw4r::math::VEC3 pos = mSubMenu.getCursorPos();
            mCur18.setRootPaneTranslate(&pos);
            playUISound(1);
        }
        return;
    }
    if (mPresentWin.isActive()) return;
    if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        mSortMenu.CursorUp();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mCur18.setRootPaneTranslate(&pos);
    } else if (mInSlotSelect) {
        // The previous row whose slot holds a crystal, going round at the end.
        CItemBoxPage* page = &mInfo.mPage;
        s8 idx = mSlotRow - 1;
        for (; idx != mSlotRow; idx--) {
            if (idx < 0) idx = 3;
            if (page->GetItemId((u8)(mSlotCol * 4 + idx))) {
                mSlotRow = idx;
                break;
            }
        }
        nw4r::math::VEC3 cursorPos = page->GetPos((u8)(mSlotCol * 4 + (u8)mSlotRow));
        mCur18.setRootPaneTranslate(&cursorPos);
    } else if (mPopupOpen) {
        if (mMode == ITEM_GRID_SELL) {
            if (!mNumSelect.IsIdle()) return;
            u32 entry;
            CItemBoxGridFull* grid = &mGrid;
            entry = (u8)(mCursorRow * 10 + mCursorCol);
            BdatGetItemType(grid->GetCellKind(entry));
            s8 count = grid->CheckCellState(entry);
            if (count > 0) {
                mSelectCount += 1;
                if (mSelectCount > count) mSelectCount = 1;
            }
            mNumSelect.CountUp();
            mNumSelect.SetCount(mSelectCount);
            mNumSelect.SetTotal(mSelectCount * grid->GetCellSellPrice(entry));
        } else if (mMode == ITEM_GRID_EXCHANGE) {
            if (!mExchangeWin.isIdle()) return;
            mSelectCount -= 1;
            if (mSelectCount < 0) mSelectCount = 1;
            nw4r::math::VEC3 pos = mExchangeWin.getPanePos(mSelectCount);
            mCur18.setRootPaneTranslate(&pos);
        }
    } else if (mMode == ITEM_GRID_GAME_CLEAR) {
        // A row up. Above the first row comes the button below the grid (-2), then the last row.
        CItemBoxGridFull* grid = &mGrid;
        mCursorRow -= 1;
        if (mCursorRow < -2) {
            mCursorRow = grid->GetPageRows() - 1;
        } else if (mCursorRow < 0) {
            mCursorRow = -2;
        }
        UpdateCursors();
        RefreshSelectedCellText();
    } else {
        CItemBoxGridFull* grid = &mGrid;
        mCursorRow -= 1;
        if (mCursorRow < -1) {
            mCursorRow = grid->GetPageRows() - 1;
        }
        UpdateCursors();
        RefreshSelectedCellText();
    }
    playUISound(1);
}

// Moves the cursor down, as GridMoveCursorUp moves it up. The do/while(0) gives all sounds one end.
void CItemBoxGrid::GridMoveCursorDown() {
    CItemBoxGridFull* sub;
    u32 entry;
    if (mNothingToExchange) return;
    if (mConfirmWin.isOpened()) {
        if (!mConfirmWin.isIdle()) return;
        // blink counter wraps to 0 after reaching 1
        mSysWinChoice++;
        if (mSysWinChoice > 1) mSysWinChoice = 0;
        UpdateCursors();
        playUISound(1);
        return;
    }
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.isVisible()) {
        if (mSubMenu.isOpened()) {
            mSubMenu.selectNext();
            nw4r::math::VEC3 pos = mSubMenu.getCursorPos();
            mCur18.setRootPaneTranslate(&pos);
            playUISound(1);
        }
        return;
    }
    if (mPresentWin.isActive()) return;
    if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        mSortMenu.CursorDown();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mCur18.setRootPaneTranslate(&pos);
    } else if (mInSlotSelect) {
        // The next row whose slot holds a crystal, going round at the end.
        s8 idx = mSlotRow + 1;
        CItemBoxPage* page = &mInfo.mPage;
        for (; idx != mSlotRow; idx++) {
            if (idx >= 4) idx = 0;
            if (page->GetItemId((u8)(idx + mSlotCol * 4))) {
                mSlotRow = idx;
                break;
            }
        }
        nw4r::math::VEC3 cursorPos = page->GetPos((u32)(u8)(mSlotCol * 4 + mSlotRow));
        mCur18.setRootPaneTranslate(&cursorPos);
    } else if (mPopupOpen) {
            if (mMode == ITEM_GRID_SELL) {
                if (!mNumSelect.IsIdle()) return;
                sub = &mGrid;
                entry = (u8)(mCursorRow * 10 + mCursorCol);
                BdatGetItemType(sub->GetCellKind(entry));
                int count = sub->CheckCellState(entry);
                if (count > 0) {
                    mSelectCount--;
                    if (mSelectCount < 1) mSelectCount = count;
                }
                mNumSelect.CountDown();
                mNumSelect.SetCount(mSelectCount);
                mNumSelect.SetTotal(mSelectCount * sub->GetCellSellPrice((u16)entry));
            } else if (mMode == ITEM_GRID_EXCHANGE) {
                if (!mExchangeWin.isIdle()) return;
                mSelectCount++;
                if (mSelectCount > 1) mSelectCount = 0;
                nw4r::math::VEC3 pos = mExchangeWin.getPanePos(mSelectCount);
                mCur18.setRootPaneTranslate(&pos);
            }
    } else if (mMode == ITEM_GRID_GAME_CLEAR) {
            // A row down. After the last row comes the button below the grid (-2), then the first row.
            CItemBoxGridFull* grid = &mGrid;
            mCursorRow++;
            if (mCursorRow == -1) {
                mCursorRow = 0;
            } else {
                u8 max = (u8)grid->GetPageRows();
                if (mCursorRow >= max) mCursorRow = -2;
            }
            UpdateCursors();
            RefreshSelectedCellText();
    } else {
        mCursorRow = mCursorRow + 1;
        u8 max = (u8)mGrid.GetPageRows();
        if (mCursorRow >= max) mCursorRow = -1;
        UpdateCursors();
        RefreshSelectedCellText();
    }
    playUISound(1);
}

// Moves the cursor one column back; the sell count falls by ten.
void CItemBoxGrid::GridMoveCursorLeft() {
    u32 entry;
    if (mNothingToExchange) return;
    if (mConfirmWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.isVisible()) return;
    if (mPresentWin.isActive()) {
        if (!mPresentWin.isSettled()) return;
        if (mPresentWin.isGiven()) return;
        mPresentWin.movePrevPc();
        playUISound(1);
        return;
    }
    if (mPopupOpen) {
        if (mMode != ITEM_GRID_SELL) return;
        if (!mNumSelect.IsIdle()) return;
        CItemBoxGridFull* sub = &mGrid;
        entry = (u8)(mCursorCol + mCursorRow * 10);
        BdatGetItemType(sub->GetCellKind(entry));
        s8 chk = sub->CheckCellState(entry);
        if (chk > 0) {
            // At least 1.
            mSelectCount -= 10;
            if (mSelectCount < 1) mSelectCount = 1;
        }
        mNumSelect.SetCount(mSelectCount);
        mNumSelect.SetTotal(mSelectCount * sub->GetCellSellPrice(entry));
        playUISound(1);
        return;
    }
    if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        mSortMenu.PageUp();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mCur18.setRootPaneTranslate(&pos);
        playUISound(1);
        return;
    }
    if (mInSlotSelect) {
        CItemBoxPage* page = &mInfo.mPage;
        // The previous column whose slot holds a crystal, going round at the end.
        for (s8 idx = mSlotCol - 1; idx != mSlotCol; idx--) {
            if (idx < 0) idx = 2;
            if (page->GetItemId((u8)(mSlotRow + idx * 4))) {
                mSlotCol = idx;
                break;
            }
        }
        nw4r::math::VEC3 sbuf = page->GetPos((u8)(mSlotRow + mSlotCol * 4));
        mCur18.setRootPaneTranslate(&sbuf);
        playUISound(1);
        return;
    }
    if (mCursorRow == -2) return;
    if (mCursorRow == -1) {
        DecListIndex();
        UpdateCursors();
        return;
    }
    if (mCursorCol == 0) {
        mCursorCol = 9;
        PrevGridPage();
        UpdateCursors();
    } else {
        mCursorCol -= 1;
        if (mCursorCol < 0) mCursorCol = 9;
        UpdateCursors();
        RefreshSelectedCellText();
    }
    playUISound(1);
}

// Moves the cursor one column on; the sell count rises by ten.
void CItemBoxGrid::GridMoveCursorRight() {
    if (mNothingToExchange) return;
    if (mConfirmWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.isVisible()) return;
    if (mPresentWin.isActive()) {
        if (!mPresentWin.isSettled()) return;
        if (mPresentWin.isGiven()) return;
        mPresentWin.nextPc();
        playUISound(1);
        return;
    }
    if (mPopupOpen) {
        if (mMode != ITEM_GRID_SELL) return;
        if (!mNumSelect.IsIdle()) return;
        u32 entry = (u8)(mCursorCol + mCursorRow * 10);
        CItemBoxGridFull* sub = &mGrid;
        BdatGetItemType(sub->GetCellKind(entry));
        int chk = sub->CheckCellState(entry);
        if (chk > 0) {
            // At most what there is.
            mSelectCount += 10;
            if (mSelectCount > chk) mSelectCount = chk;
        }
        mNumSelect.SetCount(mSelectCount);
        s32 total = mSelectCount * sub->GetCellSellPrice(entry);
        mNumSelect.SetTotal(total);
        playUISound(1);
        return;
    }
    if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        mSortMenu.PageDown();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mCur18.setRootPaneTranslate(&pos);
        playUISound(1);
        return;
    }
    if (mInSlotSelect) {
        CItemBoxPage* page = &mInfo.mPage;
        // The next column whose slot holds a crystal, going round at the end.
        for (s8 idx = mSlotCol + 1; idx != mSlotCol; idx++) {
            if (idx >= 3) idx = 0;
            if (page->GetItemId((u8)(mSlotRow + idx * 4))) {
                mSlotCol = idx;
                break;
            }
        }
        nw4r::math::VEC3 buf = page->GetPos((u8)(mSlotRow + mSlotCol * 4));
        mCur18.setRootPaneTranslate(&buf);
        playUISound(1);
        return;
    }
    if (mCursorRow == -2) return;
    if (mCursorRow == -1) {
        IncListIndex();
        UpdateCursors();
        return;
    }
    if (mCursorCol == 9) {
        mCursorCol = 0;
        NextGridPage();
        UpdateCursors();
    } else {
        mCursorCol++;
        if (mCursorCol >= 10) mCursorCol = 0;
        UpdateCursors();
        RefreshSelectedCellText();
    }
    playUISound(1);
}

void CItemBoxGrid::NextGridPage() {
    if (mSortMenu.IsOpen()) return;
    if (mPopupOpen) return;
    if (mConfirmWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.isVisible()) return;
    if (mPresentWin.isActive()) return;
    CItemBoxGridFull* sub = &mGrid;
    sub->IncGridPageIndex();
    if (!(mCursorRow < sub->GetPageRows()))
        mCursorRow = (u8)(sub->GetPageRows() - 1);
    RebuildGridUI();
    RefreshSelectedCellText();
    u8 rows = sub->mPageCount;
    u8 f = rows == 0 ? 1 : rows;
    if (f != 1) playUISound(0xa);
}

// Grid state update (decrement variant).
void CItemBoxGrid::PrevGridPage() {
    if (mSortMenu.IsOpen()) return;
    if (mPopupOpen) return;
    if (mConfirmWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.isVisible()) return;
    if (mPresentWin.isActive()) return;
    CItemBoxGridFull* sub = &mGrid;
    sub->DecGridPageIndex();
    if (!(mCursorRow < sub->GetPageRows()))
        mCursorRow = (u8)(sub->GetPageRows() - 1);
    RebuildGridUI();
    RefreshSelectedCellText();
    u8 rows = sub->mPageCount;
    u8 f = rows == 0 ? 1 : rows;
    if (f != 1) playUISound(0xa);
}

// Opens or closes the sort menu.
void CItemBoxGrid::OpenSortMenu() {
    if (!mNothingToExchange && !mPopupOpen && !mConfirmWin.isOpened() &&
        !mMessageWin.isOpened() && !mSubMenu.isVisible() &&
        !mPresentWin.isActive() && !mInSlotSelect) {
        if (mSortMenu.IsOpen()) {
            if (!mSortMenu.IsIdle()) return;
            UpdateCursors();
            mCur18.SetVisible(0);
            mSortMenu.Close();
            playUISound(6);
            return;
        }
        if ((s32)mState != ITEM_GRID_STATE_OPEN) return;
        if (!mSortMenu.IsIdle()) return;
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane();
        nw4r::math::VEC3 basePos = ScalePaneWorldPos(pane->FindPaneByName("nul_sort", 1),
                      pane->FindPaneByName("nul_proportion", 1), pane);
        mSortMenu.SetPos(&basePos);
        mSortMenu.SetSelect((u8)(mSortCursor + mSortTop));
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mCur18.setRootPaneTranslate(&pos);
        mCur18.SetVisible(1);
        mCur07.SetVisible(0);
        mCur16.SetVisible(0);
        mSortMenu.Open();
        field_526 = 0;
        playUISound(2);
    }
}

// Cancel button: closes the window on top, or leaves the item box. Without a sound when an answer was confirmed.
void CItemBoxGrid::HandleCancelBtn(int confirmed) {
    if (mConfirmWin.isOpened()) {
        if (!mConfirmWin.isIdle()) return;
        mConfirmWin.close();
        mCur18.SetVisible(0);
        mSysWinChoice = 1;
        mState = ITEM_GRID_STATE_CONFIRM_CLOSING;
        return;
    }
    if (mMessageWin.isOpened()) {
        if (!mMessageWin.isIdle()) return;
        mMessageWin.close();
        mCur07.SetVisible(0);
        mState = ITEM_GRID_STATE_MESSAGE_CLOSING;
        return;
    }
    if (mSubMenu.isVisible()) {
        if (!mSubMenu.isOpened()) return;
        UpdateCursors();
        mCur07.SetVisible(1);
        mCur18.SetVisible(0);
        mSubMenu.clearSelection();
        mSubMenu.beginClose();
        mState = ITEM_GRID_STATE_SUBMENU_CLOSING;
        mPopupOpen = 0;
        if (!confirmed) playUISound(6);
        return;
    }
    if (mPresentWin.isActive()) {
        if (!mPresentWin.isSettled()) return;
        if (mPresentWin.isGiven()) {
            mPresentWin.close();
            mState = ITEM_GRID_STATE_PRESENT_CLOSING;
            UpdateCursors();
            mCur07.SetVisible(1);
            mCur11.SetVisible(0);
        } else if (mPresentWin.isPickingReceiver()) {
            mPresentWin.toggleReceiver();
            mCur11.setRootPaneTranslate(&mPresentWin.getFacePos());
        } else {
            mPresentWin.close();
            mState = ITEM_GRID_STATE_PRESENT_CLOSING;
            UpdateCursors();
            mCur07.SetVisible(1);
            mCur11.SetVisible(0);
        }
        if (!confirmed) playUISound(6);
        return;
    }
    if (mPopupOpen) {
        if (mMode == ITEM_GRID_SELL) {
            if (!mNumSelect.IsIdle()) return;
            if ((s32)mState != ITEM_GRID_STATE_SELL) return;
            mNumSelect.Close();
            mState = ITEM_GRID_STATE_SELL_CLOSING;
        } else if (mMode == ITEM_GRID_EXCHANGE) {
            if (!mExchangeWin.isIdle()) return;
            mExchangeWin.requestClose();
            mState = ITEM_GRID_STATE_EXCHANGE_CLOSING;
            mCur07.SetVisible(1);
            mCur18.SetVisible(0);
            UpdateCursors();
        }
    } else if (mInSlotSelect) {
        mInSlotSelect = 0;
        mCur07.SetVisible(1);
        mCur18.SetVisible(0);
    } else if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        UpdateCursors();
        mCur18.SetVisible(0);
        mSortMenu.Close();
    } else if (mMode == ITEM_GRID_GAME_CLEAR) {
        mCursorRow = -2;
        UpdateCursors();
    }
    if (!confirmed) playUISound(6);
}

// Confirm button: answers the window on top, or acts on the selected cell.
void CItemBoxGrid::HandleConfirmBtn() {
    if (mConfirmWin.isOpened()) {
        if (mConfirmWin.isIdle()) {
            mConfirmWin.close();
            mCur18.SetVisible(0);
            mState = ITEM_GRID_STATE_CONFIRM_CLOSING;
        }
        return;
    }
    if (mMessageWin.isOpened()) {
        if (mMessageWin.isIdle()) {
            mMessageWin.close();
            mCur07.SetVisible(0);
            mState = ITEM_GRID_STATE_MESSAGE_CLOSING;
        }
        return;
    }
    if (mSubMenu.isVisible()) {
        if (!mSubMenu.isOpened()) return;
        if (mSubMenu.getOptionCount() == 1) {
            u8 entry = mCursorCol + mCursorRow * 10;
            CItemBoxGridFull* sub = &mGrid;
            CItemData* item = sub->GetCellItemPtr(entry);
            u8 type = item->mWord.mKind;
            if (type == ITEM_KIND_WEAPON || (type >= ITEM_KIND_HEAD && type <= ITEM_KIND_LEGG)) {
                u8 nslots = (u8)item->getImpl()->getSlotNum(item);
                for (u8 j = 0; j < nslots; j++) {
                    if ((s16)item->getImpl()->getSlotGemId(item, j) != -1) {
                        mGemsReturned = 1;
                        break;
                    }
                }
            }
            if (item) {
                item->getImpl()->clear(item);
            }
            RebuildGridCat();
            playUISound(0x7a);
            UpdateCursors();
        } else {
            if (mTabCategories[mTabIndex] == ITEM_KIND_COLLECT) {
                s32 count2 = 0;
                cf::CtrlObjectParamPartyIds* ids = &cf::CtrlObjectParamWork::getSlots()->ids;
                for (u8 k = 0; k < 7; k++) {
                    u32 val;
                    if (k < 3) {
                        val = ids->arr1[k];
                    } else {
                        val = ids->arr2[k - 3];
                    }
                    if ((s32)val > 0) {
                        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(val);
                        if (obj->mParam.mNamed != 1) count2++;
                    }
                }
                if (count2 <= 1) {
                    playUISound(5);
                    return;
                }
            }
            playUISound(3);
        }
        mCur18.SetVisible(0);
        mSubMenu.beginClose();
        mState = ITEM_GRID_STATE_SUBMENU_CLOSING;
        return;
    }
    if (mPresentWin.isActive()) {
        if (!mPresentWin.isSettled()) return;
        if (mPresentWin.isPickingReceiver()) {
            if (mPresentWin.isGiven()) {
                mPresentWin.close();
                mState = ITEM_GRID_STATE_PRESENT_CLOSING;
                UpdateCursors();
                mCur07.SetVisible(1);
                mCur11.SetVisible(0);
            } else {
                u8 entry = mCursorCol + mCursorRow * 10;
                CItemBoxGridFull* sub = &mGrid;
                CItemData* item = sub->GetCellItemPtr(entry);
                u16 kind = sub->GetCellKind(entry);
                s8 count = sub->CheckCellState(entry);
                mPresentWin.give();
                mCur11.SetVisible(0);
                u8 teachType = mPresentWin.getGiver();
                u8 teachState = mPresentWin.getReceiver();
                BdatHeader* table;
                if (teachState == 1) {
                    table = ::cf::CfBdat::getItmCollectList();
                    if (BdatGetU8Direct(table, "type", BdatGetItemId(kind)) == 7) {
                        countPlayAward(0x87);
                    }
                } else if (teachState == 2) {
                    if (item->mWord.mId == 0x75a) countPlayAward(0x88);
                } else if (teachState == 4) {
                    if (item->mWord.mId == 0x775) countPlayAward(0x8a);
                } else if (teachState == 5) {
                    table = ::cf::CfBdat::getItmCollectList();
                    if (BdatGetU8Direct(table, "type", BdatGetItemId(kind)) == 2) {
                        countPlayAward(0x8b);
                    }
                }
                if (teachType == 3 || teachType == 8) {
                    if (teachState == 1) countPlayAward(0x89);
                } else if (teachType == 6) {
                    table = ::cf::CfBdat::getItmCollectList();
                    if (BdatGetU8Direct(table, "type", BdatGetItemId(kind)) == 5) {
                        countPlayAward(0x8d);
                    }
                } else if (teachType == 7) {
                    countPlayAward(0x8c);
                }
                if (item->mWord.mId == 0x867) countPlayAward(0x8e);
                DispatchItemEvt(item, count - 1);
                RebuildGridCat();
            }
        } else {
            mPresentWin.toggleReceiver();
            mCur11.setRootPaneTranslate(&mPresentWin.getFacePos());
        }
        playUISound(3);
        return;
    }
    if (mSortMenu.IsOpen()) {
        if (mSortMenu.IsIdle()) {
            u32 val = mSortMenu.GetSelect();
            CItemBlock::setSortType(mTabCategories[mTabIndex], val & 0xFF);
            mSortCursor = (u8)mSortMenu.GetCursor();
            mSortTop = (u8)mSortMenu.GetTop();
            HandleCancelBtn(1);
            mCursorCol = 0;
            if (mCursorRow > 0) mCursorRow = 0;
            UpdateCursors();
            mGrid.mPageIndex = 0;
            RebuildGridCat();
            playUISound(3);
        }
        return;
    }
    if (mInSlotSelect) return;
    if (mCursorRow == -1) return;
    if (mMode == ITEM_GRID_GAME_CLEAR) {
        if (mCursorRow == -2) {
            mConfirmed = true;
            mGrid.InitGridItems();
            playUISound(4);
            return;
        }
        u8 entry = mCursorCol + mCursorRow * 10;
        CItemBoxGridFull* sub = &mGrid;
        u32 cap = sub->GetCategoryCap() & 0xFF;
        if ((sub->CountMarkedCells() & 0xFF) >= cap) {
            if (sub->IsCellMarked(entry)) {
                sub->ToggleCellMark(entry);
                RebuildGridUI();
                RefreshSelectedCellText();
                RefreshSortMenu();
                playUISound(6);
                return;
            }
            if (!(sub->GetCellKind(entry))) return;
            mState = ITEM_GRID_STATE_MESSAGE_OPENING;
            char* msg = BdatTouchStringCell("MNU_item", "name", 0xa1);
            mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mMessageWin.setKindContent(msg, nullptr);
            mMessageWin.applyKind(1);
            mMessageWin.open();
            mCur07.SetVisible(0);
            playUISound(5);
            return;
        }
        if ((u8)sub->GetCellEquipped(entry)) return;
        if (!(sub->GetCellKind(entry))) return;
        sub->ToggleCellMark(entry);
        RebuildGridUI();
        RefreshSelectedCellText();
        RefreshSortMenu();
        if (sub->IsCellMarked(entry)) {
            playUISound(3);
        } else {
            playUISound(6);
        }
        return;
    }
    if (mMode == ITEM_GRID_SELL) {
        if (mPopupOpen) {
            if (!mNumSelect.IsIdle()) return;
            if (mState != ITEM_GRID_STATE_SELL) return;
            u8 entry = mCursorCol + mCursorRow * 10;
            CItemBoxGridFull* sub = &mGrid;
            CItemData* item = sub->GetCellItemPtr(entry);
            sub->GetCellKind(entry);
            s8 count = sub->CheckCellState(entry);
            u8 type = item->mWord.mKind;
            if ((u8)sub->GetCellEquipped(entry)) {
                s16 sid = sub->GetCellItemId(entry);
                UnequipPartyItem(type, sid);
            }
            if (type == ITEM_KIND_WEAPON || (type >= ITEM_KIND_HEAD && type <= ITEM_KIND_LEGG)) {
                u8 numSlots = (u8)item->getImpl()->getSlotNum(item);
                for (u8 j = 0; j < numSlots; j++) {
                    if ((s16)item->getImpl()->getSlotGemId(item, j) != -1) {
                        mGemsReturned = 1;
                        break;
                    }
                }
            }
            CItemBlock::setMoney(CItemBlock::getMoney() + mSelectCount * sub->GetCellSellPrice(entry));
            DispatchItemEvt(item, count - mSelectCount);
            RebuildGridCat();
            mNumSelect.Close();
            mState = ITEM_GRID_STATE_SELL_CLOSING;
            playUISound(0x2f);
            return;
        }
        if (!mNumSelect.IsIdle()) return;
        if (mState != ITEM_GRID_STATE_OPEN) return;
        {
            u32 entry = (mCursorCol + mCursorRow * 10) & 0xFF;
            CItemBoxGridFull* sub = &mGrid;
            if (!sub->GetCellKind(entry)) return;
            mSelectCount = 1;
            mNumSelect.SetItemName(sub->FormatCellName(entry));
            mNumSelect.SetCount(mSelectCount);
            mNumSelect.SetTotal(mSelectCount * sub->GetCellSellPrice(entry));
            if (sub->GetCellKeep(entry)) {
                mState = ITEM_GRID_STATE_MESSAGE_OPENING;
                char* msg2 = BdatTouchStringCell("MNU_shop", "name", 0x17);
                mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                mMessageWin.setKindContent(msg2, nullptr);
                mMessageWin.applyKind(1);
                mMessageWin.open();
                mCur07.SetVisible(0);
            } else if ((u8)sub->GetCellEquipped(entry)) {
                CItemData* item2 = sub->GetCellItemPtr(entry);
                if (item2->mWord.mKind == ITEM_KIND_WEAPON) {
                    mState = ITEM_GRID_STATE_MESSAGE_OPENING;
                    char* msg3 = BdatTouchStringCell("MNU_shop", "name", 0x16);
                    mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                    mMessageWin.setKindContent(msg3, nullptr);
                    mMessageWin.applyKind(1);
                    mMessageWin.open();
                    mCur07.SetVisible(0);
                } else {
                    mState = ITEM_GRID_STATE_CONFIRM_OPENING;
                    char* msg4 = BdatTouchStringCell("MNU_shop", "name", 0x13);
                    char* msg5 = BdatTouchStringCell("MNU_shop", "name", 0x14);
                    char* msg6 = BdatTouchStringCell("MNU_shop", "name", 0x15);
                    mConfirmWin.setKindContent(msg4, nullptr);
                    mConfirmWin.setTwoTextValues(msg5, msg6);
                    mConfirmWin.applyKind(0);
                    mConfirmWin.open();
                    mCur07.SetVisible(0);
                    mSysWinChoice = 1;
                }
            } else {
                if (mTabCategories[mTabIndex] == ITEM_KIND_ARTS && IsItemTeachable(sub->GetCellKind(entry))) {
                    mState = ITEM_GRID_STATE_CONFIRM_OPENING;
                    char* msg7 = BdatTouchStringCell("MNU_shop", "name", 0x19);
                    char* msg8 = BdatTouchStringCell("MNU_shop", "name", 0x14);
                    char* msg9 = BdatTouchStringCell("MNU_shop", "name", 0x15);
                    mConfirmWin.setKindContent(msg7, nullptr);
                    mConfirmWin.setTwoTextValues(msg8, msg9);
                    mConfirmWin.applyKind(0);
                    mConfirmWin.open();
                    mCur07.SetVisible(0);
                    mSysWinChoice = 1;
                } else {
                    switch (mTabCategories[mTabIndex]) {
                    case ITEM_KIND_WEAPON:
                    case ITEM_KIND_GEM:
                    case ITEM_KIND_HEAD:
                    case ITEM_KIND_BODY:
                    case ITEM_KIND_ARM:
                    case ITEM_KIND_WAIST:
                    case ITEM_KIND_LEGG:
                    case ITEM_KIND_CRYSTAL:
                        mNumSelect.SetArrowVisible(0);
                        break;
                    default:
                        mNumSelect.SetArrowVisible(1);
                        break;
                    }
                    mNumSelect.Open();
                    mState = ITEM_GRID_STATE_SELL_OPENING;
                    mPopupOpen = 1;
                    mCur07.SetVisible(0);
                }
            }
            playUISound(3);
            return;
        }
    }
    if (mMode == ITEM_GRID_EXCHANGE) {
        if (mNothingToExchange) return;
        if (mExchanged) return;
        if (mPopupOpen) {
            if (!mExchangeWin.isIdle()) return;
            if (mState != ITEM_GRID_STATE_EXCHANGE) return;
            if (mSelectCount == 0) {
                u8 entry = mCursorCol + mCursorRow * 10;
                CItemBoxGridFull* sub = &mGrid;
                CItemData* item = sub->GetCellItemPtr(entry);
                u16 kind = sub->GetCellKind(entry);
                s8 count = sub->CheckCellState(entry);
                if (!kind) return;
                u32 wantedValue = sub->GetScaledItemValue(mExchangeItemId, nullptr, mNpcId);
                u32 offeredValue = sub->GetScaledItemValue(kind, item, mNpcId);
                if (wantedValue > offeredValue) return;
                u16 nVal = BdatGetU16Direct(::cf::CfBdat::spFldNpcListFileData, "present", mNpcId);
                u32 test = sub->GetScaledItemValue(nVal, nullptr, 0);
                mGetsPresent = offeredValue - wantedValue >= test;
                mExchanged = true;
                DispatchItemEvt(item, count - 1);
                LookupItemTypeTable(mExchangeItemId);
                BdatGetItemType(mExchangeItemId);
                BdatGetItemId(mExchangeItemId);
                CItemBlock::addItem(mExchangeItemId, 1);
                CFlagBuffer::updateRecord(QUEST_GOAL_ITEM, mExchangeItemId, 0);
                countPlayAward(0xbb);
                countPlayAward(0xbc);
                countPlayAward(0xbd);
                switch (mExchangeItemId) {
                case 2030: countPlayAward(190); break;
                case 2101: countPlayAward(191); break;
                case 2031: countPlayAward(192); break;
                case 2103: countPlayAward(193); break;
                case 2102: countPlayAward(194); break;
                }
            }
            mExchangeWin.requestClose();
            mState = ITEM_GRID_STATE_EXCHANGE_CLOSING;
            mCur07.SetVisible(1);
            mCur18.SetVisible(0);
            UpdateCursors();
            if (mSelectCount == 0) playUISound(0x31);
            else playUISound(3);
            return;
        }
        if (!mExchangeWin.isIdle()) return;
        if (mState != ITEM_GRID_STATE_OPEN) return;
        {
            u16 kind = mGrid.GetCellKind((u8)(mCursorCol + mCursorRow * 10));
            if (!kind) return;
            char fmtBuf[0x28];
            sprintf(fmtBuf, "%s", BuildItemNameStr(mExchangeItemId));
            mExchangeWin.setTexts(fmtBuf, BuildItemNameStr(kind & 0xFFFF));
            mExchangeWin.requestOpen();
            mPopupOpen = 1;
            mState = ITEM_GRID_STATE_EXCHANGE_OPENING;
            mSelectCount = 1;
            mCur07.SetVisible(0);
            playUISound(3);
            return;
        }
    }
    if (mPopupOpen) return;
    if (!mSubMenu.isOpened()) return;
    if (!mPresentWin.isSettled()) return;
    {
        u32 entry = (mCursorCol + mCursorRow * 10) & 0xFF;
        CItemBoxGridFull* sub = &mGrid;
        if (sub->GetCellKeep(entry)) {
            playUISound(5);
            return;
        }
        if (!(sub->GetCellKind(entry))) {
            playUISound(5);
            return;
        }
        if ((u8)sub->GetCellEquipped(entry)) {
            playUISound(5);
            return;
        }
        u8 category = mTabCategories[mTabIndex];
        if (category == ITEM_KIND_VALUABLE) {
            playUISound(5);
            return;
        }
        mSubMenu.setupOptions((u8)(mMode != ITEM_GRID_MULTI ? category : 0xFF));
        mCur07.SetVisible(0);
        mSubMenu.beginOpen();
        mState = ITEM_GRID_STATE_SUBMENU_OPENING;
        mPopupOpen = 1;
        playUISound(3);
    }
}

void CItemBoxGrid::SetExchangeItem(u16 val) {
    mExchangeItemId = val;
    mInfo.SetNamedText(0, BuildItemNameStr(mExchangeItemId));
    RebuildGridCat();
}

bool CItemBoxGrid::IsExchanged() {
    if (!mExchangeWin.isIdle()) return false;
    s32 state = (s32)mState;
    if (state != ITEM_GRID_STATE_OPEN) return false;
    return mExchanged;
}

int CItemBoxGrid::GetsPresent() { return mGetsPresent; }

// Opens the description of the crystal under the cursor, or first moves the cursor to the crystal slots of the item.
void CItemBoxGrid::ShowSlotHelp() {
    if (mPopupOpen) return;
    if (mConfirmWin.isOpened()) return;
    if (mSubMenu.isVisible()) return;
    if (mPresentWin.isActive()) return;
    if (mSortMenu.IsOpen()) return;
    if (mInSlotSelect) {
        if (mMessageWin.isOpened()) {
            if (!mMessageWin.isIdle()) return;
            mMessageWin.close();
            mCur07.SetVisible(0);
            mState = ITEM_GRID_STATE_MESSAGE_CLOSING;
            return;
        }
        CItemBoxPage* page = &mInfo.mPage;
        u8 idx = (u8)(mSlotRow + mSlotCol * 4);
        u16 val = page->GetItemId(idx);
        if (!val) return;
        mState = ITEM_GRID_STATE_MESSAGE_OPENING;
        char* text;
        if (page->GetKind(idx) == 3) {
            text = page->GetItemName(idx);
        } else {
            text = BdatGetPtrDirect(itemBoxGrid_skillTextTable, "help", val);
        }
        mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
        mMessageWin.setKindContent(text, nullptr);
        mMessageWin.applyKind(1);
        mMessageWin.open();
        mCur18.SetVisible(0);
        return;
    }
    if (mState != ITEM_GRID_STATE_OPEN) return;
    if (mMessageWin.isOpened()) return;
    u8 v;
    CItemBoxPage* page = &mInfo.mPage;
    if (page->SelectFirstSlot()) {
        v = page->mSelSlot;
        f32 col = 0.25f * v;
        mInSlotSelect = 1;
        mSlotCol = col;
        mSlotRow = v - mSlotCol * 4;
        mCur07.SetVisible(0);
        mCur18.SetVisible(1);
        nw4r::math::VEC3 buf = page->GetPos((u32)v);
        mCur18.setRootPaneTranslate(&buf);
        playUISound(2);
    } else {
        playUISound(5);
    }
}

// Moves the cursor to the row of the tabs.
void CItemBoxGrid::CursorToTabs() {
    if ((s32)mState != ITEM_GRID_STATE_OPEN) return;
    if (mPopupOpen) return;
    if (mCursorRow == -1) return;
    if (mConfirmWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.isVisible()) return;
    if (mPresentWin.isActive()) return;
    if (mSortMenu.IsOpen()) return;
    if (mInSlotSelect) return;
    mCursorRow = -1;
    UpdateCursors();
    RefreshSelectedCellText();
    playUISound(2);
}

// Number of the button help; 0 while a window is open.
u8 CItemBoxGrid::GetPromptState() {
    if ((s32)mState != ITEM_GRID_STATE_OPEN) return 0;
    if (mNumSelect.IsOpen()) return 0;
    if (mSubMenu.isVisible()) return 0;
    if (mExchangeWin.isOpen()) return 0;
    if (mPresentWin.isActive()) return 0;
    if (mConfirmWin.isOpened()) return 0;
    if (mMessageWin.isOpened()) return 0;
    if (mSortMenu.IsOpen()) return 2;
    if (mInSlotSelect) return 5;
    if (mMode == ITEM_GRID_GAME_CLEAR) return 0x76;
    if (mCursorRow == -1) {
        u32 r = 4;
        if ((u32)mTabCount > 1) r = 3;
        return r;
    }
    if (mMode == ITEM_GRID_SELL) return 7;
    if (mMode == ITEM_GRID_EXCHANGE) return 6;
    return 1;
}

// Animate grid panels (alt variant).
void CItemBoxGrid::AdvanceOpenAnim() {
    if (!advanceAnimTransform(mAnimIn, 1.0f)) return;
    mpLayout->SetAnimationEnable(mAnimSelect, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 0);
    mpLayout->SetAnimationEnable(mAnimInfoIn, 1);
    mState = ITEM_GRID_STATE_OPENING_INFO;
}

void CItemBoxGrid::FinishOpenAnim() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f)) {
        mState = ITEM_GRID_STATE_OPEN;
        mpLayout->SetAnimationEnable(mAnimIn, 0);
        mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
        mpLayout->SetAnimationEnable(mAnimSelect, 1);
        mIdle = true;
        RefreshSelectedCellText();
        mCur07.SetVisible(1);
        mCur09.SetVisible(1);
        UpdateCursors();
        if (mNothingToExchange) {
            mState = ITEM_GRID_STATE_MESSAGE_OPENING;
            {
                char* msg = BdatTouchStringCell("MNU_shop", "name", 0x27);
                mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                mMessageWin.setKindContent(msg, nullptr);
                mMessageWin.applyKind(1);
                mMessageWin.open();
                mCur07.SetVisible(0);
            }
        }
    }
}

namespace nw4r { namespace lyt { class AnimTransform; } }

void CItemBoxGrid::animateGameClear() {
    if (mMode != ITEM_GRID_GAME_CLEAR) {
        return;
    }
    advanceAnimTransform(mAnimSelect, 1.0f);
}

// Animate grid panels.
void CItemBoxGrid::AdvanceCloseAnim() {
    if (!AnimRewindFrame(mAnimInfoIn, 1.0f)) return;
    mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
    mpLayout->SetAnimationEnable(mAnimSelect, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 1);
    mState = ITEM_GRID_STATE_CLOSING;
}

void CItemBoxGrid::FinishCloseAnim() {
    float f = 1.0f;
    if (AnimRewindFrame(mAnimIn, f)) {
        mIdle = true;
        mState = ITEM_GRID_STATE_CLOSED;
        mCur07.SetVisible(0);
    }
}
void CItemBoxGrid::FinishNumSelect() {
    if (mNumSelect.IsIdle()) {
        mState = ITEM_GRID_STATE_OPEN;
        mPopupOpen = 0;
        mCur07.SetVisible(1);
        UpdateCursors();
        if (mGemsReturned) {
            mGemsReturned = 0;
            mState = ITEM_GRID_STATE_MESSAGE_OPENING;
            {
                char* msg = BdatTouchStringCell("MNU_shop", "name", 0x10);
                mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                mMessageWin.setKindContent(msg, nullptr);
                mMessageWin.applyKind(1);
                mMessageWin.open();
                mCur07.SetVisible(0);
            }
        }
    }
}
void CItemBoxGrid::ShowSubMenuCur() {
    if (!mSubMenu.isOpened()) return;
    mState = ITEM_GRID_STATE_SUBMENU;
    mCur18.setRootPaneTranslate(&mSubMenu.getCursorPos());
    mCur18.SetVisible(1);
}

void CItemBoxGrid::DispatchSubmenuConfirm() {
    if (!mSubMenu.isOpened()) return;
    mState = ITEM_GRID_STATE_OPEN;
    if (mSubMenu.getOptionCount() == 2) {
        if (mTabCategories[mTabIndex] == ITEM_KIND_COLLECT) {
        // Category 0xa cell: feed the picked item kind into the exchange view.
        CItemBoxGridFull* sub = &mGrid;
        u8 entry = mCursorRow * 10 + mCursorCol;
        u16 kind = sub->GetCellKind(entry);
        mPresentWin.setItem(kind & 0xFFFF);
        mPresentWin.open();
        mState = ITEM_GRID_STATE_PRESENT_OPENING;
        mPopupOpen = 1;
        return;
    }
    if (mTabCategories[mTabIndex] == ITEM_KIND_ARTS) {
        // Category 0xd cell: collect-per-character confirmation dialog.
        u8 entry = mCursorRow * 10 + mCursorCol;
        CItemBoxGridFull* sub = &mGrid;
        u16 kind = sub->GetCellKind(entry);
        BdatGetItemType(kind);
        u16 kindShort = BdatGetItemId(kind);

        BdatHeader* tbl = ::cf::CfBdat::spItmArtsListFileData;
        u8 catVal = BdatGetU8Direct(tbl, "memory_type", kindShort);
        u8 nameIdx = BdatGetU8Direct(tbl, "pc_type", kindShort);
        u8 paramVal = BdatGetU8Direct(tbl, "get_arts", kindShort);

        u8 artIdx = BdatGetU8ByTableKey("pc_arts", "idx", paramVal);
        char* msg = BdatTouchStringCell("pc_arts", "name", paramVal);
        char* subMsg = nullptr;   // optional second dialog line
        u32 showDetail = 0;

        if (cf::CfGameManager::isCharJoined(nameIdx)) {
            cf::CtrlObjectParamEntry* save = cf::CtrlObjectParamWork::getCharEntry(nameIdx);
            // Learn state of art `artIdx` in the character's current arts row.
            u8 row = save->getWeaponType();
            cf::CtrlObjectParamArtsState* rec = &save->artsTable.rows[row].arts[artIdx];
            BOOL seenNew = 0;

            switch (catVal) {
            case CItemBoxSelRec::BOOK_LEARN:
                if (rec->mLevel) {
                    msg = BdatTouchStringCell("MNU_battle", "name", 0x40);
                } else {
                    showDetail = 1;
                    seenNew = 1;
                    subMsg = BdatTouchStringCell("MNU_battle", "name", 0x39);
                    save->claimArtsSlotRow(paramVal);
                }
                break;
            case CItemBoxSelRec::BOOK_LEVEL_LIMIT:
                if (rec->mLevel == 0) {
                    msg = BdatTouchStringCell("MNU_battle", "name", 0x41);
                } else if ((rec->mFlags >> 7) & 1) {
                    msg = BdatTouchStringCell("MNU_battle", "name", 0x40);
                } else {
                    rec->mFlags |= cf::CtrlObjectParamArtsState::UNLOCK_LEVEL_7;
                    showDetail = 1;
                    seenNew = 1;
                    subMsg = BdatTouchStringCell("MNU_battle", "name", 0x3a);
                    countPlayAward(0x46);
                }
                break;
            case CItemBoxSelRec::BOOK_LEVEL_LIMIT_HIGH:
                if (rec->mLevel == 0) {
                    msg = BdatTouchStringCell("MNU_battle", "name", 0x41);
                } else if ((rec->mFlags >> 6) & 1) {
                    msg = BdatTouchStringCell("MNU_battle", "name", 0x40);
                } else {
                    rec->mFlags |= cf::CtrlObjectParamArtsState::UNLOCK_LEVEL_7 | cf::CtrlObjectParamArtsState::UNLOCK_LEVEL_10;
                    showDetail = 1;
                    seenNew = 1;
                    subMsg = BdatTouchStringCell("MNU_battle", "name", 0x3b);
                    countPlayAward(0x46);
                    countPlayAward(0x47);
                }
                break;
            }

            if (seenNew) {
                CItemData* itemObj = sub->GetCellItemPtr(entry);
                s8 state = sub->CheckCellState(entry);
                DispatchItemEvt(itemObj, state - 1);
                RebuildGridCat();
            }
        } else {
            msg = BdatTouchStringCell("MNU_battle", "name", 0x42);
        }

        mMessageWin.switchKindPane(showDetail);
        mMessageWin.setKindContent(msg, subMsg);
        mMessageWin.applyKind(1);
        mMessageWin.open();
        mState = ITEM_GRID_STATE_MESSAGE_OPENING;
        mPopupOpen = 0;
        return;
        }
        // Other categories: nothing to confirm.
        mCur07.SetVisible(1);
        mPopupOpen = 0;
        return;
    }
    // Confirmation pending/not given: pop the notice dialog once.
    if (mGemsReturned) {
        mGemsReturned = 0;
        mState = ITEM_GRID_STATE_MESSAGE_OPENING;
        char* msg = BdatTouchStringCell("MNU_shop", "name", 0x10);
        mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
        mMessageWin.setKindContent(msg, nullptr);
        mMessageWin.applyKind(1);
        mMessageWin.open();
        mCur07.SetVisible(0);
    } else {
        mCur07.SetVisible(1);
    }
    mPopupOpen = 0;
}

void CItemBoxGrid::ShowExchangeCur() {
    if (!mExchangeWin.isIdle()) return;
    mState = ITEM_GRID_STATE_EXCHANGE;
    mCur18.SetVisible(1);
    mCur18.setRootPaneTranslate(&mExchangeWin.getPanePos(mSelectCount));
}

// Goes back to the box when the window is closed.
void CItemBoxGrid::FinishExchange() {
    if (mExchangeWin.isIdle()) {
        mState = ITEM_GRID_STATE_OPEN;
        mPopupOpen = 0;
    }
}

void CItemBoxGrid::ShowPresentCur() {
    if (!mPresentWin.isSettled()) return;
    mState = ITEM_GRID_STATE_PRESENT;
    mCur11.setRootPaneTranslate(&mPresentWin.getFacePos());
    mCur11.SetVisible(1);
}

// Goes back to the box when the window is closed.
void CItemBoxGrid::FinishPresent() {
    if (mPresentWin.isSettled()) {
        mState = ITEM_GRID_STATE_OPEN;
        mPopupOpen = 0;
    }
}

void CItemBoxGrid::OnSysWinOpen() {
    if (mConfirmWin.isIdle()) {
        mState = ITEM_GRID_STATE_CONFIRM;
        mCur18.SetVisible(1);
        UpdateCursors();
    }
}

// The question is answered: opens the window for the number, or goes back to the box.
void CItemBoxGrid::HandleSysWinOK() {
    if (!mConfirmWin.isIdle()) return;
    if (!mSysWinChoice) {
        u8 cat = mTabCategories[(s8)mTabIndex];
        u32 diff = cat - 2;
        if (diff <= 7) {
            mNumSelect.SetArrowVisible(0);
        } else {
            mNumSelect.SetArrowVisible(1);
        }
        mNumSelect.Open();
        mState = ITEM_GRID_STATE_SELL_OPENING;
        mPopupOpen = 1;
    } else {
        mState = ITEM_GRID_STATE_OPEN;
        mCur07.SetVisible(1);
        UpdateCursors();
    }
}

// The message is closed: goes back to the box.
void CItemBoxGrid::FinishSysWin() {
    if (!mMessageWin.isIdle()) return;
    mState = ITEM_GRID_STATE_OPEN;
    if (!mNothingToExchange && !mInSlotSelect) {
        mCur07.SetVisible(1);
    }
    if (!mInSlotSelect) {
        UpdateCursors();
    }
    if (mInSlotSelect) {
        mCur18.SetVisible(1);
    }
}

// Once the layout, the icons and the shop tables are loaded.
void CItemBoxGrid::SetGridReady() {
    if (mpLayout == nullptr || mIconArcResAcc == nullptr || itemBoxGrid_itemMesATable == nullptr ||
        itemBoxGrid_itemMesBTable == nullptr || itemBoxGrid_skillTextTable == nullptr) {
        return;
    }
    mReady = true;
    mLoaded = 1;
}

// Shows the picture of a cell: crystals and category 9 by element, other items by icon_base. An empty cell shows the
// base of its category when it can be used.
void CItemBoxGrid::ShowCellIcon(u32 kind, CItemData* item, u16 idx, u32 bt) {
    CItemData* obj = item ? item : nullptr;
    TPLPalette* tex = nullptr;
    char* name;
    if (obj) {
        u32 type = (obj->mBits >> 16) & 0xF;
        if (type == ITEM_KIND_GEM) {
            name = nullptr;
            CItemImpl* inst = obj->getImpl();
            u16 st = inst->getSkillId(obj);
            u8 c = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", (u16)st);
            switch (c) {
            case cf::ELEMENT_FIRE: name = MakeTplNameSysFile(0x144); break;
            case cf::ELEMENT_WATER: name = MakeTplNameSysFile(0x145); break;
            case cf::ELEMENT_ELECTRIC: name = MakeTplNameSysFile(0x146); break;
            case cf::ELEMENT_ICE: name = MakeTplNameSysFile(0x147); break;
            case cf::ELEMENT_WIND: name = MakeTplNameSysFile(0x148); break;
            case cf::ELEMENT_EARTH: name = MakeTplNameSysFile(0x149); break;
            }
            if (name) {
                tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
            } else {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        } else if (type == ITEM_KIND_CRYSTAL) {
            CItemImpl* inst = obj->getImpl();
            u16 hasArts = (u16)inst->isCylinder(obj);
            if (hasArts == 0) {
                if (obj->isDropCrystal()) {
                    name = MakeTplNameSysFile(0x155);
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
                } else {
                    name = nullptr;
                    int v = (obj->mAttrBits >> 2) & 0x3F;
                    switch (v) {
                    case cf::ELEMENT_FIRE: name = MakeTplNameSysFile(0x144); break;
                    case cf::ELEMENT_WATER: name = MakeTplNameSysFile(0x145); break;
                    case cf::ELEMENT_ELECTRIC: name = MakeTplNameSysFile(0x146); break;
                    case cf::ELEMENT_ICE: name = MakeTplNameSysFile(0x147); break;
                    case cf::ELEMENT_WIND: name = MakeTplNameSysFile(0x148); break;
                    case cf::ELEMENT_EARTH: name = MakeTplNameSysFile(0x149); break;
                    }
                    if (name) {
                        tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
                    } else {
                        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                    }
                }
            } else {
                name = nullptr;
                int v = (obj->mAttrBits >> 2) & 0x3F;
                switch (v) {
                case cf::ELEMENT_FIRE: name = MakeTplNameSysFile(0x144); break;
                case cf::ELEMENT_WATER: name = MakeTplNameSysFile(0x145); break;
                case cf::ELEMENT_ELECTRIC: name = MakeTplNameSysFile(0x146); break;
                case cf::ELEMENT_ICE: name = MakeTplNameSysFile(0x147); break;
                case cf::ELEMENT_WIND: name = MakeTplNameSysFile(0x148); break;
                case cf::ELEMENT_EARTH: name = MakeTplNameSysFile(0x149); break;
                }
                if (name) {
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
                } else {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                }
            }
        }
    }
    if (!tex) {
        if (kind) {
            u16 v = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon_base", kind);
            name = MakeTplNameSysFile(v);
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
            if (!tex) {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        }
    }
    if (bt) {
        u8 cat = mTabCategories[mTabIndex];
        if (cat == ITEM_KIND_GEM) {
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg10_base21.tpl", nullptr));
        } else {
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg10_base20.tpl", nullptr));
        }
    }
    if (tex) {
        char buf[32];
        sprintf(buf, "pic_btnbs%02d", idx + 1);
        PaneSetTexPaletteByName(mpLayout, buf, tex);
    }
}

// Shows the small mark of a cell, by the rank of crystals and category 9, or by the item's own column.
void CItemBoxGrid::ShowCellBadge(u32 kind, CItemData* item, u16 idx) {
    CItemData* obj = item ? item : nullptr;
    TPLPalette* tex = nullptr;
    char* name;
    if (obj) {
        u32 type = (obj->mBits >> 16) & 0xF;
        if (type == ITEM_KIND_GEM) {
            name = nullptr;
            CItemImpl* inst = obj->getImpl();
            u16 v = (u16)inst->getRank(obj);
            switch (v) {
            case 1: name = MakeTplNameSysFile(0x197); break;
            case 2: name = MakeTplNameSysFile(0x196); break;
            case 3: name = MakeTplNameSysFile(0x195); break;
            case 4: name = MakeTplNameSysFile(0x194); break;
            case 5: name = MakeTplNameSysFile(0x193); break;
            case 6: name = MakeTplNameSysFile(0x192); break;
            }
            if (name) {
                tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
            } else {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        } else if (type == ITEM_KIND_CRYSTAL) {
            CItemImpl* inst = obj->getImpl();
            u16 hasArts = (u16)inst->isCylinder(obj);
            if (hasArts == 0) {
                if (obj->isDropCrystal() || obj->isListCrystal() || obj->isCrystal()) {
                    name = nullptr;
                    CItemImpl* inst2 = obj->getImpl();
                    u16 v = (u16)inst2->getRank(obj);
                    switch (v) {
                    case 1: name = MakeTplNameSysFile(0x191); break;
                    case 2: name = MakeTplNameSysFile(0x190); break;
                    case 3: name = MakeTplNameSysFile(0x18f); break;
                    case 4: name = MakeTplNameSysFile(0x18e); break;
                    case 5: name = MakeTplNameSysFile(0x18d); break;
                    }
                    if (name) {
                        tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
                    } else {
                        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                    }
                }
            } else {
                name = nullptr;
                CItemImpl* inst3 = obj->getImpl();
                u16 v = (u16)inst3->getRank(obj);
                switch (v) {
                case 1: name = MakeTplNameSysFile(0x19c); break;
                case 2: name = MakeTplNameSysFile(0x19b); break;
                case 3: name = MakeTplNameSysFile(0x19a); break;
                case 4: name = MakeTplNameSysFile(0x199); break;
                case 5: name = MakeTplNameSysFile(0x198); break;
                }
                if (name) {
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
                } else {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                }
            }
        }
    }
    if (!tex) {
        if (kind) {
            u16 v = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", kind);
            name = MakeTplNameSysFile(v);
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
            if (!tex) {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        }
    }
    if (tex) {
        char buf[32];
        sprintf(buf, "pic_icon%02d", idx + 1);
        PaneSetTexPaletteByName(mpLayout, buf, tex);
    }
}

// Text on a cell: the rank of crystals and category 9, a count, or the mark for free or full crystal slots.
void CItemBoxGrid::SetCellCaption(s8 kind, CItemData* item, u16 idx) {
    CItemData* it = (item != nullptr) ? item : nullptr;
    char nameBuf[0x20];
    sprintf(nameBuf, "txt_num%02d", idx + 1);

    // Kind nibble of the item's descriptor word; 0 when there is no item.
    u32 sel;
    if (it != nullptr) {
        sel = ((it->mBits >> 16) & 0xF);
    } else {
        sel = 0;
    }

    char msgBuf[0x20];
    if ((u8)sel == ITEM_KIND_GEM || (u8)sel == ITEM_KIND_CRYSTAL) {
        CItemImpl* inst = it->getImpl();
        u32 cnt = (u32)inst->getRank(it);
        char* msg = BdatTouchStringCell("MNU_item", "name",
                                  (u32)(0x1e - ((cnt & 0xFF) - 1)));
        sprintf(msgBuf, "%s", msg);
        PaneMatSetTevColorsByName(mpLayout, nameBuf, &itemBoxGrid_shopLabelNeutralBlack, &itemBoxGrid_shopLabelNeutralWhite);
    } else if (kind > 0) {
        sprintf(msgBuf, "%d", kind);
        PaneMatSetTevColorsByName(mpLayout, nameBuf, &itemBoxGrid_shopLabelNeutralBlack, &itemBoxGrid_shopLabelNeutralWhite);
    } else if (kind == 0) {
        sprintf(msgBuf, "");
    } else if (kind == -2) {
        sprintf(msgBuf, getGemSlotMarkText());
        PaneMatSetTevColorsByName(mpLayout, nameBuf, &itemBoxGrid_shopLabelSelectedBlack, &itemBoxGrid_shopLabelSelectedWhite);
    } else if (kind == -3) {
        sprintf(msgBuf, getFixedGemMarkText());
        PaneMatSetTevColorsByName(mpLayout, nameBuf, &itemBoxGrid_shopValueSelectedBlack, &itemBoxGrid_shopValueSelectedWhite);
    } else {
        sprintf(msgBuf, "");
    }
    LayoutSetTextBoxText(mpLayout, nameBuf, msgBuf, nullptr);
}

// Shows the mark of a cell: worn, set in equipment, needed for a vision or for a quest.
void CItemBoxGrid::ShowCellCount(u8 kind, int flag2, int flag3, u32 idx) {
    char buf[0x20];
    sprintf(buf, "pic_eq%02d", idx + 1);

    TPLPalette* tex =
        static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
    if (kind == 1) {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr));
    } else if (kind == 2) {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq03.tpl", nullptr));
    }
    if (flag3) {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq04.tpl", nullptr));
    }
    if (flag2) {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq02.tpl", nullptr));
    }

    if (tex) {
        PaneSetTexPaletteByName(mpLayout, buf, tex);
    }
}

// Shows the picture of a tab.
void CItemBoxGrid::SetTabHeader(int cat, int idx) {
    TPLPalette* tex;
    if (cat != 0) {
        char buf[32];
        switch (cat) {
        case ITEM_KIND_NULL: break;
        case ITEM_KIND_WEAPON: sprintf(buf, "mf00_reg20_cat00.tpl"); break;
        case ITEM_KIND_GEM: sprintf(buf, "mf00_reg20_cat07.tpl"); break;
        case ITEM_KIND_HEAD: sprintf(buf, "mf00_reg20_cat01.tpl"); break;
        case ITEM_KIND_BODY: sprintf(buf, "mf00_reg20_cat02.tpl"); break;
        case ITEM_KIND_ARM: sprintf(buf, "mf00_reg20_cat03.tpl"); break;
        case ITEM_KIND_WAIST: sprintf(buf, "mf00_reg20_cat04.tpl"); break;
        case ITEM_KIND_LEGG: sprintf(buf, "mf00_reg20_cat05.tpl"); break;
        case ITEM_KIND_CRYSTAL: sprintf(buf, "mf00_reg20_cat06.tpl"); break;
        case ITEM_KIND_COLLECT: sprintf(buf, "mf00_reg20_cat09.tpl"); break;
        case ITEM_KIND_MATERIAL: sprintf(buf, "mf00_reg20_cat10.tpl"); break;
        case ITEM_KIND_VALUABLE: sprintf(buf, "mf00_reg20_cat11.tpl"); break;
        case ITEM_KIND_ARTS: sprintf(buf, "mf00_reg20_cat08.tpl"); break;
        }
        tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, buf, nullptr));
        if (!tex) {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        }
    } else {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
    }
    if (tex) {
        char paneName[32];
        sprintf(paneName, "pic_cat%02d", idx + 1);
        PaneSetTexPaletteByName(mpLayout, paneName, tex);
    }
}

void CItemBoxGrid::SetCellMarkVis(bool val, u32 idx) {
    char buf[32];
    sprintf(buf, "pic_slct%02d", idx + 1);
    nw4r::lyt::Pane* sub = mpLayout->GetRootPane();
    nw4r::lyt::Pane* ret = sub->FindPaneByName(buf, 1);
    ret->SetVisible(val);
}

// Shows all tabs, the current one lit, and in the exchange the mark of the wanted item.
void CItemBoxGrid::RefreshCategoryTabs() {
    int count;
    bool isCurTab;
    for (u32 i = 0; i < 12; i++) {
        int tabNum = (u8)i + 1;
        char buf1[32];
        sprintf(buf1, "pic_tbbcon%02d", tabNum);
        char buf2[32];
        sprintf(buf2, "pic_tbbcof%02d", tabNum);
        isCurTab = false;
        bool isOtherTab = false;
        u8 cat = mTabCategories[(u8)i];
        if (cat != 0) {
            if ((u8)i == mTabIndex) {
                isCurTab = true;
                isOtherTab = false;
            } else {
                isCurTab = false;
                isOtherTab = true;
            }
            if ((u32)(cat - ITEM_KIND_HEAD) <= ITEM_KIND_LEGG - ITEM_KIND_HEAD || (s32)cat == ITEM_KIND_WEAPON || (s32)cat == ITEM_KIND_MATERIAL) {
                PaneMatSetTevColorsByName(mpLayout, buf1, &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
                PaneMatSetTevColorsByName(mpLayout, buf2, &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            } else {
                PaneMatSetTevColorsByName(mpLayout, buf1, &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
                PaneMatSetTevColorsByName(mpLayout, buf2, &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            }
        }
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane();
        nw4r::lyt::Pane* currentTab = pane->FindPaneByName(buf1, 1);
        currentTab->SetVisible(isCurTab);
        pane = mpLayout->GetRootPane();
        nw4r::lyt::Pane* otherTab = pane->FindPaneByName(buf2, 1);
        otherTab->SetVisible(isOtherTab);
        SetTabHeader(cat, (u8)i);
    }
    MoveTabPage(0);
    if (mMode == ITEM_GRID_EXCHANGE) {
        CItemBoxGridFull* grid = &mGrid;
        mNothingToExchange = false;
        grid->PopulateGridEntries(mTabCategories[0], 0, mExchangeItemId, mNpcId);
        count = grid->mCount;
        grid->PopulateGridEntries(mTabCategories[1], 0, mExchangeItemId, mNpcId);
        int count2 = grid->mCount;
        if (count == 0 && count2 == 0) {
            mNothingToExchange = true;
        }
    }
    RebuildGridCat();
}

void CItemBoxGrid::RebuildGridCat() {
    CItemBoxGridFull* sub = &mGrid;
    sub->PopulateGridEntries(mTabCategories[mTabIndex], 0, mExchangeItemId, mNpcId);
    if (mMode == ITEM_GRID_GAME_CLEAR) {
        sub->CompactGridEntries();
    }
    setLayoutTextBoxNumber(mpLayout,
                  "txt_pg01",
                  (u8)sub->CalcPageCount());
    RebuildGridUI();
    RefreshSelectedCellText();
    RefreshSortMenu();
    if (mInfo.GetState() != 0) {
        mInfo.HidePanes(mTabCategories[mTabIndex]);
    }
}

// Shows the rows of the current page and fills its 30 cells.
void CItemBoxGrid::RebuildGridUI() {
    CItemBoxGridFull* sub = &mGrid;
    u8 rows = sub->CalcPageCount();
    if (rows > 1) {
        mpLayout->GetRootPane()->FindPaneByName("nul_pg", true)->SetVisible(true);
        for (u8 i = 0; i < 10; i++) {
            char buf[0x20];
            sprintf(buf, "pic_pghole%02d", i + 1);
            mpLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(i < rows);
        }
        setLayoutTextBoxNumber(mpLayout, "txt_pg00", (u8)(sub->mPageIndex + 1));
        nw4r::lyt::Pane* pagePane = mpLayout->GetRootPane()->FindPaneByName("pic_pghole_on", true);
        nw4r::math::VEC3 pos = mPageHoleBasePos;
        u8 page = sub->mPageIndex + 1;
        u8 unused = 10 - rows;
        pos.x += 16.0f * unused + 16.0f * (page - 1);
        pagePane->SetTranslate(pos);
    } else {
        mpLayout->GetRootPane()->FindPaneByName("nul_pg", true)->SetVisible(false);
    }
    for (u8 i = 0; i < 3; i++) {
        char buf[0x20];
        sprintf(buf, "pic_hole%02d", i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible(i < sub->GetPageRows());
        }
    }
    for (u8 i = 0; i < 0x1e; i++) {
        u16 kind = sub->GetCellKind(i);
        CItemData* obj = sub->GetCellItemPtr(i);
        ShowCellIcon(kind, obj, i, sub->GetCellOverLimit(i));
        ShowCellBadge(kind, obj, i);
        SetCellCaption(sub->CheckCellState(i), obj, i);
        ShowCellCount(sub->GetCellEquipped(i), sub->GetCellQuest(i), sub->GetCellVision(i), i);
        SetCellMarkVis(sub->IsCellMarked(i), i);
    }
}

// Shows name, description and price of the selected cell. -1 stands for the tabs, -2 for the button below the grid.
void CItemBoxGrid::RefreshSelectedCellText() {
    s8 idx = mCursorCol + mCursorRow * 10;
    CItemBoxGridFull* sub = &mGrid;
    if (mCursorRow == -1) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", GetCatLabelMsg(), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", "", nullptr);
    } else if (mCursorRow == -2) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", "", nullptr);
    } else {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", sub->FormatCellName((u16)idx), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", sub->FormatCellItemName(idx), mTagProcessor);
    }
    u32 qty;
    if (mMode == ITEM_GRID_EXCHANGE) {
        CItemData* obj = sub->GetCellItemPtr(idx);
        u16 kind = sub->GetCellKind(idx);
        sub->CheckCellState(idx);  // the original drops the result
        qty = mCursorRow <= -1 ? 0 : sub->GetScaledItemValue(kind, obj, mNpcId);
    } else {
        qty = mCursorRow <= -1 ? 0 : sub->GetCellSellPrice(idx);
    }
    char buf[0x20];
    sprintf(buf, "%d%s", qty, BdatTouchStringCell("MNU_item", "name", 3));
    LayoutSetTextBoxText(mpLayout, "txt_buyvalue02", buf, nullptr);
    if (mInfo.GetState()) {
        mInfo.SetItem(mCursorRow <= -1 ? 0 : sub->GetCellKind(idx),
                      mCursorRow <= -1 ? nullptr : sub->GetCellItemPtr(idx), 1);
        mInfo.SetNamedText(1, mCursorRow <= -1 ? nullptr : sub->FormatCellName((u16)idx));
        mInfo.SetCounts(sub->CountMarkedCells(), sub->GetCategoryCap());
    }
}

// Goes to the next or the previous tab and colours the cells for its category.
void CItemBoxGrid::MoveTabPage(int val) {
    s8 buf[2];
    buf[0] = mTabIndex;
    buf[1] = val != 0 ? mTabIndex + 1 : mTabIndex - 1;
    if (buf[1] < 0) {
        buf[1] = mTabCount - 1;
    } else if (buf[1] >= mTabCount) {
        buf[1] = 0;
    }
    for (u32 i = 0; i < 2; i++) {
        char pane1[32];
        sprintf(pane1, "pic_tbbcon%02d", buf[(u8)i] + 1);
        char pane2[32];
        sprintf(pane2, "pic_tbbcof%02d", buf[(u8)i] + 1);
        bool isCurTab = false;
        s32 idx = buf[(u8)i];
        bool isOtherTab = false;
        if (mTabCategories[idx] != ITEM_KIND_NONE) {
            if (idx == mTabIndex) {
                isCurTab = true;
                isOtherTab = false;
            } else {
                isCurTab = false;
                isOtherTab = true;
            }
        }
        mpLayout->GetRootPane()->FindPaneByName(pane1, 1)->SetVisible(isCurTab);
        mpLayout->GetRootPane()->FindPaneByName(pane2, 1)->SetVisible(isOtherTab);
    }
    {
        u8 cat = mTabCategories[mTabIndex];
        if ((u32)(cat - ITEM_KIND_HEAD) <= ITEM_KIND_LEGG - ITEM_KIND_HEAD || (s32)cat == ITEM_KIND_WEAPON || (s32)cat == ITEM_KIND_MATERIAL) {
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco00", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco01", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco02", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco03", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco04", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco05", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco06", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco07", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco08", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole01", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole02", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole03", &itemBoxGrid_slotLabelDownBlack, &itemBoxGrid_slotLabelDownWhite);
        } else {
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco00", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco01", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco02", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco03", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco04", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco05", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco06", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco07", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco08", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole01", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole02", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole03", &itemBoxGrid_slotLabelUpBlack, &itemBoxGrid_slotLabelUpWhite);
        }
    }
}

// Puts the cursor on the selected answer, button, tab or cell.
void CItemBoxGrid::UpdateCursors() {
    if (mConfirmWin.isOpened()) {
        mCur18.setRootPaneTranslate(&CSysWin::getPaneScreenPos(&mConfirmWin, mSysWinChoice));
        return;
    }
    if (mCursorRow == -2) {
        nw4r::lyt::Pane* buttonPane = mpLayout->GetRootPane()->FindPaneByName("nul_button", 1);
        nw4r::math::VEC3 cursorPos = AccumPaneWorldPos(buttonPane);
        nw4r::lyt::Pane* proportionPane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
        cursorPos.x = cursorPos.x * proportionPane->GetScale().x;
        mCur16.setRootPaneTranslate(&cursorPos);
        mCur07.SetVisible(0);
        mCur16.SetVisible(1);
        return;
    }
    if (mCursorRow == -1) {
        char str[32];
        sprintf(str, "pic_cat%02d", mTabIndex + 1);
        nw4r::lyt::Pane* tabPane = mpLayout->GetRootPane()->FindPaneByName(str, 1);
        nw4r::math::VEC3 cursorPos = AccumPaneWorldPos(tabPane);
        nw4r::lyt::Pane* proportionPane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
        cursorPos.x = cursorPos.x * proportionPane->GetScale().x;
        mCur07.setRootPaneTranslate(&cursorPos);
        mCur07.SetVisible(1);
        mCur16.SetVisible(0);
        return;
    }
    {
        char str[32];
        sprintf(str, "pic_icon%02d", mCursorCol + mCursorRow * 10 + 1);
        nw4r::lyt::Pane* iconPane = mpLayout->GetRootPane()->FindPaneByName(str, 1);
        nw4r::math::VEC3 cursorPos = AccumPaneWorldPos(iconPane);
        nw4r::lyt::Pane* proportionPane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
        cursorPos.x = cursorPos.x * proportionPane->GetScale().x;
        mCur07.setRootPaneTranslate(&cursorPos);
        mCur07.SetVisible(1);
        mCur16.SetVisible(0);
    }
}

// Refresh the sort menu for the current category: pick the category's list
// of MNU_item sort-name rows (zero-terminated), show the active sort name in
// txt_soat01 and, once the sort menu is ready, rebuild its entries.
void CItemBoxGrid::RefreshSortMenu() {
    u8 cat = mTabCategories[mTabIndex];
    mSortMenu.CalcSelect(cat, &mSortCursor, &mSortTop);
    int sortNames[16];
    memset(sortNames, 0, sizeof(sortNames));
    switch (cat) {
    case ITEM_KIND_WEAPON:
        sortNames[0] = 68;
        sortNames[1] = 70;
        sortNames[2] = 85;
        sortNames[3] = 86;
        sortNames[4] = 71;
        sortNames[5] = 72;
        sortNames[6] = 69;
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        sortNames[0] = 68;
        sortNames[1] = 73;
        sortNames[2] = 74;
        sortNames[3] = 75;
        sortNames[4] = 76;
        sortNames[5] = 77;
        sortNames[6] = 84;
        sortNames[7] = 71;
        sortNames[8] = 79;
        sortNames[9] = 69;
        break;
    case ITEM_KIND_CRYSTAL:
        sortNames[0] = 68;
        sortNames[1] = 89;
        sortNames[2] = 88;
        sortNames[3] = 69;
        break;
    case ITEM_KIND_GEM:
        sortNames[0] = 68;
        sortNames[1] = 89;
        sortNames[2] = 90;
        sortNames[3] = 91;
        sortNames[4] = 92;
        sortNames[5] = 93;
        sortNames[6] = 94;
        sortNames[7] = 95;
        sortNames[8] = 96;
        sortNames[9] = 97;
        sortNames[10] = 98;
        sortNames[11] = 69;
        break;
    case ITEM_KIND_ARTS:
        sortNames[0] = 68;
        sortNames[1] = 82;
        sortNames[2] = 83;
        sortNames[3] = 69;
        break;
    case ITEM_KIND_COLLECT:
        sortNames[0] = 68;
        sortNames[1] = 106;
        sortNames[2] = 80;
        sortNames[3] = 81;
        sortNames[4] = 69;
        break;
    case ITEM_KIND_MATERIAL:
        sortNames[0] = 68;
        sortNames[1] = 80;
        sortNames[2] = 81;
        sortNames[3] = 69;
        break;
    case ITEM_KIND_VALUABLE:
        sortNames[0] = 68;
        break;
    }
    u16 sel = CItemBlock::getSortType(cat);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01",
                             BdatTouchStringCell("MNU_item", "name", sortNames[sel]), nullptr);
    if (mSortMenu.IsReady()) {
        mSortMenu.Clear();
        for (u8 i = 0; ; i++) {
            if (sortNames[i] <= 0) break;
            mSortMenu.Add(BdatTouchStringCell("MNU_item", "name", sortNames[i]));
        }
        mSortMenu.SetSelect(mSortCursor + mSortTop);
    }
}

// Takes an item from its owner before it is sold: a crystal out of the equipment it is set in, a weapon or armour
// from the party member that wears it, whose model then changes.
void CItemBoxGrid::UnequipPartyItem(int kind, int id) {
    for (u8 pass = 1; pass <= 8; pass++) {
        cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(pass);
        if ((u32)kind == ITEM_KIND_GEM) {
            int found = 0;
            u8 cats[6] = {ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
            for (u8 i = 0; i < 6; i++) {
                u8 cat = cats[i];
                u16 count = CItemBlock::countKindSlots(cat);
                for (u16 j = 0; j < count; j++) {
                    CItemData* item = CItemBlock::getKindItem(cat, j);
                    if (item && item->mBits) {
                        CItemImpl* inst = item->getImpl();
                        u8 num = (u8)inst->getSlotNum(item);
                        for (u8 k = 0; k < num; k++) {
                            int sv = (s16)item->getImpl()->getSlotGemId(
                                item, k);
                            if (sv == -1) continue;
                            if (sv != id) continue;
                            item->getImpl()->setSlotGemId(
                                item, k, -1);
                            found = 1;
                            break;
                        }
                    }
                    if (found) break;
                }
                if (found) break;
            }
            if (found) return;
        } else {
            switch (kind) {
            case ITEM_KIND_WEAPON: {
                int v = obj->equip.items[5];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot5(-1);
                break;
            }
            case ITEM_KIND_HEAD: {
                int v = obj->equip.items[0];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot0(-1);
                break;
            }
            case ITEM_KIND_BODY: {
                int v = obj->equip.items[1];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot1(-1);
                break;
            }
            case ITEM_KIND_ARM: {
                int v = obj->equip.items[2];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot2(-1);
                break;
            }
            case ITEM_KIND_WAIST: {
                int v = obj->equip.items[3];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot3(-1);
                break;
            }
            case ITEM_KIND_LEGG: {
                int v = obj->equip.items[4];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot4(-1);
                break;
            }
            }
            obj->syncParamFromActor();
            // Update the model of the party member.
            u32 names[3] = {0x10, 0x100000, 0x200000};
            CfEnumListHolder holder;
            for (u8 i = 0; i < 3; i++) {
                holder.get()->startEnumObjects(names[i], 0);
                cf::CfObjEnumList* list = holder.get();
                if (list->mObjList.mCount >= 1) {
                    list = holder.get();
                    cf::CfObjEnumList::sObjInfo* slot = list->getEntryAt(0);
                    if (slot->object) {
                        cf::CfObjectPc* mv = getCfObjectPc(slot->object);
                        if ((u8)pass == mv->mDataIndex) {
                            mv->setupFrame(0);
                            break;
                        }
                    }
                }
            }
            return;
        }
    }
}

// Sets how many of an item there are; below 1 it goes.
void CItemBoxGrid::DispatchItemEvt(CItemData* item, int count) {
    if (!item) return;
    if (count < 1) {
        item->getImpl()->clear(item);
    } else {
        item->initFromFamily(item->mBits >> 20, count);
    }
}

// Name of the category of the current tab.
char* CItemBoxGrid::GetCatLabelMsg() {
    u8 cat = mTabCategories[mTabIndex];
    u32 result = 0;
    switch (cat) {
        case ITEM_KIND_WEAPON:  result = 0x33; break;
        case ITEM_KIND_GEM:  result = 0x3C; break;
        case ITEM_KIND_HEAD:  result = 0x34; break;
        case ITEM_KIND_BODY:  result = 0x35; break;
        case ITEM_KIND_ARM:  result = 0x36; break;
        case ITEM_KIND_WAIST:  result = 0x37; break;
        case ITEM_KIND_LEGG:  result = 0x38; break;
        case ITEM_KIND_CRYSTAL:  result = 0x3D; break;
        case ITEM_KIND_COLLECT: result = 0x3E; break;
        case ITEM_KIND_MATERIAL: result = 0x39; break;
        case ITEM_KIND_VALUABLE: result = 0x3B; break;
        case ITEM_KIND_ARTS: result = 0x3A; break;
    }
    if (result) {
        return BdatTouchStringCell("MNU_item", "name", result);
    }
    return nullptr;
}

// Whether an arts book still teaches something: the art itself (memory type 1), or its higher level limits.
bool CItemBoxGrid::IsItemTeachable(u16 kind) {
    BdatHeader* bdat = ::cf::CfBdat::spItmArtsListFileData;
    BdatGetItemType(kind);
    u16 shortKind = BdatGetItemId(kind);
    u8 flag = BdatGetU8Direct(bdat, "memory_type", shortKind);
    u8 charId = BdatGetU8Direct(bdat, "pc_type", shortKind);
    u8 unk = BdatGetU8Direct(bdat, "get_arts", shortKind);
    u8 v = BdatGetU8ByTableKey("pc_arts", "idx", unk);
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(charId);
    u8 row = (u8)lookup->getWeaponType();
    cf::CtrlObjectParamArtsState* entry = &lookup->artsTable.rows[row].arts[v];
    switch (flag) {
    case CItemBoxSelRec::BOOK_LEARN:
        if (entry->mLevel != 0) return false;
        break;
    case CItemBoxSelRec::BOOK_LEVEL_LIMIT:
        if ((entry->mFlags >> 7) & 1) return false;
        break;
    case CItemBoxSelRec::BOOK_LEVEL_LIMIT_HIGH:
        if ((entry->mFlags >> 6) & 1) return false;
        break;
    }
    return true;
}

// Four files: the main archive builds the windows, the icon archive and the two tables follow.
bool CItemBoxGrid::OnFileEvent(CEventFile* pEventFile) {
    if (mArcFile == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x28000, "CItemBoxGrid", 0);
        CLayoutRegionScope guard(&mMemRegion);
        u8* fileBuf = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileBuf, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf02_box01_box.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf02_box01_box_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc, "mf02_box01_box_in_info.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimSelect, mArcResAcc, "mf02_box01_box_slct.brlan");
        ApplyFontToTxtPanes(mpLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());
        nw4r::ut::PackedFont* battleFont01 = CUICfManager::getBattleFont01();
        setLayoutTextBoxFont(mpLayout, "txt_pg00", battleFont01);
        setLayoutTextBoxFont(mpLayout, "txt_pg01", battleFont01);
        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        for (u8 i = 1; i <= 0x1e; i++) {
            char nameBuf[0x20];
            sprintf(nameBuf, "txt_num%02d", i);
            setLayoutTextBoxFont(mpLayout, nameBuf, battleFont02);
        }
        setLayoutTextBoxFont(mpLayout, "txt_buyvalue02", battleFont02);
        mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
        mpLayout->SetAnimationEnable(mAnimSelect, 0);
        mpLayout->SetAnimationEnable(mAnimIn, 1);
        mpLayout->Animate(0);
        updatePartyList(0);
        nw4r::lyt::Pane* tpPane = mpLayout->GetRootPane()->FindPaneByName("txt_comment", 1);
        if (tpPane != nullptr) static_cast<nw4r::lyt::TextBox*>(tpPane)->SetTagProcessor(mTagProcessor);
        // Window title / caption strings.
        char* msgA = BdatTouchStringCell("MNU_item", "name", 5);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_buyvalue01", msgA, nullptr);
        char* msgB = BdatTouchStringCell("MNU_item", "name", 4);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soattit", msgB, nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", "", nullptr);
        // Mode-dependent help texture.
        const char* modeStr = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
        u16 msgKey = BdatGetU16ByTableKey("MNU_kyeassign", modeStr, 0x49);
        char* tplName = MakeTplNameSysFile(msgKey);
        nw4r::lyt::ArcResourceAccessor* sysWin = CUICfManager::getArcResourceAccessor();
        TPLPalette* texRes = static_cast<TPLPalette*>(sysWin->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, tplName, nullptr));
        if (texRes != nullptr) {
            PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", texRes);
            u16 width = texRes->descriptorArray->textureHeader->width;
            u16 height = texRes->descriptorArray->textureHeader->height;
            nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("pic_soatbtn", 1);
            if (pane2 != nullptr) pane2->SetSize(nw4r::lyt::Size(width, height));
        }
        // Hide the icons that do not apply to this box mode.
        if (mMode != ITEM_GRID_SELL) {
            nw4r::lyt::Pane* iconPane = mpLayout->GetRootPane()->FindPaneByName("txt_buyvalue01", 1);
            iconPane->SetVisible(false);
            if (mMode != ITEM_GRID_EXCHANGE) {
                nw4r::lyt::Pane* iconPane2 = mpLayout->GetRootPane()->FindPaneByName("txt_buyvalue02", 1);
                iconPane2->SetVisible(false);
            }
        }
        // Snapshot the cursor pane's initial translation.
        nw4r::lyt::Pane* posPane = mpLayout->GetRootPane()->FindPaneByName("pic_pghole10", 1);
        mPageHoleBasePos = posPane->GetTranslate();
        // Snapshot both cursor colour states into the global colour tables.
        itemBoxGrid_slotLabelNeutralBlack = PaneMatGetS16QuadByName(mpLayout, "pic_tbbcof01", 0);
        itemBoxGrid_slotLabelNeutralWhite = PaneMatGetS16QuadByName(mpLayout, "pic_tbbcof01", 1);
        // Fan the two base colours' kind indices out over the eight table rows.
        itemBoxGrid_slotLabelUpBlack.a = itemBoxGrid_slotLabelNeutralBlack.a;
        itemBoxGrid_slotLabelUpWhite.a = itemBoxGrid_slotLabelNeutralWhite.a;
        itemBoxGrid_slotLabelDownBlack.a = itemBoxGrid_slotLabelNeutralBlack.a;
        itemBoxGrid_slotLabelDownWhite.a = itemBoxGrid_slotLabelNeutralWhite.a;
        itemBoxGrid_slotValueNeutralBlack.a = itemBoxGrid_slotLabelNeutralBlack.a;
        itemBoxGrid_slotValueNeutralWhite.a = itemBoxGrid_slotLabelNeutralWhite.a;
        itemBoxGrid_slotValueUpBlack.a = itemBoxGrid_slotLabelNeutralBlack.a;
        itemBoxGrid_slotValueUpWhite.a = itemBoxGrid_slotLabelNeutralWhite.a;
        mCur07 = CCur07(mArcResAcc);
        mCur07.initLayout();
        mCur09 = CCur09(mArcResAcc);
        mCur09.initLayout();
        // Cursor-09 move bounds.
        mCur09.SetTwoPanes(nw4r::math::VEC3(368.0f, -68.0f, 0.0f), nw4r::math::VEC3(-56.0f, -68.0f, 0.0f));
        mCur18 = CCur18(CUICfManager::getArcResourceAccessor());
        mCur18.initLayout();
        mCur16 = CCur16(mArcResAcc);
        mCur16.initLayout();
        mCur11 = CCur11(mArcResAcc);
        mCur11.initLayout();
        mPresentWin.init(mArcResAcc);
        mSubMenu.initLayout(mArcResAcc);
        // Group colour snapshot for the grid cells.
        nw4r::lyt::Pane* grpPane = mpLayout->GetRootPane()->FindPaneByName("txt_num01", 1);
        itemBoxGrid_shopLabelNeutralBlack = PaneMatGetS16Quad(grpPane, 0);
        itemBoxGrid_shopLabelNeutralWhite = PaneMatGetS16Quad(grpPane, 1);
        itemBoxGrid_shopLabelSelectedBlack.a = itemBoxGrid_shopLabelNeutralBlack.a;
        itemBoxGrid_shopLabelSelectedWhite.a = itemBoxGrid_shopLabelNeutralWhite.a;
        itemBoxGrid_shopValueSelectedBlack.a = itemBoxGrid_shopLabelNeutralBlack.a;
        itemBoxGrid_shopValueSelectedWhite.a = itemBoxGrid_shopLabelNeutralWhite.a;
        char* msgD = BdatTouchStringCell("MNU_item", "name", 7);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_button00", msgD, nullptr);
        if (mMode != ITEM_GRID_GAME_CLEAR) {
            nw4r::lyt::Pane* iconPane3 = mpLayout->GetRootPane()->FindPaneByName("nul_button", 1);
            iconPane3->SetVisible(false);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_button00", "", nullptr);
        }
        // In the exchange, colour the value when a party member has skill 0x8F or 0x93.
        if (mMode == ITEM_GRID_EXCHANGE) {
            cf::CActorParamStatusTable* chp;
            u8 cnt = getPartyCount();
            for (u8 j = 0; j < cnt; j++) {
                chp = &cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(j))->mStatusTable;
                if (chp->TestBit(0x8f) || chp->TestBit(0x93)) {
                    CColorS10 cA = PaneMatGetS16QuadByName(mpLayout, "txt_buyvalue02", 0);
                    CColorS10 cB = PaneMatGetS16QuadByName(mpLayout, "txt_buyvalue02", 1);
                    cA.r = 0;
                    cA.g = 0;
                    cA.b = 0;
                    cB.r = 70;
                    cB.g = 180;
                    cB.b = 255;
                    PaneMatSetTevColorsByName(mpLayout, "txt_buyvalue02", &cA, &cB);
                    break;
                }
            }
        }
        SetGridReady();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    // Icon archive.
    if (mIconFile == pEventFile->mFileHandle) {
        mIconMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100, "CItemBoxGridTex", 0);
        CLayoutRegionScope guard(&mIconMemRegion);
        u8* fileBuf = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mIconArcResAcc = CLibLayout::createArcResourceAccessor();
        mIconArcResAcc->Attach(fileBuf, "arc");
        SetGridReady();
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }
    // Menu tables.
    if (mItemBdatFile == pEventFile->mFileHandle) {
        u8* data = mItemBdatFile->getData();
        if (CBdat::getInstance()->getFP("MNU_item_mes_a") == nullptr)
            CBdat::setBdatEntry(2, data);
        itemBoxGrid_itemMesATable = CBdat::getFP("MNU_item_mes_a");
        itemBoxGrid_itemMesBTable = CBdat::getFP("MNU_item_mes_b");
        SetGridReady();
        mItemBdatFile = nullptr;
        return true;
    }
    if (mMesBdatFile == pEventFile->mFileHandle) {
        u8* data = mMesBdatFile->getData();
        mMesBdat = data;
        if (CBdat::getInstance()->getFP("MNU_skill") == nullptr)
            CBdat::setBdatEntry(5, mMesBdat);
        itemBoxGrid_skillTextTable = CBdat::getFP("MNU_skill");
        SetGridReady();
        mMesBdatFile = nullptr;
        return true;
    }
    return false;
}

