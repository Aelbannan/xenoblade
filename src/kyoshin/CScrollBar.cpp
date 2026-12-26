#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CBaseCur.hpp"

#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"

#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

// name-guess: panes of the six bars, of which only one is shown.
static const char* sBarPaneNames[6] = {
    "nul_scr00", "nul_scr01", "nul_scr02", "nul_scr03", "nul_scr04", "nul_scr05",
};
// name-guess: their thumbs.
static const char* sThumbPaneNames[6] = {
    "pic_scr00_bar", "pic_scr01_bar", "pic_scr02_bar",
    "pic_scr03_bar", "pic_scr04_bar", "pic_scr05_bar",
};

CScrollBar::CScrollBar(u8 direction) : mMemRegion() {
    mFileHandle = nullptr;
    mAccessor = nullptr;
    mLayout = nullptr;
    mAnimTransform = nullptr;
    mReady = 0;
    mVisible = false;
    mState = STATE_HIDDEN;
    mActive = true;
    mAnimOffset = 0.0f;
    mScrollPosY = 0.0f;
    mScrollRatio = 0.0f;
    mThumbHeight = 0.0f;
    mContentHeight = 0.0f;
    mDirection = direction;
}

CScrollBar::~CScrollBar() {}

void CScrollBar::loadLayoutArc() {
    u32 handle = mtl::MemManager::getHandleMEM2();
    mFileHandle = CDeviceFile::readFile(handle, "menu/jp/ScrollBar.arc", this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mFileHandle);
}

void CScrollBar::UpdateDispatch() {
    if (mReady == 0) return;
    switch (mState) {
    case STATE_ENTERING:
        StepScrollIn();
        break;
    case STATE_LEAVING:
        StepScrollOut();
        break;
    }
    mLayout->Animate(0);
}

/* Draw the layout once it is ready and the scroll bar is active. */
void CScrollBar::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mReady != 0 && mState != STATE_HIDDEN) {
        drawLayout(mLayout, drawInfo, 0, 1);
    }
}

void CScrollBar::Teardown() {
    closeFileHandle(&mFileHandle);
    mReady = 0;
    mAnimTransform = nullptr;
    mVisible = false;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mAccessor);
    mAccessor = nullptr;
    mMemRegion.deleteRegion();
}

bool CScrollBar::isVisible() { return mVisible; }

bool CScrollBar::isActive() { return mActive; }

void CScrollBar::InitRootPane(const nw4r::math::VEC3* pos) {
    mLayout->GetRootPane()->SetTranslate(*pos);
}

/* Request scroll-in: if hidden, transition to entering and mark inactive. */
void CScrollBar::requestScrollIn() {
    if (mState == STATE_HIDDEN) {
        mState = STATE_ENTERING;
        mActive = false;
    }
}

/* Request scroll-out: if visible, transition to leaving and mark inactive. */
void CScrollBar::requestScrollOut() {
    if (mState == STATE_VISIBLE) {
        mState = STATE_LEAVING;
        mActive = false;
    }
}

void CScrollBar::UpdateThumb(u32 scrollFrom, u32 scrollTo) {
    nw4r::lyt::Pane* pane =
        mLayout->GetRootPane()->FindPaneByName(sThumbPaneNames[mDirection], true);
    s16 delta = scrollTo - scrollFrom;
    if (delta <= 0) {
        // Bottom of the scroll range: park the thumb at the tail position.
        nw4r::lyt::Size sz = pane->GetSize();
        sz.height = mScrollPosY;
        pane->SetSize(sz);
        mScrollRatio = 0.0f;
        pane->SetTranslate(nw4r::math::VEC3(mThumbHeight, mContentHeight, 0.0f));
        pane->SetVisible(false);
    } else {
        f32 fFrom = (f32)scrollFrom;
        f32 fTo = (f32)scrollTo;
        f32 ratio = mScrollPosY * (fFrom / fTo);
        if (ratio < 4.0f)
            ratio = 4.0f;
        nw4r::lyt::Size sz = pane->GetSize();
        sz.height = ratio;
        pane->SetSize(sz);
        mScrollRatio = (mScrollPosY - ratio) / (f32)delta;
        pane->SetTranslate(nw4r::math::VEC3(mThumbHeight, mContentHeight, 0.0f));
        pane->SetVisible(true);
    }
}

void CScrollBar::PlaceThumb(u16 count) {
    nw4r::lyt::Pane* pane =
        mLayout->GetRootPane()->FindPaneByName(sThumbPaneNames[mDirection], true);
    // The thumb stays inside the bar.
    pane->SetTranslate(nw4r::math::VEC3(mThumbHeight, -mScrollRatio * (f32)count + mContentHeight, 0.0f));
}

void CScrollBar::StepScrollIn() {
    float step = 1.0f;
    mAnimOffset += step;
    if (mAnimOffset < 5.0f) return;
    if (advanceAnimTransform(mAnimTransform, step)) {
        mState = STATE_VISIBLE;
        mActive = true;
    }
}

/* Leaving/shutdown: when the scroll-out animation is done, hide the bar. */
void CScrollBar::StepScrollOut() {
    float frame = 1.0f;
    if (AnimRewindFrame(mAnimTransform, frame)) {
        mState = STATE_HIDDEN;
        mActive = true;
        mAnimOffset = 0.0f;
    }
}

// Layout built successfully: mark the bar ready and visible.
void CScrollBar::MarkLayoutReady() {
    if (mLayout != nullptr) {
        mVisible = true;
        mReady = 1;
    }
}

bool CScrollBar::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        u32 mem2 = mtl::MemManager::getHandleMEM2();
        mMemRegion.createRegion(mem2, 0x3000, "CScrollBar", 1);
        CLayoutRegionScope regionScope = CLayoutRegionScope(&mMemRegion);
        u8* data = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(0);
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(data, "arc");
        buildLayout(&mLayout, mAccessor, "mf00_scr00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimTransform, mAccessor, "mf00_scr00_info_in.brlan");
        mLayout->SetAnimationEnable(mAnimTransform, true);
        mLayout->Animate(0);

        // Pull the thumb dimensions off the layout's drag pane.
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName(sThumbPaneNames[mDirection], true);
        nw4r::lyt::Size drag = pane->GetSize();
        nw4r::math::VEC3 dims = pane->GetTranslate();
        mScrollPosY = drag.height;
        mThumbHeight = dims.x;
        mContentHeight = dims.y;

        // Hide all six bar panes, then show only the active direction's thumb.
        for (u8 i = 0; i < 6; i++) {
            nw4r::lyt::Pane* hidePane =
            mLayout->GetRootPane()->FindPaneByName(sBarPaneNames[i], true);
            hidePane->SetVisible(false);
        }
        nw4r::lyt::Pane* showPane =
            mLayout->GetRootPane()->FindPaneByName(sBarPaneNames[mDirection], true);
        showPane->SetVisible(true);

        MarkLayoutReady();
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
