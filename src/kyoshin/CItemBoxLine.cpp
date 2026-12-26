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

#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CUICfManager.hpp"

CIBLTab::CIBLTab() : count(0), mCategory(ITEM_KIND_NONE), mIsExchange(0) {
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

CIBLTab::~CIBLTab() {}

// Fills the list with the items of a category, from a row of the shop list or of the exchange lists.
void CIBLTab::buildTabEntries(u8 kind, u16 row, u8 pc) {
    ml::FixStr<32> str;
    count = 0;
    mCategory = kind;
    for (u16 i = 0; i < 12; i++) {
        entries[i].Set(CIBLTabEntry(0, 0, false, false));
    }
    BdatHeader* table;
    if (mIsExchange != 1) {
        // Shop path: the shoplist row names up to 12 items per tab kind.
        const char* prefixes[14] = {
            nullptr, nullptr, "wpn", nullptr, "head", "body", "arm", "waist", "legg", nullptr, nullptr, nullptr, nullptr, "arts",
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
                if (mCategory == ITEM_KIND_ARTS) {
                    if (BdatGetU8Direct(::cf::CfBdat::getItmArtsList(), "pc_type", BdatGetItemId(item)) != 0) {
                        entry->isReady = true;
                    }
                } else {
                    table = nullptr;
                    switch (mCategory) {
                    case ITEM_KIND_WEAPON: table = ::cf::CfBdat::getItmWpnList(); break;
                    case ITEM_KIND_HEAD: table = ::cf::CfBdat::getItmEquipList(); break;
                    case ITEM_KIND_BODY: table = ::cf::CfBdat::getItmEquipList(); break;
                    case ITEM_KIND_ARM: table = ::cf::CfBdat::getItmEquipList(); break;
                    case ITEM_KIND_WAIST: table = ::cf::CfBdat::getItmEquipList(); break;
                    case ITEM_KIND_LEGG: table = ::cf::CfBdat::getItmEquipList(); break;
                    }
                    if (mCategory == ITEM_KIND_WEAPON) {
                        str.format("equip_pc%d", pc);
                    } else {
                        str.format("pc%d", pc);
                    }
                    if (BdatGetU8Direct(table, str.mString, BdatGetItemId(item)) != 0) {
                        entry->isReady = true;
                    }
                    if (mCategory != ITEM_KIND_WEAPON) {
                        u8 armType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(item));
                        cf::CActorParamStatusTable* skills = &cf::CtrlObjectParamWork::getCharEntry(pc)->mStatusTable;
                        if (armType == ARM_TYPE_HEAVY) {
                            if (skills->TestBit(0x85) == 0) entry->isReady = false;
                        } else if (armType == ARM_TYPE_MEDIUM) {
                            if (skills->TestBit(0x84) == 0) entry->isReady = false;
                        }
                    }
                }
            }
        }
    } else {
        // The row of the exchange list depends on the affinity with the trader and names up to two items of each kind.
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
            {nullptr, nullptr}, {nullptr, nullptr}, {"wpn1", nullptr}, {"kessyou1", "kessyou2"}, {"head1", nullptr},
            {"body1", nullptr}, {"arm1", nullptr}, {"waist1", nullptr}, {"legg1", nullptr}, {nullptr, nullptr},
            {"collect1", "collect2"}, {"materia1", "materia2"}, {nullptr, nullptr}, {nullptr, nullptr},
        };
        CItemBlock::getMoney();
        for (int j = 0; j < 2; j++) {
            if (columns[mCategory][j] == nullptr) return;
            u16 item = BdatGetU16Direct(fp, columns[mCategory][j], listRow);
            if (item == 0) return;
            CIBLTabEntry* entry = &entries[count++];
            entry->itemId = item;
            LookupItemTypeTable(item);
            BdatGetItemType(item);
            BdatGetItemId(item);
            entry->price = calcCountKey(item);
            if (pc != 0) {
                if (mCategory == ITEM_KIND_GEM) {
                    entry->isReady = true;
                } else if (mCategory <= ITEM_KIND_LEGG) {
                    table = nullptr;
                    switch (mCategory) {
                    case ITEM_KIND_WEAPON: table = ::cf::CfBdat::getItmWpnList(); break;
                    case ITEM_KIND_HEAD: table = ::cf::CfBdat::getItmEquipList(); break;
                    case ITEM_KIND_BODY: table = ::cf::CfBdat::getItmEquipList(); break;
                    case ITEM_KIND_ARM: table = ::cf::CfBdat::getItmEquipList(); break;
                    case ITEM_KIND_WAIST: table = ::cf::CfBdat::getItmEquipList(); break;
                    case ITEM_KIND_LEGG: table = ::cf::CfBdat::getItmEquipList(); break;
                    }
                    if (mCategory == ITEM_KIND_WEAPON) {
                        str.format("equip_pc%d", pc);
                    } else {
                        str.format("pc%d", pc);
                    }
                    if (BdatGetU8Direct(table, str.mString, BdatGetItemId(item)) != 0) {
                        entry->isReady = true;
                    }
                    if (mCategory != ITEM_KIND_WEAPON) {
                        u8 armType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(item));
                        cf::CActorParamStatusTable* skills = &cf::CtrlObjectParamWork::getCharEntry(pc)->mStatusTable;
                        if (armType == ARM_TYPE_HEAVY) {
                            if (skills->TestBit(0x85) == 0) entry->isReady = false;
                        } else if (armType == ARM_TYPE_MEDIUM) {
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

bool CIBLTab::getTabEntryLock(unsigned int index) const {
    if (index < count) {
        return entries[index].locked;
    }
    return false;
}

u32 CIBLTab::getTabEntryValue(unsigned int index) const {
    if (index < count) {
        return entries[index].price;
    }
    return 0;
}

// How many of the item can be bought: limited by the money, by the empty places in the bag and by 99.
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
        if (tab->mCategory != ITEM_KIND_ARTS) {
            int v = CItemBlock::countEmpty(tab->mCategory);
            if (v < result) result = v;
        } else {
            int v = 0x63 - CItemBlock::getFamilyCount(itemId);
            if (v < result) result = v;
        }
    }
    return (u8)result;
}

u16 CIBLTab::getTabEntryItem(unsigned int index) const {
    if (index < count) {
        return entries[index].itemId;
    }
    return 0;
}

char* CIBLTab::formatTabEntryName(unsigned int index) {
    if (index < count) {
        mEntryName.format("%s", BuildItemNameStr(entries[index].itemId));
        return mEntryName.mString;
    }
    return nullptr;
}

// The comment of the entry; $1 and $2 in it are replaced by names or values.
char* CIBLTab::formatDisplayName(u16 index) {
    if (index < count) {
        u16 itemId = entries[index].itemId;
        if (itemId == 0) return nullptr;
        if (mCategory == ITEM_KIND_GEM) {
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
            while (*p != '\0') {
                if (*p == '$') {
                    char part[32];
                    memset(part, 0, sizeof(part));
                    switch (*++p) {
                    case '1':
                        p++;
                        // Retail passes the string object itself, not c_str(). Undefined, but the object starts with the text.
                        switch (valueType) {
                        case CItemBoxNameRecord::VALUE_NUMBER:
                            sprintf(part, "<col=red>%s<col=def2>", value);
                            break;
                        case CItemBoxNameRecord::VALUE_NUMBER_2:
                            sprintf(part, "<col=red>%s<col=def2>", value);
                            break;
                        case CItemBoxNameRecord::VALUE_PERCENT:
                            if (spacedPercent) {
                                sprintf(part, "<col=red>%s %%<col=def2>", value);
                            } else {
                                sprintf(part, "<col=red>%s%%<col=def2>", value);
                            }
                            break;
                        case CItemBoxNameRecord::VALUE_PERCENT_2:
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
                    char rest[128];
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
            if ((mCategory >= ITEM_KIND_HEAD && mCategory <= ITEM_KIND_CRYSTAL) || mCategory == ITEM_KIND_WEAPON) {
                messages = gItemBoxLineMnuItemMesATable;
            }
            u16 comment = BdatGetU16Direct(::cf::CfBdat::getItmItemList(), "comment", itemId);
            mEntryComment.format("%s", BdatGetPtrDirect(messages, "comment", comment));
        }
        return mEntryComment.mString;
    }
    return nullptr;
}

void CIBLTab::allocEntryStock(u32 index, u32 count) {
    CIBLTab* tab = this;
    if (index >= tab->count) return;
    CIBLTabEntry* entry = &tab->entries[index];
    LookupItemTypeTable(entry->itemId);
    BdatGetItemType(entry->itemId);
    BdatGetItemId(entry->itemId);
    if (tab->mCategory != ITEM_KIND_ARTS) {
        for (u8 i = 0; i < count; i++) {
            CItemBlock::addItem(entry->itemId, 1);
        }
    } else {
        CItemBlock::addItem(entry->itemId, count);
    }
    CItemBlock::setMoney(CItemBlock::getMoney() - entry->price * count);
}

bool CIBLTab::getTabEntryReady(unsigned int index) const {
    if (index < count) {
        return entries[index].isReady;
    }
    return true;
}

// 0xFD (-3 in FormatName) when the equipment has slots and one of them holds a crystal, 0xFE (-2) when all are
// empty, 0 without slots.
int CIBLTab::probeNameSlot(u32 index) {
    if (index < count) {
        u16 itemId = entries[index].itemId;
        if (itemId != 0) {
            u16 v = BdatGetItemId(itemId);
            switch (mCategory) {
            case ITEM_KIND_WEAPON:
            case ITEM_KIND_HEAD:
            case ITEM_KIND_BODY:
            case ITEM_KIND_ARM:
            case ITEM_KIND_WAIST:
            case ITEM_KIND_LEGG: {
                BdatHeader* obj;
                if ((u32)mCategory == ITEM_KIND_WEAPON) {
                    obj = ::cf::CfBdat::getItmWpnList();
                } else {
                    obj = ::cf::CfBdat::getItmEquipList();
                }
                u8 n = BdatGetU8Direct(obj, "jwl_slot", v);
                if (n != 0) {
                    for (u8 i = 0; i < n; i++) {
                        char buf[0x20];
                        sprintf(buf, "jwl_skill%d", (u8)i + 1);
                        if ((u16)BdatGetU16Direct(obj, buf, (u16)v) != 0) return 0xfd;
                    }
                    return 0xfe;
                }
                break;
            }
            case ITEM_KIND_ARTS:
                return 0;
            default:
                break;
            }
        }
    }
    return 0;
}

// Price of an item. A crystal's depends on its rank, and each slot of a piece of equipment adds a fifth.
u32 CIBLTab::calcCountKey(u16 item) {
    BdatHeader* table = LookupItemTypeTable(item);
    u16 kind = BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    u32 price = 0;
    if (kind == ITEM_KIND_GEM) {
        u8 rank = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", item);
        u32 money = BdatGetU16Direct(table, "money", id);
        float rates[7] = {0.0f, 1.0f, 1.2f, 1.5f, 1.8f, 2.0f, 2.5f};
        float rate = rates[rank];
        price = money * rate;
    } else if (kind != ITEM_KIND_CRYSTAL) {
        if (ITEM_KIND_WEAPON <= kind && kind <= ITEM_KIND_LEGG) {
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

void CIBLTabCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs07.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs07_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs07_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

CItemBoxLine::CItemBoxLine(u16 pageId, u8 mode)
    : mArcFile(nullptr), mIconFile(nullptr), mItemBdatFile(nullptr), mMesBdatFile(nullptr), mMesBdat(nullptr), mArcResAcc(nullptr), mIconArcResAcc(nullptr),
      mpLayout(nullptr), mAnimIn(nullptr), mAnimInfoIn(nullptr), mOpen(0), mState(ITEM_LINE_STATE_CLOSED), mTagProcessor(nullptr), mReady(false),
      mIdle(true), mTabCount(0), mTabIndex(0), mSelectCur(nullptr), mRowCur(nullptr), mTabCur(nullptr), mPartyCur(nullptr),
      mInfo2(0, 0), mNumSel(1), mScrollBar(0), mSysWin(0), mCursorRow(0), mTopRow(0), mMode(mode),
      mBuyCount(1), mPageId(pageId), mItemChosen(false), mPartyIndex(0), mInSlotSelect(false), mSlotRow(0),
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
    gItemBoxLineMnuSkillTable = gItemBoxLineMnuItemMesBTable = gItemBoxLineMnuItemMesATable = nullptr;
}

CItemBoxLine::~CItemBoxLine() {}

// Loads the two archives, the two text files and the files of the windows.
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

// Steps the state of the list.
void CItemBoxLine::UpdateStates() {
    if (mOpen == 0) return;
    switch (mState) {
    case ITEM_LINE_STATE_OPENING: StepOpening(); break;
    case ITEM_LINE_STATE_OPENING_INFO: StepOpeningInfo(); break;
    case ITEM_LINE_STATE_CLOSING_INFO: StepClosingInfo(); break;
    case ITEM_LINE_STATE_CLOSING: StepClosing(); break;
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
    if (!mPartyCur.BothSubPanesOn() && !mNumSel.IsOpen()) noBusy = 1;
    if (noBusy != 0) {
        if (!mSysWin.isOpened()) {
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
    if (mSysWin.isOpened() && mState < ITEM_LINE_STATE_CONFIRM_OPENING) syswinArmed = 1;
    if (noBusy != 0 && syswinArmed == 0) {
        mSelectCur.DrawLayout(drawInfo);
    }
}

// Unloads everything.
void CItemBoxLine::UnloadFiles() {
    CBdat::clearEntry(2);
    CBdat::clearEntry(5);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    closeFileHandle(&mItemBdatFile);
    closeFileHandle(&mMesBdatFile);
    mOpen = 0;
    if (mMesBdat != nullptr) {
        mtl::MemManager::deallocate(mMesBdat);
        mMesBdat = nullptr;
    }
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mIconArcResAcc);
    if (mTagProcessor != nullptr) {
        delete mTagProcessor;
        mTagProcessor = nullptr;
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

bool CItemBoxLine::IsReady() {
    if (mInfo2.GetState() == 0) return false;
    if (!mNumSel.IsLoaded()) return false;
    if (!mScrollBar.isVisible()) return false;
    if (mSysWin.isReady()) return mReady;
    return false;
}

bool CItemBoxLine::IsIdle() { return mIdle; }

bool CItemBoxLine::IsBusy() {
    if (mSysWin.isOpened()) {
        return true;
    }
    if (mNumSel.IsOpen()) {
        return true;
    }
    return mInSlotSelect;
}

void CItemBoxLine::OpenLine() {
    if (mState != ITEM_LINE_STATE_CLOSED) return;
    mState = ITEM_LINE_STATE_OPENING;
    mOpen = 1;
    mIdle = false;
    mItemChosen = false;
    mInfo2.Open();
    bool ready;
    u8 idx;
    CIBLTab* tabs = &mTab;
    idx = (u8)(mCursorRow + mTopRow);
    ready = tabs->getTabEntryReady(idx);
    mInfo2.SetItem(tabs->getTabEntryItem(idx), nullptr, mPartyIndex, ready);
    mInfo2.SetNamedText(0, tabs->formatTabEntryName(idx));
    u16 item = tabs->getTabEntryItem(idx);
    SetInfo2Item(item);
    mScrollBar.InitRootPane(&nw4r::math::VEC3(276.0f, 53.0f, 0.0f));
    mScrollBar.UpdateThumb(7, tabs->count);
    mScrollBar.requestScrollIn();
}

// Closes the list, the information window first.
void CItemBoxLine::LeaveState3() {
    if (mState != ITEM_LINE_STATE_OPEN) return;
    mState = ITEM_LINE_STATE_CLOSING_INFO;
    mIdle = false;
    mPartyCur.SetVisible(0);
    mSelectCur.SetVisible(0);
    mTabCur.SetVisible(0);
    mInfo2.Close();
    mScrollBar.requestScrollOut();
    if (!mItemChosen) playUISound(6);
}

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
        s8 j = mTabIndex + 1;
        if (j >= mTabCount) j = 0;
        for (u8 i = 0; i < mTabCount; i++) {
            if (mTabFilled[j] != 0) {
                mTabIndex = j;
                break;
            }
            j++;
            if (j >= mTabCount) j = 0;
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
        // Skips the tabs without items.
        s8 j = mTabIndex - 1;
        if (j < 0) j = mTabCount - 1;
        for (u8 i = 0; i < mTabCount; i++) {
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

// Up: moves the cursor of the yes/no window or of the crystal slots, counts one up in the number window, or goes
// one row back in the list. Above the first row the cursor goes to the tabs.
void CItemBoxLine::CursorPageBack() {
    if (mSysWin.isOpened()) {
        if (mState >= ITEM_LINE_STATE_CONFIRM_OPENING) {
            if (mSysWin.isIdle()) {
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
    if (mInSlotSelect) {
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
    } else if (mNumSel.IsOpen()) {
        if (!mNumSel.IsIdle()) return;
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

// Down: the opposite of CursorPageBack.
void CItemBoxLine::CursorPageDown() {
    if (mSysWin.isOpened()) {
        if (mState >= ITEM_LINE_STATE_CONFIRM_OPENING) {
            if (mSysWin.isIdle()) {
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
    if (mInSlotSelect) {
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
    } else if (mNumSel.IsOpen()) {
        if (!mNumSel.IsIdle()) return;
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

// Left: moves in the crystal slots, takes ten off the number, goes a page back or to the previous tab.
void CItemBoxLine::CursorPageUp() {
    if (mSysWin.isOpened()) return;
    if (mInSlotSelect) {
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
    if (mNumSel.IsOpen()) {
        if (!mNumSel.IsIdle()) return;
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

// Right: the opposite of CursorPageUp.
void CItemBoxLine::CursorPageDownRow() {
    if (mSysWin.isOpened()) return;
    if (mInSlotSelect) {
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
    if (mNumSel.IsOpen()) {
        if (!mNumSel.IsIdle()) return;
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

// Back button: closes the message or the number window, or leaves the crystal slots.
void CItemBoxLine::ConfirmOverlayOrHint() {
    if (mSysWin.isOpened()) {
        if (mSysWin.isIdle()) {
            mSysWin.close();
            if (mState >= ITEM_LINE_STATE_CONFIRM_OPENING) {
                mState = ITEM_LINE_STATE_CONFIRM_CLOSING;
                mSysWinChoice = 1;
                RefreshLineRows();
            }
        }
    } else {
        if (mInSlotSelect) {
            mInSlotSelect = false;
            if (mCursorRow == -1) {
                mTabCur.SetVisible(1);
            } else {
                mSelectCur.SetVisible(1);
            }
            mRowCur.SetVisible(0);
            playUISound(6);
        } else {
            if (!mNumSel.IsOpen()) return;
            if (!mNumSel.IsIdle()) return;
            mNumSel.Close();
            mState = ITEM_LINE_STATE_NUM_SELECT_CLOSING;
            playUISound(6);
        }
    }
}

// Confirm button: answers the message, buys the chosen number, or opens the number window for the item under the
// cursor.
void CItemBoxLine::ResolveEntry() {
    if (mSysWin.isOpened()) {
        if (mSysWin.isIdle()) {
            mSysWin.close();
            if (mState < ITEM_LINE_STATE_CONFIRM_OPENING) return;
            mState = ITEM_LINE_STATE_CONFIRM_CLOSING;
            RefreshLineRows();
        }
        return;
    }
    if (mCursorRow == -1) return;
    if (mInSlotSelect) return;
    if (mMode == ITEM_LINE_SHOP) {
        if (mNumSel.IsOpen()) {
            // Num-select confirm: stock the confirmed count and rebuild the tab.
            if (!mNumSel.IsIdle()) return;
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
            char* text = nullptr;
            u16 item = tabs->getTabEntryItem(key);
            u16 kind = BdatGetItemType(item);
            BdatGetItemId(item);
            switch (kind) {
            case ITEM_KIND_WEAPON: case ITEM_KIND_GEM: case ITEM_KIND_HEAD: case ITEM_KIND_BODY: case ITEM_KIND_ARM: case ITEM_KIND_WAIST: case ITEM_KIND_LEGG: case ITEM_KIND_CRYSTAL:
                text = BdatTouchStringCell("MNU_shop", "name", 0x11);
                break;
            case ITEM_KIND_COLLECT: case ITEM_KIND_MATERIAL: case ITEM_KIND_VALUABLE: case ITEM_KIND_ARTS:
                text = (int)CItemBlock::getFamilyCount(item) >= 1
                           ? BdatTouchStringCell("MNU_sysmes", "name", 3)
                           : BdatTouchStringCell("MNU_shop", "name", 0x11);
                break;
            }
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mSysWin.setKindContent(text, nullptr);
            mSysWin.applyKind(1);
            mSysWin.open();
            playUISound(5);
            return;
        }
        u16 item;
        if (mTabCategories[mTabIndex] == ITEM_KIND_ARTS
            && (item = tabs->getTabEntryItem(key), ProbeAvailability(item))) {
            // Armed page: ask for confirmation in the two-value syswin.
            char* shopText = BdatTouchStringCell("MNU_shop", "name", 24);
            char* partyLow = BdatTouchStringCell("MNU_party", "name", 13);
            char* partyHigh = BdatTouchStringCell("MNU_party", "name", 14);
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
            mSysWin.setKindContent(shopText, nullptr);
            mSysWin.setTwoTextValues(partyLow, partyHigh);
            mSysWin.applyKind(0);
            mSysWin.open();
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
        char* text = nullptr;
        int full = 0;
        u16 item = mTab.getTabEntryItem((u8)(mCursorRow + mTopRow));
        u16 kind = BdatGetItemType(item);
        BdatGetItemId(item);
        switch (kind) {
        case ITEM_KIND_WEAPON: case ITEM_KIND_GEM: case ITEM_KIND_HEAD: case ITEM_KIND_BODY: case ITEM_KIND_ARM: case ITEM_KIND_WAIST: case ITEM_KIND_LEGG: case ITEM_KIND_CRYSTAL:
            if (CItemBlock::countEmpty(kind) != 0) {
                full = 1;
            } else {
                text = BdatTouchStringCell("MNU_shop", "name", 0x11);
            }
            break;
        case ITEM_KIND_COLLECT: case ITEM_KIND_MATERIAL: case ITEM_KIND_VALUABLE: case ITEM_KIND_ARTS: {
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
            mSysWin.setKindContent(text, nullptr);
            mSysWin.applyKind(1);
            mSysWin.open();
            playUISound(5);
        } else {
            mItemChosen = true;
            playUISound(3);
        }
    }
}

bool CItemBoxLine::IsItemChosen() { return mItemChosen; }

u16 CItemBoxLine::TouchTabEntryItem() {
    return mTab.getTabEntryItem((unsigned char)(mCursorRow + mTopRow));
}

void CItemBoxLine::ShowPartyCursor(bool show) { mPartyCur.ShowTwoSubPanes(show); }

// The previous party member.
void CItemBoxLine::Info2SelectPrev() {
    u8 b = getPartyCount();
    mPartyIndex--;
    if (mPartyIndex < 0) {
        mPartyIndex = b - 1;
    }
    nw4r::math::VEC3 cursorPos = mInfo2.GetSlotPos(mPartyIndex);
    mPartyCur.setRootPaneTranslate(&cursorPos);
    RefreshLineState();
    playUISound(0xa);
}

// The next party member.
void CItemBoxLine::Info2SelectNext() {
    u8 maxPos = getPartyCount();
    mPartyIndex++;
    if (mPartyIndex >= maxPos) {
        mPartyIndex = 0;
    }
    nw4r::math::VEC3 cursorPos = mInfo2.GetSlotPos(mPartyIndex);
    mPartyCur.setRootPaneTranslate(&cursorPos);
    RefreshLineState();
    playUISound(0xa);
}

// Puts the cursor on the crystal slots of the item; on a slot, shows the text about its crystal.
void CItemBoxLine::ShowDetailWin() {
    u8 sel;
    CItemBoxPage* page2;
    if (mNumSel.IsOpen()) return;
    if (mInSlotSelect) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isIdle()) {
                mSysWin.close();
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
            mSysWin.setKindContent(text, nullptr);
            mSysWin.applyKind(1);
            mSysWin.open();
        }
        return;
    }
    if (mSysWin.isOpened()) return;
    page2 = &mInfo2.mPage;
    if (page2->SelectFirstSlot()) {
        sel = page2->mSelSlot;
        // Row = slot / 4, column = slot % 4.
        f32 row = 0.25f * sel;
        mInSlotSelect = true;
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

// Moves the cursor from the list to the tabs.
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

// Number of the button help.
u8 CItemBoxLine::ResolveFocusId() {
    if (mState >= ITEM_LINE_STATE_NUM_SELECT_OPENING) return 0;
    if (mNumSel.IsOpen()) return 0;
    if (mSysWin.isOpened()) return 0;
    if (mPartyCur.BothSubPanesOn()) return 0xa;
    bool flag = getPartyCount() > 1;
    if (mInSlotSelect) return 0xb;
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

// Fills the seven rows. An item that costs more than the party has is shown in red.
static inline GXColorS10 getTabTevColor(nw4r::lyt::Layout* lyt, const char* name, int idx) {
    return PaneMatGetS16QuadByName(lyt, name, idx);
}

void CItemBoxLine::StepOpening() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimInfoIn, true);
        mState = ITEM_LINE_STATE_OPENING_INFO;
    }
}

// Opened: input starts.
void CItemBoxLine::StepOpeningInfo() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) == 0) return;
    mState = ITEM_LINE_STATE_OPEN;
    mIdle = true;
    RefreshPageList();
    mSelectCur.SetVisible(1);
    mPartyCur.SetVisible(1);
    nw4r::math::VEC3 cursorPos = mInfo2.GetSlotPos(mPartyIndex);
    mPartyCur.setRootPaneTranslate(&cursorPos);
    RefreshLineRows();
}

// The information window has gone: now the list goes.
void CItemBoxLine::StepClosingInfo() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mState = ITEM_LINE_STATE_CLOSING;
    }
}

void CItemBoxLine::StepClosing() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = true;
        mState = ITEM_LINE_STATE_CLOSED;
        mSelectCur.SetVisible(0);
        mTabCur.SetVisible(0);
        mOpen = 0;
    }
}

void CItemBoxLine::PushSyswinCursor() {
    if (mSysWin.isIdle()) {
        mState = ITEM_LINE_STATE_CONFIRM;
        mSelectCur.SetVisible(1);
        mSelectCur.setRootPaneTranslate(&CSysWin::getPaneScreenPos(&mSysWin, mSysWinChoice));
    }
}

// The answer was yes: opens the number window.
void CItemBoxLine::CommitOverlayState() {
    if (!mSysWin.isIdle()) return;
    mState = ITEM_LINE_STATE_OPEN;
    if (mSysWinChoice != 0) return;
    u8 tabidx = (u8)(mCursorRow + mTopRow);
    mBuyCount = 1;
    CIBLTab* tabs = &mTab;
    mNumSel.SetItemName(tabs->formatTabEntryName(tabidx));
    mNumSel.SetCount(mBuyCount);
    mNumSel.SetTotal(mBuyCount * tabs->getTabEntryValue(tabidx));
    mNumSel.Open();
    mState = ITEM_LINE_STATE_NUM_SELECT_OPENING;
}

// Finds out which tabs have items, removes the others and shows the first one.
void CItemBoxLine::CompactTabList() {
    if (mpLayout == nullptr || mIconArcResAcc == nullptr || gItemBoxLineMnuItemMesATable == nullptr
        || gItemBoxLineMnuItemMesBTable == nullptr || gItemBoxLineMnuSkillTable == nullptr) {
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
        if (mTabCategories[n] == ITEM_KIND_NONE) break;
        mTabCount++;
    }
    for (u8 i = 0; i < mTabCount; i++) {
        tabs->buildTabEntries(mTabCategories[i], mPageId, 0);
        mTabFilled[i] = (tabs->count != 0);
    }
    RefreshLineState();
    RebuildTabList();
    mReady = true;
}

// Shows the icon of an item in a row.
void CItemBoxLine::DrawTabRowText(u32 itemId, u32 row) {
    TPLPalette* result;
    if (itemId != 0) {
        u32 v = BdatGetU16Direct(::cf::CfBdat::getItmItemList(), "icon_base", itemId);
        result = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            MakeTplNameSysFile(v), nullptr));
        if (result == nullptr) {
            result = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_dmy.tpl", nullptr));
        }
    } else {
        result = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl",
            nullptr));
    }
    if (result != nullptr) {
        char buf[0x20];
        sprintf(buf, "pic_btnbs%02d", row + 1);
        PaneSetTexPaletteByName(mpLayout, buf, result);
    }
}

void CItemBoxLine::DrawTabRowIcon(u32 itemId, u32 row) {
    TPLPalette* result;
    if (itemId != 0) {
        u32 v = BdatGetU16Direct(::cf::CfBdat::getItmItemList(), "icon", itemId);
        result = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            MakeTplNameSysFile(v), nullptr));
        if (result == nullptr) {
            result = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_dmy.tpl", nullptr));
        }
    } else {
        result = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl",
            nullptr));
    }
    if (result != nullptr) {
        char buf[0x20];
        sprintf(buf, "pic_icon%02d", row + 1);
        PaneSetTexPaletteByName(mpLayout, buf, result);
    }
}

// Shows the rank of a crystal or a collectable, or for equipment whether it has slots and crystals.
void CItemBoxLine::FormatName(u16 itemId, s8 count, u32 row) {
    char buf[0x20];
    sprintf(buf, "txt_num%02d", row + 1);
    ml::FixStr<32> str;
    str.clear();
    u8 sel = (u8)BdatGetItemType(itemId);
    if (sel == ITEM_KIND_GEM || sel == ITEM_KIND_CRYSTAL) {
        u8 v = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", itemId);
        char* name = BdatTouchStringCell("MNU_item", "name", 0x1e - (v - 1));
        str.format("%s", name);
        PaneMatSetTevColorsByName(mpLayout, buf, &itemBoxLine_pageLabelNeutralBlack, &itemBoxLine_pageLabelNeutralWhite);
    } else if (count > 0) {
        str.format("%d", count);
        PaneMatSetTevColorsByName(mpLayout, buf, &itemBoxLine_pageLabelNeutralBlack, &itemBoxLine_pageLabelNeutralWhite);
    } else if (count == 0) {
        const char* s = "";
        str = s;
    } else if (count == -2) {
        str = getGemSlotMarkText();
        PaneMatSetTevColorsByName(mpLayout, buf, &itemBoxLine_pageLabelSelectedBlack, &itemBoxLine_pageLabelSelectedWhite);
    } else if (count == -3) {
        str = getFixedGemMarkText();
        PaneMatSetTevColorsByName(mpLayout, buf, &itemBoxLine_pageValueSelectedBlack, &itemBoxLine_pageValueSelectedWhite);
    } else {
        const char* s = "";
        str = s;
    }
    LayoutSetTextBoxFmtValue(mpLayout, buf, str.mString, nullptr);
}

// Shows the icon of a category on a tab; the icon of an empty one is darkened.
void CItemBoxLine::BindSlotTexture(u8 kind, u32 index) {
    TPLPalette* tex;
    if (kind != 0) {
        char buf[0x20];
        switch (kind) {
        case ITEM_KIND_WEAPON:  sprintf(buf, "mf00_reg20_cat00.tpl"); break;
        case ITEM_KIND_GEM:  sprintf(buf, "mf00_reg20_cat07.tpl"); break;
        case ITEM_KIND_HEAD:  sprintf(buf, "mf00_reg20_cat01.tpl"); break;
        case ITEM_KIND_BODY:  sprintf(buf, "mf00_reg20_cat02.tpl"); break;
        case ITEM_KIND_ARM:  sprintf(buf, "mf00_reg20_cat03.tpl"); break;
        case ITEM_KIND_WAIST:  sprintf(buf, "mf00_reg20_cat04.tpl"); break;
        case ITEM_KIND_LEGG:  sprintf(buf, "mf00_reg20_cat05.tpl"); break;
        case ITEM_KIND_CRYSTAL:  sprintf(buf, "mf00_reg20_cat06.tpl"); break;
        case ITEM_KIND_COLLECT:  sprintf(buf, "mf00_reg20_cat09.tpl"); break;
        case ITEM_KIND_MATERIAL: sprintf(buf, "mf00_reg20_cat10.tpl"); break;
        case ITEM_KIND_VALUABLE: sprintf(buf, "mf00_reg20_cat11.tpl"); break;
        case ITEM_KIND_ARTS: sprintf(buf, "mf00_reg20_cat08.tpl"); break;
        }
        tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, buf, nullptr));
        if (tex == nullptr) {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl",
                nullptr));
        }
    } else {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
    }
    if (tex != nullptr) {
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
            if (pane != nullptr) {
                pane->GetMaterial()->SetTevColor(0, col);
            }
        }
    }
}

void CItemBoxLine::SetPaneVisible(u32 index, bool visible) {
    char buf[0x20];
    sprintf(buf, "pic_off%02d", index + 1);
    nw4r::lyt::Pane* root = mpLayout->GetRootPane();
    nw4r::lyt::Pane* pane = root->FindPaneByName(buf, true);
    pane->SetVisible(!visible);
}

// Shows the tabs; the selected one is lit.
void CItemBoxLine::RebuildTabList() {
    for (u8 i = 0; i < 7; i++) {
        char nameA[0x20];
        sprintf(nameA, "pic_tbbcon%02d", (u8)i + 1);
        char nameB[0x20];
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
                "mf02_box00_tabemp.tpl", nullptr));
            if (tex != nullptr) {
                PaneSetTexPaletteByName(mpLayout, nameB, tex);
            }
        }
        BindSlotTexture(entry, i);
    }
}

// Reads the entries of the current tab and shows them.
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
    CColorS10 normalNameBlack(0xff, 0xff, 0xfa, 0);
    CColorS10 normalNameWhite(0xff, 0xff, 0xfa, 0);
    CColorS10 normalValueBlack(0x48, 0x3a, 0x21, 0);
    CColorS10 normalValueWhite(0xff, 0xff, 0xfa, 0);
    CColorS10 lockedNameBlack(0xb7, 0xe, 0xe, 0);
    CColorS10 lockedNameWhite(0xb7, 0xe, 0xe, 0);
    CColorS10 lockedValueBlack(0x28, 0x5, 0x5, 0);
    CColorS10 lockedValueWhite(0xf7, 0x8e, 0x8e, 0);
    CColorS10 nameBlack(0, 0, 0, 0);
    CColorS10 nameWhite(0, 0, 0, 0);
    CColorS10 valueBlack(0, 0, 0, 0);
    CColorS10 valueWhite(0, 0, 0, 0);
    for (u8 i = 0; i < 7; i++) {
        if (tabs->getTabEntryLock((u16)(mTopRow + i))) {
            nameBlack = lockedNameBlack;
            nameWhite = lockedNameWhite;
            valueBlack = lockedValueBlack;
            valueWhite = lockedValueWhite;
        } else {
            nameBlack = normalNameBlack;
            nameWhite = normalNameWhite;
            valueBlack = normalValueBlack;
            valueWhite = normalValueWhite;
        }
        u16 key = tabs->getTabEntryItem((u16)(mTopRow + i));
        DrawTabRowText(key, i);
        DrawTabRowIcon(key, i);
        SetPaneVisible(i, tabs->getTabEntryReady((u16)(mTopRow + i)));
        FormatName(key, tabs->probeNameSlot((u16)(mTopRow + i)), i);
        if (key == 0) {
            char paneName[0x20];
            sprintf(paneName, "txt_name%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, paneName, "", nullptr);
            sprintf(paneName, "txt_buyvalue%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, paneName, "", nullptr);
        } else {
            char paneName[0x20];
            sprintf(paneName, "txt_name%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, paneName,
                          tabs->formatTabEntryName((u16)(mTopRow + i)), nullptr);
            GXColorS10 oldNameBlack = getTabTevColor(mpLayout, paneName, 0);
            GXColorS10 oldNameWhite = getTabTevColor(mpLayout, paneName, 1);
            nameBlack.a = oldNameBlack.a;
            nameWhite.a = oldNameWhite.a;
            PaneMatSetTevColorsByName(mpLayout, paneName, &nameBlack, &nameWhite);
            char* name = BdatTouchStringCell("MNU_item", "name", 3);
            u32 count = tabs->getTabEntryValue((u16)(mTopRow + i));
            char priceText[0x20];
            sprintf(priceText, "%d%s", count, name);
            sprintf(paneName, "txt_buyvalue%02d", i + 1);
            LayoutSetTextBoxText(mpLayout, paneName, priceText, nullptr);
            GXColorS10 oldValueBlack = getTabTevColor(mpLayout, paneName, 0);
            GXColorS10 oldValueWhite = getTabTevColor(mpLayout, paneName, 1);
            valueBlack.a = oldValueBlack.a;
            valueWhite.a = oldValueWhite.a;
            PaneMatSetTevColorsByName(mpLayout, paneName, &valueBlack, &valueWhite);
        }
    }
}

// Shows the comment and the information window for the item under the cursor.
void CItemBoxLine::RefreshPageList() {
    u8 idx = mCursorRow + mTopRow;
    CIBLTab* tabs = &mTab;
    LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", tabs->formatDisplayName(idx), mTagProcessor);
    if (mInfo2.GetState() != 0) {
        mInfo2.SetItem(tabs->getTabEntryItem(idx), nullptr, mPartyIndex, tabs->getTabEntryReady(idx));
        mInfo2.SetNamedText(0, tabs->formatTabEntryName(idx));
        u16 item = tabs->getTabEntryItem(idx);
        SetInfo2Item(item);
        mInfo2.SetPage(mPage);
    }
}
// Lights the selected tab.
void CItemBoxLine::RefreshTabLabels(unsigned int) {
    for (u8 i = 0; i < 7; i++) {
        char nameA[0x20];
        sprintf(nameA, "pic_tbbcon%02d", (u8)i + 1);
        char nameB[0x20];
        sprintf(nameB, "pic_tbbcof%02d", (u8)i + 1);
        bool visA = false;
        bool visB = false;
        if (mTabCategories[i] != ITEM_KIND_NONE) {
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

// Puts the cursor on the selected row or tab.
void CItemBoxLine::RefreshLineRows() {
    if (mCursorRow == -1) {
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
        sprintf(name, "nulbtn%02d", mCursorRow + 1);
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

// Fills the information window by the kind of the item.
void CItemBoxLine::SetInfo2Item(u16 itemData) {
    ResetPageTables();
    setLayoutTextBoxNumber(mpLayout, "txt_havenum", CItemBlock::getFamilyCount(itemData));
    switch ((int)mTabCategories[mTabIndex]) {
    case ITEM_KIND_WEAPON:
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
    case ITEM_KIND_ARTS:
        mpLayout->GetRootPane()->FindPaneByName("nul_bcln01", true)->SetVisible(true);
        break;
    case ITEM_KIND_GEM:
        mpLayout->GetRootPane()->FindPaneByName("nul_bcln50", true)->SetVisible(true);
        break;
    case ITEM_KIND_COLLECT:
    case ITEM_KIND_MATERIAL:
        mpLayout->GetRootPane()->FindPaneByName("nul_bcln60", true)->SetVisible(true);
        break;
    }
    switch ((int)(BdatGetItemType(itemData) & 0xff)) {
    case ITEM_KIND_WEAPON:
        ShowSlotCounts(itemData);
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        ShowSlotCounters(itemData);
        break;
    case ITEM_KIND_GEM:
        FormatGemName(itemData);
        break;
    case ITEM_KIND_COLLECT:
        ShowPageTabs(itemData);
        break;
    case ITEM_KIND_ARTS:
        FormatKindDName(itemData);
        break;
    }
}

// Clears the slots and hides the texts of the information window.
void CItemBoxLine::ResetPageTables() {
    mPage.Clear();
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

// Values of a weapon.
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
        cf::CtrlObjectParamEntry* pc = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
        dmgLow = 1.4f * (dmgLow * (u16)pc->getTableLevel());
        dmgHi = 1.5f * (dmgHi * (u16)pc->getTableLevel());
        if (dmgLow >= 999) dmgLow = 999;
        if (dmgHi >= 999) dmgHi = 999;
    }

    for (u8 i = 1; i <= 10; i++) {
        char buf[0x20];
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
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", str.mString, nullptr);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", armPhy);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", armEth);
    char* prefix = BdatTouchStringCell("MNU_item", "name", 0x7f);
    char* suffix = BdatTouchStringCell("MNU_item", "name", 0x80);
    if (attLev != 0) {
        str.format("%s%d%s", prefix, attLev, suffix);
    } else {
        str.format("%d%s", attLev, suffix);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", str.mString, nullptr);
    prefix = BdatTouchStringCell("MNU_item", "name", 0x7f);
    suffix = BdatTouchStringCell("MNU_item", "name", 0x80);
    if (grdRate != 0) {
        str.format("%s%d%s", prefix, grdRate, suffix);
    } else {
        str.format("%d%s", grdRate, suffix);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", str.mString, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", nullptr);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &itemBoxLine_tabLabelNeutralBlack, &itemBoxLine_tabLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &itemBoxLine_tabLabelNeutralBlack, &itemBoxLine_tabLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &itemBoxLine_tabLabelNeutralBlack, &itemBoxLine_tabLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &itemBoxLine_tabLabelNeutralBlack, &itemBoxLine_tabLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &itemBoxLine_tabLabelNeutralBlack, &itemBoxLine_tabLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &itemBoxLine_tabLabelSelectedBlack, &itemBoxLine_tabLabelSelectedWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &itemBoxLine_tabLabelSelectedBlack, &itemBoxLine_tabLabelSelectedWhite);
    BuildPageData(itemData);
}

// Values of a piece of armour.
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
    case ARM_TYPE_HEAVY:
        name = BdatTouchStringCell("MNU_item", "name", 0x32);
        break;
    case ARM_TYPE_MEDIUM:
        name = BdatTouchStringCell("MNU_item", "name", 0x31);
        break;
    case ARM_TYPE_LIGHT:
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
        name = nullptr;
        break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", name, nullptr);

    // Name of the type of the armour.
    char* name2 = nullptr;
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
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", name2, nullptr);

    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &itemBoxLine_tabLabelSelectedBlack, &itemBoxLine_tabLabelSelectedWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &itemBoxLine_tabLabelNeutralBlack, &itemBoxLine_tabLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &itemBoxLine_tabLabelNeutralBlack, &itemBoxLine_tabLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &itemBoxLine_tabLabelSelectedBlack, &itemBoxLine_tabLabelSelectedWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &itemBoxLine_tabLabelSelectedBlack, &itemBoxLine_tabLabelSelectedWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &itemBoxLine_tabLabelNeutralBlack, &itemBoxLine_tabLabelNeutralWhite);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &itemBoxLine_tabLabelNeutralBlack, &itemBoxLine_tabLabelNeutralWhite);
    BuildPageData(itemData);
}

// Values of a crystal.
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
                             BdatTouchStringCell("MNU_item", "name", 30 - (rank - 1)), nullptr);
    u16 max = BdatGetU16Direct(::cf::CfBdat::getBtlSkillList(), "max", cat);
    char* stack = BdatTouchStringCell("MNU_shop", "name", 15);
    // Gems that cannot stack show no stack label.
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", max == 1 ? "" : stack, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para51",
                             BdatGetPtrDirect(::cf::CfBdat::getBtlSkillList(), "name", cat), nullptr);
    u8 attach = BdatGetU8Direct(::cf::CfBdat::getBtlSkillList(), "attach", cat);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para52", BdatTouchStringCell("MNU_item", "name", attach + 21), nullptr);
    nw4r::lyt::Pane* anchor =
        mpLayout->GetRootPane()->FindPaneByName("txt_para51", true);
    nw4r::lyt::Pane* ref =
        mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(anchor, ref, mpLayout->GetRootPane());
    mPage.SetItemId(8, cat);
    mPage.SetKind(8, ITEM_KIND_CRYSTAL);
    mPage.SetPos(8, pos);
}

// Values of a collectable.
void CItemBoxLine::ShowPageTabs(u16 itemData) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_60", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para60", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para61", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value60", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value61", true)->SetVisible(true);
    BdatHeader* owner = ::cf::CfBdat::getItmCollectList();
    BdatGetItemType(itemData);
    u16 cat = BdatGetItemId(itemData);
    u8 type = BdatGetU8Direct(owner, "type", cat);
    char* typeName = BdatTouchStringCell("MNU_collect", "name", type);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value60", typeName, nullptr);
    u8 mapId = BdatGetU8Direct(owner, "mapID", cat);
    char* mapName;
    if (0x1a == mapId) {        mapName = BdatTouchStringCell("MNU_collect", "name", 0x14);
    } else {
        mapName = BdatGetPtrDirect(::cf::CfBdat::getFldMapList(), "name", mapId);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value61", mapName, nullptr);
}

// Values of an arts book.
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
    u8 idx = (u8)tbl->getWeaponType();
    const cf::CtrlObjectParamArtsState* entry = &tbl->artsTable.rows[idx].arts[defName];
    char* str = BdatTouchStringCell("MNU_item", "name", 44);
    switch (vA) {
    case CItemBoxSelRec::BOOK_LEARN:
        if (entry->mLevel != 0) {
            str = BdatTouchStringCell("MNU_item", "name", 43);
        }
        break;
    case CItemBoxSelRec::BOOK_LEVEL_LIMIT:
        if ((entry->mFlags >> 7) & 1) {
            str = BdatTouchStringCell("MNU_item", "name", 43);
        }
        break;
    case CItemBoxSelRec::BOOK_LEVEL_LIMIT_HIGH:
        if ((entry->mFlags >> 6) & 1) {
            str = BdatTouchStringCell("MNU_item", "name", 43);
        }
        break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", str, nullptr);
}

// The crystals in the slots of the item.
void CItemBoxLine::BuildPageData(u16 itemData) {
    BdatHeader* table = LookupItemTypeTable(itemData);
    u16 kind = BdatGetItemId(itemData);
    int n = BdatGetU8Direct(table, "jwl_slot", kind);
    for (u8 i = 0; i < 3; i++) {
        ml::FixStr<32> buf;
        buf.clear();
        char nameBuf[0x20];
        sprintf(nameBuf, "pic_ethcol%02d", i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(nameBuf, true);
        u16 kindV = 0;
        u8 b = 0;
        u8 a = 0;
        if (i < n) {
            pane->SetVisible(true);
            TPLPalette* tex = nullptr;
            buf.format("jwl_skill%d", i + 1);
            u16 v = BdatGetU16Direct(table, buf.mString, kind);
            if (v != 0) {
                a = (u8)BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "percent", v);
                b = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", v);
                BdatHeader* skills = ::cf::CfBdat::getBtlSkillList();
                u8 sel = BdatGetU8Direct(skills, "atr_type", BdatGetItemId(v));
                switch (sel) {
                case cf::ELEMENT_NONE:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys00.tpl", nullptr));
                    break;
                case cf::ELEMENT_FIRE:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys01.tpl", nullptr));
                    break;
                case cf::ELEMENT_WATER:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys02.tpl", nullptr));
                    break;
                case cf::ELEMENT_ELECTRIC:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys03.tpl", nullptr));
                    break;
                case cf::ELEMENT_ICE:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys04.tpl", nullptr));
                    break;
                case cf::ELEMENT_WIND:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys05.tpl", nullptr));
                    break;
                case cf::ELEMENT_EARTH:
                    tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys06.tpl", nullptr));
                    break;
                }
                buf.format("%s", BuildItemNameStr(v));
                kindV = BdatGetItemId(v);
            } else {
                tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_reg30_crys00.tpl", nullptr));
                buf.format("%s",
                           BdatTouchStringCell("MNU_item", "name", 0x2a));
            }
            sprintf(nameBuf, "txt_eth%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, nameBuf, buf.mString, nullptr);
            if (tex != nullptr) {
                PaneSetTexPalette(pane, tex);
            }
        } else {
            sprintf(nameBuf, "txt_eth%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, nameBuf, "", nullptr);
            pane->SetVisible(false);
        }
        nw4r::lyt::Pane* find = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, find, mpLayout->GetRootPane());
        u8 idx = (u8)(i + 8);
        mPage.SetItemId(idx, kindV);
        mPage.SetKind(idx, ITEM_KIND_GEM);
        mPage.SetRank(idx, b);
        if (idx < 12) {
            mPage.mValues[idx] = a;
        }
        mPage.SetPos(idx, pos);
    }
}

// Whether the character already has what the arts book teaches.
int CItemBoxLine::ProbeAvailability(u16 key) {
    BdatHeader* table = ::cf::CfBdat::getItmArtsList();
    BdatGetItemType(key);
    u16 v = BdatGetItemId(key);
    u8 a = BdatGetU8Direct(table, "memory_type", v);
    u8 b = BdatGetU8Direct(table, "pc_type", v);
    u8 c = BdatGetU8Direct(table, "get_arts", v);
    u8 d = BdatGetU8ByTableKey("pc_arts", "idx", c);
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)b);
    u8 cat = (u8)lookup->getWeaponType();
    // Same typed art-row walk as CItemBoxInfo::BuildSelRec.
    cf::CtrlObjectParamArtsState* entry = &lookup->artsTable.rows[cat].arts[d];

    switch (a) {
    case CItemBoxSelRec::BOOK_LEARN:
        if (entry->mLevel != 0) return 1;
        break;
    case CItemBoxSelRec::BOOK_LEVEL_LIMIT:
        if ((entry->mFlags >> 7) & 1) return 1;
        break;
    case CItemBoxSelRec::BOOK_LEVEL_LIMIT_HIGH:
        if ((entry->mFlags >> 6) & 1) return 1;
        break;
    }
    return 0;
}

// The first archive builds the list, the second holds the icons; the two files hold the texts.
bool CItemBoxLine::OnFileEvent(CEventFile* evt) {
    if (mArcFile == evt->mFileHandle) {
        mMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x18000, "CItemBoxLine", 0);
        CLayoutRegionScope host(&mMemRegion);
        u8* data = mArcFile->getData();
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
        if (tagPane != nullptr) {
            tagPane->SetTagProcessor(mTagProcessor);
        }
        nw4r::lyt::Pane* namePane = mpLayout->GetRootPane()->
                                        FindPaneByName("pic_cat01", true);
        if (namePane != nullptr) {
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

        // Labels of the information window.
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para01",
                      BdatTouchStringCell("MNU_item", "name", 0xa), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para04",
                      BdatTouchStringCell("MNU_item", "name", 0xd), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para08",
                      BdatTouchStringCell("MNU_item", "name", 0x11), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para10",
                      BdatTouchStringCell("MNU_item", "name", 0x12), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para11",
                      BdatTouchStringCell("MNU_item", "name", 0xc), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para22",
                      BdatTouchStringCell("MNU_item", "name", 0x13), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para50",
                      BdatTouchStringCell("MNU_item", "name", 0x18), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para60",
                      BdatTouchStringCell("MNU_item", "name", 0x24), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para61",
                      BdatTouchStringCell("MNU_item", "name", 0x25), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para23",
                      BdatTouchStringCell("MNU_item", "name", 0x2f), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_have",
                      BdatTouchStringCell("MNU_collect", "name", 0x10), nullptr);

        // Clear three auxiliary labels.
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth01", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth02", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth03", "", nullptr);

        // Colours of the texts, taken from the layout.
        nw4r::lyt::Pane* labelPane = mpLayout->GetRootPane()->
                                       FindPaneByName("txt_para01", true);
        GXColorS10 labelBlack = PaneMatGetS16Quad(labelPane, 0);
        itemBoxLine_tabLabelNeutralBlack = labelBlack;
        GXColorS10 labelWhite = PaneMatGetS16Quad(labelPane, 1);
        itemBoxLine_tabLabelNeutralWhite = labelWhite;
        itemBoxLine_tabLabelSelectedBlack.a = itemBoxLine_tabLabelNeutralBlack.a;
        itemBoxLine_tabLabelSelectedWhite.a = itemBoxLine_tabLabelNeutralWhite.a;

        nw4r::lyt::Pane* valuePane = mpLayout->GetRootPane()->
                                       FindPaneByName("txt_value02", true);
        GXColorS10 valueBlack = PaneMatGetS16Quad(valuePane, 0);
        itemBoxLine_tabValueNeutralBlack = valueBlack;
        GXColorS10 valueWhite = PaneMatGetS16Quad(valuePane, 1);
        itemBoxLine_tabValueNeutralWhite = valueWhite;
        itemBoxLine_tabValueSelectedBlack.a = itemBoxLine_tabValueNeutralBlack.a;
        itemBoxLine_tabValueSelectedWhite.a = itemBoxLine_tabValueNeutralWhite.a;

        nw4r::lyt::Pane* pagePane = mpLayout->GetRootPane()->
                                       FindPaneByName("txt_num01", true);
        GXColorS10 pageBlack = PaneMatGetS16Quad(pagePane, 0);
        itemBoxLine_pageLabelNeutralBlack = pageBlack;
        GXColorS10 pageWhite = PaneMatGetS16Quad(pagePane, 1);
        itemBoxLine_pageLabelNeutralWhite = pageWhite;
        itemBoxLine_pageLabelSelectedBlack.a = itemBoxLine_pageLabelNeutralBlack.a;
        itemBoxLine_pageLabelSelectedWhite.a = itemBoxLine_pageLabelNeutralWhite.a;
        itemBoxLine_pageValueSelectedBlack.a = itemBoxLine_pageLabelNeutralBlack.a;
        itemBoxLine_pageValueSelectedWhite.a = itemBoxLine_pageLabelNeutralWhite.a;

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
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    if (mIconFile == evt->mFileHandle) {
        mIconMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x100, "CItemBoxLineTex", 0);
        CLayoutRegionScope host2(&mIconMemRegion);
        u8* iconData = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        nw4r::lyt::ArcResourceAccessor* acc2 =
            CLibLayout::createArcResourceAccessor();
        mIconArcResAcc = acc2;
        acc2->Attach(iconData, "arc");
        CompactTabList();
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }
    if (mItemBdatFile == evt->mFileHandle) {
        u8* itemData = mItemBdatFile->getData();
        BdatHeader* fpA = CBdat::getInstance()->getFP("MNU_item_mes_a");
        if (fpA == nullptr) {
            CBdat::setBdatEntry(2, itemData);
        }
        gItemBoxLineMnuItemMesATable = CBdat::getInstance()->getFP("MNU_item_mes_a");
        gItemBoxLineMnuItemMesBTable = CBdat::getInstance()->getFP("MNU_item_mes_b");
        CompactTabList();
        mItemBdatFile = nullptr;
        return true;
    }
    if (mMesBdatFile == evt->mFileHandle) {
        u8* mesData = mMesBdatFile->getData();
        mMesBdat = mesData;
        BdatHeader* fpB = CBdat::getInstance()->getFP("MNU_skill");
        if (fpB == nullptr) {
            CBdat::setBdatEntry(5, mMesBdat);
        }
        gItemBoxLineMnuSkillTable = CBdat::getFP("MNU_skill");
        CompactTabList();
        mMesBdatFile = nullptr;
        return true;
    }
    return false;
}

// Black and white of the texts. name-guess
CColorS10 itemBoxLine_tabLabelNeutralBlack(0);
CColorS10 itemBoxLine_tabLabelNeutralWhite(0);
CColorS10 itemBoxLine_tabLabelSelectedBlack(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxLine_tabLabelSelectedWhite(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxLine_tabValueNeutralBlack(0);
CColorS10 itemBoxLine_tabValueNeutralWhite(0);
CColorS10 itemBoxLine_tabValueSelectedBlack(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxLine_tabValueSelectedWhite(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxLine_pageLabelNeutralBlack(0);
CColorS10 itemBoxLine_pageLabelNeutralWhite(0);
CColorS10 itemBoxLine_pageLabelSelectedBlack(0x12, 0xa3, 0xe7, 0);
CColorS10 itemBoxLine_pageLabelSelectedWhite(0xff, 0xff, 0xff, 0);
CColorS10 itemBoxLine_pageValueSelectedBlack(0xb3, 0x9, 0xc0, 0);
CColorS10 itemBoxLine_pageValueSelectedWhite(0xff, 0xff, 0xff, 0);

// Message and skill tables of the menu BDAT files, set when the files load.
BdatHeader* gItemBoxLineMnuItemMesATable;
BdatHeader* gItemBoxLineMnuItemMesBTable;
BdatHeader* gItemBoxLineMnuSkillTable;
