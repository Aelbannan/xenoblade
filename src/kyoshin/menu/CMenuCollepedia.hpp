#pragma once

#include <types.h>
#include <monolib/scn/IScnRender.hpp>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CCollepedia.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"

class CScn;

// The screen of the Collepedia.
class CMenuCollepedia : public IUICf, public IScnRender {
public:
    CMenuCollepedia(CScn* scene);
    virtual ~CMenuCollepedia();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuCollepedia* create(CProcess* registParent, CScn* scene);
    static int isCreated();
    static CMenuCollepedia* sInstance;

    void Colle_NavigateBack();
    void Colle_CloseMenu();
    void Colle_OpenMenu();
    void Colle_HandleInput();
    void Colle_BeginOpen();
    void Colle_MarkClosing();

    CScn* mScene;                 // 0x5C: owning scene
    CBgTex mBgTex;                // 0x60
    CTitleAHelp mTitleAHelp;      // 0x80
    CCollepedia mCollepedia;      // 0xB8 (0x28FC bytes -> 0x29B4)
    u8 mState;                    // 0x29B4
    f32 mTimer;                   // 0x29B8

    enum State {
        COLLEPEDIA_STATE_BEGIN_OPEN = 0,
        COLLEPEDIA_STATE_OPEN_MENU = 1,
        COLLEPEDIA_STATE_HANDLE_INPUT = 2,
        COLLEPEDIA_STATE_MARK_CLOSING = 3,
        COLLEPEDIA_STATE_CLOSED = 4
    };

};

extern u32 __ptmf_null[3];

