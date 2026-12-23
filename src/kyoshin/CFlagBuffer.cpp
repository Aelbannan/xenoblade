#include "kyoshin/CFlagBuffer.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/CQuestWindow.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include <string.h>

// name-guess: one first quest id per quest-journal table (gQuestBdatTables).
struct CFlagOffsets {
    int v[28];
};

// Save flag that holds a quest's state, or -1.
static inline int getQuestFlag(int quest) {
    return quest < 1000 ? quest + 0x220 : -1;
}

// First quest id of a table. Passed by value: retail copies the block at each use.
static inline int getQuestFirstId(CFlagOffsets ids, int table) {
    return ids.v[table];
}

// First quest id of each quest-journal table.
static const CFlagOffsets sQuestFirstIds = {{
    0x000, 0x001, 0x056, 0x074, 0x0AE, 0x105, 0x114, 0x137, 0x15F, 0x1D1, 0x1D2, 0x1F0, 0x218, 0x263,
    0x272, 0x281, 0x2A9, 0x2D1, 0x2EF, 0x000, 0x32B, 0x352, 0x353, 0x37B, 0x399, 0x3C1, 0x000, 0x000,
}};

// The loaded quest.
CFlagBuffer sWindowFlagBuffer;

// Forget a quest: clear its state and the progress of its conditions.
void UIWin_FlagBufClear(CFlagBuffer* flagBuf) {
    u16 page = flagBuf->mQuestId;
    int idx = ((s32)page < 1000) ? page + 544 : -1;
    if (idx != -1) {
        CtrlRemote_SetSharedBit(idx, 0);
        memset(flagBuf->mItemByteTable, 0, 8);
    }
}

// Accept the quest, and open the quests that follow it.
void CFlagBuffer::reset() {
    int v52 = mQuestId;
    int id = getQuestFlag(v52);
    if (id == -1) {
        return;
    }
    CtrlRemote_SetSharedBit(id, 1);
    memset(mItemByteTable, 0, 8);

    int v68 = mNextQuestId1;
    if (v68 != 0) {
        id = getQuestFlag(v68);
        if (id == -1) {
            return;
        }
        CtrlRemote_SetSharedBit(id, 0xC8);
    }

    int v6A = mNextQuestId2;
    if (v6A != 0) {
        id = getQuestFlag(v6A);
        if (id == -1) {
            return;
        }
        CtrlRemote_SetSharedBit(id, 0xC8);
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
    if (mFlagMemoryState == 0xFC) {
        CtrlRemote_SetSharedBit(id, 0xFE);
        mFlagMemoryState = 0xFE;
    } else if (mFlagMemoryState == 0xFD) {
        CtrlRemote_SetSharedBit(id, 0xFF);
        mFlagMemoryState = 0xFF;
    }
}

void CFlagBuffer::resetThunk() { reset(); }

// Whether the quest can be offered now.
int CFlagBuffer::canShow() {
    if ((mActiveFlag & 1) != 0) {
        return 0;
    }

    int v52 = mQuestId;
    int id = getQuestFlag(v52);
    if (id == -1) {
        return 0;
    }
    int res = (int)CtrlRemote_TouchBitByArg((u32)id);
    if (res == 1) {
        return 0;
    }
    if (res == 0x6F || res == 0x70 || res == 0x79 || res == 0x7A ||
        res == 0x83 || res == 0x84 || (u32)(res - 0x8D) <= 1) {
        return 0;
    }
    if (res == 0xC8) {
        return 0;
    }
    if ((u32)(res - 0xFE) <= 1) {
        return 0;
    }

    int v58 = mScenarioFlag;
    if (v58 == 0 && mReqQuestId == 0 && mFamousArea == 0 &&
        mMeetNpcId1 == 0 && mMeetNpcId2 == 0 &&
        mRelateFlag == 0) {
        return 0;
    }
    if (v58 != 0 && (int)CtrlRemote_TouchBitByArg(0x20) < mScenarioFlag) {
        return 0;
    }

    int v5a = mReqQuestId;
    if (v5a != 0) {
        id = getQuestFlag(v5a);
        if (id == -1) {
            return 0;
        }
        int res = (int)CtrlRemote_TouchBitByArg((u32)id);
        if (res != 0xFE && res != 0xFF) {
            return 0;
        }
    }

    int v5c = mFamousArea;
    if (v5c != 0) {
        id = -1;
        if (v5c < 7) {
            id = v5c + 0x21;
        }
        if (id == -1) {
            return 0;
        }
        int res = (int)CtrlRemote_TouchBitByArg((u32)id);
        if (res < (int)mReqFamous) {
            return 0;
        }
    }

    // Column reads land in memory slots (retail spills them to the frame);
    // written as words, re-read as halfwords.
    union ColSlot {
        u32 w;
        u16 h;
    };
    ColSlot colA;
    ColSlot colB;

    int v60 = mMeetNpcId1;
    if (v60 != 0) {
        colA.w = getBdatStringColumnValue(::cf::CfBdat::spFldNpcListFileData, "rlt_meet",
                                          v60);
        id = -1;
        if ((int)colA.h < 0x12C) {
            id = colA.h + 0xA20;
        }
        if (id == -1) {
            return 0;
        }
        if ((int)CtrlRemote_TouchBitByArg((u32)id) == 0) {
            return 0;
        }
    }

    int v62 = mMeetNpcId2;
    if (v62 != 0) {
        colB.w = getBdatStringColumnValue(::cf::CfBdat::spFldNpcListFileData, "rlt_meet",
                                          v62);
        id = -1;
        if ((int)colB.h < 0x12C) {
            id = colB.h + 0xA20;
        }
        if (id == -1) {
            return 0;
        }
        if ((int)CtrlRemote_TouchBitByArg((u32)id) == 0) {
            return 0;
        }
    }

    int v64 = mRelateFlag;
    if (v64 != 0) {
        id = -1;
        if (v64 < 0x190) {
            id = v64 + 0x608;
        }
        if (id == -1) {
            return 0;
        }
        int res = (int)CtrlRemote_TouchBitByArg((u32)id);
        if (res != (int)mReqRelate) {
            return 0;
        }
    }

    return 1;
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

// Report an event (goal type, target id, count) to the loaded quest. Marks the
// conditions it fulfils, advances the quest state and returns 1 when the state changed.
int CFlagBuffer::updateItemAvail(int type, int value, int count, int category) {
    // Quest state reached once condition j of an ordered route is done, [j][route].
    static const int sOrderedStates[4][2] = {
        {0x6F, 0x70},
        {0x79, 0x7A},
        {0x83, 0x84},
        {0x8D, 0x8E},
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
                                UIWin_CreateQuestLog0(mQuestId, (u16)value, (u8)done, row->mEntryLimits[j]);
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
                            if ((int)CItem_sumFamilyByte6((u16)value) >= row->mEntryLimits[j]) {
                                cells[j] = 1;
                                cur = 1;
                                changed = 1;
                            }
                            if (mQuestLogMode != 2) {
                                UIWin_CreateQuestLog1(mQuestId, (u16)value,
                                                      (u8)CItem_sumFamilyByte6(row->mEntryValues[j]),
                                                      row->mEntryLimits[j]);
                            }
                            if (cur >= 1) {
                                int itemType = BdatValue::toU16(getBdatStringColumnValue(
                                    ::cf::CfBdat::spItmItemListFileData, "itemType", value));
                                if (itemType == 10 || itemType == 11) {
                                    CItem_consumeFamilyCnt((u16)value, row->mEntryLimits[j]);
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
                            UIWin_CreateMenuUpdate(1, mQuestId, 0, 0);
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
                    if ((j == 0 && mFlagMemoryState >= 1) ||
                        (j != 0 && queryItemAvail(route, j - 1) != 0 &&
                         sOrderedStates[j - 1][route] <= mFlagMemoryState)) {
                        if (queryItemAvail(route, j) == 0) {
                            if (row->mEntryTypes[j - 1] == QUEST_GOAL_TALK) {
                                if (category != row->mEntryValues[j - 1]) {
                                    // Retail tests this too and then does nothing.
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
                                    UIWin_CreateQuestLog1(mQuestId, row->mEntryValues[j],
                                                          (u8)CItem_sumFamilyByte6(row->mEntryValues[j]),
                                                          row->mEntryLimits[j]);
                                }
                                int itemType = BdatValue::toU16(getBdatStringColumnValue(
                                    ::cf::CfBdat::spItmItemListFileData, "itemType", row->mEntryValues[j]));
                                if (itemType == 10 || itemType == 11) {
                                    CItem_consumeFamilyCnt(row->mEntryValues[j], row->mEntryLimits[j]);
                                }
                            }
                        }
                    }
                } else if (mCategoryId == category && queryItemAvail(route, j) != 0) {
                    if (cells[j] == 0) {
                        cells[j] = 1;
                        changed = 1;
                        if (mQuestLogMode != 2) {
                            UIWin_CreateQuestLog1(mQuestId, row->mEntryValues[j],
                                                  (u8)CItem_sumFamilyByte6(row->mEntryValues[j]), row->mEntryLimits[j]);
                        }
                        int itemType = BdatValue::toU16(getBdatStringColumnValue(
                            ::cf::CfBdat::spItmItemListFileData, "itemType", row->mEntryValues[j]));
                        if (itemType == 10 || itemType == 11) {
                            CItem_consumeFamilyCnt(row->mEntryValues[j], row->mEntryLimits[j]);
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
                    }
                    break;
                }
            }
            if (complete) {
                int state = 0xFD;
                if (route == 0) {
                    state = 0xFC;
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
            UIWin_CreateMenuUpdate(1, mQuestId, 0, 0);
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
    mQuestLogMode = BdatValue::toU8(getBdatStringColumnValue(table, "qst_genre", row));
    mWindowOpenGuard = BdatValue::toU8(getBdatStringColumnValue(table, "non_auto", row));
    BdatValue title;
    title.w = getBdatStringColumnValue(table, "title", row);
    mTitle = title.str;
    mNoMap = BdatValue::toU8(getBdatStringColumnValue(table, "no_map", row));
    mCategoryId = BdatValue::toU16(getBdatStringColumnValue(table, "npc_id", row));
    mRefuseMessage = BdatValue::toU8(getBdatStringColumnValue(table, "mes_refuse", row));
    mScenarioFlag = BdatValue::toU16(getBdatStringColumnValue(table, "flg_s", row));
    mReqQuestId = BdatValue::toU16(getBdatStringColumnValue(table, "cnd_questID", row));
    mFamousArea = BdatValue::toU8(getBdatStringColumnValue(table, "flg_famous", row));
    mReqFamous = BdatValue::toU16(getBdatStringColumnValue(table, "cnd_famous", row));
    mMeetNpcId1 = BdatValue::toU16(getBdatStringColumnValue(table, "npcmeetID1", row));
    mMeetNpcId2 = BdatValue::toU16(getBdatStringColumnValue(table, "npcmeetID2", row));
    mRelateFlag = BdatValue::toU16(getBdatStringColumnValue(table, "flg_relate", row));
    mReqRelate = BdatValue::toU8(getBdatStringColumnValue(table, "cnd_relate", row));
    mNextQuestId1 = BdatValue::toU16(getBdatStringColumnValue(table, "up_questID", row));
    mNextQuestId2 = BdatValue::toU16(getBdatStringColumnValue(table, "up_questID2", row));
    mNoReport = BdatValue::toU8(getBdatStringColumnValue(table, "no_report", row));
    mItemRows[0].mEntryTypes[0] = BdatValue::toU8(getBdatStringColumnValue(table, "type_succ_A1", row));
    if (mItemRows[0].mEntryTypes[0] != 0) {
        mItemRows[0].mEntryValues[0] = BdatValue::toU16(getBdatStringColumnValue(table, "cnd_succ_A1", row));
        mItemRows[0].mEntryLimits[0] = BdatValue::toU8(getBdatStringColumnValue(table, "num_succ_A1", row));
        mItemRows[0].mRelateFlags[0] = BdatValue::toU16(getBdatStringColumnValue(table, "flg_relate_A1", row));
        mItemRows[0].mRelateGains[0] = BdatValue::toU8(getBdatStringColumnValue(table, "up_relate_A1", row));
        mItemRows[0].mFlagTableEnabled = BdatValue::toU8(getBdatStringColumnValue(table, "order_succ_A", row));
        mItemRows[0].mFamousGain = BdatValue::toU16(getBdatStringColumnValue(table, "up_famous_A", row));
        mItemRows[0].mRewards[0] = BdatValue::toU16(getBdatStringColumnValue(table, "reward_A1", row));
        mItemRows[0].mRewards[1] = BdatValue::toU16(getBdatStringColumnValue(table, "reward_A2", row));
        mItemRows[0].mRewards[2] = BdatValue::toU16(getBdatStringColumnValue(table, "reward_A3", row));
        mItemRows[0].mEntryTypes[1] = BdatValue::toU8(getBdatStringColumnValue(table, "type_succ_A2", row));
        if (mItemRows[0].mEntryTypes[1] != 0) {
            mItemRows[0].mEntryValues[1] = BdatValue::toU16(getBdatStringColumnValue(table, "cnd_succ_A2", row));
            mItemRows[0].mEntryLimits[1] = BdatValue::toU8(getBdatStringColumnValue(table, "num_succ_A2", row));
            mItemRows[0].mRelateFlags[1] = BdatValue::toU16(getBdatStringColumnValue(table, "flg_relate_A2", row));
            mItemRows[0].mRelateGains[1] = BdatValue::toU8(getBdatStringColumnValue(table, "up_relate_A2", row));
        }
        mItemRows[0].mEntryTypes[2] = BdatValue::toU8(getBdatStringColumnValue(table, "type_succ_A3", row));
        if (mItemRows[0].mEntryTypes[2] != 0) {
            mItemRows[0].mEntryValues[2] = BdatValue::toU16(getBdatStringColumnValue(table, "cnd_succ_A3", row));
            mItemRows[0].mEntryLimits[2] = BdatValue::toU8(getBdatStringColumnValue(table, "num_succ_A3", row));
            mItemRows[0].mRelateFlags[2] = BdatValue::toU16(getBdatStringColumnValue(table, "flg_relate_A3", row));
            mItemRows[0].mRelateGains[2] = BdatValue::toU8(getBdatStringColumnValue(table, "up_relate_A3", row));
        }
        mItemRows[0].mEntryTypes[3] = BdatValue::toU8(getBdatStringColumnValue(table, "type_succ_A4", row));
        if (mItemRows[0].mEntryTypes[3] != 0) {
            mItemRows[0].mEntryValues[3] = BdatValue::toU16(getBdatStringColumnValue(table, "cnd_succ_A4", row));
            mItemRows[0].mEntryLimits[3] = BdatValue::toU8(getBdatStringColumnValue(table, "num_succ_A4", row));
            mItemRows[0].mRelateFlags[3] = BdatValue::toU16(getBdatStringColumnValue(table, "flg_relate_A4", row));
            mItemRows[0].mRelateGains[3] = BdatValue::toU8(getBdatStringColumnValue(table, "up_relate_A4", row));
        }
        mItemRows[0].mPopulated = 1;
    }
    mItemRows[1].mEntryTypes[0] = BdatValue::toU8(getBdatStringColumnValue(table, "type_succ_B1", row));
    if (mItemRows[1].mEntryTypes[0] != 0) {
        mItemRows[1].mEntryValues[0] = BdatValue::toU16(getBdatStringColumnValue(table, "cnd_succ_B1", row));
        mItemRows[1].mEntryLimits[0] = BdatValue::toU8(getBdatStringColumnValue(table, "num_succ_B1", row));
        mItemRows[1].mRelateFlags[0] = BdatValue::toU16(getBdatStringColumnValue(table, "flg_relate_B1", row));
        mItemRows[1].mRelateGains[0] = BdatValue::toU8(getBdatStringColumnValue(table, "up_relate_B1", row));
        mItemRows[1].mFlagTableEnabled = BdatValue::toU8(getBdatStringColumnValue(table, "order_succ_B", row));
        mItemRows[1].mFamousGain = BdatValue::toU16(getBdatStringColumnValue(table, "up_famous_B", row));
        mItemRows[1].mRewards[0] = BdatValue::toU16(getBdatStringColumnValue(table, "reward_B1", row));
        mItemRows[1].mRewards[1] = BdatValue::toU16(getBdatStringColumnValue(table, "reward_B2", row));
        mItemRows[1].mRewards[2] = BdatValue::toU16(getBdatStringColumnValue(table, "reward_B3", row));
        mItemRows[1].mEntryTypes[1] = BdatValue::toU8(getBdatStringColumnValue(table, "type_succ_B2", row));
        if (mItemRows[1].mEntryTypes[1] != 0) {
            mItemRows[1].mEntryValues[1] = BdatValue::toU16(getBdatStringColumnValue(table, "cnd_succ_B2", row));
            mItemRows[1].mEntryLimits[1] = BdatValue::toU8(getBdatStringColumnValue(table, "num_succ_B2", row));
            mItemRows[1].mRelateFlags[1] = BdatValue::toU16(getBdatStringColumnValue(table, "flg_relate_B2", row));
            mItemRows[1].mRelateGains[1] = BdatValue::toU8(getBdatStringColumnValue(table, "up_relate_B2", row));
        }
        mItemRows[1].mEntryTypes[2] = BdatValue::toU8(getBdatStringColumnValue(table, "type_succ_B3", row));
        if (mItemRows[1].mEntryTypes[2] != 0) {
            mItemRows[1].mEntryValues[2] = BdatValue::toU16(getBdatStringColumnValue(table, "cnd_succ_B3", row));
            mItemRows[1].mEntryLimits[2] = BdatValue::toU8(getBdatStringColumnValue(table, "num_succ_B3", row));
            mItemRows[1].mRelateFlags[2] = BdatValue::toU16(getBdatStringColumnValue(table, "flg_relate_B3", row));
            mItemRows[1].mRelateGains[2] = BdatValue::toU8(getBdatStringColumnValue(table, "up_relate_B3", row));
        }
        mItemRows[1].mEntryTypes[3] = BdatValue::toU8(getBdatStringColumnValue(table, "type_succ_B4", row));
        if (mItemRows[1].mEntryTypes[3] != 0) {
            mItemRows[1].mEntryValues[3] = BdatValue::toU16(getBdatStringColumnValue(table, "cnd_succ_B4", row));
            mItemRows[1].mEntryLimits[3] = BdatValue::toU8(getBdatStringColumnValue(table, "num_succ_B4", row));
            mItemRows[1].mRelateFlags[3] = BdatValue::toU16(getBdatStringColumnValue(table, "flg_relate_B4", row));
            mItemRows[1].mRelateGains[3] = BdatValue::toU8(getBdatStringColumnValue(table, "up_relate_B4", row));
        }
        mItemRows[1].mPopulated = 1;
    }

    mFlagMemoryState = CtrlRemote_TouchBitByArg(row < 0x3E8 ? row + 0x220 : -1);
    mItemByteTable = CtrlObjectParam_GetItemSlotEntry(mQuestId);
    mActiveFlag &= ~1;
}

// Whether condition `index` of a completion route is met.
int CFlagBuffer::queryItemAvail(u32 route, u32 index) {
    // Quest state reached once condition j of an ordered route is done, [j][route].
    static const int sOrderedStates[4][2] = {
        {0x6F, 0x70},
        {0x79, 0x7A},
        {0x83, 0x84},
        {0x8D, 0x8E},
    };

    if (!isLoaded()) {
        return 0;
    }
    switch (mFlagMemoryState) {
    case 0xFC:
    case 0xFD:
    case 0xFE:
    case 0xFF:
        return 1;
    }
    CItemQueryRow* row = &mItemRows[route];
    u16 type = row->mEntryTypes[index];
    if (type == QUEST_GOAL_ITEM) {
        if (mItemByteTable[route][index] >= 1) {
            return 1;
        }
        if ((int)CItem_sumFamilyByte6(row->mEntryValues[index]) >= row->mEntryLimits[index]) {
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
        u32 res = CtrlRemote_TouchBitByArg((u32)flagId);
        return res - 0xFE <= 1;
    }
    return mItemByteTable[route][index] >= row->mEntryLimits[index];
}

// Load the quest given by an npc that is in progress, or null.
CFlagBuffer* UIWin_BuildFlagBufBySlot(u32 target) {
    // Declared up-front: retail forms both table addresses and zeroes the
    // index/cursors before the first block copy.
    CFlagOffsets tmp;
    CFlagOffsets work;
    BdatHeader* entry;
    BdatHeader** table;
    const int* off;
    int i;

    sWindowFlagBuffer.clear();
    Bdat_GetTable_AA34();

    table = gQuestBdatTables;
    off = tmp.v;
    i = 0;
    work = sQuestFirstIds;

    for (; i < 28; ++i) {
        entry = *table;
        int count = (int)Bdat_GetMaxRow_B1EC(entry);
        for (int j = 0; j < count; ++j) {
            tmp = work;
            int v = j + *off;
            union { u32 raw; u16 h[2]; } cell;
            cell.raw = getBdatStringColumnValue(entry, "npc_id", v);
            if (cell.h[0] == (int)target) {
                sWindowFlagBuffer.load(entry, v);
                if (sWindowFlagBuffer.mWindowOpenGuard == 0) {
                    int id = getQuestFlag(sWindowFlagBuffer.mQuestId);
                    if (id == -1) {
                        return NULL;
                    }
                    int res = (int)CtrlRemote_TouchBitByArg((u32)id);
                    sWindowFlagBuffer.mFlagMemoryState = (u32)res;
                    if (res == 1) {
                        return &sWindowFlagBuffer;
                    }
                    if (res == 2) {
                        return &sWindowFlagBuffer;
                    }
                    if (res == 0xFC) {
                        return &sWindowFlagBuffer;
                    }
                    if (res == 0xFD) {
                        return &sWindowFlagBuffer;
                    }
                }
            }
        }
        ++table;
        ++off;
    }
    return NULL;
}

// Load the quest an npc can offer now, or null.
CFlagBuffer* UIWin_BuildFlagBufCanShow(int target) {
    CFlagOffsets tmp;
    CFlagOffsets work;
    BdatHeader** table;
    const int* off;
    int i;
    BdatHeader* entry;
    union {
        u32 w;
        u16 h;
    } col;

    sWindowFlagBuffer.clear();
    Bdat_GetTable_AA34();

    table = gQuestBdatTables;
    off = tmp.v;
    i = 0;
    work = sQuestFirstIds;

    for (; i < 28; ++i, ++table, ++off) {
        entry = *table;
        int count = (int)Bdat_GetMaxRow_B1EC(entry);
        for (int j = 0; j < count; ++j) {
            tmp = work;
            u32 v = j + *off;
            col.w = getBdatStringColumnValue(entry, "npc_id", (int)v);
            if (col.h == target) {
                sWindowFlagBuffer.load(entry, v);
                if (sWindowFlagBuffer.mWindowOpenGuard == 0 && sWindowFlagBuffer.canShow() != 0) {
                    sWindowFlagBuffer.mFlagMemoryState = 0;
                    return &sWindowFlagBuffer;
                }
            }
        }
    }
    return NULL;
}

// Report an event to every quest in progress. Quests it completes are reported in
// turn (goal type 4), and the pass repeats while any quest state changed.
void UIWin_BuildFlagBufRec(int type, int value, int count) {
    Bdat_GetTable_AA34();
    for (;;) {
        bool changed = false;
        CFlagOffsets firstIds = sQuestFirstIds;
        int finished[10] = {0};
        int finishedCount = 0;
        for (u32 i = 1; i < 28; i++) {
            if (getQuestFirstId(firstIds, i) == 0) continue;
            BdatHeader* table = gQuestBdatTables[i];
            int rowCount = Bdat_GetMaxRow_B1EC(table);
            for (int j = 0; j < rowCount; j++) {
                int quest = j + getQuestFirstId(firstIds, i);
                int flag = getQuestFlag(quest);
                if (flag == -1) {
                    return;
                }
                switch (CtrlRemote_TouchBitByArg(flag)) {
                case 1:
                case 0x6F:
                case 0x70:
                case 0x79:
                case 0x7A:
                case 0x83:
                case 0x84:
                case 0x8D:
                case 0x8E:
                    sWindowFlagBuffer.load(table, quest);
                    if (sWindowFlagBuffer.mWindowOpenGuard != 0) break;
                    if (sWindowFlagBuffer.updateItemAvail(type, value, count, 0) != 0) {
                        if (sWindowFlagBuffer.mItemRows[sWindowFlagBuffer.getActiveRow()].mFlagTableEnabled == 0 &&
                            sWindowFlagBuffer.mNoReport == 0) {
                            CtrlRemote_SetSharedBit(flag, sWindowFlagBuffer.mFlagMemoryState);
                            changed = true;
                        } else if (type != QUEST_GOAL_TALK && type != QUEST_GOAL_TALK_ENEMY &&
                                   sWindowFlagBuffer.mItemRows[sWindowFlagBuffer.getActiveRow()].mFlagTableEnabled != 0) {
                            CtrlRemote_SetSharedBit(flag, sWindowFlagBuffer.mFlagMemoryState);
                            changed = true;
                        } else {
                            sWindowFlagBuffer.mFlagMemoryState = CtrlRemote_TouchBitByArg(flag);
                        }
                    } else {
                        sWindowFlagBuffer.mFlagMemoryState = CtrlRemote_TouchBitByArg(flag);
                    }
                    if (type == QUEST_GOAL_TALK || type == QUEST_GOAL_TALK_ENEMY) {
                        if (sWindowFlagBuffer.updateItemAvail(QUEST_GOAL_ITEM, 0, 3, value) != 0) {
                            CtrlRemote_SetSharedBit(flag, sWindowFlagBuffer.mFlagMemoryState);
                            changed = true;
                        } else {
                            sWindowFlagBuffer.mFlagMemoryState = CtrlRemote_TouchBitByArg(flag);
                        }
                    }
                    if (sWindowFlagBuffer.mFlagMemoryState == 0xFE || sWindowFlagBuffer.mFlagMemoryState == 0xFF) {
                        finished[finishedCount++] = quest;
                    }
                    break;
                }
            }
        }
        for (int i = 0; i < finishedCount; i++) {
            UIWin_BuildFlagBufRec(QUEST_GOAL_QUEST, finished[i], 0);
        }
        if (!changed) break;
        type = 0;
        value = 0;
    }
}

// Whether a quest is finished.
int UIWin_QueryPageFlag(s32 page) {
    int id = getQuestFlag(page);
    if (id == -1) {
        return 0;
    }
    u32 res = CtrlRemote_TouchBitByArg((u32)id);
    return ((res - 0xFE) <= 1);
}

// Load a quest by its id, or null.
CFlagBuffer* UIWin_BuildFlagBuf(u32 target) {
    // Declared up-front: retail forms both table addresses and zeroes the
    // index/cursors before the first block copy.
    CFlagOffsets tmp;
    CFlagOffsets work;
    BdatHeader* entry;
    BdatHeader** table;
    const int* off;
    int i;

    sWindowFlagBuffer.clear();
    Bdat_GetTable_AA34();

    table = gQuestBdatTables;
    off = tmp.v;
    i = 0;
    work = sQuestFirstIds;

    for (; i < 28; ++table, ++off) {
        entry = *table;
        int count = (int)Bdat_GetMaxRow_B1EC(entry);
        for (int j = 0; j < count; ++j) {
            tmp = work;
            int v = j + *off;
            if (v == (int)target) {
                sWindowFlagBuffer.load(entry, v);
                return &sWindowFlagBuffer;
            }
        }
        ++i;
    }
    return NULL;
}

// The arg1-th id of a range packed as first id (high half) and count (low half), or -1.
int UIWin_PackHiLo(unsigned int arg0, int arg1) {
    unsigned int low = arg0 & 0xffff;
    unsigned int high = arg0 >> 16;
    if (arg1 >= (int)low) return -1;
    return (int)(high + arg1);
}
