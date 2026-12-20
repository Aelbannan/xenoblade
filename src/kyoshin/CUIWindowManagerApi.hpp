#pragma once

#include <types.h>
#include <string.h>

// Thin owner-API header for kyoshin/CUIWindowManager (definition lives in
// CUIWindowManager.cpp, canonical declaration in CUIWindowManager.hpp). TUs
// whose include closure cannot take the full owner header include this
// instead; the declaration here is identical to the owner copy.

class IUIWindow;
class CUIWindowManager;
struct CItemFour;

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


// C++-linkage helpers owned by CUIWindowManager.cpp (canonical copies in
// CUIWindowManager.hpp).
class CScn;
IUIWindow* UIWin_CreateSysWin0(const char* str, CScn* scene, u32 force);
IUIWindow* UIWin_CreateSysWin1(const char* str1, const char* str2, CScn* scene, u32 force);
IUIWindow* UIWin_Create25070Win(const char* str1, const char* str2, const char* str3);
IUIWindow* UIWin_CreateExtraWin();
IUIWindow* UIWin_CreateAA2A0Win(u32 chainType);
IUIWindow* UIWin_CreateCol6Check();
IUIWindow* UIWin_CreateCol6Invite(u32 mode, u32 a, u32 b);
IUIWindow* UIWin_Create602F4Win();
IUIWindow* UIWin_Create5DCD0Win();
IUIWindow* UIWin_CreateQuestWin(u32 id, u32 flag, u32 force);
IUIWindow* UIWin_CreateMenuUpdate(int mode, u32 id, s32 arg2, s32 arg3);
IUIWindow* UIWin_CreateTalkWin(u32 id, const char* msgSrc, u32 a3);
void UIWin_ShowTalkWindow(u32 id);
void UIWin_SweepQueue(int mode);
IUIWindow* UIWin_CreateEveTalkWin(u32 text, const char* msgSrc);
IUIWindow* UIWin_CreateShopWin(u32 id);
IUIWindow* UIWin_CreateBEDE0Win(u32 id);
IUIWindow* UIWin_CreateB4790Win(CItemFour* box, u32 force);
IUIWindow* UIWin_CreateKizunaTalk(u32 charId);
IUIWindow* UIWin_Create6F8B0Win(u32 id);
int UIWin_HasPendingUpdate(int);
u32 UIWin_GetTimer();
void UIWin_ClearTimer();
void UIWin_ControlWindowLists(bool arg1, bool arg2);
void UIWin_FlagBufClear(CFlagBuffer* flagBuf);
CFlagBuffer* UIWin_BuildFlagBufBySlot(u32 target);
CFlagBuffer* UIWin_BuildFlagBufCanShow(int target);
void UIWin_BuildFlagBufRec(u32 a, u32 b, u32 c);
int UIWin_QueryPageFlag(s32 page);
CFlagBuffer* UIWin_BuildFlagBuf(u32 target);
int UIWin_PackHiLo(unsigned int arg0, int arg1);
CUIWindowManager* UIWin_GetInstance();
