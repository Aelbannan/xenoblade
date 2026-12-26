#pragma once

#include <types.h>
#include <monolib/scn/IScnRender.hpp>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CItemBoxGrid.hpp"

// The menu for the items of one kind after the game was cleared (GC = game clear).
class CMenuGCItem : public IUICf, public IScnRender {
public:
    CMenuGCItem(CScn* scene, u32 category);
    virtual ~CMenuGCItem();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuGCItem* create(CProcess* registParent, CScn* scene, u32 category);
    void handleInput();

    static bool isCreated();
    static CMenuGCItem* sInstance;

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ CBgTex mBgTex;
    /* 0x80 */ CTitleAHelp mTitleAHelp;
    /* 0xB8 */ CItemBoxGrid mItemBoxGrid;
    /* 0x4AC4 */ u8 mState; // a State
    /* 0x4AC5 */ u8 mCategory; // an ItemKind, 0 for all

    enum State {
        MENU_GC_ITEM_STATE_INIT = 0,
        MENU_GC_ITEM_STATE_OPENING = 1,
        MENU_GC_ITEM_STATE_INPUT = 2,
        MENU_GC_ITEM_STATE_CLOSING = 3
    };
}; // size: 0x4AC6
