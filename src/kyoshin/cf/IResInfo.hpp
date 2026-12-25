#pragma once

#include "kyoshin/code_800AA008.hpp"
#include <types.h>
#include "monolib/util/FixStr.hpp"
#include "monolib/util/reslist.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

class CFileHandle; // full definition in monolib/device/CFileHandle.hpp



struct ResInfoEntry;

// "KYP" archive: a header followed by one record per packed file.
struct CfResArchiveFile {
    u32 mOffset;   // 0x00 - offset of the file from the start of the archive
    u32 mSize;   // 0x04 - size of the file
    char name[8];   // 0x08 - resource name, e.g. "pc010203"; its prefix gives the kind
};

struct CfResArchive {
    char mKey[8];                  // 0x00 - "KYP"
    u32 mCount;                  // 0x08 - number of entries
    u8 _0C[4];                     // 0x0C
    CfResArchiveFile entries[1];     // 0x10 - mCount of them
};

// Look an archive entry up by the kind its name prefix stands for
// (0 model, 1 motion, 2 effect, 3 collision, 4 sound); *out is its size.
u8* CfRes_findArchiveFile(void* archive, int type, u32* out);

// Entry lookups (IResInfo.cpp).
u8* CfRes_findEntryById(ResInfoEntry* entry, u32 id);
u8* CfRes_findArchiveEffect(ResInfoEntry* entry);

namespace cf {

// Per-category resource policy object of the entries (ResInfoEntry::mInfo).
// The objects are stateless (vptr only) and live embedded in the resource
// table (ResInfoTable). Retail evidence for the shape:
// - vtables 0x80526944..0x80526DD0 (IResInfo.o .data) are compiler-emitted in
//   reverse declaration order of the classes below, base lists after each;
// - the inline virtuals (getFlags overrides, the base stubs) are weak copies:
//   the ones a CfRes.cpp function calls virtually sit right after that caller
//   (vcall04 -> getModelData, vcall34 -> onRelease, ...), the rest close
//   IResInfo.o in vtable-walk order;
// - every class's key function (first non-inline virtual) is defined in
//   IResInfo.cpp, except EneNpcEvent, whose only override is inline (weak
//   vtable, emitted by the table constructor).
// With -RTTI on the first virtual lands at vtable +0x8.
class IResInfo {
public:
    // The buffers shared by the map categories.
    void* getIdBuffer(ResInfoEntry* entry);
    void* getMapBuffer(ResInfoEntry* entry);
    // Cancels the running read of the entry.
    void cancelPendingRead(ResInfoEntry* entry);

    virtual void* getResourceBase(ResInfoEntry* entry, int arg) = 0;    // +0x08
    virtual u32 getFlags() = 0;                                          // +0x0C kind mask
    virtual bool isResFlag1(ResInfoEntry* entry) { return false; }      // +0x10
    virtual void resNoop(ResInfoEntry* entry) {}                         // +0x14
    virtual u8* getModelData(ResInfoEntry* entry) { return 0; }    // +0x18 model data
    virtual u8* getMotionData(ResInfoEntry* entry) { return 0; }    // +0x1C motion data
    virtual u32 getMotionSize(ResInfoEntry* entry) { return 0; }     // +0x20
    virtual u8* getSoundData(ResInfoEntry* entry) { return 0; }    // +0x24
    virtual int getEffectData(ResInfoEntry* entry) { return 0; } // +0x28
    virtual u32 getEffectSize(ResInfoEntry* entry) { return 0; }      // +0x2C
    virtual u8* getCollisionData(ResInfoEntry* entry) { return 0; }    // +0x30 collision data
    virtual void onRelease(ResInfoEntry* entry) {}                       // +0x34
    virtual void onLoaded(ResInfoEntry* entry) {}                        // +0x38
    virtual int isReading(ResInfoEntry* entry);                          // +0x3C
    virtual int isInUse(ResInfoEntry* entry);                            // +0x40
    virtual int isResource(ResInfoEntry* entry, u32 val);               // +0x44
    virtual int isAvailable(ResInfoEntry* entry) { return 1; }      // +0x48
    virtual bool isTooLarge(ResInfoEntry* entry, u32 value, u32 param) { return false; } // +0x4C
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
    virtual u32 getEffectSize(ResInfoEntry* entry);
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
    virtual u32 getMotionSize(ResInfoEntry* entry);
    virtual int getEffectData(ResInfoEntry* entry);
    virtual u32 getEffectSize(ResInfoEntry* entry);
    virtual void onRelease(ResInfoEntry* entry);
    virtual void onLoaded(ResInfoEntry* entry);
    virtual bool isTooLarge(ResInfoEntry* entry, u32 value, u32 param);
};

class IResInfoEneNpc : public IResInfo {
public:
    virtual void* getResourceBase(ResInfoEntry* entry, int arg);
    virtual u32 getFlags() { return 4; }
    virtual u8* getModelData(ResInfoEntry* entry);
    virtual u8* getMotionData(ResInfoEntry* entry);
    virtual u32 getMotionSize(ResInfoEntry* entry);
    virtual u8* getSoundData(ResInfoEntry* entry);
    virtual int getEffectData(ResInfoEntry* entry);
    virtual u32 getEffectSize(ResInfoEntry* entry);
    virtual u8* getCollisionData(ResInfoEntry* entry);
    virtual void onRelease(ResInfoEntry* entry);
    virtual void onLoaded(ResInfoEntry* entry);
    virtual void abortRead(ResInfoEntry* entry);                         // +0x50
};

class IResInfoEneNpcEvent : public IResInfoEneNpc {
public:
    virtual u32 getFlags() { return 0x10004; }
};


} // namespace cf

// One loaded or loading resource file.
struct ResInfoEntry {
    // 0x1 reading, 0x2 loaded, 0x4 not wanted, 0x10 copying, 0x40 cancelled, 0x80 has a buffer of
    // its own, 0x200/0x400 event preload, 0x800 its sound is bound, 0x1000/0x2000 updated by
    // updateHighGridFlagged. (name-guess in part)
    u32 mFlags;             // 0x00
    u32 mResId;             // 0x04 packed file name (0 = free)
    u32* mData;             // 0x08 the file
    u32* mFadingData;       // 0x0C buffer to free when mFadeCount has run out
    void* mEffectData;      // 0x10 effect file registered with gEffectSystem
    void* mSoundData;       // 0x14 sound file given to the sound manager
    u32 mDataSize;          // 0x18
    u32 mBufferSize;        // 0x1C
    u32 field_0x20;         // 0x20
    u32 mEventId;           // 0x24 event it was loaded for (gmPreloadedEvent)
    CFileHandle* mFile;     // 0x28 running read
    cf::IResInfo* mInfo;    // 0x2C category
    u16 mEntryNo;           // 0x30 index in the table
    u8 mSubtype;            // 0x32
    u8 mType;               // 0x33
    s16 mIndex;             // 0x34
    s16 mFadeCount;         // 0x36 updates until mFadingData is freed
    s16 mUseCount;          // 0x38 objects that use it
    s16 mPlacedCount;       // 0x3A placed objects that want it loaded

    ResInfoEntry();

    // Resource base through the policy object. IResInfo.cpp's grid walks need
    // the inlined call: updateGrids keeps the result in the register an inline
    // function's return value gets.
    void* getResource() { return mInfo->getResourceBase(this, 0); }
    void startRead(u32 id, CFileHandle* fileHandle, void* mData, u32 size) {
        mResId = id;
        mFile = fileHandle;
        this->mData = static_cast<u32*>(mData);
        mDataSize = size;
    }
    void setReading() {
        int val = mFlags;
        mFlags = (val & ~2) | 1;
    }
    void onRelease() {
        cf::IResInfo* lookup = mInfo;
        if (lookup == 0) return;
        lookup->onRelease(this);
    }
    void setLoaded() {
        mFlags = (mFlags & ~0x51) | 2;
        mFile = 0;
    }
    void onLoaded() {
        cf::IResInfo* lookup = mInfo;
        if (lookup == 0) return;
        lookup->onLoaded(this);
    }
    int isInUse();
    void* getResourceBase(int arg);
    u8* getModelData() {
        cf::IResInfo* lookup = mInfo;
        return lookup->getModelData(this);
    }
    u8* getMotionData() {
        cf::IResInfo* lookup = mInfo;
        return lookup->getMotionData(this);
    }
    int getEffectData() {
        cf::IResInfo* lookup = mInfo;
        return lookup->getEffectData(this);
    }
    u8* getSoundData() {
        cf::IResInfo* lookup = mInfo;
        return lookup->getSoundData(this);
    }
    void cancelPendingRead() {
        return mInfo->cancelPendingRead(this);
    }
    unsigned long isEmpty() {
        unsigned long v = mResId;
        return v == 0 ? 1 : 0;
    }
    void clear() {
        mResId = 0;
        this->mData = 0;
        mFile = 0;
        mFlags = 0;
        mEventId = 0;
        field_0x20 = 0;
    }
    void orFlags(u32 bits) {
        mFlags |= bits;
    }
    u32 getInfoFlags() { return mInfo->getFlags(); }
    int checkMask(u32 mask) {
        u32 val = mFlags;
        return (val & mask) != 0 ? 1 : 0;
    }
    int isResource(u32 val) {
        cf::IResInfo* lookup = mInfo;
        return lookup->isResource(this, val);
    }
    u32 getSize() { return mDataSize; }
    void setCopying() {
        u32 val = mFlags;
        mFlags = (val & ~0x42) | 0x11;
    }
    // Per-record state-machine tick (IResInfo.cpp).
    bool update(bool paramLoad, bool paramFade, bool paramCancel);
};

// The entries: a base of its own, because retail clears it before the categories and the list of
// ResInfoTable are constructed.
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

// All resource files and their categories (IResInfoPc serves two).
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
    int getPcEntryIndex(int a);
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
            if (id == entries[i].mResId) {
                return i;
            }
        }
        return -1;
    }
};

// Event whose resources are loaded ahead (CfGameManagerData).
extern u32 gmPreloadedEvent;

void CfRes_releaseCachedBase(ResInfoEntry* entry, bool cleanup);
void CfRes_attachEntryData(ResInfoEntry* entry, u32* data, u32 size);

// Tests gmPauseFlags.
bool testResInfoFlag(u32 flags);

void CfSoundMan_CloseRecord(u32 idx);
