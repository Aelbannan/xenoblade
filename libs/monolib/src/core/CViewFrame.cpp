#include "monolib/core/CViewFrame.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/core/CViewRoot.hpp"
#include "monolib/core/CDrawGX.hpp"
#include "monolib/core/CViewRectData.hpp"

CViewFrame::CViewFrame() {
    mOwner = nullptr;
    mGrabbed = HIT_NONE;
    mGrabRight = 0.0f;
    mGrabLeft = 0.0f;
    mGrabTop = 0.0f;
    mGrabBottom = 0.0f;
    mGrabSplit = 0.0f;
    mBorder = 4;
    mFrameColor.r = 0.5f;
    mFrameColor.g = 0.5f;
    mFrameColor.b = 0.5f;
    mFrameColor.a = 1.0f;
    mTitleColor.r = 0.8f;
    mTitleColor.g = 0.8f;
    mTitleColor.b = 0.8f;
    mTitleColor.a = 1.0f;
    mTitleBarColor.r = 0.4f;
    mTitleBarColor.g = 0.5f;
    mTitleBarColor.b = 0.6f;
    mTitleBarColor.a = 1.0f;
    mDragPos.x = 0;
    mDragPos.y = 0;
    mContent.x = 0;
    mContent.y = 0;
}

void CViewFrame::setOwner(CView* owner) {
    mOwner = owner;
}

// Offset from the frame's outer corner to the client area: the border, plus the title bar.
ml::CPnt16 CViewFrame::getFrame2ViewOffset() const {
    ml::CPnt16 offset(0, 0);

    if (mOwner->isFrameVisible()) {
        offset.x += mBorder;
        offset.y += mBorder;
        if (mOwner->isTitleVisible()) {
            offset.y += (s16)(mBorder + TITLE_HEIGHT);
        }
    }
    return offset;
}

// Outer rect of the frame: the client area grown by the border and the title bar.
ml::CRect16 CViewFrame::getFrameRect() const {
    ml::CRect16 rect(mOwner->mFrame.mContent, mOwner->mRectData.mViewSize);

    if (mOwner->isFrameVisible()) {
        rect.mSize.x += (s16)(mBorder * 2);
        if (mOwner->isTitleVisible()) {
            rect.mSize.y += (s16)(mBorder * 3 + TITLE_HEIGHT);
        } else {
            rect.mSize.y += (s16)(mBorder * 2);
        }
    }
    return rect;
}

// Size of the frame's outer rect.
// Frame colour faded with the view.
inline ml::CCol4 CViewFrame::getColor() const {
    ml::CCol4 col = mFrameColor;
    col.a *= mOwner->getAlpha();
    return col;
}

// Space the border and the title bar take up.
inline ml::CPnt16 CViewFrame::getFrameSize() const {
    ml::CPnt16 size(0, 0);
    if (mOwner->isFrameVisible()) {
        size.x += (s16)(mBorder * 2);
        size.y += (s16)(mBorder * 2);
        if (mOwner->isTitleVisible()) {
            size.y += (s16)(mBorder + TITLE_HEIGHT);
        }
    }
    return size;
}

// Moves or resizes the owner view after the pointer, depending on the part that was grabbed.
int CViewFrame::onPointerDrag(const CViewPointer* pointer) {
    if (mGrabbed == HIT_NONE) {
        return 0;
    }

    ml::CPnt16 pos = pointer->mPos - mOwner->getParentView()->getScreenFramePos();
    ml::CRect16 rect = mOwner->getFrameRect();

    if (!(mOwner->mStyleFlags & CView::STYLE_NO_MOVE) && mGrabbed == HIT_MOVE) {
        rect.mPos += pointer->mPos - mDragPos;
    }

    if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) &&
        (mGrabbed == HIT_LEFT || mGrabbed == HIT_TOP_LEFT || mGrabbed == HIT_BOTTOM_LEFT)) {
        rect.mSize.x -= (pos.x - rect.mPos.x) - mGrabLeft;
        rect.mPos.x = pos.x - mGrabLeft;
        if (rect.mSize.x < 8) {
            s16 diff = 8 - rect.mSize.x;
            rect.mSize.x += diff;
            rect.mPos.x -= diff;
        }
    }
    if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) &&
        (mGrabbed == HIT_TOP || mGrabbed == HIT_TOP_RIGHT || mGrabbed == HIT_TOP_LEFT)) {
        s16 delta = (pos.y - rect.mPos.y) - (int)mGrabTop;
        rect.mSize.y -= delta;
        rect.mPos.y = pos.y - mGrabTop;
        if (rect.mSize.y < 8) {
            s16 diff = 8 - rect.mSize.y;
            rect.mSize.y += diff;
            rect.mPos.y -= diff;
        }
    }
    if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) &&
        (mGrabbed == HIT_RIGHT || mGrabbed == HIT_TOP_RIGHT || mGrabbed == HIT_BOTTOM_RIGHT)) {
        rect.mSize.x += (pos.x - rect.getRight()) - mGrabRight;
        if (rect.mSize.x < 8) {
            s16 diff = 8 - rect.mSize.x;
            rect.mSize.x += diff;
        }
    }
    if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) &&
        (mGrabbed == HIT_BOTTOM || mGrabbed == HIT_BOTTOM_RIGHT || mGrabbed == HIT_BOTTOM_LEFT)) {
        rect.mSize.y += (pos.y - rect.getBottom()) - mGrabBottom;
        if (rect.mSize.y < 8) {
            s16 diff = 8 - rect.mSize.y;
            rect.mSize.y += diff;
        }
    }

    mOwner->updateViewRect(rect);

    if (mOwner->hasSplitViews()) {
        pos = pointer->mPos - mOwner->getScreenPos();
        if (mGrabbed == HIT_SPLIT_VERTICAL) {
            mOwner->setSplitLine(pos.y - mGrabSplit);
        }
        if (mGrabbed == HIT_SPLIT_HORIZONTAL) {
            mOwner->setSplitLine(pos.x - mGrabSplit);
        }
    }

    mDragPos = pointer->mPos;
    return 1;
}

// Draws the frame, title bar and split line of the owner view. Returns false when there is
// no owner or the frame is empty.
bool CViewFrame::render(CView* pParent) {
    if (!hasOwner()) {
        return false;
    }
    if (mOwner->getFrameRect().isEmpty()) {
        return false;
    }

    ml::CPnt16 pos(0, 0);
    ml::CRect16 screenRect = mOwner->getScreenFrameRect();
    CViewRoot::pushScissorRects(screenRect, screenRect, ml::CRect16(0, 0, screenRect.mSize.x, screenRect.mSize.y));

    ml::CRect16 frame = mOwner->getFrameRect();
    s16 width = frame.mSize.x;
    s16 height = frame.mSize.y;

    CDrawGX draw;
    draw.setZCompare(0);

    draw.setCol(getColor());

    if (mOwner->hasSplitViews()) {
        drawSplitLine(&draw, pos);
    }
    if (mOwner->isFrameVisible()) {
        ml::CRect16 rect(0, 0, width, height);
        if (mOwner->isTitleVisible()) {
            drawTitle(&draw);
            rect.mPos.y += mBorder + TITLE_HEIGHT;
            rect.mSize.y -= mBorder + TITLE_HEIGHT;
        }
        drawBorder(&draw, rect);
    }

    CViewRoot::popScissorRects();
    return true;
}

// Draws the title bar (a gradient in mTitleBarColor, grey unless the view is current) with the view's
// name, and the border around it.
void CViewFrame::drawTitle(CDrawGX* draw) {
    s16 width = mOwner->getFrameWidth();
    ml::CRect16 rect(mBorder, mBorder, width - mBorder * 2, TITLE_HEIGHT);
    s16 x = rect.mPos.x;
    s16 y = rect.mPos.y;
    s16 w = rect.mSize.x;
    s16 h = rect.mSize.y;

    ml::CCol4 col = mTitleBarColor;
    if (mOwner->hasCurrent()) {
        float lum = col.r * 0.298912f + col.g * 0.586611f + col.b * 0.114477f;
        col.r = lum;
        col.g = lum;
        col.b = lum;
    }
    col.a = mOwner->getAlpha();

    draw->begin(PRIM_TRIANGLESTRIP_DIRECT_COLOR, 4);
    draw->add(x, y, col * 0.5f);
    draw->add(x + w, y, col * 1.0f);
    draw->add(x, y + h, col * 0.5f);
    draw->add(x + w, y + h, col * 1.0f);
    draw->end();

    mOwner->setFontId(0);
    mOwner->setShadow(0);
    mOwner->setTextColor(&mTitleColor);
    mOwner->setFontScale(0.7f, 1.0f);
    mOwner->print(getBorder(), getBorder() + TITLE_HEIGHT / 2 - mOwner->getScaledTextHeight() / 2, mOwner->mName.c_str());
    mOwner->replayQueue(1);

    drawBorder(draw, ml::CRect16(0, 0, width, getBorder() * 2 + TITLE_HEIGHT));
}

// Draws a border of getBorder() pixels inside rect, then a darker line along its inner and outer edges.
void CViewFrame::drawBorder(CDrawGX* draw, const ml::CRect16& rect) {
    draw->setCol(getColor() * 1.2f);

    draw->begin(PRIM_QUADS, 1);
    draw->add(ml::CRect16(rect.mPos.x, rect.mPos.y, getBorder(), rect.mSize.y));
    draw->end();
    draw->begin(PRIM_QUADS, 1);
    draw->add(ml::CRect16(rect.mPos.x, rect.getBottom() - getBorder(), rect.mSize.x, getBorder()));
    draw->end();
    draw->begin(PRIM_QUADS, 1);
    draw->add(ml::CRect16(rect.getRight() - getBorder(), rect.mPos.y, getBorder(), rect.mSize.y));
    draw->end();
    draw->begin(PRIM_QUADS, 1);
    draw->add(ml::CRect16(rect.mPos.x, rect.mPos.y, rect.mSize.x, getBorder()));
    draw->end();

    draw->setCol(getColor() * 0.8f);

    draw->begin(PRIM_QUADS, 1);
    draw->add(ml::CRect16(rect.mPos.x + getBorder() - 1, rect.mPos.y + getBorder(), 1, rect.mSize.y - getBorder() * 2));
    draw->end();
    draw->begin(PRIM_QUADS, 1);
    draw->add(ml::CRect16(rect.mPos.x + getBorder(), rect.mPos.y + getBorder() - 1, rect.mSize.x - getBorder() * 2, 1));
    draw->end();
    draw->begin(PRIM_QUADS, 1);
    draw->add(ml::CRect16(rect.mPos.x - 1, rect.getBottom() - 1, rect.mSize.x, 1));
    draw->end();
    draw->begin(PRIM_QUADS, 1);
    draw->add(ml::CRect16(rect.getRight() - 1, rect.mPos.y, 1, rect.mSize.y));
    draw->end();
}

// Draws the bar between the two split views, with a darker line along its far edge.
void CViewFrame::drawSplitLine(CDrawGX* draw, const ml::CPnt16& pos) {
    ml::CRect16 frame = mOwner->getFrameRect();
    s16 width = frame.mSize.x;
    s16 height = frame.mSize.y;
    s16 line = mOwner->getSplitLine();

    if (mOwner->getSplitFrameFlag()) {
        s16 border = mBorder;
        ml::CPnt16 start(pos.x, line + pos.y);
        if (mOwner->isFrameVisible()) {
            start.x += border;
            start.y += border;
            width -= (s16)(border * 2);
        }
        if (mOwner->isTitleVisible()) {
            start.y += mBorder + TITLE_HEIGHT;
        }
        draw->setCol(getColor() * 1.2f);
        draw->begin(PRIM_QUADS, 1);
        draw->add(ml::CRect16(start.x, start.y, width, mBorder));
        draw->end();

        draw->setCol(getColor() * 0.8f);
        draw->begin(PRIM_QUADS, 1);
        draw->add(ml::CRect16(start.x, start.y + mBorder - 1, width, 1));
        draw->end();
    } else {
        ml::CRect16 rect(line + pos.x, pos.y, mBorder, height);
        if (mOwner->isFrameVisible()) {
            rect.mPos.x += mBorder;
        }
        if (mOwner->isTitleVisible()) {
            rect.mPos.y += mBorder + TITLE_HEIGHT;
            rect.mSize.y -= mBorder + TITLE_HEIGHT;
        }

        draw->setCol(getColor() * 1.2f);
        draw->begin(PRIM_QUADS, 1);
        draw->add(rect);
        draw->end();

        draw->setCol(getColor() * 0.8f);
        draw->begin(PRIM_QUADS, 1);
        draw->add(ml::CRect16(rect.mPos.x + mBorder - 1, rect.mPos.y, 1, rect.mSize.y));
        draw->end();
    }
}

// Pointer shape for a frame part.
int CViewFrame::getPointerShape(int hit) {
    if (hit == HIT_TOP_RIGHT || hit == HIT_BOTTOM_LEFT) {
        return 1;
    }
    if (hit == HIT_TOP_LEFT || hit == HIT_BOTTOM_RIGHT) {
        return 2;
    }
    if (hit == HIT_LEFT || hit == HIT_RIGHT || hit == HIT_SPLIT_HORIZONTAL) {
        return 3;
    }
    if (hit == HIT_TOP || hit == HIT_BOTTOM || hit == HIT_SPLIT_VERTICAL) {
        return 4;
    }
    int shape = 0;
    if (hit == HIT_MOVE) {
        shape = 5;
    }
    return shape;
}

inline bool CViewFrame::isInsideMoveArea(const ml::CRect16& rect, const ml::CPnt16& pos) const {
    ml::CRect16 area(rect.mPos.x + getBorder(), rect.mPos.y + getBorder(), rect.mSize.x - getBorder() * 2, TITLE_HEIGHT);
    if (mOwner->isMoveAnywhere()) {
        area = rect;
    }
    return area.isInside(pos);
}

inline bool CViewFrame::isInsideTopRight(const ml::CRect16& rect, const ml::CPnt16& pos) const {
    ml::CRect16 vert(rect.getRight() - getBorder(), rect.mPos.y, getBorder(), CORNER_SIZE);
    ml::CRect16 horz(rect.getRight() - CORNER_SIZE, rect.mPos.y, CORNER_SIZE, getBorder());
    return vert.isInside(pos) || horz.isInside(pos);
}

inline bool CViewFrame::isInsideTopLeft(const ml::CRect16& rect, const ml::CPnt16& pos) const {
    ml::CRect16 horz(rect.getLeft(), rect.getTop(), CORNER_SIZE, getBorder());
    ml::CRect16 vert(rect.getLeft(), rect.getTop(), getBorder(), CORNER_SIZE);
    return vert.isInside(pos) || horz.isInside(pos);
}

inline bool CViewFrame::isInsideBottomRight(const ml::CRect16& rect, const ml::CPnt16& pos) const {
    ml::CRect16 vert(rect.getRight() - getBorder(), rect.getBottom() - CORNER_SIZE, getBorder(), CORNER_SIZE);
    ml::CRect16 horz(rect.getRight() - CORNER_SIZE, rect.getBottom() - getBorder(), CORNER_SIZE, getBorder());
    return vert.isInside(pos) || horz.isInside(pos);
}

inline bool CViewFrame::isInsideBottomLeft(const ml::CRect16& rect, const ml::CPnt16& pos) const {
    ml::CRect16 vert(rect.mPos.x, rect.getBottom() - CORNER_SIZE, getBorder(), CORNER_SIZE);
    ml::CRect16 horz(rect.mPos.x, rect.getBottom() - getBorder(), CORNER_SIZE, getBorder());
    return vert.isInside(pos) || horz.isInside(pos);
}

inline bool CViewFrame::isInsideLeft(const ml::CRect16& rect, const ml::CPnt16& pos) const {
    ml::CRect16 edge(rect.mPos.x, rect.mPos.y + CORNER_SIZE, getBorder(), rect.mSize.y - CORNER_SIZE * 2);
    return edge.isInside(pos);
}

inline bool CViewFrame::isInsideRight(const ml::CRect16& rect, const ml::CPnt16& pos) const {
    ml::CRect16 edge(rect.getRight() - getBorder(), rect.mPos.y + CORNER_SIZE, getBorder(), rect.mSize.y - CORNER_SIZE * 2);
    return edge.isInside(pos);
}

inline bool CViewFrame::isInsideTop(const ml::CRect16& rect, const ml::CPnt16& pos) const {
    ml::CRect16 edge(rect.mPos.x + CORNER_SIZE, rect.mPos.y, rect.mSize.x - CORNER_SIZE * 2, getBorder());
    return edge.isInside(pos);
}

inline bool CViewFrame::isInsideBottom(const ml::CRect16& rect, const ml::CPnt16& pos) const {
    ml::CRect16 edge(rect.mPos.x + CORNER_SIZE, rect.getBottom() - getBorder(), rect.mSize.x - CORNER_SIZE * 2, getBorder());
    return edge.isInside(pos);
}

inline bool CViewFrame::isInsideSplitVertical(const ml::CPnt16& pos) const {
    if (!mOwner->hasSplitViews()) {
        return false;
    }
    if (!mOwner->getSplitFrameFlag()) {
        return false;
    }
    if (mOwner->mStateFlags & CView::STATE_SPLIT_FIXED) {
        return false;
    }
    ml::CRect16 rect = mOwner->checkSplitActive()->getScreenRect();
    rect.mSize.y = getBorder();
    rect.mPos.y -= getBorder();
    return rect.isInside(pos);
}

inline bool CViewFrame::isInsideSplitHorizontal(const ml::CPnt16& pos) const {
    if (!mOwner->hasSplitViews()) {
        return false;
    }
    if (mOwner->getSplitFrameFlag()) {
        return false;
    }
    if (mOwner->mStateFlags & CView::STATE_SPLIT_FIXED) {
        return false;
    }
    ml::CRect16 rect = mOwner->checkSplitActive()->getScreenRect();
    rect.mSize.x = getBorder();
    rect.mPos.x -= getBorder();
    return rect.isInside(pos);
}

// Which part of the frame the pointer is on (HitPart).
int CViewFrame::hitTestFrame(const CViewPointer* pointer) const {
    int hit = HIT_NONE;
    ml::CRect16 rect = mOwner->getScreenFrameRect();
    mOwner->getScreenPos();

    if (mOwner->isFrameVisible()) {
        if (mOwner->isMoveAnywhere() && isInsideMoveArea(rect, pointer->mPos)) {
            hit = HIT_MOVE;
        } else if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) && isInsideTopRight(rect, pointer->mPos)) {
            hit = HIT_TOP_RIGHT;
        } else if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) && isInsideTopLeft(rect, pointer->mPos)) {
            hit = HIT_TOP_LEFT;
        } else if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) && isInsideBottomRight(rect, pointer->mPos)) {
            hit = HIT_BOTTOM_RIGHT;
        } else if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) && isInsideBottomLeft(rect, pointer->mPos)) {
            hit = HIT_BOTTOM_LEFT;
        } else if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) && isInsideLeft(rect, pointer->mPos)) {
            hit = HIT_LEFT;
        } else if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) && isInsideRight(rect, pointer->mPos)) {
            hit = HIT_RIGHT;
        } else if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) && isInsideTop(rect, pointer->mPos)) {
            hit = HIT_TOP;
        } else if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) && isInsideBottom(rect, pointer->mPos)) {
            hit = HIT_BOTTOM;
        } else if (!(mOwner->mStyleFlags & CView::STYLE_NO_RESIZE) && isInsideMoveArea(rect, pointer->mPos)) {
            hit = HIT_MOVE;
        } else if (isInsideSplitVertical(pointer->mPos)) {
            hit = HIT_SPLIT_VERTICAL;
        } else if (isInsideSplitHorizontal(pointer->mPos)) {
            hit = HIT_SPLIT_HORIZONTAL;
        }
    } else {
        if (mOwner->isMoveAnywhere() && isInsideMoveArea(rect, pointer->mPos)) {
            hit = HIT_MOVE;
        } else if (isInsideSplitVertical(pointer->mPos)) {
            hit = HIT_SPLIT_VERTICAL;
        } else if (isInsideSplitHorizontal(pointer->mPos)) {
            hit = HIT_SPLIT_HORIZONTAL;
        }
    }
    return hit;
}

int CViewFrame::updatePointerShape(const CViewPointer* pointer) {
    if (mGrabbed == HIT_NONE) {
        return getPointerShape(hitTestFrame(pointer));
    }
    return getPointerShape(mGrabbed);
}

// Pointer press: remembers the grabbed part and the pointer's distance to each edge.
int CViewFrame::onPointerPress(const CViewPointer* pointer) {
    if (pointer->mType != 1) {
        return 0;
    }

    mGrabbed = hitTestFrame(pointer);

    ml::CPnt16 pos = pointer->mPos - mOwner->getScreenFrameRect().mPos;
    mGrabLeft = pos.x;
    mGrabTop = pos.y;
    mGrabRight = pos.x - mOwner->getFrameWidth();
    mGrabBottom = pos.y - mOwner->getFrameHeight();

    if (mOwner->hasSplitViews()) {
        pos = pointer->mPos - mOwner->getScreenPos();
        if (mOwner->getSplitFrameFlag()) {
            mGrabSplit = pos.y - mOwner->getSplitLine();
        } else {
            mGrabSplit = pos.x - mOwner->getSplitLine();
        }
    }

    mDragPos = pointer->mPos;
    return mGrabbed < HIT_NONE;
}

int CViewFrame::onPointerRelease() {
    mGrabbed = HIT_NONE;
    return 0;
}

// The client rect inside an outer frame rect.
ml::CRect16 CViewFrame::getFrame2ViewRect(const ml::CRect16& frame) const {
    ml::CRect16 rect(frame.mPos, frame.mSize);
    rect.mPos += getFrame2ViewOffset();
    rect.mSize += -getFrameSize();
    return rect;
}
