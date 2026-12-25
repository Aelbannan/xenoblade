#pragma once

#include <types.h>

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CBaseCur.hpp"

#include <nw4r/lyt.h>
#include <revolution/gx/GXTypes.h>
#include "kyoshin/code_80135FDC_State.hpp"

class ITitleMenu;

// The logo that comes in with the menu.
class CTitleLogo {
public:
    CTitleLogo();
    virtual ~CTitleLogo();

    /* 0x04 */ nw4r::lyt::ArcResourceAccessor* mArcResAcc;
    /* 0x08 */ nw4r::lyt::Layout* mpLayout;
    /* 0x0C */ nw4r::lyt::AnimTransform* mAnimIn;
    /* 0x10 */ nw4r::lyt::AnimTransform* mAnimLoop;
    /* 0x14 */ nw4r::lyt::AnimTransform* mAnimOut;
    /* 0x18 */ u8 mActive; // drawn and updated. name-guess
    /* 0x19 */ u8 mIdle; // 1 while no in or out animation runs
    /* 0x1A */ u8 mState; // State
    // mState. name-guess
    enum State {
        LOGO_STATE_CLOSED = 0,
        LOGO_STATE_IN = 1,
        LOGO_STATE_LOOP = 2,
        LOGO_STATE_OUT = 3
    };

    void build(nw4r::lyt::ArcResourceAccessor* arcResAcc);
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void release();
    void beginOpen();
    void beginClose();
    void skipIn(); // name-guess
    void bindInAnim();
    void bindLoopAnim();
    void bindOutAnim();

    // One handler per state.
    void stepClosed();
    void stepIn();
    void stepLoop();
    void stepOut();
    static void (CTitleLogo::*sStateFuncs[4])();
};

// The "press any button" text and the menu below the logo.
class CTitleMenu {
public:
    CTitleMenu();
    virtual ~CTitleMenu();

    /* 0x04 */ nw4r::lyt::ArcResourceAccessor* mArcResAcc;
    /* 0x08 */ nw4r::lyt::Layout* mpLayout;
    /* 0x0C */ nw4r::lyt::AnimTransform* mAnimAnyKeyIn;
    /* 0x10 */ nw4r::lyt::AnimTransform* mAnimAnyKeyLoop;
    /* 0x14 */ nw4r::lyt::AnimTransform* mAnimAnyKeyOn; // a button was pressed
    /* 0x18 */ nw4r::lyt::AnimTransform* mAnimIn;
    /* 0x1C */ nw4r::lyt::AnimTransform* mAnimLoop;
    /* 0x20 */ nw4r::lyt::AnimTransform* mAnimOut;
    /* 0x24 */ u8 mActive; // drawn and updated. name-guess
    /* 0x25 */ u8 mIdle; // 1 while no in, on or out animation runs
    /* 0x26 */ u8 mState; // State
    // mState. name-guess
    enum State {
        MENU_STATE_CLOSED = 0,
        MENU_STATE_ANY_KEY_IN = 1,
        MENU_STATE_ANY_KEY = 2,
        MENU_STATE_ANY_KEY_ON = 3,
        MENU_STATE_IN = 4,
        MENU_STATE_LOOP = 5,
        MENU_STATE_OUT = 6
    };

    void build(nw4r::lyt::ArcResourceAccessor* arcResAcc);
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void release();
    void beginAnyKey();
    void decideAnyKey(); // name-guess
    void beginOpen();
    void beginClose();
    void skipIn(); // name-guess
    void bindAnyKeyInAnim();
    void bindAnyKeyLoopAnim();
    void bindAnyKeyOnAnim();
    void bindInAnim();
    void bindLoopAnim();
    void bindOutAnim();
    nw4r::math::VEC3 calcCursorPos(u8 val);

    // One handler per state.
    void stepClosed();
    void stepAnyKeyIn();
    void stepAnyKey();
    void stepAnyKeyOn();
    void stepIn();
    void stepLoop();
    void stepOut();
    static void (CTitleMenu::*sStateFuncs[7])();
};

// The title screen.
class CTitle : public IWorkEvent {
public:
    CTitle();
    virtual ~CTitle();
    virtual bool OnFileEvent(CEventFile* pEventFile) override;

    /* 0x04 */ CLayoutRegion mMemRegion;
    /* 0x14 */ CFileHandle* mArcFile;
    /* 0x18 */ nw4r::lyt::ArcResourceAccessor* mArcResAcc;
    /* 0x1C */ u8 mLoaded; // 1 once the layouts are built
    /* 0x1D */ u8 pad_0x1D[0x03];
    /* 0x20 */ ITitleMenu* mpAction; // told the chosen entry. name-guess
    /* 0x24 */ u8 mState; // State
    /* 0x25 */ s8 mCursor; // menu entry; -1 until the check for save data has ended. name-guess
    /* 0x26 */ u8 pad_0x26[0x06];
    /* 0x2C */ CTitleLogo mLogo;
    /* 0x48 */ CTitleMenu mMenu;
    /* 0x70 */ CCur18 mCur;
    // mState. name-guess
    enum State {
        TITLE_STATE_CLOSED = 0,
        TITLE_STATE_ANY_KEY_IN = 1,
        TITLE_STATE_ANY_KEY = 2,
        TITLE_STATE_ANY_KEY_ON = 3,
        TITLE_STATE_IN = 4,
        TITLE_STATE_SELECT = 5,
        TITLE_STATE_OUT = 6
    };

    void startLoad();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void teardown();
    int isLoadDone();
    int isIdle();
    void beginOpen();
    void beginClose();
    void decideAnyKey(); // name-guess
    void moveCursorUp();
    void moveCursorDown();
    int confirmSelection();
    void skipIn(); // name-guess

    // One handler per state.
    void stepClosed();
    void stepAnyKeyIn();
    void stepAnyKey();
    void stepAnyKeyOn();
    void stepIn();
    void stepSelect();
    void stepOut();
    static void (CTitle::*sStateFuncs[7])();
}; // sizeof 0x88

void CTitle_fileEventCallback(void* a, unsigned int b, unsigned char v);
int NandTitleFile(void (*pCallback)(void*, unsigned int, unsigned char));

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CTitleAHelp.hpp"  // setGXColorS10 (defined in CTitleAHelp.cpp)
