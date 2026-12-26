#pragma once

#include <types.h>
#include <nw4r/lyt.h>

#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"

class CFileHandle;
class CEventFile;

// The small menu with the sort orders: up to 32 entries, five of them visible.
class CSortMenu : public IWorkEvent {
public:
    CLayoutRegion mMemRegion;               // +0x04
    CFileHandle* mFileHandle;                   // +0x14
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x18
    nw4r::lyt::Layout* mpLayout;                // +0x1C
    nw4r::lyt::AnimTransform* mpAnimTrans0;     // +0x20 open/close
    nw4r::lyt::AnimTransform* mpAnimTrans1;     // +0x24 info in/out
    bool mOpen;                                 // +0x28 visible / running
    bool mLoaded;                               // +0x29 layout built
    u8 mState;                                  // +0x2A
    bool mIdle;                                 // +0x2B accepts input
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
    bool IsReady();
    bool IsOpen();
    bool IsIdle();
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

