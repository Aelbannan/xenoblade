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
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

namespace nw4r { namespace lyt { class AnimTransform; } }

#include "kyoshin/CTagProcessor.hpp"

BdatHeader* sCrystalItemTable = nullptr;
BdatHeader* sCrystalMesTable = nullptr;
BdatHeader* sItemMesTable = nullptr;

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
        CItemData* e = &mItems[(u16)i];
        if (e != nullptr) {
            if (mItemType == (int)((e->mBits >> 16) & 0xF)) {
                u16 c = mCount;
                mCount = c + 1;
                mIndices[c].value = i;
            }
        }
    }
    // Rounded up
    f32 v = (f32)mCount / 30.0f;
    s32 t = (s32)v;
    f32 frac = v - (f32)t;
    if (0.0f != frac) t++;
    mPageCount = (u8)t;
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

u16 CMCGetItemList::getItemId(u32 index) {
    if (mItems == nullptr) return 0;
    u16 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        s16 off = mIndices[idx].value;
        CItemData* p = mItems + off;
        if (p != nullptr) {
            return p->mBits >> 20;
        }
    }
    return 0;
}

CItemData* CMCGetItemList::getItem(u32 index) {
    if (mItems == nullptr) return nullptr;
    u32 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        s16 off = mIndices[(u16)idx].value;
        CItemData* p = mItems + off;
        if (p != nullptr) return p;
    }
    return nullptr;
}

s8 CMCGetItemList::getRank(u32 index) {
    if (mItems == nullptr) return 0;
    u16 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        CItemData* p = mItems + mIndices[idx].value;
        if (p != nullptr) {
            CItemImpl* inst = p->getImpl();
            u32 r = inst->getRank(p);
            return (s8)(u16)r;
        }
    }
    return 0;
}

char* CMCGetItemList::getName(u16 index) {
    if (mItems == nullptr) return nullptr;
    u16 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        CItemData* p = mItems + mIndices[idx].value;
        if (p != nullptr) {
            mName.format("%s", p->getImpl()->getName(p));
            if (mItemType == ITEM_KIND_GEM) {
                // Gems get their rank's name appended.
                u8 rank = p->getImpl()->getRank(p);
                char* rankName = BdatTouchStringCell("MNU_item", "name", 0x1e - (rank - 1));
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
    CItemData* p = mItems + mIndices[idx].value;
    if (p != nullptr) {
    if (p->IsKind9State2() != 0) {
        u32 v = p->getImpl()->getDropRow(p);
        char* s = BdatGetPtrDirect(::cf::CfBdat::spItmDropCrystalListFileData, "comment", (u16)v);
        mComment.format("%s", s);
    } else if (p->IsKind9State3()) {
        char* s = BdatTouchStringCell("MNU_item", "name", 0x9c);
        mComment.format("%s", s);
    } else {
    u16 itemId = p->mBits >> 20;
    if (mItemType == ITEM_KIND_GEM) {
        // The caption of a gem's skill: "$1" is the value, "$2" the percent of its rank.
        BdatHeader* skills = ::cf::CfBdat::spBtlSkillListFileData;
        u16 skill = p->getImpl()->getSkillId(p);
        u8 rank = p->getImpl()->getRank(p);
        ml::FixStr<128> text(false);
        char buf[0x20];
        sprintf(buf, "%d", p->getImpl()->getSkillValue(p));
        u8 fmt = BdatGetU8Direct(skills, "rvs_type", (u16)skill);
        mComment.format("%s", BdatGetPtrDirect(skills, "rvs_caption", (u16)skill));
        text = mComment;
        u8 spaced = IsPercentSpacedLanguage();
        char* scan = text.mString;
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
                // Put the text in place of the tag.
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
        mComment = text;
    } else {
        // Everything else has its own help text.
        BdatHeader* tbl2 = sCrystalMesTable;
        if ((mItemType >= ITEM_KIND_HEAD && mItemType <= ITEM_KIND_CRYSTAL) || mItemType == ITEM_KIND_WEAPON) tbl2 = sCrystalItemTable;
        u16 n = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "comment", itemId);
        mComment.format("%s", BdatGetPtrDirect(tbl2, "comment", n));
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
      mIsLoaded(0),
      mIsSettled(1),
      mCursor(nullptr),
      mPageArrows(nullptr),
      mButtonCursor(nullptr),
      mInfoCursor(nullptr),
      mSysWin(0),
      mItemInfo(0, 0),
      mRow(0),
      mColumn(0),
      mInInfo(0),
      mInfoRow(0),
      mInfoColumn(0) {
    mItemInfo = CItemBoxInfo(0, 0);

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);

    sCrystalItemTable = nullptr;
    sCrystalMesTable = nullptr;
    sItemMesTable = nullptr;
    mList = CMCGetItemList();
}

CMCGetItemBox::~CMCGetItemBox() {}

void CMCGetItemBox::loadFiles() {
    mLayoutFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "menu/jp/McGetItemBox.arc", this, 0, 0);
    mIconFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "menu/jp/tpl/ItemIcon.arc", this, 0, 0);
    mItemBdatFile = CDeviceFile::readCommonArchiveFile(KyoshinHeap::getMenuBdatBuffer(),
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

int CMCGetItemBox::isLoaded() {
    if (mItemInfo.GetState() == 0) return 0;
    if (mSysWin.isReady() != 0) return mIsLoaded;
    return 0;
}

int CMCGetItemBox::isSettled() { return mIsSettled; }

int CMCGetItemBox::isInInfo() { return mInInfo; }

void CMCGetItemBox::open(u16 itemType, CItemData* entries, u8 count) {
    if (mState != ITEM_BOX_STATE_CLOSED) return;
    mState = ITEM_BOX_STATE_OPEN;
    mIsSettled = 0;
    mRow = 0;
    mColumn = -1;
    mItemInfo.Open();
    setItems(itemType, entries, count);
    mItemInfo.HidePanes(itemType);
    CItemData* entry;
    u8 idx = (u8)(mColumn * 10 + mRow);
    CMCGetItemList* sub = &mList;
    entry = sub->getItem(idx);
    u16 iconId = sub->getItemId(idx);
    mItemInfo.SetItem(iconId, entry, 1);
    mItemInfo.SetNamedText(1, sub->getName(idx));
}

void CMCGetItemBox::close() {
    if (mState != ITEM_BOX_STATE_OPENED) return;
    mState = ITEM_BOX_STATE_CLOSE_INFO;
    mIsSettled = 0;
    mCursor.SetVisible(0);
    mPageArrows.SetVisible(0);
    mButtonCursor.SetVisible(0);
    mItemInfo.Close();
    playUISound(0x6);
}

// Moves in the detail grid or in the item list, whose column -1 is the button.
void CMCGetItemBox::moveLeft() {
    if (mSysWin.isOpened() != 0) return;
    if (mInInfo != 0) {
        CItemBoxPage* arr = &mItemInfo.mPage;
        s8 idx = mInfoColumn - 1;
        while (idx != mInfoColumn) {
            if (idx < 0) idx = 3;
            if (arr->GetItemId((u8)(mInfoRow * 4 + idx)) != 0) {
                mInfoColumn = idx;
                break;
            }
            idx--;
        }
        nw4r::math::VEC3 cursorPos = arr->GetPos((u8)(mInfoRow * 4 + mInfoColumn));
        mInfoCursor.setRootPaneTranslate(&cursorPos);
    } else {
        mColumn--;
        if (mColumn < -1) mColumn = 2;
        moveCursor();
        showItem();
    }
    playUISound(0x1);
}

void CMCGetItemBox::moveRight() {
    if (mSysWin.isOpened() != 0) return;
    if (mInInfo != 0) {
        CItemBoxPage* arr = &mItemInfo.mPage;
        s8 idx = mInfoColumn + 1;
        while (idx != mInfoColumn) {
            if (idx >= 4) idx = 0;
            if (arr->GetItemId((u8)(mInfoRow * 4 + idx)) != 0) {
                mInfoColumn = idx;
                break;
            }
            idx++;
        }
        nw4r::math::VEC3 cursorPos = arr->GetPos((u8)(mInfoRow * 4 + mInfoColumn));
        mInfoCursor.setRootPaneTranslate(&cursorPos);
    } else {
        mColumn++;
        if (mColumn >= 3) mColumn = -1;
        moveCursor();
        showItem();
    }
    playUISound(0x1);
}

void CMCGetItemBox::moveUp() {
    if (mSysWin.isOpened() != 0) return;
    if (mInInfo != 0) {
        CItemBoxPage* arr = &mItemInfo.mPage;
        s8 idx = mInfoRow - 1;
        while (idx != mInfoRow) {
            if (idx < 0) idx = 2;
            if (arr->GetItemId((u8)(idx * 4 + mInfoColumn)) != 0) {
                mInfoRow = idx;
                break;
            }
            idx--;
        }
        nw4r::math::VEC3 cursorPos = arr->GetPos((u8)(mInfoRow * 4 + mInfoColumn));
        mInfoCursor.setRootPaneTranslate(&cursorPos);
    } else {
        if (mRow == 0) {
            mRow = 9;
            mColumn = 0;
            prevPage();
            moveCursor();
        } else {
            mRow--;
            if (mRow < 0) mRow = 9;
            moveCursor();
            showItem();
        }
    }
    playUISound(0x1);
}

void CMCGetItemBox::moveDown() {
    if (mSysWin.isOpened() != 0) return;
    if (mInInfo != 0) {
        CItemBoxPage* arr = &mItemInfo.mPage;
        s8 idx = mInfoRow + 1;
        while (idx != mInfoRow) {
            if (idx >= 3) idx = 0;
            if (arr->GetItemId((u8)(idx * 4 + mInfoColumn)) != 0) {
                mInfoRow = idx;
                break;
            }
            idx++;
        }
        nw4r::math::VEC3 cursorPos = arr->GetPos((u8)(mInfoRow * 4 + mInfoColumn));
        mInfoCursor.setRootPaneTranslate(&cursorPos);
    } else {
        if (mRow == 9) {
            mRow = 0;
            mColumn = 0;
            nextPage();
            moveCursor();
        } else {
            mRow++;
            if (mRow >= 10) mRow = 0;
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
    u8 lim = list->mPageCount != 0 ? list->mPageCount : 1;
    if (lim != 1) playUISound(0xa);
}

void CMCGetItemBox::prevPage() {
    CMCGetItemList* list = &mList;
    list->prevPage();
    showPage();
    showItem();
    u8 lim = list->mPageCount != 0 ? list->mPageCount : 1;
    if (lim != 1) playUISound(0xa);
}

// Closes the help window, or leaves the details for the item list.
void CMCGetItemBox::cancel() {
    if (mSysWin.isOpened() != 0) {
        if (mSysWin.isIdle() != 0) {
            mSysWin.close();
            mInfoCursor.SetVisible(1);
        }
    } else {
        if (mInInfo != 0) {
            mInInfo = 0;
            mCursor.SetVisible(1);
            mInfoCursor.SetVisible(0);
            playUISound(0x6);
        }
    }
}

void CMCGetItemBox::closeSysWin() {
    if (mSysWin.isOpened() == 0) return;
    if (mSysWin.isIdle() == 0) return;
    mSysWin.close();
    mInfoCursor.SetVisible(1);
}

// With the cursor on the button: 1 if the inventory has room for all items, 2 if not, else 0.
u32 CMCGetItemBox::checkTakeAll() {
    if (mState == ITEM_BOX_STATE_CLOSED) return 0;
    if (mColumn == -1) {
        u32 v = (u16)CItemBlock::countEmpty(mList.mItemType);
        if (v >= mList.mCount) return 1;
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
    if (mInInfo != 0) {
        if (mSysWin.isOpened() != 0) {
            if (mSysWin.isIdle() != 0) {
                mSysWin.close();
                mInfoCursor.SetVisible(1);
            }
        } else {
            CItemBoxPage* arr = &mItemInfo.mPage;
            u8 combined = (u8)(mInfoColumn + mInfoRow * 4);
            u16 r = arr->GetItemId(combined);
            if ((u16)r != 0) {
                u8 v = combined < 0xc ? arr->mKinds[combined] : 0;
                void* res;
                if (v == 3) {
                    res = arr->GetItemName(combined);
                } else {
                    res = BdatTouchStringCell("MNU_skill",
                                        "help", r);
                }
                mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                mSysWin.setKindContent(static_cast<char*>(res), nullptr);
                mSysWin.applyKind(1);
                mSysWin.open();
                mInfoCursor.SetVisible(0);
            }
        }
    } else {
        if (mSysWin.isOpened() != 0) return;
        u8 v;
        CItemBoxPage* arr = &mItemInfo.mPage;
        if (arr->SelectFirstSlot()) {
            v = arr->mSelSlot;
            mInfoRow = 0.25f * v;
            mInInfo = 1;
            mInfoColumn = v - mInfoRow * 4;
            mCursor.SetVisible(0);
            mInfoCursor.SetVisible(1);
            nw4r::math::VEC3 cursorPos = arr->GetPos(v);
            mInfoCursor.setRootPaneTranslate(&cursorPos);
            playUISound(2);
        } else {
            playUISound(5);
        }
    }
}

// Row of the key help for the place of the cursor.
u32 CMCGetItemBox::getKeyHelpId() {
    if (mSysWin.isOpened() != 0) return 0;
    if (mInInfo != 0) return 0x36;
    return 0x39 + (mColumn == -1);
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
        mIsSettled = 1;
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
        mIsSettled = 1;
        mState = ITEM_BOX_STATE_CLOSED;
        mCursor.SetVisible(0);
    }
}

void CMCGetItemBox::checkLoaded() {
    if (mLayout == nullptr || mIconArcAccessor == nullptr || sCrystalItemTable == nullptr ||
        sCrystalMesTable == nullptr || sItemMesTable == nullptr) {
        return;
    }
    mIsLoaded = 1;
    mIsActive = 1;
}

// Background of an item: the element of a gem or crystal, else column "icon_base".
void CMCGetItemBox::setIconBase(u32 idx, CItemData* entry, u8 n) {
    CItemData* e = entry != nullptr ? entry : nullptr;
    TPLPalette* tex = nullptr;
    if (e != nullptr) {
        u32 type = (e->mBits >> 16) & 0xF;
        if (type == ITEM_KIND_GEM) {
            char* name = nullptr;
            CItemImpl* inst = e->getImpl();
            u16 k = inst->getSkillId(e);
            u8 r = (u8)BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", (u16)k);
            switch (r) {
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
        } else if (type == ITEM_KIND_CRYSTAL) {
            CItemImpl* inst = e->getImpl();
            u32 cnt = inst->isCylinder(e);
            if ((u16)cnt == 0) {
                if (e->IsKind9State2() != 0) {
                    tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        MakeTplNameSysFile(0x155), nullptr);
                } else {
                    char* s = nullptr;
                    switch ((e->mAttrBits >> 2) & 0x3F) {
                        case cf::ELEMENT_FIRE: s = MakeTplNameSysFile(0x144); break;
                        case cf::ELEMENT_WATER: s = MakeTplNameSysFile(0x145); break;
                        case cf::ELEMENT_ELECTRIC: s = MakeTplNameSysFile(0x146); break;
                        case cf::ELEMENT_ICE: s = MakeTplNameSysFile(0x147); break;
                        case cf::ELEMENT_WIND: s = MakeTplNameSysFile(0x148); break;
                        case cf::ELEMENT_EARTH: s = MakeTplNameSysFile(0x149); break;
                    }
                    if (s != nullptr)
                        tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, s, nullptr);
                    else
                        tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_com00_dmy.tpl", nullptr);
                }
            } else {
                char* s = nullptr;
                switch ((e->mAttrBits >> 2) & 0x3F) {
                    case cf::ELEMENT_FIRE: s = MakeTplNameSysFile(0x144); break;
                    case cf::ELEMENT_WATER: s = MakeTplNameSysFile(0x145); break;
                    case cf::ELEMENT_ELECTRIC: s = MakeTplNameSysFile(0x146); break;
                    case cf::ELEMENT_ICE: s = MakeTplNameSysFile(0x147); break;
                    case cf::ELEMENT_WIND: s = MakeTplNameSysFile(0x148); break;
                    case cf::ELEMENT_EARTH: s = MakeTplNameSysFile(0x149); break;
                }
                if (s != nullptr)
                    tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, s, nullptr);
                else
                    tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
            }
        }
    }
    if (tex == nullptr) {
        if (idx != 0) {
            char* name = MakeTplNameSysFile((u16)BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon_base", idx));
            tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
            if (tex == nullptr)
                tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        } else {
            tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        }
    }
    if (tex != nullptr) {
        char buf[0x20];
        sprintf(buf, "pic_btnbs%02d", (int)(n + 1));
        PaneSetTexPaletteByName(mLayout, buf, tex);
    }
}

// Icon of an item: the rank of a gem or crystal, else column "icon".
void CMCGetItemBox::setIcon(u32 idx, CItemData* entry, u8 n) {
    CItemData* e = entry != nullptr ? entry : nullptr;
    TPLPalette* tex = nullptr;
    if (e != nullptr) {
        u32 type = (e->mBits >> 16) & 0xF;
        if (type == ITEM_KIND_GEM) {
            char* name = nullptr;
            CItemImpl* inst = e->getImpl();
            switch ((u16)inst->getRank(e)) {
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
        } else if (type == ITEM_KIND_CRYSTAL) {
            CItemImpl* inst = e->getImpl();
            if ((u16)inst->isCylinder(e) == 0) {
                do {
                    if (e->IsKind9State2() == 0) {
                        u32 ex = (e->mBits >> 16) & 0xF;
                        int f = 0;
                        if (ex == 9 && ((u32)(e->mAttrBits & 3)) == 1) f = 1;
                        if (f == 0 && ex != 9) break;
                    }
                    char* name = nullptr;
                    CItemImpl* inst2 = e->getImpl();
                    switch ((u16)inst2->getRank(e)) {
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
                CItemImpl* inst2 = e->getImpl();
                switch ((u16)inst2->getRank(e)) {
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
        if (idx != 0) {
            char* name = MakeTplNameSysFile((u16)BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", idx));
            tex = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr);
            if (tex == nullptr)
                tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        } else {
            tex = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
        }
    }
    if (tex != nullptr) {
        char buf[0x20];
        sprintf(buf, "pic_icon%02d", (int)(n + 1));
        PaneSetTexPaletteByName(mLayout, buf, tex);
    }
}
void CMCGetItemBox::setRankText(int rank, u32 idx) {
    char buf1[0x20];
    sprintf(buf1, "txt_num%02d", idx + 1);
    char buf2[0x20];
    if ((s8)rank == 0) {
        sprintf(buf2, "");
    } else {
        sprintf(buf2, "%s",
                BdatTouchStringCell("MNU_item", "name",
                              0x1e - ((s8)rank - 1)));
    }
    LayoutSetTextBoxText(mLayout, buf1, buf2, nullptr);
}

void CMCGetItemBox::setItems(u16 itemType, CItemData* entries, u8 count) {
    CMCGetItemList* sub = &mList;
    sub->set(itemType, entries, count);
    {
        int count = sub->mPageCount == 0 ? 1 : sub->mPageCount;
        setLayoutTextBoxNumber(mLayout, "txt_pg01", (u8)count);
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
    if (mItemInfo.GetState() != 0) {
        mItemInfo.HidePanes(itemType);
    }
}

void CMCGetItemBox::showPage() {
    CMCGetItemList* sub = &mList;
    u8 count = sub->mPageCount != 0 ? sub->mPageCount : 1;
    if (count > 1) {
        mLayout->GetRootPane()->FindPaneByName("nul_pg", true)->SetVisible(true);
        for (u8 i = 0; i < 3; i++) {
            char buf[0x20];
            sprintf(buf, "pic_pghole%02d", i + 1);
            mLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(i < count);
        }
        setLayoutTextBoxNumber(mLayout, "txt_pg00", (u8)(sub->mPage + 1));
        nw4r::lyt::Pane* pagePane = mLayout->GetRootPane()->FindPaneByName("pic_pghole_on", true);
        nw4r::math::VEC3 pos = mPageCursorPos;
        u8 page = sub->mPage + 1;
        u8 unused = 3 - count;
        pos.x += 16.0f * unused + 16.0f * (page - 1);
        pagePane->SetTranslate(pos);
    } else {
        mLayout->GetRootPane()->FindPaneByName("nul_pg", true)->SetVisible(false);
    }
    for (u8 i = 0; i < 0x1e; i++) {
        u16 icon = sub->getItemId(i);
        CItemData* entry = sub->getItem(i);
        setIconBase(icon, entry, i);
        setIcon(icon, entry, i);
        s8 kind = sub->getRank(i);
        setRankText(kind, i);
    }
}

void CMCGetItemBox::showItem() {
    CMCGetItemBox* box_ = this;
    s8 idx = mColumn * 10 + mRow;
    CMCGetItemList* sub = &box_->mList;
    LayoutSetTextBoxFmtValue(mLayout, "txt_name", sub->getName((u16)idx), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_comment", sub->getComment((u16)idx), mTagProc);
    if (mItemInfo.GetState() != 0) {
        CItemData* entry = sub->getItem((u16)idx);
        u16 iconId = sub->getItemId((u16)idx);
        box_->mItemInfo.SetItem(iconId, entry, 1);
        box_->mItemInfo.SetNamedText(1, sub->getName((u16)idx));
    }
}

void CMCGetItemBox::moveCursor() {
    nw4r::lyt::Pane* targetPane;
    nw4r::lyt::Pane* proportionPane;
    if (mColumn == -1) {
        targetPane = mLayout->GetRootPane()->FindPaneByName("nul_button00", true);
        proportionPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 posIf = ScalePaneWorldPos(targetPane, proportionPane, mLayout->GetRootPane());
        mButtonCursor.setRootPaneTranslate(&posIf);
        mButtonCursor.SetVisible(1);
        mCursor.SetVisible(0);
    } else {
        char nameBuf[0x20];
        sprintf(nameBuf, "pic_icon%02d", mRow + mColumn * 10 + 1);
        targetPane = mLayout->GetRootPane()->FindPaneByName(nameBuf, true);
        proportionPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 posElse = ScalePaneWorldPos(targetPane, proportionPane, mLayout->GetRootPane());
        mCursor.setRootPaneTranslate(&posElse);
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

        char* buttonText = BdatTouchStringCell("MNU_sysmes", "name", 6);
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
        sCrystalItemTable = CBdat::getInstance()->getFP("MNU_item_mes_a");
        sCrystalMesTable = CBdat::getInstance()->getFP("MNU_item_mes_b");
        checkLoaded();
        mItemBdatFile = nullptr;
        return true;
    } else if (mMesBdatFile == pEventFile->mFileHandle) {
        mMesBdatData = mMesBdatFile->getData();
        if (CBdat::getInstance()->getFP("MNU_skill") == nullptr) {
            CBdat::setBdatEntry(5, mMesBdatData);
        }
        sItemMesTable = CBdat::getInstance()->getFP("MNU_skill");
        checkLoaded();
        mMesBdatFile = nullptr;
        return true;
    }

    return false;
}

