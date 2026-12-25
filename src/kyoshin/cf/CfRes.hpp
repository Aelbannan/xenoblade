#pragma once

#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/util/fixed_array.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/CfResInstPtr.hpp"
#include "kyoshin/KyoshinHeap.hpp"

// The resource table of the CfRes singleton, null before the task exists.
ResInfoTable* CfRes_getInstanceField();
class CFileHandle;
class IWorkEvent;

CFileHandle* CfRes_readCommonArchive(void* buffer, const char* path, IWorkEvent* event);

class CScn;
u32 CfRes_getHeapHandle();
u32 CfRes_getAllocHandle();
CScn* CfRes_getScene();
CScn* CfRes_setScene(CScn* scene);

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfResBuffer.hpp"
#include "kyoshin/cf/CfResTag.hpp"

void cfResNopValueSink(u32 value);

// Slot of a character, see CfRes.cpp; counts one more user when incRef or incCount is
// set.
int CfRes_acquireSlot(int id, int incRef, int incCount);

inline void CfRes_clearE28Mask(unsigned long mask) {
    gmPauseFlags.mBits &= ~mask;
}
inline void CfRes_setE28Mask(u32 bits) {
    gmPauseFlags.mBits |= bits;
}
inline CScn* CfRes_getGameScene() { return gmScene; }
inline int CfRes_getE30() { return gmPreloadedEvent; }
int CfRes_isPackedMarker(u32 packed);
void CfRes_tryReregisterSlot(int index, u32 packed);
int CfRes_tryResolveByBits(s32 destination, u32 source, u32 size);
void* CfRes_tryResolveToken(u32 packed, int* out);
int CfRes_isGridLoadIdle();
void CfRes_callFunc_67FE0();
int CfRes_checkFlags_2000400();
inline unsigned long CfRes_packThreeFields(unsigned long a, unsigned long b, unsigned long c) {
    return ((a & 0x1F) << 27) | ((b & 0xFFF) << 20) | ((c & 0x3FFFFF) << 10);
}
int CfRes_getPackedFileSize(u32 packed);
// Size of the file a packed resource token names (-1 when missing).
int CfRes_getResFileSize(u32 packed);
int CfRes_tryResolveType0(int a, int b, int c);

// A character slot of the manager's tables.
struct CfResSlot {
    u32 mHandle;   // 0x00 - handle
    u32 mRefCount;   // 0x04 - refcount
    u32 mExtraRefs;   // 0x08

    CfResSlot() : mHandle(0), mRefCount(0), mExtraRefs(0) {}
    void init() {
        mHandle = 0;
        mRefCount = 0;
        mExtraRefs = 0;
    }
    u32 getHandle();
    u32 getRefCount() { return mRefCount; }
    void setHandle(u32 val) { mHandle = val; }
    u32 getExtraRefs() { return mExtraRefs; }
    void setRefCount(u32 val) { mRefCount = val; }
    void clearExtraRefs() { mExtraRefs = 0; }
    void clearRefCount() { mRefCount = 0; }
    int incRefCount();
    int decRefCount();
    int incExtraRefs();
};

class CEventFile;

namespace cf {

class CfRes : public IWorkEvent {
public:
    // File-job priorities the loaders pass down as `kind` (names are guesses).
    // PRIORITY_NORMAL is what a new job has: dispatchArchiveRead only calls
    // tryUpdateJobPriority for other values.
    enum Priority {
        PRIORITY_NORMAL = 4,
        PRIORITY_LOW = 5
    };

    CfRes() {}
    virtual bool OnFileEvent(CEventFile* ev);
    bool onFileEventDone(CEventFile* ev, u32 field); // name-guess: memberized from CfRes_onFileEventDone
    void initArchiveTables(CScn* scene); // name-guess: memberized from CfRes_initArchiveTables
    void destroyResList();

    // Packed-token resource resolvers (CfRes.cpp, 0x800648C0-0x80065F48).
    int isLocalResReady(u32 b);
    int resolveGridToken(int a, int b, int d, int e);
    int resolveTokenByBits(int a, int b, int c);
    int resolveTokenType0(int a, int b, int c);
    void reregisterTableEntry(int index, u32 packed);
    int resolveTableToken(int a, int b, int d, int e);
    int loadMap(int a, int b, int c);
    int loadPreloadMap(int a, int b, int c);
    int loadMapId(int a, int b, int c);
    int loadMapLod(int a, int b, int c, int d);
    void setMapObjLoaded(u32 size);
    int loadMapObj(int a, int b);
    int loadMapBdat(int a, int b, int c);
    int loadEffect(int a, int b);
    int loadSe(int a, int b);
    int loadTbox(int a, int b);

    // Entries of the resource table (ResInfoTable). Entries 2..11 hold one file
    // each; from 12 on every party character has a row of 11 entries: 0 motion,
    // 6 weapon model, 7 weapon motion, 8 battle motion, 9 sound, 10 effect.
    ResInfoEntry* getPcEntry(int a, int b) {
        return mTable.getPcEntry(a, b);
    }
    ResInfoEntry* getPcMotionEntry(int slot) {
        return &mTable.entries[slot * 11 + 12];
    }
    ResInfoEntry* getPcWeaponEntry(int slot) {
        return &mTable.entries[slot * 11 + 18];
    }
    ResInfoEntry* getPcWeaponMotionEntry(int slot) {
        return &mTable.entries[slot * 11 + 19];
    }
    ResInfoEntry* getPcBattleMotionEntry(int slot) {
        return &mTable.entries[slot * 11 + 20];
    }
    ResInfoEntry* getPcSoundEntry(int slot) {
        return &mTable.entries[slot * 11 + 21];
    }
    ResInfoEntry* getPcEffectEntry(int slot) {
        return &mTable.entries[slot * 11 + 22];
    }
    ResInfoEntry* getEneNpcEntry(int a, int b) {
        return mTable.getEneNpcEntry(a, b);
    }
    ResInfoEntry* getMapEntry() { return &mTable.entries[2]; }
    ResInfoEntry* getPreloadMapEntry() { return &mTable.entries[3]; }
    ResInfoEntry* getMapIdEntry() { return &mTable.entries[4]; }
    ResInfoEntry* getMapLodEntry() { return &mTable.entries[5]; }
    ResInfoEntry* getMapObjEntry() { return &mTable.entries[6]; }
    ResInfoEntry* getTboxEntry() { return &mTable.entries[11]; }
    ResInfoEntry* getEffectEntry() { return &mTable.entries[9]; }

    // Reading of files. The CfRes is the IWorkEvent the read reports to.
    int tryLoadFromCache(void* b, u32 c, const char* path, int size, ResInfoEntry* e);
    int dispatchArchiveRead(void* b, u32 c, const char* path, ResInfoEntry* e, int f);
    int buildPathAndRead(void* b, u32 c, ResInfoEntry* d, int e);
    // First entry in [offset, offset + (end - start) * stride) whose id is `value`.
    ResInfoEntry* scanTableById(int value, int start, int end, int stride, int offset);
    // Resolve a packed resource token through the table (*out = load done).
    void* resolveTokenEntry(u32 packed, int* out);
    // Loads the resource with a packed id into memory of its own.
    int dispatchLoad(u32 packed, int flag, int kind);
    // dispatchLoad with flag 1 and 0.
    int delegateOp1(u32 packed, int kind) {
        return dispatchLoad(packed, 1, kind);
    }
    int delegateOp0(u32 packed, int kind) {
        return dispatchLoad(packed, 0, kind);
    }

    /* 0x04 */ ResInfoTable mTable;
    /* 0x1ED8 */ mtl::fixed_array<CfResSlot, 3> mTable3;
    /* 0x1EFC */ mtl::fixed_array<CfResSlot, 7> mTable7;
};

// The task that holds the CfRes.
class CfResTask : public CTTask<CfResTask> {
public:
    CfResTask(CScn* scene);
    virtual ~CfResTask();
    void Term();

    virtual void Init();
    virtual void Move();
    virtual void Draw();

    static CfResTask* create(CProcess* parent, CScn* scene);

    /* 0x54 */ CfRes mRes;
};
} // namespace cf

// Null until the task exists.
extern cf::CfRes* gCfResInstance;
cf::CfRes* CfRes_getInstance();

struct CfResNameRec;
int CfRes_getNameRecCount(CfResNameRec* rec);
struct CtrlRemoteBuf;
CtrlRemoteBuf* CfRes_extType(CfResNameRec* archive, int index, u32* outType, u32* outPackedSize, u32* outSize);
void CfRes_delegateOp2(void* dest, CtrlRemoteBuf* src, u32 arg);
int CfRes_tryLoadMap(int a, int b, int c);
int CfRes_tryLoadMapId(int a, int b, int c);
int CfRes_tryLoadMapLod(int a, int b, int c, int d);
void CfRes_trySetMapObjLoaded(u32 size);

// The same entries of the singleton, null when no CfRes exists. slot: place in
// the party's rows; index: 0..7 for the enemy and npc models of the field.
ResInfoEntry* CfRes_getPcMotionEntry(int slot);
ResInfoEntry* CfRes_getPcWeaponEntry(int slot);
ResInfoEntry* CfRes_getPcWeaponMotionEntry(int slot);
ResInfoEntry* CfRes_getPcBattleMotionEntry(int slot);
ResInfoEntry* CfRes_getPcSoundEntry(int slot);
ResInfoEntry* CfRes_getPcEffectEntry(int slot);
ResInfoEntry* CfRes_getEneNpcEntry(int index);
ResInfoEntry* CfRes_getMapObjEntry();
ResInfoEntry* CfRes_getEffectEntry();
ResInfoEntry* CfRes_getTboxEntry();

// "DAP1" map archive: the header and one record per packed file.
struct CfResExtRec {
    u32 field_00;
    u32 field_04;
    u32 mOffset;   // offset of the file (CtrlRemoteBuf) from the start of the archive
    u32 mPackedSize;
    u32 mSize;
    u32 field_14;
};

struct CfResNameRec {
    char mKey[4];          // 0x00 - "DAP1"
    int mCount;            // 0x04
    CfResExtRec mRecs[1];  // 0x08 - mCount of them
};

// The archive keys.
extern const char* gResKeyDap1;

extern const char* gResKeyKyp;

extern cf::CfResTask* gCfResManager;

#include "monolib/effect/EffectRoot.hpp"

void CfRes_setTblHandle(int a, int b);

void CfRes_rolloverResFields();

int CfRes_tryLoadPreloadMap(u16 a, u16 b, int c);
u8* CfRes_lookupNameByType(void* archive, int type, u32* out);

ResInfoEntry* CfRes_getPcEntry(int id, int a);

// Packed resource token `a` with its kind (bits 27-31) replaced by `b`.
inline unsigned long CfRes_packShift27(unsigned long a, unsigned long b) {
    return (a & 0x7FFFFFF) | (b << 27);
}

#include "kyoshin/code_800AA008.hpp"

int CfRes_registerTblHandle(int handle);
bool CfRes_stripExtension(ml::FixStr<64>& dest, const char* src);
int CfRes_getDeviceFileSize(const char* path);

// The work cache: number of its entries, and one entry with item, buffer and value.
u32 SysCacheCountListNodes(void);
bool SysCacheFetchIndexedEntry(int index, u32* outField3C, u8** outField4Addr, u32* outField40);

int CfRes_streq(const char* s1, const char* s2);

class CFileHandle; // full definition in monolib/device/CFileHandle.hpp

void CfRes_callFunc_67E78();
void CfRes_callFunc_68110(bool param);
int CfRes_tryLoadMapBdat(int a, int b, int c);
inline u32 CfRes_packFourFields(u32 a, u32 b, u32 c, u32 d) {
    u32 t0 = (c << 10) & 0xFFFFFC00;
    u32 t1 = (b << 20) & 0xFFF00000;
    u32 t2 = (a << 27) & 0xF8000000;
    u32 t3 = d | t0;
    u32 t4 = t2 | t1;
    return t3 | t4;
}
u32 CfRes_getAddrLow10_64B70(u32 packed);
void CfRes_callFunc_67F10();
int CfRes_tryLoadEffect(int a, int b);
int CfRes_tryLoadSe(int a, int b);
