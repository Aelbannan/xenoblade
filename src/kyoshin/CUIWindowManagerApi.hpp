#pragma once

#include <types.h>
#include <string.h>

// Thin owner-API header for kyoshin/CUIWindowManager (definition lives in
// CUIWindowManager.cpp, canonical declaration in CUIWindowManager.hpp). TUs
// whose include closure cannot take the full owner header include this
// instead; the declaration here is identical to the owner copy.

class IUIWindow;

// Item-multi window factory (CUIWindowManager.cpp); the 9th argument is a byte flag.
IUIWindow* UIWin_CreateItemMulti(u32, u32, u32, u32, u32, u32, u32, u32, u8);

// Item-availability query row (0x2A bytes), indexed by arg1 in CFlagBuffer::queryItemAvail.
struct CItemQueryRow {
    CItemQueryRow() { memset(this, 0, sizeof(CItemQueryRow)); }

    u8  mPopulated;           //+0x00 - nonzero: row is populated
    u8  mFlagTableEnabled;    //+0x01 - nonzero enables the flag-table lookup
    u16 mEntryTypes[4];       //+0x02 - per-arg2 entry type
    u16 mEntryValues[4];      //+0x0A - per-arg2 value
    u8  mEntryLimits[24];     //+0x12 - per-entry required count/limit (first 4 used)
}; //size 0x2A

// 0xC8-byte flag buffer (retail BSS at sWindowFlagBuffer): a build/active flag,
// per-table byte flags, and the quest/mission slot ids consumed by the
// flag-buffer helpers in CUIWindowManager.cpp.
struct CFlagBuffer {
    CFlagBuffer() : mActiveFlag(0), field_0x0C(0), field_0x4C(0) { clear(); }
    void clear() {
        memset(this, 0, sizeof(CFlagBuffer));
        mActiveFlag |= 1;
    }

    void commit();
    void reset();
    void resetThunk();
    int canShow();
    int updateItemAvail(u32 arg1, u32 arg2, u32 arg3, u32 arg4);
    int queryItemAvail(u32 arg1, u32 arg2);

    u8  mActiveFlag;              //0x00 - bit0: active/build flag
    u8  field_0x01[3];           //0x01-0x03
    u32 mFlagMemoryState;       //0x04 - accepted flag-memory result / item id
    u8  mQuestLogMode;              //0x08 - quest-log factory selector (0/3: Log0, !=2: Log1)
    u8  mWindowOpenGuard;              //0x09 - window-open guard
    u8  field_0x0A[2];           //0x0A-0x0B
    u8  field_0x0C;              //0x0C
    u8  field_0x0D[0x4C - 0x0D]; //0x0D-0x4B
    u32 field_0x4C;              //0x4C
    u16 mCategoryId;              //0x50 - category id matched against arg2/arg4
    u16 mQuestId;              //0x52 - quest id
    u16 field_0x54;              //0x54
    u16 field_0x56;              //0x56
    u16 mSlot1Threshold;            //0x58 - slot 1 minimum flag-0x20 value
    u16 mSlot2FlagId;              //0x5A - slot 2 id
    u16 mSlot3FlagId;              //0x5C - slot 3 id
    u16 mSlot3MinFlagValue;              //0x5E - slot 3 gate value
    u16 mSlot4BdatRow;              //0x60 - slot 4 bdat row index
    u16 mSlot5BdatRow;              //0x62 - slot 5 bdat row index
    u16 mSlot6FlagId;              //0x64 - slot 6 id
    u8  mSlot6ExpectedFlag;              //0x66 - slot 6 expected flag-memory byte
    u8  field_0x67[0x68 - 0x67]; //0x67
    u16 mExtraFlagId1;              //0x68 - extra flag id released by CFlagBuffer::reset
    u16 mExtraFlagId2;              //0x6A - extra flag id released by CFlagBuffer::reset
    u8  field_0x6C[0x6E - 0x6C]; //0x6C-0x6D
    CItemQueryRow mItemRows[2]; //0x6E,0x98 - per-item rows
    u8  field_0xC2[2];           //0xC2-0xC3
    u8* mItemByteTable;              //0xC4 - per-item byte table
};

// Flag-buffer builder (retail UIWin_BuildFlagBuf).
extern "C" CFlagBuffer* UIWin_BuildFlagBuf(u32 target);
// Clears every byte flag of a built flag buffer (retail UIWin_FlagBufClear).
extern "C" void UIWin_FlagBufClear(CFlagBuffer* flagBuf);

// C++-linkage helpers owned by CUIWindowManager.cpp (canonical copies in
// CUIWindowManager.hpp).
int UIWin_CreateExtraWin();
int UIWin_CreateCol6Check();
