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
CColorS10 sKizunaTalkRowColorNeutralA(0x8c, 0x8c, 0x8c, 0);
CColorS10 sKizunaTalkRowColorNeutralB(0x8c, 0x8c, 0x8c, 0xff);
CColorS10 sKizunaTalkRowColorSelectedA(0x48, 0x3a, 0x21, 0);
CColorS10 sKizunaTalkRowColorSelectedB(0x48, 0x3a, 0x21, 0xff);

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <types.h>
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/CTitleAHelp.hpp"  // setGXColorS10
#include "kyoshin/CUICfManager.hpp"  // setGXColorS10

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
    u16 charCount = (u16)CBdat::getMaxRow(fp);
    char* fmt12 = BdatTouchStringCell("MNU_update", "info", 0x12);
    BdatTouchStringCell("MNU_update", "info", 0x13); // result not used

    mCount = 0;
    u16 collect[0x100];
    u16 ccount = 0;
    memset(collect, 0, sizeof(collect));

    // Pass A: collect IDs of characters that have a talk flag set.
    for (u16 c = 1; (u32)c <= (u32)charCount; c++) {
        if (getGameFlag((u32)(c + FLAG_KIZUNA_TALK)) != 0)
            collect[ccount++] = c;
    }

    // Pass B: type-1 entries (affinity value below the BDAT threshold).
    for (u16 k = 0; (u32)k < (u32)ccount; k++) {
        u16 id = collect[k];
        if (id == 0) continue;
        if (getGameFlag((u32)(id + FLAG_KIZUNA_TALK_DONE)) != 0) continue;

        u16 a = BdatGetU16Direct(fp, "flag", id);
        if ((u32)a > getGameFlag(FLAG_SCENARIO)) continue;

        u16 n4 = BdatGetU16Direct(fp, "friendly", id);
        u8 m1 = BdatGetU8Direct(fp, "chara_01", id);
        u8 m2 = BdatGetU8Direct(fp, "chara_02", id);
        u16 v = (u16)getGameFlag(FLAG_SCENARIO);
        if (0x2a <= v && v < 0x113) {
            if (m1 == 3 || m2 == 3) continue;
        } else if ((u32)v >= 0x113) {
            if ((u32)m1 == 3) m1 = 8;
            if ((u32)m2 == 3) m2 = 8;
        }
        if ((u32)n4 > (u32)LookupRelateValue(m1, m2)) continue;

        TPLPalette* tex1 = FindIcon(m1);
        TPLPalette* tex2 = FindIcon(m2);
        u8 x = BdatGetU8Direct(fp, "mapID", id);
        char* cond = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", (int)x);
        u8 y = BdatGetU8Direct(fp, "list", id);

        mEntries[mCount++] = TalkListEntry(fmt12, cond, tex1, tex2, (s8)1, (s16)n4, y);
        collect[k] = 0;
    }

    // Pass C: type-2 entries (same guard/filter logic, no BDAT-threshold
    // affinity comparison).
    for (u16 k = 0; (u32)k < (u32)ccount; k++) {
        u16 id = collect[k];
        if (id == 0) continue;
        if (getGameFlag((u32)(id + FLAG_KIZUNA_TALK_DONE)) != 0) continue;

        u16 a = BdatGetU16Direct(fp, "flag", id);
        if ((u32)a > getGameFlag(FLAG_SCENARIO)) continue;

        u16 n4 = BdatGetU16Direct(fp, "friendly", id);
        u8 m1 = BdatGetU8Direct(fp, "chara_01", id);
        u8 m2 = BdatGetU8Direct(fp, "chara_02", id);
        u16 v = (u16)getGameFlag(FLAG_SCENARIO);
        if (0x2a <= v && v < 0x113) {
            if (m1 == 3 || m2 == 3) continue;
        } else if ((u32)v >= 0x113) {
            if ((u32)m1 == 3) m1 = 8;
            if ((u32)m2 == 3) m2 = 8;
        }

        TPLPalette* tex1 = FindIcon(m1);
        TPLPalette* tex2 = FindIcon(m2);
        u8 x = BdatGetU8Direct(fp, "mapID", id);
        char* cond = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", (int)x);
        u8 y = BdatGetU8Direct(fp, "list", id);

        mEntries[mCount++] = TalkListEntry(fmt12, cond, tex1, tex2, (s8)2, (s16)n4, y);
        collect[k] = 0;
    }

    // Pass D: type-3 entries - same guard as B/C but no affinity-value or
    // icon checks; the icon rows are queried with subtype 0 and the stored
    // affinity value is -1.
    for (u16 k = 0; (u32)k < (u32)ccount; k++) {
        u16 id = collect[k];
        if (id == 0) continue;
        if (getGameFlag((u32)(id + FLAG_KIZUNA_TALK_DONE)) != 0) continue;

        u8 m1 = BdatGetU8Direct(fp, "chara_01", id);
        u8 m2 = BdatGetU8Direct(fp, "chara_02", id);
        u16 v = (u16)getGameFlag(FLAG_SCENARIO);
        if (0x2a <= v && v < 0x113) {
            if (m1 == 3 || m2 == 3) continue;
        }

        TPLPalette* tex1 = FindIcon(0);
        TPLPalette* tex2 = FindIcon(0);
        u8 x = BdatGetU8Direct(fp, "mapID", id);
        char* cond = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", (int)x);
        u8 y = BdatGetU8Direct(fp, "list", id);

        mEntries[mCount++] = TalkListEntry(fmt12, cond, tex1, tex2, (s8)3, (s16)-1, y);
        collect[k] = 0;
    }

    // Pass E: flagged-character entries (talk flag set), titled by character
    // name instead of the shared format string.
    for (u16 k = 0; (u32)k < (u32)ccount; k++) {
        u16 id = collect[k];
        if (id == 0) continue;
        if (getGameFlag((u32)(id + FLAG_KIZUNA_TALK_DONE)) == 0) continue;

        char* name0 = BdatGetPtrDirect(fp, "title", id);
        u16 n4 = BdatGetU16Direct(fp, "friendly", id);
        u8 m1 = BdatGetU8Direct(fp, "chara_01", id);
        u8 m2 = BdatGetU8Direct(fp, "chara_02", id);
        u16 v = (u16)getGameFlag(FLAG_SCENARIO);
        if ((u32)v >= 0x113) {
            if ((u32)m1 == 3) m1 = 8;
            if ((u32)m2 == 3) m2 = 8;
        }

        TPLPalette* tex1 = FindIcon(m1);
        TPLPalette* tex2 = FindIcon(m2);
        u8 x = BdatGetU8Direct(fp, "mapID", id);
        char* cond = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", (int)x);
        u8 y = BdatGetU8Direct(fp, "list", id);

        mEntries[mCount++] = TalkListEntry(name0, cond, tex1, tex2, (s8)0, (s16)n4, y);
        collect[k] = 0;
    }

    // Lowest sort order first.
    for (u16 outer = 0; (s32)outer < (s32)(mCount - 1); outer++) {
        int swapped = 0;
        for (u16 inner = 0; (s32)inner < (s32)(mCount - 1 - outer); inner++) {
            TalkListEntry* e1 = &mEntries[inner];
            TalkListEntry* e2 = &mEntries[inner + 1];
            if ((u32)e1->mSortOrder > (u32)e2->mSortOrder) {
                TalkListEntry tmp;
                tmp.Copy(*e1);
                e1->Copy(*e2);
                e2->Copy(tmp);
                swapped = 1;
            }
        }
        if (!swapped) break;
    }
}

TalkListEntry* TalkListEntryArray::GetEntry(int idx) {
    if (idx >= 0x100) return 0;
    return &mEntries[idx];
}

// Face picture of a character; 0 is the empty one.
TPLPalette* TalkListEntryArray::FindIcon(u8 v) {
    if (v == 0) {
        TPLPalette* found = static_cast<TPLPalette*>(mParent->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf31_kiztalk_face00.tpl", NULL));
        if (found != 0)
            return found;
        return 0;
    }
    u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", v);
    char* name = MakeTplNameSysFile(id);
    nw4r::lyt::ArcResourceAccessor* resAcc = CUICfManager::getArcResourceAccessor();
    TPLPalette* found = static_cast<TPLPalette*>(resAcc->GetResource(
        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, NULL));
    if (found != 0)
        return found;
    return 0;
}

CKizunaTalkList::CKizunaTalkList(int)
    : mMemRegion(), mFileHandle(NULL), mBdatHandle(NULL), mAccessor(NULL), mpLayout20(NULL),
      mpAnim24(NULL), mpAnim28(NULL), mCursor(NULL), mScrollBar(0), mState84(0), mState85(KIZUNA_TALK_STATE_IDLE),
      mUnknown86(0), mNeedsRebuild(1), mUnknown88(0), mUnknown8A(0), mEntryArray(NULL) {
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
    mUnknown86 = 0;
}

// Steps the state and the widgets.

void CKizunaTalkList::updateTalkList() {
    if (mState84 != 0) {
        switch (mState85) {
        case KIZUNA_TALK_STATE_OPEN_A:
            advanceTalkAnim24();
            break;
        case KIZUNA_TALK_STATE_OPEN_B:
            advanceTalkAnim28();
            break;
        case KIZUNA_TALK_STATE_CLOSE_A:
            rewindTalkAnim28();
            break;
        case KIZUNA_TALK_STATE_CLOSE_B:
            rewindTalkAnim24();
            break;
        }

        mpLayout20->Animate(0);
        mCursor.Update();
        mScrollBar.UpdateDispatch();
    }
}

// Draws the list with its scroll bar and cursor.
void CKizunaTalkList::drawTalkList(nw4r::lyt::DrawInfo* pDrawInfo) {
    if (mState84 != 0) {
        drawLayout(mpLayout20, pDrawInfo, 0, 1);
        mScrollBar.draw(pDrawInfo);
        mCursor.DrawLayout(pDrawInfo);
    }
}

// Unloads the files, the layout and the widgets.
void CKizunaTalkList::teardownTalkList() {
    CBdat::clearEntry(2);
    closeFileHandle(&mFileHandle);
    closeFileHandle(&mBdatHandle);
    mState84 = 0;
    if (mpLayout20 != NULL) {
        delete mpLayout20;
        mpLayout20 = NULL;
    }
    releaseArcResourceAccessor(mAccessor);
    mAccessor = NULL;

    mCursor.cleanup();
    mScrollBar.Teardown();
    mMemRegion.deleteRegion();
    sKizunaTalkBdatData = NULL;
}

bool CKizunaTalkList::hasVisibleTalks() {
    if (mScrollBar.isVisible()) {
        return mUnknown86;
    }
    return 0;
}

int CKizunaTalkList::needsTalkRebuild() {
    return mNeedsRebuild;
}

// Starts the opening animation.
void CKizunaTalkList::showTalkList() {
    if (mState85 == KIZUNA_TALK_STATE_IDLE) {
        mState85 = KIZUNA_TALK_STATE_OPEN_A;
        mNeedsRebuild = 0;
        bindScrollOutAnims();
        moveTalkCursor();
        nw4r::math::VEC3 vec;
        vec.x = 238.0f;
        vec.y = 118.0f;
        vec.z = 0.0f;
        mScrollBar.InitRootPane(&vec);
        mScrollBar.UpdateThumb(7, mEntryArray.mCount);
        mScrollBar.requestScrollIn();
    }
}

// Starts the closing animation.
void CKizunaTalkList::hideTalkList() {
    if (mState85 == KIZUNA_TALK_STATE_SHOWN) {
        mState85 = KIZUNA_TALK_STATE_CLOSE_A;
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
    mUnknown88--;
    if (mUnknown88 < 0) {
        mUnknown88 = 0;
        mUnknown8A--;
        if (mUnknown8A < 0) {
            if (count >= 7) {
                mUnknown88 = 6;
                mUnknown8A = (s16)(count - 7);
            } else {
                u8 n = count - 1;
                mUnknown88 = (s8)n;
                mUnknown8A = 0;
                if ((s8)n < 0)
                    mUnknown88 = 0;
            }
        }
    }
    renderTalkRows();
    moveTalkCursor();
    mScrollBar.PlaceThumb((u16)mUnknown8A);
    playUISound(1);
}

void CKizunaTalkList::scrollTalkListDown() {
    // Scroll down one position through the talk entries.
    u8 count = mEntryArray.mCount;
    if (count >= 7) {
        mUnknown88 = mUnknown88 + 1;
        if (mUnknown88 >= 7) {
            mUnknown88 = 6;
            int limit = count - 7;
            mUnknown8A = mUnknown8A + 1;
            if (mUnknown8A > limit) {
                mUnknown88 = 0;
                mUnknown8A = 0;
            }
        }
    } else {
        mUnknown88 = mUnknown88 + 1;
        if (mUnknown88 >= count) {
            mUnknown88 = 0;
            mUnknown8A = 0;
        }
    }
    renderTalkRows();
    moveTalkCursor();
    mScrollBar.PlaceThumb((u16)mUnknown8A);
    playUISound(1);
}

void CKizunaTalkList::pageTalkListUp() {
    // Scroll up by a page of seven entries.
    u8 count = mEntryArray.mCount;
    if (count >= 7) {
        s16 pos = mUnknown8A - 7;
        mUnknown8A = pos;
        if (pos < 0) {
            mUnknown88 = (s8)(pos + 6);
            mUnknown8A = 0;
            if (mUnknown88 < 0)
                mUnknown88 = 0;
        }
    } else {
        mUnknown88 = 0;
        mUnknown8A = 0;
    }
    renderTalkRows();
    moveTalkCursor();
    mScrollBar.PlaceThumb((u16)mUnknown8A);
    playUISound(1);
}

void CKizunaTalkList::pageTalkListDown() {
    // Scroll down by a page of seven entries, clamping to the list end.
    u8 count = mEntryArray.mCount;
    if (count >= 7) {
        mUnknown8A = mUnknown8A + 7;
        int limit = count - 7;
        if (mUnknown8A > limit) {
            mUnknown88 = mUnknown8A - limit;
            mUnknown8A = limit;
            if (mUnknown88 >= 7)
                mUnknown88 = 6;
        }
    } else {
        mUnknown88 = count - 1;
        mUnknown8A = 0;
        if (mUnknown88 < 0)
            mUnknown88 = 0;
    }
    renderTalkRows();
    moveTalkCursor();
    mScrollBar.PlaceThumb((u16)mUnknown8A);
    playUISound(1);
}

void CKizunaTalkList::advanceTalkAnim24() {
    // Once the list has faded in, starts its second animation.
    if (advanceAnimTransform(mpAnim24, 1.0f) != 0) {
        mState85 = KIZUNA_TALK_STATE_OPEN_B;
        bindScrollInAnims();
    }
}

void CKizunaTalkList::advanceTalkAnim28() {
    if (advanceAnimTransform(mpAnim28, 1.0f) != 0) {
        mState85 = KIZUNA_TALK_STATE_SHOWN;
        moveTalkCursor();
        mNeedsRebuild = 1;
    }
}

void CKizunaTalkList::rewindTalkAnim28() {
    if (AnimRewindFrame(mpAnim28, 1.0f) != 0) {
        mState85 = KIZUNA_TALK_STATE_CLOSE_B;
        bindScrollOutAnims();
    }
}

void CKizunaTalkList::rewindTalkAnim24() {
    if (AnimRewindFrame(mpAnim24, 1.0f) != 0) {
        mState85 = KIZUNA_TALK_STATE_IDLE;
        mNeedsRebuild = 1;
    }
}

// Sets the first of the two opening animations.
void CKizunaTalkList::bindScrollOutAnims() {
    mpLayout20->SetAnimationEnable(mpAnim28, 0);
    mpLayout20->SetAnimationEnable(mpAnim24, 1);
}

// Sets the second of the two opening animations.
void CKizunaTalkList::bindScrollInAnims() {
    mpLayout20->SetAnimationEnable(mpAnim24, 0);
    mpLayout20->SetAnimationEnable(mpAnim28, 1);
}

// Shows seven rows: title, map, the two faces, the affinity and the colour for the kind of the entry.
void CKizunaTalkList::renderTalkRows() {
    char buf[0x20];
    for (u32 i = 0; i < 7; i++) {
        TalkListEntry* entry = mEntryArray.GetEntry((u8)(i + mUnknown8A)); // row + scroll
        u8 dispIdx = (u8)(i + 1);                              // 1-based display index

        // Row number ("00/01") style panes x3, each with an optional highlight.
        sprintf(buf, "pic_pcbs%02d_00", dispIdx);
        nw4r::lyt::Pane* pane = mpLayout20->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mUnknown8A < mEntryArray.mCount);
        }

        sprintf(buf, "pic_pcbs%02d_01", dispIdx);
        pane = mpLayout20->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mUnknown8A < mEntryArray.mCount);
        }

        sprintf(buf, "pic_chbx%02d", dispIdx);
        pane = mpLayout20->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mUnknown8A < mEntryArray.mCount);
        }

        // Title / description text.
        sprintf(buf, "txt_tit%02d", dispIdx);
        LayoutSetTextBoxFmtValue(mpLayout20, buf, entry->mTitleText, 0u);
        sprintf(buf, "txt_exp%02d", dispIdx);
        LayoutSetTextBoxFmtValue(mpLayout20, buf, entry->mCondText, 0u);

        if (entry->mEntryType != -1) {
            sprintf(buf, "pic_pc%02d_00", dispIdx);
            PaneSetTexPaletteByName(mpLayout20, buf, entry->mIcon1);
            sprintf(buf, "pic_pc%02d_01", dispIdx);
            PaneSetTexPaletteByName(mpLayout20, buf, entry->mIcon2);
        }

        sprintf(buf, "pic_kizicon%02d", dispIdx);
        pane = mpLayout20->GetRootPane()->FindPaneByName(buf, true);
        if (pane) {
            pane->SetVisible((u8)i + mUnknown8A < mEntryArray.mCount);
        }

        // Affinity icon for the entry's required affinity value.
        TPLPalette* icon;
        switch (entry->mAffinityValue) {
        case INT_MIN ... -1:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_f00.tpl", 0));
            break;
        case 0 ... 999:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_e00.tpl", 0));
            break;
        case 1000 ... 1999:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_d00.tpl", 0));
            break;
        case 2000 ... 2999:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_c00.tpl", 0));
            break;
        case 3000 ... 4999:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_b00.tpl", 0));
            break;
        case 5000 ... INT_MAX:
            icon = static_cast<TPLPalette*>(
                mAccessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_a00.tpl", 0));
            break;
        }
        if (icon != nullptr) {
            PaneSetTexPaletteByName(mpLayout20, buf, icon);
        }

        // Check box colours and check mark from the entry type.
        switch (entry->mEntryType) {
        case 0:
            sprintf(buf, "pic_chbx%02d", dispIdx);
            PaneMatSetTevColorsByName(mpLayout20, buf, &sKizunaTalkRowColorSelectedA,
                                      &sKizunaTalkRowColorSelectedB);
            sprintf(buf, "pic_ch%02d", dispIdx);
            pane = mpLayout20->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(true);
            }
            break;
        case 1:
            sprintf(buf, "pic_chbx%02d", dispIdx);
            PaneMatSetTevColorsByName(mpLayout20, buf, &sKizunaTalkRowColorSelectedA,
                                      &sKizunaTalkRowColorSelectedB);
            sprintf(buf, "pic_ch%02d", dispIdx);
            pane = mpLayout20->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(false);
            }
            break;
        case 2:
            sprintf(buf, "pic_chbx%02d", dispIdx);
            PaneMatSetTevColorsByName(mpLayout20, buf, &sKizunaTalkRowColorNeutralA,
                                      &sKizunaTalkRowColorNeutralB);
            sprintf(buf, "pic_ch%02d", dispIdx);
            pane = mpLayout20->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(false);
            }
            break;
        case 3:
            sprintf(buf, "pic_chbx%02d", dispIdx);
            PaneMatSetTevColorsByName(mpLayout20, buf, &sKizunaTalkRowColorNeutralA,
                                      &sKizunaTalkRowColorNeutralB);
            sprintf(buf, "pic_ch%02d", dispIdx);
            pane = mpLayout20->GetRootPane()->FindPaneByName(buf, true);
            if (pane != nullptr) {
                pane->SetVisible(false);
            }
            break;
        }
    }
}

// Puts the cursor on the current row.
void CKizunaTalkList::moveTalkCursor() {
    u32 _pad;
    char name[0x28];
    sprintf(name, "txt_tit%02d", (int)mUnknown88 + 1);
    mCursor.SetVisible(1);

    nw4r::lyt::Pane* paneA =
        mpLayout20->GetRootPane()->FindPaneByName(name, true);
    nw4r::lyt::Pane* paneB =
        mpLayout20->GetRootPane()->FindPaneByName("nul_proportion", true);

    nw4r::math::VEC3 pos = ScalePaneWorldPos(paneA, paneB, mpLayout20->GetRootPane());

    mCursor.setRootPaneTranslate(&pos);
}

// Builds the list again, once the layout and the table are loaded.
void CKizunaTalkList::rebuildTalkList() {
    if (mAccessor == NULL || sKizunaTalkBdatData == NULL)
        return;

    mEntryArray = TalkListEntryArray(mAccessor);
    mEntryArray.Build();
    mUnknown86 = 1;
    mState84 = 1;
    renderTalkRows();
}

// Two files: the archive builds the layout, the table fills the list.
bool CKizunaTalkList::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        u32 handle = mtl::MemManager::getHandleMEM2();

        // Create the region backing the base memory area, then scope a guard
        // object so the region is torn down on exit.
        mMemRegion.createRegion((int)handle, 0x10000, "CKizunaTalkList", 0);
        CLayoutRegionScope regionScope(&mMemRegion);

        CFileHandle* fh = mFileHandle;
        void* fileData = fh->getData();
        mtl::MemManager::setMemInitFlag(false);

        // Attach the layout archive to a fresh ArcResource accessor.
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(fileData, "arc");

        // Create the layout and its two animation transforms.
        buildLayout(&mpLayout20, mAccessor, "mf31_kiztalk00.brlyt");
        bindLayoutAnimTransform(mpLayout20, &mpAnim24, mAccessor, "mf31_kiztalk00_in.brlan");
        bindLayoutAnimTransform(mpLayout20, &mpAnim28, mAccessor, "mf31_kiztalk00_info_in.brlan");

        // Bind the font pane onto the layout.
        nw4r::lyt::Pane* rootPane = mpLayout20->GetRootPane();
        nw4r::ut::Font* font = CDeviceFont::getFontInfo(1)->getFont();
        ApplyFontToTxtPanes(rootPane, font);

        bindScrollOutAnims();

        mpLayout20->Animate(0);

        mCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mCursor.initLayout();

        rebuildTalkList();

        mFileHandle = NULL;
        mMemRegion.validateHeap();
        return 1;
    }

    if (mBdatHandle == pEventFile->mFileHandle) {
        // Shared-archive hit: release the previously buffered shared file data.
        CFileHandle* fh2 = mBdatHandle;
        void* data2 = fh2->getData();
        CBdat::setBdatEntry(2, data2);
        sKizunaTalkBdatData = CBdat::getInstance()->getFP("JNL_kizunalist");
        rebuildTalkList();
        mBdatHandle = NULL;
        return 1;
    }

    return 0;
}

