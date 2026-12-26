// The list of the heart-to-hearts.

#include <limits.h>

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CKizunaTalkList.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId
#include "kyoshin/cf/object/CfObjectEne.hpp"
// The table of the talks, and the two colours of the box in a row.
BdatHeader* sKizunaTalkBdatData = nullptr;
CColorS10 sKizunaTalkClosedBlack(0x8c, 0x8c, 0x8c, 0);
CColorS10 sKizunaTalkClosedWhite(0x8c, 0x8c, 0x8c, 0xff);
CColorS10 sKizunaTalkOpenBlack(0x48, 0x3a, 0x21, 0);
CColorS10 sKizunaTalkOpenWhite(0x48, 0x3a, 0x21, 0xff);

#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include <types.h>
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CUICfManager.hpp"

// The entries start empty.
TalkListEntryArray::TalkListEntryArray(nw4r::lyt::ArcResourceAccessor* resAcc) {
    mCount = 0;
    mArcResAcc = resAcc;
}

TalkListEntryArray::~TalkListEntryArray() {}

// Fills the list with the known heart-to-hearts: those open now, with too little affinity, later in the story (without
// faces) and finished (with the title). The column "list" of the table orders them all.
void TalkListEntryArray::Build() {
    BdatHeader* talkTable = sKizunaTalkBdatData;
    u16 talkCount = CBdat::getMaxRow(talkTable);
    char* unknownTitle = BdatGetStrByTableKey("MNU_update", "info", 0x12);
    BdatGetStrByTableKey("MNU_update", "info", 0x13); // result not used

    mCount = 0;
    u16 knownCount = 0;
    u16 knownIds[0x100];
    memset(knownIds, 0, sizeof(knownIds));

    // The talks that are known.
    for (u16 id = 1; id <= talkCount; id++) {
        if (getGameFlag(id + FLAG_KIZUNA_TALK) != 0)
            knownIds[knownCount++] = id;
    }

    // The talks that can be started now.
    for (u16 k = 0; k < knownCount; k++) {
        u16 id = knownIds[k];
        if (id == 0) continue;
        if (getGameFlag(id + FLAG_KIZUNA_TALK_DONE) != 0) continue;

        u16 neededScenario = BdatGetU16Direct(talkTable, "flag", id);
        if (neededScenario > getGameFlag(FLAG_SCENARIO)) continue;

        u16 neededAffinity = BdatGetU16Direct(talkTable, "friendly", id);
        u8 pcId1 = BdatGetU8Direct(talkTable, "chara_01", id);
        u8 pcId2 = BdatGetU8Direct(talkTable, "chara_02", id);
        u16 scenario = getGameFlag(FLAG_SCENARIO);
        if (0x2a <= scenario && scenario < 0x113) {
            if (pcId1 == cf::CHARA_FIORA || pcId2 == cf::CHARA_FIORA) continue;
        } else if (scenario >= 0x113) {
            if (pcId1 == cf::CHARA_FIORA) pcId1 = cf::CHARA_FIORA_MECHON;
            if (pcId2 == cf::CHARA_FIORA) pcId2 = cf::CHARA_FIORA_MECHON;
        }
        if (neededAffinity > LookupRelateValue(pcId1, pcId2)) continue;

        TPLPalette* icon1 = FindIcon(pcId1);
        TPLPalette* icon2 = FindIcon(pcId2);
        u8 mapId = BdatGetU8Direct(talkTable, "mapID", id);
        char* mapName = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", mapId);
        u8 order = BdatGetU8Direct(talkTable, "list", id);

        mEntries[mCount++] = TalkListEntry(unknownTitle, mapName, icon1, icon2, TalkListEntry::KIND_OPEN, neededAffinity, order);
        knownIds[k] = 0;
    }

    // The rest of those the story allows: the affinity is too low.
    for (u16 k = 0; k < knownCount; k++) {
        u16 id = knownIds[k];
        if (id == 0) continue;
        if (getGameFlag(id + FLAG_KIZUNA_TALK_DONE) != 0) continue;

        u16 neededScenario = BdatGetU16Direct(talkTable, "flag", id);
        if (neededScenario > getGameFlag(FLAG_SCENARIO)) continue;

        u16 neededAffinity = BdatGetU16Direct(talkTable, "friendly", id);
        u8 pcId1 = BdatGetU8Direct(talkTable, "chara_01", id);
        u8 pcId2 = BdatGetU8Direct(talkTable, "chara_02", id);
        u16 scenario = getGameFlag(FLAG_SCENARIO);
        if (0x2a <= scenario && scenario < 0x113) {
            if (pcId1 == cf::CHARA_FIORA || pcId2 == cf::CHARA_FIORA) continue;
        } else if (scenario >= 0x113) {
            if (pcId1 == cf::CHARA_FIORA) pcId1 = cf::CHARA_FIORA_MECHON;
            if (pcId2 == cf::CHARA_FIORA) pcId2 = cf::CHARA_FIORA_MECHON;
        }

        TPLPalette* icon1 = FindIcon(pcId1);
        TPLPalette* icon2 = FindIcon(pcId2);
        u8 mapId = BdatGetU8Direct(talkTable, "mapID", id);
        char* mapName = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", mapId);
        u8 order = BdatGetU8Direct(talkTable, "list", id);

        mEntries[mCount++] = TalkListEntry(unknownTitle, mapName, icon1, icon2, TalkListEntry::KIND_LOW_AFFINITY, neededAffinity, order);
        knownIds[k] = 0;
    }

    // The talks for later in the story, without faces and affinity.
    for (u16 k = 0; k < knownCount; k++) {
        u16 id = knownIds[k];
        if (id == 0) continue;
        if (getGameFlag(id + FLAG_KIZUNA_TALK_DONE) != 0) continue;

        u8 pcId1 = BdatGetU8Direct(talkTable, "chara_01", id);
        u8 pcId2 = BdatGetU8Direct(talkTable, "chara_02", id);
        u16 scenario = getGameFlag(FLAG_SCENARIO);
        if (0x2a <= scenario && scenario < 0x113) {
            if (pcId1 == cf::CHARA_FIORA || pcId2 == cf::CHARA_FIORA) continue;
        }

        TPLPalette* icon1 = FindIcon(0);
        TPLPalette* icon2 = FindIcon(0);
        u8 mapId = BdatGetU8Direct(talkTable, "mapID", id);
        char* mapName = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", mapId);
        u8 order = BdatGetU8Direct(talkTable, "list", id);

        mEntries[mCount++] = TalkListEntry(unknownTitle, mapName, icon1, icon2, TalkListEntry::KIND_LATER, (s16)-1, order);
        knownIds[k] = 0;
    }

    // The talks that are done, with their title.
    for (u16 k = 0; k < knownCount; k++) {
        u16 id = knownIds[k];
        if (id == 0) continue;
        if (getGameFlag(id + FLAG_KIZUNA_TALK_DONE) == 0) continue;

        char* title = BdatGetStrDirect(talkTable, "title", id);
        u16 neededAffinity = BdatGetU16Direct(talkTable, "friendly", id);
        u8 pcId1 = BdatGetU8Direct(talkTable, "chara_01", id);
        u8 pcId2 = BdatGetU8Direct(talkTable, "chara_02", id);
        u16 scenario = getGameFlag(FLAG_SCENARIO);
        if (scenario >= 0x113) {
            if (pcId1 == cf::CHARA_FIORA) pcId1 = cf::CHARA_FIORA_MECHON;
            if (pcId2 == cf::CHARA_FIORA) pcId2 = cf::CHARA_FIORA_MECHON;
        }

        TPLPalette* icon1 = FindIcon(pcId1);
        TPLPalette* icon2 = FindIcon(pcId2);
        u8 mapId = BdatGetU8Direct(talkTable, "mapID", id);
        char* mapName = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", mapId);
        u8 order = BdatGetU8Direct(talkTable, "list", id);

        mEntries[mCount++] = TalkListEntry(title, mapName, icon1, icon2, TalkListEntry::KIND_DONE, neededAffinity, order);
        knownIds[k] = 0;
    }

    // Lowest sort order first.
    for (u16 outer = 0; outer < (mCount - 1); outer++) {
        int swapped = 0;
        for (u16 inner = 0; inner < (mCount - 1 - outer); inner++) {
            TalkListEntry* entry = &mEntries[inner];
            TalkListEntry* nextEntry = &mEntries[inner + 1];
            if (entry->mSortOrder > nextEntry->mSortOrder) {
                TalkListEntry saved;
                saved.Copy(*entry);
                entry->Copy(*nextEntry);
                nextEntry->Copy(saved);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

TalkListEntry* TalkListEntryArray::GetEntry(int idx) {
    if (idx >= 0x100) return nullptr;
    return &mEntries[idx];
}

// Face picture of a character; 0 is the empty one.
TPLPalette* TalkListEntryArray::FindIcon(u8 charId) {
    if (charId == 0) {
        TPLPalette* found = static_cast<TPLPalette*>(mArcResAcc->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf31_kiztalk_face00.tpl", nullptr));
        if (found != nullptr)
            return found;
        return nullptr;
    }
    u16 iconNo = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", charId);
    char* name = MakeTplNameSysFile(iconNo);
    nw4r::lyt::ArcResourceAccessor* resAcc = CUICfManager::getArcResourceAccessor();
    TPLPalette* found = static_cast<TPLPalette*>(resAcc->GetResource(
        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
    if (found != nullptr)
        return found;
    return nullptr;
}

CKizunaTalkList::CKizunaTalkList(int)
    : mMemRegion(), mArcFile(nullptr), mBdatFile(nullptr), mArcResAcc(nullptr), mpLayout(nullptr),
      mAnimIn(nullptr), mAnimInfoIn(nullptr), mCursor(nullptr), mScrollBar(0), mLoaded(0), mState(KIZUNA_TALK_STATE_IDLE),
      mReady(false), mIdle(true), mCursorRow(0), mTopRow(0), mEntryArray(nullptr) {
    // Re-initialise the bar as a vertical one.
    mScrollBar = CScrollBar(1);
}

CKizunaTalkList::~CKizunaTalkList() {}

// Loads the layout and its table.
void CKizunaTalkList::load() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mArcFile = CDeviceFile::readFile(handle, "menu/jp/KizunaTalkList.arc", this, 0, 0);
    mBdatFile = CDeviceFile::readFileToBuffer(KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_kzn.bin", this, 0, 0);
    mScrollBar.loadLayoutArc();
    mReady = false;
}

// Steps the state and the widgets.
void CKizunaTalkList::update() {
    if (mLoaded != 0) {
        switch (mState) {
        case KIZUNA_TALK_STATE_IN:
            stepIn();
            break;
        case KIZUNA_TALK_STATE_INFO_IN:
            stepInfoIn();
            break;
        case KIZUNA_TALK_STATE_INFO_OUT:
            stepInfoOut();
            break;
        case KIZUNA_TALK_STATE_OUT:
            stepOut();
            break;
        }

        mpLayout->Animate(0);
        mCursor.Update();
        mScrollBar.UpdateDispatch();
    }
}

// Draws the list with its scroll bar and cursor.
void CKizunaTalkList::draw(nw4r::lyt::DrawInfo* pDrawInfo) {
    if (mLoaded != 0) {
        drawLayout(mpLayout, pDrawInfo, 0, 1);
        mScrollBar.draw(pDrawInfo);
        mCursor.DrawLayout(pDrawInfo);
    }
}

// Unloads the files, the layout and the widgets.
void CKizunaTalkList::teardown() {
    CBdat::clearEntry(2);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mBdatFile);
    mLoaded = 0;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mArcResAcc = nullptr;

    mCursor.cleanup();
    mScrollBar.Teardown();
    mMemRegion.deleteRegion();
    sKizunaTalkBdatData = nullptr;
}

bool CKizunaTalkList::isReady() {
    if (mScrollBar.isReady()) {
        return mReady;
    }
    return false;
}

bool CKizunaTalkList::isIdle() {
    return mIdle;
}

// Starts the opening animation.
void CKizunaTalkList::beginOpen() {
    if (mState == KIZUNA_TALK_STATE_IDLE) {
        mState = KIZUNA_TALK_STATE_IN;
        mIdle = false;
        enableInAnim();
        moveCursor();
        nw4r::math::VEC3 vec;
        vec.x = 238.0f;
        vec.y = 118.0f;
        vec.z = 0.0f;
        mScrollBar.setRootPaneTranslate(&vec);
        mScrollBar.UpdateThumb(7, mEntryArray.mCount);
        mScrollBar.requestScrollIn();
    }
}

// Starts the closing animation.
void CKizunaTalkList::beginClose() {
    if (mState == KIZUNA_TALK_STATE_OPEN) {
        mState = KIZUNA_TALK_STATE_INFO_OUT;
        mIdle = false;
        enableInfoAnim();
        mCursor.SetVisible(0);
        mScrollBar.requestScrollOut();
        playUISound(6);
    }
}

// The cursor jumps from one end of the list to the other.
void CKizunaTalkList::cursorUp() {
    u8 count = mEntryArray.mCount;
    mCursorRow--;
    if (mCursorRow < 0) {
        mCursorRow = 0;
        mTopRow--;
        if (mTopRow < 0) {
            if (count >= 7) {
                mCursorRow = 6;
                mTopRow = count - 7;
            } else {
                u8 lastRow = count - 1;
                mCursorRow = lastRow;
                mTopRow = 0;
                if ((s8)lastRow < 0)
                    mCursorRow = 0;
            }
        }
    }
    updateRowTexts();
    moveCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

void CKizunaTalkList::cursorDown() {
    u8 count = mEntryArray.mCount;
    if (count >= 7) {
        mCursorRow = mCursorRow + 1;
        if (mCursorRow >= 7) {
            mCursorRow = 6;
            int limit = count - 7;
            mTopRow = mTopRow + 1;
            if (mTopRow > limit) {
                mCursorRow = 0;
                mTopRow = 0;
            }
        }
    } else {
        mCursorRow = mCursorRow + 1;
        if (mCursorRow >= count) {
            mCursorRow = 0;
            mTopRow = 0;
        }
    }
    updateRowTexts();
    moveCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

// A page is seven entries; the cursor stops at the ends of the list.
void CKizunaTalkList::pageUp() {
    if (mEntryArray.mCount >= 7) {
        mTopRow -= 7;
        if (mTopRow < 0) {
            mCursorRow = mTopRow + 6;
            mTopRow = 0;
            if (mCursorRow < 0)
                mCursorRow = 0;
        }
    } else {
        mCursorRow = 0;
        mTopRow = 0;
    }
    updateRowTexts();
    moveCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

void CKizunaTalkList::pageDown() {
    u8 count = mEntryArray.mCount;
    if (count >= 7) {
        mTopRow = mTopRow + 7;
        int limit = count - 7;
        if (mTopRow > limit) {
            mCursorRow = mTopRow - limit;
            mTopRow = limit;
            if (mCursorRow >= 7)
                mCursorRow = 6;
        }
    } else {
        mCursorRow = count - 1;
        mTopRow = 0;
        if (mCursorRow < 0)
            mCursorRow = 0;
    }
    updateRowTexts();
    moveCursor();
    mScrollBar.PlaceThumb(mTopRow);
    playUISound(1);
}

// Once the list has faded in, starts its second animation.
void CKizunaTalkList::stepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = KIZUNA_TALK_STATE_INFO_IN;
        enableInfoAnim();
    }
}

void CKizunaTalkList::stepInfoIn() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = KIZUNA_TALK_STATE_OPEN;
        moveCursor();
        mIdle = true;
    }
}

void CKizunaTalkList::stepInfoOut() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mState = KIZUNA_TALK_STATE_OUT;
        enableInAnim();
    }
}

void CKizunaTalkList::stepOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = KIZUNA_TALK_STATE_IDLE;
        mIdle = true;
    }
}

// Lets only the first of the two opening animations run.
void CKizunaTalkList::enableInAnim() {
    mpLayout->SetAnimationEnable(mAnimInfoIn, 0);
    mpLayout->SetAnimationEnable(mAnimIn, 1);
}

// Lets only the second of the two opening animations run.
void CKizunaTalkList::enableInfoAnim() {
    mpLayout->SetAnimationEnable(mAnimIn, 0);
    mpLayout->SetAnimationEnable(mAnimInfoIn, 1);
}

// Shows seven rows: title, map, the two faces, the affinity and the colour for the kind of the entry.
void CKizunaTalkList::updateRowTexts() {
    for (u32 i = 0; i < 7; i++) {
        TalkListEntry* entry = mEntryArray.GetEntry((u8)(i + mTopRow));
        u8 paneNo = i + 1;

        char buf[0x20];
        // The bars and the box are hidden in rows after the last entry.
        sprintf(buf, "pic_pcbs%02d_00", paneNo);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mTopRow < mEntryArray.mCount);
        }

        sprintf(buf, "pic_pcbs%02d_01", paneNo);
        pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mTopRow < mEntryArray.mCount);
        }

        sprintf(buf, "pic_chbx%02d", paneNo);
        pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mTopRow < mEntryArray.mCount);
        }

        sprintf(buf, "txt_tit%02d", paneNo);
        LayoutSetTextBoxFmtValue(mpLayout, buf, entry->mTitleText, nullptr);
        sprintf(buf, "txt_exp%02d", paneNo);
        LayoutSetTextBoxFmtValue(mpLayout, buf, entry->mMapName, nullptr);

        if (entry->mKind != TalkListEntry::KIND_NONE) {
            sprintf(buf, "pic_pc%02d_00", paneNo);
            PaneSetTexPaletteByName(mpLayout, buf, entry->mIcon1);
            sprintf(buf, "pic_pc%02d_01", paneNo);
            PaneSetTexPaletteByName(mpLayout, buf, entry->mIcon2);
        }

        sprintf(buf, "pic_kizicon%02d", paneNo);
        pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mTopRow < mEntryArray.mCount);
        }

        // The needed affinity as a face.
        TPLPalette* icon;
        switch (entry->mNeededAffinity) {
        case INT_MIN ... -1:
            icon = static_cast<TPLPalette*>(
                mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_f00.tpl", nullptr));
            break;
        case 0 ... 999:
            icon = static_cast<TPLPalette*>(
                mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_e00.tpl", nullptr));
            break;
        case 1000 ... 1999:
            icon = static_cast<TPLPalette*>(
                mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_d00.tpl", nullptr));
            break;
        case 2000 ... 2999:
            icon = static_cast<TPLPalette*>(
                mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_c00.tpl", nullptr));
            break;
        case 3000 ... 4999:
            icon = static_cast<TPLPalette*>(
                mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_b00.tpl", nullptr));
            break;
        case 5000 ... INT_MAX:
            icon = static_cast<TPLPalette*>(
                mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_a00.tpl", nullptr));
            break;
        }
        if (icon != nullptr) {
            PaneSetTexPaletteByName(mpLayout, buf, icon);
        }

        // The box is grey while the talk cannot be started; a finished one has a check mark.
        switch (entry->mKind) {
        case TalkListEntry::KIND_DONE:
            sprintf(buf, "pic_chbx%02d", paneNo);
            PaneSetTevColorsByName(mpLayout, buf, &sKizunaTalkOpenBlack,
                                      &sKizunaTalkOpenWhite);
            sprintf(buf, "pic_ch%02d", paneNo);
            pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(true);
            }
            break;
        case TalkListEntry::KIND_OPEN:
            sprintf(buf, "pic_chbx%02d", paneNo);
            PaneSetTevColorsByName(mpLayout, buf, &sKizunaTalkOpenBlack,
                                      &sKizunaTalkOpenWhite);
            sprintf(buf, "pic_ch%02d", paneNo);
            pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(false);
            }
            break;
        case TalkListEntry::KIND_LOW_AFFINITY:
            sprintf(buf, "pic_chbx%02d", paneNo);
            PaneSetTevColorsByName(mpLayout, buf, &sKizunaTalkClosedBlack,
                                      &sKizunaTalkClosedWhite);
            sprintf(buf, "pic_ch%02d", paneNo);
            pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(false);
            }
            break;
        case TalkListEntry::KIND_LATER:
            sprintf(buf, "pic_chbx%02d", paneNo);
            PaneSetTevColorsByName(mpLayout, buf, &sKizunaTalkClosedBlack,
                                      &sKizunaTalkClosedWhite);
            sprintf(buf, "pic_ch%02d", paneNo);
            pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(false);
            }
            break;
        }
    }
}

// Puts the cursor on the current row.
void CKizunaTalkList::moveCursor() {
    char name[0x28];
    sprintf(name, "txt_tit%02d", mCursorRow + 1);
    mCursor.SetVisible(1);

    nw4r::lyt::Pane* titlePane =
        mpLayout->GetRootPane()->FindPaneByName(name, true);
    nw4r::lyt::Pane* scalePane =
        mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);

    nw4r::math::VEC3 pos = ScalePaneWorldPos(titlePane, scalePane, mpLayout->GetRootPane());

    mCursor.setRootPaneTranslate(&pos);
}

// Builds the list once the layout and the table are loaded.
void CKizunaTalkList::setReady() {
    if (mArcResAcc == nullptr || sKizunaTalkBdatData == nullptr)
        return;

    mEntryArray = TalkListEntryArray(mArcResAcc);
    mEntryArray.Build();
    mReady = true;
    mLoaded = 1;
    updateRowTexts();
}

// Two files: the archive builds the layout, the table fills the list.
bool CKizunaTalkList::OnFileEvent(CEventFile* pEventFile) {
    if (mArcFile == pEventFile->mFileHandle) {
        u32 handle = mtl::MemManager::getHandleMEM2();

        mMemRegion.createRegion(handle, 0x10000, "CKizunaTalkList", 0);
        CLayoutRegionScope regionScope(&mMemRegion);

        u8* fileData = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");

        buildLayout(&mpLayout, mArcResAcc, "mf31_kiztalk00.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf31_kiztalk00_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc, "mf31_kiztalk00_info_in.brlan");

        nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
        nw4r::ut::Font* font = CDeviceFont::getFontInfo(1)->getFont();
        ApplyFontToTxtPanes(rootPane, font);

        enableInAnim();

        mpLayout->Animate(0);

        mCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mCursor.initLayout();

        setReady();

        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }

    if (mBdatFile == pEventFile->mFileHandle) {
        u8* bdatData = mBdatFile->getData();
        CBdat::setBdatEntry(2, bdatData);
        sKizunaTalkBdatData = CBdat::getInstance()->getFP("JNL_kizunalist");
        setReady();
        mBdatFile = nullptr;
        return true;
    }

    return false;
}

