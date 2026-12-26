#include "monolib/scn/CScn.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/CfPackedFile.hpp"
#include "monolib/util/MemManager.hpp"

#include <revolution/os/OSCache.h>
#include <new>

#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfSpawnRecord.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp" // CharaId
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/CWorkSystemCache.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

// The two words in front of the arguments of a command.
struct CfResRingHeader {
    union {
        struct {
            u32 command : 8;
            u32 count : 4;
            u32 cancelled : 1;
            u32 pad : 3;
            u32 option : 16;
        };
        u32 raw;
    };
    u32 data;

    CfResRingHeader() {
        count = 0;
    }
};

// Append a record behind the last one. 0 when the ring has no room for it.
int CfResBuffer::pushRec(u8 command, u32 option, u32 data, const u32* args, int count) {
    if (mCount + count + sizeof(CfResRingHeader) / sizeof(u32) >= sizeof(buffer) / sizeof(u32)) {
        return 0;
    }

    CfResRingHeader header;
    header.data = data;
    header.command = command;
    header.option = option;
    header.cancelled = 0;
    header.count = count;

    buffer[(mReadIndex + mCount) & 0xFF] = header.raw;
    mCount = mCount + 1;
    buffer[(mReadIndex + mCount) & 0xFF] = header.data;
    mCount = mCount + 1;

    for (unsigned int j = 0; j < (unsigned int)count; j++) {
        buffer[(mReadIndex + mCount) & 0xFF] = args[j];
        mCount = mCount + 1;
    }
    return 1;
}

// Put a record in front of the first one, so that it is read next.
int CfResBuffer::pushBackwards(u8 command, u32 option, u32 data, const u32* args, int count) {
    if (mCount + count + sizeof(CfResRingHeader) / sizeof(u32) >= sizeof(buffer) / sizeof(u32)) {
        return 0;
    }
    int total = count + 2;

    mReadIndex = (mReadIndex - total) & 0xFF;

    CfResRingHeader header;
    header.data = data;
    header.command = command;
    header.option = option;
    header.cancelled = 0;
    header.count = count;

    unsigned int off = 0;
    buffer[(mReadIndex + off) & 0xFF] = header.raw;
    off++;
    buffer[(mReadIndex + off) & 0xFF] = header.data;
    off++;

    for (unsigned int i = 0; i < (unsigned int)count; i++) {
        buffer[(mReadIndex + off) & 0xFF] = args[i];
        off++;
    }

    mCount = mCount + total;
    return 1;
}

// Take the first record out. 0 when the ring is empty.
int CfResBuffer::popRecord(u32* headerOut, u32* dataOut) {
    headerOut[1] = 0;
    headerOut[0] = headerOut[0] & 0x000F0000;
    if (mCount == 0) {
        return 0;
    }
    u32 i = 0;
    headerOut[0] = buffer[mReadIndex];
    mReadIndex = (mReadIndex + 1) & 0xFF;
    mCount = mCount - 1;
    headerOut[1] = buffer[mReadIndex];
    mReadIndex = (mReadIndex + 1) & 0xFF;
    mCount = mCount - 1;
    while (i < ((headerOut[0] >> 20) & 0xF)) {
        dataOut[i] = buffer[mReadIndex];
        mReadIndex = (mReadIndex + 1) & 0xFF;
        mCount = mCount - 1;
        i++;
    }
    return 1;
}

// Take the two header words of the first record out.
inline void CfResBuffer::popHeader(CfResRingHeader* header) {
    header->raw = buffer[mReadIndex];
    mReadIndex = (mReadIndex + 1) & 0xFF;
    mCount = mCount - 1;
    header->data = buffer[mReadIndex];
    mReadIndex = (mReadIndex + 1) & 0xFF;
    mCount = mCount - 1;
}

// Marks the waiting commands of one kind so that pumpCommands skips them. Whether there were any.
bool CfResBuffer::cancelCommand(u32 command) {
    bool found = false;
    u32 count;
    u32 savedReadIndex = mReadIndex;
    u32 savedCount = mCount;
    while (mCount != 0) {
        u32 headerIndex = mReadIndex;
        CfResRingHeader header;
        popHeader(&header);
        if (header.command == command) {
            buffer[headerIndex] |= 0x00080000; // cancelled
            found = true;
        }
        count = header.count;
        for (u32 i = 0; i < count; i++) {
            mReadIndex = (mReadIndex + 1) & 0xFF;
            mCount = mCount - 1;
        }
    }
    mReadIndex = savedReadIndex;
    mCount = savedCount;
    return found;
}

bool CfResBuffer::hasCommand(u32 command) {
    bool found = false;
    u32 count;
    u32 savedReadIndex = mReadIndex;
    u32 savedCount = mCount;
    while (mCount != 0) {
        CfResRingHeader header;
        popHeader(&header);
        if (header.command == command) {
            found = true;
            break;
        }
        count = header.count;
        for (u32 i = 0; i < count; i++) {
            mReadIndex = (mReadIndex + 1) & 0xFF;
            mCount = mCount - 1;
        }
    }
    mReadIndex = savedReadIndex;
    mCount = savedCount;
    return found;
}

CScn* cf::CfRes::getScene() { return gCfResScene; }

CScn* cf::CfRes::setScene(CScn* scene) { gCfResScene = scene; return scene; }

mtl::ALLOC_HANDLE cf::CfRes::getHeapHandle() {
    if (gCfResScene != nullptr) { return gCfResScene->getBaseHandle(); }
    return mtl::MemManager::getHandleMEM1();
}

mtl::ALLOC_HANDLE cf::CfRes::getAllocHandle() {
    if (gCfResScene != nullptr) { return gCfResScene->getAllocHandle(); }
    return mtl::MemManager::getHandleMEM1();
}

ResInfoTable* cf::CfRes::getTable() {
    cf::CfRes* val = gCfResInstance;
    ResInfoTable* ret = nullptr;
    if (val) {
        ret = &val->mTable;
    }
    return ret;
}

cf::CfRes* cf::CfRes::getInstance() { return gCfResInstance; }

void cf::CfRes::tryFreePreloads() {
    ResInfoTable* table = getTable();
    if (table) {
        table->freePreloads(true);
    }
}

void cf::CfRes::tryFreePreloadsButMotions() {
    ResInfoTable* table = getTable();
    if (table) {
        table->freePreloadsButMotions(true);
    }
}

void cf::CfRes::tryFreeAllSoon() {
    ResInfoTable* table = getTable();
    if (table) {
        table->freeAllSoon();
    }
}

void cf::CfRes::tryFreeFieldFiles(bool withPreloaded) {
    ResInfoTable* table = getTable();
    if (table) {
        table->freeFieldFiles(withPreloaded);
    }
}

void cf::CfRes::tryFreeEventPreloads() {
    ResInfoTable* table = getTable();
    if (table) {
        table->freeEventPreloads();
    }
}

void cf::CfRes::tryFreeHeapPreloads() {
    ResInfoTable* table = getTable();
    if (table) {
        table->freeHeapPreloads();
    }
}

// File `index` of a "KYP" archive; *outKind is the resource kind its name stands for.
void* getArchiveFile(void* archive, int index, u32* outKind) {
    u8* result = nullptr;
    CfResArchive* table = static_cast<CfResArchive*>(archive);
    if (table != nullptr) {
        int same = strcmp(gResKeyKyp, table->mKey) == 0;
        if (same) {
            CfResArchiveFile* entry = &table->entries[index];
            *outKind = getTokenKind(entry->name);
            result = static_cast<u8*>(archive) + entry->mOffset;
        }
    }
    return result;
}

// Number of files in a "DAP1" archive.
int getNameRecCount(CfResNameRec* rec) {
    if (rec != nullptr) {
        int same = strcmp(gResKeyDap1, rec->mKey) == 0;
        if (same) {
            return rec->mCount;
        }
    }
    return 0;
}

// File record `index` of a "DAP1" archive (null for anything else).
static inline CfResExtRec* CfRes_getExtRec(CfResNameRec* archive, int index) {
    CfResExtRec* rec = nullptr;
    if (archive != nullptr) {
        int same = strcmp(gResKeyDap1, archive->mKey) == 0;
        if (same) {
            rec = &archive->mRecs[index];
        }
    }
    return rec;
}

// File `index` of a "DAP1" archive. *outType is a MapFileType.
CfPackedFile* getArchiveEntry(CfResNameRec* archive, int index, u32* outType, u32* outPackedSize, u32* outSize) {
    CfPackedFile* result = nullptr;
    *outType = MAP_FILE_UNKNOWN;
    *outPackedSize = 0;
    *outSize = 0;
    if (archive != nullptr) {
        int same = strcmp(gResKeyDap1, archive->mKey) == 0;
        if (same) {
            CfResExtRec* rec = CfRes_getExtRec(archive, index);
            result = reinterpret_cast<CfPackedFile*>(reinterpret_cast<u8*>(archive) + rec->mOffset);
            *outPackedSize = rec->mPackedSize;
            *outSize = rec->mSize;
            if (strncmp(result->mKind, "map", 3) == 0) {
                *outType = MAP_FILE_MAP;
            } else if (strncmp(result->mKind, "mpf", 3) == 0) {
                *outType = MAP_FILE_MPF;
            } else if (strncmp(result->mKind, "id", 2) == 0) {
                *outType = MAP_FILE_ID;
            } else if (strncmp(result->mKind, "lgt", 3) == 0) {
                *outType = MAP_FILE_LGT;
            } else if (strncmp(result->mKind, "lgt", 3) == 0) {
                *outType = MAP_FILE_LGT;
            } else if (strncmp(result->mKind, "kp", 2) == 0) {
                *outType = MAP_FILE_OBJECTS;
            } else if (strncmp(result->mKind, "occ", 3) == 0) {
                *outType = MAP_FILE_OCC;
            } else if (strncmp(result->mKind, "bin", 3) == 0) {
                *outType = MAP_FILE_BDAT;
            }
        }
    }
    return result;
}

void unpackBuffer(void* dest, CfPackedFile* src, u32 packedSize) {
    decodeBuffer(dest, src, 2, packedSize);
}

#pragma dont_inline on  // noinline-ok: retail calls every small function of this stretch out of line
// Size of the file a packed id stands for, -1 when there is none.
int getPackedFileSize(u32 packed) {
    int ret = -1;
    if (cf::CfRes::getInstance() != nullptr) {
        cf::CfRes::getInstance();
        ret = cf::CfRes::getResFileSize(packed);
    }
    return ret;
}

void* findArchiveFile(void* archive, int type, u32* outSize) {
    void* ret = nullptr;
    *outSize = 0;
    if (cf::CfRes::getInstance() != nullptr) {
        cf::CfRes::getInstance();
        ret = findFileOfType(archive, type, outSize);
    }
    return ret;
}

// The try functions hand their arguments to the CfRes singleton and return 0 when
// there is none yet.
int cf::CfRes::tryLoadMap(int mapId, int areaId, int priority) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->loadMap(mapId, areaId, priority);
    }
    return ret;
}

u32 getTagId1(u32 packed){ return (packed >> 20) & 0x7F; }

u32 getTagId2(u32 packed){ return (packed >> 10) & 0x3FF; }

int cf::CfRes::tryLoadPreloadMap(u16 mapId, u16 areaId, int priority) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->loadPreloadMap(mapId, areaId, priority);
    }
    return ret;
}

int cf::CfRes::tryLoadPreloadMapById(u32 packed, int priority) {
    u32 mapId = getTagId1(packed);
    u32 areaId = getTagId2(packed);
    return tryLoadPreloadMap((u16)mapId, (u16)areaId, priority);
}

// Frees what was loaded ahead for an event, to make room for a map; not during an event.
void cf::CfRes::freePreloadsOutsideEvent() {
    if (cf::CfGameManager::isEventBusy() || CfRes_isInRealtimeEvent() != 0) {
        return;
    }
    KyoshinHeap::hasPreloadWhole();
    tryFreePreloads();
    tryFreeHeapPreloads();
    KyoshinHeap::getPreloadWhole();
}

bool cf::CfGameManager::isEventBusy() {
    return (gmGameFlags.mBits & GAME_MASK_EVENT_SCENE) != 0;
}

int CfRes_isInRealtimeEvent() {
    return (gmGameFlags.mBits & GAME_MASK_REALTIME_EVENT) != 0;
}

int cf::CfRes::tryLoadMapId(int mapId, int areaId, int priority) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->loadMapId(mapId, areaId, priority);
    }
    return ret;
}

int cf::CfRes::tryLoadMapLod(void* buffer, int mapId, int areaId, int priority) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->loadMapLod(buffer, mapId, areaId, priority);
    }
    return ret;
}

int cf::CfRes::tryLoadMapBdat(int mapId, int areaId, int priority) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->loadMapBdat(mapId, areaId, priority);
    }
    return ret;
}

int cf::CfRes::tryLoadMapObj(int packed, int priority) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->loadMapObj(packed, priority);
    }
    return ret;
}

void cf::CfRes::trySetMapObjLoaded(u32 size) {
    if (getInstance() != nullptr) {
        getInstance()->setMapObjLoaded(size);
    }
}

int cf::CfRes::tryLoadEffect(int packed, int priority) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->loadEffect(packed, priority);
    }
    return ret;
}

int cf::CfRes::tryLoadSe(int packed, int priority) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->loadSe(packed, priority);
    }
    return ret;
}

int cf::CfRes::tryLoadTbox(int packed, int priority) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->loadTbox(packed, priority);
    }
    return ret;
}

// `packed` unchanged when there is no CfRes.
int cf::CfRes::tryLoadPcFile(s32 pc, u32 packed, u32 priority) {
    int ret = packed;
    if (getInstance() != nullptr) {
        ret = getInstance()->loadPcFile(pc, packed, priority);
    }
    return ret;
}

u32 CfRes_getWeaponId(const CfSpawnRecord* rec) { return rec->mWeaponRes; }

// `packed` unchanged when there is no CfRes.
int cf::CfRes::tryLoadEneNpcFile(int index, int packed, int priority) {
    int ret = packed;
    if (getInstance() != nullptr) {
        ret = getInstance()->loadEneNpcFile(index, packed, priority);
    }
    return ret;
}

void cf::CfRes::tryDropEneNpcFile(int index, u32 packed) {
    if (getInstance() != nullptr) {
        getInstance()->dropEneNpcFile(index, packed);
    }
}

// False while a model of one of the seven player characters is being read.
bool cf::CfRes::arePcFilesRead() {
    if (getInstance() != nullptr) {
        for (int row = 0; row < 7; row++) {
            for (int type = ResInfoTable::PC_FILE_HEAD; type <= ResInfoTable::PC_FILE_WEAPON; type++) {
                ResInfoEntry* entry = tryGetPcEntry(row, type);
                if (entry != nullptr && entry->mFile != nullptr) {
                    return false;
                }
            }
        }
    }
    return true;
}

// -1 when there is no CfRes or the file is not in the table, 0 while it is read, 1 after that.
int cf::CfRes::getResState(u32 packed) {
    int r = -1;
    if (getInstance()) {
        r = getInstance()->findResState(packed);
    }
    return r;
}

void* cf::CfRes::tryGetResData(u32 packed, int* outState) {
    void* ret = nullptr;
    if (getInstance() != nullptr) {
        ret = getInstance()->getResData(packed, outState);
    }
    return ret;
}

int cf::CfRes::tryPreload(u32 packed, int priority) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->preload(packed, priority);
    }
    return ret;
}

int cf::CfRes::tryLoad(int packed, int priority) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->load((u32)packed, priority);
    }
    return ret;
}

CFileHandle* readCommonArchive(void* buffer, const char* path, IWorkEvent* event) {
    return CDeviceFile::readFileToBuffer(buffer, path, event, 0, 0);
}

// Entry of a file (ResInfoTable::PC_FILE_...) of a player character, null without a CfRes.
ResInfoEntry* cf::CfRes::tryGetPcEntry(int pc, int type) {
    if (!getInstance())
        return nullptr;
    return getInstance()->getPcEntry(pc, type);
}

ResInfoEntry* cf::CfRes::tryGetPcMotionEntry(int slot) {
    if (getInstance() != nullptr) {
        return getInstance()->getPcMotionEntry(slot);
    }
    return nullptr;
}

ResInfoEntry* cf::CfRes::tryGetPcSoundEntry(int slot) {
    if (getInstance() != nullptr) {
        return getInstance()->getPcSoundEntry(slot);
    }
    return nullptr;
}

ResInfoEntry* cf::CfRes::tryGetPcEffectEntry(int slot) {
    if (getInstance() != nullptr) {
        return getInstance()->getPcEffectEntry(slot);
    }
    return nullptr;
}

ResInfoEntry* cf::CfRes::tryGetPcWeaponEntry(int slot) {
    if (getInstance() != nullptr) {
        return getInstance()->getPcWeaponEntry(slot);
    }
    return nullptr;
}

ResInfoEntry* cf::CfRes::tryGetPcWeaponMotionEntry(int slot) {
    if (getInstance() != nullptr) {
        return getInstance()->getPcWeaponMotionEntry(slot);
    }
    return nullptr;
}

ResInfoEntry* cf::CfRes::tryGetPcBattleMotionEntry(int slot) {
    if (getInstance() != nullptr) {
        return getInstance()->getPcBattleMotionEntry(slot);
    }
    return nullptr;
}

ResInfoEntry* cf::CfRes::tryGetEneNpcEntry(int index) {
    if (getInstance() != nullptr) {
        return getInstance()->getEneNpcEntry(index, 0);
    }
    return nullptr;
}

ResInfoEntry* cf::CfRes::tryGetMapEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getMapEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getMapEntry() { return &entries[ENTRY_MAP]; }

ResInfoEntry* cf::CfRes::tryGetPreloadMapEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getPreloadMapEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getPreloadMapEntry() { return &entries[ENTRY_PRELOAD_MAP]; }

ResInfoEntry* cf::CfRes::tryGetMapIdEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getMapIdEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getMapIdEntry() { return &entries[ENTRY_MAP_ID]; }

ResInfoEntry* cf::CfRes::tryGetMapLodEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getMapLodEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getMapLodEntry() { return &entries[ENTRY_MAP_LOD]; }

ResInfoEntry* cf::CfRes::tryGetMapObjEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getMapObjEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getMapObjEntry() { return &entries[ENTRY_MAP_OBJ]; }

ResInfoEntry* cf::CfRes::tryGetTboxEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getTboxEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getTboxEntry() { return &entries[ENTRY_TBOX]; }

ResInfoEntry* cf::CfRes::tryGetEffectEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getEffectEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getEffectEntry() { return &entries[ENTRY_EFFECT]; }

ResInfoEntry* ResInfoTable::getCommonSeEntry() { return &entries[ENTRY_COMMON_SE]; }

ResInfoEntry* ResInfoTable::getMapSeEntry() { return &entries[ENTRY_MAP_SE]; }

void cf::CfRes::initArchiveTables(CScn* scene) {
    gCfResScene = scene;
    mTable.initWork();
    initPcSlots(-1);
    initBattleMotions(-1);
}

void cf::CfRes::destroyResList() { mTable.destroyResList(); }

// Clears slot `index`, or all of them for -1.
void cf::CfRes::initPcSlots(u32 index) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        if (index <= 6) {
            inst->mPcSlots[index].init();
        } else {
            for (u32 i = 0; i < 7; i++) {
                inst->mPcSlots[i].init();
            }
        }
    }
}

// Likewise.
void cf::CfRes::initBattleMotions(u32 index) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        if (index <= 2) {
            inst->mBattleMotions[index].init();
        } else {
            for (u32 i = 0; i < 3; i++) {
                inst->mBattleMotions[i].init();
            }
        }
    }
}

u32 CfResSlot::getId() { return mId; }

// Slot of the character, -1 when it has none.
int cf::CfRes::findPcSlot(int charaId) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr && charaId != 0) {
        for (u32 i = 0; i < 7; i++) {
            if (charaId == inst->mPcSlots[i].getId()) {
                return (int)i;
            }
        }
    }
    return -1;
}

bool cf::CfRes::hasBattleMotion(int packed) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        for (u32 i = 0; i < 3; i++) {
            if (packed != 0 && packed == inst->mBattleMotions[i].getId()) {
                return true;
            }
        }
    }
    return false;
}

// Counts one more user of battle motion `packed`, in the slot that holds it or in a free one. Returns
// the slot, -1 when all are taken.
int cf::CfRes::acquireBattleMotion(int packed) {
    int result = -1;
    if (packed == 0) {
        return packed;
    }
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        for (u32 i = 0; i < 3; i++) {
            if (packed == inst->mBattleMotions[i].getId()) {
                inst->mBattleMotions[i].incRefCount();
                return (int)i;
            }
        }
        for (u32 i = 0; i < 3; i++) {
            if (inst->mBattleMotions[i].getRefCount() == 0) {
                inst->mBattleMotions[i].setId(packed);
                inst->mBattleMotions[i].incRefCount();
                result = (int)i;
                break;
            }
        }
    }
    return result;
}

// The event is over: drops the references that its preloads have counted.
void cf::CfRes::dropPreloadRefs() {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        for (u32 i = 0; i < 7; i++) {
            u32 refs = inst->mPcSlots[i].getRefCount();
            u32 preloadRefs = inst->mPcSlots[i].getPreloadRefs();
            int diff = (int)refs - (int)preloadRefs;
            if (diff < 0) {
                diff = 0;
            }
            inst->mPcSlots[i].setRefCount((u32)diff);
            inst->mPcSlots[i].clearPreloadRefs();
        }
    }
}

// Slot of character `id`: the one it has already, its preferred one, or a free one.
int cf::CfRes::acquirePcSlot(int id, int addRef, int isPreload) {
    u32 uid = (u32)id;
    int idx = -1;

    if (id == 0) {
        return -1;
    }
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        idx = findPcSlot(id);
        if (idx < 0) {
            // Fiora before and after she became a Mechon: one takes over the slot of the other, unless that one is in the
            // party.
            if (uid == cf::CHARA_FIORA) {
                if (!cf::CfGameManager::isActiveMember(cf::CHARA_FIORA_MECHON)) {
                    idx = findPcSlot(cf::CHARA_FIORA_MECHON);
                    if (idx >= 0) {
                        inst->mPcSlots[idx].clearRefCount();
                        inst->mPcSlots[idx].clearPreloadRefs();
                        inst->mPcSlots[idx].setId(uid);
                        cfResNopValueSink(0);
                    }
                } else {
                    return -1;
                }
            } else if (uid == cf::CHARA_FIORA_MECHON) {
                if (!cf::CfGameManager::isActiveMember(cf::CHARA_FIORA)) {
                    idx = findPcSlot(cf::CHARA_FIORA);
                    if (idx >= 0) {
                        inst->mPcSlots[idx].clearRefCount();
                        inst->mPcSlots[idx].clearPreloadRefs();
                        inst->mPcSlots[idx].setId(uid);
                        cfResNopValueSink(0);
                    }
                } else {
                    return -1;
                }
            }
        }

        if (idx >= 0) {
            if (addRef != 0) {
                inst->mPcSlots[idx].incRefCount();
                if (isPreload != 0) {
                    inst->mPcSlots[idx].incPreloadRefs();
                }
            }
            return idx;
        }

        // The preferred slot, else any free one.
        if (uid <= cf::CHARA_FIORA_MECHON) {
            u32 slot = uid - 1;
            if (uid == cf::CHARA_FIORA_MECHON) {
                slot = 2;
            }
            if (inst->mPcSlots[slot].getRefCount() == 0) {
                inst->mPcSlots[slot].setId(uid);
                if (addRef != 0) {
                    inst->mPcSlots[slot].incRefCount();
                    if (isPreload != 0) {
                        inst->mPcSlots[slot].incPreloadRefs();
                    }
                }
                return (int)slot;
            }
        }
        if (uid >= cf::CHARA_FIORA_MECHON) {
            u32 slot = 6;
            if (uid == cf::CHARA_FIORA_MECHON) {
                slot = 2;
            } else if (uid == 9) {
                slot = 5;
            } else if (uid == 10) {
                slot = 6;
            } else if (uid == 11) {
                slot = 5;
            } else if (uid == 12) {
                slot = 3;
            } else if (uid == 13) {
                slot = 3;
            }
            if (inst->mPcSlots[slot].getRefCount() == 0) {
                inst->mPcSlots[slot].setId(uid);
                if (addRef != 0) {
                    inst->mPcSlots[slot].incRefCount();
                    if (isPreload != 0) {
                        inst->mPcSlots[slot].incPreloadRefs();
                    }
                }
                return (int)slot;
            }
        }
        for (u32 slot = 0; slot < 7; slot++) {
            if (inst->mPcSlots[slot].getRefCount() == 0) {
                inst->mPcSlots[slot].setId(uid);
                if (addRef != 0) {
                    inst->mPcSlots[slot].incRefCount();
                    if (isPreload != 0) {
                        inst->mPcSlots[slot].incPreloadRefs();
                    }
                }
                return (int)slot;
            }
        }
    }
    return idx;
}

void cf::CfRes::releaseBattleMotion(int idx) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr && idx >= 0) {
        inst->mBattleMotions[idx].decRefCount();
    }
}

void cf::CfRes::releasePcSlot(int charaId) {
    if (charaId > 0) {
        cf::CfRes* inst = getInstance();
        if (inst != nullptr) {
            for (u32 i = 0; i < 7; i++) {
                if (charaId == inst->mPcSlots[i].getId()) {
                    inst->mPcSlots[i].decRefCount();
                    break;
                }
            }
        }
    }
}

// Does nothing with the value.
void cfResNopValueSink(u32 value) { (void)value; cf::CfRes::getInstance(); }

void CfRes_stub_63990() {}

void cf::CfRes::setBattleMotion(int index, int packed) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        if ((u32)packed == inst->mBattleMotions[index].getId()) {
            inst->mBattleMotions[index].incRefCount();
        } else {
            inst->mBattleMotions[index].setId((u32)packed);
            inst->mBattleMotions[index].setRefCount(1);
        }
    }
}

int getDeviceFileSize(const char* path){
    int sz = CDeviceFile::getFileSize(path, 1);
    if (sz < 0) sz = -1;
    return sz;
}

namespace ml {
template <> FixStr<64>::FixStr();
}

// Size of the file a packed id stands for, -1 when there is no path for it or no such
// file.
int cf::CfRes::getResFileSize(u32 packed) {
    int ret = -1;
    ml::FixStr<64> str;
    if (formatToken(str, packed, 1, 1) != 0) {
        ret = getDeviceFileSize(str);
    }
    return ret;
}

// Copies a file out of the work cache when it is there by the same name. Returns 1 when
// the entry has been filled that way.
int cf::CfRes::readFromCache(void* buffer, u32 packed, const char* path, int size, ResInfoEntry* entry) {
    int count = CWorkSystemCache::getItemCount();
    if (count > 0) {
        const char* filePtr = ml::CPathUtil::getFilePtrFromPath(path);
        ml::FixStr<64> str;
        stripExtension(str, filePtr);
        for (int i = 0; i < count; i++) {
            u32 fileSize;
            u8* data;
            const char* name;
            if (CWorkSystemCache::getItem(i, &data, &name, &fileSize) &&
                isStringEqual(str.mString, name)) {
                entry->startRead(packed, nullptr, buffer, size);
                entry->setReading();
                entry->onRelease();
                memcpy(buffer, data, size);
                DCFlushRange(buffer, size);
                entry->setLoaded();
                entry->onLoaded();
                return 1;
            }
        }
    }
    return 0;
}

#pragma dont_inline reset  // noinline-ok: closes the block above

// Copy src into dest without the file extension; false when it has none.
bool stripExtension(ml::FixStr<64>& dest, const char* src) {
    dest = src;
    return ml::CPathUtil::removeExt(dest);
}

bool isStringEqual(const char* s1, const char* s2) {
    return strcmp(s1, s2) == 0;
}

bool cf::CfGameManager::isEventRunning() {
    return (gmGameFlags & GAME_FLAG_EVENT) != 0;
}

bool cf::CfGameManager::isEventStarted() {
    return (gmGameFlags & GAME_FLAG_EVENT_STARTED) != 0;
}

bool ResInfoEntry::isLoaded() {
    return mInfo->isLoaded(this);
}
void* ResInfoEntry::getResourceBase(int pcNo) {
    return mInfo->getResourceBase(this, pcNo);
}

u32 getTagKind(u32 packed) { return (packed >> 27) & 0x1F; }

#pragma dont_inline on  // noinline-ok: retail calls every small function of this stretch out of line
// Starts to read a file into `buffer`, or takes it from the work cache. Returns 1 when that
// has succeeded, 0 on failure.
int cf::CfRes::readFile(void* buffer, u32 packed, const char* path, ResInfoEntry* entry, int priority) {
    int result = 0;
    int size = getDeviceFileSize(path);
    if (size < 0) {
        return 0;
    }
    if (readFromCache(buffer, packed, path, size, entry) != 0) {
        return 1;
    }
    CFileHandle* handle = CDeviceFile::readFileToBuffer(
        buffer, path, this, 0, 0);
    if (handle != nullptr) {
        if (priority != PRIORITY_NORMAL) {
            CDeviceFile::tryUpdateJobPriority(handle, priority);
        }
        entry->startRead(packed, handle, buffer, size);
        entry->setReading();
        entry->onRelease();
        result = 1;
    }
    return result;
}

int cf::CfRes::readResFile(void* buffer, u32 packed, ResInfoEntry* entry, int priority) {
    int ret = 0;
    ml::FixStr<64> str;
    if (formatToken(str, packed, 1, 1) != 0) {
        ret = readFile(buffer, packed, str, entry, priority);
    }
    return ret;
}

ResInfoEntry* cf::CfRes::findEntry(int packed, int start, int end, int stride, int offset) {
    ResInfoEntry* result = nullptr;
    if (packed != 0) {
        ResInfoEntry* entry;
        for (int count = end - start, step = 0; count > 0; --count) {
            int inRange = 0;
            u32 entryNo = (u32)(offset + step);
            if (entryNo <= ResInfoTable::ENTRY_COUNT - 1) {
                inRange = 1;
            }
            if (inRange != 0) {
                entry = &mTable.entries[entryNo];
            } else {
                entry = nullptr;
            }
            if (entry->mResId == packed) {
                return entry;
            }
            step += stride;
        }
    }
    return result;
}

// A file has been read: finds the entry that was waiting for it. Returns whether there
// was one.
bool cf::CfRes::onFileEventDone(CEventFile* evt, u32 file) {
    if (file != 0) {
        ResInfoEntry* table = mTable.entries + 3;
        int n = 0x7f;
        for (u32 idx = 3; n > 0; idx++, n--) {
            ResInfoEntry* entry = (idx < 0x82 && idx <= 0x81) ? table : nullptr;
            if ((u32)entry->mFile == file) {
                if (evt->mResult == CBM_DONE) {
                    entry->mFlags = (entry->mFlags & ~(ResInfoEntry::RES_READING | ResInfoEntry::RES_COPYING | ResInfoEntry::RES_CANCELLED)) |
                                    ResInfoEntry::RES_LOADED;
                    entry->mFile = nullptr;
                    if (entry->mInfo != nullptr) {
                        entry->mInfo->onLoaded(entry);
                    }
                } else {
                    entry->mFlags = (entry->mFlags & ~(ResInfoEntry::RES_READING | ResInfoEntry::RES_LOADED | ResInfoEntry::RES_COPYING |
                                                        ResInfoEntry::RES_CANCELLED));
                    entry->mFile = nullptr;
                }
                return 1;
            }
            table++;
        }
    }
    return 0;
}

int cf::CfRes::findResState(u32 packed) {
    int result = -1;
    ResInfoEntry* r = findEntry(packed, 0, ResInfoTable::ENTRY_COUNT, 1, 0);
    if (r) {
        CFileHandle* none = nullptr;
        result = r->mFile == none;
    }
    return result;
}

// Whether it is an "mn" file without second and third number: one with motions only, not part of an NPC.
bool isPackedMarker(u32 packed) {
    u32 bits = getTagKind(packed);
    int mid = (int)getTagId2(packed);
    int low = (int)getTagId3(packed);
    return bits == RES_KIND_MOTION_NPC && mid == 0 && low == 0;
}

u32 getTagId3(u32 packed) { return packed & 0x3FF; }

void* cf::CfRes::getResData(u32 packed, int* outState) {
    void* result = nullptr;
    *outState = -1;
    if (packed == 0) {
        return nullptr;
    }
    u32 kind = getTagKind(packed);
    bool isMotionOnly = isPackedMarker(packed);
    // These kinds are parts of an enemy or NPC: look for its archive.
    int isOfCharacter = 1;
    switch (kind) {
    case RES_KIND_MODEL_ENE:
    case RES_KIND_MOTION_ENE:
    case RES_KIND_EFFECT_ENE:
    case RES_KIND_SOUND_ENE:
        packed = packShift27(packed, RES_KIND_MODEL_ENE);
        break;
    case RES_KIND_MODEL_NPC:
    case RES_KIND_MOTION_NPC:
    case RES_KIND_EFFECT_NPC:
    case RES_KIND_SOUND_NPC:
        if (!isMotionOnly) {
            packed = packShift27(packed, RES_KIND_MODEL_NPC);
        }
        break;
    default:
        isOfCharacter = 0;
        break;
    }
    ResInfoEntry* entry = findEntry(packed, 0, ResInfoTable::ENTRY_COUNT, 1, 0);
    if (entry != nullptr) {
        CFileHandle* none = nullptr;
        int isRead = entry->mFile == none;
        *outState = isRead;
        if (isOfCharacter != 0 && isRead == 1) {
            switch (kind) {
            case RES_KIND_MODEL_NPC:
            case RES_KIND_MODEL_ENE:
                result = entry->getModelData();
                break;
            case RES_KIND_MOTION_NPC:
            case RES_KIND_MOTION_ENE:
                if (isMotionOnly) {
                    result = entry->getResourceBase(0);
                } else {
                    result = entry->getMotionData();
                }
                break;
            case RES_KIND_EFFECT_ENE:
            case RES_KIND_EFFECT_NPC:
                result = entry->getEffectData();
                break;
            case RES_KIND_SOUND_ENE:
            case RES_KIND_SOUND_NPC:
                result = entry->getSoundData();
                break;
            }
        } else {
            result = entry->getResourceBase(getTagId1(packed));
        }
    }
    return result;
}

enum { PC_PART_OWN_ENTRY = 9 }; // name-guess: a model of a player character that does not go into the row of the character

// The files of a player character go into the buffers of its slot. For the others: takes a free entry, gets memory
// from the preload cache or the first heap with room, and starts the read.
int cf::CfRes::loadOrPreload(u32 packed, int isPreload, int priority) {
    int result = 0;
    u32 entryNo;
    u32 row;

    if (packed == 0) {
        return 0;
    }
    if (cf::CfGameManager::isSceneStopped()) {
        return 0;
    }
    CfRes_clearPauseFlags(PAUSE_FLAG_LOW_MEMORY);
    ResInfoTable* table = getTable();
    u32 kind = getTagKind(packed);
    getTagId2(packed);
    u32 part = getTagId3(packed);
    int needsEntry = 0;
    bool isMotionOnly = isPackedMarker(packed);
    bool isEventStarted = cf::CfGameManager::isEventStarted();

    switch (kind) {
    case RES_KIND_MODEL_PC: {
        int slot = -1;
        if (part != PC_PART_OWN_ENTRY) {
            slot = acquirePcSlot(getTagId1(packed), 1, isPreload);
        }
        if (part == PC_PART_OWN_ENTRY || slot < 0) {
            needsEntry = 1;
        } else {
            result = tryLoadPcFile(slot, packed,
                                            isPreload != 0 ? PRIORITY_NORMAL : PRIORITY_LOW) != 0;
        }
        break;
    }
    case RES_KIND_MODEL_WEAPON: {
        int state;
        tryGetResData(packed, &state);
        if (state != -1) {
            return 1;
        }
        needsEntry = 1;
        break;
    }
    case RES_KIND_MODEL_OBJ:
        needsEntry = 1;
        break;
    case RES_KIND_MODEL_ENE:
    case RES_KIND_MOTION_ENE:
    case RES_KIND_EFFECT_ENE:
    case RES_KIND_SOUND_ENE:
        packed = packShift27(packed, RES_KIND_MODEL_ENE);
        needsEntry = 1;
        break;
    case RES_KIND_MODEL_NPC:
    case RES_KIND_MOTION_NPC:
    case RES_KIND_EFFECT_NPC:
    case RES_KIND_SOUND_NPC:
        if (!isMotionOnly) {
            packed = packShift27(packed, RES_KIND_MODEL_NPC);
            needsEntry = 1;
        }
        break;
    case RES_KIND_MOTION_WEAPON:
        if (isPreload != 0) {
            isMotionOnly = true;
        }
        break;
    }

    if (isPreload != 0 && table->findFieldOrPreload(packed, &entryNo, &row)) {
        return 1;
    }
    if (needsEntry != 0 || isMotionOnly) {
        ResInfoEntry* entry;
        int size = getPackedFileSize(packed);
        if (isPreload != 0) {
            entry = tryGetPreloadMapEntry();
            entry->cancelPendingRead();
            if (!entry->isEmpty()) {
                entry->clear();
            }
            if (!table->findPreloadById(packed, &entryNo, &row)) {
                // These need room for a header.
                int need = size;
                if (kind == RES_KIND_MODEL_ENE || kind == RES_KIND_MODEL_NPC || kind == RES_KIND_SOUND_NPC) {
                    need += 0x3800;
                }
                // Tries only. From here on: whether the heap of the resources has to do.
                isMotionOnly = KyoshinHeap::allocPreload(-((need + 0x7ff) & ~0x7FF), 1) == nullptr;
            }
        }

        if (isPreload != 0) {
            entry = table->findPreloadEntry(packed, &entryNo, &row);
        } else {
            entry = table->findFieldEntry(packed, &entryNo, &row);
        }
        if (entry != nullptr) {
            if (entry->getResourceBase(0) == nullptr) {
                if (size > 0) {
                    u32 rounded;
                    void* buf;
                    if (isPreload != 0) {
                        if (kind == RES_KIND_MODEL_ENE || kind == RES_KIND_MODEL_NPC || kind == RES_KIND_SOUND_NPC) {
                            size += 0x3800;
                        }
                        rounded = (size + 0x7ff) & ~0x7FF;
                        if (isMotionOnly) {
                            buf = KyoshinHeap::allocRes(rounded);
                            if (buf == nullptr) {
                                // The cache is full: try MEM2, MEM1 and the heap of the
                                // scene.
                                table->orFlags(ResInfoTable::TABLE_NO_ROOM);
                                if (isEventStarted) {
                                    for (int h = 0; h < 3; h++) {
                                        u32 handle;
                                        if (h == 0) {
                                            handle = (u32)mtl::MemManager::getHandleMEM2();
                                        } else if (h == 1) {
                                            handle = (u32)mtl::MemManager::getHandleMEM1();
                                        } else if (h == 2) {
                                            handle = CfRes_getGameScene()->getBaseHandle();
                                        }
                                        if (rounded <= mtl::MemManager::getMaxAllocSize(handle)) {
                                            if (h == 0) {
                                                buf = mtl::MemManager::allocate_tail(handle, rounded, 0x20);
                                            } else {
                                                buf = mtl::MemManager::allocate_head(handle, rounded, 0x20);
                                            }
                                            if (buf != nullptr) {
                                                entry->orFlags(ResInfoEntry::RES_HEAP_BUFFER);
                                                break;
                                            }
                                        }
                                    }
                                    if (buf == nullptr) {
                                        return 0;
                                    }
                                } else {
                                    return 0;
                                }
                            }
                            if (buf != nullptr) {
                                if (isEventStarted) {
                                    entry->orFlags(ResInfoEntry::RES_EVENT_PRELOADED);
                                } else {
                                    entry->orFlags(ResInfoEntry::RES_PRELOADED);
                                }
                                entry->mEventId = CfRes_getPreloadedEvent();
                            }
                        } else {
                            buf = KyoshinHeap::allocPreload(-(int)rounded, 0);
                        }
                        priority = PRIORITY_NORMAL;
                    } else {
                        // Whole blocks, see RES_UNIT_SIZE in KyoshinHeap.cpp.
                        int blocks = size / 0xBD000;
                        if (size % 0xBD000 != 0) {
                            blocks++;
                        }
                        rounded = blocks * 0xBD000;
                        buf = KyoshinHeap::allocRes(rounded);
                        if (buf == nullptr) {
                            CfRes_setPauseFlags(PAUSE_FLAG_LOW_MEMORY);
                        }
                    }
                    if (buf != nullptr) {
                        entry->attachData(static_cast<u32*>(buf), rounded);
                        if (KyoshinHeap::containsRes(buf) != 0) {
                            KyoshinHeap::setResInfo(buf, 0, packed);
                        } else if (KyoshinHeap::containsPreload(buf) != 0) {
                            KyoshinHeap::setPreloadInfo(buf, 0, packed);
                        }
                        result = tryLoadEneNpcFile(row, packed, priority) != 0;
                    } else {
                        table->orFlags(ResInfoTable::TABLE_NO_ROOM);
                    }
                }
            } else {
                // Loaded already.
                if (isPreload != 0) {
                    entry->mEventId = CfRes_getPreloadedEvent();
                } else if (entry->getKindFlags() == cf::CfObject::KIND_ENE && !entry->checkMask(ResInfoEntry::RES_SOUND_BOUND)) {
                    entry->isLoaded();
                }
                result = 1;
            }
        } else if (isPreload == 0) {
            CfRes_setPauseFlags(PAUSE_FLAG_LOW_MEMORY);
        }
    }
    return result;
}

u32 CfRes_getEventFile(CEventFile* file);
bool cf::CfRes::OnFileEvent(CEventFile* ev) {
    return onFileEventDone(ev, CfRes_getEventFile(ev));
}

inline u32 CfRes_getEventFile(CEventFile* file) { return (u32)file->mFileHandle; }

// Reads file `packed` (a packed id) of player character `pc`; the kind of the id says which
// entry holds it.
int cf::CfRes::loadPcFile(int pc, int packed, int priority) {
    if (packed == 0) {
        return packed;
    }
    u32 bits = getTagKind(packed);
    u32 low = getTagId3(packed);
    int type;
    if (bits == RES_KIND_MODEL_PC) {
        type = (int)CfRes_getTagId3(packed);
    } else if (bits == RES_KIND_MOTION_PC) {
        if (low == 0xa) {
            type = ResInfoTable::PC_FILE_BATTLE_MOTION;
        } else {
            type = ResInfoTable::PC_FILE_MOTION;
        }
    } else if (bits == RES_KIND_MOTION_NPC) {
        return 0;
    } else if (bits == RES_KIND_MODEL_WEAPON) {
        type = ResInfoTable::PC_FILE_WEAPON;
    } else if (bits == RES_KIND_MOTION_WEAPON) {
        type = ResInfoTable::PC_FILE_WEAPON_MOTION;
    } else if (bits == RES_KIND_EFFECT_PC) {
        type = ResInfoTable::PC_FILE_EFFECT;
    } else if (bits == RES_KIND_SOUND_PC) {
        type = ResInfoTable::PC_FILE_SOUND;
    } else {
        return 0;
    }
    return loadPcEntry(pc, packed, type, priority);
}

inline u32 CfRes_getTagId3(u32 packed) { return packed & 0x3FF; }

// Makes entry (pc, type) hold packed id `packed`: nothing to do when it does already, else drops
// the old file and starts to read the new one. Returns the id, 0 on failure.
int cf::CfRes::loadPcEntry(int pc, int packed, int type, int priority) {
    if (packed == 0) {
        return packed;
    }
    if (pc < 0) {
        return 0;
    }
    ResInfoEntry* entry = mTable.getPcEntry(pc, type);
    if (entry->isResource(packed)) {
        if (entry->isLoaded()) {
            if (type == ResInfoTable::PC_FILE_SOUND || type == ResInfoTable::PC_FILE_EFFECT) {
                entry->onLoaded();
            }
        }
        return packed;
    }
    if (entry->mResId != 0) {
        entry->releaseEffectData(true);
    }
    entry->cancelPendingRead();
    void* buffer = entry->getResourceBase(getTagId1(packed));
    if (buffer == nullptr) {
        ml::FixStr<64> str;
        formatToken(str, packed, 0, 0);
        return 0;
    }
    int result = readResFile(buffer, packed, entry, priority);
    if (type == ResInfoTable::PC_FILE_WEAPON_MOTION && result == 0) {
        return 0;
    }
    if (result == 0) {
        packed = 0;
    }
    return packed;
}

// Reads file `packed` into entry `index` of the enemies and NPCs, when it is of a kind that can be there.
int cf::CfRes::loadEneNpcFile(int index, int packed, int priority) {
    if (packed == 0) {
        return packed;
    }
    if (index < 0) {
        return 0;
    }
    u32 bits = getTagKind(packed);
    int type;
    if (bits == RES_KIND_MODEL_NPC || bits == RES_KIND_MODEL_ENE) {
        type = 0;
    } else if (bits == RES_KIND_MOTION_PC || bits == RES_KIND_MOTION_NPC) {
        type = 0;
    } else if (bits == RES_KIND_MODEL_WEAPON || bits == RES_KIND_MODEL_OBJ) {
        type = 0;
    } else if (bits == RES_KIND_MODEL_PC) {
        type = 0;
    } else if (bits == RES_KIND_MOTION_WEAPON) {
        type = 0;
    } else {
        return 0;
    }
    return loadEneNpcEntry(index, packed, type, priority);
}

// Drops file `packed` when entry `index` still holds it. The third number 99 makes an id that no request
// asks for.
void cf::CfRes::dropEneNpcFile(int index, u32 packed) {
    if (packed == 0) {
        return;
    }
    ResInfoEntry* entry = mTable.getEneNpcEntry(index, 0);
    if (entry == nullptr) {
        return;
    }
    if (!entry->isResource(packed)) {
        return;
    }
    if (entry->mResId != 0) {
        entry->releaseEffectData(true);
    }
    entry->cancelPendingRead();
    u32 kind, number1, number2, number3;
    unpackToken(packed, &kind, &number1, &number2, &number3);
    entry->mResId = packFourFields(kind, number1, number2, 99);
}

// Like loadPcEntry, for the enemies and NPCs.
int cf::CfRes::loadEneNpcEntry(int index, int packed, int type, int priority) {
    if (packed == 0) {
        return packed;
    }
    ResInfoEntry* entry = mTable.getEneNpcEntry(index, type);
    if (entry->isResource(packed)) {
        if (entry->isLoaded()) {
            entry->onLoaded();
        }
        return packed;
    }
    if (entry->mResId != 0) {
        entry->releaseEffectData(true);
    }
    entry->cancelPendingRead();
    void* buffer = entry->getResourceBase(0);
    if (readResFile(buffer, packed, entry, priority) == 0) {
        packed = 0;
    }
    return packed;
}

// Reads the archive of a map. The entry of the map itself waits until CfObjectMap has unpacked it.
int cf::CfRes::loadMap(int mapId, int areaId, int priority) {
    ResInfoEntry* preloadEntry;
    int v = loadPreloadMap(mapId, areaId, priority);
    ResInfoEntry* mapEntry = mTable.getMapEntry();
    preloadEntry = mTable.getPreloadMapEntry();
    if (v != 0 && preloadEntry->getSize() != 0) {
        u32 size = preloadEntry->getSize();
        void* buffer = mapEntry->getResourceBase(0);
        mapEntry->startRead(v, nullptr, buffer, size);
        mapEntry->setCopying();
    }
    return v;
}

// Read the preload archive of a map, into KyoshinHeap's preload buffer when
// that is free. Returns the packed id, 0 when nothing could be read.
int cf::CfRes::loadPreloadMap(int mapId, int areaId, int priority) {
    int result = (int)packMapToken(mapId, areaId);
    ResInfoEntry* slot = mTable.getPreloadMapEntry();
    if (result == 0) {
        return result;
    }
    if (slot->isResource(result)) {
        return result;
    }
    slot->cancelPendingRead();
    void* buffer = slot->getResourceBase(0);
    if (buffer == nullptr) {
        buffer = KyoshinHeap::getPreloadBuffer();
        slot->mData = static_cast<u32*>(buffer);
    }
    if (readResFile(buffer, result, slot, priority) == 0) {
        result = 0;
    }
    return result;
}

// Read the id file of a map. Returns the packed id, 0 on failure.
int cf::CfRes::loadMapId(int mapId, int areaId, int priority) {
    u32 packed = packMapToken(mapId, areaId);
    ResInfoEntry* slot = mTable.getMapIdEntry();
    if (slot->isResource(packed)) {
        return packed;
    }
    slot->cancelPendingRead();
    void* buffer = slot->getResourceBase(0);
    ml::FixStr<64> str;
    if (formatToken(str, packed, 1, 1) != 0) {
        ml::FixStr<64> path;
        stripExtension(path, str);
        path += ".id";
        if (readFile(buffer, packed, path, slot, priority) == 0) {
            packed = 0;
        }
    } else {
        packed = 0;
    }
    return packed;
}

// Read the distant view of a map. Returns the packed id, 0 on failure.
int cf::CfRes::loadMapLod(void* buffer, int mapId, int areaId, int priority) {
    u32 packed = packMapToken(mapId, areaId);
    ResInfoEntry* slot = mTable.getMapLodEntry();
    if (slot->isResource(packed)) {
        return packed;
    }
    slot->cancelPendingRead();
    ml::FixStr<64> str;
    if (formatToken(str, packed, 1, 1) != 0) {
        ml::FixStr<64> path;
        stripExtension(path, str);
        path += ".lod";
        if (readFile(buffer, packed,
                          path, slot, priority) == 0) {
            packed = 0;
        }
    } else {
        packed = 0;
    }
    return packed;
}

// The objects of the map have been read: store the current map as the id of
// their entry.
void cf::CfRes::setMapObjLoaded(u32 size) {
    ResInfoEntry* p = mTable.getMapObjEntry();
    p->freeData(false, false, false);
    void* buffer = p->getResourceBase(0);
    if (buffer != nullptr) {
        u16 first;
        u16 second;
        cf::CfGameManager::getMapAndArea(&first, &second);
        u32 packed = packThreeFields(RES_KIND_MAP_OBJECTS, first, second);
        p->startRead(packed, nullptr, buffer, size);
        p->setLoaded();
    }
}

// Read the objects of a map unless the entry holds them already.
// Returns the packed id, 0 on failure.
int cf::CfRes::loadMapObj(int packed, int priority) {
    ResInfoEntry* slot = mTable.getMapObjEntry();
    if (packed == 0) {
        return packed;
    }
    if (slot->isResource((u32)packed)) {
        if (slot->isLoaded()) {
            slot->onLoaded();
        }
        return packed;
    }
    slot->cancelPendingRead();
    void* buffer = slot->getResourceBase(0);
    if (readResFile(buffer, (u32)packed, slot, priority) == 0) {
        packed = 0;
    }
    return packed;
}

// Read the bdat file of a map. Returns the packed id, 0 on failure.
int cf::CfRes::loadMapBdat(int mapId, int areaId, int priority) {
    int result = (int)packMapToken(mapId, areaId);
    ResInfoEntry* slot = mTable.getMapBdatEntry();
    if (slot->isResource(result)) {
        CfRes_setPauseFlags(PAUSE_FLAG_MAP_BDAT_LOADED);
        return result;
    }
    slot->cancelPendingRead();
    ml::FixStr<64> str;
    str.format("mapbdat/jp/bdat_ma%02d%02d.bin", mapId, areaId);
    void* buffer = slot->getResourceBase(0);
    if (readFile(buffer, result, str, slot, priority) == 0) {
        result = 0;
    }
    return result;
}

ResInfoEntry* ResInfoTable::getMapBdatEntry() { return &entries[ENTRY_MAP_BDAT]; }

// Read an effect file, like loadMapObj.
int cf::CfRes::loadEffect(int packed, int priority) {
    ResInfoEntry* slot = mTable.getEffectEntry();
    if (packed == 0) {
        return packed;
    }
    if (slot->isResource((u32)packed)) {
        if (slot->isLoaded()) {
            slot->onLoaded();
        }
        return packed;
    }
    slot->cancelPendingRead();
    void* buffer = slot->getResourceBase(0);
    if (readResFile(buffer, (u32)packed, slot, priority) == 0) {
        packed = 0;
    }
    return packed;
}

// Read a sound effect archive, the common one or that of the map. Returns the packed id, 0 on failure.
int cf::CfRes::loadSe(int packed, int priority) {
    u32 bits = getTagKind(packed);
    ResInfoEntry* slot = nullptr;
    if (bits == RES_KIND_SE_COMMON) {
        slot = mTable.getCommonSeEntry();
    } else if (bits == RES_KIND_SE_MAP) {
        slot = mTable.getMapSeEntry();
    }
    if (slot == nullptr || packed == 0) {
        return packed;
    }
    if (slot->isResource((u32)packed)) {
        if (slot->isLoaded()) {
            slot->onLoaded();
        }
        return packed;
    }
    slot->onRelease();
    slot->cancelPendingRead();
    void* buffer = slot->getResourceBase(0);
    if (readResFile(buffer, (u32)packed, slot, priority) == 0) {
        packed = 0;
    }
    return packed;
}

// Read the treasure box model, like loadMapObj.
int cf::CfRes::loadTbox(int packed, int priority) {
    ResInfoEntry* slot = mTable.getTboxEntry();
    if (packed == 0) {
        return packed;
    }
    if (slot->isResource((u32)packed)) {
        if (slot->isLoaded()) {
            slot->onLoaded();
        }
        return packed;
    }
    slot->cancelPendingRead();
    void* buffer = slot->getResourceBase(0);
    if (readResFile(buffer, (u32)packed, slot, priority) == 0) {
        packed = 0;
    }
    return packed;
}

void* findFileOfType(void* archive, int type, u32* outSize) {
    CfResArchive* table = static_cast<CfResArchive*>(archive);
    CfResArchiveFile* entries = table->entries;
    CfResArchiveFile* entry = entries;
    u8* result = nullptr;
    *outSize = 0;
    for (u32 i = 0; i < table->mCount; entry++, i++) {
        char name[0x20];
        strncpy(name, entry->name, 8);
        name[8] = '\0';
        u32 kind = getTagKind(parseTokenFile(name));
        if (type == ARCHIVE_FILE_MODEL) {
            if (kind >= RES_KIND_MODEL_PC && kind <= RES_KIND_MODEL_OBJ) {
                u32 offset = entries[i].mOffset;
                *outSize = entries[i].mSize;
                result = static_cast<u8*>(archive) + offset;
                break;
            }
        } else if (type == ARCHIVE_FILE_MOTION) {
            if (kind >= RES_KIND_MOTION_PC && kind <= RES_KIND_MOTION_WEAPON) {
                u32 offset = entries[i].mOffset;
                *outSize = entries[i].mSize;
                result = static_cast<u8*>(archive) + offset;
                break;
            }
        } else if (type == ARCHIVE_FILE_EFFECT) {
            if (kind >= RES_KIND_EFFECT_MAP && kind <= RES_KIND_EFFECT_NPC) {
                u32 offset = entries[i].mOffset;
                *outSize = entries[i].mSize;
                result = static_cast<u8*>(archive) + offset;
                break;
            }
        } else if (type == ARCHIVE_FILE_SOUND) {
            if (kind >= RES_KIND_SE_COMMON && kind <= RES_KIND_SOUND_NPC) {
                u32 offset = entries[i].mOffset;
                *outSize = entries[i].mSize;
                result = static_cast<u8*>(archive) + offset;
                break;
            }
        } else if (type == ARCHIVE_FILE_COLLISION) {
            if (kind == RES_KIND_COLLISION) {
                u32 offset = entries[i].mOffset;
                *outSize = entries[i].mSize;
                result = static_cast<u8*>(archive) + offset;
                break;
            }
        }
    }
    return result;
}

#pragma dont_inline reset  // noinline-ok: closes the block above

int CfResSlot::incRefCount() {
    return ++mRefCount;
}

int CfResSlot::decRefCount() {
    int v = (int)mRefCount;
    if (v > 0) {
        v--;
        mRefCount = (u32)v;
    }
    return (int)mRefCount;
}

int CfResSlot::incPreloadRefs() {
    return ++mPreloadRefs;
}

cf::CfResTask::CfResTask(CScn* scene) {
    gCfResInstance = &mRes;
    mRes.initArchiveTables(scene);
}

cf::CfResTask::~CfResTask() {}

void cf::CfResTask::Init() {}

void cf::CfResTask::Term() {
    mRes.mTable.resetAllEntries();
    mRes.destroyResList();
    gCfResScene = nullptr;
    gCfResManager = nullptr;
    gCfResInstance = nullptr;
}

void cf::CfResTask::Move() {}

cf::CfResTask* cf::CfResTask::create(CProcess* parent, CScn* scene) {
    CfResTask* task = new (CWorkThreadSystem::getWorkMem()) CfResTask(scene);
    gCfResManager = task;
    task->Regist(parent, false);
    return task;
}

void cf::CfResTask::Draw() {}

// Archive keys.
const char* gResKeyKyp = "KYP";
const char* gResKeyDap1 = "DAP1";
cf::CfResTask* gCfResManager;
cf::CfRes* gCfResInstance;
CScn* gCfResScene;
