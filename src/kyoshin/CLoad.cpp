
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
    : mFileHandle(nullptr), mAccessor(nullptr), mLayout(nullptr), mAnimTrans0(nullptr),
      mAnimTrans1(nullptr), mIsLoaded(false), mDrawEnabled(true), mAnimStep(ANIM_STEP_IDLE), mIsReady(false), mAnimSettled(true),
      mLayoutNo(layoutNo) {}

CLoad::~CLoad() {
    // mMemRegion's destructor runs automatically after the body.
}

// Begin the file load request.
void CLoad::beginFileRequest() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mFileHandle = CDeviceFile::readFile(
        handle, "menu/jp/Load.arc", this, 0, 0);
    CDeviceFile::tryUpdateJobPriority(mFileHandle, 3);
    CDeviceFile::setHandleOptimalAlloc(mFileHandle);
}

void CLoad::updateLayout() {
    if (mIsLoaded && mAnimStep != ANIM_STEP_IDLE) {
        switch (mAnimStep) {
        case ANIM_STEP_FADE_IN:
            advanceFadeHold();
            break;
        case ANIM_STEP_FADE_HOLD:
            advanceAnimTransform(mAnimTrans1, 1.0f);
            break;
        case ANIM_STEP_RETRY:
            finishRetryIdle();
            break;
        }
        mLayout->Animate(0);
    }
}

// Draw the loading layout when loaded and visible.
void CLoad::drawIfVisible(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mIsLoaded || !mDrawEnabled)
        return;
    if (mAnimStep != ANIM_STEP_IDLE)
        drawLayout(mLayout, drawInfo, 0, 1);
}

// Tear down the loaded layout, accessor and mem region.
void CLoad::teardownLayout() {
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

bool CLoad::isAnimSettled() { return mAnimSettled; }

// Begin the fade-in animation (step 1).
void CLoad::startFadeInStep() {
    if (mAnimStep == ANIM_STEP_IDLE) {
        mAnimStep = ANIM_STEP_FADE_IN;
        mLayout->SetAnimationEnable(mAnimTrans1, 0);
        mLayout->SetAnimationEnable(mAnimTrans0, 1);
        mLayout->Animate(0);
        mAnimSettled = false;
    }
}

// Restart as the retry animation (step 3).
void CLoad::startRetryStep() {
    if (mAnimStep == ANIM_STEP_FADE_HOLD) {
        mAnimStep = ANIM_STEP_RETRY;
        mLayout->SetAnimationEnable(mAnimTrans1, 0);
        mLayout->SetAnimationEnable(mAnimTrans0, 1);
        mLayout->Animate(0);
        mAnimSettled = false;
    }
}

// Step 1 -> 2: fade-in finished; swap to mAnimTrans1 held on its last frame.
void CLoad::advanceFadeHold() {
    if (advanceAnimTransform(mAnimTrans0, 1.0f) == 0) {
        return;
    }
    mAnimStep = ANIM_STEP_FADE_HOLD;
    mLayout->SetAnimationEnable(mAnimTrans0, 0);
    mLayout->SetAnimationEnable(mAnimTrans1, 1);
    mAnimTrans1->SetFrame(0.0f);
    mLayout->Animate(0);
    mAnimSettled = true;
}

// Step 3 -> idle: retry animation finished.
void CLoad::finishRetryIdle() {
    if (AnimRewindFrame(mAnimTrans0, 1.0f) != 0) {
        mAnimStep = ANIM_STEP_IDLE;
        mAnimSettled = true;
    }
}

void CLoad::markFileArrived() {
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
        bindLayoutAnimTransform(mLayout, &mAnimTrans0, mAccessor,
                      (mLayoutNo != 0) ? "mf00_load01_in.brlan" : "mf00_load00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTrans1, mAccessor,
                      (mLayoutNo != 0) ? "mf00_load01_roop.brlan" : "mf00_load00_roop.brlan");

        // Fade-in on mAnimTrans0 first; mAnimTrans1 stays bound but disabled.
        mLayout->SetAnimationEnable(mAnimTrans1, false);
        mLayout->SetAnimationEnable(mAnimTrans0, true);
        mLayout->Animate(0);

        markFileArrived();

        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}

