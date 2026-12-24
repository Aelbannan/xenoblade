// Loading-screen layout controller (kyoshin/CLoad).
// Owns the lyt layout shown while a file request completes; the file-load
// callback builds the layout from the loaded archive and drives a small
// animation state machine per frame.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CLoad.hpp"
#include "monolib/device.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

// Data import (retail symbol name; global data is not C++-mangled).

// nw4r layout animation helpers (retail names; resolved by symbol tooling).


CLoad::CLoad(u8 arg)
    : mFileHandle(nullptr), mAccessor(nullptr), mLayout(nullptr), mAnimTrans0(nullptr),
      mAnimTrans1(nullptr), mIsLoaded(0), field_29(1), mAnimStep(ANIM_STEP_IDLE), field_2B(0), field_2C(1),
      field_2D(arg) {}




#pragma push
CLoad::~CLoad() {
    // mMemRegion's destructor runs automatically after the body.
}
#pragma pop




// Begin the file load request.
void CLoad::beginFileRequest() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mFileHandle = CDeviceFile::readFile(
        handle, "menu/jp/Load.arc", this, 0, 0);
    CDeviceFile::tryUpdateJobPriority(mFileHandle, 3);
    CDeviceFile::setHandleOptimalAlloc(mFileHandle);
}



// Per-frame state-driven layout update: advances the animation state
// machine, then ticks the layout once.
void CLoad::updateLayout() {
    if (mIsLoaded != 0 && mAnimStep != ANIM_STEP_IDLE) {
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
    // short-circuit || lowers as test-return + branch-over-return (retail shape)
    if (mIsLoaded == 0 || field_29 == 0)
        return;
    if (mAnimStep != ANIM_STEP_IDLE)
        drawLayout(mLayout, drawInfo, 0, 1);
}


// retail frame: stmw/lmw size form

// Tear down the loaded layout, accessor and mem region.
void CLoad::teardownLayout() {
    CDeviceVI::waitForDrawDone();
    closeFileHandle(&mFileHandle);
    mIsLoaded = 0;
    // Redundant inner null check: MWCC CSEs the delete's repeated test into
    // one cmpi and re-tests it, reproducing the retail's second (dead) beq.
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mAccessor);
    mAccessor = nullptr;
    mMemRegion.deleteRegion();
}


int CLoad::isLoadReady() { return field_2B; }


int CLoad::isLoaded() { return mIsLoaded; }



int CLoad::isAnimSettled() { return field_2C; }



// Begin the fade-in animation (step 1).
void CLoad::startFadeInStep() {
    if (mAnimStep == ANIM_STEP_IDLE) {
        mAnimStep = ANIM_STEP_FADE_IN;
        mLayout->SetAnimationEnable(mAnimTrans1, 0);
        mLayout->SetAnimationEnable(mAnimTrans0, 1);
        mLayout->Animate(0);
        field_2C = 0;
    }
}



// Restart as the retry animation (step 3).
void CLoad::startRetryStep() {
    if (mAnimStep == ANIM_STEP_FADE_HOLD) {
        mAnimStep = ANIM_STEP_RETRY;
        mLayout->SetAnimationEnable(mAnimTrans1, 0);
        mLayout->SetAnimationEnable(mAnimTrans0, 1);
        mLayout->Animate(0);
        field_2C = 0;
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
    field_2C = 1;
}



// Step 3 -> idle: retry animation finished.
void CLoad::finishRetryIdle() {
    if (AnimRewindFrame(mAnimTrans0, 1.0f) != 0) {
        mAnimStep = ANIM_STEP_IDLE;
        field_2C = 1;
    }
}



void CLoad::markFileArrived() {
    if (mLayout != 0) {
        field_2B = 1;
        mIsLoaded = 1;
    }
}



// File-load completion callback: builds the loading-screen layout from the
// freshly loaded archive and starts its animations. Retail builds this with
// the size pipeline ([stmw r29]/lmw frame).
#pragma push
bool CLoad::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x1400,
                                "CLoad", 0);
        CLayoutRegionScope regionGuard(&mMemRegion);

        // Take ownership of the loaded buffer (inlined CFileHandle::getData),
        // then flush the MEM2 allocator state before building resources.
        u8* data = mFileHandle->mData;
        mFileHandle->mData = nullptr;
        mtl::MemManager::setMemInitFlag(false);

        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, "arc");

        // field_2D selects the language-specific resource names.
        buildLayout(&mLayout, mAccessor,
                      (field_2D != 0) ? "mf00_load01.brlyt" : "mf00_load00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTrans0, mAccessor,
                      (field_2D != 0) ? "mf00_load01_in.brlan" : "mf00_load00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimTrans1, mAccessor,
                      (field_2D != 0) ? "mf00_load01_roop.brlan" : "mf00_load00_roop.brlan");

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
#pragma pop


// __vt__5CLoad, its .sdata RTTI descriptor and the IWorkEvent base list are
// emitted by MWCC from the real IWorkEvent inheritance declared in CLoad.hpp.
