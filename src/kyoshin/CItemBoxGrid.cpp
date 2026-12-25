// Auto-scaffolded catalog TU for kyoshin/CItemBoxGrid
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"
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
#include "kyoshin/CUICfManager_Res.hpp"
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
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate
#include "kyoshin/CTitleAHelp.hpp"  // setGXColorS10 (defined in CTitleAHelp.cpp)
#include "kyoshin/CTagProcessorBase.hpp"
#include "kyoshin/CFlagBuffer.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// Retail helper forms used by this TU (kept out of CItemBoxGrid.hpp: owners
// that also include CItemBoxInfo.hpp declare them with other parameter types).




// .sbss 0x80664488: the sixteen cursor/label colour quads owned by this TU.
CColorS10 itemBoxGrid_slotLabelNeutralTop(0);
CColorS10 itemBoxGrid_slotLabelNeutralBottom(0);
CColorS10 itemBoxGrid_slotLabelUpTop(0x79, 0x49, 0x07, 0x00);
CColorS10 itemBoxGrid_slotLabelUpBottom(0xED, 0xCD, 0x83, 0x00);
CColorS10 itemBoxGrid_slotLabelDownTop(0x1A, 0x43, 0x53, 0x00);
CColorS10 itemBoxGrid_slotLabelDownBottom(0xC4, 0xE8, 0xEB, 0x00);
CColorS10 itemBoxGrid_slotValueNeutralTop(0x74, 0x54, 0x1D, 0x00);
CColorS10 itemBoxGrid_slotValueNeutralBottom(0xD5, 0xB9, 0x78, 0x00);
CColorS10 itemBoxGrid_slotValueUpTop(0x3D, 0x68, 0x78, 0x00);
CColorS10 itemBoxGrid_slotValueUpBottom(0xC4, 0xE8, 0xEB, 0x00);
CColorS10 itemBoxGrid_shopLabelNeutralTop(0);
CColorS10 itemBoxGrid_shopLabelNeutralBottom(0);
CColorS10 itemBoxGrid_shopLabelSelectedTop(0x12, 0xA3, 0xE7, 0x00);
CColorS10 itemBoxGrid_shopLabelSelectedBottom(0xFF, 0xFF, 0xFF, 0x00);
CColorS10 itemBoxGrid_shopValueSelectedTop(0xB3, 0x09, 0xC0, 0x00);
CColorS10 itemBoxGrid_shopValueSelectedBottom(0xFF, 0xFF, 0xFF, 0x00);
BdatHeader* itemBoxGrid_shopItemTypeTable;
BdatHeader* itemBoxGrid_shopSkillTable;
BdatHeader* itemBoxGrid_shopItemIdTable;
CItemBoxGridFull* CItemBoxGridFull::spInstance;


// Id-pool lists (CQuestItem base, CVisionItem/CArtsBookItem leaves).
CQuestItem::~CQuestItem() {}

// Scan item ids 0x220+ grouped by the category ranges returned by
// getFirstQuestId and register teachable entries: an item qualifies when its
// type-specific name row (base-name key, or the +0xc8 teach key, or a free
// ability slot) equals 2 and the paired look-up key is present, in which
// case PushUniqueItemId pushes the id.
void CQuestItem::Rebuild() {
    BdatHeader* tbl;
    u32 cat;
    u16 id;
    u16 end;
    u8 tp;
    u16 v;
    mCount = 0;
    for (cat = 1; cat < 0x1b; cat++) {
        id = getFirstQuestId((u16)cat);
        if (id == 0) continue;
        end = getFirstQuestId((u16)(cat + 1));
        for (; id < end; id++) {
            tp = getGameFlag(id + FLAG_QUEST);
            if (tp >= 0xFE || tp == 0 || tp == 0xC8) continue;
            tbl = gQuestBdatTables[getQuestMapId(id)];
            if (BdatGetU8Direct(tbl, "type_succ_B1", id)) {
                // Retail pushes the masked lookup value, not the raw item id:
                // each `clrlwi. r4, r3, 16` result feeds PushUniqueItemId's r4.
                #define XB_PUSH(tblArg, key) \
                do { \
                    v = BdatGetU16Direct((tblArg), key, id); \
                    if (v) PushUniqueItemId(v); \
                } while (0)
                if (tp == 1) {
                    // Both lookups are issued before either result is tested.
                    u8 c1 = BdatGetU8Direct(tbl, "type_succ_A1", id);
                    u8 c2 = BdatGetU8Direct(tbl, "type_succ_B1", id);
                    if (c1 == 2) XB_PUSH(tbl, "cnd_succ_A1");
                    if (c2 == 2) XB_PUSH(tbl, "cnd_succ_B1");
                } else if (tp == 0x6f) {
                    if (BdatGetU8Direct(tbl, "type_succ_A2", id) == 2) XB_PUSH(tbl, "cnd_succ_A2");
                } else if (tp == 0x79) {
                    if (BdatGetU8Direct(tbl, "type_succ_A3", id) == 2) XB_PUSH(tbl, "cnd_succ_A3");
                } else if (tp == 0x83) {
                    if (BdatGetU8Direct(tbl, "type_succ_A4", id) == 2) XB_PUSH(tbl, "cnd_succ_A4");
                } else if (tp == 0x70) {
                    if (BdatGetU8Direct(tbl, "type_succ_B2", id) == 2) XB_PUSH(tbl, "cnd_succ_B2");
                } else if (tp == 0x7a) {
                    if (BdatGetU8Direct(tbl, "type_succ_B3", id) == 2) XB_PUSH(tbl, "cnd_succ_B3");
                } else if (tp == 0x84) {
                    if (BdatGetU8Direct(tbl, "type_succ_B4", id) == 2) XB_PUSH(tbl, "cnd_succ_B4");
                }
            } else if (BdatGetU8Direct(tbl, "order_succ_A", id)) {
                // Teach-key dispatch (subset of types).
                if (tp == 1) {
                    if (BdatGetU8Direct(tbl, "type_succ_A1", id) == 2) XB_PUSH(tbl, "cnd_succ_A1");
                } else if (tp == 0x6f) {
                    if (BdatGetU8Direct(tbl, "type_succ_A2", id) == 2) XB_PUSH(tbl, "cnd_succ_A2");
                } else if (tp == 0x79) {
                    if (BdatGetU8Direct(tbl, "type_succ_A3", id) == 2) XB_PUSH(tbl, "cnd_succ_A3");
                } else if (tp == 0x83) {
                    if (BdatGetU8Direct(tbl, "type_succ_A4", id) == 2) XB_PUSH(tbl, "cnd_succ_A4");
                }
            } else {
                // Fallback: no base name and no teach key - check ability slots
                CFlagBuffer* obj = UIWin_BuildFlagBuf(id);
                if (!obj->queryItemAvail(0, 0)) {
                    if (BdatGetU8Direct(tbl, "type_succ_A1", id) == 2) XB_PUSH(tbl, "cnd_succ_A1");
                }
                if (!obj->queryItemAvail(0, 1)) {
                    if (BdatGetU8Direct(tbl, "type_succ_A2", id) == 2) XB_PUSH(tbl, "cnd_succ_A2");
                }
                if (!obj->queryItemAvail(0, 2)) {
                    if (BdatGetU8Direct(tbl, "type_succ_A3", id) == 2) XB_PUSH(tbl, "cnd_succ_A3");
                }
                if (!obj->queryItemAvail(0, 3)) {
                    if (BdatGetU8Direct(tbl, "type_succ_A4", id) == 2) XB_PUSH(tbl, "cnd_succ_A4");
                }
            }
        }
    }
}
// Add id to list if not already present and capacity check passes.
// noinline: RegisterLearnedSkills (and the other callers in this TU) must emit `bl`
// to the retail symbol - the unit builds with -inline and would otherwise
// fold this body into every call site (tripling RegisterLearnedSkills).
void CQuestItem::PushUniqueItemId(u16 id) {
    if (HasSlotIdMatch(id)) return;
    u32 type = BdatGetItemType(id);
    if (type == 12) return;
    mIds[mCount++] = (u16)id;
}

// Search for a matching short id in an array, return 1 if found.
// noinline: retail PushUniqueItemId keeps a `bl HasSlotIdMatch` call; u32 id
// (retail compares the full register, no call-site mask).
int CQuestItem::HasSlotIdMatch(u16 id) {
    u16 count = mCount;
    u16 i = 0;
    while (i < count) {
        if (mIds[i] == id) return 1;
        i++;
    }
    return 0;
}

CVisionItem::CVisionItem() {
}

CVisionItem::~CVisionItem() {
}

void CVisionItem::Rebuild() {
    BdatHeader* bdat = CBdat::getFP("MMU_questeve");
    if (!bdat) return;

    u16 count = (u16)Bdat_GetMaxRow_B1EC(bdat);
    u16 i;
    for (i = 1; i <= count; i++) {
        if (!getGameFlag((u32)(i + FLAG_QUEST_EVENT))) continue;

        u16 quest = BdatGetU16Direct(bdat, "questID", i);
        if (quest) {
            u8 val = getGameFlag(quest + FLAG_QUEST);
            if (val >= 0xFE) continue;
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

// Scan the skill-learn table (::cf::CfBdat::spItmArtsListFileData) for entries 1..count and
// push each one into the list when its per-party table cell has the
// "learned" flag bit set. The cell address is charData + party * 0x49 +
// dialogType * 2; bits at +0xE8/+0xE9 select the check by category.

CArtsBookItem::CArtsBookItem() {
}

CArtsBookItem::~CArtsBookItem() {
}

void CArtsBookItem::Rebuild() {
    BdatHeader* bdat = ::cf::CfBdat::spItmArtsListFileData;
    s32 count = Bdat_GetMaxRow_B1EC(bdat);
    for (u8 i = 1; i <= count; i++) {
        u8 memoryType = BdatGetU8Direct(bdat, "memory_type", i);
        u8 pc = BdatGetU8Direct(bdat, "pc_type", i);
        u8 arts = BdatGetU8Direct(bdat, "get_arts", i);
        u8 slot = BdatGetU8ByTableKey("pc_arts", "idx", arts);
        // Learn state of the art in the character's current arts row.
        cf::CtrlObjectParamEntry* charData = CtrlObjectParam_GetCharEntry(pc);
        cf::CtrlObjectParamArtsState* cell =
            &charData->artsTable.rows[(u8)charData->getCurrentRowKey()].arts[slot];
        switch (memoryType) {
        case 1:
            if (cell->mLevel != 0) {
                PushUniqueItemId(i);
            }
            break;
        case 2:
            if ((cell->mFlags >> 7) & 1) {
                PushUniqueItemId(i);
            }
            break;
        case 3:
            if ((cell->mFlags >> 6) & 1) {
                PushUniqueItemId(i);
            }
            break;
        }
    }
}

// Constructor for the cell grid: the cell array is built through the
// (out-of-line) cell ctor with its default arguments, the metadata bytes and
// the three id-pool lists follow in declaration order, then a blank cell
// temporary is assigned over every cell.
CItemBoxGridFull::CItemBoxGridFull()
    : mCount(0), mCategory(CItemBoxGridFull::ITEM_BOX_CATEGORY_NONE), mPageCount(0), mPageIndex(0) {
    spInstance = this;
    for (u16 i = 0; i < 0x400; i++) {
        entries[i] = CItemBoxGridEntry(-1, 0, 0, 0, 0, 0, 0, 0);
    }
}

// Destructor for the cell grid: clears the active-grid global; the
// CArtsBookItem/CVisionItem members are destroyed after the body.
// -O4,s: retail uses stmw r30/lmw r30 block save (not individual stw).
CItemBoxGridFull::~CItemBoxGridFull() {
    spInstance = NULL;
}


// C linkage: retail exports this helper under its plain address-name symbol.
// C linkage: retail exports this helper under its plain address-name symbol.
void CItemBoxGridFull::PopulateGridEntries(u8 cat, int ownerIdx, u16 refItemId, int valueMode) {
    mCount = 0;
    // Reset the three sub-objects through their vtables (+0x0C method).
    mVisionItems.Rebuild();
    mQuestItems.Rebuild();
    mArtsBookItems.Rebuild();
    // Clear all 0x400 cells to blank entries and stamp the hidden-flag row.
    for (u16 j = 0; j < 0x400; j++) {
        entries[j] = CItemBoxGridEntry(-1, 0, 0, 0, 0, 0, 0, 0);
        mPageRows[j] = 3;
    }
    GridFilter24 filterCopy;
    char nameBuf[32];
    int total = CItemBlock_countKindSlots(cat);
    u16 id = 0;
    GridFilter24 filterBuf = {{2, 4, 5, 6, 7, 8}};
    for (; id < total; id++) {
        CItemData* item = CItem_kindPtr(cat, id);
        if (item == NULL || item->field_00 == 0) continue;
        if (refItemId) {
            u32 refValue = GetScaledItemValue(refItemId, NULL, valueMode);
            if (refValue > GetScaledItemValue(item->field_00 >> 20, item, valueMode)) continue;
        }
        CItemBoxGridEntry* entry = &entries[mCount++];
        entry->id = id;
        if (cat == ITEM_BOX_CATEGORY_CRYSTAL) {
            // A crystal: look for the equipment it is set in, and for a wearer.
            filterCopy = filterBuf;
            for (u8 subCatIdx = 0; subCatIdx < 6; subCatIdx++) {
                u8 subCat = filterCopy.w[subCatIdx];
                u16 subCount = CItemBlock_countKindSlots(subCat);
                for (u16 subId = 0; subId < subCount; subId++) {
                    CItemData* subItem = CItem_kindPtr(subCat, subId);
                    if (subItem != NULL && subItem->field_00 != 0) {
                        int numSlots = CItem_initItemImplInstances(subItem)->getSlotNum(subItem);
                        for (u8 slot = 0; slot < numSlots; slot++) {
                            s16 gemId = CItem_initItemImplInstances(subItem)->getSlotGemId(subItem, slot);
                            if (gemId != -1 && gemId == entry->id) {
                                entry->mEquipped = 2;
                                for (u8 partyIdx = 0; partyIdx < getPartyCount(); partyIdx++) {
                                    cf::CtrlObjectParamEntry* chara =
                                        CtrlObjectParam_GetCharEntry(getPartyPcId(partyIdx));
                                    s16 equipCheck = 0;
                                    switch (subCat) {
                                        case 2: equipCheck = chara->equip.items[5]; break;
                                        case 4: equipCheck = chara->equip.items[0]; break;
                                        case 5: equipCheck = chara->equip.items[1]; break;
                                        case 6: equipCheck = chara->equip.items[2]; break;
                                        case 7: equipCheck = chara->equip.items[3]; break;
                                        case 8: equipCheck = chara->equip.items[4]; break;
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
        } else if (2 <= cat && cat <= 8) {
            if (ownerIdx) {
                BdatHeader* ownerTbl = NULL;
                switch (cat) {
                    case 2: ownerTbl = ::cf::CfBdat::spItmWpnListFileData; break;
                    case 4: ownerTbl = ::cf::CfBdat::spItmEquipListFileData; break;
                    case 5: ownerTbl = ::cf::CfBdat::spItmEquipListFileData; break;
                    case 6: ownerTbl = ::cf::CfBdat::spItmEquipListFileData; break;
                    case 7: ownerTbl = ::cf::CfBdat::spItmEquipListFileData; break;
                    case 8: ownerTbl = ::cf::CfBdat::spItmEquipListFileData; break;
                }
                if (cat == ITEM_BOX_CATEGORY_WEAPON) {
                    sprintf(nameBuf, "equip_pc%d", ownerIdx);
                } else {
                    sprintf(nameBuf, "pc%d", ownerIdx);
                }
                if (BdatGetU8Direct(ownerTbl, nameBuf, BdatGetItemId(item->field_00 >> 20)) == 0) {
                    // The character cannot equip it: take the cell back.
                    entry->id = -1;
                    mCount--;
                    continue;
                }
            }
            for (u8 partyIdx = 0; partyIdx < getPartyCount(); partyIdx++) {
                u8 pc = getPartyPcId(partyIdx);
                cf::CtrlObjectParamEntry* chara = CtrlObjectParam_GetCharEntry(pc);
                s16 equipCheck = 0;
                switch (cat) {
                    case 2: equipCheck = chara->equip.items[5]; break;
                    case 4: equipCheck = chara->equip.items[0]; break;
                    case 5: equipCheck = chara->equip.items[1]; break;
                    case 6: equipCheck = chara->equip.items[2]; break;
                    case 7: equipCheck = chara->equip.items[3]; break;
                    case 8: equipCheck = chara->equip.items[4]; break;
                }
                if (equipCheck == entry->id) {
                    if (pc > 8) entry->mKeep = 1;
                    entry->mEquipped = 1;
                    entry->mMarked = 1;
                    break;
                }
            }
        }
        if (cat != ITEM_BOX_CATEGORY_CRYSTAL && cat != ITEM_BOX_CATEGORY_9) {
            u16 kind = item->field_00 >> 20;
            if (!entry->mKeep) {
                entry->mKeep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "item_keep", kind) != 0;
            }
            entry->mVision = mVisionItems.HasSlotIdMatch(kind);
            entry->mQuest = mQuestItems.HasSlotIdMatch(kind);
            if (cat == ITEM_BOX_CATEGORY_ARTS) {
                u16 artsId = BdatGetItemId(kind);
                entry->mArtsBook = mArtsBookItems.HasSlotIdMatch(artsId);
            }
        }
    }
    // Page count = entries / 30 rounded up, at least one page.
    if (mCategory != cat) {
        u32 cnt = mCount;
        mCategory = cat;
        float fdiv = (float)cnt / 30.0f;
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
    // Equipment, crystals and category 11 have a limited number of slots: mark
    // the slots over the limit and set the visible rows of each page.
    if (cat == ITEM_BOX_CATEGORY_WEAPON || cat == ITEM_BOX_CATEGORY_CRYSTAL || cat == ITEM_BOX_CATEGORY_HEAD ||
        cat == ITEM_BOX_CATEGORY_BODY || cat == ITEM_BOX_CATEGORY_ARM || cat == ITEM_BOX_CATEGORY_WAIST || cat == ITEM_BOX_CATEGORY_LEGG ||
        cat == ITEM_BOX_CATEGORY_11) {
        int cnt = CItemBlock_countKindSlots(cat);
        int cap = CItem_slotCnt(cat);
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


// Convert category to timing value - complex float math
// Compute grid row count.
u8 CItemBoxGridFull::CalcPageCount() {
    u32 val = CItemBlock_countKindSlots(mCategory);
    float f = (float)(s32)val;
    if (f >= 200.0f) return 10;
    float div = f / 30.0f;
    s32 result = (s32)div;
    float frac = div - (float)result;
    if (0.0f != frac) result++;
    return result;
}

// Increment a sub-index counter; wrap to 0 when reaching the limit.
// noinline: retail callers emit `bl` (the unit builds with -inline).
void CItemBoxGridFull::IncGridPageIndex() {
    this->mPageIndex++;
    if (this->mPageIndex >= this->mPageCount) {
        this->mPageIndex = 0;
    }
}

// Decrement a sub-index counter; borrow from the limit field when underflowing.
// noinline: retail callers emit `bl` (the unit builds with -inline).
void CItemBoxGridFull::DecGridPageIndex() {
    this->mPageIndex--;
    if (this->mPageIndex < 0) {
        this->mPageIndex = this->mPageCount - 1;
    }
}

// Lookup the item id stored in a grid cell; -1 when the cell is out of
// range or the referenced item object is invalid.
s16 CItemBoxGridFull::GetCellItemId(u16 idx) {
    s8 base = this->mPageIndex;
    u16 offset = (u16)(base * 0x1e + idx);
    if (offset < this->mCount) {
        CItemData* obj = CItem_kindPtr(this->mCategory, this->entries[offset].id);
        if (obj && obj->field_00) {
            return this->entries[offset].id;
        }
    }
    return -1;
}

// Item sell price for the cell at page*0x1e+idx: 0 when the cell is out of
// range or the referenced item object is invalid. Otherwise the item's base
// price (GetItemBasePrice) scaled by kind type (0xB unchanged, 0xD half, else
// tenth), then multiplied by 100 + the party's skill-0x93 bonus and rounded.
u32 CItemBoxGridFull::GetCellSellPrice(u16 idx) {
    u16 kind;
    cf::CActorParamStatusTable* counters;
    u16 offset = this->mPageIndex * 0x1e + idx;
    if (offset < this->mCount) {
        CItemData* obj = CItem_kindPtr(this->mCategory, this->entries[offset].id);
        if (obj && obj->field_00) {
            kind = obj->field_00 >> 20;
            LookupItemTypeTable(kind);
            u16 type = BdatGetItemType(kind);
            BdatGetItemId(kind);
            u32 price = this->GetItemBasePrice(obj);

            if (type == 0xB) {
                // kind 0xB sells at the base price unchanged
            } else if (type == 0xD) {
                price *= 0.5f;
            } else {
                price *= 0.1f;
            }

            u32 rate = 100;
            u8 partyCount = getPartyCount();
            for (u32 i = 0; (u8)i < partyCount; i++) {
                u8 member = getPartyPcId((u8)i);
                cf::CtrlObjectParamEntry* charData = CtrlObjectParam_GetCharEntry(member);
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

// Item value: base price from GetShopItemValue, then scaled by the party's
// equipment-skill bonus when a concrete item (not a bare kind) is passed.
// The category is a conditional dereference: retail keeps `obj = item ?
// item : 0` and re-tests item for the load, so both branches stay separate.
u32 CItemBoxGridFull::GetScaledItemValue(u16 id, CItemData* item, int reserved) {
    CItemData* obj = item ? item : 0;
    u16 cat;
    if (item) {
        cat = obj->field_00 >> 20;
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
        u8 i;
        for (i = 0; i < partyCount; i++) {
            u8 member = getPartyPcId(i);
            cf::CtrlObjectParamEntry* charData = CtrlObjectParam_GetCharEntry(member);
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
    s8 base = this->mPageIndex;
    u16 offset = (u16)(base * 0x1e + idx);
    if (offset < this->mCount) {
        s16 val = this->entries[offset].id;
        CItemData* obj = CItem_kindPtr(this->mCategory, val);
        if (obj) {
            u32 w = obj->field_00;
            if (w) return w >> 20;
        }
    }
    return 0;
}

// Lookup entry, check category; return obj ptr or 0.
CItemData* CItemBoxGridFull::GetCellItemPtr(u16 idx) {
    s8 base = this->mPageIndex;
    u16 offset = (u16)(base * 0x1e + idx);
    if (offset < this->mCount) {
        s16 val = this->entries[offset].id;
        CItemData* obj = CItem_kindPtr(this->mCategory, val);
        if (obj && obj->field_00) {
            return obj;
        }
    }
    return 0;
}

// Check item entry validity based on category. Categories 4-8 and 2 share
// the equipment-slot scan (slot count via vt+0x30, free-slot probe via
// vt+0x40, equipped-state fetch via vt+0x2C); category 3 collapses the cell's
// state byte to a boolean. -O4,s merges the r29-r31 saves into
// retail's stmw prologue; every failure path reaches the shared return 0.
s8 CItemBoxGridFull::CheckCellState(u16 idx) {
    s8 base = this->mPageIndex;
    u16 offset = (u16)(base * 0x1e + idx);
    if (offset < this->mCount) {
        CItemBoxGridEntry* entry = &this->entries[offset];
        CItemData* obj = CItem_kindPtr(this->mCategory, entry->id);
        if (obj && obj->field_00) {
            // Category dispatch: the equipment scan is shared by cats 2 and 4-8;
            // cats 9 and default share the plain-fail value.
            switch (this->mCategory) {
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_WEAPON:
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_HEAD:
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_BODY:
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_ARM:
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_WAIST:
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_LEGG:
                // Equipment categories: count slots; if none are visible report the
                // cell state flag, otherwise scan for empty-but-equipped slots.
                {
                    u8 n = (u8)CItem_initItemImplInstances(obj)->getSlotNum(obj);
                    if (n != 0) {
                        // Scan slots for ones that are free (-1) but whose equipped
                        // state object reports the equipped flag.
                        for (u8 j = 0; j < n; j++) {
                            if ((s16)CItem_initItemImplInstances(obj)->getSlotGemId(obj, j) == -1) {
                                CItemRec* res =
                                    CItem_initItemImplInstances(obj)->getSlotGem(obj, j);
                                if (res && (res->field_04 & 1)) return -3;
                            }
                        }
                        return -2;
                    }
                    // marked cell: -1, otherwise 0.
                    return entry->mEquipped ? -1 : 0;
                }
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_CRYSTAL:
                // marked cell: -1, otherwise 0.
                return entry->mEquipped ? -1 : 0;
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_9:
                return 0;
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_10:
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_11:
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_12:
            case CItemBoxGridFull::ITEM_BOX_CATEGORY_ARTS:
                return obj->field_06;
            }
        }
    }
    return 0;
}

// Lookup entry, check category; return flag byte 2 (equip kind) or 0.
u8 CItemBoxGridFull::GetCellEquipped(u16 idx) {
    s8 base = this->mPageIndex;
    u16 offset = (u16)(base * 0x1e + idx);
    if (offset < this->mCount) {
        CItemBoxGridEntry* entry = &this->entries[offset];
        CItemData* obj = CItem_kindPtr(this->mCategory, entry->id);
        if (obj && obj->field_00) {
            return entry->mEquipped;
        }
    }
    return 0;
}

// Lookup entry, check category; return flag byte 4 or 0.
int CItemBoxGridFull::GetCellQuest(u16 idx) {
    s8 base = this->mPageIndex;
    u16 offset = (u16)(base * 0x1e + idx);
    if (offset < this->mCount) {
        CItemBoxGridEntry* entry = &this->entries[offset];
        CItemData* obj = CItem_kindPtr(this->mCategory, entry->id);
        if (obj && obj->field_00) {
            return entry->mQuest;
        }
    }
    return 0;
}

// Lookup entry, check category; return flag byte 5 or 0.
int CItemBoxGridFull::GetCellVision(u16 idx) {
    s8 base = this->mPageIndex;
    u16 offset = (u16)(base * 0x1e + idx);
    if (offset < this->mCount) {
        CItemBoxGridEntry* entry = &this->entries[offset];
        CItemData* obj = CItem_kindPtr(this->mCategory, entry->id);
        if (obj && obj->field_00) {
            return entry->mVision;
        }
    }
    return 0;
}

// Lookup entry, check category; return flag byte 3 or 0.
int CItemBoxGridFull::GetCellKeep(u16 idx) {
    s8 base = this->mPageIndex;
    u16 offset = (u16)(base * 0x1e + idx);
    if (offset < this->mCount) {
        CItemBoxGridEntry* entry = &this->entries[offset];
        CItemData* obj = CItem_kindPtr(this->mCategory, entry->id);
        if (obj && obj->field_00) {
            return entry->mKeep;
        }
    }
    return 0;
}

// Lookup a byte from a 10-byte-entry table indexed by (mPageIndex * 0x1e + idx).
// Returns byte at offset 7 within the entry, or 0 if out of bounds.
int CItemBoxGridFull::GetCellOverLimit(u16 idx) {
    s32 tmp = this->mPageIndex * 0x1e + idx;
    u32 offset = (u32)(u16)tmp;
    if (offset < 0x400) {
        return this->entries[offset].mOverLimit;
    }
    return 0;
}

bool CItemBoxGridFull::IsCellMarked(u16 idx) {
    s32 tmp = this->mPageIndex * 0x1e + idx;
    u32 offset = (u32)(u16)tmp;
    if (offset < 0x400) {
        return this->entries[offset].mMarked;
    }
    return 0;
}


// Toggle an entry's flag based on category cap.
void CItemBoxGridFull::ToggleCellMark(u16 idx) {
    u16 offset = (u16)(this->mPageIndex * 0x1e + idx);
    if (offset >= 0x400) return;
    u8 cap;
    CItemBoxGridEntry* entry = &this->entries[offset];
    if (entry->mMarked == 0) {
        cap = (u8)this->GetCategoryCap();
        if (this->CountMarkedCells() >= cap) return;
    }
    entry->mMarked ^= 1;
}

// Count entries with non-zero byte at offset 8 in a 10-byte stride array.
u8 CItemBoxGridFull::CountMarkedCells() {
    u16 count = this->mCount;
    u16 result = 0;
    u16 i;
    for (i = 0; i < count; i++) {
        CItemBoxGridEntry* entry = &this->entries[i];
        if (entry->mMarked != 0) {
            result++;
        }
    }
    return (u8)result;
}

// Return a duration/stride value based on the category byte at offset 0x2802.
u8 CItemBoxGridFull::GetCategoryCap() {
    int cat = this->mCategory;
    switch (cat) {
    case 2:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        return 0x1e;
    case 11:
        return 0x3c;
    default:
        return 0;
    }
}

u8 CItemBoxGridFull::GetPageRows() {
    char off = mPageIndex;
    if (off >= 0x400) return 0;
    return mPageRows[off];
}

// Iterate entries and init item instances.
void CItemBoxGridFull::InitGridItems() {
    u16 i;
    for (i = 0; i < this->mCount; i++) {
        CItemBoxGridEntry* entry = &this->entries[i];
        if (entry->mMarked != 0) continue;
        CItemData* obj = CItem_kindPtr(this->mCategory, entry->id);
        if (!obj || !obj->field_00) continue;
        CItemImpl* inst = CItem_initItemImplInstances(obj);
        inst->clear(obj);
    }
}

// Format the item name of the cell at page*0x1e+idx into the buffer at
// +0x2805 and return it (0 when the cell is empty/invalid). -O4,s
// merges the r29-r31 saves into retail's stmw prologue; both guards fall
// through to the single return 0 before the epilogue.
char* CItemBoxGridFull::FormatCellName(u32 idx) {
    s8 base = mPageIndex;
    u16 offset = (u16)(base * 0x1e + idx);
    if (offset < mCount) {
        u8 cat = mCategory;
        s16 val = entries[offset].id;
        CItemData* obj = CItem_kindPtr(cat, val);
        if (obj && obj->field_00) {
            CItemImpl* inst = CItem_initItemImplInstances(obj);
            const char* name = inst->getName(obj);

            sprintf(mCellName, "%s", name);

            if (mCategory == CItemBoxGridFull::ITEM_BOX_CATEGORY_CRYSTAL) {
                CItemImpl* inst2 = CItem_initItemImplInstances(obj);
                u32 count = inst2->getRank(obj);
                u8 b = (u8)count;
                char* r = BdatTouchStringCell("MNU_item", "name", (u32)(0x1e - (b - 1)));
                sprintf(mCellName, "%s%s", mCellName, r);
            }

            return mCellName;
        }
    }
    return 0;
}

// Format the name of the item at page*0x1e+idx into the buffer at +0x2825
// and return it (0 when the cell is empty/invalid). The category-3 path
// post-processes the name string in place: `$1`/`$2` tags are replaced with
// per-rank slot text (the 7-entry percent_* key table is copied to
// the stack and indexed by the item's vtable+0x08 byte).
char* CItemBoxGridFull::FormatCellItemName(u16 idx) {
    u16 offset = (u16)(mPageIndex * 0x1e + idx);
    if (offset < mCount) {
        CItemData* item = CItem_kindPtr(mCategory, entries[offset].id);
        if (item != NULL && item->field_00 != 0) {

            if (item->IsKind9State2()) {
                CItemImpl* inst = CItem_initItemImplInstances(item);
                u32 v = inst->isCylinder(item);
                const char* table = "MNU_item";
                const char* column = "name";
                int sel = 0x9d;
                if ((u16)v != 0) sel = 0x9e;
                char* msg = BdatTouchStringCell(table, column, sel);
                sprintf(mCellComment, "%s", msg);
            } else if (item->IsKind9State3()) {
                char* msg = BdatTouchStringCell("MNU_item", "name", 0x9c);
                sprintf(mCellComment, "%s", msg);
            } else {
            u16 itemId = item->field_00 >> 20;
            if (mCategory == CItemBoxGridFull::ITEM_BOX_CATEGORY_CRYSTAL) {
                BdatHeader* skills = ::cf::CfBdat::spBtlSkillListFileData;
                u16 skill = CItem_initItemImplInstances(item)->getSkillId(item);
                u8 rank = CItem_initItemImplInstances(item)->getRank(item);
                char tailBuf[0x80];
                char buf[0x20];
                char tmp[0x20];
                sprintf(buf, "%d", CItem_initItemImplInstances(item)->getSkillValue(item));
                u8 fmt = BdatGetU8Direct(skills, "rvs_type", (u16)skill);
                sprintf(mCellComment, "%s", BdatGetPtrDirect(skills, "rvs_caption", (u16)skill));
                u8 spaced = IsPercentSpacedLanguage();
                char* scan = mCellComment;
                while (*scan) {
                    if (*scan == '$') {
                        memset(tmp, 0, sizeof(tmp));
                        switch (*++scan) {
                        case '1':
                            scan++;
                            switch (fmt) {
                                case 1: sprintf(tmp, "<col=red>%s<col=def2>", buf); break;
                                case 2: sprintf(tmp, "<col=red>%s<col=def2>", buf); break;
                                case 3:
                                    if (spaced) sprintf(tmp, "<col=red>%s %%<col=def2>", buf);
                                    else sprintf(tmp, "<col=red>%s%%<col=def2>", buf);
                                    break;
                                case 4:
                                    if (spaced) sprintf(tmp, "<col=red>%s %%<col=def2>", buf);
                                    else sprintf(tmp, "<col=red>%s%%<col=def2>", buf);
                                    break;
                            }
                            break;
                        case '2': {
                            // The rank's percent column.
                            scan++;
                            const char* columns[7] = { "", "percent_E", "percent_D", "percent_C",
                                                       "percent_B", "percent_A", "percent_S" };
                            u8 r = BdatGetU8Direct(skills, columns[rank], (u16)skill);
                            if (spaced) sprintf(tmp, "<col=red>%d %%<col=def2>", r);
                            else sprintf(tmp, "<col=red>%d%%<col=def2>", r);
                            break;
                        }
                        }
                        // Splice the text over the two-char tag: back up the tail,
                        // write the text, then restore the tail after it.
                        u32 len = 0;
                        while (tmp[len++] != '\0') {}
                        sprintf(tailBuf, "%s", scan);
                        scan -= 2;
                        sprintf(scan, "%s", tmp);
                        scan += len - 1;
                        sprintf(scan, "%s", tailBuf);
                    } else if ((0x81 <= *scan && *scan <= 0x9F) || (0xE0 <= *scan && *scan <= 0xEF)) {
                        scan += 2;
                    } else {
                        scan += 1;
                    }
                }
            } else {
                // itemBoxGrid_shopItemTypeTable/0C are single pointer variables (not arrays):
                // retail loads 0C first, then overrides with 08 when the category is
                // in range or exactly 2.
                BdatHeader* table = itemBoxGrid_shopSkillTable;
                if ((((u32)mCategory + 0xFC) & 0xFF) <= 5 ||
                    mCategory == CItemBoxGridFull::ITEM_BOX_CATEGORY_WEAPON) table = itemBoxGrid_shopItemTypeTable;
                u16 v = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "comment", itemId);
                sprintf(mCellComment, "%s", BdatGetPtrDirect(table, "comment", v));
            }
            }
            return mCellComment;
        }
    }
    return NULL;
}

// Forward declarations for sort helpers defined later in this file.

// Re-sort the grid after its contents changed: sort by the category's base
// key, then apply the sequence its sort setting v (CItemBlock_getFlag120EC)
// selects. Categories 2 and 3, the five armor slots (4-8) and 9-13 each have
// their own table; 0 and 1 have none.
void CItemBoxGridFull::ResortGridEntries() {
    this->SortGridEntries(this->mCategory);
    u8 v = (u8)CItemBlock_getFlag120EC(this->mCategory);
    switch (this->mCategory) {
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_WEAPON:
        this->SortByItemU16();
        switch (v) {
        case 1:
            this->SortByEquipAsc();
            this->SortByItemVf30();
            this->SortGridByValue();
            this->SortGridBySlotStatus();
            break;
        case 2:
            this->SortByEquipAsc();
            this->SortByItemVf30();
            this->SortGridByValue();
            this->SortGridByAttLev();
            this->SortGridBySlotStatus();
            break;
        case 3:
            this->SortByEquipAsc();
            this->SortByItemVf30();
            this->SortGridByValue();
            this->SortGridByGrdRate();
            this->SortGridBySlotStatus();
            break;
        case 4:
            this->SortGridByValue();
            this->SortByItemVf30();
            this->SortByEquipDesc();
            this->SortGridBySlotStatus();
            break;
        case 5:
            this->SortGridByValue();
            this->SortByItemVf30();
            this->SortByEquipAsc();
            this->SortGridBySlotStatus();
            break;
        case 6:
            this->SortByPriceDesc();
            break;
        }
        break;
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_HEAD:
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_BODY:
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_ARM:
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_WAIST:
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_LEGG:
        this->SortByItemU16();
        switch (v) {
        case 1:
            this->GroupByCapKey(1);
            this->GroupByCapKey(2);
            this->GroupByCapKey(3);
            this->SortByEquipAsc();
            this->SortByItemVf30();
            this->SortByCapKeyAsc();
            break;
        case 2:
            this->GroupByCapKey(1);
            this->GroupByCapKey(2);
            this->GroupByCapKey(3);
            this->SortByEquipAsc();
            this->SortByItemVf30();
            this->SortByCapKey2Asc();
            break;
        case 3:
            this->SortByEquipAsc();
            this->SortByItemVf30();
            this->SortByCapKeyAsc();
            this->GroupByCapKey(3);
            this->GroupByCapKey(2);
            this->GroupByCapKey(1);
            break;
        case 4:
            this->SortByEquipAsc();
            this->SortByItemVf30();
            this->SortByCapKeyAsc();
            this->GroupByCapKey(3);
            this->GroupByCapKey(1);
            this->GroupByCapKey(2);
            break;
        case 5:
            this->SortByEquipAsc();
            this->SortByItemVf30();
            this->SortByCapKeyAsc();
            this->GroupByCapKey(2);
            this->GroupByCapKey(1);
            this->GroupByCapKey(3);
            break;
        case 6:
            this->GroupByCapKey(1);
            this->GroupByCapKey(2);
            this->GroupByCapKey(3);
            this->SortByCapKeyAsc();
            this->SortByEquipAsc();
            this->SortByItemVf30();
            this->SortByCapKeyDesc();
            break;
        case 7:
            this->GroupByCapKey(1);
            this->GroupByCapKey(2);
            this->GroupByCapKey(3);
            this->SortByCapKeyAsc();
            this->SortByItemVf30();
            this->SortByEquipDesc();
            break;
        case 8:
            this->GroupByCapKey(1);
            this->GroupByCapKey(2);
            this->GroupByCapKey(3);
            this->SortByCapKeyAsc();
            this->SortByItemVf30();
            this->SortByEquipAsc();
            break;
        case 9:
            this->SortByPriceDesc();
            break;
        }
        break;
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_CRYSTAL:
        switch (v) {
        case 0:
            this->SortByItemU16();
            break;
        case 1:
            this->SortByItemVf90();
            this->SortGridEntries(this->mCategory);
            this->SortByItemVf08();
            break;
        case 2:
            this->SortGridEntries(this->mCategory);
            this->SortByItemVf90();
            this->SortByItemVf08();
            this->GroupBySlotAlt(2);
            this->GroupBySlotAlt(0);
            this->GroupBySlotAlt(1);
            break;
        case 3:
            this->SortGridEntries(this->mCategory);
            this->SortByItemVf90();
            this->SortByItemVf08();
            this->GroupBySlotAlt(1);
            this->GroupBySlotAlt(0);
            this->GroupBySlotAlt(2);
            break;
        case 4:
            this->SortGridEntries(this->mCategory);
            this->SortByItemVf90();
            this->SortByItemVf08();
            this->GroupBySlotAlt(2);
            this->GroupBySlotAlt(1);
            this->GroupBySlotAlt(0);
            break;
        case 5:
            this->GroupBySlotAlt(2);
            this->GroupBySlotAlt(1);
            this->GroupBySlotAlt(0);
            this->SortByItemVf90();
            this->SortByItemVf08();
            this->SortGridEntries(this->mCategory);
            this->GroupBySlotStat(1);
            break;
        case 6:
            this->GroupBySlotAlt(2);
            this->GroupBySlotAlt(1);
            this->GroupBySlotAlt(0);
            this->SortByItemVf90();
            this->SortByItemVf08();
            this->SortGridEntries(this->mCategory);
            this->GroupBySlotStat(2);
            break;
        case 7:
            this->GroupBySlotAlt(2);
            this->GroupBySlotAlt(1);
            this->GroupBySlotAlt(0);
            this->SortByItemVf90();
            this->SortByItemVf08();
            this->SortGridEntries(this->mCategory);
            this->GroupBySlotStat(3);
            break;
        case 8:
            this->GroupBySlotAlt(2);
            this->GroupBySlotAlt(1);
            this->GroupBySlotAlt(0);
            this->SortByItemVf90();
            this->SortByItemVf08();
            this->SortGridEntries(this->mCategory);
            this->GroupBySlotStat(4);
            break;
        case 9:
            this->GroupBySlotAlt(2);
            this->GroupBySlotAlt(1);
            this->GroupBySlotAlt(0);
            this->SortByItemVf90();
            this->SortByItemVf08();
            this->SortGridEntries(this->mCategory);
            this->GroupBySlotStat(5);
            break;
        case 10:
            this->GroupBySlotAlt(2);
            this->GroupBySlotAlt(1);
            this->GroupBySlotAlt(0);
            this->SortByItemVf90();
            this->SortByItemVf08();
            this->SortGridEntries(this->mCategory);
            this->GroupBySlotStat(6);
            break;
        case 11:
            this->SortByPriceDesc();
            break;
        }
        break;
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_9:
        switch (v) {
        case 0:
            this->SortByItemU16();
            break;
        case 1:
            this->SortByItemVf08();
            break;
        case 2:
            this->SortByItemVf08();
            this->SortGridEntries(this->mCategory);
            break;
        case 3:
            this->SortByItemU16();
            this->SortByPriceDesc();
            break;
        }
        break;
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_10:
        this->SortByItemU16();
        switch (v) {
        case 1:
            this->SortByKindNameD();
            break;
        case 2:
            this->SortByItemByte6();
            break;
        case 3:
            this->SortByCellFlags();
            break;
        case 4:
            this->SortByPriceDesc();
            break;
        }
        break;
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_11:
        this->SortByItemU16();
        switch (v) {
        case 1:
            this->SortByItemByte6();
            break;
        case 2:
            this->SortByCellFlags();
            break;
        case 3:
            this->SortByPriceDesc();
            break;
        }
        break;
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_12:
        if (v == 0) {
            this->SortByItemU16();
        }
        break;
    case CItemBoxGridFull::ITEM_BOX_CATEGORY_ARTS:
        switch (v) {
        case 0:
            this->SortByItemU16();
            break;
        case 1:
            this->GroupByKindName(3);
            this->GroupByKindName(2);
            this->GroupByKindName(1);
            this->SortGridByMsgKeyDesc();
            this->SortByArtsBookDesc();
            break;
        case 2:
            this->GroupByKindName(3);
            this->GroupByKindName(2);
            this->GroupByKindName(1);
            this->SortGridByMsgKeyDesc();
            this->SortByArtsBookAsc();
            break;
        case 3:
            this->SortByItemU16();
            this->SortByPriceDesc();
            break;
        }
        break;
    }
}

// Clear inactive entries (flag byte 8 set) and compact the grid: bubble
// passes swap every still-empty (-1 id) cell toward the front. Afterwards,
// when the entry count changed, recompute the row count (entries per row /
// rounded up) and reset the page index.
void CItemBoxGridFull::CompactGridEntries() {
    u16 i;
    u16 count = mCount;
    for (i = 0; i < count; i++) {
        CItemBoxGridEntry* e = &entries[i];
        if (e->mMarked) {
            *e = CItemBoxGridEntry(-1, 0, 0, 0, 0, 0, 0, 0);
            mCount--;
        }
    }
    for (u16 pass = 0; pass < 0x3FF; pass++) {
        u32 swapped = 0;
        for (u16 j = 0; j < 0x3FF - pass; j++) {
            CItemBoxGridEntry* e1 = &entries[j];
            CItemBoxGridEntry* e2 = &entries[j + 1];
            // Only an empty (-1) cell followed by a non-empty one swaps.
            if ((e1->id != -1) >= (e2->id != -1)) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (swapped == 0) break;
    }
    if (count != this->mCount) {
        // Row count = entries/row rounded up; page index resets.
        u32 cnt = this->mCount;
        float fdiv = (float)cnt / 30.0f;
        int rows = (int)fdiv;
        float frac = fdiv - (float)rows;
        if (0.0f != frac) rows++;
        this->mPageCount = (u8)rows;
        if (!(u8)rows) this->mPageCount = 1;
        this->mPageIndex = 0;
    }
}



// name-guess: price factor of a crystal's rank. Inline: the table stands once in the
// file, at this place in .rodata, for all its uses.
inline float getCrystalRankRate(u8 rank) {
    float rates[7] = {0.0f, 1.0f, 1.2f, 1.5f, 1.8f, 2.0f, 2.5f};
    return rates[rank];
}

// Base price of an item, scaled by its kind type:
// - type 3: price row keyed by the +0x54 slot value, scaled by the
//   rank rate indexed by the +0x08 slot value.
// - type 9: per-slot price rows are accumulated over up to 4 slots (each
//   scaled by a fresh copy of the table row), then the sum is scaled by
//   0x67F38; the common tail applies an extra x10.
// - types 2..8: price row scaled by 0x67F78 + 0x67F7C per slot count.
// - anything else: plain price row lookup.
u32 CItemBoxGridFull::GetItemBasePrice(CItemData* item) {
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
        // Round down to a multiple of ten.
        result *= 0.1f;
        result *= 10;
    } else if (2 <= type && type <= 8) {
        result = BdatGetU16Direct(LookupItemTypeTable(kind), "money", key);
        u8 count = CItem_initItemImplInstances(item)->getSlotNum(item);
        float scale = 1.0f;
        while (count-- != 0) scale += 0.2f;
        result *= scale;
    } else {
        result = BdatGetU16Direct(LookupItemTypeTable(kind), "money", key);
    }
    return result * 10;
}

// Item value used for shop buy/sell comparisons. Kind/type split mirrors
// GetItemBasePrice: type 3 prices off the +0x54 slot row scaled by the
// rank rate indexed by the +0x08 slot (or, for bare kinds, the
// name-table lookups); type 9 values at 0; types 2-8 price off the row
// scaled by 0x67F78 + 0x67F7C per slot; everything else is the plain row.
// Result is always x10.
s32 CItemBoxGridFull::GetShopItemValue(u16 id, CItemData* item) {
    CItemData* obj = item ? item : 0;
    u16 kind;
    u32 rank;
    u32 result = 0;
    if (item) kind = obj->mWord.mId;
    else kind = id;
    u16 type;
    if (item) type = obj->mWord.mKind;
    else type = BdatGetItemType(kind);
    u16 key = BdatGetItemId(kind);
    if (type == 3) {
        if (item) key = obj->getSkillId();
        if (item) rank = obj->getRank();
        else rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", (u16)kind);
        u32 price = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "money", key);
        float rate = getCrystalRankRate(rank);
        result = price * rate;
    } else if (type == 9) {
        // result stays 0
    } else if (2 <= type && type <= 8) {
        BdatHeader* table = LookupItemTypeTable((u16)kind);
        result = BdatGetU16Direct(table, "money", key);
        u8 count = item ? CItem_initItemImplInstances(obj)->getSlotNum(obj)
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
    u32 i;
    for (i = 0; (u16)i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; (u16)j < this->mCount - 1 - (u16)i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            u16 kind2;
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            if (mode == 3) {
                // Compare (u16) inst->vf54(item) keys; obj2's chain runs first.
                u16 key2 = CItem_initItemImplInstances(obj2)->getSkillId(obj2);
                u16 key1 = CItem_initItemImplInstances(obj1)->getSkillId(obj1);
                if ((u16)key1 > (u16)key2) {
                    CItemBoxGridEntry::Swap(*e1, *e2);
                    swapped = 1;
                }
            } else if (mode == 9) {
                u32 a = obj1->IsKind9State2();
                u32 b = obj2->IsKind9State2();
                // A non-zero vf80 result zeroes that side's key.
                if ((u16)CItem_initItemImplInstances(obj1)->isCylinder(obj1) != 0) a = 0;
                if ((u16)CItem_initItemImplInstances(obj2)->isCylinder(obj2) != 0) b = 0;
                if (a != 0 || b != 0) {
                    if (a > b) {
                        CItemBoxGridEntry::Swap(*e1, *e2);
                        swapped = 1;
                    }
                } else {
                    // Both keys zeroed: tie-break on flag-byte-7 bits 2..7.
                    CItemData* v1 = obj1;
                    CItemData* v2 = obj2;
                    if ((u32)(v1->field_07 >> 2 & 0x3f) > (u32)(v2->field_07 >> 2 & 0x3f)) {
                        CItemBoxGridEntry::Swap(*e1, *e2);
                        swapped = 1;
                    }
                }
            } else {
                CItemData* v1 = obj1;
                CItemData* v2 = obj2;
                int key1;
                kind2 = v2->field_00 >> 20;
                key1 = BdatGetItemId(v1->field_00 >> 20);
                if (key1 > BdatGetItemId(kind2)) {
                    CItemBoxGridEntry::Swap(*e1, *e2);
                    swapped = 1;
                }
            }
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries ascending by the item object's +4 value. The two
// item lookups (CItem_kindPtr) gate the swap.
void CItemBoxGridFull::SortByItemU16() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            if (obj1->mHalf04 <= obj2->mHalf04) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries by item price (GetItemBasePrice). The value calls
// evaluate item j+1 before item j (locals force the call order), matching
// retail's sequence; the 3-slot temp shuffle is the same shape as
// SortByItemU16. Swap when the first item's price is strictly lower.
void CItemBoxGridFull::SortByPriceDesc() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u32 v2 = this->GetItemBasePrice(obj2);
            u32 v1 = this->GetItemBasePrice(obj1);
            if (v1 >= v2) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries by kind-name sort key: each item's kind
// (word>>20) is mapped through BdatGetItemId to a short id, which is
// looked up in the message table (::cf::CfBdat::spItmCollectListFileData) with the "name" key
// string; swap when the byte keys differ (descending). Same 3-slot temp
// shuffle shape as SortByItemU16.
void CItemBoxGridFull::SortByKindNameD() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u32 w1 = obj1->field_00;
            u16 k1 = BdatGetItemId(w1 >> 20);
            u32 w2 = obj2->field_00;
            u16 k2 = BdatGetItemId(w2 >> 20);
            u8 c1 = BdatGetU8Direct(::cf::CfBdat::spItmCollectListFileData, "type", k1 & 0xFFFF);
            u8 c2 = BdatGetU8Direct(::cf::CfBdat::spItmCollectListFileData, "type", k2 & 0xFFFF);
            if ((u32)c1 <= (u32)c2) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries descending by the item object's +6 byte (swap when
// the first is strictly smaller). Same temp-shuffle shape as SortByItemU16.
void CItemBoxGridFull::SortByItemByte6() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            if (obj1->field_06 >= obj2->field_06) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Two-pass bubble sort: pass 1 orders entries ascending by flag byte 5
// (mVision), pass 2 by flag byte 4 (mQuest). Each pass swaps adjacent
// pairs while the earlier entry's byte is strictly smaller, stopping early
// when a pass makes no swap.
void CItemBoxGridFull::SortByCellFlags() {
    u32 i;
    for (i = 0; (u16)i < this->mCount - 1; i++) {
        u32 i16 = (u16)i;
        int swapped = 0;
        u32 j;
        for (j = 0; (u16)j < this->mCount - 1 - (s32)i16; j++) {
            CItemBoxGridEntry* e1 = &this->entries[(u16)j];
            CItemBoxGridEntry* e2 = &this->entries[(u16)j + 1];
            if ((u32)e1->mVision < (u32)e2->mVision) {
                CItemBoxGridEntry::Swap(*e1, *e2);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
    for (u32 i = 0; (u16)i < this->mCount - 1; i++) {
        u32 i16 = (u16)i;
        int swapped = 0;
        u32 j;
        for (j = 0; (u16)j < this->mCount - 1 - (s32)i16; j++) {
            CItemBoxGridEntry* e1 = &this->entries[(u16)j];
            CItemBoxGridEntry* e2 = &this->entries[(u16)j + 1];
            if ((u32)e1->mQuest < (u32)e2->mQuest) {
                CItemBoxGridEntry::Swap(*e1, *e2);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Bubble sort entries descending by byte at offset 6. Three 12-byte-strided
// stack scratch buffers reproduce retail's sp+8/0x14/0x20 copy shuffle.
// -O4,s merges the r26-r31 saves into retail's stmw prologue.
void CItemBoxGridFull::SortByArtsBookDesc() {
    /* grid base viewed as entries/mCount (see CItemBoxGridFull). */
    u32 i;
    for (i = 0; (u16)i < this->mCount - 1; i++) {
        int swapped = 0;
        u32 j;
        for (j = 0; (u16)j < this->mCount - 1 - (u16)i; j++) {
            u16 jj = (u16)j;
            CItemBoxGridEntry* e1 = &this->entries[jj];
            CItemBoxGridEntry* e2 = &this->entries[jj + 1];
            if (e1->mArtsBook > e2->mArtsBook) {
                CItemBoxGridEntry::Swap(*e1, *e2);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Bubble sort entries ascending by byte at offset 6 (mirror of
// SortByArtsBookDesc with the comparison inverted).
void CItemBoxGridFull::SortByArtsBookAsc() {
    /* grid base viewed as entries/mCount (see CItemBoxGridFull). */
    u32 i;
    for (i = 0; (u16)i < this->mCount - 1; i++) {
        int swapped = 0;
        u32 j;
        for (j = 0; (u16)j < this->mCount - 1 - (u16)i; j++) {
            u16 jj = (u16)j;
            CItemBoxGridEntry* e1 = &this->entries[jj];
            CItemBoxGridEntry* e2 = &this->entries[jj + 1];
            if (e1->mArtsBook < e2->mArtsBook) {
                CItemBoxGridEntry::Swap(*e1, *e2);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries ascending by the item instance's vtable+0x08
// slot value (u16). v2 (item j+1) is evaluated before v1 to match retail's
// call order; the 3-slot temp shuffle is the same shape as SortByItemU16.
void CItemBoxGridFull::SortByItemVf08() {
    CItemData* obj2;
    u16 v2;
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            obj2 = CItem_kindPtr(this->mCategory, e2->id);
            v2 = obj2->getRank();
            u16 v1;
            v1 = obj1->getRank();
            if (v1 >= v2) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries so items whose slot-status name lookup matches
// `target` group at the front: an adjacent pair (j, j+1) is swapped when
// entry j+1's key byte equals target but entry j's does not. Key = each
// item's vtable+0x54 slot status, looked up in the message table
// (::cf::CfBdat::spBtlSkillListFileData) with the "name" key at +0x217.
void CItemBoxGridFull::GroupBySlotStat(u32 target) {
    u32 i;
    for (i = 0; (u16)i < this->mCount - 1; i++) {
        int swapped = 0;
        u32 j;
        for (j = 0; (u16)j < this->mCount - 1 - (u16)i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[(u16)j];
            CItemBoxGridEntry* e2 = &this->entries[(u16)j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u16 v1 = CItem_initItemImplInstances(obj1)->getSkillId(obj1);
            u16 v2 = CItem_initItemImplInstances(obj2)->getSkillId(obj2);
            u8 c1 = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", (u16)v1);
            u8 c2 = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", (u16)v2);
            u32 m1 = c1 == target;
            u32 m2 = c2 == target;
            if (m1 < m2) {
                CItemBoxGridEntry::Swap(*e1, *e2);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries so items whose slot-status name lookup matches
// `target` group at the front (same shape as GroupBySlotStat, key string at
// +0x220).
void CItemBoxGridFull::GroupBySlotAlt(u32 target) {
    u32 i;
    for (i = 0; (u16)i < this->mCount - 1; i++) {
        int swapped = 0;
        u32 j;
        for (j = 0; (u16)j < this->mCount - 1 - (u16)i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[(u16)j];
            CItemBoxGridEntry* e2 = &this->entries[(u16)j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u16 v1 = CItem_initItemImplInstances(obj1)->getSkillId(obj1);
            u16 v2 = CItem_initItemImplInstances(obj2)->getSkillId(obj2);
            u8 c1 = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", (u16)v1);
            u8 c2 = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", (u16)v2);
            u32 m1 = c1 == target;
            u32 m2 = c2 == target;
            if (m1 < m2) {
                CItemBoxGridEntry::Swap(*e1, *e2);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Bubble sort grid entries ascending by item value (GetItemValueFloat), with
// early exit when a pass makes no swaps. The 3-slot temp shuffle at a
// 12-byte stride reproduces retail's sp+8/sp+0x14/sp+0x20 copy sequence;
// v1 must survive the second value call, so it lives in saved f31.
void CItemBoxGridFull::SortGridByValue() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            float v1 = this->GetItemValueFloat(obj1);
            float v2 = this->GetItemValueFloat(obj2);
            if (v1 < v2) {
                char t3[9];
                char t2[9];
                char t1[9];
                CItemBoxGridEntry::Swap(*e1, *e2);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries ascending by the item instance's vtable+0x30
// slot value (u16). v2 is evaluated first, matching retail's call order;
// same 3-slot temp shuffle shape as SortByItemU16.
void CItemBoxGridFull::SortByItemVf30() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u16 v2 = CItem_initItemImplInstances(obj2)->getSlotNum(obj2);
            u16 v1 = CItem_initItemImplInstances(obj1)->getSlotNum(obj1);
            if (v1 >= v2) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries ascending by HasEquippedSlot slot status (swap when
// item j's value is strictly lower). Same 3-slot temp shuffle shape as
// SortByItemU16.
void CItemBoxGridFull::SortByEquipAsc() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u32 v1 = this->HasEquippedSlot(obj1);
            u32 v2 = this->HasEquippedSlot(obj2);
            if (v1 >= v2) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries descending by HasEquippedSlot slot status (swap when
// item j's value is strictly higher). Same 3-slot temp shuffle shape as
// SortByItemU16.
void CItemBoxGridFull::SortByEquipDesc() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u32 v1 = this->HasEquippedSlot(obj1);
            u32 v2 = this->HasEquippedSlot(obj2);
            if (v1 <= v2) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Bubble sort grid entries by FindKindPoolIdx slot status, ascending (swap
// when entry j's status is strictly higher). Same 3-slot temp shuffle as
// SortGridByValue; both value calls pass (self, item).
void CItemBoxGridFull::SortGridBySlotStatus() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u8 v1 = FindKindPoolIdx(obj1);
            u8 v2 = FindKindPoolIdx(obj2);
            if (v1 > v2) {
                char t3[9];
                char t2[9];
                char t1[9];
                CItemBoxGridEntry::Swap(*e1, *e2);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Bubble-sort the weapons descending by their ITM_wpnlist "att_lev" (a cell
// moves up when the next one's level is higher).
void CItemBoxGridFull::SortGridByAttLev() {
    BdatHeader* wpn;
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* a = &entries[j];
            CItemBoxGridEntry* b = &entries[j + 1];
            CItemData* objA = CItem_kindPtr(mCategory, a->id);
            CItemData* objB = CItem_kindPtr(mCategory, b->id);
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levA = BdatGetU8Direct(wpn, "att_lev", BdatGetItemId(objA->field_00 >> 20));
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 levB = BdatGetU8Direct(wpn, "att_lev", BdatGetItemId(objB->field_00 >> 20));
            if (levA < levB) {
                char tC[12];
                char tB[12];
                char tA[12];
                CItemBoxGridEntry::Swap(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Same sort keyed on the weapon's ITM_wpnlist "grd_rate".
void CItemBoxGridFull::SortGridByGrdRate() {
    BdatHeader* wpn;
    for (u16 i = 0; i < mCount - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < mCount - 1 - i; j++) {
            CItemBoxGridEntry* a = &entries[j];
            CItemBoxGridEntry* b = &entries[j + 1];
            CItemData* objA = CItem_kindPtr(mCategory, a->id);
            CItemData* objB = CItem_kindPtr(mCategory, b->id);
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 rateA = BdatGetU8Direct(wpn, "grd_rate", BdatGetItemId(objA->field_00 >> 20));
            wpn = ::cf::CfBdat::spItmWpnListFileData;
            u8 rateB = BdatGetU8Direct(wpn, "grd_rate", BdatGetItemId(objB->field_00 >> 20));
            if (rateA < rateB) {
                char tC[12];
                char tB[12];
                char tA[12];
                CItemBoxGridEntry::Swap(*a, *b);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

// Bubble-sort grid entries ascending by the byte value of each item's kind
// name lookup in the capacity table (::cf::CfBdat::spItmEquipListFileData). Both kinds are
// computed first, then both lookups - the SortByKindNameD ordering. Same
// 3-slot temp shuffle shape as SortByItemU16.
void CItemBoxGridFull::SortByCapKeyAsc() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u32 w1 = obj1->field_00;
            u16 k1 = BdatGetItemId(w1 >> 20);
            u32 w2 = obj2->field_00;
            u16 k2 = BdatGetItemId(w2 >> 20);
            u8 c1 = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_phy", k1 & 0xFFFF);
            u8 c2 = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_phy", k2 & 0xFFFF);
            if ((u32)c1 >= (u32)c2) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries ascending by the byte value of each item's kind
// name lookup in the capacity table (::cf::CfBdat::spItmEquipListFileData), key string offset
// 0x240. Same ordering and temp shuffle shape as SortByCapKeyAsc.
void CItemBoxGridFull::SortByCapKey2Asc() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u32 w1 = obj1->field_00;
            u16 k1 = BdatGetItemId(w1 >> 20);
            u32 w2 = obj2->field_00;
            u16 k2 = BdatGetItemId(w2 >> 20);
            u8 c1 = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_eth", k1 & 0xFFFF);
            u8 c2 = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_eth", k2 & 0xFFFF);
            if ((u32)c1 >= (u32)c2) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Partition-style bubble pass: move every entry whose kind-name lookup key
// (kind mapped through BdatGetItemId then looked up in table ::cf::CfBdat::spItmEquipListFileData
// with the "arm_type" key) equals `target` toward the front.
// Swap fires when the earlier entry mismatches and the later one matches
// (retail compares the two "== target" booleans); the whole sort aborts as
// soon as one full sweep makes no swap.
void CItemBoxGridFull::GroupByCapKey(u32 target) {
    u32 i;
    for (i = 0; (u16)i < this->mCount - 1; i++) {
        u32 swapped = 0;
        u32 j;
        for (j = 0; (u16)j < this->mCount - 1 - (s32)(u16)i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[(u16)j];
            CItemBoxGridEntry* e2 = &this->entries[(u16)j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            // Both kind keys are looked up before either byte is truncated:
            // retail keeps the first lookup result live across the second call.
            u16 k1 = BdatGetItemId(obj1->field_00 >> 20);
            u16 k2 = BdatGetItemId(obj2->field_00 >> 20);
            u8 c1 = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", k1 & 0xFFFF);
            u8 c2 = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", k2 & 0xFFFF);
            // Swap only when entry j+1 matches the target and entry j doesn't:
            // this drives all target-matching entries to the front.
            u32 m2 = (c2 == target);
            u32 m1 = (c1 == target);
            if (m1 < m2) {
                CItemBoxGridEntry::Swap(*e1, *e2);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries DESCENDING by the byte value of each item's kind
// name lookup in the capacity table (::cf::CfBdat::spItmEquipListFileData), key string offset
// 0x251 (swap when item j's key byte is strictly higher). Same ordering
// and temp shuffle shape as SortByCapKeyAsc.
void CItemBoxGridFull::SortByCapKeyDesc() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u32 w1 = obj1->field_00;
            u16 k1 = BdatGetItemId(w1 >> 20);
            u32 w2 = obj2->field_00;
            u16 k2 = BdatGetItemId(w2 >> 20);
            u8 c1 = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "eva_rate", k1 & 0xFFFF);
            u8 c2 = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "eva_rate", k2 & 0xFFFF);
            if ((u32)c1 <= (u32)c2) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries ascending by the item instance's vtable+0x90
// slot value (byte). v1 is evaluated first, matching retail's call order;
// same 3-slot temp shuffle shape as SortByItemU16.
void CItemBoxGridFull::SortByItemVf90() {
    u16 i;
    for (i = 0; i < this->mCount - 1; i++) {
        int swapped = 0;
        u16 j;
        for (j = 0; j < this->mCount - 1 - i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[j];
            CItemBoxGridEntry* e2 = &this->entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u32 v1 = (u32)CItem_initItemImplInstances(obj1)->getSkillValue(obj1);
            u32 v2 = (u32)CItem_initItemImplInstances(obj2)->getSkillValue(obj2);
            if ((u8)v1 >= (u8)v2) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries in DESCENDING order of the kind's message-table
// lookup key ("pc_type"): adjacent pair (j, j+1) is
// swapped when entry j's key byte exceeds entry j+1's. Lookup is inlined
// (same chain as the 100% sibling GroupByKindName) so the SDA load of
// ::cf::CfBdat::spItmArtsListFileData and the 39358/361E8 calls stay in this function.
void CItemBoxGridFull::SortGridByMsgKeyDesc() {
    u32 i;
    for (i = 0; (u16)i < this->mCount - 1; i++) {
        int swapped = 0;
        u32 j;
        for (j = 0; (u16)j < this->mCount - 1 - (u16)i; j++) {
            BdatHeader* tbl;
            CItemBoxGridEntry* e1 = &this->entries[(u16)j];
            CItemBoxGridEntry* e2 = &this->entries[(u16)j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u32 w1 = obj1->field_00;
            tbl = ::cf::CfBdat::spItmArtsListFileData;
            u8 c1 = BdatGetU8Direct(tbl, "pc_type", BdatGetItemId(w1 >> 20));
            u32 w2 = obj2->field_00;
            BdatHeader* tbl2 = ::cf::CfBdat::spItmArtsListFileData;
            u8 c2 = BdatGetU8Direct(tbl2, "pc_type", BdatGetItemId(w2 >> 20));
            if (c1 <= c2) continue;
            CItemBoxGridEntry::Swap(*e1, *e2);
            swapped = 1;
        }
        if (!swapped) break;
    }
}

// Bubble-sort grid entries so items whose kind-name lookup matches `target`
// group at the front: an adjacent pair (j, j+1) is swapped when entry j+1's
// key byte equals target but entry j's does not. Key = message-table
// (::cf::CfBdat::spItmArtsListFileData) lookup of the kind's short id ("name" key at +0x109).
void CItemBoxGridFull::GroupByKindName(u32 target) {
    u32 i;
    for (i = 0; (u16)i < this->mCount - 1; i++) {
        int swapped = 0;
        u32 j;
        for (j = 0; (u16)j < this->mCount - 1 - (u16)i; j++) {
            CItemBoxGridEntry* e1 = &this->entries[(u16)j];
            CItemBoxGridEntry* e2 = &this->entries[(u16)j + 1];
            CItemData* obj1 = CItem_kindPtr(this->mCategory, e1->id);
            CItemData* obj2 = CItem_kindPtr(this->mCategory, e2->id);
            u32 w1 = obj1->field_00;
            BdatHeader* tbl = ::cf::CfBdat::spItmArtsListFileData;
            u8 c1 = BdatGetU8Direct(tbl, "memory_type", BdatGetItemId(w1 >> 20));
            u32 w2 = obj2->field_00;
            BdatHeader* tbl2 = ::cf::CfBdat::spItmArtsListFileData;
            u8 c2 = BdatGetU8Direct(tbl2, "memory_type", BdatGetItemId(w2 >> 20));
            u32 m1 = c1 == target;
            u32 m2 = c2 == target;
            if (m1 < m2) {
                CItemBoxGridEntry::Swap(*e1, *e2);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

// Item sort value for an entry: look up the kind's index in the owner table
// (::cf::CfBdat::spItmWpnListFileData); when the kind's flag entry has bit 2 set, scale the
// index by party member 1's CtrlObjectParam_GetArtsDataWord value, then scale by the 0x67F80
// factor, clamp to 999 and return as a float.
// -O4,s: retail uses the bl _savegpr_28/_restgpr_28 helper-call
// prologue, which only size-opt emits on this unit.
float CItemBoxGridFull::GetItemValueFloat(CItemData* item) {
    u32 word = item->field_00;
    BdatHeader* wpn = ::cf::CfBdat::spItmWpnListFileData;
    u16 id = BdatGetItemId(word >> 20);
    u16 val = BdatGetU16Direct(wpn, "dmg_hi", id);
    // Bit 2 of the weapon flags scales the damage by character 1's arts data
    // word (x1.5), capped at 999.
    if (BdatGetU8Direct(wpn, "flag", id) & 4) {
        int mul = val * (u16)CtrlObjectParam_GetCharEntry(1)->getArtsDataWord();
        val = 1.5f * mul;
        if (val >= 999) val = 999;
    }
    return val;
}

u32 CItemBoxGridFull::HasEquippedSlot(CItemData* item) {
    CItemImpl* inst = CItem_initItemImplInstances(item);
    u16 count = (u16)inst->getSlotNum(item);
    u8 i;
    for (i = 0; i < count; i++) {
        CItemImpl* inst2 = CItem_initItemImplInstances(item);
        CItemRec* obj = inst2->getSlotGem(item, i);
        if (obj && (obj->field_04 & 1)) return 1;
    }
    return 0;
}

// Check if entry kind exists in pool.
u8 CItemBoxGridFull::FindKindPoolIdx(CItemData* item) {
    u32 val = item->field_00;
    BdatHeader* obj = ::cf::CfBdat::spItmWpnListFileData;
    u16 kind = BdatGetItemId(val >> 20);
    u8 i;
    for (i = 1; i <= 10; i++) {
        char buf[40];
        sprintf(buf, "equip_pc%d", i);
        if (BdatGetU8Direct(obj, buf, (u16)kind)) return i;
    }
    return 0;
}

// CItemBoxGrid constructor: the members are built in declaration order
// (mode/unk params land in the header and +0x527..+0x543 bytes), then the
// default configurations are copied in from temporaries: sort menu, item
// info (mode-derived kind), num select, exchange window (mode 2 only), the
// two sys-wins (copied through the out-of-line InfoCfCopySysWin) and the
// cell grid.
CItemBoxGrid::CItemBoxGrid(u8 mode, u16 npcId, CScn* menuScene, u8 loadsBdat)
    : mMenuScene(menuScene),
      mArcFile(0), mIconFile(0), mItemBdatFile(0), mMesBdatFile(0), mMesBdat(0),
      mArcResAcc(0), mIconArcResAcc(0), mpLayout(0), mAnimIn(0), mAnimInfoIn(0), mAnimSelect(0),
      mLoaded(0), mState(ITEM_GRID_STATE_CLOSED), mTagProcessor(0), mReady(0), mIdle(1),
      mTabCount(0), mTabIndex(0),
      mInfo(0, 0),
      mNumSelect(1),
      mConfirmWin(0),
      mMessageWin(0),
      mCursorCol(0), mCursorRow(0), field_526(0), mMode(mode), mPopupOpen(0),
      mSelectCount(1), mNpcId(npcId), mExchanged(0), mGetsPresent(0), mExchangeItemId(0),
      field_530(0), mSysWinChoice(1), mGemsReturned(0), mNothingToExchange(0), mLoadsBdat(loadsBdat),
      mInSlotSelect(0), mSlotRow(0), mSlotCol(0), mSortCursor(0), mSortTop(0),
      mConfirmed(0) {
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

    itemBoxGrid_shopItemTypeTable = 0;
    itemBoxGrid_shopSkillTable = 0;
    itemBoxGrid_shopItemIdTable = 0;
    ItemBlockSetDefaultFlags();

    mGrid = CItemBoxGridFull();

    CItemBlock_setFlag120EC(2, 0);
    CItemBlock_setFlag120EC(4, 0);
    CItemBlock_setFlag120EC(5, 0);
    CItemBlock_setFlag120EC(6, 0);
    CItemBlock_setFlag120EC(7, 0);
    CItemBlock_setFlag120EC(8, 0);
    CItemBlock_setFlag120EC(3, 0);
    CItemBlock_setFlag120EC(9, 0);
    CItemBlock_setFlag120EC(0xa, 0);
    CItemBlock_setFlag120EC(0xb, 0);
    CItemBlock_setFlag120EC(0xc, 0);
    CItemBlock_setFlag120EC(0xd, 0);
}

// CItemBoxGrid destructor: the members are destroyed in reverse order and
// the block is freed when the deleting-dtor flag is set.
CItemBoxGrid::~CItemBoxGrid() {
}

// Load the item-box resource files. When MEM1 can hold the biggest archive,
// the first file is read into MEM1 instead of MEM2. The string-table base is
// cached in a local (retail keeps it in r31 across every call).
// -O4,s: retail uses stmw r29/lmw r29 block saves.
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
        itemBoxGrid_shopItemTypeTable = CBdat::getFP("MNU_item_mes_a");
        itemBoxGrid_shopSkillTable = CBdat::getFP("MNU_item_mes_b");
        itemBoxGrid_shopItemIdTable = CBdat::getFP("MNU_skill");
    }

    mSortMenu.Init();
    mInfo.LoadFiles();
    mNumSelect.LoadFiles();

    if (mMode == ITEM_GRID_EXCHANGE) {
        mExchangeWin.ExWin_LoadFile();
    }

    mConfirmWin.loadSystemArc();
    mMessageWin.loadSystemArc();
}

// Per-frame state machine update for the item-box grid: gate on the ready
// byte at +0x54 and the state word at +0x58, dispatch through MWCC's
// computed-jump switch, then run the common per-frame update tail.
void CItemBoxGrid::UpdateItemBox() {
    if (!this->mLoaded) return;
    u32 state = this->mState;
    if (!state) return;

    // Bare switch: MWCC emits the single cmplwi 0x1a/bgt range check plus
    // the computed-jump table (gaps fall to the common tail) -- an explicit
    // `if (state <= 0x1a)` wrapper would add a second range branch.
    switch (state) {
        case ITEM_GRID_STATE_OPENING:
            AdvanceOpenAnim();
            break;
        case ITEM_GRID_STATE_OPENING_INFO:
            FinishOpenAnim();
            break;
        case ITEM_GRID_STATE_OPEN:
            CheckState4_Animate();
            break;
        case ITEM_GRID_STATE_CLOSING_INFO:
            AdvanceCloseAnim();
            break;
        case ITEM_GRID_STATE_CLOSING:
            FinishCloseAnim();
            break;
        case ITEM_GRID_STATE_SELL_OPENING:
            if (mNumSelect.IsIdle()) {
                this->mState = ITEM_GRID_STATE_SELL;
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
                this->mState = ITEM_GRID_STATE_NUM_SELECT;
            }
            break;
        case ITEM_GRID_STATE_NUM_SELECT_CLOSING:
            if (mNumSelect.IsIdle()) {
                this->mState = ITEM_GRID_STATE_OPEN;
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
            if (mMessageWin.isActive()) {
                this->mState = ITEM_GRID_STATE_MESSAGE;
            }
            break;
        case ITEM_GRID_STATE_MESSAGE_CLOSING:
            FinishSysWin();
            break;
    }

    // Virtual dispatch through the +0x44 layout object (vtable+0x38 slot);
    // method takes only the flag - this comes in r3, arg in r4.
    nw4r::lyt::Layout* layout = this->mpLayout;
    layout->Animate(0);

    mCur07.Update();
    mCur09.Update();
    mCur18.Update();
    mCur16.Update();
    mCur11.Update();
    mSortMenu.Move();
    mInfo.UpdateAnims();
    mNumSelect.UpdateStates();
    mSubMenu.GridSubMenu_Move();
    mExchangeWin.ExWin_TickUpdate();
    mPresentWin.update();
    mConfirmWin.dispatchPhase();
    mMessageWin.dispatchPhase();
}

// Draw callback: update the exchange/num-select widgets, then draw the
// layout and all sub-panels. -O4,s merges the r30/r31 saves
// into retail's stmw prologue.
void CItemBoxGrid::DrawItemBoxGrid(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mLoaded) return;
    if (!this->mState) return;

    mInfo.DrawLayout(drawInfo);
    drawLayout(this->mpLayout, drawInfo, 0, 1);

    u8 r = mGrid.mPageCount;
    u8 v = (r != 0) ? r : 1;
    if ((u32)v > 1) {
        mCur09.DrawLayout(drawInfo);
    }

    mSortMenu.Draw(drawInfo);
    mSubMenu.GridSubMenu_DrawLayoutGated(drawInfo);
    mExchangeWin.ExWin_DrawLayout(drawInfo);
    mConfirmWin.drawLayout(drawInfo);
    mMessageWin.drawLayout(drawInfo);
    mPresentWin.draw(drawInfo);
    mCur11.DrawLayout(drawInfo);
    mCur07.DrawLayout(drawInfo);
    mCur18.DrawLayout(drawInfo);
    mCur16.DrawLayout(drawInfo);
    mNumSelect.DrawLayout(drawInfo);
}

// Teardown: release the CBdat banners, file handles, heap block, layout
// sub-objects and all UI panes, in retail's exact order. -O4,s
// merges the r30/r31 saves into retail's stmw prologue, and the delete-style
// releases reproduce the double null test (if + delete's own guard).
void CItemBoxGrid::UnloadItemBox() {

    if (this->mLoadsBdat) {
        CBdat::clearEntry(2);
        CBdat::clearEntry(5);
    }

    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    closeFileHandle(&mItemBdatFile);
    closeFileHandle(&mMesBdatFile);

    void* ptr38 = this->mMesBdat;
    this->mLoaded = 0;
    if (ptr38) {
        mtl::MemManager::deallocate(ptr38);
        this->mMesBdat = 0;
    }

    nw4r::lyt::Layout* layout = this->mpLayout;
    if (layout) {
        delete layout;
        this->mpLayout = 0;
    }

    releaseArcResourceAccessor(this->mArcResAcc);
    releaseArcResourceAccessor(this->mIconArcResAcc);

    CTagProcessor* obj5c = this->mTagProcessor;
    if (obj5c) {
        delete obj5c;
        this->mTagProcessor = 0;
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
    mSubMenu.GridSubMenu_TermLayout();
    mExchangeWin.ExWin_Teardown();
    mPresentWin.term();
    mConfirmWin.termLayout();
    mMessageWin.termLayout();
}

// Check if item grid is fully ready.
u32 CItemBoxGrid::IsItemBoxReady() {
    if (!mSortMenu.IsReady()) return 0;
    if (!mInfo.GetState()) return 0;
    if (!mNumSelect.IsLoaded()) return 0;
    if (!mExchangeWin.isLoaded()) return 0;
    if (!mConfirmWin.isReady()) return 0;
    if (mMessageWin.isReady()) return mReady;
    return 0;
}


int CItemBoxGrid::IsIdle() { return mIdle; }

// Check if item grid is active.
u32 CItemBoxGrid::IsItemBoxActive() {
    if (mPopupOpen) return 1;
    if (mConfirmWin.isOpened()) return 1;
    if (mMessageWin.isOpened()) return 1;
    if (mInSlotSelect) return 1;
    return mSortMenu.IsOpen();
}

// Get field depending on window state.
int CItemBoxGrid::HasNothingToExchange() {
    if (mMessageWin.isOpened()) return 0;
    s32 state = (s32)this->mState;
    if (state != ITEM_GRID_STATE_OPEN) return 0;
    return this->mNothingToExchange;
}

int CItemBoxGrid::IsConfirmed() { return mConfirmed; }

// Check if any sub-system is active.
u32 CItemBoxGrid::IsSubWinActive() {
    if (mNumSelect.IsOpen()) return 1;
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) return 1;
    if (mExchangeWin.isOpen()) return 1;
    if (mPresentWin.isActive()) return 1;
    if (mConfirmWin.isOpened()) return 1;
    return mMessageWin.isOpened();
}

// Initialize item display state.
void CItemBoxGrid::InitItemDisplay() {
    if (mState) return;
    mState = ITEM_GRID_STATE_OPENING;
    mIdle = 0;
    RefreshCategoryTabs();
    RefreshSortMenu();
    mInfo.Open();
    mInfo.HidePanes(mTabCategories[mTabIndex]);
    u8 idx = mCursorCol + mCursorRow * 10;
    CItemBoxGridFull* grid = &mGrid;
    mInfo.SetItem(grid->GetCellKind(idx), grid->GetCellItemPtr(idx), 1);
    mInfo.SetNamedText(1, grid->FormatCellName(idx));
    mCur16.SetVisible(0);
    mConfirmed = 0;
    if (mMode == ITEM_GRID_GAME_CLEAR) mInfo.SetResultPane(1);
}

// Advance item box state.
void CItemBoxGrid::AdvanceBoxState() {
    if ((s32)this->mState != ITEM_GRID_STATE_OPEN) return;
    if (mSortMenu.IsOpen()) return;
    this->mState = ITEM_GRID_STATE_CLOSING_INFO;
    this->mpLayout->SetAnimationEnable(this->mAnimSelect, 0);
    this->mpLayout->SetAnimationEnable(this->mAnimIn, 0);
    this->mpLayout->SetAnimationEnable(this->mAnimInfoIn, 1);
    this->mIdle = 0;
    mCur07.SetVisible(0);
    mCur09.SetVisible(0);
    mCur11.SetVisible(0);
    mCur16.SetVisible(0);
    mInfo.Close();
    if (!this->mExchanged) playUISound(6);
}

// Clear a 14-byte region (list/array init). Retail uses memset for the
// 12-byte block at +0x62, then two byte clears.
void CItemBoxGrid::ClearListSlots() {
    memset(mTabCategories, 0, 12);
    mTabCount = 0;
    this->mTabIndex = 0;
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
    this->mTabIndex++;
    if (this->mTabIndex >= mTabCount) {
        this->mTabIndex = 0;
    }
    MoveTabPage(0);
    RebuildGridCat();
    playUISound(0x70);
}

// Decrement a list counter with wrap.
void CItemBoxGrid::DecListIndex() {
    if (mSortMenu.IsOpen()) return;
    if (mPopupOpen) return;
    this->mTabIndex--;
    if (this->mTabIndex < 0) {
        this->mTabIndex = mTabCount - 1;
    }
    MoveTabPage(1);
    RebuildGridCat();
    playUISound(0x70);
}

// Item box advance handler. -O4,s reproduces retail's stmw r29
// prologue and 0x50 frame; the vt+0x10 dispatches use CBaseCur::setRootPaneTranslate
// cast class so MWCC emits lwz r12,0x10(r12); mtctr; bctrl.
void CItemBoxGrid::GridMoveCursorLeft() {
    if (mNothingToExchange) return;
    if (mConfirmWin.isOpened()) {
        if (mConfirmWin.isActive()) {
            mSysWinChoice -= 1;
            if (mSysWinChoice < 0) mSysWinChoice = 1;
            UpdateCursors();
            playUISound(1);
        }
        return;
    }
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) {
        if (mSubMenu.GridSubMenu_IsOpenedFlag()) {
            mSubMenu.GridSubMenu_MoveSelectionPrev();
            nw4r::math::VEC3 pos = GridSubMenu_GetCursorPos(&mSubMenu);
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
        // Tab scan: walk left from the current column, wrapping to 3, until
        // a non-empty slot is found or we come back to the start.
        CItemBoxPage* page = &mInfo.mPage;
        s8 idx = mSlotCol - 1;
        for (; idx != mSlotCol; idx--) {
            if (idx < 0) idx = 3;
            if (page->GetItemId((u8)(mSlotRow * 4 + idx))) {
                mSlotCol = idx;
                break;
            }
        }
        nw4r::math::VEC3 tmp = page->GetPos((u8)(mSlotRow * 4 + (u8)mSlotCol));
        mCur18.setRootPaneTranslate(&tmp);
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
            nw4r::math::VEC3 pos = ExWin_CopyPanePair(&mExchangeWin, mSelectCount);
            mCur18.setRootPaneTranslate(&pos);
        }
    } else if (mMode == ITEM_GRID_GAME_CLEAR) {
        // Row left, wrapping through the -2 sentinel.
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


// Right navigation. -O4,s: retail saves r29-r31 as one stmw
// block (-0x50 frame); sub/entry stay live across calls so MWCC colors them
// into the saved regs. The
// do/while(0) gives every sound path one shared tail (retail branches to a
// single li r3,1/bl site) without goto-forced spills.
void CItemBoxGrid::GridMoveCursorRight() {
    CItemBoxGridFull* sub;
    u32 entry;
    if (mNothingToExchange) return;
    if (mConfirmWin.isOpened()) {
        if (!mConfirmWin.isActive()) return;
        // blink counter wraps to 0 after reaching 1
        mSysWinChoice++;
        if (mSysWinChoice > 1) mSysWinChoice = 0;
        UpdateCursors();
        playUISound(1);
        return;
    }
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) {
        if (mSubMenu.GridSubMenu_IsOpenedFlag()) {
            mSubMenu.GridSubMenu_MoveSelectionNext();
            nw4r::math::VEC3 pos = GridSubMenu_GetCursorPos(&mSubMenu);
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
        // Tab scan: walk right from the current column, wrapping every 4,
        // until a non-empty slot is found or we come back to the start.
        s8 idx = mSlotCol + 1;
        CItemBoxPage* page = &mInfo.mPage;
        for (; idx != mSlotCol; idx++) {
            if (idx >= 4) idx = 0;
            if (page->GetItemId((u8)(idx + mSlotRow * 4))) {
                mSlotCol = idx;
                break;
            }
        }
        nw4r::math::VEC3 buf14 = page->GetPos((u32)(u8)(mSlotRow * 4 + mSlotCol));
        mCur18.setRootPaneTranslate(&buf14);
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
                nw4r::math::VEC3 pos = ExWin_CopyPanePair(&mExchangeWin, mSelectCount);
                mCur18.setRootPaneTranslate(&pos);
            }
    } else if (mMode == ITEM_GRID_GAME_CLEAR) {
            // Row right, wrapping through the -2 sentinel.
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

// Down navigation. -O4,s: retail saves r29-r31 as one stmw block
// (-0x30 frame); sub (r29) and entry (r30) are declared at function scope so
// their live ranges span the calls and MWCC colors them to the saved regs.
void CItemBoxGrid::GridMoveCursorDown() {
    // sub-array pointer and grid index stay live across calls -> MWCC colors
    // them into the stmw-saved r29/r30; buf/tmp mirror retail's stack slots.
    u32 entry;
    CItemBoxGridFull* sub;
    if (mNothingToExchange) return;
    if (mConfirmWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) return;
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
        sub = &mGrid;
        entry = (u8)(mCursorCol + mCursorRow * 10);
        BdatGetItemType(sub->GetCellKind(entry));
        s8 chk = sub->CheckCellState(entry);
        if (chk > 0) {
            // stack-count step of 10, clamped to a minimum of 1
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
        s8 idx;
        // scan backwards for a non-empty tab slot, wrapping at 2
        for (idx = mSlotRow - 1; idx != mSlotRow; idx--) {
            if (idx < 0) idx = 2;
            if (page->GetItemId((u8)(mSlotCol + idx * 4))) {
                mSlotRow = idx;
                break;
            }
        }
        nw4r::math::VEC3 sbuf = page->GetPos((u8)(mSlotCol + mSlotRow * 4));
        mCur18.setRootPaneTranslate(&sbuf);
        playUISound(1);
        return;
    }
    s8 row = mCursorRow;
    if (row == -2) return;
    if (row == -1) {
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

// Up navigation. Same shape as GridMoveCursorDown (see notes there).
void CItemBoxGrid::GridMoveCursorUp() {
    // sub-array pointer and grid index stay live across calls -> MWCC colors
    // them into the stmw-saved r29/r30; buf/tmp mirror retail's stack slots.
    u32 entry;
    CItemBoxGridFull* sub;
    if (mNothingToExchange) return;
    if (mConfirmWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) return;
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
        entry = (u8)(mCursorCol + mCursorRow * 10);
        sub = &mGrid;
        BdatGetItemType(sub->GetCellKind(entry));
        int chk = sub->CheckCellState(entry);
        if (chk > 0) {
            // stack-count step of 10, clamped to the item's max stack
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
        s8 idx;
        // scan forwards for a non-empty tab slot, wrapping at 3
        for (idx = mSlotRow + 1; idx != mSlotRow; idx++) {
            if (idx >= 3) idx = 0;
            if (page->GetItemId((u8)(mSlotCol + idx * 4))) {
                mSlotRow = idx;
                break;
            }
        }
        nw4r::math::VEC3 buf = page->GetPos((u8)(mSlotCol + mSlotRow * 4));
        mCur18.setRootPaneTranslate(&buf);
        playUISound(1);
        return;
    }
    s8 row = mCursorRow;
    if (row == -2) return;
    if (row == -1) {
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

// Grid state update with conditions.
// Grid state update.
// -O4,s: retail uses stmw r30/lmw r30; sub (r31) is declared
// before p (r30) so MWCC colors it to the higher saved register.
void CItemBoxGrid::NextGridPage() {
    CItemBoxGridFull* sub;
    if (mSortMenu.IsOpen()) return;
    if (mPopupOpen) return;
    if (mConfirmWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) return;
    if (mPresentWin.isActive()) return;
    sub = &mGrid;
    sub->IncGridPageIndex();
    // Retail calls GetPageRows twice: once for the compare, once for
    // the store (subi from the fresh call result).
    // retail branches over the store when a < b (bc 12,0), so negate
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
    CItemBoxGridFull* sub;
    if (mSortMenu.IsOpen()) return;
    if (mPopupOpen) return;
    if (mConfirmWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) return;
    if (mPresentWin.isActive()) return;
    sub = &mGrid;
    sub->DecGridPageIndex();
    // retail branches over the store when a < b (bc 12,0), so negate
    if (!(mCursorRow < sub->GetPageRows()))
        mCursorRow = (u8)(sub->GetPageRows() - 1);
    RebuildGridUI();
    RefreshSelectedCellText();
    u8 rows = sub->mPageCount;
    u8 f = rows == 0 ? 1 : rows;
    if (f != 1) playUISound(0xa);
}

// Guard chain shares a single exit label in retail (every check branches to
// the epilogue), so express the checks as one && chain.
void CItemBoxGrid::OpenSortMenu() {
    if (!this->mNothingToExchange && !this->mPopupOpen && !mConfirmWin.isOpened() &&
        !mMessageWin.isOpened() && !mSubMenu.GridSubMenu_IsVisibleFlag() &&
        !mPresentWin.isActive() && !this->mInSlotSelect) {
        if (mSortMenu.IsOpen()) {
            if (!mSortMenu.IsIdle()) return;
            UpdateCursors();
            mCur18.SetVisible(0);
            mSortMenu.Close();
            playUISound(6);
            return;
        }
        // state word is compared signed (retail cmpwi)
        if ((s32)this->mState != ITEM_GRID_STATE_OPEN) return;
        if (!mSortMenu.IsIdle()) return;
        // fetch the layout pane and resolve two tag strings through its
        // vtable+0x3C accessor, then merge them back into the window text.
        nw4r::lyt::Layout* obj = this->mpLayout;
        nw4r::lyt::Pane* pane = obj->GetRootPane();
        // MWCC evaluates args right-to-left, so listing the 0x301 fetch as
        // the third argument makes it execute first, matching retail.
        nw4r::math::VEC3 basePos = ScalePaneWorldPos(pane->FindPaneByName("nul_sort", 1),
                      pane->FindPaneByName("nul_proportion", 1), pane);
        mSortMenu.SetPos(&basePos);
        mSortMenu.SetSelect((u8)(this->mSortCursor + this->mSortTop));
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mCur18.setRootPaneTranslate(&pos);
        mCur18.SetVisible(1);
        mCur07.SetVisible(0);
        mCur16.SetVisible(0);
        mSortMenu.Open();
        this->field_526 = 0;
        playUISound(2);
    }
}

// -O4,s: retail keeps the stmw r30 / lmw r30 block save.
// Guard failures return; the mPopupOpen/mInSlotSelect/sort arms share the single
// r4-check tail at the end.
void CItemBoxGrid::HandleCancelBtn(int confirmed) {
    if (mConfirmWin.isOpened()) {
        if (!mConfirmWin.isActive()) return;
        mConfirmWin.advancePhase3();
        mCur18.SetVisible(0);
        this->mSysWinChoice = 1;
        this->mState = ITEM_GRID_STATE_CONFIRM_CLOSING;
        return;
    }
    if (mMessageWin.isOpened()) {
        if (!mMessageWin.isActive()) return;
        mMessageWin.advancePhase3();
        mCur07.SetVisible(0);
        this->mState = ITEM_GRID_STATE_MESSAGE_CLOSING;
        return;
    }
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) {
        if (!mSubMenu.GridSubMenu_IsOpenedFlag()) return;
        UpdateCursors();
        mCur07.SetVisible(1);
        mCur18.SetVisible(0);
        mSubMenu.GridSubMenu_ClearSelection();
        mSubMenu.GridSubMenu_AdvanceState2To3();
        this->mState = ITEM_GRID_STATE_SUBMENU_CLOSING;
        this->mPopupOpen = 0;
        // retail inlines the r4-check tail here (copy 1 of 3)
        if (!confirmed) playUISound(6);
        return;
    }
    if (mPresentWin.isActive()) {
        if (!mPresentWin.isSettled()) return;
        if (mPresentWin.isGiven()) {
            mPresentWin.close();
            this->mState = ITEM_GRID_STATE_PRESENT_CLOSING;
            UpdateCursors();
            mCur07.SetVisible(1);
            mCur11.SetVisible(0);
        } else if (mPresentWin.isPickingReceiver()) {
            mPresentWin.toggleReceiver();
            mCur11.setRootPaneTranslate(&mPresentWin.getFacePos());
        } else {
            mPresentWin.close();
            this->mState = ITEM_GRID_STATE_PRESENT_CLOSING;
            UpdateCursors();
            mCur07.SetVisible(1);
            mCur11.SetVisible(0);
        }
        // tail copy 2
        if (!confirmed) playUISound(6);
        return;
    }
    if (this->mPopupOpen) {
        if (this->mMode == ITEM_GRID_SELL) {
            if (!mNumSelect.IsIdle()) return;
            if ((s32)this->mState != ITEM_GRID_STATE_SELL) return;
            mNumSelect.Close();
            this->mState = ITEM_GRID_STATE_SELL_CLOSING;
        } else if (this->mMode == ITEM_GRID_EXCHANGE) {
            if (!mExchangeWin.isIdle()) return;
            mExchangeWin.ExWin_RequestClose();
            this->mState = ITEM_GRID_STATE_EXCHANGE_CLOSING;
            mCur07.SetVisible(1);
            mCur18.SetVisible(0);
            UpdateCursors();
        }
    } else if (this->mInSlotSelect) {
        this->mInSlotSelect = 0;
        mCur07.SetVisible(1);
        mCur18.SetVisible(0);
    } else if (mSortMenu.IsOpen()) {
        if (!mSortMenu.IsIdle()) return;
        UpdateCursors();
        mCur18.SetVisible(0);
        mSortMenu.Close();
    } else if (this->mMode == ITEM_GRID_GAME_CLEAR) {
        this->mCursorRow = -2;
        UpdateCursors();
    }
    // tail copy 3 (shared by the mPopupOpen/mInSlotSelect/final arms)
    if (!confirmed) playUISound(6);
}



// A-confirm / window-result handler. -O4,s reproduces retail's
// stmw r25 / 96-byte frame; entry index is the usual col + row*10 cell.
void CItemBoxGrid::HandleConfirmBtn() {
    if (mConfirmWin.isOpened()) {
        if (mConfirmWin.isActive()) {
            mConfirmWin.advancePhase3();
            mCur18.SetVisible(0);
            mState = ITEM_GRID_STATE_CONFIRM_CLOSING;
        }
        return;
    }
    if (mMessageWin.isOpened()) {
        if (mMessageWin.isActive()) {
            mMessageWin.advancePhase3();
            mCur07.SetVisible(0);
            mState = ITEM_GRID_STATE_MESSAGE_CLOSING;
        }
        return;
    }
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) {
        if (!mSubMenu.GridSubMenu_IsOpenedFlag()) return;
        if (mSubMenu.getOptionCount() == 1) {
            u8 entry = mCursorCol + mCursorRow * 10;
            CItemBoxGridFull* sub = &mGrid;
            CItemData* item = sub->GetCellItemPtr(entry);
            u8 type = item->mWord.mKind;
            if (type == 2 || (type >= 4 && type <= 8)) {
                u8 nslots = (u8)CItem_initItemImplInstances(item)->getSlotNum(item);
                for (u8 j = 0; j < nslots; j++) {
                    if ((s16)CItem_initItemImplInstances(item)->getSlotGemId(item, j) != -1) {
                        mGemsReturned = 1;
                        break;
                    }
                }
            }
            if (item) {
                CItem_initItemImplInstances(item)->clear(item);
            }
            RebuildGridCat();
            playUISound(0x7a);
            UpdateCursors();
        } else {
            if (mTabCategories[this->mTabIndex] == 0xa) {
                s32 count2 = 0;
                cf::CtrlObjectParamPartyIds* ids = &CtrlObjectParam_GetSlotTableBase()->ids;
                for (u8 k = 0; k < 7; k++) {
                    u32 val;
                    if (k < 3) {
                        val = ids->arr1[k];
                    } else {
                        val = ids->arr2[k - 3];
                    }
                    if ((s32)val > 0) {
                        cf::CtrlObjectParamEntry* obj = CtrlObjectParam_GetCharEntry(val);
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
        mSubMenu.GridSubMenu_AdvanceState2To3();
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
            CItemBlock_setFlag120EC(mTabCategories[this->mTabIndex], val & 0xFF);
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
    s8 cursor = mCursorRow;
    if (cursor == -1) return;
    u8 mode = mMode;
    if (mode == ITEM_GRID_GAME_CLEAR) {
        if (cursor == -2) {
            mConfirmed = 1;
            mGrid.InitGridItems();
            playUISound(4);
            return;
        }
        u8 entry = mCursorCol + cursor * 10;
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
            mMessageWin.setKindContent(msg, 0);
            mMessageWin.applyKind(1);
            mMessageWin.openPhase1();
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
    if (mode == ITEM_GRID_SELL) {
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
            if (type == 2 || (type >= 4 && type <= 8)) {
                u8 numSlots = (u8)CItem_initItemImplInstances(item)->getSlotNum(item);
                for (u8 j = 0; j < numSlots; j++) {
                    if ((s16)CItem_initItemImplInstances(item)->getSlotGemId(item, j) != -1) {
                        mGemsReturned = 1;
                        break;
                    }
                }
            }
            CItemBlock_setMoney(CItemBlock_getMoney() + mSelectCount * sub->GetCellSellPrice(entry));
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
                mMessageWin.setKindContent(msg2, 0);
                mMessageWin.applyKind(1);
                mMessageWin.openPhase1();
                mCur07.SetVisible(0);
            } else if ((u8)sub->GetCellEquipped(entry)) {
                CItemData* item2 = sub->GetCellItemPtr(entry);
                if (item2->mWord.mKind == 2) {
                    mState = ITEM_GRID_STATE_MESSAGE_OPENING;
                    char* msg3 = BdatTouchStringCell("MNU_shop", "name", 0x16);
                    mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                    mMessageWin.setKindContent(msg3, 0);
                    mMessageWin.applyKind(1);
                    mMessageWin.openPhase1();
                    mCur07.SetVisible(0);
                } else {
                    mState = ITEM_GRID_STATE_CONFIRM_OPENING;
                    char* msg4 = BdatTouchStringCell("MNU_shop", "name", 0x13);
                    char* msg5 = BdatTouchStringCell("MNU_shop", "name", 0x14);
                    char* msg6 = BdatTouchStringCell("MNU_shop", "name", 0x15);
                    mConfirmWin.setKindContent(msg4, 0);
                    mConfirmWin.setTwoTextValues(msg5, msg6);
                    mConfirmWin.applyKind(0);
                    mConfirmWin.openPhase1();
                    mCur07.SetVisible(0);
                    mSysWinChoice = 1;
                }
            } else {
                if (mTabCategories[this->mTabIndex] == 0xd && IsItemTeachable(sub->GetCellKind(entry))) {
                    mState = ITEM_GRID_STATE_CONFIRM_OPENING;
                    char* msg7 = BdatTouchStringCell("MNU_shop", "name", 0x19);
                    char* msg8 = BdatTouchStringCell("MNU_shop", "name", 0x14);
                    char* msg9 = BdatTouchStringCell("MNU_shop", "name", 0x15);
                    mConfirmWin.setKindContent(msg7, 0);
                    mConfirmWin.setTwoTextValues(msg8, msg9);
                    mConfirmWin.applyKind(0);
                    mConfirmWin.openPhase1();
                    mCur07.SetVisible(0);
                    mSysWinChoice = 1;
                } else {
                    u32 kind = mTabCategories[this->mTabIndex];
                    if (kind >= 2 && kind <= 9) {
                        mNumSelect.SetArrowVisible(0);
                    } else {
                        mNumSelect.SetArrowVisible(1);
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
    if (mode == ITEM_GRID_EXCHANGE) {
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
                u32 v1 = sub->GetScaledItemValue(mExchangeItemId, 0, mNpcId);
                u32 v2 = sub->GetScaledItemValue(kind, item, mNpcId);
                if (v1 > v2) return;
                u16 nVal = BdatGetU16Direct(::cf::CfBdat::spFldNpcListFileData, "present", mNpcId);
                u32 test = sub->GetScaledItemValue(nVal, 0, 0);
                mGetsPresent = v2 - v1 >= test;
                mExchanged = 1;
                DispatchItemEvt(item, count - 1);
                LookupItemTypeTable(mExchangeItemId);
                BdatGetItemType(mExchangeItemId);
                BdatGetItemId(mExchangeItemId);
                CItem_thunkAllocRecord(mExchangeItemId, 1);
                UIWin_BuildFlagBufRec(2, mExchangeItemId, 0);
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
            mExchangeWin.ExWin_RequestClose();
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
            mExchangeWin.ExWin_SetTwoTexts(fmtBuf, BuildItemNameStr(kind & 0xFFFF));
            mExchangeWin.ExWin_RequestOpen();
            mPopupOpen = 1;
            mState = ITEM_GRID_STATE_EXCHANGE_OPENING;
            mSelectCount = 1;
            mCur07.SetVisible(0);
            playUISound(3);
            return;
        }
    }
    if (mPopupOpen) return;
    if (!mSubMenu.GridSubMenu_IsOpenedFlag()) return;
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
        u8 category = mTabCategories[this->mTabIndex];
        if (category == CItemBoxGridFull::ITEM_BOX_CATEGORY_12) {
            playUISound(5);
            return;
        }
        mSubMenu.GridSubMenu_SetupOptions((u8)(mMode != ITEM_GRID_MULTI ? category : 0xFF));
        mCur07.SetVisible(0);
        mSubMenu.GridSubMenu_BeginOpenAnim();
        mState = ITEM_GRID_STATE_SUBMENU_OPENING;
        mPopupOpen = 1;
        playUISound(3);
    }
}

// Store value and call helpers.
void CItemBoxGrid::SetExchangeItem(u16 val) {
    mExchangeItemId = val;
    mInfo.SetNamedText(0, BuildItemNameStr(mExchangeItemId));
    RebuildGridCat();
}

// Get field depending on obj state.
int CItemBoxGrid::IsExchanged() {
    if (!mExchangeWin.isIdle()) return 0;
    s32 state = (s32)this->mState;
    if (state != ITEM_GRID_STATE_OPEN) return 0;
    return this->mExchanged;
}

int CItemBoxGrid::GetsPresent() { return mGetsPresent; }

// Periodic grid tick: when the page-detail window (0x544) is active, either
// drive it (if the +0x4e8 win is up) or populate it from the current list
// selection; otherwise, when in state 3, scan for the first non-empty cell
// and page to it. -O4,s merges the r29-r31 saves into retail's
// _savegpr_29 prologue.
void CItemBoxGrid::TickItemBoxGrid() {
    if (mPopupOpen) return;
    if (mConfirmWin.isOpened()) return;
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) return;
    if (mPresentWin.isActive()) return;
    if (mSortMenu.IsOpen()) return;
    if (mInSlotSelect) {
        if (mMessageWin.isOpened()) {
            if (!mMessageWin.isActive()) return;
            mMessageWin.advancePhase3();
            mCur07.SetVisible(0);
            mState = ITEM_GRID_STATE_MESSAGE_CLOSING;
            return;
        }
        CItemBoxPage* page = &mInfo.mPage;
        u8 idx = (u8)(mSlotCol + mSlotRow * 4);
        u16 val = page->GetItemId(idx);
        if (!val) return;
        mState = ITEM_GRID_STATE_MESSAGE_OPENING;
        char* obj;
        if (page->GetKind(idx) == 3) {
            obj = page->GetItemName(idx);
        } else {
            obj = BdatGetPtrDirect(itemBoxGrid_shopItemIdTable, "help", val);
        }
        mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
        mMessageWin.setKindContent(obj, 0);
        mMessageWin.applyKind(1);
        mMessageWin.openPhase1();
        mCur18.SetVisible(0);
        return;
    }
    if (mState != ITEM_GRID_STATE_OPEN) return;
    if (mMessageWin.isOpened()) return;
    u8 v;
    CItemBoxPage* page = &mInfo.mPage;
    if (page->SelectFirstSlot()) {
        v = page->mSelSlot;
        // Row = slot / 4, column = slot % 4.
        f32 row = 0.25f * v;
        mInSlotSelect = 1;
        mSlotRow = row;
        mSlotCol = v - mSlotRow * 4;
        mCur07.SetVisible(0);
        mCur18.SetVisible(1);
        nw4r::math::VEC3 buf = page->GetPos((u32)v);
        mCur18.setRootPaneTranslate(&buf);
        playUISound(2);
    } else {
        playUISound(5);
    }
}

// Check conditions and update state.
void CItemBoxGrid::SelectCatRow() {
    if ((s32)this->mState != ITEM_GRID_STATE_OPEN) return;
    if (this->mPopupOpen) return;
    if (this->mCursorRow == -1) return;
    if (mConfirmWin.isOpened()) return;
    if (mMessageWin.isOpened()) return;
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) return;
    if (mPresentWin.isActive()) return;
    if (mSortMenu.IsOpen()) return;
    if (this->mInSlotSelect) return;
    this->mCursorRow = -1;
    UpdateCursors();
    RefreshSelectedCellText();
    playUISound(2);
}

// Check prerequisites and return a state code: each sub-window must be
// idle (nonzero -> 0); then 2 while the item box is animating, 5 while a
// confirm prompt is up, otherwise derive from the selected category byte
// (0x527) and the pending-selection byte (0x525).
u8 CItemBoxGrid::GetPromptState() {
    if ((s32)this->mState != ITEM_GRID_STATE_OPEN) return 0;
    if (mNumSelect.IsOpen()) return 0;
    if (mSubMenu.GridSubMenu_IsVisibleFlag()) return 0;
    if (mExchangeWin.isOpen()) return 0;
    if (mPresentWin.isActive()) return 0;
    if (mConfirmWin.isOpened()) return 0;
    if (mMessageWin.isOpened()) return 0;
    if (mSortMenu.IsOpen()) return 2;
    if (mInSlotSelect) return 5;
    u32 cat = mMode;
    if (cat == ITEM_GRID_GAME_CLEAR) return 0x76;
    if (mCursorRow == -1) {
        u32 r = 4;
        if ((u32)mTabCount > 1) r = 3;
        return r;
    }
    if (cat == ITEM_GRID_SELL) return 7;
    if (cat == ITEM_GRID_EXCHANGE) return 6;
    return 1;
}

// Animate grid panels (alt variant).
void CItemBoxGrid::AdvanceOpenAnim() {
    if (!advanceAnimTransform(this->mAnimIn, 1.0f)) return;
    this->mpLayout->SetAnimationEnable(this->mAnimSelect, 0);
    this->mpLayout->SetAnimationEnable(this->mAnimIn, 0);
    this->mpLayout->SetAnimationEnable(this->mAnimInfoIn, 1);
    this->mState = ITEM_GRID_STATE_OPENING_INFO;
}

void CItemBoxGrid::FinishOpenAnim() {
    if (advanceAnimTransform(this->mAnimInfoIn, 1.0f)) {
        this->mState = ITEM_GRID_STATE_OPEN;
        this->mpLayout->SetAnimationEnable(this->mAnimIn, 0);
        this->mpLayout->SetAnimationEnable(this->mAnimInfoIn, 0);
        this->mpLayout->SetAnimationEnable(this->mAnimSelect, 1);
        mIdle = 1;
        RefreshSelectedCellText();
        mCur07.SetVisible(1);
        mCur09.SetVisible(1);
        UpdateCursors();
        if (mNothingToExchange) {
            this->mState = ITEM_GRID_STATE_MESSAGE_OPENING;
            {
                char* msg = BdatTouchStringCell("MNU_shop", "name", 0x27);
                mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                mMessageWin.setKindContent(msg, 0);
                mMessageWin.applyKind(1);
                mMessageWin.openPhase1();
                mCur07.SetVisible(0);
            }
        }
    }
}


namespace nw4r { namespace lyt { class AnimTransform; } }

void CItemBoxGrid::CheckState4_Animate() {
    if (this->mMode != ITEM_GRID_GAME_CLEAR) {
        return;
    }
    advanceAnimTransform(this->mAnimSelect, 1.0f);
}


// Animate grid panels.
void CItemBoxGrid::AdvanceCloseAnim() {
    if (!AnimRewindFrame(this->mAnimInfoIn, 1.0f)) return;
    this->mpLayout->SetAnimationEnable(this->mAnimInfoIn, 0);
    this->mpLayout->SetAnimationEnable(this->mAnimSelect, 0);
    this->mpLayout->SetAnimationEnable(this->mAnimIn, 1);
    this->mState = ITEM_GRID_STATE_CLOSING;
}

void CItemBoxGrid::FinishCloseAnim() {
    float f = 1.0f;
    nw4r::lyt::AnimTransform* obj = this->mAnimIn;
    if (AnimRewindFrame(obj, f)) {
        mIdle = 1;
        this->mState = ITEM_GRID_STATE_CLOSED;
        mCur07.SetVisible(0);
    }
}
void CItemBoxGrid::FinishNumSelect() {
    if (mNumSelect.IsIdle()) {
        this->mState = ITEM_GRID_STATE_OPEN;
        mPopupOpen = 0;
        mCur07.SetVisible(1);
        UpdateCursors();
        if (mGemsReturned) {
            mGemsReturned = 0;
            this->mState = ITEM_GRID_STATE_MESSAGE_OPENING;
            {
                char* msg = BdatTouchStringCell("MNU_shop", "name", 0x10);
                mMessageWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                mMessageWin.setKindContent(msg, 0);
                mMessageWin.applyKind(1);
                mMessageWin.openPhase1();
                mCur07.SetVisible(0);
            }
        }
    }
}
// Handle sub-object activation.
void CItemBoxGrid::ShowSubMenuCur() {
    if (!mSubMenu.GridSubMenu_IsOpenedFlag()) return;
    this->mState = ITEM_GRID_STATE_SUBMENU;
    mCur18.setRootPaneTranslate(&GridSubMenu_GetCursorPos(&mSubMenu));
    mCur18.SetVisible(1);
}


void CItemBoxGrid::DispatchSubmenuConfirm() {
    if (!mSubMenu.GridSubMenu_IsOpenedFlag()) return;
    mState = ITEM_GRID_STATE_OPEN;
    if (mSubMenu.getOptionCount() == 2) {
        // Confirmed: dispatch on the selected cell's category byte.
        s32 val = this->mTabIndex;
        if (mTabCategories[val] == 0xa) {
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
    if (mTabCategories[val] == 0xd) {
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
        char* subMsg = 0;   // optional second dialog line
        u32 showDetail = 0;

        if (cf::CfGameManager::isCharJoined(nameIdx)) {
            cf::CtrlObjectParamEntry* save = CtrlObjectParam_GetCharEntry(nameIdx);
            // Learn state of art `artIdx` in the character's current arts row.
            u8 row = save->getCurrentRowKey();
            cf::CtrlObjectParamArtsState* rec = &save->artsTable.rows[row].arts[artIdx];
            BOOL seenNew = 0;

            switch (catVal) {
            case 1:
                if (rec->mLevel) {
                    msg = BdatTouchStringCell("MNU_battle", "name", 0x40);
                } else {
                    showDetail = 1;
                    seenNew = 1;
                    subMsg = BdatTouchStringCell("MNU_battle", "name", 0x39);
                    save->claimArtsSlotRow(paramVal);
                }
                break;
            case 2:
                if (rec->mLevel == 0) {
                    msg = BdatTouchStringCell("MNU_battle", "name", 0x41);
                } else if ((rec->mFlags >> 7) & 1) {
                    msg = BdatTouchStringCell("MNU_battle", "name", 0x40);
                } else {
                    rec->mFlags |= 0x80;
                    showDetail = 1;
                    seenNew = 1;
                    subMsg = BdatTouchStringCell("MNU_battle", "name", 0x3a);
                    countPlayAward(0x46);
                }
                break;
            case 3:
                if (rec->mLevel == 0) {
                    msg = BdatTouchStringCell("MNU_battle", "name", 0x41);
                } else if ((rec->mFlags >> 6) & 1) {
                    msg = BdatTouchStringCell("MNU_battle", "name", 0x40);
                } else {
                    rec->mFlags |= 0xc0;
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
        mMessageWin.openPhase1();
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
        mMessageWin.setKindContent(msg, 0);
        mMessageWin.applyKind(1);
        mMessageWin.openPhase1();
        mCur07.SetVisible(0);
    } else {
        mCur07.SetVisible(1);
    }
    mPopupOpen = 0;
}

// Handle sub-object activation with copy.
void CItemBoxGrid::ShowExchangeCur() {
    if (!mExchangeWin.isIdle()) return;
    this->mState = ITEM_GRID_STATE_EXCHANGE;
    mCur18.SetVisible(1);
    u8 val529 = mSelectCount;
    mCur18.setRootPaneTranslate(&ExWin_CopyPanePair(&mExchangeWin, val529));
}

// Check if sub-obj is active; set state to 3 and clear flag.
void CItemBoxGrid::FinishExchange() {
    if (mExchangeWin.isIdle()) {
        this->mState = ITEM_GRID_STATE_OPEN;
        mPopupOpen = 0;
    }
}

// Handle sub-object activation (variant).
void CItemBoxGrid::ShowPresentCur() {
    if (!mPresentWin.isSettled()) return;
    this->mState = ITEM_GRID_STATE_PRESENT;
    mCur11.setRootPaneTranslate(&mPresentWin.getFacePos());
    mCur11.SetVisible(1);
}

// Check if sub-obj is active; set state to 3 and clear flag.
void CItemBoxGrid::FinishPresent() {
    if (mPresentWin.isSettled()) {
        this->mState = ITEM_GRID_STATE_OPEN;
        mPopupOpen = 0;
    }
}

// Check system window; if active, set state and call helpers.
void CItemBoxGrid::OnSysWinOpen() {
    if (mConfirmWin.isActive()) {
        this->mState = ITEM_GRID_STATE_CONFIRM;
        mCur18.SetVisible(1);
        UpdateCursors();
    }
}

// Handle system window state change.
void CItemBoxGrid::HandleSysWinOK() {
    if (!mConfirmWin.isActive()) return;
    if (!this->mSysWinChoice) {
        u8 idx = this->mTabIndex;
        u8 cat = this->mTabCategories[(s8)idx];
        u32 diff = cat - 2;
        if (diff <= 7) {
            mNumSelect.SetArrowVisible(0);
        } else {
            mNumSelect.SetArrowVisible(1);
        }
        mNumSelect.Open();
        this->mState = ITEM_GRID_STATE_SELL_OPENING;
        this->mPopupOpen = 1;
    } else {
        this->mState = ITEM_GRID_STATE_OPEN;
        mCur07.SetVisible(1);
        UpdateCursors();
    }
}

// Handle system window activation.
void CItemBoxGrid::FinishSysWin() {
    if (!mMessageWin.isActive()) return;
    this->mState = ITEM_GRID_STATE_OPEN;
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

// Check conditions; set flags.
void CItemBoxGrid::SetGridReady() {
    // Guard chain: the message object at +0x44 and the list at +0x40 must be
    // live, and the three global table pointers must all be non-null, before
    // the busy/dirty flags are set.  The exit label keeps retail's
    // `bne store; blr` gate layout (see MWCC_CASES goto-gate pattern).
    if (this->mpLayout == 0) goto exit;
    if (this->mIconArcResAcc == 0) goto exit;
    if (itemBoxGrid_shopItemTypeTable == 0) goto exit;
    if (itemBoxGrid_shopSkillTable == 0) goto exit;
    if (itemBoxGrid_shopItemIdTable != 0) goto store;
    goto exit;
exit:
    return;
store:
    this->mReady = 1;
    this->mLoaded = 1;
    return;
}

// Resolve the cell's detail-message id and show it: per-item-type message
// lookups (equipment by the +0x54 slot-status name row 0x144..0x149, arts by
// the byte7>>2 subtype, skill items 0x155), each falling back to the +0x3C
// accessor's default label, then a kind name-table fallback, the list-tab
// override when bt is set, and finally the shared sprintf + PaneSetTexPaletteByName
// show.
void CItemBoxGrid::ShowCellIcon(u32 kind, CItemData* item, u16 idx, u32 bt) {
    CItemData* obj = item ? item : 0;
    TPLPalette* tex = 0;
    char* name;
    if (obj) {
        u32 type = (obj->field_00 >> 16) & 0xF;
        if (type == 3) {
            name = 0;
            CItemImpl* inst = CItem_initItemImplInstances(obj);
            u16 st = inst->getSkillId(obj);
            u8 c = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", (u16)st);
            switch (c) {
            case 4: name = MakeTplNameSysFile(0x144); break;
            case 5: name = MakeTplNameSysFile(0x145); break;
            case 6: name = MakeTplNameSysFile(0x146); break;
            case 7: name = MakeTplNameSysFile(0x147); break;
            case 8: name = MakeTplNameSysFile(0x148); break;
            case 9: name = MakeTplNameSysFile(0x149); break;
            }
            if (name) {
                tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, name, 0));
            } else {
                tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
            }
        } else if (type == 9) {
            CItemImpl* inst = CItem_initItemImplInstances(obj);
            u16 hasArts = (u16)inst->isCylinder(obj);
            if (hasArts == 0) {
                if (obj->IsKind9State2()) {
                    name = MakeTplNameSysFile(0x155);
                    tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, name, 0));
                } else {
                    name = 0;
                    int v = (obj->field_07 >> 2) & 0x3F;
                    switch (v) {
                    case 4: name = MakeTplNameSysFile(0x144); break;
                    case 5: name = MakeTplNameSysFile(0x145); break;
                    case 6: name = MakeTplNameSysFile(0x146); break;
                    case 7: name = MakeTplNameSysFile(0x147); break;
                    case 8: name = MakeTplNameSysFile(0x148); break;
                    case 9: name = MakeTplNameSysFile(0x149); break;
                    }
                    if (name) {
                        tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, name, 0));
                    } else {
                        tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
                    }
                }
            } else {
                // origin arts - same byte7>>2 subtype mapping
                name = 0;
                int v = (obj->field_07 >> 2) & 0x3F;
                switch (v) {
                case 4: name = MakeTplNameSysFile(0x144); break;
                case 5: name = MakeTplNameSysFile(0x145); break;
                case 6: name = MakeTplNameSysFile(0x146); break;
                case 7: name = MakeTplNameSysFile(0x147); break;
                case 8: name = MakeTplNameSysFile(0x148); break;
                case 9: name = MakeTplNameSysFile(0x149); break;
                }
                if (name) {
                    tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, name, 0));
                } else {
                    tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
                }
            }
        }
    }
    if (!tex) {
        if (kind) {
            u16 v = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon_base", kind);
            name = MakeTplNameSysFile(v);
            tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, name, 0));
            if (!tex) {
                tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
            }
        } else {
            tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
        }
    }
    if (bt) {
        u8 cat = this->mTabCategories[this->mTabIndex];
        if (cat == CItemBoxGridFull::ITEM_BOX_CATEGORY_CRYSTAL) {
            tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, "mf00_reg10_base21.tpl", 0));
        } else {
            tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, "mf00_reg10_base20.tpl", 0));
        }
    }
    if (tex) {
        char buf[32];
        sprintf(buf, "pic_btnbs%02d", idx + 1);
        PaneSetTexPaletteByName(this->mpLayout, buf, tex);
    }
}

// Resolve the cell's detail-message id and show it: per-item-type message
// lookups (equipment 0x197..0x192 by the +0x08 slot value, arts 0x191..0x18d
// for skill items, 0x19c..0x198 for origin arts), each falling back to the
// +0x3C accessor's default label when the lookup yields nothing, then a kind
// name-table fallback, and finally the shared sprintf + PaneSetTexPaletteByName show.
void CItemBoxGrid::ShowCellBadge(u32 kind, CItemData* item, u16 idx) {
    CItemData* obj = item ? item : 0;
    TPLPalette* tex = 0;
    char* name;
    if (obj) {
        u32 type = (obj->field_00 >> 16) & 0xF;
        if (type == 3) {
            name = 0;
            CItemImpl* inst = CItem_initItemImplInstances(obj);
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
                tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, name, 0));
            } else {
                tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
            }
        } else if (type == 9) {
            CItemImpl* inst = CItem_initItemImplInstances(obj);
            u16 hasArts = (u16)inst->isCylinder(obj);
            if (hasArts == 0) {
                if (obj->IsKind9State2()) {
                    // skill item - use the 0x191..0x18d mapping below
                } else {
                    u32 w = obj->field_00;
                    int isArts = 0;
                    u32 t = (w >> 16) & 0xF;
                    if (t == 9 && (u8)(obj->field_07 & 3) == 1) isArts = 1;
                    if (!isArts && t != 9) goto done_item;
                }
                name = 0;
                CItemImpl* inst2 = CItem_initItemImplInstances(obj);
                u16 v = (u16)inst2->getRank(obj);
                switch (v) {
                case 1: name = MakeTplNameSysFile(0x191); break;
                case 2: name = MakeTplNameSysFile(0x190); break;
                case 3: name = MakeTplNameSysFile(0x18f); break;
                case 4: name = MakeTplNameSysFile(0x18e); break;
                case 5: name = MakeTplNameSysFile(0x18d); break;
                }
                if (name) {
                    tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, name, 0));
                } else {
                    tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
                }
            } else {
                // origin arts - use the 0x19c..0x198 mapping
                name = 0;
                CItemImpl* inst3 = CItem_initItemImplInstances(obj);
                u16 v = (u16)inst3->getRank(obj);
                switch (v) {
                case 1: name = MakeTplNameSysFile(0x19c); break;
                case 2: name = MakeTplNameSysFile(0x19b); break;
                case 3: name = MakeTplNameSysFile(0x19a); break;
                case 4: name = MakeTplNameSysFile(0x199); break;
                case 5: name = MakeTplNameSysFile(0x198); break;
                }
                if (name) {
                    tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, name, 0));
                } else {
                    tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
                }
            }
        }
    }
done_item:
    if (!tex) {
        if (kind) {
            u16 v = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", kind);
            name = MakeTplNameSysFile(v);
            tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, name, 0));
            if (!tex) {
                tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
            }
        } else {
            tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
        }
    }
    if (tex) {
        char buf[32];
        sprintf(buf, "pic_icon%02d", idx + 1);
        PaneSetTexPaletteByName(this->mpLayout, buf, tex);
    }
}

// Set the item-box cell caption: format the cell number (idx+1) into one
// buffer and the state message into another, then pass both to the layout.
// The message depends on the item's kind nibble and the signed category byte:
// - kind nibble 3/9 (stackable count items): slot-count text resolved via
//   BdatTouchStringCell between tags 0x14f/0x158 (30 minus the slot count).
// - category > 0: sprintf with the raw category value.
// - category == 0 / unlisted negatives: plain default string.
// - category -2/-3: language-specific strings returned by
//   getErrMesText16/getErrMesText15 are used AS the format string, and the
//   matching pane-colour tag pair goes through PaneMatSetTevColorsByName.
// -O4,s: retail keeps a stmw r29 block save.
void CItemBoxGrid::SetCellCaption(s8 kind, CItemData* item, u16 idx) {
    CItemData* it = (item != 0) ? item : 0;
    char nameBuf[0x20];
    char msgBuf[0x20];
    sprintf(nameBuf, "txt_num%02d", idx + 1);

    // Kind nibble of the item's descriptor word; 0 when there is no item.
    u32 sel;
    if (it != 0) {
        sel = ((it->field_00 >> 16) & 0xF);
    } else {
        sel = 0;
    }

    if ((u8)sel == 3 || (u8)sel == 9) {
        CItemImpl* inst = CItem_initItemImplInstances(it);
        u32 cnt = (u32)inst->getRank(it);
        char* msg = BdatTouchStringCell("MNU_item", "name",
                                  (u32)(0x1e - ((cnt & 0xFF) - 1)));
        sprintf(msgBuf, "%s", msg);
        PaneMatSetTevColorsByName(this->mpLayout, nameBuf, &itemBoxGrid_shopLabelNeutralTop, &itemBoxGrid_shopLabelNeutralBottom);
    } else if (kind > 0) {
        sprintf(msgBuf, "%d", kind);
        PaneMatSetTevColorsByName(this->mpLayout, nameBuf, &itemBoxGrid_shopLabelNeutralTop, &itemBoxGrid_shopLabelNeutralBottom);
    } else if (kind == 0) {
        sprintf(msgBuf, "");
    } else if (kind == -2) {
        sprintf(msgBuf, getErrMesText16());
        PaneMatSetTevColorsByName(this->mpLayout, nameBuf, &itemBoxGrid_shopLabelSelectedTop, &itemBoxGrid_shopLabelSelectedBottom);
    } else if (kind == -3) {
        sprintf(msgBuf, getErrMesText15());
        PaneMatSetTevColorsByName(this->mpLayout, nameBuf, &itemBoxGrid_shopValueSelectedTop, &itemBoxGrid_shopValueSelectedBottom);
    } else {
        sprintf(msgBuf, "");
    }
    LayoutSetTextBoxText(this->mpLayout, nameBuf, msgBuf, 0);
}

// Show the cell-count label on the item box: format "x N" into a stack
// buffer, resolve the image pane through the +0x3C accessor's default label
// (overridden by the category-specific label when kind is 1 or 2, and by the
// flag-driven overlay labels), then hand the buffer to the layout via
// PaneSetTexPaletteByName.
void CItemBoxGrid::ShowCellCount(u8 kind, int flag2, int flag3, u32 idx) {
    char buf[0x20];
    sprintf(buf, "pic_eq%02d", idx + 1);

    TPLPalette* tex =
        static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
    if (kind == 1) {
        tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_reg00_eq00.tpl", 0));
    } else if (kind == 2) {
        tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_reg00_eq03.tpl", 0));
    }
    if (flag3) {
        tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_reg00_eq04.tpl", 0));
    }
    if (flag2) {
        tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_reg00_eq02.tpl", 0));
    }

    if (tex) {
        PaneSetTexPaletteByName(this->mpLayout, buf, tex);
    }
}

// Format the current tab's header text: build the category label via the
// switch-driven sprintf (jump table), resolve the pane through the +0x40
// accessor (falling back to +0x3C's default label), then write the
// "<label> <idx+1>" string into the layout. -O4,s gives the
// retail stmw r28 prologue (4 saved regs).
// Case layout per retail jump table jumptable_eu_80534694: slots 0/1 share
// the exit (cases 0 and 1 skip the label lookup buffer), slots 2..13 map to
// the twelve label formats 0x40b..0x4f2.
void CItemBoxGrid::SetTabHeader(int cat, int idx) {
    char buf[32];
    char tmp[32];
    TPLPalette* tex;
    if (cat != 0) {
        switch (cat) {
        case 1: break;
        case 2: sprintf(buf, "mf00_reg20_cat00.tpl"); break;
        case 3: sprintf(buf, "mf00_reg20_cat07.tpl"); break;
        case 4: sprintf(buf, "mf00_reg20_cat01.tpl"); break;
        case 5: sprintf(buf, "mf00_reg20_cat02.tpl"); break;
        case 6: sprintf(buf, "mf00_reg20_cat03.tpl"); break;
        case 7: sprintf(buf, "mf00_reg20_cat04.tpl"); break;
        case 8: sprintf(buf, "mf00_reg20_cat05.tpl"); break;
        case 9: sprintf(buf, "mf00_reg20_cat06.tpl"); break;
        case 10: sprintf(buf, "mf00_reg20_cat09.tpl"); break;
        case 11: sprintf(buf, "mf00_reg20_cat10.tpl"); break;
        case 12: sprintf(buf, "mf00_reg20_cat11.tpl"); break;
        case 13: sprintf(buf, "mf00_reg20_cat08.tpl"); break;
        }
        tex = static_cast<TPLPalette*>(this->mIconArcResAcc->GetResource(0x74696d67, buf, 0));
        if (!tex) {
            tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
        }
    } else {
        tex = static_cast<TPLPalette*>(this->mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
    }
    if (tex) {
        sprintf(tmp, "pic_cat%02d", idx + 1);
        PaneSetTexPaletteByName(this->mpLayout, tmp, tex);
    }
}

// Format text and set on layout pane.
void CItemBoxGrid::SetCellMarkVis(bool val, u32 idx) {
    char buf[32];
    sprintf(buf, "pic_slct%02d", idx + 1);
    nw4r::lyt::Layout* obj = this->mpLayout;
    nw4r::lyt::Pane* sub = obj->GetRootPane();
    nw4r::lyt::Pane* ret = sub->FindPaneByName(buf, 1);
    ret->SetVisible(val);
}

// Refresh the 12 category tabs: format each tab label, tint it per the
// current page (cat-4/2/0xB use the "active" palette, others the plain one),
// then update the two tab text panes. Afterwards rebuild the sub-grid if in
// category mode (0x527 == 2). No pragma: retail's stmw r26 prologue is the
// plain -O4 shape, so keep exactly six long-lived values (cat, isOtherTab,
// i, isCurTab, string base, self).
void CItemBoxGrid::RefreshCategoryTabs() {
    int count;
    bool isCurTab;
    u32 i;
    for (i = 0; i < 12; i++) {
        char buf1[32];
        char buf2[32];
        int tabNum = (u8)i + 1;
        sprintf(buf1, "pic_tbbcon%02d", tabNum);
        sprintf(buf2, "pic_tbbcof%02d", tabNum);
        isCurTab = false;
        bool isOtherTab = false;
        u8 cat = mTabCategories[(u8)i];
        if (cat != 0) {
            if ((u8)i == this->mTabIndex) {
                isCurTab = true;
                isOtherTab = false;
            } else {
                isCurTab = false;
                isOtherTab = true;
            }
            if ((u32)(cat - 4) <= 4 || (s32)cat == CItemBoxGridFull::ITEM_BOX_CATEGORY_WEAPON || (s32)cat == CItemBoxGridFull::ITEM_BOX_CATEGORY_11) {
                PaneMatSetTevColorsByName(mpLayout, buf1, &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
                PaneMatSetTevColorsByName(mpLayout, buf2, &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            } else {
                PaneMatSetTevColorsByName(mpLayout, buf1, &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
                PaneMatSetTevColorsByName(mpLayout, buf2, &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            }
        }
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane();
        nw4r::lyt::Pane* t1 = pane->FindPaneByName(buf1, 1);
        t1->SetVisible(isCurTab);
        pane = mpLayout->GetRootPane();
        nw4r::lyt::Pane* t2 = pane->FindPaneByName(buf2, 1);
        t2->SetVisible(isOtherTab);
        SetTabHeader(cat, (u8)i);
    }
    MoveTabPage(0);
    if (mMode == ITEM_GRID_EXCHANGE) {
        CItemBoxGridFull* grid = &mGrid;
        mNothingToExchange = 0;
        grid->PopulateGridEntries(mTabCategories[0], 0, mExchangeItemId, mNpcId);
        count = grid->mCount;
        grid->PopulateGridEntries(mTabCategories[1], 0, mExchangeItemId, mNpcId);
        int count2 = grid->mCount;
        if (count == 0 && count2 == 0) {
            mNothingToExchange = 1;
        }
    }
    RebuildGridCat();
}

void CItemBoxGrid::RebuildGridCat() {
    CItemBoxGridFull* sub = &mGrid;
    sub->PopulateGridEntries(this->mTabCategories[this->mTabIndex], 0, this->mExchangeItemId, this->mNpcId);
    if (this->mMode == ITEM_GRID_GAME_CLEAR) {
        sub->CompactGridEntries();
    }
    setLayoutTextBoxNumber(this->mpLayout,
                  "txt_pg01",
                  (u8)sub->CalcPageCount());
    RebuildGridUI();
    RefreshSelectedCellText();
    RefreshSortMenu();
    if (mInfo.GetState() != 0) {
        mInfo.HidePanes(this->mTabCategories[this->mTabIndex]);
    }
}

// Rebuilds the item-box grid UI: shows/hides the row panes for the current
// row count/page, then pushes all 30 entries' state back into the widgets.
// Keep `rows` full-width: retail converts (10 - rows) through the u8 truncate
// and holds the raw return in a callee-saved register across both loops.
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

// Refreshes the grid UI text for the selected cell. Retail computes the
// selected index unconditionally from the raw bytes, then special-cases the
// "no selection" rows (-1/-2).
void CItemBoxGrid::RefreshSelectedCellText() {
    s8 idx = mCursorCol + mCursorRow * 10;
    CItemBoxGridFull* sub = &mGrid;
    if (mCursorRow == -1) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", GetCatLabelMsg(), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", "", 0);
    } else if (mCursorRow == -2) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", "", 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", "", 0);
    } else {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_name", sub->FormatCellName((u16)idx), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", sub->FormatCellItemName(idx), mTagProcessor);
    }
    u32 qty;
    if (mMode == ITEM_GRID_EXCHANGE) {
        CItemData* obj = sub->GetCellItemPtr(idx);
        u16 kind = sub->GetCellKind(idx);
        sub->CheckCellState(idx);  // result unused in retail
        qty = mCursorRow <= -1 ? 0 : sub->GetScaledItemValue(kind, obj, mNpcId);
    } else {
        qty = mCursorRow <= -1 ? 0 : sub->GetCellSellPrice(idx);
    }
    char buf[0x20];
    sprintf(buf, "%d%s", qty, BdatTouchStringCell("MNU_item", "name", 3));
    LayoutSetTextBoxText(mpLayout, "txt_buyvalue02", buf, 0);
    if (mInfo.GetState()) {
        mInfo.SetItem(mCursorRow <= -1 ? 0 : sub->GetCellKind(idx),
                      mCursorRow <= -1 ? 0 : sub->GetCellItemPtr(idx), 1);
        mInfo.SetNamedText(1, mCursorRow <= -1 ? 0 : sub->FormatCellName((u16)idx));
        mInfo.SetCounts(sub->CountMarkedCells(), sub->GetCategoryCap());
    }
}

// Tab-page mover: rewrites the "N/total" tab labels for the new page
// (wrapping around the page count at +0x6e) and refreshes the 12 overlay
// panes with the colour pair matching the current category.
void CItemBoxGrid::MoveTabPage(int val) {
    s8 buf[2];
    buf[0] = this->mTabIndex;
    buf[1] = val != 0 ? this->mTabIndex + 1 : this->mTabIndex - 1;
    if (buf[1] < 0) {
        buf[1] = mTabCount - 1;
    } else if (buf[1] >= mTabCount) {
        buf[1] = 0;
    }
    for (u32 i = 0; i < 2; i++) {
        char pane1[32];
        char pane2[32];
        sprintf(pane1, "pic_tbbcon%02d", buf[(u8)i] + 1);
        sprintf(pane2, "pic_tbbcof%02d", buf[(u8)i] + 1);
        bool isCurTab = false;
        s32 idx = buf[(u8)i];
        bool isOtherTab = false;
        if (mTabCategories[idx] != 0) {
            if (idx == this->mTabIndex) {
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
        u8 cat = this->mTabCategories[this->mTabIndex];
        if ((u32)(cat - 4) <= 4 || (s32)cat == CItemBoxGridFull::ITEM_BOX_CATEGORY_WEAPON || (s32)cat == CItemBoxGridFull::ITEM_BOX_CATEGORY_11) {
            // Layout pointer re-derived per call: PaneMatSetTevColorsByName clobbers
            // memory, so MWCC reloads *(p+0x44) before every call.
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco00", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco01", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco02", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco03", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco04", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco05", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco06", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco07", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco08", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole01", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole02", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole03", &itemBoxGrid_slotLabelDownTop, &itemBoxGrid_slotLabelDownBottom);
        } else {
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco00", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco01", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco02", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco03", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco04", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco05", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco06", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco07", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_bxbco08", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole01", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole02", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
            PaneMatSetTevColorsByName(mpLayout, "pic_hole03", &itemBoxGrid_slotLabelUpTop, &itemBoxGrid_slotLabelUpBottom);
        }
    }
}

// Refresh the cursor-position readouts: when the +0x4ac window is up, feed
// its cursor position into the +0xa0 cursor; otherwise compute the selected
// cell's pane position (AccumPaneWorldPos), scale its x by the label pane's
// +0x44 factor, and drive the +0x70/+0xb8 cursors with it.
void CItemBoxGrid::UpdateCursors() {
    if (mConfirmWin.isOpened()) {
        mCur18.setRootPaneTranslate(&CSysWin::getPaneScreenPos(&mConfirmWin, mSysWinChoice));
        return;
    }
    s8 idx = mCursorRow;
    if (idx == -2) {
        nw4r::lyt::Pane* t1 = this->mpLayout->GetRootPane()->FindPaneByName("nul_button", 1);
        nw4r::math::VEC3 posT2 = AccumPaneWorldPos(t1);
        nw4r::lyt::Pane* t2 = this->mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
        posT2.x = posT2.x * t2->GetScale().x;
        mCur16.setRootPaneTranslate(&posT2);
        mCur07.SetVisible(0);
        mCur16.SetVisible(1);
        return;
    }
    if (idx == -1) {
        char str[32];
        sprintf(str, "pic_cat%02d", this->mTabIndex + 1);
        nw4r::lyt::Pane* t1 = this->mpLayout->GetRootPane()->FindPaneByName(str, 1);
        nw4r::math::VEC3 posT1 = AccumPaneWorldPos(t1);
        nw4r::lyt::Pane* t2 = this->mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
        posT1.x = posT1.x * t2->GetScale().x;
        mCur07.setRootPaneTranslate(&posT1);
        mCur07.SetVisible(1);
        mCur16.SetVisible(0);
        return;
    }
    {
        char str[32];
        sprintf(str, "pic_icon%02d", mCursorCol + idx * 10 + 1);
        nw4r::lyt::Pane* t1 = this->mpLayout->GetRootPane()->FindPaneByName(str, 1);
        nw4r::math::VEC3 posDef = AccumPaneWorldPos(t1);
        nw4r::lyt::Pane* t2 = this->mpLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
        posDef.x = posDef.x * t2->GetScale().x;
        mCur07.setRootPaneTranslate(&posDef);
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
    case 2:
        sortNames[0] = 68;
        sortNames[1] = 70;
        sortNames[2] = 85;
        sortNames[3] = 86;
        sortNames[4] = 71;
        sortNames[5] = 72;
        sortNames[6] = 69;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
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
    case 9:
        sortNames[0] = 68;
        sortNames[1] = 89;
        sortNames[2] = 88;
        sortNames[3] = 69;
        break;
    case 3:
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
    case 13:
        sortNames[0] = 68;
        sortNames[1] = 82;
        sortNames[2] = 83;
        sortNames[3] = 69;
        break;
    case 10:
        sortNames[0] = 68;
        sortNames[1] = 106;
        sortNames[2] = 80;
        sortNames[3] = 81;
        sortNames[4] = 69;
        break;
    case 11:
        sortNames[0] = 68;
        sortNames[1] = 80;
        sortNames[2] = 81;
        sortNames[3] = 69;
        break;
    case 12:
        sortNames[0] = 68;
        break;
    }
    u16 sel = CItemBlock_getFlag120EC(cat);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01",
                             BdatTouchStringCell("MNU_item", "name", sortNames[sel]), 0);
    if (mSortMenu.IsReady()) {
        mSortMenu.Clear();
        for (u8 i = 0; ; i++) {
            if (sortNames[i] <= 0) break;
            mSortMenu.Add(BdatTouchStringCell("MNU_item", "name", sortNames[i]));
        }
        mSortMenu.SetSelect(mSortCursor + mSortTop);
    }
}

// Unequip helper: scans the 8 party member slots for a member holding item
// `id`. Category 3 searches every item of the 6 sub-categories (MWCC hoists the
// scan list initializer copy out of the loop) and clears the owning
// slot via the item's vtable+0x44 method; equipment categories (2, 4-8)
// compare the member's slot field and clear it with the dedicated setter.
// Category 3 returns as soon as one item was cleared (no camera pass). An
// equipment match syncs the member's param from its actor, then runs one
// camera/enum-list pass that finds the on-screen move object for that player
// and detaches it, and returns.
void CItemBoxGrid::UnequipPartyItem(int kind, int id) {
    u8 pass;
    for (pass = 1; pass <= 8; pass++) {
        cf::CtrlObjectParamEntry* obj = CtrlObjectParam_GetCharEntry(pass);
        if ((u32)kind == 3) {
            int found = 0;
            u8 cats[6] = {2, 4, 5, 6, 7, 8};
            u8 i;
            for (i = 0; i < 6; i++) {
                u8 cat = cats[i];
                u16 count = CItemBlock_countKindSlots(cat);
                u16 j;
                for (j = 0; j < count; j++) {
                    CItemData* item = CItem_kindPtr(cat, j);
                    if (item && item->field_00) {
                        CItemImpl* inst = CItem_initItemImplInstances(item);
                        u8 num = (u8)inst->getSlotNum(item);
                        u8 k;
                        for (k = 0; k < num; k++) {
                            int sv = (s16)CItem_initItemImplInstances(item)->getSlotGemId(
                                item, k);
                            if (sv == -1) continue;
                            if (sv != id) continue;
                            CItem_initItemImplInstances(item)->setSlotGemId(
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
            // Equipment slots: only a member actually wearing `id` proceeds.
            switch (kind) {
            case 2: {
                int v = obj->equip.items[5];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot5(-1);
                break;
            }
            case 4: {
                int v = obj->equip.items[0];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot0(-1);
                break;
            }
            case 5: {
                int v = obj->equip.items[1];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot1(-1);
                break;
            }
            case 6: {
                int v = obj->equip.items[2];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot2(-1);
                break;
            }
            case 7: {
                int v = obj->equip.items[3];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot3(-1);
                break;
            }
            case 8: {
                int v = obj->equip.items[4];
                if (v == -1 || v != id) continue;
                obj->setEquipSlot4(-1);
                break;
            }
            }
            obj->syncParamFromActor();
            // Camera pass: filter the scene enum list by this player and detach
            // its move object when the player index matches.
            u32 names[3] = {0x10, 0x100000, 0x200000};
            CfEnumListHolder holder;
            u8 i;
            for (i = 0; i < 3; i++) {
                holder.get()->startEnumObjects(names[i], 0);
                cf::CfObjEnumList* list = holder.get();
                if (list->mObjList.mCount >= 1) {
                    list = holder.get();
                    cf::CfObjEnumList::sObjInfo* slot = list->getEntryAt(0);
                    if (slot->object) {
                        cf::CfObjectPc* mv = getCfObjectPc(static_cast<cf::CfObjectMove*>(slot->object));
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

// Handle item event dispatch.
void CItemBoxGrid::DispatchItemEvt(CItemData* item, int count) {
    if (!item) return;
    if (count < 1) {
        CItem_initItemImplInstances(item)->clear(item);
    } else {
        u32 w = item->field_00;
        item->initFromFamily(w >> 20, count);
    }
}

// Cast-only vtable interface for the object returned by
// CItem_initItemImplInstances: with -RTTI on, MWCC prepends 2 hidden RTTI
// header entries, so the Nth declared virtual sits at 4*(N+2). Real virtual
// dispatch reproduces the retail `lwz r12,0(r3); lwz r12,<off>(r12)`
// sequence; manual `(*(void***)x)[N]` casts color a scratch r5 instead.
// Dispatch based on entry category.
char* CItemBoxGrid::GetCatLabelMsg() {
    u8 cat = this->mTabCategories[this->mTabIndex];
    u32 result = 0;
    switch (cat) {
        case 2:  result = 0x33; break;
        case 3:  result = 0x3C; break;
        case 4:  result = 0x34; break;
        case 5:  result = 0x35; break;
        case 6:  result = 0x36; break;
        case 7:  result = 0x37; break;
        case 8:  result = 0x38; break;
        case 9:  result = 0x3D; break;
        case 10: result = 0x3E; break;
        case 11: result = 0x39; break;
        case 12: result = 0x3B; break;
        case 13: result = 0x3A; break;
    }
    if (result) {
        return BdatTouchStringCell("MNU_item", "name", result);
    }
    return 0;
}

// Check item teachability: look up the short-kind row in the arts table
// (::cf::CfBdat::spItmArtsListFileData) and test the character's learned-arts flags at
// charData + count*0x49 + (table byte << 1). Returns 1 when the flag test
// fails (item not yet learned); 0 when it is already learned.
u32 CItemBoxGrid::IsItemTeachable(u16 kind) {
    BdatHeader* bdat = ::cf::CfBdat::spItmArtsListFileData;
    BdatGetItemType(kind);
    u16 shortKind = BdatGetItemId(kind);
    u8 flag = BdatGetU8Direct(bdat, "memory_type", shortKind);
    u8 v;
    u8 charId = BdatGetU8Direct(bdat, "pc_type", shortKind);
    u8 unk = BdatGetU8Direct(bdat, "get_arts", shortKind);
    v = BdatGetU8ByTableKey("pc_arts", "idx", unk);
    cf::CtrlObjectParamEntry* lookup = CtrlObjectParam_GetCharEntry(charId);
    u8 row = (u8)lookup->getCurrentRowKey();
    cf::CtrlObjectParamArtsState* entry = &lookup->artsTable.rows[row].arts[v];
    switch (flag) {
    case 1:
        if (entry->mLevel != 0) return 0;
        break;
    case 2:
        if ((entry->mFlags >> 7) & 1) return 0;
        break;
    case 3:
        if ((entry->mFlags >> 6) & 1) return 0;
        break;
    }
    return 1;
}


// CItemBoxGrid::OnFileEvent - file-load completion dispatch. Four pending
// load slots are keyed by the event's file handle: +0x28 builds the whole
// item-box layout (fonts, animations, cursors, colour tables), +0x2c loads
// the secondary arc, +0x30/+0x34 register two BDAT tables.
bool CItemBoxGrid::OnFileEvent(CEventFile* pEventFile) {
    if (mArcFile == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x28000, "CItemBoxGrid", 0);
        CLayoutRegionScope guard(&mMemRegion);
        void* fileBuf = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileBuf, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf02_box01_box.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf02_box01_box_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc, "mf02_box01_box_in_info.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimSelect, mArcResAcc, "mf02_box01_box_slct.brlan");
        ApplyFontToTxtPanes(mpLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());
        nw4r::ut::PackedFont* font60 = getBattleFont01();
        setLayoutTextBoxFont(mpLayout, "txt_pg00", font60);
        setLayoutTextBoxFont(mpLayout, "txt_pg01", font60);
        nw4r::ut::PackedFont* font9C = getBattleFont02();
        for (u8 i = 1; i <= 0x1e; i++) {
            char nameBuf[0x20];
            sprintf(nameBuf, "txt_num%02d", i);
            setLayoutTextBoxFont(mpLayout, nameBuf, font9C);
        }
        setLayoutTextBoxFont(mpLayout, "txt_buyvalue02", font9C);
        // Initial animation visibility: only the 0x48 transform starts shown.
        mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
        mpLayout->SetAnimationEnable(mAnimSelect, 0);
        mpLayout->SetAnimationEnable(mAnimIn, 1);
        mpLayout->Animate(0);
        updatePartyList(0);
        // Bind the tag processor to the message pane.
        nw4r::lyt::Pane* tpPane = mpLayout->GetRootPane()->FindPaneByName("txt_comment", 1);
        if (tpPane != NULL) static_cast<nw4r::lyt::TextBox*>(tpPane)->SetTagProcessor(mTagProcessor);
        // Window title / caption strings.
        char* msgA = BdatTouchStringCell("MNU_item", "name", 5);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_buyvalue01", msgA, 0);
        char* msgB = BdatTouchStringCell("MNU_item", "name", 4);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soattit", msgB, 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", "", 0);
        // Mode-dependent help texture.
        const char* modeStr = cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1";
        u16 msgKey = BdatGetU16ByTableKey("MNU_kyeassign", modeStr, 0x49);
        char* tplName = MakeTplNameSysFile(msgKey);
        nw4r::lyt::ArcResourceAccessor* sysWin = CUICfManager_getArcResourceAccessor();
        TPLPalette* texRes = static_cast<TPLPalette*>(sysWin->GetResource(0x74696D67, tplName, 0));
        if (texRes != NULL) {
            PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", texRes);
            u16 width = texRes->descriptorArray->textureHeader->width;
            u16 height = texRes->descriptorArray->textureHeader->height;
            nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("pic_soatbtn", 1);
            if (pane2 != NULL) pane2->SetSize(nw4r::lyt::Size(width, height));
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
        itemBoxGrid_slotLabelNeutralTop = PaneMatGetS16QuadByName(mpLayout, "pic_tbbcof01", 0);
        itemBoxGrid_slotLabelNeutralBottom = PaneMatGetS16QuadByName(mpLayout, "pic_tbbcof01", 1);
        // Fan the two base colours' kind indices out over the eight table rows.
        itemBoxGrid_slotLabelUpTop.a = itemBoxGrid_slotLabelNeutralTop.a;
        itemBoxGrid_slotLabelUpBottom.a = itemBoxGrid_slotLabelNeutralBottom.a;
        itemBoxGrid_slotLabelDownTop.a = itemBoxGrid_slotLabelNeutralTop.a;
        itemBoxGrid_slotLabelDownBottom.a = itemBoxGrid_slotLabelNeutralBottom.a;
        itemBoxGrid_slotValueNeutralTop.a = itemBoxGrid_slotLabelNeutralTop.a;
        itemBoxGrid_slotValueNeutralBottom.a = itemBoxGrid_slotLabelNeutralBottom.a;
        itemBoxGrid_slotValueUpTop.a = itemBoxGrid_slotLabelNeutralTop.a;
        itemBoxGrid_slotValueUpBottom.a = itemBoxGrid_slotLabelNeutralBottom.a;
        // Build each cursor from a stack temporary handed to the attach helper.
        mCur07 = CCur07(mArcResAcc);
        mCur07.initLayout();
        mCur09 = CCur09(mArcResAcc);
        mCur09.initLayout();
        // Cursor-09 move bounds.
        mCur09.SetTwoPanes(nw4r::math::VEC3(368.0f, -68.0f, 0.0f), nw4r::math::VEC3(-56.0f, -68.0f, 0.0f));
        mCur18 = CCur18(CUICfManager_getArcResourceAccessor());
        mCur18.initLayout();
        mCur16 = CCur16(mArcResAcc);
        mCur16.initLayout();
        mCur11 = CCur11(mArcResAcc);
        mCur11.initLayout();
        mPresentWin.init(mArcResAcc);
        mSubMenu.GridSubMenu_InitLayout(mArcResAcc);
        // Group colour snapshot for the grid cells.
        nw4r::lyt::Pane* grpPane = mpLayout->GetRootPane()->FindPaneByName("txt_num01", 1);
        itemBoxGrid_shopLabelNeutralTop = PaneMatGetS16Quad(grpPane, 0);
        itemBoxGrid_shopLabelNeutralBottom = PaneMatGetS16Quad(grpPane, 1);
        itemBoxGrid_shopLabelSelectedTop.a = itemBoxGrid_shopLabelNeutralTop.a;
        itemBoxGrid_shopLabelSelectedBottom.a = itemBoxGrid_shopLabelNeutralBottom.a;
        itemBoxGrid_shopValueSelectedTop.a = itemBoxGrid_shopLabelNeutralTop.a;
        itemBoxGrid_shopValueSelectedBottom.a = itemBoxGrid_shopLabelNeutralBottom.a;
        char* msgD = BdatTouchStringCell("MNU_item", "name", 7);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_button00", msgD, 0);
        if (mMode != ITEM_GRID_GAME_CLEAR) {
            nw4r::lyt::Pane* iconPane3 = mpLayout->GetRootPane()->FindPaneByName("nul_button", 1);
            iconPane3->SetVisible(false);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_button00", "", 0);
        }
        // Mode 2 (party members): the first member with the relevant skill gets
        // a highlight fade-in driven by PaneMatSetTevColorsByName with inline colour blocks.
        if (mMode == ITEM_GRID_EXCHANGE) {
            cf::CActorParamStatusTable* chp;
            u8 cnt = getPartyCount();
            for (u8 j = 0; j < cnt; j++) {
                chp = &CtrlObjectParam_GetCharEntry(getPartyPcId(j))->mStatusTable;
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
        mArcFile = 0;
        mMemRegion.validateHeap();
        return 1;
    }
    // Secondary arc resource load (+0x2c slot).
    if (mIconFile == pEventFile->mFileHandle) {
        mIconMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100, "CItemBoxGridTex", 0);
        CLayoutRegionScope guard(&mIconMemRegion);
        void* fileBuf = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mIconArcResAcc = CLibLayout::createArcResourceAccessor();
        mIconArcResAcc->Attach(fileBuf, "arc");
        SetGridReady();
        mIconFile = 0;
        mIconMemRegion.validateHeap();
        return 1;
    }
    // BDAT table loads: register the fetched tables in their globals so the
    // item-box screens can look them up later.
    if (mItemBdatFile == pEventFile->mFileHandle) {
        void* data = mItemBdatFile->getData();
        if (CBdat::getInstance()->getFP("MNU_item_mes_a") == NULL)
            CBdat::setBdatEntry(2, data);
        itemBoxGrid_shopItemTypeTable = CBdat::getFP("MNU_item_mes_a");
        itemBoxGrid_shopSkillTable = CBdat::getFP("MNU_item_mes_b");
        SetGridReady();
        mItemBdatFile = 0;
        return 1;
    }
    if (mMesBdatFile == pEventFile->mFileHandle) {
        void* data = mMesBdatFile->getData();
        mMesBdat = data;
        if (CBdat::getInstance()->getFP("MNU_skill") == NULL)
            CBdat::setBdatEntry(5, mMesBdat);
        itemBoxGrid_shopItemIdTable = CBdat::getFP("MNU_skill");
        SetGridReady();
        mMesBdatFile = 0;
        return 1;
    }
    return 0;
}



