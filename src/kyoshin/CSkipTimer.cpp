#define IWORK_EVENT_INLINE_DTOR
// kyoshin/CSkipTimer - high-level C++ reconstruction.
// Functions are defined in retail .text order.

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

// ============================================================================
// CSkipTimer2
// ============================================================================

CSkipTimer2::CSkipTimer2(void* parent)
    : mParent(parent),
      mField18(nullptr),
      mAnimTransform(nullptr),
      mField20(0),
      mField21(0),
      mField22(0),
      mField23(1),
      mField24(0) {}

CSkipTimer2::~CSkipTimer2() {
    // mMemRegion is destroyed by its own destructor.
}

void CSkipTimer2RebuildLayout(CSkipTimer2* timer) {
    timer->mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000,
                                  "CSkipTimer2", 0);
    Class_8045F858 regionHost(&timer->mMemRegion);
    buildLayout(reinterpret_cast<nw4r::lyt::Layout**>(&timer->mField18),
                  reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(timer->mParent),
                  "mf85_opt00_clock01.brlyt");
    bindLayoutAnimTransform(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18),
                  &timer->mAnimTransform,
                  reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(timer->mParent),
                  "mf85_opt00_clock01_in.brlan");
    CSkipTimer2RebindAnim(timer);
    setLayoutTextBoxFont(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18),
                  "txt_time", (u32)CUICfManager_getPackedFontD8());
    nw4r::lyt::Pane* pane = reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                                ->GetRootPane()
                                ->FindPaneByName("txt_time", true);
    setPaneVisible(pane, 0);
    CSkipTimer2MarkActive(timer);
    timer->mMemRegion.validateHeap();
}

void CSkipTimer2DriveState(CSkipTimer2* timer) {
    if (timer->mField20 == 0) return;
    switch (timer->mField21) {
    case 1: CSkipTimer2OnFwdDone(timer); break;
    case 3: CSkipTimer2OnRewindDone(timer); break;
    case 4: func_8029F6EC(timer); break;
    case 5: CSkipTimer2OnAdvanceEnd(timer); break;
    }
    reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)->Animate(0);
}

void CSkipTimer2Reset(CSkipTimer2* timer) {
    timer->mField20 = 0;
    if (timer->mField18 != 0) {
        if (timer->mField18 != 0) {
            timer->mField18->vf2(1);
        }
        timer->mField18 = 0;
    }
    timer->mMemRegion.deleteRegion();
}

void CSkipTimer2Start(CSkipTimer2* timer, u8 arg) {
    if (timer->mField21 != 0) return;
    timer->mField21 = 1;
    timer->mField24 = arg;
    timer->mField23 = 0;
    nw4r::lyt::Layout* layout = reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18);
    nw4r::lyt::Pane* pane = layout->GetRootPane()->FindPaneByName("txt_time", true);
    setPaneVisible(pane, 1);
    CSkipTimer2SelectSlotPane(timer, timer->mField24);
}

void CSkipTimer2HoldRelease(CSkipTimer2* timer, u8 arg) {
    if (timer->mField21 != 2) return;
    if (arg == timer->mField24) return;
    timer->mField21 = 4;
    timer->mField23 = 0;
    timer->mField24 = arg;
}

void CSkipTimerStampSlotText(CSkipTimer2* timer, int arg1, int arg2) {
    char buf[0x20];
    sprintf(buf, "%d:%02d", arg1, arg2);
    LayoutSetTextBoxText(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18),
                         "txt_time", buf, 0);
}

void CSkipTimer2OnFwdDone(CSkipTimer2* timer) {
    if (advanceAnimTransform(timer->mAnimTransform, 1.0f) != 0) {
        timer->mField21 = 2;
        timer->mField23 = 1;
    }
    nw4r::lyt::Pane* pan52 =
        reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
            ->GetRootPane()->FindPaneByName("nul_all", true);
    reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
        ->GetRootPane()->FindPaneByName("txt_time", true)
        ->SetAlpha(pan52->GetAlpha());
}

void CSkipTimer2OnRewindDone(CSkipTimer2* timer) {
    if (AnimRewindFrame(timer->mAnimTransform, 1.0f) != 0) {
        timer->mField21 = 0;
        timer->mField23 = 1;
        setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                          ->GetRootPane()->FindPaneByName("txt_time", true),
                      0);
    }
    nw4r::lyt::Pane* pan52 =
        reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
            ->GetRootPane()->FindPaneByName("nul_all", true);
    reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
        ->GetRootPane()->FindPaneByName("txt_time", true)
        ->SetAlpha(pan52->GetAlpha());
}

void func_8029F6EC(CSkipTimer2* timer) {
    if (AnimRewindFrame(timer->mAnimTransform, 1.0f) != 0) {
        timer->mField21 = 5;
        CSkipTimer2SelectSlotPane(timer, timer->mField24);
    }
}

void CSkipTimer2OnAdvanceEnd(CSkipTimer2* timer) {
    if (advanceAnimTransform(timer->mAnimTransform, 1.0f) != 0) {
        timer->mField21 = 2;
        timer->mField23 = 1;
    }
}

void CSkipTimer2MarkActive(CSkipTimer2* timer) {
    if (timer->mParent != nullptr) {
        timer->mField22 = 1;
        timer->mField20 = 1;
    }
}

void CSkipTimer2RebindAnim(CSkipTimer2* timer) {
    reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)->UnbindAllAnimation();
    reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)->BindAnimation(timer->mAnimTransform);
    reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)->SetAnimationEnable(timer->mAnimTransform, true);
    reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)->Animate(0);
}

void CSkipTimer2SelectSlotPane(CSkipTimer2* timer, u8 arg) {
    setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                      ->GetRootPane()->FindPaneByName("nul_bg00", true), 0);
    setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                      ->GetRootPane()->FindPaneByName("nul_bg01", true), 0);
    setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                      ->GetRootPane()->FindPaneByName("nul_bg02", true), 0);
    setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                      ->GetRootPane()->FindPaneByName("nul_bg03", true), 0);
    setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                      ->GetRootPane()->FindPaneByName("nul_bg04", true), 0);
    setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                      ->GetRootPane()->FindPaneByName("nul_bg05", true), 0);
    setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                      ->GetRootPane()->FindPaneByName("nul_bg06", true), 0);
    switch (arg) {
    case 1:
        setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                          ->GetRootPane()->FindPaneByName("nul_bg00", true), 1);
        break;
    case 2:
        setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                          ->GetRootPane()->FindPaneByName("nul_bg01", true), 1);
        break;
    case 3:
        setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                          ->GetRootPane()->FindPaneByName("nul_bg02", true), 1);
        break;
    case 4:
        setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                          ->GetRootPane()->FindPaneByName("nul_bg03", true), 1);
        break;
    case 5:
        setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                          ->GetRootPane()->FindPaneByName("nul_bg04", true), 1);
        break;
    case 6:
        setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                          ->GetRootPane()->FindPaneByName("nul_bg05", true), 1);
        break;
    case 7:
        setPaneVisible(reinterpret_cast<nw4r::lyt::Layout*>(timer->mField18)
                          ->GetRootPane()->FindPaneByName("nul_bg06", true), 1);
        break;
    }
}

// ============================================================================
// CSkipTimer
// ============================================================================

CSkipTimer::CSkipTimer()
    : mFileHandle(nullptr),
      mLayout(nullptr),
      mLayout2(nullptr),
      mAnimTransform20(nullptr),
      mAnimTransform24(nullptr),
      mField28(0),
      mField29(0),
      mField2A(0),
      mField2B(1),
      mField2C(0),
      mField2E(0),
      mActive(0),
      mSysWin(0),
      mSkipTimer2(nullptr) {}

CSkipTimer::~CSkipTimer() {}

void CSkipTimer_BeginLoad(CSkipTimer* timer) {
    timer->mFileHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/SkipTimer.arc",
        reinterpret_cast<IWorkEvent*>(timer), 0, 0);
    timer->mSysWin = CSysWin(0);
    timer->mSysWin.loadSystemArc();
    timer->mField2A = 0;
}

void CSkipTimerTick(CSkipTimer* timer) {
    if (timer->mField28 == 0) return;
    switch (timer->mField29) {
    case 1:
        timer->OnFwdGate();
        break;
    case 2:
        timer->ReengageInput();
        break;
    case 3: {
        int action = CSkipTimerMapKeyToAction(timer);
        CSkipTimer2HoldRelease(&timer->mSkipTimer2, static_cast<u8>(action));
        break;
    }
    case 4:
        timer->EndSkip();
        break;
    case 5:
        timer->OnReverseDone();
        break;
    case 6:
        timer->ActivateSkipUI();
        break;
    case 7:
        timer->LockSkipButton();
        break;
    }
    timer->mLayout2->Animate(0);
    CSkipTimer2DriveState(&timer->mSkipTimer2);
    reinterpret_cast<CSysWin*>(&timer->mSysWin)->dispatchPhase();
}

void CSkipTimerDraw(CSkipTimer* timer, nw4r::lyt::DrawInfo* drawInfo) {
    if (timer->mField28 == 0) return;
    drawLayout(timer->mLayout2, drawInfo, 0, 1);
    if (timer->mSkipTimer2.mField20 != 0) {
        drawLayout(reinterpret_cast<nw4r::lyt::Layout*>(timer->mSkipTimer2.mField18),
                   drawInfo, 0, 1);
    }
    reinterpret_cast<CSysWin*>(&timer->mSysWin)->drawLayout(
        reinterpret_cast<nw4r::lyt::DrawInfo*>(drawInfo));
}

void CSkipTimerTeardown(CSkipTimer* timer) {
    closeFileHandle(&timer->mFileHandle);
    nw4r::lyt::Layout* layout = timer->mLayout2;
    timer->mField28 = 0;
    if (layout != 0) {
        delete layout;
        timer->mLayout2 = 0;
    }
    CSkipTimer2Reset(&timer->mSkipTimer2);
    releaseArcResourceAccessor(reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(timer->mLayout));
    timer->mLayout = 0;
    reinterpret_cast<CSysWin*>(&timer->mSysWin)->termLayout();
    timer->mMemRegion.deleteRegion();
}

int CSkipTimerIsReady(CSkipTimer* timer) {
    if (reinterpret_cast<CSysWin*>(&timer->mSysWin)->isReady() != 0) {
        return timer->mField2A;
    }
    return 0;
}

int CSkipTimerGetSkipButton(CSkipTimer* timer) {
    CSkipTimer2* sub = &timer->mSkipTimer2;
    if (sub->mField23 != 0) {
        return timer->mField2B;
    }
    return 0;
}

int isSkipActive(CSkipTimer* timer) {
    return timer->mActive;
}

void CSkipTimerNextKey(CSkipTimer* timer) {
    if (timer->mField29 != 3) return;
    if (reinterpret_cast<CSysWin*>(&timer->mSysWin)->isOpened() != 0) return;
    s16 t = timer->mField2C + 1;
    timer->mField2C = t;
    if (t > 0x17) timer->mField2C = 0;
    CSkipTimer_UpdateSlotFrame(timer);
    playUISound(0x22);
}

void CSkipTimerPrevKey(CSkipTimer* timer) {
    if (timer->mField29 != 3) return;
    if (reinterpret_cast<CSysWin*>(&timer->mSysWin)->isOpened() != 0) return;
    s16 t = timer->mField2C - 1;
    timer->mField2C = t;
    if (t < 0) timer->mField2C = 0x17;
    CSkipTimer_UpdateSlotFrame(timer);
    playUISound(0x22);
}

void CSkipTimerFlagButton(CSkipTimer* timer) {
    if (timer->mField29 != 0) return;
    timer->mField29 = 1;
    timer->mField2B = 0;
}

void CSkipTimerLeaveSkip(CSkipTimer* timer) {
    if (timer->mField29 != 3) return;
    CSkipTimer2* sub = &timer->mSkipTimer2;
    timer->mField29 = 4;
    timer->mField2B = 0;
    sub->mField21 = 3;
    sub->mField23 = 0;
    playUISound(6);
}

void CSkipTimerConfirmSkip(CSkipTimer* timer) {
    if (timer->mField29 != 3) return;
    if (reinterpret_cast<CSysWin*>(&timer->mSysWin)->isOpened() != 0) {
        if (reinterpret_cast<CSysWin*>(&timer->mSysWin)->isActive() == 0) return;
        timer->mField29 = 7;
        timer->mField2B = 0;
        reinterpret_cast<CSysWin*>(&timer->mSysWin)->advancePhase3();
        cf::CfGameManager::func_80086B5C((u32)(u16)timer->mField2C,
                                         (u32)(u16)timer->mField2E, 1);
        if (CMainMenu_GetInstancePtr() != 0) {
            ArtsInfo_SetReadyFlag();
        }
        playUISound(3);
    } else {
        timer->mField29 = 6;
        timer->mField2B = 0;
        char* msg = BdatTouchStringCell("MNU_main", "name", 0x3a);
        reinterpret_cast<CSysWin*>(&timer->mSysWin)->setKindContent(reinterpret_cast<char*>(msg), 0);
        reinterpret_cast<CSysWin*>(&timer->mSysWin)->applyKind(1);
        reinterpret_cast<CSysWin*>(&timer->mSysWin)->openPhase1();
        playUISound(3);
    }
}

void CSkipTimerEngageSkip(CSkipTimer* timer) {
    if (timer->mField29 != 3) return;
    if (reinterpret_cast<CSysWin*>(&timer->mSysWin)->isOpened() != 0) {
        if (reinterpret_cast<CSysWin*>(&timer->mSysWin)->isActive() == 0) return;
        timer->mField29 = 7;
        timer->mField2B = 0;
        reinterpret_cast<CSysWin*>(&timer->mSysWin)->advancePhase3();
        cf::CfGameManager::func_80086B5C((u32)(u16)timer->mField2C,
                                         (u32)(u16)timer->mField2E, 1);
        if (CMainMenu_GetInstancePtr() != 0) {
            ArtsInfo_SetReadyFlag();
        }
        playUISound(3);
    } else {
        timer->mActive = 1;
        playUISound(6);
    }
}

int CSkipTimerIsEngaged(CSkipTimer* timer) {
    if (reinterpret_cast<CSysWin*>(&timer->mSysWin)->isOpened() != 0) {
        return 1;
    }
    return timer->mActive;
}

void CSkipTimer::OnFwdGate() {
    if (advanceAnimTransform(this->mAnimTransform20, 1.0f) != 0) {
        this->mField29 = 2;
        CSkipTimerBindAnim24(this);
        int action = CSkipTimerMapKeyToAction(this);
        CSkipTimer2Start(&this->mSkipTimer2, static_cast<u8>(action));
    }
}

void CSkipTimer::ReengageInput() {
    CSkipTimer2* sub = &this->mSkipTimer2;
    if (sub->mField23 == 0) return;
    this->mField29 = 3;
    this->mField2B = 1;
}

void CSkipTimer::EndSkip() {
    CSkipTimer2* sub = &this->mSkipTimer2;
    if (sub->mField23 == 0) return;
    this->mField29 = 5;
    CSkipTimerBindAnim20(this);
}

void CSkipTimer::OnReverseDone() {
    if (AnimRewindFrame(this->mAnimTransform20, 1.0f) != 0) {
        this->mField29 = 0;
        this->mField2B = 1;
    }
}

void CSkipTimer::ActivateSkipUI() {
    if (reinterpret_cast<CSysWin*>(&this->mSysWin)->isActive() == 0) return;
    this->mField29 = 3;
    this->mField2B = 1;
}

void CSkipTimer::LockSkipButton() {
    if (reinterpret_cast<CSysWin*>(&this->mSysWin)->isActive() == 0) return;
    this->mField2B = 1;
    this->mActive = 1;
}

void CSkipTimerActivateTimer(CSkipTimer* timer) {
    if (timer->mLayout == 0) return;
    CSkipTimerBindAnim24(timer);
    timer->mField2C = 0;
    timer->mField2E = 0;
    CfT_GetPlayClock(reinterpret_cast<u16*>(&timer->mField2C), reinterpret_cast<u16*>(&timer->mField2E));
    timer->mField2E = 0;
    CSkipTimer_UpdateSlotFrame(timer);
    CSkipTimerBindAnim20(timer);
    timer->mField2A = 1;
    timer->mField28 = 1;
}

float sSkipTimerFrameScale = 0.2f; // name-guess: frame step used by CSkipTimer_UpdateSlotFrame
float sSkipTimerFrameOffset; // name-guess: sinit 11.0f*(60.0f*0.2f) frame bias

void CSkipTimer_UpdateSlotFrame(CSkipTimer* timer) {
    float cur;
    int total = (int)timer->mField2C * 0x3c + (int)(s16)timer->mField2E;
    cur = sSkipTimerFrameScale * (float)total + sSkipTimerFrameOffset;
    float max = (float)(u16)timer->mAnimTransform24->GetFrameSize();
    if (cur > max) {
        cur -= max;
    }
    timer->mAnimTransform24->SetFrame(cur);
    timer->mLayout2->Animate(0);
    CSkipTimerStampSlotText(&timer->mSkipTimer2, timer->mField2C, (s16)timer->mField2E);
}

int CSkipTimerMapKeyToAction(CSkipTimer* timer) {
    s16 key = timer->mField2C;
    if (key < 5) return 7;
    if (key == 5) return 1;
    if (key < 10) return 2;
    if (key < 17) return 3;
    if (key == 17) return 4;
    if (key == 18) return 5;
    return 6;
}

void CSkipTimerBindAnim20(CSkipTimer* timer) {
    timer->mLayout2->UnbindAllAnimation();
    timer->mLayout2->BindAnimation(timer->mAnimTransform20);
    timer->mLayout2->SetAnimationEnable(timer->mAnimTransform20, true);
    timer->mLayout2->Animate(0);
}

void CSkipTimerBindAnim24(CSkipTimer* timer) {
    timer->mLayout2->UnbindAllAnimation();
    timer->mLayout2->BindAnimation(timer->mAnimTransform24);
    timer->mLayout2->SetAnimationEnable(timer->mAnimTransform24, true);
    timer->mLayout2->Animate(0);
}

bool CSkipTimer::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(mem2, 0x10000, "CSkipTimer", 0);
        Class_8045F858 memHost(&mMemRegion);
        void* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mLayout = reinterpret_cast<nw4r::lyt::Layout*>(CLibLayout::createArcResourceAccessor());
        reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(mLayout)
            ->Attach(fileData, "arc");
        buildLayout(&mLayout2, reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(mLayout),
                    "mf85_opt00_clock00.brlyt");
        bindLayoutAnimTransform(mLayout2, &mAnimTransform20,
                    reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(mLayout),
                    "mf85_opt00_clock00_in.brlan");
        bindLayoutAnimTransform(mLayout2, &mAnimTransform24,
                    reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(mLayout),
                    "mf85_opt00_clock00_time_all.brlan");
        CSkipTimerBindAnim20(this);

        mSkipTimer2 = CSkipTimer2(mLayout);
        CSkipTimer2RebuildLayout(&mSkipTimer2);
        CSkipTimerActivateTimer(this);
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

extern "C" void sinit_802A07D8() {
    sSkipTimerFrameOffset = 11.0f * (60.0f * sSkipTimerFrameScale);
}
