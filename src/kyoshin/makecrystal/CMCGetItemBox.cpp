#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/makecrystal/CMCGetItemBox.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"

#include <nw4r/lyt.h>
#include <cstdio>
#include "kyoshin/MenuUtil.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

#include "kyoshin/CTagProcessor.hpp"

BdatHeader* sItemMesATable = nullptr;
BdatHeader* sItemMesBTable = nullptr;
BdatHeader* sSkillMesTable = nullptr;

#include "kyoshin/KyoshinHeap.hpp"
CMCGetItemList::CMCGetItemList()
    : mCount(0), mItemType(0), mPageCount(0), mPage(0), mItems(nullptr), mItemCount(0) {
    for (u16 i = 0; i < 0x80; i++) mIndices[i].value = -1;
}

CMCGetItemList::~CMCGetItemList() {}

// Shows the items of one type, thirty to a page.
void CMCGetItemList::set(u16 type, CItemData* list, u8 num) {
    mItems = list;
    mItemCount = num;
    mCount = 0;
    mItemType = type;
    for (u16 i = 0; i < 0x80; i++) mIndices[i].value = -1;
    u8 entryCount = mItemCount;
    for (u16 i = 0; i < entryCount; i++) {
        CItemData* item = &mItems[(u16)i];
        if (item != nullptr) {
            if (mItemType == (int)item->mWord.mKind) {
                u16 place = mCount;
                mCount = place + 1;
                mIndices[place].value = i;
            }
        }
    }
    // Rounded up
    f32 pages = (f32)mCount / 30.0f;
    s32 pageCount = (s32)pages;
    f32 frac = pages - (f32)pageCount;
    if (0.0f != frac) pageCount++;
    mPageCount = (u8)pageCount;
    if (mPageCount == 0) mPageCount = 1;
    mPage = 0;
}

void CMCGetItemList::nextPage() {
    mPage++;
    if (mPage < mPageCount) return;
    mPage = 0;
}

void CMCGetItemList::prevPage() {
    mPage--;
    if (mPage >= 0) return;
    mPage = mPageCount - 1;
}

u16 CMCGetItemList::getItemNo(u32 index) {
    if (mItems == nullptr) return 0;
    u16 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        s16 listIndex = mIndices[idx].value;
        CItemData* item = mItems + listIndex;
        if (item != nullptr) {
            return item->mWord.mId;
        }
    }
    return 0;
}

CItemData* CMCGetItemList::getItem(u32 index) {
    if (mItems == nullptr) return nullptr;
    u32 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        s16 listIndex = mIndices[(u16)idx].value;
        CItemData* item = mItems + listIndex;
        if (item != nullptr) return item;
    }
    return nullptr;
}

s8 CMCGetItemList::getRank(u32 index) {
    if (mItems == nullptr) return 0;
    u16 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        CItemData* item = mItems + mIndices[idx].value;
        if (item != nullptr) {
            CItemImpl* inst = item->getImpl();
            u32 rank = inst->getRank(item);
            return (s8)(u16)rank;
        }
    }
    return 0;
}

char* CMCGetItemList::getName(u16 index) {
    if (mItems == nullptr) return nullptr;
    u16 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        CItemData* item = mItems + mIndices[idx].value;
        if (item != nullptr) {
            mName.format("%s", item->getImpl()->getName(item));
            if (mItemType == ITEM_KIND_GEM) {
                // Gems get their rank's name appended.
                u8 rank = item->getImpl()->getRank(item);
                char* rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - (rank - 1));
                ml::FixStr<64> name = mName;
                mName.format("%s%s", name.mString, rankName);
            }
            return mName.mString;
        }
    }
    return nullptr;
}

// Help text of an item. Gems use the caption of their skill with the "$1" and "$2" tags expanded
// (Shift-JIS lead bytes are stepped over in pairs).
char* CMCGetItemList::getComment(u16 index) {
    if (mItems == nullptr) return nullptr;
    u16 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        CItemData* item = mItems + mIndices[idx].value;
        if (item != nullptr) {
            if (item->isDropCrystal()) {
                u32 dropRow = item->getImpl()->getDropRow(item);
                char* comment = BdatGetStrDirect(::cf::CfBdat::spItmDropCrystalListFileData, "comment", (u16)dropRow);
                mComment.format("%s", comment);
            } else if (item->isMadeCrystal()) {
                char* comment = BdatGetStrByTableKey("MNU_item", "name", 0x9c);
                mComment.format("%s", comment);
            } else {
                u16 itemNo = item->mWord.mId;
                if (mItemType == ITEM_KIND_GEM) {
                    // The caption of a gem's skill: "$1" is the value, "$2" the percent of its rank.
                    BdatHeader* skills = ::cf::CfBdat::spBtlSkillListFileData;
                    u16 skill = item->getImpl()->getSkillId(item);
                    u8 rank = item->getImpl()->getRank(item);
                    ml::FixStr<128> text(false);
                    char valueText[0x20];
                    sprintf(valueText, "%d", item->getImpl()->getSkillValue(item));
                    u8 valueType = BdatGetU8Direct(skills, "rvs_type", (u16)skill);
                    mComment.format("%s", BdatGetStrDirect(skills, "rvs_caption", (u16)skill));
                    text = mComment;
                    bool spaced = IsPercentSpacedLanguage();
                    char* scan = text.mString;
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
                            // Put the text in place of the tag.
                            u32 len = 0;
                            while (coloredText[len++] != '\0') {}
                            char rest[0x80];
                            sprintf(rest, "%s", scan);
                            scan -= 2;
                            sprintf(scan, "%s", coloredText);
                            scan += len - 1;
                            sprintf(scan, "%s", rest);
                        } else if ((0x81 <= *scan && *scan <= 0x9F) || (0xE0 <= *scan && *scan <= 0xEF)) {
                            scan += 2;
                        } else {
                            scan += 1;
                        }
                    }
                    mComment = text;
                } else {
                    // Everything else has its own help text.
                    BdatHeader* mesTable = sItemMesBTable;
                    if ((mItemType >= ITEM_KIND_HEAD && mItemType <= ITEM_KIND_CRYSTAL) || mItemType == ITEM_KIND_WEAPON) mesTable = sItemMesATable;
                    u16 mesRow = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "comment", itemNo);
                    mComment.format("%s", BdatGetStrDirect(mesTable, "comment", mesRow));
                }
            }
            return mComment.mString;
        }
    }
    return nullptr;
}

CMCGetItemBox::CMCGetItemBox()
    : mMemRegion(),
      mIconMemRegion(),
      mLayoutFile(nullptr),
      mIconFile(nullptr),
      mItemBdatFile(nullptr),
      mMesBdatFile(nullptr),
      mMesBdatData(nullptr),
      mArcAccessor(nullptr),
      mIconArcAccessor(nullptr),
      mLayout(nullptr),
      mAnimIn(nullptr),
      mAnimInfoIn(nullptr),
      mIsActive(0),
      mState(ITEM_BOX_STATE_CLOSED),
      mTagProc(nullptr),
      mIsLoaded(false),
      mIsSettled(true),
      mCursor(nullptr),
      mPageArrows(nullptr),
      mButtonCursor(nullptr),
      mInfoCursor(nullptr),
      mSysWin(0),
      mItemInfo(0, 0),
      mColumn(0),
      mRow(0),
      mInInfo(false),
      mInfoColumn(0),
      mInfoRow(0) {
    mItemInfo = CItemBoxInfo(CItemBoxInfo::KIND_BOX, 0);

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);

    sItemMesATable = nullptr;
    sItemMesBTable = nullptr;
    sSkillMesTable = nullptr;
    mList = CMCGetItemList();
}

CMCGetItemBox::~CMCGetItemBox() {}

void CMCGetItemBox::loadFiles() {
    mLayoutFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "menu/jp/McGetItemBox.arc", this, 0, 0);
    mIconFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "menu/jp/tpl/ItemIcon.arc", this, 0, 0);
    mItemBdatFile = CDeviceFile::readFileToBuffer(KyoshinHeap::getMenuBdatBuffer(),
                                                          "common/jp/bdat_menu_item.bin", this, 0, 0);
    mMesBdatFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "common/jp/bdat_menu_mes.bin", this, 0, 0);
    mItemInfo.LoadFiles();
    mSysWin.loadSystemArc();
}

void CMCGetItemBox::update() {
    if (mIsActive == 0) return;
    if (mState == ITEM_BOX_STATE_CLOSED) return;
    switch (mState) {
        case ITEM_BOX_STATE_OPEN: stepOpenAnim(); break;
        case ITEM_BOX_STATE_OPEN_INFO: stepInfoOpenAnim(); break;
        case ITEM_BOX_STATE_CLOSE_INFO: stepInfoCloseAnim(); break;
        case ITEM_BOX_STATE_CLOSE: stepCloseAnim();
    }
    mLayout->Animate(0);
    mCursor.Update();
    mPageArrows.Update();
    mButtonCursor.Update();
    mInfoCursor.Update();
    mItemInfo.UpdateAnims();
    mSysWin.dispatchPhase();
}

void CMCGetItemBox::draw(nw4r::lyt::DrawInfo* di) {
    if (mIsActive == 0) return;
    if (mState == ITEM_BOX_STATE_CLOSED) return;
    mItemInfo.DrawLayout(di);
    drawLayout(mLayout, di, 0, 1);
    u8 pages = mList.mPageCount ? mList.mPageCount : 1;
    if (pages > 1) mPageArrows.DrawLayout(di);
    mCursor.DrawLayout(di);
    mButtonCursor.DrawLayout(di);
    mInfoCursor.DrawLayout(di);
    mSysWin.drawLayout(di);
}

void CMCGetItemBox::term() {
    CBdat::clearEntry(2);
    CBdat::clearEntry(5);
    closeFileHandle(&mLayoutFile);
    closeFileHandle(&mIconFile);
    closeFileHandle(&mItemBdatFile);
    closeFileHandle(&mMesBdatFile);
    mIsActive = 0;
    if (mMesBdatData != nullptr) {
        mtl::MemManager::deallocate(mMesBdatData);
        mMesBdatData = nullptr;
    }
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcAccessor);
    releaseArcResourceAccessor(mIconArcAccessor);
    mArcAccessor = nullptr;
    mIconArcAccessor = nullptr;
    if (mTagProc != nullptr) {
        delete mTagProc;
        mTagProc = nullptr;
    }
    mMemRegion.deleteRegion();
    mIconMemRegion.deleteRegion();
    mCursor.cleanup();
    mPageArrows.cleanup();
    mButtonCursor.cleanup();
    mInfoCursor.cleanup();
    mItemInfo.UnloadFiles();
    mSysWin.termLayout();
}

bool CMCGetItemBox::isLoaded() {
    if (mItemInfo.IsReady() == 0) return false;
    if (mSysWin.isReady()) return mIsLoaded;
    return false;
}

bool CMCGetItemBox::isSettled() { return mIsSettled; }

bool CMCGetItemBox::isInInfo() { return mInInfo; }

void CMCGetItemBox::open(u16 itemType, CItemData* entries, u8 count) {
    if (mState != ITEM_BOX_STATE_CLOSED) return;
    mState = ITEM_BOX_STATE_OPEN;
    mIsSettled = false;
    mColumn = 0;
    mRow = -1;
    mItemInfo.Open();
    setItems(itemType, entries, count);
    mItemInfo.ShowPanes(itemType);
    CItemData* entry;
    u8 idx = (u8)(mRow * 10 + mColumn);
    CMCGetItemList* list = &mList;
    entry = list->getItem(idx);
    u16 itemNo = list->getItemNo(idx);
    mItemInfo.SetItem(itemNo, entry, 1);
    mItemInfo.SetNamedText(1, list->getName(idx));
}

void CMCGetItemBox::close() {
    if (mState != ITEM_BOX_STATE_OPENED) return;
    mState = ITEM_BOX_STATE_CLOSE_INFO;
    mIsSettled = false;
    mCursor.SetVisible(0);
    mPageArrows.SetVisible(0);
    mButtonCursor.SetVisible(0);
    mItemInfo.Close();
    playUISound(0x6);
}

// Moves in the detail grid or in the item list, whose row -1 is the button.
void CMCGetItemBox::moveUp() {
    if (mSysWin.isOpened()) return;
    if (mInInfo) {
        CItemBoxPage* page = &mItemInfo.mPage;
        s8 row = mInfoRow - 1;
        while (row != mInfoRow) {
            if (row < 0) row = 3;
            if (page->GetSkillId((u8)(mInfoColumn * 4 + row)) != 0) {
                mInfoRow = row;
                break;
            }
            row--;
        }
        nw4r::math::VEC3 cursorPos = page->GetPos((u8)(mInfoColumn * 4 + mInfoRow));
        mInfoCursor.setRootPaneTranslate(&cursorPos);
    } else {
        mRow--;
        if (mRow < -1) mRow = 2;
        moveCursor();
        showItem();
    }
    playUISound(0x1);
}

void CMCGetItemBox::moveDown() {
    if (mSysWin.isOpened()) return;
    if (mInInfo) {
        CItemBoxPage* page = &mItemInfo.mPage;
        s8 row = mInfoRow + 1;
        while (row != mInfoRow) {
            if (row >= 4) row = 0;
            if (page->GetSkillId((u8)(mInfoColumn * 4 + row)) != 0) {
                mInfoRow = row;
                break;
            }
            row++;
        }
        nw4r::math::VEC3 cursorPos = page->GetPos((u8)(mInfoColumn * 4 + mInfoRow));
        mInfoCursor.setRootPaneTranslate(&cursorPos);
    } else {
        mRow++;
        if (mRow >= 3) mRow = -1;
        moveCursor();
        showItem();
    }
    playUISound(0x1);
}

void CMCGetItemBox::moveLeft() {
    if (mSysWin.isOpened()) return;
    if (mInInfo) {
        CItemBoxPage* page = &mItemInfo.mPage;
        s8 col = mInfoColumn - 1;
        while (col != mInfoColumn) {
            if (col < 0) col = 2;
            if (page->GetSkillId((u8)(col * 4 + mInfoRow)) != 0) {
                mInfoColumn = col;
                break;
            }
            col--;
        }
        nw4r::math::VEC3 cursorPos = page->GetPos((u8)(mInfoColumn * 4 + mInfoRow));
        mInfoCursor.setRootPaneTranslate(&cursorPos);
    } else {
        if (mColumn == 0) {
            mColumn = 9;
            mRow = 0;
            prevPage();
            moveCursor();
        } else {
            mColumn--;
            if (mColumn < 0) mColumn = 9;
            moveCursor();
            showItem();
        }
    }
    playUISound(0x1);
}

void CMCGetItemBox::moveRight() {
    if (mSysWin.isOpened()) return;
    if (mInInfo) {
        CItemBoxPage* page = &mItemInfo.mPage;
        s8 col = mInfoColumn + 1;
        while (col != mInfoColumn) {
            if (col >= 3) col = 0;
            if (page->GetSkillId((u8)(col * 4 + mInfoRow)) != 0) {
                mInfoColumn = col;
                break;
            }
            col++;
        }
        nw4r::math::VEC3 cursorPos = page->GetPos((u8)(mInfoColumn * 4 + mInfoRow));
        mInfoCursor.setRootPaneTranslate(&cursorPos);
    } else {
        if (mColumn == 9) {
            mColumn = 0;
            mRow = 0;
            nextPage();
            moveCursor();
        } else {
            mColumn++;
            if (mColumn >= 10) mColumn = 0;
            moveCursor();
            showItem();
        }
    }
    playUISound(0x1);
}

void CMCGetItemBox::nextPage() {
    CMCGetItemList* list = &mList;
    list->nextPage();
    showPage();
    showItem();
    u8 pages = list->mPageCount != 0 ? list->mPageCount : 1;
    if (pages != 1) playUISound(0xa);
}

void CMCGetItemBox::prevPage() {
    CMCGetItemList* list = &mList;
    list->prevPage();
    showPage();
    showItem();
    u8 pages = list->mPageCount != 0 ? list->mPageCount : 1;
    if (pages != 1) playUISound(0xa);
}

// Closes the help window, or leaves the details for the item list.
void CMCGetItemBox::cancel() {
    if (mSysWin.isOpened()) {
        if (mSysWin.isIdle()) {
            mSysWin.close();
            mInfoCursor.SetVisible(1);
        }
    } else {
        if (mInInfo) {
            mInInfo = false;
            mCursor.SetVisible(1);
            mInfoCursor.SetVisible(0);
            playUISound(0x6);
        }
    }
}

void CMCGetItemBox::closeSysWin() {
    if (!mSysWin.isOpened()) return;
    if (!mSysWin.isIdle()) return;
    mSysWin.close();
    mInfoCursor.SetVisible(1);
}

// With the cursor on the button: 1 if the inventory has room for all items, 2 if not, else 0.
u32 CMCGetItemBox::checkTakeAll() {
    if (mState == ITEM_BOX_STATE_CLOSED) return 0;
    if (mRow == -1) {
        u32 freePlaces = (u16)CItemBlock::countEmpty(mList.mItemType);
        if (freePlaces >= mList.mCount) return 1;
        return 2;
    }
    return 0;
}

// Puts all items into the inventory.
void CMCGetItemBox::takeAll() {
    CMCGetItemList* list = &mList;
    for (u32 i = 0; (u32)(u16)i < list->mCount; i++) {
        (list->getItem((u16)i))->addToItemBlock(nullptr);
    }
}

void CMCGetItemBox::setButtonCursorVisible(u8 visible) {
    mButtonCursor.SetVisible(visible);
}

// Goes into the details of the item, or shows the help of the chosen detail.
void CMCGetItemBox::inspect() {
    if (mInInfo) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isIdle()) {
                mSysWin.close();
                mInfoCursor.SetVisible(1);
            }
        } else {
            CItemBoxPage* arr = &mItemInfo.mPage;
            u8 infoSlot = (u8)(mInfoRow + mInfoColumn * 4);
            u16 skillId = arr->GetSkillId(infoSlot);
            if ((u16)skillId != 0) {
                u8 kind = infoSlot < 0xc ? arr->mKinds[infoSlot] : 0;
                void* text;
                if (kind == ITEM_KIND_GEM) {
                    text = arr->GetSkillText(infoSlot);
                } else {
                    text = BdatGetStrByTableKey("MNU_skill",
                                        "help", skillId);
                }
                mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                mSysWin.setTexts(static_cast<char*>(text), nullptr);
                mSysWin.setButtonHelp(1);
                mSysWin.open();
                mInfoCursor.SetVisible(0);
            }
        }
    } else {
        if (mSysWin.isOpened()) return;
        u8 slot;
        CItemBoxPage* arr = &mItemInfo.mPage;
        if (arr->SelectFirstSlot()) {
            slot = arr->mSelSlot;
            mInfoColumn = 0.25f * slot;
            mInInfo = true;
            mInfoRow = slot - mInfoColumn * 4;
            mCursor.SetVisible(0);
            mInfoCursor.SetVisible(1);
            nw4r::math::VEC3 cursorPos = arr->GetPos(slot);
            mInfoCursor.setRootPaneTranslate(&cursorPos);
            playUISound(2);
        } else {
            playUISound(5);
        }
    }
}

// Row of the key help for the place of the cursor.
u32 CMCGetItemBox::getKeyHelpId() {
    if (mSysWin.isOpened()) return 0;
    if (mInInfo) return 0x36;
    return 0x39 + (mRow == -1);
}

void CMCGetItemBox::stepOpenAnim() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mLayout->SetAnimationEnable(mAnimIn, false);
        mLayout->SetAnimationEnable(mAnimInfoIn, true);
        mState = ITEM_BOX_STATE_OPEN_INFO;
    }
}

void CMCGetItemBox::stepInfoOpenAnim() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = ITEM_BOX_STATE_OPENED;
        mIsSettled = true;
        mCursor.SetVisible(1);
        mPageArrows.SetVisible(1);
        moveCursor();
    }
}

void CMCGetItemBox::stepInfoCloseAnim() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mLayout->SetAnimationEnable(mAnimInfoIn, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mState = ITEM_BOX_STATE_CLOSE;
    }
}

void CMCGetItemBox::stepCloseAnim() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIsSettled = true;
        mState = ITEM_BOX_STATE_CLOSED;
        mCursor.SetVisible(0);
    }
}

void CMCGetItemBox::checkLoaded() {
    if (mLayout == nullptr || mIconArcAccessor == nullptr || sItemMesATable == nullptr ||
        sItemMesBTable == nullptr || sSkillMesTable == nullptr) {
        return;
    }
    mIsLoaded = true;
    mIsActive = 1;
}

// Background of an item: the element of a gem or crystal, else column "icon_base".
void CMCGetItemBox::setIconBase(u32 itemNo, CItemData* entry, u8 cell) {
    CItemData* item = entry != nullptr ? entry : nullptr;
    TPLPalette* tex = nullptr;
    if (item != nullptr) {
        u32 kind = item->mWord.mKind;
        if (kind == ITEM_KIND_GEM) {
            char* name = nullptr;
            CItemImpl* inst = item->getImpl();
            u16 skillId = inst->getSkillId(item);
            u8 element = (u8)BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", (u16)skillId);
            switch (element) {
                case cf::ELEMENT_FIRE: name = MakeTplNameSysFile(0x144); break;
                case cf::ELEMENT_WATER: name = MakeTplNameSysFile(0x145); break;
                case cf::ELEMENT_ELECTRIC: name = MakeTplNameSysFile(0x146); break;
                case cf::ELEMENT_ICE: name = MakeTplNameSysFile(0x147); break;
                case cf::ELEMENT_WIND: name = MakeTplNameSysFile(0x148); break;
                case cf::ELEMENT_EARTH: name = MakeTplNameSysFile(0x149); break;
            }
            if (name != nullptr)
                tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
            else
                tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        } else if (kind == ITEM_KIND_CRYSTAL) {
            CItemImpl* inst = item->getImpl();
            u32 isCylinder = inst->isCylinder(item);
            if ((u16)isCylinder == 0) {
                if (item->isDropCrystal()) {
                    tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        MakeTplNameSysFile(0x155), nullptr);
                } else {
                    char* texName = nullptr;
                    switch ((item->mAttrBits >> 2) & 0x3F) {
                        case cf::ELEMENT_FIRE: texName = MakeTplNameSysFile(0x144); break;
                        case cf::ELEMENT_WATER: texName = MakeTplNameSysFile(0x145); break;
                        case cf::ELEMENT_ELECTRIC: texName = MakeTplNameSysFile(0x146); break;
                        case cf::ELEMENT_ICE: texName = MakeTplNameSysFile(0x147); break;
                        case cf::ELEMENT_WIND: texName = MakeTplNameSysFile(0x148); break;
                        case cf::ELEMENT_EARTH: texName = MakeTplNameSysFile(0x149); break;
                    }
                    if (texName != nullptr)
                        tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
                    else
                        tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_com00_dmy.tpl", nullptr);
                }
            } else {
                char* texName = nullptr;
                switch ((item->mAttrBits >> 2) & 0x3F) {
                    case cf::ELEMENT_FIRE: texName = MakeTplNameSysFile(0x144); break;
                    case cf::ELEMENT_WATER: texName = MakeTplNameSysFile(0x145); break;
                    case cf::ELEMENT_ELECTRIC: texName = MakeTplNameSysFile(0x146); break;
                    case cf::ELEMENT_ICE: texName = MakeTplNameSysFile(0x147); break;
                    case cf::ELEMENT_WIND: texName = MakeTplNameSysFile(0x148); break;
                    case cf::ELEMENT_EARTH: texName = MakeTplNameSysFile(0x149); break;
                }
                if (texName != nullptr)
                    tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
                else
                    tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
            }
        }
    }
    if (tex == nullptr) {
        if (itemNo != 0) {
            char* name = MakeTplNameSysFile((u16)BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon_base", itemNo));
            tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
            if (tex == nullptr)
                tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        } else {
            tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        }
    }
    if (tex != nullptr) {
        char paneName[0x20];
        sprintf(paneName, "pic_btnbs%02d", (int)(cell + 1));
        PaneSetTexPaletteByName(mLayout, paneName, tex);
    }
}

// Icon of an item: the rank of a gem or crystal, else column "icon".
void CMCGetItemBox::setIcon(u32 itemNo, CItemData* entry, u8 cell) {
    CItemData* item = entry != nullptr ? entry : nullptr;
    TPLPalette* tex = nullptr;
    if (item != nullptr) {
        u32 kind = item->mWord.mKind;
        if (kind == ITEM_KIND_GEM) {
            char* name = nullptr;
            CItemImpl* inst = item->getImpl();
            switch ((u16)inst->getRank(item)) {
                case 1: name = MakeTplNameSysFile(0x197); break;
                case 2: name = MakeTplNameSysFile(0x196); break;
                case 3: name = MakeTplNameSysFile(0x195); break;
                case 4: name = MakeTplNameSysFile(0x194); break;
                case 5: name = MakeTplNameSysFile(0x193); break;
                case 6: name = MakeTplNameSysFile(0x192); break;
            }
            if (name != nullptr)
                tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
            else
                tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        } else if (kind == ITEM_KIND_CRYSTAL) {
            CItemImpl* inst = item->getImpl();
            if ((u16)inst->isCylinder(item) == 0) {
                do {
                    if (!item->isDropCrystal()) {
                        u32 itemKind = item->mWord.mKind;
                        int isListCrystal = 0;
                        if (itemKind == ITEM_KIND_CRYSTAL && ((u32)(item->mAttrBits & 3)) == 1) isListCrystal = 1;
                        if (isListCrystal == 0 && itemKind != ITEM_KIND_CRYSTAL) break;
                    }
                    char* name = nullptr;
                    CItemImpl* inst2 = item->getImpl();
                    switch ((u16)inst2->getRank(item)) {
                        case 1: name = MakeTplNameSysFile(0x191); break;
                        case 2: name = MakeTplNameSysFile(0x190); break;
                        case 3: name = MakeTplNameSysFile(0x18f); break;
                        case 4: name = MakeTplNameSysFile(0x18e); break;
                        case 5: name = MakeTplNameSysFile(0x18d); break;
                    }
                    if (name != nullptr)
                        tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
                    else
                        tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_com00_dmy.tpl", nullptr);
                } while (0);
            } else {
                char* name = nullptr;
                CItemImpl* inst2 = item->getImpl();
                switch ((u16)inst2->getRank(item)) {
                    case 1: name = MakeTplNameSysFile(0x19c); break;
                    case 2: name = MakeTplNameSysFile(0x19b); break;
                    case 3: name = MakeTplNameSysFile(0x19a); break;
                    case 4: name = MakeTplNameSysFile(0x199); break;
                    case 5: name = MakeTplNameSysFile(0x198); break;
                }
                if (name != nullptr)
                    tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
                else
                    tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
            }
        }
    }
    if (tex == nullptr) {
        if (itemNo != 0) {
            char* name = MakeTplNameSysFile((u16)BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", itemNo));
            tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
            if (tex == nullptr)
                tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        } else {
            tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        }
    }
    if (tex != nullptr) {
        char paneName[0x20];
        sprintf(paneName, "pic_icon%02d", (int)(cell + 1));
        PaneSetTexPaletteByName(mLayout, paneName, tex);
    }
}
void CMCGetItemBox::setRankText(int rank, u32 idx) {
    char paneName[0x20];
    sprintf(paneName, "txt_num%02d", idx + 1);
    char text[0x20];
    if ((s8)rank == 0) {
        sprintf(text, "");
    } else {
        sprintf(text, "%s",
                BdatGetStrByTableKey("MNU_item", "name",
                              0x1e - ((s8)rank - 1)));
    }
    LayoutSetTextBoxText(mLayout, paneName, text, nullptr);
}

void CMCGetItemBox::setItems(u16 itemType, CItemData* entries, u8 count) {
    CMCGetItemList* list = &mList;
    list->set(itemType, entries, count);
    {
        int pages = list->mPageCount == 0 ? 1 : list->mPageCount;
        setLayoutTextBoxNumber(mLayout, "txt_pg01", (u8)pages);
    }
    if (itemType == ITEM_KIND_CRYSTAL) {
        mLayout->GetRootPane()->FindPaneByName("nul_bxbc_c", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("nul_bxbc_s", true)->SetVisible(true);
    } else {
        mLayout->GetRootPane()->FindPaneByName("nul_bxbc_c", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("nul_bxbc_s", true)->SetVisible(false);
    }
    showPage();
    showItem();
    if (mItemInfo.IsReady() != 0) {
        mItemInfo.ShowPanes(itemType);
    }
}

void CMCGetItemBox::showPage() {
    CMCGetItemList* list = &mList;
    u8 pages = list->mPageCount != 0 ? list->mPageCount : 1;
    if (pages > 1) {
        mLayout->GetRootPane()->FindPaneByName("nul_pg", true)->SetVisible(true);
        for (u8 i = 0; i < 3; i++) {
            char paneName[0x20];
            sprintf(paneName, "pic_pghole%02d", i + 1);
            mLayout->GetRootPane()->FindPaneByName(paneName, true)->SetVisible(i < pages);
        }
        setLayoutTextBoxNumber(mLayout, "txt_pg00", (u8)(list->mPage + 1));
        nw4r::lyt::Pane* pagePane = mLayout->GetRootPane()->FindPaneByName("pic_pghole_on", true);
        nw4r::math::VEC3 pos = mPageCursorPos;
        u8 page = list->mPage + 1;
        u8 unused = 3 - pages;
        pos.x += 16.0f * unused + 16.0f * (page - 1);
        pagePane->SetTranslate(pos);
    } else {
        mLayout->GetRootPane()->FindPaneByName("nul_pg", true)->SetVisible(false);
    }
    for (u8 i = 0; i < 0x1e; i++) {
        u16 itemNo = list->getItemNo(i);
        CItemData* entry = list->getItem(i);
        setIconBase(itemNo, entry, i);
        setIcon(itemNo, entry, i);
        s8 rank = list->getRank(i);
        setRankText(rank, i);
    }
}

void CMCGetItemBox::showItem() {
    CMCGetItemBox* box = this;
    s8 idx = mRow * 10 + mColumn;
    CMCGetItemList* list = &box->mList;
    LayoutSetTextBoxFmtValue(mLayout, "txt_name", list->getName((u16)idx), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_comment", list->getComment((u16)idx), mTagProc);
    if (mItemInfo.IsReady() != 0) {
        CItemData* entry = list->getItem((u16)idx);
        u16 itemNo = list->getItemNo((u16)idx);
        box->mItemInfo.SetItem(itemNo, entry, 1);
        box->mItemInfo.SetNamedText(1, list->getName((u16)idx));
    }
}

void CMCGetItemBox::moveCursor() {
    nw4r::lyt::Pane* targetPane;
    nw4r::lyt::Pane* proportionPane;
    if (mRow == -1) {
        targetPane = mLayout->GetRootPane()->FindPaneByName("nul_button00", true);
        proportionPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 buttonPos = ScalePaneWorldPos(targetPane, proportionPane, mLayout->GetRootPane());
        mButtonCursor.setRootPaneTranslate(&buttonPos);
        mButtonCursor.SetVisible(1);
        mCursor.SetVisible(0);
    } else {
        char paneName[0x20];
        sprintf(paneName, "pic_icon%02d", mColumn + mRow * 10 + 1);
        targetPane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
        proportionPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 cellPos = ScalePaneWorldPos(targetPane, proportionPane, mLayout->GetRootPane());
        mCursor.setRootPaneTranslate(&cellPos);
        mButtonCursor.SetVisible(0);
        mCursor.SetVisible(1);
    }
}

bool CMCGetItemBox::OnFileEvent(CEventFile* pEventFile) {
    if (mLayoutFile == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x20000,
                                      "CMCGetItemBox", 0);
        CLayoutRegionScope regionGuard1(&mMemRegion);

        u8* fileData = mLayoutFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mTagProc = new (CLibLayout::getAllocHandle()) CTagProcessor();

        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(fileData, "arc");

        buildLayout(&mLayout, mArcAccessor, "mf10_cry01_box01.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, mArcAccessor, "mf10_cry01_box01_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcAccessor, "mf10_cry01_box01_info_in.brlan");

        ApplyFontToTxtPanes(mLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());

        nw4r::ut::PackedFont* font = CUICfManager::getBattleFont01();
        setLayoutTextBoxFont(mLayout, "txt_pg00", font);
        setLayoutTextBoxFont(mLayout, "txt_pg01", font);

        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        for (u8 i = 1; i <= 0x1e; i++) {
            char buf[0x20];
            sprintf(buf, "txt_num%02d", i);
            setLayoutTextBoxFont(mLayout, buf, battleFont02);
        }
        setLayoutTextBoxFont(mLayout, "txt_buyvalue02", battleFont02);

        mLayout->SetAnimationEnable(mAnimInfoIn, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mLayout->Animate();

        nw4r::lyt::Pane* tagPane =
            mLayout->GetRootPane()->FindPaneByName("txt_comment", true);
        if (tagPane != nullptr)
            ((nw4r::lyt::TextBox*)tagPane)->SetTagProcessor(mTagProc);

        char* buttonText = BdatGetStrByTableKey("MNU_sysmes", "name", 6);
        LayoutSetTextBoxFmtValue(mLayout, "txt_button00", buttonText, nullptr);

        nw4r::lyt::Pane* curPane =
            mLayout->GetRootPane()->FindPaneByName("pic_pghole03", true);
        mPageCursorPos = curPane->GetTranslate();

        mCursor = CCur07(mArcAccessor);
        mCursor.initLayout();

        mPageArrows = CCur09(mArcAccessor);
        mPageArrows.initLayout();

        mPageArrows.SetTwoPanes(
            nw4r::math::VEC3(371.0f, -51.0f, 0.0f),
            nw4r::math::VEC3(-58.0f, -51.0f, 0.0f));

        mButtonCursor = CCur16(mArcAccessor);
        mButtonCursor.initLayout();

        mInfoCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mInfoCursor.initLayout();

        checkLoaded();
        mLayoutFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    } else if (mIconFile == pEventFile->mFileHandle) {
        mIconMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100,
                                      "CMCGetItemBoxTex", 0);
        CLayoutRegionScope regionGuard2(&mIconMemRegion);

        u8* fileData = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mIconArcAccessor = CLibLayout::createArcResourceAccessor();
        mIconArcAccessor->Attach(fileData, "arc");
        checkLoaded();
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    } else if (mItemBdatFile == pEventFile->mFileHandle) {
        u8* fileData = mItemBdatFile->getData();
        if (CBdat::getInstance()->getFP("MNU_item_mes_a") == nullptr) {
            CBdat::setBdatEntry(2, fileData);
        }
        sItemMesATable = CBdat::getInstance()->getFP("MNU_item_mes_a");
        sItemMesBTable = CBdat::getInstance()->getFP("MNU_item_mes_b");
        checkLoaded();
        mItemBdatFile = nullptr;
        return true;
    } else if (mMesBdatFile == pEventFile->mFileHandle) {
        mMesBdatData = mMesBdatFile->getData();
        if (CBdat::getInstance()->getFP("MNU_skill") == nullptr) {
            CBdat::setBdatEntry(5, mMesBdatData);
        }
        sSkillMesTable = CBdat::getInstance()->getFP("MNU_skill");
        checkLoaded();
        mMesBdatFile = nullptr;
        return true;
    }

    return false;
}

