#pragma once

#include <types.h>
#include "monolib/util/FixStr.hpp"
#include "monolib/util/reslist.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

class CFileHandle; // full definition in monolib/device/CFileHandle.hpp



struct ResInfoEntry;

// Entry lookups (IResInfo.cpp, C linkage: retail names are unmangled).
extern "C" u8* CfRes_findEntryById(ResInfoEntry* entry, u32 id);
extern "C" u8* CfRes_findKypEntryA(ResInfoEntry* entry);

namespace cf {

// Per-category resource policy object referenced by ResInfoEntry::field_0x2C.
// The objects are stateless (vptr only) and live embedded in the resource
// table (ResInfoTable). Retail evidence for the shape:
// - vtables 0x80526944..0x80526DD0 (IResInfo.o .data) are compiler-emitted in
//   reverse declaration order of the classes below, base lists after each;
// - the inline virtuals (getFlags overrides, the base stubs) are weak copies:
//   the ones a CfRes.cpp function calls virtually sit right after that caller
//   (vcall04 -> lookupNameSlot0, vcall34 -> onRelease, ...), the rest close
//   IResInfo.o in vtable-walk order;
// - every class's key function (first non-inline virtual) is defined in
//   IResInfo.cpp, except EneNpcEvent, whose only override is inline (weak
//   vtable, emitted by the table constructor).
// With -RTTI on the first virtual lands at vtable +0x8.
class IResInfo {
public:
    // Non-virtual heap accessors shared by the map categories (called as
    // entry->field_0x2C->getLazyFieldNN(entry); the entry is unused).
    void* getLazyField20(ResInfoEntry* entry);
    void* getLazyField10(ResInfoEntry* entry);
    // Non-virtual: cancel the entry's pending device-file read and clear its
    // load state (called as entry->field_0x2C->cancelPendingRead(entry)).
    void cancelPendingRead(ResInfoEntry* entry);

    virtual void* getResourceBase(ResInfoEntry* entry, int arg) = 0;    // +0x08
    virtual u32 getFlags() = 0;                                          // +0x0C kind mask
    virtual bool isResFlag1(ResInfoEntry* entry) { return false; }      // +0x10
    virtual void resNoop(ResInfoEntry* entry) {}                         // +0x14
    virtual u8* lookupNameSlot0(ResInfoEntry* entry) { return 0; }    // +0x18 model data
    virtual u8* lookupNameSlot1(ResInfoEntry* entry) { return 0; }    // +0x1C motion data
    virtual u32 lookupNameSlot1b(ResInfoEntry* entry) { return 0; }     // +0x20
    virtual u8* lookupNameSlot4(ResInfoEntry* entry) { return 0; }    // +0x24
    virtual int lookupNameSlot2cached(ResInfoEntry* entry) { return 0; } // +0x28
    virtual u32 lookupNameSlot2(ResInfoEntry* entry) { return 0; }      // +0x2C
    virtual u8* lookupNameSlot3(ResInfoEntry* entry) { return 0; }    // +0x30 collision data
    virtual void onRelease(ResInfoEntry* entry) {}                       // +0x34
    virtual void onLoaded(ResInfoEntry* entry) {}                        // +0x38
    virtual int isReading(ResInfoEntry* entry);                          // +0x3C
    virtual int isInUse(ResInfoEntry* entry);                            // +0x40
    virtual int cmpField4Eq(ResInfoEntry* entry, u32 val);               // +0x44
    virtual int isAvailable(ResInfoEntry* entry) { return 1; }      // +0x48
    virtual bool checkLimit(ResInfoEntry* entry, u32 value, u32 param) { return false; } // +0x4C
};

class IResInfoMap : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 0x200; }
    virtual int isInUse(ResInfoEntry* entry);
    virtual int isAvailable(ResInfoEntry* entry);
};

class IResInfoPreloadMap : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 0x200; }
    virtual void onRelease(ResInfoEntry* entry);
    virtual void onLoaded(ResInfoEntry* entry);
};

class IResInfoID : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 0x200; }
};

class IResInfoLOD : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 0x200; }
};

class IResInfoEffect : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 0x20; }
    virtual void onRelease(ResInfoEntry* entry);
    virtual void onLoaded(ResInfoEntry* entry);
    virtual u32 lookupNameSlot2(ResInfoEntry* entry);
};

class IResInfoSe : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 0x200; }
    virtual void onRelease(ResInfoEntry* entry);
    virtual void onLoaded(ResInfoEntry* entry);
};

class IResInfoTBox : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 0x200; }
};

class IResInfoObj : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 0x200; }
    virtual void onRelease(ResInfoEntry* entry);
    virtual void onLoaded(ResInfoEntry* entry);
};

class IResInfoMapBdat : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 0x200; }
    virtual void onRelease(ResInfoEntry* entry);
    virtual void onLoaded(ResInfoEntry* entry);
};

class IResInfoPc : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 2; }
    virtual u32 lookupNameSlot1b(ResInfoEntry* entry);
    virtual int lookupNameSlot2cached(ResInfoEntry* entry);
    virtual u32 lookupNameSlot2(ResInfoEntry* entry);
    virtual void onRelease(ResInfoEntry* entry);
    virtual void onLoaded(ResInfoEntry* entry);
    virtual bool checkLimit(ResInfoEntry* entry, u32 value, u32 param);
};

class IResInfoEneNpc : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 4; }
    virtual u8* lookupNameSlot0(ResInfoEntry* entry);
    virtual u8* lookupNameSlot1(ResInfoEntry* entry);
    virtual u32 lookupNameSlot1b(ResInfoEntry* entry);
    virtual u8* lookupNameSlot4(ResInfoEntry* entry);
    virtual int lookupNameSlot2cached(ResInfoEntry* entry);
    virtual u32 lookupNameSlot2(ResInfoEntry* entry);
    virtual u8* lookupNameSlot3(ResInfoEntry* entry);
    virtual void onRelease(ResInfoEntry* entry);
    virtual void onLoaded(ResInfoEntry* entry);
    virtual void abortRead(ResInfoEntry* entry);                         // +0x50
};

class IResInfoEneNpcEvent : public IResInfoEneNpc {
public:
    virtual u32 getFlags() { return 0x10004; }
};


} // namespace cf

// 0x3C-byte resource record operated on by the IResInfo accessors.
// Only the fields the accessors touch are declared.
struct ResInfoEntry {
    u32 field_0x00;             // 0x00 - flags
    u32 field_0x04;             // 0x04
    u32* data;                  // 0x08 - data pointer (passed to CfRes_lookupNameTable)
    u32 field_0x0C;             // 0x0C - 0x0F
    u32 field_0x10;             // 0x10
    void* field_0x14;           // 0x14 - cached resource base (IResInfoSe::onLoaded)
    u32 field_0x18;             // 0x18 - data word (returned by lookup accessors)
    u32 field_0x1C;             // 0x1C
    u32 field_0x20;             // 0x20
    u32 field_0x24;             // 0x24
    CFileHandle* field_0x28;    // 0x28 - device file handle (CDeviceFile::cancel)
    cf::IResInfo* field_0x2C;   // 0x2C - per-category policy object
    u16 field_0x30;             // 0x30 - logical id (lhz)
    u8 field_0x32;              // 0x32 - subtype
    u8 field_0x33;              // 0x33 - type
    s16 field_0x34;             // 0x34 - index
    s16 field_0x36;             // 0x36 - fade counter (lha/sth)
    s16 field_0x38;             // 0x38 - dirty counter (lha)
    s16 field_0x3A;             // 0x3A - availability counter (lha)

    // Entry-state helpers and out-of-line thunks over the field_0x2C policy
    // object (CfRes.cpp; onRelease/onLoaded return on a null policy).
    void initFields4(int id, int fileHandle, int data, int size);
    void setBits1_2();
    void onRelease();
    void resetState2();
    void onLoaded();
    int isInUse();
    void* getResourceBase(int arg);
    u8* lookupNameSlot0();
    u8* lookupNameSlot1();
    int lookupNameSlot2cached();
    u8* lookupNameSlot4();
    void cancelPendingRead();
    unsigned long isField4Zero();
    void clear();
    void orFlags(u32 bits);
    int getLookupFlags();
    int checkMask(u32 mask);
    int cmpField4Eq(u32 val);
    u32 getField18();
    void setBits11();
};

// Doubly-linked list node used by the reslist-style container at 0x1EB0
// (next at +0, prev at +4, 4-byte item at +8 -> node stride 0xC).
struct ResInfoListNode {
    ResInfoListNode* next;
    ResInfoListNode* prev;
    u32 item;
};

// Embedded reslist-style container (mirrors _reslist_base<T> layout; the
// vtable slot at +0x1EB0 is not touched by this unit).
struct ResInfoStorage {
    union { u8 _00[0x1EB0]; struct { u8 _hdr[4]; ResInfoEntry entries[0x82]; }; };
    void* vtable;               // 0x1EB0 - reslist vtable (unused here)
    ResInfoListNode* mStartNodePtr; // 0x1EB4 - &mStartNode
    ResInfoListNode mStartNode;     // 0x1EB8 - sentinel node
    ResInfoListNode* mList;         // 0x1EC4 - slot array (freed on destroy)
    int mCapacity;                  // 0x1EC8
    u8 mOwnsList;                   // 0x1ECC - 0 => slot array is owned
};

// 0x3C-byte record initialized by CfRes_initWork (the tables at 0x2D0,
// 0x14DC and 0x16BC share this shape).
struct ResInitEntry {
    u8 _00[0x30];
    ResInfoListNode* field_0x30; // reslist sentinel node or scratch lookup slot
    s16 field_0x34;              // logical index
    u8 field_0x36;               // column (n % 11 for the 0x2D0 grid)
    u8 field_0x37;               // row (n / 11 for the 0x2D0 grid)
    u8 _38[4];
};

// Object layout driven by CfRes_initWork.
struct ResInfoWork {
    u32 flags;                    // 0x00
    u8 _04[0x74];
    ResInitEntry preTable[10];    // 0x78 - sound categories 2..11
    ResInitEntry entries[0x4D];   // 0x2D0 - logical indices 0xC..0x58
    ResInitEntry gridLow[8];      // 0x14DC - ids 0x59..0x60
    ResInitEntry gridHigh[0x20];  // 0x16BC - ids 0x61..0x80
    u8 _1E3C[0x40];
    u32 slots[14];                // 0x1E7C - scratch lookup slots
    ResInfoListNode* mStartNodePtr; // 0x1EB4
    ResInfoListNode mStartNode;     // 0x1EB8
    u8 _1EC4[0xC];
    float counter;                // 0x1ED0
};

// Constructor view of the IResInfo container - see ResInfoTable below.
struct ResInfoTable;

// reslist<unsigned short> / _reslist_base<unsigned short> layout mirror
// (monolib util/reslist.hpp). The retail dtor symbols use the old flat
// template mangling, so the deleting destructors are plain global functions
// over this layout (twin of ResListIUIBattle in CUIBattleManager.hpp).
struct ResListUSNode {
    ResListUSNode* next;    // 0x0
    ResListUSNode* prev;    // 0x4
    u16 item;               // 0x8
};

struct ResListUS {
    void* vtable;               // 0x0 - lbl_eu_80526938
    ResListUSNode* mHead;       // 0x4 - &mStartNode
    ResListUSNode mStartNode;   // 0x8 - sentinel node
    ResListUSNode* mList;       // 0x14 - slot array (freed on destroy)
    int mCapacity;              // 0x18
    u8 mOwnsList;               // 0x1C - 0 => slot array is owned
};

// The IResInfo resource table (constructor at 0x80067974): flag word, 130
// 0x3C-stride records from +0x04, the 13 embedded per-category policy
// objects (Pc is used by two categories), then the reslist<u16> ring.
// Flag word + the 130 records; its constructor clears them before the
// policy objects and the reslist of ResInfoTable are constructed (retail
// store order in __ct__12ResInfoTableFv).
struct ResInfoEntryTable {
    u32 flags;                    // 0x00
    ResInfoEntry entries[0x82];   // 0x04 - 0x1E7C

    ResInfoEntryTable();
    void orFlags(u32 bits);
};

struct ResInfoTable : ResInfoEntryTable {
    cf::IResInfoMap mInfoMap;                 // 0x1E7C
    cf::IResInfoPreloadMap mInfoPreloadMap;   // 0x1E80
    cf::IResInfoID mInfoID;                   // 0x1E84
    cf::IResInfoLOD mInfoLOD;                 // 0x1E88
    cf::IResInfoObj mInfoObj;                 // 0x1E8C
    cf::IResInfoMapBdat mInfoMapBdat;         // 0x1E90
    cf::IResInfoPc mInfoPc;                   // 0x1E94
    cf::IResInfoPc mInfoPc2;                  // 0x1E98
    cf::IResInfoEneNpc mInfoEneNpc;           // 0x1E9C
    cf::IResInfoEneNpcEvent mInfoEneNpcEvent; // 0x1EA0
    cf::IResInfoEffect mInfoEffect;           // 0x1EA4
    cf::IResInfoSe mInfoSe;                   // 0x1EA8
    cf::IResInfoTBox mInfoTBox;               // 0x1EAC
    reslist<unsigned short> mResList;         // 0x1EB0 - node pool of 130 (allocated by the ctor)
    float mUnloadTimer;                       // 0x1ED0 - grid unload countdown (updateGrids)

    ResInfoTable();
    ~ResInfoTable();

    // Resource-grid searches and per-frame walks (IResInfo.cpp). The grids
    // are entries[0x59..0x60] (low, map/event slots) and entries[0x61..0x80]
    // (high); entries[0xC..0x58] are the mid (sound/param) slots.
    ResInfoEntry* findEntryInRange(u32 id, u32* outIdx, u32* outVal, int start, int end);
    ResInfoEntry* findLowEntryOrMark(u32 id, u32* outIdx, u32* outVal);
    ResInfoEntry* findMidEntry(u32 id, u32* outIdx);
    ResInfoEntry* findHighEntryById(u32 id, u32* outIdx, u32* outVal);
    bool updateGrids(bool param);
    ResInfoEntry* findIdInRange(u32 id, int start, int end);
    ResInfoEntry* findHighEntry(u32 id, u32* outIdx, u32* outVal);
    void initHighGrid();
    void updateHighGrid(bool param);
    void updateHighGridFiltered(bool param);
    void updateHighGridFlagged();
    void reloadLoadedEntries();
    void updateLowGrid(bool param);
    void updateFlaggedGrid();
    void tickIfFlagged();
    void initWork();
    void destroyResList();
    void resetAllEntries();
    ResInfoEntry* findResEntry(u32 id, u32* outIndex, u32* outValue);
    ResInfoEntry* getEntryPtr(int a, int b);
    int hashIndex11(int a);
    ResInfoEntry* getEntryPtrGrid(int a, int b);

    // Single category slots (CfRes.cpp).
    ResInfoEntry* getEntry2();
    ResInfoEntry* getEntry3();
    ResInfoEntry* getEntry4();
    ResInfoEntry* getEntry5();
    ResInfoEntry* getEntry6();
    ResInfoEntry* getEntry7();
    ResInfoEntry* getEntry8();
    ResInfoEntry* getEntry9();
    ResInfoEntry* getEntry10();
    ResInfoEntry* getEntry11();

    inline int findIdIndex(u32 id, int start, int end) const {
        for (int i = start; i < end; i++) {
            if (id == entries[i].field_0x04) {
                return i;
            }
        }
        return -1;
    }
};

// Global cf flag words owned by CfGameManagerData / CUICfManager.
extern u32 gmQueuedEventCount;

// Per-entry helpers (IResInfo.cpp).
bool CfRes_updateEntry(ResInfoEntry* entry, bool paramLoad, bool paramFade, bool paramCancel);
void CfRes_releaseCachedBase(ResInfoEntry* entry, bool cleanup);
void CfRes_attachEntryData(ResInfoEntry* entry, u32* data, u32 size);

// Flag-word helpers (IResInfo.cpp): the global pause-flag test and the
// ResInfoTable flag-word test/clear.
bool testResInfoFlag(u32 flags);
bool testWordFlag(const u32* p, u32 mask);
void clearWordFlag(u32* words, u32 mask);

// Packed-token formatter (kyoshin/code_800AA008.cpp) and sound-manager
// slot helpers (kyoshin/cf/CfSoundMan.cpp) - retail C symbol names.
extern "C" int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);
extern "C" int CfSoundMan_CloseRecord(int);
