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

// Kizuna gram (affinity chart) screen shown on the World Map.
// IUICf task + IScnRender render-callback subobject at offset +0x58.
//
// Layout (recovered from retail member offsets):
//   0x00: CTTask<IUICf> / IUICf base (0x54/0x55 flags)
//   0x58: IScnRender (render-callback subobject, vptr)
//   0x5C: CProcess* parent reference
//   0x60: CTitleAHelp
//   0x98: CKizunagram (the chart)
//  0x178: CPcKizunagram
//  0x1C4: CLoad
//  0x1F4: CFade
//  0x21C: u8 mState (screen state machine byte, Move dispatch 0..10)
class CMenuKizunagram : public IUICf, public IScnRender {
public:
    CMenuKizunagram(CScn* pScene, int b);
    virtual ~CMenuKizunagram();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuKizunagram* create(CProcess* parent, CScn* pScene, int b);
    static u32 isCreated();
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
    /* 0x21C */ u8 mState;
    /* 0x21D */ u8 mHelpVisible;
    /* 0x21E */ u8 mShowAll; // name-guess
}; // size: 0x220 (allocation size used by CMenuKizunagram::create)
