#include "monolib/core/CViewRectData.hpp"
#include "monolib/core/CViewRectDataCore.hpp"
#include "monolib/device.hpp"

// Initialises view rect from the current framebuffer display mode.
// Copies the framebuffer width/height into both mViewSize and mBoundsSize,
// then zeroes all scroll/inset fields. Calls getRenderModeObj on each access
// to match retail register allocation rather than caching the pointer.
CViewRectDataCore::CViewRectDataCore() {
    s16 efbHeight;
    s16 zero = 0;

    efbHeight = CDeviceVI::getRenderModeObj()->efbHeight;
    mViewSize.x = CDeviceVI::getRenderModeObj()->fbWidth;
    mViewSize.y = efbHeight;
    efbHeight = CDeviceVI::getRenderModeObj()->efbHeight;
    mBoundsSize.x = CDeviceVI::getRenderModeObj()->fbWidth;
    mBoundsSize.y = efbHeight;
    mScroll.x = zero;
    mScroll.y = zero;
    mInsetLeft = zero;
    mInsetTop = zero;
    mInsetRight = zero;
    mInsetBottom = zero;
}

// Recalculates scroll offsets after the viewport |size| changes.
// Clamps mScroll so the visible area does not extend beyond
// mBoundsSize after subtracting the inset margins on each axis.
// @param size New viewport dimensions (x=width, y=height).
void CViewRectDataCore::updateScrollForSize(const ml::CPnt16& size) {
    int maxWidth;
    int maxHeight;
    int widthRemain;
    int heightRemain;

    mViewSize = size;
    maxHeight = (s16)(mViewSize.y - mInsetTop - mInsetBottom);
    maxWidth = (s16)(mViewSize.x - mInsetLeft - mInsetRight);
    widthRemain = mBoundsSize.x - maxWidth;
    if (mScroll.x > widthRemain) {
        mScroll.x = widthRemain;
    }
    heightRemain = mBoundsSize.y - maxHeight;
    if (mScroll.y > heightRemain) {
        mScroll.y = heightRemain;
    }
    if (mScroll.x < 0) {
        mScroll.x = 0;
    }
    if (mScroll.y < 0) {
        mScroll.y = 0;
    }
}

void CViewRectDataCore::setBoundsSize(const ml::CPnt16& maxSize) {
    mBoundsSize = maxSize;
}
