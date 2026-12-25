#pragma once

#include <types.h>

#include "kyoshin/cf/CtrlRemoteApi.hpp"
class CTaskGame;

#include "kyoshin/IUICf.hpp"
#include <monolib/scn/IScnRender.hpp>
#include <monolib/core/CPadManager.hpp>

#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CFade.hpp"
#include "kyoshin/CFloorMap.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

// The floor map without the world map.
class CMenuMapSelectSC : public IUICf, public IScnRender {
public:
    CMenuMapSelectSC(CScn* scene);
    virtual ~CMenuMapSelectSC();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuMapSelectSC* create(CProcess* parent, CScn* scene);
    static bool isCreated();

    void beginFadeIn();
    void prepareFloorMap();
    void showMapText();
    void handleInput();
    void resetFloorMapIdle();
    void commitCursorIdle();
    static CMenuMapSelectSC* sInstance;

    CScn* mScene;  // 0x5C
    CTitleAHelp mTitleAHelp;   // 0x60
    CFade mFade;               // 0x98
    CFloorMap mFloorMap;       // 0xC0
    u8 mState;                 // 0x3408
    f32 mTimer;                // 0x340C

    enum MapSelectSCState {
        MAP_SELECT_SC_STATE_WAIT_READY = 0,
        MAP_SELECT_SC_STATE_PREP_FLOOR_MAP = 1,
        MAP_SELECT_SC_STATE_SHOW_MAP_TEXT = 2,
        MAP_SELECT_SC_STATE_FADE_OUT = 3,
        MAP_SELECT_SC_STATE_HANDLE_INPUT = 4,
        MAP_SELECT_SC_STATE_RESET_IDLE = 5,
        MAP_SELECT_SC_STATE_COMMIT_IDLE = 6,
        MAP_SELECT_SC_STATE_DONE = 7
    };
}; // size: 0x3410

