// Lights of the map LOD models, and the memory and loading of the LOD file.

#include <harness_catalog.h>
#include "monolib/lod/LODManager.hpp"
#include "monolib/lod/LODMemMan.hpp"
#include "monolib/util/MemManager.hpp"      // mtl::MemManager
#include "monolib/device/CDeviceFile.hpp"   // CDeviceFile
#include "monolib/work/CEventFile.hpp"      // CEventFile
#include <revolution/GX.h>
#include <revolution/os/OSFastCast.h>

using LOD::LODChildLight;
using LOD::LODG3dMgr;

// File memory that is kept over map changes.
LODFileHeader* LodMemPersistentBuffer;

void LOD::LODG3dMgr::setLightScale(s16 value) {
    mLightScale = __OSs16tof32(&value);
}

void LOD::LODG3dMgr::initLightScales() {
    f32 one = 1.0f;
    mStoredLightScale = one;
    mLightScale = one;
    mLastChildIdx = -1;
}

// Loads the lights of a group, scaled for the element that is drawn. Does nothing
// when the group and the scale are still the same.
void LOD::LODG3dMgr::reloadChildGxLights(int childIdx) {
    if (childIdx == -1) return;
    LODChildLight* p = &mChildLights[childIdx];
    if (p->mSlotCount == 0) return;
    if (childIdx == mLastChildIdx) {
        if (mStoredLightScale == mLightScale) return;
    } else {
        int i;
        for (i = 0; i < p->mSlotCount; i++) {
            if (!(p->mUsedMask & (1 << i))) {
                GXLoadLightObjImm(&p->mLightObjs[i], (GXLightID)(1 << i));
            }
        }
    }
    f32 scale = mLightScale;
    mLastChildIdx = childIdx;
    f32 limit = 255.0f;
    mStoredLightScale = scale;
    int i = 0;
    GXColor baseColor = {0, 0, 0, 255};
    for (; i < p->mSlotCount; i++) {
        if (p->mUsedMask & (1 << i)) {
            f32 r = mLightScale * (limit * p->mSlotColors[i].r);
            f32 g = mLightScale * (limit * p->mSlotColors[i].g);
            f32 b = mLightScale * (limit * p->mSlotColors[i].b);
            if (r > limit) r = limit;
            if (g > limit) g = limit;
            if (b > limit) b = limit;
            GXColor color = baseColor;
            color.r = (u8)r;
            color.g = (u8)g;
            color.b = (u8)b;
            GXInitLightColor(&p->mLightObjs[i], color);
            GXLoadLightObjImm(&p->mLightObjs[i], (GXLightID)(1 << i));
        }
    }
}

// Memory for a block from the first free pool block that is large enough; the rest
// of that stays free. 0 when there is none.
LODBlockHeader* LOD::LODMemMan::allocatePoolBlock(LODPoolBlock* head, u32 size, int id) {
    LODPoolBlock* cur = head;
    s32 end = (s32)size + 32;
    while (cur) {
        u32 fl = cur->mFlags;
        if (!(fl & LODPoolBlock::FLAG_USED)) {
            if ((s32)cur->mSize >= end) {
                cur->mFlags = fl | LODPoolBlock::FLAG_USED;
                cur->field_0xC = 0;
                cur->mId = (u32)id;
                s32 rem = (s32)cur->mSize - end;
                if (rem >= 10240) {
                    cur->mSize = (u32)end;
                    LODPoolBlock* nb = (LODPoolBlock*)((u8*)cur + end);
                    nb->mFlags = 0;
                    nb->mSize = (u32)rem;
                    nb->mNext = cur->mNext;
                    cur->mNext = nb;
                }
                return cur->getData();
            }
        }
        cur = cur->mNext;
    }
    return nullptr;
}

// Frees a block, and joins it with the free one before it.
void LOD::LODMemMan::freePoolBlock(LODPoolBlock* list, LODBlockHeader* data) {
    LODPoolBlock* cur = list;
    LODPoolBlock* prev = nullptr;
    while (cur) {
        if (cur->getData() == data) {
            cur->mFlags = 0;
            if (prev == nullptr) {
                return;
            }
            if ((prev->mFlags & LODPoolBlock::FLAG_USED) != 0) {
                return;
            }
            prev->mSize = cur->getSize() + prev->getSize();
            prev->mNext = cur->mNext;
            return;
        }
        prev = cur;
        cur = cur->mNext;
    }
}

LODPoolBlock* LOD::LODMemMan::findPoolBlockById(LODPoolBlock* head, int id) {
    LODPoolBlock* cur = head;
    while (cur) {
        if ((cur->mFlags & LODPoolBlock::FLAG_USED) && id == (int)cur->mId) {
            return cur;
        }
        cur = cur->mNext;
    }
    return nullptr;
}

// The block is loaded.
void LOD::LODMemMan::markPoolBlockReady(LODPoolBlock* list, LODBlockHeader* data) {
    LODPoolBlock* cur = list;
    while (cur) {
        if ((cur->mFlags & LODPoolBlock::FLAG_USED) && cur->getData() == data) {
            cur->mFlags |= LODPoolBlock::FLAG_LOADED;
            return;
        }
        cur = cur->mNext;
    }
}

// One free block that covers the whole pool.
void LOD::LODMemMan::initPool(LODPoolBlock* list, u32 size) {
    list->mFlags = 0;
    list->mNext = nullptr;
    list->mSize = size;
}

void LOD::LODMemMan::allocPersistentBuffer(u32 handle, u32 size) {
    if (LodMemPersistentBuffer) {
        DELETE_OBJ(LodMemPersistentBuffer);
    }
    LodMemPersistentBuffer = (LODFileHeader*)mtl::MemManager::allocate_head(handle, size, 0x20);
}

void LOD::LODMemMan::freePersistentBuffer() {
    if (LodMemPersistentBuffer) {
        DELETE_OBJ(LodMemPersistentBuffer);
    }
    LodMemPersistentBuffer = nullptr;
}

// Memory for the file: the persistent buffer when there is one.
void LOD::LODMemMan::initElementBuffers(u32 handle, u32 size) {
    if (mSecondaryData) {
        DELETE_OBJ(mSecondaryData);
    }
    if (size != 0) {
        if (LodMemPersistentBuffer != nullptr) {
            mData = LodMemPersistentBuffer;
        } else {
            if (mData) {
                DELETE_OBJ(mData);
            }
            mData = (LODFileHeader*)mtl::MemManager::allocate_head(handle, size, 0x20);
        }
    } else {
        if (mData) {
            DELETE_OBJ(mData);
        }
    }
    mPool = nullptr;
    mFlags = FLAG_CREATED;
    mDataSize = size;
    mFile = nullptr;
    mName = "";
}

// Releases everything.
void LOD::LODMemMan::resetManagerState() {
    if (LodMemPersistentBuffer == nullptr) {
        if (mData) {
            DELETE_OBJ(mData);
        }
    } else {
        mData = nullptr;
    }
    if (mSecondaryData) {
        DELETE_OBJ(mSecondaryData);
    }
    if (mFile) {
        CDeviceFile::cancel(mFile);
        mFile = nullptr;
    }
    mPool = nullptr;
    mFlags = 0;
    mName = "";
}

// Stops loading and releases the tables, but keeps the memory of the file.
void LOD::LODMemMan::cancelFileAndRelease() {
    if (mFile) {
        CDeviceFile::cancel(mFile);
        mFile = nullptr;
    }
    mFlags &= ~(FLAG_LOADED | FLAG_LOAD | FLAG_READING | FLAG_READ_DONE);
    if (mSecondaryData) {
        DELETE_OBJ(mSecondaryData);
    }
}

void LOD::LODMemMan::clearFlagAndResetName() {
    mFlags &= ~FLAG_NAME_VALID;
    mName = "";
}

// One allocation for all tables that are made from the file.
void LOD::LODMemMan::allocSecondaryBuffers(u32 elemCount, u32 typeCount, u32 animCount, u32 texNameCount,
                                           LODElem** elems, LODElem*** chains, LODAnimElem** anims,
                                           nw4r::g3d::ResTexPlttInfo** texPlttInfos) {
    u32 elemSize = elemCount * sizeof(LODElem);
    u32 animSize = animCount * sizeof(LODAnimElem);
    u8* old = mSecondaryData;
    u32 size;
    u32 chainOffset;
    u32 offset;
    size = elemSize + animSize + texNameCount * sizeof(nw4r::g3d::ResTexPlttInfo);
    size += 0x20 - (size & 0x1F);
    chainOffset = size;
    size += typeCount * (6 * sizeof(LODElem*));
    size += 0x20 - (size & 0x1F);
    if (old != nullptr) {
        if (old != nullptr) {
            mtl::MemManager::deallocate(old);
            mSecondaryData = nullptr;
        }
    }
    mSecondaryData = (u8*)mtl::MemManager::allocate_head(
        mtl::MemManager::getHandleMEM1(), size, 0x20);
    memset(mSecondaryData, 0, size);
    *elems = (LODElem*)mSecondaryData;
    offset = elemSize;
    if (animCount != 0) {
        *anims = (LODAnimElem*)(mSecondaryData + elemSize);
        offset += animSize;
    }
    if (texNameCount != 0) *texPlttInfos = (nw4r::g3d::ResTexPlttInfo*)(mSecondaryData + offset);
    *chains = (LODElem**)(mSecondaryData + chainOffset);
}

// The memory behind the file becomes the block pool.
void LOD::LODMemMan::adjustBufferOffsets(int elemCount, int typeCount, int fileSize) {
    if (mData != nullptr) {
        int rem = mDataSize - fileSize;
        mPool = mData->getData<LODPoolBlock>(fileSize);
        mPoolSize = rem;
        LOD::LODMemMan::initPool(mPool, rem);
    }
}

// A loaded block, or 0 while it is not there; then starts to load it.
LODBlockHeader* LOD::LODMemMan::getOrCreatePoolData(int id) {
    LODPoolBlock* block = LOD::LODMemMan::findPoolBlockById(mPool, id);
    if (block != nullptr) {
        if (!(block->mFlags & LODPoolBlock::FLAG_LOADED)) return nullptr;
        return block->getData();
    }
    if (!(mFlags & FLAG_LOAD)) {
        int idx = id * 2;
        u32* blocks = mData->mBlocks;
        LODBlockHeader* data = LOD::LODMemMan::allocatePoolBlock(mPool, blocks[idx + 1], id);
        if (data != nullptr) {
            mBlock = data;
            mBlockOffset = blocks[idx];
            mBlockSize = blocks[idx + 1];
            mFlags |= FLAG_LOAD_BLOCK;
        }
    }
    return nullptr;
}

void LOD::LODMemMan::freeBlock(LOD::LODMemMan* manager, LODBlockHeader* data) {
    LOD::LODMemMan::freePoolBlock(manager->mPool, data);
}

void LOD::LODMemMan::setArchiveReadyFlag() {
    mFlags |= FLAG_GIVEN;
}

// Loads in steps: first the header of the file, then the rest, then blocks as they
// are asked for.
void LOD::LODMemMan::driveArchiveLoadState() {
    u32 flags = mFlags;
    if (flags & 0x80000000u) return;
    if (flags & FLAG_GIVEN) return;
    if (!(flags & FLAG_LOAD)) return;
    if (flags & FLAG_LOAD_HEADER) {
        if (flags & FLAG_READING) {
            if (flags & FLAG_READ_DONE) {
                mFlags = (flags & ~(FLAG_LOAD_HEADER | FLAG_READING | FLAG_READ_DONE)) | FLAG_LOAD_FILE;
            }
        } else {
            mFlags = flags | FLAG_READING;
            mFile = CDeviceFile::readCommonArchiveFile(
                mData, mName.c_str(), this, 0, LODFileHeader::SIZE);
        }
    }
    flags = mFlags;
    if (flags & FLAG_LOAD_FILE) {
        if (flags & FLAG_READING) {
            if (flags & FLAG_READ_DONE) {
                mFlags = (flags & ~(FLAG_LOAD_FILE | FLAG_READING | FLAG_READ_DONE)) | FLAG_LOADED | FLAG_NAME_VALID;
            }
        } else {
            mFlags = flags | FLAG_READING;
            LODFileHeader* file = mData;
            if (file->mMagic == LODFileHeader::MAGIC && file->mVersion >= 0x3ED) {
                mFile = CDeviceFile::readCommonArchiveFile(
                    file->getData<void>(LODFileHeader::SIZE), mName.c_str(), this,
                    LODFileHeader::SIZE, file->mSize - LODFileHeader::SIZE);
            } else {
                if (mFile) {
                    CDeviceFile::cancel(mFile);
                    mFile = nullptr;
                }
                mFlags &= ~(FLAG_LOADED | FLAG_LOAD | FLAG_READING | FLAG_READ_DONE);
                if (mSecondaryData) {
                    DELETE_OBJ(mSecondaryData);
                }
            }
        }
    }
    flags = mFlags;
    if (flags & FLAG_LOAD_BLOCK) {
        if (flags & FLAG_READING) {
            if (flags & FLAG_READ_DONE) {
                mFlags = flags & ~(FLAG_LOAD_BLOCK | FLAG_READING | FLAG_READ_DONE);
                LOD::LODMemMan::markPoolBlockReady(mPool, mBlock);
            }
        } else {
            mFlags = flags | FLAG_READING;
            mFile = CDeviceFile::readCommonArchiveFile(
                mBlock, mName.c_str(), this, mBlockOffset, mBlockSize);
        }
    }
}

bool LOD::LODMemMan::OnFileEvent(CEventFile* evt) {
    CFileHandle* current = mFile;
    if (current == evt->mFileHandle) {
        u32 flags = mFlags;
        mFile = nullptr;
        mFlags = flags | FLAG_READ_DONE;
    }
    return true;
}
