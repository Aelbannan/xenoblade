#pragma once

#include <types.h>
#include <monolib/work/CProcess.hpp>
#include <monolib/scn/IScnRender.hpp>
#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CKizunaTalkList.hpp"

struct CPad;

// The list of the affinity talks.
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

    // Phase handlers referenced by Move() before their definitions below.
    void show();
    void waitOpen();
    void handleInput();
    void finish();
    static CMenuKizunaTalkList* sInstance;

    CScn* mScene;  // 0x5C
    CBgTex mBgTex;                   // 0x60
    CTitleAHelp mTitleAHelp;         // 0x80
    CKizunaTalkList mKizunaTalkList; // 0xB8
    u8 mState;                       // 0x154C

    enum State { // name-guess
        KIZUNA_TALK_LIST_STATE_SHOW = 0,
        KIZUNA_TALK_LIST_STATE_WAIT_OPEN = 1,
        KIZUNA_TALK_LIST_STATE_INPUT = 2,
        KIZUNA_TALK_LIST_STATE_FINISH = 3,
        KIZUNA_TALK_LIST_STATE_CLOSED = 4
    };
};
