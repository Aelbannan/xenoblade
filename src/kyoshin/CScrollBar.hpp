#pragma once

#include <types.h>

#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>

// A scroll bar for the lists of the menus.
class CScrollBar : public IWorkEvent {
public:
    CLayoutRegion mMemRegion; // 0x4
    CFileHandle* mFileHandle; // 0x14
    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x18
    nw4r::lyt::Layout* mLayout; // 0x1C
    nw4r::lyt::AnimTransform* mAnimTransform; // 0x20
    u8 mReady; // 0x24 - layout built and ready to draw
    bool mVisible; // 0x25 - display requested (triggers show animation)
    u8 mState; // 0x26 - 0=hidden, 1=entering, 2=visible, 3=leaving
    bool mActive; // 0x27 - true when idle, false during transitions
    f32 mAnimOffset; // 0x28 - scroll-in/out animation offset
    f32 mScrollPosY; // 0x2C - Y position from layout
    f32 mScrollRatio; // 0x30 - scroll position ratio (0.0-1.0)
    f32 mThumbHeight; // 0x34 - visible thumb area height
    f32 mContentHeight; // 0x38 - full content height
    u8 mDirection; // 0x3C - 0=horizontal, 1=vertical (constructor param)

    CScrollBar(u8 direction);
    virtual ~CScrollBar();

    void loadLayoutArc();
    void UpdateDispatch();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void Teardown();
    bool isVisible();
    bool isActive();
    void InitRootPane(const nw4r::math::VEC3* pos);
    void requestScrollIn();
    void requestScrollOut();
    void UpdateThumb(u32 scrollFrom, u32 scrollTo);
    void PlaceThumb(u16 count);
    void StepScrollIn();
    void StepScrollOut();
    void MarkLayoutReady();

    virtual bool OnFileEvent(CEventFile* pEventFile);

    enum ScrollState {
        STATE_HIDDEN = 0,
        STATE_ENTERING = 1,
        STATE_VISIBLE = 2,
        STATE_LEAVING = 3
    };
};
