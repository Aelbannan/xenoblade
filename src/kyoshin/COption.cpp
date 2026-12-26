#include "kyoshin/COption.hpp"
#include "kyoshin/CGameOption.hpp"
#include "kyoshin/MenuUtil.hpp"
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
static u16 sOptionChoiceMsg[21][6] = {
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
// Number of choices of each row (the row of the brightness holds its highest value).
static u8 sOptionChoiceCounts[21] = {
    2, 16, 2, 2, 2, 2, 2, 2, 2, 2, 5, 5, 5, 3, 2, 2, 2, 2, 2, 2, 2,
};
// Rows whose "pic_bcln" separator bar is shown.
static bool sOptionBclnVisible[21] = {
    0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0,
};

// Working copy of the game configuration that the option rows edit.
CGameOption gOptionConfigEdit;
// The voice language after its last change.
u8 gOptionVoiceLanguage;

CCur19::CCur19(nw4r::lyt::ArcResourceAccessor* accessor) : CBaseCur(accessor) {}

CCur19::~CCur19() {}

void CCur19::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs19.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs19_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs19_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true)->SetVisible(false);
}

void CCur19::showLeftArrow() {
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true)->SetVisible(true);
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true)->SetVisible(false);
    SetActive();
}

void CCur19::showRightArrow() {
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true)->SetVisible(true);
    SetActive();
}

void CCur19::checkDeactivate() {
    if (advanceAnimTransform(mpAnimOn, 1.0f)) {
        mActive = 0;
        DeactivateTail();
        mpLayout->GetRootPane()->FindPaneByName("pic_arw00_l01", true)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("pic_arw00_r01", true)->SetVisible(false);
    }
}

COption::COption(u8 kind)
    : mFileHandle(nullptr), mArcAccessor(nullptr), mLayout(nullptr),
      mAnimIn(nullptr), mAnimInfoIn(nullptr), mIsLoaded(false), mState(OPTION_STATE_CLOSED),
      mIsReady(false), mIsIdle(true), mCursorRow(0), mTopRow(0), mIsEditing(false),
      mSavedSetting(0), mIsFinished(false), mDialogChoice(0), mCloseMainMenu(false),
      mDialogCancelled(false), mKind(kind), mScrollBar(0), mSysWin(0), mSyncState(0),
      field_0x100(0) {}

COption::~COption() {}

void COption::load() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "menu/jp/Option.arc", this, 0, 0);
    mScrollBar = CScrollBar(1);
    mScrollBar.loadLayoutArc();
    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
    mSysWin.loadSystemArc();
    mIsReady = false;
}

void COption::update() {
    if (!mIsLoaded) return;
    switch (mState) {
    case OPTION_STATE_IN:
        stepIn();
        break;
    case OPTION_STATE_INFO_IN:
        stepInfoIn();
        break;
    case OPTION_STATE_INFO_OUT:
        stepInfoOut();
        break;
    case OPTION_STATE_OUT:
        stepOut();
        break;
    case OPTION_STATE_SAVE_DIALOG_IN:
        stepSaveDialogIn();
        break;
    case OPTION_STATE_SAVE_DIALOG_OUT:
        stepSaveDialogOut();
        break;
    case OPTION_STATE_RESET_DIALOG_IN:
        stepResetDialogIn();
        break;
    case OPTION_STATE_RESET_DIALOG_OUT:
        stepResetDialogOut();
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
    if (mIsLoaded) {
        drawLayout(mLayout, drawInfo, 0, 1);
        mScrollBar.draw(drawInfo);
        if (!mSysWin.isOpened()) {
            if (!mIsEditing) {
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
    mIsLoaded = false;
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

bool COption::isReady() {
    if (!mScrollBar.isReady()) return false;
    if (!mSysWin.isReady()) return false;
    return mIsReady;
}

bool COption::isIdle() { return mIsIdle; }
bool COption::isFinished() { return mIsFinished; }
bool COption::isMainMenuClosing() { return mCloseMainMenu; }

void COption::cursorUp() {
    if ((mState == OPTION_STATE_OPEN || mState == OPTION_STATE_RESET_DIALOG) && !mIsFinished) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isIdle()) {
                mDialogChoice--;
                if (mDialogChoice < 0) {
                    mDialogChoice = 1;
                }
                placeCursor();
                playUISound(1);
            }
        } else if (!mIsEditing) {
            mCursorRow--;
            if (mCursorRow < 0) {
                mCursorRow = 0;
                mTopRow--;
                if (mTopRow < 0) {
                    mCursorRow = 6;
                    mTopRow = 14;
                }
            }
            refreshRows();
            placeCursor();
            mScrollBar.PlaceThumb(mTopRow);
            playUISound(1);
        }
    }
}

void COption::cursorDown() {
    if ((mState == OPTION_STATE_OPEN || mState == OPTION_STATE_RESET_DIALOG) && !mIsFinished) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isIdle()) {
                mDialogChoice++;
                if (mDialogChoice >= 2) {
                    mDialogChoice = 0;
                }
                placeCursor();
                playUISound(1);
            }
        } else if (!mIsEditing) {
            mCursorRow++;
            if (mCursorRow >= 7) {
                mCursorRow = 6;
                mTopRow++;
                if (mTopRow > 14) {
                    mCursorRow = 0;
                    mTopRow = 0;
                }
            }
            refreshRows();
            placeCursor();
            mScrollBar.PlaceThumb(mTopRow);
            playUISound(1);
        }
    }
}

void COption::cursorLeft() {
    if ((mState == OPTION_STATE_OPEN || mState == OPTION_STATE_RESET_DIALOG) && !mIsFinished) {
        if (!mSysWin.isOpened()) {
            if (mIsEditing) {
                previousChoice();
            } else {
                mTopRow -= 7;
                if (mTopRow < 0) {
                    mCursorRow = mTopRow + 6;
                    mTopRow = 0;
                    if (mCursorRow < 0) {
                        mCursorRow = 0;
                    }
                }
                refreshRows();
                placeCursor();
                mScrollBar.PlaceThumb(mTopRow);
            }
            playUISound(1);
        }
    }
}

void COption::cursorRight() {
    if ((mState == OPTION_STATE_OPEN || mState == OPTION_STATE_RESET_DIALOG) && !mIsFinished) {
        if (!mSysWin.isOpened()) {
            if (mIsEditing) {
                nextChoice();
            } else {
                mTopRow += 7;
                if (mTopRow > 14) {
                    mCursorRow = mTopRow - 14;
                    mTopRow = 14;
                    if (mCursorRow >= 7) {
                        mCursorRow = 6;
                    }
                }
                refreshRows();
                placeCursor();
                mScrollBar.PlaceThumb(mTopRow);
            }
            playUISound(1);
        }
    }
}

void COption::open() {
    if (mState == OPTION_STATE_CLOSED) {
        mState = OPTION_STATE_IN;
        mIsIdle = false;
        mScrollBar.UpdateThumb(7, 21);
        nw4r::math::VEC3 pos(176.0f, 150.0f, 0.0f);
        mScrollBar.setRootPaneTranslate(&pos);
        mScrollBar.PlaceThumb(mTopRow);
        mScrollBar.requestScrollIn();
    }
}

void COption::close() {
    if (mState == OPTION_STATE_OPEN) {
        mState = OPTION_STATE_INFO_OUT;
        mIsIdle = false;
        mScrollBar.requestScrollOut();
        mListCur.SetVisible(0);
        mEditCur.SetVisible(0);
        playUISound(6);
    }
}

// Answers the open dialog, or begins and ends the changing of a setting.
void COption::confirm() {
    if ((mState == OPTION_STATE_OPEN || mState == OPTION_STATE_RESET_DIALOG) && !mIsFinished) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isIdle()) {
                mState = mState == OPTION_STATE_OPEN ? OPTION_STATE_SAVE_DIALOG_OUT : OPTION_STATE_RESET_DIALOG_OUT;
                mIsIdle = false;
                mSysWin.close();
                mListCur.SetVisible(1);
                mDialogCur.SetVisible(0);
                mDialogCancelled = false;
                if (mDialogChoice == 0) {
                    playUISound(3);
                } else {
                    playUISound(6);
                }
                mSyncState = 0;
            }
        } else {
            if (mIsEditing) {
                mIsEditing = false;
                placeCursor();
            } else {
                mIsEditing = true;
                placeCursor();
                mSavedSetting = getCurrentSetting();
            }
            playUISound(3);
        }
    }
}

// Leaves the changing of a setting, or the options. Asks first when settings have changed.
void COption::cancel(int closeMainMenu) {
    if ((mState == OPTION_STATE_OPEN || mState == OPTION_STATE_RESET_DIALOG) && !mIsFinished) {
        if (mSysWin.isOpened()) {
            if (mSysWin.isIdle() && closeMainMenu == 0) {
                mState = mState == OPTION_STATE_OPEN ? OPTION_STATE_SAVE_DIALOG_OUT : OPTION_STATE_RESET_DIALOG_OUT;
                mIsIdle = false;
                mDialogChoice = 1;
                mSysWin.close();
                mListCur.SetVisible(1);
                mDialogCur.SetVisible(0);
                mDialogCancelled = true;
                mSyncState = 0;
                playUISound(6);
            }
        } else {
            if (mIsEditing) {
                if (closeMainMenu != 0) return;
                mIsEditing = false;
                placeCursor();
            } else {
                if (isConfigChanged()) {
                    mState = OPTION_STATE_SAVE_DIALOG_IN;
                    mIsIdle = false;
                    mDialogChoice = 0;
                    char* title = BdatGetStrByTableKey("MNU_main", "name", mKind != 0 ? 112 : 103);
                    char* textA = BdatGetStrByTableKey("MNU_main", "name", 113);
                    char* textB = BdatGetStrByTableKey("MNU_main", "name", 114);
                    mSysWin.setKindContent(title, nullptr);
                    mSysWin.setTwoTextValues(textA, textB);
                    mSysWin.applyKind(0);
                    mSysWin.open();
                } else {
                    mIsFinished = true;
                }
                if (closeMainMenu != 0) {
                    mCloseMainMenu = true;
                }
            }
            playUISound(6);
        }
    }
}

// Asks whether all settings go back to their first values.
void COption::openResetDialog() {
    if (!mSysWin.isOpened() && !mIsEditing) {
        mState = OPTION_STATE_RESET_DIALOG_IN;
        mIsIdle = false;
        mDialogChoice = 0;
        char* title = BdatGetStrByTableKey("MNU_main", "name", 109);
        char* textA = BdatGetStrByTableKey("MNU_main", "name", 110);
        char* textB = BdatGetStrByTableKey("MNU_main", "name", 111);
        mSysWin.setKindContent(title, nullptr);
        mSysWin.setTwoTextValues(textA, textB);
        mSysWin.applyKind(0);
        mSysWin.open();
        playUISound(3);
    }
}

// Row of the help line for what can be done now.
int COption::getHelpRow() {
    if (mSysWin.isOpened()) return 0;
    if (mIsEditing) return 0x6D;
    return isConfigChanged() ? 0x6E : 0x6C;
}

void COption::stepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f)) {
        mState = OPTION_STATE_INFO_IN;
        bindInfoAnim();
    }
}

void COption::stepInfoIn() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f)) {
        mState = OPTION_STATE_OPEN;
        mIsIdle = true;
        mListCur.SetVisible(1);
        mEditCur.SetVisible(1);
        placeCursor();
    }
}

void COption::stepInfoOut() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f)) {
        mState = OPTION_STATE_OUT;
        bindInAnim();
    }
}

void COption::stepOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f)) {
        mState = OPTION_STATE_CLOSED;
        mIsIdle = true;
    }
}

void COption::stepSaveDialogIn() {
    if (mSysWin.isIdle()) {
        mState = OPTION_STATE_OPEN;
        mIsIdle = true;
        mListCur.SetVisible(0);
        mDialogCur.SetVisible(1);
        placeCursor();
    }
}

// After the question whether to save: takes the settings over. With another voice language the people and enemies load
// their files again.
void COption::stepSaveDialogOut() {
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
            mState = OPTION_STATE_OPEN;
            mIsIdle = true;
            if (!mDialogCancelled) {
                mIsFinished = true;
            }
        }
    }
}

void COption::stepResetDialogIn() {
    if (mSysWin.isIdle()) {
        mState = OPTION_STATE_RESET_DIALOG;
        mIsIdle = true;
        mListCur.SetVisible(0);
        mDialogCur.SetVisible(1);
        placeCursor();
    }
}

void COption::stepResetDialogOut() {
    if (mSysWin.isIdle()) {
        mState = OPTION_STATE_OPEN;
        mIsIdle = true;
        if (mDialogChoice == 0) {
            gOptionConfigEdit.init();
            refreshRows();
        }
    }
}

void COption::loadConfig() {
    if (mArcAccessor != nullptr) {
        mIsReady = true;
        mIsLoaded = true;
        memcpy(&gOptionConfigEdit, CGameOption::getInstance(), sizeof(CGameOption));
        refreshRows();
    }
}

void COption::refreshRows() {
    for (u8 i = 0; i < 7; i++) {
        u8 row = i + mTopRow;
        char name[32];
        sprintf(name, "pic_cat%02d", i + 1);
        nw4r::lyt::Pane* catPane = mLayout->GetRootPane()->FindPaneByName(name, true);
        u16 catMsg = sOptionCatMsg[row];
        if (catMsg != 0) {
            catPane->SetVisible(true);
            sprintf(name, "txt_cat%02d", i + 1);
            LayoutSetTextBoxFmtValue(mLayout, name, BdatGetStrByTableKey("MNU_main", "name", catMsg), nullptr);
        } else {
            catPane->SetVisible(false);
        }
        u16 headMsg = sOptionHeadMsg[row];
        sprintf(name, "txt_head%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, name, BdatGetStrByTableKey("MNU_main", "name", headMsg), nullptr);
        u16 choiceMsg = sOptionChoiceMsg[row][getSetting(row)];
        sprintf(name, "txt_btn%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, name, BdatGetStrByTableKey("MNU_main", "name", choiceMsg), nullptr);
        bool bcln = sOptionBclnVisible[row];
        sprintf(name, "pic_bcln%02d", i + 1);
        mLayout->GetRootPane()->FindPaneByName(name, true)->SetVisible(bcln);
    }
    char* help = BdatGetStrByTableKey("MNU_main", "help", sOptionHeadMsg[mCursorRow + mTopRow]);
    LayoutSetTextBoxFmtValue(mLayout, "txt_comment", help, nullptr);
}

u16 COption::getSetting(u8 row) {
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

u16 COption::getCurrentSetting() {
    return getSetting(mCursorRow + mTopRow);
}

void COption::setCurrentSetting(u8 value) {
    switch (mCursorRow + mTopRow) {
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

int COption::getChoiceCount() { return sOptionChoiceCounts[mCursorRow + mTopRow]; }

void COption::nextChoice() {
    u8 max = getChoiceCount();
    switch (mCursorRow + mTopRow) {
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
    mEditCur.showRightArrow();
}

void COption::previousChoice() {
    u8 max = getChoiceCount();
    switch (mCursorRow + mTopRow) {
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
    mEditCur.showLeftArrow();
}

void COption::bindInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimIn);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);
}

void COption::bindInfoAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimInfoIn);
    mLayout->SetAnimationEnable(mAnimInfoIn, true);
    mLayout->Animate(0);
}

void COption::placeCursor() {
    if (mSysWin.isOpened()) {
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSysWin, mDialogChoice);
        mDialogCur.setRootPaneTranslate(&pos);
    } else if (mIsEditing) {
        char name[32];
        sprintf(name, "nul_btn%02d", mCursorRow + 1);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
        nw4r::lyt::Pane* scale = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, scale, mLayout->GetRootPane());
        mEditCur.setRootPaneTranslate(&pos);
    } else {
        char name[32];
        sprintf(name, "txt_head%02d", mCursorRow + 1);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(name, true);
        nw4r::lyt::Pane* scale = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, scale, mLayout->GetRootPane());
        mListCur.setRootPaneTranslate(&pos);
    }
}

bool COption::isConfigChanged() {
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
        bindLayoutAnimTransform(mLayout, &mAnimIn, mArcAccessor, "mf85_opt00_opt00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcAccessor, "mf85_opt00_opt00_info_in.brlan");
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane,
                            CDeviceFont::getFontInfo(1)->getFont());
        bindInAnim();
        mListCur = CCur18(CUICfManager::getArcResourceAccessor());
        mListCur.initLayout();
        mEditCur = CCur19(mArcAccessor);
        mEditCur.initLayout();
        mDialogCur = CCur18(CUICfManager::getArcResourceAccessor());
        mDialogCur.initLayout();
        loadConfig();
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
