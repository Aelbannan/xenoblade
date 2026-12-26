#include "kyoshin/COption.hpp"
#include "kyoshin/CGameOption.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "monolib/device.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkSystemPack.hpp"
#include <stdio.h>
#include <string.h>
#include "kyoshin/CUICfManager.hpp"

// Rows of MNU_main with the texts of the 21 options: caption, heading and up to six choices.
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
CGameOption gOptionConfigEdit;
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
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true)->SetVisible(false);
}

void CCur19::showPaneA() {
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true)->SetVisible(false);
    SetActive();
}

void CCur19::showPaneB() {
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true)->SetVisible(true);
    SetActive();
}

void CCur19::checkDeactivate() {
    if (advanceAnimTransform(mpAnimTrans1, 1.0f)) {
        mActive = 0;
        DeactivateTail();
        mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true)->SetVisible(false);
    }
}

COption::COption(u8 kind)
    : mFileHandle(nullptr), mArcAccessor(nullptr), mLayout(nullptr),
      mAnimTransA(nullptr), mAnimTransB(nullptr), mIsLoaded(0), mState(OPTION_STATE_IDLE),
      mIsReady(false), mLiveFlag(1), mRowTop(0), mRow(0), mIsEditing(0),
      mSavedCellValue(0), mConfirmGate(0), mDialogChoice(0), mSecondConfirm(0),
      mDialogAccepted(0), mKind(kind), mScrollBar(0), mSysWin(0), mSyncState(0),
      field_0x100(0) {}

COption::~COption() {}

void COption::rebuildWidgets() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "menu/jp/Option.arc", this, 0, 0);
    mScrollBar = CScrollBar(1);
    mScrollBar.loadLayoutArc();
    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
    mSysWin.loadSystemArc();
    mIsReady = false;
}

void COption::tickState() {
    if (mIsLoaded == 0) return;
    switch (mState) {
    case OPTION_STATE_OPEN_A:
        stepOpenA();
        break;
    case OPTION_STATE_OPEN_B:
        stepOpenB();
        break;
    case OPTION_STATE_CLOSE_A:
        stepCloseA();
        break;
    case OPTION_STATE_CLOSE_B:
        stepCloseB();
        break;
    case OPTION_STATE_CONFIRM_DIRTY:
        stepConfirmDirty();
        break;
    case OPTION_STATE_SYNC_CONFIG:
        tickConfigSync();
        break;
    case OPTION_STATE_OPEN_CONFIG_DIALOG:
        stepOpenConfigDialog();
        break;
    case OPTION_STATE_APPLY_CONFIG:
        stepApplyConfig();
        break;
    }
    mLayout->Animate(0);
    mScrollBar.UpdateDispatch();
    mListCur.Update();
    mEditCur.Update();
    mSysWin.dispatchPhase();
    mDialogCur.Update();
}

void COption::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mIsLoaded != 0) {
        drawLayout(mLayout, drawInfo, 0, 1);
        mScrollBar.draw(drawInfo);
        if (!mSysWin.isOpened()) {
            if (mIsEditing == 0) {
                mListCur.DrawLayout(drawInfo);
            } else {
                mEditCur.DrawLayout(drawInfo);
            }
        }
        mSysWin.drawLayout(drawInfo);
        mDialogCur.DrawLayout(drawInfo);
    }
}

void COption::teardown() {
    closeFileHandle(&mFileHandle);
    mIsLoaded = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcAccessor);
    mArcAccessor = nullptr;
    mScrollBar.Teardown();
    mListCur.cleanup();
    mEditCur.cleanup();
    mSysWin.termLayout();
    mDialogCur.cleanup();
    mMemRegion.deleteRegion();
}

bool COption::isWindowReady() {
    if (!mScrollBar.isVisible()) return false;
    if (!mSysWin.isReady()) return false;
    return mIsReady;
}

int COption::getLiveFlag() { return mLiveFlag; }
int COption::getConfirmGate() { return mConfirmGate; }
int COption::getSecondConfirm() { return mSecondConfirm; }

void COption::cursorUp() {
    if ((mState == OPTION_STATE_ACTIVE || mState == OPTION_STATE_CONFIG_DIALOG) && mConfirmGate == 0) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isIdle()) {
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
            if (mSysWin.isIdle()) {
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
        mListCur.SetVisible(0);
        mEditCur.SetVisible(0);
        playUISound(6);
    }
}

void COption::handleLeft() {
    if ((mState == OPTION_STATE_ACTIVE || mState == OPTION_STATE_CONFIG_DIALOG) && mConfirmGate == 0) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isIdle()) {
                mState = mState == OPTION_STATE_ACTIVE ? OPTION_STATE_SYNC_CONFIG : OPTION_STATE_APPLY_CONFIG;
                mLiveFlag = 0;
                mSysWin.close();
                mListCur.SetVisible(1);
                mDialogCur.SetVisible(0);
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
            if (mSysWin.isIdle() && accept == 0) {
                mState = mState == OPTION_STATE_ACTIVE ? OPTION_STATE_SYNC_CONFIG : OPTION_STATE_APPLY_CONFIG;
                mLiveFlag = 0;
                mDialogChoice = 1;
                mSysWin.close();
                mListCur.SetVisible(1);
                mDialogCur.SetVisible(0);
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
                    mSysWin.setKindContent(title, nullptr);
                    mSysWin.setTwoTextValues(textA, textB);
                    mSysWin.applyKind(0);
                    mSysWin.open();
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
        mSysWin.setKindContent(title, nullptr);
        mSysWin.setTwoTextValues(textA, textB);
        mSysWin.applyKind(0);
        mSysWin.open();
        playUISound(3);
    }
}

int COption::getNavCode() {
    if (mSysWin.isOpened()) return 0;
    if (mIsEditing != 0) return 0x6D;
    return isConfigDirty() ? 0x6E : 0x6C;
}

void COption::stepOpenA() {
    if (advanceAnimTransform(mAnimTransA, 1.0f)) {
        mState = OPTION_STATE_OPEN_B;
        bindInfoAnim();
    }
}

void COption::stepOpenB() {
    if (advanceAnimTransform(mAnimTransB, 1.0f)) {
        mState = OPTION_STATE_ACTIVE;
        mLiveFlag = 1;
        mListCur.SetVisible(1);
        mEditCur.SetVisible(1);
        refreshCursorPanes();
    }
}

void COption::stepCloseA() {
    if (AnimRewindFrame(mAnimTransB, 1.0f)) {
        mState = OPTION_STATE_CLOSE_B;
        bindOpenAnim();
    }
}

void COption::stepCloseB() {
    if (AnimRewindFrame(mAnimTransA, 1.0f)) {
        mState = OPTION_STATE_IDLE;
        mLiveFlag = 1;
    }
}

void COption::stepConfirmDirty() {
    if (mSysWin.isIdle()) {
        mState = OPTION_STATE_ACTIVE;
        mLiveFlag = 1;
        mListCur.SetVisible(0);
        mDialogCur.SetVisible(1);
        refreshCursorPanes();
    }
}

void COption::tickConfigSync() {
    if (mSyncState == 0) {
        if (mDialogChoice == 0) {
            u8 voiceLanguage = CGameOption::getInstance()->mVoiceLanguage;
            updateConfig(&gOptionConfigEdit, true);
            if (voiceLanguage != CGameOption::getInstance()->mVoiceLanguage) {
                if (cf::CfGameManager::isManagerInitialized() && !(gmPauseFlags & PAUSE_FLAG_PAUSE_MODE)) {
                    for (cf::CfObject* obj = getFirstNpc(); obj != nullptr; obj = getNextNpc(obj)) {
                        static_cast<cf::CfObjectMove*>(obj)->reloadRes();
                    }
                    for (cf::CfObject* obj = getFirstEne(); obj != nullptr; obj = getNextEne(obj)) {
                        static_cast<cf::CfObjectMove*>(obj)->reloadRes();
                    }
                }
            }
            if (voiceLanguage != CGameOption::getInstance()->mVoiceLanguage) {
                gOptionVoiceLanguage = CGameOption::getInstance()->mVoiceLanguage;
            }
        }
        mSyncState = 1;
        field_0x100 = 0;
    } else if (mSyncState == 1) {
        if (CWorkSystemPack::arePacksLoaded()) {
            mSyncState = 2;
        }
    } else if (mSyncState == 2) {
        if (mSysWin.isIdle()) {
            mState = OPTION_STATE_ACTIVE;
            mLiveFlag = 1;
            if (mDialogAccepted == 0) {
                mConfirmGate = 1;
            }
        }
    }
}

void COption::stepOpenConfigDialog() {
    if (mSysWin.isIdle()) {
        mState = OPTION_STATE_CONFIG_DIALOG;
        mLiveFlag = 1;
        mListCur.SetVisible(0);
        mDialogCur.SetVisible(1);
        refreshCursorPanes();
    }
}

void COption::stepApplyConfig() {
    if (mSysWin.isIdle()) {
        mState = OPTION_STATE_ACTIVE;
        mLiveFlag = 1;
        if (mDialogChoice == 0) {
            gOptionConfigEdit.init();
            refreshRows();
        }
    }
}

void COption::syncConfigAndRefresh() {
    if (mArcAccessor != nullptr) {
        mIsReady = true;
        mIsLoaded = 1;
        memcpy(&gOptionConfigEdit, CGameOption::getInstance(), sizeof(CGameOption));
        refreshRows();
    }
}

void COption::refreshRows() {
    for (u8 i = 0; i < 7; i++) {
        u8 row = i + mRow;
        char name[32];
        sprintf(name, "pic_cat%02d", i + 1);
        nw4r::lyt::Pane* catPane = mLayout->GetRootPane()->FindPaneByName(name, true);
        u16 catMsg = sOptionCatMsg[row];
        if (catMsg != 0) {
            catPane->SetVisible(true);
            sprintf(name, "txt_cat%02d", i + 1);
            LayoutSetTextBoxFmtValue(mLayout, name, BdatTouchStringCell("MNU_main", "name", catMsg), nullptr);
        } else {
            catPane->SetVisible(false);
        }
        u16 headMsg = sOptionHeadMsg[row];
        sprintf(name, "txt_head%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, name, BdatTouchStringCell("MNU_main", "name", headMsg), nullptr);
        u16 btnMsg = sOptionBtnMsg[row][readConfigCell(row)];
        sprintf(name, "txt_btn%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, name, BdatTouchStringCell("MNU_main", "name", btnMsg), nullptr);
        bool bcln = sOptionBclnVisible[row];
        sprintf(name, "pic_bcln%02d", i + 1);
        mLayout->GetRootPane()->FindPaneByName(name, true)->SetVisible(bcln);
    }
    char* help = BdatTouchStringCell("MNU_main", "help", sOptionHeadMsg[mRowTop + mRow]);
    LayoutSetTextBoxFmtValue(mLayout, "txt_comment", help, nullptr);
}

u16 COption::readConfigCell(u8 row) {
    switch (row) {
    case OPTION_ROW_VOICE_LANGUAGE:
        return gOptionConfigEdit.mVoiceLanguage;
    case OPTION_ROW_BRIGHTNESS:
        switch (gOptionConfigEdit.mBrightness) {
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
    case OPTION_ROW_SHOW_KEY_ASSIGN:
        return gOptionConfigEdit.mShowKeyAssign;
    case OPTION_ROW_SHOW_ARTS_HELP:
        return gOptionConfigEdit.mShowArtsHelp;
    case OPTION_ROW_SHOW_ENEMY_ICON:
        return gOptionConfigEdit.mShowEnemyIcon;
    case OPTION_ROW_BUFF_HELP_ONCE:
        return gOptionConfigEdit.mBuffHelpOnce;
    case OPTION_ROW_SHOW_BATTLE_TELOP:
        return gOptionConfigEdit.mShowBattleTelop;
    case OPTION_ROW_SHOW_SYMBOL_MARK:
        return gOptionConfigEdit.mShowSymbolMark;
    case OPTION_ROW_CAMERA_DIR_Y:
        return gOptionConfigEdit.mCameraDirY;
    case OPTION_ROW_CAMERA_DIR_X:
        return gOptionConfigEdit.mCameraDirX;
    case OPTION_ROW_CAMERA_SPEED_Y:
        return gOptionConfigEdit.mCameraSpeedY;
    case OPTION_ROW_CAMERA_SPEED_X:
        return gOptionConfigEdit.mCameraSpeedX;
    case OPTION_ROW_CAMERA_ZOOM_SPEED:
        return gOptionConfigEdit.mCameraZoomSpeed;
    case OPTION_ROW_CAMERA_HEIGHT:
        return gOptionConfigEdit.mCameraHeight;
    case OPTION_ROW_CAMERA_SLOPE:
        return gOptionConfigEdit.mCameraSlope;
    case OPTION_ROW_CAMERA_TARGET:
        return gOptionConfigEdit.mCameraTarget;
    case OPTION_ROW_SHOW_MINI_MAP:
        return gOptionConfigEdit.mShowMiniMap;
    case OPTION_ROW_ROTATE_MINI_MAP:
        return gOptionConfigEdit.mRotateMiniMap;
    case OPTION_ROW_TALK_VOICE_WAIT:
        return gOptionConfigEdit.mTalkVoiceWait;
    case OPTION_ROW_SHOW_SUBTITLE:
        return gOptionConfigEdit.mShowSubtitle;
    case OPTION_ROW_INSTANT_TALK_TEXT:
        return gOptionConfigEdit.mInstantTalkText;
    }
    return 0;
}

u16 COption::readCurrentConfigCell() {
    return readConfigCell(mRowTop + mRow);
}

void COption::writeConfigCell(u8 value) {
    switch (mRowTop + mRow) {
    case OPTION_ROW_VOICE_LANGUAGE:
        gOptionConfigEdit.mVoiceLanguage = value;
        break;
    case OPTION_ROW_BRIGHTNESS:
        gOptionConfigEdit.mBrightness = value;
        break;
    case OPTION_ROW_SHOW_KEY_ASSIGN:
        gOptionConfigEdit.mShowKeyAssign = value;
        break;
    case OPTION_ROW_SHOW_ARTS_HELP:
        gOptionConfigEdit.mShowArtsHelp = value;
        break;
    case OPTION_ROW_SHOW_ENEMY_ICON:
        gOptionConfigEdit.mShowEnemyIcon = value;
        break;
    case OPTION_ROW_BUFF_HELP_ONCE:
        gOptionConfigEdit.mBuffHelpOnce = value;
        break;
    case OPTION_ROW_SHOW_BATTLE_TELOP:
        gOptionConfigEdit.mShowBattleTelop = value;
        break;
    case OPTION_ROW_SHOW_SYMBOL_MARK:
        gOptionConfigEdit.mShowSymbolMark = value;
        break;
    case OPTION_ROW_CAMERA_DIR_Y:
        gOptionConfigEdit.mCameraDirY = value;
        break;
    case OPTION_ROW_CAMERA_DIR_X:
        gOptionConfigEdit.mCameraDirX = value;
        break;
    case OPTION_ROW_CAMERA_SPEED_Y:
        gOptionConfigEdit.mCameraSpeedY = value;
        break;
    case OPTION_ROW_CAMERA_SPEED_X:
        gOptionConfigEdit.mCameraSpeedX = value;
        break;
    case OPTION_ROW_CAMERA_ZOOM_SPEED:
        gOptionConfigEdit.mCameraZoomSpeed = value;
        break;
    case OPTION_ROW_CAMERA_HEIGHT:
        gOptionConfigEdit.mCameraHeight = value;
        break;
    case OPTION_ROW_CAMERA_SLOPE:
        gOptionConfigEdit.mCameraSlope = value;
        break;
    case OPTION_ROW_CAMERA_TARGET:
        gOptionConfigEdit.mCameraTarget = value;
        break;
    case OPTION_ROW_SHOW_MINI_MAP:
        gOptionConfigEdit.mShowMiniMap = value;
        break;
    case OPTION_ROW_ROTATE_MINI_MAP:
        gOptionConfigEdit.mRotateMiniMap = value;
        break;
    case OPTION_ROW_TALK_VOICE_WAIT:
        gOptionConfigEdit.mTalkVoiceWait = value;
        break;
    case OPTION_ROW_SHOW_SUBTITLE:
        gOptionConfigEdit.mShowSubtitle = value;
        break;
    case OPTION_ROW_INSTANT_TALK_TEXT:
        gOptionConfigEdit.mInstantTalkText = value;
        break;
    }
}

int COption::getCellMax() { return sOptionCellMax[mRowTop + mRow]; }

void COption::configIncrement() {
    u8 max = getCellMax();
    switch (mRowTop + mRow) {
    case OPTION_ROW_VOICE_LANGUAGE:
        if (++gOptionConfigEdit.mVoiceLanguage >= max) {
            gOptionConfigEdit.mVoiceLanguage = 0;
        }
        break;
    case OPTION_ROW_BRIGHTNESS:
        if ((gOptionConfigEdit.mBrightness += 2) > max) {
            gOptionConfigEdit.mBrightness = 8;
        }
        break;
    case OPTION_ROW_SHOW_KEY_ASSIGN:
        if (++gOptionConfigEdit.mShowKeyAssign >= max) {
            gOptionConfigEdit.mShowKeyAssign = 0;
        }
        break;
    case OPTION_ROW_SHOW_ARTS_HELP:
        if (++gOptionConfigEdit.mShowArtsHelp >= max) {
            gOptionConfigEdit.mShowArtsHelp = 0;
        }
        break;
    case OPTION_ROW_SHOW_ENEMY_ICON:
        if (++gOptionConfigEdit.mShowEnemyIcon >= max) {
            gOptionConfigEdit.mShowEnemyIcon = 0;
        }
        break;
    case OPTION_ROW_BUFF_HELP_ONCE:
        if (++gOptionConfigEdit.mBuffHelpOnce >= max) {
            gOptionConfigEdit.mBuffHelpOnce = 0;
        }
        break;
    case OPTION_ROW_SHOW_BATTLE_TELOP:
        if (++gOptionConfigEdit.mShowBattleTelop >= max) {
            gOptionConfigEdit.mShowBattleTelop = 0;
        }
        break;
    case OPTION_ROW_SHOW_SYMBOL_MARK:
        if (++gOptionConfigEdit.mShowSymbolMark >= max) {
            gOptionConfigEdit.mShowSymbolMark = 0;
        }
        break;
    case OPTION_ROW_CAMERA_DIR_Y:
        if (++gOptionConfigEdit.mCameraDirY >= max) {
            gOptionConfigEdit.mCameraDirY = 0;
        }
        break;
    case OPTION_ROW_CAMERA_DIR_X:
        if (++gOptionConfigEdit.mCameraDirX >= max) {
            gOptionConfigEdit.mCameraDirX = 0;
        }
        break;
    case OPTION_ROW_CAMERA_SPEED_Y:
        if (gOptionConfigEdit.mCameraSpeedY == 0) {
            gOptionConfigEdit.mCameraSpeedY = max - 1;
        } else {
            gOptionConfigEdit.mCameraSpeedY--;
        }
        break;
    case OPTION_ROW_CAMERA_SPEED_X:
        if (gOptionConfigEdit.mCameraSpeedX == 0) {
            gOptionConfigEdit.mCameraSpeedX = max - 1;
        } else {
            gOptionConfigEdit.mCameraSpeedX--;
        }
        break;
    case OPTION_ROW_CAMERA_ZOOM_SPEED:
        if (gOptionConfigEdit.mCameraZoomSpeed == 0) {
            gOptionConfigEdit.mCameraZoomSpeed = max - 1;
        } else {
            gOptionConfigEdit.mCameraZoomSpeed--;
        }
        break;
    case OPTION_ROW_CAMERA_HEIGHT:
        if (gOptionConfigEdit.mCameraHeight == 0) {
            gOptionConfigEdit.mCameraHeight = max - 1;
        } else {
            gOptionConfigEdit.mCameraHeight--;
        }
        break;
    case OPTION_ROW_CAMERA_SLOPE:
        if (++gOptionConfigEdit.mCameraSlope >= max) {
            gOptionConfigEdit.mCameraSlope = 0;
        }
        break;
    case OPTION_ROW_CAMERA_TARGET:
        if (++gOptionConfigEdit.mCameraTarget >= max) {
            gOptionConfigEdit.mCameraTarget = 0;
        }
        break;
    case OPTION_ROW_SHOW_MINI_MAP:
        if (++gOptionConfigEdit.mShowMiniMap >= max) {
            gOptionConfigEdit.mShowMiniMap = 0;
        }
        break;
    case OPTION_ROW_ROTATE_MINI_MAP:
        if (++gOptionConfigEdit.mRotateMiniMap >= max) {
            gOptionConfigEdit.mRotateMiniMap = 0;
        }
        break;
    case OPTION_ROW_TALK_VOICE_WAIT:
        if (++gOptionConfigEdit.mTalkVoiceWait >= max) {
            gOptionConfigEdit.mTalkVoiceWait = 0;
        }
        break;
    case OPTION_ROW_SHOW_SUBTITLE:
        if (++gOptionConfigEdit.mShowSubtitle >= max) {
            gOptionConfigEdit.mShowSubtitle = 0;
        }
        break;
    case OPTION_ROW_INSTANT_TALK_TEXT:
        if (++gOptionConfigEdit.mInstantTalkText >= max) {
            gOptionConfigEdit.mInstantTalkText = 0;
        }
        break;
    }
    refreshRows();
    mEditCur.showPaneB();
}

void COption::configDecrement() {
    u8 max = getCellMax();
    switch (mRowTop + mRow) {
    case OPTION_ROW_VOICE_LANGUAGE:
        if (gOptionConfigEdit.mVoiceLanguage == 0) {
            gOptionConfigEdit.mVoiceLanguage = max - 1;
        } else {
            gOptionConfigEdit.mVoiceLanguage--;
        }
        break;
    case OPTION_ROW_BRIGHTNESS:
        if (gOptionConfigEdit.mBrightness == 8) {
            gOptionConfigEdit.mBrightness = max;
        } else {
            gOptionConfigEdit.mBrightness -= 2;
        }
        break;
    case OPTION_ROW_SHOW_KEY_ASSIGN:
        if (gOptionConfigEdit.mShowKeyAssign == 0) {
            gOptionConfigEdit.mShowKeyAssign = max - 1;
        } else {
            gOptionConfigEdit.mShowKeyAssign--;
        }
        break;
    case OPTION_ROW_SHOW_ARTS_HELP:
        if (gOptionConfigEdit.mShowArtsHelp == 0) {
            gOptionConfigEdit.mShowArtsHelp = max - 1;
        } else {
            gOptionConfigEdit.mShowArtsHelp--;
        }
        break;
    case OPTION_ROW_SHOW_ENEMY_ICON:
        if (gOptionConfigEdit.mShowEnemyIcon == 0) {
            gOptionConfigEdit.mShowEnemyIcon = max - 1;
        } else {
            gOptionConfigEdit.mShowEnemyIcon--;
        }
        break;
    case OPTION_ROW_BUFF_HELP_ONCE:
        if (gOptionConfigEdit.mBuffHelpOnce == 0) {
            gOptionConfigEdit.mBuffHelpOnce = max - 1;
        } else {
            gOptionConfigEdit.mBuffHelpOnce--;
        }
        break;
    case OPTION_ROW_SHOW_BATTLE_TELOP:
        if (gOptionConfigEdit.mShowBattleTelop == 0) {
            gOptionConfigEdit.mShowBattleTelop = max - 1;
        } else {
            gOptionConfigEdit.mShowBattleTelop--;
        }
        break;
    case OPTION_ROW_SHOW_SYMBOL_MARK:
        if (gOptionConfigEdit.mShowSymbolMark == 0) {
            gOptionConfigEdit.mShowSymbolMark = max - 1;
        } else {
            gOptionConfigEdit.mShowSymbolMark--;
        }
        break;
    case OPTION_ROW_CAMERA_DIR_Y:
        if (gOptionConfigEdit.mCameraDirY == 0) {
            gOptionConfigEdit.mCameraDirY = max - 1;
        } else {
            gOptionConfigEdit.mCameraDirY--;
        }
        break;
    case OPTION_ROW_CAMERA_DIR_X:
        if (gOptionConfigEdit.mCameraDirX == 0) {
            gOptionConfigEdit.mCameraDirX = max - 1;
        } else {
            gOptionConfigEdit.mCameraDirX--;
        }
        break;
    case OPTION_ROW_CAMERA_SPEED_Y:
        if (++gOptionConfigEdit.mCameraSpeedY >= max) {
            gOptionConfigEdit.mCameraSpeedY = 0;
        }
        break;
    case OPTION_ROW_CAMERA_SPEED_X:
        if (++gOptionConfigEdit.mCameraSpeedX >= max) {
            gOptionConfigEdit.mCameraSpeedX = 0;
        }
        break;
    case OPTION_ROW_CAMERA_ZOOM_SPEED:
        if (++gOptionConfigEdit.mCameraZoomSpeed >= max) {
            gOptionConfigEdit.mCameraZoomSpeed = 0;
        }
        break;
    case OPTION_ROW_CAMERA_HEIGHT:
        if (++gOptionConfigEdit.mCameraHeight >= max) {
            gOptionConfigEdit.mCameraHeight = 0;
        }
        break;
    case OPTION_ROW_CAMERA_SLOPE:
        if (gOptionConfigEdit.mCameraSlope == 0) {
            gOptionConfigEdit.mCameraSlope = max - 1;
        } else {
            gOptionConfigEdit.mCameraSlope--;
        }
        break;
    case OPTION_ROW_CAMERA_TARGET:
        if (gOptionConfigEdit.mCameraTarget == 0) {
            gOptionConfigEdit.mCameraTarget = max - 1;
        } else {
            gOptionConfigEdit.mCameraTarget--;
        }
        break;
    case OPTION_ROW_SHOW_MINI_MAP:
        if (gOptionConfigEdit.mShowMiniMap == 0) {
            gOptionConfigEdit.mShowMiniMap = max - 1;
        } else {
            gOptionConfigEdit.mShowMiniMap--;
        }
        break;
    case OPTION_ROW_ROTATE_MINI_MAP:
        if (gOptionConfigEdit.mRotateMiniMap == 0) {
            gOptionConfigEdit.mRotateMiniMap = max - 1;
        } else {
            gOptionConfigEdit.mRotateMiniMap--;
        }
        break;
    case OPTION_ROW_TALK_VOICE_WAIT:
        if (gOptionConfigEdit.mTalkVoiceWait == 0) {
            gOptionConfigEdit.mTalkVoiceWait = max - 1;
        } else {
            gOptionConfigEdit.mTalkVoiceWait--;
        }
        break;
    case OPTION_ROW_SHOW_SUBTITLE:
        if (gOptionConfigEdit.mShowSubtitle == 0) {
            gOptionConfigEdit.mShowSubtitle = max - 1;
        } else {
            gOptionConfigEdit.mShowSubtitle--;
        }
        break;
    case OPTION_ROW_INSTANT_TALK_TEXT:
        if (gOptionConfigEdit.mInstantTalkText == 0) {
            gOptionConfigEdit.mInstantTalkText = max - 1;
        } else {
            gOptionConfigEdit.mInstantTalkText--;
        }
        break;
    }
    refreshRows();
    mEditCur.showPaneA();
}

void COption::bindOpenAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimTransA);
    mLayout->SetAnimationEnable(mAnimTransA, true);
    mLayout->Animate(0);
}

void COption::bindInfoAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimTransB);
    mLayout->SetAnimationEnable(mAnimTransB, true);
    mLayout->Animate(0);
}

void COption::refreshCursorPanes() {
    if (mSysWin.isOpened()) {
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mDialogChoice);
        mDialogCur.setRootPaneTranslate(&pos);
    } else if (mIsEditing != 0) {
        char name[32];
        sprintf(name, "nul_btn%02d", mRowTop + 1);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
        nw4r::lyt::Pane* scale = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, scale, mLayout->GetRootPane());
        mEditCur.setRootPaneTranslate(&pos);
    } else {
        char name[32];
        sprintf(name, "txt_head%02d", mRowTop + 1);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
        nw4r::lyt::Pane* scale = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, scale, mLayout->GetRootPane());
        mListCur.setRootPaneTranslate(&pos);
    }
}

bool COption::isConfigDirty() {
    CGameOption* current = CGameOption::getInstance();
    if (gOptionConfigEdit.mVoiceLanguage != current->mVoiceLanguage) return true;
    if (gOptionConfigEdit.mBrightness != current->mBrightness) return true;
    if (gOptionConfigEdit.mShowKeyAssign != current->mShowKeyAssign) return true;
    if (gOptionConfigEdit.mShowArtsHelp != current->mShowArtsHelp) return true;
    if (gOptionConfigEdit.mShowEnemyIcon != current->mShowEnemyIcon) return true;
    if (gOptionConfigEdit.mBuffHelpOnce != current->mBuffHelpOnce) return true;
    if (gOptionConfigEdit.mShowBattleTelop != current->mShowBattleTelop) return true;
    if (gOptionConfigEdit.mShowSymbolMark != current->mShowSymbolMark) return true;
    if (gOptionConfigEdit.mCameraDirY != current->mCameraDirY) return true;
    if (gOptionConfigEdit.mCameraDirX != current->mCameraDirX) return true;
    if (gOptionConfigEdit.mCameraSpeedY != current->mCameraSpeedY) return true;
    if (gOptionConfigEdit.mCameraSpeedX != current->mCameraSpeedX) return true;
    if (gOptionConfigEdit.mCameraZoomSpeed != current->mCameraZoomSpeed) return true;
    if (gOptionConfigEdit.mCameraHeight != current->mCameraHeight) return true;
    if (gOptionConfigEdit.mCameraSlope != current->mCameraSlope) return true;
    if (gOptionConfigEdit.mCameraTarget != current->mCameraTarget) return true;
    if (gOptionConfigEdit.mShowMiniMap != current->mShowMiniMap) return true;
    if (gOptionConfigEdit.mRotateMiniMap != current->mRotateMiniMap) return true;
    if (gOptionConfigEdit.mTalkVoiceWait != current->mTalkVoiceWait) return true;
    if (gOptionConfigEdit.mShowSubtitle != current->mShowSubtitle) return true;
    return gOptionConfigEdit.mInstantTalkText != current->mInstantTalkText;
}

bool COption::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000, "COption", 0);
        CLayoutRegionScope memHost(&mMemRegion);
        u8* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(fileData, "arc");
        buildLayout(&mLayout, mArcAccessor, "mf85_opt00_opt00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTransA, mArcAccessor, "mf85_opt00_opt00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTransB, mArcAccessor, "mf85_opt00_opt00_info_in.brlan");
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane,
                            CDeviceFont::getFontInfo(1)->getFont());
        bindOpenAnim();
        mListCur = CCur18(CUICfManager::getArcResourceAccessor());
        mListCur.initLayout();
        mEditCur = CCur19(mArcAccessor);
        mEditCur.initLayout();
        mDialogCur = CCur18(CUICfManager::getArcResourceAccessor());
        mDialogCur.initLayout();
        syncConfigAndRefresh();
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
