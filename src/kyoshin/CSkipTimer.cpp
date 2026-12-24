#include "kyoshin/CSkipTimer.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFile.hpp"

#include <cstdio>
#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/CMainMenu.hpp"

#include "kyoshin/CUICfManager_Res.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// ============================================================================
// CSkipTimer2
// ============================================================================

CSkipTimer2::CSkipTimer2(nw4r::lyt::ArcResourceAccessor* accessor)
    : mAccessor(accessor),
      mLayout(nullptr),
      mAnim(nullptr),
      mVisible(0),
      mState(STATE_CLOSED),
      mReady(0),
      mIdle(1),
      mPicture(0) {}

CSkipTimer2::~CSkipTimer2() {}

void CSkipTimer2::init() {
    mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000, "CSkipTimer2", 0);
    Class_8045F858 regionHost(&mMemRegion);
    buildLayout(&mLayout, mAccessor, "mf85_opt00_clock01.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnim, mAccessor, "mf85_opt00_clock01_in.brlan");
    bindAnim();
    setLayoutTextBoxFont(mLayout, "txt_time", CUICfManager_getPackedFontD8());
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("txt_time", true);
    pane->SetVisible(false);
    setReady();
    mMemRegion.validateHeap();
}

void CSkipTimer2::update() {
    if (mVisible == 0) return;
    switch (mState) {
    case STATE_OPENING: updateOpening(); break;
    case STATE_CLOSING: updateClosing(); break;
    case STATE_PICTURE_OUT: updatePictureOut(); break;
    case STATE_PICTURE_IN: updatePictureIn(); break;
    }
    mLayout->Animate(0);
}

void CSkipTimer2::term() {
    mVisible = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    mMemRegion.deleteRegion();
}

void CSkipTimer2::open(u8 picture) {
    if (mState != STATE_CLOSED) return;
    mState = STATE_OPENING;
    mPicture = picture;
    mIdle = 0;
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("txt_time", true);
    pane->SetVisible(true);
    showPicture(mPicture);
}

void CSkipTimer2::changePicture(u8 picture) {
    if (mState != STATE_OPEN) return;
    if (picture == mPicture) return;
    mState = STATE_PICTURE_OUT;
    mIdle = 0;
    mPicture = picture;
}

void CSkipTimer2::setTimeText(int hour, int minute) {
    int h = hour;
    int m = minute;
    char buf[0x20];
    sprintf(buf, "%d:%02d", h, m);
    LayoutSetTextBoxText(mLayout, "txt_time", buf, 0);
}

void CSkipTimer2::updateOpening() {
    if (advanceAnimTransform(mAnim, 1.0f) != 0) {
        mState = STATE_OPEN;
        mIdle = 1;
    }
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_all", true);
    mLayout->GetRootPane()->FindPaneByName("txt_time", true)->SetAlpha(pane->GetAlpha());
}

void CSkipTimer2::updateClosing() {
    if (AnimRewindFrame(mAnim, 1.0f) != 0) {
        mState = STATE_CLOSED;
        mIdle = 1;
        mLayout->GetRootPane()->FindPaneByName("txt_time", true)->SetVisible(false);
    }
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_all", true);
    mLayout->GetRootPane()->FindPaneByName("txt_time", true)->SetAlpha(pane->GetAlpha());
}

void CSkipTimer2::updatePictureOut() {
    if (AnimRewindFrame(mAnim, 1.0f) != 0) {
        mState = STATE_PICTURE_IN;
        showPicture(mPicture);
    }
}

void CSkipTimer2::updatePictureIn() {
    if (advanceAnimTransform(mAnim, 1.0f) != 0) {
        mState = STATE_OPEN;
        mIdle = 1;
    }
}

void CSkipTimer2::setReady() {
    if (mAccessor != nullptr) {
        mReady = 1;
        mVisible = 1;
    }
}

void CSkipTimer2::bindAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnim);
    mLayout->SetAnimationEnable(mAnim, true);
    mLayout->Animate(0);
}

void CSkipTimer2::showPicture(u8 picture) {
    mLayout->GetRootPane()->FindPaneByName("nul_bg00", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("nul_bg01", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("nul_bg02", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("nul_bg03", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("nul_bg04", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("nul_bg05", true)->SetVisible(false);
    mLayout->GetRootPane()->FindPaneByName("nul_bg06", true)->SetVisible(false);
    switch (picture) {
    case 1:
        mLayout->GetRootPane()->FindPaneByName("nul_bg00", true)->SetVisible(true);
        break;
    case 2:
        mLayout->GetRootPane()->FindPaneByName("nul_bg01", true)->SetVisible(true);
        break;
    case 3:
        mLayout->GetRootPane()->FindPaneByName("nul_bg02", true)->SetVisible(true);
        break;
    case 4:
        mLayout->GetRootPane()->FindPaneByName("nul_bg03", true)->SetVisible(true);
        break;
    case 5:
        mLayout->GetRootPane()->FindPaneByName("nul_bg04", true)->SetVisible(true);
        break;
    case 6:
        mLayout->GetRootPane()->FindPaneByName("nul_bg05", true)->SetVisible(true);
        break;
    case 7:
        mLayout->GetRootPane()->FindPaneByName("nul_bg06", true)->SetVisible(true);
        break;
    }
}

// ============================================================================
// CSkipTimer
// ============================================================================

CSkipTimer::CSkipTimer()
    : mFileHandle(nullptr),
      mAccessor(nullptr),
      mLayout(nullptr),
      mOpenAnim(nullptr),
      mClockAnim(nullptr),
      mVisible(0),
      mState(STATE_CLOSED),
      mReady(0),
      mIdle(1),
      mHour(0),
      mMinute(0),
      mDone(0),
      mSysWin(0),
      mSkipTimer2(nullptr) {}

CSkipTimer::~CSkipTimer() {}

void CSkipTimer::load() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "menu/jp/SkipTimer.arc",
                                        this, 0, 0);
    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);
    mSysWin.loadSystemArc();
    mReady = 0;
}

void CSkipTimer::update() {
    if (mVisible == 0) return;
    switch (mState) {
    case STATE_OPENING:
        updateOpening();
        break;
    case STATE_OPENING_PICTURE:
        updateOpeningPicture();
        break;
    case STATE_SELECT: {
        int picture = getPicture();
        mSkipTimer2.changePicture(static_cast<u8>(picture));
        break;
    }
    case STATE_CLOSING_PICTURE:
        updateClosingPicture();
        break;
    case STATE_CLOSING:
        updateClosing();
        break;
    case STATE_OPENING_WINDOW:
        updateOpeningWindow();
        break;
    case STATE_CLOSING_WINDOW:
        updateClosingWindow();
        break;
    }
    mLayout->Animate(0);
    mSkipTimer2.update();
    mSysWin.dispatchPhase();
}

void CSkipTimer::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mVisible == 0) return;
    drawLayout(mLayout, drawInfo, 0, 1);
    if (mSkipTimer2.mVisible != 0) {
        drawLayout(mSkipTimer2.mLayout, drawInfo, 0, 1);
    }
    mSysWin.drawLayout(drawInfo);
}

void CSkipTimer::term() {
    closeFileHandle(&mFileHandle);
    nw4r::lyt::Layout* layout = mLayout;
    mVisible = 0;
    if (layout != nullptr) {
        delete layout;
        mLayout = nullptr;
    }
    mSkipTimer2.term();
    releaseArcResourceAccessor(mAccessor);
    mAccessor = nullptr;
    mSysWin.termLayout();
    mMemRegion.deleteRegion();
}

int CSkipTimer::isReady() {
    if (mSysWin.isReady() != 0) {
        return mReady;
    }
    return 0;
}

int CSkipTimer::isIdle() {
    if (mSkipTimer2.mIdle != 0) {
        return mIdle;
    }
    return 0;
}

int CSkipTimer::isDone() {
    return mDone;
}

void CSkipTimer::nextHour() {
    if (mState != STATE_SELECT) return;
    if (mSysWin.isOpened() != 0) return;
    s16 hour = mHour + 1;
    mHour = hour;
    if (hour > 23) mHour = 0;
    updateClock();
    playUISound(0x22);
}

void CSkipTimer::prevHour() {
    if (mState != STATE_SELECT) return;
    if (mSysWin.isOpened() != 0) return;
    s16 hour = mHour - 1;
    mHour = hour;
    if (hour < 0) mHour = 23;
    updateClock();
    playUISound(0x22);
}

void CSkipTimer::open() {
    if (mState != STATE_CLOSED) return;
    mState = STATE_OPENING;
    mIdle = 0;
}

void CSkipTimer::close() {
    if (mState != STATE_SELECT) return;
    mState = STATE_CLOSING_PICTURE;
    mIdle = 0;
    mSkipTimer2.mState = CSkipTimer2::STATE_CLOSING;
    mSkipTimer2.mIdle = 0;
    playUISound(6);
}

void CSkipTimer::confirm() {
    if (mState != STATE_SELECT) return;
    if (mSysWin.isOpened() != 0) {
        if (mSysWin.isActive() == 0) return;
        mState = STATE_CLOSING_WINDOW;
        mIdle = 0;
        mSysWin.advancePhase3();
        cf::CfGameManager::func_80086B5C(static_cast<u16>(mHour),
                                         static_cast<u16>(mMinute), 1);
        CMainMenu* mainMenu = CMainMenu_GetInstancePtr();
        if (mainMenu != nullptr) {
            mainMenu->requestClose();
        }
        playUISound(3);
    } else {
        mState = STATE_OPENING_WINDOW;
        mIdle = 0;
        char* msg = BdatTouchStringCell("MNU_main", "name", 0x3a);
        mSysWin.setKindContent(msg, 0);
        mSysWin.applyKind(1);
        mSysWin.openPhase1();
        playUISound(3);
    }
}

void CSkipTimer::cancel() {
    if (mState != STATE_SELECT) return;
    if (mSysWin.isOpened() != 0) {
        if (mSysWin.isActive() == 0) return;
        mState = STATE_CLOSING_WINDOW;
        mIdle = 0;
        mSysWin.advancePhase3();
        cf::CfGameManager::func_80086B5C(static_cast<u16>(mHour),
                                         static_cast<u16>(mMinute), 1);
        CMainMenu* mainMenu = CMainMenu_GetInstancePtr();
        if (mainMenu != nullptr) {
            mainMenu->requestClose();
        }
        playUISound(3);
    } else {
        mDone = 1;
        playUISound(6);
    }
}

int CSkipTimer::isBusy() {
    if (mSysWin.isOpened() != 0) {
        return 1;
    }
    return mDone;
}

void CSkipTimer::updateOpening() {
    if (advanceAnimTransform(mOpenAnim, 1.0f) != 0) {
        mState = STATE_OPENING_PICTURE;
        bindClockAnim();
        int picture = getPicture();
        mSkipTimer2.open(static_cast<u8>(picture));
    }
}

void CSkipTimer::updateOpeningPicture() {
    if (mSkipTimer2.mIdle == 0) return;
    mState = STATE_SELECT;
    mIdle = 1;
}

void CSkipTimer::updateClosingPicture() {
    if (mSkipTimer2.mIdle == 0) return;
    mState = STATE_CLOSING;
    bindOpenAnim();
}

void CSkipTimer::updateClosing() {
    if (AnimRewindFrame(mOpenAnim, 1.0f) != 0) {
        mState = STATE_CLOSED;
        mIdle = 1;
    }
}

void CSkipTimer::updateOpeningWindow() {
    if (mSysWin.isActive() == 0) return;
    mState = STATE_SELECT;
    mIdle = 1;
}

void CSkipTimer::updateClosingWindow() {
    if (mSysWin.isActive() == 0) return;
    mIdle = 1;
    mDone = 1;
}

void CSkipTimer::start() {
    if (mAccessor == nullptr) return;
    bindClockAnim();
    mHour = 0;
    mMinute = 0;
    CfT_GetPlayClock(reinterpret_cast<u16*>(&mHour), reinterpret_cast<u16*>(&mMinute));
    mMinute = 0;
    updateClock();
    bindOpenAnim();
    mReady = 1;
    mVisible = 1;
}

float sClockFramesPerMinute = 0.2f;
float sClockFrameOffset = 11.0f * (60.0f * sClockFramesPerMinute); // frame 0 is 13:00

void CSkipTimer::updateClock() {
    float frame;
    int minutes = mHour * 60 + mMinute;
    frame = sClockFramesPerMinute * minutes + sClockFrameOffset;
    float frameCount = mClockAnim->GetFrameSize();
    if (frame > frameCount) {
        frame -= frameCount;
    }
    mClockAnim->SetFrame(frame);
    mLayout->Animate(0);
    mSkipTimer2.setTimeText(mHour, mMinute);
}

int CSkipTimer::getPicture() {
    s16 hour = mHour;
    if (hour < 5) return 7;
    if (hour == 5) return 1;
    if (hour < 10) return 2;
    if (hour < 17) return 3;
    if (hour == 17) return 4;
    if (hour == 18) return 5;
    return 6;
}

void CSkipTimer::bindOpenAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mOpenAnim);
    mLayout->SetAnimationEnable(mOpenAnim, true);
    mLayout->Animate(0);
}

void CSkipTimer::bindClockAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mClockAnim);
    mLayout->SetAnimationEnable(mClockAnim, true);
    mLayout->Animate(0);
}

bool CSkipTimer::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000, "CSkipTimer", 0);
        Class_8045F858 memHost(&mMemRegion);
        void* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(fileData, "arc");
        buildLayout(&mLayout, mAccessor, "mf85_opt00_clock00.brlyt");
        bindLayoutAnimTransform(mLayout, &mOpenAnim, mAccessor, "mf85_opt00_clock00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mClockAnim,
                    mAccessor,
                    "mf85_opt00_clock00_time_all.brlan");
        bindOpenAnim();

        mSkipTimer2 = CSkipTimer2(mAccessor);
        mSkipTimer2.init();
        start();
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

