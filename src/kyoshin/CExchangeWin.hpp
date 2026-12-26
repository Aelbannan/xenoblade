#pragma once

#include <types.h>
#include <nw4r/lyt.h>
#include "monolib/lib/CLayoutRegion.hpp"

class CFileHandle;
class CExchangeWin;
class CEventFile;

#include "monolib/work/IWorkEvent.hpp"

// The window that asks before an exchange.
class CExchangeWin : public IWorkEvent {
public:
    CExchangeWin();
    virtual ~CExchangeWin();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    // int, since the callers test the whole word.
    bool isOpen();
    bool isLoaded();
    bool isIdle();

    void loadFile();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void term();
    void requestOpen();
    void requestClose();
    void setTexts(char* text1, char* text2);
    void advanceEnter();
    void advanceExit();

    nw4r::math::VEC3 getPanePos(u8 val);

    CLayoutRegion mMemRegion;                 // 0x04
    CFileHandle* mFileHandle;                      // 0x14
    nw4r::lyt::ArcResourceAccessor* mAccessor;     // 0x18
    nw4r::lyt::Layout* mLayout;                    // 0x1C
    nw4r::lyt::AnimTransform* mAnimTransform;      // 0x20
    bool mOpen;                                         // 0x24
    bool mLoaded;                                       // 0x25
    u8 mState;                                          // 0x26 a WinState
    bool mIdle;                                         // 0x27 no opening or closing animation runs

    enum WinState {
        EXCHANGE_WIN_STATE_CLOSED = 0,
        EXCHANGE_WIN_STATE_ENTERING = 1,
        EXCHANGE_WIN_STATE_OPEN = 2,
        EXCHANGE_WIN_STATE_EXITING = 3
    };
};

