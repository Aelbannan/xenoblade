#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CKizunagram.hpp"
#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/CLoad.hpp"
#include "kyoshin/CFade.hpp"

class CProcess;

// The affinity chart and the pages of its characters.
class CMenuKizunagram : public IUICf, public IScnRender {
public:
    CMenuKizunagram(CScn* pScene, int b);
    virtual ~CMenuKizunagram();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuKizunagram* create(CProcess* parent, CScn* pScene, int b);
    static bool isCreated();
    static CMenuKizunagram* sInstance;

private:
    void KizunagramBeginFadeIn();
    void KizunagramBeginLoadFadeIn();
    void KizunagramConfirmChartAdvance();
    void KizunagramOpenCharWindow();
    void KizunagramDriveChart();
    void requestRemove();
    void KizunagramAdvanceToPcWin();
    void KizunagramAdvanceToState9();
    void KizunagramHandleCharInput();
    void KizunagramAdvanceToState7();
    void KizunagramReopenCharWindow();

public:

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ CTitleAHelp mTitleAHelp;
    /* 0x98 */ CKizunagram mKizunagram;
    /* 0x178 */ CPcKizunagram mPcKizunagram;
    /* 0x1C4 */ CLoad mLoad;
    /* 0x1F4 */ CFade mFade;
    // mState (name-guess): the chart, and the page of a character in its place
    enum State {
        STATE_LOADING = 0,
        STATE_FADE_IN = 1,
        STATE_LOADING_CHART = 2,
        STATE_OPENING_CHART = 3,
        STATE_CHART = 4,
        STATE_CLOSING = 5,
        STATE_CLOSING_CHART = 6,
        STATE_REOPENING_CHART = 7,
        STATE_OPENING_PAGE = 8,
        STATE_PAGE = 9,
        STATE_CLOSING_PAGE = 10
    };

    /* 0x21C */ u8 mState;
    /* 0x21D */ u8 mHelpVisible;
    /* 0x21E */ u8 mShowAll; // name-guess
}; // size: 0x220
