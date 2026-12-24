#pragma once

#include <types.h>
#include "monolib/util/FixStr.hpp"
#include "monolib/util/reslist.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

class CFileHandle; // full definition in monolib/device/CFileHandle.hpp



struct ResInfoEntry;

// "KYP" archive: a header followed by one record per packed file.
struct CfResNameEntry {
    u32 field_00;   // 0x00 - offset of the file from the start of the archive
    u32 field_04;   // 0x04 - size of the file
    char name[8];   // 0x08 - resource name, e.g. "pc010203"; its prefix gives the kind
};

struct CfResNameTable {
    char mKey[8];                  // 0x00 - "KYP"
    u32 field_08;                  // 0x08 - number of entries
    u8 _0C[4];                     // 0x0C
    CfResNameEntry entries[1];     // 0x10 - field_08 of them
};

// Look an archive entry up by the kind its name prefix stands for
// (0 model, 1 motion, 2 effect, 3 collision, 4 sound); *out is its size.
u8* CfRes_lookupNameTable(void* archive, int type, u32* out);

// Entry lookups (IResInfo.cpp).
u8* CfRes_findEntryById(ResInfoEntry* entry, u32 id);
u8* CfRes_findKypEntryA(ResInfoEntry* entry);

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
    u32* field_0x0C;            // 0x0C - 0x0F: data pointer saved at fade start (freed when the fade ends)
    void* field_0x10;           // 0x10 - cached effect resource base (registered with gEffectSystem)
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

    ResInfoEntry();

    // Entry-state helpers and out-of-line thunks over the field_0x2C policy
    // object (CfRes.cpp; onRelease/onLoaded return on a null policy).
    // Resource base through the policy object. IResInfo.cpp's grid walks need
    // the inlined call: updateGrids keeps the result in the register an inline
    // function's return value gets.
    void* getResource() { return field_0x2C->getResourceBase(this, 0); }
    void initFields4(u32 id, CFileHandle* fileHandle, void* data, u32 size) {
        field_0x04 = id;
        field_0x28 = fileHandle;
        this->data = static_cast<u32*>(data);
        field_0x18 = size;
    }
    void setBits1_2() {
        int val = field_0x00;
        field_0x00 = (val & ~2) | 1;
    }
    void onRelease() {
        cf::IResInfo* lookup = field_0x2C;
        if (lookup == 0) return;
        lookup->onRelease(this);
    }
    void resetState2() {
        field_0x00 = (field_0x00 & ~0x51) | 2;
        field_0x28 = 0;
    }
    void onLoaded() {
        cf::IResInfo* lookup = field_0x2C;
        if (lookup == 0) return;
        lookup->onLoaded(this);
    }
    int isInUse();
    void* getResourceBase(int arg);
    u8* lookupNameSlot0() {
        cf::IResInfo* lookup = field_0x2C;
        return lookup->lookupNameSlot0(this);
    }
    u8* lookupNameSlot1() {
        cf::IResInfo* lookup = field_0x2C;
        return lookup->lookupNameSlot1(this);
    }
    int lookupNameSlot2cached() {
        cf::IResInfo* lookup = field_0x2C;
        return lookup->lookupNameSlot2cached(this);
    }
    u8* lookupNameSlot4() {
        cf::IResInfo* lookup = field_0x2C;
        return lookup->lookupNameSlot4(this);
    }
    void cancelPendingRead() {
        return field_0x2C->cancelPendingRead(this);
    }
    unsigned long isField4Zero() {
        unsigned long v = field_0x04;
        return v == 0 ? 1 : 0;
    }
    void clear() {
        field_0x04 = 0;
        this->data = 0;
        field_0x28 = 0;
        field_0x00 = 0;
        field_0x24 = 0;
        field_0x20 = 0;
    }
    void orFlags(u32 bits) {
        field_0x00 |= bits;
    }
    u32 getLookupFlags() { return field_0x2C->getFlags(); }
    int checkMask(u32 mask) {
        u32 val = field_0x00;
        return (val & mask) != 0 ? 1 : 0;
    }
    int cmpField4Eq(u32 val) {
        cf::IResInfo* lookup = field_0x2C;
        return lookup->cmpField4Eq(this, val);
    }
    u32 getField18() { return field_0x18; }
    void setBits11() {
        u32 val = field_0x00;
        field_0x00 = (val & ~0x42) | 0x11;
    }
    // Per-record state-machine tick (IResInfo.cpp).
    bool update(bool paramLoad, bool paramFade, bool paramCancel);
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
// Flag word + the 130 records: a base of its own, because retail clears both
// before the policy objects and the reslist of ResInfoTable are constructed.
struct ResInfoEntryTable {
    u32 flags;                    // 0x00
    ResInfoEntry entries[0x82];   // 0x04 - 0x1E7C

    ResInfoEntryTable();
    void orFlags(u32 bits) {
        flags |= bits;
    }
    int checkMask(u32 mask) const { return (flags & mask) != 0; } // name-guess
    void clearMask(u32 mask) { flags &= ~mask; }                  // name-guess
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
    ResInfoEntry* getEneNpcEntry(int a, int b);
    int hashIndex11(int a);
    ResInfoEntry* getPcEntry(int a, int b);

    // Single category slots (CfRes.cpp).
    ResInfoEntry* getMapEntry();
    ResInfoEntry* getPreloadMapEntry();
    ResInfoEntry* getMapIdEntry();
    ResInfoEntry* getMapLodEntry();
    ResInfoEntry* getMapObjEntry();
    ResInfoEntry* getMapSeEntry();
    ResInfoEntry* getMapBdatEntry();
    ResInfoEntry* getEffectEntry();
    ResInfoEntry* getCommonSeEntry();
    ResInfoEntry* getTboxEntry();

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
void CfRes_releaseCachedBase(ResInfoEntry* entry, bool cleanup);
void CfRes_attachEntryData(ResInfoEntry* entry, u32* data, u32 size);

// The global pause-flag test (IResInfo.cpp).
bool testResInfoFlag(u32 flags);

// Packed-token formatter (kyoshin/code_800AA008.cpp) and sound-manager
// slot helpers (kyoshin/cf/CfSoundMan.cpp) - retail C symbol names.
extern "C" int Tok_FormatStr(ml::FixStr<64>& buf, u32 packed, int prefixFlag, int suffixFlag);
void CfSoundMan_CloseRecord(u32 idx);
