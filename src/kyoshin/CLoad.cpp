
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CLoad.hpp"
#include "monolib/device.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

CLoad::CLoad(u8 layoutNo)
    : mFileHandle(nullptr), mAccessor(nullptr), mLayout(nullptr), mAnimIn(nullptr),
      mAnimLoop(nullptr), mIsLoaded(false), mDrawEnabled(true), mAnimStep(ANIM_STEP_IDLE), mIsReady(false), mIdle(true),
      mLayoutNo(layoutNo) {}

CLoad::~CLoad() {}

void CLoad::load() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mFileHandle = CDeviceFile::readFile(
        handle, "menu/jp/Load.arc", this, 0, 0);
    CDeviceFile::tryUpdateJobPriority(mFileHandle, 3);
    CDeviceFile::setHandleOptimalAlloc(mFileHandle);
}

void CLoad::update() {
    if (mIsLoaded && mAnimStep != ANIM_STEP_IDLE) {
        switch (mAnimStep) {
        case ANIM_STEP_FADE_IN:
            stepFadeIn();
            break;
        case ANIM_STEP_LOOP:
            advanceAnimTransform(mAnimLoop, 1.0f);
            break;
        case ANIM_STEP_FADE_OUT:
            stepFadeOut();
            break;
        }
        mLayout->Animate(0);
    }
}

void CLoad::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mIsLoaded || !mDrawEnabled)
        return;
    if (mAnimStep != ANIM_STEP_IDLE)
        drawLayout(mLayout, drawInfo, 0, 1);
}

void CLoad::term() {
    CDeviceVI::waitForDrawDone();
    closeFileHandle(&mFileHandle);
    mIsLoaded = false;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mAccessor);
    mAccessor = nullptr;
    mMemRegion.deleteRegion();
}

bool CLoad::isLoadReady() { return mIsReady; }

bool CLoad::isLoaded() { return mIsLoaded; }

bool CLoad::isIdle() { return mIdle; }

void CLoad::fadeIn() {
    if (mAnimStep == ANIM_STEP_IDLE) {
        mAnimStep = ANIM_STEP_FADE_IN;
        mLayout->SetAnimationEnable(mAnimLoop, 0);
        mLayout->SetAnimationEnable(mAnimIn, 1);
        mLayout->Animate(0);
        mIdle = false;
    }
}

void CLoad::fadeOut() {
    if (mAnimStep == ANIM_STEP_LOOP) {
        mAnimStep = ANIM_STEP_FADE_OUT;
        mLayout->SetAnimationEnable(mAnimLoop, 0);
        mLayout->SetAnimationEnable(mAnimIn, 1);
        mLayout->Animate(0);
        mIdle = false;
    }
}

// Goes over to the looping animation once the screen is there.
void CLoad::stepFadeIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f) == 0) {
        return;
    }
    mAnimStep = ANIM_STEP_LOOP;
    mLayout->SetAnimationEnable(mAnimIn, 0);
    mLayout->SetAnimationEnable(mAnimLoop, 1);
    mAnimLoop->SetFrame(0.0f);
    mLayout->Animate(0);
    mIdle = true;
}

void CLoad::stepFadeOut() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mAnimStep = ANIM_STEP_IDLE;
        mIdle = true;
    }
}

void CLoad::markReady() {
    if (mLayout != nullptr) {
        mIsReady = true;
        mIsLoaded = true;
    }
}

bool CLoad::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x1400,
                                "CLoad", 0);
        CLayoutRegionScope regionGuard(&mMemRegion);

        u8* data = mFileHandle->mData;
        mFileHandle->mData = nullptr;
        mtl::MemManager::setMemInitFlag(false);

        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, "arc");

        buildLayout(&mLayout, mAccessor,
                      (mLayoutNo != 0) ? "mf00_load01.brlyt" : "mf00_load00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, mAccessor,
                      (mLayoutNo != 0) ? "mf00_load01_in.brlan" : "mf00_load00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimLoop, mAccessor,
                      (mLayoutNo != 0) ? "mf00_load01_roop.brlan" : "mf00_load00_roop.brlan");

        mLayout->SetAnimationEnable(mAnimLoop, false);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mLayout->Animate(0);

        markReady();

        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

