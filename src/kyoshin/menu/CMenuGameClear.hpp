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
 *   0x60  CLayoutRegion mMemRegion (0x10)
 *   0x70  u8 mState (screen state / jump-table index)
 *   0x71  s8 mAnswer (cursor row, wraps 0..1)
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
    /* 0x60 */ CLayoutRegion mMemRegion;
    /* 0x70 */ u8 mState;
    /* 0x71 */ s8 mAnswer; // name-guess
    /* 0x72 */ u8 _72[0x74 - 0x72];
    /* 0x74 */ CSysWin mSysWin;
    /* 0xB0 */ CCur18 mCursor;
    /* 0xC8 */ u8 mItemBlock[0x12120];       // copy of the item block (spItemBlock)
    /* 0x121E8 */ u8 mCharHeads[14][0x18];    // per-character entry header (+0x02)
    /* 0x12338 */ cf::CtrlObjectParamEquipStats mParams[14];

    // Two questions, seven item menus and the save menu, one after the other (name-guess). ITEM<n> is
    // the item kind the menu is opened for.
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
        GAME_CLEAR_ITEM2_MESSAGE_OPENING = 9, // "MNU_sysmes" row 107
        GAME_CLEAR_ITEM2_MESSAGE = 10,
        GAME_CLEAR_ITEM2_MESSAGE_CLOSING = 11,
        GAME_CLEAR_ITEM2_MENU = 12, // CUICfManager::queueGCItemMenu(2)
        GAME_CLEAR_ITEM4_MESSAGE_OPENING = 13, // "MNU_sysmes" row 108
        GAME_CLEAR_ITEM4_MESSAGE = 14,
        GAME_CLEAR_ITEM4_MESSAGE_CLOSING = 15,
        GAME_CLEAR_ITEM4_MENU = 16, // CUICfManager::queueGCItemMenu(4)
        GAME_CLEAR_ITEM5_MESSAGE_OPENING = 17, // "MNU_sysmes" row 109
        GAME_CLEAR_ITEM5_MESSAGE = 18,
        GAME_CLEAR_ITEM5_MESSAGE_CLOSING = 19,
        GAME_CLEAR_ITEM5_MENU = 20, // CUICfManager::queueGCItemMenu(5)
        GAME_CLEAR_ITEM6_MESSAGE_OPENING = 21, // "MNU_sysmes" row 110
        GAME_CLEAR_ITEM6_MESSAGE = 22,
        GAME_CLEAR_ITEM6_MESSAGE_CLOSING = 23,
        GAME_CLEAR_ITEM6_MENU = 24, // CUICfManager::queueGCItemMenu(6)
        GAME_CLEAR_ITEM7_MESSAGE_OPENING = 25, // "MNU_sysmes" row 111
        GAME_CLEAR_ITEM7_MESSAGE = 26,
        GAME_CLEAR_ITEM7_MESSAGE_CLOSING = 27,
        GAME_CLEAR_ITEM7_MENU = 28, // CUICfManager::queueGCItemMenu(7)
        GAME_CLEAR_ITEM8_MESSAGE_OPENING = 29, // "MNU_sysmes" row 112
        GAME_CLEAR_ITEM8_MESSAGE = 30,
        GAME_CLEAR_ITEM8_MESSAGE_CLOSING = 31,
        GAME_CLEAR_ITEM8_MENU = 32, // CUICfManager::queueGCItemMenu(8)
        GAME_CLEAR_ITEM11_MESSAGE_OPENING = 33, // "MNU_sysmes" row 113
        GAME_CLEAR_ITEM11_MESSAGE = 34,
        GAME_CLEAR_ITEM11_MESSAGE_CLOSING = 35,
        GAME_CLEAR_ITEM11_MENU = 36, // CUICfManager::queueGCItemMenu(11)
        GAME_CLEAR_SAVE_MESSAGE_OPENING = 37, // "MNU_sysmes" row 114
        GAME_CLEAR_SAVE_MESSAGE = 38,
        GAME_CLEAR_SAVE_MESSAGE_CLOSING = 39,
        GAME_CLEAR_SAVE_MENU = 40
    };
}; // size: 0x12E60

// Cursor input handlers for the two confirm windows (states 3 and 7).
void ClearMenu_ConfirmInput(CMenuGameClear* menu);
void ClearMenu_CancelInput(CMenuGameClear* menu);
