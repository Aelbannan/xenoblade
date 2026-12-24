#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"

class CProcess;
class CScn;

/*
 * Game-clear menu screen (singleton, built by create()).
 *
 * Layout: the IUICf task base (CTTask<IUICf>, 0x00-0x57), the IScnRender
 * subobject at 0x58, then the members:
 *   0x58  IScnRender subobject (sub-vtable)
 *   0x5C  CScn* mScene (owning scene)
 *   0x60  UnkClass_8045F564 mMemRegion (0x10)
 *   0x70  u8 mField70 (screen state / jump-table index)
 *   0x71  s8 mField71 (cursor row, wraps 0..1)
 *   0x74  CSysWin storage (0x3C)
 *   0xB0  CCur18 mCursor (0x18)
 *   0xC8  item-block snapshot (0x12120)
 *   0x121E8  per-character entry headers (14 x 0x18)
 *   0x12338  cf::CtrlObjectParamEquipStats mParams[14] (14 x 0xCC)
 *   size 0x12E60
 */
class CMenuGameClear : public IUICf, public IScnRender {
public:
    CMenuGameClear(CScn* scene);
    virtual ~CMenuGameClear();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuGameClear* create(CProcess* parent, CScn* scene);

    static u32 isCreated();
    static CMenuGameClear* sInstance;

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ UnkClass_8045F564 mMemRegion;
    /* 0x70 */ u8 mField70;
    /* 0x71 */ s8 mField71;
    /* 0x72 */ u8 _72[0x74 - 0x72];
    /* 0x74 */ CSysWin mSysWin;
    /* 0xB0 */ CCur18 mCursor;
    /* 0xC8 */ u8 mItemBlock[0x12120];       // copy of the item block (spItemBlock)
    /* 0x121E8 */ u8 mCharHeads[14][0x18];    // per-character entry header (+0x02)
    /* 0x12338 */ cf::CtrlObjectParamEquipStats mParams[14];

    enum State {
        GAME_CLEAR_STATE_0 = 0,
        GAME_CLEAR_STATE_1 = 1,
        GAME_CLEAR_STATE_2 = 2,
        GAME_CLEAR_STATE_3 = 3,
        GAME_CLEAR_STATE_4 = 4,
        GAME_CLEAR_STATE_5 = 5,
        GAME_CLEAR_STATE_6 = 6,
        GAME_CLEAR_STATE_7 = 7,
        GAME_CLEAR_STATE_8 = 8,
        GAME_CLEAR_STATE_9 = 9,
        GAME_CLEAR_STATE_10 = 10,
        GAME_CLEAR_STATE_11 = 11,
        GAME_CLEAR_STATE_12 = 12,
        GAME_CLEAR_STATE_13 = 13,
        GAME_CLEAR_STATE_14 = 14,
        GAME_CLEAR_STATE_15 = 15,
        GAME_CLEAR_STATE_16 = 16,
        GAME_CLEAR_STATE_17 = 17,
        GAME_CLEAR_STATE_18 = 18,
        GAME_CLEAR_STATE_19 = 19,
        GAME_CLEAR_STATE_20 = 20,
        GAME_CLEAR_STATE_21 = 21,
        GAME_CLEAR_STATE_22 = 22,
        GAME_CLEAR_STATE_23 = 23,
        GAME_CLEAR_STATE_24 = 24,
        GAME_CLEAR_STATE_25 = 25,
        GAME_CLEAR_STATE_26 = 26,
        GAME_CLEAR_STATE_27 = 27,
        GAME_CLEAR_STATE_28 = 28,
        GAME_CLEAR_STATE_29 = 29,
        GAME_CLEAR_STATE_30 = 30,
        GAME_CLEAR_STATE_31 = 31,
        GAME_CLEAR_STATE_32 = 32,
        GAME_CLEAR_STATE_33 = 33,
        GAME_CLEAR_STATE_34 = 34,
        GAME_CLEAR_STATE_35 = 35,
        GAME_CLEAR_STATE_36 = 36,
        GAME_CLEAR_STATE_37 = 37,
        GAME_CLEAR_STATE_38 = 38,
        GAME_CLEAR_STATE_39 = 39,
        GAME_CLEAR_STATE_40 = 40
    };
}; // size: 0x12E60

// Cursor input handlers for the two confirm windows (states 3 and 7).
void ClearMenu_ConfirmInput(CMenuGameClear* menu);
void ClearMenu_CancelInput(CMenuGameClear* menu);
