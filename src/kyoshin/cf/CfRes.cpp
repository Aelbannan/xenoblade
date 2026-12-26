#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "monolib/util/MemManager.hpp"

#include <revolution/os/OSCache.h>
#include <new>

#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfSpawnRecord.hpp"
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

void cf::CfRes::tryUpdateHighGrid() {
    ResInfoTable* table = getTable();
    if (table) {
        table->updateHighGrid(true);
    }
}

void cf::CfRes::tryUpdateHighGridFiltered() {
    ResInfoTable* table = getTable();
    if (table) {
        table->updateHighGridFiltered(true);
    }
}

void cf::CfRes::tryReloadLoadedEntries() {
    ResInfoTable* table = getTable();
    if (table) {
        table->reloadLoadedEntries();
    }
}

void cf::CfRes::tryUpdateLowGrid(bool withPreloaded) {
    ResInfoTable* table = getTable();
    if (table) {
        table->updateLowGrid(withPreloaded);
    }
}

void cf::CfRes::tryUpdateFlaggedGrid() {
    ResInfoTable* table = getTable();
    if (table) {
        table->updateFlaggedGrid();
    }
}

void cf::CfRes::tryUpdateHighGridFlagged() {
    ResInfoTable* table = getTable();
    if (table) {
        table->updateHighGridFlagged();
    }
}

// File `index` of a "KYP" archive; *out is the resource kind its name stands for.
void* lookupStrTable(void* archive, int index, u32* out) {
    u8* result = nullptr;
    CfResArchive* table = static_cast<CfResArchive*>(archive);
    if (table != nullptr) {
        int same = strcmp(gResKeyKyp, table->mKey) == 0;
        if (same) {
            CfResArchiveFile* entry = &table->entries[index];
            *out = getTokenPrefix(entry->name);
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

// File `index` of a "DAP1" archive. *outType is the kind its first letters
// stand for (0 when unknown).
CtrlRemoteBuf* getArchiveEntry(CfResNameRec* archive, int index, u32* outType, u32* outPackedSize, u32* outSize) {
    CtrlRemoteBuf* result = nullptr;
    *outType = 0;
    *outPackedSize = 0;
    *outSize = 0;
    if (archive != nullptr) {
        int same = strcmp(gResKeyDap1, archive->mKey) == 0;
        if (same) {
            CfResExtRec* rec = CfRes_getExtRec(archive, index);
            result = reinterpret_cast<CtrlRemoteBuf*>(reinterpret_cast<u8*>(archive) + rec->mOffset);
            *outPackedSize = rec->mPackedSize;
            *outSize = rec->mSize;
            if (strncmp(result->mKind, "map", 3) == 0) {
                *outType = 1;
            } else if (strncmp(result->mKind, "mpf", 3) == 0) {
                *outType = 2;
            } else if (strncmp(result->mKind, "id", 2) == 0) {
                *outType = 3;
            } else if (strncmp(result->mKind, "lgt", 3) == 0) {
                *outType = 4;
            } else if (strncmp(result->mKind, "lgt", 3) == 0) {
                *outType = 4;
            } else if (strncmp(result->mKind, "kp", 2) == 0) {
                *outType = 6;
            } else if (strncmp(result->mKind, "occ", 3) == 0) {
                *outType = 5;
            } else if (strncmp(result->mKind, "bin", 3) == 0) {
                *outType = 7;
            }
        }
    }
    return result;
}

void unpackBuffer(void* dest, CtrlRemoteBuf* src, u32 packedSize) {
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

// First file of a kind in an archive, 0 when there is none; *out is its size.
void* findArchiveFile(void* archive, int type, u32* out) {
    void* ret = nullptr;
    *out = 0;
    if (cf::CfRes::getInstance() != nullptr) {
        cf::CfRes::getInstance();
        ret = lookupNameByType(archive, type, out);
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

// Not while a map is changing.
void cf::CfRes::runUpdatePipeline() {
    if (cf::CfGameManager::isEventBusy() || CfRes_isInRealtimeEvent() != 0) {
        return;
    }
    KyoshinHeap::hasPreloadWhole();
    tryUpdateHighGrid();
    tryUpdateHighGridFlagged();
    KyoshinHeap::getPreloadWhole();
}

bool cf::CfGameManager::isEventBusy() {
    return (gmGameFlags.mBits & GAME_MASK_EVENT_SCENE) != 0;
}

int CfRes_isInRealtimeEvent() {
    return (gmGameFlags.mBits & GAME_MASK_REALTIME_EVENT) != 0 ? 1 : 0;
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
int cf::CfRes::tryResolveByBits(s32 pc, u32 packed, u32 priority) {
    int ret = packed;
    if (getInstance() != nullptr) {
        ret = getInstance()->resolveTokenByBits(pc, packed, priority);
    }
    return ret;
}

u32 CfRes_getWeaponId(const CfSpawnRecord* rec) { return rec->mWeaponRes; }

// `packed` unchanged when there is no CfRes.
int cf::CfRes::tryResolveType0(int index, int packed, int priority) {
    int ret = packed;
    if (getInstance() != nullptr) {
        ret = getInstance()->resolveTokenType0(index, packed, priority);
    }
    return ret;
}

void cf::CfRes::tryReregisterSlot(int index, u32 packed) {
    if (getInstance() != nullptr) {
        getInstance()->reregisterTableEntry(index, packed);
    }
}

// 0 while a file of one of the seven player characters is being read.
bool cf::CfRes::isGridLoadIdle() {
    if (getInstance() != nullptr) {
        for (int row = 0; row < 7; row++) {
            for (int col = 1; col <= 6; col++) {
                ResInfoEntry* entry = tryGetPcEntry(row, col);
                if (entry != nullptr && entry->mFile != nullptr) {
                    return false;
                }
            }
        }
    }
    return true;
}

// -1 when there is no CfRes.
int cf::CfRes::lookupLocalIndex(u32 handle) {
    int r = -1;
    if (getInstance()) {
        r = getInstance()->isLocalResReady(handle);
    }
    return r;
}

void* cf::CfRes::tryResolveToken(u32 packed, int* out) {
    void* ret = nullptr;
    if (getInstance() != nullptr) {
        ret = getInstance()->resolveTokenEntry(packed, out);
    }
    return ret;
}

int cf::CfRes::tryDelegateLoad1(u32 packed, int op) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->delegateOp1(packed, op);
    }
    return ret;
}

int cf::CfRes::tryDelegateLoad0(int packed, int op) {
    int ret = 0;
    if (getInstance() != nullptr) {
        ret = getInstance()->delegateOp0((u32)packed, op);
    }
    return ret;
}

CFileHandle* readCommonArchive(void* buffer, const char* path, IWorkEvent* event) {
    return CDeviceFile::readCommonArchiveFile(buffer, path, event, 0, 0);
}

// Entry (id, a) of the high grid, null without a CfRes.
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

ResInfoEntry* ResInfoTable::getMapEntry() { return &entries[2]; }

ResInfoEntry* cf::CfRes::tryGetPreloadMapEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getPreloadMapEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getPreloadMapEntry() { return &entries[3]; }

ResInfoEntry* cf::CfRes::tryGetMapIdEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getMapIdEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getMapIdEntry() { return &entries[4]; }

ResInfoEntry* cf::CfRes::tryGetMapLodEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getMapLodEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getMapLodEntry() { return &entries[5]; }

ResInfoEntry* cf::CfRes::tryGetMapObjEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getMapObjEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getMapObjEntry() { return &entries[6]; }

ResInfoEntry* cf::CfRes::tryGetTboxEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getTboxEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getTboxEntry() { return &entries[11]; }

ResInfoEntry* cf::CfRes::tryGetEffectEntry() {
    if (getInstance() != nullptr) {
        return getInstance()->getEffectEntry();
    }
    return nullptr;
}

ResInfoEntry* ResInfoTable::getEffectEntry() { return &entries[9]; }

ResInfoEntry* ResInfoTable::getCommonSeEntry() { return &entries[10]; }

ResInfoEntry* ResInfoTable::getMapSeEntry() { return &entries[7]; }

// Clears the entries of character `arg`, or of all of them for -1.
void cf::CfRes::initArchiveTables(CScn* scene) {
    gCfResScene = scene;
    mTable.initWork();
    initResEntries(-1);
    initTblEntries(-1);
}

void cf::CfRes::destroyResList() { mTable.destroyResList(); }

void cf::CfRes::initResEntries(u32 index) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        if (index <= 6) {
            inst->mTable7[index].init();
        } else {
            for (u32 i = 0; i < 7; i++) {
                inst->mTable7[i].init();
            }
        }
    }
}

// Clears entry `index` of the second table, or all of its entries.
void cf::CfRes::initTblEntries(u32 index) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        if (index <= 2) {
            inst->mTable3[index].init();
        } else {
            for (u32 i = 0; i < 3; i++) {
                inst->mTable3[i].init();
            }
        }
    }
}

u32 CfResSlot::getHandle() { return mHandle; }

// Slot of the character with this handle, -1 when it has none.
int cf::CfRes::findResByHandle(int handle) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr && handle != 0) {
        for (u32 i = 0; i < 7; i++) {
            if (handle == inst->mTable7[i].getHandle()) {
                return (int)i;
            }
        }
    }
    return -1;
}

bool cf::CfRes::hasTblHandle(int handle) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        for (u32 i = 0; i < 3; i++) {
            if (handle != 0 && handle == inst->mTable3[i].getHandle()) {
                return true;
            }
        }
    }
    return false;
}

// Counts one more user of `handle`, in the slot that holds it or in a free one. Returns
// the slot, -1 when all are taken.
int cf::CfRes::registerTblHandle(int handle) {
    int result = -1;
    if (handle == 0) {
        return handle;
    }
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        for (u32 i = 0; i < 3; i++) {
            if (handle == inst->mTable3[i].getHandle()) {
                inst->mTable3[i].incRefCount();
                return (int)i;
            }
        }
        for (u32 i = 0; i < 3; i++) {
            if (inst->mTable3[i].getRefCount() == 0) {
                inst->mTable3[i].setHandle(handle);
                inst->mTable3[i].incRefCount();
                result = (int)i;
                break;
            }
        }
    }
    return result;
}

// Drops the references that were counted separately.
void cf::CfRes::rolloverResFields() {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        for (u32 i = 0; i < 7; i++) {
            u32 refs = inst->mTable7[i].getRefCount();
            u32 extraRefs = inst->mTable7[i].getExtraRefs();
            int diff = (int)refs - (int)extraRefs;
            if (diff < 0) {
                diff = 0;
            }
            inst->mTable7[i].setRefCount((u32)diff);
            inst->mTable7[i].clearExtraRefs();
        }
    }
}

// Slot of character `id`: the one it has already, its preferred one, or a free one.
int cf::CfRes::acquireSlot(int id, int incRef, int incCount) {
    u32 uid = (u32)id;
    int idx = -1;

    if (id == 0) {
        return -1;
    }
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        idx = findResByHandle(id);
        if (idx < 0) {
            // Ids 3 and 8 share a slot: take over the partner's slot unless the partner
            // is in the party.
            if (uid == 3) {
                if (!cf::CfGameManager::isActiveMember(8)) {
                    idx = findResByHandle(8);
                    if (idx >= 0) {
                        inst->mTable7[idx].clearRefCount();
                        inst->mTable7[idx].clearExtraRefs();
                        inst->mTable7[idx].setHandle(uid);
                        cfResNopValueSink(0);
                    }
                } else {
                    return -1;
                }
            } else if (uid == 8) {
                if (!cf::CfGameManager::isActiveMember(3)) {
                    idx = findResByHandle(3);
                    if (idx >= 0) {
                        inst->mTable7[idx].clearRefCount();
                        inst->mTable7[idx].clearExtraRefs();
                        inst->mTable7[idx].setHandle(uid);
                        cfResNopValueSink(0);
                    }
                } else {
                    return -1;
                }
            }
        }

        if (idx >= 0) {
            if (incRef != 0) {
                inst->mTable7[idx].incRefCount();
                if (incCount != 0) {
                    inst->mTable7[idx].incExtraRefs();
                }
            }
            return idx;
        }

        // The preferred slot, else any free one.
        if (uid <= 8) {
            u32 slot = uid - 1;
            if (uid == 8) {
                slot = 2;
            }
            if (inst->mTable7[slot].getRefCount() == 0) {
                inst->mTable7[slot].setHandle(uid);
                if (incRef != 0) {
                    inst->mTable7[slot].incRefCount();
                    if (incCount != 0) {
                        inst->mTable7[slot].incExtraRefs();
                    }
                }
                return (int)slot;
            }
        }
        if (uid >= 8) {
            u32 slot = 6;
            if (uid == 8) {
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
            if (inst->mTable7[slot].getRefCount() == 0) {
                inst->mTable7[slot].setHandle(uid);
                if (incRef != 0) {
                    inst->mTable7[slot].incRefCount();
                    if (incCount != 0) {
                        inst->mTable7[slot].incExtraRefs();
                    }
                }
                return (int)slot;
            }
        }
        for (u32 slot = 0; slot < 7; slot++) {
            if (inst->mTable7[slot].getRefCount() == 0) {
                inst->mTable7[slot].setHandle(uid);
                if (incRef != 0) {
                    inst->mTable7[slot].incRefCount();
                    if (incCount != 0) {
                        inst->mTable7[slot].incExtraRefs();
                    }
                }
                return (int)slot;
            }
        }
    }
    return idx;
}

void cf::CfRes::decTblRefByIdx(int idx) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr && idx >= 0) {
        inst->mTable3[idx].decRefCount();
    }
}

void cf::CfRes::decResRefByHandle(int handle) {
    if (handle > 0) {
        cf::CfRes* inst = getInstance();
        if (inst != nullptr) {
            for (u32 i = 0; i < 7; i++) {
                if (handle == inst->mTable7[i].getHandle()) {
                    inst->mTable7[i].decRefCount();
                    break;
                }
            }
        }
    }
}

// Does nothing with the value.
void cfResNopValueSink(u32 value) { (void)value; cf::CfRes::getInstance(); }

void CfRes_stub_63990() {}

void cf::CfRes::setTblHandle(int index, int handle) {
    cf::CfRes* inst = getInstance();
    if (inst != nullptr) {
        if ((u32)handle == inst->mTable3[index].getHandle()) {
            inst->mTable3[index].incRefCount();
        } else {
            inst->mTable3[index].setHandle((u32)handle);
            inst->mTable3[index].setRefCount(1);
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
int cf::CfRes::tryLoadFromCache(void* buffer, u32 packed, const char* path, int size, ResInfoEntry* entry) {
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
int cf::CfRes::dispatchArchiveRead(void* buffer, u32 packed, const char* path, ResInfoEntry* entry, int priority) {
    int result = 0;
    int size = getDeviceFileSize(path);
    if (size < 0) {
        return 0;
    }
    if (tryLoadFromCache(buffer, packed, path, size, entry) != 0) {
        return 1;
    }
    CFileHandle* handle = CDeviceFile::readCommonArchiveFile(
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

int cf::CfRes::buildPathAndRead(void* buffer, u32 packed, ResInfoEntry* entry, int priority) {
    int ret = 0;
    ml::FixStr<64> str;
    if (formatToken(str, packed, 1, 1) != 0) {
        ret = dispatchArchiveRead(buffer, packed, str, entry, priority);
    }
    return ret;
}

// The first entry of a table that holds packed id `value`. The search starts at `offset`
// and looks at every `stride`-th entry.
ResInfoEntry* cf::CfRes::scanTableById(int value, int start, int end, int stride, int offset) {
    ResInfoEntry* result = nullptr;
    if (value != 0) {
        ResInfoEntry* entry;
        for (int count = end - start, cur = 0; count > 0; --count) {
            int inRange = 0;
            u32 tableIdx = (u32)(offset + cur);
            if (tableIdx <= 0x81) {
                inRange = 1;
            }
            if (inRange != 0) {
                entry = &mTable.entries[tableIdx];
            } else {
                entry = nullptr;
            }
            if (entry->mResId == value) {
                return entry;
            }
            cur += stride;
        }
    }
    return result;
}

// A file has been read: finds the entry that was waiting for it. Returns whether there
// was one.
bool cf::CfRes::onFileEventDone(CEventFile* evt, u32 field) {
    if (field != 0) {
        ResInfoEntry* table = mTable.entries + 3;
        int n = 0x7f;
        for (u32 idx = 3; n > 0; idx++, n--) {
            ResInfoEntry* entry = (idx < 0x82 && idx <= 0x81) ? table : nullptr;
            if ((u32)entry->mFile == field) {
                if (evt->mResult == CBM_DONE) {
                    entry->mFlags = (entry->mFlags & 0xFFFFFFAEu) | 2;
                    entry->mFile = nullptr;
                    if (entry->mInfo != nullptr) {
                        entry->mInfo->onLoaded(entry);
                    }
                } else {
                    entry->mFlags = (entry->mFlags & 0xFFFFFFACu);
                    entry->mFile = nullptr;
                }
                return 1;
            }
            table++;
        }
    }
    return 0;
}

int cf::CfRes::isLocalResReady(u32 packed) {
    int result = -1;
    ResInfoEntry* r = scanTableById(packed, 0, 130, 1, 0);
    if (r) {
        CFileHandle* none = nullptr;
        result = r->mFile == none;
    }
    return result;
}

// True for an id of kind 8 without any index; it names a resource of its own.
bool isPackedMarker(u32 packed) {
    u32 bits = getTagKind(packed);
    int mid = (int)getTagId2(packed);
    int low = (int)getTagId3(packed);
    return bits == RES_KIND_MOTION_NPC && mid == 0 && low == 0;
}

u32 getTagId3(u32 packed) { return packed & 0x3FF; }

// Data of packed id `packed`, 0 when it is not loaded. *out tells whether its file has
// been read completely.
void* cf::CfRes::resolveTokenEntry(u32 packed, int* out) {
    void* result = nullptr;
    *out = -1;
    if (packed == 0) {
        return nullptr;
    }
    u32 bits = getTagKind(packed);
    bool vcflag = isPackedMarker(packed);
    // These kinds are parts of a character: look for the character itself.
    int special = 1;
    switch (bits) {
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
        if (!vcflag) {
            packed = packShift27(packed, RES_KIND_MODEL_NPC);
        }
        break;
    default:
        special = 0;
        break;
    }
    ResInfoEntry* entry = scanTableById(packed, 0, 0x82, 1, 0);
    if (entry != nullptr) {
        CFileHandle* none = nullptr;
        int done = entry->mFile == none;
        *out = done;
        if (special != 0 && done == 1) {
            switch (bits) {
            case RES_KIND_MODEL_NPC:
            case RES_KIND_MODEL_ENE:
                result = entry->getModelData();
                break;
            case RES_KIND_MOTION_NPC:
            case RES_KIND_MOTION_ENE:
                if (vcflag) {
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

// Loads the resource with a packed id: takes a free entry, gets memory from the preload
// cache or the first heap with room, and starts the read.
int cf::CfRes::dispatchLoad(u32 packed, int flag, int kind) {
    int result = 0;
    u32 out10;
    u32 outC;

    if (packed == 0) {
        return 0;
    }
    if (cf::CfGameManager::isSceneStopped()) {
        return 0;
    }
    CfRes_clearPauseFlags(PAUSE_FLAG_LOW_MEMORY);
    ResInfoTable* inst = getTable();
    u32 bits = getTagKind(packed);
    getTagId2(packed);
    u32 low = getTagId3(packed);
    int queued = 0;
    bool check = isPackedMarker(packed);
    bool e24bit = cf::CfGameManager::isEventStarted();

    switch (bits) {
    case RES_KIND_MODEL_PC: {
        int slot = -1;
        if (low != 9) {
            slot = acquireSlot(getTagId1(packed), 1, flag);
        }
        if (low == 9 || slot < 0) {
            queued = 1;
        } else {
            result = tryResolveByBits(slot, packed,
                                            flag != 0 ? PRIORITY_NORMAL : PRIORITY_LOW) != 0;
        }
        break;
    }
    case RES_KIND_MODEL_WEAPON: {
        int pending;
        tryResolveToken(packed, &pending);
        if (pending != -1) {
            return 1;
        }
        queued = 1;
        break;
    }
    case RES_KIND_MODEL_OBJ:
        queued = 1;
        break;
    case RES_KIND_MODEL_ENE:
    case RES_KIND_MOTION_ENE:
    case RES_KIND_EFFECT_ENE:
    case RES_KIND_SOUND_ENE:
        packed = packShift27(packed, RES_KIND_MODEL_ENE);
        queued = 1;
        break;
    case RES_KIND_MODEL_NPC:
    case RES_KIND_MOTION_NPC:
    case RES_KIND_EFFECT_NPC:
    case RES_KIND_SOUND_NPC:
        if (!check) {
            packed = packShift27(packed, RES_KIND_MODEL_NPC);
            queued = 1;
        }
        break;
    case RES_KIND_MOTION_WEAPON:
        if (flag != 0) {
            check = true;
        }
        break;
    }

    if (flag != 0 && inst->findResEntry(packed, &out10, &outC)) {
        return 1;
    }
    if (queued != 0 || check) {
        ResInfoEntry* entry;
        int size = getPackedFileSize(packed);
        if (flag != 0) {
            entry = tryGetPreloadMapEntry();
            entry->cancelPendingRead();
            if (!entry->isEmpty()) {
                entry->clear();
            }
            if (!inst->findHighEntryById(packed, &out10, &outC)) {
                // Kinds 3, 4 and 0x16 need room for a header.
                int need = size;
                if (bits == RES_KIND_MODEL_ENE || bits == RES_KIND_MODEL_NPC || bits == RES_KIND_SOUND_NPC) {
                    need += 0x3800;
                }
                check = KyoshinHeap::allocPreload(-((need + 0x7ff) & ~0x7FF), 1) == nullptr;
            }
        }

        if (flag != 0) {
            entry = inst->findHighEntry(packed, &out10, &outC);
        } else {
            entry = inst->findLowEntryOrMark(packed, &out10, &outC);
        }
        if (entry != nullptr) {
            if (entry->getResourceBase(0) == nullptr) {
                if (size > 0) {
                    u32 rounded;
                    void* buf;
                    if (flag != 0) {
                        if (bits == RES_KIND_MODEL_ENE || bits == RES_KIND_MODEL_NPC || bits == RES_KIND_SOUND_NPC) {
                            size += 0x3800;
                        }
                        rounded = (size + 0x7ff) & ~0x7FF;
                        if (check) {
                            buf = KyoshinHeap::allocRes(rounded);
                            if (buf == nullptr) {
                                // The cache is full: try MEM2, MEM1 and the heap of the
                                // scene.
                                inst->orFlags(2);
                                if (e24bit) {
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
                                if (e24bit) {
                                    entry->orFlags(ResInfoEntry::RES_EVENT_PRELOADED);
                                } else {
                                    entry->orFlags(ResInfoEntry::RES_PRELOADED);
                                }
                                entry->mEventId = CfRes_getPreloadedEvent();
                            }
                        } else {
                            buf = KyoshinHeap::allocPreload(-(int)rounded, 0);
                        }
                        kind = PRIORITY_NORMAL;
                    } else {
                        // Whole blocks of 0xBD000 bytes.
                        int gran = size / 0xBD000;
                        if (size % 0xBD000 != 0) {
                            gran++;
                        }
                        rounded = gran * 0xBD000;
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
                        result = tryResolveType0(outC, packed, kind) != 0;
                    } else {
                        inst->orFlags(2);
                    }
                }
            } else {
                // Loaded already.
                if (flag != 0) {
                    entry->mEventId = CfRes_getPreloadedEvent();
                } else if (entry->getInfoFlags() == 4 && !entry->checkMask(ResInfoEntry::RES_SOUND_BOUND)) {
                    entry->isLoaded();
                }
                result = 1;
            }
        } else if (flag == 0) {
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
int cf::CfRes::resolveTokenByBits(int pc, int packed, int priority) {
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
    return resolveGridToken(pc, packed, type, priority);
}

inline u32 CfRes_getTagId3(u32 packed) { return packed & 0x3FF; }

// Makes entry (pc, type) hold packed id `packed`: nothing to do when it does already, else drops
// the old file and starts to read the new one. Returns the id, 0 on failure.
int cf::CfRes::resolveGridToken(int pc, int packed, int type, int priority) {
    if (packed == 0) {
        return packed;
    }
    if (pc < 0) {
        return 0;
    }
    ResInfoEntry* entry = mTable.getPcEntry(pc, type);
    if (entry->isResource(packed)) {
        if (entry->isLoaded()) {
            if ((u32)(type - ResInfoTable::PC_FILE_SOUND) <= 1) {
                entry->onLoaded();
            }
        }
        return packed;
    }
    if (entry->mResId != 0) {
        entry->releaseCachedBase(true);
    }
    entry->cancelPendingRead();
    void* vc = entry->getResourceBase(getTagId1(packed));
    if (vc == nullptr) {
        ml::FixStr<64> str;
        formatToken(str, packed, 0, 0);
        return 0;
    }
    int result = buildPathAndRead(vc, packed, entry, priority);
    if (type == ResInfoTable::PC_FILE_WEAPON_MOTION && result == 0) {
        return 0;
    }
    if (result == 0) {
        packed = 0;
    }
    return packed;
}

// Entry `index` of the enemies and NPCs holds packed id `packed`, when it is of a kind they have.
int cf::CfRes::resolveTokenType0(int index, int packed, int priority) {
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
    return resolveTableToken(index, packed, type, priority);
}

// Marks the resource of entry `index` as replaced when it is still `packed`.
void cf::CfRes::reregisterTableEntry(int index, u32 packed) {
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
        entry->releaseCachedBase(true);
    }
    entry->cancelPendingRead();
    u32 kind, number1, number2, number3;
    unpackToken(packed, &kind, &number1, &number2, &number3);
    entry->mResId = packFourFields(kind, number1, number2, 99);
}

// Like resolveGridToken, for the enemies and NPCs.
int cf::CfRes::resolveTableToken(int index, int packed, int type, int priority) {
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
        entry->releaseCachedBase(true);
    }
    entry->cancelPendingRead();
    void* vc = entry->getResourceBase(0);
    if (buildPathAndRead(vc, packed, entry, priority) == 0) {
        packed = 0;
    }
    return packed;
}

// Read the preload archive of a map and link it into the record of the
// resource table.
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
    void* vc = slot->getResourceBase(0);
    if (vc == nullptr) {
        vc = KyoshinHeap::getPreloadBuffer();
        slot->mData = static_cast<u32*>(vc);
    }
    if (buildPathAndRead(vc, result, slot, priority) == 0) {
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
    void* vc = slot->getResourceBase(0);
    ml::FixStr<64> str;
    if (formatToken(str, packed, 1, 1) != 0) {
        ml::FixStr<64> path;
        stripExtension(path, str);
        path += ".id";
        if (dispatchArchiveRead(vc, packed, path, slot, priority) == 0) {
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
        if (dispatchArchiveRead(buffer, packed,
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
    p->update(false, false, false);
    void* vc = p->getResourceBase(0);
    if (vc != nullptr) {
        u16 first;
        u16 second;
        cf::CfGameManager::getMapAndArea(&first, &second);
        u32 packed = packThreeFields(RES_KIND_MAP_OBJECTS, first, second);
        p->startRead(packed, nullptr, vc, size);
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
    void* vc = slot->getResourceBase(0);
    if (buildPathAndRead(vc, (u32)packed, slot, priority) == 0) {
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
    void* vc = slot->getResourceBase(0);
    if (dispatchArchiveRead(vc, result, str, slot, priority) == 0) {
        result = 0;
    }
    return result;
}

ResInfoEntry* ResInfoTable::getMapBdatEntry() { return &entries[8]; }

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
    void* vc = slot->getResourceBase(0);
    if (buildPathAndRead(vc, (u32)packed, slot, priority) == 0) {
        packed = 0;
    }
    return packed;
}

// Read a sound effect archive: kind 0x12 the common one, kind 0x13 that of
// the map. Returns the packed id, 0 on failure.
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
    void* vc = slot->getResourceBase(0);
    if (buildPathAndRead(vc, (u32)packed, slot, priority) == 0) {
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
    void* vc = slot->getResourceBase(0);
    if (buildPathAndRead(vc, (u32)packed, slot, priority) == 0) {
        packed = 0;
    }
    return packed;
}

void* lookupNameByType(void* archive, int type, u32* out) {
    CfResArchive* table = static_cast<CfResArchive*>(archive);
    CfResArchiveFile* entries = table->entries;
    CfResArchiveFile* entry = entries;
    u8* result = nullptr;
    *out = 0;
    for (u32 i = 0; i < table->mCount; entry++, i++) {
        char name[0x20];
        strncpy(name, entry->name, 8);
        name[8] = '\0';
        u32 bits = getTagKind(parseTokenFile(name));
        if (type == 0) {
            if (bits >= 2 && bits <= 6) {
                u32 offset = entries[i].mOffset;
                *out = entries[i].mSize;
                result = static_cast<u8*>(archive) + offset;
                break;
            }
        } else if (type == 1) {
            if (bits >= 7 && bits <= 11) {
                u32 offset = entries[i].mOffset;
                *out = entries[i].mSize;
                result = static_cast<u8*>(archive) + offset;
                break;
            }
        } else if (type == 2) {
            if (bits >= 0xc && bits <= 0x11) {
                u32 offset = entries[i].mOffset;
                *out = entries[i].mSize;
                result = static_cast<u8*>(archive) + offset;
                break;
            }
        } else if (type == 4) {
            if (bits >= 0x12 && bits <= 0x16) {
                u32 offset = entries[i].mOffset;
                *out = entries[i].mSize;
                result = static_cast<u8*>(archive) + offset;
                break;
            }
        } else if (type == 3) {
            if (bits == 0x1e) {
                u32 offset = entries[i].mOffset;
                *out = entries[i].mSize;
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

int CfResSlot::incExtraRefs() {
    return ++mExtraRefs;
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
