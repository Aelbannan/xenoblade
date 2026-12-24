
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuFade.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/core/CPadManager.hpp"  // CPad (getCurrentPad result)
#include "kyoshin/cf/CfPadData.hpp"  // cf::CfPadData layout (getCfPadData result)
#include "kyoshin/cf/CItem.hpp"  // canonical CItemImpl instances accessor
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CCol6System.hpp"
#include "kyoshin/CCol6Invite.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/device/CDeviceFile.hpp"

#include <string.h>
#include "monolib/scn/code_804BC9EC.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/CUIWindowManager.hpp"

CCol6CheckBat* CCol6CheckBat::sInstance;
CCol6Hint* CCol6Hint::sInstance;
CCol6System* CCol6System::sInstance;
char* sCol6ArcPath = "menu/jp/Col6Sys.arc";
int sCol6DueBattle = -1; // battle that CCol6CheckBat announces

void Col6_ClearInstances() {
    CCol6CheckBat::sInstance = NULL;
    CCol6Hint::sInstance = NULL;
    CCol6System::sInstance = NULL;
    sCol6DueBattle = -1;
}

CCol6CheckBat::~CCol6CheckBat() {}

void CCol6CheckBat::Init() {}

void CCol6CheckBat::Term() {
    sInstance = NULL;
}

// Announces the next battle for the colony: two messages, then its quest window.
void CCol6CheckBat::Move() {
    if (isMenuEnabled() == 0) {
        return;
    }

    if (sCol6DueBattle >= 0) {
        CUICfManager::setKeepRequestOrder(1);
        char* msg = BdatTouchStringCell("MNU_col6", "name", 0x7f);
        CUIWindowManager::createSystemWindow(msg, 0, 0);
        msg = BdatTouchStringCell("MNU_col6", "name", 0x80);
        CUIWindowManager::createSystemWindow(msg, 0, 0);

        CUIWindowManager::createQuestWin(sCol6DueBattle + 0x100, 0, 0);
        sCol6DueBattle = -1;
        CUICfManager::setKeepRequestOrder(0);
        mRemoveRequest = 1;
    } else {
        mRemoveRequest = 1;
    }
}

CCol6CheckBat* CCol6CheckBat::Create(CProcess* parent) {
    if (sInstance != NULL) {
        return NULL;
    }

    CCol6CheckBat* obj = new (CWorkThreadSystem::getWorkMem()) CCol6CheckBat();
    sInstance = obj;
    obj->Regist(parent, false);
    return sInstance;
}

CCol6CheckBat::CCol6CheckBat() {
    mFlag70 = 0;
}

int Col6_IsBattleDue() {
    u8 need[5] = {15, 35, 55, 75, 95};

    u8 points = CtrlRemote_TouchBitByArg(COL6_POINTS);

    for (u32 i = 0; i < 5; i++) {
        u8 idx = i;
        if (points >= need[idx] && CtrlRemote_TouchBitByArg(COL6_BATTLE + idx) == 0) {
            return 1;
        }
    }
    return 0;
}

// The points a battle costs come back when it is won (CQuestWindow).
void Col6_ReserveBattle() {
    u8 need[5] = {15, 35, 55, 75, 95};
    s8 cost[5] = {-3, -6, -9, -12, -15};

    s16 points = CtrlRemote_TouchBitByArg(COL6_POINTS);
    for (s32 i = 0; i < 5; i++) {
        if (points >= need[i] && CtrlRemote_TouchBitByArg(COL6_BATTLE + i) == 0) {
            sCol6DueBattle = i;
            CtrlRemote_SetSharedBit(COL6_BATTLE + i, 1);
            points += cost[i];
            CtrlRemote_SetSharedBit(COL6_POINTS, points);
        }
    }
}

CCol6Hint::CCol6Hint(CScn* scene)
    : mScene(scene), mFileHandle(0), mAnimIn(0), mAnimInfoIn(0), mIsLoaded(0), mState(STATE_START),
      mHintCount(0), mCursorRow(0), mTopRow(0), mCursor(0), mScrollBar(0) {
    memset(mHintIds, 0, sizeof(mHintIds));
}

CCol6Hint::~CCol6Hint() {}

void CCol6Hint::Init() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), sCol6ArcPath, this, 0, 0);

    mScrollBar = CScrollBar(3);
    mScrollBar.loadLayoutArc();
}

void CCol6Hint::Term() {
    closeFileHandle(&mFileHandle);
    mScene->removeRenderCB(this);

    mIsLoaded = 0;
    mScrollBar.Teardown();
    mCursor.cleanup();

    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }

    releaseArcResourceAccessor(mArcAccessor);
    mMemRegion.deleteRegion();
    sInstance = NULL;
}

void CCol6Hint::Move() {
    if (isMenuEnabled() == 0 || mIsLoaded == 0 || mScrollBar.isVisible() == 0) {
        return;
    }

    switch (mState) {
    case STATE_START:
        mState = STATE_OPENING;
        playUISound(0x6d);
        break;

    case STATE_OPENING:
        if (advanceAnimTransform(mAnimIn, 1.0f) == 0) break;
        mLayout->SetAnimationEnable(mAnimIn, 0);
        mLayout->SetAnimationEnable(mAnimInfoIn, 1);
        mState = STATE_LIST_OPENING;
        {
            nw4r::math::VEC3 pos(-118.0f, 108.0f, 0.0f);
            mScrollBar.InitRootPane(&pos);
        }
        mScrollBar.UpdateThumb(ROWS_PER_PAGE, (u16)mHintCount);
        mScrollBar.requestScrollIn();
        mScrollBar.requestScrollIn();
        break;

    case STATE_LIST_OPENING:
        if (advanceAnimTransform(mAnimInfoIn, 1.0f) == 0) break;
        if (mScrollBar.isActive() == 0) break;
        mState = STATE_LIST;
        mCursor.SetVisible(1);
        updateCursor();
        break;

    case STATE_LIST:
        input();
        break;

    case STATE_LIST_CLOSING:
        if (AnimRewindFrame(mAnimInfoIn, 1.0f) == 0) break;
        if (mScrollBar.isActive() == 0) break;
        mLayout->SetAnimationEnable(mAnimInfoIn, 0);
        mLayout->SetAnimationEnable(mAnimIn, 1);
        mState = STATE_CLOSING;
        break;

    case STATE_CLOSING:
        // Hands over the picked hint.
        if (AnimRewindFrame(mAnimIn, 1.0f) == 0) break;
        {
            u32 hint = mHintIds[mCursorRow + mTopRow];
            if (hint != 0) {
                mSelectNum = BdatGetU8ByTableKey("CL6_hintlist", "U_ID", hint);
            } else {
                mSelectNum = 0xff;
            }
        }
        mRemoveRequest = 1;
        break;

    default:
        break;
    }

    mLayout->Animate(0);
    mCursor.Update();
    mScrollBar.UpdateDispatch();
}

bool CCol6Hint::OnFileEvent(CEventFile* event) {
    if (mFileHandle == event->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x20000, "CCol6Hint", 0);
        CLayoutRegionScope host(&mMemRegion);

        void* data = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);

        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(data, "arc");
        setupLayout();
        mIsLoaded = 1;
        mScene->addRenderCB(this, 0xd, 0);

        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

void CCol6Hint::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000) != 0) {
        return;
    }
    if (isMenuEnabled() == 0 || mIsLoaded == 0 || mScrollBar.isVisible() == 0) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);

    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
    mScrollBar.draw(&drawInfo);
    mCursor.DrawLayout(&drawInfo);
}

CCol6Hint* CCol6Hint::Create(CProcess* parent, CScn* scene) {
    if (sInstance != NULL) {
        return NULL;
    }

    CCol6Hint* obj = new (CWorkThreadSystem::getWorkMem()) CCol6Hint(scene);
    sInstance = obj;
    obj->Regist(parent, false);
    return sInstance;
}

void CCol6Hint::setupLayout() {
    buildLayout(&mLayout, mArcAccessor, "mf35_rv00.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimIn, mArcAccessor, "mf35_rv00_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcAccessor, "mf35_rv00_info_in.brlan");
    ApplyFontToTxtPanes(mLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());

    mLayout->SetAnimationEnable(mAnimInfoIn, 0);
    mLayout->SetAnimationEnable(mAnimIn, 1);
    mLayout->Animate(0);

    mCursor = CCur18(CUICfManager_getArcResourceAccessor());
    mCursor.initLayout();

    LayoutSetTextBoxFmtValue(mLayout, "txt_title", BdatTouchStringCell("MNU_col6", "name", 0x1c), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_help", BdatTouchStringCell("MNU_col6", "name", 0xb), 0);
    mLayout->GetRootPane()->FindPaneByName("nul_inf01", true)->SetVisible(false);

    Bdat_GetTable_AA34();
    BdatHeader* hintList = getFP("CL6_hintlist");
    Bdat_GetMaxRow_B1EC(hintList);

    // Rows of CL6_hintlist for the points, the people, the four categories and the
    // total level. The hint of the highest value reached is shown.
    u8 last[7] = {9, 15, 21, 27, 33, 39, 45};
    u8 first[7] = {1, 10, 16, 22, 28, 34, 40};

    mHintCount = 0;
    for (u32 i = 0; i < 7; i++) {
        u32 value = COL6_POINTS + (u8)i;
        u8 lowest;
        u8 row = last[(u8)i];
        lowest = first[(u8)i];
        while (row >= lowest) {
            u8 need = BdatGetU8Direct(hintList, "flag", row);
            if (need <= CtrlRemote_TouchBitByArg(value)) {
                mHintIds[mHintCount++] = row;
                break;
            }
            row--;
        }
    }

    // One hint for every battle that is due.
    for (u32 i = 0; i < 5; i++) {
        if (CtrlRemote_TouchBitByArg(COL6_BATTLE + (u8)i) == 1) {
            mHintIds[mHintCount++] = (u8)i + 0x2e;
        }
    }
    mHintCount++;

    updateList();
}

// Writes the rows that are on the page. The entry after the last hint closes the list.
void CCol6Hint::updateList() {
    for (s32 i = 0; i < ROWS_PER_PAGE + 1; i++) {
        char paneName[0x20];
        sprintf(paneName, "txt_%02d", i + 1);
        char* str = 0;
        s32 idx = i + mTopRow;
        s32 hint = mHintIds[idx];
        if (hint == 0) {
            if (mHintIds[idx - 1] != 0) {
                str = BdatTouchStringCell("MNU_col6", "name", 5);
            }
        } else {
            str = BdatTouchStringCell("CL6_hintlist", "title", hint);
        }
        LayoutSetTextBoxFmtValue(mLayout, paneName, str, 0);
    }
}

void CCol6Hint::updateCursor() {
    char paneName[0x20];
    sprintf(paneName, "txt_%02d", mCursorRow + 1);
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
    nw4r::lyt::Pane* scale = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, scale, mLayout->GetRootPane());
    mCursor.setRootPaneTranslate(&pos);
}

// Puts the cursor on the last entry, with a full page above it if there are enough.
void CCol6Hint::selectLast() {
    if (mHintCount >= ROWS_PER_PAGE) {
        mCursorRow = ROWS_PER_PAGE - 1;
        mTopRow = mHintCount - ROWS_PER_PAGE;
    } else {
        mCursorRow = mHintCount - 1;
        mTopRow = 0;
    }
}

void CCol6Hint::input() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int decide, cancel, up, left, right, down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        decide = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0;
        cancel = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
    } else {
        decide = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0;
        cancel = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
    }

    if (decide) {
        mState = STATE_LIST_CLOSING;
        mCursor.SetVisible(0);
        mScrollBar.requestScrollOut();
        playUISound(3);
    } else if (cancel) {
        mState = STATE_LIST_CLOSING;
        mCursor.SetVisible(0);
        mScrollBar.requestScrollOut();
        selectLast();
        playUISound(6);
    } else if (up) {
        mCursorRow--;
        if (mCursorRow < 0) {
            mCursorRow = 0;
            mTopRow--;
            if (mTopRow < 0) {
                selectLast();
            }
        }
        updateList();
        updateCursor();
        mScrollBar.PlaceThumb(mTopRow);
        playUISound(1);
    } else if (down) {
        if (mHintCount >= ROWS_PER_PAGE) {
            mCursorRow++;
            if (mCursorRow >= ROWS_PER_PAGE) {
                mCursorRow = ROWS_PER_PAGE - 1;
                mTopRow++;
                if (mTopRow >= mHintCount - 4) {
                    mCursorRow = 0;
                    mTopRow = 0;
                }
            }
        } else {
            mCursorRow++;
            if (mCursorRow >= mHintCount) {
                mCursorRow = 0;
            }
        }
        updateList();
        updateCursor();
        mScrollBar.PlaceThumb(mTopRow);
        playUISound(1);
    } else if (left) {
        // One page back. The first page moves the cursor.
        if (mHintCount >= ROWS_PER_PAGE) {
            mTopRow -= ROWS_PER_PAGE;
            if (mTopRow < 0) {
                mCursorRow = mTopRow + 4;
                mTopRow = 0;
                if (mCursorRow < 0) {
                    mCursorRow = 0;
                }
            }
        } else {
            mCursorRow = 0;
            mTopRow = 0;
        }
        updateList();
        updateCursor();
        mScrollBar.PlaceThumb(mTopRow);
        playUISound(1);
    } else if (right) {
        // One page on. The last page moves the cursor.
        if (mHintCount >= ROWS_PER_PAGE) {
            mTopRow += ROWS_PER_PAGE;
            if (mTopRow > mHintCount - ROWS_PER_PAGE) {
                mCursorRow = mTopRow - (mHintCount - ROWS_PER_PAGE);
                mTopRow = mHintCount - ROWS_PER_PAGE;
                if (mCursorRow >= ROWS_PER_PAGE) {
                    mCursorRow = ROWS_PER_PAGE - 1;
                }
            }
        } else {
            mCursorRow = mHintCount - 1;
            mTopRow = 0;
            if (mCursorRow < 0) {
                mCursorRow = 0;
            }
        }
        updateList();
        updateCursor();
        mScrollBar.PlaceThumb(mTopRow);
        playUISound(1);
    }
}

// Puts the cursor on the current choice: in the confirm window while it is open,
// otherwise in the menu or the list of categories.
void CCol6System::placeCursor() {
    if (mConfirmWin.isOpened() != 0) {
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mConfirmWin, mConfirmRow);
        mConfirmCursor.setRootPaneTranslate(&pos);
    } else {
        char paneName[0x20];
        if (mState >= STATE_CATEGORY_OPENING) {
            sprintf(paneName, "nul_sel%02d", mCursorRow + 1);
        } else {
            sprintf(paneName, "txt_%02d", mCursorRow + 1);
        }
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
        nw4r::lyt::Pane* scale = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, scale, mLayout->GetRootPane());
        mCursor.setRootPaneTranslate(&pos);
    }
}

void CCol6System::showCursor(CCur18& cursor) {
    cursor.SetVisible(1);
    placeCursor();
}

inline void CCol6System::openMessage(char* text) {
    mMessageWin.setKindContent(text, 0);
    mMessageWin.openPhase1();
    cf::CfSoundMan::playActorSound(1, 0x134, 0, 0, 1.0f);
}

inline void CCol6System::closeMessageOnButton() {
    if (mMessageWin.isActive() != 0) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        u32 decide;
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            decide = (pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0;
        } else {
            decide = (pad->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0;
        }
        if (decide != 0) mMessageWin.advancePhase3();
    }
}

inline void CCol6System::fadeOut() {
    mState = STATE_FADE_OUT;
    CUICfManager::queueFadeMenu(0, 0, -1.0f, -1.0f, -1.0f);
}

inline void CCol6System::playMoveStart(CCol6CameraMove& move) {
    cf::CfGameManager::startCameraEvent(9, 0, 0, 0, 0);
    cf::CfGameManager::pushCameraEntry(0, &move.mStart.mPos, &move.mStart.mRot, 0.0f, 0);
    cf::CfGameManager::stepCameraEvent();
}

inline void CCol6System::playMoveEnd(CCol6CameraMove& move) {
    cf::CfGameManager::startCameraEvent(9, 0, (s32)move.mFrames, move.mKey, 0);
    cf::CfGameManager::pushCameraEntry(move.mFrames, &move.mEnd.mPos, &move.mEnd.mRot, 0.0f, move.mKey);
    cf::CfGameManager::stepCameraEvent();
}

// Tells which level the whole colony has reached.
void CCol6System::showLevelMessage() {
    if (cf::CfGameManager::isCameraEventActive() != 0) return;
    mState = STATE_LEVEL_MESSAGE;
    u8 level = CtrlRemote_TouchBitByArg(COL6_TOTAL_LEVEL);
    char* line1 = BdatTouchStringCell("MNU_col6", "name", level + 0x67);
    char* line2 = BdatTouchStringCell("MNU_col6", "name", level + 0x6c);
    ml::FixStr<128> text;
    text.format("%s<n>%s", line1, line2);
    openMessage(text.mString);
}

// The rebuilding is over once the reward window has closed. Reserves the next battle if
// the new points reach it.
void CCol6System::finishRewards() {
    if (GetItemMulti_IsActiveFlag() != 0) return;
    if (Col6_IsBattleDue() != 0) {
        Col6_ReserveBattle();
        fadeOut();
    } else {
        fadeOut();
    }
}

inline CCol6CameraPoint::CCol6CameraPoint() {
    mPos = ml::CVec3(0.0f, 0.0f, 0.0f);
    mRot = ml::CVec3(0.0f, 0.0f, 0.0f);
}

inline CCol6CameraMove::CCol6CameraMove() {
    mFrames = 0.0f;
    mKey = 0;
}

CCol6System::CCol6System(CScn* scene)
    : mScn(scene), mFileHandle(0), mAnimIn(0), mAnimInfoIn(0), mAnimNext(0), mAnimOut(0), mIsLoaded(0),
      mIsScene(0), mSoundId(0), mState(STATE_START), mCursorRow(0), mConfirmRow(0), mCursor(0),
      mConfirmCursor(0), mConfirmWin(0), mMessageWin(0) {}

CCol6System::~CCol6System() {}

void CCol6System::Init() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), sCol6ArcPath, this, 0, 0);

    mConfirmWin = CSysWin(CSysWin::SYS_WIN_KIND_PANE_30_SINGLE);
    mConfirmWin.loadSystemArc();
    mMessageWin = CSysWin(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);
    mMessageWin.loadSystemArc();
}

void CCol6System::Term() {
    CDeviceVI::waitForDrawDone();
    closeFileHandle(&mFileHandle);
    mScn->removeRenderCB(this);

    mIsLoaded = 0;
    mCursor.cleanup();
    mConfirmCursor.cleanup();
    mConfirmWin.termLayout();
    mMessageWin.termLayout();

    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }

    releaseArcResourceAccessor(mArcAccessor);
    mArcAccessor = 0;
    mMemRegion.deleteRegion();
    sInstance = NULL;
}

void CCol6System::Move() {
    if (isMenuEnabled() == 0 || mIsLoaded == 0 || mConfirmWin.isReady() == 0 ||
        mMessageWin.isReady() == 0) {
        return;
    }

    switch (mState) {
    case STATE_START:
        mState = STATE_OPENING;
        playUISound(0x6d);
        break;

    case STATE_OPENING:
        if (advanceAnimTransform(mAnimIn, 1.0f) == 0) break;
        mState = STATE_MENU_OPENING;
        mLayout->SetAnimationEnable(mAnimNext, 0);
        mLayout->SetAnimationEnable(mAnimOut, 0);
        mLayout->SetAnimationEnable(mAnimIn, 0);
        mLayout->SetAnimationEnable(mAnimInfoIn, 1);
        break;

    case STATE_MENU_OPENING:
        if (advanceAnimTransform(mAnimInfoIn, 1.0f) == 0) break;
        mState = STATE_MENU;
        showCursor(mCursor);
        break;

    case STATE_MENU:
        inputMenu();
        break;

    case STATE_MENU_CLOSING:
        if (AnimRewindFrame(mAnimInfoIn, 1.0f) == 0) break;
        mState = STATE_CLOSING;
        mLayout->SetAnimationEnable(mAnimInfoIn, 0);
        mLayout->SetAnimationEnable(mAnimNext, 0);
        mLayout->SetAnimationEnable(mAnimOut, 0);
        mLayout->SetAnimationEnable(mAnimIn, 1);
        break;

    case STATE_CLOSING:
        if (AnimRewindFrame(mAnimIn, 1.0f) == 0) break;
        mSelectNum = 0xff;
        if (mCursorRow == 2) mSelectNum = 1;
        else if (mCursorRow == 1) mSelectNum = 2;
        mCursorRow = 0;
        mRemoveRequest = 1;
        break;

    case STATE_CATEGORY_OPENING:
        if (advanceAnimTransform(mAnimNext, 1.0f) == 0) break;
        mState = STATE_CATEGORY;
        mLayout->SetAnimationEnable(mAnimIn, 0);
        mLayout->SetAnimationEnable(mAnimInfoIn, 0);
        mLayout->SetAnimationEnable(mAnimNext, 0);
        mLayout->SetAnimationEnable(mAnimOut, 1);
        mCursorRow = 0;
        showCursor(mCursor);
        break;

    case STATE_CATEGORY:
        inputCategory();
        break;

    case STATE_CATEGORY_END:
        if (advanceAnimTransform(mAnimOut, 1.0f) == 0) break;
        mSelectNum = 0xff;
        mRemoveRequest = 1;
        break;

    case STATE_CATEGORY_CLOSING:
        if (AnimRewindFrame(mAnimNext, 1.0f) == 0) break;
        mState = STATE_MENU;
        mCursorRow = 0;
        showCursor(mCursor);
        break;

    case STATE_CONFIRM_OPENING:
        if (mConfirmWin.isActive() == 0) break;
        mState = STATE_CONFIRM;
        mConfirmRow = 0;
        showCursor(mConfirmCursor);
        break;

    case STATE_CONFIRM:
        inputConfirm();
        break;

    case STATE_CONFIRM_CLOSING:
        if (mConfirmWin.isActive() == 0) break;
        if (mConfirmRow == 0) {
            mState = STATE_REBUILD;
            CUICfManager::queueFadeMenu(0, 0, -1.0f, -1.0f, -1.0f);
            payMaterials(mCursorRow);
        } else {
            mState = STATE_CATEGORY;
            showCursor(mCursor);
        }
        break;

    case STATE_REBUILD:
        rebuild();
        break;

    case STATE_END:
        if (getFadeMenu() != 0) break;
        mSelectNum = 0xff;
        mRemoveRequest = 1;
        break;

    case STATE_REBUILD_SOUND:
        if (CfSoundMan_TouchSlotById(mSoundId) != 0) break;
        mState = STATE_REBUILD_MOVE1;
        CUICfManager::queueFadeMenu(2, 0, -1.0f, -1.0f, -1.0f);
        playMoveStart(mScene.mMove1);
        break;

    case STATE_REBUILD_MOVE1:
        mState = STATE_REBUILD_FADE;
        playMoveEnd(mScene.mMove1);
        break;

    case STATE_REBUILD_FADE:
        if (getFadeMenu() != 0) break;
        mState = STATE_REBUILD_MOVE2;
        break;

    case STATE_REBUILD_MOVE2:
        if (cf::CfGameManager::isCameraEventActive() != 0) break;
        mState = STATE_REBUILD_MOVE2_END;
        playMoveStart(mScene.mMove2);
        break;

    case STATE_REBUILD_MOVE2_END:
        if (cf::CfGameManager::isCameraEventActive() != 0) break;
        mState = STATE_REBUILD_RESULT;
        playMoveEnd(mScene.mMove2);
        break;

    case STATE_REBUILD_RESULT:
        showResult();
        break;

    case STATE_FADE_OUT:
        {
            CMenuFade* fade = getFadeMenu();
            if (fade == 0) break;
            if (isFadeActive(fade) != 0) break;
        }
        mState = STATE_END;
        CUICfManager::queueFadeMenu(2, 0, -1.0f, -1.0f, -1.0f);
        cf::CfGameManager::createFollowCamera(0, 0, 0);
        break;

    case STATE_LEVEL_START:
        startLevelScene();
        break;

    case STATE_LEVEL_MOVE1:
        mState = STATE_LEVEL_FADE;
        playMoveEnd(mScene.mMove1);
        break;

    case STATE_LEVEL_FADE:
        if (getFadeMenu() != 0) break;
        mState = STATE_LEVEL_MOVE2;
        break;

    case STATE_LEVEL_MOVE2:
        if (cf::CfGameManager::isCameraEventActive() != 0) break;
        mState = STATE_LEVEL_MOVE2_END;
        playMoveStart(mScene.mMove2);
        break;

    case STATE_LEVEL_MOVE2_END:
        if (cf::CfGameManager::isCameraEventActive() != 0) break;
        mState = STATE_LEVEL_RESULT;
        playMoveEnd(mScene.mMove2);
        break;

    case STATE_LEVEL_RESULT:
        showLevelMessage();
        break;

    case STATE_REBUILD_MESSAGE:
        checkLevel();
        break;

    case STATE_FULL_MESSAGE:
        if (mMessageWin.isOpened() != 0) {
            closeMessageOnButton();
        } else {
            mState = STATE_CATEGORY;
        }
        break;

    case STATE_LEVEL_MESSAGE:
        checkLevelReward();
        break;

    case STATE_LEVEL_REWARD_MESSAGE:
        giveLevelReward();
        break;

    case STATE_LEVEL_REWARD:
        checkCategoryReward();
        break;

    case STATE_CATEGORY_REWARD_MESSAGE:
        if (mMessageWin.isOpened() != 0) {
            closeMessageOnButton();
        } else {
            mState = STATE_CATEGORY_REWARD;
            BdatTouchStringCell("MNU_col6", "name", 0x7c); // the result is not used
            u16 id = BdatGetU16ByTableKey("CL6_rwdlist", "itemID", mCursorRow + 1);
            CUIWindowManager::createGetItemMulti(id, 0, 0, 0, 0, 1, 0, 1, 0);
        }
        break;

    case STATE_CATEGORY_REWARD:
        checkFinalReward();
        break;

    case STATE_FINAL_REWARD_MESSAGE:
        if (mMessageWin.isOpened() != 0) {
            closeMessageOnButton();
        } else {
            mState = STATE_FINAL_REWARD;
            BdatTouchStringCell("MNU_col6", "name", 0x7c); // the result is not used
            u16 id = BdatGetU16ByTableKey("CL6_rwdlist", "itemID", 5);
            CUIWindowManager::createGetItemMulti(id, 0, 0, 0, 0, 1, 0, 1, 0);
        }
        break;

    case STATE_FINAL_REWARD:
        finishRewards();
        break;

    case STATE_39:
        if (mMessageWin.isOpened() != 0) {
            closeMessageOnButton();
        } else {
            mState = STATE_40;
            mMessageWin.setKindContent(BdatTouchStringCell("MNU_col6", "name", 0x80), 0);
            mMessageWin.openPhase1();
        }
        break;

    case STATE_40:
        if (mMessageWin.isOpened() != 0) {
            closeMessageOnButton();
        } else {
            fadeOut();
        }
        break;

    default:
        break;
    }

    mLayout->Animate(0);
    mCursor.Update();
    mConfirmCursor.Update();
    mConfirmWin.dispatchPhase();
    mMessageWin.dispatchPhase();
}

bool CCol6System::OnFileEvent(CEventFile* event) {
    if (mFileHandle == event->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x20000, "CCol6System", 0);
        CLayoutRegionScope host(&mMemRegion);

        void* data = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);

        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(data, "arc");
        setupLayout();
        mIsLoaded = 1;
        mScn->addRenderCB(this, 0xd, 0);

        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

void CCol6System::cbRenderBefore(CScn*) {
    if (isMenuEnabled() == 0 || mIsLoaded == 0 ||
        mConfirmWin.isReady() == 0 || mMessageWin.isReady() == 0) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    if (mIsScene == 0) {
        drawLayout(mLayout, &drawInfo, 0, 1);
        mCursor.DrawLayout(&drawInfo);
        mConfirmWin.drawLayout(&drawInfo);
        mConfirmCursor.DrawLayout(&drawInfo);
    }
    mMessageWin.drawLayout(&drawInfo);
}

CCol6System* CCol6System::Create(CProcess* parent, CScn* scene) {
    if (sInstance != NULL) {
        return NULL;
    }

    CCol6System* obj = new (CWorkThreadSystem::getWorkMem()) CCol6System(scene);
    sInstance = obj;
    obj->Regist(parent, false);
    return sInstance;
}

void CCol6System::setupLayout() {
    mCursorRow = 0;

    buildLayout(&mLayout, mArcAccessor, "mf35_rv00.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimIn, mArcAccessor, "mf35_rv00_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcAccessor, "mf35_rv00_info_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimNext, mArcAccessor, "mf35_rv00_next.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimOut, mArcAccessor, "mf35_rv00_out.brlan");

    ApplyFontToTxtPanes(mLayout->GetRootPane(), CDeviceFont::getFontInfo(1)->getFont());

    nw4r::ut::PackedFont* font = getBattleFont02();
    if (font != 0) {
        setLayoutTextBoxFont(mLayout, "txt_now02", font);
        setLayoutTextBoxFont(mLayout, "txt_now_val01", font);
        setLayoutTextBoxFont(mLayout, "txt_now_val02", font);
        setLayoutTextBoxFont(mLayout, "txt_num01", font);
        setLayoutTextBoxFont(mLayout, "txt_num02", font);
        setLayoutTextBoxFont(mLayout, "txt_num03", font);
        setLayoutTextBoxFont(mLayout, "txt_num04", font);
        setLayoutTextBoxFont(mLayout, "txt_mat_val01", font);
        setLayoutTextBoxFont(mLayout, "txt_mat_val02", font);
        setLayoutTextBoxFont(mLayout, "txt_mat_val03", font);
        setLayoutTextBoxFont(mLayout, "txt_mat_val04", font);
        setLayoutTextBoxFont(mLayout, "txt_mat_val05", font);
        setLayoutTextBoxFont(mLayout, "txt_gold00", font);
        setLayoutTextBoxFont(mLayout, "txt_gold01", font);
        setLayoutTextBoxFont(mLayout, "txt_mat_val01_01", font);
        setLayoutTextBoxFont(mLayout, "txt_mat_val02_01", font);
        setLayoutTextBoxFont(mLayout, "txt_mat_val03_01", font);
        setLayoutTextBoxFont(mLayout, "txt_mat_val04_01", font);
        setLayoutTextBoxFont(mLayout, "txt_mat_val05_01", font);
        setLayoutTextBoxFont(mLayout, "txt_gold00_01", font);
        setLayoutTextBoxFont(mLayout, "txt_gold01_01", font);
    }

    mLayout->SetAnimationEnable(mAnimInfoIn, 0);
    mLayout->SetAnimationEnable(mAnimNext, 0);
    mLayout->SetAnimationEnable(mAnimOut, 0);
    mLayout->SetAnimationEnable(mAnimIn, 1);
    mLayout->Animate(0);

    mCursor = CCur18(CUICfManager_getArcResourceAccessor());
    mCursor.initLayout();

    mConfirmCursor = CCur18(CUICfManager_getArcResourceAccessor());
    mConfirmCursor.initLayout();

    LayoutSetTextBoxFmtValue(mLayout, "txt_title", BdatTouchStringCell("MNU_col6", "name", 0x1c), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_help", BdatTouchStringCell("MNU_col6", "name", 0x1), 0);

    for (s32 i = 0; i < 3; i++) {
        char buf[0x20];
        sprintf(buf, "txt_%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, buf, BdatTouchStringCell("MNU_col6", "name", i + 2), 0);
    }

    LayoutSetTextBoxFmtValue(mLayout, "txt_04", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_05", "", 0);
    char* s1e = BdatTouchStringCell("MNU_col6", "name", 0x1e);
    LayoutSetTextBoxFmtValue(mLayout, "txt_mes", s1e, 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sel05", BdatTouchStringCell("MNU_col6", "name", 5), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_material", BdatTouchStringCell("MNU_col6", "name", 0x43), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_material_01", BdatTouchStringCell("MNU_col6", "name", 0x47), 0);

    char* s46 = BdatTouchStringCell("MNU_col6", "name", 0x46);

    for (s32 i = 0; i < 4; i++) {
        u8 idx = (u8)(i + 1);
        u32 c = CtrlRemote_TouchBitByArg(COL6_LEVEL + i);
        char buf[0x20];
        sprintf(buf, "txt_num%02d", idx);
        setLayoutTextBoxNumber(mLayout, buf, c);
        sprintf(buf, "txt_lv%02d", idx);
        LayoutSetTextBoxFmtValue(mLayout, buf, s46, 0);
        sprintf(buf, "txt_sel%02d", idx);
        LayoutSetTextBoxFmtValue(mLayout, buf, BdatTouchStringCell("MNU_col6", "name", i + 0x3d), 0);
    }

    updateCategory(mCursorRow);

    LayoutSetTextBoxFmtValue(mLayout, "txt_now", BdatTouchStringCell("MNU_col6", "name", 0x15), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_now01", BdatTouchStringCell("MNU_col6", "name", 0x16), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_now02", BdatTouchStringCell("MNU_col6", "help", 0x16), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_now03", BdatTouchStringCell("MNU_col6", "name", 0x17), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_now04", BdatTouchStringCell("MNU_col6", "help", 0x17), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_now05", BdatTouchStringCell("MNU_col6", "name", 0x18), 0);

    updateSummary();
}

// Points and room for people, and whether a battle is due.
void CCol6System::updateSummary() {
    setLayoutTextBoxNumber(mLayout, "txt_now_val01", CtrlRemote_TouchBitByArg(COL6_POINTS));
    setLayoutTextBoxNumber(mLayout, "txt_now_val02", CtrlRemote_TouchBitByArg(COL6_PEOPLE));

    s32 row = 0x1a;
    for (u32 i = 0; i < 5; i++) {
        u8 idx = i;
        if ((s32)CtrlRemote_TouchBitByArg(COL6_BATTLE + idx) == 1) {
            row = 0x19;
            break;
        }
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_now06", BdatTouchStringCell("MNU_col6", "name", row), 0);
}

// Shows the levels, and what the next level of `category` costs next to what the player
// has. A category at the last level and the "back" row cost nothing.
void CCol6System::updateCategory(s32 category) {
    char* name;
    for (s32 i = 0; i < CATEGORY_COUNT; i++) {
        u32 level = CtrlRemote_TouchBitByArg(COL6_LEVEL + i);
        char paneName[0x20];
        sprintf(paneName, "txt_num%02d", i + 1);
        setLayoutTextBoxNumber(mLayout, paneName, level);
    }

    if (category < CATEGORY_COUNT) {
        s32 row = CtrlRemote_TouchBitByArg(COL6_LEVEL + category);
        char* comment = BdatTouchStringCell("MNU_col6", "help", row + category * 6 + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, "txt_comment", comment, 0);

        if (row < MAX_LEVEL) {
            int cost = row + category * 5;
            row = cost + 1;
            setLayoutTextBoxNumber(mLayout, "txt_gold01",
                                   BdatGetU16ByTableKey("CL6_materiallist", "money", row) * 100);
            LayoutSetTextBoxFmtValue(mLayout, "txt_gold00", BdatTouchStringCell("MNU_item", "name", 3), 0);
            setLayoutTextBoxNumber(mLayout, "txt_gold01_01", CItemBlock_getMoney());
            LayoutSetTextBoxFmtValue(mLayout, "txt_gold00_01", BdatTouchStringCell("MNU_item", "name", 3), 0);

            for (s32 i = 0; i < MATERIAL_COUNT; i++) {
                u8 number = (i + 1);
                char namePane[0x20];
                sprintf(namePane, "txt_material%02d", number);
                char needPane[0x20];
                sprintf(needPane, "txt_mat_val%02d", number);
                char ownedPane[0x20];
                sprintf(ownedPane, "txt_mat_val%02d_01", number);
                char column[0x20];
                sprintf(column, "material%d", number);
                u32 item = BdatGetU16ByTableKey("CL6_materiallist", column, row);
                if (item != 0) {
                    BdatGetItemType(item);
                    BdatGetItemId(item);
                    name = BuildItemNameStr(item);
                    char countColumn[0x20];
                    sprintf(countColumn, "number%d", number);
                    int need = BdatGetU8ByTableKey("CL6_materiallist", countColumn, row);
                    LayoutSetTextBoxFmtValue(mLayout, namePane, name, 0);
                    setLayoutTextBoxNumber(mLayout, needPane, need);
                    setLayoutTextBoxNumber(mLayout, ownedPane, CItem_sumFamilyByte6(item));
                } else {
                    LayoutSetTextBoxFmtValue(mLayout, namePane, "", 0);
                    LayoutSetTextBoxFmtValue(mLayout, needPane, "", 0);
                    LayoutSetTextBoxFmtValue(mLayout, ownedPane, "", 0);
                }
            }
        } else {
            clearMoney();
            for (s32 i = 0; i < MATERIAL_COUNT; i++) {
                u8 number = (i + 1);
                char namePane[0x20];
                sprintf(namePane, "txt_material%02d", number);
                char needPane[0x20];
                sprintf(needPane, "txt_mat_val%02d", number);
                char ownedPane[0x20];
                sprintf(ownedPane, "txt_mat_val%02d_01", number);
                LayoutSetTextBoxFmtValue(mLayout, namePane, "", 0);
                LayoutSetTextBoxFmtValue(mLayout, needPane, "", 0);
                LayoutSetTextBoxFmtValue(mLayout, ownedPane, "", 0);
            }
        }
    } else {
        LayoutSetTextBoxFmtValue(mLayout, "txt_comment", "", 0);
        clearMoney();
        for (s32 i = 0; i < MATERIAL_COUNT; i++) {
            u8 number = (i + 1);
            char namePane[0x20];
            sprintf(namePane, "txt_material%02d", number);
            char needPane[0x20];
            sprintf(needPane, "txt_mat_val%02d", number);
            char ownedPane[0x20];
            sprintf(ownedPane, "txt_mat_val%02d_01", number);
            LayoutSetTextBoxFmtValue(mLayout, namePane, "", 0);
            LayoutSetTextBoxFmtValue(mLayout, needPane, "", 0);
            LayoutSetTextBoxFmtValue(mLayout, ownedPane, "", 0);
        }
    }
}

void CCol6System::clearMoney() {
    LayoutSetTextBoxFmtValue(mLayout, "txt_gold00", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_gold01", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_gold00_01", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_gold01_01", "", 0);
}

// Takes the money and the materials for the next level of `category`.
void CCol6System::payMaterials(s32 category) {
    if (category >= CATEGORY_COUNT) return;
    s32 level = CtrlRemote_TouchBitByArg(COL6_LEVEL + category);
    if (level >= MAX_LEVEL) return;
    s32 row = category * 5;
    row = level + row + 1;
    int money = BdatGetU16ByTableKey("CL6_materiallist", "money", row);
    CItemBlock_setMoney(CItemBlock_getMoney() - money * 100);

    char column[0x20];
    char countColumn[0x20];
    for (s32 i = 0; i < MATERIAL_COUNT; i++) {
        u8 number = (i + 1);
        sprintf(column, "material%d", number);
        int id = BdatGetU16ByTableKey("CL6_materiallist", column, row);
        if (id == 0) continue;
        sprintf(countColumn, "number%d", number);
        int need = BdatGetU8ByTableKey("CL6_materiallist", countColumn, row);
        CItemData* item = CItem_findRecByFamily(id);
        if (item == 0) continue;
        s32 count = CItem_sumFamilyByte6(id);
        if (count == need) {
            CItem_initItemImplInstances(item)->clear(item);
        } else {
            item->initFromFamily(id, count - need);
        }
    }
}

// Whether the player has everything for the next level of the category under the cursor.
int CCol6System::canPayMaterials() {
    u8 level = CtrlRemote_TouchBitByArg(COL6_LEVEL + mCursorRow);
    u16 money = BdatGetU16ByTableKey("CL6_materiallist", "money", level + mCursorRow * 5 + 1);
    if (CItemBlock_getMoney() < money * 100) {
        return 0;
    }

    char column[0x20];
    char countColumn[0x20];
    for (s32 i = 0; i < MATERIAL_COUNT; i++) {
        u8 number = (i + 1);
        sprintf(column, "material%d", number);
        int id = BdatGetU16ByTableKey("CL6_materiallist", column, level + mCursorRow * 5 + 1);
        if (id == 0) continue;
        sprintf(countColumn, "number%d", number);
        u8 need = BdatGetU8ByTableKey("CL6_materiallist", countColumn, level + mCursorRow * 5 + 1);
        CItemData* item = CItem_findRecByFamily(id);
        if (item == 0) return 0;
        if ((s32)CItem_sumFamilyByte6(id) < need) return 0;
    }
    return 1;
}

// First menu: rebuild, the list of hints or leave.
void CCol6System::inputMenu() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int decide, cancel, up, down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        decide = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0;
        cancel = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0;
    } else {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        decide = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0;
        cancel = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0;
    }

    if (decide) {
        if (mCursorRow == 0) {
            mState = STATE_CATEGORY_OPENING;
            mLayout->SetAnimationEnable(mAnimOut, 0);
            mLayout->SetAnimationEnable(mAnimIn, 0);
            mLayout->SetAnimationEnable(mAnimInfoIn, 0);
            mLayout->SetAnimationEnable(mAnimNext, 1);
            updateCategory(0);
            playUISound(0x6d);
        } else {
            mState = STATE_MENU_CLOSING;
            mLayout->SetAnimationEnable(mAnimNext, 0);
            mLayout->SetAnimationEnable(mAnimOut, 0);
            mLayout->SetAnimationEnable(mAnimIn, 0);
            mLayout->SetAnimationEnable(mAnimInfoIn, 1);
        }
        mCursor.SetVisible(0);
        if (mCursorRow == 2) mCursorRow = 3;
        playUISound(3);
    } else if (cancel) {
        mState = STATE_MENU_CLOSING;
        mLayout->SetAnimationEnable(mAnimNext, 0);
        mLayout->SetAnimationEnable(mAnimOut, 0);
        mLayout->SetAnimationEnable(mAnimIn, 0);
        mLayout->SetAnimationEnable(mAnimInfoIn, 1);
        mCursor.SetVisible(0);
        mCursorRow = 3;
        playUISound(6);
    } else if (up) {
        mCursorRow--;
        if (mCursorRow < 0) mCursorRow = 2;
        placeCursor();
        playUISound(1);
    } else if (down != 0) {
        mCursorRow++;
        if (mCursorRow > 2) mCursorRow = 0;
        placeCursor();
        playUISound(1);
    }
}

// The four categories and the "back" row.
void CCol6System::inputCategory() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int decide, cancel, up, down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        decide = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0;
        cancel = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0;
    } else {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        decide = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0;
        cancel = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0;
    }

    if (decide) {
        if (mCursorRow == CATEGORY_COUNT) {
            mState = STATE_CATEGORY_CLOSING;
            mLayout->SetAnimationEnable(mAnimIn, 0);
            mLayout->SetAnimationEnable(mAnimInfoIn, 0);
            mLayout->SetAnimationEnable(mAnimOut, 0);
            mLayout->SetAnimationEnable(mAnimNext, 1);
            mCursor.SetVisible(0);
            playUISound(3);
        } else if (CtrlRemote_TouchBitByArg(COL6_LEVEL + mCursorRow) < MAX_LEVEL) {
            if (canPayMaterials() != 0) {
                char* text = BdatTouchStringCell("MNU_col6", "name", mCursorRow + 0x48);
                char* yes = BdatTouchStringCell("MNU_col6", "name", 7);
                char* no = BdatTouchStringCell("MNU_col6", "name", 8);
                mConfirmWin.setKindContent(text, 0);
                mConfirmWin.setTwoTextValues(yes, no);
                mConfirmWin.applyKind(0);
                mConfirmWin.openPhase1();
                mCursor.SetVisible(1);
                mState = STATE_CONFIRM_OPENING;
                playUISound(3);
            } else {
                playUISound(5);
            }
        } else {
            mMessageWin.setKindContent(BdatTouchStringCell("MNU_col6", "name", 0xc), 0);
            mMessageWin.applyKind(1);
            mMessageWin.openPhase1();
            mState = STATE_FULL_MESSAGE;
            playUISound(5);
        }
    } else if (cancel) {
        mState = STATE_CATEGORY_CLOSING;
        mLayout->SetAnimationEnable(mAnimIn, 0);
        mLayout->SetAnimationEnable(mAnimInfoIn, 0);
        mLayout->SetAnimationEnable(mAnimOut, 0);
        mLayout->SetAnimationEnable(mAnimNext, 1);
        mCursor.SetVisible(0);
        playUISound(6);
    } else if (up) {
        mCursorRow--;
        if (mCursorRow < 0) mCursorRow = CATEGORY_COUNT;
        updateCategory(mCursorRow);
        placeCursor();
        playUISound(1);
    } else if (down != 0) {
        mCursorRow++;
        if (mCursorRow > CATEGORY_COUNT) mCursorRow = 0;
        updateCategory(mCursorRow);
        placeCursor();
        playUISound(1);
    }
}

// Yes or no in the confirm window.
void CCol6System::inputConfirm() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    int decide, cancel, up, down;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        decide = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0;
        cancel = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0;
    } else {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        decide = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0;
        cancel = (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0;
    }

    if (up) {
        mConfirmRow--;
        if (mConfirmRow < 0) mConfirmRow = 1;
        placeCursor();
        playUISound(1);
    } else if (down != 0) {
        mConfirmRow++;
        if (mConfirmRow > 1) mConfirmRow = 0;
        placeCursor();
        playUISound(1);
    } else if (decide) {
        mState = STATE_CONFIRM_CLOSING;
        mConfirmCursor.SetVisible(0);
        mConfirmWin.advancePhase3();
        playUISound(3);
    } else if (cancel) {
        mState = STATE_CONFIRM_CLOSING;
        mConfirmRow = 1;
        mConfirmCursor.SetVisible(0);
        mConfirmWin.advancePhase3();
        playUISound(6);
    }
}

// Shows or hides a part of the colony: the model, its collision and its map areas.
static inline void showColonyPart(cf::CfObjectMap* map, int id) {
    CTaskLOD::activateLOD(id);
    getScnHandle()->clrSeenBit(id);
    map->mMpf.forwardMpfCallB(id);
}

static inline void hideColonyPart(cf::CfObjectMap* map, int id) {
    CTaskLOD::deactivateLOD(id);
    getScnHandle()->setSeenBit(id);
    map->mMpf.forwardMpfCallC(id);
}

// Raises the category under the cursor by a level while the screen is black: points,
// people, the parts of the colony on the map and the flags that go with the level.
void CCol6System::rebuild() {
    u32 people;
    CMenuFade* fade = getFadeMenu();
    if (fade == 0) return;
    if (isFadeActive(fade) != 0) return;

    u32 level = CtrlRemote_TouchBitByArg(COL6_LEVEL + mCursorRow);
    CtrlRemote_SetSharedBit(COL6_LEVEL + mCursorRow, level + 1);
    u32 row = level + mCursorRow * 5 + 1;
    u32 points = BdatGetU8ByTableKey("CL6_uplist", "rev_LV", row);
    u32 total = CtrlRemote_TouchBitByArg(COL6_POINTS);
    total += points;
    CtrlRemote_SetSharedBit(COL6_POINTS, total);
    people = BdatGetU8ByTableKey("CL6_uplist", "rev_people", row);
    u32 totalPeople = CtrlRemote_TouchBitByArg(COL6_PEOPLE);
    totalPeople += people;
    CtrlRemote_SetSharedBit(COL6_PEOPLE, totalPeople);

    // The new level of the category, and the parts that come and go with it.
    cf::CfObjectMap* map = cf::CfGameManager::getGameSubManager();
    if (map != 0) {
        u8 part = (u8)(level + ((u8)mCursorRow + 1) * 10 + 1);
        showColonyPart(map, part);
        u8 levelPart = (level + 0x3d);
        showColonyPart(map, levelPart);
        u8 oldPart = (level + 0x47);
        hideColonyPart(map, oldPart);

        if (levelPart == 0x3d) {
            showColonyPart(map, 0x55);
        }
        if (levelPart == 0x3e) {
            showColonyPart(map, 0x56);
        }
        if (levelPart == 0x3d) {
            showColonyPart(map, 0x57);
        }
        if (levelPart == 0x3d) {
            showColonyPart(map, 0x58);
        }
        if (CtrlRemote_TouchBitByArg(0x20) >= 0x16e) {
            showColonyPart(map, 0x59);
            if (part == 0xe) {
                showColonyPart(map, 0x5a);
            }
        }
        if (levelPart == 0x3d) {
            showColonyPart(map, 0x5b);
        }
        if (levelPart == 0x3d) {
            showColonyPart(map, 0x5c);
        }
        if (levelPart == 0x3e) {
            showColonyPart(map, 0x5d);
        }
        if (levelPart == 0x3f) {
            showColonyPart(map, 0x5e);
        }
        if (levelPart == 0x40) {
            showColonyPart(map, 0x5f);
        }
        if (levelPart == 0x40) {
            showColonyPart(map, 0x60);
        }
        if (levelPart == 0x41) {
            showColonyPart(map, 0x61);
        }
        if (levelPart == 0x41) {
            showColonyPart(map, 0x62);
        }

        if (CTaskLOD::getLODData(0x2d)) {
            hideColonyPart(map, 0x50);
        }
        if (CTaskLOD::getLODData(0xe)) {
            hideColonyPart(map, 0x51);
        }
        if (CTaskLOD::getLODData(0x2a)) {
            hideColonyPart(map, 0x52);
        }
        if (CTaskLOD::getLODData(0x22)) {
            hideColonyPart(map, 0x53);
        }
        if (CTaskLOD::getLODData(0x23)) {
            hideColonyPart(map, 0x54);
        }
        if (CTaskLOD::getLODData(0x3e)) {
            hideColonyPart(map, 0x55);
        }
        if (CTaskLOD::getLODData(0x2d)) {
            hideColonyPart(map, 0x57);
        }
        if (CTaskLOD::getLODData(0x2d)) {
            hideColonyPart(map, 0x58);
        }
        if (CTaskLOD::getLODData(0xe)) {
            hideColonyPart(map, 0x59);
        }
        if (CTaskLOD::getLODData(0xb)) {
            hideColonyPart(map, 0x5b);
        }
        if (CTaskLOD::getLODData(0x15)) {
            hideColonyPart(map, 0x5c);
        }
        if (CTaskLOD::getLODData(0xc)) {
            hideColonyPart(map, 0x5d);
        }
        if (CTaskLOD::getLODData(0xd)) {
            hideColonyPart(map, 0x5e);
        }
        if (CTaskLOD::getLODData(0xe)) {
            hideColonyPart(map, 0x5f);
        }
        if (CTaskLOD::getLODData(0x2c)) {
            hideColonyPart(map, 0x60);
        }
        if (CTaskLOD::getLODData(0xf)) {
            hideColonyPart(map, 0x61);
        }
        if (CTaskLOD::getLODData(0x19)) {
            hideColonyPart(map, 0x62);
        }
    }

    u8 effectFlag = BdatGetU8ByTableKey("CL6_uplist", "rev_effflag1", row);
    u8 selectFlag = BdatGetU8ByTableKey("CL6_uplist", "rev_selflag", row);
    if (effectFlag != 0) CtrlRemote_SetSharedBit(effectFlag + 0x278a, 1);
    if (selectFlag != 0) CtrlRemote_SetSharedBit(selectFlag + 0x798, 1);
    u16 questFlag = BdatGetU16ByTableKey("CL6_uplist", "rev_qstflag", row);
    if (questFlag != 0) CtrlRemote_SetSharedBit(questFlag + 0x220, 0xc8);
    u16 sound = BdatGetU16ByTableKey("CL6_uplist", "rev_sound", row);
    mSoundId = cf::CfSoundMan::playActorSound(1, sound, 0, 0, 1.0f);

    mScene.load(row);
    updateSummary();
    updateCategory(mCursorRow);
    mIsScene = 1;
    mState = STATE_REBUILD_SOUND;
}

// Reads the camera moves from the row `row` of CL6_uplist.
void CCol6Scene::load(u32 row) {
    loadMove1(row);
    loadMove2(row);
}

void CCol6Scene::loadMove1(u32 row) {
    mMove1.mStart.mPos.x = BdatGetS16ByTableKey("CL6_uplist", "rev_cam1x", row);
    mMove1.mStart.mPos.y = BdatGetS16ByTableKey("CL6_uplist", "rev_cam1y", row);
    mMove1.mStart.mPos.z = BdatGetS16ByTableKey("CL6_uplist", "rev_cam1z", row);
    mMove1.mStart.mRot.x = BdatGetS16ByTableKey("CL6_uplist", "rev_cam1rx", row);
    mMove1.mStart.mRot.y = BdatGetS16ByTableKey("CL6_uplist", "rev_cam1ry", row);
    mMove1.mEnd.mPos.x = BdatGetS16ByTableKey("CL6_uplist", "rev_cam2x", row);
    mMove1.mEnd.mPos.y = BdatGetS16ByTableKey("CL6_uplist", "rev_cam2y", row);
    mMove1.mEnd.mPos.z = BdatGetS16ByTableKey("CL6_uplist", "rev_cam2z", row);
    mMove1.mEnd.mRot.x = BdatGetS16ByTableKey("CL6_uplist", "rev_cam2rx", row);
    mMove1.mEnd.mRot.y = BdatGetS16ByTableKey("CL6_uplist", "rev_cam2ry", row);
    mMove1.mFrames = BdatGetS16ByTableKey("CL6_uplist", "rev_cam2flm", row);
    mMove1.mKey = BdatGetU8ByTableKey("CL6_uplist", "rev_cam2key", row);
}

void CCol6Scene::loadMove2(u32 row) {
    mMove2.mStart.mPos.x = BdatGetS16ByTableKey("CL6_uplist", "rev_cam3x", row);
    mMove2.mStart.mPos.y = BdatGetS16ByTableKey("CL6_uplist", "rev_cam3y", row);
    mMove2.mStart.mPos.z = BdatGetS16ByTableKey("CL6_uplist", "rev_cam3z", row);
    mMove2.mStart.mRot.x = BdatGetS16ByTableKey("CL6_uplist", "rev_cam3rx", row);
    mMove2.mStart.mRot.y = BdatGetS16ByTableKey("CL6_uplist", "rev_cam3ry", row);
    mMove2.mEnd.mPos.x = BdatGetS16ByTableKey("CL6_uplist", "rev_cam4x", row);
    mMove2.mEnd.mPos.y = BdatGetS16ByTableKey("CL6_uplist", "rev_cam4y", row);
    mMove2.mEnd.mPos.z = BdatGetS16ByTableKey("CL6_uplist", "rev_cam4z", row);
    mMove2.mEnd.mRot.x = BdatGetS16ByTableKey("CL6_uplist", "rev_cam4rx", row);
    mMove2.mEnd.mRot.y = BdatGetS16ByTableKey("CL6_uplist", "rev_cam4ry", row);
    mMove2.mFrames = BdatGetS16ByTableKey("CL6_uplist", "rev_cam4flm", row);
    mMove2.mKey = BdatGetU8ByTableKey("CL6_uplist", "rev_cam4key", row);
}

// Tells what was rebuilt and how many points and people it gave.
void CCol6System::showResult() {
    if (cf::CfGameManager::isCameraEventActive() != 0) {
        return;
    }

    mState = STATE_REBUILD_MESSAGE;
    u32 level = CtrlRemote_TouchBitByArg(COL6_LEVEL + mCursorRow);
    u32 firstRow = mCursorRow * 5;
    u32 row = firstRow + level;
    u32 points = BdatGetU8ByTableKey("CL6_uplist", "rev_LV", row);
    u32 people = BdatGetU8ByTableKey("CL6_uplist", "rev_people", row);

    char* category = BdatTouchStringCell("MNU_col6", "name", mCursorRow + 0x4e);
    char* result = BdatTouchStringCell("MNU_col6", "name", mCursorRow * 5 + 0x53 + level);
    char* pointsLabel = BdatTouchStringCell("MNU_col6", "name", 0x78);
    char* peopleLabel = BdatTouchStringCell("MNU_col6", "name", 0x79);

    ml::FixStr<256> text;
    text.format("%s<n>%s<n>%s +%d<n>%s +%d", category, result, pointsLabel, points, peopleLabel, people);
    mMessageWin.setKindContent(text.mString, 0);
    mMessageWin.applyKind(1);
    mMessageWin.openPhase1();
    cf::CfSoundMan::playActorSound(1, 0x134, 0, 0, 1.0f);
}

// Scene for the new level of the whole colony, once the screen is black.
void CCol6System::startLevelScene() {
    CMenuFade* fade = getFadeMenu();
    if (fade == 0) {
        return;
    }
    if (isFadeActive(fade) != 0) {
        return;
    }

    mState = STATE_LEVEL_MOVE1;
    CUICfManager::queueFadeMenu(2, 0, -1.0f, -1.0f, -1.0f);
    playMoveStart(mScene.mMove1);

    u8 level = CtrlRemote_TouchBitByArg(COL6_TOTAL_LEVEL);
    s32 row = level + 0x14;
    cf::CfObjectMap* map = cf::CfGameManager::getGameSubManager();
    if (map != 0) {
        u8 part = (level + 0x32);
        showColonyPart(map, part);
    }

    u8 effectFlag = BdatGetU8ByTableKey("CL6_uplist", "rev_effflag1", row);
    u8 selectFlag = BdatGetU8ByTableKey("CL6_uplist", "rev_selflag", row);
    if (effectFlag != 0) {
        CtrlRemote_SetSharedBit(effectFlag + 0x278a, 1);
    }
    if (selectFlag != 0) {
        CtrlRemote_SetSharedBit(selectFlag + 0x798, 1);
    }
}

// After the message of the rebuilding: the colony gains a level when all four categories
// have reached it. Otherwise a finished category gives its reward.
void CCol6System::checkLevel() {
    if (mMessageWin.isOpened() != 0) {
        closeMessageOnButton();
    } else {
        s32 level = CtrlRemote_TouchBitByArg(COL6_LEVEL + mCursorRow);
        s32 isNewLevel = 1;
        s32 isFinished = 0;
        u8 total = CtrlRemote_TouchBitByArg(COL6_TOTAL_LEVEL);
        total++;

        for (u32 i = 0; i < CATEGORY_COUNT; i++) {
            if (CtrlRemote_TouchBitByArg(COL6_LEVEL + (u8)i) < total) {
                isNewLevel = 0;
                break;
            }
        }

        if (isNewLevel != 0) {
            CtrlRemote_SetSharedBit(COL6_TOTAL_LEVEL, total);
            u32 row = total + 0x14;
            mScene.load(row);
        }

        if (level >= MAX_LEVEL) isFinished = 1;

        if (isNewLevel != 0) {
            mState = STATE_LEVEL_START;
            CUICfManager::queueFadeMenu(0, 0, -1.0f, -1.0f, -1.0f);
        } else if (isFinished != 0) {
            mState = STATE_CATEGORY_REWARD_MESSAGE;
            char* line1 = BdatTouchStringCell("MNU_col6", "name", mCursorRow + 0x72);
            char* line2 = BdatTouchStringCell("MNU_col6", "name", 0x77);
            ml::FixStr<128> text;
            text.format("%s<n>%s", line1, line2);
            openMessage(text.mString);
        } else {
            if (Col6_IsBattleDue()) {
                Col6_ReserveBattle();
                fadeOut();
                return;
            }
            fadeOut();
        }
    }
}

// After the message of the new level: announces its reward. The last level has its own.
void CCol6System::checkLevelReward() {
    if (mMessageWin.isOpened() != 0) {
        closeMessageOnButton();
    } else {
        mState = STATE_LEVEL_REWARD_MESSAGE;
        // Highest level that all four categories have reached.
        u32 reached = 0;
        s32 i = MAX_LEVEL;
        while (i >= 1) {
            s32 level = (s8)i;
            s32 ok = 1;
            for (u32 j = 0; j < CATEGORY_COUNT; j++) {
                if (CtrlRemote_TouchBitByArg(COL6_LEVEL + (u8)j) < level) {
                    ok = 0;
                    break;
                }
            }
            if (ok != 0) {
                reached = (u8)i;
                break;
            }
            i--;
        }
        if (reached != MAX_LEVEL) {
            char* line1 = BdatTouchStringCell("MNU_col6", "name", 0x76);
            char* line2 = BdatTouchStringCell("MNU_col6", "name", 0x77);
            ml::FixStr<128> text;
            text.format("%s<n>%s", line1, line2);
            openMessage(text.mString);
        }
    }
}

void CCol6System::giveLevelReward() {
    if (mMessageWin.isOpened() != 0) {
        closeMessageOnButton();
    } else {
        mState = STATE_LEVEL_REWARD;
        // Highest level that all four categories have reached.
        u32 reached = 0;
        s32 i = MAX_LEVEL;
        while (i >= 1) {
            s32 level = (s8)i;
            s32 ok = 1;
            for (u32 j = 0; j < CATEGORY_COUNT; j++) {
                if (CtrlRemote_TouchBitByArg(COL6_LEVEL + (u8)j) < level) {
                    ok = 0;
                    break;
                }
            }
            if (ok != 0) {
                reached = (u8)i;
                break;
            }
            i--;
        }
        if (reached != MAX_LEVEL) {
            u16 item = BdatGetU16ByTableKey("CL6_rwdlist", "itemID", reached + 5);
            CUIWindowManager::createGetItemMulti(item, 0, 0, 0, 0, 1, 0, 1, 0);
        }
    }
}

// Announces the reward for a category at the last level.
void CCol6System::checkCategoryReward() {
    if (GetItemMulti_IsActiveFlag() != 0) {
        return;
    }

    s32 level = CtrlRemote_TouchBitByArg(COL6_LEVEL + mCursorRow);
    s32 isFinished = 0;
    if (level >= MAX_LEVEL) isFinished = 1;

    if (isFinished != 0) {
        mState = STATE_CATEGORY_REWARD_MESSAGE;
        char* line1 = BdatTouchStringCell("MNU_col6", "name", mCursorRow + 0x72);
        char* line2 = BdatTouchStringCell("MNU_col6", "name", 0x77);
        ml::FixStr<128> text;
        text.format("%s<n>%s", line1, line2);
        openMessage(text.mString);
        return;
    }

    if (Col6_IsBattleDue()) {
        Col6_ReserveBattle();
        fadeOut();
        return;
    }
    fadeOut();
}

// Announces the reward for the whole colony at the last level.
void CCol6System::checkFinalReward() {
    if (GetItemMulti_IsActiveFlag() != 0) {
        return;
    }

    if ((s32)CtrlRemote_TouchBitByArg(COL6_TOTAL_LEVEL) >= MAX_LEVEL) {
        mState = STATE_FINAL_REWARD_MESSAGE;
        char* line1 = BdatTouchStringCell("MNU_col6", "name", 0x76);
        char* line2 = BdatTouchStringCell("MNU_col6", "name", 0x77);
        ml::FixStr<128> text;
        text.format("%s<n>%s", line1, line2);
        openMessage(text.mString);
        return;
    }

    if (Col6_IsBattleDue()) {
        Col6_ReserveBattle();
        fadeOut();
        return;
    }
    fadeOut();
}

CCol6Invite::~CCol6Invite() {}

// Someone moves to the colony: adds their points and people and shows a message.
void CCol6Invite::Init() {
    char* name = BdatGetPtrDirect(cf::CfBdat::spFldNpcListFileData, "name", mNpcId);

    u32 val = CtrlRemote_TouchBitByArg(COL6_POINTS);
    val &= 0xFF;
    val += mPoints;
    CtrlRemote_SetSharedBit(COL6_POINTS, (u8)val);
    val = CtrlRemote_TouchBitByArg(COL6_PEOPLE);
    val &= 0xFF;
    val += mPeople;
    CtrlRemote_SetSharedBit(COL6_PEOPLE, (u8)val);

    char* moved = BdatTouchStringCell("MNU_col6", "name", 0x7e);
    char* pointsLabel = BdatTouchStringCell("MNU_col6", "name", 0x78);
    char* peopleLabel = BdatTouchStringCell("MNU_col6", "name", 0x79);

    ml::FixStr<128> text;
    text.format("%s<n>%s<n>%s +%d<n>%s +%d", name, moved, pointsLabel, mPoints, peopleLabel, mPeople);
    CUIWindowManager::createSystemWindow(text.mString, 0, 0);
}

void CCol6Invite::Term() {
    mIsBlocking = 0;
    sInstance = 0;
}

// Waits until the message has closed. The new points can bring the next battle.
void CCol6Invite::Move() {
    if (SysWinGetSingleton() != 0) {
        return;
    }

    if (Col6_IsBattleDue()) {
        Col6_ReserveBattle();
        mRemoveRequest = 1;
        return;
    }
    mRemoveRequest = 1;
}

CCol6Invite* CCol6Invite::sInstance;

CCol6Invite* CCol6Invite::Create(CProcess* parent, u16 npcId, u8 points, u8 people) {
    if (sInstance != 0) {
        return 0;
    }

    CCol6Invite* obj = new (CWorkThreadSystem::getWorkMem()) CCol6Invite(npcId, points, people);
    sInstance = obj;
    obj->Regist(parent, false);
    return sInstance;
}
