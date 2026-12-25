#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CItemBoxLine.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <types.h>
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/lyt/material.h>
#include <nw4r/ut/ut_TagProcessorBase.h>
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceSC.hpp"

#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// Tab entry accessors are declared in kyoshin/CItemBoxLine.hpp.

// Retail data labels owned by this TU / sibling merged units.

// Plain C-ABI helpers used by this TU.
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CUICfManager.hpp"

// Item-box guard words and the fourteen static colour objects defined at the
// foot of this TU (retail .sbss 0x806645D8..0x80664640).
extern BdatHeader* gItemBoxLineMnuItemMesATable;
extern BdatHeader* gItemBoxLineMnuItemMesBTable;
extern BdatHeader* gItemBoxLineMnuSkillTable;
extern CColorS10 itemBoxLine_tabLabelNeutralTop;
extern CColorS10 itemBoxLine_tabLabelNeutralBottom;
extern CColorS10 itemBoxLine_tabLabelSelectedTop;
extern CColorS10 itemBoxLine_tabLabelSelectedBottom;
extern CColorS10 itemBoxLine_tabValueNeutralTop;
extern CColorS10 itemBoxLine_tabValueNeutralBottom;
extern CColorS10 itemBoxLine_tabValueSelectedTop;
extern CColorS10 itemBoxLine_tabValueSelectedBottom;
extern CColorS10 itemBoxLine_pageLabelNeutralTop;
extern CColorS10 itemBoxLine_pageLabelNeutralBottom;
extern CColorS10 itemBoxLine_pageLabelSelectedTop;
extern CColorS10 itemBoxLine_pageLabelSelectedBottom;
extern CColorS10 itemBoxLine_pageValueSelectedTop;
extern CColorS10 itemBoxLine_pageValueSelectedBottom;

int sprintf(char*, const char*, ...);


// ============================================================================
// CIBLTab: the item-box tab list. The ctor builds every entry, clears the
// count, selectors and name buffers, then resets each entry again through a
// fresh temporary (retail's ctor + Set pair per slot).
// ============================================================================
CIBLTab::CIBLTab() : count(0), mCategory(CIBLTab::ITEM_TAB_KIND_NONE), mIsExchange(0) {
    for (u16 i = 0; i < 12; i++) {
        entries[i].Set(CIBLTabEntry(0, 0, false, false));
    }
}

CIBLTabEntry::CIBLTabEntry(u16 item, u32 value, bool lock, bool ready) {
    itemId = item;
    price = value;
    locked = lock;
    isReady = ready;
}

void CIBLTabEntry::Set(const CIBLTabEntry& other) {
    itemId = other.itemId;
    price = other.price;
    locked = other.locked;
    isReady = other.isReady;
}

// us-801ed7bc: CIBLTab has an empty out-of-line destructor (CItemBoxLine
// ctor/dtor extab DESTROYMEMBER +0x3A4).
CIBLTab::~CIBLTab() {}

// ============================================================================
// BuildTabEntries: (re)build the tab list. Clears the entries, then either probes
// the item-name tables per tab (mIsExchange != 1) or walks the two-slot name tables
// (mIsExchange == 1), appending each hit as a tab entry with its availability flags
// (f8 from the page-count overflow, f9 from the kind-owner lookups).
// ============================================================================
void CIBLTab::buildTabEntries(u8 kind, u16 row, u8 pc) {
    ml::FixStr<32> str;
    BdatHeader* table;
    count = 0;
    mCategory = kind;
    for (u16 i = 0; i < 12; i++) {
        entries[i].Set(CIBLTabEntry(0, 0, false, false));
    }
    if (mIsExchange != 1) {
        // Shop path: the shoplist row names up to 12 items per tab kind.
        const char* prefixes[14] = {
            NULL, NULL, "wpn", NULL, "head", "body", "arm", "waist", "legg", NULL, NULL, NULL, NULL, "arts",
        };
        u32 money = CItemBlock::getMoney();
        for (u16 i = 1; i <= 12; i++) {
            str.format("%s%d", prefixes[mCategory], i);
            u16 item = BdatGetU16ByTableKey("shoplist", str.mString, row);
            if (item == 0) return;
            CIBLTabEntry* entry = &entries[count++];
            entry->itemId = item;
            LookupItemTypeTable(item);
            BdatGetItemType(item);
            BdatGetItemId(item);
            entry->price = calcCountKey(item);
            if (entry->price > money) entry->locked = true;
            if (pc != 0) {
                if (mCategory == CIBLTab::ITEM_TAB_KIND_ARTS) {
                    if (BdatGetU8Direct(::cf::CfBdat::getItmArtsList(), "pc_type", BdatGetItemId(item)) != 0) {
                        entry->isReady = true;
                    }
                } else {
                    table = NULL;
                    switch (mCategory) {
                    case CIBLTab::ITEM_TAB_KIND_WEAPON: table = ::cf::CfBdat::getItmWpnList(); break;
                    case CIBLTab::ITEM_TAB_KIND_HEAD: table = ::cf::CfBdat::getItmEquipList(); break;
                    case CIBLTab::ITEM_TAB_KIND_BODY: table = ::cf::CfBdat::getItmEquipList(); break;
                    case CIBLTab::ITEM_TAB_KIND_ARM: table = ::cf::CfBdat::getItmEquipList(); break;
                    case CIBLTab::ITEM_TAB_KIND_WAIST: table = ::cf::CfBdat::getItmEquipList(); break;
                    case CIBLTab::ITEM_TAB_KIND_LEGG: table = ::cf::CfBdat::getItmEquipList(); break;
                    }
                    if (mCategory == CIBLTab::ITEM_TAB_KIND_WEAPON) {
                        str.format("equip_pc%d", pc);
                    } else {
                        str.format("pc%d", pc);
                    }
                    if (BdatGetU8Direct(table, str.mString, BdatGetItemId(item)) != 0) {
                        entry->isReady = true;
                    }
                    if (mCategory != CIBLTab::ITEM_TAB_KIND_WEAPON) {
                        u8 armType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(item));
                        cf::CActorParamStatusTable* skills = &cf::CtrlObjectParamWork::getCharEntry(pc)->mStatusTable;
                        if (armType == 3) {
                            if (skills->TestBit(0x85) == 0) entry->isReady = false;
                        } else if (armType == 2) {
                            if (skills->TestBit(0x84) == 0) entry->isReady = false;
                        }
                    }
                }
            }
        }
    } else {
        // Exchange path: the map's exchange list row (picked by the NPC
        // affinity tier) names up to two items per tab kind.
        const char* lists[27] = {
            "exchangelist0000", "exchangelist0101", "exchangelist0201", "exchangelist0301",
            "exchangelist0401", "exchangelist0402", "exchangelist0501", "exchangelist0601",
            "exchangelist0701", "exchangelist0801", "exchangelist0901", "exchangelist1001",
            "exchangelist1101", "exchangelist1201", "exchangelist1202", "exchangelist1301",
            "exchangelist1401", "exchangelist1501", "exchangelist1601", "exchangelist1601",
            "exchangelist1701", "exchangelist1801", "exchangelist1901", "exchangelist2001",
            "exchangelist2101", "exchangelist2201", "exchangelist2301",
        };
        u8 map = (u8)gCurFldMapRow;
        BdatHeader* fp = CBdat::getInstance()->getFP(lists[map - 1]);
        u16 affinity = getGameFlag((u8)getMapTown(map) + FLAG_POPULAR);
        u16 listRow;
        if (affinity >= 8000) {
            listRow = BdatGetU8Direct(::cf::CfBdat::getFldNpcList(), "exc_id5", row);
        } else if (affinity >= 6000) {
            listRow = BdatGetU8Direct(::cf::CfBdat::getFldNpcList(), "exc_id4", row);
        } else if (affinity >= 4000) {
            listRow = BdatGetU8Direct(::cf::CfBdat::getFldNpcList(), "exc_id3", row);
        } else if (affinity >= 2000) {
            listRow = BdatGetU8Direct(::cf::CfBdat::getFldNpcList(), "exc_id2", row);
        } else {
            listRow = BdatGetU8Direct(::cf::CfBdat::getFldNpcList(), "exc_id1", row);
        }
        const char* columns[14][2] = {
            {NULL, NULL}, {NULL, NULL}, {"wpn1", NULL}, {"kessyou1", "kessyou2"}, {"head1", NULL},
            {"body1", NULL}, {"arm1", NULL}, {"waist1", NULL}, {"legg1", NULL}, {NULL, NULL},
            {"collect1", "collect2"}, {"materia1", "materia2"}, {NULL, NULL}, {NULL, NULL},
        };
        CItemBlock::getMoney();
        for (int j = 0; j < 2; j++) {
            if (columns[mCategory][j] == NULL) return;
            u16 item = BdatGetU16Direct(fp, columns[mCategory][j], listRow);
            if (item == 0) return;
            CIBLTabEntry* entry = &entries[count++];
            entry->itemId = item;
            LookupItemTypeTable(item);
            BdatGetItemType(item);
            BdatGetItemId(item);
            entry->price = calcCountKey(item);
            if (pc != 0) {
                if (mCategory == CIBLTab::ITEM_TAB_KIND_CRYSTAL) {
                    entry->isReady = true;
                } else if (mCategory <= CIBLTab::ITEM_TAB_KIND_LEGG) {
                    table = NULL;
                    switch (mCategory) {
                    case CIBLTab::ITEM_TAB_KIND_WEAPON: table = ::cf::CfBdat::getItmWpnList(); break;
                    case CIBLTab::ITEM_TAB_KIND_HEAD: table = ::cf::CfBdat::getItmEquipList(); break;
                    case CIBLTab::ITEM_TAB_KIND_BODY: table = ::cf::CfBdat::getItmEquipList(); break;
                    case CIBLTab::ITEM_TAB_KIND_ARM: table = ::cf::CfBdat::getItmEquipList(); break;
                    case CIBLTab::ITEM_TAB_KIND_WAIST: table = ::cf::CfBdat::getItmEquipList(); break;
                    case CIBLTab::ITEM_TAB_KIND_LEGG: table = ::cf::CfBdat::getItmEquipList(); break;
                    }
                    if (mCategory == CIBLTab::ITEM_TAB_KIND_WEAPON) {
                        str.format("equip_pc%d", pc);
                    } else {
                        str.format("pc%d", pc);
                    }
                    if (BdatGetU8Direct(table, str.mString, BdatGetItemId(item)) != 0) {
                        entry->isReady = true;
                    }
                    if (mCategory != CIBLTab::ITEM_TAB_KIND_WEAPON) {
                        u8 armType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(item));
                        cf::CActorParamStatusTable* skills = &cf::CtrlObjectParamWork::getCharEntry(pc)->mStatusTable;
                        if (armType == 3) {
                            if (skills->TestBit(0x85) == 0) entry->isReady = false;
                        } else if (armType == 2) {
                            if (skills->TestBit(0x84) == 0) entry->isReady = false;
                        }
                    }
                } else {
                    entry->isReady = true;
                }
            }
        }
    }
}

// GetTabEntryLock: locked flag at +0x8
bool CIBLTab::getTabEntryLock(unsigned int index) const {
    const CIBLTab* tab = this;
    if (index < tab->count) {
        return tab->entries[index].locked;
    }
    return false;
}

// GetTabEntryValue: u32 at +0x4
u32 CIBLTab::getTabEntryValue(unsigned int index) const {
    const CIBLTab* tab = this;
    if (index < tab->count) {
        return tab->entries[index].price;
    }
    return 0;
}

// ============================================================================
// ProbePageSlot: page-slot probe on a tab-format entry. Start from 99, then
// scan the entry's per-page capacity (f4) for the smallest page whose
// cumulative total exceeds the current count (CItemBlock::getMoney), returning the
// page's item offset rounded via the float path; finally clamp against the
// kind-owner count (mCategory == 0xD uses the item-name owner table instead).
// ============================================================================
u8 CIBLTab::probePageSlot(u32 index) {
    CIBLTab* tab = this;
    int result = 0x63;
    if (index < tab->count) {
        CIBLTabEntry* entry = &tab->entries[index];
        u16 itemId = entry->itemId;
        u32 cur = CItemBlock::getMoney();
        for (u8 i = 1; i < 100; i++) {
            u32 prod = entry->price * i;
            if (cur < prod) {
                u32 diff = prod - cur;
                float ratio = (float)(s32)diff / (float)entry->price;
                int n = (int)ratio;
                ratio -= (float)n;
                if (0.0f != ratio) n++;
                result = (u8)i - n;
                break;
            }
        }
        if (tab->mCategory != CIBLTab::ITEM_TAB_KIND_ARTS) {
            int v = CItemBlock::countEmpty(tab->mCategory);
            if (v < result) result = v;
        } else {
            int v = 0x63 - CItemBlock::getFamilyCount(itemId);
            if (v < result) result = v;
        }
    }
    return (u8)result;
}

// GetTabEntryItem: u16 at +0x0
u16 CIBLTab::getTabEntryItem(unsigned int index) const {
    const CIBLTab* tab = this;
    if (index < tab->count) {
        return tab->entries[index].itemId;
    }
    return 0;
}


// ============================================================================
// Tab entry accessors (array of 12-byte CIBLTabEntry behind a halfword count)
// ============================================================================

// ============================================================================
// FormatTabEntryName: format the entry index's name into the trailing FixStr<32>
// buffer (pool+0x57 "%s"); null if the index is out of range.
// ============================================================================
char* CIBLTab::formatTabEntryName(unsigned int index) {
    CIBLTab* tab = this;
    if (index < tab->count) {
        tab->mEntryName.format("%s", BuildItemNameStr(tab->entries[index].itemId));
        return tab->mEntryName.mString;
    }
    return 0;
}

// ============================================================================
// FormatDisplayName
// ============================================================================
// ============================================================================
// FormatDisplayName: build the tab entry's display name into the trailing
// FixStr<128> buffer (+0xB8) and return it. Selector 3 composes a base name
// from the kind-owner tables and then rewrites "$1"/"$2" placeholders in
// place from per-kind name parts (Shift-JIS aware: lead bytes 0x81-0x9F /
// 0xE0-0xEF advance by 2); any other selector resolves the display name
// through the kind-owner tables directly.
// ============================================================================
char* CIBLTab::formatDisplayName(u16 index) {
    if (index < count) {
        u16 itemId = entries[index].itemId;
        if (itemId == 0) return NULL;
        if (mCategory == ITEM_TAB_KIND_CRYSTAL) {
            BdatHeader* skills = ::cf::CfBdat::getBtlSkillList();
            BdatGetItemType(itemId);
            u16 skill = BdatGetItemId(itemId);
            u8 rank = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", itemId);
            ml::FixStr<32> value(true);
            value.format("%s", BdatTouchStringCell("MNU_shop", "name", 15));
            u8 valueType = BdatGetU8Direct(skills, "rvs_type", skill);
            mEntryComment.format("%s", BdatGetPtrDirect(skills, "rvs_caption", skill));
            // German and French put a space before the percent sign.
            bool spacedPercent = CDeviceSC::getLanguage() == SC_LANG_FR || CDeviceSC::getLanguage() == SC_LANG_DE;

            // Expand "$1" (the value's range text) and "$2" (the rank's percentage) in place.
            ml::FixStr<128> text = mEntryComment;
            char* p = text.mString;
            char rest[128];
            while (*p != '\0') {
                if (*p == '$') {
                    char part[32];
                    memset(part, 0, sizeof(part));
                    switch (*++p) {
                    case '1':
                        p++;
                        switch (valueType) {
                        case 1:
                            sprintf(part, "<col=red>%s<col=def2>", value);
                            break;
                        case 2:
                            sprintf(part, "<col=red>%s<col=def2>", value);
                            break;
                        case 3:
                            if (spacedPercent) {
                                sprintf(part, "<col=red>%s %%<col=def2>", value);
                            } else {
                                sprintf(part, "<col=red>%s%%<col=def2>", value);
                            }
                            break;
                        case 4:
                            if (spacedPercent) {
                                sprintf(part, "<col=red>%s %%<col=def2>", value);
                            } else {
                                sprintf(part, "<col=red>%s%%<col=def2>", value);
                            }
                            break;
                        }
                        break;
                    case '2': {
                        p++;
                        const char* percentColumns[7] = {
                            "", "percent_E", "percent_D", "percent_C", "percent_B", "percent_A", "percent_S",
                        };
                        u8 percent = BdatGetU8Direct(skills, percentColumns[rank], skill);
                        if (spacedPercent) {
                            sprintf(part, "<col=red>%d %%<col=def2>", percent);
                        } else {
                            sprintf(part, "<col=red>%d%%<col=def2>", percent);
                        }
                        break;
                    }
                    }
                    int size = 0;
                    while (part[size++] != '\0') {}
                    sprintf(rest, "%s", p);
                    p -= 2;
                    sprintf(p, "%s", part);
                    p += size - 1;
                    sprintf(p, "%s", rest);
                } else if ((0x81 <= *p && *p <= 0x9F) || (0xE0 <= *p && *p <= 0xEF)) {
                    p += 2; // Shift-JIS lead byte
                } else {
                    p++;
                }
            }
            mEntryComment = text;
        } else {
            BdatHeader* messages = gItemBoxLineMnuItemMesBTable;
            if ((mCategory >= ITEM_TAB_KIND_HEAD && mCategory <= 9) || mCategory == ITEM_TAB_KIND_WEAPON) {
                messages = gItemBoxLineMnuItemMesATable;
            }
            u16 comment = BdatGetU16Direct(::cf::CfBdat::getItmItemList(), "comment", itemId);
            mEntryComment.format("%s", BdatGetPtrDirect(messages, "comment", comment));
        }
        return mEntryComment.mString;
    }
    return NULL;
}

void CIBLTab::allocEntryStock(u32 index, u32 count) {
    CIBLTab* tab = this;
    if (index >= tab->count) return;
    CIBLTabEntry* entry = &tab->entries[index];
    LookupItemTypeTable(entry->itemId);
    BdatGetItemType(entry->itemId);
    BdatGetItemId(entry->itemId);
    if (tab->mCategory != CIBLTab::ITEM_TAB_KIND_ARTS) {
        for (u8 i = 0; i < count; i++) {
            CItemBlock::addItem(entry->itemId, 1);
        }
    } else {
        CItemBlock::addItem(entry->itemId, count);
    }
    CItemBlock::setMoney(CItemBlock::getMoney() - entry->price * count);
}

// GetTabEntryReady: ready flag at +0x9 (default true)
// Retail calls this accessor out-of-line from OpenLine/RefreshPageList.
bool CIBLTab::getTabEntryReady(unsigned int index) const {
    const CIBLTab* tab = this;
    if (index < tab->count) {
        return tab->entries[index].isReady;
    }
    return true;
}

// ============================================================================
// ProbeNameSlot: name-dispatch lookup. Bounds-check the tab entry, then by the
// selector byte search the kind-owner table (::cf::CfBdat::getItmWpnList() for selector 2,
// ::cf::CfBdat::getItmEquipList() otherwise) for the entry's category key: probe slot names
// "%s%u" until BdatGetU16Direct finds a match (0xFD), exhaust the count (0xFE),
// or bail with 0. Selector 0xD (name-format mode) returns 0 via its own tail.
// ============================================================================
int CIBLTab::probeNameSlot(u32 index) {
    CIBLTab* tab = this;
    u16 itemId;
    u16 v;
    u8 sel;
    if (index < tab->count) {
        itemId = tab->entries[index].itemId;
        if (itemId != 0) {
            v = BdatGetItemId(itemId);
            sel = tab->mCategory;
            switch (sel) {
            case 2:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8: {
                BdatHeader* obj;
                if ((u32)sel == 2) {
                    obj = ::cf::CfBdat::getItmWpnList();
                } else {
                    obj = ::cf::CfBdat::getItmEquipList();
                }
                u8 n = BdatGetU8Direct(obj, "jwl_slot", v);
                if (n != 0) {
                    char buf[0x20];
                    for (u8 i = 0; i < n; i++) {
                        sprintf(buf, "jwl_skill%d", (u8)i + 1);
                        if ((u16)BdatGetU16Direct(obj, buf, (u16)v) != 0) return 0xfd;
                    }
                    return 0xfe;
                }
                break;
            }
            case 0xd:
                return 0;
            default:
                break;
            }
        }
    }
    return 0;
}

// ============================================================================
// CIBLTabCur vtable plumbing (retail ctor/dtor symbols are plain names)
// ============================================================================

// Item price in shop units: the item table's money column, scaled by the
// rank rate for collectables (kind 3) or by 0.2 per jewel slot for
// equipment (kinds 2..8); kind 9 has no price.
u32 CIBLTab::calcCountKey(u16 item) {
    BdatHeader* table = LookupItemTypeTable(item);
    u16 kind = BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    u32 price = 0;
    if (kind == 3) {
        u8 rank = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", item);
        u32 money = BdatGetU16Direct(table, "money", id);
        float rates[7] = {0.0f, 1.0f, 1.2f, 1.5f, 1.8f, 2.0f, 2.5f};
        float rate = rates[rank];
        price = money * rate;
    } else if (kind != 9) {
        if (2 <= kind && kind <= 8) {
            price = BdatGetU16Direct(table, "money", id);
            u8 slots = BdatGetU8Direct(table, "jwl_slot", id);
            float rate = 1.0f;
            while (slots-- != 0) {
                rate += 0.2f;
            }
            price *= rate;
        } else {
            price = BdatGetU16Direct(table, "money", id);
        }
    }
    return price * 10;
}

CIBLTabCur::CIBLTabCur(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CIBLTabCur::~CIBLTabCur() {}

// ============================================================================
// BuildLineLayout: build the item-box line layout - load the layout arc, bind
// the two animation transforms, stop all running animations, then run the
// cursor deactivation tail.
// ============================================================================
void CIBLTabCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs07.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs07_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs07_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// CItemBoxLine constructor (retail __ct__12CItemBoxLineFUsUc). After the member
// initialisation the retail body re-initialises mInfo2, mNumSel, mScrollBar,
// mSysWin and the tab table by assignment from temporaries.
CItemBoxLine::CItemBoxLine(u16 pageId, u8 mode)
    : mArcFile(0), mIconFile(0), mItemBdatFile(0), mMesBdatFile(0), mMesBdat(0), mArcResAcc(0), mIconArcResAcc(0),
      mpLayout(0), mAnimIn(0), mAnimInfoIn(0), mOpen(0), mState(ITEM_LINE_STATE_CLOSED), mTagProcessor(0), mReady(0),
      mIdle(1), mTabCount(0), mTabIndex(0), mSelectCur(0), mRowCur(0), mTabCur(0), mPartyCur(0),
      mInfo2(0, 0), mNumSel(1), mScrollBar(0), mSysWin(0), mCursorRow(0), mTopRow(0), mMode(mode),
      mBuyCount(1), mPageId(pageId), mItemChosen(0), mPartyIndex(0), mInSlotSelect(0), mSlotRow(0),
      mSlotCol(0), mSysWinChoice(1) {
    memset(mTabCategories, 0, 9);
    memset(mTabFilled, 0, 9);
    u8 kind = 0;
    if (mode == ITEM_LINE_SHOP) {
        kind = 2;
    } else if (mode == ITEM_LINE_EXCHANGE) {
        kind = 3;
    }
    mInfo2 = CItemBoxInfo2(kind, mPageId);
    mNumSel = CNumSelect(0);
    mScrollBar = CScrollBar(0);
    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
    mTab = CIBLTab();
    gItemBoxLineMnuSkillTable = gItemBoxLineMnuItemMesBTable = gItemBoxLineMnuItemMesATable = 0;
}

// ============================================================================
// CItemBoxLine destructor (retail __dt__12CItemBoxLineFv): destroy the
// embedded sub-objects in reverse construction order. The +0xA0 cursor is
// destroyed with the 0 delete-flag through a null guard (MWCC D2-into-D1
// artifact, same shape as ~COption's mSubCur2); the rest use the -1
// embedded-member flag. MWCC supplies the this-null check, the flags>0
// delete guard and the stmw/lmw frame from the dtor shape itself.
// ============================================================================
CItemBoxLine::~CItemBoxLine() {}

// ============================================================================
// LoadFiles: load the item-box line's four files (MEM2 handle via
// getHandleMEM2, the third through the common archive) with this as the load
// event, then initialise the info2 state, num-select and scroll-bar members,
// and finally dispatch the syswin's last vtable slot (index 32) to finish.
// ============================================================================
void CItemBoxLine::LoadFiles() {
    mArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/ItemBoxLine.arc", this, 0, 0);
    mIconFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/tpl/ItemIcon.arc", this, 0, 0);
    mItemBdatFile = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_item.bin", this, 0, 0);
    mMesBdatFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "common/jp/bdat_menu_mes.bin", this, 0, 0);
    mInfo2.LoadFiles();
    mNumSel.LoadFiles();
    mScrollBar.loadLayoutArc();
    mSysWin.loadSystemArc();
}

// ============================================================================
// CIBLTab::calcCountKey: per-item display-count key (same shape as the equip item
// box's calcEIBCountKey). Category band selects the computation - cat 3 scales
// the bdat count by a per-item float record, cats 2-8 accumulate a per-count
// increment from two sdata2 floats, everything else passes the raw count
// through. Result is returned *10.
// ============================================================================
void CItemBoxLine::UpdateStates() {
    if (mOpen == 0) return;
    // EnterState1-3 are numbered in text order; they run in states 1, 2, 4 and 5.
    switch (mState) {
    case ITEM_LINE_STATE_OPENING: EnterState1(); break;
    case ITEM_LINE_STATE_OPENING_INFO: EnterState2(); break;
    case ITEM_LINE_STATE_CLOSING_INFO: EnterState4(); break;
    case ITEM_LINE_STATE_CLOSING: EnterState5(); break;
    case ITEM_LINE_STATE_NUM_SELECT_OPENING:
        if (mNumSel.IsIdle()) {
            mState = ITEM_LINE_STATE_NUM_SELECT;
        }
        break;
    case ITEM_LINE_STATE_NUM_SELECT_CLOSING:
        if (mNumSel.IsIdle()) {
            mState = ITEM_LINE_STATE_OPEN;
        }
        break;
    case ITEM_LINE_STATE_CONFIRM_OPENING: PushSyswinCursor(); break;
    case ITEM_LINE_STATE_CONFIRM_CLOSING: CommitOverlayState(); break;
    }
    mpLayout->Animate(0);
    mSelectCur.Update();
    mRowCur.Update();
    mTabCur.Update();
    mPartyCur.Update();
    mInfo2.UpdateAnims();
    mNumSel.UpdateStates();
    mScrollBar.UpdateDispatch();
    mSysWin.dispatchPhase();
}

void CItemBoxLine::DrawLayout(nw4r::lyt::DrawInfo* drawInfo) {
    if (mOpen == 0) return;
    mInfo2.DrawLayout(drawInfo);
    drawLayout(mpLayout, drawInfo, 0, 1);    // "line not busy" flag: both the tab-name cursor and the num-select idle.
    int noBusy = 0;
    if (mPartyCur.BothSubPanesOn() == 0 && mNumSel.IsOpen() == 0) noBusy = 1;
    if (noBusy != 0) {
        if (mSysWin.isOpened() == 0) {
            mRowCur.DrawLayout(drawInfo);
            mTabCur.DrawLayout(drawInfo);
        }
    }
    mPartyCur.DrawLayout(drawInfo);
    mScrollBar.draw(drawInfo);
    mNumSel.DrawLayout(drawInfo);
    mSysWin.drawLayout(drawInfo);
    // "syswin overlay armed" flag: overlay busy and nav state before 9.
    int syswinArmed = 0;
    if (mSysWin.isOpened() != 0 && mState < ITEM_LINE_STATE_CONFIRM_OPENING) syswinArmed = 1;
    if (noBusy != 0 && syswinArmed == 0) {
        mSelectCur.DrawLayout(drawInfo);
    }
}


// ============================================================================
// UnloadFiles: teardown of the loaded item-box line. Stop the two UI sounds,
// release the four file handles, free the scratch buffer and the two heap
// objects (virtual deleting-dtor, double-null-checked), destroy the two arc
// resource accessors and the two 16-byte mem regions at +0x04/+0x14, silence
// the four cursors, then destroy the embedded sub-systems.
// ============================================================================
void CItemBoxLine::UnloadFiles() {
    CBdat::clearEntry(2);
    CBdat::clearEntry(5);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    closeFileHandle(&mItemBdatFile);
    closeFileHandle(&mMesBdatFile);
    mOpen = 0;
    if (mMesBdat != 0) {
        mtl::MemManager::deallocate(mMesBdat);
        mMesBdat = 0;
    }
    nw4r::lyt::Layout* layout40 = mpLayout;
    if (layout40 != 0) {
        delete layout40;
        mpLayout = 0;
    }
    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mIconArcResAcc);
    if (mTagProcessor != 0) {
        delete mTagProcessor;
        mTagProcessor = 0;
    }
    mMemRegion.deleteRegion();
    mIconMemRegion.deleteRegion();
    mSelectCur.cleanup();
    mRowCur.cleanup();
    mTabCur.cleanup();
    mPartyCur.cleanup();
    mInfo2.UnloadFiles();
    mNumSel.UnloadFiles();
    mScrollBar.Teardown();
    mSysWin.termLayout();
}

// ============================================================================
// IsReady: busy-guard chain - only read the selector byte when every
// sub-system (info2 state, num-select, scrollbar, syswin) reports active/ready.
// ============================================================================
int CItemBoxLine::IsReady() {
    if (mInfo2.GetState() == 0) return 0;
    if (mNumSel.IsLoaded() == 0) return 0;
    if (mScrollBar.isVisible() == 0) return 0;
    if (mSysWin.isReady() != 0) return mReady;
    return 0;
}

int CItemBoxLine::IsIdle() { return mIdle; }

// ============================================================================
// IsBusy: busy-check - a CSysWin or num-select member is active, else return byte.
// ============================================================================
int CItemBoxLine::IsBusy() {
    if (mSysWin.isOpened()) {
        return 1;
    }
    if (mNumSel.IsOpen()) {
        return 1;
    }
    return mInSlotSelect;
}

void CItemBoxLine::OpenLine() {
    if (mState != ITEM_LINE_STATE_CLOSED) return;
    mState = ITEM_LINE_STATE_OPENING;
    mOpen = 1;
    mIdle = 0;
    mItemChosen = 0;
    mInfo2.Open();
    bool ready;
    u8 idx;
    CIBLTab* tabs = &mTab;
    idx = (u8)(mCursorRow + mTopRow);
    ready = tabs->getTabEntryReady(idx);
    mInfo2.SetItem(tabs->getTabEntryItem(idx), 0, mPartyIndex, ready);
    mInfo2.SetNamedText(0, tabs->formatTabEntryName(idx));
    u16 item = tabs->getTabEntryItem(idx);
    SetInfo2Item(item);
    mScrollBar.InitRootPane(&nw4r::math::VEC3(276.0f, 53.0f, 0.0f));
    mScrollBar.UpdateThumb(7, tabs->count);
    mScrollBar.requestScrollIn();
}

// ============================================================================
// LeaveState3: leave state-3 - store 4, reset byte flag, quiet cursors,
// advance the item-box state machine, refresh scrollbar, and beep if armed.
// ============================================================================
void CItemBoxLine::LeaveState3() {
    if (mState != ITEM_LINE_STATE_OPEN) return;
    mState = ITEM_LINE_STATE_CLOSING_INFO;
    mIdle = 0;
    mPartyCur.SetVisible(0);
    mSelectCur.SetVisible(0);
    mTabCur.SetVisible(0);
    mInfo2.Close();
    mScrollBar.requestScrollOut();
    if (!mItemChosen) playUISound(6);
}


// ============================================================================
// ResetTabBytes: reset tab byte entries + two counters
// ============================================================================
void CItemBoxLine::ResetTabBytes() {
    memset(mTabCategories, 0, 9);
    mTabCount = 0;
    mTabIndex = 0;
}

void CItemBoxLine::PushTabByte(unsigned char val) {
    unsigned char n = mTabCount;
    if (n >= 9) {
        return;
    }
    mTabCategories[n] = val;
    mTabCount = n + 1;
}

void CItemBoxLine::TabNext() {
    if (mNumSel.IsOpen()) return;
    mTabIndex++;
    if (mTabIndex >= mTabCount) {
        mTabIndex = 0;
    }
    if (mTabFilled[mTabIndex] == 0) {
        u8 count = mTabCount;
        s8 j = mTabIndex + 1;
        if (j >= count) j = 0;
        for (u8 i = 0; i < count; i++) {
            if (mTabFilled[j] != 0) {
                mTabIndex = j;
                break;
            }
            j++;
            if (j >= count) j = 0;
        }
    }
    mTopRow = 0;
    RefreshTabLabels(0);
    RefreshLineState();
    RefreshLineRows();
    playUISound(0x70);
    mScrollBar.UpdateThumb(7, mTab.count);
}

void CItemBoxLine::TabPrev() {
    if (mNumSel.IsOpen()) return;
    mTabIndex--;
    if (mTabIndex < 0) {
        mTabIndex = mTabCount - 1;
    }
    if (mTabFilled[mTabIndex] == 0) {
        // The scan wraps both at the ends and on each step backwards.
        // The byte count is reloaded for the loop bound, as in TabNext; the
        // wrap limit is re-read for the initial step and for every later step,
        // so no separate wrap local needs to stay live across the loop.
        s8 j = mTabIndex - 1;
        if (j < 0) j = mTabCount - 1;
        u8 count = mTabCount;
        for (u8 i = 0; i < count; i++) {
            if (mTabFilled[j] != 0) {
                mTabIndex = j;
                break;
            }
            j--;
            if (j < 0) j = mTabCount - 1;
        }
    }
    mTopRow = 0;
    RefreshTabLabels(1);
    RefreshLineState();
    RefreshLineRows();
    playUISound(0x70);
    mScrollBar.UpdateThumb(7, mTab.count);
}

// ============================================================================
// CursorPageBack: tab page-up / cursor-back interaction - the mirror of
// CursorPageDown. Syswin overlay open (and nav state 9, active): step the
// overlay selection byte down (wrapping 0 -> 1) and push the syswin selection
// buffer through the line cursor's vtable[2]; tab cursor active: scan the
// page list backward for the previous occupied slot (wrap at 4) and push its
// VEC3 through mRowCur; num-select busy: advance mBuyCount (resetting to 1 past
// the entry's capacity) and repush value*step; otherwise page the tab line up
// by one row (wrapping through the tab count) and refresh the line.
// ============================================================================
void CItemBoxLine::CursorPageBack() {
    if (mSysWin.isOpened() != 0) {
        if (mState >= ITEM_LINE_STATE_CONFIRM_OPENING) {
            if (mSysWin.isIdle() != 0) {
                mSysWinChoice--;
                if (mSysWinChoice < 0) {
                    mSysWinChoice = 1;
                }
                nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mSysWinChoice);
                mSelectCur.setRootPaneTranslate(&pos);
                playUISound(1);
            }
        }
        return;
    }
    if (mInSlotSelect != 0) {
        CItemBoxPage* page = &mInfo2.mPage;
        s8 a = mSlotCol - 1;
        while (a != mSlotCol) {
            if (a < 0) a = 3;
            if (page->GetItemId(mSlotRow * 4 + a) != 0) {
                mSlotCol = a;
                break;
            }
            a--;
        }
        nw4r::math::VEC3 vec = page->GetPos(mSlotRow * 4 + mSlotCol);
        mRowCur.setRootPaneTranslate(&vec);
    } else if (mNumSel.IsOpen() != 0) {
        if (mNumSel.IsIdle() == 0) return;
        u8 idx = mCursorRow + mTopRow;
        CIBLTab* tabs = &mTab;
        u32 lim = tabs->probePageSlot(idx);
        mBuyCount += 1;
        if ((u32)mBuyCount > lim) mBuyCount = 1;
        mNumSel.CountUp();
        mNumSel.SetCount(mBuyCount);
        mNumSel.SetTotal(mBuyCount * tabs->getTabEntryValue(idx));
    } else {
        if (mCursorRow == 0 && mTopRow == 0) {
            mCursorRow = -1;
        } else {
            mCursorRow--;
            if (mCursorRow < 0) {
                mCursorRow = 0;
                mTopRow--;
                if (mTopRow < 0) {
                    u16 count = mTab.count;
                    if (count >= 7) {
                        mCursorRow = 6;
                        mTopRow = count - 7;
                    } else {
                        mCursorRow = count - 1;
                        mTopRow = 0;
                        if (mCursorRow < 0) {
                            mCursorRow = 0;
                        }
                    }
                }
            }
        }
        RefreshLineRows();
        RefreshTabPanes();
        RefreshPageList();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

// ============================================================================
// CursorPageDown: tab page-down / tab-cursor interaction. When the syswin
// overlay is open and the nav state is in the overlay region (>= 9), advance
// the overlay selection byte (wrapping at 2) and push the syswin selection
// buffer through the cursor's vtable[2]; when the tab cursor is active, scan
// the page list for the previous occupied slot (wrap at 4) and push its VEC3;
// when the num-select is busy, step the page position down by 1 clamped to
// the entry's capacity; otherwise page the tab line down by 7 (wrap at the
// tab count) and refresh the line.
// ============================================================================
void CItemBoxLine::CursorPageDown() {
    if (mSysWin.isOpened() != 0) {
        if (mState >= ITEM_LINE_STATE_CONFIRM_OPENING) {
            if (mSysWin.isIdle() != 0) {
                mSysWinChoice++;
                if (mSysWinChoice > 1) {
                    mSysWinChoice = 0;
                }
                nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mSysWinChoice);
                mSelectCur.setRootPaneTranslate(&pos);
                playUISound(1);
            }
        }
        return;
    }
    if (mInSlotSelect != 0) {
        CItemBoxPage* page = &mInfo2.mPage;
        s8 a = mSlotCol + 1;
        while (a != mSlotCol) {
            if (a >= 4) a = 0;
            if (page->GetItemId(mSlotRow * 4 + a) != 0) {
                mSlotCol = a;
                break;
            }
            a++;
        }
        nw4r::math::VEC3 vec = page->GetPos(mSlotRow * 4 + mSlotCol);
        mRowCur.setRootPaneTranslate(&vec);
    } else if (mNumSel.IsOpen() != 0) {
        if (mNumSel.IsIdle() == 0) return;
        u8 idx = mCursorRow + mTopRow;
        CIBLTab* tabs = &mTab;
        s16 lim = tabs->probePageSlot(idx);
        mBuyCount -= 1;
        if (mBuyCount < 1) mBuyCount = lim;
        mNumSel.CountDown();
        mNumSel.SetCount(mBuyCount);
        mNumSel.SetTotal(mBuyCount * tabs->getTabEntryValue(idx));
    } else {
        u16 count = mTab.count;
        if (count >= 7) {
            if (mCursorRow == 6 && mTopRow == count - 7) {
                mCursorRow = -1;
                mTopRow = 0;
            } else {
                mCursorRow++;
                if (mCursorRow >= 7) {
                    mCursorRow = 6;
                    mTopRow++;
                    if (mTopRow > count - 7) mTopRow = count - 7;
                }
            }
        } else {
            int last = count - 1;
            if (mCursorRow == last) {
                mCursorRow = -1;
                mTopRow = 0;
            } else {
                mCursorRow++;
                if (mCursorRow >= count) {
                    mCursorRow = last;
                    mTopRow = 0;
                }
            }
        }
        RefreshLineRows();
        RefreshTabPanes();
        RefreshPageList();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

// ============================================================================
// CursorPageUp: per-frame tab/cursor interaction. When the tab cursor is
// active, scan the page list for the next non-empty slot and push its VEC3
// to the cursor; when the num-select is busy, step its page position;
// otherwise handle the tab page up/down wrap and refresh the line.
// ============================================================================
void CItemBoxLine::CursorPageUp() {
    if (mSysWin.isOpened() != 0) return;
    if (mInSlotSelect != 0) {
        CItemBoxPage* page = &mInfo2.mPage;
        s8 a = mSlotRow - 1;
        while (a != mSlotRow) {
            if (a < 0) a = 2;
            if (page->GetItemId(mSlotCol + a * 4) != 0) {
                mSlotRow = a;
                break;
            }
            a--;
        }
        nw4r::math::VEC3 vec = page->GetPos(mSlotCol + mSlotRow * 4);
        mRowCur.setRootPaneTranslate(&vec);
        playUISound(1);
        return;
    }
    if (mNumSel.IsOpen() != 0) {
        if (mNumSel.IsIdle() == 0) return;
        u8 idx = mCursorRow + mTopRow;
        CIBLTab* tabs = &mTab;
        if (tabs->probePageSlot(idx) != 0) {
            mBuyCount -= 10;
            if (mBuyCount < 1) mBuyCount = 1;
        }
        mNumSel.SetCount(mBuyCount);
        mNumSel.SetTotal(mBuyCount * tabs->getTabEntryValue(idx));
        playUISound(1);
    } else {
        if (mCursorRow == -1) {
            TabPrev();
            return;
        }
        if (mTab.count >= 7) {
            mTopRow -= 7;
            if (mTopRow < 0) {
                mCursorRow = mTopRow + 6;
                mTopRow = 0;
                if (mCursorRow < 0) mCursorRow = 0;
            }
        } else {
            mCursorRow = 0;
            mTopRow = 0;
        }
        RefreshLineRows();
        RefreshTabPanes();
        RefreshPageList();
        mScrollBar.PlaceThumb(mTopRow);
        playUISound(1);
    }
}

// ============================================================================
// CursorPageDownRow: page-up mirror of CursorPageUp. When the tab cursor is
// active, scan the page list for the next non-empty slot in the up direction
// (wrap >= 3 back to 0) and push its VEC3 to the cursor; when the num-select
// is busy, step its page position up by 10 clamped to the page's capacity;
// otherwise handle the tab page-up wrap (mTopRow += 7) and refresh the line.
// ============================================================================
void CItemBoxLine::CursorPageDownRow() {
    if (mSysWin.isOpened() != 0) return;
    if (mInSlotSelect != 0) {
        CItemBoxPage* page = &mInfo2.mPage;
        s8 a = mSlotRow + 1;
        while (a != mSlotRow) {
            if (a >= 3) a = 0;
            if (page->GetItemId(mSlotCol + a * 4) != 0) {
                mSlotRow = a;
                break;
            }
            a++;
        }
        nw4r::math::VEC3 vec = page->GetPos(mSlotCol + mSlotRow * 4);
        mRowCur.setRootPaneTranslate(&vec);
        playUISound(1);
        return;
    }
    if (mNumSel.IsOpen() != 0) {
        if (mNumSel.IsIdle() == 0) return;
        u8 idx = mCursorRow + mTopRow;
        CIBLTab* tabs = &mTab;
        u8 lim = tabs->probePageSlot(idx);
        if (lim != 0) {
            mBuyCount += 10;
            if ((u32)mBuyCount > (u32)lim) mBuyCount = lim;
        }
        mNumSel.SetCount(mBuyCount);
        mNumSel.SetTotal(mBuyCount * tabs->getTabEntryValue(idx));
        playUISound(1);
        return;
    }
    if (mCursorRow == -1) {
        TabNext();
        return;
    }
    u16 count = mTab.count;
    if (count >= 7) {
        int t = (int)count - 7;
        mTopRow += 7;
        if (mTopRow > t) {
            mCursorRow = mTopRow - t;
            mTopRow = t;
            if (mCursorRow >= 7) mCursorRow = 6;
        }
    } else {
        mCursorRow = count - 1;
        mTopRow = 0;
        if (mCursorRow < 0) mCursorRow = 0;
    }
    RefreshLineRows();
    RefreshTabPanes();
    RefreshPageList();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

// ============================================================================
// ConfirmOverlayOrHint: item-box line update. When the syswin overlay is armed the
// active tab is committed; otherwise a tab/cursor hint is advanced.
// ============================================================================
void CItemBoxLine::ConfirmOverlayOrHint() {
    if (mSysWin.isOpened()) {
        if (mSysWin.isIdle()) {
            mSysWin.advancePhase3();
            if (mState >= ITEM_LINE_STATE_CONFIRM_OPENING) {
                mState = ITEM_LINE_STATE_CONFIRM_CLOSING;
                mSysWinChoice = 1;
                RefreshLineRows();
            }
        }
    } else {
        if (mInSlotSelect != 0) {
            mInSlotSelect = 0;
            if (mCursorRow == -1) {
                mTabCur.SetVisible(1);
            } else {
                mSelectCur.SetVisible(1);
            }
            mRowCur.SetVisible(0);
            playUISound(6);
        } else {
            if (mNumSel.IsOpen() == 0) return;
            if (mNumSel.IsIdle() == 0) return;
            mNumSel.Close();
            mState = ITEM_LINE_STATE_NUM_SELECT_CLOSING;
            playUISound(6);
        }
    }
}

// ============================================================================
// ResolveEntry: item-box line input/nav state machine. With the syswin
// overlay open: commit the overlay selection once state reaches 9+. Otherwise
// ignore while no tab is selected (-1) or the cursor hint is armed; when the
// num-select is confirming (mMode==1 + busy + state 7) rebuild the tab list
// for the confirmed entry and settle into state 8. Otherwise resolve the
// highlighted entry: occupied slots beep, entries with page data open the
// syswin detail pane with kind-range-dependent text, armed pages either
// dispatch likewise or raise the "unavailable" flag (state 3 beep).
// ============================================================================
void CItemBoxLine::ResolveEntry() {
    if (mSysWin.isOpened()) {
        if (mSysWin.isIdle()) {
            mSysWin.advancePhase3();
            if (mState < ITEM_LINE_STATE_CONFIRM_OPENING) return;
            mState = ITEM_LINE_STATE_CONFIRM_CLOSING;
            RefreshLineRows();
        }
        return;
    }
    if (mCursorRow == -1) return;
    if (mInSlotSelect != 0) return;
    if (mMode == ITEM_LINE_SHOP) {
        if (mNumSel.IsOpen()) {
            // Num-select confirm: stock the confirmed count and rebuild the tab.
            if (mNumSel.IsIdle() == 0) return;
            if (mState != ITEM_LINE_STATE_NUM_SELECT) return;
            CIBLTab* tabs = &mTab;
            tabs->allocEntryStock((u8)(mCursorRow + mTopRow), (u8)mBuyCount);
            u8 v = getPartyPcId(mPartyIndex);
            tabs->buildTabEntries(mTabCategories[mTabIndex], mPageId, v);
            RefreshLineState();
            RebuildTabList();
            RefreshTabPanes();
            RefreshPageList();
            mNumSel.Close();
            mState = ITEM_LINE_STATE_NUM_SELECT_CLOSING;
            playUISound(0x2f);
            return;
        }
        u8 key;
        CIBLTab* tabs = &mTab;
        key = (u8)(mCursorRow + mTopRow);
        if (tabs->getTabEntryItem(key) == 0) return;
        if (tabs->getTabEntryLock(key)) {
            playUISound(5);
            return;
        }
        if (tabs->probePageSlot(key) == 0) {
            // No stock room: explain why in the syswin.
            char* text = NULL;
            u16 item = tabs->getTabEntryItem(key);
            u16 kind = BdatGetItemType(item);
            BdatGetItemId(item);
            switch (kind) {
            case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
                text = BdatTouchStringCell("MNU_shop", "name", 0x11);
                break;
            case 10: case 11: case 12: case 13:
                text = (int)CItemBlock::getFamilyCount(item) >= 1
                           ? BdatTouchStringCell("MNU_sysmes", "name", 3)
                           : BdatTouchStringCell("MNU_shop", "name", 0x11);
                break;
            }
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mSysWin.setKindContent(text, 0);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            playUISound(5);
            return;
        }
        // The id is held in a u16 local and widened at the call (retail
        // masks it after loading `this`).
        u16 item;
        if (mTabCategories[mTabIndex] == 0xd
            && (item = tabs->getTabEntryItem(key), ProbeAvailability(item))) {
            // Armed page: ask for confirmation in the two-value syswin.
            char* shopText = BdatTouchStringCell("MNU_shop", "name", 24);
            char* partyLow = BdatTouchStringCell("MNU_party", "name", 13);
            char* partyHigh = BdatTouchStringCell("MNU_party", "name", 14);
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
            mSysWin.setKindContent(shopText, 0);
            mSysWin.setTwoTextValues(partyLow, partyHigh);
            mSysWin.applyKind(0);
            mSysWin.openPhase1();
            mSysWinChoice = 1;
            mSelectCur.SetVisible(0);
            mState = ITEM_LINE_STATE_CONFIRM_OPENING;
        } else {
            mBuyCount = 1;
            mNumSel.SetItemName(tabs->formatTabEntryName(key));
            mNumSel.SetCount(mBuyCount);
            mNumSel.SetTotal(mBuyCount * tabs->getTabEntryValue(key));
            mNumSel.Open();
            mState = ITEM_LINE_STATE_NUM_SELECT_OPENING;
        }
        playUISound(3);
    } else if (mMode == ITEM_LINE_EXCHANGE) {
        char* text = NULL;
        int full = 0;
        u16 item = mTab.getTabEntryItem((u8)(mCursorRow + mTopRow));
        u16 kind = BdatGetItemType(item);
        BdatGetItemId(item);
        switch (kind) {
        case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
            if (CItemBlock::countEmpty(kind) != 0) {
                full = 1;
            } else {
                text = BdatTouchStringCell("MNU_shop", "name", 0x11);
            }
            break;
        case 10: case 11: case 12: case 13: {
            int count = CItemBlock::getFamilyCount(item);
            if (count >= 1) {
                if (count < 0x63) {
                    full = 1;
                } else {
                    text = BdatTouchStringCell("MNU_sysmes", "name", 3);
                }
            } else {
                s32 empty = CItemBlock::countEmpty(kind);
                if (empty != 0) full = 1;
                if (empty == 0) text = BdatTouchStringCell("MNU_shop", "name", 0x11);
            }
            break;
        }
        }
        if (!full) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mSysWin.setKindContent(text, 0);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
            playUISound(5);
        } else {
            mItemChosen = 1;
            playUISound(3);
        }
    }
}

int CItemBoxLine::IsItemChosen() { return mItemChosen; }

u16 CItemBoxLine::TouchTabEntryItem() {
    return mTab.getTabEntryItem((unsigned char)(mCursorRow + mTopRow));
}

void CItemBoxLine::ShowPartyCursor(bool show) { mPartyCur.ShowTwoSubPanes(show); }

// ============================================================================
// Info2SelectPrev: step the tab cursor down one slot (wrap to count-1 when it
// underflows), re-format the tab name overlay, then refresh the whole line.
// ============================================================================
void CItemBoxLine::Info2SelectPrev() {
    u8 b = getPartyCount();
    mPartyIndex--;
    if (mPartyIndex < 0) {
        mPartyIndex = b - 1;
    }
    nw4r::math::VEC3 tmp = mInfo2.GetSlotPos(mPartyIndex);
    mPartyCur.setRootPaneTranslate(&tmp);
    RefreshLineState();
    playUISound(0xa);
}

// ============================================================================
// Info2SelectNext: bump a cursor-position counter, format the tab name into a
// temp buffer, push it to the item-box-info2 overlay (via its vtable[4]), then
// refresh the whole line and beep.
// ============================================================================
void CItemBoxLine::Info2SelectNext() {
    u8 maxPos = getPartyCount();
    mPartyIndex++;
    if (mPartyIndex >= maxPos) {
        mPartyIndex = 0;
    }
    nw4r::math::VEC3 tmp = mInfo2.GetSlotPos(mPartyIndex);
    mPartyCur.setRootPaneTranslate(&tmp);
    RefreshLineState();
    playUISound(0xa);
}

// ============================================================================
// ShowDetailWin: item-box line syswin/tab interaction. When the tab cursor is
// active and the syswin overlay is open, advance the syswin; otherwise open
// the detail window for the current page slot (name via the slot flag: kind-3
// slots use the item-name provider, others the shared table). When the tab
// cursor is idle, scan the page list for the first occupied slot (preferring
// slot 8), decompose it into page/column (mSlotRow = slot/4, mSlotCol =
// slot%4 via a float multiply), prime the cursors and push the slot VEC3.
// ============================================================================
void CItemBoxLine::ShowDetailWin() {
    u8 sel;
    CItemBoxPage* page2;
    if (mNumSel.IsOpen() != 0) return;
    if (mInSlotSelect != 0) {
        if (mSysWin.isOpened() != 0) {
            if (mSysWin.isIdle() != 0) {
                mSysWin.advancePhase3();
            }
            return;
        }
        CItemBoxPage* page = &mInfo2.mPage;
        u8 idx = (u8)(mSlotCol + mSlotRow * 4);
        u16 v = page->GetItemId(idx);
        if (v != 0) {
            u8 bt = page->GetKind(idx);
            char* text;
            if (bt == 3) {
                text = page->GetItemName(idx);
            } else {
                text = BdatTouchStringCell("MNU_skill", "help", v);
            }
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mSysWin.setKindContent(text, 0);
            mSysWin.applyKind(1);
            mSysWin.openPhase1();
        }
        return;
    }
    if (mSysWin.isOpened() != 0) return;
    page2 = &mInfo2.mPage;
    if (page2->SelectFirstSlot()) {
        sel = page2->mSelSlot;
        // Row = slot / 4, column = slot % 4.
        f32 row = 0.25f * sel;
        mInSlotSelect = 1;
        mSlotRow = row;
        mSlotCol = (u8)(sel - mSlotRow * 4);
        mTabCur.SetVisible(0);
        mSelectCur.SetVisible(0);
        mRowCur.SetVisible(1);
        nw4r::math::VEC3 vec = page2->GetPos(sel);
        mRowCur.setRootPaneTranslate(&vec);
        playUISound(2);
    } else {
        playUISound(5);
    }
}

// ============================================================================
// RefreshTabSelect: invoke the tab-left selection refresh if nothing is busy.
// ============================================================================
void CItemBoxLine::RefreshTabSelect() {
    if (mCursorRow == -1) return;
    if (mNumSel.IsOpen()) return;
    if (mSysWin.isOpened()) return;
    if (mInSlotSelect) return;
    mCursorRow = -1;
    mTopRow = 0;
    RefreshLineRows();
    RefreshTabPanes();
    RefreshPageList();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(2);
}

// ResolveFocusId: item-box focus resolver. Returns a cursor/focus id based on
// the current navigation state and tab position.
// ============================================================================
u8 CItemBoxLine::ResolveFocusId() {
    if (mState >= ITEM_LINE_STATE_NUM_SELECT_OPENING) return 0;
    if (mNumSel.IsOpen()) return 0;
    if (mSysWin.isOpened()) return 0;
    if (mPartyCur.BothSubPanesOn()) return 0xa;
    bool flag = getPartyCount() > 1;
    if (mInSlotSelect != 0) return 0xb;
    if (mCursorRow == -1) {
        if (mTabCount > 1) {
            if (flag) return 0xc;
            return 0xe;
        }
        if (flag) return 0xd;
        return 0xf;
    }
    s32 result = 9;
    if (flag) result = 8;
    return result;
}

// ============================================================================
// RefreshTabPanes: refresh the seven tab-slot panes.
// palette entries, then for each slot: pick the lit/unlit color pair from the
// palette by slot occupancy, refresh the pane texture/name/visibility, and for
// named tabs bind the tab name + per-pane animation colors (alpha from the
// PaneMatGetS16QuadByName animation vector) to the layout panes.
// ============================================================================
static inline GXColorS10 getTabTevColor(nw4r::lyt::Layout* lyt, const char* name, int idx) {
    return PaneMatGetS16QuadByName(lyt, name, idx);
}

// ============================================================================
// EnterState0: when the animation transform at +0x44 has finished, disable
// animation on it and enable it on +0x48 (intro -> loop), entering state 2.
// ============================================================================
void CItemBoxLine::EnterState1() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimInfoIn, true);
        mState = ITEM_LINE_STATE_OPENING_INFO;
    }
}

// ============================================================================
// EnterState1: animate the item-box intro (0x48), store state 3, prime cursors
// and re-format/push the tab name overlay.
// ============================================================================
void CItemBoxLine::EnterState2() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) == 0) return;
    mState = ITEM_LINE_STATE_OPEN;
    mIdle = 1;
    RefreshPageList();
    mSelectCur.SetVisible(1);
    mPartyCur.SetVisible(1);
    nw4r::math::VEC3 tmp = mInfo2.GetSlotPos(mPartyIndex);
    mPartyCur.setRootPaneTranslate(&tmp);
    RefreshLineRows();
}

// ============================================================================
// EnterState2: when the animation transform at +0x48 has finished, disable
// animation on it and re-enable it on +0x44 (outro -> intro), entering state 5.
// ============================================================================
void CItemBoxLine::EnterState4() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mState = ITEM_LINE_STATE_CLOSING;
    }
}

// ============================================================================
// EnterState3: on animation (+0x44) completion, set the busy byte, clear the
// navigation state, silence both cursors (+0x70/+0xA0) and clear the visible
// flag so the line stops rendering.
// ============================================================================
void CItemBoxLine::EnterState5() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = ITEM_LINE_STATE_CLOSED;
        mSelectCur.SetVisible(0);
        mTabCur.SetVisible(0);
        mOpen = 0;
    }
}

// ============================================================================
// PushSyswinCursor: when the syswin overlay is active, enter state 10, prime the
// cursor at +0x70, build the syswin selection buffer and push it through the
// cursor's vtable[2] virtual.
// ============================================================================
void CItemBoxLine::PushSyswinCursor() {
    if (mSysWin.isIdle()) {
        mState = ITEM_LINE_STATE_CONFIRM;
        mSelectCur.SetVisible(1);
        mSelectCur.setRootPaneTranslate(&CSysWin::getPaneScreenPos(&mSysWin, mSysWinChoice));
    }
}

// ============================================================================
// CommitOverlayState: refresh the active tab - select from num-select, set the name,
// and advance to state 6. csvtab index = (0x38c + 0x38e) & 0xFF.
// ============================================================================
void CItemBoxLine::CommitOverlayState() {
    if (!mSysWin.isIdle()) return;
    mState = ITEM_LINE_STATE_OPEN;
    if (mSysWinChoice != 0) return;
    u8 tabidx = (u8)(mCursorRow + mTopRow);
    mBuyCount = 1;
    // tabs pointer is CSE'd into one callee-saved register (retail r30).
    CIBLTab* tabs = &mTab;
    mNumSel.SetItemName(tabs->formatTabEntryName(tabidx));
    mNumSel.SetCount(mBuyCount);
    mNumSel.SetTotal(mBuyCount * tabs->getTabEntryValue(tabidx));
    mNumSel.Open();
    mState = ITEM_LINE_STATE_NUM_SELECT_OPENING;
}


// ============================================================================
// CompactTabList: refresh the tab list - re-register each tab entry with the
// layout, compact empty slots (bubble-shift), recount, re-register, then
// refresh the line and its slot panes.
// ============================================================================
void CItemBoxLine::CompactTabList() {
    if (mpLayout == 0 || mIconArcResAcc == 0 || gItemBoxLineMnuItemMesATable == 0
        || gItemBoxLineMnuItemMesBTable == 0 || gItemBoxLineMnuSkillTable == 0) {
        return;
    }
    updatePartyList(0);
    if (mMode == ITEM_LINE_EXCHANGE) mTab.mIsExchange = 1;
    CIBLTab* tabs = &mTab;
    for (u8 i = 0; i < mTabCount; i++) {
        tabs->buildTabEntries(mTabCategories[i], mPageId, 0);
        mTabFilled[i] = (tabs->count != 0);
    }
    for (u8 j = 0; j < mTabCount; j++) {
        if (mTabFilled[j] == 0) mTabCategories[j] = 0;
    }
    for (u8 k = 0; k < mTabCount - 1; k++) {
        u8 moved = 0;
        for (u8 m = 0; m < (mTabCount - 1) - k; m++) {
            u8 cur = mTabCategories[m];
            u8 next = mTabCategories[m + 1];
            if (cur == 0) {
                mTabCategories[m] = next;
                mTabCategories[m + 1] = 0;
                moved = 1;
            }
        }
        if (!moved) break;
    }
    mTabCount = 0;
    for (u8 n = 0; n < 9; n++) {
        if (mTabCategories[n] == 0) break;
        mTabCount++;
    }
    for (u8 i = 0; i < mTabCount; i++) {
        tabs->buildTabEntries(mTabCategories[i], mPageId, 0);
        mTabFilled[i] = (tabs->count != 0);
    }
    RefreshLineState();
    RebuildTabList();
    mReady = 1;
}

// ============================================================================
// DrawTabRowText:
// its texture name via the shared table (::cf::CfBdat::getItmItemList()), try object A
// (+0x3C) first and fall back to object B (+0x38) with the default name; with
// no key id, B is used directly. If a resource was found, format the pane
// name from arg3 and bind the resource to the active layout.
// ============================================================================
void CItemBoxLine::DrawTabRowText(u32 arg2, u32 arg3) {
    TPLPalette* result;
    if (arg2 != 0) {
        u32 v = BdatGetU16Direct(::cf::CfBdat::getItmItemList(), "icon_base", arg2);
        result = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            MakeTplNameSysFile(v), 0));
        if (result == 0) {
            result = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_dmy.tpl", 0));
        }
    } else {
        result = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl",
            0));
    }
    if (result != 0) {
        char buf[0x20];
        sprintf(buf, "pic_btnbs%02d", arg3 + 1);
        PaneSetTexPaletteByName(mpLayout, buf, result);
    }
}

void CItemBoxLine::DrawTabRowIcon(u32 arg2, u32 arg3) {
    TPLPalette* result;
    if (arg2 != 0) {
        u32 v = BdatGetU16Direct(::cf::CfBdat::getItmItemList(), "icon", arg2);
        result = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            MakeTplNameSysFile(v), 0));
        if (result == 0) {
            result = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_dmy.tpl", 0));
        }
    } else {
        result = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl",
            0));
    }
    if (result != 0) {
        char buf[0x20];
        sprintf(buf, "pic_icon%02d", arg3 + 1);
        PaneSetTexPaletteByName(mpLayout, buf, result);
    }
}

// ============================================================================
// FormatName: format the item-slot name into the line. The kind selector
// (BdatGetItemType) picks the item-name path (kinds 3/9) which resolves the
// name via the owner table; otherwise a signed hint byte picks one of the
// fixed strings / name providers.
// ============================================================================
void CItemBoxLine::FormatName(u16 arg4, s8 arg5, u32 arg6) {
    char buf[0x20];
    sprintf(buf, "txt_num%02d", arg6 + 1);
    ml::FixStr<32> str;
    str.clear();
    u8 sel = (u8)BdatGetItemType(arg4);
    if (sel == 3 || sel == 9) {
        u8 v = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", arg4);
        char* name = BdatTouchStringCell("MNU_item", "name", 0x1e - (v - 1));
        str.format("%s", name);
        PaneMatSetTevColorsByName(mpLayout, buf, &itemBoxLine_pageLabelNeutralTop, &itemBoxLine_pageLabelNeutralBottom);
    } else if (arg5 > 0) {
        str.format("%d", arg5);
        PaneMatSetTevColorsByName(mpLayout, buf, &itemBoxLine_pageLabelNeutralTop, &itemBoxLine_pageLabelNeutralBottom);
    } else if (arg5 == 0) {
        const char* s = "";
        str = s;
    } else if (arg5 == -2) {
        str = getErrMesText16();
        PaneMatSetTevColorsByName(mpLayout, buf, &itemBoxLine_pageLabelSelectedTop, &itemBoxLine_pageLabelSelectedBottom);
    } else if (arg5 == -3) {
        str = getErrMesText15();
        PaneMatSetTevColorsByName(mpLayout, buf, &itemBoxLine_pageValueSelectedTop, &itemBoxLine_pageValueSelectedBottom);
    } else {
        const char* s = "";
        str = s;
    }
    LayoutSetTextBoxFmtValue(mpLayout, buf, str.mString, 0);
}

// ============================================================================
// BindSlotTexture: bind the per-slot tab texture and nameplate colour. Resolve
// the texture name by slot kind (kinds 1..12 format a fixed pool string,
// kind 0 goes straight to the shared dummy texture), fetch the texture
// through resource object A (falling back to B), bind it to the pane named
// "%d"-style by index+1, and - unless the slot's occupancy byte is set -
// push the default nameplate colour through the pane's colour-source virtual.
// ============================================================================
void CItemBoxLine::BindSlotTexture(u8 kind, u32 index) {
    char buf[0x20];
    TPLPalette* tex;
    if (kind != 0) {
        switch (kind) {
        case 2:  sprintf(buf, "mf00_reg20_cat00.tpl"); break;
        case 3:  sprintf(buf, "mf00_reg20_cat07.tpl"); break;
        case 4:  sprintf(buf, "mf00_reg20_cat01.tpl"); break;
        case 5:  sprintf(buf, "mf00_reg20_cat02.tpl"); break;
        case 6:  sprintf(buf, "mf00_reg20_cat03.tpl"); break;
        case 7:  sprintf(buf, "mf00_reg20_cat04.tpl"); break;
        case 8:  sprintf(buf, "mf00_reg20_cat05.tpl"); break;
        case 9:  sprintf(buf, "mf00_reg20_cat06.tpl"); break;
        case 10:  sprintf(buf, "mf00_reg20_cat09.tpl"); break;
        case 11: sprintf(buf, "mf00_reg20_cat10.tpl"); break;
        case 12: sprintf(buf, "mf00_reg20_cat11.tpl"); break;
        case 13: sprintf(buf, "mf00_reg20_cat08.tpl"); break;
        }
        tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, buf, 0));
        if (tex == 0) {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl",
                0));
        }
    } else {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0));
    }
    if (tex != 0) {
        char nameB[0x20];
        sprintf(nameB, "pic_cat%02d", index + 1);
        PaneSetTexPaletteByName(mpLayout, nameB, tex);
        if (mTabFilled[index] == 0) {
            GXColorS10 col;
            col.b = 0x14;
            col.g = 0x14;
            col.r = 0x14;
            col.a = mTabColor.a;
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(nameB, true);
            if (pane != NULL) {
                // +0x68 is Pane::GetMaterial; the material's mTevCols[0]
                // lives at +0x10 (see CIBLColorSrc).
                pane->GetMaterial()->SetTevColor(0, col);
            }
        }
    }
}

// ============================================================================
// SetPaneVisible: format the pane name (skipping the leading marker char of the
// caller's string) into a temp buffer, look the pane up on the layout root,
// and toggle its visibility from the caller's flag.
// ============================================================================
void CItemBoxLine::SetPaneVisible(u32 index, bool visible) {
    char buf[0x20];
    sprintf(buf, "pic_off%02d", index + 1);
    nw4r::lyt::Pane* root = mpLayout->GetRootPane();
    nw4r::lyt::Pane* pane = root->FindPaneByName(buf, true);
    pane->SetVisible(!visible);
}

// ============================================================================
// RebuildTabList: refresh the seven tab-slot panes (same shape as
// RefreshTabLabels), then, when the slot is unoccupied, bind a texture resource
// (object A fallback path) onto the slot's pane name; finally dispatch the
// slot entry through BindSlotTexture. r25 keeps mTabCategories[i] across the calls.
// ============================================================================
void CItemBoxLine::RebuildTabList() {
    for (u8 i = 0; i < 7; i++) {
        char nameA[0x20];
        char nameB[0x20];
        sprintf(nameA, "pic_tbbcon%02d", (u8)i + 1);
        sprintf(nameB, "pic_tbbcof%02d", (u8)i + 1);
        bool visA = false;
        bool visB = false;
        u8 entry = mTabCategories[i];
        if (entry != 0) {
            if ((u8)i == mTabIndex) {
                visA = true;
                visB = false;
            } else {
                visA = false;
                visB = true;
            }
        }
        mpLayout->GetRootPane()->FindPaneByName(nameA, true)->SetVisible(visA);
        mpLayout->GetRootPane()->FindPaneByName(nameB, true)->SetVisible(visB);
        if (mTabFilled[i] == 0) {
            TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf02_box00_tabemp.tpl", 0));
            if (tex != 0) {
                PaneSetTexPaletteByName(mpLayout, nameB, tex);
            }
        }
        BindSlotTexture(entry, i);
    }
}

// ============================================================================
// RefreshLineState: refresh the item-box line - push the current tab entry (tab
// type byte, page id, selection cursor) into the tab layout, re-run the
// focus/page refresh, then poll the info2 overlay state. The tab-buffer,
// focus and page helpers are external retail symbols (same merged unit,
// different retail objects), so they are called through their C-linkage
// declarations to keep the relocs external.
// ============================================================================
void CItemBoxLine::RefreshLineState() {
    u8 sel = getPartyPcId(mPartyIndex);
    mTab.buildTabEntries(mTabCategories[mTabIndex],
                  mPageId, (u8)sel);
    RefreshTabPanes();
    RefreshPageList();
    if (mInfo2.GetState() == 0) return;
}


void CItemBoxLine::RefreshTabPanes() {
    CIBLTab* tabs = &mTab;
    CColorS10 normalName0(0xff, 0xff, 0xfa, 0);
    CColorS10 normalName1(0xff, 0xff, 0xfa, 0);
    CColorS10 normalValue0(0x48, 0x3a, 0x21, 0);
    CColorS10 normalValue1(0xff, 0xff, 0xfa, 0);
    CColorS10 lockedName0(0xb7, 0xe, 0xe, 0);
    CColorS10 lockedName1(0xb7, 0xe, 0xe, 0);
    CColorS10 lockedValue0(0x28, 0x5, 0x5, 0);
    CColorS10 lockedValue1(0xf7, 0x8e, 0x8e, 0);
    CColorS10 name0(0, 0, 0, 0);
    CColorS10 name1(0, 0, 0, 0);
    CColorS10 value0(0, 0, 0, 0);
    CColorS10 value1(0, 0, 0, 0);
    for (u8 i = 0; i < 7; i++) {
        if (tabs->getTabEntryLock((u16)(mTopRow + i)) != 0) {
            name0 = lockedName0;
            name1 = lockedName1;
            value0 = lockedValue0;
            value1 = lockedValue1;
        } else {
            name0 = normalName0;
            name1 = normalName1;
            value0 = normalValue0;
            value1 = normalValue1;
        }
        u16 key = tabs->getTabEntryItem((u16)(mTopRow + i));
        DrawTabRowText(key, i);
        DrawTabRowIcon(key, i);
        SetPaneVisible(i, tabs->getTabEntryReady((u16)(mTopRow + i)));
        FormatName(key, tabs->probeNameSlot((u16)(mTopRow + i)), i);
        if (key == 0) {
            char nameBuf2[0x20];
            sprintf(nameBuf2, "txt_name%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, nameBuf2, "", 0);
            sprintf(nameBuf2, "txt_buyvalue%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, nameBuf2, "", 0);
        } else {
            char nameBuf1[0x20];
            sprintf(nameBuf1, "txt_name%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, nameBuf1,
                          tabs->formatTabEntryName((u16)(mTopRow + i)), 0);
            GXColorS10 fs1 = getTabTevColor(mpLayout, nameBuf1, 0);
            GXColorS10 fs3 = getTabTevColor(mpLayout, nameBuf1, 1);
            name0.a = fs1.a;
            name1.a = fs3.a;
            PaneMatSetTevColorsByName(mpLayout, nameBuf1, &name0, &name1);
            char* name = BdatTouchStringCell("MNU_item", "name", 3);
            u32 count = tabs->getTabEntryValue((u16)(mTopRow + i));
            char buf3[0x20];
            sprintf(buf3, "%d%s", count, name);
            sprintf(nameBuf1, "txt_buyvalue%02d", i + 1);
            LayoutSetTextBoxText(mpLayout, nameBuf1, buf3, 0);
            GXColorS10 fs5 = getTabTevColor(mpLayout, nameBuf1, 0);
            GXColorS10 fs7 = getTabTevColor(mpLayout, nameBuf1, 1);
            value0.a = fs5.a;
            value1.a = fs7.a;
            PaneMatSetTevColorsByName(mpLayout, nameBuf1, &value0, &value1);
        }
    }
}

// ============================================================================
// RefreshPageList: refresh the tab-line page list. Set the tab name overlay,
// then (when the info2 overlay is open) push the active tab entry into the
// info2 state and rebuild the 12 page slots: copy the per-page word, flag and
// position data from the page tables into the +0x180 page region.
// ============================================================================
void CItemBoxLine::RefreshPageList() {
    u8 idx = mCursorRow + mTopRow;
    CIBLTab* tabs = &mTab;
    LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", tabs->formatDisplayName(idx), mTagProcessor);
    if (mInfo2.GetState() != 0) {
        mInfo2.SetItem(tabs->getTabEntryItem(idx), 0, mPartyIndex, tabs->getTabEntryReady(idx));
        mInfo2.SetNamedText(0, tabs->formatTabEntryName(idx));
        u16 item = tabs->getTabEntryItem(idx);
        SetInfo2Item(item);
        mInfo2.SetPage(mPage);
    }
}
// ============================================================================
// RefreshTabLabels: refresh the seven tab-slot panes - format each slot's two
// pane names, then show/hide them: the slot matching the current tab position
// is lit when its entry is active, otherwise the paired pane is lit instead.
// ============================================================================
void CItemBoxLine::RefreshTabLabels(unsigned int) {
    for (u8 i = 0; i < 7; i++) {
        char nameA[0x20];
        char nameB[0x20];
        sprintf(nameA, "pic_tbbcon%02d", (u8)i + 1);
        sprintf(nameB, "pic_tbbcof%02d", (u8)i + 1);
        bool visA = false;
        bool visB = false;
        if (mTabCategories[i] != 0) {
            if (i == mTabIndex) {
                visA = true;
                visB = false;
            } else {
                visA = false;
                visB = true;
            }
        }
        mpLayout->GetRootPane()->FindPaneByName(nameA, true)->SetVisible(visA);
        mpLayout->GetRootPane()->FindPaneByName(nameB, true)->SetVisible(visB);
    }
}

// ============================================================================
// RefreshLineRows: move the active cursor onto its pane. When no tab entry is
// selected (mCursorRow == -1) the tab cursor (mTabCur) tracks the pane named from
// the current tab position and the line cursor (mSelectCur) is hidden; otherwise
// the line cursor tracks the slot pane and the tab cursor is hidden. The
// cursor Move virtual receives the pane's accumulated translate with x scaled
// by the fixed reference pane's +0x44 scale.
// ============================================================================
void CItemBoxLine::RefreshLineRows() {
    s16 sel = mCursorRow;
    if (sel == -1) {
        char name[0x20];
        sprintf(name, "pic_cat%02d", mTabIndex + 1);
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName(name, true);
        nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);
        nw4r::lyt::Pane* refPane =
            mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        pos.x *= refPane->GetScale().x;
        mTabCur.setRootPaneTranslate(&pos);
        mTabCur.SetVisible(1);
        mSelectCur.SetVisible(0);
    } else {
        char name[0x20];
        sprintf(name, "nulbtn%02d", sel + 1);
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName(name, true);
        nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);
        nw4r::lyt::Pane* refPane =
            mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        pos.x *= refPane->GetScale().x;
        mSelectCur.setRootPaneTranslate(&pos);
        mSelectCur.SetVisible(1);
        mTabCur.SetVisible(0);
    }
}

// ============================================================================
// SetInfo2Item: dispatch on the active tab (tab entry type) and the item pick
// kind to route to a tab-specific layout refresh / page-navigation helper.
// ============================================================================
void CItemBoxLine::SetInfo2Item(u16 itemData) {
    ResetPageTables();
    setLayoutTextBoxNumber(mpLayout, "txt_havenum", CItemBlock::getFamilyCount(itemData));
    switch ((int)mTabCategories[mTabIndex]) {
    case 2:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 0xd:
        mpLayout->GetRootPane()->FindPaneByName("nul_bcln01", true)->SetVisible(true);
        break;
    case 3:
        mpLayout->GetRootPane()->FindPaneByName("nul_bcln50", true)->SetVisible(true);
        break;
    case 0xa:
    case 0xb:
        mpLayout->GetRootPane()->FindPaneByName("nul_bcln60", true)->SetVisible(true);
        break;
    }
    switch ((int)(BdatGetItemType(itemData) & 0xff)) {
    case 2:
        ShowSlotCounts(itemData);
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        ShowSlotCounters(itemData);
        break;
    case 3:
        FormatGemName(itemData);
        break;
    case 0xa:
        ShowPageTabs(itemData);
        break;
    case 0xd:
        FormatKindDName(itemData);
        break;
    }
}

// ============================================================================
// ResetPageTables: reset the page word/vector tables and hide every line pane.
// ============================================================================
void CItemBoxLine::ResetPageTables() {
    for (u8 i = 0; i < 12; i++) {
        mPage.mItemIds[i] = 0;
        static_cast<nw4r::math::VEC3&>(mPage.mPos[i]) = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    }
    // Hide every line pane (pane names from the shared pool; all hidden).
    mpLayout->GetRootPane()->FindPaneByName("nul_para_01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_60", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_80", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_bcln01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_bcln50", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_bcln60", true)->SetVisible(false);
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
    mpLayout->GetRootPane()->FindPaneByName("txt_para50", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para51", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value50", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value51", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para60", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_para61", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value60", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("txt_value61", true)->SetVisible(false);
}

// ============================================================================
// ShowSlotCounts: show the item-slot panes, bind per-kind slot data (counts,
// names, per-slot bytes) into the layout, accumulate a ratio from the slot-
// entry lookup loop and refresh the pane colors.
// ============================================================================
void CItemBoxLine::ShowSlotCounts(u16 itemData) {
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

    // Per-kind slot lookups from the kind-owner table (::cf::CfBdat::getItmWpnList()).
    BdatHeader* table = ::cf::CfBdat::getItmWpnList();
    BdatGetItemType(itemData);
    u16 kind = BdatGetItemId(itemData);
    u16 dmgLow = BdatGetU16Direct(table, "dmg_low", kind);
    u16 dmgHi = BdatGetU16Direct(table, "dmg_hi", kind);
    u8 armPhy = BdatGetU8Direct(table, "arm_phy", kind);
    u8 armEth = BdatGetU8Direct(table, "arm_eth", kind);
    u8 attLev = BdatGetU8Direct(table, "att_lev", kind);
    float speed = (float)BdatGetU8Direct(table, "speed", kind) / 10.0f;
    u8 grdRate = BdatGetU8Direct(table, "grd_rate", kind);
    if (BdatGetU8Direct(table, "flag", kind) & 4) {
        // Scaled by the party leader's arts data, capped at 999.
        cf::CtrlObjectParamEntry* pc = cf::CtrlObjectParamWork::getCharEntry(1);
        dmgLow = 1.4f * (dmgLow * (u16)pc->getTableLevel());
        dmgHi = 1.5f * (dmgHi * (u16)pc->getTableLevel());
        if (dmgLow >= 999) dmgLow = 999;
        if (dmgHi >= 999) dmgHi = 999;
    }

    // Add the bonus of the first equippable party member slot.
    char buf[0x20];
    for (u8 i = 1; i <= 10; i++) {
        sprintf(buf, "equip_pc%d", i);
        if (BdatGetU8Direct(table, buf, kind) != 0) {
            speed += getAttackInterval(i);
            break;
        }
    }
    calcDamageRate(dmgLow, dmgHi, 0, speed);

    // Format the damage range, armor values and attack/guard rates.
    ml::FixStr<32> str;
    str.format("%d%s%d", dmgLow, BdatTouchStringCell("MNU_item", "name", 0xb), dmgHi);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", str.mString, 0);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", armPhy);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", armEth);
    char* prefix = BdatTouchStringCell("MNU_item", "name", 0x7f);
    char* suffix = BdatTouchStringCell("MNU_item", "name", 0x80);
    if (attLev != 0) {
        str.format("%s%d%s", prefix, attLev, suffix);
    } else {
        str.format("%d%s", attLev, suffix);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", str.mString, 0);
    prefix = BdatTouchStringCell("MNU_item", "name", 0x7f);
    suffix = BdatTouchStringCell("MNU_item", "name", 0x80);
    if (grdRate != 0) {
        str.format("%s%d%s", prefix, grdRate, suffix);
    } else {
        str.format("%d%s", grdRate, suffix);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", str.mString, 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", 0);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &itemBoxLine_tabLabelNeutralTop, &itemBoxLine_tabLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &itemBoxLine_tabLabelNeutralTop, &itemBoxLine_tabLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &itemBoxLine_tabLabelNeutralTop, &itemBoxLine_tabLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &itemBoxLine_tabLabelNeutralTop, &itemBoxLine_tabLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &itemBoxLine_tabLabelNeutralTop, &itemBoxLine_tabLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &itemBoxLine_tabLabelSelectedTop, &itemBoxLine_tabLabelSelectedBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &itemBoxLine_tabLabelSelectedTop, &itemBoxLine_tabLabelSelectedBottom);
    BuildPageData(itemData);
}


// ============================================================================
// ShowSlotCounters: show the item-slot panes, bind the per-kind counter text into
// the three slots, then show the name of the armour type and refresh the pane colors.
// ============================================================================
void CItemBoxLine::ShowSlotCounters(u16 itemData) {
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

    // Kind-based counter text into the three slots.
    BdatHeader* table = ::cf::CfBdat::getItmEquipList();
    BdatGetItemType(itemData);
    u16 kind = BdatGetItemId(itemData);
    u8 a = BdatGetU8Direct(table, "arm_phy", kind);
    u8 b = BdatGetU8Direct(table, "arm_eth", kind);
    u8 c = BdatGetU8Direct(table, "eva_rate", kind);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", a);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", b);
    setLayoutTextBoxNumber(mpLayout, "txt_value22", c);

    // Name of the armour type.
    BdatHeader* selTable = ::cf::CfBdat::getItmEquipList();
    u8 sel = BdatGetU8Direct(selTable, "arm_type",
                           BdatGetItemId(itemData));
    char* name;
    switch (sel) {
    case 3:
        name = BdatTouchStringCell("MNU_item", "name", 0x32);
        break;
    case 2:
        name = BdatTouchStringCell("MNU_item", "name", 0x31);
        break;
    case 1:
        name = BdatTouchStringCell("MNU_item", "name", 0x30);
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        name = BdatTouchStringCell("MNU_item", "name", 0x2e);
        break;
    default:
        name = 0;
        break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", name, 0);

    // Secondary slot-name switch (selectors 4..12 via jump table).
    char* name2 = 0;
    switch (sel) {
    case 4: name2 = BdatTouchStringCell("pc_arts", "name", 0x77); break;
    case 5: name2 = BdatTouchStringCell("pc_arts", "name", 0x78); break;
    case 6: name2 = BdatTouchStringCell("pc_arts", "name", 0x79); break;
    case 7: name2 = BdatTouchStringCell("pc_arts", "name", 0x7a); break;
    case 8: name2 = BdatTouchStringCell("pc_arts", "name", 0x7b); break;
    case 9: name2 = BdatTouchStringCell("pc_arts", "name", 0x7c); break;
    case 10: name2 = BdatTouchStringCell("pc_arts", "name", 0x7d); break;
    case 11: name2 = BdatTouchStringCell("pc_arts", "name", 0x7e); break;
    case 12: name2 = BdatTouchStringCell("pc_arts", "name", 0x7f); break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", name2, 0);

    // Refresh the slot pane colors.
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &itemBoxLine_tabLabelSelectedTop, &itemBoxLine_tabLabelSelectedBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &itemBoxLine_tabLabelNeutralTop, &itemBoxLine_tabLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &itemBoxLine_tabLabelNeutralTop, &itemBoxLine_tabLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &itemBoxLine_tabLabelSelectedTop, &itemBoxLine_tabLabelSelectedBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &itemBoxLine_tabLabelSelectedTop, &itemBoxLine_tabLabelSelectedBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &itemBoxLine_tabLabelNeutralTop, &itemBoxLine_tabLabelNeutralBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &itemBoxLine_tabLabelNeutralTop, &itemBoxLine_tabLabelNeutralBottom);
    BuildPageData(itemData);
}



// ============================================================================
// FormatGemName: kind-3 item slot. Shows the five slot panes, resolves the
// kind-3 display name via the EC owner table (index 30-(v-1)), looks up the
// gem id (BdatGetU16Direct) and per-gem strings: id==1 pins the fixed "none"
// string, otherwise the two D8-owner lookups fill the gem name / +21-indexed
// level name. Finally stores the category halfword + state 9 and copies the
// pane-anchor position into the +0x558 vec.
// ============================================================================
void CItemBoxLine::FormatGemName(u16 itemData) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para51", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value51", true)->SetVisible(true);
    BdatGetItemType(itemData);
    u16 cat = BdatGetItemId(itemData);
    u8 rank = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", itemData);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value50",
                             BdatTouchStringCell("MNU_item", "name", 30 - (rank - 1)), 0);
    u16 max = BdatGetU16Direct(::cf::CfBdat::getBtlSkillList(), "max", cat);
    char* stack = BdatTouchStringCell("MNU_shop", "name", 15);
    // Gems that cannot stack show no stack label.
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", max == 1 ? "" : stack, 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para51",
                             BdatGetPtrDirect(::cf::CfBdat::getBtlSkillList(), "name", cat), 0);
    u8 attach = BdatGetU8Direct(::cf::CfBdat::getBtlSkillList(), "attach", cat);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para52", BdatTouchStringCell("MNU_item", "name", attach + 21), 0);
    nw4r::lyt::Pane* anchor =
        mpLayout->GetRootPane()->FindPaneByName("txt_para51", true);
    nw4r::lyt::Pane* ref =
        mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(anchor, ref, mpLayout->GetRootPane());
    mPage.mItemIds[8] = cat;
    mPage.mBytesA8[8] = 9;
    nw4r::math::VEC3 pos2 = pos;
    static_cast<nw4r::math::VEC3&>(mPage.mPos[8]) = pos2;
}

// ============================================================================
// ShowPageTabs: show the page tab panes and fill the active item's name /
// category text into the syswin layout panes.
// ============================================================================
void CItemBoxLine::ShowPageTabs(u16 itemData) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_60", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para60", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para61", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value60", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value61", true)->SetVisible(true);
    BdatHeader* owner = ::cf::CfBdat::getItmCollectList();
    BdatGetItemType(itemData);
    u16 cat = BdatGetItemId(itemData);
    u8 v = BdatGetU8Direct(owner, "type", cat);
    char* name = BdatTouchStringCell("MNU_collect", "name", v);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value60", name, 0);
    u8 v2 = BdatGetU8Direct(owner, "mapID", cat);
    char* name2;
    if (0x1a == v2) {        name2 = BdatTouchStringCell("MNU_collect", "name", 0x14);
    } else {
        name2 = BdatGetPtrDirect(::cf::CfBdat::getFldMapList(), "name", v2);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value61", name2, 0);
}



// ============================================================================
// FormatKindDName: kind-0xD item slot name. Shows the slot pane, resolves the
// gem/ferron entry via the owner tables (entry = table + 73*kindIndex +
// 2*nameIndex) and picks the display string: kind 1 requires byte +0xE8 set,
// kinds 2/3 require bit 6 / bit 5 of byte +0xE9, each falling back to the
// kind-agnostic default (index 44 vs 43), then binds it to the text pane.
// ============================================================================
void CItemBoxLine::FormatKindDName(u16 itemData) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_80", true)->SetVisible(true);
    BdatHeader* owner = ::cf::CfBdat::getItmArtsList();
    BdatGetItemType(itemData);
    u16 cat = BdatGetItemId(itemData);
    u8 vA = BdatGetU8Direct(owner, "memory_type", cat);
    u8 vB = BdatGetU8Direct(owner, "pc_type", cat);
    u8 vC = BdatGetU8Direct(owner, "get_arts", cat);
    u8 defName = BdatGetU8ByTableKey("pc_arts", "idx", vC);
    cf::CtrlObjectParamEntry* tbl = cf::CtrlObjectParamWork::getCharEntry(vB);
    u8 idx = (u8)tbl->getCurrentRowKey();
    const cf::CtrlObjectParamArtsState* entry = &tbl->artsTable.rows[idx].arts[defName];
    char* str = BdatTouchStringCell("MNU_item", "name", 44);
    switch (vA) {
    case 1:
        if (entry->mLevel != 0) {
            str = BdatTouchStringCell("MNU_item", "name", 43);
        }
        break;
    case 2:
        if ((entry->mFlags >> 7) & 1) {
            str = BdatTouchStringCell("MNU_item", "name", 43);
        }
        break;
    case 3:
        if ((entry->mFlags >> 6) & 1) {
            str = BdatTouchStringCell("MNU_item", "name", 43);
        }
        break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", str, 0);
}

// ============================================================================
// BuildPageData: build the item-box page data.
// the pane, resolve the slot entry (itemId+kind via the owner tables) and bind
// a texture/name; then push the slot's kind/counters/position into the page
// arrays at index i+8 (guarded to 12) and refresh the pane hierarchy.
// ============================================================================
void CItemBoxLine::BuildPageData(u16 itemData) {
    BdatHeader* skills;
    BdatHeader* table = LookupItemTypeTable(itemData);
    u16 kind = BdatGetItemId(itemData);
    int n = BdatGetU8Direct(table, "jwl_slot", kind);
    for (u8 i = 0; i < 3; i++) {
        char nameBuf[0x20];
        ml::FixStr<32> buf;
        buf.clear();
        sprintf(nameBuf, "pic_ethcol%02d", i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(nameBuf, true);
        u16 kindV = 0;
        u8 b = 0;
        u8 a = 0;
        if (i < n) {
            pane->SetVisible(true);
            TPLPalette* tex = 0;
            buf.format("jwl_skill%d", i + 1);
            u16 v = BdatGetU16Direct(table, buf.mString, kind);
            if (v != 0) {
                a = (u8)BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "percent", v);
                b = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", v);
                skills = ::cf::CfBdat::getBtlSkillList();
                u8 sel = BdatGetU8Direct(skills, "atr_type", BdatGetItemId(v));
                switch (sel) {
                case 0:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys00.tpl", 0));
                    break;
                case 4:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys01.tpl", 0));
                    break;
                case 5:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys02.tpl", 0));
                    break;
                case 6:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys03.tpl", 0));
                    break;
                case 7:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys04.tpl", 0));
                    break;
                case 8:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys05.tpl", 0));
                    break;
                case 9:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys06.tpl", 0));
                    break;
                }
                buf.format("%s", BuildItemNameStr(v));
                kindV = BdatGetItemId(v);
            } else {
                tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_reg30_crys00.tpl", 0));
                buf.format("%s",
                           BdatTouchStringCell("MNU_item", "name", 0x2a));
            }
            sprintf(nameBuf, "txt_eth%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, nameBuf, buf.mString, 0);
            if (tex != 0) {
                PaneSetTexPalette(pane, tex);
            }
        } else {
            sprintf(nameBuf, "txt_eth%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, nameBuf, "", 0);
            pane->SetVisible(false);
        }
        nw4r::lyt::Pane* find = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, find, mpLayout->GetRootPane());
        u8 idx = (u8)(i + 8);
        if (idx < 12) {
            mPage.mItemIds[idx] = kindV;
        }
        if (idx < 12) {
            mPage.mBytesA8[idx] = 3;
        }
        if (idx < 12) {
            mPage.mBytesB4[idx] = b;
        }
        if (idx < 12) {
            mPage.mValues[idx] = a;
        }
        nw4r::math::_VEC3 tmp = pos;
        if (idx < 12) {
            static_cast<nw4r::math::VEC3&>(mPage.mPos[idx]) = static_cast<const nw4r::math::VEC3&>(tmp);
        }
    }
}

// ============================================================================
// ProbeAvailability: kind/availability probe. Resolve the item's kind via the
// owner tables, index the character's current arts row with the page lookup,
// and report whether the art's kind-dependent level/flag bit is set. The first parameter is unused (retail keeps
// it in r3 and works from r4).
// ============================================================================
int CItemBoxLine::ProbeAvailability(u16 key) {
    BdatHeader* table = ::cf::CfBdat::getItmArtsList();
    BdatGetItemType(key);
    // Retail keeps the string-pool base in a temp register that is later
    // reused for the BdatGetU8ByTableKey result.
    u16 v = BdatGetItemId(key);
    u8 a = BdatGetU8Direct(table, "memory_type", v);
    u8 b = BdatGetU8Direct(table, "pc_type", v);
    u8 c = BdatGetU8Direct(table, "get_arts", v);
    u8 d = BdatGetU8ByTableKey("pc_arts", "idx", c);
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)b);
    u8 cat = (u8)lookup->getCurrentRowKey();
    // Same typed art-row walk as CItemBoxInfo::BuildSelRec.
    cf::CtrlObjectParamArtsState* entry = &lookup->artsTable.rows[cat].arts[d];

    switch (a) {
    case 1:
        if (entry->mLevel != 0) return 1;
        break;
    case 2:
        if ((entry->mFlags >> 7) & 1) return 1;
        break;
    case 3:
        if ((entry->mFlags >> 6) & 1) return 1;
        break;
    }
    return 0;
}

// ============================================================================
// CItemBoxLine::OnFileEvent - file-load completion dispatch. The event's file
// handle is matched against the four load slots (+0x24 line arc, +0x28 common
// arc A, +0x2C bdat, +0x30 scratch): the line-arc branch builds the whole
// layout (scratch region, tag processor, arc accessor, layout + two animation
// transforms, font bind, pane text/colour seeding, the four embedded cursors);
// the common-arc branch re-attaches its accessor and refreshes the tab list;
// the bdat/scratch branches register their buffers with the CBdat system.
bool CItemBoxLine::OnFileEvent(CEventFile* evt) {
    if (mArcFile == evt->mFileHandle) {
        mMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x18000, "CItemBoxLine", 0);
        CLayoutRegionScope host(&mMemRegion);
        void* data = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();
        nw4r::lyt::ArcResourceAccessor* acc =
            CLibLayout::createArcResourceAccessor();
        mArcResAcc = acc;
        acc->Attach(data, "arc");
        buildLayout(&mpLayout, mArcResAcc,
                      "mf02_box01_boxsh.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn,
                      mArcResAcc,
                      "mf02_box01_boxsh_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn,
                      mArcResAcc,
                      "mf02_box01_boxsh_info_in.brlan");
        nw4r::lyt::Pane* root = mpLayout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(root, fontObj->getFont());

        // Seed the seven slot-name textboxes with the line text.
        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        for (u8 i = 1; i <= 7; i++) {
            char buf[0x20];
            sprintf(buf, "txt_buyvalue%02d", i);
            setLayoutTextBoxFont(mpLayout, buf, battleFont02);
        }
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mpLayout->Animate(0);

        // Bind the tag processor to the text pane, seed the nameplate colour.
    nw4r::lyt::TextBox* tagPane =
        (nw4r::lyt::TextBox*)mpLayout->GetRootPane()->
            FindPaneByName("txt_comment", true);
        if (tagPane != 0) {
            tagPane->SetTagProcessor(mTagProcessor);
        }
        nw4r::lyt::Pane* namePane = mpLayout->GetRootPane()->
                                        FindPaneByName("pic_cat01", true);
        if (namePane != 0) {
            // +0x68 is Pane::GetMaterial; seed the nameplate colour from
            // the material's mTevCols[0].
            nw4r::lyt::Material* mat = namePane->GetMaterial();
            GXColorS10 colorTmp = mat->GetTevColor(0);
            mTabColor = colorTmp;
        }

        // Bind the line text into the sixteen label panes.
        nw4r::ut::PackedFont* labelFont = CUICfManager::getBattleFont02();
        setLayoutTextBoxFont(mpLayout, "txt_value02", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value08", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value09", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value04", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value07", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value22", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value50", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_value51", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_havenum", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_num01", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_num02", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_num03", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_num04", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_num05", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_num06", labelFont);
        setLayoutTextBoxFont(mpLayout, "txt_num07", labelFont);

        // Per-kind slot name providers (index into the shared name table).
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para01",
                      BdatTouchStringCell("MNU_item", "name", 0xa), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para04",
                      BdatTouchStringCell("MNU_item", "name", 0xd), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para08",
                      BdatTouchStringCell("MNU_item", "name", 0x11), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para10",
                      BdatTouchStringCell("MNU_item", "name", 0x12), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para11",
                      BdatTouchStringCell("MNU_item", "name", 0xc), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para22",
                      BdatTouchStringCell("MNU_item", "name", 0x13), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para50",
                      BdatTouchStringCell("MNU_item", "name", 0x18), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para60",
                      BdatTouchStringCell("MNU_item", "name", 0x24), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para61",
                      BdatTouchStringCell("MNU_item", "name", 0x25), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para23",
                      BdatTouchStringCell("MNU_item", "name", 0x2f), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_have",
                      BdatTouchStringCell("MNU_collect", "name", 0x10), 0);

        // Clear three auxiliary labels.
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth01", "", 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth02", "", 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth03", "", 0);

        // Seed the .sbss colour tables from the pane material colours and copy
        // the alpha shorts into the paired highlight entries.
        nw4r::lyt::Pane* pane443 = mpLayout->GetRootPane()->
                                       FindPaneByName("txt_para01", true);
        GXColorS10 c0 = PaneMatGetS16Quad(pane443, 0);
        itemBoxLine_tabLabelNeutralTop = c0;
        GXColorS10 c1 = PaneMatGetS16Quad(pane443, 1);
        itemBoxLine_tabLabelNeutralBottom = c1;
        itemBoxLine_tabLabelSelectedTop.a = itemBoxLine_tabLabelNeutralTop.a;
        itemBoxLine_tabLabelSelectedBottom.a = itemBoxLine_tabLabelNeutralBottom.a;

        nw4r::lyt::Pane* pane4A6 = mpLayout->GetRootPane()->
                                       FindPaneByName("txt_value02", true);
        GXColorS10 c2 = PaneMatGetS16Quad(pane4A6, 0);
        itemBoxLine_tabValueNeutralTop = c2;
        GXColorS10 c3 = PaneMatGetS16Quad(pane4A6, 1);
        itemBoxLine_tabValueNeutralBottom = c3;
        itemBoxLine_tabValueSelectedTop.a = itemBoxLine_tabValueNeutralTop.a;
        itemBoxLine_tabValueSelectedBottom.a = itemBoxLine_tabValueNeutralBottom.a;

        nw4r::lyt::Pane* pane76B = mpLayout->GetRootPane()->
                                       FindPaneByName("txt_num01", true);
        GXColorS10 c4 = PaneMatGetS16Quad(pane76B, 0);
        itemBoxLine_pageLabelNeutralTop = c4;
        GXColorS10 c5 = PaneMatGetS16Quad(pane76B, 1);
        itemBoxLine_pageLabelNeutralBottom = c5;
        itemBoxLine_pageLabelSelectedTop.a = itemBoxLine_pageLabelNeutralTop.a;
        itemBoxLine_pageLabelSelectedBottom.a = itemBoxLine_pageLabelNeutralBottom.a;
        itemBoxLine_pageValueSelectedTop.a = itemBoxLine_pageLabelNeutralTop.a;
        itemBoxLine_pageValueSelectedBottom.a = itemBoxLine_pageLabelNeutralBottom.a;

        // Build the four embedded cursors from stack temps (copy + teardown).
        mSelectCur = CCur18(CUICfManager::getArcResourceAccessor());
        mSelectCur.initLayout();

        mRowCur = CCur18(CUICfManager::getArcResourceAccessor());
        mRowCur.initLayout();

        mTabCur = CIBLTabCur(mArcResAcc);
        mTabCur.initLayout();

        mPartyCur = CSubCur(mArcResAcc);
        mPartyCur.initLayout();

        mPartyCur.ShowTwoSubPanes(0);
        CompactTabList();
        mArcFile = 0;
        mMemRegion.validateHeap();
        return true;
    }
    if (mIconFile == evt->mFileHandle) {
        mIconMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x100, "CItemBoxLineTex", 0);
        CLayoutRegionScope host2(&mIconMemRegion);
        CFileHandle* fh28 = mIconFile;
        u8* data28 = (u8*)fh28->getData();
        mtl::MemManager::setMemInitFlag(false);
        nw4r::lyt::ArcResourceAccessor* acc2 =
            CLibLayout::createArcResourceAccessor();
        mIconArcResAcc = acc2;
        acc2->Attach(data28, "arc");
        CompactTabList();
        mIconFile = 0;
        mIconMemRegion.validateHeap();
        return true;
    }
    if (mItemBdatFile == evt->mFileHandle) {
        CFileHandle* fh2C = mItemBdatFile;
        u8* data2C = (u8*)fh2C->getData();
        BdatHeader* fpA = CBdat::getInstance()->getFP("MNU_item_mes_a");
        if (fpA == 0) {
            CBdat::setBdatEntry(2, data2C);
        }
        gItemBoxLineMnuItemMesATable = CBdat::getInstance()->getFP("MNU_item_mes_a");
        gItemBoxLineMnuItemMesBTable = CBdat::getInstance()->getFP("MNU_item_mes_b");
        CompactTabList();
        mItemBdatFile = 0;
        return true;
    }
    if (mMesBdatFile == evt->mFileHandle) {
        CFileHandle* fh30 = mMesBdatFile;
        u8* data30 = (u8*)fh30->getData();
        mMesBdat = data30;
        BdatHeader* fpB = CBdat::getInstance()->getFP("MNU_skill");
        if (fpB == 0) {
            CBdat::setBdatEntry(5, mMesBdat);
        }
        gItemBoxLineMnuSkillTable = CBdat::getFP("MNU_skill");
        CompactTabList();
        mMesBdatFile = 0;
        return true;
    }
    return false;
}

// .sbss UI colour objects owned by this TU (retail 0x806645D8..0x80664640),
// declared in retail address order.
CColorS10 itemBoxLine_tabLabelNeutralTop(0);
CColorS10 itemBoxLine_tabLabelNeutralBottom(0);
CColorS10 itemBoxLine_tabLabelSelectedTop(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxLine_tabLabelSelectedBottom(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxLine_tabValueNeutralTop(0);
CColorS10 itemBoxLine_tabValueNeutralBottom(0);
CColorS10 itemBoxLine_tabValueSelectedTop(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxLine_tabValueSelectedBottom(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxLine_pageLabelNeutralTop(0);
CColorS10 itemBoxLine_pageLabelNeutralBottom(0);
CColorS10 itemBoxLine_pageLabelSelectedTop(0x12, 0xa3, 0xe7, 0);
CColorS10 itemBoxLine_pageLabelSelectedBottom(0xff, 0xff, 0xff, 0);
CColorS10 itemBoxLine_pageValueSelectedTop(0xb3, 0x9, 0xc0, 0);
CColorS10 itemBoxLine_pageValueSelectedBottom(0xff, 0xff, 0xff, 0);

// Message and skill tables of the menu BDAT files, set when the files load.
BdatHeader* gItemBoxLineMnuItemMesATable;
BdatHeader* gItemBoxLineMnuItemMesBTable;
BdatHeader* gItemBoxLineMnuSkillTable;
