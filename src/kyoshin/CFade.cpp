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
    mFadeState = 0;
    mReady = 0;
    mVisible = 1;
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
    if (mFadeState == 0) return;
    switch (mFadeState) {
    case 1:
        StepFadeIn();
        break;
    case 3:
        StepFadeOut();
        break;
    }
    mLayout->Animate(0);
}

// render the fade layout once loaded and fading.
void CFade::Draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mIsLoaded == 0) return;
    if (mFadeState == 0) return;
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

int CFade::IsReady() { return mReady; }

int CFade::IsVisible() { return mVisible; }

// start fading in if currently idle.
void CFade::In() {
    if (mFadeState == 0) {
        mFadeState = 1;
        mVisible = 0;
    }
}

// start fading out if fully faded in.
void CFade::FadeOut() {
    if (mFadeState == 2) {
        mFadeState = 3;
        mVisible = 0;
    }
}
void CFade::StepFadeIn() {
    if (advanceAnimTransform(mAnimTrans, 1.0f) == 0) return;
    mFadeState = 2;
    mVisible = 1;
}

void CFade::StepFadeOut() {
    if (AnimRewindFrame(mAnimTrans, 1.0f) != 0) {
        mFadeState = 0;
        mVisible = 1;
    }
}

void CFade::MarkLoaded() {
    if (mLayout != nullptr) {
        mReady = 1;
        mIsLoaded = 1;
    }
}

// Builds the fade layout and its animation once the archive has been read.
bool CFade::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x400, "CFade", 0);
        CLayoutRegionScope sp8(&mMemRegion);

        // Detach the loaded file buffer for the layout archive.
        u8* data = static_cast<u8*>(mFileHandle->getData());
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
