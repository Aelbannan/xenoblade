#pragma once

#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/util/fixed_array.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/KyoshinHeap.hpp"

// The resource table of the CfRes singleton, null before the task exists.
class CFileHandle;
class IWorkEvent;

CFileHandle* readCommonArchive(void* buffer, const char* path, IWorkEvent* event);

class CScn;

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfResBuffer.hpp"
#include "kyoshin/cf/CfResTag.hpp"

void cfResNopValueSink(u32 value);


inline void CfRes_clearPauseFlags(unsigned long mask) {
    gmPauseFlags.mBits &= ~mask;
}
inline void CfRes_setPauseFlags(u32 bits) {
    gmPauseFlags.mBits |= bits;
}
inline CScn* CfRes_getGameScene() { return gmScene; }
inline int CfRes_getPreloadedEvent() { return gmPreloadedEvent; }
bool isPackedMarker(u32 packed);
int CfRes_isInRealtimeEvent(); // name-guess: beginEventSequence (0x400) or startRealtimeEvent (0x2000000)
inline unsigned long packThreeFields(unsigned long a, unsigned long b, unsigned long c) {
    return ((a & 0x1F) << 27) | ((b & 0xFFF) << 20) | ((c & 0x3FFFFF) << 10);
}
int getPackedFileSize(u32 packed);

// Counts the users of something loaded: a character or a battle motion.
struct CfResSlot {
    u32 mId;           // 0x00 - number of the character, or packed id of the motion; 0 = free
    u32 mRefCount;     // 0x04
    u32 mPreloadRefs;  // 0x08 - those of mRefCount that were counted by a preload for an event

    CfResSlot() : mId(0), mRefCount(0), mPreloadRefs(0) {}
    void init() {
        mId = 0;
        mRefCount = 0;
        mPreloadRefs = 0;
    }
    u32 getId();
    u32 getRefCount() { return mRefCount; }
    void setId(u32 val) { mId = val; }
    u32 getPreloadRefs() { return mPreloadRefs; }
    void setRefCount(u32 val) { mRefCount = val; }
    void clearPreloadRefs() { mPreloadRefs = 0; }
    void clearRefCount() { mRefCount = 0; }
    int incRefCount();
    int decRefCount();
    int incPreloadRefs();
};

class CEventFile;

namespace cf {

class CfRes : public IWorkEvent {
public:
    // Priorities of a file job, the lower number first (names are guesses). PRIORITY_NORMAL is what a new job has.
    enum Priority {
        PRIORITY_HIGH = 3,
        PRIORITY_NORMAL = 4,
        PRIORITY_LOW = 5
    };

    CfRes() {}
    virtual bool OnFileEvent(CEventFile* ev);
    bool onFileEventDone(CEventFile* ev, u32 file); // name-guess
    void initArchiveTables(CScn* scene); // name-guess
    void destroyResList();

    // Files of a resource token. The load functions return the token, 0 on failure.
    int findResState(u32 packed); // -1 unknown, 0 being read, 1 read
    int loadPcEntry(int pc, int packed, int type, int priority);
    int loadPcFile(int pc, int packed, int priority);
    int loadEneNpcFile(int index, int packed, int priority);
    void dropEneNpcFile(int index, u32 packed);
    int loadEneNpcEntry(int index, int packed, int type, int priority);
    int loadMap(int mapId, int areaId, int priority);
    int loadPreloadMap(int mapId, int areaId, int priority);
    int loadMapId(int mapId, int areaId, int priority);
    int loadMapLod(void* buffer, int mapId, int areaId, int priority);
    void setMapObjLoaded(u32 size);
    int loadMapObj(int packed, int priority);
    int loadMapBdat(int mapId, int areaId, int priority);
    int loadEffect(int packed, int priority);
    int loadSe(int packed, int priority);
    int loadTbox(int packed, int priority);

    // Entries of the resource table (ResInfoTable).
    ResInfoEntry* getPcEntry(int slot, int type) {
        return mTable.getPcEntry(slot, type);
    }
    ResInfoEntry* getPcMotionEntry(int slot) {
        return &mTable.entries[slot * ResInfoTable::PC_FILE_COUNT + (ResInfoTable::ENTRY_PC + ResInfoTable::PC_FILE_MOTION)];
    }
    ResInfoEntry* getPcWeaponEntry(int slot) {
        return &mTable.entries[slot * ResInfoTable::PC_FILE_COUNT + (ResInfoTable::ENTRY_PC + ResInfoTable::PC_FILE_WEAPON)];
    }
    ResInfoEntry* getPcWeaponMotionEntry(int slot) {
        return &mTable.entries[slot * ResInfoTable::PC_FILE_COUNT + (ResInfoTable::ENTRY_PC + ResInfoTable::PC_FILE_WEAPON_MOTION)];
    }
    ResInfoEntry* getPcBattleMotionEntry(int slot) {
        return &mTable.entries[slot * ResInfoTable::PC_FILE_COUNT + (ResInfoTable::ENTRY_PC + ResInfoTable::PC_FILE_BATTLE_MOTION)];
    }
    ResInfoEntry* getPcSoundEntry(int slot) {
        return &mTable.entries[slot * ResInfoTable::PC_FILE_COUNT + (ResInfoTable::ENTRY_PC + ResInfoTable::PC_FILE_SOUND)];
    }
    ResInfoEntry* getPcEffectEntry(int slot) {
        return &mTable.entries[slot * ResInfoTable::PC_FILE_COUNT + (ResInfoTable::ENTRY_PC + ResInfoTable::PC_FILE_EFFECT)];
    }
    ResInfoEntry* getEneNpcEntry(int row, int type) {
        return mTable.getEneNpcEntry(row, type);
    }
    ResInfoEntry* getMapEntry() { return &mTable.entries[ResInfoTable::ENTRY_MAP]; }
    ResInfoEntry* getPreloadMapEntry() { return &mTable.entries[ResInfoTable::ENTRY_PRELOAD_MAP]; }
    ResInfoEntry* getMapIdEntry() { return &mTable.entries[ResInfoTable::ENTRY_MAP_ID]; }
    ResInfoEntry* getMapLodEntry() { return &mTable.entries[ResInfoTable::ENTRY_MAP_LOD]; }
    ResInfoEntry* getMapObjEntry() { return &mTable.entries[ResInfoTable::ENTRY_MAP_OBJ]; }
    ResInfoEntry* getTboxEntry() { return &mTable.entries[ResInfoTable::ENTRY_TBOX]; }
    ResInfoEntry* getEffectEntry() { return &mTable.entries[ResInfoTable::ENTRY_EFFECT]; }

    // Reading of files. The CfRes is the IWorkEvent the read reports to.
    int readFromCache(void* buffer, u32 packed, const char* path, int size, ResInfoEntry* entry);
    int readFile(void* buffer, u32 packed, const char* path, ResInfoEntry* entry, int priority);
    int readResFile(void* buffer, u32 packed, ResInfoEntry* entry, int priority);
    // First of the entries offset, offset + stride, ... that holds file `packed`; (end - start) of them are looked at.
    ResInfoEntry* findEntry(int packed, int start, int end, int stride, int offset);
    // Data of a packed resource token, null when it is not in the table; *outState as from findResState.
    void* getResData(u32 packed, int* outState);
    // Loads the resource with a packed id into memory of its own; `isPreload`: for the event that comes next, into the
    // entries of the preloaded files.
    int loadOrPreload(u32 packed, int isPreload, int priority);
    int preload(u32 packed, int priority) {
        return loadOrPreload(packed, 1, priority);
    }
    int load(u32 packed, int priority) {
        return loadOrPreload(packed, 0, priority);
    }

    static CScn* getScene();
    static CScn* setScene(CScn* scene);
    static mtl::ALLOC_HANDLE getHeapHandle();
    static mtl::ALLOC_HANDLE getAllocHandle();
    // The resource table of the CfRes singleton, null before the task exists.
    static ResInfoTable* getTable();
    static CfRes* getInstance();
    // Memory of the entries, see the functions of the same names in ResInfoTable (name-guess).
    static void tryFreePreloads();
    static void tryFreePreloadsButMotions();
    static void tryFreeAllSoon();
    static void tryFreeFieldFiles(bool withPreloaded);
    static void tryFreeEventPreloads();
    static void tryFreeHeapPreloads();
    static int tryLoadMap(int mapId, int areaId, int priority);
    static int tryLoadPreloadMap(u16 mapId, u16 areaId, int priority);
    static int tryLoadPreloadMapById(u32 packed, int priority);
    static void freePreloadsOutsideEvent();
    static int tryLoadMapId(int mapId, int areaId, int priority);
    static int tryLoadMapLod(void* buffer, int mapId, int areaId, int priority);
    static int tryLoadMapBdat(int mapId, int areaId, int priority);
    static int tryLoadMapObj(int packed, int priority);
    static void trySetMapObjLoaded(u32 size);
    static int tryLoadEffect(int packed, int priority);
    static int tryLoadSe(int packed, int priority);
    static int tryLoadTbox(int packed, int priority);
    static int tryLoadPcFile(s32 pc, u32 packed, u32 priority);
    static int tryLoadEneNpcFile(int index, int packed, int priority);
    static void tryDropEneNpcFile(int index, u32 packed);
    static bool arePcFilesRead();
    static int getResState(u32 packed);
    static void* tryGetResData(u32 packed, int* outState);
    static int tryPreload(u32 packed, int priority);
    static int tryLoad(int packed, int priority);
    static ResInfoEntry* tryGetPcEntry(int pc, int type);
    // The same entries of the singleton, null when no CfRes exists. slot: place in
    // the party's rows; index: 0..7 for the enemy and npc models of the field.
    static ResInfoEntry* tryGetPcMotionEntry(int slot);
    static ResInfoEntry* tryGetPcSoundEntry(int slot);
    static ResInfoEntry* tryGetPcEffectEntry(int slot);
    static ResInfoEntry* tryGetPcWeaponEntry(int slot);
    static ResInfoEntry* tryGetPcWeaponMotionEntry(int slot);
    static ResInfoEntry* tryGetPcBattleMotionEntry(int slot);
    static ResInfoEntry* tryGetEneNpcEntry(int index);
    // Files of the current map in the resource table (null when no CfRes exists):
    // the map, its preloaded part, the .id file and the .lod file.
    static ResInfoEntry* tryGetMapEntry();
    static ResInfoEntry* tryGetPreloadMapEntry();
    static ResInfoEntry* tryGetMapIdEntry();
    static ResInfoEntry* tryGetMapLodEntry();
    static ResInfoEntry* tryGetMapObjEntry();
    static ResInfoEntry* tryGetTboxEntry();
    static ResInfoEntry* tryGetEffectEntry();
    static void initPcSlots(u32 index);
    static void initBattleMotions(u32 index);
    // The seven rows of entries for player characters and who has them (mPcSlots), and the battle motions in memory
    // (mBattleMotions). name-guess for all functions.
    static int findPcSlot(int charaId);
    static bool hasBattleMotion(int packed);
    static int acquireBattleMotion(int packed);
    static void dropPreloadRefs();
    static int acquirePcSlot(int id, int addRef, int isPreload);
    static void releaseBattleMotion(int idx);
    static void releasePcSlot(int charaId);
    static void setBattleMotion(int index, int packed);
    // Size of the file a packed resource token names (-1 when missing).
    static int getResFileSize(u32 packed);

    /* 0x04 */ ResInfoTable mTable;
    /* 0x1ED8 */ mtl::fixed_array<CfResSlot, 3> mBattleMotions; // name-guess
    /* 0x1EFC */ mtl::fixed_array<CfResSlot, 7> mPcSlots; // name-guess: the characters with a row of entries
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

// name-guess: the kinds of files in a map archive (DAP1), after the names in their headers.
enum MapFileType {
    MAP_FILE_UNKNOWN = 0,
    MAP_FILE_MAP = 1,
    MAP_FILE_MPF = 2,
    MAP_FILE_ID = 3,
    MAP_FILE_LGT = 4,
    MAP_FILE_OCC = 5,
    MAP_FILE_OBJECTS = 6, // "kp"
    MAP_FILE_BDAT = 7     // "bin"
};

struct CfResNameRec;
int getNameRecCount(CfResNameRec* rec);
struct CfPackedFile;
CfPackedFile* getArchiveEntry(CfResNameRec* archive, int index, u32* outType, u32* outPackedSize, u32* outSize);
void unpackBuffer(void* dest, CfPackedFile* src, u32 packedSize);

// "DAP1" map archive: the header and one record per packed file.
struct CfResExtRec {
    u32 pad_00;
    u32 pad_04;
    u32 mOffset;   // offset of the file (CfPackedFile) from the start of the archive
    u32 mPackedSize;
    u32 mSize;
    u32 pad_14;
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


void* findFileOfType(void* archive, int type, u32* outSize); // see findArchiveFile


// Packed resource token `a` with its kind (bits 27-31) replaced by `b`.
inline unsigned long packShift27(unsigned long a, unsigned long b) {
    return (a & 0x7FFFFFF) | (b << 27);
}

#include "kyoshin/ResToken.hpp"

bool stripExtension(ml::FixStr<64>& dest, const char* src);
int getDeviceFileSize(const char* path);

bool isStringEqual(const char* s1, const char* s2);

class CFileHandle; // full definition in monolib/device/CFileHandle.hpp

inline u32 packFourFields(u32 a, u32 b, u32 c, u32 d) {
    u32 param2Bits = (c << 10) & 0xFFFFFC00;
    u32 param1Bits = (b << 20) & 0xFFF00000;
    u32 typeBits = (a << 27) & 0xF8000000;
    u32 lowBits = d | param2Bits;
    u32 highBits = typeBits | param1Bits;
    return lowBits | highBits;
}
u32 CfRes_getTagId3(u32 packed);

extern CScn* gCfResScene;
