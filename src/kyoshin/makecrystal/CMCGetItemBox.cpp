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

namespace nw4r { namespace lyt { class AnimTransform; } }

#include "kyoshin/CTagProcessor.hpp"

BdatHeader* sCrystalItemTable = 0;
BdatHeader* sCrystalMesTable = 0;
BdatHeader* sItemMesTable = 0;

#include "kyoshin/KyoshinHeap.hpp"
CMCGetItemList::CMCGetItemList()
    : mCount(0), mItemType(0), mPageCount(0), mPage(0), mItems(0), mItemCount(0) {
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
        if (e != 0) {
            if (mItemType == (int)((e->field_00 >> 16) & 0xF)) {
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
    CItemData* base = mItems;
    if (base == 0) return 0;
    u16 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        s16 off = mIndices[idx].value;
        CItemData* p = base + off;
        if (p != 0) {
            return p->field_00 >> 20;
        }
    }
    return 0;
}

CItemData* CMCGetItemList::getItem(u32 index) {
    CItemData* base = mItems;
    if (base == 0) return 0;
    u32 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        s16 off = mIndices[(u16)idx].value;
        CItemData* p = base + off;
        if (p != 0) return p;
    }
    return 0;
}

s8 CMCGetItemList::getRank(u32 index) {
    CItemData* base = mItems;
    if (base == 0) return 0;
    u16 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        CItemData* p = base + mIndices[idx].value;
        if (p != 0) {
            CItemImpl* inst = CItem_initItemImplInstances(p);
            u32 r = inst->getRank(p);
            return (s8)(u16)r;
        }
    }
    return 0;
}

char* CMCGetItemList::getName(u16 index) {
    CItemData* base = mItems;
    if (base == 0) return 0;
    u16 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
        CItemData* p = base + mIndices[idx].value;
        if (p != 0) {
            mName.format("%s", CItem_initItemImplInstances(p)->getName(p));
            if (mItemType == 3) {
                // Gems get their rank's name appended.
                u8 rank = CItem_initItemImplInstances(p)->getRank(p);
                char* rankName = BdatTouchStringCell("MNU_item", "name", 0x1e - (rank - 1));
                ml::FixStr<64> name = mName;
                mName.format("%s%s", name.mString, rankName);
            }
            return mName.mString;
        }
    }
    return 0;
}

// Help text of an item. Gems use the caption of their skill with the "$1" and "$2" tags expanded
// (Shift-JIS lead bytes are stepped over in pairs).
char* CMCGetItemList::getComment(u16 index) {
    CItemData* base = mItems;
    if (base == 0) return 0;
    u16 idx = (u16)(index + mPage * 30);
    if (idx < mCount) {
    CItemData* p = base + mIndices[idx].value;
    if (p != 0) {
    if (p->IsKind9State2() != 0) {
        u32 v = CItem_initItemImplInstances(p)->getDropRow(p);
        char* s = BdatGetPtrDirect((void*)::cf::CfBdat::spItmDropCrystalListFileData, "comment", (u16)v);
        mComment.format("%s", s);
    } else if ((p)->IsKind9State3()) {
        char* s = BdatTouchStringCell("MNU_item", "name", 0x9c);
        mComment.format("%s", s);
    } else {
    u16 itemId = p->field_00 >> 20;
    if (mItemType == 3) {
        // Gem: the skill caption's "$1"/"$2" tags expand to the gem's value
        // and its rank's percent column.
        BdatHeader* skills = ::cf::CfBdat::spBtlSkillListFileData;
        u16 skill = CItem_initItemImplInstances(p)->getSkillId(p);
        u8 rank = CItem_initItemImplInstances(p)->getRank(p);
        ml::FixStr<128> text(false);
        char tailBuf[0x80];
        char buf[0x20];
        char tmp[0x20];
        sprintf(buf, "%d", CItem_initItemImplInstances(p)->getSkillValue(p));
        u8 fmt = BdatGetU8Direct(skills, "rvs_type", (u16)skill);
        mComment.format("%s", BdatGetPtrDirect(skills, "rvs_caption", (u16)skill));
        text = mComment;
        u8 spaced = IsPercentSpacedLanguage();
        char* scan = text.mString;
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
        mComment = text;
    } else {
        // Non-gem slot: pick the text table by item type, then format.
        BdatHeader* tbl2 = sCrystalMesTable;
        if ((mItemType >= 4 && mItemType <= 9) || mItemType == 2) tbl2 = sCrystalItemTable;
        u16 n = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "comment", itemId);
        mComment.format("%s", BdatGetPtrDirect(tbl2, "comment", n));
    }
    }
    return mComment.mString;
    }
    }
    return 0;
}

CMCGetItemBox::CMCGetItemBox()
    : mMemRegion(),
      mIconMemRegion(),
      mLayoutFile(0),
      mIconFile(0),
      mItemBdatFile(0),
      mMesBdatFile(0),
      mMesBdatData(0),
      mArcAccessor(0),
      mIconArcAccessor(0),
      mLayout(0),
      mAnimIn(0),
      mAnimInfoIn(0),
      mIsActive(0),
      mState(ITEM_BOX_STATE_CLOSED),
      mTagProc(0),
      mIsLoaded(0),
      mIsSettled(1),
      mCursor(0),
      mPageArrows(0),
      mButtonCursor(0),
      mInfoCursor(0),
      mSysWin(0),
      mItemInfo(0, 0),
      mRow(0),
      mColumn(0),
      mInInfo(0),
      mInfoRow(0),
      mInfoColumn(0) {
    mItemInfo = CItemBoxInfo(0, 0);

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);

    sCrystalItemTable = 0;
    sCrystalMesTable = 0;
    sItemMesTable = 0;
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
    if (mMesBdatData != 0) {
        mtl::MemManager::deallocate(mMesBdatData);
        mMesBdatData = 0;
    }
    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }
    releaseArcResourceAccessor(mArcAccessor);
    releaseArcResourceAccessor(mIconArcAccessor);
    CTagProcessor* o = mTagProc;
    mArcAccessor = 0;
    mIconArcAccessor = 0;
    if (o != 0) {
        delete o;
        mTagProc = 0;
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
    u8 idx;
    CMCGetItemList* sub;
    idx = (u8)(mColumn * 10 + mRow);
    sub = &mList;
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
        nw4r::math::VEC3 tmp = arr->GetPos((u8)(mInfoRow * 4 + mInfoColumn));
        mInfoCursor.setRootPaneTranslate(&tmp);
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
        nw4r::math::VEC3 tmp = arr->GetPos((u8)(mInfoRow * 4 + mInfoColumn));
        mInfoCursor.setRootPaneTranslate(&tmp);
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
        nw4r::math::VEC3 tmp = arr->GetPos((u8)(mInfoRow * 4 + mInfoColumn));
        mInfoCursor.setRootPaneTranslate(&tmp);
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
        nw4r::math::VEC3 tmp = arr->GetPos((u8)(mInfoRow * 4 + mInfoColumn));
        mInfoCursor.setRootPaneTranslate(&tmp);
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
    CMCGetItemList* x = &mList;
    x->nextPage();
    showPage();
    showItem();
    u8 lim = x->mPageCount != 0 ? x->mPageCount : 1;
    if (lim != 1) playUISound(0xa);
}

void CMCGetItemBox::prevPage() {
    CMCGetItemList* x = &mList;
    x->prevPage();
    showPage();
    showItem();
    u8 lim = x->mPageCount != 0 ? x->mPageCount : 1;
    if (lim != 1) playUISound(0xa);
}

// Closes the help window, or leaves the details for the item list.
void CMCGetItemBox::cancel() {
    if (mSysWin.isOpened() != 0) {
        if (mSysWin.isActive() != 0) {
            mSysWin.advancePhase3();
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
    if (mSysWin.isActive() == 0) return;
    mSysWin.advancePhase3();
    mInfoCursor.SetVisible(1);
}

// With the cursor on the button: 1 if the inventory has room for all items, 2 if not, else 0.
u32 CMCGetItemBox::checkTakeAll() {
    if (mState == ITEM_BOX_STATE_CLOSED) return 0;
    if (mColumn == -1) {
        u32 v = (u16)CItemBlock_countEmpty(mList.mItemType);
        u32 count = mList.mCount;
        if (v >= count) return 1;
        return 2;
    }
    return 0;
}

// Puts all items into the inventory.
void CMCGetItemBox::takeAll() {
    CMCGetItemList* x = &mList;
    for (u32 i = 0; (u32)(u16)i < x->mCount; i++) {
        (x->getItem((u16)i))->lookupOrAlloc(0);
    }
}

void CMCGetItemBox::setButtonCursorVisible(u8 visible) {
    mButtonCursor.SetVisible(visible);
}

// Goes into the details of the item, or shows the help of the chosen detail.
void CMCGetItemBox::inspect() {
    if (mInInfo != 0) {
        if (mSysWin.isOpened() != 0) {
            if (mSysWin.isActive() != 0) {
                mSysWin.advancePhase3();
                mInfoCursor.SetVisible(1);
            }
        } else {
            CItemBoxPage* arr = &mItemInfo.mPage;
            u8 combined = (u8)(mInfoColumn + mInfoRow * 4);
            u16 r = arr->GetItemId(combined);
            if ((u16)r != 0) {
                u8 v = combined < 0xc ? arr->mBytesA8[combined] : 0;
                void* res;
                if (v == 3) {
                    res = arr->GetItemName(combined);
                } else {
                    res = BdatTouchStringCell("MNU_skill",
                                        "help", r);
                }
                mSysWin.switchKindPane(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);
                mSysWin.setKindContent(reinterpret_cast<char*>(res), 0);
                mSysWin.applyKind(1);
                mSysWin.openPhase1();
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
            nw4r::math::VEC3 tmp = arr->GetPos(v);
            mInfoCursor.setRootPaneTranslate(&tmp);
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
    if (mLayout == 0 || mIconArcAccessor == 0 || sCrystalItemTable == 0 ||
        sCrystalMesTable == 0 || sItemMesTable == 0) {
        return;
    }
    mIsLoaded = 1;
    mIsActive = 1;
}

// Background of an item: the element of a gem or crystal, else column "icon_base".
void CMCGetItemBox::setIconBase(u32 idx, CItemData* entry, u8 n) {
    CItemData* e = entry != 0 ? entry : 0;
    TPLPalette* h = 0;
    if (e != 0) {
        u32 type = (e->field_00 >> 16) & 0xF;
        if (type == 3) {
            char* name = 0;
            CItemImpl* inst = CItem_initItemImplInstances(e);
            u16 k = inst->getSkillId(e);
            u8 r = (u8)BdatGetU8Direct((const void*)::cf::CfBdat::spBtlSkillListFileData, "atr_type", (u16)k);
            switch (r) {
                case 4: name = MakeTplNameSysFile(0x144); break;
                case 5: name = MakeTplNameSysFile(0x145); break;
                case 6: name = MakeTplNameSysFile(0x146); break;
                case 7: name = MakeTplNameSysFile(0x147); break;
                case 8: name = MakeTplNameSysFile(0x148); break;
                case 9: name = MakeTplNameSysFile(0x149); break;
            }
            if (name != 0)
                h = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0);
            else
                h = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
        } else if (type == 9) {
            CItemImpl* inst = CItem_initItemImplInstances(e);
            u32 cnt = inst->isCylinder(e);
            if ((u16)cnt == 0) {
                if (e->IsKind9State2() != 0) {
                    h = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, (const char*)MakeTplNameSysFile(0x155), 0);
                } else {
                    char* s = 0;
                    switch ((e->field_07 >> 2) & 0x3F) {
                        case 4: s = MakeTplNameSysFile(0x144); break;
                        case 5: s = MakeTplNameSysFile(0x145); break;
                        case 6: s = MakeTplNameSysFile(0x146); break;
                        case 7: s = MakeTplNameSysFile(0x147); break;
                        case 8: s = MakeTplNameSysFile(0x148); break;
                        case 9: s = MakeTplNameSysFile(0x149); break;
                    }
                    if (s != 0)
                        h = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, s, 0);
                    else
                        h = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
                }
            } else {
                char* s = 0;
                switch ((e->field_07 >> 2) & 0x3F) {
                    case 4: s = MakeTplNameSysFile(0x144); break;
                    case 5: s = MakeTplNameSysFile(0x145); break;
                    case 6: s = MakeTplNameSysFile(0x146); break;
                    case 7: s = MakeTplNameSysFile(0x147); break;
                    case 8: s = MakeTplNameSysFile(0x148); break;
                    case 9: s = MakeTplNameSysFile(0x149); break;
                }
                if (s != 0)
                    h = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, s, 0);
                else
                    h = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
            }
        }
    }
    if (h == 0) {
        if (idx != 0) {
            char* name = MakeTplNameSysFile((u16)BdatGetU16Direct((void*)::cf::CfBdat::spItmItemListFileData, "icon_base", idx));
            h = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0);
            if (h == 0)
                h = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
        } else {
            h = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
        }
    }
    if (h != 0) {
        char buf[0x20];
        sprintf(buf, "pic_btnbs%02d", (int)(n + 1));
        PaneSetTexPaletteByName(mLayout, (const char*)buf, h);
    }
}

// Icon of an item: the rank of a gem or crystal, else column "icon".
void CMCGetItemBox::setIcon(u32 idx, CItemData* entry, u8 n) {
    CItemData* e = entry != 0 ? entry : 0;
    TPLPalette* h = 0;
    if (e != 0) {
        u32 type = (e->field_00 >> 16) & 0xF;
        if (type == 3) {
            char* name = 0;
            CItemImpl* inst = CItem_initItemImplInstances(e);
            switch ((u16)inst->getRank(e)) {
                case 1: name = MakeTplNameSysFile(0x197); break;
                case 2: name = MakeTplNameSysFile(0x196); break;
                case 3: name = MakeTplNameSysFile(0x195); break;
                case 4: name = MakeTplNameSysFile(0x194); break;
                case 5: name = MakeTplNameSysFile(0x193); break;
                case 6: name = MakeTplNameSysFile(0x192); break;
            }
            if (name != 0)
                h = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0);
            else
                h = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
        } else if (type == 9) {
            CItemImpl* inst = CItem_initItemImplInstances(e);
            if ((u16)inst->isCylinder(e) == 0) {
                do {
                    if (e->IsKind9State2() == 0) {
                        u32 ex = (e->field_00 >> 16) & 0xF;
                        int f = 0;
                        if (ex == 9 && ((u32)(e->field_07 & 3)) == 1) f = 1;
                        if (f == 0 && ex != 9) break;
                    }
                    char* name = 0;
                    CItemImpl* inst2 = CItem_initItemImplInstances(e);
                    switch ((u16)inst2->getRank(e)) {
                        case 1: name = MakeTplNameSysFile(0x191); break;
                        case 2: name = MakeTplNameSysFile(0x190); break;
                        case 3: name = MakeTplNameSysFile(0x18f); break;
                        case 4: name = MakeTplNameSysFile(0x18e); break;
                        case 5: name = MakeTplNameSysFile(0x18d); break;
                    }
                    if (name != 0)
                        h = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0);
                    else
                        h = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
                } while (0);
            } else {
                char* name = 0;
                CItemImpl* inst2 = CItem_initItemImplInstances(e);
                switch ((u16)inst2->getRank(e)) {
                    case 1: name = MakeTplNameSysFile(0x19c); break;
                    case 2: name = MakeTplNameSysFile(0x19b); break;
                    case 3: name = MakeTplNameSysFile(0x19a); break;
                    case 4: name = MakeTplNameSysFile(0x199); break;
                    case 5: name = MakeTplNameSysFile(0x198); break;
                }
                if (name != 0)
                    h = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0);
                else
                    h = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
            }
        }
    }
    if (h == 0) {
        if (idx != 0) {
            char* name = MakeTplNameSysFile((u16)BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", idx));
            h = (TPLPalette*)mIconArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0);
            if (h == 0)
                h = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
        } else {
            h = (TPLPalette*)mArcAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0);
        }
    }
    if (h != 0) {
        char buf[0x20];
        sprintf(buf, "pic_icon%02d", (int)(n + 1));
        PaneSetTexPaletteByName(mLayout, (const char*)buf, h);
    }
}
void CMCGetItemBox::setRankText(int rank, u32 idx) {
    char buf1[0x20];
    char buf2[0x20];
    sprintf(buf1, "txt_num%02d", idx + 1);
    if ((s8)rank == 0) {
        sprintf(buf2, "");
    } else {
        sprintf(buf2, "%s",
                BdatTouchStringCell("MNU_item", "name",
                              0x1e - ((s8)rank - 1)));
    }
    LayoutSetTextBoxText(mLayout, buf1, buf2, 0);
}

void CMCGetItemBox::setItems(u16 itemType, CItemData* entries, u8 count) {
    CMCGetItemList* sub = &mList;
    sub->set(itemType, entries, count);
    {
        int count = sub->mPageCount == 0 ? 1 : sub->mPageCount;
        setLayoutTextBoxNumber(mLayout, "txt_pg01", (u8)count);
    }
    if (itemType == 9) {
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
    LayoutSetTextBoxFmtValue(mLayout, "txt_name", sub->getName((u16)idx), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_comment", sub->getComment((u16)idx), mTagProc);
    if (mItemInfo.GetState() != 0) {
        CItemData* entry = sub->getItem((u16)idx);
        u16 iconId = sub->getItemId((u16)idx);
        box_->mItemInfo.SetItem(iconId, entry, 1);
        box_->mItemInfo.SetNamedText(1, sub->getName((u16)idx));
    }
}

void CMCGetItemBox::moveCursor() {
    char nameBuf[0x20];
    nw4r::lyt::Pane* p1;
    nw4r::lyt::Pane* p2;
    s8 page = mColumn;
    if (page == -1) {
        p1 = mLayout->GetRootPane()->FindPaneByName("nul_button00", true);
        p2 = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 posIf = ScalePaneWorldPos(p1, p2, mLayout->GetRootPane());
        mButtonCursor.setRootPaneTranslate(&posIf);
        mButtonCursor.SetVisible(1);
        mCursor.SetVisible(0);
    } else {
        sprintf(nameBuf, "pic_icon%02d", mRow + page * 10 + 1);
        p1 = mLayout->GetRootPane()->FindPaneByName(nameBuf, true);
        p2 = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 posElse = ScalePaneWorldPos(p1, p2, mLayout->GetRootPane());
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

        void* fileData = mLayoutFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mTagProc = new (CLibLayout::getAllocHandle()) CTagProcessor();

        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(fileData, "arc");

        buildLayout(&mLayout, mArcAccessor, "mf10_cry01_box01.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, mArcAccessor, "mf10_cry01_box01_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcAccessor, "mf10_cry01_box01_info_in.brlan");

        ApplyFontToTxtPanes(mLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());

        nw4r::ut::PackedFont* font = getBattleFont01();
        setLayoutTextBoxFont(mLayout, "txt_pg00", font);
        setLayoutTextBoxFont(mLayout, "txt_pg01", font);

        nw4r::ut::PackedFont* font9C = getBattleFont02();
        for (u8 i = 1; i <= 0x1e; i++) {
            char buf[0x20];
            sprintf(buf, "txt_num%02d", i);
            setLayoutTextBoxFont(mLayout, buf, font9C);
        }
        setLayoutTextBoxFont(mLayout, "txt_buyvalue02", font9C);

        mLayout->SetAnimationEnable(mAnimInfoIn, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mLayout->Animate();

        nw4r::lyt::Pane* tagPane =
            mLayout->GetRootPane()->FindPaneByName("txt_comment", true);
        if (tagPane != 0)
            ((nw4r::lyt::TextBox*)tagPane)->SetTagProcessor(mTagProc);

        char* buttonText = BdatTouchStringCell("MNU_sysmes", "name", 6);
        LayoutSetTextBoxFmtValue(mLayout, "txt_button00", buttonText, 0);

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

        mInfoCursor = CCur18(CUICfManager_getArcResourceAccessor());
        mInfoCursor.initLayout();

        checkLoaded();
        mLayoutFile = 0;
        mMemRegion.validateHeap();
        return true;
    } else if (mIconFile == pEventFile->mFileHandle) {
        mIconMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100,
                                      "CMCGetItemBoxTex", 0);
        CLayoutRegionScope regionGuard2(&mIconMemRegion);

        void* fileData = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mIconArcAccessor = CLibLayout::createArcResourceAccessor();
        mIconArcAccessor->Attach(fileData, "arc");
        checkLoaded();
        mIconFile = 0;
        mIconMemRegion.validateHeap();
        return true;
    } else if (mItemBdatFile == pEventFile->mFileHandle) {
        void* fileData = mItemBdatFile->getData();
        Bdat_GetTable_AA34();
        if (getFP("MNU_item_mes_a") == 0) {
            CBdat::setBdatEntry(2, fileData);
        }
        Bdat_GetTable_AA34();
        sCrystalItemTable = getFP("MNU_item_mes_a");
        Bdat_GetTable_AA34();
        sCrystalMesTable = getFP("MNU_item_mes_b");
        checkLoaded();
        mItemBdatFile = 0;
        return true;
    } else if (mMesBdatFile == pEventFile->mFileHandle) {
        mMesBdatData = static_cast<u8*>(mMesBdatFile->getData());
        Bdat_GetTable_AA34();
        if (getFP("MNU_skill") == 0) {
            CBdat::setBdatEntry(5, mMesBdatData);
        }
        Bdat_GetTable_AA34();
        sItemMesTable = getFP("MNU_skill");
        checkLoaded();
        mMesBdatFile = 0;
        return true;
    }

    return false;
}

