// The list of play awards; the file is named after its class.

#include <nw4r/lyt/lyt_drawInfo.h>
#include <stdio.h>
#include "monolib/lib/CLibLayout.hpp"
#include <revolution/gx/GXPixel.h>

#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/CPlayAwardList.hpp"
#include <types.h>
#include "kyoshin/KyoshinHeap.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/CTagProcessor.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

CPlayAwardEntryArray::CPlayAwardEntryArray() {
    mOwnedCount = 0;
    mTotalCount = 0;
    mPercent = 0.0f;
    mPageIndex = 0;
    mCursorRow = 0;
    mTopRow = 0;
    mEntryCounts[0] = 0;
    mEntryCounts[1] = 0;
}

CPlayAwardEntryArray::~CPlayAwardEntryArray() {}

// Sorts the awards by "order" and spreads them over the two pages. An award that is not
// owned shows row 0x10 of "MNU_update", or its hint once the player owns enough awards and the story
// is far enough.
void CPlayAwardEntryArray::buildEntries() {
    if (mOwnedCount != 0) {
        return;
    }

    BdatHeader* bdat = sPlayAwardBdat;
    BdatHeader* fp = CBdat::getFP("JNL_playaward");
    mTotalCount = CBdat::getMaxRow(fp);

    for (u8 i = 1; i <= mTotalCount; i++) {
        if (getGameFlag(FLAG_AWARD + (u8)(i % 200)) != 0) {
            mOwnedCount++;
        }
    }

    f32 owned = mOwnedCount;
    mPercent = owned / mTotalCount * 100.0f;

    u8 awards[0x100];
    // The rows of the table, from 1.
    for (u8 j = 0; j < mTotalCount; j++) {
        awards[j] = j + 1;
    }

    // In the order of the column "order".
    for (u8 outer = 0; outer < mTotalCount - 1; outer++) {
        bool swapped = false;
        for (u8 inner = 0; inner < (mTotalCount - 1) - outer; inner++) {
            u8 order = BdatGetU8Direct(bdat, "order", awards[inner]);
            u8 nextOrder = BdatGetU8Direct(bdat, "order", awards[inner + 1]);
            if (order > nextOrder) {
                swapped = true;
                awards[inner] ^= awards[inner + 1];
                awards[inner + 1] ^= awards[inner];
                awards[inner] ^= awards[inner + 1];
            }
        }
        if (!swapped) break;
    }

    char* unknown = BdatGetStrByTableKey("MNU_update", "info", 0x10);
    for (u8 k = 0; k < mTotalCount; k++) {
        u8 award = awards[k];
        u8 page = BdatGetU8Direct(bdat, "genre", award) - 1;
        int isOwned = getGameFlag(FLAG_AWARD + award % 200) != 0;

        u8 neededAwards = BdatGetU8Direct(bdat, "com1_terms1", award);
        u16 neededScenario = BdatGetU16Direct(bdat, "com1_terms2", award);
        bool isHintOpen = neededAwards <= mOwnedCount && neededScenario <= getGameFlag(FLAG_SCENARIO);

        char* title;
        char* comment;
        if (isOwned != 0) {
            title = BdatGetStrDirect(fp, "title", award);
            comment = BdatGetStrDirect(bdat, "comment2", award);
        } else {
            title = unknown;
            if (isHintOpen) {
                comment = BdatGetStrDirect(bdat, "comment1", award);
            } else {
                comment = unknown;
            }
        }

        mEntries[page][mEntryCounts[page]++] = CPlayAwardEntry(title, comment);

        // The list opens on the award that was received last.
        u8 lastAward = getLastPlayAward();
        if (lastAward != 0 && lastAward == award) {
            mPageIndex = page;
            s16 row = mEntryCounts[page] - 1;
            mCursorRow = row;
            mTopRow = 0;
            if (row >= 9) {
                mTopRow = row - 8;
                mCursorRow = 8;
            }
        }
    }
}

CPlayAwardEntry* CPlayAwardEntryArray::findEntry(int index) {
    if (index >= 256) return nullptr;
    return &mEntries[mPageIndex][index & 0xFF];
}

CPlayAwardList::CPlayAwardList(int)
    : mArcFile(nullptr), mBdatFile(nullptr), mArcResAcc(nullptr), mpLayout(nullptr), mAnimIn(nullptr),
      mAnimInfoIn(nullptr), mTagProcessor(nullptr), mCursor(nullptr), mScrollBar(0), mLoaded(0),
      mState(PLAY_AWARD_STATE_CLOSED),
      mReady(false), mIdle(true), mCursorRow(0), mTopRow(0), mPage(0), mEntryArray() {
    mScrollBar = CScrollBar(5);
}

CPlayAwardList::~CPlayAwardList() {}

void CPlayAwardList::LoadLayouts() {
    mArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/PlayAwardList.arc", this, 0, 0);
    mBdatFile = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap::getMenuBdatBuffer(), "/common/jp/bdat_menu_award.bin", this, 0, 0);
    mScrollBar.loadLayoutArc();
    mReady = false;
}

void CPlayAwardList::UpdateList() {
    if (mLoaded != 0) {
        switch (mState) {
        case PLAY_AWARD_STATE_IN:
            StepIn();
            break;
        case PLAY_AWARD_STATE_INFO_IN:
            StepInfoIn();
            break;
        case PLAY_AWARD_STATE_INFO_OUT:
            StepInfoOut();
            break;
        case PLAY_AWARD_STATE_OUT:
            StepOut();
            break;
        }
        mpLayout->Animate(0);
        mCursor.Update();
        mScrollBar.UpdateDispatch();
    }
}

void CPlayAwardList::DrawList(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded != 0) {
        drawLayout(mpLayout, drawInfo, 0, 1);
        mScrollBar.draw(drawInfo);
        mCursor.DrawLayout(drawInfo);
    }
}

void CPlayAwardList::ReleaseList() {
    closeFileHandle(&mArcFile);
    closeFileHandle(&mBdatFile);
    mLoaded = 0;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    if (mTagProcessor != nullptr) {
        delete mTagProcessor;
        mTagProcessor = nullptr;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mCursor.cleanup();
    mScrollBar.Teardown();
    mMemRegion.deleteRegion();
}

bool CPlayAwardList::IsListReady() {
    if (mScrollBar.isReady()) {
        return mReady;
    }
    return false;
}

bool CPlayAwardList::IsIdle() { return mIdle; }

void CPlayAwardList::RequestOpen() {
    if (mState != PLAY_AWARD_STATE_CLOSED) return;
    mState = PLAY_AWARD_STATE_IN;
    mIdle = false;
    EnableInAnim();

    nw4r::math::VEC3 pos;
    pos.x = 252.0f;
    pos.y = 88.0f;
    pos.z = 0.0f;
    mScrollBar.setRootPaneTranslate(&pos);

    mScrollBar.UpdateThumb(9, mEntryArray.mEntryCounts[mEntryArray.mPageIndex]);

    u16 cursorRow = mEntryArray.mCursorRow;
    u16 topRow = mEntryArray.mTopRow;
    mCursorRow = cursorRow;
    mTopRow = topRow;
    if ((s16)cursorRow >= 9) mCursorRow = 8;
    if (mCursorRow < 0) mCursorRow = 0;
    if (mTopRow < 0) mTopRow = 0;

    mPage = mEntryArray.mPageIndex;
    mScrollBar.PlaceThumb(mTopRow);
    RefreshPageTitles();
    RefreshEntryPanes();
    RefreshCursor();
}

void CPlayAwardList::RequestClose() {
    if (mState == PLAY_AWARD_STATE_OPEN) {
        mState = PLAY_AWARD_STATE_INFO_OUT;
        mIdle = false;
        EnableInfoAnim();
        mCursor.SetVisible(0);
        mScrollBar.requestScrollOut();
        playUISound(6);
    }
}

void CPlayAwardList::MoveCursorUp() {
    u8 count = mEntryArray.mEntryCounts[mEntryArray.mPageIndex];
    mCursorRow = mCursorRow - 1;
    if (mCursorRow < 0) {
        mCursorRow = 0;
        mTopRow = mTopRow - 1;
        if (mTopRow < 0) {
            if (count >= 9) {
                mCursorRow = 8;
                mTopRow = count - 9;
            } else {
                s16 lastRow = count - 1;
                mCursorRow = lastRow;
                mTopRow = 0;
                if (lastRow < 0) {
                    mCursorRow = 0;
                }
            }
        }
    }
    RefreshEntryPanes();
    RefreshCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

void CPlayAwardList::MoveCursorDown() {
    u8 count = mEntryArray.mEntryCounts[mEntryArray.mPageIndex];
    if (count >= 9) {
        if (++mCursorRow >= 9) {
            mCursorRow = 8;
            s16 top = ++mTopRow;
            if (top > count - 9) {
                mCursorRow = 0;
                mTopRow = 0;
            }
        }
    } else {
        if (++mCursorRow >= count) {
            mCursorRow = 0;
            mTopRow = 0;
        }
    }
    RefreshEntryPanes();
    RefreshCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

void CPlayAwardList::ScrollPageUp() {
    if (mEntryArray.mEntryCounts[mEntryArray.mPageIndex] >= 9) {
        s16 top = mTopRow - 9;
        mTopRow = top;
        if (top < 0) {
            mCursorRow = top + 8;
            mTopRow = 0;
            if ((s16)(top + 8) < 0) {
                mCursorRow = 0;
            }
        }
    } else {
        mCursorRow = 0;
        mTopRow = 0;
    }
    RefreshEntryPanes();
    RefreshCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

void CPlayAwardList::ScrollPageDown() {
    u8 count = mEntryArray.mEntryCounts[mEntryArray.mPageIndex];
    if (count >= 9) {
        int lastTop = count - 9;
        mTopRow += 9;
        if (mTopRow > lastTop) {
            s16 row = mTopRow - lastTop;
            mCursorRow = row;
            mTopRow = lastTop;
            if (row >= 9) {
                mCursorRow = 8;
            }
        }
    } else {
        mCursorRow = count - 1;
        mTopRow = 0;
        if (mCursorRow < 0) {
            mCursorRow = 0;
        }
    }
    RefreshEntryPanes();
    RefreshCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

void CPlayAwardList::FlipPage() {
    mPage++;
    if (mPage >= 2) {
        mPage = 0;
    }
    mCursorRow = 0;
    mTopRow = 0;
    u8 page = mPage;
    if (page < 2) {
        mEntryArray.mPageIndex = page;
    }
    u8 count = mEntryArray.mEntryCounts[mEntryArray.mPageIndex];
    mScrollBar.UpdateThumb(9, count);
    mScrollBar.PlaceThumb(mTopRow);
    RefreshPageTitles();
    RefreshEntryPanes();
    RefreshCursor();
    playUISound(0xa);
}

s32 CPlayAwardList::GetKeyHelpId() { return (mPage != 0) + 0x66; }

void CPlayAwardList::StepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = PLAY_AWARD_STATE_INFO_IN;
        EnableInfoAnim();
        mScrollBar.requestScrollIn();
    }
}

void CPlayAwardList::StepInfoIn() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = PLAY_AWARD_STATE_OPEN;
        RefreshCursor();
        mIdle = true;
    }
}

void CPlayAwardList::StepInfoOut() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mState = PLAY_AWARD_STATE_OUT;
        EnableInAnim();
    }
}

void CPlayAwardList::StepOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = PLAY_AWARD_STATE_CLOSED;
        mIdle = true;
    }
}

void CPlayAwardList::EnableInAnim() {
    mpLayout->SetAnimationEnable(mAnimInfoIn, false);
    mpLayout->SetAnimationEnable(mAnimIn, true);
}

void CPlayAwardList::EnableInfoAnim() {
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimInfoIn, true);
}

void CPlayAwardList::RefreshEntryPanes() {
    for (u8 i = 0; i < 9; i++) {
        CPlayAwardEntry* entry = mEntryArray.findEntry((u8)(i + mTopRow));
        char buf[0x20];
        sprintf(buf, "txt_tit%02d", i + 1);
        LayoutSetTextBoxFmtValue(mpLayout, buf, entry->mTitle, nullptr);
        sprintf(buf, "txt_exp%02d", i + 1);
        LayoutSetTextBoxFmtValue(mpLayout, buf, entry->mComment,
                      mTagProcessor);
    }
}

void CPlayAwardList::RefreshCursor() {
    char buf[0x20];
    sprintf(buf, "txt_tit%02d", mCursorRow + 1);
    mCursor.SetVisible(1);
    nw4r::lyt::Pane* titlePane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* proportionPane = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(titlePane, proportionPane, mpLayout->GetRootPane());
    mCursor.setRootPaneTranslate(&pos);
}

void CPlayAwardList::RefreshPageTitles() {
    char* infoPage0;
    BdatHeader* updateBdat = CBdat::getFP("MNU_update");
    infoPage0 = BdatGetStrDirect(updateBdat, "info", 0xa);
    char* infoPage1 = BdatGetStrDirect(updateBdat, "info", 0xb);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_cat00",
                  mPage != 0 ? infoPage1 : infoPage0, nullptr);

    char* helpPage0;
    char* helpPage1 = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x8a);
    helpPage0 = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x89);
    const char* column = cf::CfGameManager::isClassicController(-1)
                          ? "fileID_2"
                          : "fileID_1";
    u16 fileId = BdatGetU16ByTableKey("MNU_kyeassign", column, 0x3a);
    char* texName = MakeTplNameSysFile(fileId);
    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    TPLPalette* palette = static_cast<TPLPalette*>(
        accessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
    if (palette != nullptr) {
        PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", palette);
        TPLHeader* header = palette->descriptorArray->textureHeader;
        u16 width = header->width;
        u16 height = header->height;
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(
            "pic_soatbtn", true);
        if (pane != nullptr) {
            pane->SetSize(nw4r::lyt::Size(width, height));
        }
    }

    LayoutSetTextBoxFmtValue(mpLayout, "txt_btn",
                  mPage == 0 ? helpPage0 : helpPage1, nullptr);
    char* buttonTitle = BdatGetStrByTableKey("MNU_battle", "name", 0x19);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_btntit", buttonTitle, nullptr);
}

// Runs once both files are loaded.
void CPlayAwardList::LoadEntries() {
    if (mArcResAcc == nullptr || mBdatFile != nullptr) {
        return;
    } else {
        mReady = true;
        mLoaded = 1;
        mEntryArray = CPlayAwardEntryArray();
        mEntryArray.buildEntries();
        RefreshPageTitles();
        RefreshEntryPanes();
    }
}

bool CPlayAwardList::OnFileEvent(CEventFile* event) {
    if (mArcFile == event->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000,
                                "CPlayAwardList", 0);
        CLayoutRegionScope regionGuard(&mMemRegion);

        u8* fileData = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();

        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf31_award00.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc,
                      "mf31_award00_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc,
                      "mf31_award00_info_in.brlan");

        nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(rootPane, fontObj->getFont());

        setLayoutTextBoxFont(mpLayout, "txt_val01", CUICfManager::getBattleFont02());
        EnableInAnim();
        mpLayout->Animate(0);

        BdatHeader* fp = CBdat::getFP("MNU_update");
        LayoutSetTextBoxFmtValue(mpLayout, "txt_cat00",
                      BdatGetStrDirect(fp, "info", 0xa), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_cat01",
                      BdatGetStrDirect(fp, "info", 0xb), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_val01",
                      BdatGetStrDirect(fp, "info", 0xd), nullptr);

        for (u8 i = 1; i <= 9; i++) {
            char buf[0x20];
            sprintf(buf, "txt_exp%02d", i);
            nw4r::lyt::Pane* pane =
                mpLayout->GetRootPane()->FindPaneByName(buf, true);
            static_cast<nw4r::lyt::TextBox*>(pane)->SetTagProcessor(
                mTagProcessor);
        }

        mCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mCursor.initLayout();

        LoadEntries();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    if (mBdatFile == event->mFileHandle) {
        // Common archive finished: detach its buffer into the BDAT tables.
        u8* fileData2 = mBdatFile->getData();
        CBdat::setBdatEntry(2, fileData2);
        sPlayAwardBdat = CBdat::getInstance()->getFP("MNU_playaward");
        mBdatFile = nullptr;
        LoadEntries();
        return true;
    }
    return false;
}

BdatHeader* sPlayAwardBdat = nullptr;
