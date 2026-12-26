#pragma once

#include <types.h>
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"

namespace nw4r {
namespace lyt {
class Layout;
class DrawInfo;
class AnimTransform;
class ArcResourceAccessor;
}
}

class CFileHandle;
class CEventFile;

// The window that asks for a number of items.
class CNumSelect : public IWorkEvent {
public:
    CNumSelect(u8 caption);
    virtual ~CNumSelect();

    void LoadFiles();
    void UpdateStates();
    void DrawLayout(nw4r::lyt::DrawInfo* drawInfo);
    void UnloadFiles();
    bool IsLoaded();
    bool IsOpen();
    bool IsIdle();
    void SetItemName(char* name);
    void SetCount(u8 count);
    void SetTotal(int value);
    void Open();
    void Close();
    void CountUp();
    void CountDown();
    void SetArrowVisible(bool visible);
    void UpdateOpen();
    void UpdateClose();
    void UpdateCountUp();
    void UpdateCountDown();

    virtual bool OnFileEvent(CEventFile* evt);

    /* 0x04 */ CLayoutRegion mMemRegion;
    /* 0x14 */ CFileHandle* mFileHandle;
    /* 0x18 */ nw4r::lyt::ArcResourceAccessor* mArcResAcc;
    /* 0x1C */ nw4r::lyt::Layout* mpLayout;
    /* 0x20 */ nw4r::lyt::AnimTransform* mAnimIn;
    /* 0x24 */ nw4r::lyt::AnimTransform* mAnimLoop;
    /* 0x28 */ nw4r::lyt::AnimTransform* mAnimOn;
    /* 0x2C */ bool mOpen;   // opening, open or closing
    /* 0x2D */ bool mLoaded;
    /* 0x2E */ bool mIdle;   // neither opening nor closing
    /* 0x2F */ u8 mState;    // a NumSelectState
    /* 0x30 */ u8 mCaption; // row 11 (0) or 12 (1) of MNU_shop above the number

    enum NumSelectState {
        NUM_SELECT_STATE_CLOSED = 0,
        NUM_SELECT_STATE_OPENING = 1,
        NUM_SELECT_STATE_OPEN = 2,
        NUM_SELECT_STATE_CLOSING = 3,
        NUM_SELECT_STATE_COUNT_UP = 4,
        NUM_SELECT_STATE_COUNT_DOWN = 5
    };
};
