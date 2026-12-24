#pragma once

#include <types.h>
#include <string.h>
#include "monolib/util/FixStr.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

struct BdatHeader;

// Kinds of quest condition ("type_succ_XX" column) and of the events reported
// to the quests in progress.
enum QuestGoal {
    QUEST_GOAL_NONE = 0,
    QUEST_GOAL_DEFEAT = 1,     // enemy id, count
    QUEST_GOAL_ITEM = 2,       // item id, count held
    QUEST_GOAL_TALK = 3,       // npc id, time slot
    QUEST_GOAL_QUEST = 4,      // quest id that must be finished
    QUEST_GOAL_TALK_ENEMY = 5, // name-guess: same handling as a talk, other actor type
    QUEST_GOAL_GIMMICK = 6,    // gimmick id
};

// One completion route of a quest (columns ending in _A or _B): up to four
// conditions and what finishing the route gives.
struct CItemQueryRow {
    CItemQueryRow() { memset(this, 0, sizeof(CItemQueryRow)); }

    u8  mPopulated;        // 0x00 the quest has this route
    u8  mFlagTableEnabled; // 0x01 order_succ: conditions must be met in order
    u16 mEntryTypes[4];    // 0x02 type_succ (QuestGoal)
    u16 mEntryValues[4];   // 0x0A cnd_succ
    u8  mEntryLimits[4];   // 0x12 num_succ
    u16 mRewards[3];       // 0x16 reward
    u16 mFamousGain;       // 0x1C up_famous
    u16 mRelateFlags[4];   // 0x1E flg_relate
    u8  mRelateGains[4];   // 0x26 up_relate
}; // size 0x2A

// A quest's row of the quest-journal tables, plus its state in the save data.
struct CFlagBuffer {
    CFlagBuffer() : mActiveFlag(0) { clear(); }
    void clear() {
        memset(this, 0, sizeof(CFlagBuffer));
        mActiveFlag |= 1;
    }
    bool isLoaded() const {
        bool empty = mActiveFlag & 1;
        return !empty;
    }

    void reset();
    void commit();
    void resetThunk();
    int canShow();
    int updateItemAvail(int type, int value, int count, int category);
    void load(BdatHeader* table, int row);
    int queryItemAvail(u32 route, u32 index);
    int getActiveRow() const;

    u8 mActiveFlag;              // 0x00 bit 0: nothing loaded
    int mFlagMemoryState;        // 0x04 quest state from the save flags
    u8 mQuestLogMode;            // 0x08 qst_genre
    u8 mWindowOpenGuard;         // 0x09 non_auto
    ml::FixStr<64> mTitle;       // 0x0C title
    u16 mCategoryId;             // 0x50 npc_id
    u16 mQuestId;                // 0x52
    u16 mNoMap;                  // 0x54 no_map
    u8 field_0x56;               // 0x56
    u8 mRefuseMessage;           // 0x57 mes_refuse
    u16 mScenarioFlag;           // 0x58 flg_s: scenario progress needed
    u16 mReqQuestId;             // 0x5A cnd_questID: quest that must be finished
    u16 mFamousArea;             // 0x5C flg_famous
    u16 mReqFamous;              // 0x5E cnd_famous
    u16 mMeetNpcId1;             // 0x60 npcmeetID1
    u16 mMeetNpcId2;             // 0x62 npcmeetID2
    u16 mRelateFlag;             // 0x64 flg_relate
    u8 mReqRelate;               // 0x66 cnd_relate
    u16 mNextQuestId1;           // 0x68 up_questID
    u16 mNextQuestId2;           // 0x6A up_questID2
    u8 mNoReport;                // 0x6C no_report: finishes without reporting back
    CItemQueryRow mItemRows[2];  // 0x6E routes A and B
    QuestRouteCells* mItemByteTable; // 0xC4 progress of each condition, [route][index]
}; // size 0xC8

void UIWin_FlagBufClear(CFlagBuffer* flagBuf);
CFlagBuffer* UIWin_BuildFlagBufBySlot(int target);
CFlagBuffer* UIWin_BuildFlagBufCanShow(int target);
void UIWin_BuildFlagBufRec(int type, int value, int count);
int UIWin_QueryPageFlag(s32 page);
CFlagBuffer* UIWin_BuildFlagBuf(int target);
int getFlagInRange(unsigned int arg0, int arg1);
