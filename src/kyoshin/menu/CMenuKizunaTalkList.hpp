#pragma once

#include <types.h>
#include <monolib/work/CProcess.hpp>
#include <monolib/scn/IScnRender.hpp>
#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CKizunaTalkList.hpp"

// The screen with the list of the heart-to-hearts.
class CMenuKizunaTalkList : public IUICf, public IScnRender {
public:
    CMenuKizunaTalkList(CScn* scene);
    virtual ~CMenuKizunaTalkList();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuKizunaTalkList* create(CProcess* registParent, CScn* scene);

    static bool isCreated();

    void beginOpen();
    void waitOpen();
    void handleInput();
    void waitClose();
    static CMenuKizunaTalkList* sInstance;

    CScn* mScene;  // 0x5C
    CBgTex mBgTex;                   // 0x60
    CTitleAHelp mTitleAHelp;         // 0x80
    CKizunaTalkList mKizunaTalkList; // 0xB8
    u8 mState;                       // 0x154C

    enum State { // name-guess
        KIZUNA_TALK_LIST_STATE_LOADING = 0,
        KIZUNA_TALK_LIST_STATE_OPENING = 1,
        KIZUNA_TALK_LIST_STATE_INPUT = 2,
        KIZUNA_TALK_LIST_STATE_CLOSING = 3,
        KIZUNA_TALK_LIST_STATE_CLOSED = 4
    };
};
