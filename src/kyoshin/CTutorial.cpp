
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/CTutorial.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// The MNU_ttrl table. name-guess
BdatHeader* gTutorialBdatTable;

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include <nw4r/lyt.h>

#include <functions.hpp>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager.hpp"

CTutorial::CTutorial(u8 tutorialId, u8 loadsBdat) {
    mArcFile = nullptr;
    mBdatFile = nullptr;
    mTexArcFile = nullptr;
    mArcResAcc = nullptr;
    mTexArcResAcc = nullptr;
    mpLayout = nullptr;
    mAnimIn = nullptr;
    mAnimInfoIn = nullptr;
    mLoaded = 0;
    mState = TUTORIAL_STATE_IDLE;
    mReady = false;
    mIdle = true;
    mTutorialId = tutorialId;
    mEffectRes = nullptr;
    mPage = 0;
    mPageCount = 0;
    mFinished = false;
    mLoadsBdat = loadsBdat;
}

CTutorial::~CTutorial() {}

void CTutorial::load() {
    mArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/Tutorial.arc",
        this, 0, 0);
    char buf[0x40];
    if (mLoadsBdat != 0) {
        sprintf(buf, "/common/jp/bdat_menu_ttrl.bin");
        mBdatFile = CDeviceFile::readFile(
            mtl::MemManager::getHandleMEM2(), buf,
            this, 0, 0);
    }
    if (cf::CfGameManager::isClassicController(-1)) {
        sprintf(buf, "menu/jp/tpl/c_ttrl_%03d.arc", mTutorialId);
    } else {
        sprintf(buf, "menu/jp/tpl/r_ttrl_%03d.arc", mTutorialId);
    }
    mTexArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), buf,
        this, 0, 0);
    mReady = false;
}

void CTutorial::update() {
    if (mLoaded == 0) {
        return;
    }
    switch (mState) {
    case TUTORIAL_STATE_IN:
        stepIn();
        break;
    case TUTORIAL_STATE_INFO_IN:
        stepInfoIn();
        break;
    case TUTORIAL_STATE_INFO_OUT:
        stepInfoOut();
        break;
    case TUTORIAL_STATE_OUT:
        stepOut();
        break;
    default:
        break;
    }
    mpLayout->Animate(0);
}

void CTutorial::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded != 0) {
        drawLayout(mpLayout, drawInfo, 0, 1);
    }
}

void CTutorial::teardown() {
    CDeviceVI::waitForDrawDone();
    if (mLoadsBdat != 0) {
        CBdat::clearEntry(4);
    }
    closeFileHandle(&mArcFile);
    closeFileHandle(&mBdatFile);
    closeFileHandle(&mTexArcFile);
    mLoaded = 0;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mArcResAcc = nullptr;
    releaseArcResourceAccessor(mTexArcResAcc);
    mTexArcResAcc = nullptr;
    if (mEffectRes != nullptr) {
        mtl::MemManager::deallocate(mEffectRes);
        mEffectRes = nullptr;
    }
    gTutorialBdatTable = nullptr;
    mMemRegion.deleteRegion();
    mTexMemRegion.deleteRegion();
}

bool CTutorial::isReady() { return mReady; }
bool CTutorial::isIdle() { return mIdle; }
bool CTutorial::isFinished() { return mFinished; }

void CTutorial::beginOpen() {
    if (mState == TUTORIAL_STATE_IDLE) {
        mState = TUTORIAL_STATE_IN;
        mIdle = false;
        playUISound(8);
    }
}

void CTutorial::beginClose() {
    if (mState == TUTORIAL_STATE_OPEN) {
        mState = TUTORIAL_STATE_INFO_OUT;
        mIdle = false;
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mpLayout->Animate(0);
        playUISound(9);
    }
}

void CTutorial::nextPage() {
    if (mPage == mPageCount - 1) {
        mFinished = true;
        return;
    }
    mPage = mPage + 1;
    if ((s8)(u8)(mPage) >= mPageCount) {
        mPage = mPageCount - 1;
    }
    refreshPage();
    playUISound(8);
}

void CTutorial::prevPage() {
    if (mPage != 0)
        playUISound(8);
    mPage--;
    if (mPage < 0)
        mPage = 0;
    refreshPage();
}

u8 CTutorial::getPageKind() {
    if (mPage == mPageCount - 1) {
        if (mPageCount == 1) {
            return PAGE_ONLY;
        }
        return PAGE_LAST;
    }
    return mPage != 0; // PAGE_FIRST or PAGE_MIDDLE
}

void CTutorial::stepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = TUTORIAL_STATE_INFO_IN;
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimInfoIn, true);
        mpLayout->Animate(0);
    }
}

void CTutorial::stepInfoIn() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = TUTORIAL_STATE_OPEN;
        mIdle = true;
    }
}

void CTutorial::stepInfoOut() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mState = TUTORIAL_STATE_OUT;
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mpLayout->Animate(0);
    }
}

void CTutorial::stepOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = TUTORIAL_STATE_IDLE;
        mIdle = true;
    }
}

void CTutorial::setReady() {
    if (mLoadsBdat != 0) {
        if (mArcResAcc == nullptr || mEffectRes == nullptr ||
            mTexArcResAcc == nullptr)
            return;
    } else {
        if (mArcResAcc == nullptr || mTexArcResAcc == nullptr)
            return;
        gTutorialBdatTable = CBdat::getInstance()->getFP("MNU_ttrl");
    }
    mReady = true;
    mLoaded = 1;
    mPage = 0;
    mPageCount = (s8)BdatGetU8Direct(gTutorialBdatTable, "page", mTutorialId);
    refreshPage();
}

void CTutorial::refreshPage() {
    setLayoutTextBoxNumber(mpLayout, "txt_pg00", mPage + 1);
    setLayoutTextBoxNumber(mpLayout, "txt_pg01", mPageCount);
    char buf[0x20];
    if (cf::CfGameManager::isClassicController(-1)) {
        sprintf(buf, "cttrl_i%03d_%02d.tpl", mTutorialId, mPage + 1);
    } else {
        sprintf(buf, "rttrl_i%03d_%02d.tpl", mTutorialId, mPage + 1);
    }
    TPLPalette* tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, buf, nullptr));
    if (tex != nullptr) {
        PaneSetTexPaletteByName(mpLayout, "pic_cap", static_cast<TPLPalette*>(tex));
    }
}

bool CTutorial::OnFileEvent(CEventFile* pEventFile) {
    if (mArcFile == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x1800,
                              "CTutorial", 0);
        CLayoutRegionScope regionHost(&mMemRegion);

        u8* arcData = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(arcData, "arc");

        buildLayout(&mpLayout, mArcResAcc, "mf85_opt01_tut01.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc,
                      "mf85_opt01_tut01_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc,
                      "mf85_opt01_tut01_info_in.brlan");

        nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane, CDeviceFont::getFontInfo(1)->getFont());

        nw4r::ut::PackedFont* font = CUICfManager::getBattleFont01();
        if (font != nullptr) {
            setLayoutTextBoxFont(mpLayout, "txt_pg00", font);
            setLayoutTextBoxFont(mpLayout, "txt_pg01", font);
        }

        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mpLayout->Animate(0);

        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    if (mBdatFile == pEventFile->mFileHandle) {
        u8* data = mBdatFile->mData;
        mBdatFile->mData = nullptr;
        mEffectRes = data;
        CBdat::setBdatEntry(4, data);
        gTutorialBdatTable = CBdat::getInstance()->getFP("MNU_ttrl");
        setReady();
        mBdatFile = nullptr;
        return true;
    }
    if (mTexArcFile == pEventFile->mFileHandle) {
        mTexMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x1000,
                              "CTutorialTex", 0);
        CLayoutRegionScope regionHost(&mTexMemRegion);

        u8* arcData = mTexArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mTexArcResAcc = CLibLayout::createArcResourceAccessor();
        mTexArcResAcc->Attach(arcData, "arc");

        setReady();
        mTexArcFile = nullptr;
        mTexMemRegion.validateHeap();
        return true;
    }
    return false;
}
