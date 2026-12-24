#pragma once

#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "kyoshin/cf/CfResInstPtr.hpp"
#include "kyoshin/KyoshinHeap.hpp"

// Defined in CfRes.cpp; canonical declaration for callers.
// The resource table of the CfRes singleton (null before the task exists).
ResInfoTable* CfRes_getInstanceField();
class CFileHandle;
class IWorkEvent;

extern "C" CFileHandle* CfRes_readCommonArchive(u32 allocHandle, const char* path, IWorkEvent* event);

class CScn;
u32 CfRes_getHeapHandle();
CScn* CfRes_getScene();
CScn* CfRes_setScene(CScn* scene);

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfResBuffer.hpp"
#include "kyoshin/cf/CfResTag.hpp"

// Ring-record appender; the scratch header word is an intentionally
// uninitialized local (retail reads the raw frame slot).


// Entry-table helpers shared across CfRes (defined in CfRes.cpp).
void cfResNopValueSink(u32 value);

// Acquire a resource-table entry for a resource id, bumping refcounts.
// extern "C" keeps the call reloc carrying the retail unmangled name.
int CfRes_acquireSlot(int id, int incRef, int incCount);

// Helpers used by the CfRes_dispatchLoad load dispatcher (defined across cf TUs;
// C linkage keeps the call relocs carrying the retail unmangled names).
inline void CfRes_clearE28Mask(unsigned long mask) {
    gmPauseFlags.mBits &= ~mask;
}
inline void CfRes_setE28Mask(u32 bits) {
    gmPauseFlags.mBits |= bits;
}
inline CScn* CfRes_getGameScene() { return gmScene; }
inline int CfRes_getE30() { return gmQueuedEventCount; }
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


// 0xC-byte table-entry record (handle at +0, refcount at +4) used by the
// manager's two entry tables and the CfResEntry_* helpers.
struct CfResSlot {
    u32 field_00;   // 0x00 - handle
    u32 field_04;   // 0x04 - refcount
    u32 field_08;   // 0x08

    CfResSlot() : field_00(0), field_04(0), field_08(0) {}
    void init() {
        field_00 = 0;
        field_04 = 0;
        field_08 = 0;
    }
    u32 getHandle();
    u32 getField4() { return field_04; }
    void setHandle(u32 val) { field_00 = val; }
    u32 getField8() { return field_08; }
    void setField4(u32 val) { field_04 = val; }
    void clearField8() { field_08 = 0; }
    void clearField4() { field_04 = 0; }
    int incRefCount();
    int decRefCount();
    int incField8();
};

// 0x10-byte name-keyed table record walked by CfRes_lookupNameByType: the +0x00 word
// is a relative offset from the table base (the result pointer), +0x04 is
// the value written to *out, and +0x08 is the 8-byte name string hashed by
// Tok_ParseFile (bits 27-31 of the hash select the record).
struct CfResNameEntry {
    u32 field_00;   // 0x00 - relative offset
    u32 field_04;   // 0x04 - value
    char name[8];   // 0x08 - name string
};

// Table container read by CfRes_lookupNameByType: entry count at +0x08, the entry
// array at +0x10.
struct CfResNameTable {
    u8 _00[0x8];
    u32 field_08;                  // 0x08 - entry count
    u8 _0C[4];                     // 0x0C
    CfResNameEntry entries[1];     // 0x10 - entry array (count varies)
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
    int resolveAndLinkB8(int a, int b, int c);
    int resolveSlotB8(int a, int b, int c);
    int resolveSlotF4(int a, int b, int c);
    int resolveSlot130(int a, int b, int c, int d);
    void updateSlot16C(u32 size);
    int resolveSlot16C(int a, int b);
    int resolveSlot1E4(int a, int b, int c);
    int resolveSlot220(int a, int b);
    int resolveSlotByBits(int a, int b);
    int resolveSlot298(int a, int b);

    // Resource-table accessors (CfRes.cpp, 0x80063444-0x80063900): single
    // category slots entries[2..11], row slots entries[idx * 11 + NN], and
    // the two grid lookups forwarded to the embedded table.
    ResInfoEntry* getPcGridEntryAt(int a, int b) {
        return mTable.getEntryPtrGrid(a, b);
    }
    ResInfoEntry* getArrayElem12(int idx) {
        return &mTable.entries[idx * 11 + 12];
    }
    ResInfoEntry* getArrayElem18(int idx) {
        return &mTable.entries[idx * 11 + 18];
    }
    ResInfoEntry* getArrayElem19(int idx) {
        return &mTable.entries[idx * 11 + 19];
    }
    ResInfoEntry* getArrayElem20(int idx) {
        return &mTable.entries[idx * 11 + 20];
    }
    ResInfoEntry* getArrayElem21(int idx) {
        return &mTable.entries[idx * 11 + 21];
    }
    ResInfoEntry* getArrayElem22(int idx) {
        return &mTable.entries[idx * 11 + 22];
    }
    ResInfoEntry* getEntryPtrAt(int a, int b) {
        return mTable.getEntryPtr(a, b);
    }
    ResInfoEntry* getEntry2() { return &mTable.entries[2]; }
    ResInfoEntry* getEntry3() { return &mTable.entries[3]; }
    ResInfoEntry* getEntry4() { return &mTable.entries[4]; }
    ResInfoEntry* getEntry5() { return &mTable.entries[5]; }
    ResInfoEntry* getEntry6() { return &mTable.entries[6]; }
    ResInfoEntry* getEntry11() { return &mTable.entries[11]; }
    ResInfoEntry* getEntry9() { return &mTable.entries[9]; }

    // Archive-read pipeline: the CfRes is the IWorkEvent the read reports to.
    int tryLoadFromCache(void* b, u32 c, const char* path, int size, ResInfoEntry* e);
    int dispatchArchiveRead(void* b, u32 c, const char* path, ResInfoEntry* e, int f);
    int buildPathAndRead(void* b, u32 c, ResInfoEntry* d, int e);
    // First entry in [offset, offset + (end - start) * stride) whose id is `value`.
    ResInfoEntry* scanTableById(int value, int start, int end, int stride, int offset);
    // Resolve a packed resource token through the table (*out = load done).
    void* resolveTokenEntry(u32 packed, int* out);
    // Resource-load dispatcher: resolves a packed resource token to a resident
    // buffer, allocating through the archive cache or the memory-manager
    // fallback chain.
    int dispatchLoad(u32 packed, int flag, int kind);
    // Forward to dispatchLoad with flag 1 / 0 and return its result.
    int delegateOp1(u32 packed, int kind) {
        return dispatchLoad(packed, 1, kind);
    }
    int delegateOp0(u32 packed, int kind) {
        return dispatchLoad(packed, 0, kind);
    }

    /* 0x04 */ ResInfoTable mTable;
    // Handle/refcount tables (CfRes_getTblEntry / CfRes_getResEntry); the
    // object ends at 0x1F50, filling CfResTask's 0x1FA4-byte allocation.
    /* 0x1ED8 */ CfResSlot mTable3[3];
    /* 0x1EFC */ CfResSlot mTable7[7];
};

// CRTP task base (CTTask<CfResTask>) occupies 0x00-0x54; the embedded CfRes
// manager subobject lives at +0x54.
class CfResTask : public CTTask<CfResTask> {
public:
    CfResTask(CScn* scene);
    virtual ~CfResTask();
    void Term();

    virtual void Init();
    virtual void Move();
    virtual void Draw();

    // Create the task under `parent` and publish it in gCfResManager.
    static CfResTask* create(CProcess* parent, CScn* scene);

    /* 0x54 */ CfRes mRes;
};
} // namespace cf

// The CfRes singleton (CfResTask's +0x54 subobject); null until the task exists.
extern cf::CfRes* gCfResInstance;
cf::CfRes* CfRes_getInstance();

// Map-archive record helpers (defined in CfRes.cpp; used by CfObjectMap).
struct CfResNameRec;
int CfRes_getNameRecCount(CfResNameRec* rec);
char* CfRes_extType(char* base, int index, u32* outType, u32* outFieldC, u32* outField10);
void CfRes_delegateOp2(void* a, void* b, void* c);
int CfRes_tryResolveLink(int a, int b, int c);
int CfRes_tryResolveSlotF4(int a, int b, int c);
int CfRes_tryResolveSlot130(int a, int b, int c, int d);
void CfRes_tryUpdateSlot16C(u32 size);

// Resource-table slots of the singleton (null when no CfRes exists):
// entries[idx * 11 + NN] rows, column 0 of a group, and fixed slots.
ResInfoEntry* CfRes_getArrayElem12Idx(int arg);
ResInfoEntry* CfRes_getArrayElem18Idx(int arg);
ResInfoEntry* CfRes_getArrayElem19Idx(int arg);
ResInfoEntry* CfRes_getArrayElem20Idx(int arg);
ResInfoEntry* CfRes_getArrayElem21Idx(int arg);
ResInfoEntry* CfRes_getArrayElem22Idx(int arg);
ResInfoEntry* CfRes_getEntryPtrCol0(int arg);
ResInfoEntry* CfRes_getInstPtr170();
ResInfoEntry* CfRes_getInstPtr224();
ResInfoEntry* CfRes_getInstPtr29C();

// String-keyed record: 4-byte key string at +0 (compared via strcmp against
// gResKeyDap1, e.g. "DAP1") with a count word at +4.
struct CfResNameRec {
    char mKey[4];   // 0x00 - inline key string
    int mCount;     // 0x04
};

// 16-byte records of the name-keyed table walked by CfRes_lookupStrTable: the +0x10
// word is a relative offset from the table base, the +0x18 string resolves
// through Tok_GetPrefix.
struct CfResStrTableRec {
    u8 _00[0x10];
    u32 mRelOffset;   // 0x10 - relative offset from the table base
    u8 _14[4];      // 0x14 - 0x17
    char str[4];    // 0x18 - name string
};

// 0x18-stride record of the entry table walked by CfRes_extType: field_08 is
// a path offset relative to the table base, +0xC/+0x10 are output words.
struct CfResExtRec {
    u8 _00[8];
    u32 field_08;
    u32 field_0C;
    u32 field_10;
    u32 field_14;
};

// Name-key string pointer (in .sdata; points at "DAP1" etc.).
extern const char* gResKeyDap1;

// Name-key string pointer (in .sdata; table key compared by CfRes_lookupStrTable).
extern const char* gResKeyKyp;


// The CfRes task (cleared by CfResTask::Term).
extern cf::CfResTask* gCfResManager;

// Effect-system singleton (gEffectSystem) and its schedule-resource lookups.
#include "monolib/effect/EffectRoot.hpp"

// C-linkage runtime import (retail symbol name - keep linkage/signatures verbatim)
extern "C" long __ptmf_test(void* ptmf);

// Packed-token packer (kyoshin/code_800AA008.cpp) - retail C symbol name.

// Same-unit helpers under their retail unmangled names (CfRes.cpp stubs -
// linkage must stay C so call relocs carry the retail names).

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim).



// CfRes_setTblHandle (0x8006415C): table-entry handle registration/refcount bump.
void CfRes_setTblHandle(int a, int b);

// CfRes_rolloverResFields (0x80063C64): per-entry field_04/field_08 leftover rollover.
void CfRes_rolloverResFields();

// C++ virtual thunk dispatching the +0x2C sub-object's m02 (retail returns
// the vtable call result in r3).


// Same-TU helpers (defined in CfRes.cpp; forward-declared so earlier callers
// in the file can reference them). CfRes_resolveSlot130 is C linkage so the call
// reloc from CfRes_tryResolveSlot130 carries the retail unmangled name.


// Same-TU helpers (defined in CfRes.cpp). C linkage so call relocs carry the
// retail unmangled names (same rule as the CfRes_getResFileSize stub above).
int CfRes_tryResolvePackedAB(u16 a, u16 b, int c);
int CfRes_lookupNameByType(int a, int b, int* out);

// Same-TU entry-table helpers (defined in CfRes.cpp). C linkage so call
// relocs carry the retail unmangled names.
CfResSlot* CfRes_getTblEntry(CfResSlot* slots, u32 idx);


// vtable +0x38 dispatch over the resource-entry lookup object (cf::IResInfo::onLoaded at +0x38).

// Same-unit resource-table accessor (stub defined in CfRes.cpp; C linkage so
// call relocs carry the retail unmangled name).
ResInfoEntry* CfRes_getPcGridEntry(int id, int a);

// Packed resource token `a` with its kind (bits 27-31) replaced by `b`.
inline unsigned long CfRes_packShift27(unsigned long a, unsigned long b) {
    return (a & 0x7FFFFFF) | (b << 27);
}

// Packed-token helpers (Tok_ParseFile / Tok_GetPrefix): owner header.
#include "kyoshin/code_800AA008.hpp"


// Same-TU resource resolvers called by the func_80062xxx wrappers. C linkage
// so the call relocs carry the retail unmangled names (same rule as the
// CfRes_getResFileSize / CfRes_onFileEventDone stubs above).




// Same-unit resource resolvers (CfRes.cpp stubs - retail unmangled names so
// call relocs carry the retail symbol names).
int CfRes_registerTblHandle(int handle);
bool CfRes_stripExtension(ml::FixStr<64>& dest, const char* src);
int CfRes_getDeviceFileSize(const char* path);

// Work-cache list helpers (defined in monolib/src/work/CWorkSystemCache.cpp
// with C linkage; retail unmangled names). SysCacheCountListNodes counts the cached
// entries; SysCacheFetchIndexedEntry looks up the index-th entry and writes out its item
// fields (0x3C value, +0x4 buffer pointer, 0x40 value).
u32 SysCacheCountListNodes(void);
bool SysCacheFetchIndexedEntry(int index, u32* outField3C, u8** outField4Addr, u32* outField40);

// Same-TU string compare helper (defined in CfRes.cpp; C linkage so call
// relocs carry the retail unmangled name).
int CfRes_streq(const char* s1, const char* s2);

// Same-TU entry helpers (defined in CfRes.cpp; C linkage so call relocs
// carry the retail unmangled names).



class CFileHandle; // full definition in monolib/device/CFileHandle.hpp


// Destroying destructor of the embedded resource storage (defined with C
// linkage in kyoshin/cf/IResInfo.cpp). C linkage here so the call relocs
// carry the retail unmangled symbol name.


void CfRes_callFunc_67E78();
void CfRes_callFunc_68110(bool param);
int CfRes_tryResolveSlot1E4(int a, int b, int c);
CfResSlot* CfRes_getResEntry(CfResSlot* slots, u32 idx);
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
int CfRes_tryRefreshSlot220(int a, int b);
int CfRes_tryRefreshByBits(int a, int b);
