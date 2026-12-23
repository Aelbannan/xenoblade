#include "monolib/core/CSplitFrame.hpp"
#include "monolib/core/CViewRoot.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/core/CViewFrame.hpp"
#include "monolib/math.hpp"
#include <types.h>

// us-8043df30: apply() -- push the split rects to both child views. view1 gets
// the full pane (split line replaces the size along the split axis), view2 gets
// the remaining pane beyond the border. Runs only while both views exist.
void CSplitFrame::apply() {
    CView* view1 = CViewRoot::getView(mView1);
    CView* view2 = CViewRoot::getView(mView2);

    if (view1 != nullptr) {
        CView* parent = mParent;
        ml::CRect16 rect;
        rect.mPos.x = 0;
        rect.mPos.y = 0;
        rect.mSize.x = parent->mRectData.mBoundsSize.x;
        rect.mSize.y = parent->mRectData.mBoundsSize.y;
        if (mVertical != 0) {
            rect.mSize.y = mSplitY;
        } else {
            rect.mSize.x = mSplitX;
        }
        view1->setRect(rect);
    }

    if (view2 != nullptr) {
        // Decl order drives MWCC scratch coloring: boundsY/boundsX/parent born
        // in this order (parent's lwz still scheduled first) so retail's
        // r4/r5/r6 = boundsY/boundsX/parent assignment is reproduced.
        s16 boundsY;
        s16 boundsX;
        CView* parent;
        parent = mParent;
        ml::CRect16 rect;
        rect.mPos.x = 0;
        rect.mPos.y = 0;
        boundsX = parent->mRectData.mBoundsSize.x;
        rect.mSize.x = boundsX;
        boundsY = parent->mRectData.mBoundsSize.y;
        rect.mSize.y = boundsY;
        if (mVertical != 0) {
            rect.mPos.y = (s16)(mSplitY + parent->mFrame.mBorder);
            rect.mSize.y = (s16)(boundsY - (s16)(mSplitY + parent->mFrame.mBorder));
        } else {
            rect.mPos.x = (s16)(mSplitX + parent->mFrame.mBorder);
            rect.mSize.x = (s16)(boundsX - (s16)(mSplitX + parent->mFrame.mBorder));
        }
        view2->setRect(rect);
    }
}


CView* CSplitFrame::getView1() {
    return CViewRoot::getView(mView1);
}

CView* CSplitFrame::getView2() {
    return CViewRoot::getView(mView2);
}

bool CSplitFrame::isActive() {
    CView* view1 = CViewRoot::getView(mView1);
    CView* view2 = CViewRoot::getView(mView2);
    return view1 != nullptr || view2 != nullptr;
}

s16 CSplitFrame::getSplitLine() {
    if (mVertical != 0) return mSplitY;
    return mSplitX;
}


// us-8043e0ec: setSplitLine() -- store the split line, clamp it against the
// parent viewport (lower: 0 / -border, upper: viewSize + border / viewSize),
// then re-apply the split rects to both child views like apply().
void CSplitFrame::setSplitLine(s16 line) {
    if (mVertical != 0) {
        mSplitY = line;
    } else {
        mSplitX = line;
    }

    CView* parent = mParent;
    ml::CRect16 rect2;
    ml::CRect16 rect1;
    parent->mFrame.getFrame2ViewOffset();

    s16 viewSizeX = parent->mRectData.mViewSize.x;
    s16 viewSizeY = parent->mRectData.mViewSize.y;

    if (mSplitX < 0) {
        mSplitX = 0;
    }

    {
        s32 maxX = (s32)viewSizeX + mParent->mFrame.mBorder;
        if (mSplitX > (s16)maxX) {
            mSplitX = (s16)maxX;
        }
    }

    {
        s32 minY = -(s32)mParent->mFrame.mBorder;
        if (mSplitY < (s16)minY) {
            mSplitY = (s16)minY;
        }
    }

    if (mSplitY > viewSizeY) {
        mSplitY = viewSizeY;
    }

    // rect1: full pane for view1 (split line replaces size along the axis).
    {
        CView* parent = mParent;
        rect1.mPos.x = 0;
        rect1.mPos.y = 0;
        rect1.mSize.x = parent->mRectData.mBoundsSize.x;
        rect1.mSize.y = parent->mRectData.mBoundsSize.y;
        if (mVertical != 0) {
            rect1.mSize.y = mSplitY;
        } else {
            rect1.mSize.x = mSplitX;
        }
    }
    CView* view1 = CViewRoot::getView(mView1);
    view1->setRect(rect1);

    // rect2: remaining pane beyond the border for view2.
    {
        // Same decl-order lever as apply(): boundsY/boundsX/parent birth order
        // yields retail's r4/r5/r6 scratch coloring for the subf operands.
        s16 boundsY;
        s16 boundsX;
        CView* parent;
        parent = mParent;
        rect2.mPos.x = 0;
        rect2.mPos.y = 0;
        boundsX = parent->mRectData.mBoundsSize.x;
        rect2.mSize.x = boundsX;
        boundsY = parent->mRectData.mBoundsSize.y;
        rect2.mSize.y = boundsY;
        if (mVertical != 0) {
            rect2.mPos.y = (s16)(mSplitY + parent->mFrame.mBorder);
            rect2.mSize.y = (s16)(boundsY - (s16)(mSplitY + parent->mFrame.mBorder));
        } else {
            rect2.mPos.x = (s16)(mSplitX + parent->mFrame.mBorder);
            rect2.mSize.x = (s16)(boundsX - (s16)(mSplitX + parent->mFrame.mBorder));
        }
    }
    CView* view2 = CViewRoot::getView(mView2);
    view2->setRect(rect2);
}

inline ml::CRect16 CSplitFrame::getPane1() const {
    CView* view = mParent;
    ml::CRect16 pane(ml::CPnt16(0, 0), view->mRectData.mBoundsSize);
    if (mVertical != 0) {
        pane.mSize.y = mSplitY;
    } else {
        pane.mSize.x = mSplitX;
    }
    return pane;
}

inline ml::CRect16 CSplitFrame::getPane2() const {
    CView* view = mParent;
    ml::CRect16 pane(ml::CPnt16(0, 0), view->mRectData.mBoundsSize);
    if (mVertical != 0) {
        pane.mPos.y = mSplitY + view->mFrame.mBorder;
        pane.mSize.y -= pane.mPos.y;
    } else {
        pane.mPos.x = mSplitX + view->mFrame.mBorder;
        pane.mSize.x -= pane.mPos.x;
    }
    return pane;
}

// Visible part of the first pane.
ml::CRect16 CSplitFrame::getScissorRect1() const {
    CView* view = mParent;
    view->mFrame.getFrame2ViewOffset();
    ml::CRect16 viewRect(ml::CPnt16(0, 0), view->mRectData.mViewSize);

    return viewRect.intersect(getPane1());
}

// Visible part of the second pane, which starts behind the border.
ml::CRect16 CSplitFrame::getScissorRect2() const {
    CView* view = mParent;
    view->mFrame.getFrame2ViewOffset();
    ml::CRect16 viewRect(ml::CPnt16(0, 0), view->mRectData.mViewSize);

    return viewRect.intersect(getPane2());
}
