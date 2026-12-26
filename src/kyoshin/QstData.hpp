#pragma once

#include <types.h>

// The list of quests, shared by CMenuQstCnt and CQstLogList.
class QstInfo {
public:
    QstInfo() {
        mId = 0;
        mKind = 0;
        mMapId = 0;
        mQuestState = 0;
        mIsRed = 0;
        mGenre = 0;
        mMapOrder = 0;
    }
    QstInfo(u16 id, u8 kind, u8 mapId, u8 questState, u8 isRed, u8 genre, u8 mapOrder) {
        mId = id;
        mKind = kind;
        mMapId = mapId;
        mQuestState = questState;
        mIsRed = isRed;
        mGenre = genre;
        mMapOrder = mapOrder;
    }
    QstInfo(QstInfo& rhs) {
        mId = rhs.mId;
        mKind = rhs.mKind;
        mMapId = rhs.mMapId;
        mQuestState = rhs.mQuestState;
        mIsRed = rhs.mIsRed;
        mGenre = rhs.mGenre;
        mMapOrder = rhs.mMapOrder;
    }
    QstInfo(const QstInfo& rhs) {
        mId = rhs.mId;
        mKind = rhs.mKind;
        mMapId = rhs.mMapId;
        mQuestState = rhs.mQuestState;
        mIsRed = rhs.mIsRed;
        mGenre = rhs.mGenre;
        mMapOrder = rhs.mMapOrder;
    }
    ~QstInfo() {}

    u16 mId;        // 0x0 quest id
    u8  mKind;      // 0x2 a QstData::SortKind, 1 to 3
    u8  mMapId;     // 0x3 1..0x1A
    u8  mQuestState; // 0x4 QUEST_STATE_
    u8  mIsRed;     // 0x5 shown in red and before the others: an open quest with QUEST_GENRE_STORY. name-guess
    u8  mGenre;     // 0x6 a QuestGenre, "qst_genre"
    u8  mMapOrder;  // 0x7 place of the map in the map list
};

class QstData {
public:
    // What the quests are sorted by; 1 to 3 are also the kinds of a quest (QstInfo::mKind). name-guess
    enum SortKind {
        SORT_ALL = 0,      // red ones first, then by map
        SORT_NEW = 1,      // accepted, nothing done yet
        SORT_RUNNING = 2,
        SORT_FINISHED = 3,
        SORT_MAP = 4       // those of the map `filter`
    };

    QstData();
    ~QstData();

    void Refresh();
    void Sort(u32 kind, u32 filter);
    u16 GetCount();
    QstInfo* GetInfo(u16 idx);
    u16 FindIndex(u16 id);

    QstInfo mList[0x400];   // 0x0000
    u16 mCount;             // 0x2000
    s16 mFilterCount;       // 0x2002 quests that fit the sorting, -1 all
    u8  mSortKind;          // 0x2004 a SortKind
    u8  mSortFilter;        // 0x2005 map id for SORT_MAP
};
