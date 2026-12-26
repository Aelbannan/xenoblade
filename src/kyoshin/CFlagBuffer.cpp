#include "kyoshin/CFlagBuffer.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CQuestWindow.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include <string.h>
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

// Number of a quest-journal table (gQuestBdatTables). Known from the code: updateRecord compares
// its counter signed, and the counter is not a plain int as in the three other loops over the
// tables. Guess: that it is an enum, its ++ and all names.
enum QuestTableNo {
    QUEST_TABLE_FIRST = 1, // table 0, JNL_quest0000, has no first id
    QUEST_TABLE_MAX = 28,
};

inline QuestTableNo& operator++(QuestTableNo& no) {
    return no = (QuestTableNo)(no + 1);
}

// name-guess: one first quest id per quest-journal table.
struct CFlagOffsets {
    int v[28];
};

// First quest id of a quest-journal table.
static inline int getFirstId(CFlagOffsets ids, int table) {
    return ids.v[table];
}

// The first quest ids of the quest-journal tables. Known from the code: updateRecord copies all
// ids once per table and does not read them from the table by name, as the other loops do.
// Guess: the class, its accessor and all names. A pointer to the ids would give the same code.
struct CQuestFirstIds {
    CFlagOffsets mIds;

    const CFlagOffsets& getIds() const { return mIds; }
    int getFirstId(int table) const { return ::getFirstId(mIds, table); }
};

// Save flag that holds a quest's state, or -1.
static inline int getQuestFlag(int quest) {
    return quest < 1000 ? quest + FLAG_QUEST : -1;
}

// First quest id of each quest-journal table.
static const CQuestFirstIds sQuestFirstIds = {{{
    0x000, 0x001, 0x056, 0x074, 0x0AE, 0x105, 0x114, 0x137, 0x15F, 0x1D1, 0x1D2, 0x1F0, 0x218, 0x263,
    0x272, 0x281, 0x2A9, 0x2D1, 0x2EF, 0x000, 0x32B, 0x352, 0x353, 0x37B, 0x399, 0x3C1, 0x000, 0x000,
}}};

// name-guess: a quest-journal table.
static inline BdatHeader* getQuestTable(int table) {
    return gQuestBdatTables[table];
}

// The loaded quest.
CFlagBuffer sWindowFlagBuffer;

// Forget a quest: clear its state and the progress of its conditions.
void CFlagBuffer::forget() {
    int idx = ((s32)mQuestId < 1000) ? mQuestId + FLAG_QUEST : -1;
    if (idx != -1) {
        setGameFlag(idx, QUEST_STATE_NONE);
        memset(mItemByteTable, 0, 8);
    }
}

// Accept the quest, and close the two of its up_questID columns.
void CFlagBuffer::reset() {
    int id = getQuestFlag(mQuestId);
    if (id == -1) {
        return;
    }
    setGameFlag(id, QUEST_STATE_ACCEPTED);
    memset(mItemByteTable, 0, 8);

    if (mNextQuestId1 != 0) {
        id = getQuestFlag(mNextQuestId1);
        if (id == -1) {
            return;
        }
        setGameFlag(id, QUEST_STATE_CLOSED);
    }

    if (mNextQuestId2 != 0) {
        id = getQuestFlag(mNextQuestId2);
        if (id == -1) {
            return;
        }
        setGameFlag(id, QUEST_STATE_CLOSED);
    }
}

// Finish a completed quest that needs no report.
void CFlagBuffer::commit() {
    if (sWindowFlagBuffer.mNoReport == 0) {
        return;
    }
    int id = getQuestFlag(mQuestId);
    if (id == -1) {
        return;
    }
    if (mFlagMemoryState == QUEST_STATE_FULFILLED_A) {
        setGameFlag(id, QUEST_STATE_FINISHED_A);
        mFlagMemoryState = QUEST_STATE_FINISHED_A;
    } else if (mFlagMemoryState == QUEST_STATE_FULFILLED_B) {
        setGameFlag(id, QUEST_STATE_FINISHED_B);
        mFlagMemoryState = QUEST_STATE_FINISHED_B;
    }
}

void CFlagBuffer::resetThunk() { reset(); }

// Whether the quest can be offered now.
bool CFlagBuffer::canShow() {
    if ((mActiveFlag & 1) != 0) {
        return false;
    }

    int id = getQuestFlag(mQuestId);
    if (id == -1) {
        return false;
    }
    int res = getGameFlag(id);
    if (res == QUEST_STATE_ACCEPTED) {
        return false;
    }
    if (res == QUEST_STATE_A1_DONE || res == QUEST_STATE_B1_DONE || res == QUEST_STATE_A2_DONE || res == QUEST_STATE_B2_DONE ||
        res == QUEST_STATE_A3_DONE || res == QUEST_STATE_B3_DONE || (u32)(res - QUEST_STATE_A4_DONE) <= 1) {
        return false;
    }
    if (res == QUEST_STATE_CLOSED) {
        return false;
    }
    if ((u32)(res - QUEST_STATE_FINISHED_A) <= 1) {
        return false;
    }

    if (mScenarioFlag == 0 && mReqQuestId == 0 && mFamousArea == 0 &&
        mMeetNpcId1 == 0 && mMeetNpcId2 == 0 &&
        mRelateFlag == 0) {
        return false;
    }
    if (mScenarioFlag != 0 && (int)getGameFlag(FLAG_SCENARIO) < mScenarioFlag) {
        return false;
    }

    if (mReqQuestId != 0) {
        id = getQuestFlag(mReqQuestId);
        if (id == -1) {
            return false;
        }
        int res = getGameFlag(id);
        if (res != QUEST_STATE_FINISHED_A && res != QUEST_STATE_FINISHED_B) {
            return false;
        }
    }

    int famousArea = mFamousArea;
    if (famousArea != 0) {
        id = -1;
        if (famousArea < 7) {
            id = famousArea + FLAG_POPULAR;
        }
        if (id == -1) {
            return false;
        }
        int res = getGameFlag(id);
        if (res < mReqFamous) {
            return false;
        }
    }

    if (mMeetNpcId1 != 0) {
        BdatValue colA = getBdatStringColumnValue(::cf::CfBdat::spFldNpcListFileData, "rlt_meet",
                                          mMeetNpcId1);
        id = -1;
        if ((int)colA.h < 0x12C) {
            id = colA.h + FLAG_NPC_MEET;
        }
        if (id == -1) {
            return false;
        }
        if (getGameFlag(id) == 0) {
            return false;
        }
    }

    if (mMeetNpcId2 != 0) {
        BdatValue colB = getBdatStringColumnValue(::cf::CfBdat::spFldNpcListFileData, "rlt_meet",
                                          mMeetNpcId2);
        id = -1;
        if ((int)colB.h < 0x12C) {
            id = colB.h + FLAG_NPC_MEET;
        }
        if (id == -1) {
            return false;
        }
        if (getGameFlag(id) == 0) {
            return false;
        }
    }

    int relateFlag = mRelateFlag;
    if (relateFlag != 0) {
        id = -1;
        if (relateFlag < 0x190) {
            id = relateFlag + FLAG_RELATE;
        }
        if (id == -1) {
            return false;
        }
        int res = getGameFlag(id);
        if (res != mReqRelate) {
            return false;
        }
    }

    return true;
}

// Which completion route the quest is on: route 0 (A) or 1 (B), or -1 while
// both routes are still open or the buffer is not loaded.
inline int CFlagBuffer::getActiveRow() const {
    if (!isLoaded()) {
        return -1;
    }
    if (sWindowFlagBuffer.mItemRows[0].mPopulated != 0 && sWindowFlagBuffer.mItemRows[1].mPopulated != 0) {
        if (sWindowFlagBuffer.queryItemAvail(0, 0) != 0) {
            return 0;
        }
        if (sWindowFlagBuffer.queryItemAvail(1, 0) != 0) {
            return 1;
        }
        return -1;
    }
    if (sWindowFlagBuffer.mItemRows[0].mPopulated != 0) {
        return 0;
    }
    if (sWindowFlagBuffer.mItemRows[1].mPopulated != 0) {
        return 1;
    }
    return -1;
}

// Reports an event (goal type, target id, count) to the quest. Marks the conditions it fulfils and returns 1 when
// the state of the quest changed.
int CFlagBuffer::updateItemAvail(int type, int value, int count, int category) {
    // Quest state reached once condition j of an ordered route is done, [j][route].
    static const int sOrderedStates[4][2] = {
        {QUEST_STATE_A1_DONE, QUEST_STATE_B1_DONE},
        {QUEST_STATE_A2_DONE, QUEST_STATE_B2_DONE},
        {QUEST_STATE_A3_DONE, QUEST_STATE_B3_DONE},
        {QUEST_STATE_A4_DONE, QUEST_STATE_B4_DONE},
    };
    if (!isLoaded()) {
        return 0;
    }
    int oldState = mFlagMemoryState;
    int active = getActiveRow();
    int cur;
    int changed = 0;
    for (int route = active; route < 2; route++) {
        if (active == -1 && route == -1) continue;
        if (active == 0 && route != 0) continue;
        if (active == 1 && route != 1) continue;

        CItemQueryRow* row = &mItemRows[route];
        s8* cells = mItemByteTable[route];
        if (row->mPopulated == 0) continue;

        u8 maskAll = 0;
        u8 maskDone = 0;
        for (int j = 0; j < 4; j++) {
            if (row->mEntryTypes[j] == 0) continue;
            cur = cells[j];
            if (type != 0 && value != 0) {
                if (type == QUEST_GOAL_DEFEAT) {
                    if (type == row->mEntryTypes[j] && value == row->mEntryValues[j] && row->mEntryLimits[j] > cur) {
                        bool ok = true;
                        if (row->mFlagTableEnabled != 0) {
                            if (j > 0 && sOrderedStates[j - 1][route] > mFlagMemoryState) ok = false;
                        }
                        if (ok) {
                            cells[j]++;
                            int done = cells[j];
                            if (row->mEntryLimits[j] <= done) {
                                changed = 1;
                            }
                            if (mQuestLogMode == 0 || mQuestLogMode == 3) {
                                CUIWindowManager::createQstCnt0(mQuestId, (u16)value, (u8)done, row->mEntryLimits[j]);
                            }
                        }
                    }
                } else if (type == QUEST_GOAL_TALK || type == QUEST_GOAL_TALK_ENEMY) {
                    if (type == row->mEntryTypes[j] && value == row->mEntryValues[j] && cur < 1) {
                        bool ok = true;
                        int slot = row->mEntryLimits[j];
                        if (slot != 0 && count != slot) {
                            ok = false;
                        }
                        if (ok && mCategoryId == value && j == 0 && cells[j] == 0 && row->mFlagTableEnabled != 0) {
                            cells[j] = -1;
                            ok = false;
                        }
                        if (ok && row->mFlagTableEnabled != 0) {
                            if (j > 0 && sOrderedStates[j - 1][route] > mFlagMemoryState) ok = false;
                            if (mNoReport == 0) ok = false;
                        }
                        if (ok) {
                            cells[j] = 1;
                            changed = 1;
                        }
                    }
                } else if (type == QUEST_GOAL_ITEM) {
                    if (type == row->mEntryTypes[j] && value == row->mEntryValues[j] && cur < 1) {
                        bool ok = true;
                        if (row->mFlagTableEnabled != 0) {
                            if (j > 0 && sOrderedStates[j - 1][route] > mFlagMemoryState) ok = false;
                        }
                        if (ok) {
                            if ((int)CItemBlock::getFamilyCount(value) >= row->mEntryLimits[j]) {
                                cells[j] = 1;
                                cur = 1;
                                changed = 1;
                            }
                            if (mQuestLogMode != 2) {
                                CUIWindowManager::createQstCnt1(mQuestId, (u16)value,
                                                      (u8)CItemBlock::getFamilyCount(row->mEntryValues[j]),
                                                      row->mEntryLimits[j]);
                            }
                            if (cur >= 1) {
                                int itemType = getBdatStringColumnValue(
                                    ::cf::CfBdat::spItmItemListFileData, "itemType", value).h;
                                if (itemType == ITEM_KIND_COLLECT || itemType == ITEM_KIND_MATERIAL) {
                                    CItemBlock::consumeFamily((u16)value, row->mEntryLimits[j]);
                                }
                            }
                        }
                    }
                } else if (type == QUEST_GOAL_GIMMICK) {
                    if (type == row->mEntryTypes[j] && value == row->mEntryValues[j] && cur < 1) {
                        bool ok = true;
                        if (row->mFlagTableEnabled != 0) {
                            if (j > 0 && sOrderedStates[j - 1][route] > mFlagMemoryState) ok = false;
                        }
                        if (ok) {
                            cells[j]++;
                            CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_QUEST, mQuestId, 0, 0);
                        }
                    }
                } else if (type == QUEST_GOAL_QUEST) {
                    if (row->mEntryTypes[j] == QUEST_GOAL_QUEST && value == row->mEntryValues[j] && cur < 1) {
                        cells[j]++;
                        changed = 1;
                    }
                }
            } else if (type == QUEST_GOAL_ITEM && row->mEntryTypes[j] == QUEST_GOAL_ITEM) {
                if (row->mFlagTableEnabled != 0) {
                    if ((j == 0 && mFlagMemoryState >= QUEST_STATE_ACCEPTED) ||
                        (j != 0 && queryItemAvail(route, j - 1) != 0 &&
                         sOrderedStates[j - 1][route] <= mFlagMemoryState)) {
                        if (queryItemAvail(route, j) == 0) {
                            if (row->mEntryTypes[j - 1] == QUEST_GOAL_TALK) {
                                if (category != row->mEntryValues[j - 1]) {
                                    // The original tests this too and then does nothing.
                                    if (cells[j] == 0) {
                                        (void)0;
                                    }
                                }
                            }
                        } else {
                            if (cells[j] == 0) {
                                cells[j] = 1;
                                changed = 1;
                                if (mQuestLogMode != 2) {
                                    CUIWindowManager::createQstCnt1(mQuestId, row->mEntryValues[j],
                                                          (u8)CItemBlock::getFamilyCount(row->mEntryValues[j]),
                                                          row->mEntryLimits[j]);
                                }
                                int itemType = getBdatStringColumnValue(
                                    ::cf::CfBdat::spItmItemListFileData, "itemType", row->mEntryValues[j]).h;
                                if (itemType == ITEM_KIND_COLLECT || itemType == ITEM_KIND_MATERIAL) {
                                    CItemBlock::consumeFamily(row->mEntryValues[j], row->mEntryLimits[j]);
                                }
                            }
                        }
                    }
                } else if (mCategoryId == category && queryItemAvail(route, j) != 0) {
                    if (cells[j] == 0) {
                        cells[j] = 1;
                        changed = 1;
                        if (mQuestLogMode != 2) {
                            CUIWindowManager::createQstCnt1(mQuestId, row->mEntryValues[j],
                                                  (u8)CItemBlock::getFamilyCount(row->mEntryValues[j]), row->mEntryLimits[j]);
                        }
                        int itemType = getBdatStringColumnValue(
                            ::cf::CfBdat::spItmItemListFileData, "itemType", row->mEntryValues[j]).h;
                        if (itemType == ITEM_KIND_COLLECT || itemType == ITEM_KIND_MATERIAL) {
                            CItemBlock::consumeFamily(row->mEntryValues[j], row->mEntryLimits[j]);
                        }
                    }
                }
            }
            int bit = 1 << j;
            maskAll |= bit;
            if (queryItemAvail(route, j) != 0) {
                maskDone |= bit;
            }
        }

        if (row->mFlagTableEnabled != 0) {
            // Ordered route: move the state up to the last condition done in sequence.
            changed = 0;
            for (int j = 0; j < 4; j++) {
                u8 bit = 1 << j;
                if ((maskAll & bit) == 0 || (maskDone & bit) == 0) break;
                if (mFlagMemoryState < sOrderedStates[j][route]) {
                    mFlagMemoryState = sOrderedStates[j][route];
                }
            }
        }
        if (maskAll == maskDone) {
            // An ordered route ending in a talk is only complete once reported.
            bool complete = true;
            for (int j = 3; j >= 0; j--) {
                if (row->mEntryTypes[j] != 0) {
                    if (row->mFlagTableEnabled != 0) {
                        if (row->mEntryTypes[j] == QUEST_GOAL_TALK || row->mEntryTypes[j] == QUEST_GOAL_TALK_ENEMY) {
                            complete = false;
                            break;
                        }
                    } else if (mNoReport != 0) {
                        // The original has an empty branch here; the condition is a guess.
                        (void)0;
                    }
                    break;
                }
            }
            if (complete) {
                int state = QUEST_STATE_FULFILLED_B;
                if (route == 0) {
                    state = QUEST_STATE_FULFILLED_A;
                }
                mFlagMemoryState = state;
            }
            if (sWindowFlagBuffer.mNoReport != 0 && complete) {
                commit();
                return 1;
            }
            if (complete) {
                return 1;
            }
            return 0;
        }
        if (changed != 0) {
            CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_QUEST, mQuestId, 0, 0);
        }
        if (mFlagMemoryState != oldState) {
            return 1;
        }
    }
    return 0;
}

// Fill the buffer from quest row `row` of a quest-journal table: the quest's own
// columns, then the A and B completion routes (up to four conditions each).
void CFlagBuffer::load(BdatHeader* table, int row) {
    clear();
    mQuestId = row;
    mQuestLogMode = getBdatStringColumnValue(table, "qst_genre", row).b;
    mWindowOpenGuard = getBdatStringColumnValue(table, "non_auto", row).b;
    BdatValue title = getBdatStringColumnValue(table, "title", row);
    mTitle = title.str;
    mNoMap = getBdatStringColumnValue(table, "no_map", row).b;
    mCategoryId = getBdatStringColumnValue(table, "npc_id", row).h;
    mRefuseMessage = getBdatStringColumnValue(table, "mes_refuse", row).b;
    mScenarioFlag = getBdatStringColumnValue(table, "flg_s", row).h;
    mReqQuestId = getBdatStringColumnValue(table, "cnd_questID", row).h;
    mFamousArea = getBdatStringColumnValue(table, "flg_famous", row).b;
    mReqFamous = getBdatStringColumnValue(table, "cnd_famous", row).h;
    mMeetNpcId1 = getBdatStringColumnValue(table, "npcmeetID1", row).h;
    mMeetNpcId2 = getBdatStringColumnValue(table, "npcmeetID2", row).h;
    mRelateFlag = getBdatStringColumnValue(table, "flg_relate", row).h;
    mReqRelate = getBdatStringColumnValue(table, "cnd_relate", row).b;
    mNextQuestId1 = getBdatStringColumnValue(table, "up_questID", row).h;
    mNextQuestId2 = getBdatStringColumnValue(table, "up_questID2", row).h;
    mNoReport = getBdatStringColumnValue(table, "no_report", row).b;
    mItemRows[0].mEntryTypes[0] = getBdatStringColumnValue(table, "type_succ_A1", row).b;
    if (mItemRows[0].mEntryTypes[0] != 0) {
        mItemRows[0].mEntryValues[0] = getBdatStringColumnValue(table, "cnd_succ_A1", row).h;
        mItemRows[0].mEntryLimits[0] = getBdatStringColumnValue(table, "num_succ_A1", row).b;
        mItemRows[0].mRelateFlags[0] = getBdatStringColumnValue(table, "flg_relate_A1", row).h;
        mItemRows[0].mRelateGains[0] = getBdatStringColumnValue(table, "up_relate_A1", row).b;
        mItemRows[0].mFlagTableEnabled = getBdatStringColumnValue(table, "order_succ_A", row).b;
        mItemRows[0].mFamousGain = getBdatStringColumnValue(table, "up_famous_A", row).h;
        mItemRows[0].mRewards[0] = getBdatStringColumnValue(table, "reward_A1", row).h;
        mItemRows[0].mRewards[1] = getBdatStringColumnValue(table, "reward_A2", row).h;
        mItemRows[0].mRewards[2] = getBdatStringColumnValue(table, "reward_A3", row).h;
        mItemRows[0].mEntryTypes[1] = getBdatStringColumnValue(table, "type_succ_A2", row).b;
        if (mItemRows[0].mEntryTypes[1] != 0) {
            mItemRows[0].mEntryValues[1] = getBdatStringColumnValue(table, "cnd_succ_A2", row).h;
            mItemRows[0].mEntryLimits[1] = getBdatStringColumnValue(table, "num_succ_A2", row).b;
            mItemRows[0].mRelateFlags[1] = getBdatStringColumnValue(table, "flg_relate_A2", row).h;
            mItemRows[0].mRelateGains[1] = getBdatStringColumnValue(table, "up_relate_A2", row).b;
        }
        mItemRows[0].mEntryTypes[2] = getBdatStringColumnValue(table, "type_succ_A3", row).b;
        if (mItemRows[0].mEntryTypes[2] != 0) {
            mItemRows[0].mEntryValues[2] = getBdatStringColumnValue(table, "cnd_succ_A3", row).h;
            mItemRows[0].mEntryLimits[2] = getBdatStringColumnValue(table, "num_succ_A3", row).b;
            mItemRows[0].mRelateFlags[2] = getBdatStringColumnValue(table, "flg_relate_A3", row).h;
            mItemRows[0].mRelateGains[2] = getBdatStringColumnValue(table, "up_relate_A3", row).b;
        }
        mItemRows[0].mEntryTypes[3] = getBdatStringColumnValue(table, "type_succ_A4", row).b;
        if (mItemRows[0].mEntryTypes[3] != 0) {
            mItemRows[0].mEntryValues[3] = getBdatStringColumnValue(table, "cnd_succ_A4", row).h;
            mItemRows[0].mEntryLimits[3] = getBdatStringColumnValue(table, "num_succ_A4", row).b;
            mItemRows[0].mRelateFlags[3] = getBdatStringColumnValue(table, "flg_relate_A4", row).h;
            mItemRows[0].mRelateGains[3] = getBdatStringColumnValue(table, "up_relate_A4", row).b;
        }
        mItemRows[0].mPopulated = 1;
    }
    mItemRows[1].mEntryTypes[0] = getBdatStringColumnValue(table, "type_succ_B1", row).b;
    if (mItemRows[1].mEntryTypes[0] != 0) {
        mItemRows[1].mEntryValues[0] = getBdatStringColumnValue(table, "cnd_succ_B1", row).h;
        mItemRows[1].mEntryLimits[0] = getBdatStringColumnValue(table, "num_succ_B1", row).b;
        mItemRows[1].mRelateFlags[0] = getBdatStringColumnValue(table, "flg_relate_B1", row).h;
        mItemRows[1].mRelateGains[0] = getBdatStringColumnValue(table, "up_relate_B1", row).b;
        mItemRows[1].mFlagTableEnabled = getBdatStringColumnValue(table, "order_succ_B", row).b;
        mItemRows[1].mFamousGain = getBdatStringColumnValue(table, "up_famous_B", row).h;
        mItemRows[1].mRewards[0] = getBdatStringColumnValue(table, "reward_B1", row).h;
        mItemRows[1].mRewards[1] = getBdatStringColumnValue(table, "reward_B2", row).h;
        mItemRows[1].mRewards[2] = getBdatStringColumnValue(table, "reward_B3", row).h;
        mItemRows[1].mEntryTypes[1] = getBdatStringColumnValue(table, "type_succ_B2", row).b;
        if (mItemRows[1].mEntryTypes[1] != 0) {
            mItemRows[1].mEntryValues[1] = getBdatStringColumnValue(table, "cnd_succ_B2", row).h;
            mItemRows[1].mEntryLimits[1] = getBdatStringColumnValue(table, "num_succ_B2", row).b;
            mItemRows[1].mRelateFlags[1] = getBdatStringColumnValue(table, "flg_relate_B2", row).h;
            mItemRows[1].mRelateGains[1] = getBdatStringColumnValue(table, "up_relate_B2", row).b;
        }
        mItemRows[1].mEntryTypes[2] = getBdatStringColumnValue(table, "type_succ_B3", row).b;
        if (mItemRows[1].mEntryTypes[2] != 0) {
            mItemRows[1].mEntryValues[2] = getBdatStringColumnValue(table, "cnd_succ_B3", row).h;
            mItemRows[1].mEntryLimits[2] = getBdatStringColumnValue(table, "num_succ_B3", row).b;
            mItemRows[1].mRelateFlags[2] = getBdatStringColumnValue(table, "flg_relate_B3", row).h;
            mItemRows[1].mRelateGains[2] = getBdatStringColumnValue(table, "up_relate_B3", row).b;
        }
        mItemRows[1].mEntryTypes[3] = getBdatStringColumnValue(table, "type_succ_B4", row).b;
        if (mItemRows[1].mEntryTypes[3] != 0) {
            mItemRows[1].mEntryValues[3] = getBdatStringColumnValue(table, "cnd_succ_B4", row).h;
            mItemRows[1].mEntryLimits[3] = getBdatStringColumnValue(table, "num_succ_B4", row).b;
            mItemRows[1].mRelateFlags[3] = getBdatStringColumnValue(table, "flg_relate_B4", row).h;
            mItemRows[1].mRelateGains[3] = getBdatStringColumnValue(table, "up_relate_B4", row).b;
        }
        mItemRows[1].mPopulated = 1;
    }

    mFlagMemoryState = getGameFlag(row < 0x3E8 ? row + FLAG_QUEST : -1);
    mItemByteTable = cf::CtrlObjectParamWork::getQuestRoutes(mQuestId);
    mActiveFlag &= ~1;
}

// Whether condition `index` of a completion route is met.
int CFlagBuffer::queryItemAvail(u32 route, u32 index) {
    // Quest state reached once condition j of an ordered route is done, [j][route].
    static const int sOrderedStates[4][2] = {
        {QUEST_STATE_A1_DONE, QUEST_STATE_B1_DONE},
        {QUEST_STATE_A2_DONE, QUEST_STATE_B2_DONE},
        {QUEST_STATE_A3_DONE, QUEST_STATE_B3_DONE},
        {QUEST_STATE_A4_DONE, QUEST_STATE_B4_DONE},
    };

    if (!isLoaded()) {
        return 0;
    }
    switch (mFlagMemoryState) {
    case QUEST_STATE_FULFILLED_A:
    case QUEST_STATE_FULFILLED_B:
    case QUEST_STATE_FINISHED_A:
    case QUEST_STATE_FINISHED_B:
        return 1;
    }
    CItemQueryRow* row = &mItemRows[route];
    u16 type = row->mEntryTypes[index];
    if (type == QUEST_GOAL_ITEM) {
        if (mItemByteTable[route][index] >= 1) {
            return 1;
        }
        if ((int)CItemBlock::getFamilyCount(row->mEntryValues[index]) >= row->mEntryLimits[index]) {
            return 1;
        }
        if (row->mFlagTableEnabled != 0 && sOrderedStates[index][route] <= mFlagMemoryState) {
            // The state may belong to the other route.
            for (int i = 0; i < 4; i++) {
                if (mFlagMemoryState == sOrderedStates[i][!route]) {
                    return 0;
                }
            }
            return 1;
        }
        return 0;
    }
    if (type == QUEST_GOAL_TALK || type == QUEST_GOAL_TALK_ENEMY || type == QUEST_GOAL_GIMMICK) {
        if (mItemByteTable[route][index] >= 1) {
            return 1;
        }
        if (row->mFlagTableEnabled != 0 && sOrderedStates[index][route] <= mFlagMemoryState) {
            // The state may belong to the other route.
            for (int i = 0; i < 4; i++) {
                if (mFlagMemoryState == sOrderedStates[i][!route]) {
                    return 0;
                }
            }
            return 1;
        }
        return 0;
    }
    if (type == QUEST_GOAL_QUEST) {
        int flagId = getQuestFlag(row->mEntryValues[index]);
        if (flagId == -1) {
            return 0;
        }
        u32 res = getGameFlag(flagId);
        return res - QUEST_STATE_FINISHED_A <= 1;
    }
    return mItemByteTable[route][index] >= row->mEntryLimits[index];
}

// Load the quest given by an npc that is in progress, or null.
CFlagBuffer* CFlagBuffer::buildBySlot(int target) {
    sWindowFlagBuffer.clear();
    CBdat::getInstance();

    for (int i = 0; i < 28; i++) {
        BdatHeader* table = getQuestTable(i);
        int rowCount = CBdat::getMaxRow(table);
        for (int j = 0; j < rowCount; j++) {
            int quest = j + sQuestFirstIds.getFirstId(i);
            BdatValue npc = getBdatStringColumnValue(table, "npc_id", quest);
            if (npc.h != target) continue;
            sWindowFlagBuffer.load(table, quest);
            if (sWindowFlagBuffer.mWindowOpenGuard != 0) continue;
            int flag = getQuestFlag(sWindowFlagBuffer.mQuestId);
            if (flag == -1) {
                return nullptr;
            }
            int state = getGameFlag(flag);
            sWindowFlagBuffer.mFlagMemoryState = state;
            if (state == QUEST_STATE_ACCEPTED) return &sWindowFlagBuffer;
            if (state == 2) return &sWindowFlagBuffer;
            if (state == QUEST_STATE_FULFILLED_A) return &sWindowFlagBuffer;
            if (state == QUEST_STATE_FULFILLED_B) return &sWindowFlagBuffer;
        }
    }
    return nullptr;
}

// Load the quest an npc can offer now, or null.
CFlagBuffer* CFlagBuffer::buildCanShow(int target) {
    sWindowFlagBuffer.clear();
    CBdat::getInstance();

    for (int i = 0; i < 28; i++) {
        BdatHeader* table = gQuestBdatTables[i];
        int rowCount = CBdat::getMaxRow(table);
        for (int j = 0; j < rowCount; j++) {
            int quest = j + sQuestFirstIds.getFirstId(i);
            BdatValue npc = getBdatStringColumnValue(table, "npc_id", quest);
            if (npc.h != target) continue;
            sWindowFlagBuffer.load(table, quest);
            if (sWindowFlagBuffer.mWindowOpenGuard == 0 && sWindowFlagBuffer.canShow()) {
                sWindowFlagBuffer.mFlagMemoryState = QUEST_STATE_NONE;
                return &sWindowFlagBuffer;
            }
        }
    }
    return nullptr;
}

// Report an event to every quest in progress. Quests it completes are reported in
// turn (goal type 4), and the pass repeats while any quest state changed.
void CFlagBuffer::updateRecord(int type, int value, int count) {
    CBdat::getInstance();
    for (;;) {
        bool changed = false;
        int finished[10] = {0};
        int finishedCount = 0;
        for (QuestTableNo i = QUEST_TABLE_FIRST; i < QUEST_TABLE_MAX; ++i) {
            CFlagOffsets firstIds = sQuestFirstIds.getIds();
            if (getFirstId(firstIds, i) == 0) continue;
            BdatHeader* table = getQuestTable(i);
            int rowCount = CBdat::getMaxRow(table);
            for (int j = 0; j < rowCount; j++) {
                int quest = j + getFirstId(firstIds, i);
                int flag = getQuestFlag(quest);
                if (flag == -1) {
                    return;
                }
                switch (getGameFlag(flag)) {
                case QUEST_STATE_ACCEPTED:
                case QUEST_STATE_A1_DONE:
                case QUEST_STATE_B1_DONE:
                case QUEST_STATE_A2_DONE:
                case QUEST_STATE_B2_DONE:
                case QUEST_STATE_A3_DONE:
                case QUEST_STATE_B3_DONE:
                case QUEST_STATE_A4_DONE:
                case QUEST_STATE_B4_DONE:
                    sWindowFlagBuffer.load(table, quest);
                    if (sWindowFlagBuffer.mWindowOpenGuard != 0) break;
                    if (sWindowFlagBuffer.updateItemAvail(type, value, count, 0) != 0) {
                        if (sWindowFlagBuffer.mItemRows[sWindowFlagBuffer.getActiveRow()].mFlagTableEnabled == 0 &&
                            sWindowFlagBuffer.mNoReport == 0) {
                            setGameFlag(flag, sWindowFlagBuffer.mFlagMemoryState);
                            changed = true;
                        } else if (type != QUEST_GOAL_TALK && type != QUEST_GOAL_TALK_ENEMY &&
                                   sWindowFlagBuffer.mItemRows[sWindowFlagBuffer.getActiveRow()].mFlagTableEnabled != 0) {
                            setGameFlag(flag, sWindowFlagBuffer.mFlagMemoryState);
                            changed = true;
                        } else {
                            sWindowFlagBuffer.mFlagMemoryState = getGameFlag(flag);
                        }
                    } else {
                        sWindowFlagBuffer.mFlagMemoryState = getGameFlag(flag);
                    }
                    if (type == QUEST_GOAL_TALK || type == QUEST_GOAL_TALK_ENEMY) {
                        if (sWindowFlagBuffer.updateItemAvail(QUEST_GOAL_ITEM, 0, 3, value) != 0) {
                            setGameFlag(flag, sWindowFlagBuffer.mFlagMemoryState);
                            changed = true;
                        } else {
                            sWindowFlagBuffer.mFlagMemoryState = getGameFlag(flag);
                        }
                    }
                    if (sWindowFlagBuffer.mFlagMemoryState == QUEST_STATE_FINISHED_A ||
                        sWindowFlagBuffer.mFlagMemoryState == QUEST_STATE_FINISHED_B) {
                        finished[finishedCount++] = quest;
                    }
                    break;
                }
            }
        }
        for (int i = 0; i < finishedCount; i++) {
            updateRecord(QUEST_GOAL_QUEST, finished[i], 0);
        }
        if (!changed) break;
        type = 0;
        value = 0;
    }
}

// Whether a quest is finished.
int CFlagBuffer::queryPageFlag(s32 page) {
    int id = getQuestFlag(page);
    if (id == -1) {
        return 0;
    }
    u32 res = getGameFlag(id);
    return ((res - QUEST_STATE_FINISHED_A) <= 1);
}

// Load a quest by its id, or null.
CFlagBuffer* CFlagBuffer::build(int target) {
    sWindowFlagBuffer.clear();
    CBdat::getInstance();

    for (int i = 0; i < 28; i++) {
        BdatHeader* table = getQuestTable(i);
        int rowCount = CBdat::getMaxRow(table);
        for (int j = 0; j < rowCount; j++) {
            int quest = j + sQuestFirstIds.getFirstId(i);
            if (quest == target) {
                sWindowFlagBuffer.load(table, quest);
                return &sWindowFlagBuffer;
            }
        }
    }
    return nullptr;
}

// The index-th id of a range packed as first id (high half) and count (low half), or -1.
int getFlagInRange(unsigned int range, int index) {
    unsigned int count = range & 0xffff;
    unsigned int first = range >> 16;
    if (index >= (int)count) return -1;
    return first + index;
}
