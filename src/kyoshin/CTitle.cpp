#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/CTitle.hpp"
#include "kyoshin/code_80135FDC.hpp" // buildLayout / bindLayoutAnimTransform layout+anim builders

#include "kyoshin/cf/CfGameManager.hpp" // cf::CfGameManager::getPlayer
#include "kyoshin/CTaskGame.hpp" // ITitleMenu
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/lib/CLibLayout.hpp"   // CLibLayout::createArcResourceAccessor
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"  // CEventFile::mFileHandle

#include <nw4r/math.h>
#include <stdio.h>
#include "kyoshin/CSysWin.hpp" // ScalePaneWorldPos cursor-position helper
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/cf/CfNandManager.hpp"

void (CTitleLogo::*CTitleLogo::sStateFuncs[4])() = {
    &CTitleLogo::stepClosed,
    &CTitleLogo::stepIn,
    &CTitleLogo::stepLoop,
    &CTitleLogo::stepOut,
};
void (CTitleMenu::*CTitleMenu::sStateFuncs[7])() = {
    &CTitleMenu::stepClosed,
    &CTitleMenu::stepAnyKeyIn,
    &CTitleMenu::stepAnyKey,
    &CTitleMenu::stepAnyKeyOn,
    &CTitleMenu::stepIn,
    &CTitleMenu::stepLoop,
    &CTitleMenu::stepOut,
};
void (CTitle::*CTitle::sStateFuncs[7])() = {
    &CTitle::stepClosed,
    &CTitle::stepAnyKeyIn,
    &CTitle::stepAnyKey,
    &CTitle::stepAnyKeyOn,
    &CTitle::stepIn,
    &CTitle::stepSelect,
    &CTitle::stepOut,
};

// The live title screen, for the callback of the save data check. name-guess
static CTitle* sCurrentTitle;

CTitleLogo::CTitleLogo() {
    mArcResAcc = 0;
    mpLayout = 0;
    mAnimIn = 0;
    mAnimLoop = 0;
    mAnimOut = 0;
    mActive = 0;
    mIdle = 1;
    mState = LOGO_STATE_CLOSED;
}

CTitleLogo::~CTitleLogo() {}

void CTitleLogo::build(nw4r::lyt::ArcResourceAccessor* arcResAcc) {
    mArcResAcc = arcResAcc;
    buildLayout(&mpLayout, mArcResAcc, "mf99_title00.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf99_title00_in.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimLoop, mArcResAcc, "mf99_title00_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimOut, mArcResAcc, "mf99_title00_out.brlan");
    mpLayout->UnbindAllAnimation();
}

void CTitleLogo::update() {
    if (mpLayout == 0 || mActive == 0) {
        return;
    }
    (this->*CTitleLogo::sStateFuncs[mState])();
    mpLayout->Animate(0);
}
void CTitleLogo::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mpLayout == 0 || mActive == 0) {
        return;
    }
    drawLayout(
        mpLayout, drawInfo, 0, 1);
}

void CTitleLogo::release() {
    if (mpLayout != NULL) {
        delete mpLayout;
        mpLayout = NULL;
    }
}

void CTitleLogo::beginOpen() {
    if (mState == LOGO_STATE_CLOSED) {
        mState = LOGO_STATE_IN;
        bindInAnim();
        mActive = 1;
        mIdle = 0;
    }
}

void CTitleLogo::beginClose() {
    if (mState == LOGO_STATE_LOOP) {
        mState = LOGO_STATE_OUT;
        bindOutAnim();
        mIdle = 0;
    }
}

// Jumps to the end of the in animation.
void CTitleLogo::skipIn() {
    if (mState == LOGO_STATE_IN) {
        mAnimIn->SetFrame((float)mAnimIn->GetFrameSize() - 1.0f);
        mpLayout->Animate(0);
        mState = LOGO_STATE_LOOP;
        bindLoopAnim();
        mIdle = 1;
    }
}

void CTitleLogo::stepClosed() {}

void CTitleLogo::stepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f)) {
        mState = LOGO_STATE_LOOP;
        this->bindLoopAnim();
        mIdle = 1;
    }
}


void CTitleLogo::stepLoop() { advanceAnimTransform(mAnimLoop, 1.0f); }

void CTitleLogo::stepOut() {
    if (advanceAnimTransform(mAnimOut, 1.0f) != 0) {
        mState = LOGO_STATE_CLOSED;
        this->bindInAnim();
        mActive = 0;
        mIdle = 1;
    }
}

void CTitleLogo::bindInAnim() {
    mpLayout->UnbindAnimation(mAnimOut);
    mpLayout->BindAnimation(mAnimIn);
    mpLayout->SetAnimationEnable(mAnimIn, true);
    mAnimIn->SetFrame(0.0f);
    mpLayout->Animate(0);
}

void CTitleLogo::bindLoopAnim() {
    mpLayout->UnbindAnimation(mAnimIn);
    mpLayout->BindAnimation(mAnimLoop);
    mpLayout->SetAnimationEnable(mAnimLoop, true);
    mAnimLoop->SetFrame(0.0f);
    mpLayout->Animate(0);
}

void CTitleLogo::bindOutAnim() {
    mpLayout->UnbindAnimation(mAnimLoop);
    mpLayout->BindAnimation(mAnimOut);
    mpLayout->SetAnimationEnable(mAnimOut, true);
    mAnimOut->SetFrame(0.0f);
    mpLayout->Animate(0);
}

CTitleMenu::CTitleMenu() {
    mArcResAcc = 0;
    mpLayout = 0;
    mAnimAnyKeyIn = 0;
    mAnimAnyKeyLoop = 0;
    mAnimAnyKeyOn = 0;
    mAnimIn = 0;
    mAnimLoop = 0;
    mAnimOut = 0;
    mActive = 0;
    mIdle = 1;
    mState = MENU_STATE_CLOSED;
}

CTitleMenu::~CTitleMenu() {}

// The second entry is grey when bit 30 of gmPauseFlags is set.
void CTitleMenu::build(nw4r::lyt::ArcResourceAccessor* arcResAcc) {
    mArcResAcc = arcResAcc;
    buildLayout(&mpLayout, mArcResAcc, "mf99_title01.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimAnyKeyIn, mArcResAcc, "mf99_title01_anykey_in.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimAnyKeyLoop, mArcResAcc, "mf99_title01_anykey_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimAnyKeyOn, mArcResAcc, "mf99_title01_anykey_on.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf99_title01_in.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimLoop, mArcResAcc, "mf99_title01_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimOut, mArcResAcc, "mf99_title01_out.brlan");
    mpLayout->UnbindAllAnimation();
    if ((gmPauseFlags & 0x40000000) != 0) {
        PaneMatSetTevColorsByName(mpLayout, "pic_menu01_00",
            &static_cast<const GXColorS10&>(CColorS10(0x80, 0x80, 0x80, 0x00)),
            &static_cast<const GXColorS10&>(CColorS10(0x80, 0x80, 0x80, 0xff)));
    }
}

void CTitleMenu::update() {
    if (mpLayout == 0 || mActive == 0) {
        return;
    }
    (this->*CTitleMenu::sStateFuncs[mState])();
    mpLayout->Animate(0);
}

void CTitleMenu::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mpLayout == 0 || mActive == 0) {
        return;
    }
    drawLayout(
        mpLayout, drawInfo, 0, 1);
}

void CTitleMenu::release() {
    if (mpLayout == NULL) {
        return;
    }
    delete mpLayout;
    mpLayout = NULL;
}

void CTitleMenu::beginAnyKey() {
    if (mState == MENU_STATE_CLOSED) {
        mState = MENU_STATE_ANY_KEY_IN;
        bindAnyKeyInAnim();
        mActive = 1;
        mIdle = 0;
    }
}

void CTitleMenu::decideAnyKey() {
    if (mState == MENU_STATE_ANY_KEY) {
        mState = MENU_STATE_ANY_KEY_ON;
        bindAnyKeyOnAnim();
        mIdle = 0;
    }
}

void CTitleMenu::beginOpen() {
    if (mState != MENU_STATE_ANY_KEY_ON)
        return;
    mState = MENU_STATE_IN;
    bindInAnim();
    mActive = 1;
    mIdle = 0;
}

void CTitleMenu::beginClose() {
    if (mState == MENU_STATE_LOOP) {
        mState = MENU_STATE_OUT;
        bindOutAnim();
        mIdle = 0;
    }
}

nw4r::math::VEC3 CTitleMenu::calcCursorPos(u8 val) {
    char buf[0x28];
    sprintf(buf, "nul_menu%02d", val);
    nw4r::lyt::Pane* pPaneA = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pPaneB = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(pPaneA, pPaneB, mpLayout->GetRootPane());
    return pos;
}

// Jumps to the end of the in animation.
void CTitleMenu::skipIn() {
    if (mState == MENU_STATE_IN) {
        mAnimIn->SetFrame((float)mAnimIn->GetFrameSize() - 1.0f);
        mpLayout->Animate(0);
        mState = MENU_STATE_LOOP;
        bindLoopAnim();
        mIdle = 1;
    }
}

void CTitleMenu::stepClosed() {}

void CTitleMenu::stepAnyKeyIn() {
    if (advanceAnimTransform(mAnimAnyKeyIn, 1.0f)) {
        mState = MENU_STATE_ANY_KEY;
        bindAnyKeyLoopAnim();
        mIdle = 1;
    }
}

void CTitleMenu::stepAnyKey() { advanceAnimTransform(mAnimAnyKeyLoop, 1.0f); }

void CTitleMenu::stepAnyKeyOn() {
    if (advanceAnimTransform(mAnimAnyKeyOn, 1.0f) != 0) {
        mActive = 0;
        mIdle = 1;
    }
}

void CTitleMenu::stepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f)) {
        mState = MENU_STATE_LOOP;
        this->bindLoopAnim();
        mIdle = 1;
    }
}

void CTitleMenu::stepLoop() { advanceAnimTransform(mAnimLoop, 1.0f); }

void CTitleMenu::stepOut() {
    if (advanceAnimTransform(mAnimOut, 1.0f) != 0) {
        mState = MENU_STATE_CLOSED;
        this->bindInAnim();
        mActive = 0;
        mIdle = 1;
    }
}

void CTitleMenu::bindAnyKeyInAnim() {
    mpLayout->UnbindAnimation(mAnimOut);
    mpLayout->BindAnimation(mAnimAnyKeyIn);
    mpLayout->SetAnimationEnable(mAnimAnyKeyIn, true);
    mAnimAnyKeyIn->SetFrame(0.0f);
    mpLayout->Animate(0);
}

void CTitleMenu::bindAnyKeyLoopAnim() {
    this->mpLayout->UnbindAnimation(this->mAnimAnyKeyIn);
    this->mpLayout->BindAnimation(this->mAnimAnyKeyLoop);
    this->mpLayout->SetAnimationEnable(this->mAnimAnyKeyLoop, true);
    this->mAnimAnyKeyLoop->SetFrame(0.0f);
    this->mpLayout->Animate(0);
}

void CTitleMenu::bindAnyKeyOnAnim() {
    mpLayout->UnbindAnimation(mAnimAnyKeyLoop);
    mpLayout->BindAnimation(mAnimAnyKeyOn);
    mpLayout->SetAnimationEnable(mAnimAnyKeyOn, true);
    mAnimAnyKeyOn->SetFrame(0.0f);
    mpLayout->Animate();
}

void CTitleMenu::bindInAnim() {
    mpLayout->UnbindAnimation(mAnimAnyKeyOn);
    mpLayout->BindAnimation(mAnimIn);
    mpLayout->SetAnimationEnable(mAnimIn, true);
    mAnimIn->SetFrame(0.0f);
    mpLayout->Animate();
}

void CTitleMenu::bindLoopAnim() {
    mpLayout->UnbindAnimation(mAnimIn);
    mpLayout->BindAnimation(mAnimLoop);
    mpLayout->SetAnimationEnable(mAnimLoop, true);
    mAnimLoop->SetFrame(0.0f);
    mpLayout->Animate(0);
}

void CTitleMenu::bindOutAnim() {
    mpLayout->UnbindAnimation(mAnimLoop);
    mpLayout->BindAnimation(mAnimOut);
    mpLayout->SetAnimationEnable(mAnimOut, true);
    mAnimOut->SetFrame(0.0f);
    mpLayout->Animate(0);
}

CTitle::CTitle()
    : mArcFile(0), mArcResAcc(0), mLoaded(1), mpAction(0), mState(TITLE_STATE_CLOSED),
      mCursor(-1), mCur(0) {}

CTitle::~CTitle() {}

void CTitle::startLoad() {
    mArcFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "menu/jp/Title.arc", this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mArcFile);
    if (cf::CfNandManager::queueSlotHeaders(CTitle::onFileEvent) == 0) {
        mCursor = 0;
    }
    mLoaded = 0;
    sCurrentTitle = this;
}

void CTitle::update() {
    (this->*CTitle::sStateFuncs[mState])();
    mLogo.update();
    mMenu.update();
    mCur.Update();
}

void CTitle::draw(nw4r::lyt::DrawInfo* drawInfo) {
    mLogo.draw(drawInfo);
    mMenu.draw(drawInfo);
    mCur.DrawLayout(drawInfo);
}

void CTitle::teardown() {
    closeFileHandle(&mArcFile);
    mLogo.release();
    mMenu.release();
    mCur.cleanup();
    releaseArcResourceAccessor(mArcResAcc);
    mArcResAcc = 0;
    mMemRegion.deleteRegion();
    sCurrentTitle = 0;
}

int CTitle::isLoadDone() {
    int r = 0;
    if (mLoaded != 0 && mCursor != -1) {
        r = 1;
    }
    return r;
}

int CTitle::isIdle() {
    int r = 0;
    if (mLogo.mIdle != 0 && mMenu.mIdle != 0) {
        r = 1;
    }
    return r;
}

void CTitle::beginOpen() {
    if (mState != TITLE_STATE_CLOSED) return;
    mState = TITLE_STATE_ANY_KEY_IN;
    mMenu.beginAnyKey();
}

void CTitle::beginClose() {
    if (mState == TITLE_STATE_SELECT) {
        mState = TITLE_STATE_OUT;
        mLogo.beginClose();
        mMenu.beginClose();
        mCur.SetVisible(0);
    }
}

void CTitle::decideAnyKey() {
    if (mState != TITLE_STATE_ANY_KEY) return;
    mState = TITLE_STATE_ANY_KEY_ON;
    mMenu.decideAnyKey();
}

void CTitle::moveCursorUp() {
    if (mState == TITLE_STATE_SELECT) {
        mCursor = mCursor - 1;
        if (mCursor < 0) {
            mCursor = 2;
        }
        nw4r::math::VEC3 pos = mMenu.calcCursorPos(mCursor);
        mCur.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

void CTitle::moveCursorDown() {
    if (mState == TITLE_STATE_SELECT) {
        mCursor = mCursor + 1;
        if (mCursor >= 3) {
            mCursor = 0;
        }
        nw4r::math::VEC3 pos = mMenu.calcCursorPos(mCursor);
        mCur.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

// Tells the chosen entry to the owner; returns 1 for the first one.
int CTitle::confirmSelection() {
    if (mState != TITLE_STATE_SELECT) {
        return 0;
    }
    mpAction->onTitleMenuSelect(mCursor);
    int result = 0;
    if (mCursor == 1 && (gmPauseFlags & 0x40000000) != 0) {
        result = 1;
    }
    if (result != 0) {
        playUISound(5);
    } else {
        playUISound(4);
    }
    return mCursor == 0;
}

void CTitle::skipIn() {
    mLogo.skipIn();
    mMenu.skipIn();
}

void CTitle::stepClosed() {}

void CTitle::stepAnyKeyIn() {
    if (mMenu.mIdle == 0) {
        return;
    }
    mState = TITLE_STATE_ANY_KEY;
}

void CTitle::stepAnyKey() {}

void CTitle::stepAnyKeyOn() {
    if (mMenu.mIdle != 0) {
        mState = TITLE_STATE_IN;
        mLogo.beginOpen();
        mMenu.beginOpen();
    }
}

void CTitle::stepIn() {
    if (mLogo.mIdle != 0 && mMenu.mIdle != 0) {
        mState = TITLE_STATE_SELECT;
        mCur.SetVisible(1);
        nw4r::math::VEC3 pos = mMenu.calcCursorPos(mCursor);
        mCur.setRootPaneTranslate(&pos);
    }
}

void CTitle::stepSelect() {}

void CTitle::stepOut() {
    if (mLogo.mIdle == 0) return;
    if (mMenu.mIdle == 0) return;
    mState = TITLE_STATE_CLOSED;
}

void CTitle::onFileEvent(u32 type, u32 slot, u32 ok, s32 result, void* payload) {
    CTitle* p = sCurrentTitle;
    if (p) p->mCursor = ok;
}

bool CTitle::OnFileEvent(CEventFile* pEventFile) {
    if (mArcFile == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000,
                                "CTitle", 1);
        CLayoutRegionScope regionGuard(&mMemRegion);
        void* fileData = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(fileData, "arc");
        mLogo.build(mArcResAcc);
        mMenu.build(mArcResAcc);
        mCur = CCur18(mArcResAcc);
        mCur.initLayout();
        mLoaded = 1;
        mArcFile = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
