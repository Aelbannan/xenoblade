// kyoshin/CFade

#include "kyoshin/CFade.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util.hpp"
#include "monolib/work/CEventFile.hpp"

CFade::CFade() : mMemRegion() {
    mFileHandle = nullptr;
    mArcResAcc = nullptr;
    mLayout = nullptr;
    mAnimTrans = nullptr;
    mIsLoaded = 0;
    mFadeState = FADE_STATE_IDLE;
    mReady = false;
    mVisible = true;
}

CFade::~CFade() {}

// start an async read of the fade layout arc.
void CFade::StartLoad() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
        "menu/jp/Fade.arc", this, 0, 0);
    CDeviceFile::setHandleOptimalAlloc(mFileHandle);
}

// Steps the fade.
void CFade::Update() {
    if (mIsLoaded == 0) return;
    if (mFadeState == FADE_STATE_IDLE) return;
    switch (mFadeState) {
    case FADE_STATE_FADING_IN:
        StepFadeIn();
        break;
    case FADE_STATE_FADING_OUT:
        StepFadeOut();
        break;
    }
    mLayout->Animate(0);
}

// render the fade layout once loaded and fading.
void CFade::Draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mIsLoaded == 0) return;
    if (mFadeState == FADE_STATE_IDLE) return;
    drawLayout(mLayout, drawInfo, 0, 1);
}

// unload, freeing the file handle, layout and arc resources.
void CFade::Unload() {
    closeFileHandle(&mFileHandle);
    mIsLoaded = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mArcResAcc = nullptr;
    mMemRegion.deleteRegion();
}

bool CFade::IsReady() { return mReady; }

bool CFade::IsVisible() { return mVisible; }

// start fading in if currently idle.
void CFade::In() {
    if (mFadeState == FADE_STATE_IDLE) {
        mFadeState = FADE_STATE_FADING_IN;
        mVisible = false;
    }
}

// start fading out if fully faded in.
void CFade::FadeOut() {
    if (mFadeState == FADE_STATE_FADED_IN) {
        mFadeState = FADE_STATE_FADING_OUT;
        mVisible = false;
    }
}
void CFade::StepFadeIn() {
    if (advanceAnimTransform(mAnimTrans, 1.0f) == 0) return;
    mFadeState = FADE_STATE_FADED_IN;
    mVisible = true;
}

void CFade::StepFadeOut() {
    if (AnimRewindFrame(mAnimTrans, 1.0f) != 0) {
        mFadeState = FADE_STATE_IDLE;
        mVisible = true;
    }
}

void CFade::MarkLoaded() {
    if (mLayout != nullptr) {
        mReady = true;
        mIsLoaded = 1;
    }
}

// Builds the fade layout and its animation once the archive has been read.
bool CFade::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x400, "CFade", 0);
        CLayoutRegionScope regionScope(&mMemRegion);

        // Detach the loaded file buffer for the layout archive.
        u8* data = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);

        // Build the arc resource accessor and attach the archive buffer.
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(data, "arc");

        // Load the fade layout and its animation transform.
        buildLayout(&mLayout, mArcResAcc, "mf00_fade.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTrans, mArcResAcc, "mf00_fade_fade_in.brlan");

        // Enable the animation and kick off the first frame.
        mLayout->SetAnimationEnable(mAnimTrans, true);
        mLayout->Animate(0);

        // Mark the fade overlay loaded/ready now that the layout is attached.
        MarkLoaded();

        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
