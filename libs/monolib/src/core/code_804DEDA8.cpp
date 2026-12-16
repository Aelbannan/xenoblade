// Auto-scaffolded catalog TU for monolib/src/core/code_804DEDA8
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>

#include <string.h>

#include "monolib/core/CSchedule.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/effect/CERand.hpp"

#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/MemManager.hpp"
#include <revolution/GX.h>

// View of ml::CVec3::zero through a plain POD so copies emit lwz/stw words.
#define schedZero (*(AnimVec3*)&ml::CVec3::zero)

// View of ml::CVec4::zero through a plain POD so copies emit lwz/stw words.
#define schedZero4 (*(AnimVec4*)&ml::CVec4::zero)

// View of ml::CVec3::unit through a plain POD so copies emit lwz/stw words.
#define schedUnit (*(AnimVec3*)&ml::CVec3::unit)

// 0x14-stride entry element: type tag followed by a 16-byte vector.
struct CEntryWide4Elem {
    u16 mType;      // 0x00 (0x4000 = terminator)
    u8 _pad02[2];
    AnimVec4 mVec;  // 0x04
};

// 0x10-stride entry element: type tag followed by a vector.
struct CEntryVecElem {
    u16 mType;      // 0x00 (0x4000 = terminator)
    u8 _pad02[2];
    AnimVec3 mVec;  // 0x04
};

// 0x28-stride entry element: type tag followed by three vectors.
struct CEntryWideElem {
    u16 mType;      // 0x00 (0x4000 = terminator)
    u8 _pad02[2];
    AnimVec3 mV0;   // 0x04 -> item + 0x0C
    AnimVec3 mV1;   // 0x10 -> item + 0x18
    AnimVec3 mV2;   // 0x1C -> item + 0x24
};

// 8-byte element of the entry array returned by SchedEntry_ResolveElem (f32 at +4).
struct CEntryFloatElem {
    u8 mPad[4];   // 0x00
    f32 mF32;     // 0x04
};

// 8-byte entry element carrying two u16 frame values (read by SchedAnim_BlendFrameU16
// and the channel lerp in SchedAnim_AdvanceColor8).
struct CEntryU16PairElem {
    u8 mPad[4];  // 0x00
    u16 mA;      // 0x04
    u16 mB;      // 0x06
};

// MemManager-glob view (gEffectSystem) used by the schedule resource
// manager: flag halfword + allocation handle. Padded past the sdata size
// threshold so MWCC uses the retail lis/@ha + offset addressing (the real
// object is a larger singleton, not sdata).
struct CSchedMemGlob {
    u16 : 3;              // 0x00 bits 15..13
    u16 mResBank : 1;     // bit 12: resource bank bound to new entries
    u16 : 1;              // bit 11
    u16 mMem1Active : 1;  // bit 10: MEM1 allocator active
    u16 : 10;
    u16 mPad02;    // 0x02
    u32 mHandle;   // 0x04
    u8 mPad08[8];  // 0x08..0x10
};
extern CSchedMemGlob gEffectSystem;

// The float constants used by the schedule anim helpers are written as
// literals at their use sites; MWCC emits the retail .sdata2 pool entries.

// Signed integer to float conversion for the random-unit helpers.
static inline f32 s32ToF32(s32 v) {
    return (f32)v;
}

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

// Destructor of the static schedule-resource manager (object at 0x804DF068):
// release the two heap arrays and the MemManager block, then zero the object.
// extern "C" keeps the symbol/reloc name matching retail (__dt__804DF068).
// Definition sits below SchedRes_ReleaseEntries so MWCC's same-TU IPA cannot prove it
// leaves the pool globals untouched (retail reloads them per iteration).
struct CResEntry;
extern "C" void __dt__804DF068(CResEntry* entry);

// Lookup-table object shared by SchedRes_LookupKeyIndexed / SchedRes_ResetAnimViaTable / SchedRes_FindValueByKey
// (SchedRes_EntryByIndex reads the same object's res-table pointer at +0x10).
struct ResTable;  // defined below; only the pointer at +0x10 is read here.
struct CResLookupEntry {
    void* mValue; // 0x00
    void* mKey;   // 0x04
};

// One chunk of a schedule resource's chunk chain.
struct SchedResChunk {
    u32 mSize;       // 0x00 byte distance to the next chunk
    u16 mType;       // 0x04 chunk kind (0 = end of chain)
    u8 _06[2];       // 0x06
    u8 mHead[0x18];  // 0x08 node header (lookup value)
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
// __dt__804DEDCC: {value,key} node pairs at 0x08, model ResFiles at 0x0C and
// the res-table chunk at 0x10.
struct CResEntry {
    u8 mField00;                     // 0x00
    u8 mHeapFlag : 1;                // 0x01 bit 7: bound while the MEM1 heap was active
    u8 : 7;
    u8 mCount;                       // 0x02 number of {value,key} entries
    u8 mTableCount;                  // 0x03 number of model ResFiles
    u32 mKey;                        // 0x04 resource data (also the lookup key)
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

extern u8 sTexLoadCache[0x60]; // .bss buffer cleared by SchedRes_ClearBuf60

// Zero a 0x60-byte global buffer (tail call to memset).
void SchedRes_ClearBuf60() {
    memset(sTexLoadCache, 0, 0x60);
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

// 12-byte last-loaded-texture cache entry (array at sTexLoadCache).
// name-guess: CTexLoadCacheEntry (sTexLoadCache element layout).
struct CTexLoadCacheEntry {
    CTexLoader* mMgr; // 0x00
    s32 mKey;   // 0x04
    s32 mWrap;  // 0x08
};

// Load texture `index` of `mgr` into tex map slot `texMap` with wrap mode
// `wrapMode`, unless that exact combination is already the cached last load
// (the cache is indexed by tex map slot).
extern "C" void SchedTexLoadCached(CTexLoader* mgr, s32 index, GXTexMapID texMap,
                   GXTexWrapMode wrapMode) {
    CTexLoadCacheEntry* cache = (CTexLoadCacheEntry*)sTexLoadCache;
    if (!(cache[texMap].mMgr == mgr && index == cache[texMap].mKey &&
          wrapMode == cache[texMap].mWrap)) {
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
        cache[texMap].mMgr = mgr;
        cache[texMap].mKey = index;
        cache[texMap].mWrap = wrapMode;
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

extern "C" u8* SchedRes_EntryByIndex(CResEntry* lookup, int index) {
    ResTable* base = lookup->mResTable;
    ResTableIndex* entries = (ResTableIndex*)((u8*)base + base->indexOffset);
    return (u8*)base + entries[index].offset;
}

// Look up mTable[index]; a non-zero entry is handed to CScn::createModel.
// The -1 argument is dead at the callee (createModel passes 8 in r5).
extern "C" CScnItemModel* SchedRes_ResetAnimViaTable(CResEntry* lookup, CScn* scene, int index) {
    nw4r::g3d::ResFileData* entry = lookup->mTable[index];
    if (entry != 0) {
        return scene->createModel(entry, -1);
    }
    return 0;
}

// Search the entry table for a matching key and return its value.
extern "C" void* SchedRes_FindValueByKey(CResEntry* lookup, ScheduleEntry* key) {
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
#pragma auto_inline off  // noinline-ok: local one-shot helpers; -ipa off / -inline noauto both shrink __dt__804DEDCC and break extab-gate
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

// Element destructor placeholder: retail callers test a nonzero
// "destroyed" result. extern "C" keeps the symbol/reloc name matching
// retail (__dt__804DEDCC); definition sits below SchedRes_FindOrClaim so MWCC's
// same-TU IPA cannot inline it into the free-slot scan.
// Resource-chain manager (retail symbol __dt__804DEDCC): allocates the
// entry's node/index arrays from the resource descriptor's count bytes,
// walks the chunked resource chain at entry+0x20 building free lists,
// then conditionally tears down. Returns 0 only on full teardown.
struct SchedResData;
extern "C" int __dt__804DEDCC(CResEntry* entry, SchedResData* res, u32 flagBit);

// Find the schedule-resource entry whose key matches `key`; if no live
// entry matches and the pool still has capacity, claim the first free
// (key == 0) entry instead. Returns 1 when an entry was claimed/found.
extern "C" s32 SchedRes_FindOrClaim(u32 key) {
    CResEntry* p = spSchedResTable;
    s32 n = sSchedResCount;
    u8 found = 0;
    if (n > 0) {
        CResEntry* q = p;
        s32 c = n;
        do {
            if (q->mKey != 0 && key == q->mKey) {
                found = 1;
                break;
            }
            q++;
        } while (--c);
    }
    if (found != 0) {
        return 1;
    }
    if (n <= sSchedResLiveCount[0]) {
        return 0;
    }
    // bool-normalize the MEM1-active flag via the neg/or/srwi idiom
    s32 flagBit = gEffectSystem.mResBank;
    flagBit = (u32)(-flagBit | flagBit) >> 31;
    if (n > 0) {
        CResEntry* q = p;
        s32 c = n;
        do {
            if (q->mKey == 0) {
                if (__dt__804DEDCC(q, (SchedResData*)key, (u32)flagBit) != 0) {
                    sSchedResLiveCount[0]++;
                    return 1;
                }
                return 0;
            }
            q++;
        } while (--c);
    }
    return 0;
}

#pragma push
#pragma auto_inline off  // noinline-ok: local one-shot helpers; -ipa off / -inline noauto both shrink __dt__804DEDCC and break extab-gate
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
    if (gEffectSystem.mMem1Active) {
        if (entry->mKey != 0) {
            mtl::MemManager::deallocate((void*)entry->mKey);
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
extern "C" int __dt__804DEDCC(CResEntry* entry, SchedResData* res, u32 flagBit) {
    if (res == NULL) {
        return 0;
    }
    if (res->mNodeCount != 0) {
        u32 max = mtl::MemManager::getMaxAllocSize(gEffectSystem.mHandle);
        u32 size = res->mNodeCount * sizeof(CResLookupEntry);
        CResLookupEntry* entries;
        if (size <= max) {
            entries = (CResLookupEntry*)mtl::MemManager::allocate_array(size, gEffectSystem.mHandle);
        } else {
            entries = NULL;
        }
        entry->mEntries = entries;
    }
    if (res->mTableCount != 0) {
        u32 max = mtl::MemManager::getMaxAllocSize(gEffectSystem.mHandle);
        u32 size = res->mTableCount * sizeof(nw4r::g3d::ResFileData*);
        nw4r::g3d::ResFileData** table;
        if (size <= max) {
            table = (nw4r::g3d::ResFileData**)mtl::MemManager::allocate_array(size, gEffectSystem.mHandle);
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
                entry->mEntries[entry->mCount].mValue = chunk->mHead;
                entry->mEntries[entry->mCount].mKey = chunk->mBody;
                entry->mCount++;
            }
            chunk = chunk->next();
            break;
        case 5:
            break;
        }
    }
    entry->mKey = (u32)res;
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
extern "C" s32 SchedRes_ReleaseEntries(u32 key) {
    // bool-normalize via the neg/or/srwi idiom (MWCC_CASES: (u32)(-x|x)>>31,
    // neg operand FIRST, (u32) cast -> logical srwi).
    s32 flagBit = gEffectSystem.mResBank;
    flagBit = (u32)(-flagBit | flagBit) >> 31;
    if (key != 0) {
        CResEntry* p = spSchedResTable;
        for (s32 j = 0; j < sSchedResCount; j++, p++) {
            if (p->mKey != 0 && key == p->mKey &&
                (u32)(-p->mHeapFlag | p->mHeapFlag) >>
                        31 ==
                    flagBit) {
                __dt__804DF068(p);
                if (sSchedResLiveCount[0] > 0) {
                    sSchedResLiveCount[0]--;
                }
                return 1;
            }
        }
        return 0;
    }
    {
        CResEntry* base = spSchedResTable;
        for (s32 i = 0; i < sSchedResCount; i++) {
            CResEntry* e = &base[i];
            if (e->mKey != 0 &&
                (u32)(-e->mHeapFlag | e->mHeapFlag) >>
                        31 ==
                    flagBit) {
                __dt__804DF068(e);
                if (sSchedResLiveCount[0] > 0) {
                    sSchedResLiveCount[0]--;
                }
            }
        }
    }
    return 1;
}

// Definition moved below SchedRes_ReleaseEntries (see prototype above).
#pragma push
#pragma auto_inline off  // noinline-ok: local one-shot helpers; -ipa off / -inline noauto both shrink __dt__804DEDCC and break extab-gate
extern "C" void __dt__804DF068(CResEntry* entry) {
    SchedRes_FreeEntry(entry);
}
#pragma pop

// Look up a schedule-resource entry by key; resolve its value through the
// entry's lookup table (SchedRes_LookupKeyIndexed) and report the entry/value pointers.
// Returns 1 on a match, 0 otherwise.
extern "C" s32 SchedRes_FindEntryValue(CResEntry** outEntry, u32* outValue, u32 key, u32 index) {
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
// priority list (lbl_eu_80665A30) and holding its own sorted list of 0xC-stride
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

CSchedElem14* lbl_eu_80665A30;
CSchedElem14* spSchedElemArray;
CSchedNodeC* spSchedNodeArray;
s32 sSchedElemCount;
s32 sSchedNodeCount;

// (Re)allocate the schedule-resource element arrays: 0x14-byte and 0xC-byte
// tables sized to `count`, each allocated from the MemManager handle when it
// fits the region's max alloc size (else NULL). Records the count in
// sSchedElemCount and clears the live counter first.
extern "C" void SchedRes_AllocElemTables(u32 count) {
    lbl_eu_80665A30 = 0;
    u32 s1 = count * 0x14;
    if (s1 <= mtl::MemManager::getMaxAllocSize(gEffectSystem.mHandle)) {
        spSchedElemArray =
            (CSchedElem14*)mtl::MemManager::allocate_array(s1, gEffectSystem.mHandle);
    } else {
        spSchedElemArray = NULL;
    }
    u32 s2 = count * 0xc;
    if (s2 <= mtl::MemManager::getMaxAllocSize(gEffectSystem.mHandle)) {
        spSchedNodeArray =
            (CSchedNodeC*)mtl::MemManager::allocate_array(s2, gEffectSystem.mHandle);
    } else {
        spSchedNodeArray = NULL;
    }
    sSchedElemCount = count;
}


// Release the schedule-resource arrays (element dtor).
void __dt__804DF744() {
    CSchedElem14* p1 = spSchedElemArray;
    lbl_eu_80665A30 = 0;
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
// CEffectObj in CScheduleItem.hpp is a partial view of the 0x22C-byte elements.
// Import from monolib/src/effect/code_804C8718.cpp (retail symbol
// EffSys_InitRoot): effect-manager initializer, run per pool element.
extern "C" void EffSys_InitRoot(CEffectObj* obj);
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
struct CEffectNode {
    s16 mMark;        // 0x00: allocation mark; < 0 marks the slot free
    u8 mData[0x336];  // 0x02..0x338
};
struct EffectStruct;
void EffFxInitStructLinks(EffectStruct* self);
struct CEffectNodePool {
    CEffectNode* mBase;    // 0x00: node array
    s32 mCount;            // 0x04: number of entries
    s32 mField08;          // 0x08: claimed nodes
    s32 mLastHandle;       // 0x0C: most recently released handle

    // Claim the first free node of the ring, starting at the most recently
    // released handle: re-initialize it, stamp its index and move the cursor
    // past it. NULL when the pool is full or every slot is taken.
    CEffectNode* claim() {
        if (mField08 < mCount) {
            s32 idx = mLastHandle;
            s32 last = idx;
            do {
                if (mBase[idx].mMark < 0) {
                    EffFxInitStructLinks(reinterpret_cast<EffectStruct*>(&mBase[idx]));
                    mBase[idx].mMark = idx;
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

// Effect-manager release (monolib/src/effect/code_804C8718.cpp).
extern "C" void EffRoot_InitDefaults(CEffectObj* obj);

// Effect-object constructor (monolib/src/effect/code_804C8718.cpp).
// EffObject is the full view of the 0x22C-byte pool element defined in that
// TU; this TU declares only the member it calls.
struct EffInitBlob;
struct EffObject {
    s32 Obj_Construct(const u8* base, const EffInitBlob* data, void* arg6, s32 arg7, u8 arg8);
};
//

// Re-initialize the schedule resource tables: clear both element arrays and
// reset the pool counters.
void SchedRes_ReinitTables() {
    lbl_eu_80665A30 = 0;
    memset(spSchedElemArray, 0, (u32)sSchedElemCount * 0x14);
    memset(spSchedNodeArray, 0, (u32)sSchedElemCount * 0xC);
    sSchedNodeCount = 0;
}

void SchedRes_ClearLiveCount() { lbl_eu_80665A30 = 0; }

static void SchedElem_BindFree(s32 i, CSchedule* sched, s32 prio, CEffectObj* obj, f32 delta);
static void SchedElem_AddNode(s32 i, s32 prio, CEffectObj* obj);

// Register `obj` with the schedule-resource element of `sched`: the first
// element keyed by `sched` gets a new node (SchedElem_AddNode); if a free
// element comes first it is bound to `sched` instead (SchedElem_BindFree).
extern "C" void SchedElem_ClaimNode(CSchedule* sched, s32 prio, CEffectObj* obj, f32 delta) {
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
    CSchedElem14* head = lbl_eu_80665A30;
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
            lbl_eu_80665A30 = elem;
        }
    } else {
        elem->mNext = NULL;
        lbl_eu_80665A30 = elem;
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
extern "C" CScheduleItem* SchedItem_AllocPool(u32 size, s32 count) {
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
    return (CScheduleItem*)aligned + count;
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
extern "C" CEffectObj* SchedFx_AllocPool(u32 size, s32 count) {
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
    return (CEffectObj*)aligned + count;
}

static void SchedFx_ReleaseIndex(s32 index);

// Claim a free effect object from the pool ring for the given init args:
// starting past the most recently released handle, claim the first slot whose
// pool index (s16 at +0x1E) is negative, re-initialize it, stamp its index and
// advance the handle cursor. Runs the effect constructor on the claimed
// object; on constructor failure the object is released again (which also
// rewinds the handle cursor). Returns the object's pool index, or -1 when the pool is
// full or the constructor failed.
extern "C" s32 SchedFx_ClaimConstruct(const u8* base, const u8* data, u8* arg3, s32 arg4,
                  u8 arg5) {
    CEffectObj* node = sEffectPool.claim();
    if (node == NULL) {
        return -1;
    }
    if (reinterpret_cast<EffObject*>(node)->Obj_Construct(
            base, reinterpret_cast<const EffInitBlob*>(data), arg3, arg4, arg5) == 0) {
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
struct EffectStruct;
void EffFxInitStructLinks(EffectStruct* self);


// table: round the byte size up twice (32-byte granularity), record the pool
// base/count, run the node initializer over each element, then zero the
// follow-on table (returning its end pointer).
u8* SchedNode_AllocPool(u32 size, s32 count) {
    s32 i;
    u32 a = (size + 0x1f) & ~0x1f;
    u32 base = (a + 0x1f) & ~0x1f;
    sEffectNodePool.mCount = count;
    sEffectNodePool.mBase = (CEffectNode*)base;
    sEffectNodePool.mField08 = 0;
    sEffectNodePool.mLastHandle = 0;
    i = 0;
    s32 off = 0;
    while (i < count) {
        EffFxInitStructLinks(reinterpret_cast<EffectStruct*>((u8*)sEffectNodePool.mBase + off));
        off += 0x338;
        i++;
    }
    spEffectNodeWork = (void*)((base + count * 0x338 + 0x1f) & ~0x1f);
    s32 sz = count * 0x34;
    memset(spEffectNodeWork, 0, sz);
    return (u8*)spEffectNodeWork + sz;
}

// Effect-node activator (monolib/src/effect/code_804CC2B8.cpp,
// retail symbol EffFxInitSceneFromSrc).
extern "C" void EffFxInitSceneFromSrc(CEffectNode* node, CScheduleItem* item);

// Allocate a free effect node from the pool ring: starting past the most
// recently released handle, claim the first slot whose mark is negative
// (free), re-initialize it, stamp it with its index and advance the handle
// cursor. Returns its mark, or -1 when the pool is full / fully scanned.
extern "C" s32 SchedNode_ClaimActivate(CScheduleItem* item) {
    CEffectNode* node = sEffectNodePool.claim();
    if (node == NULL) {
        return -1;
    }
    EffFxInitSceneFromSrc(node, item);
    return node->mMark;
}

// Import: effect-node pool element destructor (monolib/src/effect/
// code_804CC2B8.cpp, retail symbol __dt__804CC2E4). The node class is not
// decompiled yet; the element is passed as its opaque 0x338-byte view.
extern "C" void __dt__804CC2E4(CEffectNode* node);

// Release-by-index worker (s32 pool index; see SchedItem_ReleaseIndex).
static void SchedNode_ReleaseIndex(s32 index) {
    if (index < 0) {
        return;
    }
    if (sEffectNodePool.mCount > index) {
        sEffectNodePool.mLastHandle = index;
        __dt__804CC2E4((CEffectNode*)&sEffectNodePool.mBase[index]);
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
CEffectNode* SchedNode_FetchByIndex(s32 index) {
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

// Pick a random entry from a run of equal u16 values in a schedule entry
// blob. `base` holds u16 items `stride` bytes apart; the scan starts at
// `start` and continues while items equal the first (0x4000 is the
// terminator that ends the scan). When the run is longer than one item a
// random item is chosen: *out1 = start + rand, *out2 = run len - rand, and
// that item's pointer is returned; a single-item run stores start / 1.
u8* SchedEntry_PickRandom(u8* base, u32 stride, s32 start, u8* out1, u8* out2) {
    s32 i;
    u16 first = *(u16*)(base + stride * start);
    u8* result = base + stride * start;
    if (first != 0x4000) {
        s32 count = 1;
        i = start + 1;
        u8* p = base + stride * i;
        u16 v;
        while ((v = *(u16*)p) != 0x4000 && v == first) {
            i++;
            count++;
            p = base + stride * i;
        }
        if (count > 1) {
            s32 r = ml::math::mtRand(count);
            s32 idx = start + r;
            *out1 = (u8)idx;
            result = base + stride * idx;
            *out2 = (u8)(count - r);
        } else {
            *out1 = (u8)start;
            *out2 = 1;
        }
    }
    return result;
}

// Entry-blob element accessed by SchedEntry_ResolveElem (s16 fields at +4/+6).
struct CEntryElem {
    u16 mField00;    // 0x00: element type (0x4000 = terminator)
    s16 mField02;    // 0x02
    s16 mField04;    // 0x04
    s16 mField06;    // 0x06
    u8 mBytes08[4];  // 0x08: four channel bytes (0x10-stride elements)
    f32 mField0C;    // 0x0C: scalar channel (0x10-stride elements)
    f32 mField10;    // 0x10: scalar channel (0x14-stride elements)
};                   // stride 0x14 for spline-mode entry blobs

// 0x10-stride element kind with a vec3 at +0x04 (SchedAnim_LerpVec24 /
// SchedAnim_RefreshScaleVec): 4 + 12 = 16 = the caller stride.
struct CEntryVec10 {
    u8 _00[4];       // 0x00
    ml::CVec3 mVec;  // 0x04 lerped triple
};

// Entry-blob interpreter (retail symbol SchedEntry_ResolveElem): resolves the element
// for an anim item by walking the blob with SchedEntry_PickRandom. Guards on the
// item flag byte (bit 7 armed, bit 3 clear), honors each candidate's u16
// limit against mField00, applies the per-object channel mask at obj+0x59,
// quantizes mField00 modulo the chosen element's limit, and advances
// mField00 by the caller rate. Returns the resolved element pointer.
CEntryElem* SchedEntry_ResolveElem(CScheduleItem* itemArg, CEntryElem* entries,
                                     s32 index, void* arg4, f32 f1) {
    CSchedule* obj = static_cast<CSchedule*>(arg4);
    CSchedAnimItem* item = (CSchedAnimItem*)itemArg;
    u8* base = (u8*)entries;
    u32 stride = (u32)index;
    if (!((item->field_0x04 >> 7) & 1)) {
        return NULL;
    }
    if ((item->field_0x04 >> 3) & 1) {
        return NULL;
    }
    u8 first = 1;
    for (;;) {
        u8 start = (u8)(item->mField05 + item->mField07);
        u8* ret = SchedEntry_PickRandom(base, stride, start, &item->mField06, &first);
        u16 lim = *(u16*)ret;
        if (lim == 0x4000) {
            item->field_0x04 |= 8;
            break;
        }
        f32 conv = (f32)lim;
        u8 useMask = 0;
        if (conv <= item->mField00) {
            s8 entryVal = (s8)((u8*)ret)[2];
            if (entryVal >= 0) {
                u8 entryMask = ((u8*)ret)[3];
                u8 take = 1;
                if (entryMask != 0) {
                    s8 m = (s8)obj->field_0x59;
                    u8 hit = 0;
                    if (m != 0) {
                        if ((entryMask & (1 << (m - 1))) != 0) {
                            hit = 1;
                        }
                    }
                    if (hit != 0) {
                        take = 0;
                    }
                }
                if (take == 0) {
                    useMask = 1;
                }
            }
            if (useMask != 0) {
                // accepted: quantize and loop again
                item->mField05 = (u8)entryVal;
                u8* ret2 = SchedEntry_PickRandom(base, stride, ((u8*)ret)[2],
                                         &item->mField05, &item->mField07);
                u16 lim2 = *(u16*)ret2;
                s32 qi = (s32)item->mField00;
                item->mField00 = (f32)(lim2 + (qi % lim2));
                continue;
            }
        }
        // reject path: only proceed when the limit fits mField00 and rate >= 1
        if (!(conv <= item->mField00)) {
            break;
        }
        if (!(0.0f <= f1)) {
            break;
        }
        item->mField05 = item->mField06;
        item->mField07 = first;
        u8* ret3 = SchedEntry_PickRandom(
            base, stride, (u8)(item->mField06 + first), &item->mField06,
            &item->mField07);
        u8 b3 = ((u8*)ret3)[3];
        if (b3 == 0xFF) {
            *(u16*)(obj + 0) |= 0x40;
        } else if ((b3 & 0x80) != 0) {
            u32 i = 0;
            do {
                i++;
            } while ((((s32)b3) >> i) & 1);
            obj->field_0x59 = (u8)(i + 1);
        }
        break;
    }
    u32 off = stride * item->mField05;
    item->mField00 += f1;
    return (CEntryElem*)(base + off);
}

// Paired-single vector lerp kernel (monolib/src/effect/code_804DB938.cpp,
// retail symbol CEVec3LerpPS): out = a + (b - a) * t for three f32s.
extern "C" void CEVec3LerpPS(void* out, const void* a, const void* b, f32 t);

// Frame-span rate helper: reads the u16 frame values at entries[index*span],
// converts them to float (via the 0x43300000 magic-double bit pattern so the
// 2^52 adjustors reference the retail pool labels, docs/MWCC_CASES.md §7i),
// and clamps the result to 1.0. A 0x4000 entry
// (terminator) yields rate 1.0.
f32 SchedAnim_FrameRate(CSchedAnimItem* item, CEntryElem* entries, s32 index) {
    f32 result = 0.0f;
    u16* lo = (u16*)((u8*)entries + index * item->mField05);
    u16 hi = *(u16*)((u8*)entries + index * item->mField06);
    if (hi != 0x4000) {
        f32 frame = item->mField00 - *lo;
        f32 span = (s32)(hi - *lo);
        if (result == span) {
            span = 1.0f;
        }
        f32 rate = 1.0f / span;
        if (frame) {
            result = frame * rate;
            if (result < 0.0f) {
                result = 0.0f;
            } else if (result > 1.0f) {
                result = 1.0f;
            }
        }
    }
    return result;
}

// Initialize one anim item from a 0x28-stride entry blob: reset the frame
// state and copy the selected element's three vectors into item+0x0C/0x18/0x24
// (all zeros when no blob), then run the usual terminator flag check.
extern "C" void SchedAnim_InitVec28(CSchedAnimItem* item, u8* base) {
    item->mField00 = 0.0f;
    item->field_0x04 = 0;
    item->mField05 = 0;
    item->mField07 = 1;
    item->mField06 = 1;
    if (base != NULL) {
        CEntryWideElem* ret = (CEntryWideElem*)SchedEntry_PickRandom(base, 0x28, 0,
                                                             &item->mField05,
                                                             &item->mField07);
        item->mVecScale = ret->mV0;
        item->mVecPos = ret->mV1;
        item->mVecColor = ret->mV2;
        u8 idx = item->mField05 + item->mField07;
        u16 w = *(u16*)(base + idx * 0x28);
        if (w != 0x4000) {
            item->mFlagBit07 = 1;
        } else {
            item->mFlagBit03 = 1;
            item->mFlagBit07 = 0;
        }
    } else {
        item->mVecScale = item->mVecPos = item->mVecColor = schedZero;
    }
}

// Advance the item's three anim vectors: look up entry element 0x28, then
// lerp each of the element's +0x04 / +0x10 / +0x1C vectors toward the
// (frame span & 0xFF)-th element (0x28-byte stride) at `f1`, writing into
// the item's +0x0C / +0x18 / +0x24 vectors.
extern "C" void SchedAnim_AdvanceVec28(CSchedAnimItem* item, CEntryElem* entries, u8* arg3, f32 f1) {
    CEntryElem* ret = SchedEntry_ResolveElem((CScheduleItem*)item, entries, 0x28, arg3, f1);
    if (ret == NULL) {
        return;
    }
    f32 rate = SchedAnim_FrameRate(item, entries, 0x28);
    if (rate < 0.0f) {
        return;
    }
    CEntryWideElem* wide = (CEntryWideElem*)ret;
    CEntryWideElem* b = (CEntryWideElem*)((u8*)ret +
                          ((item->mField06 - item->mField05) & 0xFF) * 0x28);
    CEVec3LerpPS(&item->mField0C, &wide->mV0, &b->mV0, rate);
    CEVec3LerpPS(&item->mField18, &wide->mV1, &b->mV1, rate);
    CEVec3LerpPS(&item->mField24, &wide->mV2, &b->mV2, rate);
}

// Retail duplicate of SchedAnim_InitVec28.
extern "C" void SchedAnim_InitVec28B(CSchedAnimItem* item, u8* base) {
    item->mField00 = 0.0f;
    item->field_0x04 = 0;
    item->mField05 = 0;
    item->mField07 = 1;
    item->mField06 = 1;
    if (base != NULL) {
        CEntryWideElem* ret = (CEntryWideElem*)SchedEntry_PickRandom(base, 0x28, 0,
                                                             &item->mField05,
                                                             &item->mField07);
        item->mVecScale = ret->mV0;
        item->mVecPos = ret->mV1;
        item->mVecColor = ret->mV2;
        u8 idx = item->mField05 + item->mField07;
        u16 w = *(u16*)(base + idx * 0x28);
        if (w != 0x4000) {
            item->mFlagBit07 = 1;
        } else {
            item->mFlagBit03 = 1;
            item->mFlagBit07 = 0;
        }
    } else {
        item->mVecScale = item->mVecPos = item->mVecColor = schedZero;
    }
}

// Same anim-vector refresh as SchedAnim_AdvanceVec28 (retail duplicate body).
extern "C" void SchedAnim_AdvanceVec28B(CSchedAnimItem* item, CEntryElem* entries, u8* arg3, f32 f1) {
    CEntryElem* ret = SchedEntry_ResolveElem((CScheduleItem*)item, entries, 0x28, arg3, f1);
    if (ret == NULL) {
        return;
    }
    f32 rate = SchedAnim_FrameRate(item, entries, 0x28);
    if (rate < 0.0f) {
        return;
    }
    CEntryWideElem* wide = (CEntryWideElem*)ret;
    CEntryWideElem* b = (CEntryWideElem*)((u8*)ret +
                          ((item->mField06 - item->mField05) & 0xFF) * 0x28);
    CEVec3LerpPS(&item->mField0C, &wide->mV0, &b->mV0, rate);
    CEVec3LerpPS(&item->mField18, &wide->mV1, &b->mV1, rate);
    CEVec3LerpPS(&item->mField24, &wide->mV2, &b->mV2, rate);
}

// Re-roll the two slot frame lengths of an anim item: for each channel draw
// mtRand, blend it with the float preceding the blob (or 1.0 when absent)
// into the channel rate (+0x14 / +0x10), then quantize the selected entry
// element's u16 frame count against the new rate into the slot pair
// (+0x0E / +0x0C). Finally run the usual terminator flag check.
extern "C" void SchedAnim_RerollSlots(CSchedAnimItem* item, u8* base) {
    item->mField00 = 0.0f;
    item->field_0x04 = 0;
    item->mField05 = 0;
    item->mField07 = 1;
    item->mField06 = 1;
    item->mSlot0E = 1;
    item->mSlot0C = 1;
    item->mField14 = 1.0f;
    item->mField10 = 1.0f;
    if (base != NULL) {
        CEntryU16PairElem* first = (CEntryU16PairElem*)base;
        item->mSlot0E = first->mA;
        item->mSlot0C = first->mB;
        if ((base != NULL ? *(f32*)(base - 8) : 0.0f) != 0.0f ||
            (base != NULL ? *(f32*)(base - 4) : 0.0f) != 0.0f) {
            item->mFlagBit04 = 1;
        }
        CEntryU16PairElem* elem = (CEntryU16PairElem*)(base + item->mField05 * 8);

        f32 d = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        f32 scale;
        if (base != NULL) {
            scale = *(f32*)(base - 8);
        } else {
            scale = 0.0f;
        }
        f32 t = 1.0f - d * scale;
        item->mField14 = t;
        s32 v = (f32)elem->mA * t;
        if ((u16)v != 0) {
            item->mSlot0E = v;
        }

        d = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        if (base != NULL) {
            scale = *(f32*)(base - 4);
        } else {
            scale = 0.0f;
        }
        t = 1.0f - d * scale;
        item->mField10 = t;
        v = (f32)elem->mB * t;
        if ((u16)v != 0) {
            item->mSlot0C = v;
        }

        u8 idx = item->mField05 + item->mField07;
        if (*(u16*)(base + idx * 8) != 0x4000) {
            item->mFlagBit07 = 1;
        } else {
            item->mFlagBit03 = 1;
            item->mFlagBit07 = 0;
        }
    }
}

// Blend the two u16 frame values of an 8-stride entry element toward their
// run-end targets using random factors derived from two mtRand draws scaled
// by the floats preceding the blob (-8 / -4); results land in the item's rate
// floats (+0x10/+0x14) and slot handle pair (+0x0E/+0x0C).
extern "C" void SchedAnim_BlendFrameU16(CSchedAnimItem* item, u8* base) {
    if (base == NULL) {
        return;
    }
    if (((item->field_0x04 >> 4) & 1) == 0) {
        return;
    }
    CEntryU16PairElem* ret = (CEntryU16PairElem*)(base + item->mField05 * 8);
    s32 rdraw = ml::math::mtRand();
    f32 rnd = (f32)rdraw / 2147483600.0f - 0.5f;
    f32 scale;
    if (base != NULL) {
        scale = *(f32*)(base - 8);
    } else {
        scale = 0.0f;
    }
    f32 t = 1.0f - rnd * scale;
    item->mField14 = t;
    u16 aw = ret->mA;
    f32 fha = aw;
    s32 v = (s32)(fha * t);
    if ((v & 0xFFFF) != 0) {
        item->mSlot0E = (s16)v;
    }
    rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
    if (base != NULL) {
        scale = *(f32*)(base - 4);
    } else {
        scale = 0.0f;
    }
    t = 1.0f - rnd * scale;
    item->mField10 = t;
    u16 bw = ret->mB;
    f32 fhb = bw;
    v = (s32)(fhb * t);
    if ((v & 0xFFFF) != 0) {
        item->mSlot0C = (s16)v;
    }
}

// Advance the item's two color channels: lerp the selected 8-stride entry
// element's two u16 values toward their run-end targets at the current rate,
// scaling channel A by the item's 0x14 factor (stored to slot +0x0E), and
// deriving channel B from a constant chain fed by the item's 0x10 factor and
// channel A's quantized result (stored to slot +0x0C).
extern "C" void SchedAnim_AdvanceColor8(CSchedAnimItem* item, CEntryElem* entries, u8* arg3,
                   f32 f1) {
    CEntryU16PairElem* ret =
        (CEntryU16PairElem*)SchedEntry_ResolveElem((CScheduleItem*)item, entries, 8, arg3, f1);
    if (ret != NULL) {
        f32 rate = SchedAnim_FrameRate(item, entries, 8);
        if (!(rate < 0.0f)) {
            // Channel A: lerped toward the run-end element and scaled.
            f32 a0 = ret->mA;
            f32 a1 = ((CEntryU16PairElem*)((u8*)ret + (item->mField06 - item->mField05) * 8))->mA;
            item->mSlot0E = __OSf32tou16((rate * (a1 - a0) + a0) * item->mField14);
            // Channel B: lerped, scaled and offset, then re-quantized.
            f32 b0 = ret->mB;
            f32 b1 = ((CEntryU16PairElem*)((u8*)ret + (item->mField06 - item->mField05) * 8))->mB;
            u16 q = __OSf32tou16(10.0f * (0.001f + (rate * (b1 - b0) + b0) * item->mField10));
            item->mSlot0C = 0.1f * q;
        }
    }
}

// Initialize one anim item from a 0x14-stride entry blob with a random
// direction vector: reset the frame state, copy the selected element's first
// vector into item+0x10, clear the 2-bit deviation field based on the blob
// header byte, then (when the scale factor preceding the blob exceeds 1.0)
// fill item+0x1C with a random vector, normalize it and scale everything by
// that factor; otherwise zero it.
void SchedAnim_InitRandDir14(CSchedAnimItem* item, u8* base, f32* ref) {
    item->mField00 = 0.0f;
    item->field_0x04 = 0;
    item->mField05 = 0;
    item->mField07 = 1;
    item->mField06 = 1;
    item->mRef0 = ref;
    if (base != NULL) {
        CEntryWideElem* ret =
            (CEntryWideElem*)SchedEntry_PickRandom(base, 0x14, 0, &item->mField05,
                                                   &item->mField07);
        *(AnimVec3*)&item->mField10 = ret->mV0;
        // A zero header byte marks a fixed (non-deviating) entry.
        item->mScaleFlag = (base != NULL ? base[-0xE] : 1) == 0;
        item->mField28 = item->mScaleFlag ? 0.0f : ret->mV1.x;
        f32 scale = base != NULL ? *(f32*)(base - 0xC) : 0.0f;
        if (scale > 0.0f) {
            CERand::randVec((ml::CVec3*)&item->mField1C);
            if (item->mField1C * item->mField1C + item->mField20 * item->mField20 +
                    item->mField24 * item->mField24 == 0.0f) {
                *(AnimVec3*)&item->mField1C = schedZero;
            } else {
                PSVECNormalize((const Vec*)&item->mField1C, (Vec*)&item->mField1C);
            }
            *(nw4r::math::VEC3*)&item->mField1C *= scale;
        } else {
            *(AnimVec3*)&item->mField1C = schedZero;
        }
        u8 idx = item->mField05 + item->mField07;
        if (*(u16*)(base + idx * 0x14) != 0x4000) {
            item->mFlagBit07 = 1;
        } else {
            item->mFlagBit03 = 1;
            item->mFlagBit07 = 0;
        }
    } else {
        *(AnimVec3*)&item->mField10 = *(AnimVec3*)&item->mField1C = schedZero;
        item->mField28 = 0.0f;
    }
}

// Point record consumed by the spline evaluator SchedAnim_EvalSpline (the
// 0x14-stride entry element): ml::CVec3 position at +0x04, scalar at +0x10.
struct SplinePt {
    u8 _00[4];
    ml::CVec3 mPos;
    f32 mVal;
};

// Spline evaluator (defined below; retail symbol SchedAnim_EvalSpline).
extern "C" void SchedAnim_EvalSpline(CScheduleItem* unused, ml::CVec3* outPos, f32* outVal,
                   s32 mode, SplinePt** pts, f32 t);

// Spline-mode anim updater (0x14-stride entry blob). Two modes selected by
// the raw word at item+0x00: modes 9-11 feed a four-point window around the
// resolved element to the spline evaluator SchedAnim_EvalSpline; other values run
// the vector-advance path (lerp the +4 vector toward the frame-offset
// element, accumulate the +0x10/+0x14/+0x18 channels, and advance the
// +0x28 scalar channel with clamping against the element value).
extern "C" void SchedAnim_UpdateSpline14(CSchedAnimItem* item, CEntryElem* entries, u8* arg3,
                   f32 f1) {
    CEntryElem* ret = SchedEntry_ResolveElem((CScheduleItem*)item, entries, 0x14,
                                    arg3, f1);
    u32 modeBits = *(u32*)(void*)&item->mField00;
    if (modeBits - 9 > 2) {
        // standard advance path
        if (ret != NULL) {
            f32 rate = SchedAnim_FrameRate(item, entries, 0x14);
            if (!(rate < 0.0f)) {
                u8* b = (u8*)ret +
                        ((item->mField06 - item->mField05) & 0xFF) * 0x14;
                CEVec3LerpPS(&item->mField10, (u8*)ret + 4, b + 4, rate);
                item->mField10 += item->mField1C;
                item->mField14 += item->mField20;
                item->mField18 += item->mField24;
                if (((item->field_0x04 >> 1) & 3) == 0) {
                    f32 startF = ret->mField10;
                    f32 endF = *(f32*)((u8*)ret +
                                       (item->mField06 - item->mField05) *
                                           0x14 +
                                       0x10);
                    item->mField28 = rate * (endF - startF) + startF;
                }
            }
        }
        if (((item->field_0x04 >> 1) & 3) != 0) {
            u8* p = (u8*)ret;
            if (p == NULL) {
                p = (u8*)entries + item->mField05 * 0x14;
            }
            u16 w = *(u16*)(p + (item->mField06 - item->mField05) * 0x14);
            if (w < 0x4000) {
                f32 rate = SchedAnim_FrameRate(item, entries, 0x14);
                if (!(rate < 0.0f)) {
                    f32 startF = *(f32*)(p + 0x10);
                    f32 endF = *(f32*)(p + (item->mField06 - item->mField05) *
                                               0x14 +
                                           0x10);
                    f32 v =
                        item->mField28 + (rate * (endF - startF) + startF);
                    item->mField28 = v;
                    if (v > endF) {
                        item->mField28 = endF;
                    }
                }
            } else {
                item->mField28 = item->mField28 + *(f32*)(p + 0x10);
            }
        }
        return;
    }
    // spline path (modes 9-11)
    if (ret == NULL) {
        return;
    }
    f32 rate = SchedAnim_FrameRate(item, entries, 0x14);
    CEntryElem* pts[4] = {ret - 1, ret, ret + 1, ret + 2};
    if (item->mField05 == 0) {
        pts[0] = ret;
    }
    if (pts[1]->mField00 == 0x4000) {
        pts[1]--;
        pts[2]--;
    }
    if (pts[2]->mField00 == 0x4000) {
        pts[2]--;
    }
    SchedAnim_EvalSpline((CScheduleItem*)item, (ml::CVec3*)&item->mField10,
                  &item->mField28, (s32)modeBits, (SplinePt**)pts, rate);
}

// Spline evaluator over a four-point window `pts` at parameter `t`. Mode 9
// is a cubic Hermite blend of points 1..2 with Catmull-Rom tangents for both
// the position and the scalar channel; mode 10 blends the position the same
// way along a straight line (plain lerp of both channels); mode 11 steps
// from point 1 to point 2 at t = 1. `unused` is not read in retail.
void SchedAnim_EvalSpline(CScheduleItem* unused, ml::CVec3* outPos, f32* outVal,
                   s32 mode, SplinePt** pts, f32 t) {
    if (mode == 9) {
        ml::CVec3 m0 = (pts[2]->mPos - pts[0]->mPos) * 0.5f;
        ml::CVec3 m1 = (pts[3]->mPos - pts[1]->mPos) * 0.5f;
        f32 t2 = t * t;
        f32 t3 = t2 * t;
        f32 h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
        f32 h10 = t3 - 2.0f * t2 + t;
        f32 h01 = -2.0f * t3 + 3.0f * t2;
        f32 h11 = t3 - t2;
        f32 dm0 = 0.5f * (pts[2]->mVal - pts[0]->mVal);
        f32 dm1 = 0.5f * (pts[3]->mVal - pts[1]->mVal);
        *outPos = pts[1]->mPos * h00 + m0 * h10 + pts[2]->mPos * h01 + m1 * h11;
        *outVal = pts[1]->mVal * h00 + dm0 * h10 + pts[2]->mVal * h01 + dm1 * h11;
    } else if (mode == 10) {
        *outPos = (pts[2]->mPos - pts[1]->mPos) * t + pts[1]->mPos;
        *outVal = pts[1]->mVal + t * (pts[2]->mVal - pts[1]->mVal);
    } else if (mode == 11) {
        if (t < 1.0f) {
            *outPos = pts[1]->mPos;
            *outVal = pts[1]->mVal;
        } else {
            *outPos = pts[2]->mPos;
            *outVal = pts[2]->mVal;
        }
    }
}

// Initialize one anim item from an 8-stride entry blob with a random factor:
// reset the frame state, draw mtRand scaled via the sdata2 pool constants,
// blend it with the float preceding the blob (or 1.0 when absent) into
// item+0x0C, scale the selected element's float by the random factor into
// item+0x10, then run the usual terminator flag check.
void SchedAnim_InitRand08(CSchedAnimItem* item, u8* base) {
    item->mField00 = 0.0f;
    item->field_0x04 = 0;
    item->mField05 = 0;
    item->mField07 = 1;
    item->mField06 = 1;
    if (base != NULL) {
        CEntryFloatElem* ret = (CEntryFloatElem*)SchedEntry_PickRandom(base, 8, 0, &item->mField05, &item->mField07);
        f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f - 0.5f;
        f32 range;
        if (base != NULL) {
            range = *(f32*)(base - 4);
        } else {
            range = 0.0f;
        }
        item->mField0C = 1.0f - rnd * range;
        item->mField10 = ret->mF32 * item->mField0C;
        u8 idx = item->mField05 + item->mField07;
        if (*(u16*)(base + idx * 8) != 0x4000) {
            item->mFlagBit07 = 1;
        } else {
            item->mFlagBit03 = 1;
            item->mFlagBit07 = 0;
        }
    } else {
        item->mField10 = 0.0f;
        item->mField0C = 1.0f;
    }
}

// Advance the item's animation cursor: look up the entry element at index 8,
// then interpolate the element's float table between slot 0 and the
// (span & 0x1F)-th entry, scaled by the item's 0x0C factor.
extern "C" void SchedAnim_AdvanceCursor(CSchedAnimItem* item, CEntryElem* entries, u8* arg4, f32 f1) {
    CEntryElem* ret = SchedEntry_ResolveElem((CScheduleItem*)item, entries, 8, arg4, f1);
    if (ret == NULL) {
        return;
    }
    f32 r = SchedAnim_FrameRate(item, entries, 8);
    if (r < 0.0f) {
        return;
    }
    CEntryFloatElem* arr = (CEntryFloatElem*)ret;
    u8 lo = item->mField05;
    u8 hi = item->mField06;
    // Lerp between slot 0 and slot (hi-lo) of the float table, then scale
    // by the item's 0x0C factor (named temp keeps retail's fmuls order).
    f32 lerp = r * (arr[(u8)(hi - lo)].mF32 - arr[0].mF32) + arr[0].mF32;
    item->mField10 = lerp * item->mField0C;
}

// Initialize one schedule item's anim/entry state: set the base frame
// factor, reset the run-window bytes and slot handles, then (when an entry
// blob is present) load the run's slot handles and set the 0x04 flag bits
// according to whether the run extends to the blob terminator.
void SchedAnim_InitSlots(CSchedAnimItem* item, u8* base) {
    CScheduleItem* si = (CScheduleItem*)item;
    item->mField00 = 0.0f;
    item->field_0x04 = 0;
    item->mField05 = 0;
    item->mField07 = 1;
    item->mField06 = 1;
    si->mSlots[2] = -1;
    si->mSlots[3] = -1;
    if (base != NULL) {
        u8* ret = SchedEntry_PickRandom(base, 8, 0, &item->mField05, &item->mField07);
        CEntryElem* elem = (CEntryElem*)ret;
        if (elem->mField00 != 0x4000) {
            si->mSlots[2] = elem->mField04;
            si->mSlots[3] = elem->mField06;
        }
        u8 idx = item->mField05 + item->mField07;
        u16 w = *(u16*)(base + idx * 8);
        if (w != 0x4000) {
            item->mFlagBit07 = 1;
        } else {
            // Set the run-tail bit through the named bit-field views: MWCC
            // combines the bit-3 insert and the bit-7 clear into the retail
            // wide-mask rlwinm (25,23) and keeps the saved param colors.
            // The equivalent single byte expression narrows to rlwinm 25,31.
            item->mFlagBit03 = 1;
            item->mFlagBit07 = 0;
        }
    }
}

// Refresh slot handles 2/3 from the entry-blob element selected by
// SchedEntry_ResolveElem at index 8.
extern "C" void SchedAnim_RefreshSlotHandles(CScheduleItem* item, CEntryElem* entries, u8* arg3, f32 f1) {
    CEntryElem* ret = SchedEntry_ResolveElem(item, entries, 8, arg3, f1);
    if (ret != NULL) {
        if (item->mSlots[2] != ret->mField04) {
            item->mSlots[2] = ret->mField04;
        }
        if (item->mSlots[3] != ret->mField06) {
            item->mSlots[3] = ret->mField06;
        }
    }
}

// Initialize one anim item from a 0x14-stride entry blob: reset the frame
// state, zero the item's 0x0C..0x1C vector pair, then (when an entry blob is
// present) copy the selected element's vector and set the 0x04 flag bits:
// scale-deviation bits when the copied vector deviates from (1,1,1,1), plus
// the usual run-tail terminator check.
void SchedAnim_InitQuad14(CSchedAnimItem* item, u8* base) {
    item->mField00 = 0.0f;
    item->field_0x04 = 0;
    item->mField05 = 0;
    item->mField07 = 1;
    item->mField06 = 1;
    item->mQuad0C = schedZero4;
    if (base != NULL) {
        CEntryWide4Elem* ret =
            (CEntryWide4Elem*)SchedEntry_PickRandom(base, 0x14, 0, &item->mField05,
                                            &item->mField07);
        if (ret->mType != 0x4000) {
            item->mQuad0C = ret->mVec;
            if (item->mField0C || item->mField10) {
                item->mScaleFlag |= 1;
            }
            if (item->mField14 || item->mField18) {
                item->mScaleFlag |= 2;
            }
            u8 idx = item->mField05 + item->mField07;
            u16 w = *(u16*)(base + idx * 0x14);
            if (w != 0x4000) {
                item->mFlagBit07 = 1;
            } else {
                item->mFlagBit03 = 1;
                item->mFlagBit07 = 0;
            }
        } else {
            item->mFlagBit03 = 1;
        }
    }
}

// 4-float paired lerp kernel (monolib/src/effect/code_804DB938.cpp,
// retail symbol CEVec4LerpPS): out = a + (b - a) * t for four f32s.
extern "C" void CEVec4LerpPS(void* out, const void* a, const void* b, f32 t);

// Advance the item's 4-float scale channel (+0x0C..+0x18): lerp the selected
// element's +4 vector toward the (frame span & 0xFF)-th element (0x14 stride)
// at the current rate, then update the two deviate bits of the 0x04 flag
// byte's 2-bit field (bits 5-6): bit5 = x/y left the 1.0 identity, bit6 = z/w.
extern "C" void SchedAnim_AdvanceScale4(CSchedAnimItem* item, CEntryElem* entries, u8* arg3, f32 f1) {
    CEntryElem* ret = SchedEntry_ResolveElem((CScheduleItem*)item, entries, 0x14, arg3, f1);
    if (ret == NULL) {
        return;
    }
    f32 rate = SchedAnim_FrameRate(item, entries, 0x14);
    if (rate < 0.0f) {
        return;
    }
    CEntryWide4Elem* wide = (CEntryWide4Elem*)ret;
    CEVec4LerpPS(&item->mField0C, &wide->mVec,
                  &wide[item->mField06 - item->mField05].mVec,
                  rate);
    // deviate bit 5: x/y
    u8 devXY = 0;
    if (item->mField0C || item->mField10) {
        devXY = 1;
    }
    u8 sf2;
    u8 sf;
    if (devXY != 0) {
        sf = item->mScaleFlag | 1;
    } else {
        sf = item->mScaleFlag & (u8)~1;
    }
    item->mScaleFlag = sf;
    // deviate bit 6: z/w
    u8 devZW = (item->mField14 || item->mField18) ? 1 : 0;
    if (devZW != 0) {
        sf2 = item->mScaleFlag | 2;
    } else {
        sf2 = item->mScaleFlag & 1;
    }
    item->mScaleFlag = sf2;
}

// Re-initialize a schedule item from a 0x10-stride entry blob with three
// pre-scaled random channels: reset the frame state, run the terminator scan
// (SchedEntry_PickRandom), read the three floats preceding the blob into the rate
// slots (+0x0C/+0x10/+0x14), then draw three mtRand rates (+0x18/+0x1C/+0x20)
// - each channel reuses the previous rate while its pre-scale is < 1.0, and
// sets flag 0x10 when its pre-scale exceeds 1.0. When flag 0x10 was set the
// rates are folded into the pre-scales, the element's +4 vector (copied to
// +0x24..+0x2C) is scaled by the new rates, and the usual terminator check
// runs. All rate/scale slots default to 2.0 when no blob is present.
extern "C" void SchedAnim_InitRand3Ch(CSchedAnimItem* item, u8* base) {
    item->mField00 = 0.0f;
    item->field_0x04 = 0;
    item->mField05 = 0;
    item->mField07 = 1;
    item->mField06 = 1;
    if (base == NULL) {
        item->mField14 = 1.0f;
        item->mField10 = 1.0f;
        item->mField0C = 1.0f;
        item->mField20 = 1.0f;
        item->mField1C = 1.0f;
        item->mField18 = 1.0f;
        item->mField2C = 1.0f;
        item->mField28 = 1.0f;
        item->mField24 = 1.0f;
        return;
    }
    u8* ret = SchedEntry_PickRandom(base, 0x10, 0, &item->mField05, &item->mField07);
    if (base != NULL) {
        item->mField0C = *(f32*)(base - 0x18);
    } else {
        item->mField0C = 1.0f;
    }
    if (base != NULL) {
        item->mField10 = *(f32*)(base - 0x14);
    } else {
        item->mField10 = 1.0f;
    }
    if (base != NULL) {
        item->mField14 = *(f32*)(base - 0x10);
    } else {
        item->mField14 = 1.0f;
    }
    f32* src24 = (f32*)((u8*)ret + 4);
    item->mField24 = src24[0];
    item->mField28 = src24[1];
    item->mField2C = src24[2];
    // channel A
    f32 rnd = s32ToF32((s32)ml::math::mtRand()) / 2147483600.0f -
              0.5f;
    f32 dScale = base != NULL ? *(f32*)(base - 0xc) : 0.0f;
    item->mField18 = 1.0f - dScale * rnd;
    if (dScale > 0.0f) {
        item->field_0x04 |= 0x10;
    }
    // channel B: reuse channel A's rate while the pre-scale is < 1.0
    f32 dScale2 = base != NULL ? *(f32*)(base - 8) : (-1.0f);
    if (dScale2 < 0.0f) {
        item->mField1C = item->mField18;
    } else {
        f32 rnd2 = s32ToF32((s32)ml::math::mtRand()) / 2147483600.0f -
                   0.5f;
        item->mField1C = 1.0f - dScale2 * rnd2;
        if (dScale2 > 0.0f) {
            item->field_0x04 |= 0x10;
        }
    }
    // channel C: reuse channel A's rate while the pre-scale is < 1.0
    f32 dScale3 = base != NULL ? *(f32*)(base - 4) : (-1.0f);
    if (dScale3 < 0.0f) {
        item->mField20 = item->mField18;
    } else {
        f32 rnd3 = s32ToF32((s32)ml::math::mtRand()) / 2147483600.0f -
                   0.5f;
        item->mField20 = 1.0f - dScale3 * rnd3;
        if (dScale3 > 0.0f) {
            item->field_0x04 |= 0x10;
        }
    }
    if (((item->field_0x04 >> 4) & 1) == 1) {
        item->mField0C *= item->mField18;
        item->mField10 *= item->mField1C;
        item->mField14 *= item->mField20;
    }
    item->mField24 *= item->mField0C;
    item->mField28 *= item->mField10;
    item->mField2C *= item->mField14;
    u8 idx = item->mField05 + item->mField07;
    u16 w = *(u16*)(base + ((idx & 0xFF) * 0x10));
    if (w != 0x4000) {
        item->mFlagBit07 = 1;
    } else {
        item->mFlagBit03 = 1;
        item->mFlagBit07 = 0;
    }
}


// Advance the item's anim vector at +0x24: lerp it from entry element
// 0x10's +4 vector toward the (frame span & 0xFF)-th element (0x10-byte
// stride) at the current rate, then scale it by the item's 0x0C..0x14
// vector.
extern "C" void SchedAnim_LerpVec24(CSchedAnimItem* item, CEntryElem* entries, u8* arg3, f32 f1) {
    CEntryElem* ret = SchedEntry_ResolveElem((CScheduleItem*)item, entries, 0x10, arg3, f1);
    if (ret != NULL) {
        f32 rate = SchedAnim_FrameRate(item, entries, 0x10);
        if (rate < 0.0f) {
            return;
        }
        CEVec3LerpPS(&item->mField24, &((CEntryVec10*)ret)->mVec,
                      &((CEntryVec10*)ret + ((item->mField06 - item->mField05) & 0xFF))->mVec,
                      rate);
        item->mField24 = item->mField24 * item->mField0C;
        item->mField28 = item->mField28 * item->mField10;
        item->mField2C = item->mField2C * item->mField14;
    }
}

// Initialize one anim item from a 0x10-stride entry blob with a position
// vector and a random-sign direction: reset the frame state, copy the
// selected element's vector into item+0x28 and ml::CVec3::unit into
// item+0x34 (re-randomized when the blob mode byte is set), rescale the
// +0x10..+0x18 factors by fresh random rates whenever the stored rate triple
// deviates from (1,1,1), advance item+0x28 by the item velocity (+0x10),
// decay it while the 0x0C byte is nonzero, then run the terminator check.
extern "C" void SchedAnim_InitPosDir(CSchedAnimItem* item, u8* base, u8 arg3) {
    item->mField00 = 0.0f;
    item->field_0x04 = 0;
    item->mField05 = 0;
    item->mField07 = 1;
    item->mField06 = 1;
    item->mByte0C = arg3;
    if (base != NULL) {
        CEntryVecElem* ret =
            (CEntryVecElem*)SchedEntry_PickRandom(base, 0x10, 0, &item->mField05,
                                          &item->mField07);
        f32 sc;
    if (base != NULL) {
        sc = *(f32*)(base - 0x18);
    } else {
        sc = 0.0f;
    }
    item->mField10 = sc;
    if (base != NULL) {
        sc = *(f32*)(base - 0x14);
    } else {
        sc = 0.0f;
    }
    item->mField14 = sc;
    if (base != NULL) {
        sc = *(f32*)(base - 0x10);
    } else {
        sc = 0.0f;
    }
    item->mField18 = sc;
    if (base != NULL) {
        sc = *(f32*)(base - 0xC);
    } else {
        sc = 0.0f;
    }
    item->mField1C = sc;
    if (base != NULL) {
        sc = *(f32*)(base - 8);
    } else {
        sc = 0.0f;
    }
    item->mField20 = sc;
    if (base != NULL) {
        sc = *(f32*)(base - 4);
    } else {
        sc = 0.0f;
    }
    item->mField24 = sc;
    *(AnimVec3*)&item->mPos28.x = ret->mVec;
    *(AnimVec3*)&item->mMul34.x = schedUnit;
    u8 signMode;
    if (base != NULL) {
        signMode = *(u8*)(base - 0x1B);
    } else {
        signMode = 0;
    }
    if (signMode == 1) {
        CERand::randSignVec(&item->mMul34);
    }
    if (!(item->mField1C == 0.0f &&
          item->mField20 == 0.0f &&
          item->mField24 == 0.0f)) {
        // Retail re-loads these floats instead of CSE-ing them
        // with the copies taken above.
        f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f -
                  0.5f;
        if (base != NULL) {
            sc = *(f32*)(base - 0xC);
        } else {
            sc = 0.0f;
        }
        item->mField1C = 1.0f - rnd * sc;
        rnd = (f32)ml::math::mtRand() / 2147483600.0f -
              0.5f;
        if (base != NULL) {
            sc = *(f32*)(base - 8);
        } else {
            sc = 0.0f;
        }
        item->mField20 = 1.0f - rnd * sc;
        rnd = (f32)ml::math::mtRand() / 2147483600.0f -
              0.5f;
        if (base != NULL) {
            sc = *(f32*)(base - 4);
        } else {
            sc = 0.0f;
        }
        item->mField24 = 1.0f - rnd * sc;
        item->field_0x04 |= 0x10;
        item->mField10 *= item->mField1C;
        item->mField14 *= item->mField20;
        item->mField18 *= item->mField24;
    }
    item->mPos28.x += item->mField10;
    item->mPos28.y += item->mField14;
    item->mPos28.z += item->mField18;
    if (item->mByte0C != 0) {
        item->mPos28.x *= (-1.0f);
        item->mPos28.y *= (-1.0f);
        item->mPos28.z *= (-1.0f);
    }
    u8 idx = item->mField05 + item->mField07;
    u16 w = *(u16*)(base + ((u32)idx << 4));
    if (w != 0x4000) {
        item->mFlagBit07 = 1;
    } else {
        item->mFlagBit03 = 1;
        item->mFlagBit07 = 0;
    }
    } else {
        item->mPos28.z = 0.0f;
        item->mPos28.y = 0.0f;
        item->mPos28.x = 0.0f;
        item->mField18 = 0.0f;
        item->mField14 = 0.0f;
        item->mField10 = 0.0f;
        item->mField24 = 1.0f;
        item->mField20 = 1.0f;
        item->mField1C = 1.0f;
    }
}

// Advance the item's working quad at +0x28 according to the blob's mode
// byte: mode 0 lerps it toward the frame-span-th element and adds the
// item's velocity (+0x10); mode 1 additionally scales it by the factors at
// +0x34..+0x3C first; mode 2 scales it down by the +0x0C amount, then adds
// the span element scaled by the caller's factor. The final +0x0C decay is
// applied whenever it is nonzero.
extern "C" void SchedAnim_AdvanceQuad(CSchedAnimItem* item, CEntryElem* entries, u8* arg3,
                   f32 f1) {
    CEntryVec10* ret = (CEntryVec10*)SchedEntry_ResolveElem((CScheduleItem*)item, entries, 0x10,
                                    arg3, f1);
    if (ret == NULL) {
        return;
    }
    f32 rate = SchedAnim_FrameRate(item, entries, 0x10);
    if (rate < 0.0f) {
        return;
    }
    switch (entries ? *((u8*)entries - 0x1B) : 0) {
    case 0:
        CEVec3LerpPS(&item->mPos28, &ret->mVec,
                     &ret[(u8)(item->mField06 - item->mField05)].mVec, rate);
        nw4r::math::VEC3Add(item->mPos28, item->mPos28, item->mVel10);
        break;
    case 1:
        CEVec3LerpPS(&item->mPos28, &ret->mVec,
                     &ret[(u8)(item->mField06 - item->mField05)].mVec, rate);
        item->mPos28.x *= item->mMul34.x;
        item->mPos28.y *= item->mMul34.y;
        item->mPos28.z *= item->mMul34.z;
        nw4r::math::VEC3Add(item->mPos28, item->mPos28, item->mVel10);
        break;
    case 2:
        if (item->mByte0C != 0) {
            nw4r::math::VEC3Scale(item->mPos28, item->mPos28, -1.0f);
        }
        nw4r::math::VEC3Add(item->mPos28, item->mPos28,
                            ret[item->mField06 - item->mField05].mVec * f1);
        break;
    }
    if (item->mByte0C != 0) {
        nw4r::math::VEC3Scale(item->mPos28, item->mPos28, -1.0f);
    }
}

// Initialize one anim item from a 0x10-stride entry blob (color variant):
// reset the frame state, validate the four floats preceding the blob against
// 1.0, then either snap the rate quad (+0x0C..+0x18) to the pool upper bound
// or rebuild it from mtRand draws blended with those floats, copy the selected
// element's color halfword/float data into item+0x1C..+0x20, set the 0x10
// rate flag, and run the usual terminator check.
extern "C" void SchedAnim_InitColor10(CSchedAnimItem* item, u8* base) {
    item->mField00 = 0.0f;
    item->field_0x04 = 0;
    item->mField05 = 0;
    item->mField07 = 1;
    item->mField06 = 1;
    if (base != NULL) {
    CEntryVecElem* ret =
        (CEntryVecElem*)SchedEntry_PickRandom(base, 0x10, 0, &item->mField05,
                                      &item->mField07);
    f32 v14 = (base != NULL) ? *(f32*)(base - 0x14) : 0.0f;
    bool eq;
    if (v14 == 0.0f) {
        // fcmpo/bgt: continues only when not greater (lt/eq/unordered)
        f32 v10 = (base != NULL) ? *(f32*)(base - 0x10) : (-1.0f);
        if (!(v10 > 0.0f)) {
            f32 v0C = (base != NULL) ? *(f32*)(base - 0xC) : (-1.0f);
            if (!(v0C > 0.0f)) {
                f32 v08 =
                    (base != NULL) ? *(f32*)(base - 8) : 0.0f;
                eq = (v08 == 0.0f);
            } else {
                eq = false;
            }
        } else {
            eq = false;
        }
    } else {
        eq = false;
    }
    if (eq) {
        f32 c = 1.0f;
        item->mField24 = c;
        item->mField18 = c;
        item->mField14 = c;
        item->mField10 = c;
        item->mField0C = c;
    } else {
        // These floats are re-loaded rather than reused from the
        // validation reads above.
        f32 s10 = (base != NULL) ? *(f32*)(base - 0x10)
                                 : (-1.0f);
        f32 s0C = (base != NULL) ? *(f32*)(base - 0xC)
                                 : (-1.0f);
        if (s10 < 0.0f && s0C < 0.0f) {
            item->mField14 = 1.0f;
            item->mField10 = 1.0f;
            item->mField0C = 1.0f;
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f -
                      0.5f;
            f32 sc = (base != NULL) ? *(f32*)(base - 0x14)
                                    : 0.0f;
            item->mField24 = 1.0f - rnd * sc;
        } else {
            f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f -
                      0.5f;
            f32 sc = (base != NULL) ? *(f32*)(base - 0x14)
                                    : 0.0f;
            item->mField0C = 1.0f - rnd * sc;
            rnd = (f32)ml::math::mtRand() / 2147483600.0f -
                  0.5f;
            sc = (base != NULL) ? *(f32*)(base - 0x10)
                                : (-1.0f);
            item->mField10 = 1.0f - rnd * sc;
            f32 c = 1.0f;
            item->mField24 = c;
            rnd = (f32)ml::math::mtRand() / 2147483600.0f -
                  0.5f;
            sc = (base != NULL) ? *(f32*)(base - 0xC)
                                : (-1.0f);
            item->mField14 = c - rnd * sc;
        }
        f32 rnd = (f32)ml::math::mtRand() / 2147483600.0f -
                  0.5f;
        f32 sc = (base != NULL) ? *(f32*)(base - 8) : 0.0f;
        u8 flag = item->field_0x04 | 0x10;
        item->mField18 = 1.0f - rnd * sc;
        item->field_0x04 = flag;
    }
    // Color bytes arrive as u16 halves; the truncating stores emit lhz/stb.
    u16* cw = (u16*)((u8*)ret + 4);
    item->mByte1C = (u8)cw[0];
    item->mByte1D = (u8)cw[1];
    item->mByte1E = (u8)cw[2];
    item->mByte1F = (u8)cw[3];
    item->mField20 = ret->mVec.z;
    u8 idx = item->mField05 + item->mField07;
    u16 w = *(u16*)(base + ((u32)idx << 4));
    if (w != 0x4000) {
        item->mFlagBit07 = 1;
    } else {
        item->mFlagBit03 = 1;
        item->mFlagBit07 = 0;
    }
    } else {
        item->mField18 = 1.0f;
        item->mField14 = 1.0f;
        item->mField10 = 1.0f;
        item->mField0C = 1.0f;
        item->mByte1F = 0xFF;
        item->mByte1E = 0xFF;
        item->mByte1D = 0xFF;
        item->mByte1C = 0xFF;
        item->mField24 = 1.0f;
        item->mField20 = 1.0f;
    }
}

// Advance the item's 4-byte color at +0x1C and float at +0x20: lerp entry
// element 0x10's +4 byte components toward the frame-span-th element
// (0x10-byte stride) at the current rate.
extern "C" void SchedAnim_AdvanceColor10(CSchedAnimItem* item, CEntryElem* entries, u8* arg3,
                   f32 f1) {
    CEntryElem* ret = SchedEntry_ResolveElem((CScheduleItem*)item, entries, 0x10, arg3, f1);
    if (ret == NULL) {
        return;
    }
    f32 rate = SchedAnim_FrameRate(item, entries, 0x10);
    if (rate < 0.0f) {
        return;
    }
    u8* a = (u8*)ret + 4;
    u8* b = (u8*)ret + (item->mField06 - item->mField05) * 0x10 + 4;
    u8* dst = &item->mByte1C;
    // Retail vectorizes these four byte lerps into two paired-single ops.
    dst[0] = (u8)(a[0] + f1 * (b[0] - a[0]));
    dst[1] = (u8)(a[1] + f1 * (b[1] - a[1]));
    dst[2] = (u8)(a[2] + f1 * (b[2] - a[2]));
    dst[3] = (u8)(a[3] + f1 * (b[3] - a[3]));
    f32 ca = ret->mField0C;
    f32 cb = *(f32*)(b + 8);
    item->mField20 = ca + f1 * (cb - ca);
}

extern u8 sSchedScratch[8]; // [.sbss] defined with the TU's work areas below

// Clamp used by the tint step: below `lo` snaps to `lo`, above `hi` to `hi`.
static inline f32 SchedAnim_Clampf(f32 x, f32 lo, f32 hi) {
    return (x >= lo) ? ((x <= hi) ? x : hi) : lo;
}

#include "monolib/core/code_804DEDA8_ps.inl"

// Colour-tint step for a colour anim item: scale the item's RGBA bytes by its
// rate quad (and the caller's tint when given), clamp to [0, 255], scale the
// HSV value by the item's two gain floats (+0x20, +0x24), convert back to RGB
// and return the result as bytes in the shared scratch colour.
// name-guess: CSchedAnimItem::TintColor (retail had no symbol; the old stub was a
// placeholder named SchedAnim_NoOp)
GXColor* CSchedAnimItem::TintColor(const ml::CCol4* tint) {
    ml::CCol4 col;
    HueSplitOut hsv;
    if (tint != NULL) {
        SchedAnim_TintMulPS(this, tint, &col);
    } else {
        SchedAnim_RateMulPS(this, &col);
    }
    col.r = SchedAnim_Clampf(col.r, 0.0f, 255.0f);
    col.g = SchedAnim_Clampf(col.g, 0.0f, 255.0f);
    col.b = SchedAnim_Clampf(col.b, 0.0f, 255.0f);
    col.a = SchedAnim_Clampf(col.a, 0.0f, 255.0f);
    SplitHue(&hsv, (const AnimVec3*)&col, 255.0f);
    hsv.mMax = mField24 * (hsv.mMax * mField20);
    hsv.mMax = SchedAnim_Clampf(hsv.mMax, 0.0f, 1.0f);
    HsvToRgb((AnimVec3*)&col, (const AnimVec3*)&hsv, 255.0f);
    sSchedScratch[0] = __OSf32tou8(col.r);
    sSchedScratch[1] = __OSf32tou8(col.g);
    sSchedScratch[2] = __OSf32tou8(col.b);
    sSchedScratch[3] = __OSf32tou8(col.a);
    return (GXColor*)sSchedScratch;
}

// Initialize one anim item from a 0x10-stride entry blob: reset the frame
// state, copy the selected element's three component references into
// item+0x0C..0x18, flag bit 0x60 when the referenced components deviate from
// 1.0, then check the run tail for the blob terminator (0x80 / 0x08 flags).
void SchedAnim_InitVec10(CSchedAnimItem* item, u8* base) {
    item->mField00 = 0.0f;
    item->field_0x04 = 0;
    item->mField05 = 0;
    item->mField07 = 1;
    item->mField06 = 1;
    if (base != NULL) {
        u8* ret = SchedEntry_PickRandom(base, 0x10, 0, &item->mField05, &item->mField07);
        CEntryVecElem* elem = (CEntryVecElem*)ret;
        item->mVecScale = elem->mVec;
        if (item->mField0C || item->mField10 || item->mField14) {
            item->mScaleFlag = 1;
        }
        u8 idx = item->mField05 + item->mField07;
        u16 w = *(u16*)(base + idx * 0x10);
        if (w != 0x4000) {
            item->mFlagBit07 = 1;
        } else {
            item->mFlagBit03 = 1;
            item->mFlagBit07 = 0;
        }
    } else {
        item->mVecScale = schedZero;
    }
}

// Refresh the item's scale vector at +0x0C: lerp it from entry element
// 0x10's +4 vector toward the (frame span & 0xFF)-th element (0x10-byte
// stride) at the current rate, then set bit 0x20 of the 0x04 flag byte when
// the vector is not (1,1,1).
extern "C" void SchedAnim_RefreshScaleVec(CSchedAnimItem* item, CEntryElem* entries, u8* arg3, f32 f1) {
    CEntryElem* ret = SchedEntry_ResolveElem((CScheduleItem*)item, entries, 0x10, arg3, f1);
    if (ret == NULL) {
        return;
    }
    f32 rate = SchedAnim_FrameRate(item, entries, 0x10);
    if (rate < 0.0f) {
        return;
    }
    CEVec3LerpPS(&item->mField0C, &((CEntryVec10*)ret)->mVec,
                  &((CEntryVec10*)ret + ((item->mField06 - item->mField05) & 0xFF))->mVec,
                  rate);
    // flag starts cleared and is set only when the vector deviates from 1.0
    u8 flag = false;
    if (item->mField0C || item->mField10 || item->mField14) {
        flag = true;
    }
    item->mScaleFlag = flag;
}


// HSV-style channel decomposition of a scaled RGB triple into `out`:
// out+8 = max channel, out+4 = delta/max, out+0 = hue sector fraction
// normalized to [-1, 1) via the sdata2 constants. `this` is unused in retail.
void CSchedAnimItem::SplitHue(HueSplitOut* out, const AnimVec3* src, f32 div) {
    // Scaled channels kept in a local array (retail spills them to the stack).
    f32 ch[3];
    ch[0] = src->x / div;
    ch[1] = src->y / div;
    ch[2] = src->z / div;
    f32 mx = (ch[0] <= ch[1]) ? ((ch[1] <= ch[2]) ? ch[2] : ch[1])
                              : ((ch[0] <= ch[2]) ? ch[2] : ch[0]);
    f32 mn = (ch[0] >= ch[1]) ? ((ch[1] >= ch[2]) ? ch[2] : ch[1])
                              : ((ch[0] >= ch[2]) ? ch[2] : ch[0]);
    out->mMax = mx;
    if (0.0f == mx) {
        return;
    }
    out->mDelta = (mx - mn) / mx;
    if (out->mDelta == 0.0f) {
        return;
    }
    // Hue sector from whichever channel equals the max (later tests win).
    if (ch[0] == mx) {
        out->mHue = (ch[1] - ch[2]) / (mx - mn);
    }
    if (ch[1] == mx) {
        out->mHue = 2.0f + (ch[2] - ch[0]) / (mx - mn);
    }
    if (ch[2] == mx) {
        out->mHue = 4.0f + (ch[0] - ch[1]) / (mx - mn);
    }
    f32 h = out->mHue / 6.0f;
    out->mHue = h;
    if (h < 0.0f) {
        out->mHue = 1.0f + h;
    }
}

// HSV-like -> RGB conversion: `hsv` holds (hue, saturation, value); the hue
// is scaled by the pool constant and truncated to pick one of six sector
// permutations of (v, q, t, p) with q = v*(1-s*f), t = v*(1-s*(1-f)) and
// p = v*(1-s), each clamped to 1; all three results are finally scaled by `mul`.
// A hue of 1 or more wraps to the last sector (0.9999).
// `this` is unused in retail.
void CSchedAnimItem::HsvToRgb(AnimVec3* out, const AnimVec3* hsv, f32 mul) {
    f32 hf;
    f32 p;
    f32 h = hsv->x;
    f32 s = hsv->y;
    if (h >= 1.0f) {
        h = 0.9999f;
    }
    hf = 6.0f * h;
    s32 sector = (s32)hf;
    if (hsv->y == 0.0f) {
        out->x = hsv->z;
        out->y = hsv->z;
        out->z = hsv->z;
    } else {
        f32 frac = hf - (s32)hf;
        p = hsv->z * (1.0f - s);
        f32 q = hsv->z * (1.0f - s * frac);
        f32 t = hsv->z * (1.0f - s * (1.0f - frac));
        if (p > 1.0f) {
            p = 1.0f;
        }
        if (q > 1.0f) {
            q = 1.0f;
        }
        if (t > 1.0f) {
            t = 1.0f;
        }
        switch (sector) {
        case 0:
            out->x = hsv->z;
            out->y = t;
            out->z = p;
            break;
        case 1:
            out->x = q;
            out->y = hsv->z;
            out->z = p;
            break;
        case 2:
            out->x = p;
            out->y = hsv->z;
            out->z = t;
            break;
        case 3:
            out->x = p;
            out->y = q;
            out->z = hsv->z;
            break;
        case 4:
            out->x = t;
            out->y = p;
            out->z = hsv->z;
            break;
        case 5:
            out->x = hsv->z;
            out->y = p;
            out->z = q;
            break;
        }
    }
    out->x *= mul;
    out->y *= mul;
    out->z *= mul;
}

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.bss] 0x80660038-0x80661748 (0x1710 = 5904B) zero-fill
u8 lbl_eu_80660038[2880];
u8 lbl_eu_80660B78[2880];
u8 sTexLoadCache[96];
CScheduleItemPool sScheduleItemPool;
CEffectPool sEffectPool;
CEffectNodePool sEffectNodePool;
// [.sbss] 0x80665A20-0x80665A50 (48B) zero-fill (80665A20..80665A40 already defined above)
void* spEffectNodeWork;
u8 sSchedScratch[8];
