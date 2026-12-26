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
    u8 mLoaded; // 0x24
    bool mReady; // 0x25
    u8 mState; // 0x26 - 0=hidden, 1=entering, 2=visible, 3=leaving
    bool mIdle; // 0x27 - the bar does not fade in or out
    f32 mFadeInDelay; // 0x28 - frames since requestScrollIn(); the bar fades in after 5
    f32 mFullHeight; // 0x2C - of the thumb when all rows fit
    f32 mRowHeight; // 0x30 - how far the thumb moves for a row
    f32 mThumbX; // 0x34
    f32 mThumbTopY; // 0x38 - of the thumb at the first row
    u8 mBarIndex; // 0x3C - 0-5, which of the bars of the layout

    CScrollBar(u8 barIndex);
    virtual ~CScrollBar();

    void loadLayoutArc();
    void UpdateDispatch();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void Teardown();
    bool isReady();
    bool isIdle();
    void setRootPaneTranslate(const nw4r::math::VEC3* pos);
    void requestScrollIn();
    void requestScrollOut();
    void UpdateThumb(u32 visibleRows, u32 rowCount);
    void PlaceThumb(u16 topRow);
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
