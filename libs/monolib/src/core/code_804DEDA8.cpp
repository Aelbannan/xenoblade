// Auto-scaffolded catalog TU for monolib/src/core/code_804DEDA8
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>

#include <string.h>

#include "monolib/core/CSchedule.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/effect/CERand.hpp"
#include "monolib/effect/code_804CC2B8.hpp"  // EffFxInitStructLinks / EffFxReleaseScene
#include "monolib/effect/code_804DB938.hpp"  // CEVec3LerpPS / CEVec4LerpPS

#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/GX.h>


// Import: random unit-ish vector generator (monolib/src/effect/CERand.cpp,
// retail symbol randVec__6CERandFPQ22ml5CVec3).


extern void* spEffectNodeWork; // .sbss pointer slot (4 bytes)

// Zero one 0x18-byte schedule-resource entry. Callers (e.g. SchedRes_AllocEntries)
// keep the retail direct `bl` instead of an inlined loop body.
// extern "C" keeps the call-site reloc name matching retail (SchedRes_ZeroEntry).
// No inline attribute is needed: the definition sits below SchedRes_AllocEntries and
// inside a `#pragma auto_inline off` region, so MWCC cannot inline it into the
// allocation loop at -O4,p (verified: hexdiff --all byte-identical without it).
// Forward decl (full definition below, before SchedRes_AllocEntries).
struct CResEntry;
void SchedRes_ZeroEntry(CResEntry* pEntry);

// Release one schedule-resource entry (dtk placeholder name __dt__804DF068):
// free its lookup arrays and the MemManager block, then zero the entry.
// Definition sits below SchedRes_ReleaseEntries so MWCC's same-TU IPA cannot prove it
// leaves the pool globals untouched (retail reloads them per iteration).
struct CResEntry;
void SchedRes_ReleaseEntry(CResEntry* entry);

// Lookup-table object shared by SchedRes_LookupKeyIndexed / SchedRes_ResetAnimViaTable / SchedRes_FindValueByKey
// (SchedRes_EntryByIndex reads the same object's res-table pointer at +0x10).
struct ResTable;  // defined below; only the pointer at +0x10 is read here.
struct CResLookupEntry {
    const char* mValue; // 0x00: node name (SchedResChunk::mName)
    void* mKey;   // 0x04
};

// One chunk of a schedule resource's chunk chain.
struct SchedResChunk {
    u32 mSize;       // 0x00 byte distance to the next chunk
    u16 mType;       // 0x04 chunk kind (0 = end of chain)
    u8 _06[2];       // 0x06
    char mName[0x18]; // 0x08 node name (lookup value)
    u8 mBody[1];     // 0x20 payload (lookup key / ResFile / res table)

    SchedResChunk* next() { return (SchedResChunk*)((u8*)this + mSize); }
};

// Schedule resource data: table counts, then the chunk chain at 0x20.
struct SchedResData {
    u8 _00[6];
    u8 mNodeCount;        // 0x06 number of type-3 node chunks
    u8 mTableCount;       // 0x07 number of type-4 ResFile chunks
    u8 _08[0x18];
    SchedResChunk mChain; // 0x20
};

// One 0x18-byte schedule-resource entry: the bound resource data (key at
// 0x04) plus the lookup tables built from its chunk chain by
// SchedRes_BindEntry: {value,key} node pairs at 0x08, model ResFiles at 0x0C and
// the res-table chunk at 0x10.
struct CResEntry {
    u8 mField00;                     // 0x00
    u8 mHeapFlag : 1;                // 0x01 bit 7: bound while the MEM1 heap was active
    u8 : 7;
    u8 mCount;                       // 0x02 number of {value,key} entries
    u8 mTableCount;                  // 0x03 number of model ResFiles
    SchedResData* mKey;              // 0x04 resource data (also the lookup key)
    CResLookupEntry* mEntries;       // 0x08 {value,key} entries, 8-byte stride
    nw4r::g3d::ResFileData** mTable; // 0x0C index -> model ResFile
    ResTable* mResTable;             // 0x10 res-table chunk
    u32 mField14;                    // 0x14
};

// Indexed key accessor: index must be < 0x100 and within the entry count.
// extern "C" keeps the call-site reloc name matching retail.
DECOMP_DONT_INLINE u32 SchedRes_LookupKeyIndexed(CResEntry* lookup, u32 index) {  // noinline-ok: retail bl 0x804E3AE4 targets this in-TU copy; -ipa off, -inline noauto (loses 3 *_ReleaseHandle), -O4,s (loses AdvanceVec28/B), `static` all tried
    if (index >= 0x100) {
        return 0;
    }
    if (lookup->mCount <= index) {
        return 0;
    }
    return (u32)lookup->mEntries[index].mKey;
}

struct CTexLoader;

// 12-byte last-loaded-texture cache entry (array at sTexLoadCache).
// name-guess: CTexLoadCacheEntry (sTexLoadCache element layout).
struct CTexLoadCacheEntry {
    CTexLoader* mMgr; // 0x00
    s32 mKey;   // 0x04
    s32 mWrap;  // 0x08
};

// Per tex-map-slot load cache (.bss), cleared by SchedRes_ClearBuf60.
extern CTexLoadCacheEntry sTexLoadCache[8];

// Zero a 0x60-byte global buffer (tail call to memset).
void SchedRes_ClearBuf60() {
    memset(sTexLoadCache, 0, sizeof(sTexLoadCache));
}

// Texture-loader manager: resource object pointer at +0x10.
// name-guess: CTexLoader (no retail type name; recovered from SchedTexLoadCached).
struct CTexLoader {
    u8 _00[0x10]; // 0x00
    u8* mResObj;  // 0x10
};

// name-guess: CTexResourceObject (custom archive imaged by SchedTexLoadCached).
struct CTexResourceObject {
    u8 _00[8];        // 0x00
    u32 mOffsetTable; // 0x08: byte offset of the TexOfsEntry array
};

// name-guess: CTexOffsetEntry (8-byte offset-table entry).
struct CTexOffsetEntry {
    u32 mOffset; // byte offset of the TexInfo within the res object
    u32 mPad;    // entries are 8 bytes apart
};

// One texture record inside the resource object.
// name-guess: CTexInfo (layout recovered from the GXInitTexObj fields).
struct CTexInfo {
    u16 mHeight;  // 0x00
    u16 mWidth;   // 0x02
    u32 mFmt;     // 0x04: GXTexFmt
    u32 mImgOfs;  // 0x08: image data byte offset (from the res object)
    u8 _0C[8];    // 0x0C
    u32 mMinFilt; // 0x14: GXTexFilter (min)
    u32 mMagFilt; // 0x18: GXTexFilter (mag)
    f32 mLodBias; // 0x1C
    u8 mEdgeLod;  // 0x20
    u8 mMinLod;   // 0x21
    u8 mMaxLod;   // 0x22
};

// Load texture `index` of `mgr` into tex map slot `texMap` with wrap mode
// `wrapMode`, unless that exact combination is already the cached last load
// (the cache is indexed by tex map slot).
void SchedTexLoadCached(CTexLoader* mgr, s32 index, GXTexMapID texMap,
                   GXTexWrapMode wrapMode) {
    if (!(sTexLoadCache[texMap].mMgr == mgr && index == sTexLoadCache[texMap].mKey &&
          wrapMode == sTexLoadCache[texMap].mWrap)) {
        CTexResourceObject* resObj = (CTexResourceObject*)mgr->mResObj;
        CTexOffsetEntry* offsets =
            (CTexOffsetEntry*)((u8*)resObj + resObj->mOffsetTable);
        CTexInfo* info = (CTexInfo*)((u8*)resObj + offsets[index].mOffset);
        bool mipmapped = info->mMinLod != info->mMaxLod;
        GXTexObj obj;
        GXInitTexObj(&obj, (u8*)resObj + info->mImgOfs, info->mWidth,
                     info->mHeight, (GXTexFmt)info->mFmt, wrapMode, wrapMode,
                     mipmapped);
        if (mipmapped) {
            f32 minLod = (f32)info->mMinLod;
            f32 maxLod = (f32)info->mMaxLod;
            GXInitTexObjLOD(&obj, (GXTexFilter)info->mMinFilt,
                            (GXTexFilter)info->mMagFilt, minLod, maxLod,
                            info->mLodBias, false, info->mEdgeLod, GX_ANISO_1);
        }
        GXLoadTexObj(&obj, texMap);
        sTexLoadCache[texMap].mMgr = mgr;
        sTexLoadCache[texMap].mKey = index;
        sTexLoadCache[texMap].mWrap = wrapMode;
    }
}

struct ResTableIndex {
    u32 offset;
    u32 size;
};

struct ResTable {
    u8 _00[8];
    u32 indexOffset;
};

u8* SchedRes_EntryByIndex(CResEntry* lookup, int index) {
    ResTable* base = lookup->mResTable;
    ResTableIndex* entries = (ResTableIndex*)((u8*)base + base->indexOffset);
    return (u8*)base + entries[index].offset;
}

// Look up mTable[index]; a non-zero entry is handed to CScn::createModel.
// The -1 argument is dead at the callee (createModel passes 8 in r5).
CScnItemModel* SchedRes_ResetAnimViaTable(CResEntry* lookup, CScn* scene, int index) {
    nw4r::g3d::ResFileData* entry = lookup->mTable[index];
    if (entry != 0) {
        return scene->createModel(entry, -1);
    }
    return 0;
}

// Search the entry table for a matching key and return its value.
const char* SchedRes_FindValueByKey(CResEntry* lookup, ScheduleEntry* key) {
    if (key != NULL) {
        int count = lookup->mCount;
        int off;             // byte offset of the current entry
        int i = 0;
        off = 0;
        for (; i < count; i++) {
            CResLookupEntry* entry = (CResLookupEntry*)((u8*)lookup->mEntries + off);
            if (entry->mKey == key) {
                return lookup->mEntries[i].mValue;
            }
            off += 8;
        }
    }
    return NULL;
}

// Schedule-resource tables (.sbss): element base, element count and a live
// counter. Entries are 0x18 bytes (CResEntry).
CResEntry* spSchedResTable;
s32 sSchedResCount;
s32 sSchedResLiveCount[2];  // retail object is 8 bytes; only word 0 is written

// Allocate/initialize the schedule-resource table: round the byte size up
// to 32, record base/count, then zero-initialize each 0x18-byte entry.
void* SchedRes_AllocEntries(u32 size, u32 count) {
    u32 off;
    s32 i;
    u32 aligned = ((size + 0x1f) & ~0x1f);
    u32 total = count * 0x18;
    void* end = (u8*)aligned + total;
    sSchedResCount = count;
    spSchedResTable = (CResEntry*)aligned;
    sSchedResLiveCount[0] = 0;
    off = 0;
    for (i = 0; i < (s32)count; i++) {
        SchedRes_ZeroEntry((CResEntry*)((u8*)spSchedResTable + off));
        off += 0x18;
    }
    return end;
}

#pragma push
#pragma auto_inline off  // noinline-ok: local one-shot helpers; -ipa off / -inline noauto both shrink SchedRes_BindEntry and break extab-gate
void SchedRes_ZeroEntry(CResEntry* pEntry) {
    pEntry->mField00 = 0;
    pEntry->mCount = 0;
    pEntry->mTableCount = 0;
    pEntry->mKey = 0;
    pEntry->mEntries = 0;
    pEntry->mResTable = 0;
    pEntry->mTable = 0;
}
#pragma pop

// Bind a resource to an entry (dtk placeholder name __dt__804DEDCC; not a
// destructor). The definition sits below SchedRes_FindOrClaim so MWCC's
// same-TU IPA cannot inline it into the free-slot scan. Allocates the
// entry's node/index arrays from the resource descriptor's count bytes,
// walks the chunked resource chain at entry+0x20 building free lists,
// then conditionally tears down. Returns 0 only on full teardown.
struct SchedResData;
int SchedRes_BindEntry(CResEntry* entry, SchedResData* res, u32 flagBit);

// True when a live entry in the `n`-entry table `p` already holds `key`
// (retail inlines this scan as a bool-returning helper: li 1 / li 0 + test).
static inline bool SchedRes_IsLoaded(CResEntry* p, s32 n, void* key) {
    for (s32 i = 0; i < n; i++, p++) {
        if (p->mKey != 0 && key == p->mKey) {
            return true;
        }
    }
    return false;
}

// Find the schedule-resource entry whose key matches `key`; if no live
// entry matches and the pool still has capacity, claim the first free
// (key == 0) entry instead. Returns 1 when an entry was claimed/found.
s32 SchedRes_FindOrClaim(void* key) {
    CResEntry* p = spSchedResTable;
    s32 n = sSchedResCount;
    if (SchedRes_IsLoaded(p, n, key)) {
        return 1;
    }
    if (n <= sSchedResLiveCount[0]) {
        return 0;
    }
    s32 flagBit = gEffectSystem.mFlags.mResBank;
    flagBit = (u32)(-flagBit | flagBit) >> 31;
    for (s32 i = 0; i < n; i++, p++) {
        if (p->mKey == 0) {
            if (SchedRes_BindEntry(p, (SchedResData*)key, (u32)flagBit) != 0) {
                sSchedResLiveCount[0]++;
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

#pragma push
#pragma auto_inline off  // noinline-ok: local one-shot helpers; -ipa off / -inline noauto both shrink SchedRes_BindEntry and break extab-gate
// Free the entry's lookup arrays and, while the MEM1 heap is active, its
// resource block; then clear every field (same stores as SchedRes_ZeroEntry).
static inline void SchedRes_FreeEntry(CResEntry* entry) {
    if (entry->mEntries != NULL) {
        delete[] entry->mEntries;
        entry->mEntries = NULL;
    }
    if (entry->mTable != NULL) {
        delete[] entry->mTable;
        entry->mTable = NULL;
    }
    if (gEffectSystem.mFlags.mNoScene) {
        if (entry->mKey != 0) {
            mtl::MemManager::deallocate(entry->mKey);
            entry->mKey = 0;
        }
    } else {
        entry->mKey = 0;
    }
    entry->mField00 = 0;
    entry->mCount = 0;
    entry->mTableCount = 0;
    entry->mKey = 0;
    entry->mEntries = NULL;
    entry->mResTable = NULL;
    entry->mTable = NULL;
}

// Bind `res` to the entry: allocate the {value,key} and ResFile tables from
// the resource's count bytes, then walk its chunk chain filling them (type 1
// = res table, 3 = node, 4 = model ResFile, optionally followed by a type-5
// chunk that is skipped). An entry that ends up with nothing to look up is
// freed again; returns 1 only when it was kept.
int SchedRes_BindEntry(CResEntry* entry, SchedResData* res, u32 flagBit) {
    if (res == NULL) {
        return 0;
    }
    if (res->mNodeCount != 0) {
        u32 max = mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle);
        u32 size = res->mNodeCount * sizeof(CResLookupEntry);
        CResLookupEntry* entries;
        if (size <= max) {
            entries = (CResLookupEntry*)::operator new[](size, gEffectSystem.allocHandle);
        } else {
            entries = NULL;
        }
        entry->mEntries = entries;
    }
    if (res->mTableCount != 0) {
        u32 max = mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle);
        u32 size = res->mTableCount * sizeof(nw4r::g3d::ResFileData*);
        nw4r::g3d::ResFileData** table;
        if (size <= max) {
            table = (nw4r::g3d::ResFileData**)::operator new[](size, gEffectSystem.allocHandle);
        } else {
            table = NULL;
        }
        entry->mTable = table;
    }
    SchedResChunk* chunk = &res->mChain;
    while (chunk->mType != 0) {
        switch (chunk->mType) {
        case 1:
            entry->mResTable = (ResTable*)chunk->mBody;
            chunk = chunk->next();
            break;
        case 4: {
            if (entry->mTable != NULL) {
                entry->mTable[entry->mTableCount] = (nw4r::g3d::ResFileData*)chunk->mBody;
                entry->mTableCount++;
            }
            SchedResChunk* next = chunk->next();
            if (next->mType == 5) {
                chunk = next;
            }
            chunk = chunk->next();
            break;
        }
        case 3:
            if (entry->mEntries != NULL) {
                entry->mEntries[entry->mCount].mValue = chunk->mName;
                entry->mEntries[entry->mCount].mKey = chunk->mBody;
                entry->mCount++;
            }
            chunk = chunk->next();
            break;
        case 5:
            break;
        }
    }
    entry->mKey = res;
    entry->mField00 = 0;
    entry->mHeapFlag = flagBit;
    if (entry->mCount == 0 && entry->mResTable == NULL && entry->mTableCount == 0) {
        SchedRes_FreeEntry(entry);
        return 0;
    }
    return 1;
}
#pragma pop

// Release schedule-resource entries (retail SchedRes_ReleaseEntries):
// - key != 0: scan the entry array (counted do-while over the base pointer)
//   for a live entry whose key matches and whose 0x01 bit-6 flag equals
//   mFlags bit 11; on a match run the manager dtor over it, drop the live
//   counter when positive, return 1.
// - key == 0: sweep every live entry whose bit-6 flag matches, running the
//   dtor + counter drop on each, then return 1.
// Returns 0 only when the keyed scan found nothing.
s32 SchedRes_ReleaseEntries(void* key) {
    // bool-normalize via the neg/or/srwi idiom (MWCC_CASES: (u32)(-x|x)>>31,
    // neg operand FIRST, (u32) cast -> logical srwi).
    s32 flagBit = gEffectSystem.mFlags.mResBank;
    flagBit = (u32)(-flagBit | flagBit) >> 31;
    if (key != 0) {
        CResEntry* p = spSchedResTable;
        for (s32 j = 0; j < sSchedResCount; j++, p++) {
            if (p->mKey != 0 && key == p->mKey &&
                (u32)(-p->mHeapFlag | p->mHeapFlag) >>
                        31 ==
                    flagBit) {
                SchedRes_ReleaseEntry(p);
                if (sSchedResLiveCount[0] > 0) {
                    sSchedResLiveCount[0]--;
                }
                return 1;
            }
        }
    } else {
        for (s32 i = 0; i < sSchedResCount; i++) {
            CResEntry* e = &spSchedResTable[i];
            if (e->mKey != 0 &&
                (u32)(-e->mHeapFlag | e->mHeapFlag) >>
                        31 ==
                    flagBit) {
                SchedRes_ReleaseEntry(e);
                if (sSchedResLiveCount[0] > 0) {
                    sSchedResLiveCount[0]--;
                }
            }
        }
        return 1;
    }
    return 0;
}

// Definition moved below SchedRes_ReleaseEntries (see prototype above).
#pragma push
#pragma auto_inline off  // noinline-ok: local one-shot helpers; -ipa off / -inline noauto both shrink SchedRes_BindEntry and break extab-gate
void SchedRes_ReleaseEntry(CResEntry* entry) {
    SchedRes_FreeEntry(entry);
}
#pragma pop

// Look up a schedule-resource entry by key; resolve its value through the
// entry's lookup table (SchedRes_LookupKeyIndexed) and report the entry/value pointers.
// Returns 1 on a match, 0 otherwise.
s32 SchedRes_FindEntryValue(CResEntry** outEntry, u32* outValue, void* key, u32 index) {
    s32 i = 0;
    while (i < sSchedResCount) {
        CResEntry* entry = &spSchedResTable[i];
        if (entry->mKey != 0 && key == entry->mKey) {
            u32 v = SchedRes_LookupKeyIndexed(entry, index);
            *outValue = v;
            if (v != 0) {
                *outEntry = entry;
                return 1;
            }
        }
        i++;
    }
    return 0;
}

// Schedule-resource pool state (.sbss): live counter, the 0x14-byte element
// array, the 0xC-byte node array and the element count.
//
// 0x14-stride schedule element: one per schedule key, chained into the global
// priority list (sSchedElemArray) and holding its own sorted list of 0xC-stride
// nodes, one per effect object (SchedElem_ClaimNode builds these lists).
struct CSchedNodeC;
struct CSchedElem14 {
    CSchedElem14* mNext; // 0x00: next element in the global priority list
    CSchedNodeC* mList;  // 0x04: head of this element's node list
    f32 mPrio;           // 0x08: float priority (used for kind-0x40 schedules)
    CSchedule* mKey;     // 0x0C: owning schedule (NULL = free slot)
    u16 mCount;          // 0x10: direct-priority objects in the node list
    u8 _12[2];
};

// 0xC-stride list node: one effect object, ordered by its priority.
struct CSchedNodeC {
    CSchedNodeC* mNext; // 0x00
    s32 mPrio;          // 0x04: EffObj_GetPriority result (sorted ascending)
    CEffectObj* mObj;   // 0x08
};

CSchedElem14* sSchedElemArray;
CSchedElem14* spSchedElemArray;
CSchedNodeC* spSchedNodeArray;
s32 sSchedElemCount;
s32 sSchedNodeCount;

// (Re)allocate the schedule-resource element arrays: 0x14-byte and 0xC-byte
// tables sized to `count`, each allocated from the MemManager handle when it
// fits the region's max alloc size (else NULL). Records the count in
// sSchedElemCount and clears the live counter first.
void SchedRes_AllocElemTables(u32 count) {
    sSchedElemArray = 0;
    u32 s1 = count * 0x14;
    if (s1 <= mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle)) {
        spSchedElemArray =
            (CSchedElem14*)::operator new[](s1, gEffectSystem.allocHandle);
    } else {
        spSchedElemArray = NULL;
    }
    u32 s2 = count * 0xc;
    if (s2 <= mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle)) {
        spSchedNodeArray =
            (CSchedNodeC*)::operator new[](s2, gEffectSystem.allocHandle);
    } else {
        spSchedNodeArray = NULL;
    }
    sSchedElemCount = count;
}


// Release the schedule-resource element arrays (dtk placeholder name __dt__804DF744).
void SchedRes_FreeElemTables() {
    CSchedElem14* p1 = spSchedElemArray;
    sSchedElemArray = 0;
    if (p1) {
        operator delete[](p1);
        spSchedElemArray = NULL;
    }
    CSchedNodeC* p2 = spSchedNodeArray;
    if (p2) {
        operator delete[](p2);
        spSchedNodeArray = NULL;
    }
    sSchedElemCount = 0;
}

// Effect object pool at sEffectPool, looked up by handle via SchedFx_FetchByHandle.
// CEffectObj (monolib/effect/CEffectObj.hpp) is the 0x22C-byte element;
// EffSys_InitRoot (CEffectObj.hpp) initializes each pool element.
struct CEffectPool {
    CEffectObj* mBase;     // 0x00: effect object array
    s32 mCount;            // 0x04: number of entries
    s32 mActiveCount;      // 0x08: currently active objects
    s32 mLastHandle;       // 0x0C: most recently released handle

    // Claim the first free object of the ring, starting at the most recently
    // released handle: re-initialize it, stamp its pool slot and move the
    // cursor past it. NULL when the pool is full or every slot is taken.
    CEffectObj* claim() {
        if (mActiveCount < mCount) {
            s32 idx = mLastHandle;
            s32 last = idx;
            do {
                if (mBase[idx].mPoolSlot < 0) {
                    EffSys_InitRoot(&mBase[idx]);
                    mBase[idx].mPoolSlot = idx;
                    mLastHandle = (idx + 1) % mCount;
                    mActiveCount++;
                    return &mBase[idx];
                }
                idx = (idx + 1) % mCount;
            } while (idx != last);
        }
        return NULL;
    }
};
extern CEffectPool sEffectPool;

// Effect-node pool at sEffectNodePool (node stride 0x338), looked up via
// SchedNode_FetchByIndex(index). Cross-TU callers treat nodes as EffectNode*.

struct CEffectNodePool {
    EffectScene* mBase;    // 0x00: node array
    s32 mCount;            // 0x04: number of entries
    s32 mField08;          // 0x08: claimed nodes
    s32 mLastHandle;       // 0x0C: most recently released handle

    // Claim the first free node of the ring, starting at the most recently
    // released handle: re-initialize it, stamp its index and move the cursor
    // past it. NULL when the pool is full or every slot is taken.
    EffectScene* claim() {
        if (mField08 < mCount) {
            s32 idx = mLastHandle;
            s32 last = idx;
            do {
                if (mBase[idx].mIndex < 0) {
                    EffFxInitStructLinks(&mBase[idx]);
                    mBase[idx].mIndex = idx;
                    mLastHandle = (idx + 1) % mCount;
                    mField08++;
                    return &mBase[idx];
                }
                idx = (idx + 1) % mCount;
            } while (idx != last);
        }
        return NULL;
    }
};
extern CEffectNodePool sEffectNodePool;


// Re-initialize the schedule resource tables: clear both element arrays and
// reset the pool counters.
void SchedRes_ReinitTables() {
    sSchedElemArray = 0;
    memset(spSchedElemArray, 0, (u32)sSchedElemCount * 0x14);
    memset(spSchedNodeArray, 0, (u32)sSchedElemCount * 0xC);
    sSchedNodeCount = 0;
}

void SchedRes_ClearLiveCount() { sSchedElemArray = 0; }

static void SchedElem_BindFree(s32 i, CSchedule* sched, s32 prio, CEffectObj* obj, f32 delta);
static void SchedElem_AddNode(s32 i, s32 prio, CEffectObj* obj);

// Register `obj` with the schedule-resource element of `sched`: the first
// element keyed by `sched` gets a new node (SchedElem_AddNode); if a free
// element comes first it is bound to `sched` instead (SchedElem_BindFree).
void SchedElem_ClaimNode(CSchedule* sched, s32 prio, CEffectObj* obj, f32 delta) {
    CSchedElem14* elem = spSchedElemArray;
    for (s32 i = 0; i < sSchedElemCount; elem++, i++) {
        if (elem->mKey != NULL) {
            if (elem->mKey == sched) {
                SchedElem_AddNode(i, prio, obj);
                return;
            }
        } else {
            SchedElem_BindFree(i, sched, prio, obj, delta);
            return;
        }
    }
}

// Bind free element `i` to `sched` with `obj` as its first node, then insert
// the element into the global priority list: kind-0x40 schedules order by
// the float priority among themselves, everything else by the signed kind.
static void SchedElem_BindFree(s32 i, CSchedule* sched, s32 prio, CEffectObj* obj, f32 delta) {
    CSchedElem14* elem = &spSchedElemArray[i];
    CSchedNodeC* node = &spSchedNodeArray[sSchedNodeCount];
    elem->mList = node;
    elem->mPrio = delta;
    elem->mKey = sched;
    elem->mCount = obj->mObjFlags.mEmitType != 0;
    node->mNext = NULL;
    node->mPrio = prio;
    node->mObj = obj;
    CSchedElem14* head = sSchedElemArray;
    if (head != NULL) {
        CSchedElem14* cur = head;
        CSchedElem14* prev = NULL;
        while (cur != NULL) {
            if ((s8)sched->field_0x58 != 0x40 || (s8)cur->mKey->field_0x58 != 0x40) {
                if ((s8)sched->field_0x58 < (s8)cur->mKey->field_0x58) {
                    break;
                }
            } else if (delta > cur->mPrio) {
                break;
            }
            prev = cur;
            cur = cur->mNext;
        }
        if (prev != NULL) {
            elem->mNext = prev->mNext;
            prev->mNext = elem;
        } else {
            elem->mNext = head;
            sSchedElemArray = elem;
        }
    } else {
        elem->mNext = NULL;
        sSchedElemArray = elem;
    }
    sSchedNodeCount++;
}

// Add `obj` to element `i`'s node list, sorted by ascending priority, and
// count it when it carries a direct priority.
static void SchedElem_AddNode(s32 i, s32 prio, CEffectObj* obj) {
    CSchedElem14* elem = &spSchedElemArray[i];
    CSchedNodeC* node = &spSchedNodeArray[sSchedNodeCount];
    CSchedNodeC* prev = NULL;
    CSchedNodeC* cur = elem->mList;
    while (cur != NULL) {
        if (prio < cur->mPrio) {
            break;
        }
        prev = cur;
        cur = cur->mNext;
    }
    node->mNext = NULL;
    node->mPrio = prio;
    node->mObj = obj;
    if (prev != NULL) {
        node->mNext = prev->mNext;
        prev->mNext = node;
    } else {
        node->mNext = elem->mList;
        elem->mList = node;
    }
    if (obj->mObjFlags.mEmitType) {
        elem->mCount++;
    }
    sSchedNodeCount++;
}

// Import from monolib/src/core/code_804E36DC.cpp (retail symbol schedClearItemSlots):
// initialize one pool item (all slots closed).
// (schedClearItemSlots is now CScheduleItem::ClearSlots; stale decl retired.)

// Allocate/initialize the schedule-item pool: round the byte size up to 32,
// record base/count, then run the item initializer over each 0x58-byte item.
u32 SchedItem_AllocPool(u32 size, s32 count) {
    s32 i;
    u32 aligned = (size + 0x1f) & ~0x1f;
    sScheduleItemPool.base = (CScheduleItem*)aligned;
    sScheduleItemPool.count = count;
    sScheduleItemPool.freeCount = 0;
    sScheduleItemPool.lastHandle = 0;
    i = 0;
    s32 off = 0;
    while (i < count) {
        ((CScheduleItem*)((u8*)sScheduleItemPool.base + off))->ClearSlots();
        off += 0x58;
        i++;
    }
    return aligned + count * sizeof(CScheduleItem);
}

// Entry-blob resolver for allocated schedule items (retail symbol
// schedInitItemFromData, monolib/src/core/code_804E36DC.cpp).
// (schedInitItemFromData is now CScheduleItem::InitFromData; stale decl retired.)

// Allocate a free schedule item from the pool ring for (a, b, c): starting
// past the most recently released handle, claim the first slot whose
// mPoolIndex is negative, re-initialize it, stamp its pool index and
// advance the handle cursor. Returns its index, or -1 when the pool is
// full / fully scanned / entry resolution fails.
s16 SchedItem_ClaimFree(void* a, void* b, void* c) {
    CScheduleItem* node = sScheduleItemPool.claim();
    if (node == NULL) {
        return -1;
    }
    if (node->InitFromData(static_cast<u8*>(a), static_cast<const CScheduleEntryData*>(b), static_cast<CSchedule*>(c)) != 0) {
        return node->mPoolIndex;
    }
    return -1;
}

// Release-by-index worker: pool indices are s32, so this layer re-validates
// the index it received. Retail keeps BOTH guards (s16 `handle < 0` in the
// handle-taking entry point and the s32 `index < 0` re-check here) as two
// branches off one compare - at Wii/1.1 a duplicated `x < 0` test on the SAME
// width folds to one branch, but the s16-vs-s32 pair does not (MWCC_CASES
// "duplicated handle guard").
static void SchedItem_ReleaseIndex(s32 index) {
    if (index < 0) {
        return;
    }
    if (sScheduleItemPool.count > index) {
        sScheduleItemPool.lastHandle = index;
        (&sScheduleItemPool.base[index])->ReleaseSlots();
        if (sScheduleItemPool.freeCount > 0) {
            sScheduleItemPool.freeCount--;
        }
    }
}

// Release a schedule item by handle (idempotent for invalid handles).
void SchedItem_ReleaseHandle(s16 handle) {
    if (handle < 0) {
        return;
    }
    SchedItem_ReleaseIndex(handle);
}

// Look up a schedule item by handle; returns NULL for invalid handles.
CScheduleItem* SchedItem_FetchByHandle(s16 handle) {
    if (handle < 0) {
        return NULL;
    }
    bool inRange = handle >= 0 && handle < sScheduleItemPool.count;
    if (inRange) {
        return &sScheduleItemPool.base[handle];
    }
    return NULL;
}


// Allocate/initialize the effect-object pool: round the byte size up to 32,
// record base/count, then run the effect-manager init over each 0x22C-byte
// object.
u32 SchedFx_AllocPool(u32 size, s32 count) {
    s32 i;
    u32 aligned = (size + 0x1f) & ~0x1f;
    sEffectPool.mBase = (CEffectObj*)aligned;
    sEffectPool.mCount = count;
    sEffectPool.mActiveCount = 0;
    sEffectPool.mLastHandle = 0;
    i = 0;
    s32 off = 0;
    while (i < count) {
        EffSys_InitRoot((CEffectObj*)((u8*)sEffectPool.mBase + off));
        off += 0x22c;
        i++;
    }
    return aligned + count * sizeof(CEffectObj);
}

static void SchedFx_ReleaseIndex(s32 index);

// Claim a free effect object from the pool ring for the given init args:
// starting past the most recently released handle, claim the first slot whose
// pool index (s16 at +0x1E) is negative, re-initialize it, stamp its index and
// advance the handle cursor. Runs the effect constructor on the claimed
// object; on constructor failure the object is released again (which also
// rewinds the handle cursor). Returns the object's pool index, or -1 when the pool is
// full or the constructor failed.
s32 SchedFx_ClaimConstruct(ScheduleEntry* entries, CItemEntry* entry, CSchedule* sched,
                           s32 slot, u8 index) {
    CEffectObj* node = sEffectPool.claim();
    if (node == NULL) {
        return -1;
    }
    if (node->Obj_Construct((u8*)entries, reinterpret_cast<const EffInitBlob*>(entry), sched,
                            slot, index) == 0) {
        // Constructor failed: release the object again.
        SchedFx_ReleaseIndex(node->mPoolSlot);
        return -1;
    }
    return node->mPoolSlot;
}

// Release-by-index worker (s32 pool index; see SchedItem_ReleaseIndex for the
// duplicated-guard rule this reproduces in the retail bytes).
static void SchedFx_ReleaseIndex(s32 index) {
    if (index < 0) {
        return;
    }
    if (sEffectPool.mCount > index) {
        sEffectPool.mLastHandle = index;
        EffRoot_InitDefaults(&sEffectPool.mBase[index]);
        if (sEffectPool.mActiveCount > 0) {
            sEffectPool.mActiveCount--;
        }
    }
}

// Release an effect object handle: remember it, run the effect-manager
// release, and drop the active-object count.
void SchedFx_ReleaseHandle(s16 handle) {
    if (handle < 0) {
        return;
    }
    SchedFx_ReleaseIndex(handle);
}

u32 SchedFx_CountActive() { return sEffectPool.mActiveCount; }

u32 SchedFx_CountTotal() { return sEffectPool.mCount; }

// Look up an effect object by handle; NULL for out-of-range handles.
CEffectObj* SchedFx_FetchByHandle(s16 handle) {
    if (handle < 0) {
        return NULL;
    }
    bool inRange = handle >= 0 && handle < sEffectPool.mCount;
    if (inRange) {
        return &sEffectPool.mBase[handle];
    }
    return NULL;
}

// Effect-node pool element initializer (monolib/src/effect/code_804CC2B8.cpp).
// The owning header conflicts with this TU's gEffectSystem view, so use the
// real C++ declaration locally.


// table: round the byte size up twice (32-byte granularity), record the pool
// base/count, run the node initializer over each element, then zero the
// follow-on table (returning its end pointer).
u8* SchedNode_AllocPool(u32 size, s32 count) {
    s32 i;
    u32 a = (size + 0x1f) & ~0x1f;
    u32 base = (a + 0x1f) & ~0x1f;
    sEffectNodePool.mCount = count;
    sEffectNodePool.mBase = (EffectScene*)base;
    sEffectNodePool.mField08 = 0;
    sEffectNodePool.mLastHandle = 0;
    i = 0;
    s32 off = 0;
    while (i < count) {
        EffFxInitStructLinks((EffectScene*)((u8*)sEffectNodePool.mBase + off));
        off += 0x338;
        i++;
    }
    spEffectNodeWork = (void*)((base + count * 0x338 + 0x1f) & ~0x1f);
    s32 sz = count * 0x34;
    memset(spEffectNodeWork, 0, sz);
    return (u8*)spEffectNodeWork + sz;
}

// Allocate a free effect node from the pool ring: starting past the most
// recently released handle, claim the first slot whose mark is negative
// (free), re-initialize it, stamp it with its index and advance the handle
// cursor. Returns its mark, or -1 when the pool is full / fully scanned.
s32 SchedNode_ClaimActivate(const EffSrc3* src) {
    EffectScene* node = sEffectNodePool.claim();
    if (node == NULL) {
        return -1;
    }
    EffFxInitSceneFromSrc(node, src);
    return node->mIndex;
}


// Release-by-index worker (s32 pool index; see SchedItem_ReleaseIndex).
static void SchedNode_ReleaseIndex(s32 index) {
    if (index < 0) {
        return;
    }
    if (sEffectNodePool.mCount > index) {
        sEffectNodePool.mLastHandle = index;
        EffFxReleaseScene(&sEffectNodePool.mBase[index]);
        if (sEffectNodePool.mField08 > 0) {
            sEffectNodePool.mField08--;
        }
    }
}

// Release an effect node by handle (idempotent for invalid handles).
void SchedNode_ReleaseHandle(s16 handle) {
    if (handle < 0) {
        return;
    }
    SchedNode_ReleaseIndex(handle);
}

u32 SchedNode_CountTotal() { return sEffectNodePool.mCount; }

// Look up an effect node by index; NULL for out-of-range indices.
EffectScene* SchedNode_FetchByIndex(s32 index) {
    if (index < 0) {
        return NULL;
    }
    bool inRange = index >= 0 && index < sEffectNodePool.mCount;
    if (inRange) {
        return &sEffectNodePool.mBase[index];
    }
    return NULL;
}

// Indexed handle lookup: returns the sbss pointer-slot value advanced by
// arg*0x34 (retail folds the constant slot address into an sda21 load).
u8* SchedNode_FetchSlotPtr(s32 arg) {
    if (arg < 0) {
        return NULL;
    }
    // Indexed 0x34-stride table: retail already multiplies (mulli), so the
    // typed indexed access matches.
    return ((u8(*)[0x34])spEffectNodeWork)[arg];
}


// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.bss] 0x80660038-0x80661748 (0x1710 = 5904B) zero-fill
u8 sGradSinTable[2880];
u8 sCosTable[2880];
CTexLoadCacheEntry sTexLoadCache[8];
CScheduleItemPool sScheduleItemPool;
CEffectPool sEffectPool;
CEffectNodePool sEffectNodePool;
// [.sbss] 0x80665A20-0x80665A50 (48B) zero-fill (80665A20..80665A40 already defined above)
void* spEffectNodeWork;
u8 sSchedScratch[8];
