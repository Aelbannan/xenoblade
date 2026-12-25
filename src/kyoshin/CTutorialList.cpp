
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CTutorialList.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/code_80135FDC.hpp"

#include <stdio.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <types.h>

#include "kyoshin/cf/CtrlRemoteApi.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"

// The MNU_ttrl table. name-guess
BdatHeader* sTutorialListBdatData;

// Overlay structs for OnFileEvent's 'timg' message resource: the resource
// object holds a chain whose first field points at the u16 row/column pair
// used to size the message panes.
struct CTutorialCoords {
    u16 c0;  // 0x0 column
    u16 c2;  // 0x2 row
};
struct CTutorialMsgChain {
    CTutorialCoords* pCoords;  // 0x0
};
struct CTutorialMsgObj {
    u8 gap[0x8];
    CTutorialMsgChain* chain;  // 0x8
};

CTutorialIdTable::CTutorialIdTable() {
    mCount = 0;
    mSelRow = 0;
    mScrollBase = 0;
}

CTutorialIdTable::~CTutorialIdTable() {}

// Collects the seen tutorials of a category (all for 0) in display order and looks for the row of the target.
void CTutorialIdTable::Rebuild(u16 target, int filter) {
    if (sTutorialListBdatData == 0) return;
    mCount = 0;
    BdatHeader* table = sTutorialListBdatData;
    int id;
    int total = CBdat::getMaxRow(table);
    int cat = filter - 1;
    for (id = 1; id <= total; id++) {
        if (getGameFlag(id + FLAG_TUTORIAL) == 0) continue;
        if (filter != 0 &&
            cat != BdatGetU8Direct(table, "type_cat", id))
            continue;
        mIds[mCount++] = id;
    }
    // Bubble-sort ascending by each entry's "order" column; stop as soon as
    // a full pass performs no swap.
    for (int i = 0; i < mCount; i++) {
        int swapped = 0;
        for (int j = 0; j < (mCount - 1 - i); j++) {
            u16 a = mIds[j];
            u16 b = mIds[j + 1];
            u8 oa = BdatGetU8Direct(table, "order", a);
            u8 ob = BdatGetU8Direct(table, "order", b);
            if (oa > ob) {
                swapped = 1;
                mIds[j] ^= mIds[j + 1];
                mIds[j + 1] ^= mIds[j];
                mIds[j] ^= mIds[j + 1];
            }
        }
        if (swapped == 0) break;
    }
    if (target != 0) {
        // Locate the target id and derive its page row / scroll base.
        int pos = 0;
        for (int idx = 0; idx < mCount; idx++) {
            if (target == mIds[idx]) {
                pos = idx;
                break;
            }
        }
        mSelRow = pos >= 10 ? 9 : pos;
        // Retail assigns the raw split then clamps negatives with a second
        // store (sth before the extsh. sign test).
        mScrollBase = pos - 9;
        if ((s16)(pos - 9) < 0) {
            mScrollBase = 0;
        }
    }
}

u16 CTutorialIdTable::GetEntryIdAt(u16 index) {
    if (index >= mCount)
        return 0;
    return mIds[index];
}

CTutorialList::CTutorialList(u16 targetId)
    : mMemRegion(), mArcFile(0), mBdatFile(0), mArcResAcc(0), mpLayout(0),
      mAnimIn(0), mAnimInfoIn(0), mCursor(0), mScrollBar(0), mSortMenu(),
      mLoaded(0), mState(TUTORIAL_LIST_STATE_IDLE), mReady(0), mIdle(1),
      mCursorRow(0), mTopRow(0), mTargetId(targetId), mSortCategory(0), mIdTable() {
    mScrollBar = CScrollBar(1);
    mSortMenu = CSortMenu();
    mIdTable = CTutorialIdTable();
}

CTutorialList::~CTutorialList() {}

void CTutorialList::load() {
    mArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/TutorialList.arc", this, 0, 0);
    mBdatFile = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap::getMenuBdatBuffer(),
        "/common/jp/bdat_menu_ttrl.bin", this, 0, 0);
    mScrollBar.loadLayoutArc();
    mSortMenu.Init();
    mReady = 0;
}

void CTutorialList::update() {
    if (mLoaded == 0) return;
    switch (mState) {
    case TUTORIAL_LIST_STATE_IN:
        stepIn();
        break;
    case TUTORIAL_LIST_STATE_INFO_IN:
        stepInfoIn();
        break;
    case TUTORIAL_LIST_STATE_INFO_OUT:
        stepInfoOut();
        break;
    case TUTORIAL_LIST_STATE_OUT:
        stepOut();
        break;
    }
    mpLayout->Animate(0);
    mCursor.Update();
    mScrollBar.UpdateDispatch();
    mSortMenu.Move();
}

void CTutorialList::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded != 0) {
        drawLayout(mpLayout, drawInfo, 0, 1);
        mScrollBar.draw(drawInfo);
        mSortMenu.Draw(drawInfo);
        mCursor.DrawLayout(drawInfo);
    }
}

void CTutorialList::teardown() {
    CBdat::clearEntry(4);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mBdatFile);
    mLoaded = 0;
    if (mpLayout != 0) {
        delete mpLayout;
        mpLayout = 0;
    }
    releaseArcResourceAccessor(mArcResAcc);
    sTutorialListBdatData = 0;
    mCursor.cleanup();
    mScrollBar.Teardown();
    mSortMenu.Term();
    mMemRegion.deleteRegion();
}

int CTutorialList::isReady() {
    if (mScrollBar.isVisible() == 0)
        return 0;
    if (mSortMenu.IsReady() != 0)
        return mReady;
    return 0;
}

int CTutorialList::isIdle() { return mIdle; }

void CTutorialList::beginOpen() {
    if (mState != TUTORIAL_LIST_STATE_IDLE) return;
    mState = TUTORIAL_LIST_STATE_IN;
    mIdle = 0;
    enableInAnim();

    nw4r::math::VEC3 pos;
    pos.x = 144.0f;
    pos.y = 108.0f;
    pos.z = 0.0f;
    mScrollBar.InitRootPane(&pos);
    mScrollBar.UpdateThumb(0xa, mIdTable.mCount);
    mScrollBar.PlaceThumb(mTopRow);
    updateRowTexts();
    moveCursor();
}

void CTutorialList::beginClose() {
    if (mState == TUTORIAL_LIST_STATE_OPEN) {
        mState = TUTORIAL_LIST_STATE_INFO_OUT;
        mIdle = 0;
        enableInfoAnim();
        mCursor.SetVisible(0);
        mScrollBar.requestScrollOut();
        playUISound(6);
    }
}

void CTutorialList::cursorUp() {
    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() == 0)
            return;
        mSortMenu.CursorUp();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mCursor.setRootPaneTranslate(&pos);
    } else {
        u8 page = mCursorRow;
        u16 content = mIdTable.mCount;
        u8 cnt8 = (u8)content;
        mCursorRow = page - 1;
        if ((s8)(u8)(page - 1) < 0) {
            mCursorRow = 0;
            s16 sel = mTopRow;
            mTopRow = sel - 1;
            if ((s16)(sel - 1) < 0) {
                if (cnt8 >= 10) {
                    mCursorRow = 9;
                    mTopRow = cnt8 - 10;
                } else {
                    mCursorRow = cnt8 - 1;
                    mTopRow = 0;
                    if ((s8)(u8)(cnt8 - 1) < 0)
                        mCursorRow = 0;
                }
            }
        }
        updateRowTexts();
        moveCursor();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

void CTutorialList::cursorDown() {
    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() == 0)
            return;
        mSortMenu.CursorDown();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mCursor.setRootPaneTranslate(&pos);
    } else {
        u8 count = (u8)mIdTable.mCount;
        if (count >= 10) {
            mCursorRow = mCursorRow + 1;
            if (mCursorRow >= 10) {
                int limit = count - 10;
                mCursorRow = 9;
                mTopRow = mTopRow + 1;
                if ((int)mTopRow > limit) {
                    mCursorRow = 0;
                    mTopRow = 0;
                }
            }
        } else {
            mCursorRow = mCursorRow + 1;
            if ((s8)(u8)mCursorRow >= count) {
                mCursorRow = 0;
                mTopRow = 0;
            }
        }
        updateRowTexts();
        moveCursor();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

void CTutorialList::pageUp() {
    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() == 0)
            return;
        mSortMenu.PageUp();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mCursor.setRootPaneTranslate(&pos);
    } else {
        u8 count = (u8)mIdTable.mCount;
        if (count >= 10) {
            s16 sel = mTopRow;
            s16 v = sel - 10;
            mTopRow = v;
            if (v < 0) {
                // The last row of the page before, unless there is none.
                int b = v + 9;
                mCursorRow = b;
                mTopRow = 0;
                if ((s8)(u8)b < 0)
                    mCursorRow = 0;
            }
        } else {
            mCursorRow = 0;
            mTopRow = 0;
        }
        updateRowTexts();
        moveCursor();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

void CTutorialList::pageDown() {
    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() == 0)
            return;
        mSortMenu.PageDown();
        nw4r::math::VEC3 pos = mSortMenu.GetCursorPos();
        mCursor.setRootPaneTranslate(&pos);
    } else {
        u8 count = (u8)mIdTable.mCount;
        if (count >= 10) {
            int limit = count - 10;
            s16 v = mTopRow + 10;
            mTopRow = v;
            if ((int)v > limit) {
                u8 d = (u8)((int)v - limit);
                mCursorRow = d;
                mTopRow = limit;
                if ((s8)d >= 10)
                    mCursorRow = 9;
            }
        } else {
            // keep the decrement unmasked in an int so retail's single-reg
            // subi/stb/extsb shape is reproduced
            int last = count - 1;
            mCursorRow = last;
            mTopRow = 0;
            if ((s8)(u8)last < 0)
                mCursorRow = 0;
        }
        updateRowTexts();
        moveCursor();
        mScrollBar.PlaceThumb(mTopRow);
    }
    playUISound(1);
}

u16 CTutorialList::getSelectedId() {
    return mIdTable.GetEntryIdAt((u16)(mCursorRow + mTopRow));
}

void CTutorialList::refreshRowTexts() { updateRowTexts(); }

// Closes the category menu, or opens it next to its button.
void CTutorialList::toggleSortMenu() {
    if (mSortMenu.IsOpen() != 0) {
        if (mSortMenu.IsIdle() == 0)
            return;
        mCursor.SetVisible(1);
        mSortMenu.Close();
        updateSortText();
        moveCursor();
        playUISound(6);
        return;
    }
    nw4r::lyt::Pane* root = mpLayout->GetRootPane();
    // Both panes resolved inline in the call: MWCC evaluates args
    // right-to-left, so the bar pane (arg 3) is looked up and spilled first.
    nw4r::math::VEC3 pos = ScalePaneWorldPos(
                  root->FindPaneByName("nul_btn", true),
                  root->FindPaneByName("nul_proportion", true),
                  root);
    mSortMenu.SetPos(&pos);
    fillSortMenu();
    mCursor.SetVisible(1);
    mSortMenu.Open();
    nw4r::math::VEC3 curPos = mSortMenu.GetCursorPos();
    mCursor.setRootPaneTranslate(&curPos);
    playUISound(2);
}

int CTutorialList::isSortMenuOpen() { return mSortMenu.IsOpen(); }

// Closes the category menu; silent for 1.
void CTutorialList::closeSortMenu(int arg) {
    if (mSortMenu.IsOpen() == 0) return;
    if (mSortMenu.IsIdle() == 0) return;
    mCursor.SetVisible(1);
    mSortMenu.Close();
    updateSortText();
    moveCursor();
    if (arg == 0) {
        playUISound(6);
    }
}

// Shows the category chosen in the menu.
void CTutorialList::applySort() {
    if (mSortMenu.IsOpen() == 0) return;
    if (mSortMenu.IsIdle() == 0) return;
    u8 page = mSortMenu.GetCursor();
    mSortCategory = page;
    mIdTable.Rebuild(0, page);
    mCursorRow = 0;
    mTopRow = 0;
    mScrollBar.UpdateThumb(0xa, mIdTable.mCount);
    mScrollBar.PlaceThumb(mTopRow);
    closeSortMenu(1);
    updateRowTexts();
    playUISound(3);
}

int CTutorialList::getKeyHelpId() {
    return (mSortMenu.IsOpen() != 0) + 0x73;
}

void CTutorialList::stepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = TUTORIAL_LIST_STATE_INFO_IN;
        enableInfoAnim();
        mScrollBar.requestScrollIn();
    }
}

void CTutorialList::stepInfoIn() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = TUTORIAL_LIST_STATE_OPEN;
        moveCursor();
        mIdle = 1;
    }
}

void CTutorialList::stepInfoOut() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mState = TUTORIAL_LIST_STATE_OUT;
        enableInAnim();
    }
}

void CTutorialList::stepOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = TUTORIAL_LIST_STATE_IDLE;
        mIdle = 1;
    }
}

void CTutorialList::enableInAnim() {
    mpLayout->SetAnimationEnable(mAnimInfoIn, false);
    mpLayout->SetAnimationEnable(mAnimIn, true);
}

void CTutorialList::enableInfoAnim() {
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimInfoIn, true);
}

void CTutorialList::updateRowTexts() {
    for (u32 i = 0; i < 10; i++) {
        char buf[0x20];
        u8 idx = (u8)(i + mTopRow);
        sprintf(buf, "pic_icon%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane();
        nw4r::lyt::Pane* text = pane->FindPaneByName(buf, true);
        text->SetVisible(false);
        sprintf(buf, "txt_tit%02d", (u8)i + 1);
        u16 sel = mIdTable.GetEntryIdAt(idx);
        if (sel == 0) {
            LayoutSetTextBoxFmtValue(mpLayout, buf, "", 0);
        } else {
            char* txt = BdatGetPtrDirect(sTutorialListBdatData, "title", sel);
            LayoutSetTextBoxFmtValue(mpLayout, buf, txt, 0);
            if (BdatGetU8Direct(sTutorialListBdatData, (const char*)("type"), sel) == 0) {
                if (getGameFlag(sel + FLAG_TUTORIAL_READ) == 0) {
                    text->SetVisible(true);
                }
            }
        }
    }
}

void CTutorialList::moveCursor() {
    char name[0x28];
    sprintf(name, "nul_tit%02d", (int)mCursorRow + 1);
    mCursor.SetVisible(1);
    nw4r::lyt::Pane* pagePane =
        mpLayout->GetRootPane()->FindPaneByName(name, true);
    nw4r::lyt::Pane* barPane =
        mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(pagePane, barPane, mpLayout->GetRootPane());
    mCursor.setRootPaneTranslate(&pos);
}

void CTutorialList::fillSortMenu() {
    if (mSortMenu.IsOpen() != 0) return;
    mSortMenu.Clear();
    mSortMenu.Add(BdatTouchStringCell("MNU_main", "name", 0x25));
    mSortMenu.Add(BdatTouchStringCell("MNU_main", "name", 0x26));
    mSortMenu.Add(BdatTouchStringCell("MNU_main", "name", 0x27));
    mSortMenu.Add(BdatTouchStringCell("MNU_main", "name", 0x28));
    mSortMenu.SetSelect(mSortCategory);
}

void CTutorialList::updateSortText() {
    char* text = BdatTouchStringCell("MNU_main", "name", mSortCategory + 0x25);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_btn", text, 0);
}

// Shows the list once every file is there.
void CTutorialList::setReady() {
    if (mArcResAcc == 0 || mBdatFile != 0) return;
    mReady = 1;
    mLoaded = 1;
    mIdTable.Rebuild(mTargetId, 0);
    mCursorRow = (s8)mIdTable.mSelRow;
    mTopRow = mIdTable.mScrollBase;
    updateRowTexts();
}

bool CTutorialList::OnFileEvent(CEventFile* event) {
    if (mArcFile == event->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000,
                             "CTutorialList", 0);
        CLayoutRegionScope regionHost(&mMemRegion);

        u8* fileData = static_cast<u8*>(mArcFile->getData());
        mtl::MemManager::setMemInitFlag(false);

        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");

        buildLayout(&mpLayout, mArcResAcc, "mf85_opt01_tutlist.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc,
                                "mf85_opt01_tutlist_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc,
                                "mf85_opt01_tutlist_info_in.brlan");

        nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane, CDeviceFont::getFontInfo(1)->getFont());

        enableInAnim();
        mpLayout->Animate(0);

        char* title = BdatTouchStringCell("MNU_main", "name", 0x24);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_btntit", title, 0);

        // Icon of the button for the controller in use.
        const char* sel = cf::CfGameManager::isClassicController(-1) != 0
                              ? "fileID_2"
                              : "fileID_1";
        u16 msgId = BdatGetU16ByTableKey("MNU_kyeassign", sel, 0x61);
        char* texName = MakeTplNameSysFile((u32)msgId);
        CTutorialMsgObj* obj =
            (CTutorialMsgObj*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, 0);
        if (obj != 0) {
            PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", (TPLPalette*)obj);
            // Row/col counts are lhz-loaded before the pane lookup; the
            // u16->f32 stores expand to MWCC's 0x4330-magic int-to-double
            // sequence against the .sdata2 pool constant.
            u16 row = obj->chain->pCoords->c2;
            u16 col = obj->chain->pCoords->c0;
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane();
            pane = pane->FindPaneByName("pic_soatbtn", true);
            if (pane != 0) {
                pane->SetSize(nw4r::lyt::Size(row, col));
            }
        }

        updateSortText();

        mCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mCursor.initLayout();

        setReady();
        mArcFile = 0;
        mMemRegion.validateHeap();
        return true;
    }
    if (mBdatFile == event->mFileHandle) {
        u8* data2 = static_cast<u8*>(mBdatFile->getData());
        CBdat::setBdatEntry(4, data2);
        sTutorialListBdatData = CBdat::getInstance()->getFP("MNU_ttrl");
        mBdatFile = 0;
        setReady();
        return true;
    }
    return false;
}

// Play the tutorial voice: gate on the handle's +0x3F00 bit-1 flag, the
// voice-idle virtual (isDead, +0x2BC), the battle-state mapping and a 0xA0
// handle-buffer allocation, then play voice 0xDD2 through the embedded
// +0x3E9C sub-object. Always returns 0.
cf::CVS_THREAD* playTutorialVoice(cf::CfObjectActor* handle) {
    if ((handle->mKindFlags & cf::CfObject::KIND_PC) == 0) return 0;
    if (handle->isDead() != 0) return 0;
    if (getVoiceMemberId(handle) != 5) return 0;
    if (cf::CCharVoiceMan::dispatchById(0xa0, 1) == 0) return 0;
    cf::CfObjectMove* voice = handle;
    RequestVoicePlayback(voice, 0xdd2, 0xa0);
    return 0;
}
