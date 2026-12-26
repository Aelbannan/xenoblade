#include "kyoshin/CQuestData.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CQuestWindow.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include <string.h>
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

// Number of a quest-journal table (gQuestBdatTables). Known from the code: reportToQuests compares
// its counter signed, and the counter is not a plain int as in the three other loops over the
// tables. Guess: that it is an enum, its ++ and all names.
enum QuestTableNo {
    QUEST_TABLE_FIRST = 1, // table 0, JNL_quest0000, has no first id
    QUEST_TABLE_MAX = 28,
};

inline QuestTableNo& operator++(QuestTableNo& no) {
    return no = (QuestTableNo)(no + 1);
}

// name-guess: the first quest id of each quest-journal table.
struct CQuestIds {
    int v[28];
};

// First quest id of a quest-journal table.
static inline int getFirstId(CQuestIds ids, int table) {
    return ids.v[table];
}

// The first quest ids of the quest-journal tables. Known from the code: reportToQuests copies all
// ids once per table and does not read them from the table by name, as the other loops do.
// Guess: the class, its accessor and all names. A pointer to the ids would give the same code.
struct CQuestFirstIds {
    CQuestIds mIds;

    const CQuestIds& getIds() const { return mIds; }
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
CQuestData sLoadedQuest;

// Forget a quest: clear its state and the progress of its conditions.
void CQuestData::forget() {
    int idx = ((s32)mQuestId < 1000) ? mQuestId + FLAG_QUEST : -1;
    if (idx != -1) {
        setGameFlag(idx, QUEST_STATE_NONE);
        memset(mProgress, 0, 8);
    }
}

// Accepts the quest, and closes the two of its up_questID columns.
void CQuestData::accept() {
    int id = getQuestFlag(mQuestId);
    if (id == -1) {
        return;
    }
    setGameFlag(id, QUEST_STATE_ACCEPTED);
    memset(mProgress, 0, 8);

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
void CQuestData::finish() {
    if (sLoadedQuest.mNoReport == 0) {
        return;
    }
    int id = getQuestFlag(mQuestId);
    if (id == -1) {
        return;
    }
    if (mState == QUEST_STATE_FULFILLED_A) {
        setGameFlag(id, QUEST_STATE_FINISHED_A);
        mState = QUEST_STATE_FINISHED_A;
    } else if (mState == QUEST_STATE_FULFILLED_B) {
        setGameFlag(id, QUEST_STATE_FINISHED_B);
        mState = QUEST_STATE_FINISHED_B;
    }
}

// The answer to a quest in state 2, which nothing sets: accepts it again.
void CQuestData::restart() { accept(); }

// Whether the quest can be offered now.
bool CQuestData::canOffer() {
    if ((mFlags & FLAG_NOT_LOADED) != 0) {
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
// both routes are still open or no quest is loaded.
inline int CQuestData::getActiveRoute() const {
    if (!isLoaded()) {
        return -1;
    }
    if (sLoadedQuest.mRoutes[0].mExists != 0 && sLoadedQuest.mRoutes[1].mExists != 0) {
        if (sLoadedQuest.isGoalMet(0, 0) != 0) {
            return 0;
        }
        if (sLoadedQuest.isGoalMet(1, 0) != 0) {
            return 1;
        }
        return -1;
    }
    if (sLoadedQuest.mRoutes[0].mExists != 0) {
        return 0;
    }
    if (sLoadedQuest.mRoutes[1].mExists != 0) {
        return 1;
    }
    return -1;
}

// Reports an event (goal type, target id, count) to the quest. Marks the conditions it fulfils and returns 1 when
// the state of the quest changed. QUEST_GOAL_ITEM without an id hands the items over to the npc that was spoken to.
int CQuestData::reportEvent(int type, int value, int count, int npcId) {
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
    int oldState = mState;
    int active = getActiveRoute();
    int cur;
    int changed = 0;
    for (int route = active; route < 2; route++) {
        if (active == -1 && route == -1) continue;
        if (active == 0 && route != 0) continue;
        if (active == 1 && route != 1) continue;

        CQuestRoute* row = &mRoutes[route];
        s8* cells = mProgress[route];
        if (row->mExists == 0) continue;

        u8 maskAll = 0;
        u8 maskDone = 0;
        for (int j = 0; j < 4; j++) {
            if (row->mGoalTypes[j] == 0) continue;
            cur = cells[j];
            if (type != 0 && value != 0) {
                if (type == QUEST_GOAL_DEFEAT) {
                    if (type == row->mGoalTypes[j] && value == row->mGoalIds[j] && row->mGoalCounts[j] > cur) {
                        bool ok = true;
                        if (row->mOrdered != 0) {
                            if (j > 0 && sOrderedStates[j - 1][route] > mState) ok = false;
                        }
                        if (ok) {
                            cells[j]++;
                            int done = cells[j];
                            if (row->mGoalCounts[j] <= done) {
                                changed = 1;
                            }
                            if (mGenre == QUEST_GENRE_NORMAL || mGenre == 3) {
                                CUIWindowManager::createQstCntEnemy(mQuestId, (u16)value, (u8)done, row->mGoalCounts[j]);
                            }
                        }
                    }
                } else if (type == QUEST_GOAL_TALK || type == QUEST_GOAL_TALK_ENEMY) {
                    if (type == row->mGoalTypes[j] && value == row->mGoalIds[j] && cur < 1) {
                        bool ok = true;
                        int slot = row->mGoalCounts[j];
                        if (slot != 0 && count != slot) {
                            ok = false;
                        }
                        if (ok && mNpcId == value && j == 0 && cells[j] == 0 && row->mOrdered != 0) {
                            cells[j] = -1;
                            ok = false;
                        }
                        if (ok && row->mOrdered != 0) {
                            if (j > 0 && sOrderedStates[j - 1][route] > mState) ok = false;
                            if (mNoReport == 0) ok = false;
                        }
                        if (ok) {
                            cells[j] = 1;
                            changed = 1;
                        }
                    }
                } else if (type == QUEST_GOAL_ITEM) {
                    if (type == row->mGoalTypes[j] && value == row->mGoalIds[j] && cur < 1) {
                        bool ok = true;
                        if (row->mOrdered != 0) {
                            if (j > 0 && sOrderedStates[j - 1][route] > mState) ok = false;
                        }
                        if (ok) {
                            if ((int)CItemBlock::countItem(value) >= row->mGoalCounts[j]) {
                                cells[j] = 1;
                                cur = 1;
                                changed = 1;
                            }
                            if (mGenre != QUEST_GENRE_HIDDEN) {
                                CUIWindowManager::createQstCntItem(mQuestId, (u16)value,
                                                      (u8)CItemBlock::countItem(row->mGoalIds[j]),
                                                      row->mGoalCounts[j]);
                            }
                            if (cur >= 1) {
                                int itemType = getBdatStringColumnValue(
                                    ::cf::CfBdat::spItmItemListFileData, "itemType", value).h;
                                if (itemType == ITEM_KIND_COLLECT || itemType == ITEM_KIND_MATERIAL) {
                                    CItemBlock::removeItem((u16)value, row->mGoalCounts[j]);
                                }
                            }
                        }
                    }
                } else if (type == QUEST_GOAL_GIMMICK) {
                    if (type == row->mGoalTypes[j] && value == row->mGoalIds[j] && cur < 1) {
                        bool ok = true;
                        if (row->mOrdered != 0) {
                            if (j > 0 && sOrderedStates[j - 1][route] > mState) ok = false;
                        }
                        if (ok) {
                            cells[j]++;
                            CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_QUEST, mQuestId, 0, 0);
                        }
                    }
                } else if (type == QUEST_GOAL_QUEST) {
                    if (row->mGoalTypes[j] == QUEST_GOAL_QUEST && value == row->mGoalIds[j] && cur < 1) {
                        cells[j]++;
                        changed = 1;
                    }
                }
            } else if (type == QUEST_GOAL_ITEM && row->mGoalTypes[j] == QUEST_GOAL_ITEM) {
                if (row->mOrdered != 0) {
                    if ((j == 0 && mState >= QUEST_STATE_ACCEPTED) ||
                        (j != 0 && isGoalMet(route, j - 1) != 0 &&
                         sOrderedStates[j - 1][route] <= mState)) {
                        if (isGoalMet(route, j) == 0) {
                            if (row->mGoalTypes[j - 1] == QUEST_GOAL_TALK) {
                                if (npcId != row->mGoalIds[j - 1]) {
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
                                if (mGenre != QUEST_GENRE_HIDDEN) {
                                    CUIWindowManager::createQstCntItem(mQuestId, row->mGoalIds[j],
                                                          (u8)CItemBlock::countItem(row->mGoalIds[j]),
                                                          row->mGoalCounts[j]);
                                }
                                int itemType = getBdatStringColumnValue(
                                    ::cf::CfBdat::spItmItemListFileData, "itemType", row->mGoalIds[j]).h;
                                if (itemType == ITEM_KIND_COLLECT || itemType == ITEM_KIND_MATERIAL) {
                                    CItemBlock::removeItem(row->mGoalIds[j], row->mGoalCounts[j]);
                                }
                            }
                        }
                    }
                } else if (mNpcId == npcId && isGoalMet(route, j) != 0) {
                    if (cells[j] == 0) {
                        cells[j] = 1;
                        changed = 1;
                        if (mGenre != QUEST_GENRE_HIDDEN) {
                            CUIWindowManager::createQstCntItem(mQuestId, row->mGoalIds[j],
                                                  (u8)CItemBlock::countItem(row->mGoalIds[j]), row->mGoalCounts[j]);
                        }
                        int itemType = getBdatStringColumnValue(
                            ::cf::CfBdat::spItmItemListFileData, "itemType", row->mGoalIds[j]).h;
                        if (itemType == ITEM_KIND_COLLECT || itemType == ITEM_KIND_MATERIAL) {
                            CItemBlock::removeItem(row->mGoalIds[j], row->mGoalCounts[j]);
                        }
                    }
                }
            }
            int bit = 1 << j;
            maskAll |= bit;
            if (isGoalMet(route, j) != 0) {
                maskDone |= bit;
            }
        }

        if (row->mOrdered != 0) {
            // Ordered route: move the state up to the last condition done in sequence.
            changed = 0;
            for (int j = 0; j < 4; j++) {
                u8 bit = 1 << j;
                if ((maskAll & bit) == 0 || (maskDone & bit) == 0) break;
                if (mState < sOrderedStates[j][route]) {
                    mState = sOrderedStates[j][route];
                }
            }
        }
        if (maskAll == maskDone) {
            // An ordered route ending in a talk is only complete once reported.
            bool complete = true;
            for (int j = 3; j >= 0; j--) {
                if (row->mGoalTypes[j] != 0) {
                    if (row->mOrdered != 0) {
                        if (row->mGoalTypes[j] == QUEST_GOAL_TALK || row->mGoalTypes[j] == QUEST_GOAL_TALK_ENEMY) {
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
                mState = state;
            }
            if (sLoadedQuest.mNoReport != 0 && complete) {
                finish();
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
        if (mState != oldState) {
            return 1;
        }
    }
    return 0;
}

// Loads quest `row` of a quest-journal table: the quest's own columns, then the A and B completion routes (up to four
// conditions each).
void CQuestData::load(BdatHeader* table, int row) {
    clear();
    mQuestId = row;
    mGenre = getBdatStringColumnValue(table, "qst_genre", row).b;
    mNonAuto = getBdatStringColumnValue(table, "non_auto", row).b;
    BdatValue title = getBdatStringColumnValue(table, "title", row);
    mTitle = title.str;
    mNoMap = getBdatStringColumnValue(table, "no_map", row).b;
    mNpcId = getBdatStringColumnValue(table, "npc_id", row).h;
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
    mRoutes[0].mGoalTypes[0] = getBdatStringColumnValue(table, "type_succ_A1", row).b;
    if (mRoutes[0].mGoalTypes[0] != 0) {
        mRoutes[0].mGoalIds[0] = getBdatStringColumnValue(table, "cnd_succ_A1", row).h;
        mRoutes[0].mGoalCounts[0] = getBdatStringColumnValue(table, "num_succ_A1", row).b;
        mRoutes[0].mRelateFlags[0] = getBdatStringColumnValue(table, "flg_relate_A1", row).h;
        mRoutes[0].mRelateGains[0] = getBdatStringColumnValue(table, "up_relate_A1", row).b;
        mRoutes[0].mOrdered = getBdatStringColumnValue(table, "order_succ_A", row).b;
        mRoutes[0].mFamousGain = getBdatStringColumnValue(table, "up_famous_A", row).h;
        mRoutes[0].mRewards[0] = getBdatStringColumnValue(table, "reward_A1", row).h;
        mRoutes[0].mRewards[1] = getBdatStringColumnValue(table, "reward_A2", row).h;
        mRoutes[0].mRewards[2] = getBdatStringColumnValue(table, "reward_A3", row).h;
        mRoutes[0].mGoalTypes[1] = getBdatStringColumnValue(table, "type_succ_A2", row).b;
        if (mRoutes[0].mGoalTypes[1] != 0) {
            mRoutes[0].mGoalIds[1] = getBdatStringColumnValue(table, "cnd_succ_A2", row).h;
            mRoutes[0].mGoalCounts[1] = getBdatStringColumnValue(table, "num_succ_A2", row).b;
            mRoutes[0].mRelateFlags[1] = getBdatStringColumnValue(table, "flg_relate_A2", row).h;
            mRoutes[0].mRelateGains[1] = getBdatStringColumnValue(table, "up_relate_A2", row).b;
        }
        mRoutes[0].mGoalTypes[2] = getBdatStringColumnValue(table, "type_succ_A3", row).b;
        if (mRoutes[0].mGoalTypes[2] != 0) {
            mRoutes[0].mGoalIds[2] = getBdatStringColumnValue(table, "cnd_succ_A3", row).h;
            mRoutes[0].mGoalCounts[2] = getBdatStringColumnValue(table, "num_succ_A3", row).b;
            mRoutes[0].mRelateFlags[2] = getBdatStringColumnValue(table, "flg_relate_A3", row).h;
            mRoutes[0].mRelateGains[2] = getBdatStringColumnValue(table, "up_relate_A3", row).b;
        }
        mRoutes[0].mGoalTypes[3] = getBdatStringColumnValue(table, "type_succ_A4", row).b;
        if (mRoutes[0].mGoalTypes[3] != 0) {
            mRoutes[0].mGoalIds[3] = getBdatStringColumnValue(table, "cnd_succ_A4", row).h;
            mRoutes[0].mGoalCounts[3] = getBdatStringColumnValue(table, "num_succ_A4", row).b;
            mRoutes[0].mRelateFlags[3] = getBdatStringColumnValue(table, "flg_relate_A4", row).h;
            mRoutes[0].mRelateGains[3] = getBdatStringColumnValue(table, "up_relate_A4", row).b;
        }
        mRoutes[0].mExists = 1;
    }
    mRoutes[1].mGoalTypes[0] = getBdatStringColumnValue(table, "type_succ_B1", row).b;
    if (mRoutes[1].mGoalTypes[0] != 0) {
        mRoutes[1].mGoalIds[0] = getBdatStringColumnValue(table, "cnd_succ_B1", row).h;
        mRoutes[1].mGoalCounts[0] = getBdatStringColumnValue(table, "num_succ_B1", row).b;
        mRoutes[1].mRelateFlags[0] = getBdatStringColumnValue(table, "flg_relate_B1", row).h;
        mRoutes[1].mRelateGains[0] = getBdatStringColumnValue(table, "up_relate_B1", row).b;
        mRoutes[1].mOrdered = getBdatStringColumnValue(table, "order_succ_B", row).b;
        mRoutes[1].mFamousGain = getBdatStringColumnValue(table, "up_famous_B", row).h;
        mRoutes[1].mRewards[0] = getBdatStringColumnValue(table, "reward_B1", row).h;
        mRoutes[1].mRewards[1] = getBdatStringColumnValue(table, "reward_B2", row).h;
        mRoutes[1].mRewards[2] = getBdatStringColumnValue(table, "reward_B3", row).h;
        mRoutes[1].mGoalTypes[1] = getBdatStringColumnValue(table, "type_succ_B2", row).b;
        if (mRoutes[1].mGoalTypes[1] != 0) {
            mRoutes[1].mGoalIds[1] = getBdatStringColumnValue(table, "cnd_succ_B2", row).h;
            mRoutes[1].mGoalCounts[1] = getBdatStringColumnValue(table, "num_succ_B2", row).b;
            mRoutes[1].mRelateFlags[1] = getBdatStringColumnValue(table, "flg_relate_B2", row).h;
            mRoutes[1].mRelateGains[1] = getBdatStringColumnValue(table, "up_relate_B2", row).b;
        }
        mRoutes[1].mGoalTypes[2] = getBdatStringColumnValue(table, "type_succ_B3", row).b;
        if (mRoutes[1].mGoalTypes[2] != 0) {
            mRoutes[1].mGoalIds[2] = getBdatStringColumnValue(table, "cnd_succ_B3", row).h;
            mRoutes[1].mGoalCounts[2] = getBdatStringColumnValue(table, "num_succ_B3", row).b;
            mRoutes[1].mRelateFlags[2] = getBdatStringColumnValue(table, "flg_relate_B3", row).h;
            mRoutes[1].mRelateGains[2] = getBdatStringColumnValue(table, "up_relate_B3", row).b;
        }
        mRoutes[1].mGoalTypes[3] = getBdatStringColumnValue(table, "type_succ_B4", row).b;
        if (mRoutes[1].mGoalTypes[3] != 0) {
            mRoutes[1].mGoalIds[3] = getBdatStringColumnValue(table, "cnd_succ_B4", row).h;
            mRoutes[1].mGoalCounts[3] = getBdatStringColumnValue(table, "num_succ_B4", row).b;
            mRoutes[1].mRelateFlags[3] = getBdatStringColumnValue(table, "flg_relate_B4", row).h;
            mRoutes[1].mRelateGains[3] = getBdatStringColumnValue(table, "up_relate_B4", row).b;
        }
        mRoutes[1].mExists = 1;
    }

    mState = getGameFlag(row < 0x3E8 ? row + FLAG_QUEST : -1);
    mProgress = cf::CtrlObjectParamWork::getQuestRoutes(mQuestId);
    mFlags &= ~FLAG_NOT_LOADED;
}

// Whether condition `index` of a completion route is met.
int CQuestData::isGoalMet(u32 route, u32 index) {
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
    switch (mState) {
    case QUEST_STATE_FULFILLED_A:
    case QUEST_STATE_FULFILLED_B:
    case QUEST_STATE_FINISHED_A:
    case QUEST_STATE_FINISHED_B:
        return 1;
    }
    CQuestRoute* row = &mRoutes[route];
    u16 type = row->mGoalTypes[index];
    if (type == QUEST_GOAL_ITEM) {
        if (mProgress[route][index] >= 1) {
            return 1;
        }
        if ((int)CItemBlock::countItem(row->mGoalIds[index]) >= row->mGoalCounts[index]) {
            return 1;
        }
        if (row->mOrdered != 0 && sOrderedStates[index][route] <= mState) {
            // The state may belong to the other route.
            for (int i = 0; i < 4; i++) {
                if (mState == sOrderedStates[i][!route]) {
                    return 0;
                }
            }
            return 1;
        }
        return 0;
    }
    if (type == QUEST_GOAL_TALK || type == QUEST_GOAL_TALK_ENEMY || type == QUEST_GOAL_GIMMICK) {
        if (mProgress[route][index] >= 1) {
            return 1;
        }
        if (row->mOrdered != 0 && sOrderedStates[index][route] <= mState) {
            // The state may belong to the other route.
            for (int i = 0; i < 4; i++) {
                if (mState == sOrderedStates[i][!route]) {
                    return 0;
                }
            }
            return 1;
        }
        return 0;
    }
    if (type == QUEST_GOAL_QUEST) {
        int flagId = getQuestFlag(row->mGoalIds[index]);
        if (flagId == -1) {
            return 0;
        }
        u32 res = getGameFlag(flagId);
        return res - QUEST_STATE_FINISHED_A <= 1;
    }
    return mProgress[route][index] >= row->mGoalCounts[index];
}

// Loads the quest of an npc that is accepted or fulfilled, or null.
CQuestData* CQuestData::loadAcceptedOf(int npcId) {
    sLoadedQuest.clear();
    CBdat::getInstance();

    for (int i = 0; i < 28; i++) {
        BdatHeader* table = getQuestTable(i);
        int rowCount = CBdat::getMaxRow(table);
        for (int j = 0; j < rowCount; j++) {
            int quest = j + sQuestFirstIds.getFirstId(i);
            BdatValue npc = getBdatStringColumnValue(table, "npc_id", quest);
            if (npc.h != npcId) continue;
            sLoadedQuest.load(table, quest);
            if (sLoadedQuest.mNonAuto != 0) continue;
            int flag = getQuestFlag(sLoadedQuest.mQuestId);
            if (flag == -1) {
                return nullptr;
            }
            int state = getGameFlag(flag);
            sLoadedQuest.mState = state;
            if (state == QUEST_STATE_ACCEPTED) return &sLoadedQuest;
            if (state == 2) return &sLoadedQuest;
            if (state == QUEST_STATE_FULFILLED_A) return &sLoadedQuest;
            if (state == QUEST_STATE_FULFILLED_B) return &sLoadedQuest;
        }
    }
    return nullptr;
}

// Loads the quest an npc can offer now, or null.
CQuestData* CQuestData::loadOfferOf(int npcId) {
    sLoadedQuest.clear();
    CBdat::getInstance();

    for (int i = 0; i < 28; i++) {
        BdatHeader* table = gQuestBdatTables[i];
        int rowCount = CBdat::getMaxRow(table);
        for (int j = 0; j < rowCount; j++) {
            int quest = j + sQuestFirstIds.getFirstId(i);
            BdatValue npc = getBdatStringColumnValue(table, "npc_id", quest);
            if (npc.h != npcId) continue;
            sLoadedQuest.load(table, quest);
            if (sLoadedQuest.mNonAuto == 0 && sLoadedQuest.canOffer()) {
                sLoadedQuest.mState = QUEST_STATE_NONE;
                return &sLoadedQuest;
            }
        }
    }
    return nullptr;
}

// Report an event to every quest in progress. Quests it completes are reported in
// turn (goal type 4), and the pass repeats while any quest state changed.
void CQuestData::reportToQuests(int type, int value, int count) {
    CBdat::getInstance();
    for (;;) {
        bool changed = false;
        int finished[10] = {0};
        int finishedCount = 0;
        for (QuestTableNo i = QUEST_TABLE_FIRST; i < QUEST_TABLE_MAX; ++i) {
            CQuestIds firstIds = sQuestFirstIds.getIds();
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
                    sLoadedQuest.load(table, quest);
                    if (sLoadedQuest.mNonAuto != 0) break;
                    if (sLoadedQuest.reportEvent(type, value, count, 0) != 0) {
                        if (sLoadedQuest.mRoutes[sLoadedQuest.getActiveRoute()].mOrdered == 0 &&
                            sLoadedQuest.mNoReport == 0) {
                            setGameFlag(flag, sLoadedQuest.mState);
                            changed = true;
                        } else if (type != QUEST_GOAL_TALK && type != QUEST_GOAL_TALK_ENEMY &&
                                   sLoadedQuest.mRoutes[sLoadedQuest.getActiveRoute()].mOrdered != 0) {
                            setGameFlag(flag, sLoadedQuest.mState);
                            changed = true;
                        } else {
                            sLoadedQuest.mState = getGameFlag(flag);
                        }
                    } else {
                        sLoadedQuest.mState = getGameFlag(flag);
                    }
                    if (type == QUEST_GOAL_TALK || type == QUEST_GOAL_TALK_ENEMY) {
                        if (sLoadedQuest.reportEvent(QUEST_GOAL_ITEM, 0, 3, value) != 0) {
                            setGameFlag(flag, sLoadedQuest.mState);
                            changed = true;
                        } else {
                            sLoadedQuest.mState = getGameFlag(flag);
                        }
                    }
                    if (sLoadedQuest.mState == QUEST_STATE_FINISHED_A ||
                        sLoadedQuest.mState == QUEST_STATE_FINISHED_B) {
                        finished[finishedCount++] = quest;
                    }
                    break;
                }
            }
        }
        for (int i = 0; i < finishedCount; i++) {
            reportToQuests(QUEST_GOAL_QUEST, finished[i], 0);
        }
        if (!changed) break;
        type = 0;
        value = 0;
    }
}

// Whether a quest is finished.
int CQuestData::isFinished(s32 quest) {
    int id = getQuestFlag(quest);
    if (id == -1) {
        return 0;
    }
    u32 res = getGameFlag(id);
    return ((res - QUEST_STATE_FINISHED_A) <= 1);
}

// Loads a quest by its id, or null.
CQuestData* CQuestData::loadById(int id) {
    sLoadedQuest.clear();
    CBdat::getInstance();

    for (int i = 0; i < 28; i++) {
        BdatHeader* table = getQuestTable(i);
        int rowCount = CBdat::getMaxRow(table);
        for (int j = 0; j < rowCount; j++) {
            int quest = j + sQuestFirstIds.getFirstId(i);
            if (quest == id) {
                sLoadedQuest.load(table, quest);
                return &sLoadedQuest;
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
