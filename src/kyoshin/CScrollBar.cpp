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

CScrollBar::CScrollBar(u8 barIndex) : mMemRegion() {
    mFileHandle = nullptr;
    mAccessor = nullptr;
    mLayout = nullptr;
    mAnimTransform = nullptr;
    mLoaded = 0;
    mReady = false;
    mState = STATE_HIDDEN;
    mIdle = true;
    mFadeInDelay = 0.0f;
    mFullHeight = 0.0f;
    mRowHeight = 0.0f;
    mThumbX = 0.0f;
    mThumbTopY = 0.0f;
    mBarIndex = barIndex;
}

CScrollBar::~CScrollBar() {}

void CScrollBar::loadLayoutArc() {
    u32 handle = mtl::MemManager::getHandleMEM2();
    mFileHandle = CDeviceFile::readFile(handle, "menu/jp/ScrollBar.arc", this, 0, 0);
    CDeviceFile::setHandleTailAlloc(mFileHandle);
}

void CScrollBar::UpdateDispatch() {
    if (mLoaded == 0) return;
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

void CScrollBar::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded != 0 && mState != STATE_HIDDEN) {
        drawLayout(mLayout, drawInfo, 0, 1);
    }
}

void CScrollBar::Teardown() {
    closeFileHandle(&mFileHandle);
    mLoaded = 0;
    mAnimTransform = nullptr;
    mReady = false;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mAccessor);
    mAccessor = nullptr;
    mMemRegion.deleteRegion();
}

bool CScrollBar::isReady() { return mReady; }

bool CScrollBar::isIdle() { return mIdle; }

void CScrollBar::setRootPaneTranslate(const nw4r::math::VEC3* pos) {
    mLayout->GetRootPane()->SetTranslate(*pos);
}

// Fades the bar in.
void CScrollBar::requestScrollIn() {
    if (mState == STATE_HIDDEN) {
        mState = STATE_ENTERING;
        mIdle = false;
    }
}

// Fades the bar out.
void CScrollBar::requestScrollOut() {
    if (mState == STATE_VISIBLE) {
        mState = STATE_LEAVING;
        mIdle = false;
    }
}

// Sets the height of the thumb for a list of rowCount rows, of which visibleRows fit on the screen.
void CScrollBar::UpdateThumb(u32 visibleRows, u32 rowCount) {
    nw4r::lyt::Pane* pane =
        mLayout->GetRootPane()->FindPaneByName(sThumbPaneNames[mBarIndex], true);
    s16 hiddenRows = rowCount - visibleRows;
    if (hiddenRows <= 0) {
        // All rows fit: no thumb.
        nw4r::lyt::Size sz = pane->GetSize();
        sz.height = mFullHeight;
        pane->SetSize(sz);
        mRowHeight = 0.0f;
        pane->SetTranslate(nw4r::math::VEC3(mThumbX, mThumbTopY, 0.0f));
        pane->SetVisible(false);
    } else {
        f32 visible = (f32)visibleRows;
        f32 total = (f32)rowCount;
        f32 height = mFullHeight * (visible / total);
        if (height < 4.0f)
            height = 4.0f;
        nw4r::lyt::Size sz = pane->GetSize();
        sz.height = height;
        pane->SetSize(sz);
        mRowHeight = (mFullHeight - height) / (f32)hiddenRows;
        pane->SetTranslate(nw4r::math::VEC3(mThumbX, mThumbTopY, 0.0f));
        pane->SetVisible(true);
    }
}

// Moves the thumb to the first row shown.
void CScrollBar::PlaceThumb(u16 topRow) {
    nw4r::lyt::Pane* pane =
        mLayout->GetRootPane()->FindPaneByName(sThumbPaneNames[mBarIndex], true);
    pane->SetTranslate(nw4r::math::VEC3(mThumbX, -mRowHeight * (f32)topRow + mThumbTopY, 0.0f));
}

void CScrollBar::StepScrollIn() {
    float step = 1.0f;
    mFadeInDelay += step;
    if (mFadeInDelay < 5.0f) return;
    if (advanceAnimTransform(mAnimTransform, step)) {
        mState = STATE_VISIBLE;
        mIdle = true;
    }
}

void CScrollBar::StepScrollOut() {
    float frame = 1.0f;
    if (AnimRewindFrame(mAnimTransform, frame)) {
        mState = STATE_HIDDEN;
        mIdle = true;
        mFadeInDelay = 0.0f;
    }
}

void CScrollBar::MarkLayoutReady() {
    if (mLayout != nullptr) {
        mReady = true;
        mLoaded = 1;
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

        // The thumb of the layout has the full height and stands at the top.
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName(sThumbPaneNames[mBarIndex], true);
        nw4r::lyt::Size size = pane->GetSize();
        nw4r::math::VEC3 pos = pane->GetTranslate();
        mFullHeight = size.height;
        mThumbX = pos.x;
        mThumbTopY = pos.y;

        // Hide all six bar panes, then show only the one of this list.
        for (u8 i = 0; i < 6; i++) {
            nw4r::lyt::Pane* hidePane =
            mLayout->GetRootPane()->FindPaneByName(sBarPaneNames[i], true);
            hidePane->SetVisible(false);
        }
        nw4r::lyt::Pane* showPane =
            mLayout->GetRootPane()->FindPaneByName(sBarPaneNames[mBarIndex], true);
        showPane->SetVisible(true);

        MarkLayoutReady();
        mFileHandle = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
