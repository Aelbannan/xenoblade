#pragma once

#include <types.h>
#include <nw4r/lyt.h>
#include <nw4r/math/math_types.h>

#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/CEventFile.hpp"

struct CTagProcessor;

// System message window: loads its layout from menu/jp/SysWin.arc, opens and closes
// with an animation and shows one or two lines of text with or without buttons.
class CSysWin : public IWorkEvent {
public:
    CSysWin(u8 kind);
    virtual ~CSysWin();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    virtual void loadSystemArc();

    int isReady();      // +0x28
    int isOpened();     // +0x34
    int isActive();     // +0x36

    void dispatchPhase();
    void drawLayout(nw4r::lyt::DrawInfo* drawInfo);
    void termLayout();
    void openPhase1();
    void advancePhase3();
    void switchKindPane(int kind);
    void setKindContent(char* textA, char* textB);
    void setTwoTextValues(char* textA, char* textB);
    void applyKind(u8 kind);
    void phase1To2Advance();
    void syncKindAdvance();
    void rewindToPhase0();
    void setupAfterLoad();

    // Screen position of the idx-th "txt_slct%02d" pane of `window`, scaled by its
    // "nul_proportion" pane.
    static nw4r::math::VEC3 getPaneScreenPos(CSysWin* window, u8 idx);

    CLayoutRegion mMemRegion;     // +0x04 - scratch region for layout build
    CFileHandle* mFileHandle;         // +0x14 - loaded System.arc file handle
    CTagProcessor* mTagProcessor;     // +0x18 - window tag processor (allocated in OnFileEvent)
    nw4r::lyt::ArcResourceAccessor* mArcAccessor;  // +0x1C - System.arc resource accessor
    nw4r::lyt::Layout* mLayout;       // +0x20
    nw4r::lyt::AnimTransform* mAnimTrans;  // +0x24
    u8 mReady;                                          // +0x28 0 while the archive is loading
    nw4r::lyt::Pane* mClosePane;                        // +0x2C "nul_close00"
    nw4r::lyt::Pane* mSelectPane;                       // +0x30 "nul_slct"
    u8 mOpened;                                         // +0x34
    u8 mPhase;                                          // +0x35 a Phase
    u8 mActive;                                         // +0x36 0 while the window opens or closes
    u8 mKind;                                           // +0x37 a WindowKind
    u8 mAppliedKind;                                    // +0x38 kind of the button help on show, 5 none
    u8 mClassicController;                              // +0x39 the button help on show is for the classic controller

    enum WindowKind {
        SYS_WIN_KIND_CLOSE_SINGLE = 0,
        SYS_WIN_KIND_CLOSE_DOUBLE = 1,
        SYS_WIN_KIND_SELECT_SINGLE = 2,
        SYS_WIN_KIND_SELECT_DOUBLE = 3
    };

    // The states of mPhase.
    enum Phase {
        SYS_WIN_PHASE_CLOSED = 0,
        SYS_WIN_PHASE_OPENING = 1,
        SYS_WIN_PHASE_OPEN = 2,
        SYS_WIN_PHASE_CLOSING = 3
    };
};

// Second form of the window with a layout of its own. Dead-stripped in retail; only its name
// and files are attested (string pool of CSysWin.cpp). The base is inferred: loadSystemArc
// is virtual in CSysWin although nothing in the game overrides it.
class CSysWin2 : public CSysWin {
public:
    CSysWin2(u8 kind);
    virtual ~CSysWin2();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    virtual void loadSystemArc();
};
