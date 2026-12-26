// CKizunaTalkList - the affinity (Kizuna) talk list widget and its entry table.

#include <limits.h>

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CKizunaTalkList.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
// Table and row colours of the list.
BdatHeader* sKizunaTalkBdatData = nullptr;
CColorS10 sKizunaTalkRowColorNeutralBlack(0x8c, 0x8c, 0x8c, 0);
CColorS10 sKizunaTalkRowColorNeutralWhite(0x8c, 0x8c, 0x8c, 0xff);
CColorS10 sKizunaTalkRowColorSelectedBlack(0x48, 0x3a, 0x21, 0);
CColorS10 sKizunaTalkRowColorSelectedWhite(0x48, 0x3a, 0x21, 0xff);

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <types.h>
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CUICfManager.hpp"

// The entries start empty.
TalkListEntryArray::TalkListEntryArray(nw4r::lyt::ArcResourceAccessor* parent) {
    mCount = 0;
    mParent = parent;
}

TalkListEntryArray::~TalkListEntryArray() {}

// Fills the list with the known heart-to-hearts, in four groups: open now, too little affinity, later in the story
// (without faces) and finished (with the title).
void TalkListEntryArray::Build() {
    BdatHeader* fp = sKizunaTalkBdatData;
    u16 charCount = CBdat::getMaxRow(fp);
    char* fmt12 = BdatTouchStringCell("MNU_update", "info", 0x12);
    BdatTouchStringCell("MNU_update", "info", 0x13); // result not used

    mCount = 0;
    u16 ccount = 0;
    u16 collect[0x100];
    memset(collect, 0, sizeof(collect));

    // Pass A: collect IDs of characters that have a talk flag set.
    for (u16 c = 1; c <= charCount; c++) {
        if (getGameFlag(c + FLAG_KIZUNA_TALK) != 0)
            collect[ccount++] = c;
    }

    // Pass B: type-1 entries (affinity value below the BDAT threshold).
    for (u16 k = 0; k < ccount; k++) {
        u16 id = collect[k];
        if (id == 0) continue;
        if (getGameFlag(id + FLAG_KIZUNA_TALK_DONE) != 0) continue;

        u16 a = BdatGetU16Direct(fp, "flag", id);
        if (a > getGameFlag(FLAG_SCENARIO)) continue;

        u16 neededAffinity = BdatGetU16Direct(fp, "friendly", id);
        u8 pcId1 = BdatGetU8Direct(fp, "chara_01", id);
        u8 pcId2 = BdatGetU8Direct(fp, "chara_02", id);
        u16 v = getGameFlag(FLAG_SCENARIO);
        if (0x2a <= v && v < 0x113) {
            if (pcId1 == 3 || pcId2 == 3) continue;
        } else if (v >= 0x113) {
            if (pcId1 == 3) pcId1 = 8;
            if (pcId2 == 3) pcId2 = 8;
        }
        if (neededAffinity > LookupRelateValue(pcId1, pcId2)) continue;

        TPLPalette* tex1 = FindIcon(pcId1);
        TPLPalette* tex2 = FindIcon(pcId2);
        u8 x = BdatGetU8Direct(fp, "mapID", id);
        char* cond = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", x);
        u8 y = BdatGetU8Direct(fp, "list", id);

        mEntries[mCount++] = TalkListEntry(fmt12, cond, tex1, tex2, 1, neededAffinity, y);
        collect[k] = 0;
    }

    // Pass C: type-2 entries (same guard/filter logic, no BDAT-threshold
    // affinity comparison).
    for (u16 k = 0; k < ccount; k++) {
        u16 id = collect[k];
        if (id == 0) continue;
        if (getGameFlag(id + FLAG_KIZUNA_TALK_DONE) != 0) continue;

        u16 a = BdatGetU16Direct(fp, "flag", id);
        if (a > getGameFlag(FLAG_SCENARIO)) continue;

        u16 neededAffinity = BdatGetU16Direct(fp, "friendly", id);
        u8 pcId1 = BdatGetU8Direct(fp, "chara_01", id);
        u8 pcId2 = BdatGetU8Direct(fp, "chara_02", id);
        u16 v = getGameFlag(FLAG_SCENARIO);
        if (0x2a <= v && v < 0x113) {
            if (pcId1 == 3 || pcId2 == 3) continue;
        } else if (v >= 0x113) {
            if (pcId1 == 3) pcId1 = 8;
            if (pcId2 == 3) pcId2 = 8;
        }

        TPLPalette* tex1 = FindIcon(pcId1);
        TPLPalette* tex2 = FindIcon(pcId2);
        u8 x = BdatGetU8Direct(fp, "mapID", id);
        char* cond = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", x);
        u8 y = BdatGetU8Direct(fp, "list", id);

        mEntries[mCount++] = TalkListEntry(fmt12, cond, tex1, tex2, 2, neededAffinity, y);
        collect[k] = 0;
    }

    // Pass D: type-3 entries - same guard as B/C but no affinity-value or
    // icon checks; the icon rows are queried with subtype 0 and the stored
    // affinity value is -1.
    for (u16 k = 0; k < ccount; k++) {
        u16 id = collect[k];
        if (id == 0) continue;
        if (getGameFlag(id + FLAG_KIZUNA_TALK_DONE) != 0) continue;

        u8 pcId1 = BdatGetU8Direct(fp, "chara_01", id);
        u8 pcId2 = BdatGetU8Direct(fp, "chara_02", id);
        u16 v = getGameFlag(FLAG_SCENARIO);
        if (0x2a <= v && v < 0x113) {
            if (pcId1 == 3 || pcId2 == 3) continue;
        }

        TPLPalette* tex1 = FindIcon(0);
        TPLPalette* tex2 = FindIcon(0);
        u8 x = BdatGetU8Direct(fp, "mapID", id);
        char* cond = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", x);
        u8 y = BdatGetU8Direct(fp, "list", id);

        mEntries[mCount++] = TalkListEntry(fmt12, cond, tex1, tex2, 3, (s16)-1, y);
        collect[k] = 0;
    }

    // Pass E: flagged-character entries (talk flag set), titled by character
    // name instead of the shared format string.
    for (u16 k = 0; k < ccount; k++) {
        u16 id = collect[k];
        if (id == 0) continue;
        if (getGameFlag(id + FLAG_KIZUNA_TALK_DONE) == 0) continue;

        char* name0 = BdatGetPtrDirect(fp, "title", id);
        u16 neededAffinity = BdatGetU16Direct(fp, "friendly", id);
        u8 pcId1 = BdatGetU8Direct(fp, "chara_01", id);
        u8 pcId2 = BdatGetU8Direct(fp, "chara_02", id);
        u16 v = getGameFlag(FLAG_SCENARIO);
        if (v >= 0x113) {
            if (pcId1 == 3) pcId1 = 8;
            if (pcId2 == 3) pcId2 = 8;
        }

        TPLPalette* tex1 = FindIcon(pcId1);
        TPLPalette* tex2 = FindIcon(pcId2);
        u8 x = BdatGetU8Direct(fp, "mapID", id);
        char* cond = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", x);
        u8 y = BdatGetU8Direct(fp, "list", id);

        mEntries[mCount++] = TalkListEntry(name0, cond, tex1, tex2, 0, neededAffinity, y);
        collect[k] = 0;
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
TPLPalette* TalkListEntryArray::FindIcon(u8 v) {
    if (v == 0) {
        TPLPalette* found = static_cast<TPLPalette*>(mParent->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf31_kiztalk_face00.tpl", nullptr));
        if (found != nullptr)
            return found;
        return nullptr;
    }
    u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", v);
    char* name = MakeTplNameSysFile(id);
    nw4r::lyt::ArcResourceAccessor* resAcc = CUICfManager::getArcResourceAccessor();
    TPLPalette* found = static_cast<TPLPalette*>(resAcc->GetResource(
        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, nullptr));
    if (found != nullptr)
        return found;
    return nullptr;
}

CKizunaTalkList::CKizunaTalkList(int)
    : mMemRegion(), mFileHandle(nullptr), mBdatHandle(nullptr), mAccessor(nullptr), mpLayout(nullptr),
      mpAnimIn(nullptr), mpAnimInfoIn(nullptr), mCursor(nullptr), mScrollBar(0), mIsBuilt(0), mState(KIZUNA_TALK_STATE_IDLE),
      mHasTalks(false), mNeedsRebuild(1), mCursorRow(0), mScrollTop(0), mEntryArray(nullptr) {
    // Re-initialise the bar as a vertical one.
    mScrollBar = CScrollBar(1);
}

CKizunaTalkList::~CKizunaTalkList() {}

// Loads the layout and its table.
void CKizunaTalkList::initTalkList() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mFileHandle = CDeviceFile::readFile(handle, "menu/jp/KizunaTalkList.arc", this, 0, 0);
    mBdatHandle = CDeviceFile::readCommonArchiveFile(KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_kzn.bin", this, 0, 0);
    mScrollBar.loadLayoutArc();
    mHasTalks = false;
}

// Steps the state and the widgets.

void CKizunaTalkList::updateTalkList() {
    if (mIsBuilt != 0) {
        switch (mState) {
        case KIZUNA_TALK_STATE_OPEN_A:
            advanceTalkAnimIn();
            break;
        case KIZUNA_TALK_STATE_OPEN_B:
            advanceTalkInfoIn();
            break;
        case KIZUNA_TALK_STATE_CLOSE_A:
            rewindTalkInfoIn();
            break;
        case KIZUNA_TALK_STATE_CLOSE_B:
            rewindTalkAnimIn();
            break;
        }

        mpLayout->Animate(0);
        mCursor.Update();
        mScrollBar.UpdateDispatch();
    }
}

// Draws the list with its scroll bar and cursor.
void CKizunaTalkList::drawTalkList(nw4r::lyt::DrawInfo* pDrawInfo) {
    if (mIsBuilt != 0) {
        drawLayout(mpLayout, pDrawInfo, 0, 1);
        mScrollBar.draw(pDrawInfo);
        mCursor.DrawLayout(pDrawInfo);
    }
}

// Unloads the files, the layout and the widgets.
void CKizunaTalkList::teardownTalkList() {
    CBdat::clearEntry(2);
    closeFileHandle(&mFileHandle);
    closeFileHandle(&mBdatHandle);
    mIsBuilt = 0;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    releaseArcResourceAccessor(mAccessor);
    mAccessor = nullptr;

    mCursor.cleanup();
    mScrollBar.Teardown();
    mMemRegion.deleteRegion();
    sKizunaTalkBdatData = nullptr;
}

bool CKizunaTalkList::hasVisibleTalks() {
    if (mScrollBar.isReady()) {
        return mHasTalks;
    }
    return false;
}

int CKizunaTalkList::needsTalkRebuild() {
    return mNeedsRebuild;
}

// Starts the opening animation.
void CKizunaTalkList::showTalkList() {
    if (mState == KIZUNA_TALK_STATE_IDLE) {
        mState = KIZUNA_TALK_STATE_OPEN_A;
        mNeedsRebuild = 0;
        bindScrollOutAnims();
        moveTalkCursor();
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
void CKizunaTalkList::hideTalkList() {
    if (mState == KIZUNA_TALK_STATE_SHOWN) {
        mState = KIZUNA_TALK_STATE_CLOSE_A;
        mNeedsRebuild = 0;
        bindScrollInAnims();
        mCursor.SetVisible(0);
        mScrollBar.requestScrollOut();
        playUISound(6);
    }
}

void CKizunaTalkList::scrollTalkListUp() {
    // Scroll up one position through the talk entries.
    u8 count = mEntryArray.mCount;
    mCursorRow--;
    if (mCursorRow < 0) {
        mCursorRow = 0;
        mScrollTop--;
        if (mScrollTop < 0) {
            if (count >= 7) {
                mCursorRow = 6;
                mScrollTop = count - 7;
            } else {
                u8 n = count - 1;
                mCursorRow = n;
                mScrollTop = 0;
                if ((s8)n < 0)
                    mCursorRow = 0;
            }
        }
    }
    renderTalkRows();
    moveTalkCursor();
    mScrollBar.PlaceThumb(mScrollTop);
    playUISound(1);
}

void CKizunaTalkList::scrollTalkListDown() {
    // Scroll down one position through the talk entries.
    u8 count = mEntryArray.mCount;
    if (count >= 7) {
        mCursorRow = mCursorRow + 1;
        if (mCursorRow >= 7) {
            mCursorRow = 6;
            int limit = count - 7;
            mScrollTop = mScrollTop + 1;
            if (mScrollTop > limit) {
                mCursorRow = 0;
                mScrollTop = 0;
            }
        }
    } else {
        mCursorRow = mCursorRow + 1;
        if (mCursorRow >= count) {
            mCursorRow = 0;
            mScrollTop = 0;
        }
    }
    renderTalkRows();
    moveTalkCursor();
    mScrollBar.PlaceThumb(mScrollTop);
    playUISound(1);
}

void CKizunaTalkList::pageTalkListUp() {
    // Scroll up by a page of seven entries.
    if (mEntryArray.mCount >= 7) {
        mScrollTop -= 7;
        if (mScrollTop < 0) {
            mCursorRow = mScrollTop + 6;
            mScrollTop = 0;
            if (mCursorRow < 0)
                mCursorRow = 0;
        }
    } else {
        mCursorRow = 0;
        mScrollTop = 0;
    }
    renderTalkRows();
    moveTalkCursor();
    mScrollBar.PlaceThumb(mScrollTop);
    playUISound(1);
}

void CKizunaTalkList::pageTalkListDown() {
    // Scroll down by a page of seven entries, clamping to the list end.
    u8 count = mEntryArray.mCount;
    if (count >= 7) {
        mScrollTop = mScrollTop + 7;
        int limit = count - 7;
        if (mScrollTop > limit) {
            mCursorRow = mScrollTop - limit;
            mScrollTop = limit;
            if (mCursorRow >= 7)
                mCursorRow = 6;
        }
    } else {
        mCursorRow = count - 1;
        mScrollTop = 0;
        if (mCursorRow < 0)
            mCursorRow = 0;
    }
    renderTalkRows();
    moveTalkCursor();
    mScrollBar.PlaceThumb(mScrollTop);
    playUISound(1);
}

void CKizunaTalkList::advanceTalkAnimIn() {
    // Once the list has faded in, starts its second animation.
    if (advanceAnimTransform(mpAnimIn, 1.0f) != 0) {
        mState = KIZUNA_TALK_STATE_OPEN_B;
        bindScrollInAnims();
    }
}

void CKizunaTalkList::advanceTalkInfoIn() {
    if (advanceAnimTransform(mpAnimInfoIn, 1.0f) != 0) {
        mState = KIZUNA_TALK_STATE_SHOWN;
        moveTalkCursor();
        mNeedsRebuild = 1;
    }
}

void CKizunaTalkList::rewindTalkInfoIn() {
    if (AnimRewindFrame(mpAnimInfoIn, 1.0f) != 0) {
        mState = KIZUNA_TALK_STATE_CLOSE_B;
        bindScrollOutAnims();
    }
}

void CKizunaTalkList::rewindTalkAnimIn() {
    if (AnimRewindFrame(mpAnimIn, 1.0f) != 0) {
        mState = KIZUNA_TALK_STATE_IDLE;
        mNeedsRebuild = 1;
    }
}

// Sets the first of the two opening animations.
void CKizunaTalkList::bindScrollOutAnims() {
    mpLayout->SetAnimationEnable(mpAnimInfoIn, 0);
    mpLayout->SetAnimationEnable(mpAnimIn, 1);
}

// Sets the second of the two opening animations.
void CKizunaTalkList::bindScrollInAnims() {
    mpLayout->SetAnimationEnable(mpAnimIn, 0);
    mpLayout->SetAnimationEnable(mpAnimInfoIn, 1);
}

// Shows seven rows: title, map, the two faces, the affinity and the colour for the kind of the entry.
void CKizunaTalkList::renderTalkRows() {
    for (u32 i = 0; i < 7; i++) {
        TalkListEntry* entry = mEntryArray.GetEntry((u8)(i + mScrollTop)); // row + scroll
        u8 dispIdx = i + 1;                              // 1-based display index

        char buf[0x20];
        // Row number ("00/01") style panes x3, each with an optional highlight.
        sprintf(buf, "pic_pcbs%02d_00", dispIdx);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mScrollTop < mEntryArray.mCount);
        }

        sprintf(buf, "pic_pcbs%02d_01", dispIdx);
        pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mScrollTop < mEntryArray.mCount);
        }

        sprintf(buf, "pic_chbx%02d", dispIdx);
        pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mScrollTop < mEntryArray.mCount);
        }

        // Title / description text.
        sprintf(buf, "txt_tit%02d", dispIdx);
        LayoutSetTextBoxFmtValue(mpLayout, buf, entry->mTitleText, nullptr);
        sprintf(buf, "txt_exp%02d", dispIdx);
        LayoutSetTextBoxFmtValue(mpLayout, buf, entry->mCondText, nullptr);

        if (entry->mEntryType != -1) {
            sprintf(buf, "pic_pc%02d_00", dispIdx);
            PaneSetTexPaletteByName(mpLayout, buf, entry->mIcon1);
            sprintf(buf, "pic_pc%02d_01", dispIdx);
            PaneSetTexPaletteByName(mpLayout, buf, entry->mIcon2);
        }

        sprintf(buf, "pic_kizicon%02d", dispIdx);
        pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mScrollTop < mEntryArray.mCount);
        }

        // Affinity icon for the entry's required affinity value.
        TPLPalette* icon;
        switch (entry->mAffinityValue) {
        case INT_MIN ... -1:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_f00.tpl", nullptr));
            break;
        case 0 ... 999:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_e00.tpl", nullptr));
            break;
        case 1000 ... 1999:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_d00.tpl", nullptr));
            break;
        case 2000 ... 2999:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_c00.tpl", nullptr));
            break;
        case 3000 ... 4999:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_b00.tpl", nullptr));
            break;
        case 5000 ... INT_MAX:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_a00.tpl", nullptr));
            break;
        }
        if (icon != nullptr) {
            PaneSetTexPaletteByName(mpLayout, buf, icon);
        }

        // Check box colours and check mark from the entry type.
        switch (entry->mEntryType) {
        case 0:
            sprintf(buf, "pic_chbx%02d", dispIdx);
            PaneMatSetTevColorsByName(mpLayout, buf, &sKizunaTalkRowColorSelectedBlack,
                                      &sKizunaTalkRowColorSelectedWhite);
            sprintf(buf, "pic_ch%02d", dispIdx);
            pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(true);
            }
            break;
        case 1:
            sprintf(buf, "pic_chbx%02d", dispIdx);
            PaneMatSetTevColorsByName(mpLayout, buf, &sKizunaTalkRowColorSelectedBlack,
                                      &sKizunaTalkRowColorSelectedWhite);
            sprintf(buf, "pic_ch%02d", dispIdx);
            pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(false);
            }
            break;
        case 2:
            sprintf(buf, "pic_chbx%02d", dispIdx);
            PaneMatSetTevColorsByName(mpLayout, buf, &sKizunaTalkRowColorNeutralBlack,
                                      &sKizunaTalkRowColorNeutralWhite);
            sprintf(buf, "pic_ch%02d", dispIdx);
            pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(false);
            }
            break;
        case 3:
            sprintf(buf, "pic_chbx%02d", dispIdx);
            PaneMatSetTevColorsByName(mpLayout, buf, &sKizunaTalkRowColorNeutralBlack,
                                      &sKizunaTalkRowColorNeutralWhite);
            sprintf(buf, "pic_ch%02d", dispIdx);
            pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(false);
            }
            break;
        }
    }
}

// Puts the cursor on the current row.
void CKizunaTalkList::moveTalkCursor() {
    char name[0x28];
    sprintf(name, "txt_tit%02d", mCursorRow + 1);
    mCursor.SetVisible(1);

    nw4r::lyt::Pane* paneA =
        mpLayout->GetRootPane()->FindPaneByName(name, true);
    nw4r::lyt::Pane* paneB =
        mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);

    nw4r::math::VEC3 pos = ScalePaneWorldPos(paneA, paneB, mpLayout->GetRootPane());

    mCursor.setRootPaneTranslate(&pos);
}

// Builds the list again, once the layout and the table are loaded.
void CKizunaTalkList::rebuildTalkList() {
    if (mAccessor == nullptr || sKizunaTalkBdatData == nullptr)
        return;

    mEntryArray = TalkListEntryArray(mAccessor);
    mEntryArray.Build();
    mHasTalks = true;
    mIsBuilt = 1;
    renderTalkRows();
}

// Two files: the archive builds the layout, the table fills the list.
bool CKizunaTalkList::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        u32 handle = mtl::MemManager::getHandleMEM2();

        mMemRegion.createRegion(handle, 0x10000, "CKizunaTalkList", 0);
        CLayoutRegionScope regionScope(&mMemRegion);

        u8* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);

        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(fileData, "arc");

        buildLayout(&mpLayout, mAccessor, "mf31_kiztalk00.brlyt");
        bindLayoutAnimTransform(mpLayout, &mpAnimIn, mAccessor, "mf31_kiztalk00_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mpAnimInfoIn, mAccessor, "mf31_kiztalk00_info_in.brlan");

        nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
        nw4r::ut::Font* font = CDeviceFont::getFontInfo(1)->getFont();
        ApplyFontToTxtPanes(rootPane, font);

        bindScrollOutAnims();

        mpLayout->Animate(0);

        mCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mCursor.initLayout();

        rebuildTalkList();

        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }

    if (mBdatHandle == pEventFile->mFileHandle) {
        u8* bdatData = mBdatHandle->getData();
        CBdat::setBdatEntry(2, bdatData);
        sKizunaTalkBdatData = CBdat::getInstance()->getFP("JNL_kizunalist");
        rebuildTalkList();
        mBdatHandle = nullptr;
        return true;
    }

    return false;
}

