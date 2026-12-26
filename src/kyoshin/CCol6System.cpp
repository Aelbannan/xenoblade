#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuFade.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/MenuUtil.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CCol6System.hpp"
#include "kyoshin/CCol6Invite.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "monolib/device/CDeviceFile.hpp"

#include <string.h>
#include "monolib/scn/CScnColiHandle.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/CSystemWindow.hpp"

CCol6CheckBat* CCol6CheckBat::sInstance;
CCol6Hint* CCol6Hint::sInstance;
CCol6System* CCol6System::sInstance;
const char* sCol6ArcPath = "menu/jp/Col6Sys.arc";
int sCol6DueBattle = -1; // battle that CCol6CheckBat announces

void CCol6System::clearInstances() {
    CCol6CheckBat::sInstance = nullptr;
    CCol6Hint::sInstance = nullptr;
    sInstance = nullptr;
    sCol6DueBattle = -1;
}

CCol6CheckBat::~CCol6CheckBat() {}

void CCol6CheckBat::Init() {}

void CCol6CheckBat::Term() {
    sInstance = nullptr;
}

// Announces the next battle for the colony: two messages, then its quest window.
void CCol6CheckBat::Move() {
    if (!isMenuEnabled()) {
        return;
    }

    if (sCol6DueBattle >= 0) {
        CUICfManager::setKeepRequestOrder(1);
        char* msg = BdatGetStrByTableKey("MNU_col6", "name", 0x7f);
        CUIWindowManager::createSystemWindow(msg, nullptr, 0);
        msg = BdatGetStrByTableKey("MNU_col6", "name", 0x80);
        CUIWindowManager::createSystemWindow(msg, nullptr, 0);

        CUIWindowManager::createQuestWin(sCol6DueBattle + 0x100, 0, 0);
        sCol6DueBattle = -1;
        CUICfManager::setKeepRequestOrder(0);
        mRemoveRequest = true;
    } else {
        mRemoveRequest = true;
    }
}

CCol6CheckBat* CCol6CheckBat::Create(CProcess* parent) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CCol6CheckBat* obj = new (CWorkThreadSystem::getWorkMem()) CCol6CheckBat();
    sInstance = obj;
    obj->Regist(parent, false);
    return sInstance;
}

CCol6CheckBat::CCol6CheckBat() {
    mFlag70 = 0;
}

bool CCol6System::isBattleDue() {
    u8 need[5] = {15, 35, 55, 75, 95};

    u8 points = getGameFlag(FLAG_COL6_POINTS);

    for (u32 i = 0; i < 5; i++) {
        u8 idx = i;
        if (points >= need[idx] && getGameFlag(FLAG_COL6_BATTLE + idx) == 0) {
            return true;
        }
    }
    return false;
}

// The points a battle costs come back when it is won (CQuestWindow).
void CCol6System::reserveBattle() {
    u8 need[5] = {15, 35, 55, 75, 95};
    s8 cost[5] = {-3, -6, -9, -12, -15};

    s16 points = getGameFlag(FLAG_COL6_POINTS);
    for (s32 i = 0; i < 5; i++) {
        if (points >= need[i] && getGameFlag(FLAG_COL6_BATTLE + i) == 0) {
            sCol6DueBattle = i;
            setGameFlag(FLAG_COL6_BATTLE + i, 1);
            points += cost[i];
            setGameFlag(FLAG_COL6_POINTS, points);
        }
    }
}

CCol6Hint::CCol6Hint(CScn* scene)
    : mScene(scene), mFileHandle(nullptr), mAnimIn(nullptr), mAnimInfoIn(nullptr), mIsLoaded(0), mState(STATE_START),
      mHintCount(0), mCursorRow(0), mTopRow(0), mCursor(nullptr), mScrollBar(0) {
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

    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }

    releaseArcResourceAccessor(mArcAccessor);
    mMemRegion.deleteRegion();
    sInstance = nullptr;
}

void CCol6Hint::Move() {
    if (!isMenuEnabled() || mIsLoaded == 0 || !mScrollBar.isReady()) {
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
            mScrollBar.setRootPaneTranslate(&pos);
        }
        mScrollBar.UpdateThumb(ROWS_PER_PAGE, (u16)mHintCount);
        mScrollBar.requestScrollIn();
        mScrollBar.requestScrollIn();
        break;

    case STATE_LIST_OPENING:
        if (advanceAnimTransform(mAnimInfoIn, 1.0f) == 0) break;
        if (!mScrollBar.isIdle()) break;
        mState = STATE_LIST;
        mCursor.SetVisible(1);
        updateCursor();
        break;

    case STATE_LIST:
        input();
        break;

    case STATE_LIST_CLOSING:
        if (AnimRewindFrame(mAnimInfoIn, 1.0f) == 0) break;
        if (!mScrollBar.isIdle()) break;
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
        mRemoveRequest = true;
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

        u8* data = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);

        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(data, "arc");
        setupLayout();
        mIsLoaded = 1;
        mScene->addRenderCB(this, 0xd, 0);

        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

void CCol6Hint::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled() || mIsLoaded == 0 || !mScrollBar.isReady()) {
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
    if (sInstance != nullptr) {
        return nullptr;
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

    mCursor = CCur18(CUICfManager::getArcResourceAccessor());
    mCursor.initLayout();

    LayoutSetTextBoxFmtValue(mLayout, "txt_title", BdatGetStrByTableKey("MNU_col6", "name", 0x1c), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_help", BdatGetStrByTableKey("MNU_col6", "name", 0xb), nullptr);
    mLayout->GetRootPane()->FindPaneByName("nul_inf01", true)->SetVisible(false);

    BdatHeader* hintList = CBdat::getInstance()->getFP("CL6_hintlist");
    CBdat::getMaxRow(hintList);

    // Rows of CL6_hintlist for the points, the people, the four categories and the
    // total level. The hint of the highest value reached is shown.
    u8 last[7] = {9, 15, 21, 27, 33, 39, 45};
    u8 first[7] = {1, 10, 16, 22, 28, 34, 40};

    mHintCount = 0;
    for (u32 i = 0; i < 7; i++) {
        u32 flag = FLAG_COL6_POINTS + (u8)i;
        u8 lowest;
        u8 row = last[(u8)i];
        lowest = first[(u8)i];
        while (row >= lowest) {
            u8 need = BdatGetU8Direct(hintList, "flag", row);
            if (need <= getGameFlag(flag)) {
                mHintIds[mHintCount++] = row;
                break;
            }
            row--;
        }
    }

    // One hint for every battle that is due.
    for (u32 i = 0; i < 5; i++) {
        if (getGameFlag(FLAG_COL6_BATTLE + (u8)i) == 1) {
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
        char* str = nullptr;
        s32 idx = i + mTopRow;
        s32 hint = mHintIds[idx];
        if (hint == 0) {
            if (mHintIds[idx - 1] != 0) {
                str = BdatGetStrByTableKey("MNU_col6", "name", 5);
            }
        } else {
            str = BdatGetStrByTableKey("CL6_hintlist", "title", hint);
        }
        LayoutSetTextBoxFmtValue(mLayout, paneName, str, nullptr);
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
    if (cf::CfGameManager::isClassicController(-1)) {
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
    if (mConfirmWin.isOpened()) {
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
    mMessageWin.setTexts(text, nullptr);
    mMessageWin.open();
    cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_MAP, 0x134, 0, 0, 1.0f);
}

inline void CCol6System::closeMessageOnButton() {
    if (mMessageWin.isIdle()) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        u32 decide;
        if (cf::CfGameManager::isClassicController(-1)) {
            decide = (pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0;
        } else {
            decide = (pad->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0;
        }
        if (decide != 0) mMessageWin.close();
    }
}

inline void CCol6System::fadeOut() {
    mState = STATE_FADE_OUT;
    CUICfManager::createFadeMenu(CMenuFade::KIND_OUT, CMenuFade::COLOR_BLACK, -1.0f, -1.0f, -1.0f);
}

inline void CCol6System::playMoveStart(CCol6CameraMove& move) {
    cf::CfGameManager::beginCameraKeys(9, 0, 0, 0, nullptr);
    cf::CfGameManager::addCameraKey(0, &move.mStart.mPos, &move.mStart.mRot, 0.0f, 0);
    cf::CfGameManager::endCameraKeys();
}

inline void CCol6System::playMoveEnd(CCol6CameraMove& move) {
    cf::CfGameManager::beginCameraKeys(9, 0, (s32)move.mFrames, move.mKey, nullptr);
    cf::CfGameManager::addCameraKey(move.mFrames, &move.mEnd.mPos, &move.mEnd.mRot, 0.0f, move.mKey);
    cf::CfGameManager::endCameraKeys();
}

// Tells which level the whole colony has reached.
void CCol6System::showLevelMessage() {
    if (cf::CfGameManager::isCameraKeyMoving()) return;
    mState = STATE_LEVEL_MESSAGE;
    u8 level = getGameFlag(FLAG_COL6_TOTAL_LEVEL);
    char* line1 = BdatGetStrByTableKey("MNU_col6", "name", level + 0x67);
    char* line2 = BdatGetStrByTableKey("MNU_col6", "name", level + 0x6c);
    ml::FixStr<128> text;
    text.format("%s<n>%s", line1, line2);
    openMessage(text.mString);
}

// The rebuilding is over once the reward window has closed. Reserves the next battle if
// the new points reach it.
void CCol6System::finishRewards() {
    if (CMenuGetItemMulti::isActive()) return;
    if (isBattleDue()) {
        reserveBattle();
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
    : mScn(scene), mFileHandle(nullptr), mAnimIn(nullptr), mAnimInfoIn(nullptr), mAnimNext(nullptr), mAnimOut(nullptr), mIsLoaded(0),
      mIsScene(0), mSoundId(0), mState(STATE_START), mCursorRow(0), mConfirmRow(0), mCursor(nullptr),
      mConfirmCursor(nullptr), mConfirmWin(0), mMessageWin(0) {}

CCol6System::~CCol6System() {}

void CCol6System::Init() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), sCol6ArcPath, this, 0, 0);

    mConfirmWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
    mConfirmWin.loadSystemArc();
    mMessageWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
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

    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }

    releaseArcResourceAccessor(mArcAccessor);
    mArcAccessor = nullptr;
    mMemRegion.deleteRegion();
    sInstance = nullptr;
}

void CCol6System::Move() {
    if (!isMenuEnabled() || mIsLoaded == 0 || !mConfirmWin.isReady() ||
        !mMessageWin.isReady()) {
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
        mRemoveRequest = true;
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
        mRemoveRequest = true;
        break;

    case STATE_CATEGORY_CLOSING:
        if (AnimRewindFrame(mAnimNext, 1.0f) == 0) break;
        mState = STATE_MENU;
        mCursorRow = 0;
        showCursor(mCursor);
        break;

    case STATE_CONFIRM_OPENING:
        if (!mConfirmWin.isIdle()) break;
        mState = STATE_CONFIRM;
        mConfirmRow = 0;
        showCursor(mConfirmCursor);
        break;

    case STATE_CONFIRM:
        inputConfirm();
        break;

    case STATE_CONFIRM_CLOSING:
        if (!mConfirmWin.isIdle()) break;
        if (mConfirmRow == 0) {
            mState = STATE_REBUILD;
            CUICfManager::createFadeMenu(CMenuFade::KIND_OUT, CMenuFade::COLOR_BLACK, -1.0f, -1.0f, -1.0f);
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
        if (CMenuFade::getInstance() != nullptr) break;
        mSelectNum = 0xff;
        mRemoveRequest = true;
        break;

    case STATE_REBUILD_SOUND:
        if (cf::CfSoundMan::getSlotById(mSoundId) != nullptr) break;
        mState = STATE_REBUILD_MOVE1;
        CUICfManager::createFadeMenu(CMenuFade::KIND_IN, CMenuFade::COLOR_BLACK, -1.0f, -1.0f, -1.0f);
        playMoveStart(mScene.mMove1);
        break;

    case STATE_REBUILD_MOVE1:
        mState = STATE_REBUILD_FADE;
        playMoveEnd(mScene.mMove1);
        break;

    case STATE_REBUILD_FADE:
        if (CMenuFade::getInstance() != nullptr) break;
        mState = STATE_REBUILD_MOVE2;
        break;

    case STATE_REBUILD_MOVE2:
        if (cf::CfGameManager::isCameraKeyMoving()) break;
        mState = STATE_REBUILD_MOVE2_END;
        playMoveStart(mScene.mMove2);
        break;

    case STATE_REBUILD_MOVE2_END:
        if (cf::CfGameManager::isCameraKeyMoving()) break;
        mState = STATE_REBUILD_RESULT;
        playMoveEnd(mScene.mMove2);
        break;

    case STATE_REBUILD_RESULT:
        showResult();
        break;

    case STATE_FADE_OUT:
        {
            CMenuFade* fade = CMenuFade::getInstance();
            if (fade == nullptr) break;
            if (fade->isActive()) break;
        }
        mState = STATE_END;
        CUICfManager::createFadeMenu(CMenuFade::KIND_IN, CMenuFade::COLOR_BLACK, -1.0f, -1.0f, -1.0f);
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
        if (CMenuFade::getInstance() != nullptr) break;
        mState = STATE_LEVEL_MOVE2;
        break;

    case STATE_LEVEL_MOVE2:
        if (cf::CfGameManager::isCameraKeyMoving()) break;
        mState = STATE_LEVEL_MOVE2_END;
        playMoveStart(mScene.mMove2);
        break;

    case STATE_LEVEL_MOVE2_END:
        if (cf::CfGameManager::isCameraKeyMoving()) break;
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
        if (mMessageWin.isOpened()) {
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
        if (mMessageWin.isOpened()) {
            closeMessageOnButton();
        } else {
            mState = STATE_CATEGORY_REWARD;
            BdatGetStrByTableKey("MNU_col6", "name", 0x7c); // the result is not used
            u16 id = BdatGetU16ByTableKey("CL6_rwdlist", "itemID", mCursorRow + 1);
            CUIWindowManager::createGetItemMulti(id, 0, 0, 0, 0, 1, 0, 1, 0);
        }
        break;

    case STATE_CATEGORY_REWARD:
        checkFinalReward();
        break;

    case STATE_FINAL_REWARD_MESSAGE:
        if (mMessageWin.isOpened()) {
            closeMessageOnButton();
        } else {
            mState = STATE_FINAL_REWARD;
            BdatGetStrByTableKey("MNU_col6", "name", 0x7c); // the result is not used
            u16 id = BdatGetU16ByTableKey("CL6_rwdlist", "itemID", 5);
            CUIWindowManager::createGetItemMulti(id, 0, 0, 0, 0, 1, 0, 1, 0);
        }
        break;

    case STATE_FINAL_REWARD:
        finishRewards();
        break;

    case STATE_END_MESSAGE1:
        if (mMessageWin.isOpened()) {
            closeMessageOnButton();
        } else {
            mState = STATE_END_MESSAGE2;
            mMessageWin.setTexts(BdatGetStrByTableKey("MNU_col6", "name", 0x80), nullptr);
            mMessageWin.open();
        }
        break;

    case STATE_END_MESSAGE2:
        if (mMessageWin.isOpened()) {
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

        u8* data = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);

        mArcAccessor = CLibLayout::createArcResourceAccessor();
        mArcAccessor->Attach(data, "arc");
        setupLayout();
        mIsLoaded = 1;
        mScn->addRenderCB(this, 0xd, 0);

        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

void CCol6System::cbRenderBefore(CScn*) {
    if (!isMenuEnabled() || mIsLoaded == 0 ||
        !mConfirmWin.isReady() || !mMessageWin.isReady()) {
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
    if (sInstance != nullptr) {
        return nullptr;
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

    nw4r::ut::PackedFont* font = CUICfManager::getBattleFont02();
    if (font != nullptr) {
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

    mCursor = CCur18(CUICfManager::getArcResourceAccessor());
    mCursor.initLayout();

    mConfirmCursor = CCur18(CUICfManager::getArcResourceAccessor());
    mConfirmCursor.initLayout();

    LayoutSetTextBoxFmtValue(mLayout, "txt_title", BdatGetStrByTableKey("MNU_col6", "name", 0x1c), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_help", BdatGetStrByTableKey("MNU_col6", "name", 0x1), nullptr);

    for (s32 i = 0; i < 3; i++) {
        char buf[0x20];
        sprintf(buf, "txt_%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, buf, BdatGetStrByTableKey("MNU_col6", "name", i + 2), nullptr);
    }

    LayoutSetTextBoxFmtValue(mLayout, "txt_04", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_05", "", nullptr);
    char* helpText = BdatGetStrByTableKey("MNU_col6", "name", 0x1e);
    LayoutSetTextBoxFmtValue(mLayout, "txt_mes", helpText, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sel05", BdatGetStrByTableKey("MNU_col6", "name", 5), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_material", BdatGetStrByTableKey("MNU_col6", "name", 0x43), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_material_01", BdatGetStrByTableKey("MNU_col6", "name", 0x47), nullptr);

    char* levelLabel = BdatGetStrByTableKey("MNU_col6", "name", 0x46);

    for (s32 i = 0; i < 4; i++) {
        u8 paneNo = i + 1;
        u32 level = getGameFlag(FLAG_COL6_LEVEL + i);
        char buf[0x20];
        sprintf(buf, "txt_num%02d", paneNo);
        setLayoutTextBoxNumber(mLayout, buf, level);
        sprintf(buf, "txt_lv%02d", paneNo);
        LayoutSetTextBoxFmtValue(mLayout, buf, levelLabel, nullptr);
        sprintf(buf, "txt_sel%02d", paneNo);
        LayoutSetTextBoxFmtValue(mLayout, buf, BdatGetStrByTableKey("MNU_col6", "name", i + 0x3d), nullptr);
    }

    updateCategory(mCursorRow);

    LayoutSetTextBoxFmtValue(mLayout, "txt_now", BdatGetStrByTableKey("MNU_col6", "name", 0x15), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_now01", BdatGetStrByTableKey("MNU_col6", "name", 0x16), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_now02", BdatGetStrByTableKey("MNU_col6", "help", 0x16), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_now03", BdatGetStrByTableKey("MNU_col6", "name", 0x17), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_now04", BdatGetStrByTableKey("MNU_col6", "help", 0x17), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_now05", BdatGetStrByTableKey("MNU_col6", "name", 0x18), nullptr);

    updateSummary();
}

// Points and room for people, and whether a battle is due.
void CCol6System::updateSummary() {
    setLayoutTextBoxNumber(mLayout, "txt_now_val01", getGameFlag(FLAG_COL6_POINTS));
    setLayoutTextBoxNumber(mLayout, "txt_now_val02", getGameFlag(FLAG_COL6_PEOPLE));

    s32 row = 0x1a;
    for (u32 i = 0; i < 5; i++) {
        u8 idx = i;
        if ((s32)getGameFlag(FLAG_COL6_BATTLE + idx) == 1) {
            row = 0x19;
            break;
        }
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_now06", BdatGetStrByTableKey("MNU_col6", "name", row), nullptr);
}

// Shows the levels, and what the next level of `category` costs next to what the player
// has. A category at the last level and the "back" row cost nothing.
void CCol6System::updateCategory(s32 category) {
    char* name;
    for (s32 i = 0; i < CATEGORY_COUNT; i++) {
        u32 level = getGameFlag(FLAG_COL6_LEVEL + i);
        char paneName[0x20];
        sprintf(paneName, "txt_num%02d", i + 1);
        setLayoutTextBoxNumber(mLayout, paneName, level);
    }

    if (category < CATEGORY_COUNT) {
        s32 row = getGameFlag(FLAG_COL6_LEVEL + category);
        char* comment = BdatGetStrByTableKey("MNU_col6", "help", row + category * 6 + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, "txt_comment", comment, nullptr);

        if (row < MAX_LEVEL) {
            int cost = row + category * MAX_LEVEL;
            row = cost + 1;
            setLayoutTextBoxNumber(mLayout, "txt_gold01",
                                   BdatGetU16ByTableKey("CL6_materiallist", "money", row) * 100);
            LayoutSetTextBoxFmtValue(mLayout, "txt_gold00", BdatGetStrByTableKey("MNU_item", "name", 3), nullptr);
            setLayoutTextBoxNumber(mLayout, "txt_gold01_01", CItemBlock::getMoney());
            LayoutSetTextBoxFmtValue(mLayout, "txt_gold00_01", BdatGetStrByTableKey("MNU_item", "name", 3), nullptr);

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
                    LayoutSetTextBoxFmtValue(mLayout, namePane, name, nullptr);
                    setLayoutTextBoxNumber(mLayout, needPane, need);
                    setLayoutTextBoxNumber(mLayout, ownedPane, CItemBlock::countItem(item));
                } else {
                    LayoutSetTextBoxFmtValue(mLayout, namePane, "", nullptr);
                    LayoutSetTextBoxFmtValue(mLayout, needPane, "", nullptr);
                    LayoutSetTextBoxFmtValue(mLayout, ownedPane, "", nullptr);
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
                LayoutSetTextBoxFmtValue(mLayout, namePane, "", nullptr);
                LayoutSetTextBoxFmtValue(mLayout, needPane, "", nullptr);
                LayoutSetTextBoxFmtValue(mLayout, ownedPane, "", nullptr);
            }
        }
    } else {
        LayoutSetTextBoxFmtValue(mLayout, "txt_comment", "", nullptr);
        clearMoney();
        for (s32 i = 0; i < MATERIAL_COUNT; i++) {
            u8 number = (i + 1);
            char namePane[0x20];
            sprintf(namePane, "txt_material%02d", number);
            char needPane[0x20];
            sprintf(needPane, "txt_mat_val%02d", number);
            char ownedPane[0x20];
            sprintf(ownedPane, "txt_mat_val%02d_01", number);
            LayoutSetTextBoxFmtValue(mLayout, namePane, "", nullptr);
            LayoutSetTextBoxFmtValue(mLayout, needPane, "", nullptr);
            LayoutSetTextBoxFmtValue(mLayout, ownedPane, "", nullptr);
        }
    }
}

void CCol6System::clearMoney() {
    LayoutSetTextBoxFmtValue(mLayout, "txt_gold00", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_gold01", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_gold00_01", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_gold01_01", "", nullptr);
}

// Takes the money and the materials for the next level of `category`.
void CCol6System::payMaterials(s32 category) {
    if (category >= CATEGORY_COUNT) return;
    s32 level = getGameFlag(FLAG_COL6_LEVEL + category);
    if (level >= MAX_LEVEL) return;
    s32 row = category * MAX_LEVEL;
    row = level + row + 1;
    int money = BdatGetU16ByTableKey("CL6_materiallist", "money", row);
    CItemBlock::setMoney(CItemBlock::getMoney() - money * 100);

    for (s32 i = 0; i < MATERIAL_COUNT; i++) {
        u8 number = (i + 1);
        char column[0x20];
        sprintf(column, "material%d", number);
        int id = BdatGetU16ByTableKey("CL6_materiallist", column, row);
        if (id == 0) continue;
        char countColumn[0x20];
        sprintf(countColumn, "number%d", number);
        int need = BdatGetU8ByTableKey("CL6_materiallist", countColumn, row);
        CItemData* item = CItemBlock::findItem(id);
        if (item == nullptr) continue;
        s32 count = CItemBlock::countItem(id);
        if (count == need) {
            item->getImpl()->clear(item);
        } else {
            item->initItem(id, count - need);
        }
    }
}

// Whether the player has everything for the next level of the category under the cursor.
bool CCol6System::canPayMaterials() {
    u8 level = getGameFlag(FLAG_COL6_LEVEL + mCursorRow);
    u16 money = BdatGetU16ByTableKey("CL6_materiallist", "money", level + mCursorRow * 5 + 1);
    if (CItemBlock::getMoney() < money * 100) {
        return false;
    }

    for (s32 i = 0; i < MATERIAL_COUNT; i++) {
        u8 number = (i + 1);
        char column[0x20];
        sprintf(column, "material%d", number);
        int id = BdatGetU16ByTableKey("CL6_materiallist", column, level + mCursorRow * 5 + 1);
        if (id == 0) continue;
        char countColumn[0x20];
        sprintf(countColumn, "number%d", number);
        u8 need = BdatGetU8ByTableKey("CL6_materiallist", countColumn, level + mCursorRow * 5 + 1);
        if (CItemBlock::findItem(id) == nullptr) return false;
        if ((s32)CItemBlock::countItem(id) < need) return false;
    }
    return true;
}

// name-guess: readButtons. The buttons of the menus here, for either controller.
static inline void readButtons(int& up, int& down, int& decide, int& cancel) {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1)) {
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
}

// First menu: rebuild, the list of hints or leave.
void CCol6System::inputMenu() {
    int decide, cancel, up, down;
    readButtons(up, down, decide, cancel);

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
    int decide, cancel, up, down;
    readButtons(up, down, decide, cancel);

    if (decide) {
        if (mCursorRow == CATEGORY_COUNT) {
            mState = STATE_CATEGORY_CLOSING;
            mLayout->SetAnimationEnable(mAnimIn, 0);
            mLayout->SetAnimationEnable(mAnimInfoIn, 0);
            mLayout->SetAnimationEnable(mAnimOut, 0);
            mLayout->SetAnimationEnable(mAnimNext, 1);
            mCursor.SetVisible(0);
            playUISound(3);
        } else if (getGameFlag(FLAG_COL6_LEVEL + mCursorRow) < MAX_LEVEL) {
            if (canPayMaterials()) {
                char* text = BdatGetStrByTableKey("MNU_col6", "name", mCursorRow + 0x48);
                char* yes = BdatGetStrByTableKey("MNU_col6", "name", 7);
                char* no = BdatGetStrByTableKey("MNU_col6", "name", 8);
                mConfirmWin.setTexts(text, nullptr);
                mConfirmWin.setAnswers(yes, no);
                mConfirmWin.setButtonHelp(0);
                mConfirmWin.open();
                mCursor.SetVisible(1);
                mState = STATE_CONFIRM_OPENING;
                playUISound(3);
            } else {
                playUISound(5);
            }
        } else {
            mMessageWin.setTexts(BdatGetStrByTableKey("MNU_col6", "name", 0xc), nullptr);
            mMessageWin.setButtonHelp(1);
            mMessageWin.open();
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
    int decide, cancel, up, down;
    readButtons(up, down, decide, cancel);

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
        mConfirmWin.close();
        playUISound(3);
    } else if (cancel) {
        mState = STATE_CONFIRM_CLOSING;
        mConfirmRow = 1;
        mConfirmCursor.SetVisible(0);
        mConfirmWin.close();
        playUISound(6);
    }
}

// Shows or hides a part of the colony: the model, its collision and its map areas.
static inline void showColonyPart(cf::CfObjectMap* map, int id) {
    CTaskLOD::showLOD(id);
    getScnHandle()->enableVolume(id);
    map->mMpf.showPart(id);
}

static inline void hideColonyPart(cf::CfObjectMap* map, int id) {
    CTaskLOD::hideLOD(id);
    getScnHandle()->disableVolume(id);
    map->mMpf.hidePart(id);
}

// Raises the category under the cursor by a level while the screen is black: points,
// people, the parts of the colony on the map and the flags that go with the level.
void CCol6System::rebuild() {
    u32 people;
    CMenuFade* fade = CMenuFade::getInstance();
    if (fade == nullptr) return;
    if (fade->isActive()) return;

    u32 level = getGameFlag(FLAG_COL6_LEVEL + mCursorRow);
    setGameFlag(FLAG_COL6_LEVEL + mCursorRow, level + 1);
    u32 row = level + mCursorRow * 5 + 1;
    u32 points = BdatGetU8ByTableKey("CL6_uplist", "rev_LV", row);
    u32 total = getGameFlag(FLAG_COL6_POINTS);
    total += points;
    setGameFlag(FLAG_COL6_POINTS, total);
    people = BdatGetU8ByTableKey("CL6_uplist", "rev_people", row);
    u32 totalPeople = getGameFlag(FLAG_COL6_PEOPLE);
    totalPeople += people;
    setGameFlag(FLAG_COL6_PEOPLE, totalPeople);

    // The new level of the category, and the parts that come and go with it.
    cf::CfObjectMap* map = cf::CfGameManager::getMap();
    if (map != nullptr) {
        u8 part = level + ((u8)mCursorRow + 1) * 10 + 1;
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
        if (getGameFlag(FLAG_SCENARIO) >= 0x16e) {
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

        if (CTaskLOD::isLODVisible(0x2d)) {
            hideColonyPart(map, 0x50);
        }
        if (CTaskLOD::isLODVisible(0xe)) {
            hideColonyPart(map, 0x51);
        }
        if (CTaskLOD::isLODVisible(0x2a)) {
            hideColonyPart(map, 0x52);
        }
        if (CTaskLOD::isLODVisible(0x22)) {
            hideColonyPart(map, 0x53);
        }
        if (CTaskLOD::isLODVisible(0x23)) {
            hideColonyPart(map, 0x54);
        }
        if (CTaskLOD::isLODVisible(0x3e)) {
            hideColonyPart(map, 0x55);
        }
        if (CTaskLOD::isLODVisible(0x2d)) {
            hideColonyPart(map, 0x57);
        }
        if (CTaskLOD::isLODVisible(0x2d)) {
            hideColonyPart(map, 0x58);
        }
        if (CTaskLOD::isLODVisible(0xe)) {
            hideColonyPart(map, 0x59);
        }
        if (CTaskLOD::isLODVisible(0xb)) {
            hideColonyPart(map, 0x5b);
        }
        if (CTaskLOD::isLODVisible(0x15)) {
            hideColonyPart(map, 0x5c);
        }
        if (CTaskLOD::isLODVisible(0xc)) {
            hideColonyPart(map, 0x5d);
        }
        if (CTaskLOD::isLODVisible(0xd)) {
            hideColonyPart(map, 0x5e);
        }
        if (CTaskLOD::isLODVisible(0xe)) {
            hideColonyPart(map, 0x5f);
        }
        if (CTaskLOD::isLODVisible(0x2c)) {
            hideColonyPart(map, 0x60);
        }
        if (CTaskLOD::isLODVisible(0xf)) {
            hideColonyPart(map, 0x61);
        }
        if (CTaskLOD::isLODVisible(0x19)) {
            hideColonyPart(map, 0x62);
        }
    }

    u8 effectFlag = BdatGetU8ByTableKey("CL6_uplist", "rev_effflag1", row);
    u8 selectFlag = BdatGetU8ByTableKey("CL6_uplist", "rev_selflag", row);
    if (effectFlag != 0) setGameFlag(effectFlag + FLAG_MAP_EFFECT, 1);
    if (selectFlag != 0) setGameFlag(selectFlag + FLAG_SELECT, 1);
    u16 questFlag = BdatGetU16ByTableKey("CL6_uplist", "rev_qstflag", row);
    if (questFlag != 0) setGameFlag(questFlag + FLAG_QUEST, QUEST_STATE_CLOSED);
    u16 sound = BdatGetU16ByTableKey("CL6_uplist", "rev_sound", row);
    mSoundId = cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_MAP, sound, 0, 0, 1.0f);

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
    if (cf::CfGameManager::isCameraKeyMoving()) {
        return;
    }

    mState = STATE_REBUILD_MESSAGE;
    u32 level = getGameFlag(FLAG_COL6_LEVEL + mCursorRow);
    u32 firstRow = mCursorRow * 5;
    u32 row = firstRow + level;
    u32 points = BdatGetU8ByTableKey("CL6_uplist", "rev_LV", row);
    u32 people = BdatGetU8ByTableKey("CL6_uplist", "rev_people", row);

    char* category = BdatGetStrByTableKey("MNU_col6", "name", mCursorRow + 0x4e);
    char* result = BdatGetStrByTableKey("MNU_col6", "name", mCursorRow * 5 + 0x53 + level);
    char* pointsLabel = BdatGetStrByTableKey("MNU_col6", "name", 0x78);
    char* peopleLabel = BdatGetStrByTableKey("MNU_col6", "name", 0x79);

    ml::FixStr<256> text;
    text.format("%s<n>%s<n>%s +%d<n>%s +%d", category, result, pointsLabel, points, peopleLabel, people);
    mMessageWin.setTexts(text.mString, nullptr);
    mMessageWin.setButtonHelp(1);
    mMessageWin.open();
    cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_MAP, 0x134, 0, 0, 1.0f);
}

// Scene for the new level of the whole colony, once the screen is black.
void CCol6System::startLevelScene() {
    CMenuFade* fade = CMenuFade::getInstance();
    if (fade == nullptr) {
        return;
    }
    if (fade->isActive()) {
        return;
    }

    mState = STATE_LEVEL_MOVE1;
    CUICfManager::createFadeMenu(CMenuFade::KIND_IN, CMenuFade::COLOR_BLACK, -1.0f, -1.0f, -1.0f);
    playMoveStart(mScene.mMove1);

    u8 level = getGameFlag(FLAG_COL6_TOTAL_LEVEL);
    s32 row = level + 0x14;
    cf::CfObjectMap* map = cf::CfGameManager::getMap();
    if (map != nullptr) {
        u8 part = (level + 0x32);
        showColonyPart(map, part);
    }

    u8 effectFlag = BdatGetU8ByTableKey("CL6_uplist", "rev_effflag1", row);
    u8 selectFlag = BdatGetU8ByTableKey("CL6_uplist", "rev_selflag", row);
    if (effectFlag != 0) {
        setGameFlag(effectFlag + FLAG_MAP_EFFECT, 1);
    }
    if (selectFlag != 0) {
        setGameFlag(selectFlag + FLAG_SELECT, 1);
    }
}

// After the message of the rebuilding: the colony gains a level when all four categories
// have reached it. Otherwise a finished category gives its reward.
void CCol6System::checkLevel() {
    if (mMessageWin.isOpened()) {
        closeMessageOnButton();
    } else {
        s32 level = getGameFlag(FLAG_COL6_LEVEL + mCursorRow);
        s32 isNewLevel = 1;
        s32 isFinished = 0;
        u8 total = getGameFlag(FLAG_COL6_TOTAL_LEVEL);
        total++;

        for (u32 i = 0; i < CATEGORY_COUNT; i++) {
            if (getGameFlag(FLAG_COL6_LEVEL + (u8)i) < total) {
                isNewLevel = 0;
                break;
            }
        }

        if (isNewLevel != 0) {
            setGameFlag(FLAG_COL6_TOTAL_LEVEL, total);
            u32 row = total + 0x14;
            mScene.load(row);
        }

        if (level >= MAX_LEVEL) isFinished = 1;

        if (isNewLevel != 0) {
            mState = STATE_LEVEL_START;
            CUICfManager::createFadeMenu(CMenuFade::KIND_OUT, CMenuFade::COLOR_BLACK, -1.0f, -1.0f, -1.0f);
        } else if (isFinished != 0) {
            mState = STATE_CATEGORY_REWARD_MESSAGE;
            char* line1 = BdatGetStrByTableKey("MNU_col6", "name", mCursorRow + 0x72);
            char* line2 = BdatGetStrByTableKey("MNU_col6", "name", 0x77);
            ml::FixStr<128> text;
            text.format("%s<n>%s", line1, line2);
            openMessage(text.mString);
        } else {
            if (isBattleDue()) {
                reserveBattle();
                fadeOut();
                return;
            }
            fadeOut();
        }
    }
}

// After the message of the new level: announces its reward. The last level has its own.
void CCol6System::checkLevelReward() {
    if (mMessageWin.isOpened()) {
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
                if (getGameFlag(FLAG_COL6_LEVEL + (u8)j) < level) {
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
            char* line1 = BdatGetStrByTableKey("MNU_col6", "name", 0x76);
            char* line2 = BdatGetStrByTableKey("MNU_col6", "name", 0x77);
            ml::FixStr<128> text;
            text.format("%s<n>%s", line1, line2);
            openMessage(text.mString);
        }
    }
}

void CCol6System::giveLevelReward() {
    if (mMessageWin.isOpened()) {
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
                if (getGameFlag(FLAG_COL6_LEVEL + (u8)j) < level) {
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
    if (CMenuGetItemMulti::isActive()) {
        return;
    }

    s32 level = getGameFlag(FLAG_COL6_LEVEL + mCursorRow);
    s32 isFinished = 0;
    if (level >= MAX_LEVEL) isFinished = 1;

    if (isFinished != 0) {
        mState = STATE_CATEGORY_REWARD_MESSAGE;
        char* line1 = BdatGetStrByTableKey("MNU_col6", "name", mCursorRow + 0x72);
        char* line2 = BdatGetStrByTableKey("MNU_col6", "name", 0x77);
        ml::FixStr<128> text;
        text.format("%s<n>%s", line1, line2);
        openMessage(text.mString);
        return;
    }

    if (isBattleDue()) {
        reserveBattle();
        fadeOut();
        return;
    }
    fadeOut();
}

// Announces the reward for the whole colony at the last level.
void CCol6System::checkFinalReward() {
    if (CMenuGetItemMulti::isActive()) {
        return;
    }

    if ((s32)getGameFlag(FLAG_COL6_TOTAL_LEVEL) >= MAX_LEVEL) {
        mState = STATE_FINAL_REWARD_MESSAGE;
        char* line1 = BdatGetStrByTableKey("MNU_col6", "name", 0x76);
        char* line2 = BdatGetStrByTableKey("MNU_col6", "name", 0x77);
        ml::FixStr<128> text;
        text.format("%s<n>%s", line1, line2);
        openMessage(text.mString);
        return;
    }

    if (isBattleDue()) {
        reserveBattle();
        fadeOut();
        return;
    }
    fadeOut();
}

CCol6Invite::~CCol6Invite() {}

// Someone moves to the colony: adds their points and people and shows a message.
void CCol6Invite::Init() {
    char* name = BdatGetStrDirect(cf::CfBdat::spFldNpcListFileData, "name", mNpcId);

    u32 sum = getGameFlag(FLAG_COL6_POINTS);
    sum &= 0xFF;
    sum += mPoints;
    setGameFlag(FLAG_COL6_POINTS, (u8)sum);
    sum = getGameFlag(FLAG_COL6_PEOPLE);
    sum &= 0xFF;
    sum += mPeople;
    setGameFlag(FLAG_COL6_PEOPLE, (u8)sum);

    char* moved = BdatGetStrByTableKey("MNU_col6", "name", 0x7e);
    char* pointsLabel = BdatGetStrByTableKey("MNU_col6", "name", 0x78);
    char* peopleLabel = BdatGetStrByTableKey("MNU_col6", "name", 0x79);

    ml::FixStr<128> text;
    text.format("%s<n>%s<n>%s +%d<n>%s +%d", name, moved, pointsLabel, mPoints, peopleLabel, mPeople);
    CUIWindowManager::createSystemWindow(text.mString, nullptr, 0);
}

void CCol6Invite::Term() {
    mIsBlocking = false;
    sInstance = nullptr;
}

// Waits until the message has closed. The new points can bring the next battle.
void CCol6Invite::Move() {
    if (CSystemWindow::getInstance() != nullptr) {
        return;
    }

    if (CCol6System::isBattleDue()) {
        CCol6System::reserveBattle();
        mRemoveRequest = true;
        return;
    }
    mRemoveRequest = true;
}

CCol6Invite* CCol6Invite::sInstance;

CCol6Invite* CCol6Invite::Create(CProcess* parent, u16 npcId, u8 points, u8 people) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CCol6Invite* obj = new (CWorkThreadSystem::getWorkMem()) CCol6Invite(npcId, points, people);
    sInstance = obj;
    obj->Regist(parent, false);
    return sInstance;
}
