#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/CLayoutRegion.hpp"

class CProcess;
class CScn;

// The screen after the game was cleared.
class CMenuGameClear : public IUICf, public IScnRender {
public:
    CMenuGameClear(CScn* scene);
    virtual ~CMenuGameClear();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuGameClear* create(CProcess* parent, CScn* scene);

    static bool isCreated();

    // Input of GAME_CLEAR_START_ASK and GAME_CLEAR_END_ASK.
    void handleStartAsk();
    void handleEndAsk();
    void placeCursor();
    void closeQuestion();
    void openMessage(int row);
    static CMenuGameClear* sInstance;

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ CLayoutRegion mMemRegion;
    /* 0x70 */ u8 mState;
    /* 0x71 */ s8 mAnswer; // name-guess
    /* 0x72 */ u8 pad_72[0x74 - 0x72];
    /* 0x74 */ CSysWin mSysWin;
    /* 0xB0 */ CCur18 mCursor;
    /* 0xC8 */ u8 mItemBlock[0x12120];       // copy of the item block (spItemBlock)
    /* 0x121E8 */ u8 mCharItemIds[14][0x18];  // mItemIds of every CtrlObjectParamEntry
    /* 0x12338 */ cf::CtrlObjectParamEquipStats mParams[14];

    // Two questions, seven item menus and the save menu, one after the other (name-guess). The item
    // menus are named after their ItemKind.
    enum State {
        GAME_CLEAR_START = 0, // waits for the message window
        GAME_CLEAR_END = 1,
        GAME_CLEAR_START_ASK_OPENING = 2, // "MNU_sysmes" row 101
        GAME_CLEAR_START_ASK = 3,
        GAME_CLEAR_START_ASK_CLOSING = 4,
        GAME_CLEAR_HINT = 5, // help about the arts
        GAME_CLEAR_END_ASK_OPENING = 6, // "MNU_sysmes" row 104
        GAME_CLEAR_END_ASK = 7,
        GAME_CLEAR_END_ASK_CLOSING = 8, // no: back to the first question, with the items of before
        GAME_CLEAR_WEAPON_MESSAGE_OPENING = 9, // "MNU_sysmes" row 107
        GAME_CLEAR_WEAPON_MESSAGE = 10,
        GAME_CLEAR_WEAPON_MESSAGE_CLOSING = 11,
        GAME_CLEAR_WEAPON_MENU = 12,
        GAME_CLEAR_HEAD_MESSAGE_OPENING = 13, // "MNU_sysmes" row 108
        GAME_CLEAR_HEAD_MESSAGE = 14,
        GAME_CLEAR_HEAD_MESSAGE_CLOSING = 15,
        GAME_CLEAR_HEAD_MENU = 16,
        GAME_CLEAR_BODY_MESSAGE_OPENING = 17, // "MNU_sysmes" row 109
        GAME_CLEAR_BODY_MESSAGE = 18,
        GAME_CLEAR_BODY_MESSAGE_CLOSING = 19,
        GAME_CLEAR_BODY_MENU = 20,
        GAME_CLEAR_ARM_MESSAGE_OPENING = 21, // "MNU_sysmes" row 110
        GAME_CLEAR_ARM_MESSAGE = 22,
        GAME_CLEAR_ARM_MESSAGE_CLOSING = 23,
        GAME_CLEAR_ARM_MENU = 24,
        GAME_CLEAR_WAIST_MESSAGE_OPENING = 25, // "MNU_sysmes" row 111
        GAME_CLEAR_WAIST_MESSAGE = 26,
        GAME_CLEAR_WAIST_MESSAGE_CLOSING = 27,
        GAME_CLEAR_WAIST_MENU = 28,
        GAME_CLEAR_LEGG_MESSAGE_OPENING = 29, // "MNU_sysmes" row 112
        GAME_CLEAR_LEGG_MESSAGE = 30,
        GAME_CLEAR_LEGG_MESSAGE_CLOSING = 31,
        GAME_CLEAR_LEGG_MENU = 32,
        GAME_CLEAR_MATERIAL_MESSAGE_OPENING = 33, // "MNU_sysmes" row 113
        GAME_CLEAR_MATERIAL_MESSAGE = 34,
        GAME_CLEAR_MATERIAL_MESSAGE_CLOSING = 35,
        GAME_CLEAR_MATERIAL_MENU = 36,
        GAME_CLEAR_SAVE_MESSAGE_OPENING = 37, // "MNU_sysmes" row 114
        GAME_CLEAR_SAVE_MESSAGE = 38,
        GAME_CLEAR_SAVE_MESSAGE_CLOSING = 39,
        GAME_CLEAR_SAVE_MENU = 40
    };
}; // size: 0x12E60

