#pragma once

#include <types.h>
#include "kyoshin/MenuUtil.hpp"

#include "monolib/scn/IScnRender.hpp"

#include "monolib/scn/CScn.hpp"

#include "monolib/work/CProcess.hpp"
#include "kyoshin/IUICf.hpp"

#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CQstLogList.hpp"
#include "kyoshin/CQstLogInfo.hpp"

// The quest log: the list of the quests and the page of one.
class CMenuQuestLog : public IUICf, public IScnRender {
public:
    CMenuQuestLog(CScn* scene, u32 questId);
    virtual ~CMenuQuestLog();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuQuestLog* create(CProcess* owner, CScn* scene, u32 questId);
    static bool isCreated();

    void beginOpen();
    void waitOpen();
    void handleInput();
    void waitClose();
    void loadInfo();
    void openInfo();
    void waitInfoOpen();
    void handleInfoInput();
    void returnToList();
    void waitListReopen();
    static CMenuQuestLog* sInstance;

    CScn* mScene;  // 0x5C
    CBgTex mBgTex;            // 0x60-0x7F: background layout widget
    CTitleAHelp mTitleAHelp;  // 0x80-0xB7: title/help bar
    CQstLogList mQstLogList;  // 0xB8-0x223F: quest log list widget
    CQstLogInfo mQstLogInfo;  // 0x2240-0x227F: quest log info widget
    u32 mQuestId;             // 0x2280 quest the list starts at
    u8 mState;                // 0x2284 step of Move

    // Named after what each step does or waits for (name-guess).
    enum State {
        QUEST_LOG_STATE_INIT = 0,
        QUEST_LOG_STATE_OPENING = 1,
        QUEST_LOG_STATE_INPUT = 2,
        QUEST_LOG_STATE_CLOSING = 3,
        QUEST_LOG_STATE_LIST_CLOSING = 4,
        QUEST_LOG_STATE_LOAD_INFO = 5,
        QUEST_LOG_STATE_INFO_OPENING = 6,
        QUEST_LOG_STATE_INFO_INPUT = 7,
        QUEST_LOG_STATE_INFO_CLOSING = 8,
        QUEST_LOG_STATE_LIST_REOPENING = 9,
        QUEST_LOG_STATE_CLOSED = 10
    };
};

#include "kyoshin/cf/CfGameManagerData.hpp"
