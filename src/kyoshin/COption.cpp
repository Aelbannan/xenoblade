#include "kyoshin/COption.hpp"
#include "kyoshin/code_80296898.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "monolib/device.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkSystemPack.hpp"
#include <stdio.h>
#include <string.h>

// Per-row text ids (MNU_main "name" column) of the 21 option rows: category
// caption, row heading, and up to six choice labels.
static u16 sOptionCatMsg[22] = {
    0x90, 0x89, 0x3C, 0, 0, 0, 0, 0, 0x45, 0, 0, 0, 0, 0, 0, 0, 0x59, 0, 0x60, 0, 0, 0,
};
static u16 sOptionHeadMsg[22] = {
    0x91, 0x8A, 0x3D, 0x3E, 0x3F, 0x42, 0x73, 0x76, 0x46, 0x47, 0x4A,
    0x4B, 0x4C, 0x52, 0x56, 0x79, 0x5A, 0x5D, 0x61, 0x86, 0x64, 0,
};
static u16 sOptionBtnMsg[21][6] = {
    {0x92, 0x93, 0, 0, 0, 0},       {0x8B, 0x8C, 0x8D, 0x8E, 0x8F, 0},
    {0x41, 0x40, 0, 0, 0, 0},       {0x41, 0x40, 0, 0, 0, 0},
    {0x41, 0x40, 0, 0, 0, 0},       {0x43, 0x44, 0, 0, 0, 0},
    {0x75, 0x74, 0, 0, 0, 0},       {0x78, 0x77, 0, 0, 0, 0},
    {0x49, 0x48, 0, 0, 0, 0},       {0x49, 0x48, 0, 0, 0, 0},
    {0x4D, 0x4E, 0x4F, 0x50, 0x51, 0}, {0x4D, 0x4E, 0x4F, 0x50, 0x51, 0},
    {0x4D, 0x4E, 0x4F, 0x50, 0x51, 0}, {0x53, 0x54, 0x55, 0, 0, 0},
    {0x58, 0x57, 0, 0, 0, 0},       {0x7B, 0x7A, 0, 0, 0, 0},
    {0x5C, 0x5B, 0, 0, 0, 0},       {0x5E, 0x5F, 0, 0, 0, 0},
    {0x62, 0x63, 0, 0, 0, 0},       {0x88, 0x87, 0, 0, 0, 0},
    {0x65, 0x66, 0, 0, 0, 0},
};
// Number of choices of each row (the frame-rate row holds its top value).
static u8 sOptionCellMax[21] = {
    2, 16, 2, 2, 2, 2, 2, 2, 2, 2, 5, 5, 5, 3, 2, 2, 2, 2, 2, 2, 2,
};
// Rows whose "pic_bcln" separator bar is shown.
static bool sOptionBclnVisible[21] = {
    0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0,
};

// Working copy of the game configuration that the option rows edit.
Class_80296898 gOptionConfigEdit;
// Voice-language value last pushed to the game objects.
u8 gOptionVoiceLanguage;

CCur19::CCur19(nw4r::lyt::ArcResourceAccessor* accessor) : CBaseCur(accessor) {}

CCur19::~CCur19() {}

void CCur19::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs19.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs19_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs19_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
    setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true), false);
    setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true), false);
}

void CCur19::showPaneA() {
    setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true), true);
    setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true), false);
    SetActive();
}

void CCur19::showPaneB() {
    setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true), false);
    setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true), true);
    SetActive();
}

void CCur19::checkDeactivate() {
    if (advanceAnimTransform(mpAnimTrans1, 1.0f)) {
        mActive = 0;
        DeactivateTail();
        setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true), false);
        setPaneVisible(mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true), false);
    }
}

COption::COption(u8 kind)
    : mFileHandle(nullptr), mArcAccessor(nullptr), mLayout(nullptr),
      mAnimTransA(nullptr), mAnimTransB(nullptr), mIsLoaded(0), mState(OPTION_STATE_IDLE),
      mIsReady(0), mLiveFlag(1), mRowTop(0), mRow(0), mIsEditing(0),
      mSavedCellValue(0), mConfirmGate(0), mDialogChoice(0), mSecondConfirm(0),
      mDialogAccepted(0), mKind(kind), mScrollBar(0), mSysWin(0), mSyncState(0),
      field_0x100(0) {}

COption::~COption() {}

void COption::rebuildWidgets() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "menu/jp/Option.arc", this, 0, 0);
    mScrollBar = CScrollBar(1);
    mScrollBar.loadLayoutArc();
    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_PANE_30_SINGLE);
    mSysWin.loadSystemArc();
    mIsReady = 0;
}

void COption::tickState() {
    if (mIsLoaded == 0) return;
    switch (mState) {
    case OPTION_STATE_OPEN_A:
        advanceState1To2();
        break;
    case OPTION_STATE_OPEN_B:
        advanceState2To3();
        break;
    case OPTION_STATE_CLOSE_A:
        advanceState4To5();
        break;
    case OPTION_STATE_CLOSE_B:
        advanceState5To0();
        break;
    case OPTION_STATE_CONFIRM_DIRTY:
        advanceState6To3();
        break;
    case OPTION_STATE_SYNC_CONFIG:
        tickConfigSync();
        break;
    case OPTION_STATE_OPEN_CONFIG_DIALOG:
        advanceState8To9();
        break;
    case OPTION_STATE_APPLY_CONFIG:
        advanceState10To3();
        break;
    }
    mLayout->Animate(0);
    mScrollBar.UpdateDispatch();
    mCur78.Update();
    mCur90.Update();
    mSysWin.dispatchPhase();
    mCurE4.Update();
}

void COption::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mIsLoaded != 0) {
        drawLayout(mLayout, drawInfo, 0, 1);
        mScrollBar.draw(drawInfo);
        if (!mSysWin.isOpened()) {
            if (mIsEditing == 0) {
                mCur78.DrawLayout(drawInfo);
            } else {
                mCur90.DrawLayout(drawInfo);
            }
        }
        mSysWin.drawLayout(drawInfo);
        mCurE4.DrawLayout(drawInfo);
    }
}

void COption::teardown() {
    closeFileHandle(&mFileHandle);
    mIsLoaded = 0;
    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }
    releaseArcResourceAccessor(mArcAccessor);
    mArcAccessor = 0;
    mScrollBar.Teardown();
    mCur78.cleanup();
    mCur90.cleanup();
    mSysWin.termLayout();
    mCurE4.cleanup();
    mMemRegion.deleteRegion();
}

int COption::isWindowReady() {
    if (!mScrollBar.isVisible()) return 0;
    if (!mSysWin.isReady()) return 0;
    return mIsReady;
}

int COption::getLiveFlag() { return mLiveFlag; }
int COption::getConfirmGate() { return mConfirmGate; }
int COption::getSecondConfirm() { return mSecondConfirm; }

void COption::cursorUp() {
    if ((mState == OPTION_STATE_ACTIVE || mState == OPTION_STATE_CONFIG_DIALOG) && mConfirmGate == 0) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isActive()) {
                mDialogChoice--;
                if (mDialogChoice < 0) {
                    mDialogChoice = 1;
                }
                refreshCursorPanes();
                playUISound(1);
            }
        } else if (mIsEditing == 0) {
            mRowTop--;
            if (mRowTop < 0) {
                mRowTop = 0;
                mRow--;
                if (mRow < 0) {
                    mRowTop = 6;
                    mRow = 14;
                }
            }
            refreshRows();
            refreshCursorPanes();
            mScrollBar.PlaceThumb(mRow);
            playUISound(1);
        }
    }
}

void COption::cursorDown() {
    if ((mState == OPTION_STATE_ACTIVE || mState == OPTION_STATE_CONFIG_DIALOG) && mConfirmGate == 0) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isActive()) {
                mDialogChoice++;
                if (mDialogChoice >= 2) {
                    mDialogChoice = 0;
                }
                refreshCursorPanes();
                playUISound(1);
            }
        } else if (mIsEditing == 0) {
            mRowTop++;
            if (mRowTop >= 7) {
                mRowTop = 6;
                mRow++;
                if (mRow > 14) {
                    mRowTop = 0;
                    mRow = 0;
                }
            }
            refreshRows();
            refreshCursorPanes();
            mScrollBar.PlaceThumb(mRow);
            playUISound(1);
        }
    }
}

void COption::pageUp() {
    if ((mState == OPTION_STATE_ACTIVE || mState == OPTION_STATE_CONFIG_DIALOG) && mConfirmGate == 0) {
        if (!mSysWin.isOpened()) {
            if (mIsEditing != 0) {
                configDecrement();
            } else {
                mRow -= 7;
                if (mRow < 0) {
                    mRowTop = mRow + 6;
                    mRow = 0;
                    if (mRowTop < 0) {
                        mRowTop = 0;
                    }
                }
                refreshRows();
                refreshCursorPanes();
                mScrollBar.PlaceThumb(mRow);
            }
            playUISound(1);
        }
    }
}

void COption::pageDown() {
    if ((mState == OPTION_STATE_ACTIVE || mState == OPTION_STATE_CONFIG_DIALOG) && mConfirmGate == 0) {
        if (!mSysWin.isOpened()) {
            if (mIsEditing != 0) {
                configIncrement();
            } else {
                mRow += 7;
                if (mRow > 14) {
                    mRowTop = mRow - 14;
                    mRow = 14;
                    if (mRowTop >= 7) {
                        mRowTop = 6;
                    }
                }
                refreshRows();
                refreshCursorPanes();
                mScrollBar.PlaceThumb(mRow);
            }
            playUISound(1);
        }
    }
}

void COption::beginScrollSetup() {
    if (mState == OPTION_STATE_IDLE) {
        mState = OPTION_STATE_OPEN_A;
        mLiveFlag = 0;
        mScrollBar.UpdateThumb(7, 21);
        nw4r::math::VEC3 pos(176.0f, 150.0f, 0.0f);
        mScrollBar.InitRootPane(&pos);
        mScrollBar.PlaceThumb(mRow);
        mScrollBar.requestScrollIn();
    }
}

void COption::confirmSelection() {
    if (mState == OPTION_STATE_ACTIVE) {
        mState = OPTION_STATE_CLOSE_A;
        mLiveFlag = 0;
        mScrollBar.requestScrollOut();
        mCur78.SetVisible(0);
        mCur90.SetVisible(0);
        playUISound(6);
    }
}

void COption::handleLeft() {
    if ((mState == OPTION_STATE_ACTIVE || mState == OPTION_STATE_CONFIG_DIALOG) && mConfirmGate == 0) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isActive()) {
                mState = mState == OPTION_STATE_ACTIVE ? OPTION_STATE_SYNC_CONFIG : OPTION_STATE_APPLY_CONFIG;
                mLiveFlag = 0;
                mSysWin.advancePhase3();
                mCur78.SetVisible(1);
                mCurE4.SetVisible(0);
                mDialogAccepted = 0;
                if (mDialogChoice == 0) {
                    playUISound(3);
                } else {
                    playUISound(6);
                }
                mSyncState = 0;
            }
        } else {
            if (mIsEditing != 0) {
                mIsEditing = 0;
                refreshCursorPanes();
            } else {
                mIsEditing = 1;
                refreshCursorPanes();
                mSavedCellValue = readCurrentConfigCell();
            }
            playUISound(3);
        }
    }
}

void COption::handleRightAccept(int accept) {
    if ((mState == OPTION_STATE_ACTIVE || mState == OPTION_STATE_CONFIG_DIALOG) && mConfirmGate == 0) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isActive() && accept == 0) {
                mState = mState == OPTION_STATE_ACTIVE ? OPTION_STATE_SYNC_CONFIG : OPTION_STATE_APPLY_CONFIG;
                mLiveFlag = 0;
                mDialogChoice = 1;
                mSysWin.advancePhase3();
                mCur78.SetVisible(1);
                mCurE4.SetVisible(0);
                mDialogAccepted = 1;
                mSyncState = 0;
                playUISound(6);
            }
        } else {
            if (mIsEditing != 0) {
                if (accept != 0) return;
                mIsEditing = 0;
                refreshCursorPanes();
            } else {
                if (isConfigDirty()) {
                    mState = OPTION_STATE_CONFIRM_DIRTY;
                    mLiveFlag = 0;
                    mDialogChoice = 0;
                    char* title = BdatTouchStringCell("MNU_main", "name", mKind != 0 ? 112 : 103);
                    char* textA = BdatTouchStringCell("MNU_main", "name", 113);
                    char* textB = BdatTouchStringCell("MNU_main", "name", 114);
                    mSysWin.setKindContent(title, 0);
                    mSysWin.setTwoTextValues(textA, textB);
                    mSysWin.applyKind(0);
                    mSysWin.openPhase1();
                } else {
                    mConfirmGate = 1;
                }
                if (accept != 0) {
                    mSecondConfirm = 1;
                }
            }
            playUISound(6);
        }
    }
}

void COption::openConfigDialog() {
    if (!mSysWin.isOpened() && mIsEditing == 0) {
        mState = OPTION_STATE_OPEN_CONFIG_DIALOG;
        mLiveFlag = 0;
        mDialogChoice = 0;
        char* title = BdatTouchStringCell("MNU_main", "name", 109);
        char* textA = BdatTouchStringCell("MNU_main", "name", 110);
        char* textB = BdatTouchStringCell("MNU_main", "name", 111);
        mSysWin.setKindContent(title, 0);
        mSysWin.setTwoTextValues(textA, textB);
        mSysWin.applyKind(0);
        mSysWin.openPhase1();
        playUISound(3);
    }
}

int COption::getNavCode() {
    if (mSysWin.isOpened()) return 0;
    if (mIsEditing != 0) return 0x6D;
    return isConfigDirty() != 0 ? 0x6E : 0x6C;
}

void COption::advanceState1To2() {
    if (advanceAnimTransform(mAnimTransA, 1.0f)) {
        mState = OPTION_STATE_OPEN_B;
        setupSubAnim24();
    }
}

void COption::advanceState2To3() {
    if (advanceAnimTransform(mAnimTransB, 1.0f)) {
        mState = OPTION_STATE_ACTIVE;
        mLiveFlag = 1;
        mCur78.SetVisible(1);
        mCur90.SetVisible(1);
        refreshCursorPanes();
    }
}

void COption::advanceState4To5() {
    if (AnimRewindFrame(mAnimTransB, 1.0f)) {
        mState = OPTION_STATE_CLOSE_B;
        setupSubAnim20();
    }
}

void COption::advanceState5To0() {
    if (AnimRewindFrame(mAnimTransA, 1.0f)) {
        mState = OPTION_STATE_IDLE;
        mLiveFlag = 1;
    }
}

void COption::advanceState6To3() {
    if (mSysWin.isActive()) {
        mState = OPTION_STATE_ACTIVE;
        mLiveFlag = 1;
        mCur78.SetVisible(0);
        mCurE4.SetVisible(1);
        refreshCursorPanes();
    }
}

void COption::tickConfigSync() {
    if (mSyncState == 0) {
        if (mDialogChoice == 0) {
            u8 voiceLanguage = Class_80296898::getInstance()->mConfigData[0xC];
            updateConfig(gOptionConfigEdit.mSlotFlags, true);
            if (voiceLanguage != Class_80296898::getInstance()->mConfigData[0xC]) {
                if (cf::CfGameManager::isManagerInitialized() && !(gmPauseFlags & 0x1000000)) {
                    for (cf::CfObject* obj = firstObjB68(); obj != nullptr; obj = nextObjB68(obj)) {
                        static_cast<cf::CfObjectMove*>(obj)->relaySubB0Slot2C();
                    }
                    for (cf::CfObject* obj = firstObjB48(); obj != nullptr; obj = nextObjB48(obj)) {
                        static_cast<cf::CfObjectMove*>(obj)->relaySubB0Slot2C();
                    }
                }
            }
            if (voiceLanguage != Class_80296898::getInstance()->mConfigData[0xC]) {
                gOptionVoiceLanguage = Class_80296898::getInstance()->mConfigData[0xC];
            }
        }
        mSyncState = 1;
        field_0x100 = 0;
    } else if (mSyncState == 1) {
        if (CWorkSystemPack::arePacksLoaded()) {
            mSyncState = 2;
        }
    } else if (mSyncState == 2) {
        if (mSysWin.isActive()) {
            mState = OPTION_STATE_ACTIVE;
            mLiveFlag = 1;
            if (mDialogAccepted == 0) {
                mConfirmGate = 1;
            }
        }
    }
}

void COption::advanceState8To9() {
    if (mSysWin.isActive()) {
        mState = OPTION_STATE_CONFIG_DIALOG;
        mLiveFlag = 1;
        mCur78.SetVisible(0);
        mCurE4.SetVisible(1);
        refreshCursorPanes();
    }
}

void COption::advanceState10To3() {
    if (mSysWin.isActive()) {
        mState = OPTION_STATE_ACTIVE;
        mLiveFlag = 1;
        if (mDialogChoice == 0) {
            gOptionConfigEdit.init();
            refreshRows();
        }
    }
}

void COption::syncConfigAndRefresh() {
    if (mArcAccessor != 0) {
        mIsReady = 1;
        mIsLoaded = 1;
        memcpy(&gOptionConfigEdit, Class_80296898::getInstance(), sizeof(Class_80296898));
        refreshRows();
    }
}

void COption::refreshRows() {
    char name[32];
    for (u8 i = 0; i < 7; i++) {
        u8 row = i + mRow;
        sprintf(name, "pic_cat%02d", i + 1);
        nw4r::lyt::Pane* catPane = mLayout->GetRootPane()->FindPaneByName(name, true);
        u16 catMsg = sOptionCatMsg[row];
        if (catMsg != 0) {
            setPaneVisible(catPane, true);
            sprintf(name, "txt_cat%02d", i + 1);
            LayoutSetTextBoxFmtValue(mLayout, name, BdatTouchStringCell("MNU_main", "name", catMsg), 0);
        } else {
            setPaneVisible(catPane, false);
        }
        u16 headMsg = sOptionHeadMsg[row];
        sprintf(name, "txt_head%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, name, BdatTouchStringCell("MNU_main", "name", headMsg), 0);
        u16 btnMsg = sOptionBtnMsg[row][readConfigCell(row)];
        sprintf(name, "txt_btn%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, name, BdatTouchStringCell("MNU_main", "name", btnMsg), 0);
        bool bcln = sOptionBclnVisible[row];
        sprintf(name, "pic_bcln%02d", i + 1);
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(name, true), bcln);
    }
    char* help = BdatTouchStringCell("MNU_main", "help", sOptionHeadMsg[mRowTop + mRow]);
    LayoutSetTextBoxFmtValue(mLayout, "txt_comment", help, 0);
}

u16 COption::readConfigCell(u8 row) {
    switch (row) {
    case 0:
        return gOptionConfigEdit.mConfigData[0xC];
    case 1:
        switch (gOptionConfigEdit.mFrameCount) {
        case 8:
            return 0;
        case 10:
            return 1;
        case 12:
            return 2;
        case 14:
            return 3;
        case 16:
            return 4;
        }
        break;
    case 2:
        return gOptionConfigEdit.mConfigData[0x10];
    case 3:
        return gOptionConfigEdit.mConfigData[0x11];
    case 4:
        return gOptionConfigEdit.mConfigData[0x13];
    case 5:
        return gOptionConfigEdit.mConfigData[0x12];
    case 6:
        return gOptionConfigEdit.mConfigData[0x14];
    case 7:
        return gOptionConfigEdit.mConfigData[0x15];
    case 8:
        return gOptionConfigEdit.mSlotFlags[0];
    case 9:
        return gOptionConfigEdit.mSlotFlags[1];
    case 10:
        return gOptionConfigEdit.mSlotFlags[2];
    case 11:
        return gOptionConfigEdit.mSlotFlags[3];
    case 12:
        return gOptionConfigEdit.mSlotFlags[4];
    case 13:
        return gOptionConfigEdit.mSlotFlags[5];
    case 14:
        return gOptionConfigEdit.mSlotFlags[6];
    case 15:
        return gOptionConfigEdit.mSlotFlags[7];
    case 16:
        return gOptionConfigEdit.mConfigData[0x0];
    case 17:
        return gOptionConfigEdit.mConfigData[0x1];
    case 18:
        return gOptionConfigEdit.mConfigData[0x20];
    case 19:
        return gOptionConfigEdit.mConfigData[0x22];
    case 20:
        return gOptionConfigEdit.mConfigData[0x21];
    }
    return 0;
}

u16 COption::readCurrentConfigCell() {
    return readConfigCell((u8)((u32)mRowTop + (u32)mRow));
}

void COption::writeConfigCell(u8 value) {
    switch (mRowTop + mRow) {
    case 0:
        gOptionConfigEdit.mConfigData[0xC] = value;
        break;
    case 1:
        gOptionConfigEdit.mFrameCount = value;
        break;
    case 2:
        gOptionConfigEdit.mConfigData[0x10] = value;
        break;
    case 3:
        gOptionConfigEdit.mConfigData[0x11] = value;
        break;
    case 4:
        gOptionConfigEdit.mConfigData[0x13] = value;
        break;
    case 5:
        gOptionConfigEdit.mConfigData[0x12] = value;
        break;
    case 6:
        gOptionConfigEdit.mConfigData[0x14] = value;
        break;
    case 7:
        gOptionConfigEdit.mConfigData[0x15] = value;
        break;
    case 8:
        gOptionConfigEdit.mSlotFlags[0] = value;
        break;
    case 9:
        gOptionConfigEdit.mSlotFlags[1] = value;
        break;
    case 10:
        gOptionConfigEdit.mSlotFlags[2] = value;
        break;
    case 11:
        gOptionConfigEdit.mSlotFlags[3] = value;
        break;
    case 12:
        gOptionConfigEdit.mSlotFlags[4] = value;
        break;
    case 13:
        gOptionConfigEdit.mSlotFlags[5] = value;
        break;
    case 14:
        gOptionConfigEdit.mSlotFlags[6] = value;
        break;
    case 15:
        gOptionConfigEdit.mSlotFlags[7] = value;
        break;
    case 16:
        gOptionConfigEdit.mConfigData[0x0] = value;
        break;
    case 17:
        gOptionConfigEdit.mConfigData[0x1] = value;
        break;
    case 18:
        gOptionConfigEdit.mConfigData[0x20] = value;
        break;
    case 19:
        gOptionConfigEdit.mConfigData[0x22] = value;
        break;
    case 20:
        gOptionConfigEdit.mConfigData[0x21] = value;
        break;
    }
}

int COption::getCellMax() { return sOptionCellMax[mRowTop + mRow]; }

void COption::configIncrement() {
    u8 max = getCellMax();
    switch (mRowTop + mRow) {
    case 0:
        if (++gOptionConfigEdit.mConfigData[0xC] >= max) {
            gOptionConfigEdit.mConfigData[0xC] = 0;
        }
        break;
    case 1:
        if ((gOptionConfigEdit.mFrameCount += 2) > max) {
            gOptionConfigEdit.mFrameCount = 8;
        }
        break;
    case 2:
        if (++gOptionConfigEdit.mConfigData[0x10] >= max) {
            gOptionConfigEdit.mConfigData[0x10] = 0;
        }
        break;
    case 3:
        if (++gOptionConfigEdit.mConfigData[0x11] >= max) {
            gOptionConfigEdit.mConfigData[0x11] = 0;
        }
        break;
    case 4:
        if (++gOptionConfigEdit.mConfigData[0x13] >= max) {
            gOptionConfigEdit.mConfigData[0x13] = 0;
        }
        break;
    case 5:
        if (++gOptionConfigEdit.mConfigData[0x12] >= max) {
            gOptionConfigEdit.mConfigData[0x12] = 0;
        }
        break;
    case 6:
        if (++gOptionConfigEdit.mConfigData[0x14] >= max) {
            gOptionConfigEdit.mConfigData[0x14] = 0;
        }
        break;
    case 7:
        if (++gOptionConfigEdit.mConfigData[0x15] >= max) {
            gOptionConfigEdit.mConfigData[0x15] = 0;
        }
        break;
    case 8:
        if (++gOptionConfigEdit.mSlotFlags[0] >= max) {
            gOptionConfigEdit.mSlotFlags[0] = 0;
        }
        break;
    case 9:
        if (++gOptionConfigEdit.mSlotFlags[1] >= max) {
            gOptionConfigEdit.mSlotFlags[1] = 0;
        }
        break;
    case 10:
        if (gOptionConfigEdit.mSlotFlags[2] == 0) {
            gOptionConfigEdit.mSlotFlags[2] = max - 1;
        } else {
            gOptionConfigEdit.mSlotFlags[2]--;
        }
        break;
    case 11:
        if (gOptionConfigEdit.mSlotFlags[3] == 0) {
            gOptionConfigEdit.mSlotFlags[3] = max - 1;
        } else {
            gOptionConfigEdit.mSlotFlags[3]--;
        }
        break;
    case 12:
        if (gOptionConfigEdit.mSlotFlags[4] == 0) {
            gOptionConfigEdit.mSlotFlags[4] = max - 1;
        } else {
            gOptionConfigEdit.mSlotFlags[4]--;
        }
        break;
    case 13:
        if (gOptionConfigEdit.mSlotFlags[5] == 0) {
            gOptionConfigEdit.mSlotFlags[5] = max - 1;
        } else {
            gOptionConfigEdit.mSlotFlags[5]--;
        }
        break;
    case 14:
        if (++gOptionConfigEdit.mSlotFlags[6] >= max) {
            gOptionConfigEdit.mSlotFlags[6] = 0;
        }
        break;
    case 15:
        if (++gOptionConfigEdit.mSlotFlags[7] >= max) {
            gOptionConfigEdit.mSlotFlags[7] = 0;
        }
        break;
    case 16:
        if (++gOptionConfigEdit.mConfigData[0x0] >= max) {
            gOptionConfigEdit.mConfigData[0x0] = 0;
        }
        break;
    case 17:
        if (++gOptionConfigEdit.mConfigData[0x1] >= max) {
            gOptionConfigEdit.mConfigData[0x1] = 0;
        }
        break;
    case 18:
        if (++gOptionConfigEdit.mConfigData[0x20] >= max) {
            gOptionConfigEdit.mConfigData[0x20] = 0;
        }
        break;
    case 19:
        if (++gOptionConfigEdit.mConfigData[0x22] >= max) {
            gOptionConfigEdit.mConfigData[0x22] = 0;
        }
        break;
    case 20:
        if (++gOptionConfigEdit.mConfigData[0x21] >= max) {
            gOptionConfigEdit.mConfigData[0x21] = 0;
        }
        break;
    }
    refreshRows();
    mCur90.showPaneB();
}

void COption::configDecrement() {
    u8 max = getCellMax();
    switch (mRowTop + mRow) {
    case 0:
        if (gOptionConfigEdit.mConfigData[0xC] == 0) {
            gOptionConfigEdit.mConfigData[0xC] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0xC]--;
        }
        break;
    case 1:
        if (gOptionConfigEdit.mFrameCount == 8) {
            gOptionConfigEdit.mFrameCount = max;
        } else {
            gOptionConfigEdit.mFrameCount -= 2;
        }
        break;
    case 2:
        if (gOptionConfigEdit.mConfigData[0x10] == 0) {
            gOptionConfigEdit.mConfigData[0x10] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0x10]--;
        }
        break;
    case 3:
        if (gOptionConfigEdit.mConfigData[0x11] == 0) {
            gOptionConfigEdit.mConfigData[0x11] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0x11]--;
        }
        break;
    case 4:
        if (gOptionConfigEdit.mConfigData[0x13] == 0) {
            gOptionConfigEdit.mConfigData[0x13] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0x13]--;
        }
        break;
    case 5:
        if (gOptionConfigEdit.mConfigData[0x12] == 0) {
            gOptionConfigEdit.mConfigData[0x12] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0x12]--;
        }
        break;
    case 6:
        if (gOptionConfigEdit.mConfigData[0x14] == 0) {
            gOptionConfigEdit.mConfigData[0x14] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0x14]--;
        }
        break;
    case 7:
        if (gOptionConfigEdit.mConfigData[0x15] == 0) {
            gOptionConfigEdit.mConfigData[0x15] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0x15]--;
        }
        break;
    case 8:
        if (gOptionConfigEdit.mSlotFlags[0] == 0) {
            gOptionConfigEdit.mSlotFlags[0] = max - 1;
        } else {
            gOptionConfigEdit.mSlotFlags[0]--;
        }
        break;
    case 9:
        if (gOptionConfigEdit.mSlotFlags[1] == 0) {
            gOptionConfigEdit.mSlotFlags[1] = max - 1;
        } else {
            gOptionConfigEdit.mSlotFlags[1]--;
        }
        break;
    case 10:
        if (++gOptionConfigEdit.mSlotFlags[2] >= max) {
            gOptionConfigEdit.mSlotFlags[2] = 0;
        }
        break;
    case 11:
        if (++gOptionConfigEdit.mSlotFlags[3] >= max) {
            gOptionConfigEdit.mSlotFlags[3] = 0;
        }
        break;
    case 12:
        if (++gOptionConfigEdit.mSlotFlags[4] >= max) {
            gOptionConfigEdit.mSlotFlags[4] = 0;
        }
        break;
    case 13:
        if (++gOptionConfigEdit.mSlotFlags[5] >= max) {
            gOptionConfigEdit.mSlotFlags[5] = 0;
        }
        break;
    case 14:
        if (gOptionConfigEdit.mSlotFlags[6] == 0) {
            gOptionConfigEdit.mSlotFlags[6] = max - 1;
        } else {
            gOptionConfigEdit.mSlotFlags[6]--;
        }
        break;
    case 15:
        if (gOptionConfigEdit.mSlotFlags[7] == 0) {
            gOptionConfigEdit.mSlotFlags[7] = max - 1;
        } else {
            gOptionConfigEdit.mSlotFlags[7]--;
        }
        break;
    case 16:
        if (gOptionConfigEdit.mConfigData[0x0] == 0) {
            gOptionConfigEdit.mConfigData[0x0] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0x0]--;
        }
        break;
    case 17:
        if (gOptionConfigEdit.mConfigData[0x1] == 0) {
            gOptionConfigEdit.mConfigData[0x1] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0x1]--;
        }
        break;
    case 18:
        if (gOptionConfigEdit.mConfigData[0x20] == 0) {
            gOptionConfigEdit.mConfigData[0x20] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0x20]--;
        }
        break;
    case 19:
        if (gOptionConfigEdit.mConfigData[0x22] == 0) {
            gOptionConfigEdit.mConfigData[0x22] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0x22]--;
        }
        break;
    case 20:
        if (gOptionConfigEdit.mConfigData[0x21] == 0) {
            gOptionConfigEdit.mConfigData[0x21] = max - 1;
        } else {
            gOptionConfigEdit.mConfigData[0x21]--;
        }
        break;
    }
    refreshRows();
    mCur90.showPaneA();
}

void COption::setupSubAnim20() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimTransA);
    mLayout->SetAnimationEnable(mAnimTransA, true);
    mLayout->Animate(0);
}

void COption::setupSubAnim24() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimTransB);
    mLayout->SetAnimationEnable(mAnimTransB, true);
    mLayout->Animate(0);
}

void COption::refreshCursorPanes() {
    if (mSysWin.isOpened()) {
        nw4r::math::VEC3 pos;
        CSysWin::getPaneScreenPos(&pos, &mSysWin, mDialogChoice);
        mCurE4.setRootPaneTranslate(&pos);
    } else if (mIsEditing != 0) {
        char name[32];
        sprintf(name, "nul_btn%02d", mRowTop + 1);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
        nw4r::lyt::Pane* scale = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos;
        ScalePaneWorldPos(&pos, pane, scale, mLayout->GetRootPane());
        mCur90.setRootPaneTranslate(&pos);
    } else {
        char name[32];
        sprintf(name, "txt_head%02d", mRowTop + 1);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
        nw4r::lyt::Pane* scale = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos;
        ScalePaneWorldPos(&pos, pane, scale, mLayout->GetRootPane());
        mCur78.setRootPaneTranslate(&pos);
    }
}

int COption::isConfigDirty() {
    Class_80296898* current = Class_80296898::getInstance();
    if (gOptionConfigEdit.mConfigData[0xC] != current->mConfigData[0xC]) return 1;
    if (gOptionConfigEdit.mFrameCount != current->mFrameCount) return 1;
    if (gOptionConfigEdit.mConfigData[0x10] != current->mConfigData[0x10]) return 1;
    if (gOptionConfigEdit.mConfigData[0x11] != current->mConfigData[0x11]) return 1;
    if (gOptionConfigEdit.mConfigData[0x13] != current->mConfigData[0x13]) return 1;
    if (gOptionConfigEdit.mConfigData[0x12] != current->mConfigData[0x12]) return 1;
    if (gOptionConfigEdit.mConfigData[0x14] != current->mConfigData[0x14]) return 1;
    if (gOptionConfigEdit.mConfigData[0x15] != current->mConfigData[0x15]) return 1;
    if (gOptionConfigEdit.mSlotFlags[0] != current->mSlotFlags[0]) return 1;
    if (gOptionConfigEdit.mSlotFlags[1] != current->mSlotFlags[1]) return 1;
    if (gOptionConfigEdit.mSlotFlags[2] != current->mSlotFlags[2]) return 1;
    if (gOptionConfigEdit.mSlotFlags[3] != current->mSlotFlags[3]) return 1;
    if (gOptionConfigEdit.mSlotFlags[4] != current->mSlotFlags[4]) return 1;
    if (gOptionConfigEdit.mSlotFlags[5] != current->mSlotFlags[5]) return 1;
    if (gOptionConfigEdit.mSlotFlags[6] != current->mSlotFlags[6]) return 1;
    if (gOptionConfigEdit.mSlotFlags[7] != current->mSlotFlags[7]) return 1;
    if (gOptionConfigEdit.mConfigData[0x0] != current->mConfigData[0x0]) return 1;
    if (gOptionConfigEdit.mConfigData[0x1] != current->mConfigData[0x1]) return 1;
    if (gOptionConfigEdit.mConfigData[0x20] != current->mConfigData[0x20]) return 1;
    if (gOptionConfigEdit.mConfigData[0x22] != current->mConfigData[0x22]) return 1;
    return gOptionConfigEdit.mConfigData[0x21] != current->mConfigData[0x21];
}

bool COption::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000, "COption", 0);
        Class_8045F858 memHost(&mMemRegion);
        void* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(fileData, "arc");
        buildLayout(&mLayout, mArcAccessor, "mf85_opt00_opt00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTransA, mArcAccessor, "mf85_opt00_opt00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTransB, mArcAccessor, "mf85_opt00_opt00_info_in.brlan");
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane,
                            (const nw4r::ut::Font*)static_cast<IDeviceFontInfo*>(
                                CDeviceFont::getFontInfo(1, mLayout))->getFont());
        setupSubAnim20();
        mCur78 = CCur18(CUICfManager_getArcResourceAccessor());
        mCur78.initLayout();
        mCur90 = CCur19(mArcAccessor);
        mCur90.initLayout();
        mCurE4 = CCur18(CUICfManager_getArcResourceAccessor());
        mCurE4.initLayout();
        syncConfigAndRefresh();
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
