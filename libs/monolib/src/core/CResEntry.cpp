// One schedule resource entry: binding a resource to it, releasing it and looking up its keys.
// A file of its own: code_804DEDA8.cpp calls these four functions, small as they are,
// and they precede everything else there.

#include "monolib/core/CResEntry.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/util/MemManager.hpp"

void SchedRes_ZeroEntry(CResEntry* pEntry) {
    pEntry->mField00 = 0;
    pEntry->mCount = 0;
    pEntry->mTableCount = 0;
    pEntry->mKey = 0;
    pEntry->mEntries = 0;
    pEntry->mTextures = 0;
    pEntry->mTable = 0;
}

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
    bool memAlloc = gEffectSystem.mFlags.mNoScene;
    if (memAlloc) {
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
    entry->mTextures = NULL;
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
            entry->mTextures = (TPLPalette*)chunk->mBody;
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
    if (entry->mCount == 0 && entry->mTextures == NULL && entry->mTableCount == 0) {
        SchedRes_FreeEntry(entry);
        return 0;
    }
    return 1;
}

void SchedRes_ReleaseEntry(CResEntry* entry) {
    SchedRes_FreeEntry(entry);
}

// Indexed key accessor: index must be < 0x100 and within the entry count.
ScheduleEntry* SchedRes_LookupKeyIndexed(CResEntry* lookup, u32 index) {
    if (index >= 0x100) {
        return NULL;
    }
    if (lookup->mCount <= index) {
        return NULL;
    }
    return static_cast<ScheduleEntry*>(lookup->mEntries[index].mKey);
}
