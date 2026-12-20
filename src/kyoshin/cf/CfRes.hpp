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
class CScn;
CScn* CfRes_getScene();
CScn* CfRes_setScene(CScn* scene);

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
void CfRes_clearE28Mask(u32 mask);
void CfRes_setE28Mask(u32 mask);
CScn* CfRes_getGameScene();
int CfRes_getE30();
int CfRes_isPackedMarker(u32 packed);
int CfRes_tryResolveByBits(s32 destination, u32 source, u32 size);
extern "C" void* CfRes_tryResolveToken(u32 packed, int* out);
int CfRes_isGridLoadIdle();
int CfRes_getPackedFileSize(u32 packed);
// Size of the file a packed resource token names (-1 when missing).
int CfRes_getResFileSize(u32 packed);
u32 CfRes_isField4Zero(ResInfoEntry* self);
void CfRes_initStruct_64994(ResInfoEntry* self);
void CfRes_orBits_649B4(u32* flags, u32 bits);
void CfRes_orBits_649CC(u32* flags, u32 bits);
int CfRes_tryResolveType0(int a, int b, int c);
int CfRes_getLookupFlags(ResInfoEntry* self);
int CfRes_checkMask_64A08(ResInfoEntry* self, u32 mask);

// Resource-load dispatcher: resolves a packed resource token to a resident
// buffer, allocating through the archive cache or the memory-manager
// fallback chain.
int CfRes_dispatchLoad(cf::CfRes* res, u32 packed, int flag, int kind);

struct CfRes_65818 {
    u32 field_00;
    int field_04;

    int decRefCount();
};

// 0xC-byte table-entry record (handle at +0, refcount at +4) used by the
// manager's two entry tables and the CfResEntry_* helpers.
struct CfResSlot {
    u32 field_00;   // 0x00 - handle
    u32 field_04;   // 0x04 - refcount
    u32 field_08;   // 0x08

    void init();
    u32 getHandle();
    u32 getField4();
    void setHandle(u32 val);
    u32 getField8();
    void setField4(u32 val);
    void clearField8();
    void clearField4();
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

// 0x1FA4-byte CfRes manager object built by the __ct__Q22cf5CfResFv factory
// ctor. The CProcess/CTTask base (0x00-0x53) is constructed by
// __ct__8CProcessFv, then the +0x10 vtable and the +0x3C/+0x48 PTMF slots
// are set by hand; a storage container lives at +0x54, followed by two
// 0xC-stride entry tables at +0x1F2C/+0x1F50.
struct CfResManager {
    u8  _00[0x10];          // 0x00 - CProcess base head
    u32 vtable;             // 0x10 - CTTask<CfResTask> then CfRes vtable
    u8  _14[0x28];          // 0x14 - 0x3B
    u32 mMoveFunc[3];       // 0x3C - ptmf (__ptmf_null)
    u32 mDrawFunc[3];       // 0x48 - ptmf (__ptmf_null)
    u32 storageVtable;      // 0x54 - storage subobject vtable (lbl_eu_80526830)
    u8  storage[0x1E78];    // 0x58 - storage container (ResInfoTable, constructed in place)
    u8  _1ED0[0x5C];        // 0x1ED0 - gap
    u32 tbl1Header[3];      // 0x1F2C
    CfResSlot tbl1[2];      // 0x1F38
    u32 tbl2Header[3];      // 0x1F50
    CfResSlot tbl2[6];      // 0x1F5C (object ends at 0x1FA4)
};

// CfRes manager vtables and the null pointer-to-member constant (the retail
// ctor stores the interim CTTask vtable at +0x10, then overwrites it with
// the CfRes vtable; the +0x54 storage subobject gets its own vtable).
extern u32 lbl_eu_805267EC[];   // interim CTTask<CfResTask> vtable
extern u32 lbl_eu_805267A4[];   // CfRes vtable
extern u32 lbl_eu_80526830[];   // +0x54 storage subobject vtable
extern u32 __ptmf_null[3];

// Factory-ctor imports (retail pre-mangled names: these are out-of-line
// member ctors / allocators from other TUs). extern "C" keeps the call
// relocs carrying the retail unmangled names (plain global declarations get
// an `__F...` arg suffix appended by the MWCC mangler).
extern "C" void __ct__8CProcessFv(CProcess* p);

class CEventFile;

namespace cf {

class CfRes : public IWorkEvent {
public:
    CfRes();
    virtual ~CfRes() {}
    virtual bool OnFileEvent(CEventFile* ev);
    bool onFileEventDone(CEventFile* ev, u32 field); // name-guess: memberized from CfRes_onFileEventDone
    void destroyResList();

    // Packed-token resource resolvers (CfRes.cpp, 0x800648C0-0x80065F48).
    int isLocalResReady(u32 b);
    int resolveGridToken(int a, int b, int d, int e);
    int resolveTokenByBits(int a, int b, int c);
    int resolveTokenType0(int a, int b, int c);
    void reregisterTableEntry(int index, u8* ptr);
    int resolveTableToken(int a, int b, int d, int e);
    int resolveAndLinkB8(int a, int b, int c);
    int resolveSlotB8(int a, int b, int c);
    int resolveSlotF4(int a, int b, int c);
    int resolveSlot130(int a, int b, int c, int d);
    void updateSlot16C(u8* arg);
    int resolveSlot16C(int a, int b);
    int resolveSlot1E4(int a, int b, int c);
    int resolveSlot220(int a, int b);
    int resolveSlotByBits(int a, int b);
    int resolveSlot298(int a, int b);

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
    virtual ~CfResTask();
    void Term();

    virtual void Init();
    virtual void Move();
    virtual void Draw();

    /* 0x54 */ CfRes mRes;
};
} // namespace cf

// The CfRes singleton (CfResTask's +0x54 subobject); null until the task exists.
extern cf::CfRes* gCfResInstance;
cf::CfRes* CfRes_getInstance();

// Resource-table slots of the singleton (null when no CfRes exists):
// entries[idx * 11 + NN] rows, column 0 of a group, and fixed slots.
ResInfoEntry* CfRes_getArrayElem12Idx(int arg);
extern "C" ResInfoEntry* CfRes_getArrayElem18Idx(int arg);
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


// Global CfRes manager state word (zeroed by CfResTask::Term).
extern u32 gCfResManager;

// Effect-singleton manager object (array form forces @ha/@l address refs;
// also declared in kyoshin/CTaskGameEff.hpp).
extern u32 gEffectSystem[];

// C-linkage runtime import (retail symbol name - keep linkage/signatures verbatim)
extern "C" long __ptmf_test(void* ptmf);

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" int CfSoundMan_CloseRecord(int);
// Same-TU archive-registration helper (defined in CfRes.cpp; C linkage so
// the call reloc from __ct__Q22cf5CfResFv carries the retail name).
extern "C" void CfRes_initArchiveTables(u8* self, CScn* scene);
// Packed-token packer (kyoshin/code_800AA008.cpp) - retail C symbol name.

// Same-unit helpers under their retail unmangled names (CfRes.cpp stubs -
// linkage must stay C so call relocs carry the retail names).

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim).


// CfRes_dispatchArchiveRead (0x800645FC): async archive-read pipeline (path build + open
// + per-entry init). 6 args, int result; C linkage so the call reloc from
// CfRes_buildPathAndRead carries the retail unmangled name.
extern "C" int CfRes_dispatchArchiveRead(IWorkEvent* a, void* b, u32 c, ml::FixStr<64>* path, ResInfoEntry* e, int f);

// CfRes_buildPathAndRead (0x800646E8): path build + archive-read dispatch for a packed
// resource id (5 args, int result).
extern "C" int CfRes_buildPathAndRead(IWorkEvent* a, void* b, u32 c, ResInfoEntry* d, int e);

// CfRes_setTblHandle (0x8006415C): table-entry handle registration/refcount bump.
extern "C" void CfRes_setTblHandle(int a, int b);

// CfRes_rolloverResFields (0x80063C64): per-entry field_04/field_08 leftover rollover.
void CfRes_rolloverResFields();

// C++ virtual thunk dispatching the +0x2C sub-object's m02 (retail returns
// the vtable call result in r3).


// Same-TU helpers (defined in CfRes.cpp; forward-declared so earlier callers
// in the file can reference them). CfRes_resolveSlot130 is C linkage so the call
// reloc from CfRes_tryResolveSlot130 carries the retail unmangled name.

// CfRes_tryLoadFromCache (0x8006429C): pre-open entry reservation/validation step in
// the archive-read pipeline (stub in CfRes.cpp; C linkage so the call reloc
// from CfRes_dispatchArchiveRead carries the retail unmangled name).
int CfRes_tryLoadFromCache(IWorkEvent* a, void* b, u32 c, ml::FixStr<64>* path, int size, ResInfoEntry* e);

// Same-TU helpers (defined in CfRes.cpp). C linkage so call relocs carry the
// retail unmangled names (same rule as the CfRes_getResFileSize stub above).
extern "C" int CfRes_tryResolvePackedAB(u16 a, u16 b, int c);
extern "C" int CfRes_lookupNameByType(int a, int b, int* out);

// Same-TU entry-table helpers (defined in CfRes.cpp). C linkage so call
// relocs carry the retail unmangled names.
CfResSlot* CfRes_getTblEntry(CfResSlot* slots, u32 idx);


// vtable +0x38 dispatch over the resource-entry lookup object (cf::IResInfo::onLoaded at +0x38).

// Same-unit resource-table accessor (stub defined in CfRes.cpp; C linkage so
// call relocs carry the retail unmangled name).
extern "C" ResInfoEntry* CfRes_getPcGridEntry(int id, int a);

// Same-TU bit-field helpers (defined in CfRes.cpp). C linkage so call relocs
// carry the retail unmangled names; the unit's -inline noauto keeps them
// out-of-line calls (retail calls them).

// Same-TU packed-token repacker and vtable dispatch thunks used by
// CfRes_resolveTokenEntry (defined in CfRes.cpp; C linkage so the call relocs carry
// the retail unmangled names). int-returning so callers capture r3.
unsigned long CfRes_packShift27(unsigned long a, unsigned long b);

// Packed-name hash (kyoshin/code_800AA008.cpp - retail C symbol name; the
// plain C++ declaration in code_800AA008.hpp would mangle the call reloc).
extern "C" u32 Tok_ParseFile(const char* path);

// Same-TU resource resolvers called by the func_80062xxx wrappers. C linkage
// so the call relocs carry the retail unmangled names (same rule as the
// CfRes_getResFileSize / CfRes_onFileEventDone stubs above).
void* CfRes_resolveTokenEntry(cf::CfRes* inst, u32 packed, int* out);

// Same-TU resource resolvers called by the func_80062xxx wrappers. C linkage
// so the call relocs carry the retail unmangled names (same rule as the
// CfRes_getResFileSize / CfRes_onFileEventDone stubs above).

// +0x1E4 resource-slot getter (defined in CfRes.cpp; forward-declared so the
// earlier CfRes_resolveSlot1E4 caller can reference it).
ResInfoEntry* CfRes_ptrPlus1E4(ResInfoTable* table);

// Effect-singleton resource registration (C-ABI import, retail unmangled
// symbol name; same extern "C" convention as CREvtEffect.hpp).
extern "C" void EffSched_LookupA(void* mgr, void* data);

// Delegate-op dispatcher (defined in CfRes.cpp). Declared int-returning so
// callers can capture the r3 result (retail callers do `mr r3r31, r3` after
// the call); the body is a void call to CfRes_dispatchLoad followed by blr.
int CfRes_delegateOp1(cf::CfRes* res, u32 packed, int kind);
int CfRes_delegateOp0(cf::CfRes* res, u32 packed, int kind);

// Same-unit resource resolvers (CfRes.cpp stubs - retail unmangled names so
// call relocs carry the retail symbol names).
int CfRes_registerTblHandle(int handle);
int CfRes_stripExtension(ml::FixStr<64>& dest, const char* src);
extern "C" int CfRes_getDeviceFileSize(const char* path);
ml::FixStr<64>* CfRes_stub_63ACC(ml::FixStr<64>* str);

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
void CfRes_delegateCleanup(ResInfoEntry* self);
void CfRes_initFields4(ResInfoEntry* self, int a, int b, int c, int d);
void CfRes_setBits1_2(ResInfoEntry* self);
void CfRes_resetState2(ResInfoEntry* self);

// Same-TU string helper (defined in CfRes.cpp; forward-declared so the later
// CfRes_resolveSlot130 caller can reference it). C linkage so the call reloc carries
// the retail unmangled name.
char* CfRes_strcatAppend(char* buffer, const char* suffix);

// Packed-token formatter (kyoshin/code_800AA008.cpp) - retail C symbol name.
extern "C" u32 Tok_GetPrefix(const char* str);

class CFileHandle; // full definition in monolib/device/CFileHandle.hpp


// Destroying destructor of the embedded resource storage (defined with C
// linkage in kyoshin/cf/IResInfo.cpp). C linkage here so the call relocs
// carry the retail unmangled symbol name.


void CfRes_callFunc_67E78();
void CfRes_callFunc_68110(bool param);
int CfRes_tryResolveSlot1E4(int a, int b, int c);
CfResSlot* CfRes_getResEntry(CfResSlot* slots, u32 idx);
u32 CfRes_packFourFields(u32 a, u32 b, u32 c, u32 d);
void CfRes_callFunc_67F10();
int CfRes_tryRefreshSlot220(int a, int b);
int CfRes_tryRefreshByBits(int a, int b);
