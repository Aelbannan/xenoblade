#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "monolib/util/MemManager.hpp"

#include <revolution/os/OSCache.h>
#include <new>

#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfSpawnRecord.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/work/CEventFile.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

// Header of a ring record: a word with key, argument count and command, then a
// data word. The arguments follow.
struct CfResRingHeader {
    union {
        struct {
            u32 key : 8;
            u32 count : 4;
            u32 marked : 1;
            u32 pad : 3;
            u32 halfword : 16;
        };
        u32 raw;
    };
    u32 data;

    CfResRingHeader() {
        count = 0;
    }
};

// Append a record behind the last one. 0 when the ring has no room for it.
int CfResBuffer::pushRec(u8 byte1, u32 halfword, u32 dataVal, const u32* src, int count) {
    if (field_404 + count + sizeof(CfResRingHeader) / sizeof(u32) >= sizeof(buffer) / sizeof(u32)) {
        return 0;
    }

    CfResRingHeader rec;
    rec.data = dataVal;
    rec.key = byte1;
    rec.halfword = halfword;
    rec.marked = 0;
    rec.count = count;

    buffer[(field_400 + field_404) & 0xFF] = rec.raw;
    field_404 = field_404 + 1;
    buffer[(field_400 + field_404) & 0xFF] = rec.data;
    field_404 = field_404 + 1;

    for (unsigned int j = 0; j < (unsigned int)count; j++) {
        buffer[(field_400 + field_404) & 0xFF] = src[j];
        field_404 = field_404 + 1;
    }
    return 1;
}

// Put a record in front of the first one, so that it is read next.
int CfResBuffer::pushBackwards(u8 byte1, u32 halfword, u32 dataVal, const u32* src, int count) {
    if (field_404 + count + sizeof(CfResRingHeader) / sizeof(u32) >= sizeof(buffer) / sizeof(u32)) {
        return 0;
    }
    int total = count + 2;

    field_400 = (field_400 - total) & 0xFF;

    CfResRingHeader rec;
    rec.data = dataVal;
    rec.key = byte1;
    rec.halfword = halfword;
    rec.marked = 0;
    rec.count = count;

    unsigned int off = 0;
    buffer[(field_400 + off) & 0xFF] = rec.raw;
    off++;
    buffer[(field_400 + off) & 0xFF] = rec.data;
    off++;

    for (unsigned int i = 0; i < (unsigned int)count; i++) {
        buffer[(field_400 + off) & 0xFF] = src[i];
        off++;
    }

    field_404 = field_404 + total;
    return 1;
}

// Take the first record out. 0 when the ring is empty.
int CfResBuffer::popRecord(u32* headerOut, u32* dataOut) {
    headerOut[1] = 0;
    headerOut[0] = headerOut[0] & 0x000F0000;
    if (field_404 == 0) {
        return 0;
    }
    u32 i = 0;
    headerOut[0] = buffer[field_400];
    field_400 = (field_400 + 1) & 0xFF;
    field_404 = field_404 - 1;
    headerOut[1] = buffer[field_400];
    field_400 = (field_400 + 1) & 0xFF;
    field_404 = field_404 - 1;
    while (i < ((headerOut[0] >> 20) & 0xF)) {
        dataOut[i] = buffer[field_400];
        field_400 = (field_400 + 1) & 0xFF;
        field_404 = field_404 - 1;
        i++;
    }
    return 1;
}

// Take the two header words of the first record out.
inline void CfResBuffer::popHeader(CfResRingHeader* header) {
    header->raw = buffer[field_400];
    field_400 = (field_400 + 1) & 0xFF;
    field_404 = field_404 - 1;
    header->data = buffer[field_400];
    field_400 = (field_400 + 1) & 0xFF;
    field_404 = field_404 - 1;
}

bool CfResBuffer::markKey(u32 mode) {
    bool found = false;
    u32 count;
    u32 saved400 = field_400;
    u32 saved404 = field_404;
    while (field_404 != 0) {
        u32 oldIdx = field_400;
        CfResRingHeader pr;
        popHeader(&pr);
        if (pr.key == mode) {
            buffer[oldIdx] |= 0x00080000;
            found = true;
        }
        count = pr.count;
        for (u32 i = 0; i < count; i++) {
            field_400 = (field_400 + 1) & 0xFF;
            field_404 = field_404 - 1;
        }
    }
    field_400 = saved400;
    field_404 = saved404;
    return found;
}

bool CfResBuffer::findKey(u32 mode) {
    bool found = false;
    u32 count;
    u32 saved400 = field_400;
    u32 saved404 = field_404;
    while (field_404 != 0) {
        CfResRingHeader pr;
        popHeader(&pr);
        if (pr.key == mode) {
            found = true;
            break;
        }
        count = pr.count;
        for (u32 i = 0; i < count; i++) {
            field_400 = (field_400 + 1) & 0xFF;
            field_404 = field_404 - 1;
        }
    }
    field_400 = saved400;
    field_404 = saved404;
    return found;
}

extern CScn* gCfResScene;
CScn* CfRes_getScene() { return gCfResScene; }

CScn* CfRes_setScene(CScn* scene) { gCfResScene = scene; return scene; }

mtl::ALLOC_HANDLE CfRes_getHeapHandle() {
    if (gCfResScene != 0) { return gCfResScene->getBaseHandle(); }
    return mtl::MemManager::getHandleMEM1();
}

mtl::ALLOC_HANDLE CfRes_getAllocHandle() {
    if (gCfResScene != 0) { return gCfResScene->getAllocHandle(); }
    return mtl::MemManager::getHandleMEM1();
}

ResInfoTable* CfRes_getInstanceField() {
    cf::CfRes* val = gCfResInstance;
    ResInfoTable* ret = 0;
    if (val) {
        ret = &val->mTable;
    }
    return ret;
}

cf::CfRes* CfRes_getInstance() { return gCfResInstance; }

void CfRes_callFunc_67E78() {
    ResInfoTable* table = CfRes_getInstanceField();
    if (table) {
        table->updateHighGrid(true);
    }
}

void CfRes_callFunc_67F10() {
    ResInfoTable* table = CfRes_getInstanceField();
    if (table) {
        table->updateHighGridFiltered(true);
    }
}

void CfRes_callFunc_68078() {
    ResInfoTable* table = CfRes_getInstanceField();
    if (table) {
        table->reloadLoadedEntries();
    }
}

void CfRes_callFunc_68110(bool param) {
    ResInfoTable* table = CfRes_getInstanceField();
    if (table) {
        table->updateLowGrid(param);
    }
}

void CfRes_callFunc_68254() {
    ResInfoTable* table = CfRes_getInstanceField();
    if (table) {
        table->updateFlaggedGrid();
    }
}

void CfRes_callFunc_67FE0() {
    ResInfoTable* table = CfRes_getInstanceField();
    if (table) {
        table->updateHighGridFlagged();
    }
}

// File `index` of a "KYP" archive; *out is the resource kind its name stands for.
u8* CfRes_lookupStrTable(u8* archive, int index, u32* out) {
    u8* result = 0;
    CfResNameTable* table = reinterpret_cast<CfResNameTable*>(archive);
    if (table != 0) {
        int same = strcmp(gResKeyKyp, table->mKey) == 0;
        if (same) {
            CfResNameEntry* entry = &table->entries[index];
            *out = Tok_GetPrefix(entry->name);
            result = archive + entry->mOffset;
        }
    }
    return result;
}

// Number of files in a "DAP1" archive.
int CfRes_getNameRecCount(CfResNameRec* rec) {
    if (rec != 0) {
        int same = strcmp(gResKeyDap1, rec->mKey) == 0;
        if (same) {
            return rec->mCount;
        }
    }
    return 0;
}

// File record `index` of a "DAP1" archive (null for anything else).
static inline CfResExtRec* CfRes_getExtRec(CfResNameRec* archive, int index) {
    CfResExtRec* rec = 0;
    if (archive != 0) {
        int same = strcmp(gResKeyDap1, archive->mKey) == 0;
        if (same) {
            rec = &archive->mRecs[index];
        }
    }
    return rec;
}

// File `index` of a "DAP1" archive. *outType is the kind its first letters
// stand for (0 when unknown).
CtrlRemoteBuf* CfRes_extType(CfResNameRec* archive, int index, u32* outType, u32* outPackedSize, u32* outSize) {
    CtrlRemoteBuf* result = 0;
    *outType = 0;
    *outPackedSize = 0;
    *outSize = 0;
    if (archive != 0) {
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

void CfRes_delegateOp2(void* dest, CtrlRemoteBuf* src, u32 arg) {
    CtrlRemote_DispatchBufOp(dest, src, 2, arg);
}

#pragma dont_inline on  // noinline-ok: retail calls every small function of this stretch out of line
// Size of the file a packed id stands for, -1 when there is none.
int CfRes_getPackedFileSize(u32 packed) {
    int ret = -1;
    if (CfRes_getInstance() != 0) {
        CfRes_getInstance();
        ret = CfRes_getResFileSize(packed);
    }
    return ret;
}

// First file of a kind in an archive, 0 when there is none; *out is its size.
u8* CfRes_lookupNameTable(void* archive, int type, u32* out) {
    u8* ret = 0;
    *out = 0;
    if (CfRes_getInstance() != 0) {
        CfRes_getInstance();
        ret = CfRes_lookupNameByType(archive, type, out);
    }
    return ret;
}

// The CfRes_try functions hand their arguments to the CfRes singleton and return 0 when
// there is none yet.
int CfRes_tryLoadMap(int a, int b, int c) {
    int ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->loadMap(a, b, c);
    }
    return ret;
}

u32 CfRes_extractBits20_7(u32 packed){ return (packed >> 20) & 0x7F; }

u32 CfRes_extractBits10_10(u32 packed){ return (packed >> 10) & 0x3FF; }

int CfRes_tryLoadPreloadMap(u16 a, u16 b, int c) {
    int ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->loadPreloadMap(a, b, c);
    }
    return ret;
}

int CfRes_tryLoadPreloadMapById(u32 packed, int arg2) {
    u32 a = CfRes_extractBits20_7(packed);
    u32 b = CfRes_extractBits10_10(packed);
    return CfRes_tryLoadPreloadMap((u16)a, (u16)b, arg2);
}

// Not while a map is changing.
void CfRes_runUpdatePipeline() {
    if (cf::CfGameManager::checkFlags_48000() != 0 || CfRes_checkFlags_2000400() != 0) {
        return;
    }
    KyoshinHeap::hasPreloadWhole();
    CfRes_callFunc_67E78();
    CfRes_callFunc_67FE0();
    KyoshinHeap::getPreloadWhole();
}

int cf::CfGameManager::checkFlags_48000() {
    return (gmGameFlags.mBits & 0x00048000) != 0 ? 1 : 0;
}

int CfRes_checkFlags_2000400() {
    return (gmGameFlags.mBits & 0x02000400) != 0 ? 1 : 0;
}

int CfRes_tryLoadMapId(int a, int b, int c) {
    int ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->loadMapId(a, b, c);
    }
    return ret;
}

int CfRes_tryLoadMapLod(int a, int b, int c, int d) {
    int ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->loadMapLod(a, b, c, d);
    }
    return ret;
}

int CfRes_tryLoadMapBdat(int a, int b, int c) {
    int ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->loadMapBdat(a, b, c);
    }
    return ret;
}

int CfRes_tryLoadMapObj(int a, int b) {
    int ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->loadMapObj(a, b);
    }
    return ret;
}

void CfRes_trySetMapObjLoaded(u32 size) {
    if (CfRes_getInstance() != 0) {
        CfRes_getInstance()->setMapObjLoaded(size);
    }
}

int CfRes_tryLoadEffect(int a, int b) {
    int ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->loadEffect(a, b);
    }
    return ret;
}

int CfRes_tryLoadSe(int a, int b) {
    int ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->loadSe(a, b);
    }
    return ret;
}

int CfRes_tryLoadTbox(int a, int b) {
    int ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->loadTbox(a, b);
    }
    return ret;
}

// `b` unchanged when there is no CfRes.
int CfRes_tryResolveByBits(s32 a, u32 b, u32 c) {
    int ret = b;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->resolveTokenByBits(a, b, c);
    }
    return ret;
}

u32 CfRes_getField18(const CfSpawnRecord* rec) { return rec->w18; }

// `b` unchanged when there is no CfRes.
int CfRes_tryResolveType0(int a, int b, int c) {
    int ret = b;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->resolveTokenType0(a, b, c);
    }
    return ret;
}

void CfRes_tryReregisterSlot(int index, u32 packed) {
    if (CfRes_getInstance() != 0) {
        CfRes_getInstance()->reregisterTableEntry(index, packed);
    }
}

// 0 while a file of one of the seven player characters is being read.
int CfRes_isGridLoadIdle() {
    if (CfRes_getInstance() != 0) {
        for (int row = 0; row < 7; row++) {
            for (int col = 1; col <= 6; col++) {
                ResInfoEntry* entry = CfRes_getPcEntry(row, col);
                if (entry != 0 && entry->mFile != 0) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

// -1 when there is no CfRes.
int CfRes_lookupLocalIndex(u32 handle) {
    int r = -1;
    if (CfRes_getInstance()) {
        r = CfRes_getInstance()->isLocalResReady(handle);
    }
    return r;
}

void* CfRes_tryResolveToken(u32 packed, int* out) {
    void* ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->resolveTokenEntry(packed, out);
    }
    return ret;
}

int CfRes_tryDelegateLoad1(u32 packed, int op) {
    int ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->delegateOp1(packed, op);
    }
    return ret;
}

int CfRes_tryDelegateLoad0(int a, int b) {
    int ret = 0;
    if (CfRes_getInstance() != 0) {
        ret = CfRes_getInstance()->delegateOp0((u32)a, b);
    }
    return ret;
}

CFileHandle* CfRes_readCommonArchive(void* buffer, const char* path, IWorkEvent* event) {
    return CDeviceFile::readCommonArchiveFile(buffer, path, event, 0, 0);
}

// Entry (id, a) of the high grid, null without a CfRes.
ResInfoEntry* CfRes_getPcEntry(int id, int a) {
    if (!CfRes_getInstance())
        return 0;
    return CfRes_getInstance()->getPcEntry(id, a);
}

ResInfoEntry* CfRes_getPcMotionEntry(int slot) {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getPcMotionEntry(slot);
    }
    return 0;
}

ResInfoEntry* CfRes_getPcSoundEntry(int slot) {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getPcSoundEntry(slot);
    }
    return 0;
}

ResInfoEntry* CfRes_getPcEffectEntry(int slot) {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getPcEffectEntry(slot);
    }
    return 0;
}

ResInfoEntry* CfRes_getPcWeaponEntry(int slot) {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getPcWeaponEntry(slot);
    }
    return 0;
}

ResInfoEntry* CfRes_getPcWeaponMotionEntry(int slot) {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getPcWeaponMotionEntry(slot);
    }
    return 0;
}

ResInfoEntry* CfRes_getPcBattleMotionEntry(int slot) {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getPcBattleMotionEntry(slot);
    }
    return 0;
}

ResInfoEntry* CfRes_getEneNpcEntry(int arg) {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getEneNpcEntry(arg, 0);
    }
    return 0;
}

ResInfoEntry* CfRes_getMapEntry() {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getMapEntry();
    }
    return 0;
}

ResInfoEntry* ResInfoTable::getMapEntry() { return &entries[2]; }

ResInfoEntry* CfRes_getPreloadMapEntry() {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getPreloadMapEntry();
    }
    return 0;
}

ResInfoEntry* ResInfoTable::getPreloadMapEntry() { return &entries[3]; }

ResInfoEntry* CfRes_getMapIdEntry() {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getMapIdEntry();
    }
    return 0;
}

ResInfoEntry* ResInfoTable::getMapIdEntry() { return &entries[4]; }

ResInfoEntry* CfRes_getMapLodEntry() {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getMapLodEntry();
    }
    return 0;
}

ResInfoEntry* ResInfoTable::getMapLodEntry() { return &entries[5]; }

ResInfoEntry* CfRes_getMapObjEntry() {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getMapObjEntry();
    }
    return 0;
}

ResInfoEntry* ResInfoTable::getMapObjEntry() { return &entries[6]; }

ResInfoEntry* CfRes_getTboxEntry() {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getTboxEntry();
    }
    return 0;
}

ResInfoEntry* ResInfoTable::getTboxEntry() { return &entries[11]; }

ResInfoEntry* CfRes_getEffectEntry() {
    if (CfRes_getInstance() != 0) {
        return CfRes_getInstance()->getEffectEntry();
    }
    return 0;
}

ResInfoEntry* ResInfoTable::getEffectEntry() { return &entries[9]; }

ResInfoEntry* ResInfoTable::getCommonSeEntry() { return &entries[10]; }

ResInfoEntry* ResInfoTable::getMapSeEntry() { return &entries[7]; }

// Clears the entries of character `arg`, or of all of them for -1.
void CfRes_initResEntries(u32 arg);
void CfRes_initTblEntries(u32 arg);
void cf::CfRes::initArchiveTables(CScn* scene) {
    gCfResScene = scene;
    mTable.initWork();
    CfRes_initResEntries(-1);
    CfRes_initTblEntries(-1);
}

void cf::CfRes::destroyResList() { mTable.destroyResList(); }

void CfRes_initResEntries(u32 arg) {
    cf::CfRes* inst = CfRes_getInstance();
    if (inst != 0) {
        if (arg <= 6) {
            inst->mTable7[arg].init();
        } else {
            for (u32 i = 0; i < 7; i++) {
                inst->mTable7[i].init();
            }
        }
    }
}

// Clears entry `arg` of the second table, or all of its entries.
void CfRes_initTblEntries(u32 arg) {
    cf::CfRes* inst = CfRes_getInstance();
    if (inst != 0) {
        if (arg <= 2) {
            inst->mTable3[arg].init();
        } else {
            for (u32 i = 0; i < 3; i++) {
                inst->mTable3[i].init();
            }
        }
    }
}

u32 CfResSlot::getHandle() { return mHandle; }

// Slot of the character with this handle, -1 when it has none.
int CfRes_findResByHandle(int handle) {
    cf::CfRes* inst = CfRes_getInstance();
    if (inst != 0 && handle != 0) {
        for (u32 i = 0; i < 7; i++) {
            if (handle == inst->mTable7[i].getHandle()) {
                return (int)i;
            }
        }
    }
    return -1;
}

int CfRes_hasTblHandle(int handle) {
    cf::CfRes* inst = CfRes_getInstance();
    if (inst != 0) {
        for (u32 i = 0; i < 3; i++) {
            if (handle != 0 && handle == inst->mTable3[i].getHandle()) {
                return 1;
            }
        }
    }
    return 0;
}

// Counts one more user of `handle`, in the slot that holds it or in a free one. Returns
// the slot, -1 when all are taken.
int CfRes_registerTblHandle(int handle) {
    int result = -1;
    if (handle == 0) {
        return handle;
    }
    cf::CfRes* inst = CfRes_getInstance();
    if (inst != 0) {
        for (u32 i = 0; i < 3; i++) {
            if (handle == inst->mTable3[i].getHandle()) {
                inst->mTable3[i].incRefCount();
                return (int)i;
            }
        }
        for (u32 i = 0; i < 3; i++) {
            if (inst->mTable3[i].getField4() == 0) {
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
void CfRes_rolloverResFields() {
    cf::CfRes* inst = CfRes_getInstance();
    if (inst != 0) {
        for (u32 i = 0; i < 7; i++) {
            u32 field4 = inst->mTable7[i].getField4();
            u32 field8 = inst->mTable7[i].getField8();
            int diff = (int)field4 - (int)field8;
            if (diff < 0) {
                diff = 0;
            }
            inst->mTable7[i].setField4((u32)diff);
            inst->mTable7[i].clearField8();
        }
    }
}

// Slot of character `id`: the one it has already, its preferred one, or a free one.
int CfRes_acquireSlot(int id, int incRef, int incCount) {
    u32 uid = (u32)id;
    int idx = -1;

    if (id == 0) {
        return -1;
    }
    cf::CfRes* inst = CfRes_getInstance();
    if (inst != 0) {
        idx = CfRes_findResByHandle(id);
        if (idx < 0) {
            // Ids 3 and 8 share a slot: take over the partner's slot unless the partner
            // is in the party.
            if (uid == 3) {
                if (!cf::CfGameManager::isActiveMember(8)) {
                    idx = CfRes_findResByHandle(8);
                    if (idx >= 0) {
                        inst->mTable7[idx].clearField4();
                        inst->mTable7[idx].clearField8();
                        inst->mTable7[idx].setHandle(uid);
                        cfResNopValueSink(0);
                    }
                } else {
                    return -1;
                }
            } else if (uid == 8) {
                if (!cf::CfGameManager::isActiveMember(3)) {
                    idx = CfRes_findResByHandle(3);
                    if (idx >= 0) {
                        inst->mTable7[idx].clearField4();
                        inst->mTable7[idx].clearField8();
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
                    inst->mTable7[idx].incField8();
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
            if (inst->mTable7[slot].getField4() == 0) {
                inst->mTable7[slot].setHandle(uid);
                if (incRef != 0) {
                    inst->mTable7[slot].incRefCount();
                    if (incCount != 0) {
                        inst->mTable7[slot].incField8();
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
            if (inst->mTable7[slot].getField4() == 0) {
                inst->mTable7[slot].setHandle(uid);
                if (incRef != 0) {
                    inst->mTable7[slot].incRefCount();
                    if (incCount != 0) {
                        inst->mTable7[slot].incField8();
                    }
                }
                return (int)slot;
            }
        }
        for (u32 slot = 0; slot < 7; slot++) {
            if (inst->mTable7[slot].getField4() == 0) {
                inst->mTable7[slot].setHandle(uid);
                if (incRef != 0) {
                    inst->mTable7[slot].incRefCount();
                    if (incCount != 0) {
                        inst->mTable7[slot].incField8();
                    }
                }
                return (int)slot;
            }
        }
    }
    return idx;
}

void CfRes_decTblRefByIdx(int idx) {
    cf::CfRes* inst = CfRes_getInstance();
    if (inst != 0 && idx >= 0) {
        inst->mTable3[idx].decRefCount();
    }
}

void CfRes_decResRefByHandle(int handle) {
    if (handle > 0) {
        cf::CfRes* inst = CfRes_getInstance();
        if (inst != 0) {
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
void cfResNopValueSink(u32 value) { (void)value; CfRes_getInstance(); }

void CfRes_stub_63990() {}

void CfRes_setTblHandle(int a, int b) {
    cf::CfRes* inst = CfRes_getInstance();
    if (inst != 0) {
        if ((u32)b == inst->mTable3[a].getHandle()) {
            inst->mTable3[a].incRefCount();
        } else {
            inst->mTable3[a].setHandle((u32)b);
            inst->mTable3[a].setField4(1);
        }
    }
}

int CfRes_getDeviceFileSize(const char* path){
    int sz = CDeviceFile::getFileSize(path, 1);
    if (sz < 0) sz = -1;
    return sz;
}

// Defined in CfGameManager.cpp; not inline here.
namespace ml {
template <> FixStr<64>::FixStr();
}

// Size of the file a packed id stands for, -1 when there is no path for it or no such
// file.
int CfRes_getResFileSize(u32 packed) {
    int ret = -1;
    ml::FixStr<64> str;
    if (Tok_FormatStr(str, packed, 1, 1) != 0) {
        ret = CfRes_getDeviceFileSize(str);
    }
    return ret;
}

// Copies a file out of the work cache when it is there by the same name. Returns 1 when
// the entry has been filled that way.
int cf::CfRes::tryLoadFromCache(void* b, u32 c, const char* path, int size, ResInfoEntry* e) {
    int count = SysCacheCountListNodes();
    if (count > 0) {
        const char* filePtr = ml::CPathUtil::getFilePtrFromPath(path);
        ml::FixStr<64> str;
        CfRes_stripExtension(str, filePtr);
        for (int i = 0; i < count; i++) {
            u32 field40;
            unsigned long dataPtr;
            u8* namePtr;
            if (SysCacheFetchIndexedEntry(i, &dataPtr, &namePtr, &field40) != 0 &&
                CfRes_streq(str.mString, (const char*)namePtr) != 0) {
                e->initFields4(c, 0, b, size);
                e->setBits1_2();
                e->onRelease();
                memcpy(b, (void*)dataPtr, size);
                DCFlushRange(b, size);
                e->resetState2();
                e->onLoaded();
                return 1;
            }
        }
    }
    return 0;
}

#pragma dont_inline reset  // noinline-ok: closes the block above

// Copy src into dest without the file extension; false when it has none.
bool CfRes_stripExtension(ml::FixStr<64>& dest, const char* src) {
    dest = src;
    return ml::CPathUtil::removeExt(dest);
}

int CfRes_streq(const char* s1, const char* s2) {
    return strcmp(s1, s2) == 0 ? 1 : 0;
}

u32 cf::CfGameManager::getE24Bit22() {
    return (gmGameFlags >> 22) & 1;
}

int cf::CfGameManager::getE24Bit18() {
    return (gmGameFlags >> 18) & 1;
}

int ResInfoEntry::isInUse() {
    cf::IResInfo* lookup = mInfo;
    return lookup->isInUse(this);
}
void* ResInfoEntry::getResourceBase(int arg) {
    cf::IResInfo* lookup = mInfo;
    return lookup->getResourceBase(this, arg);
}

u32 CfRes_extractBits27_5(u32 packed) { return (packed >> 27) & 0x1F; }

#pragma dont_inline on  // noinline-ok: retail calls every small function of this stretch out of line
// Starts to read a file into `b`, or takes it from the work cache. Returns 1 when that
// has succeeded, 0 on failure.
int cf::CfRes::dispatchArchiveRead(void* b, u32 c, const char* path, ResInfoEntry* e, int f) {
    int result = 0;
    int size = CfRes_getDeviceFileSize(path);
    if (size < 0) {
        return 0;
    }
    if (tryLoadFromCache(b, c, path, size, e) != 0) {
        return 1;
    }
    CFileHandle* handle = CDeviceFile::readCommonArchiveFile(
        b, path, this, 0, 0);
    if (handle != 0) {
        if (f != PRIORITY_NORMAL) {
            CDeviceFile::tryUpdateJobPriority(handle, f);
        }
        e->initFields4(c, handle, b, size);
        e->setBits1_2();
        e->onRelease();
        result = 1;
    }
    return result;
}

int cf::CfRes::buildPathAndRead(void* b, u32 c, ResInfoEntry* d, int e) {
    int ret = 0;
    ml::FixStr<64> str;
    if (Tok_FormatStr(str, c, 1, 1) != 0) {
        ret = dispatchArchiveRead(b, c, str, d, e);
    }
    return ret;
}

// The first entry of a table that holds packed id `value`. The search starts at `offset`
// and looks at every `stride`-th entry.
ResInfoEntry* cf::CfRes::scanTableById(int value, int start, int end, int stride, int offset) {
    ResInfoEntry* result = 0;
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
                entry = 0;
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
            ResInfoEntry* entry = (idx < 0x82 && idx <= 0x81) ? table : 0;
            if ((u32)entry->mFile == field) {
                if (evt->unk0 == 1) {
                    entry->mFlags = (entry->mFlags & 0xFFFFFFAEu) | 2;
                    entry->mFile = 0;
                    if (entry->mInfo != 0) {
                        entry->mInfo->onLoaded(entry);
                    }
                } else {
                    entry->mFlags = (entry->mFlags & 0xFFFFFFACu);
                    entry->mFile = 0;
                }
                return 1;
            }
            table++;
        }
    }
    return 0;
}

int cf::CfRes::isLocalResReady(u32 b) {
    int result = -1;
    ResInfoEntry* r = scanTableById(b, 0, 130, 1, 0);
    if (r) {
        CFileHandle* none = NULL;
        result = r->mFile == none;
    }
    return result;
}

// True for an id of kind 8 without any index; it names a resource of its own.
int CfRes_isPackedMarker(u32 packed) {
    u32 bits = CfRes_extractBits27_5(packed);
    int mid = (int)CfRes_extractBits10_10(packed);
    int low = (int)CfRes_getAddrLow10(packed);
    return (bits == 8 && mid == 0 && low == 0) ? 1 : 0;
}

u32 CfRes_getAddrLow10(u32 packed) { return packed & 0x3FF; }

// Data of packed id `packed`, 0 when it is not loaded. *out tells whether its file has
// been read completely.
void* cf::CfRes::resolveTokenEntry(u32 packed, int* out) {
    void* result = 0;
    *out = -1;
    if (packed == 0) {
        return 0;
    }
    u32 bits = CfRes_extractBits27_5(packed);
    int vcflag = CfRes_isPackedMarker(packed);
    // These kinds are parts of a character: look for the character itself.
    int special = 1;
    switch (bits) {
    case 4:
    case 9:
    case 16:
    case 21:
        packed = CfRes_packShift27(packed, 4);
        break;
    case 3:
    case 8:
    case 17:
    case 22:
        if (vcflag == 0) {
            packed = CfRes_packShift27(packed, 3);
        }
        break;
    default:
        special = 0;
        break;
    }
    ResInfoEntry* entry = scanTableById(packed, 0, 0x82, 1, 0);
    if (entry != NULL) {
        CFileHandle* none = NULL;
        int done = entry->mFile == none;
        *out = done;
        if (special != 0 && done == 1) {
            switch (bits) {
            case 3:
            case 4:
                result = entry->lookupNameSlot0();
                break;
            case 8:
            case 9:
                if (vcflag != 0) {
                    result = entry->getResourceBase(0);
                } else {
                    result = entry->lookupNameSlot1();
                }
                break;
            case 16:
            case 17:
                result = (void*)entry->lookupNameSlot2cached();
                break;
            case 21:
            case 22:
                result = entry->lookupNameSlot4();
                break;
            }
        } else {
            result = entry->getResourceBase(CfRes_extractBits20_7(packed));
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
    if (cf::CfGameManager::isSceneLoading()) {
        return 0;
    }
    CfRes_clearE28Mask(0x40);
    ResInfoTable* inst = CfRes_getInstanceField();
    u32 bits = CfRes_extractBits27_5(packed);
    CfRes_extractBits10_10(packed);
    u32 low = CfRes_getAddrLow10(packed);
    int queued = 0;
    int check = CfRes_isPackedMarker(packed);
    int e24bit = cf::CfGameManager::getE24Bit18();

    switch (bits) {
    case 2: {
        int slot = -1;
        if (low != 9) {
            slot = CfRes_acquireSlot(CfRes_extractBits20_7(packed), 1, flag);
        }
        if (low == 9 || slot < 0) {
            queued = 1;
        } else {
            result = CfRes_tryResolveByBits(slot, packed,
                                            flag != 0 ? PRIORITY_NORMAL : PRIORITY_LOW) != 0;
        }
        break;
    }
    case 5: {
        int pending;
        CfRes_tryResolveToken(packed, &pending);
        if (pending != -1) {
            return 1;
        }
        queued = 1;
        break;
    }
    case 6:
        queued = 1;
        break;
    case 4:
    case 9:
    case 16:
    case 21:
        packed = CfRes_packShift27(packed, 4);
        queued = 1;
        break;
    case 3:
    case 8:
    case 17:
    case 22:
        if (check == 0) {
            packed = CfRes_packShift27(packed, 3);
            queued = 1;
        }
        break;
    case 11:
        if (flag != 0) {
            check = 1;
        }
        break;
    }

    if (flag != 0 && inst->findResEntry(packed, &out10, &outC)) {
        return 1;
    }
    if (queued != 0 || check != 0) {
        ResInfoEntry* entry;
        int size = CfRes_getPackedFileSize(packed);
        if (flag != 0) {
            entry = CfRes_getPreloadMapEntry();
            entry->cancelPendingRead();
            if (!entry->isField4Zero()) {
                entry->clear();
            }
            if (!inst->findHighEntryById(packed, &out10, &outC)) {
                // Kinds 3, 4 and 0x16 need room for a header.
                int need = size;
                if (bits == 4 || bits == 3 || bits == 0x16) {
                    need += 0x3800;
                }
                check = KyoshinHeap::allocPreload(-((need + 0x7ff) & ~0x7FF), 1) == NULL;
            }
        }

        if (flag != 0) {
            entry = inst->findHighEntry(packed, &out10, &outC);
        } else {
            entry = inst->findLowEntryOrMark(packed, &out10, &outC);
        }
        if (entry != NULL) {
            if (entry->getResourceBase(0) == NULL) {
                if (size > 0) {
                    u32 rounded;
                    void* buf;
                    if (flag != 0) {
                        if (bits == 4 || bits == 3 || bits == 0x16) {
                            size += 0x3800;
                        }
                        rounded = (size + 0x7ff) & ~0x7FF;
                        if (check != 0) {
                            buf = KyoshinHeap::allocRes(rounded);
                            if (buf == NULL) {
                                // The cache is full: try MEM2, MEM1 and the heap of the
                                // scene.
                                inst->orFlags(2);
                                if (e24bit != 0) {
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
                                            if (buf != NULL) {
                                                entry->orFlags(0x1000);
                                                break;
                                            }
                                        }
                                    }
                                    if (buf == NULL) {
                                        return 0;
                                    }
                                } else {
                                    return 0;
                                }
                            }
                            if (buf != NULL) {
                                if (e24bit != 0) {
                                    entry->orFlags(0x400);
                                } else {
                                    entry->orFlags(0x200);
                                }
                                entry->field_0x24 = CfRes_getE30();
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
                        if (buf == NULL) {
                            CfRes_setE28Mask(0x40);
                        }
                    }
                    if (buf != NULL) {
                        CfRes_attachEntryData(entry, static_cast<u32*>(buf), rounded);
                        if (KyoshinHeap::containsRes(buf) != 0) {
                            KyoshinHeap::setResInfo(buf, 0, packed);
                        } else if (KyoshinHeap::containsPreload(buf) != 0) {
                            KyoshinHeap::setPreloadInfo(buf, 0, packed);
                        }
                        result = CfRes_tryResolveType0(outC, packed, kind) != 0;
                    } else {
                        inst->orFlags(2);
                    }
                }
            } else {
                // Loaded already.
                if (flag != 0) {
                    entry->field_0x24 = CfRes_getE30();
                } else if (entry->getLookupFlags() == 4 && !entry->checkMask(0x800)) {
                    entry->isInUse();
                }
                result = 1;
            }
        } else if (flag == 0) {
            CfRes_setE28Mask(0x40);
        }
    }
    return result;
}

extern u32 gmPreloadedEvent;

u32 CfRes_getField4_64A6C(CEventFile* file);
bool cf::CfRes::OnFileEvent(CEventFile* ev) {
    return onFileEventDone(ev, CfRes_getField4_64A6C(ev));
}

inline u32 CfRes_getField4_64A6C(CEventFile* file) { return (u32)file->mFileHandle; }

// Reads part `b` (a packed id) of player character `a`; the kind of the id says which
// entry holds it.
int cf::CfRes::resolveTokenByBits(int a, int b, int c) {
    if (b == 0) {
        return b;
    }
    u32 bits = CfRes_extractBits27_5(b);
    u32 low = CfRes_getAddrLow10(b);
    int d;
    if (bits == 2) {
        d = (int)CfRes_getAddrLow10_64B70(b);
    } else if (bits == 7) {
        if (low == 0xa) {
            d = 8;
        } else {
            d = 0;
        }
    } else if (bits == 8) {
        return 0;
    } else if (bits == 5) {
        d = 6;
    } else if (bits == 0xb) {
        d = 7;
    } else if (bits == 0xf) {
        d = 0xa;
    } else if (bits == 0x14) {
        d = 9;
    } else {
        return 0;
    }
    return resolveGridToken(a, b, d, c);
}

inline u32 CfRes_getAddrLow10_64B70(u32 packed) { return packed & 0x3FF; }

// Makes entry (a, d) hold packed id `b`: nothing to do when it does already, else drops
// the old file and starts to read the new one. Returns the id, 0 on failure.
int cf::CfRes::resolveGridToken(int a, int b, int d, int e) {
    if (b == 0) {
        return b;
    }
    if (a < 0) {
        return 0;
    }
    ResInfoEntry* entry = mTable.getPcEntry(a, d);
    if (entry->cmpField4Eq(b) != 0) {
        if (entry->isInUse() != 0) {
            if ((u32)(d - 9) <= 1) {
                entry->onLoaded();
            }
        }
        return b;
    }
    if (entry->mResId != 0) {
        CfRes_releaseCachedBase(entry, true);
    }
    entry->cancelPendingRead();
    void* vc = entry->getResourceBase(CfRes_extractBits20_7(b));
    if (vc == 0) {
        ml::FixStr<64> str;
        Tok_FormatStr(str, b, 0, 0);
        return 0;
    }
    int result = buildPathAndRead(vc, b, entry, e);
    if (d == 7 && result == 0) {
        return 0;
    }
    if (result == 0) {
        b = 0;
    }
    return b;
}

// Entry `a` of the enemies and NPCs holds packed id `b`, when it is of a kind they have.
int cf::CfRes::resolveTokenType0(int a, int b, int c) {
    if (b == 0) {
        return b;
    }
    if (a < 0) {
        return 0;
    }
    u32 bits = CfRes_extractBits27_5(b);
    int d;
    if (bits == 3 || bits == 4) {
        d = 0;
    } else if (bits == 7 || bits == 8) {
        d = 0;
    } else if (bits == 5 || bits == 6) {
        d = 0;
    } else if (bits == 2) {
        d = 0;
    } else if (bits == 0xb) {
        d = 0;
    } else {
        return 0;
    }
    return resolveTableToken(a, b, d, c);
}

// Marks the resource of entry `index` as replaced when it is still `packed`.
void cf::CfRes::reregisterTableEntry(int index, u32 packed) {
    if (packed == 0) {
        return;
    }
    ResInfoEntry* entry = mTable.getEneNpcEntry(index, 0);
    if (entry == 0) {
        return;
    }
    if (entry->cmpField4Eq(packed) == 0) {
        return;
    }
    if (entry->mResId != 0) {
        CfRes_releaseCachedBase(entry, true);
    }
    entry->cancelPendingRead();
    u32 out0, out1, out2, out3;
    Tok_Unpack(packed, &out0, &out1, &out2, &out3);
    entry->mResId = CfRes_packFourFields(out0, out1, out2, 0x63);
}

// Like resolveGridToken, for the enemies and NPCs.
int cf::CfRes::resolveTableToken(int a, int b, int d, int e) {
    if (b == 0) {
        return b;
    }
    ResInfoEntry* entry = mTable.getEneNpcEntry(a, d);
    if (entry->cmpField4Eq(b) != 0) {
        if (entry->isInUse() != 0) {
            entry->onLoaded();
        }
        return b;
    }
    if (entry->mResId != 0) {
        CfRes_releaseCachedBase(entry, true);
    }
    entry->cancelPendingRead();
    void* vc = entry->getResourceBase(0);
    if (buildPathAndRead(vc, b, entry, e) == 0) {
        b = 0;
    }
    return b;
}

// Read the preload archive of a map and link it into the record of the
// resource table.
int cf::CfRes::loadMap(int a, int b, int c) {
    ResInfoEntry* p2;
    int v;
    ResInfoEntry* p1;
    v = loadPreloadMap(a, b, c);
    p1 = mTable.getMapEntry();
    p2 = mTable.getPreloadMapEntry();
    if (v != 0 && p2->getField18() != 0) {
        u32 field18 = p2->getField18();
        void* vc = p1->getResourceBase(0);
        p1->initFields4(v, 0, vc, field18);
        p1->setBits11();
    }
    return v;
}

// Read the preload archive of a map, into KyoshinHeap's preload buffer when
// that is free. Returns the packed id, 0 when nothing could be read.
int cf::CfRes::loadPreloadMap(int a, int b, int c) {
    int result = (int)Tok_Pack08(a, b);
    ResInfoEntry* slot = mTable.getPreloadMapEntry();
    if (result == 0) {
        return result;
    }
    if (slot->cmpField4Eq(result) != 0) {
        return result;
    }
    slot->cancelPendingRead();
    void* vc = slot->getResourceBase(0);
    if (vc == 0) {
        vc = KyoshinHeap::getPreloadBuffer();
        slot->data = static_cast<u32*>(vc);
    }
    if (buildPathAndRead(vc, result, slot, c) == 0) {
        result = 0;
    }
    return result;
}

// Read the id file of a map. Returns the packed id, 0 on failure.
int cf::CfRes::loadMapId(int a, int b, int c) {
    u32 packed = Tok_Pack08(a, b);
    ResInfoEntry* slot = mTable.getMapIdEntry();
    if (slot->cmpField4Eq(packed) != 0) {
        return packed;
    }
    slot->cancelPendingRead();
    void* vc = slot->getResourceBase(0);
    ml::FixStr<64> str;
    if (Tok_FormatStr(str, packed, 1, 1) != 0) {
        ml::FixStr<64> path;
        CfRes_stripExtension(path, str);
        path += ".id";
        if (dispatchArchiveRead(vc, packed, path, slot, c) == 0) {
            packed = 0;
        }
    } else {
        packed = 0;
    }
    return packed;
}

// Read the distant view of a map. Returns the packed id, 0 on failure.
int cf::CfRes::loadMapLod(int a, int b, int c, int d) {
    u32 packed = Tok_Pack08(b, c);
    ResInfoEntry* slot = mTable.getMapLodEntry();
    if (slot->cmpField4Eq(packed) != 0) {
        return packed;
    }
    slot->cancelPendingRead();
    ml::FixStr<64> str;
    if (Tok_FormatStr(str, packed, 1, 1) != 0) {
        ml::FixStr<64> path;
        CfRes_stripExtension(path, str);
        path += ".lod";
        if (dispatchArchiveRead((void*)a, packed,
                          path, slot, d) == 0) {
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
    if (vc != 0) {
        u16 first;
        u16 second;
        cf::CfGameManager::getMapAndArea(&first, &second);
        u32 packed = CfRes_packThreeFields(0x1d, first, second);
        p->initFields4(packed, 0, vc, size);
        p->resetState2();
    }
}

// Read the objects of a map unless the entry holds them already.
// Returns the packed id, 0 on failure.
int cf::CfRes::loadMapObj(int a, int b) {
    ResInfoEntry* slot = mTable.getMapObjEntry();
    if (a == 0) {
        return a;
    }
    if (slot->cmpField4Eq((u32)a) != 0) {
        if (slot->isInUse() != 0) {
            slot->onLoaded();
        }
        return a;
    }
    slot->cancelPendingRead();
    void* vc = slot->getResourceBase(0);
    if (buildPathAndRead(vc, (u32)a, slot, b) == 0) {
        a = 0;
    }
    return a;
}

// Read the bdat file of a map. Returns the packed id, 0 on failure.
int cf::CfRes::loadMapBdat(int a, int b, int c) {
    int result = (int)Tok_Pack08(a, b);
    ResInfoEntry* slot = mTable.getMapBdatEntry();
    if (slot->cmpField4Eq(result) != 0) {
        CfRes_setE28Mask(0x2000);
        return result;
    }
    slot->cancelPendingRead();
    ml::FixStr<64> str;
    str.format("mapbdat/jp/bdat_ma%02d%02d.bin", a, b);
    void* vc = slot->getResourceBase(0);
    if (dispatchArchiveRead(vc, result, str, slot, c) == 0) {
        result = 0;
    }
    return result;
}

ResInfoEntry* ResInfoTable::getMapBdatEntry() { return &entries[8]; }

// Read an effect file, like loadMapObj.
int cf::CfRes::loadEffect(int a, int b) {
    ResInfoEntry* slot = mTable.getEffectEntry();
    if (a == 0) {
        return a;
    }
    if (slot->cmpField4Eq((u32)a) != 0) {
        if (slot->isInUse() != 0) {
            slot->onLoaded();
        }
        return a;
    }
    slot->cancelPendingRead();
    void* vc = slot->getResourceBase(0);
    if (buildPathAndRead(vc, (u32)a, slot, b) == 0) {
        a = 0;
    }
    return a;
}

// Read a sound effect archive: kind 0x12 the common one, kind 0x13 that of
// the map. Returns the packed id, 0 on failure.
int cf::CfRes::loadSe(int a, int b) {
    u32 bits = CfRes_extractBits27_5(a);
    ResInfoEntry* slot = 0;
    if (bits == 0x12) {
        slot = mTable.getCommonSeEntry();
    } else if (bits == 0x13) {
        slot = mTable.getMapSeEntry();
    }
    if (slot == 0 || a == 0) {
        return a;
    }
    if (slot->cmpField4Eq((u32)a) != 0) {
        if (slot->isInUse() != 0) {
            slot->onLoaded();
        }
        return a;
    }
    slot->onRelease();
    slot->cancelPendingRead();
    void* vc = slot->getResourceBase(0);
    if (buildPathAndRead(vc, (u32)a, slot, b) == 0) {
        a = 0;
    }
    return a;
}

// Read the treasure box model, like loadMapObj.
int cf::CfRes::loadTbox(int a, int b) {
    ResInfoEntry* slot = mTable.getTboxEntry();
    if (a == 0) {
        return a;
    }
    if (slot->cmpField4Eq((u32)a) != 0) {
        if (slot->isInUse() != 0) {
            slot->onLoaded();
        }
        return a;
    }
    slot->cancelPendingRead();
    void* vc = slot->getResourceBase(0);
    if (buildPathAndRead(vc, (u32)a, slot, b) == 0) {
        a = 0;
    }
    return a;
}

u8* CfRes_lookupNameByType(void* archive, int type, u32* out) {
    CfResNameTable* table = static_cast<CfResNameTable*>(archive);
    CfResNameEntry* entries = table->entries;
    CfResNameEntry* entry = entries;
    u8* result = 0;
    *out = 0;
    for (u32 i = 0; i < table->mCount; entry++, i++) {
        char name[0x20];
        strncpy(name, entry->name, 8);
        name[8] = '\0';
        u32 bits = CfRes_extractBits27_5(Tok_ParseFile(name));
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

int CfResSlot::incField8() {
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
    gCfResScene = 0;
    gCfResManager = 0;
    gCfResInstance = 0;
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
