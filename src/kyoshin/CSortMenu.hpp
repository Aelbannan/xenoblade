#pragma once

#include <types.h>
#include <nw4r/lyt.h>

#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"

class CFileHandle;
class CEventFile;

// Mirror of nw4r::lyt::Pane's size fields (mSize @ +0x4C: width, height).
// nw4r hides these members (protected); used for raw field access in matching.
struct PaneSizeRegion {
    f32 width;   // +0x4C
    f32 height;  // +0x50
};

/* Pop-up sort-order list (up to 32 entries, 5 visible rows) with its own
layout archive and scroll bar. Receives the archive through
IWorkEvent::OnFileEvent (retail __RTTI__9CSortMenu, IWorkEvent base list).

mState: 0 closed, 1 opening, 2 open-info anim, 3 open/idle, 4 closing-info,
5 closing. */
class CSortMenu : public IWorkEvent {
public:
    UnkClass_8045F564 mMemRegion;               // +0x04
    CFileHandle* mFileHandle;                   // +0x14
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x18
    nw4r::lyt::Layout* mpLayout;                // +0x1C
    nw4r::lyt::AnimTransform* mpAnimTrans0;     // +0x20 open/close
    nw4r::lyt::AnimTransform* mpAnimTrans1;     // +0x24 info in/out
    u8 mOpen;                                   // +0x28 visible / running
    u8 mLoaded;                                 // +0x29 layout built
    u8 mState;                                  // +0x2A
    u8 mIdle;                                   // +0x2B accepts input
    CScrollBar mScrollBar;                      // +0x2C
    const char* mEntries[32];                   // +0x6C
    u8 mCount;                                  // +0xEC
    s8 mCursor;                                 // +0xED visible row
    s8 mTop;                                    // +0xEE first visible entry

    CSortMenu();
    virtual ~CSortMenu();

    void Init();
    void Move();
    void Draw(nw4r::lyt::DrawInfo* drawInfo);
    void Term();
    int IsReady();
    int IsOpen();
    int IsIdle();
    void Open();
    void Close();
    void SetPos(const nw4r::math::VEC3* pos);
    nw4r::math::VEC3 GetCursorPos();
    void Clear();
    void Add(const char* entry);
    void SetSelect(u8 select);
    void CursorUp();
    void CursorDown();
    void PageUp();
    void PageDown();
    u8 GetSelect();
    u8 GetCursor();
    u8 GetTop();
    void CalcSelect(int category, u8* outCursor, u8* outTop);
    void StateOpen();
    void StateOpenInfo();
    void StateCloseInfo();
    void StateClose();
    void Refresh();

    virtual bool OnFileEvent(CEventFile* pEventFile);

    enum SortMenuState {
        SORT_MENU_STATE_CLOSED = 0,
        SORT_MENU_STATE_OPENING = 1,
        SORT_MENU_STATE_OPENING_INFO = 2,
        SORT_MENU_STATE_OPEN = 3,
        SORT_MENU_STATE_CLOSING_INFO = 4,
        SORT_MENU_STATE_CLOSING = 5
    };
};

