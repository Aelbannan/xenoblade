#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CItemBoxLine.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/MenuUtil.hpp"
#include <types.h>
#include "kyoshin/cf/CfGameFlag.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/lyt/material.h>
#include <nw4r/ut/ut_TagProcessorBase.h>
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceSC.hpp"

#include "kyoshin/plugin/ocBdat.hpp"
#include <nw4r/ut/ut_PackedFont.h>

#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CUICfManager.hpp"

CIBLTab::CIBLTab() : count(0), mCategory(ITEM_KIND_NONE), mIsExchange(0) {
    for (u16 i = 0; i < 12; i++) {
        entries[i].Set(CIBLTabEntry(0, 0, false, false));
    }
}

CIBLTabEntry::CIBLTabEntry(u16 item, u32 cost, bool isTooExpensive, bool usable) {
    itemId = item;
    price = cost;
    tooExpensive = isTooExpensive;
    isUsable = usable;
}

void CIBLTabEntry::Set(const CIBLTabEntry& other) {
    itemId = other.itemId;
    price = other.price;
    tooExpensive = other.tooExpensive;
    isUsable = other.isUsable;
}

CIBLTab::~CIBLTab() {}

// Fills the list with the items of a kind, from a row of the shop list or of the exchange lists. pc is the character for
// which the entries are marked as usable, 0 for none.
void CIBLTab::buildEntries(u8 kind, u16 row, u8 pc) {
    ml::FixStr<32> columnName;
    count = 0;
    mCategory = kind;
    for (u16 i = 0; i < 12; i++) {
        entries[i].Set(CIBLTabEntry(0, 0, false, false));
    }
    BdatHeader* table;
    if (mIsExchange != 1) {
        // A row of the shop list names up to 12 items of each kind.
        const char* prefixes[14] = {
            nullptr, nullptr, "wpn", nullptr, "head", "body", "arm", "waist", "legg", nullptr, nullptr, nullptr, nullptr, "arts",
        };
        u32 money = CItemBlock::getMoney();
        for (u16 i = 1; i <= 12; i++) {
            columnName.format("%s%d", prefixes[mCategory], i);
            u16 item = BdatGetU16ByTableKey("shoplist", columnName.mString, row);
            if (item == 0) return;
            CIBLTabEntry* entry = &entries[count++];
            entry->itemId = item;
            LookupItemTypeTable(item);
            BdatGetItemType(item);
            BdatGetItemId(item);
            entry->price = calcPrice(item);
            if (entry->price > money) entry->tooExpensive = true;
            if (pc != 0) {
                if (mCategory == ITEM_KIND_ARTS) {
                    if (BdatGetU8Direct(::cf::CfBdat::getItmArtsList(), "pc_type", BdatGetItemId(item)) != 0) {
                        entry->isUsable = true;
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
                        columnName.format("equip_pc%d", pc);
                    } else {
                        columnName.format("pc%d", pc);
                    }
                    if (BdatGetU8Direct(table, columnName.mString, BdatGetItemId(item)) != 0) {
                        entry->isUsable = true;
                    }
                    if (mCategory != ITEM_KIND_WEAPON) {
                        u8 armType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(item));
                        cf::CActorParamSkillTable* skills = &cf::CtrlObjectParamWork::getCharEntry(pc)->mSkillTable;
                        if (armType == ARM_TYPE_HEAVY) {
                            if (skills->TestBit(cf::SKILL_WEARS_HEAVY_ARMOUR) == 0) entry->isUsable = false;
                        } else if (armType == ARM_TYPE_MEDIUM) {
                            if (skills->TestBit(cf::SKILL_WEARS_MEDIUM_ARMOUR) == 0) entry->isUsable = false;
                        }
                    }
                }
            }
        }
    } else {
        // The row of the exchange list depends on the affinity with the town and names up to two items of each kind.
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
        BdatHeader* exchangeList = CBdat::getInstance()->getFP(lists[map - 1]);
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
            u16 item = BdatGetU16Direct(exchangeList, columns[mCategory][j], listRow);
            if (item == 0) return;
            CIBLTabEntry* entry = &entries[count++];
            entry->itemId = item;
            LookupItemTypeTable(item);
            BdatGetItemType(item);
            BdatGetItemId(item);
            entry->price = calcPrice(item);
            if (pc != 0) {
                if (mCategory == ITEM_KIND_GEM) {
                    entry->isUsable = true;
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
                        columnName.format("equip_pc%d", pc);
                    } else {
                        columnName.format("pc%d", pc);
                    }
                    if (BdatGetU8Direct(table, columnName.mString, BdatGetItemId(item)) != 0) {
                        entry->isUsable = true;
                    }
                    if (mCategory != ITEM_KIND_WEAPON) {
                        u8 armType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(item));
                        cf::CActorParamSkillTable* skills = &cf::CtrlObjectParamWork::getCharEntry(pc)->mSkillTable;
                        if (armType == ARM_TYPE_HEAVY) {
                            if (skills->TestBit(cf::SKILL_WEARS_HEAVY_ARMOUR) == 0) entry->isUsable = false;
                        } else if (armType == ARM_TYPE_MEDIUM) {
                            if (skills->TestBit(cf::SKILL_WEARS_MEDIUM_ARMOUR) == 0) entry->isUsable = false;
                        }
                    }
                } else {
                    entry->isUsable = true;
                }
            }
        }
    }
}

bool CIBLTab::isTooExpensive(unsigned int index) const {
    if (index < count) {
        return entries[index].tooExpensive;
    }
    return false;
}

u32 CIBLTab::getEntryPrice(unsigned int index) const {
    if (index < count) {
        return entries[index].price;
    }
    return 0;
}

// How many of the item can be bought: limited by the money, by the empty places in the bag and by 99.
u8 CIBLTab::getMaxCount(u32 index) {
    CIBLTab* tab = this;
    int result = 0x63;
    if (index < tab->count) {
        CIBLTabEntry* entry = &tab->entries[index];
        u16 itemId = entry->itemId;
        u32 money = CItemBlock::getMoney();
        for (u8 i = 1; i < 100; i++) {
            u32 cost = entry->price * i;
            if (money < cost) {
                u32 missing = cost - money;
                float missingCount = (float)(s32)missing / (float)entry->price;
                int tooMany = (int)missingCount;
                missingCount -= (float)tooMany;
                if (0.0f != missingCount) tooMany++;
                result = (u8)i - tooMany;
                break;
            }
        }
        if (tab->mCategory != ITEM_KIND_ARTS) {
            int room = CItemBlock::countEmpty(tab->mCategory);
            if (room < result) result = room;
        } else {
            int room = 0x63 - CItemBlock::countItem(itemId);
            if (room < result) result = room;
        }
    }
    return (u8)result;
}

u16 CIBLTab::getEntryItem(unsigned int index) const {
    if (index < count) {
        return entries[index].itemId;
    }
    return 0;
}

char* CIBLTab::formatEntryName(unsigned int index) {
    if (index < count) {
        mEntryName.format("%s", BuildItemNameStr(entries[index].itemId));
        return mEntryName.mString;
    }
    return nullptr;
}

// The comment of the entry; $1 and $2 in it are replaced by names or values.
char* CIBLTab::formatEntryComment(u16 index) {
    if (index < count) {
        u16 itemId = entries[index].itemId;
        if (itemId == 0) return nullptr;
        if (mCategory == ITEM_KIND_GEM) {
            BdatHeader* skills = ::cf::CfBdat::getBtlSkillList();
            BdatGetItemType(itemId);
            u16 skill = BdatGetItemId(itemId);
            u8 rank = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", itemId);
            ml::FixStr<32> value(true);
            value.format("%s", BdatGetStrByTableKey("MNU_shop", "name", 15));
            u8 valueType = BdatGetU8Direct(skills, "rvs_type", skill);
            mEntryComment.format("%s", BdatGetStrDirect(skills, "rvs_caption", skill));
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
                        case CItemBoxGemRec::VALUE_NUMBER:
                            sprintf(part, "<col=red>%s<col=def2>", value);
                            break;
                        case CItemBoxGemRec::VALUE_NUMBER_2:
                            sprintf(part, "<col=red>%s<col=def2>", value);
                            break;
                        case CItemBoxGemRec::VALUE_PERCENT:
                            if (spacedPercent) {
                                sprintf(part, "<col=red>%s %%<col=def2>", value);
                            } else {
                                sprintf(part, "<col=red>%s%%<col=def2>", value);
                            }
                            break;
                        case CItemBoxGemRec::VALUE_PERCENT_2:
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
            mEntryComment.format("%s", BdatGetStrDirect(messages, "comment", comment));
        }
        return mEntryComment.mString;
    }
    return nullptr;
}

// Puts the items into the box and pays for them.
void CIBLTab::buyEntry(u32 index, u32 count) {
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

bool CIBLTab::isEntryUsable(unsigned int index) const {
    if (index < count) {
        return entries[index].isUsable;
    }
    return true;
}

// What the row shows for equipment: 0xFD (-3 in SetRowText) when one of its gems is fixed, 0xFE (-2) when it has gem
// slots, 0 without slots.
int CIBLTab::getEntryMark(u32 index) {
    if (index < count) {
        u16 itemId = entries[index].itemId;
        if (itemId != 0) {
            u16 id = BdatGetItemId(itemId);
            switch (mCategory) {
            case ITEM_KIND_WEAPON:
            case ITEM_KIND_HEAD:
            case ITEM_KIND_BODY:
            case ITEM_KIND_ARM:
            case ITEM_KIND_WAIST:
            case ITEM_KIND_LEGG: {
                BdatHeader* table;
                if ((u32)mCategory == ITEM_KIND_WEAPON) {
                    table = ::cf::CfBdat::getItmWpnList();
                } else {
                    table = ::cf::CfBdat::getItmEquipList();
                }
                u8 slotNum = BdatGetU8Direct(table, "jwl_slot", id);
                if (slotNum != 0) {
                    for (u8 i = 0; i < slotNum; i++) {
                        char columnName[0x20];
                        sprintf(columnName, "jwl_skill%d", (u8)i + 1);
                        if ((u16)BdatGetU16Direct(table, columnName, (u16)id) != 0) return 0xfd;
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

// Price of an item. A gem's depends on its rank, and each slot of a piece of equipment adds a fifth.
u32 CIBLTab::calcPrice(u16 item) {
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
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs07_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs07_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

CItemBoxLine::CItemBoxLine(u16 pageId, u8 mode)
    : mArcFile(nullptr), mIconFile(nullptr), mItemBdatFile(nullptr), mMesBdatFile(nullptr), mMesBdat(nullptr), mArcResAcc(nullptr), mIconArcResAcc(nullptr),
      mpLayout(nullptr), mAnimIn(nullptr), mAnimInfoIn(nullptr), mOpen(0), mState(ITEM_LINE_STATE_CLOSED), mTagProcessor(nullptr), mReady(false),
      mIdle(true), mTabCount(0), mTabIndex(0), mSelectCur(nullptr), mSlotCur(nullptr), mTabCur(nullptr), mPartyCur(nullptr),
      mInfo2(0, 0), mNumSel(1), mScrollBar(0), mSysWin(0), mCursorRow(0), mTopRow(0), mMode(mode),
      mBuyCount(1), mPageId(pageId), mItemChosen(false), mPartyIndex(0), mInSlotSelect(false), mSlotCol(0),
      mSlotRow(0), mSysWinChoice(1) {
    memset(mTabCategories, 0, 9);
    memset(mTabFilled, 0, 9);
    u8 kind = CItemBoxInfo::KIND_BOX;
    if (mode == ITEM_LINE_SHOP) {
        kind = CItemBoxInfo::KIND_BUY;
    } else if (mode == ITEM_LINE_EXCHANGE) {
        kind = CItemBoxInfo::KIND_EXCHANGE;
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
    mItemBdatFile = CDeviceFile::readFileToBuffer(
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
    case ITEM_LINE_STATE_CONFIRM_OPENING: ShowConfirmCur(); break;
    case ITEM_LINE_STATE_CONFIRM_CLOSING: FinishConfirm(); break;
    }
    mpLayout->Animate(0);
    mSelectCur.Update();
    mSlotCur.Update();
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
    drawLayout(mpLayout, drawInfo, 0, 1);
    // The cursors go while the party member is picked or the number is set.
    int showsCursor = 0;
    if (!mPartyCur.BothSubPanesOn() && !mNumSel.IsOpen()) showsCursor = 1;
    if (showsCursor != 0) {
        if (!mSysWin.isOpened()) {
            mSlotCur.DrawLayout(drawInfo);
            mTabCur.DrawLayout(drawInfo);
        }
    }
    mPartyCur.DrawLayout(drawInfo);
    mScrollBar.draw(drawInfo);
    mNumSel.DrawLayout(drawInfo);
    mSysWin.drawLayout(drawInfo);
    // A question needs mSelectCur, a message does not.
    int isMessageOpen = 0;
    if (mSysWin.isOpened() && mState < ITEM_LINE_STATE_CONFIRM_OPENING) isMessageOpen = 1;
    if (showsCursor != 0 && isMessageOpen == 0) {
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
    mSlotCur.cleanup();
    mTabCur.cleanup();
    mPartyCur.cleanup();
    mInfo2.UnloadFiles();
    mNumSel.UnloadFiles();
    mScrollBar.Teardown();
    mSysWin.termLayout();
}

bool CItemBoxLine::IsReady() {
    if (mInfo2.IsReady() == 0) return false;
    if (!mNumSel.IsLoaded()) return false;
    if (!mScrollBar.isReady()) return false;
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

void CItemBoxLine::Open() {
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
    ready = tabs->isEntryUsable(idx);
    mInfo2.SetItem(tabs->getEntryItem(idx), nullptr, mPartyIndex, ready);
    mInfo2.SetNamedText(0, tabs->formatEntryName(idx));
    u16 item = tabs->getEntryItem(idx);
    ShowItemInfo(item);
    mScrollBar.setRootPaneTranslate(&nw4r::math::VEC3(276.0f, 53.0f, 0.0f));
    mScrollBar.UpdateThumb(7, tabs->count);
    mScrollBar.requestScrollIn();
}

// Closes the list, the information window first.
void CItemBoxLine::Close() {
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

void CItemBoxLine::ClearTabs() {
    memset(mTabCategories, 0, 9);
    mTabCount = 0;
    mTabIndex = 0;
}

void CItemBoxLine::AddTab(unsigned char kind) {
    unsigned char tab = mTabCount;
    if (tab >= 9) {
        return;
    }
    mTabCategories[tab] = kind;
    mTabCount = tab + 1;
}

void CItemBoxLine::NextTab() {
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
    LightTab(0);
    RebuildRows();
    RefreshCursor();
    playUISound(0x70);
    mScrollBar.UpdateThumb(7, mTab.count);
}

void CItemBoxLine::PrevTab() {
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
    LightTab(1);
    RebuildRows();
    RefreshCursor();
    playUISound(0x70);
    mScrollBar.UpdateThumb(7, mTab.count);
}

// Up: moves the cursor of the yes/no window or of the gem slots, counts one up in the number window, or goes
// one row back in the list. Above the first row the cursor goes to the tabs.
void CItemBoxLine::CursorUp() {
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
        s8 row = mSlotRow - 1;
        while (row != mSlotRow) {
            if (row < 0) row = 3;
            if (page->GetSkillId(mSlotCol * 4 + row) != 0) {
                mSlotRow = row;
                break;
            }
            row--;
        }
        nw4r::math::VEC3 slotPos = page->GetPos(mSlotCol * 4 + mSlotRow);
        mSlotCur.setRootPaneTranslate(&slotPos);
    } else if (mNumSel.IsOpen()) {
        if (!mNumSel.IsIdle()) return;
        u8 idx = mCursorRow + mTopRow;
        CIBLTab* tabs = &mTab;
        u32 maxCount = tabs->getMaxCount(idx);
        mBuyCount += 1;
        if ((u32)mBuyCount > maxCount) mBuyCount = 1;
        mNumSel.CountUp();
        mNumSel.SetCount(mBuyCount);
        mNumSel.SetTotal(mBuyCount * tabs->getEntryPrice(idx));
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
        RefreshCursor();
        RefreshRows();
        RefreshDetails();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

// Down: the opposite of CursorUp.
void CItemBoxLine::CursorDown() {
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
        s8 row = mSlotRow + 1;
        while (row != mSlotRow) {
            if (row >= 4) row = 0;
            if (page->GetSkillId(mSlotCol * 4 + row) != 0) {
                mSlotRow = row;
                break;
            }
            row++;
        }
        nw4r::math::VEC3 slotPos = page->GetPos(mSlotCol * 4 + mSlotRow);
        mSlotCur.setRootPaneTranslate(&slotPos);
    } else if (mNumSel.IsOpen()) {
        if (!mNumSel.IsIdle()) return;
        u8 idx = mCursorRow + mTopRow;
        CIBLTab* tabs = &mTab;
        s16 maxCount = tabs->getMaxCount(idx);
        mBuyCount -= 1;
        if (mBuyCount < 1) mBuyCount = maxCount;
        mNumSel.CountDown();
        mNumSel.SetCount(mBuyCount);
        mNumSel.SetTotal(mBuyCount * tabs->getEntryPrice(idx));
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
        RefreshCursor();
        RefreshRows();
        RefreshDetails();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

// Left: moves in the gem slots, takes ten off the number, goes a page back or to the previous tab.
void CItemBoxLine::CursorLeft() {
    if (mSysWin.isOpened()) return;
    if (mInSlotSelect) {
        CItemBoxPage* page = &mInfo2.mPage;
        s8 col = mSlotCol - 1;
        while (col != mSlotCol) {
            if (col < 0) col = 2;
            if (page->GetSkillId(mSlotRow + col * 4) != 0) {
                mSlotCol = col;
                break;
            }
            col--;
        }
        nw4r::math::VEC3 slotPos = page->GetPos(mSlotRow + mSlotCol * 4);
        mSlotCur.setRootPaneTranslate(&slotPos);
        playUISound(1);
        return;
    }
    if (mNumSel.IsOpen()) {
        if (!mNumSel.IsIdle()) return;
        u8 idx = mCursorRow + mTopRow;
        CIBLTab* tabs = &mTab;
        if (tabs->getMaxCount(idx) != 0) {
            mBuyCount -= 10;
            if (mBuyCount < 1) mBuyCount = 1;
        }
        mNumSel.SetCount(mBuyCount);
        mNumSel.SetTotal(mBuyCount * tabs->getEntryPrice(idx));
        playUISound(1);
    } else {
        if (mCursorRow == -1) {
            PrevTab();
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
        RefreshCursor();
        RefreshRows();
        RefreshDetails();
        mScrollBar.PlaceThumb(mTopRow);
        playUISound(1);
    }
}

// Right: the opposite of CursorLeft.
void CItemBoxLine::CursorRight() {
    if (mSysWin.isOpened()) return;
    if (mInSlotSelect) {
        CItemBoxPage* page = &mInfo2.mPage;
        s8 col = mSlotCol + 1;
        while (col != mSlotCol) {
            if (col >= 3) col = 0;
            if (page->GetSkillId(mSlotRow + col * 4) != 0) {
                mSlotCol = col;
                break;
            }
            col++;
        }
        nw4r::math::VEC3 slotPos = page->GetPos(mSlotRow + mSlotCol * 4);
        mSlotCur.setRootPaneTranslate(&slotPos);
        playUISound(1);
        return;
    }
    if (mNumSel.IsOpen()) {
        if (!mNumSel.IsIdle()) return;
        u8 idx = mCursorRow + mTopRow;
        CIBLTab* tabs = &mTab;
        u8 maxCount = tabs->getMaxCount(idx);
        if (maxCount != 0) {
            mBuyCount += 10;
            if ((u32)mBuyCount > (u32)maxCount) mBuyCount = maxCount;
        }
        mNumSel.SetCount(mBuyCount);
        mNumSel.SetTotal(mBuyCount * tabs->getEntryPrice(idx));
        playUISound(1);
        return;
    }
    if (mCursorRow == -1) {
        NextTab();
        return;
    }
    u16 count = mTab.count;
    if (count >= 7) {
        int lastTop = (int)count - 7;
        mTopRow += 7;
        if (mTopRow > lastTop) {
            mCursorRow = mTopRow - lastTop;
            mTopRow = lastTop;
            if (mCursorRow >= 7) mCursorRow = 6;
        }
    } else {
        mCursorRow = count - 1;
        mTopRow = 0;
        if (mCursorRow < 0) mCursorRow = 0;
    }
    RefreshCursor();
    RefreshRows();
    RefreshDetails();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

// Back button: closes the message or the number window, or leaves the gem slots.
void CItemBoxLine::Cancel() {
    if (mSysWin.isOpened()) {
        if (mSysWin.isIdle()) {
            mSysWin.close();
            if (mState >= ITEM_LINE_STATE_CONFIRM_OPENING) {
                mState = ITEM_LINE_STATE_CONFIRM_CLOSING;
                mSysWinChoice = 1;
                RefreshCursor();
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
            mSlotCur.SetVisible(0);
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
void CItemBoxLine::Confirm() {
    if (mSysWin.isOpened()) {
        if (mSysWin.isIdle()) {
            mSysWin.close();
            if (mState < ITEM_LINE_STATE_CONFIRM_OPENING) return;
            mState = ITEM_LINE_STATE_CONFIRM_CLOSING;
            RefreshCursor();
        }
        return;
    }
    if (mCursorRow == -1) return;
    if (mInSlotSelect) return;
    if (mMode == ITEM_LINE_SHOP) {
        if (mNumSel.IsOpen()) {
            // The number is set: buy that many.
            if (!mNumSel.IsIdle()) return;
            if (mState != ITEM_LINE_STATE_NUM_SELECT) return;
            CIBLTab* tabs = &mTab;
            tabs->buyEntry((u8)(mCursorRow + mTopRow), (u8)mBuyCount);
            u8 pcId = getPartyPcId(mPartyIndex);
            tabs->buildEntries(mTabCategories[mTabIndex], mPageId, pcId);
            RebuildRows();
            RefreshTabs();
            RefreshRows();
            RefreshDetails();
            mNumSel.Close();
            mState = ITEM_LINE_STATE_NUM_SELECT_CLOSING;
            playUISound(0x2f);
            return;
        }
        u8 index;
        CIBLTab* tabs = &mTab;
        index = (u8)(mCursorRow + mTopRow);
        if (tabs->getEntryItem(index) == 0) return;
        if (tabs->isTooExpensive(index)) {
            playUISound(5);
            return;
        }
        if (tabs->getMaxCount(index) == 0) {
            // None can be bought: say why.
            char* text = nullptr;
            u16 item = tabs->getEntryItem(index);
            u16 kind = BdatGetItemType(item);
            BdatGetItemId(item);
            switch (kind) {
            case ITEM_KIND_WEAPON: case ITEM_KIND_GEM: case ITEM_KIND_HEAD: case ITEM_KIND_BODY: case ITEM_KIND_ARM: case ITEM_KIND_WAIST: case ITEM_KIND_LEGG: case ITEM_KIND_CRYSTAL:
                text = BdatGetStrByTableKey("MNU_shop", "name", 0x11);
                break;
            case ITEM_KIND_COLLECT: case ITEM_KIND_MATERIAL: case ITEM_KIND_VALUABLE: case ITEM_KIND_ARTS:
                text = (int)CItemBlock::countItem(item) >= 1
                           ? BdatGetStrByTableKey("MNU_sysmes", "name", 3)
                           : BdatGetStrByTableKey("MNU_shop", "name", 0x11);
                break;
            }
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mSysWin.setTexts(text, nullptr);
            mSysWin.setButtonHelp(1);
            mSysWin.open();
            playUISound(5);
            return;
        }
        u16 item;
        if (mTabCategories[mTabIndex] == ITEM_KIND_ARTS
            && (item = tabs->getEntryItem(index), IsBookUsed(item))) {
            // An arts book that teaches nothing more: ask first.
            char* question = BdatGetStrByTableKey("MNU_shop", "name", 24);
            char* yesText = BdatGetStrByTableKey("MNU_party", "name", 13);
            char* noText = BdatGetStrByTableKey("MNU_party", "name", 14);
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
            mSysWin.setTexts(question, nullptr);
            mSysWin.setAnswers(yesText, noText);
            mSysWin.setButtonHelp(0);
            mSysWin.open();
            mSysWinChoice = 1;
            mSelectCur.SetVisible(0);
            mState = ITEM_LINE_STATE_CONFIRM_OPENING;
        } else {
            mBuyCount = 1;
            mNumSel.SetItemName(tabs->formatEntryName(index));
            mNumSel.SetCount(mBuyCount);
            mNumSel.SetTotal(mBuyCount * tabs->getEntryPrice(index));
            mNumSel.Open();
            mState = ITEM_LINE_STATE_NUM_SELECT_OPENING;
        }
        playUISound(3);
    } else if (mMode == ITEM_LINE_EXCHANGE) {
        char* text = nullptr;
        int hasRoom = 0;
        u16 item = mTab.getEntryItem((u8)(mCursorRow + mTopRow));
        u16 kind = BdatGetItemType(item);
        BdatGetItemId(item);
        switch (kind) {
        case ITEM_KIND_WEAPON: case ITEM_KIND_GEM: case ITEM_KIND_HEAD: case ITEM_KIND_BODY: case ITEM_KIND_ARM: case ITEM_KIND_WAIST: case ITEM_KIND_LEGG: case ITEM_KIND_CRYSTAL:
            if (CItemBlock::countEmpty(kind) != 0) {
                hasRoom = 1;
            } else {
                text = BdatGetStrByTableKey("MNU_shop", "name", 0x11);
            }
            break;
        case ITEM_KIND_COLLECT: case ITEM_KIND_MATERIAL: case ITEM_KIND_VALUABLE: case ITEM_KIND_ARTS: {
            int count = CItemBlock::countItem(item);
            if (count >= 1) {
                if (count < 0x63) {
                    hasRoom = 1;
                } else {
                    text = BdatGetStrByTableKey("MNU_sysmes", "name", 3);
                }
            } else {
                s32 empty = CItemBlock::countEmpty(kind);
                if (empty != 0) hasRoom = 1;
                if (empty == 0) text = BdatGetStrByTableKey("MNU_shop", "name", 0x11);
            }
            break;
        }
        }
        if (!hasRoom) {
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mSysWin.setTexts(text, nullptr);
            mSysWin.setButtonHelp(1);
            mSysWin.open();
            playUISound(5);
        } else {
            mItemChosen = true;
            playUISound(3);
        }
    }
}

bool CItemBoxLine::IsItemChosen() { return mItemChosen; }

u16 CItemBoxLine::GetSelectedItem() {
    return mTab.getEntryItem((unsigned char)(mCursorRow + mTopRow));
}

void CItemBoxLine::ShowPartyCursor(bool show) { mPartyCur.ShowTwoSubPanes(show); }

// The previous party member.
void CItemBoxLine::PrevMember() {
    u8 partyCount = getPartyCount();
    mPartyIndex--;
    if (mPartyIndex < 0) {
        mPartyIndex = partyCount - 1;
    }
    nw4r::math::VEC3 cursorPos = mInfo2.GetMemberPos(mPartyIndex);
    mPartyCur.setRootPaneTranslate(&cursorPos);
    RebuildRows();
    playUISound(0xa);
}

// The next party member.
void CItemBoxLine::NextMember() {
    u8 maxPos = getPartyCount();
    mPartyIndex++;
    if (mPartyIndex >= maxPos) {
        mPartyIndex = 0;
    }
    nw4r::math::VEC3 cursorPos = mInfo2.GetMemberPos(mPartyIndex);
    mPartyCur.setRootPaneTranslate(&cursorPos);
    RebuildRows();
    playUISound(0xa);
}

// Puts the cursor on the gem slots of the item; on a slot, shows the text about its gem.
void CItemBoxLine::ShowSlotHelp() {
    u8 slot;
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
        u8 idx = (u8)(mSlotRow + mSlotCol * 4);
        u16 skillId = page->GetSkillId(idx);
        if (skillId != 0) {
            u8 kind = page->GetKind(idx);
            char* text;
            if (kind == ITEM_KIND_GEM) {
                text = page->GetSkillText(idx);
            } else {
                text = BdatGetStrByTableKey("MNU_skill", "help", skillId);
            }
            mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
            mSysWin.setTexts(text, nullptr);
            mSysWin.setButtonHelp(1);
            mSysWin.open();
        }
        return;
    }
    if (mSysWin.isOpened()) return;
    page2 = &mInfo2.mPage;
    if (page2->SelectFirstSlot()) {
        slot = page2->mSelSlot;
        // Column = slot / 4, row = slot % 4.
        f32 col = 0.25f * slot;
        mInSlotSelect = true;
        mSlotCol = col;
        mSlotRow = (u8)(slot - mSlotCol * 4);
        mTabCur.SetVisible(0);
        mSelectCur.SetVisible(0);
        mSlotCur.SetVisible(1);
        nw4r::math::VEC3 pos = page2->GetPos(slot);
        mSlotCur.setRootPaneTranslate(&pos);
        playUISound(2);
    } else {
        playUISound(5);
    }
}

// Moves the cursor from the list to the tabs.
void CItemBoxLine::CursorToTabs() {
    if (mCursorRow == -1) return;
    if (mNumSel.IsOpen()) return;
    if (mSysWin.isOpened()) return;
    if (mInSlotSelect) return;
    mCursorRow = -1;
    mTopRow = 0;
    RefreshCursor();
    RefreshRows();
    RefreshDetails();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(2);
}

// Number of the button help.
u8 CItemBoxLine::GetHelpRow() {
    if (mState >= ITEM_LINE_STATE_NUM_SELECT_OPENING) return 0;
    if (mNumSel.IsOpen()) return 0;
    if (mSysWin.isOpened()) return 0;
    if (mPartyCur.BothSubPanesOn()) return 0xa;
    bool hasOthers = getPartyCount() > 1;
    if (mInSlotSelect) return 0xb;
    if (mCursorRow == -1) {
        if (mTabCount > 1) {
            if (hasOthers) return 0xc;
            return 0xe;
        }
        if (hasOthers) return 0xd;
        return 0xf;
    }
    s32 helpRow = 9;
    if (hasOthers) helpRow = 8;
    return helpRow;
}

static inline GXColorS10 getTabTevColor(nw4r::lyt::Layout* lyt, const char* name, int idx) {
    return PaneGetTevColorByName(lyt, name, idx);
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
    RefreshDetails();
    mSelectCur.SetVisible(1);
    mPartyCur.SetVisible(1);
    nw4r::math::VEC3 cursorPos = mInfo2.GetMemberPos(mPartyIndex);
    mPartyCur.setRootPaneTranslate(&cursorPos);
    RefreshCursor();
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

void CItemBoxLine::ShowConfirmCur() {
    if (mSysWin.isIdle()) {
        mState = ITEM_LINE_STATE_CONFIRM;
        mSelectCur.SetVisible(1);
        mSelectCur.setRootPaneTranslate(&CSysWin::getPaneScreenPos(&mSysWin, mSysWinChoice));
    }
}

// The question is answered: with yes, opens the number window.
void CItemBoxLine::FinishConfirm() {
    if (!mSysWin.isIdle()) return;
    mState = ITEM_LINE_STATE_OPEN;
    if (mSysWinChoice != 0) return;
    u8 index = (u8)(mCursorRow + mTopRow);
    mBuyCount = 1;
    CIBLTab* tabs = &mTab;
    mNumSel.SetItemName(tabs->formatEntryName(index));
    mNumSel.SetCount(mBuyCount);
    mNumSel.SetTotal(mBuyCount * tabs->getEntryPrice(index));
    mNumSel.Open();
    mState = ITEM_LINE_STATE_NUM_SELECT_OPENING;
}

// Once all files are loaded: finds out which tabs have items, removes the others and shows the first one.
void CItemBoxLine::OnFileLoaded() {
    if (mpLayout == nullptr || mIconArcResAcc == nullptr || gItemBoxLineMnuItemMesATable == nullptr
        || gItemBoxLineMnuItemMesBTable == nullptr || gItemBoxLineMnuSkillTable == nullptr) {
        return;
    }
    updatePartyList(0);
    if (mMode == ITEM_LINE_EXCHANGE) mTab.mIsExchange = 1;
    CIBLTab* tabs = &mTab;
    for (u8 i = 0; i < mTabCount; i++) {
        tabs->buildEntries(mTabCategories[i], mPageId, 0);
        mTabFilled[i] = (tabs->count != 0);
    }
    for (u8 j = 0; j < mTabCount; j++) {
        if (mTabFilled[j] == 0) mTabCategories[j] = 0;
    }
    for (u8 k = 0; k < mTabCount - 1; k++) {
        u8 moved = 0;
        for (u8 m = 0; m < (mTabCount - 1) - k; m++) {
            u8 kind = mTabCategories[m];
            u8 next = mTabCategories[m + 1];
            if (kind == 0) {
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
        tabs->buildEntries(mTabCategories[i], mPageId, 0);
        mTabFilled[i] = (tabs->count != 0);
    }
    RebuildRows();
    RefreshTabs();
    mReady = true;
}

// Sets the plate of a row.
void CItemBoxLine::SetRowBase(u32 itemId, u32 row) {
    TPLPalette* tex;
    if (itemId != 0) {
        u32 icon = BdatGetU16Direct(::cf::CfBdat::getItmItemList(), "icon_base", itemId);
        tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            MakeTplNameSysFile(icon), nullptr));
        if (tex == nullptr) {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_dmy.tpl", nullptr));
        }
    } else {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl",
            nullptr));
    }
    if (tex != nullptr) {
        char paneName[0x20];
        sprintf(paneName, "pic_btnbs%02d", row + 1);
        PaneSetTexPaletteByName(mpLayout, paneName, tex);
    }
}

// Sets the picture of the item in a row.
void CItemBoxLine::SetRowIcon(u32 itemId, u32 row) {
    TPLPalette* tex;
    if (itemId != 0) {
        u32 icon = BdatGetU16Direct(::cf::CfBdat::getItmItemList(), "icon", itemId);
        tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            MakeTplNameSysFile(icon), nullptr));
        if (tex == nullptr) {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf00_com00_dmy.tpl", nullptr));
        }
    } else {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl",
            nullptr));
    }
    if (tex != nullptr) {
        char paneName[0x20];
        sprintf(paneName, "pic_icon%02d", row + 1);
        PaneSetTexPaletteByName(mpLayout, paneName, tex);
    }
}

// Text on the picture: the rank of a gem or a crystal, a count, or the mark for gem slots or a fixed gem.
void CItemBoxLine::SetRowText(u16 itemId, s8 mark, u32 row) {
    char paneName[0x20];
    sprintf(paneName, "txt_num%02d", row + 1);
    ml::FixStr<32> text;
    text.clear();
    u8 kind = (u8)BdatGetItemType(itemId);
    if (kind == ITEM_KIND_GEM || kind == ITEM_KIND_CRYSTAL) {
        u8 rank = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", itemId);
        char* rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - (rank - 1));
        text.format("%s", rankName);
        PaneSetTevColorsByName(mpLayout, paneName, &itemBoxLine_rowTextBlack, &itemBoxLine_rowTextWhite);
    } else if (mark > 0) {
        text.format("%d", mark);
        PaneSetTevColorsByName(mpLayout, paneName, &itemBoxLine_rowTextBlack, &itemBoxLine_rowTextWhite);
    } else if (mark == 0) {
        const char* s = "";
        text = s;
    } else if (mark == -2) {
        text = getGemSlotMarkText();
        PaneSetTevColorsByName(mpLayout, paneName, &itemBoxLine_gemSlotMarkBlack, &itemBoxLine_gemSlotMarkWhite);
    } else if (mark == -3) {
        text = getFixedGemMarkText();
        PaneSetTevColorsByName(mpLayout, paneName, &itemBoxLine_fixedGemMarkBlack, &itemBoxLine_fixedGemMarkWhite);
    } else {
        const char* s = "";
        text = s;
    }
    LayoutSetTextBoxFmtValue(mpLayout, paneName, text.mString, nullptr);
}

// Sets the picture of a tab; that of an empty one is darkened.
void CItemBoxLine::SetTabPicture(u8 kind, u32 index) {
    TPLPalette* tex;
    if (kind != 0) {
        char tplName[0x20];
        switch (kind) {
        case ITEM_KIND_WEAPON:  sprintf(tplName, "mf00_reg20_cat00.tpl"); break;
        case ITEM_KIND_GEM:  sprintf(tplName, "mf00_reg20_cat07.tpl"); break;
        case ITEM_KIND_HEAD:  sprintf(tplName, "mf00_reg20_cat01.tpl"); break;
        case ITEM_KIND_BODY:  sprintf(tplName, "mf00_reg20_cat02.tpl"); break;
        case ITEM_KIND_ARM:  sprintf(tplName, "mf00_reg20_cat03.tpl"); break;
        case ITEM_KIND_WAIST:  sprintf(tplName, "mf00_reg20_cat04.tpl"); break;
        case ITEM_KIND_LEGG:  sprintf(tplName, "mf00_reg20_cat05.tpl"); break;
        case ITEM_KIND_CRYSTAL:  sprintf(tplName, "mf00_reg20_cat06.tpl"); break;
        case ITEM_KIND_COLLECT:  sprintf(tplName, "mf00_reg20_cat09.tpl"); break;
        case ITEM_KIND_MATERIAL: sprintf(tplName, "mf00_reg20_cat10.tpl"); break;
        case ITEM_KIND_VALUABLE: sprintf(tplName, "mf00_reg20_cat11.tpl"); break;
        case ITEM_KIND_ARTS: sprintf(tplName, "mf00_reg20_cat08.tpl"); break;
        }
        tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, tplName, nullptr));
        if (tex == nullptr) {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl",
                nullptr));
        }
    } else {
        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
    }
    if (tex != nullptr) {
        char paneName[0x20];
        sprintf(paneName, "pic_cat%02d", index + 1);
        PaneSetTexPaletteByName(mpLayout, paneName, tex);
        if (mTabFilled[index] == 0) {
            GXColorS10 col;
            col.b = 0x14;
            col.g = 0x14;
            col.r = 0x14;
            col.a = mTabColor.a;
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneName, true);
            if (pane != nullptr) {
                pane->GetMaterial()->SetTevColor(0, col);
            }
        }
    }
}

// Darkens the row of an item that the party member cannot use.
void CItemBoxLine::SetRowUsable(u32 row, bool isUsable) {
    char paneName[0x20];
    sprintf(paneName, "pic_off%02d", row + 1);
    nw4r::lyt::Pane* root = mpLayout->GetRootPane();
    nw4r::lyt::Pane* pane = root->FindPaneByName(paneName, true);
    pane->SetVisible(!isUsable);
}

// Shows the tabs; the selected one is lit.
void CItemBoxLine::RefreshTabs() {
    for (u8 i = 0; i < 7; i++) {
        char currentName[0x20];
        sprintf(currentName, "pic_tbbcon%02d", (u8)i + 1);
        char otherName[0x20];
        sprintf(otherName, "pic_tbbcof%02d", (u8)i + 1);
        bool isCurTab = false;
        bool isOtherTab = false;
        u8 entry = mTabCategories[i];
        if (entry != 0) {
            if ((u8)i == mTabIndex) {
                isCurTab = true;
                isOtherTab = false;
            } else {
                isCurTab = false;
                isOtherTab = true;
            }
        }
        mpLayout->GetRootPane()->FindPaneByName(currentName, true)->SetVisible(isCurTab);
        mpLayout->GetRootPane()->FindPaneByName(otherName, true)->SetVisible(isOtherTab);
        if (mTabFilled[i] == 0) {
            TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf02_box00_tabemp.tpl", nullptr));
            if (tex != nullptr) {
                PaneSetTexPaletteByName(mpLayout, otherName, tex);
            }
        }
        SetTabPicture(entry, i);
    }
}

// Reads the entries of the current tab again and shows them.
void CItemBoxLine::RebuildRows() {
    u8 sel = getPartyPcId(mPartyIndex);
    mTab.buildEntries(mTabCategories[mTabIndex],
                  mPageId, (u8)sel);
    RefreshRows();
    RefreshDetails();
    if (mInfo2.IsReady() == 0) return;
}

// Fills the seven rows. An item that costs more than the party has is shown in red.
void CItemBoxLine::RefreshRows() {
    CIBLTab* tabs = &mTab;
    CColorS10 normalNameBlack(0xff, 0xff, 0xfa, 0);
    CColorS10 normalNameWhite(0xff, 0xff, 0xfa, 0);
    CColorS10 normalValueBlack(0x48, 0x3a, 0x21, 0);
    CColorS10 normalValueWhite(0xff, 0xff, 0xfa, 0);
    CColorS10 expensiveNameBlack(0xb7, 0xe, 0xe, 0);
    CColorS10 expensiveNameWhite(0xb7, 0xe, 0xe, 0);
    CColorS10 expensiveValueBlack(0x28, 0x5, 0x5, 0);
    CColorS10 expensiveValueWhite(0xf7, 0x8e, 0x8e, 0);
    CColorS10 nameBlack(0, 0, 0, 0);
    CColorS10 nameWhite(0, 0, 0, 0);
    CColorS10 valueBlack(0, 0, 0, 0);
    CColorS10 valueWhite(0, 0, 0, 0);
    for (u8 i = 0; i < 7; i++) {
        if (tabs->isTooExpensive((u16)(mTopRow + i))) {
            nameBlack = expensiveNameBlack;
            nameWhite = expensiveNameWhite;
            valueBlack = expensiveValueBlack;
            valueWhite = expensiveValueWhite;
        } else {
            nameBlack = normalNameBlack;
            nameWhite = normalNameWhite;
            valueBlack = normalValueBlack;
            valueWhite = normalValueWhite;
        }
        u16 itemNo = tabs->getEntryItem((u16)(mTopRow + i));
        SetRowBase(itemNo, i);
        SetRowIcon(itemNo, i);
        SetRowUsable(i, tabs->isEntryUsable((u16)(mTopRow + i)));
        SetRowText(itemNo, tabs->getEntryMark((u16)(mTopRow + i)), i);
        if (itemNo == 0) {
            char paneName[0x20];
            sprintf(paneName, "txt_name%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, paneName, "", nullptr);
            sprintf(paneName, "txt_buyvalue%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, paneName, "", nullptr);
        } else {
            char paneName[0x20];
            sprintf(paneName, "txt_name%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, paneName,
                          tabs->formatEntryName((u16)(mTopRow + i)), nullptr);
            GXColorS10 oldNameBlack = getTabTevColor(mpLayout, paneName, 0);
            GXColorS10 oldNameWhite = getTabTevColor(mpLayout, paneName, 1);
            nameBlack.a = oldNameBlack.a;
            nameWhite.a = oldNameWhite.a;
            PaneSetTevColorsByName(mpLayout, paneName, &nameBlack, &nameWhite);
            char* unit = BdatGetStrByTableKey("MNU_item", "name", 3);
            u32 price = tabs->getEntryPrice((u16)(mTopRow + i));
            char priceText[0x20];
            sprintf(priceText, "%d%s", price, unit);
            sprintf(paneName, "txt_buyvalue%02d", i + 1);
            LayoutSetTextBoxText(mpLayout, paneName, priceText, nullptr);
            GXColorS10 oldValueBlack = getTabTevColor(mpLayout, paneName, 0);
            GXColorS10 oldValueWhite = getTabTevColor(mpLayout, paneName, 1);
            valueBlack.a = oldValueBlack.a;
            valueWhite.a = oldValueWhite.a;
            PaneSetTevColorsByName(mpLayout, paneName, &valueBlack, &valueWhite);
        }
    }
}

// Shows the comment and the information window for the item under the cursor.
void CItemBoxLine::RefreshDetails() {
    u8 idx = mCursorRow + mTopRow;
    CIBLTab* tabs = &mTab;
    LayoutSetTextBoxFmtValue(mpLayout, "txt_comment", tabs->formatEntryComment(idx), mTagProcessor);
    if (mInfo2.IsReady() != 0) {
        mInfo2.SetItem(tabs->getEntryItem(idx), nullptr, mPartyIndex, tabs->isEntryUsable(idx));
        mInfo2.SetNamedText(0, tabs->formatEntryName(idx));
        u16 item = tabs->getEntryItem(idx);
        ShowItemInfo(item);
        mInfo2.SetPage(mPage);
    }
}

// Lights the selected tab. The parameter is not used.
void CItemBoxLine::LightTab(unsigned int isBack) {
    for (u8 i = 0; i < 7; i++) {
        char currentName[0x20];
        sprintf(currentName, "pic_tbbcon%02d", (u8)i + 1);
        char otherName[0x20];
        sprintf(otherName, "pic_tbbcof%02d", (u8)i + 1);
        bool isCurTab = false;
        bool isOtherTab = false;
        if (mTabCategories[i] != ITEM_KIND_NONE) {
            if (i == mTabIndex) {
                isCurTab = true;
                isOtherTab = false;
            } else {
                isCurTab = false;
                isOtherTab = true;
            }
        }
        mpLayout->GetRootPane()->FindPaneByName(currentName, true)->SetVisible(isCurTab);
        mpLayout->GetRootPane()->FindPaneByName(otherName, true)->SetVisible(isOtherTab);
    }
}

// Puts the cursor on the selected row or tab.
void CItemBoxLine::RefreshCursor() {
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

// Shows the number the party has and the values for the kind of the item.
void CItemBoxLine::ShowItemInfo(u16 itemNo) {
    ClearItemInfo();
    setLayoutTextBoxNumber(mpLayout, "txt_havenum", CItemBlock::countItem(itemNo));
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
    switch ((int)(BdatGetItemType(itemNo) & 0xff)) {
    case ITEM_KIND_WEAPON:
        ShowWeapon(itemNo);
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        ShowArmour(itemNo);
        break;
    case ITEM_KIND_GEM:
        ShowGem(itemNo);
        break;
    case ITEM_KIND_COLLECT:
        ShowCollectable(itemNo);
        break;
    case ITEM_KIND_ARTS:
        ShowArtsBook(itemNo);
        break;
    }
}

// Clears the slots and hides the values of all kinds.
void CItemBoxLine::ClearItemInfo() {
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
void CItemBoxLine::ShowWeapon(u16 itemNo) {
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
    BdatGetItemType(itemNo);
    u16 row = BdatGetItemId(itemNo);
    u16 damageLow = BdatGetU16Direct(table, "dmg_low", row);
    u16 damageHigh = BdatGetU16Direct(table, "dmg_hi", row);
    u8 armPhy = BdatGetU8Direct(table, "arm_phy", row);
    u8 armEth = BdatGetU8Direct(table, "arm_eth", row);
    u8 attLev = BdatGetU8Direct(table, "att_lev", row);
    float interval = (float)BdatGetU8Direct(table, "speed", row) / 10.0f;
    u8 grdRate = BdatGetU8Direct(table, "grd_rate", row);
    if (BdatGetU8Direct(table, "flag", row) & cf::CtrlObjectParamItemStats::WEAPON_GROWS) {
        // WEAPON_GROWS: goes by the level of Shulk, up to 999.
        cf::CtrlObjectParamEntry* pc = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
        damageLow = 1.4f * (damageLow * (u16)pc->getTableLevel());
        damageHigh = 1.5f * (damageHigh * (u16)pc->getTableLevel());
        if (damageLow >= 999) damageLow = 999;
        if (damageHigh >= 999) damageHigh = 999;
    }

    for (u8 i = 1; i <= 10; i++) {
        char buf[0x20];
        sprintf(buf, "equip_pc%d", i);
        if (BdatGetU8Direct(table, buf, row) != 0) {
            interval += getAttackInterval(i);
            break;
        }
    }
    calcDamageRate(damageLow, damageHigh, 0, interval);

    ml::FixStr<32> text;
    text.format("%d%s%d", damageLow, BdatGetStrByTableKey("MNU_item", "name", 0xb), damageHigh);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", text.mString, nullptr);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", armPhy);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", armEth);
    char* prefix = BdatGetStrByTableKey("MNU_item", "name", 0x7f);
    char* suffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
    if (attLev != 0) {
        text.format("%s%d%s", prefix, attLev, suffix);
    } else {
        text.format("%d%s", attLev, suffix);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", text.mString, nullptr);
    prefix = BdatGetStrByTableKey("MNU_item", "name", 0x7f);
    suffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
    if (grdRate != 0) {
        text.format("%s%d%s", prefix, grdRate, suffix);
    } else {
        text.format("%d%s", grdRate, suffix);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", text.mString, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", nullptr);
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxLine_labelNeutralBlack, &itemBoxLine_labelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxLine_labelNeutralBlack, &itemBoxLine_labelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxLine_labelNeutralBlack, &itemBoxLine_labelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxLine_labelNeutralBlack, &itemBoxLine_labelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxLine_labelNeutralBlack, &itemBoxLine_labelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxLine_labelMutedBlack, &itemBoxLine_labelMutedWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &itemBoxLine_labelMutedBlack, &itemBoxLine_labelMutedWhite);
    ShowGemSlots(itemNo);
}

// Values of a piece of armour.
void CItemBoxLine::ShowArmour(u16 itemNo) {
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
    BdatGetItemType(itemNo);
    u16 row = BdatGetItemId(itemNo);
    u8 defense = BdatGetU8Direct(table, "arm_phy", row);
    u8 etherDefense = BdatGetU8Direct(table, "arm_eth", row);
    u8 weight = BdatGetU8Direct(table, "eva_rate", row);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", defense);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", etherDefense);
    setLayoutTextBoxNumber(mpLayout, "txt_value22", weight);

    // Weight class of the armour; the types from 4 on share one name.
    BdatHeader* typeTable = ::cf::CfBdat::getItmEquipList();
    u8 armType = BdatGetU8Direct(typeTable, "arm_type",
                           BdatGetItemId(itemNo));
    char* typeName;
    switch (armType) {
    case ARM_TYPE_HEAVY:
        typeName = BdatGetStrByTableKey("MNU_item", "name", 0x32);
        break;
    case ARM_TYPE_MEDIUM:
        typeName = BdatGetStrByTableKey("MNU_item", "name", 0x31);
        break;
    case ARM_TYPE_LIGHT:
        typeName = BdatGetStrByTableKey("MNU_item", "name", 0x30);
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
        typeName = BdatGetStrByTableKey("MNU_item", "name", 0x2e);
        break;
    default:
        typeName = nullptr;
        break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", typeName, nullptr);

    // The types 4 to 12 have a second name of their own.
    char* typeName2 = nullptr;
    switch (armType) {
    case 4: typeName2 = BdatGetStrByTableKey("pc_arts", "name", 0x77); break;
    case 5: typeName2 = BdatGetStrByTableKey("pc_arts", "name", 0x78); break;
    case 6: typeName2 = BdatGetStrByTableKey("pc_arts", "name", 0x79); break;
    case 7: typeName2 = BdatGetStrByTableKey("pc_arts", "name", 0x7a); break;
    case 8: typeName2 = BdatGetStrByTableKey("pc_arts", "name", 0x7b); break;
    case 9: typeName2 = BdatGetStrByTableKey("pc_arts", "name", 0x7c); break;
    case 10: typeName2 = BdatGetStrByTableKey("pc_arts", "name", 0x7d); break;
    case 11: typeName2 = BdatGetStrByTableKey("pc_arts", "name", 0x7e); break;
    case 12: typeName2 = BdatGetStrByTableKey("pc_arts", "name", 0x7f); break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", typeName2, nullptr);

    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxLine_labelMutedBlack, &itemBoxLine_labelMutedWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxLine_labelNeutralBlack, &itemBoxLine_labelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxLine_labelNeutralBlack, &itemBoxLine_labelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxLine_labelMutedBlack, &itemBoxLine_labelMutedWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxLine_labelMutedBlack, &itemBoxLine_labelMutedWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxLine_labelNeutralBlack, &itemBoxLine_labelNeutralWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &itemBoxLine_labelNeutralBlack, &itemBoxLine_labelNeutralWhite);
    ShowGemSlots(itemNo);
}

// Values of a gem.
void CItemBoxLine::ShowGem(u16 itemNo) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para51", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value50", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value51", true)->SetVisible(true);
    BdatGetItemType(itemNo);
    u16 skill = BdatGetItemId(itemNo);
    u8 rank = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", itemNo);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value50",
                             BdatGetStrByTableKey("MNU_item", "name", 30 - (rank - 1)), nullptr);
    u16 maxValue = BdatGetU16Direct(::cf::CfBdat::getBtlSkillList(), "max", skill);
    char* valueText = BdatGetStrByTableKey("MNU_shop", "name", 15);
    // The value itself is not known before the gem is bought. name-guess
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", maxValue == 1 ? "" : valueText, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para51",
                             BdatGetStrDirect(::cf::CfBdat::getBtlSkillList(), "name", skill), nullptr);
    u8 attach = BdatGetU8Direct(::cf::CfBdat::getBtlSkillList(), "attach", skill);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para52", BdatGetStrByTableKey("MNU_item", "name", attach + 21), nullptr);
    nw4r::lyt::Pane* namePane =
        mpLayout->GetRootPane()->FindPaneByName("txt_para51", true);
    nw4r::lyt::Pane* proportionPane =
        mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(namePane, proportionPane, mpLayout->GetRootPane());
    mPage.SetSkillId(8, skill);
    // Not ITEM_KIND_GEM: the help is then the text about the skill, which needs no value. name-guess
    mPage.SetKind(8, ITEM_KIND_CRYSTAL);
    mPage.SetPos(8, pos);
}

// Values of a collectable.
void CItemBoxLine::ShowCollectable(u16 itemNo) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_60", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para60", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_para61", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value60", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("txt_value61", true)->SetVisible(true);
    BdatHeader* table = ::cf::CfBdat::getItmCollectList();
    BdatGetItemType(itemNo);
    u16 id = BdatGetItemId(itemNo);
    u8 type = BdatGetU8Direct(table, "type", id);
    char* typeName = BdatGetStrByTableKey("MNU_collect", "name", type);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value60", typeName, nullptr);
    u8 mapId = BdatGetU8Direct(table, "mapID", id);
    char* mapName;
    if (0x1a == mapId) {
        mapName = BdatGetStrByTableKey("MNU_collect", "name", 0x14);
    } else {
        mapName = BdatGetStrDirect(::cf::CfBdat::getFldMapList(), "name", mapId);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value61", mapName, nullptr);
}

// Whether an arts book still teaches something.
void CItemBoxLine::ShowArtsBook(u16 itemNo) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_80", true)->SetVisible(true);
    BdatHeader* table = ::cf::CfBdat::getItmArtsList();
    BdatGetItemType(itemNo);
    u16 bookId = BdatGetItemId(itemNo);
    u8 memoryType = BdatGetU8Direct(table, "memory_type", bookId);
    u8 pcId = BdatGetU8Direct(table, "pc_type", bookId);
    u8 arts = BdatGetU8Direct(table, "get_arts", bookId);
    u8 artsIndex = BdatGetU8ByTableKey("pc_arts", "idx", arts);
    cf::CtrlObjectParamEntry* pc = cf::CtrlObjectParamWork::getCharEntry(pcId);
    u8 row = (u8)pc->getWeaponType();
    const cf::CtrlObjectParamArtsState* artState = &pc->artsTable.rows[row].arts[artsIndex];
    char* text = BdatGetStrByTableKey("MNU_item", "name", 44);
    switch (memoryType) {
    case CItemBoxArtsBookRec::BOOK_LEARN:
        if (artState->mLevel != 0) {
            text = BdatGetStrByTableKey("MNU_item", "name", 43);
        }
        break;
    case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT:
        if ((artState->mFlags >> 7) & 1) {
            text = BdatGetStrByTableKey("MNU_item", "name", 43);
        }
        break;
    case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH:
        if ((artState->mFlags >> 6) & 1) {
            text = BdatGetStrByTableKey("MNU_item", "name", 43);
        }
        break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", text, nullptr);
}

// The gems in the slots of the item.
void CItemBoxLine::ShowGemSlots(u16 itemNo) {
    BdatHeader* table = LookupItemTypeTable(itemNo);
    u16 row = BdatGetItemId(itemNo);
    int slotNum = BdatGetU8Direct(table, "jwl_slot", row);
    for (u8 i = 0; i < 3; i++) {
        ml::FixStr<32> text;
        text.clear();
        char paneName[0x20];
        sprintf(paneName, "pic_ethcol%02d", i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneName, true);
        u16 skillId = 0;
        u8 rank = 0;
        u8 percent = 0;
        if (i < slotNum) {
            pane->SetVisible(true);
            TPLPalette* tex = nullptr;
            text.format("jwl_skill%d", i + 1);
            u16 gemItemNo = BdatGetU16Direct(table, text.mString, row);
            if (gemItemNo != 0) {
                percent = (u8)BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "percent", gemItemNo);
                rank = BdatGetU8Direct(::cf::CfBdat::getItmItemList(), "rankType", gemItemNo);
                BdatHeader* skills = ::cf::CfBdat::getBtlSkillList();
                u8 element = BdatGetU8Direct(skills, "atr_type", BdatGetItemId(gemItemNo));
                switch (element) {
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
                text.format("%s", BuildItemNameStr(gemItemNo));
                skillId = BdatGetItemId(gemItemNo);
            } else {
                tex = static_cast<TPLPalette*>(mIconArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_reg30_crys00.tpl", nullptr));
                text.format("%s",
                           BdatGetStrByTableKey("MNU_item", "name", 0x2a));
            }
            sprintf(paneName, "txt_eth%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, paneName, text.mString, nullptr);
            if (tex != nullptr) {
                PaneSetTexPalette(pane, tex);
            }
        } else {
            sprintf(paneName, "txt_eth%02d", i + 1);
            LayoutSetTextBoxFmtValue(mpLayout, paneName, "", nullptr);
            pane->SetVisible(false);
        }
        nw4r::lyt::Pane* find = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, find, mpLayout->GetRootPane());
        u8 idx = (u8)(i + 8);
        mPage.SetSkillId(idx, skillId);
        mPage.SetKind(idx, ITEM_KIND_GEM);
        mPage.SetRank(idx, rank);
        if (idx < 12) {
            mPage.mValues[idx] = percent;
        }
        mPage.SetPos(idx, pos);
    }
}

// Whether the character already has what the arts book teaches.
int CItemBoxLine::IsBookUsed(u16 itemId) {
    BdatHeader* table = ::cf::CfBdat::getItmArtsList();
    BdatGetItemType(itemId);
    u16 bookId = BdatGetItemId(itemId);
    u8 memoryType = BdatGetU8Direct(table, "memory_type", bookId);
    u8 pcId = BdatGetU8Direct(table, "pc_type", bookId);
    u8 arts = BdatGetU8Direct(table, "get_arts", bookId);
    u8 artsIndex = BdatGetU8ByTableKey("pc_arts", "idx", arts);
    cf::CtrlObjectParamEntry* pc = cf::CtrlObjectParamWork::getCharEntry((u8)pcId);
    u8 row = (u8)pc->getWeaponType();
    cf::CtrlObjectParamArtsState* artState = &pc->artsTable.rows[row].arts[artsIndex];

    switch (memoryType) {
    case CItemBoxArtsBookRec::BOOK_LEARN:
        if (artState->mLevel != 0) return 1;
        break;
    case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT:
        if ((artState->mFlags >> 7) & 1) return 1;
        break;
    case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH:
        if ((artState->mFlags >> 6) & 1) return 1;
        break;
    }
    return 0;
}

// The first archive builds the list, the second holds the icons; the two files hold the texts.
bool CItemBoxLine::OnFileEvent(CEventFile* evt) {
    if (mArcFile == evt->mFileHandle) {
        mMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x18000, "CItemBoxLine", 0);
        CLayoutRegionScope scope(&mMemRegion);
        u8* data = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();
        nw4r::lyt::ArcResourceAccessor* arcResAcc =
            CLibLayout::createArcResourceAccessor();
        mArcResAcc = arcResAcc;
        arcResAcc->Attach(data, "arc");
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

        nw4r::lyt::TextBox* tagPane =
            (nw4r::lyt::TextBox*)mpLayout->GetRootPane()->FindPaneByName("txt_comment", true);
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

        // The numbers have the battle font.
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
                      BdatGetStrByTableKey("MNU_item", "name", 0xa), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para04",
                      BdatGetStrByTableKey("MNU_item", "name", 0xd), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para08",
                      BdatGetStrByTableKey("MNU_item", "name", 0x11), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para10",
                      BdatGetStrByTableKey("MNU_item", "name", 0x12), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para11",
                      BdatGetStrByTableKey("MNU_item", "name", 0xc), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para22",
                      BdatGetStrByTableKey("MNU_item", "name", 0x13), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para50",
                      BdatGetStrByTableKey("MNU_item", "name", 0x18), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para60",
                      BdatGetStrByTableKey("MNU_item", "name", 0x24), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para61",
                      BdatGetStrByTableKey("MNU_item", "name", 0x25), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para23",
                      BdatGetStrByTableKey("MNU_item", "name", 0x2f), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_have",
                      BdatGetStrByTableKey("MNU_collect", "name", 0x10), nullptr);

        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth01", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth02", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_eth03", "", nullptr);

        // Colours of the texts, taken from the layout.
        nw4r::lyt::Pane* labelPane = mpLayout->GetRootPane()->
                                       FindPaneByName("txt_para01", true);
        GXColorS10 labelBlack = PaneGetTevColor(labelPane, 0);
        itemBoxLine_labelNeutralBlack = labelBlack;
        GXColorS10 labelWhite = PaneGetTevColor(labelPane, 1);
        itemBoxLine_labelNeutralWhite = labelWhite;
        itemBoxLine_labelMutedBlack.a = itemBoxLine_labelNeutralBlack.a;
        itemBoxLine_labelMutedWhite.a = itemBoxLine_labelNeutralWhite.a;

        nw4r::lyt::Pane* valuePane = mpLayout->GetRootPane()->
                                       FindPaneByName("txt_value02", true);
        GXColorS10 valueBlack = PaneGetTevColor(valuePane, 0);
        itemBoxLine_valueNeutralBlack = valueBlack;
        GXColorS10 valueWhite = PaneGetTevColor(valuePane, 1);
        itemBoxLine_valueNeutralWhite = valueWhite;
        itemBoxLine_valueMutedBlack.a = itemBoxLine_valueNeutralBlack.a;
        itemBoxLine_valueMutedWhite.a = itemBoxLine_valueNeutralWhite.a;

        nw4r::lyt::Pane* rowTextPane = mpLayout->GetRootPane()->
                                       FindPaneByName("txt_num01", true);
        GXColorS10 rowTextBlack = PaneGetTevColor(rowTextPane, 0);
        itemBoxLine_rowTextBlack = rowTextBlack;
        GXColorS10 rowTextWhite = PaneGetTevColor(rowTextPane, 1);
        itemBoxLine_rowTextWhite = rowTextWhite;
        itemBoxLine_gemSlotMarkBlack.a = itemBoxLine_rowTextBlack.a;
        itemBoxLine_gemSlotMarkWhite.a = itemBoxLine_rowTextWhite.a;
        itemBoxLine_fixedGemMarkBlack.a = itemBoxLine_rowTextBlack.a;
        itemBoxLine_fixedGemMarkWhite.a = itemBoxLine_rowTextWhite.a;

        mSelectCur = CCur18(CUICfManager::getArcResourceAccessor());
        mSelectCur.initLayout();

        mSlotCur = CCur18(CUICfManager::getArcResourceAccessor());
        mSlotCur.initLayout();

        mTabCur = CIBLTabCur(mArcResAcc);
        mTabCur.initLayout();

        mPartyCur = CSubCur(mArcResAcc);
        mPartyCur.initLayout();

        mPartyCur.ShowTwoSubPanes(0);
        OnFileLoaded();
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
        OnFileLoaded();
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
        OnFileLoaded();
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
        OnFileLoaded();
        mMesBdatFile = nullptr;
        return true;
    }
    return false;
}

// Black and white of the texts. name-guess
CColorS10 itemBoxLine_labelNeutralBlack(0);
CColorS10 itemBoxLine_labelNeutralWhite(0);
CColorS10 itemBoxLine_labelMutedBlack(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxLine_labelMutedWhite(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxLine_valueNeutralBlack(0);
CColorS10 itemBoxLine_valueNeutralWhite(0);
CColorS10 itemBoxLine_valueMutedBlack(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxLine_valueMutedWhite(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxLine_rowTextBlack(0);
CColorS10 itemBoxLine_rowTextWhite(0);
CColorS10 itemBoxLine_gemSlotMarkBlack(0x12, 0xa3, 0xe7, 0);
CColorS10 itemBoxLine_gemSlotMarkWhite(0xff, 0xff, 0xff, 0);
CColorS10 itemBoxLine_fixedGemMarkBlack(0xb3, 0x9, 0xc0, 0);
CColorS10 itemBoxLine_fixedGemMarkWhite(0xff, 0xff, 0xff, 0);

// Message and skill tables of the menu BDAT files, set when the files load.
BdatHeader* gItemBoxLineMnuItemMesATable;
BdatHeader* gItemBoxLineMnuItemMesBTable;
BdatHeader* gItemBoxLineMnuSkillTable;
