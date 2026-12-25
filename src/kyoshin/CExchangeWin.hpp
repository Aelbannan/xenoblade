#pragma once

#include <types.h>
#include <nw4r/lyt.h>
#include "monolib/lib/CLayoutRegion.hpp"

class CFileHandle;
class CExchangeWin;
class CEventFile;

#include "monolib/work/IWorkEvent.hpp"

/* CExchangeWin - item-exchange confirmation window (retail vtable
   __vt__12CExchangeWin, IWorkEvent base list): receives its layout archive
   through IWorkEvent::OnFileEvent. */
class CExchangeWin : public IWorkEvent {
public:
    CExchangeWin();
    virtual ~CExchangeWin();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    // Retail's callers compare the full word: int, though the bodies return bytes.
    int isOpen();
    int isLoaded();
    int isIdle();

    void ExWin_LoadFile();
    void ExWin_TickUpdate();
    void ExWin_DrawLayout(nw4r::lyt::DrawInfo* drawInfo);
    void ExWin_Teardown();
    void ExWin_RequestOpen();
    void ExWin_RequestClose();
    void ExWin_SetTwoTexts(char* text1, char* text2);
    void ExWin_AdvanceEnter();
    void ExWin_AdvanceExit();

    nw4r::math::VEC3 getPanePos(u8 val);

    CLayoutRegion mMemRegion;                 // 0x04
    CFileHandle* mFileHandle;                      // 0x14
    nw4r::lyt::ArcResourceAccessor* mAccessor;     // 0x18
    nw4r::lyt::Layout* mLayout;                    // 0x1C
    nw4r::lyt::AnimTransform* mAnimTransform;      // 0x20
    u8 mOpen;                                           // 0x24
    u8 mLoaded;                                         // 0x25
    u8 mState;                                          // 0x26 a WinState
    u8 mIdle;                                           // 0x27 no opening or closing animation runs

    enum WinState {
        EXCHANGE_WIN_STATE_CLOSED = 0,
        EXCHANGE_WIN_STATE_ENTERING = 1,
        EXCHANGE_WIN_STATE_OPEN = 2,
        EXCHANGE_WIN_STATE_EXITING = 3
    };
};

