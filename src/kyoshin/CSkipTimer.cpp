#include "kyoshin/CSkipTimer.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFile.hpp"

#include <cstdio>
#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/CMainMenu.hpp"

#include <types.h>
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

CSkipTimer2::CSkipTimer2(nw4r::lyt::ArcResourceAccessor* accessor)
    : mAccessor(accessor),
      mLayout(nullptr),
      mAnim(nullptr),
      mVisible(0),
      mState(STATE_CLOSED),
      mReady(false),
      mIdle(true),
      mPicture(0) {}

CSkipTimer2::~CSkipTimer2() {}

void CSkipTimer2::init() {
    mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000, "CSkipTimer2", 0);
    CLayoutRegionScope regionHost(&mMemRegion);
    buildLayout(&mLayout, mAccessor, "mf85_opt00_clock01.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnim, mAccessor, "mf85_opt00_clock01_in.brlan");
    bindAnim();
    setLayoutTextBoxFont(mLayout, "txt_time", CUICfManager::getBattleFont03());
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
    mIdle = false;
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("txt_time", true);
    pane->SetVisible(true);
    showPicture(mPicture);
}

void CSkipTimer2::changePicture(u8 picture) {
    if (mState != STATE_OPEN) return;
    if (picture == mPicture) return;
    mState = STATE_PICTURE_OUT;
    mIdle = false;
    mPicture = picture;
}

void CSkipTimer2::setTimeText(int hour, int minute) {
    int h = hour;
    int m = minute;
    char buf[0x20];
    sprintf(buf, "%d:%02d", h, m);
    LayoutSetTextBoxText(mLayout, "txt_time", buf, nullptr);
}

void CSkipTimer2::updateOpening() {
    if (advanceAnimTransform(mAnim, 1.0f) != 0) {
        mState = STATE_OPEN;
        mIdle = true;
    }
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_all", true);
    mLayout->GetRootPane()->FindPaneByName("txt_time", true)->SetAlpha(pane->GetAlpha());
}

void CSkipTimer2::updateClosing() {
    if (AnimRewindFrame(mAnim, 1.0f) != 0) {
        mState = STATE_CLOSED;
        mIdle = true;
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
        mIdle = true;
    }
}

void CSkipTimer2::setReady() {
    if (mAccessor != nullptr) {
        mReady = true;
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

CSkipTimer::CSkipTimer()
    : mFileHandle(nullptr),
      mAccessor(nullptr),
      mLayout(nullptr),
      mOpenAnim(nullptr),
      mClockAnim(nullptr),
      mVisible(0),
      mState(STATE_CLOSED),
      mReady(false),
      mIdle(true),
      mHour(0),
      mMinute(0),
      mDone(false),
      mSysWin(0),
      mSkipTimer2(nullptr) {}

CSkipTimer::~CSkipTimer() {}

void CSkipTimer::load() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), "menu/jp/SkipTimer.arc",
                                        this, 0, 0);
    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
    mSysWin.loadSystemArc();
    mReady = false;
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
    mVisible = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    mSkipTimer2.term();
    releaseArcResourceAccessor(mAccessor);
    mAccessor = nullptr;
    mSysWin.termLayout();
    mMemRegion.deleteRegion();
}

bool CSkipTimer::isReady() {
    if (mSysWin.isReady()) {
        return mReady;
    }
    return false;
}

bool CSkipTimer::isIdle() {
    if (mSkipTimer2.mIdle) {
        return mIdle;
    }
    return false;
}

bool CSkipTimer::isDone() {
    return mDone;
}

void CSkipTimer::nextHour() {
    if (mState != STATE_SELECT) return;
    if (mSysWin.isOpened()) return;
    if (++mHour > 23) mHour = 0;
    updateClock();
    playUISound(0x22);
}

void CSkipTimer::prevHour() {
    if (mState != STATE_SELECT) return;
    if (mSysWin.isOpened()) return;
    if (--mHour < 0) mHour = 23;
    updateClock();
    playUISound(0x22);
}

void CSkipTimer::open() {
    if (mState != STATE_CLOSED) return;
    mState = STATE_OPENING;
    mIdle = false;
}

void CSkipTimer::close() {
    if (mState != STATE_SELECT) return;
    mState = STATE_CLOSING_PICTURE;
    mIdle = false;
    mSkipTimer2.mState = CSkipTimer2::STATE_CLOSING;
    mSkipTimer2.mIdle = false;
    playUISound(6);
}

void CSkipTimer::confirm() {
    if (mState != STATE_SELECT) return;
    if (mSysWin.isOpened()) {
        if (!mSysWin.isIdle()) return;
        mState = STATE_CLOSING_WINDOW;
        mIdle = false;
        mSysWin.close();
        cf::CfGameManager::setClock(static_cast<u16>(mHour),
                                         static_cast<u16>(mMinute), 1);
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != nullptr) {
            mainMenu->requestClose();
        }
        playUISound(3);
    } else {
        mState = STATE_OPENING_WINDOW;
        mIdle = false;
        char* msg = BdatGetStrByTableKey("MNU_main", "name", 0x3a);
        mSysWin.setTexts(msg, nullptr);
        mSysWin.setButtonHelp(1);
        mSysWin.open();
        playUISound(3);
    }
}

void CSkipTimer::cancel() {
    if (mState != STATE_SELECT) return;
    if (mSysWin.isOpened()) {
        if (!mSysWin.isIdle()) return;
        mState = STATE_CLOSING_WINDOW;
        mIdle = false;
        mSysWin.close();
        cf::CfGameManager::setClock(static_cast<u16>(mHour),
                                         static_cast<u16>(mMinute), 1);
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != nullptr) {
            mainMenu->requestClose();
        }
        playUISound(3);
    } else {
        mDone = true;
        playUISound(6);
    }
}

bool CSkipTimer::isBusy() {
    if (mSysWin.isOpened()) {
        return true;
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
    if (!mSkipTimer2.mIdle) return;
    mState = STATE_SELECT;
    mIdle = true;
}

void CSkipTimer::updateClosingPicture() {
    if (!mSkipTimer2.mIdle) return;
    mState = STATE_CLOSING;
    bindOpenAnim();
}

void CSkipTimer::updateClosing() {
    if (AnimRewindFrame(mOpenAnim, 1.0f) != 0) {
        mState = STATE_CLOSED;
        mIdle = true;
    }
}

void CSkipTimer::updateOpeningWindow() {
    if (!mSysWin.isIdle()) return;
    mState = STATE_SELECT;
    mIdle = true;
}

void CSkipTimer::updateClosingWindow() {
    if (!mSysWin.isIdle()) return;
    mIdle = true;
    mDone = true;
}

void CSkipTimer::start() {
    if (mAccessor == nullptr) return;
    bindClockAnim();
    mHour = 0;
    mMinute = 0;
    getPlayClock(reinterpret_cast<u16*>(&mHour), reinterpret_cast<u16*>(&mMinute));
    mMinute = 0;
    updateClock();
    bindOpenAnim();
    mReady = true;
    mVisible = 1;
}

float sClockFramesPerMinute = 0.2f;
float sClockFrameOffset = 11.0f * (60.0f * sClockFramesPerMinute); // frame 0 is 13:00

void CSkipTimer::updateClock() {
    int minutes = mHour * 60 + mMinute;
    float frame = sClockFramesPerMinute * minutes + sClockFrameOffset;
    float frameCount = mClockAnim->GetFrameSize();
    if (frame > frameCount) {
        frame -= frameCount;
    }
    mClockAnim->SetFrame(frame);
    mLayout->Animate(0);
    mSkipTimer2.setTimeText(mHour, mMinute);
}

// Number of the picture for the chosen hour: 1 at five, 2 until ten, 3 until five in the afternoon, 4 and 5 for the two
// hours after it, 6 until midnight and 7 until five.
int CSkipTimer::getPicture() {
    if (mHour < 5) return 7;
    if (mHour == 5) return 1;
    if (mHour < 10) return 2;
    if (mHour < 17) return 3;
    if (mHour == 17) return 4;
    if (mHour == 18) return 5;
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
        CLayoutRegionScope memHost(&mMemRegion);
        u8* fileData = mFileHandle->getData();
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

