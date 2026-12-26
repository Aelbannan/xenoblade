#pragma once

#include <types.h>
#include <monolib/scn/IScnRender.hpp>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CFade.hpp"
#include "kyoshin/CFloorMap.hpp"
#include "kyoshin/CMapSel.hpp"

class CProcess;

// World map screen UI process (IUICf task + IScnRender render callback).
class CMenuMapSelect : public IUICf, public IScnRender {
public:
    CMenuMapSelect(CScn* scene);
    virtual ~CMenuMapSelect();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    // Only one world map menu exists at a time (subsequent calls return NULL).
    static CMenuMapSelect* create(CProcess* parent, CScn* scene);

    void handleWorldMapInput();

    static bool isCreated();

    void setupFloorMap();
    void updateHelpRow();
    void scrollFloorMap(const CPad* pad);
    void closeMainMenu();
    void decide();
    void cancel();
    void handleFloorMapInput();
    static CMenuMapSelect* sInstance;

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ CBgTex mBgTex;
    /* 0x80 */ CTitleAHelp mTitleAHelp;
    /* 0xB8 */ CMapSel mMapSel;
    /* 0x16C */ CFade mFade;
    /* 0x194 */ CFloorMap mFloorMap;
    /* 0x34DC */ u8 mState;
    /* 0x34E0 */ f32 mTimer;

    enum State {
        MAP_SELECT_STATE_WAIT_RESOURCES = 0,
        MAP_SELECT_STATE_WAIT_MAP = 1,
        MAP_SELECT_STATE_WORLD_MAP = 2,
        MAP_SELECT_STATE_FLAG_READY = 3,
        MAP_SELECT_STATE_FLOOR_SETUP = 4,
        MAP_SELECT_STATE_FLOOR_LOAD = 5,
        MAP_SELECT_STATE_WAIT_FLOOR_FADE = 6,
        MAP_SELECT_STATE_FLOOR_MAP = 7,
        MAP_SELECT_STATE_FLOOR_EXIT = 8,
        MAP_SELECT_STATE_WAIT_EXIT_FADE = 9,
        MAP_SELECT_STATE_EXIT_SCENE = 10,
        MAP_SELECT_STATE_COMPLETE = 11
    };
}; // size: 0x34E4
