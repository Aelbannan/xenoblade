// CResEntry: a loaded schedule resource.

#include "monolib/core/CResEntry.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/util/MemManager.hpp"

void CResEntry::clear() {
    mField00 = 0;
    mCount = 0;
    mTableCount = 0;
    mKey = nullptr;
    mEntries = nullptr;
    mTextures = nullptr;
    mTable = nullptr;
}

// The resource itself belongs to the entry only while no scene is bound.
inline void CResEntry::free() {
    if (mEntries != nullptr) {
        delete[] mEntries;
        mEntries = nullptr;
    }
    if (mTable != nullptr) {
        delete[] mTable;
        mTable = nullptr;
    }
    bool memAlloc = gEffectSystem.mFlags.mNoScene;
    if (memAlloc) {
        if (mKey != nullptr) {
            mtl::MemManager::deallocate(mKey);
            mKey = nullptr;
        }
    } else {
        mKey = nullptr;
    }
    mField00 = 0;
    mCount = 0;
    mTableCount = 0;
    mKey = nullptr;
    mEntries = nullptr;
    mTextures = nullptr;
    mTable = nullptr;
}

// Chunk types: 1 = textures, 3 = schedule, 4 = model, 5 = goes with the model before it.
int CResEntry::bind(SchedResData* res, u32 flagBit) {
    if (res == nullptr) {
        return 0;
    }
    if (res->mNodeCount != 0) {
        u32 max = mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle);
        u32 size = res->mNodeCount * sizeof(CResLookupEntry);
        CResLookupEntry* entries;
        if (size <= max) {
            entries = (CResLookupEntry*)::operator new[](size, gEffectSystem.allocHandle);
        } else {
            entries = nullptr;
        }
        mEntries = entries;
    }
    if (res->mTableCount != 0) {
        u32 max = mtl::MemManager::getMaxAllocSize(gEffectSystem.allocHandle);
        u32 size = res->mTableCount * sizeof(nw4r::g3d::ResFileData*);
        nw4r::g3d::ResFileData** table;
        if (size <= max) {
            table = (nw4r::g3d::ResFileData**)::operator new[](size, gEffectSystem.allocHandle);
        } else {
            table = nullptr;
        }
        mTable = table;
    }
    SchedResChunk* chunk = &res->mChain;
    while (chunk->mType != SchedResChunk::TYPE_END) {
        switch (chunk->mType) {
        case SchedResChunk::TYPE_TEXTURES:
            mTextures = &chunk->mTextures;
            chunk = chunk->next();
            break;
        case SchedResChunk::TYPE_MODEL: {
            if (mTable != nullptr) {
                mTable[mTableCount] = &chunk->mModel;
                mTableCount++;
            }
            SchedResChunk* next = chunk->next();
            if (next->mType == 5) {
                chunk = next;
            }
            chunk = chunk->next();
            break;
        }
        case SchedResChunk::TYPE_SCHEDULE:
            if (mEntries != nullptr) {
                mEntries[mCount].mName = chunk->mName;
                mEntries[mCount].mSchedule = &chunk->mSchedule;
                mCount++;
            }
            chunk = chunk->next();
            break;
        case 5:
            break;
        }
    }
    mKey = res;
    mField00 = 0;
    mHeapFlag = flagBit;
    if (mCount == 0 && mTextures == nullptr && mTableCount == 0) {
        free();
        return 0;
    }
    return 1;
}

void CResEntry::release() {
    free();
}

ScheduleEntry* CResEntry::getSchedule(u32 index) {
    if (index >= 0x100) {
        return nullptr;
    }
    if (mCount <= index) {
        return nullptr;
    }
    return mEntries[index].mSchedule;
}
