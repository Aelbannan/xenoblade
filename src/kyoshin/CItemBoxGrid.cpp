#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/Award.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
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
#include <types.h>
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceSC.hpp"

#include <stdio.h>
#include <string.h>
#include <nw4r/lyt.h>
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTagProcessorBase.hpp"
#include "kyoshin/CQuestData.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

// The slots of the equipment: SLOT_HEAD to SLOT_WEAPON.
typedef cf::CtrlObjectParamEquipStats EquipSlots;

// Black and white of the cells, labels and values of the item box. name-guess
CColorS10 itemBoxGrid_tabLayoutBlack(0);
CColorS10 itemBoxGrid_tabLayoutWhite(0);
CColorS10 itemBoxGrid_tabOtherBlack(0x79, 0x49, 0x07, 0x00);
CColorS10 itemBoxGrid_tabOtherWhite(0xED, 0xCD, 0x83, 0x00);
CColorS10 itemBoxGrid_tabEquipBlack(0x1A, 0x43, 0x53, 0x00);
CColorS10 itemBoxGrid_tabEquipWhite(0xC4, 0xE8, 0xEB, 0x00);
CColorS10 itemBoxGrid_tabColor2Black(0x74, 0x54, 0x1D, 0x00);
CColorS10 itemBoxGrid_tabColor2White(0xD5, 0xB9, 0x78, 0x00);
CColorS10 itemBoxGrid_tabColor3Black(0x3D, 0x68, 0x78, 0x00);
CColorS10 itemBoxGrid_tabColor3White(0xC4, 0xE8, 0xEB, 0x00);
CColorS10 itemBoxGrid_cellTextBlack(0);
CColorS10 itemBoxGrid_cellTextWhite(0);
CColorS10 itemBoxGrid_gemSlotMarkBlack(0x12, 0xA3, 0xE7, 0x00);
CColorS10 itemBoxGrid_gemSlotMarkWhite(0xFF, 0xFF, 0xFF, 0x00);
CColorS10 itemBoxGrid_fixedGemMarkBlack(0xB3, 0x09, 0xC0, 0x00);
CColorS10 itemBoxGrid_fixedGemMarkWhite(0xFF, 0xFF, 0xFF, 0x00);
BdatHeader* itemBoxGrid_itemMesATable; // name-guess
BdatHeader* itemBoxGrid_itemMesBTable; // name-guess
BdatHeader* itemBoxGrid_skillTextTable; // name-guess
CItemBoxGridFull* CItemBoxGridFull::spInstance;

CQuestItem::~CQuestItem() {}

// Collects the items that the open quests still need: the items (QUEST_GOAL_ITEM) of the current step.
void CQuestItem::Rebuild() {
    BdatHeader* table;
    u16 itemNo;
    mCount = 0;
    for (u32 cat = 1; cat < 0x1b; cat++) {
        u16 id = getFirstQuestId((u16)cat);
        if (id == 0) continue;
        u16 end = getFirstQuestId((u16)(cat + 1));
        for (; id < end; id++) {
            u8 state = getGameFlag(id + FLAG_QUEST);
            if (state >= QUEST_STATE_FINISHED_A || state == QUEST_STATE_NONE || state == QUEST_STATE_CLOSED) continue;
            table = gQuestBdatTables[getQuestMapId(id)];
            if (BdatGetU8Direct(table, "type_succ_B1", id)) {
                #define XB_PUSH(tblArg, key) \
                do { \
                    itemNo = BdatGetU16Direct((tblArg), key, id); \
                    if (itemNo) AddItem(itemNo); \
                } while (0)
                if (state == QUEST_STATE_ACCEPTED) {
                    // Both lookups are issued before either result is tested.
                    u8 typeA = BdatGetU8Direct(table, "type_succ_A1", id);
                    u8 typeB = BdatGetU8Direct(table, "type_succ_B1", id);
                    if (typeA == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A1");
                    if (typeB == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_B1");
                } else if (state == QUEST_STATE_A1_DONE) {
                    if (BdatGetU8Direct(table, "type_succ_A2", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A2");
                } else if (state == QUEST_STATE_A2_DONE) {
                    if (BdatGetU8Direct(table, "type_succ_A3", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A3");
                } else if (state == QUEST_STATE_A3_DONE) {
                    if (BdatGetU8Direct(table, "type_succ_A4", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A4");
                } else if (state == QUEST_STATE_B1_DONE) {
                    if (BdatGetU8Direct(table, "type_succ_B2", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_B2");
                } else if (state == QUEST_STATE_B2_DONE) {
                    if (BdatGetU8Direct(table, "type_succ_B3", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_B3");
                } else if (state == QUEST_STATE_B3_DONE) {
                    if (BdatGetU8Direct(table, "type_succ_B4", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_B4");
                }
            } else if (BdatGetU8Direct(table, "order_succ_A", id)) {
                if (state == QUEST_STATE_ACCEPTED) {
                    if (BdatGetU8Direct(table, "type_succ_A1", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A1");
                } else if (state == QUEST_STATE_A1_DONE) {
                    if (BdatGetU8Direct(table, "type_succ_A2", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A2");
                } else if (state == QUEST_STATE_A2_DONE) {
                    if (BdatGetU8Direct(table, "type_succ_A3", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A3");
                } else if (state == QUEST_STATE_A3_DONE) {
                    if (BdatGetU8Direct(table, "type_succ_A4", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A4");
                }
            } else {
                // The goals can be met in any order: the ones that are not met yet.
                CQuestData* quest = CQuestData::loadById(id);
                if (!quest->isGoalMet(0, 0)) {
                    if (BdatGetU8Direct(table, "type_succ_A1", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A1");
                }
                if (!quest->isGoalMet(0, 1)) {
                    if (BdatGetU8Direct(table, "type_succ_A2", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A2");
                }
                if (!quest->isGoalMet(0, 2)) {
                    if (BdatGetU8Direct(table, "type_succ_A3", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A3");
                }
                if (!quest->isGoalMet(0, 3)) {
                    if (BdatGetU8Direct(table, "type_succ_A4", id) == QUEST_GOAL_ITEM) XB_PUSH(table, "cnd_succ_A4");
                }
            }
        }
    }
}
void CQuestItem::AddItem(u16 id) {
    if (HasItem(id)) return;
    u32 type = BdatGetItemType(id);
    if (type == ITEM_KIND_VALUABLE) return;
    mIds[mCount++] = (u16)id;
}

// Whether the list holds the item.
bool CQuestItem::HasItem(u16 id) {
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
            u8 state = getGameFlag(quest + FLAG_QUEST);
            if (state >= QUEST_STATE_FINISHED_A) continue;
            if (state > BdatGetU8Direct(bdat, "questval", i)) continue;
        } else {
            u8 col6 = BdatGetU8Direct(bdat, "col6ID", i);
            if (col6) {
                u8 need = BdatGetU8Direct(bdat, "col6val", i);
                if (need <= getGameFlag(col6 + FLAG_COL6_POINTS)) continue;
            }
        }

        u16 item = BdatGetU16Direct(bdat, "itemID", i);
        if (item) {
            AddItem(item);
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
        u8 pcId = BdatGetU8Direct(bdat, "pc_type", i);
        u8 arts = BdatGetU8Direct(bdat, "get_arts", i);
        u8 artsIndex = BdatGetU8ByTableKey("pc_arts", "idx", arts);
        // Learn state of the art in the character's current arts row.
        cf::CtrlObjectParamEntry* charData = cf::CtrlObjectParamWork::getCharEntry(pcId);
        cf::CtrlObjectParamArtsState* artState =
            &charData->artsTable.rows[(u8)charData->getWeaponType()].arts[artsIndex];
        switch (memoryType) {
        case CItemBoxArtsBookRec::BOOK_LEARN:
            if (artState->mLevel != 0) {
                AddItem(i);
            }
            break;
        case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT:
            if ((artState->mFlags >> 7) & 1) {
                AddItem(i);
            }
            break;
        case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH:
            if ((artState->mFlags >> 6) & 1) {
                AddItem(i);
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

// Lists the items of a kind: with pcId those that the character can equip, with wantedItemNo those worth at least as
// much as that item.
void CItemBoxGridFull::PopulateGridEntries(u8 cat, int pcId, u16 wantedItemNo, int npcId) {
    mCount = 0;
    // Refill the three lists.
    mVisionItems.Rebuild();
    mQuestItems.Rebuild();
    mUsedBooks.Rebuild();
    // Empties all cells.
    for (u16 j = 0; j < 0x400; j++) {
        entries[j] = CItemBoxGridEntry(-1, 0, 0, 0, 0, 0, 0, 0);
        mPageRows[j] = 3;
    }
    GridFilter24 pieceKinds;
    char nameBuf[32];
    int total = CItemBlock::countPlaces(cat);
    u16 id = 0;
    GridFilter24 allPieceKinds = {{ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG}};
    for (; id < total; id++) {
        CItemData* item = CItemBlock::getKindItem(cat, id);
        if (item == nullptr || item->mBits == 0) continue;
        if (wantedItemNo) {
            u32 wantedValue = GetExchangeValue(wantedItemNo, nullptr, npcId);
            if (wantedValue > GetExchangeValue(item->mWord.mId, item, npcId)) continue;
        }
        CItemBoxGridEntry* entry = &entries[mCount++];
        entry->id = id;
        if (cat == ITEM_KIND_GEM) {
            // A gem: look for the equipment it is set in, and for a wearer.
            pieceKinds = allPieceKinds;
            for (u8 pieceIdx = 0; pieceIdx < 6; pieceIdx++) {
                u8 equipKind = pieceKinds.kinds[pieceIdx];
                u16 equipCount = CItemBlock::countPlaces(equipKind);
                for (u16 equipIndex = 0; equipIndex < equipCount; equipIndex++) {
                    CItemData* equip = CItemBlock::getKindItem(equipKind, equipIndex);
                    if (equip != nullptr && equip->mBits != 0) {
                        int numSlots = equip->getImpl()->getSlotNum(equip);
                        for (u8 slot = 0; slot < numSlots; slot++) {
                            s16 gemId = equip->getImpl()->getSlotGemId(equip, slot);
                            if (gemId != -1 && gemId == entry->id) {
                                entry->mEquipped = 2;
                                for (u8 partyIdx = 0; partyIdx < getPartyCount(); partyIdx++) {
                                    cf::CtrlObjectParamEntry* chara =
                                        cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(partyIdx));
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
            if (pcId) {
                BdatHeader* usersTable = nullptr;
                switch (cat) {
                    case ITEM_KIND_WEAPON: usersTable = ::cf::CfBdat::spItmWpnListFileData; break;
                    case ITEM_KIND_HEAD: usersTable = ::cf::CfBdat::spItmEquipListFileData; break;
                    case ITEM_KIND_BODY: usersTable = ::cf::CfBdat::spItmEquipListFileData; break;
                    case ITEM_KIND_ARM: usersTable = ::cf::CfBdat::spItmEquipListFileData; break;
                    case ITEM_KIND_WAIST: usersTable = ::cf::CfBdat::spItmEquipListFileData; break;
                    case ITEM_KIND_LEGG: usersTable = ::cf::CfBdat::spItmEquipListFileData; break;
                }
                if (cat == ITEM_KIND_WEAPON) {
                    sprintf(nameBuf, "equip_pc%d", pcId);
                } else {
                    sprintf(nameBuf, "pc%d", pcId);
                }
                if (BdatGetU8Direct(usersTable, nameBuf, BdatGetItemId(item->mWord.mId)) == 0) {
                    // The character cannot equip it: take the cell back.
                    entry->id = -1;
                    mCount--;
                    continue;
                }
            }
            for (u8 partyIdx = 0; partyIdx < getPartyCount(); partyIdx++) {
                u8 pc = getPartyPcId(partyIdx);
                cf::CtrlObjectParamEntry* chara = cf::CtrlObjectParamWork::getCharEntry(pc);
                s16 wornIndex = 0;
                switch (cat) {
                    case ITEM_KIND_WEAPON: wornIndex = chara->equip.items[EquipSlots::SLOT_WEAPON]; break;
                    case ITEM_KIND_HEAD: wornIndex = chara->equip.items[EquipSlots::SLOT_HEAD]; break;
                    case ITEM_KIND_BODY: wornIndex = chara->equip.items[EquipSlots::SLOT_BODY]; break;
                    case ITEM_KIND_ARM: wornIndex = chara->equip.items[EquipSlots::SLOT_ARM]; break;
                    case ITEM_KIND_WAIST: wornIndex = chara->equip.items[EquipSlots::SLOT_WAIST]; break;
                    case ITEM_KIND_LEGG: wornIndex = chara->equip.items[EquipSlots::SLOT_LEGG]; break;
                }
                if (wornIndex == entry->id) {
                    if (pc > 8) entry->mKeep = 1;
                    entry->mEquipped = 1;
                    entry->mMarked = true;
                    break;
                }
            }
        }
        if (cat != ITEM_KIND_GEM && cat != ITEM_KIND_CRYSTAL) {
            u16 itemNo = item->mWord.mId;
            if (!entry->mKeep) {
                entry->mKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep", itemNo) != 0;
            }
            entry->mVision = mVisionItems.HasItem(itemNo);
            entry->mQuest = mQuestItems.HasItem(itemNo);
            if (cat == ITEM_KIND_ARTS) {
                u16 bookId = BdatGetItemId(itemNo);
                entry->mBookUsed = mUsedBooks.HasItem(bookId);
            }
        }
    }
    // Page count = entries / 30 rounded up, at least one page.
    if (mCategory != cat) {
        mCategory = cat;
        float fdiv = (float)mCount / 30.0f;
        int pages = (int)fdiv;
        float frac = fdiv - (float)pages;
        if (0.0f != frac) pages++;
        mPageCount = pages;
        if (mPageCount == 0) mPageCount = 1;
        mPageIndex = 0;
    } else {
        float fdiv = (float)mCount / 30.0f;
        int pages = (int)fdiv;
        float frac = fdiv - (float)pages;
        if (0.0f != frac) pages++;
        mPageCount = pages;
        if (mPageCount == 0) mPageCount = 1;
        if (mPageIndex >= mPageCount) {
            mPageIndex = mPageCount - 1;
        }
    }
    // Equipment, gems and materials have a limited number of places: mark the last ones, which CItemBlock
    // holds for characters who are away, and set the visible rows of each page.
    if (cat == ITEM_KIND_WEAPON || cat == ITEM_KIND_GEM || cat == ITEM_KIND_HEAD ||
        cat == ITEM_KIND_BODY || cat == ITEM_KIND_ARM || cat == ITEM_KIND_WAIST || cat == ITEM_KIND_LEGG ||
        cat == ITEM_KIND_MATERIAL) {
        int slotCount = CItemBlock::countPlaces(cat);
        int heldNum = CItemBlock::countHeld(cat);
        for (int k = slotCount - 1; k >= slotCount - heldNum; k--) {
            entries[k].mIsHeld = 1;
        }
        int rowCount = (int)(0.1f * slotCount);
        for (u8 j = 0;; j++) {
            int rowsLeft = rowCount - (j + 1) * 3;
            if (rowsLeft < 0) {
                mPageRows[j] = rowsLeft + 3;
                break;
            }
        }
    }
    Sort();
}

// Pages for all places of the kind, at most 10.
u8 CItemBoxGridFull::CalcPageCount() {
    u32 places = CItemBlock::countPlaces(mCategory);
    float placesF = (float)(s32)places;
    if (placesF >= 200.0f) return 10;
    float pages = placesF / 30.0f;
    s32 count = (s32)pages;
    float frac = pages - (float)count;
    if (0.0f != frac) count++;
    return count;
}

void CItemBoxGridFull::NextPage() {
    mPageIndex++;
    if (mPageIndex >= mPageCount) {
        mPageIndex = 0;
    }
}

void CItemBoxGridFull::PrevPage() {
    mPageIndex--;
    if (mPageIndex < 0) {
        mPageIndex = mPageCount - 1;
    }
}

// Index of the item in the list of its kind; -1 for an empty cell.
s16 CItemBoxGridFull::GetCellItemId(u16 idx) {
    u16 offset = (u16)(mPageIndex * 30 + idx);
    if (offset < mCount) {
        CItemData* item = CItemBlock::getKindItem(mCategory, entries[offset].id);
        if (item && item->mBits) {
            return entries[offset].id;
        }
    }
    return -1;
}

// What the item brings when sold: a tenth of its price, half for arts books, the full price for materials, plus the
// bonus of SKILL_PRICE_UP of the party. 0 for an empty cell.
u32 CItemBoxGridFull::GetCellSellPrice(u16 idx) {
    u16 itemNo;
    cf::CActorParamSkillTable* skills;
    u16 offset = mPageIndex * 30 + idx;
    if (offset < mCount) {
        CItemData* item = CItemBlock::getKindItem(mCategory, entries[offset].id);
        if (item && item->mBits) {
            itemNo = item->mWord.mId;
            LookupItemTypeTable(itemNo);
            u16 type = BdatGetItemType(itemNo);
            BdatGetItemId(itemNo);
            u32 price = GetItemPrice(item);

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
                skills = &charData->mSkillTable;
                if (skills->TestBit(cf::SKILL_PRICE_UP)) {
                    rate += skills->SumValues(cf::SKILL_PRICE_UP);
                }
            }
            return RoundHalfAway0(0.01f * (float)(price * rate));
        }
    }
    return 0;
}

// What the item is worth in an exchange, with the bonus of SKILL_EXCHANGE_VALUE_UP if it is one of the party's. npcId
// is not used.
u32 CItemBoxGridFull::GetExchangeValue(u16 id, CItemData* item, int npcId) {
    CItemData* obj = item ? item : nullptr;
    u16 itemNo;
    if (item) {
        itemNo = obj->mWord.mId;
    } else {
        itemNo = id;
    }
    LookupItemTypeTable(itemNo);
    BdatGetItemType(itemNo);
    BdatGetItemId(itemNo);
    cf::CActorParamSkillTable* skills;
    u32 result = GetShopItemValue(itemNo, item);

    if (item) {
        u32 rate = 0x64;
        u8 partyCount = getPartyCount();
        for (u8 i = 0; i < partyCount; i++) {
            u8 member = getPartyPcId(i);
            cf::CtrlObjectParamEntry* charData = cf::CtrlObjectParamWork::getCharEntry(member);
            skills = &charData->mSkillTable;
            if (skills->TestBit(cf::SKILL_EXCHANGE_VALUE_UP)) {
                rate += skills->SumValues(cf::SKILL_EXCHANGE_VALUE_UP);
            }
        }
        result = (u32)RoundHalfAway0((float)(result * rate) * 0.01f);
    }

    return result;
}

// Number of the item (row of ITM_itemlist), 0 for an empty cell.
u16 CItemBoxGridFull::GetCellItemNo(u16 idx) {
    u16 offset = (u16)(mPageIndex * 30 + idx);
    if (offset < mCount) {
        s16 id = entries[offset].id;
        CItemData* item = CItemBlock::getKindItem(mCategory, id);
        if (item) {
            u32 bits = item->mBits;
            if (bits) return bits >> 20;
        }
    }
    return 0;
}

// The item, null for an empty cell.
CItemData* CItemBoxGridFull::GetCellItemPtr(u16 idx) {
    u16 offset = (u16)(mPageIndex * 30 + idx);
    if (offset < mCount) {
        s16 id = entries[offset].id;
        CItemData* item = CItemBlock::getKindItem(mCategory, id);
        if (item && item->mBits) {
            return item;
        }
    }
    return nullptr;
}

// What the cell shows: a count, -1 worn or set, -2 has gem slots, -3 one of its gems is fixed, 0 nothing.
s8 CItemBoxGridFull::GetCellMark(u16 idx) {
    u16 offset = (u16)(mPageIndex * 30 + idx);
    if (offset < mCount) {
        CItemBoxGridEntry* entry = &entries[offset];
        CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
        if (item && item->mBits) {
            switch (mCategory) {
            case ITEM_KIND_WEAPON:
            case ITEM_KIND_HEAD:
            case ITEM_KIND_BODY:
            case ITEM_KIND_ARM:
            case ITEM_KIND_WAIST:
            case ITEM_KIND_LEGG:
                {
                    u8 n = (u8)item->getImpl()->getSlotNum(item);
                    if (n != 0) {
                        for (u8 j = 0; j < n; j++) {
                            if ((s16)item->getImpl()->getSlotGemId(item, j) == -1) {
                                CItemRec* res =
                                    item->getImpl()->getSlotGem(item, j);
                                if (res && res->mSlot.mEnabled) return -3;
                            }
                        }
                        return -2;
                    }
                    return entry->mEquipped ? -1 : 0;
                }
            case ITEM_KIND_GEM:
                return entry->mEquipped ? -1 : 0;
            case ITEM_KIND_CRYSTAL:
                return 0;
            case ITEM_KIND_COLLECT:
            case ITEM_KIND_MATERIAL:
            case ITEM_KIND_VALUABLE:
            case ITEM_KIND_ARTS:
                return item->mNum;
            }
        }
    }
    return 0;
}

// mEquipped of the cell, 0 when it is empty.
u8 CItemBoxGridFull::GetCellEquipped(u16 idx) {
    u16 offset = (u16)(mPageIndex * 30 + idx);
    if (offset < mCount) {
        CItemBoxGridEntry* entry = &entries[offset];
        CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
        if (item && item->mBits) {
            return entry->mEquipped;
        }
    }
    return 0;
}

// mQuest of the cell, 0 when it is empty.
int CItemBoxGridFull::GetCellQuest(u16 idx) {
    u16 offset = (u16)(mPageIndex * 30 + idx);
    if (offset < mCount) {
        CItemBoxGridEntry* entry = &entries[offset];
        CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
        if (item && item->mBits) {
            return entry->mQuest;
        }
    }
    return 0;
}

// mVision of the cell, 0 when it is empty.
int CItemBoxGridFull::GetCellVision(u16 idx) {
    u16 offset = (u16)(mPageIndex * 30 + idx);
    if (offset < mCount) {
        CItemBoxGridEntry* entry = &entries[offset];
        CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
        if (item && item->mBits) {
            return entry->mVision;
        }
    }
    return 0;
}

// mKeep of the cell, 0 when it is empty.
int CItemBoxGridFull::GetCellKeep(u16 idx) {
    u16 offset = (u16)(mPageIndex * 30 + idx);
    if (offset < mCount) {
        CItemBoxGridEntry* entry = &entries[offset];
        CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
        if (item && item->mBits) {
            return entry->mKeep;
        }
    }
    return 0;
}

int CItemBoxGridFull::GetCellIsHeld(u16 idx) {
    s32 cellIndex = mPageIndex * 30 + idx;
    u32 offset = (u32)(u16)cellIndex;
    if (offset < 0x400) {
        return entries[offset].mIsHeld;
    }
    return 0;
}

bool CItemBoxGridFull::IsCellMarked(u16 idx) {
    s32 cellIndex = mPageIndex * 30 + idx;
    u32 offset = (u32)(u16)cellIndex;
    if (offset < 0x400) {
        return entries[offset].mMarked;
    }
    return false;
}

// Marks a cell or takes its mark off, up to the number GetCategoryCap() allows.
void CItemBoxGridFull::ToggleCellMark(u16 idx) {
    u16 offset = (u16)(mPageIndex * 30 + idx);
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
        return 30;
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

// Throws away every item that is not marked. The equipment that is worn was taken out of the cells before.
void CItemBoxGridFull::ClearUnmarkedItems() {
    for (u16 i = 0; i < mCount; i++) {
        CItemBoxGridEntry* entry = &entries[i];
        if (entry->mMarked) continue;
        CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
        if (!item || !item->mBits) continue;
        CItemImpl* inst = item->getImpl();
        inst->clear(item);
    }
}

// Name of the item, for gems with the rank behind it. Null for an empty cell.
char* CItemBoxGridFull::FormatCellName(u32 idx) {
    u16 offset = (u16)(mPageIndex * 30 + idx);
    if (offset < mCount) {
        s16 itemIdx = entries[offset].id;
        CItemData* item = CItemBlock::getKindItem(mCategory, itemIdx);
        if (item && item->mBits) {
            CItemImpl* inst = item->getImpl();
            const char* name = inst->getName(item);

            sprintf(mCellName, "%s", name);

            if (mCategory == ITEM_KIND_GEM) {
                CItemImpl* inst2 = item->getImpl();
                u32 rank = inst2->getRank(item);
                u8 rankLow = (u8)rank;
                char* rankName = BdatGetStrByTableKey("MNU_item", "name", (u32)(0x1e - (rankLow - 1)));
                sprintf(mCellName, "%s%s", mCellName, rankName);
            }

            return mCellName;
        }
    }
    return nullptr;
}

// Description of the item; for gems the skill text with its tags $1 and $2 filled in. Null for an empty cell.
char* CItemBoxGridFull::FormatCellComment(u16 idx) {
    u16 offset = (u16)(mPageIndex * 30 + idx);
    if (offset < mCount) {
        CItemData* item = CItemBlock::getKindItem(mCategory, entries[offset].id);
        if (item != nullptr && item->mBits != 0) {
            if (item->isDropCrystal()) {
                CItemImpl* inst = item->getImpl();
                u32 isCylinder = inst->isCylinder(item);
                const char* table = "MNU_item";
                const char* column = "name";
                int nameRow = 0x9d;
                if ((u16)isCylinder != 0) nameRow = 0x9e;
                char* comment = BdatGetStrByTableKey(table, column, nameRow);
                sprintf(mCellComment, "%s", comment);
            } else if (item->isMadeCrystal()) {
                char* comment = BdatGetStrByTableKey("MNU_item", "name", 0x9c);
                sprintf(mCellComment, "%s", comment);
            } else {
            u16 itemNo = item->mWord.mId;
            if (mCategory == ITEM_KIND_GEM) {
                BdatHeader* skills = ::cf::CfBdat::spBtlSkillListFileData;
                u16 skill = item->getImpl()->getSkillId(item);
                u8 rank = item->getImpl()->getRank(item);
                char valueText[0x20];
                sprintf(valueText, "%d", item->getImpl()->getSkillValue(item));
                u8 valueType = BdatGetU8Direct(skills, "rvs_type", (u16)skill);
                sprintf(mCellComment, "%s", BdatGetStrDirect(skills, "rvs_caption", (u16)skill));
                bool spaced = IsPercentSpacedLanguage();
                char* scan = mCellComment;
                while (*scan) {
                    if (*scan == '$') {
                        char coloredText[0x20];
                        memset(coloredText, 0, sizeof(coloredText));
                        switch (*++scan) {
                        case '1':
                            scan++;
                            switch (valueType) {
                                case CItemBoxGemRec::VALUE_NUMBER: sprintf(coloredText, "<col=red>%s<col=def2>", valueText); break;
                                case CItemBoxGemRec::VALUE_NUMBER_2: sprintf(coloredText, "<col=red>%s<col=def2>", valueText); break;
                                case CItemBoxGemRec::VALUE_PERCENT:
                                    if (spaced) sprintf(coloredText, "<col=red>%s %%<col=def2>", valueText);
                                    else sprintf(coloredText, "<col=red>%s%%<col=def2>", valueText);
                                    break;
                                case CItemBoxGemRec::VALUE_PERCENT_2:
                                    if (spaced) sprintf(coloredText, "<col=red>%s %%<col=def2>", valueText);
                                    else sprintf(coloredText, "<col=red>%s%%<col=def2>", valueText);
                                    break;
                            }
                            break;
                        case '2': {
                            // The rank's percent column.
                            scan++;
                            const char* columns[7] = { "", "percent_E", "percent_D", "percent_C",
                                                       "percent_B", "percent_A", "percent_S" };
                            u8 percent = BdatGetU8Direct(skills, columns[rank], (u16)skill);
                            if (spaced) sprintf(coloredText, "<col=red>%d %%<col=def2>", percent);
                            else sprintf(coloredText, "<col=red>%d%%<col=def2>", percent);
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
                if ((mCategory >= ITEM_KIND_HEAD && mCategory <= ITEM_KIND_CRYSTAL) ||
                    mCategory == ITEM_KIND_WEAPON) table = itemBoxGrid_itemMesATable;
                u16 mesRow = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "comment", itemNo);
                sprintf(mCellComment, "%s", BdatGetStrDirect(table, "comment", mesRow));
            }
            }
            return mCellComment;
        }
    }
    return nullptr;
}

// Sorts by the order of the kind, then by the order picked in the sort menu. The sorts keep equal cells in place,
// so the last one counts most.
void CItemBoxGridFull::Sort() {
    SortByKind(mCategory);
    u8 sortType = (u8)CItemBlock::getSortType(mCategory);
    switch (mCategory) {
    case ITEM_KIND_WEAPON:
        SortByAge();
        switch (sortType) {
        case WEAPON_SORT_DAMAGE:
            SortFixedGemFirst();
            SortBySlotNumDesc();
            SortByMaxDamage();
            SortByWeaponUser();
            break;
        case WEAPON_SORT_CRITICAL_RATE:
            SortFixedGemFirst();
            SortBySlotNumDesc();
            SortByMaxDamage();
            SortByAttLev();
            SortByWeaponUser();
            break;
        case WEAPON_SORT_GUARD_RATE:
            SortFixedGemFirst();
            SortBySlotNumDesc();
            SortByMaxDamage();
            SortByGrdRate();
            SortByWeaponUser();
            break;
        case WEAPON_SORT_FIXED_GEM_LAST:
            SortByMaxDamage();
            SortBySlotNumDesc();
            SortFixedGemLast();
            SortByWeaponUser();
            break;
        case WEAPON_SORT_FIXED_GEM_FIRST:
            SortByMaxDamage();
            SortBySlotNumDesc();
            SortFixedGemFirst();
            SortByWeaponUser();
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
        SortByAge();
        switch (sortType) {
        case ARMOUR_SORT_PHYSICAL_DEFENCE:
            GroupByArmType(ARM_TYPE_LIGHT);
            GroupByArmType(ARM_TYPE_MEDIUM);
            GroupByArmType(ARM_TYPE_HEAVY);
            SortFixedGemFirst();
            SortBySlotNumDesc();
            SortByArmPhy();
            break;
        case ARMOUR_SORT_ETHER_DEFENCE:
            GroupByArmType(ARM_TYPE_LIGHT);
            GroupByArmType(ARM_TYPE_MEDIUM);
            GroupByArmType(ARM_TYPE_HEAVY);
            SortFixedGemFirst();
            SortBySlotNumDesc();
            SortByArmEth();
            break;
        case ARMOUR_SORT_LIGHT_FIRST:
            SortFixedGemFirst();
            SortBySlotNumDesc();
            SortByArmPhy();
            GroupByArmType(ARM_TYPE_HEAVY);
            GroupByArmType(ARM_TYPE_MEDIUM);
            GroupByArmType(ARM_TYPE_LIGHT);
            break;
        case ARMOUR_SORT_MEDIUM_FIRST:
            SortFixedGemFirst();
            SortBySlotNumDesc();
            SortByArmPhy();
            GroupByArmType(ARM_TYPE_HEAVY);
            GroupByArmType(ARM_TYPE_LIGHT);
            GroupByArmType(ARM_TYPE_MEDIUM);
            break;
        case ARMOUR_SORT_HEAVY_FIRST:
            SortFixedGemFirst();
            SortBySlotNumDesc();
            SortByArmPhy();
            GroupByArmType(ARM_TYPE_MEDIUM);
            GroupByArmType(ARM_TYPE_LIGHT);
            GroupByArmType(ARM_TYPE_HEAVY);
            break;
        case ARMOUR_SORT_WEIGHT:
            GroupByArmType(ARM_TYPE_LIGHT);
            GroupByArmType(ARM_TYPE_MEDIUM);
            GroupByArmType(ARM_TYPE_HEAVY);
            SortByArmPhy();
            SortFixedGemFirst();
            SortBySlotNumDesc();
            SortByEvaRate();
            break;
        case ARMOUR_SORT_FIXED_GEM_LAST:
            GroupByArmType(ARM_TYPE_LIGHT);
            GroupByArmType(ARM_TYPE_MEDIUM);
            GroupByArmType(ARM_TYPE_HEAVY);
            SortByArmPhy();
            SortBySlotNumDesc();
            SortFixedGemLast();
            break;
        case ARMOUR_SORT_FIXED_GEM_FIRST:
            GroupByArmType(ARM_TYPE_LIGHT);
            GroupByArmType(ARM_TYPE_MEDIUM);
            GroupByArmType(ARM_TYPE_HEAVY);
            SortByArmPhy();
            SortBySlotNumDesc();
            SortFixedGemFirst();
            break;
        case ARMOUR_SORT_PRICE:
            SortByPriceDesc();
            break;
        }
        break;
    case ITEM_KIND_GEM:
        switch (sortType) {
        case ITEM_SORT_AGE:
            SortByAge();
            break;
        case GEM_SORT_RANK:
            SortBySkillValueDesc();
            SortByKind(mCategory);
            SortByRankDesc();
            break;
        case GEM_SORT_WEAPON_FIRST:
            SortByKind(mCategory);
            SortBySkillValueDesc();
            SortByRankDesc();
            GroupBySkillAttach(SKILL_FITS_ARMOUR);
            GroupBySkillAttach(SKILL_FITS_ALL);
            GroupBySkillAttach(SKILL_FITS_WEAPON);
            break;
        case GEM_SORT_ARMOUR_FIRST:
            SortByKind(mCategory);
            SortBySkillValueDesc();
            SortByRankDesc();
            GroupBySkillAttach(SKILL_FITS_WEAPON);
            GroupBySkillAttach(SKILL_FITS_ALL);
            GroupBySkillAttach(SKILL_FITS_ARMOUR);
            break;
        case GEM_SORT_BOTH_FIRST:
            SortByKind(mCategory);
            SortBySkillValueDesc();
            SortByRankDesc();
            GroupBySkillAttach(SKILL_FITS_ARMOUR);
            GroupBySkillAttach(SKILL_FITS_WEAPON);
            GroupBySkillAttach(SKILL_FITS_ALL);
            break;
        case GEM_SORT_SKILL_1:
            GroupBySkillAttach(SKILL_FITS_ARMOUR);
            GroupBySkillAttach(SKILL_FITS_WEAPON);
            GroupBySkillAttach(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortByKind(mCategory);
            GroupBySkillCategory(1);
            break;
        case GEM_SORT_SKILL_2:
            GroupBySkillAttach(SKILL_FITS_ARMOUR);
            GroupBySkillAttach(SKILL_FITS_WEAPON);
            GroupBySkillAttach(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortByKind(mCategory);
            GroupBySkillCategory(2);
            break;
        case GEM_SORT_SKILL_3:
            GroupBySkillAttach(SKILL_FITS_ARMOUR);
            GroupBySkillAttach(SKILL_FITS_WEAPON);
            GroupBySkillAttach(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortByKind(mCategory);
            GroupBySkillCategory(3);
            break;
        case GEM_SORT_SKILL_4:
            GroupBySkillAttach(SKILL_FITS_ARMOUR);
            GroupBySkillAttach(SKILL_FITS_WEAPON);
            GroupBySkillAttach(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortByKind(mCategory);
            GroupBySkillCategory(4);
            break;
        case GEM_SORT_SKILL_5:
            GroupBySkillAttach(SKILL_FITS_ARMOUR);
            GroupBySkillAttach(SKILL_FITS_WEAPON);
            GroupBySkillAttach(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortByKind(mCategory);
            GroupBySkillCategory(5);
            break;
        case GEM_SORT_SKILL_6:
            GroupBySkillAttach(SKILL_FITS_ARMOUR);
            GroupBySkillAttach(SKILL_FITS_WEAPON);
            GroupBySkillAttach(SKILL_FITS_ALL);
            SortBySkillValueDesc();
            SortByRankDesc();
            SortByKind(mCategory);
            GroupBySkillCategory(6);
            break;
        case GEM_SORT_PRICE:
            SortByPriceDesc();
            break;
        }
        break;
    case ITEM_KIND_CRYSTAL:
        switch (sortType) {
        case ITEM_SORT_AGE:
            SortByAge();
            break;
        case CRYSTAL_SORT_RANK:
            SortByRankDesc();
            break;
        case CRYSTAL_SORT_SKILL:
            SortByRankDesc();
            SortByKind(mCategory);
            break;
        case CRYSTAL_SORT_PRICE:
            SortByAge();
            SortByPriceDesc();
            break;
        }
        break;
    case ITEM_KIND_COLLECT:
        SortByAge();
        switch (sortType) {
        case COLLECT_SORT_TYPE:
            SortByCollectType();
            break;
        case COLLECT_SORT_NUMBER:
            SortByNumber();
            break;
        case COLLECT_SORT_NEEDED:
            SortByNeeded();
            break;
        case COLLECT_SORT_PRICE:
            SortByPriceDesc();
            break;
        }
        break;
    case ITEM_KIND_MATERIAL:
        SortByAge();
        switch (sortType) {
        case MATERIAL_SORT_NUMBER:
            SortByNumber();
            break;
        case MATERIAL_SORT_NEEDED:
            SortByNeeded();
            break;
        case MATERIAL_SORT_PRICE:
            SortByPriceDesc();
            break;
        }
        break;
    case ITEM_KIND_VALUABLE:
        if (sortType == ITEM_SORT_AGE) {
            SortByAge();
        }
        break;
    case ITEM_KIND_ARTS:
        switch (sortType) {
        case ITEM_SORT_AGE:
            SortByAge();
            break;
        case ARTS_SORT_LEARNABLE_FIRST:
            GroupByMemoryType(CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH);
            GroupByMemoryType(CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT);
            GroupByMemoryType(CItemBoxArtsBookRec::BOOK_LEARN);
            SortByPcType();
            SortLearnableFirst();
            break;
        case ARTS_SORT_LEARNABLE_LAST:
            GroupByMemoryType(CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH);
            GroupByMemoryType(CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT);
            GroupByMemoryType(CItemBoxArtsBookRec::BOOK_LEARN);
            SortByPcType();
            SortLearnableLast();
            break;
        case ARTS_SORT_PRICE:
            SortByAge();
            SortByPriceDesc();
            break;
        }
        break;
    }
}

// Takes the marked cells out, closes the gaps and counts the pages again. Right after filling only the worn equipment is
// marked.
void CItemBoxGridFull::RemoveMarkedCells() {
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
        float fdiv = (float)mCount / 30.0f;
        int pages = (int)fdiv;
        float frac = fdiv - (float)pages;
        if (0.0f != frac) pages++;
        mPageCount = (u8)pages;
        if (!(u8)pages) mPageCount = 1;
        mPageIndex = 0;
    }
}

// name-guess: price factor of the rank of a gem or a crystal.
inline float getRankPriceRate(u8 rank) {
    float rates[7] = {0.0f, 1.0f, 1.2f, 1.5f, 1.8f, 2.0f, 2.5f};
    return rates[rank];
}

// Price of an item: gems by skill and rank, crystals by a quarter of each of their four skills, weapons and armour with
// a fifth more for every gem slot.
u32 CItemBoxGridFull::GetItemPrice(CItemData* item) {
    u16 itemNo = item->getId();
    u16 kind = item->getKind();
    u16 row = BdatGetItemId(itemNo);
    u32 result = 0;

    if (kind == ITEM_KIND_GEM) {
        row = item->getSkillId();
        u8 rank = item->getRank();
        u32 price = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "money", row);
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
        // Round down to a multiple of ten.
        result *= 0.1f;
        result *= 10;
    } else if (ITEM_KIND_WEAPON <= kind && kind <= ITEM_KIND_LEGG) {
        result = BdatGetU16Direct(LookupItemTypeTable(itemNo), "money", row);
        u8 count = item->getImpl()->getSlotNum(item);
        float scale = 1.0f;
        while (count-- != 0) scale += 0.2f;
        result *= scale;
    } else {
        result = BdatGetU16Direct(LookupItemTypeTable(itemNo), "money", row);
    }
    return result * 10;
}

// The same price for the exchange, where the item can be given by its number alone. Crystals are worth 0.
s32 CItemBoxGridFull::GetShopItemValue(u16 id, CItemData* item) {
    CItemData* obj = item ? item : nullptr;
    u16 itemNo;
    u32 rank;
    u32 result = 0;
    if (item) itemNo = obj->mWord.mId;
    else itemNo = id;
    u16 kind;
    if (item) kind = obj->mWord.mKind;
    else kind = BdatGetItemType(itemNo);
    u16 row = BdatGetItemId(itemNo);
    if (kind == ITEM_KIND_GEM) {
        if (item) row = obj->getSkillId();
        if (item) rank = obj->getRank();
        else rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", (u16)itemNo);
        u32 price = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "money", row);
        float rate = getRankPriceRate(rank);
        result = price * rate;
    } else if (kind == ITEM_KIND_CRYSTAL) {
    } else if (ITEM_KIND_WEAPON <= kind && kind <= ITEM_KIND_LEGG) {
        BdatHeader* table = LookupItemTypeTable((u16)itemNo);
        result = BdatGetU16Direct(table, "money", row);
        u8 count = item ? obj->getImpl()->getSlotNum(obj)
                        : BdatGetU8Direct(table, "jwl_slot", row);
        float scale = 1.0f;
        while (count-- != 0) scale += 0.2f;
        result *= scale;
    } else {
        result = BdatGetU16Direct(LookupItemTypeTable((u16)itemNo), "money", row);
    }
    return result * 10;
}

// Order of a kind of items: gems by skill, crystals by element with those from enemies last, all others by their row in
// the table of the kind.
void CItemBoxGridFull::SortByKind(u32 kind) {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            u16 nextItemNo;
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            if (kind == ITEM_KIND_GEM) {
                u16 nextOrder = nextItem->getImpl()->getSkillId(nextItem);
                u16 order = item->getImpl()->getSkillId(item);
                if ((u16)order > (u16)nextOrder) {
                    CItemBoxGridEntry::Swap(*entry, *nextEntry);
                    swapped = 1;
                }
            } else if (kind == ITEM_KIND_CRYSTAL) {
                u32 isDrop = item->isDropCrystal();
                u32 isNextDrop = nextItem->isDropCrystal();
                if ((u16)item->getImpl()->isCylinder(item) != 0) isDrop = 0;
                if ((u16)nextItem->getImpl()->isCylinder(nextItem) != 0) isNextDrop = 0;
                if (isDrop != 0 || isNextDrop != 0) {
                    if (isDrop > isNextDrop) {
                        CItemBoxGridEntry::Swap(*entry, *nextEntry);
                        swapped = 1;
                    }
                } else {
                    // Neither is one: by element.
                    if ((u32)(item->mAttrBits >> 2 & 0x3f) > (u32)(nextItem->mAttrBits >> 2 & 0x3f)) {
                        CItemBoxGridEntry::Swap(*entry, *nextEntry);
                        swapped = 1;
                    }
                }
            } else {
                nextItemNo = nextItem->mWord.mId;
                int order = BdatGetItemId(item->mWord.mId);
                if (order > BdatGetItemId(nextItemNo)) {
                    CItemBoxGridEntry::Swap(*entry, *nextEntry);
                    swapped = 1;
                }
            }
        }
        if (!swapped) break;
    }
}

// Lowest mAge first.
void CItemBoxGridFull::SortByAge() {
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
            u32 nextPrice = GetItemPrice(nextItem);
            u32 price = GetItemPrice(item);
            if (price >= nextPrice) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Lowest type first.
void CItemBoxGridFull::SortByCollectType() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 row = BdatGetItemId(item->mWord.mId);
            u16 nextRow = BdatGetItemId(nextItem->mWord.mId);
            u8 type = BdatGetU8Direct(::cf::CfBdat::spItmCollectListFileData, "type", row & 0xFFFF);
            u8 nextType = BdatGetU8Direct(::cf::CfBdat::spItmCollectListFileData, "type", nextRow & 0xFFFF);
            if ((u32)type <= (u32)nextType) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// The items the party has most of first.
void CItemBoxGridFull::SortByNumber() {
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

// Items for a quest first, then those for a vision.
void CItemBoxGridFull::SortByNeeded() {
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

// Arts books that still teach something first.
void CItemBoxGridFull::SortLearnableFirst() {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            u16 jj = (u16)j;
            CItemBoxGridEntry* entry = &entries[jj];
            CItemBoxGridEntry* nextEntry = &entries[jj + 1];
            if (entry->mBookUsed > nextEntry->mBookUsed) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Arts books that still teach something last.
void CItemBoxGridFull::SortLearnableLast() {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            u16 jj = (u16)j;
            CItemBoxGridEntry* entry = &entries[jj];
            CItemBoxGridEntry* nextEntry = &entries[jj + 1];
            if (entry->mBookUsed < nextEntry->mBookUsed) {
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

// Gems whose skill has this category first.
void CItemBoxGridFull::GroupBySkillCategory(u32 target) {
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

// Gems that fit this kind of equipment first.
void CItemBoxGridFull::GroupBySkillAttach(u32 target) {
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
void CItemBoxGridFull::SortByMaxDamage() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            float value = GetMaxDamage(item);
            float nextValue = GetMaxDamage(nextItem);
            if (value < nextValue) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Most gem slots first.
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

// Equipment with a fixed gem first.
void CItemBoxGridFull::SortFixedGemFirst() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            bool fixed = HasFixedGem(item);
            bool nextFixed = HasFixedGem(nextItem);
            if (fixed >= nextFixed) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Equipment with a fixed gem last.
void CItemBoxGridFull::SortFixedGemLast() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            bool fixed = HasFixedGem(item);
            bool nextFixed = HasFixedGem(nextItem);
            if (fixed <= nextFixed) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// By the character that can use the weapon.
void CItemBoxGridFull::SortByWeaponUser() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u8 user = FindWeaponUser(item);
            u8 nextUser = FindWeaponUser(nextItem);
            if (user > nextUser) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Highest "att_lev" first.
void CItemBoxGridFull::SortByAttLev() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            BdatHeader* weaponList = ::cf::CfBdat::spItmWpnListFileData;
            u8 level = BdatGetU8Direct(weaponList, "att_lev", BdatGetItemId(item->mWord.mId));
            weaponList = ::cf::CfBdat::spItmWpnListFileData;
            u8 nextLevel = BdatGetU8Direct(weaponList, "att_lev", BdatGetItemId(nextItem->mWord.mId));
            if (level < nextLevel) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest "grd_rate" first.
void CItemBoxGridFull::SortByGrdRate() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            BdatHeader* weaponList = ::cf::CfBdat::spItmWpnListFileData;
            u8 rate = BdatGetU8Direct(weaponList, "grd_rate", BdatGetItemId(item->mWord.mId));
            weaponList = ::cf::CfBdat::spItmWpnListFileData;
            u8 nextRate = BdatGetU8Direct(weaponList, "grd_rate", BdatGetItemId(nextItem->mWord.mId));
            if (rate < nextRate) {
                CItemBoxGridEntry::Swap(*entry, *nextEntry);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Highest physical defence first.
void CItemBoxGridFull::SortByArmPhy() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 itemId = BdatGetItemId(item->mWord.mId);
            u16 nextItemId = BdatGetItemId(nextItem->mWord.mId);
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
void CItemBoxGridFull::SortByArmEth() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 itemId = BdatGetItemId(item->mWord.mId);
            u16 nextItemId = BdatGetItemId(nextItem->mWord.mId);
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
void CItemBoxGridFull::GroupByArmType(u32 target) {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        u32 swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (s32)(u16)i; j++) {
            CItemBoxGridEntry* entry = &entries[(u16)j];
            CItemBoxGridEntry* nextEntry = &entries[(u16)j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 itemId = BdatGetItemId(item->mWord.mId);
            u16 nextItemId = BdatGetItemId(nextItem->mWord.mId);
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

// Lightest first: "eva_rate" is what the armour takes off the agility.
void CItemBoxGridFull::SortByEvaRate() {
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* entry = &entries[j];
            CItemBoxGridEntry* nextEntry = &entries[j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            u16 itemId = BdatGetItemId(item->mWord.mId);
            u16 nextItemId = BdatGetItemId(nextItem->mWord.mId);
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
void CItemBoxGridFull::SortByPcType() {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            BdatHeader* tbl;
            CItemBoxGridEntry* entry = &entries[(u16)j];
            CItemBoxGridEntry* nextEntry = &entries[(u16)j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            tbl = ::cf::CfBdat::spItmArtsListFileData;
            u8 pcType = BdatGetU8Direct(tbl, "pc_type", BdatGetItemId(item->mWord.mId));
            BdatHeader* nextTbl = ::cf::CfBdat::spItmArtsListFileData;
            u8 nextPcType = BdatGetU8Direct(nextTbl, "pc_type", BdatGetItemId(nextItem->mWord.mId));
            if (pcType <= nextPcType) continue;
            CItemBoxGridEntry::Swap(*entry, *nextEntry);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Arts books of this memory type first.
void CItemBoxGridFull::GroupByMemoryType(u32 target) {
    for (u32 i = 0; (u16)i < mCount - 1; i++) {
        int swapped = 0;
        for (u32 j = 0; (u16)j < mCount - 1 - (u16)i; j++) {
            CItemBoxGridEntry* entry = &entries[(u16)j];
            CItemBoxGridEntry* nextEntry = &entries[(u16)j + 1];
            CItemData* item = CItemBlock::getKindItem(mCategory, entry->id);
            CItemData* nextItem = CItemBlock::getKindItem(mCategory, nextEntry->id);
            BdatHeader* tbl = ::cf::CfBdat::spItmArtsListFileData;
            u8 memoryType = BdatGetU8Direct(tbl, "memory_type", BdatGetItemId(item->mWord.mId));
            BdatHeader* nextTbl = ::cf::CfBdat::spItmArtsListFileData;
            u8 nextMemoryType = BdatGetU8Direct(nextTbl, "memory_type", BdatGetItemId(nextItem->mWord.mId));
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

// Highest damage of the weapon. With WEAPON_GROWS it goes by the level of Shulk, up to 999.
float CItemBoxGridFull::GetMaxDamage(CItemData* item) {
    BdatHeader* weaponList = ::cf::CfBdat::spItmWpnListFileData;
    u16 row = BdatGetItemId(item->mWord.mId);
    u16 damage = BdatGetU16Direct(weaponList, "dmg_hi", row);
    if (BdatGetU8Direct(weaponList, "flag", row) & cf::CtrlObjectParamItemStats::WEAPON_GROWS) {
        int product = damage * (u16)cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK)->getTableLevel();
        damage = 1.5f * product;
        if (damage >= 999) damage = 999;
    }
    return damage;
}

// Whether the equipment came with a gem that cannot be taken out.
bool CItemBoxGridFull::HasFixedGem(CItemData* item) {
    CItemImpl* inst = item->getImpl();
    u16 count = (u16)inst->getSlotNum(item);
    for (u8 i = 0; i < count; i++) {
        CItemImpl* inst2 = item->getImpl();
        CItemRec* gem = inst2->getSlotGem(item, i);
        if (gem && gem->mSlot.mEnabled) return true;
    }
    return false;
}

// First character that can use the weapon, 0 for none.
u8 CItemBoxGridFull::FindWeaponUser(CItemData* item) {
    BdatHeader* weaponList = ::cf::CfBdat::spItmWpnListFileData;
    u16 row = BdatGetItemId(item->mWord.mId);
    for (u8 i = 1; i <= 10; i++) {
        char buf[40];
        sprintf(buf, "equip_pc%d", i);
        if (BdatGetU8Direct(weaponList, buf, (u16)row)) return i;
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

    int infoKind = CItemBoxInfo::KIND_BOX;
    if (mode == ITEM_GRID_SELL) infoKind = CItemBoxInfo::KIND_SELL;
    else if (mode == ITEM_GRID_EXCHANGE) infoKind = CItemBoxInfo::KIND_EXCHANGE;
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
    SetDefaultItemSort();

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
        mItemBdatFile = CDeviceFile::readFileToBuffer(KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_item.bin", this, 0, 0);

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
            FinishSubMenu();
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
            ShowConfirmCur();
            break;
        case ITEM_GRID_STATE_CONFIRM_CLOSING:
            FinishConfirm();
            break;
        case ITEM_GRID_STATE_MESSAGE_OPENING:
            if (mMessageWin.isIdle()) {
                mState = ITEM_GRID_STATE_MESSAGE;
            }
            break;
        case ITEM_GRID_STATE_MESSAGE_CLOSING:
            FinishMessage();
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

    u8 pageCount = mGrid.mPageCount;
    u8 pages = (pageCount != 0) ? pageCount : 1;
    if ((u32)pages > 1) {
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
    if (!mInfo.IsReady()) return false;
    if (!mNumSelect.IsLoaded()) return false;
    if (!mExchangeWin.isLoaded()) return false;
    if (!mConfirmWin.isReady()) return false;
    if (mMessageWin.isReady()) return mReady;
    return false;
}

bool CItemBoxGrid::IsIdle() { return mIdle; }

// Whether something lies over the box: a window, the gem slots or the sort menu.
bool CItemBoxGrid::IsCovered() {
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
bool CItemBoxGrid::IsWindowOpen() {
    if (mNumSelect.IsOpen()) return true;
    if (mSubMenu.isVisible()) return true;
    if (mExchangeWin.isOpen()) return true;
    if (mPresentWin.isActive()) return true;
    if (mConfirmWin.isOpened()) return true;
    return mMessageWin.isOpened();
}

// Opens the item box.
void CItemBoxGrid::Open() {
    if (mState) return;
    mState = ITEM_GRID_STATE_OPENING;
    mIdle = false;
    RefreshCategoryTabs();
    RefreshSortMenu();
    mInfo.Open();
    mInfo.ShowPanes(mTabCategories[mTabIndex]);
    u8 idx = mCursorCol + mCursorRow * 10;
    CItemBoxGridFull* grid = &mGrid;
    mInfo.SetItem(grid->GetCellItemNo(idx), grid->GetCellItemPtr(idx), 1);
    mInfo.SetNamedText(1, grid->FormatCellName(idx));
    mCur16.SetVisible(0);
    mConfirmed = false;
    if (mMode == ITEM_GRID_GAME_CLEAR) mInfo.ShowCounts(1);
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
void CItemBoxGrid::ClearTabs() {
    memset(mTabCategories, 0, 12);
    mTabCount = 0;
    mTabIndex = 0;
}

void CItemBoxGrid::AddTab(unsigned char kind) {
    unsigned char count = mTabCount;
    if (count >= 0xc) {
        return;
    }
    mTabCategories[count] = kind;
    mTabCount = count + 1;
}

void CItemBoxGrid::NextTab() {
    if (mSortMenu.IsOpen()) return;
    if (mPopupOpen) return;
    mTabIndex++;
    if (mTabIndex >= mTabCount) {
        mTabIndex = 0;
    }
    LightTab(0);
    RebuildGrid();
    playUISound(0x70);
}

void CItemBoxGrid::PrevTab() {
    if (mSortMenu.IsOpen()) return;
    if (mPopupOpen) return;
    mTabIndex--;
    if (mTabIndex < 0) {
        mTabIndex = mTabCount - 1;
    }
    LightTab(1);
    RebuildGrid();
    playUISound(0x70);
}

// Moves the cursor up: in a question between the answers, in the gem slots, or in the grid. The sell count rises by one.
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
        if (mSubMenu.isIdle()) {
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
        // The previous row whose slot holds a gem, going round at the end.
        CItemBoxPage* page = &mInfo.mPage;
        s8 idx = mSlotRow - 1;
        for (; idx != mSlotRow; idx--) {
            if (idx < 0) idx = 3;
            if (page->GetSkillId((u8)(mSlotCol * 4 + idx))) {
                mSlotRow = idx;
                break;
            }
        }
        nw4r::math::VEC3 cursorPos = page->GetPos((u8)(mSlotCol * 4 + (u8)mSlotRow));
        mCur18.setRootPaneTranslate(&cursorPos);
    } else if (mPopupOpen) {
        if (mMode == ITEM_GRID_SELL) {
            if (!mNumSelect.IsIdle()) return;
            u32 cell;
            CItemBoxGridFull* grid = &mGrid;
            cell = (u8)(mCursorRow * 10 + mCursorCol);
            BdatGetItemType(grid->GetCellItemNo(cell));
            s8 count = grid->GetCellMark(cell);
            if (count > 0) {
                mSelectCount += 1;
                if (mSelectCount > count) mSelectCount = 1;
            }
            mNumSelect.CountUp();
            mNumSelect.SetCount(mSelectCount);
            mNumSelect.SetTotal(mSelectCount * grid->GetCellSellPrice(cell));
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

// Moves the cursor down, as GridMoveCursorUp moves it up.
void CItemBoxGrid::GridMoveCursorDown() {
    CItemBoxGridFull* sellGrid;
    u32 cell;
    if (mNothingToExchange) return;
    if (mConfirmWin.isOpened()) {
        if (!mConfirmWin.isIdle()) return;
        mSysWinChoice++;
        if (mSysWinChoice > 1) mSysWinChoice = 0;
        UpdateCursors();
        playUISound(1);
        return;
    }
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.isVisible()) {
        if (mSubMenu.isIdle()) {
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
        // The next row whose slot holds a gem, going round at the end.
        s8 idx = mSlotRow + 1;
        CItemBoxPage* page = &mInfo.mPage;
        for (; idx != mSlotRow; idx++) {
            if (idx >= 4) idx = 0;
            if (page->GetSkillId((u8)(idx + mSlotCol * 4))) {
                mSlotRow = idx;
                break;
            }
        }
        nw4r::math::VEC3 cursorPos = page->GetPos((u32)(u8)(mSlotCol * 4 + mSlotRow));
        mCur18.setRootPaneTranslate(&cursorPos);
    } else if (mPopupOpen) {
            if (mMode == ITEM_GRID_SELL) {
                if (!mNumSelect.IsIdle()) return;
                sellGrid = &mGrid;
                cell = (u8)(mCursorRow * 10 + mCursorCol);
                BdatGetItemType(sellGrid->GetCellItemNo(cell));
                int count = sellGrid->GetCellMark(cell);
                if (count > 0) {
                    mSelectCount--;
                    if (mSelectCount < 1) mSelectCount = count;
                }
                mNumSelect.CountDown();
                mNumSelect.SetCount(mSelectCount);
                mNumSelect.SetTotal(mSelectCount * sellGrid->GetCellSellPrice((u16)cell));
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
                u8 rows = (u8)grid->GetPageRows();
                if (mCursorRow >= rows) mCursorRow = -2;
            }
            UpdateCursors();
            RefreshSelectedCellText();
    } else {
        mCursorRow = mCursorRow + 1;
        u8 rows = (u8)mGrid.GetPageRows();
        if (mCursorRow >= rows) mCursorRow = -1;
        UpdateCursors();
        RefreshSelectedCellText();
    }
    playUISound(1);
}

// Moves the cursor one column back; the sell count falls by ten.
void CItemBoxGrid::GridMoveCursorLeft() {
    u32 cell;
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
        CItemBoxGridFull* grid = &mGrid;
        cell = (u8)(mCursorCol + mCursorRow * 10);
        BdatGetItemType(grid->GetCellItemNo(cell));
        s8 count = grid->GetCellMark(cell);
        if (count > 0) {
            // At least 1.
            mSelectCount -= 10;
            if (mSelectCount < 1) mSelectCount = 1;
        }
        mNumSelect.SetCount(mSelectCount);
        mNumSelect.SetTotal(mSelectCount * grid->GetCellSellPrice(cell));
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
        // The previous column whose slot holds a gem, going round at the end.
        for (s8 idx = mSlotCol - 1; idx != mSlotCol; idx--) {
            if (idx < 0) idx = 2;
            if (page->GetSkillId((u8)(mSlotRow + idx * 4))) {
                mSlotCol = idx;
                break;
            }
        }
        nw4r::math::VEC3 slotPos = page->GetPos((u8)(mSlotRow + mSlotCol * 4));
        mCur18.setRootPaneTranslate(&slotPos);
        playUISound(1);
        return;
    }
    if (mCursorRow == -2) return;
    if (mCursorRow == -1) {
        PrevTab();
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
        u32 cell = (u8)(mCursorCol + mCursorRow * 10);
        CItemBoxGridFull* grid = &mGrid;
        BdatGetItemType(grid->GetCellItemNo(cell));
        int count = grid->GetCellMark(cell);
        if (count > 0) {
            // At most what there is.
            mSelectCount += 10;
            if (mSelectCount > count) mSelectCount = count;
        }
        mNumSelect.SetCount(mSelectCount);
        s32 total = mSelectCount * grid->GetCellSellPrice(cell);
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
        // The next column whose slot holds a gem, going round at the end.
        for (s8 idx = mSlotCol + 1; idx != mSlotCol; idx++) {
            if (idx >= 3) idx = 0;
            if (page->GetSkillId((u8)(mSlotRow + idx * 4))) {
                mSlotCol = idx;
                break;
            }
        }
        nw4r::math::VEC3 slotPos = page->GetPos((u8)(mSlotRow + mSlotCol * 4));
        mCur18.setRootPaneTranslate(&slotPos);
        playUISound(1);
        return;
    }
    if (mCursorRow == -2) return;
    if (mCursorRow == -1) {
        NextTab();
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
    CItemBoxGridFull* grid = &mGrid;
    grid->NextPage();
    if (!(mCursorRow < grid->GetPageRows()))
        mCursorRow = (u8)(grid->GetPageRows() - 1);
    RefreshPage();
    RefreshSelectedCellText();
    u8 pageCount = grid->mPageCount;
    u8 pages = pageCount == 0 ? 1 : pageCount;
    if (pages != 1) playUISound(0xa);
}

void CItemBoxGrid::PrevGridPage() {
    if (mSortMenu.IsOpen()) return;
    if (mPopupOpen) return;
    if (mConfirmWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.isVisible()) return;
    if (mPresentWin.isActive()) return;
    CItemBoxGridFull* grid = &mGrid;
    grid->PrevPage();
    if (!(mCursorRow < grid->GetPageRows()))
        mCursorRow = (u8)(grid->GetPageRows() - 1);
    RefreshPage();
    RefreshSelectedCellText();
    u8 pageCount = grid->mPageCount;
    u8 pages = pageCount == 0 ? 1 : pageCount;
    if (pages != 1) playUISound(0xa);
}

// Opens or closes the sort menu.
void CItemBoxGrid::ToggleSortMenu() {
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

// Cancel button: closes the window on top, the gem slots or the sort menu, or goes to the button below the grid.
void CItemBoxGrid::HandleCancelBtn(int isSilent) {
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
        if (!mSubMenu.isIdle()) return;
        UpdateCursors();
        mCur07.SetVisible(1);
        mCur18.SetVisible(0);
        mSubMenu.clearSelection();
        mSubMenu.beginClose();
        mState = ITEM_GRID_STATE_SUBMENU_CLOSING;
        mPopupOpen = 0;
        if (!isSilent) playUISound(6);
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
        if (!isSilent) playUISound(6);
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
    if (!isSilent) playUISound(6);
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
        if (!mSubMenu.isIdle()) return;
        if (mSubMenu.getChosenAction() == CItemBoxGridSubMenu::ACTION_THROW_AWAY) {
            u8 cell = mCursorCol + mCursorRow * 10;
            CItemBoxGridFull* grid = &mGrid;
            CItemData* item = grid->GetCellItemPtr(cell);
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
            RebuildGrid();
            playUISound(0x7a);
            UpdateCursors();
        } else {
            if (mTabCategories[mTabIndex] == ITEM_KIND_COLLECT) {
                // A present needs two characters.
                s32 partySize = 0;
                cf::CtrlObjectParamPartyIds* party = &cf::CtrlObjectParamWork::getSlots()->ids;
                for (u8 k = 0; k < 7; k++) {
                    u32 pcId;
                    if (k < 3) {
                        pcId = party->battle[k];
                    } else {
                        pcId = party->reserve[k - 3];
                    }
                    if ((s32)pcId > 0) {
                        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(pcId);
                        if (member->mParam.mNamed != 1) partySize++;
                    }
                }
                if (partySize <= 1) {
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
                u8 cell = mCursorCol + mCursorRow * 10;
                CItemBoxGridFull* grid = &mGrid;
                CItemData* item = grid->GetCellItemPtr(cell);
                u16 itemNo = grid->GetCellItemNo(cell);
                s8 count = grid->GetCellMark(cell);
                mPresentWin.give();
                mCur11.SetVisible(0);
                u8 giver = mPresentWin.getGiver();
                u8 receiver = mPresentWin.getReceiver();
                BdatHeader* table;
                if (receiver == cf::CHARA_SHULK) {
                    table = ::cf::CfBdat::getItmCollectList();
                    if (BdatGetU8Direct(table, "type", BdatGetItemId(itemNo)) == 7) {
                        countPlayAward(AWARD_PRESENT_TO_SHULK);
                    }
                } else if (receiver == cf::CHARA_REYN) {
                    if (item->mWord.mId == 0x75a) countPlayAward(AWARD_PRESENT_TO_REYN);
                } else if (receiver == cf::CHARA_DUNBAN) {
                    if (item->mWord.mId == 0x775) countPlayAward(AWARD_PRESENT_TO_DUNBAN);
                } else if (receiver == cf::CHARA_SHARLA) {
                    table = ::cf::CfBdat::getItmCollectList();
                    if (BdatGetU8Direct(table, "type", BdatGetItemId(itemNo)) == 2) {
                        countPlayAward(AWARD_PRESENT_TO_SHARLA);
                    }
                }
                if (giver == cf::CHARA_FIORA || giver == cf::CHARA_FIORA_MECHON) {
                    if (receiver == cf::CHARA_SHULK) countPlayAward(AWARD_PRESENT_FIORA_SHULK);
                } else if (giver == cf::CHARA_RIKI) {
                    table = ::cf::CfBdat::getItmCollectList();
                    if (BdatGetU8Direct(table, "type", BdatGetItemId(itemNo)) == 5) {
                        countPlayAward(AWARD_PRESENT_FROM_RIKI);
                    }
                } else if (giver == cf::CHARA_MELIA) {
                    countPlayAward(AWARD_PRESENT_FROM_MELIA);
                }
                if (item->mWord.mId == 0x867) countPlayAward(AWARD_PRESENT_867);
                SetItemCount(item, count - 1);
                RebuildGrid();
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
            u32 sortType = mSortMenu.GetSelect();
            CItemBlock::setSortType(mTabCategories[mTabIndex], sortType & 0xFF);
            mSortCursor = (u8)mSortMenu.GetCursor();
            mSortTop = (u8)mSortMenu.GetTop();
            HandleCancelBtn(1);
            mCursorCol = 0;
            if (mCursorRow > 0) mCursorRow = 0;
            UpdateCursors();
            mGrid.mPageIndex = 0;
            RebuildGrid();
            playUISound(3);
        }
        return;
    }
    if (mInSlotSelect) return;
    if (mCursorRow == -1) return;
    if (mMode == ITEM_GRID_GAME_CLEAR) {
        if (mCursorRow == -2) {
            mConfirmed = true;
            mGrid.ClearUnmarkedItems();
            playUISound(4);
            return;
        }
        u8 cell = mCursorCol + mCursorRow * 10;
        CItemBoxGridFull* grid = &mGrid;
        u32 cap = grid->GetCategoryCap() & 0xFF;
        if ((grid->CountMarkedCells() & 0xFF) >= cap) {
            if (grid->IsCellMarked(cell)) {
                grid->ToggleCellMark(cell);
                RefreshPage();
                RefreshSelectedCellText();
                RefreshSortMenu();
                playUISound(6);
                return;
            }
            if (!(grid->GetCellItemNo(cell))) return;
            mState = ITEM_GRID_STATE_MESSAGE_OPENING;
            char* text = BdatGetStrByTableKey("MNU_item", "name", 0xa1);
            mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mMessageWin.setTexts(text, nullptr);
            mMessageWin.setButtonHelp(1);
            mMessageWin.open();
            mCur07.SetVisible(0);
            playUISound(5);
            return;
        }
        if ((u8)grid->GetCellEquipped(cell)) return;
        if (!(grid->GetCellItemNo(cell))) return;
        grid->ToggleCellMark(cell);
        RefreshPage();
        RefreshSelectedCellText();
        RefreshSortMenu();
        if (grid->IsCellMarked(cell)) {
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
            u8 cell = mCursorCol + mCursorRow * 10;
            CItemBoxGridFull* grid = &mGrid;
            CItemData* item = grid->GetCellItemPtr(cell);
            grid->GetCellItemNo(cell);
            s8 count = grid->GetCellMark(cell);
            u8 type = item->mWord.mKind;
            if ((u8)grid->GetCellEquipped(cell)) {
                s16 id = grid->GetCellItemId(cell);
                TakeOffItem(type, id);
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
            CItemBlock::setMoney(CItemBlock::getMoney() + mSelectCount * grid->GetCellSellPrice(cell));
            SetItemCount(item, count - mSelectCount);
            RebuildGrid();
            mNumSelect.Close();
            mState = ITEM_GRID_STATE_SELL_CLOSING;
            playUISound(0x2f);
            return;
        }
        if (!mNumSelect.IsIdle()) return;
        if (mState != ITEM_GRID_STATE_OPEN) return;
        {
            u32 cell = (mCursorCol + mCursorRow * 10) & 0xFF;
            CItemBoxGridFull* grid = &mGrid;
            if (!grid->GetCellItemNo(cell)) return;
            mSelectCount = 1;
            mNumSelect.SetItemName(grid->FormatCellName(cell));
            mNumSelect.SetCount(mSelectCount);
            mNumSelect.SetTotal(mSelectCount * grid->GetCellSellPrice(cell));
            if (grid->GetCellKeep(cell)) {
                mState = ITEM_GRID_STATE_MESSAGE_OPENING;
                char* text = BdatGetStrByTableKey("MNU_shop", "name", 0x17);
                mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                mMessageWin.setTexts(text, nullptr);
                mMessageWin.setButtonHelp(1);
                mMessageWin.open();
                mCur07.SetVisible(0);
            } else if ((u8)grid->GetCellEquipped(cell)) {
                CItemData* wornItem = grid->GetCellItemPtr(cell);
                if (wornItem->mWord.mKind == ITEM_KIND_WEAPON) {
                    mState = ITEM_GRID_STATE_MESSAGE_OPENING;
                    char* text = BdatGetStrByTableKey("MNU_shop", "name", 0x16);
                    mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                    mMessageWin.setTexts(text, nullptr);
                    mMessageWin.setButtonHelp(1);
                    mMessageWin.open();
                    mCur07.SetVisible(0);
                } else {
                    mState = ITEM_GRID_STATE_CONFIRM_OPENING;
                    char* question = BdatGetStrByTableKey("MNU_shop", "name", 0x13);
                    char* yes = BdatGetStrByTableKey("MNU_shop", "name", 0x14);
                    char* no = BdatGetStrByTableKey("MNU_shop", "name", 0x15);
                    mConfirmWin.setTexts(question, nullptr);
                    mConfirmWin.setAnswers(yes, no);
                    mConfirmWin.setButtonHelp(0);
                    mConfirmWin.open();
                    mCur07.SetVisible(0);
                    mSysWinChoice = 1;
                }
            } else {
                if (mTabCategories[mTabIndex] == ITEM_KIND_ARTS && IsBookUseful(grid->GetCellItemNo(cell))) {
                    mState = ITEM_GRID_STATE_CONFIRM_OPENING;
                    char* question = BdatGetStrByTableKey("MNU_shop", "name", 0x19);
                    char* yes = BdatGetStrByTableKey("MNU_shop", "name", 0x14);
                    char* no = BdatGetStrByTableKey("MNU_shop", "name", 0x15);
                    mConfirmWin.setTexts(question, nullptr);
                    mConfirmWin.setAnswers(yes, no);
                    mConfirmWin.setButtonHelp(0);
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
                u8 cell = mCursorCol + mCursorRow * 10;
                CItemBoxGridFull* grid = &mGrid;
                CItemData* item = grid->GetCellItemPtr(cell);
                u16 itemNo = grid->GetCellItemNo(cell);
                s8 count = grid->GetCellMark(cell);
                if (!itemNo) return;
                u32 wantedValue = grid->GetExchangeValue(mExchangeItemId, nullptr, mNpcId);
                u32 offeredValue = grid->GetExchangeValue(itemNo, item, mNpcId);
                if (wantedValue > offeredValue) return;
                u16 presentItem = BdatGetU16Direct(::cf::CfBdat::spFldNpcListFileData, "present", mNpcId);
                u32 presentValue = grid->GetExchangeValue(presentItem, nullptr, 0);
                mGetsPresent = offeredValue - wantedValue >= presentValue;
                mExchanged = true;
                SetItemCount(item, count - 1);
                LookupItemTypeTable(mExchangeItemId);
                BdatGetItemType(mExchangeItemId);
                BdatGetItemId(mExchangeItemId);
                CItemBlock::addItem(mExchangeItemId, 1);
                CQuestData::reportToQuests(QUEST_GOAL_ITEM, mExchangeItemId, 0);
                countPlayAward(AWARD_EXCHANGES_1);
                countPlayAward(AWARD_EXCHANGES_20);
                countPlayAward(AWARD_EXCHANGES_100);
                switch (mExchangeItemId) {
                case 2030: countPlayAward(AWARD_EXCHANGE_2030); break;
                case 2101: countPlayAward(AWARD_EXCHANGE_2101); break;
                case 2031: countPlayAward(AWARD_EXCHANGE_2031); break;
                case 2103: countPlayAward(AWARD_EXCHANGE_2103); break;
                case 2102: countPlayAward(AWARD_EXCHANGE_2102); break;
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
            u16 itemNo = mGrid.GetCellItemNo((u8)(mCursorCol + mCursorRow * 10));
            if (!itemNo) return;
            char wantedName[0x28];
            sprintf(wantedName, "%s", BuildItemNameStr(mExchangeItemId));
            mExchangeWin.setTexts(wantedName, BuildItemNameStr(itemNo & 0xFFFF));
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
    if (!mSubMenu.isIdle()) return;
    if (!mPresentWin.isSettled()) return;
    {
        u32 cell = (mCursorCol + mCursorRow * 10) & 0xFF;
        CItemBoxGridFull* grid = &mGrid;
        if (grid->GetCellKeep(cell)) {
            playUISound(5);
            return;
        }
        if (!(grid->GetCellItemNo(cell))) {
            playUISound(5);
            return;
        }
        if ((u8)grid->GetCellEquipped(cell)) {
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

void CItemBoxGrid::SetExchangeItem(u16 itemNo) {
    mExchangeItemId = itemNo;
    mInfo.SetNamedText(0, BuildItemNameStr(mExchangeItemId));
    RebuildGrid();
}

bool CItemBoxGrid::IsExchanged() {
    if (!mExchangeWin.isIdle()) return false;
    s32 state = (s32)mState;
    if (state != ITEM_GRID_STATE_OPEN) return false;
    return mExchanged;
}

int CItemBoxGrid::GetsPresent() { return mGetsPresent; }

// Opens the description of the gem under the cursor, or first moves the cursor to the gem slots of the item.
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
        u16 skillId = page->GetSkillId(idx);
        if (!skillId) return;
        mState = ITEM_GRID_STATE_MESSAGE_OPENING;
        char* text;
        if (page->GetKind(idx) == ITEM_KIND_GEM) {
            text = page->GetSkillText(idx);
        } else {
            text = BdatGetStrDirect(itemBoxGrid_skillTextTable, "help", skillId);
        }
        mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
        mMessageWin.setTexts(text, nullptr);
        mMessageWin.setButtonHelp(1);
        mMessageWin.open();
        mCur18.SetVisible(0);
        return;
    }
    if (mState != ITEM_GRID_STATE_OPEN) return;
    if (mMessageWin.isOpened()) return;
    u8 slot;
    CItemBoxPage* page = &mInfo.mPage;
    if (page->SelectFirstSlot()) {
        slot = page->mSelSlot;
        f32 col = 0.25f * slot;
        mInSlotSelect = 1;
        mSlotCol = col;
        mSlotRow = slot - mSlotCol * 4;
        mCur07.SetVisible(0);
        mCur18.SetVisible(1);
        nw4r::math::VEC3 pos = page->GetPos((u32)slot);
        mCur18.setRootPaneTranslate(&pos);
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
u8 CItemBoxGrid::GetHelpRow() {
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
        u32 helpRow = 4;
        if ((u32)mTabCount > 1) helpRow = 3;
        return helpRow;
    }
    if (mMode == ITEM_GRID_SELL) return 7;
    if (mMode == ITEM_GRID_EXCHANGE) return 6;
    return 1;
}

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
                char* text = BdatGetStrByTableKey("MNU_shop", "name", 0x27);
                mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                mMessageWin.setTexts(text, nullptr);
                mMessageWin.setButtonHelp(1);
                mMessageWin.open();
                mCur07.SetVisible(0);
            }
        }
    }
}

void CItemBoxGrid::animateGameClear() {
    if (mMode != ITEM_GRID_GAME_CLEAR) {
        return;
    }
    advanceAnimTransform(mAnimSelect, 1.0f);
}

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
                char* msg = BdatGetStrByTableKey("MNU_shop", "name", 0x10);
                mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                mMessageWin.setTexts(msg, nullptr);
                mMessageWin.setButtonHelp(1);
                mMessageWin.open();
                mCur07.SetVisible(0);
            }
        }
    }
}
void CItemBoxGrid::ShowSubMenuCur() {
    if (!mSubMenu.isIdle()) return;
    mState = ITEM_GRID_STATE_SUBMENU;
    mCur18.setRootPaneTranslate(&mSubMenu.getCursorPos());
    mCur18.SetVisible(1);
}

// The small menu is closed: carries out what was chosen in it.
void CItemBoxGrid::FinishSubMenu() {
    if (!mSubMenu.isIdle()) return;
    mState = ITEM_GRID_STATE_OPEN;
    if (mSubMenu.getChosenAction() == CItemBoxGridSubMenu::ACTION_USE) {
        if (mTabCategories[mTabIndex] == ITEM_KIND_COLLECT) {
            // A collectable: give it to somebody.
            CItemBoxGridFull* grid = &mGrid;
            u8 cell = mCursorRow * 10 + mCursorCol;
            u16 itemNo = grid->GetCellItemNo(cell);
            mPresentWin.setItem(itemNo & 0xFFFF);
            mPresentWin.open();
            mState = ITEM_GRID_STATE_PRESENT_OPENING;
            mPopupOpen = 1;
            return;
        }
        if (mTabCategories[mTabIndex] == ITEM_KIND_ARTS) {
            // An arts book: teaches its art or raises the limit of the level, and says what happened.
            u8 cell = mCursorRow * 10 + mCursorCol;
            CItemBoxGridFull* grid = &mGrid;
            u16 itemNo = grid->GetCellItemNo(cell);
            BdatGetItemType(itemNo);
            u16 bookId = BdatGetItemId(itemNo);

            BdatHeader* bookList = ::cf::CfBdat::spItmArtsListFileData;
            u8 memoryType = BdatGetU8Direct(bookList, "memory_type", bookId);
            u8 pcId = BdatGetU8Direct(bookList, "pc_type", bookId);
            u8 arts = BdatGetU8Direct(bookList, "get_arts", bookId);

            u8 artIdx = BdatGetU8ByTableKey("pc_arts", "idx", arts);
            char* text = BdatGetStrByTableKey("pc_arts", "name", arts);
            char* subText = nullptr;
            u32 windowKind = CSysWin::SYS_WIN_KIND_CLOSE_SINGLE;

            if (cf::CfGameManager::isCharJoined(pcId)) {
                cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(pcId);
                // Learn state of art `artIdx` in the character's current arts row.
                u8 row = member->getWeaponType();
                cf::CtrlObjectParamArtsState* artState = &member->artsTable.rows[row].arts[artIdx];
                BOOL isUsed = 0;

                switch (memoryType) {
                case CItemBoxArtsBookRec::BOOK_LEARN:
                    if (artState->mLevel) {
                        text = BdatGetStrByTableKey("MNU_battle", "name", 0x40);
                    } else {
                        windowKind = CSysWin::SYS_WIN_KIND_CLOSE_DOUBLE;
                        isUsed = 1;
                        subText = BdatGetStrByTableKey("MNU_battle", "name", 0x39);
                        member->learnArts(arts);
                    }
                    break;
                case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT:
                    if (artState->mLevel == 0) {
                        text = BdatGetStrByTableKey("MNU_battle", "name", 0x41);
                    } else if ((artState->mFlags >> 7) & 1) {
                        text = BdatGetStrByTableKey("MNU_battle", "name", 0x40);
                    } else {
                        artState->mFlags |= cf::CtrlObjectParamArtsState::UNLOCK_LEVEL_7;
                        windowKind = CSysWin::SYS_WIN_KIND_CLOSE_DOUBLE;
                        isUsed = 1;
                        subText = BdatGetStrByTableKey("MNU_battle", "name", 0x3a);
                        countPlayAward(AWARD_ART_UNLOCK_7);
                    }
                    break;
                case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH:
                    if (artState->mLevel == 0) {
                        text = BdatGetStrByTableKey("MNU_battle", "name", 0x41);
                    } else if ((artState->mFlags >> 6) & 1) {
                        text = BdatGetStrByTableKey("MNU_battle", "name", 0x40);
                    } else {
                        artState->mFlags |= cf::CtrlObjectParamArtsState::UNLOCK_LEVEL_7 | cf::CtrlObjectParamArtsState::UNLOCK_LEVEL_10;
                        windowKind = CSysWin::SYS_WIN_KIND_CLOSE_DOUBLE;
                        isUsed = 1;
                        subText = BdatGetStrByTableKey("MNU_battle", "name", 0x3b);
                        countPlayAward(AWARD_ART_UNLOCK_7);
                        countPlayAward(AWARD_ART_UNLOCK_10);
                    }
                    break;
                }

                if (isUsed) {
                    CItemData* item = grid->GetCellItemPtr(cell);
                    s8 count = grid->GetCellMark(cell);
                    SetItemCount(item, count - 1);
                    RebuildGrid();
                }
            } else {
                text = BdatGetStrByTableKey("MNU_battle", "name", 0x42);
            }

            mMessageWin.switchKindPane(windowKind);
            mMessageWin.setTexts(text, subText);
            mMessageWin.setButtonHelp(1);
            mMessageWin.open();
            mState = ITEM_GRID_STATE_MESSAGE_OPENING;
            mPopupOpen = 0;
            return;
        }
        mCur07.SetVisible(1);
        mPopupOpen = 0;
        return;
    }
    // The item was thrown away: say that the gems in it are back in the box.
    if (mGemsReturned) {
        mGemsReturned = 0;
        mState = ITEM_GRID_STATE_MESSAGE_OPENING;
        char* text = BdatGetStrByTableKey("MNU_shop", "name", 0x10);
        mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
        mMessageWin.setTexts(text, nullptr);
        mMessageWin.setButtonHelp(1);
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

void CItemBoxGrid::ShowConfirmCur() {
    if (mConfirmWin.isIdle()) {
        mState = ITEM_GRID_STATE_CONFIRM;
        mCur18.SetVisible(1);
        UpdateCursors();
    }
}

// The question is answered: opens the window for the number, or goes back to the box.
void CItemBoxGrid::FinishConfirm() {
    if (!mConfirmWin.isIdle()) return;
    if (!mSysWinChoice) {
        u8 kind = mTabCategories[(s8)mTabIndex];
        // Equipment, gems and crystals are sold one by one.
        u32 diff = kind - ITEM_KIND_WEAPON;
        if (diff <= ITEM_KIND_CRYSTAL - ITEM_KIND_WEAPON) {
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
void CItemBoxGrid::FinishMessage() {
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

// Ready once the layout, the icons and the text tables are loaded.
void CItemBoxGrid::OnFileLoaded() {
    if (mpLayout == nullptr || mIconArcResAcc == nullptr || itemBoxGrid_itemMesATable == nullptr ||
        itemBoxGrid_itemMesBTable == nullptr || itemBoxGrid_skillTextTable == nullptr) {
        return;
    }
    mReady = true;
    mLoaded = 1;
}

// Sets the plate of a cell: for gems and crystals by element, for other items by icon_base. A held place shows a
// closed plate. name-guess
void CItemBoxGrid::SetCellBase(u32 itemNo, CItemData* item, u16 idx, u32 isHeld) {
    CItemData* cellItem = item ? item : nullptr;
    TPLPalette* tex = nullptr;
    char* name;
    if (cellItem) {
        u32 kind = cellItem->mWord.mKind;
        if (kind == ITEM_KIND_GEM) {
            name = nullptr;
            CItemImpl* inst = cellItem->getImpl();
            u16 skillId = inst->getSkillId(cellItem);
            u8 element = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", (u16)skillId);
            switch (element) {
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
        } else if (kind == ITEM_KIND_CRYSTAL) {
            CItemImpl* inst = cellItem->getImpl();
            u16 isCylinder = (u16)inst->isCylinder(cellItem);
            if (isCylinder == 0) {
                if (cellItem->isDropCrystal()) {
                    name = MakeTplNameSysFile(0x155);
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
                } else {
                    name = nullptr;
                    int element = (cellItem->mAttrBits >> 2) & 0x3F;
                    switch (element) {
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
                int element = (cellItem->mAttrBits >> 2) & 0x3F;
                switch (element) {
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
        if (itemNo) {
            u16 icon = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon_base", itemNo);
            name = MakeTplNameSysFile(icon);
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
            if (!tex) {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        }
    }
    if (isHeld) {
        u8 tabKind = mTabCategories[mTabIndex];
        if (tabKind == ITEM_KIND_GEM) {
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg10_base21.tpl", nullptr));
        } else {
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg10_base20.tpl", nullptr));
        }
    }
    if (tex) {
        char paneName[32];
        sprintf(paneName, "pic_btnbs%02d", idx + 1);
        PaneSetTexPaletteByName(mpLayout, paneName, tex);
    }
}

// Sets the picture of a cell: for gems and crystals by rank, for other items by icon.
void CItemBoxGrid::SetCellIcon(u32 itemNo, CItemData* item, u16 idx) {
    CItemData* cellItem = item ? item : nullptr;
    TPLPalette* tex = nullptr;
    char* name;
    if (cellItem) {
        u32 kind = cellItem->mWord.mKind;
        if (kind == ITEM_KIND_GEM) {
            name = nullptr;
            CItemImpl* inst = cellItem->getImpl();
            u16 rank = (u16)inst->getRank(cellItem);
            switch (rank) {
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
        } else if (kind == ITEM_KIND_CRYSTAL) {
            CItemImpl* inst = cellItem->getImpl();
            u16 isCylinder = (u16)inst->isCylinder(cellItem);
            if (isCylinder == 0) {
                if (cellItem->isDropCrystal() || cellItem->isListCrystal() || cellItem->isCrystal()) {
                    name = nullptr;
                    CItemImpl* inst2 = cellItem->getImpl();
                    u16 rank = (u16)inst2->getRank(cellItem);
                    switch (rank) {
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
                CItemImpl* inst3 = cellItem->getImpl();
                u16 rank = (u16)inst3->getRank(cellItem);
                switch (rank) {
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
        if (itemNo) {
            u16 icon = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", itemNo);
            name = MakeTplNameSysFile(icon);
            tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
            if (!tex) {
                tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        }
    }
    if (tex) {
        char paneName[32];
        sprintf(paneName, "pic_icon%02d", idx + 1);
        PaneSetTexPaletteByName(mpLayout, paneName, tex);
    }
}

// Text on a cell: the rank of gems and crystals, a count, or the mark for gem slots or a fixed gem.
void CItemBoxGrid::SetCellText(s8 mark, CItemData* item, u16 idx) {
    CItemData* cellItem = (item != nullptr) ? item : nullptr;
    char paneName[0x20];
    sprintf(paneName, "txt_num%02d", idx + 1);

    u32 kind;
    if (cellItem != nullptr) {
        kind = cellItem->mWord.mKind;
    } else {
        kind = 0;
    }

    char text[0x20];
    if ((u8)kind == ITEM_KIND_GEM || (u8)kind == ITEM_KIND_CRYSTAL) {
        CItemImpl* inst = cellItem->getImpl();
        u32 rank = (u32)inst->getRank(cellItem);
        char* rankName = BdatGetStrByTableKey("MNU_item", "name",
                                  (u32)(0x1e - ((rank & 0xFF) - 1)));
        sprintf(text, "%s", rankName);
        PaneSetTevColorsByName(mpLayout, paneName, &itemBoxGrid_cellTextBlack, &itemBoxGrid_cellTextWhite);
    } else if (mark > 0) {
        sprintf(text, "%d", mark);
        PaneSetTevColorsByName(mpLayout, paneName, &itemBoxGrid_cellTextBlack, &itemBoxGrid_cellTextWhite);
    } else if (mark == 0) {
        sprintf(text, "");
    } else if (mark == -2) {
        sprintf(text, getGemSlotMarkText());
        PaneSetTevColorsByName(mpLayout, paneName, &itemBoxGrid_gemSlotMarkBlack, &itemBoxGrid_gemSlotMarkWhite);
    } else if (mark == -3) {
        sprintf(text, getFixedGemMarkText());
        PaneSetTevColorsByName(mpLayout, paneName, &itemBoxGrid_fixedGemMarkBlack, &itemBoxGrid_fixedGemMarkWhite);
    } else {
        sprintf(text, "");
    }
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
}

// Shows the mark of a cell: worn, set in equipment, needed for a vision or for a quest.
void CItemBoxGrid::SetCellMark(u8 equipped, int isQuest, int isVision, u32 idx) {
    char paneName[0x20];
    sprintf(paneName, "pic_eq%02d", idx + 1);

    TPLPalette* tex =
        static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
    if (equipped == 1) {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr));
    } else if (equipped == 2) {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq03.tpl", nullptr));
    }
    if (isVision) {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq04.tpl", nullptr));
    }
    if (isQuest) {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq02.tpl", nullptr));
    }

    if (tex) {
        PaneSetTexPaletteByName(mpLayout, paneName, tex);
    }
}

// Shows the picture of a tab.
void CItemBoxGrid::SetTabPicture(int kind, int idx) {
    TPLPalette* tex;
    if (kind != 0) {
        char tplName[32];
        switch (kind) {
        case ITEM_KIND_NULL: break;
        case ITEM_KIND_WEAPON: sprintf(tplName, "mf00_reg20_cat00.tpl"); break;
        case ITEM_KIND_GEM: sprintf(tplName, "mf00_reg20_cat07.tpl"); break;
        case ITEM_KIND_HEAD: sprintf(tplName, "mf00_reg20_cat01.tpl"); break;
        case ITEM_KIND_BODY: sprintf(tplName, "mf00_reg20_cat02.tpl"); break;
        case ITEM_KIND_ARM: sprintf(tplName, "mf00_reg20_cat03.tpl"); break;
        case ITEM_KIND_WAIST: sprintf(tplName, "mf00_reg20_cat04.tpl"); break;
        case ITEM_KIND_LEGG: sprintf(tplName, "mf00_reg20_cat05.tpl"); break;
        case ITEM_KIND_CRYSTAL: sprintf(tplName, "mf00_reg20_cat06.tpl"); break;
        case ITEM_KIND_COLLECT: sprintf(tplName, "mf00_reg20_cat09.tpl"); break;
        case ITEM_KIND_MATERIAL: sprintf(tplName, "mf00_reg20_cat10.tpl"); break;
        case ITEM_KIND_VALUABLE: sprintf(tplName, "mf00_reg20_cat11.tpl"); break;
        case ITEM_KIND_ARTS: sprintf(tplName, "mf00_reg20_cat08.tpl"); break;
        }
        tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, tplName, nullptr));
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

void CItemBoxGrid::SetCellSelected(bool isSelected, u32 idx) {
    char paneName[32];
    sprintf(paneName, "pic_slct%02d", idx + 1);
    nw4r::lyt::Pane* root = mpLayout->GetRootPane();
    nw4r::lyt::Pane* pane = root->FindPaneByName(paneName, 1);
    pane->SetVisible(isSelected);
}

// Shows all tabs, the current one lit. In the exchange also finds out whether anything can be offered.
void CItemBoxGrid::RefreshCategoryTabs() {
    int count;
    bool isCurTab;
    for (u32 i = 0; i < 12; i++) {
        int tabNum = (u8)i + 1;
        char currentName[32];
        sprintf(currentName, "pic_tbbcon%02d", tabNum);
        char otherName[32];
        sprintf(otherName, "pic_tbbcof%02d", tabNum);
        isCurTab = false;
        bool isOtherTab = false;
        u8 kind = mTabCategories[(u8)i];
        if (kind != 0) {
            if ((u8)i == mTabIndex) {
                isCurTab = true;
                isOtherTab = false;
            } else {
                isCurTab = false;
                isOtherTab = true;
            }
            if ((u32)(kind - ITEM_KIND_HEAD) <= ITEM_KIND_LEGG - ITEM_KIND_HEAD || (s32)kind == ITEM_KIND_WEAPON || (s32)kind == ITEM_KIND_MATERIAL) {
                PaneSetTevColorsByName(mpLayout, currentName, &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
                PaneSetTevColorsByName(mpLayout, otherName, &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            } else {
                PaneSetTevColorsByName(mpLayout, currentName, &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
                PaneSetTevColorsByName(mpLayout, otherName, &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            }
        }
        nw4r::lyt::Pane* root = mpLayout->GetRootPane();
        nw4r::lyt::Pane* currentTab = root->FindPaneByName(currentName, 1);
        currentTab->SetVisible(isCurTab);
        root = mpLayout->GetRootPane();
        nw4r::lyt::Pane* otherTab = root->FindPaneByName(otherName, 1);
        otherTab->SetVisible(isOtherTab);
        SetTabPicture(kind, (u8)i);
    }
    LightTab(0);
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
    RebuildGrid();
}

void CItemBoxGrid::RebuildGrid() {
    CItemBoxGridFull* grid = &mGrid;
    grid->PopulateGridEntries(mTabCategories[mTabIndex], 0, mExchangeItemId, mNpcId);
    if (mMode == ITEM_GRID_GAME_CLEAR) {
        grid->RemoveMarkedCells();
    }
    setLayoutTextBoxNumber(mpLayout,
                  "txt_pg01",
                  (u8)grid->CalcPageCount());
    RefreshPage();
    RefreshSelectedCellText();
    RefreshSortMenu();
    if (mInfo.IsReady() != 0) {
        mInfo.ShowPanes(mTabCategories[mTabIndex]);
    }
}

// Shows the rows of the current page and fills its 30 cells.
void CItemBoxGrid::RefreshPage() {
    CItemBoxGridFull* grid = &mGrid;
    u8 pageCount = grid->CalcPageCount();
    if (pageCount > 1) {
        mpLayout->GetRootPane()->FindPaneByName("nul_pg", true)->SetVisible(true);
        for (u8 i = 0; i < 10; i++) {
            char buf[0x20];
            sprintf(buf, "pic_pghole%02d", i + 1);
            mpLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(i < pageCount);
        }
        setLayoutTextBoxNumber(mpLayout, "txt_pg00", (u8)(grid->mPageIndex + 1));
        nw4r::lyt::Pane* pagePane = mpLayout->GetRootPane()->FindPaneByName("pic_pghole_on", true);
        nw4r::math::VEC3 pos = mPageHoleBasePos;
        u8 page = grid->mPageIndex + 1;
        u8 missing = 10 - pageCount;
        pos.x += 16.0f * missing + 16.0f * (page - 1);
        pagePane->SetTranslate(pos);
    } else {
        mpLayout->GetRootPane()->FindPaneByName("nul_pg", true)->SetVisible(false);
    }
    for (u8 i = 0; i < 3; i++) {
        char buf[0x20];
        sprintf(buf, "pic_hole%02d", i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible(i < grid->GetPageRows());
        }
    }
    for (u8 i = 0; i < 30; i++) {
        u16 itemNo = grid->GetCellItemNo(i);
        CItemData* item = grid->GetCellItemPtr(i);
        SetCellBase(itemNo, item, i, grid->GetCellIsHeld(i));
        SetCellIcon(itemNo, item, i);
        SetCellText(grid->GetCellMark(i), item, i);
        SetCellMark(grid->GetCellEquipped(i), grid->GetCellQuest(i), grid->GetCellVision(i), i);
        SetCellSelected(grid->IsCellMarked(i), i);
    }
}

// Shows name, description and price of the selected cell. -1 stands for the tabs, -2 for the button below the grid.
void CItemBoxGrid::RefreshSelectedCellText() {
    s8 idx = mCursorCol + mCursorRow * 10;
    CItemBoxGridFull* grid = &mGrid;
    if (mCursorRow == -1) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", GetTabName(), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", "", nullptr);
    } else if (mCursorRow == -2) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", "", nullptr);
    } else {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", grid->FormatCellName((u16)idx), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", grid->FormatCellComment(idx), mTagProcessor);
    }
    u32 value;
    if (mMode == ITEM_GRID_EXCHANGE) {
        CItemData* item = grid->GetCellItemPtr(idx);
        u16 itemNo = grid->GetCellItemNo(idx);
        grid->GetCellMark(idx);     // the original drops the result
        value = mCursorRow <= -1 ? 0 : grid->GetExchangeValue(itemNo, item, mNpcId);
    } else {
        value = mCursorRow <= -1 ? 0 : grid->GetCellSellPrice(idx);
    }
    char valueText[0x20];
    sprintf(valueText, "%d%s", value, BdatGetStrByTableKey("MNU_item", "name", 3));
    LayoutSetTextBoxText(mpLayout, "txt_buyvalue02", valueText, nullptr);
    if (mInfo.IsReady()) {
        mInfo.SetItem(mCursorRow <= -1 ? 0 : grid->GetCellItemNo(idx),
                      mCursorRow <= -1 ? nullptr : grid->GetCellItemPtr(idx), 1);
        mInfo.SetNamedText(1, mCursorRow <= -1 ? nullptr : grid->FormatCellName((u16)idx));
        mInfo.SetCounts(grid->CountMarkedCells(), grid->GetCategoryCap());
    }
}

// Lights the current tab, darkens the one the cursor comes from and colours the box for the kind.
void CItemBoxGrid::LightTab(int isBack) {
    s8 tabs[2];
    tabs[0] = mTabIndex;
    tabs[1] = isBack != 0 ? mTabIndex + 1 : mTabIndex - 1;
    if (tabs[1] < 0) {
        tabs[1] = mTabCount - 1;
    } else if (tabs[1] >= mTabCount) {
        tabs[1] = 0;
    }
    for (u32 i = 0; i < 2; i++) {
        char currentName[32];
        sprintf(currentName, "pic_tbbcon%02d", tabs[(u8)i] + 1);
        char otherName[32];
        sprintf(otherName, "pic_tbbcof%02d", tabs[(u8)i] + 1);
        bool isCurTab = false;
        s32 idx = tabs[(u8)i];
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
        mpLayout->GetRootPane()->FindPaneByName(currentName, 1)->SetVisible(isCurTab);
        mpLayout->GetRootPane()->FindPaneByName(otherName, 1)->SetVisible(isOtherTab);
    }
    {
        u8 kind = mTabCategories[mTabIndex];
        if ((u32)(kind - ITEM_KIND_HEAD) <= ITEM_KIND_LEGG - ITEM_KIND_HEAD || (s32)kind == ITEM_KIND_WEAPON || (s32)kind == ITEM_KIND_MATERIAL) {
            PaneSetTevColorsByName(mpLayout, "pic_bxbco00", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco01", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco02", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco03", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco04", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco05", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco06", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco07", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco08", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            PaneSetTevColorsByName(mpLayout, "pic_hole01", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            PaneSetTevColorsByName(mpLayout, "pic_hole02", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
            PaneSetTevColorsByName(mpLayout, "pic_hole03", &itemBoxGrid_tabEquipBlack, &itemBoxGrid_tabEquipWhite);
        } else {
            PaneSetTevColorsByName(mpLayout, "pic_bxbco00", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco01", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco02", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco03", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco04", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco05", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco06", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco07", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            PaneSetTevColorsByName(mpLayout, "pic_bxbco08", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            PaneSetTevColorsByName(mpLayout, "pic_hole01", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            PaneSetTevColorsByName(mpLayout, "pic_hole02", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
            PaneSetTevColorsByName(mpLayout, "pic_hole03", &itemBoxGrid_tabOtherBlack, &itemBoxGrid_tabOtherWhite);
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

// Shows the order that is in use and fills the sort menu with the orders of the kind.
void CItemBoxGrid::RefreshSortMenu() {
    u8 kind = mTabCategories[mTabIndex];
    mSortMenu.CalcSelect(kind, &mSortCursor, &mSortTop);
    int sortNames[16];
    memset(sortNames, 0, sizeof(sortNames));
    switch (kind) {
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
    u16 sel = CItemBlock::getSortType(kind);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01",
                             BdatGetStrByTableKey("MNU_item", "name", sortNames[sel]), nullptr);
    if (mSortMenu.IsReady()) {
        mSortMenu.Clear();
        for (u8 i = 0; ; i++) {
            if (sortNames[i] <= 0) break;
            mSortMenu.Add(BdatGetStrByTableKey("MNU_item", "name", sortNames[i]));
        }
        mSortMenu.SetSelect(mSortCursor + mSortTop);
    }
}

// Takes an item from its owner before it is sold: a gem out of the equipment it is set in, a weapon or armour
// from the party member that wears it, whose model then changes.
void CItemBoxGrid::TakeOffItem(int kind, int id) {
    for (u8 pcId = 1; pcId <= 8; pcId++) {
        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(pcId);
        if ((u32)kind == ITEM_KIND_GEM) {
            int found = 0;
            u8 pieceKinds[6] = {ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
            for (u8 i = 0; i < 6; i++) {
                u8 equipKind = pieceKinds[i];
                u16 count = CItemBlock::countPlaces(equipKind);
                for (u16 j = 0; j < count; j++) {
                    CItemData* item = CItemBlock::getKindItem(equipKind, j);
                    if (item && item->mBits) {
                        CItemImpl* inst = item->getImpl();
                        u8 num = (u8)inst->getSlotNum(item);
                        for (u8 k = 0; k < num; k++) {
                            int gemIndex = (s16)item->getImpl()->getSlotGemId(
                                item, k);
                            if (gemIndex == -1) continue;
                            if (gemIndex != id) continue;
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
                int wornIndex = member->equip.items[EquipSlots::SLOT_WEAPON];
                if (wornIndex == -1 || wornIndex != id) continue;
                member->setEquipWeapon(-1);
                break;
            }
            case ITEM_KIND_HEAD: {
                int wornIndex = member->equip.items[EquipSlots::SLOT_HEAD];
                if (wornIndex == -1 || wornIndex != id) continue;
                member->setEquipHead(-1);
                break;
            }
            case ITEM_KIND_BODY: {
                int wornIndex = member->equip.items[EquipSlots::SLOT_BODY];
                if (wornIndex == -1 || wornIndex != id) continue;
                member->setEquipBody(-1);
                break;
            }
            case ITEM_KIND_ARM: {
                int wornIndex = member->equip.items[EquipSlots::SLOT_ARM];
                if (wornIndex == -1 || wornIndex != id) continue;
                member->setEquipArm(-1);
                break;
            }
            case ITEM_KIND_WAIST: {
                int wornIndex = member->equip.items[EquipSlots::SLOT_WAIST];
                if (wornIndex == -1 || wornIndex != id) continue;
                member->setEquipWaist(-1);
                break;
            }
            case ITEM_KIND_LEGG: {
                int wornIndex = member->equip.items[EquipSlots::SLOT_LEGG];
                if (wornIndex == -1 || wornIndex != id) continue;
                member->setEquipLeg(-1);
                break;
            }
            }
            member->copyParamToActor();
            // Update the model of the party member.
            u32 memberLists[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2, cf::CfObjEnumList::ENUM_MEMBER_3};
            CfEnumListHolder holder;
            for (u8 i = 0; i < 3; i++) {
                holder.get()->startEnumObjects(memberLists[i], 0);
                cf::CfObjEnumList* list = holder.get();
                if (list->mObjList.mCount >= 1) {
                    list = holder.get();
                    cf::CfObjEnumList::sObjInfo* slot = list->getEntryAt(0);
                    if (slot->object) {
                        cf::CfObjectPc* pc = getCfObjectPc(slot->object);
                        if ((u8)pcId == pc->mDataIndex) {
                            pc->setupFrame(0);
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
void CItemBoxGrid::SetItemCount(CItemData* item, int count) {
    if (!item) return;
    if (count < 1) {
        item->getImpl()->clear(item);
    } else {
        item->initItem(item->mWord.mId, count);
    }
}

// Name of the category of the current tab.
char* CItemBoxGrid::GetTabName() {
    u8 kind = mTabCategories[mTabIndex];
    u32 textRow = 0;
    switch (kind) {
        case ITEM_KIND_WEAPON:  textRow = 0x33; break;
        case ITEM_KIND_GEM:  textRow = 0x3C; break;
        case ITEM_KIND_HEAD:  textRow = 0x34; break;
        case ITEM_KIND_BODY:  textRow = 0x35; break;
        case ITEM_KIND_ARM:  textRow = 0x36; break;
        case ITEM_KIND_WAIST:  textRow = 0x37; break;
        case ITEM_KIND_LEGG:  textRow = 0x38; break;
        case ITEM_KIND_CRYSTAL:  textRow = 0x3D; break;
        case ITEM_KIND_COLLECT: textRow = 0x3E; break;
        case ITEM_KIND_MATERIAL: textRow = 0x39; break;
        case ITEM_KIND_VALUABLE: textRow = 0x3B; break;
        case ITEM_KIND_ARTS: textRow = 0x3A; break;
    }
    if (textRow) {
        return BdatGetStrByTableKey("MNU_item", "name", textRow);
    }
    return nullptr;
}

// Whether an arts book still teaches something: the art itself, or a higher limit of its level.
bool CItemBoxGrid::IsBookUseful(u16 itemNo) {
    BdatHeader* bdat = ::cf::CfBdat::spItmArtsListFileData;
    BdatGetItemType(itemNo);
    u16 bookId = BdatGetItemId(itemNo);
    u8 memoryType = BdatGetU8Direct(bdat, "memory_type", bookId);
    u8 pcId = BdatGetU8Direct(bdat, "pc_type", bookId);
    u8 arts = BdatGetU8Direct(bdat, "get_arts", bookId);
    u8 artsIndex = BdatGetU8ByTableKey("pc_arts", "idx", arts);
    cf::CtrlObjectParamEntry* pc = cf::CtrlObjectParamWork::getCharEntry(pcId);
    u8 row = (u8)pc->getWeaponType();
    cf::CtrlObjectParamArtsState* artState = &pc->artsTable.rows[row].arts[artsIndex];
    switch (memoryType) {
    case CItemBoxArtsBookRec::BOOK_LEARN:
        if (artState->mLevel != 0) return false;
        break;
    case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT:
        if ((artState->mFlags >> 7) & 1) return false;
        break;
    case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH:
        if ((artState->mFlags >> 6) & 1) return false;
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
        for (u8 i = 1; i <= 30; i++) {
            char paneName[0x20];
            sprintf(paneName, "txt_num%02d", i);
            setLayoutTextBoxFont(mpLayout, paneName, battleFont02);
        }
        setLayoutTextBoxFont(mpLayout, "txt_buyvalue02", battleFont02);
        mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
        mpLayout->SetAnimationEnable(mAnimSelect, 0);
        mpLayout->SetAnimationEnable(mAnimIn, 1);
        mpLayout->Animate(0);
        updatePartyList(0);
        nw4r::lyt::Pane* commentPane = mpLayout->GetRootPane()->FindPaneByName("txt_comment", 1);
        if (commentPane != nullptr) static_cast<nw4r::lyt::TextBox*>(commentPane)->SetTagProcessor(mTagProcessor);
        char* valueText = BdatGetStrByTableKey("MNU_item", "name", 5);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_buyvalue01", valueText, nullptr);
        char* sortText = BdatGetStrByTableKey("MNU_item", "name", 4);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soattit", sortText, nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", "", nullptr);
        // Picture of the button for the sort menu.
        const char* column = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
        u16 picture = BdatGetU16ByTableKey("MNU_kyeassign", column, 0x49);
        char* tplName = MakeTplNameSysFile(picture);
        nw4r::lyt::ArcResourceAccessor* commonArc = CUICfManager::getArcResourceAccessor();
        TPLPalette* buttonTex = static_cast<TPLPalette*>(commonArc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, tplName, nullptr));
        if (buttonTex != nullptr) {
            PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", buttonTex);
            u16 width = buttonTex->descriptorArray->textureHeader->width;
            u16 height = buttonTex->descriptorArray->textureHeader->height;
            nw4r::lyt::Pane* buttonPane = mpLayout->GetRootPane()->FindPaneByName("pic_soatbtn", 1);
            if (buttonPane != nullptr) buttonPane->SetSize(nw4r::lyt::Size(width, height));
        }
        // The value is only shown when the player sells or exchanges.
        if (mMode != ITEM_GRID_SELL) {
            nw4r::lyt::Pane* valueCaptionPane = mpLayout->GetRootPane()->FindPaneByName("txt_buyvalue01", 1);
            valueCaptionPane->SetVisible(false);
            if (mMode != ITEM_GRID_EXCHANGE) {
                nw4r::lyt::Pane* valuePane = mpLayout->GetRootPane()->FindPaneByName("txt_buyvalue02", 1);
                valuePane->SetVisible(false);
            }
        }
        nw4r::lyt::Pane* lastHolePane = mpLayout->GetRootPane()->FindPaneByName("pic_pghole10", 1);
        mPageHoleBasePos = lastHolePane->GetTranslate();
        itemBoxGrid_tabLayoutBlack = PaneGetTevColorByName(mpLayout, "pic_tbbcof01", 0);
        itemBoxGrid_tabLayoutWhite = PaneGetTevColorByName(mpLayout, "pic_tbbcof01", 1);
        // The other colours take the alpha of the layout.
        itemBoxGrid_tabOtherBlack.a = itemBoxGrid_tabLayoutBlack.a;
        itemBoxGrid_tabOtherWhite.a = itemBoxGrid_tabLayoutWhite.a;
        itemBoxGrid_tabEquipBlack.a = itemBoxGrid_tabLayoutBlack.a;
        itemBoxGrid_tabEquipWhite.a = itemBoxGrid_tabLayoutWhite.a;
        itemBoxGrid_tabColor2Black.a = itemBoxGrid_tabLayoutBlack.a;
        itemBoxGrid_tabColor2White.a = itemBoxGrid_tabLayoutWhite.a;
        itemBoxGrid_tabColor3Black.a = itemBoxGrid_tabLayoutBlack.a;
        itemBoxGrid_tabColor3White.a = itemBoxGrid_tabLayoutWhite.a;
        mCur07 = CCur07(mArcResAcc);
        mCur07.initLayout();
        mCur09 = CCur09(mArcResAcc);
        mCur09.initLayout();
        // The two arrows beside the pages.
        mCur09.SetTwoPanes(nw4r::math::VEC3(368.0f, -68.0f, 0.0f), nw4r::math::VEC3(-56.0f, -68.0f, 0.0f));
        mCur18 = CCur18(CUICfManager::getArcResourceAccessor());
        mCur18.initLayout();
        mCur16 = CCur16(mArcResAcc);
        mCur16.initLayout();
        mCur11 = CCur11(mArcResAcc);
        mCur11.initLayout();
        mPresentWin.init(mArcResAcc);
        mSubMenu.initLayout(mArcResAcc);
        nw4r::lyt::Pane* cellTextPane = mpLayout->GetRootPane()->FindPaneByName("txt_num01", 1);
        itemBoxGrid_cellTextBlack = PaneGetTevColor(cellTextPane, 0);
        itemBoxGrid_cellTextWhite = PaneGetTevColor(cellTextPane, 1);
        itemBoxGrid_gemSlotMarkBlack.a = itemBoxGrid_cellTextBlack.a;
        itemBoxGrid_gemSlotMarkWhite.a = itemBoxGrid_cellTextWhite.a;
        itemBoxGrid_fixedGemMarkBlack.a = itemBoxGrid_cellTextBlack.a;
        itemBoxGrid_fixedGemMarkWhite.a = itemBoxGrid_cellTextWhite.a;
        char* buttonText = BdatGetStrByTableKey("MNU_item", "name", 7);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_button00", buttonText, nullptr);
        if (mMode != ITEM_GRID_GAME_CLEAR) {
            nw4r::lyt::Pane* confirmPane = mpLayout->GetRootPane()->FindPaneByName("nul_button", 1);
            confirmPane->SetVisible(false);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_button00", "", nullptr);
        }
        // In the exchange, colour the value when a party member has a skill that raises it.
        if (mMode == ITEM_GRID_EXCHANGE) {
            cf::CActorParamSkillTable* skills;
            u8 partyCount = getPartyCount();
            for (u8 j = 0; j < partyCount; j++) {
                skills = &cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(j))->mSkillTable;
                if (skills->TestBit(cf::SKILL_EXCHANGE_VALUE_UP) || skills->TestBit(cf::SKILL_PRICE_UP)) {
                    CColorS10 black = PaneGetTevColorByName(mpLayout, "txt_buyvalue02", 0);
                    CColorS10 white = PaneGetTevColorByName(mpLayout, "txt_buyvalue02", 1);
                    black.r = 0;
                    black.g = 0;
                    black.b = 0;
                    white.r = 70;
                    white.g = 180;
                    white.b = 255;
                    PaneSetTevColorsByName(mpLayout, "txt_buyvalue02", &black, &white);
                    break;
                }
            }
        }
        OnFileLoaded();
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
        OnFileLoaded();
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
        OnFileLoaded();
        mItemBdatFile = nullptr;
        return true;
    }
    if (mMesBdatFile == pEventFile->mFileHandle) {
        u8* data = mMesBdatFile->getData();
        mMesBdat = data;
        if (CBdat::getInstance()->getFP("MNU_skill") == nullptr)
            CBdat::setBdatEntry(5, mMesBdat);
        itemBoxGrid_skillTextTable = CBdat::getFP("MNU_skill");
        OnFileLoaded();
        mMesBdatFile = nullptr;
        return true;
    }
    return false;
}

