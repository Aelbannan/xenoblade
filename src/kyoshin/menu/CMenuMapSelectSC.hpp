#pragma once

#include <types.h>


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
    void loadFloorMap();
    void openFloorMap();
    void handleInput();
    void close();
    void jumpToLandmark();
    static CMenuMapSelectSC* sInstance;

    CScn* mScene;  // 0x5C
    CTitleAHelp mTitleAHelp;   // 0x60
    CFade mFade;               // 0x98
    CFloorMap mFloorMap;       // 0xC0
    u8 mState;                 // 0x3408
    f32 mTimer;                // 0x340C

    // Named after what each step does or waits for (name-guess).
    enum MapSelectSCState {
        MAP_SELECT_SC_STATE_LOADING = 0,
        MAP_SELECT_SC_STATE_FLOOR_SETUP = 1,
        MAP_SELECT_SC_STATE_FLOOR_LOAD = 2,
        MAP_SELECT_SC_STATE_WAIT_FLOOR_FADE = 3,
        MAP_SELECT_SC_STATE_FLOOR_MAP = 4,
        MAP_SELECT_SC_STATE_CLOSING = 5,
        MAP_SELECT_SC_STATE_JUMP = 6,
        MAP_SELECT_SC_STATE_DONE = 7
    };
}; // size: 0x3410

