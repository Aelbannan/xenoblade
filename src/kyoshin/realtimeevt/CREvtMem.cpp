#include "kyoshin/realtimeevt/CREvtMem.hpp"

#include "kyoshin/cf/CInfoCf.hpp"
#include "monolib/util/MemManager.hpp"

namespace cf {

CREvtMem* CREvtMem::sInstance = nullptr;

CREvtMem::CREvtMem()
    : mFlags(0), mRegionStart(nullptr), mRegionSize(0), mArenaStart(nullptr), mArenaEnd(nullptr), mArenaSize(0),
      mArenaPos(nullptr), field_0x28(0.0f) {
    sInstance = this;
    mChunks[0] = nullptr;
    mChunks[1] = nullptr;
}

CREvtMem::~CREvtMem() {
    freeChunks();
    sInstance = nullptr;
}

u32 CREvtMem::initArena(u32 chunkSize, u32 reserve) {
    sInstance->mRegionStart = static_cast<u8*>(CInfoCf::getPreloadBuffer());
    sInstance->mRegionSize = CInfoCf::getPreloadSize();
    sInstance->mArenaStart = sInstance->mRegionStart;
    sInstance->mArenaEnd = sInstance->mRegionStart + sInstance->mRegionSize;
    sInstance->mArenaSize = sInstance->mArenaEnd - sInstance->mArenaStart;
    sInstance->mArenaPos = sInstance->mArenaStart;

    u32 chunk = chunkSize;
    if (chunk == 0) chunk = 0x100000;

    if (reserve + chunk + 0x1000 < sInstance->mArenaSize) {
        sInstance->mChunks[0] = sInstance->carveChunk(chunk);
    } else {
        sInstance->mChunks[0] = static_cast<u8*>(
            mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), chunk, 0x20));
        sInstance->mFlags |= FLAG_CHUNK0_MEM2;
    }

    if (reserve + (chunk * 2) + 0x1000 < sInstance->mArenaSize) {
        sInstance->mChunks[1] = sInstance->carveChunk(chunk);
    } else {
        sInstance->mChunks[1] = static_cast<u8*>(
            mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), chunk, 0x20));
        sInstance->mFlags |= FLAG_CHUNK1_MEM2;
    }

    return chunk;
}

void CREvtMem::freeChunks() {
    if (sInstance->mFlags & FLAG_CHUNK0_MEM2) {
        if (sInstance->mChunks[0] != nullptr) {
            mtl::MemManager::deallocate(sInstance->mChunks[0]);
            sInstance->mChunks[0] = nullptr;
        }
        sInstance->mFlags &= ~FLAG_CHUNK0_MEM2;
    }

    if (sInstance->mFlags & FLAG_CHUNK1_MEM2) {
        if (sInstance->mChunks[1] != nullptr) {
            mtl::MemManager::deallocate(sInstance->mChunks[1]);
            sInstance->mChunks[1] = nullptr;
        }
        sInstance->mFlags &= ~FLAG_CHUNK1_MEM2;
    }
}

void* CREvtMem::alloc(u32 size, u32 alignment, int useMEM1) {
    CREvtMem* mem = sInstance;
    u8* end = mem->mArenaEnd;

    if (mem->mArenaPos + size > end) {
        if (useMEM1) {
            return mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM1(), size, 0x20);
        }
        return nullptr;
    }

    u32 rem = reinterpret_cast<u32>(mem->mArenaPos) % alignment;
    u32 pad = 0;
    if (rem != 0) pad = alignment - rem;
    void* block = mem->mArenaPos + pad;
    mem->mArenaPos += size + pad;
    return block;
}

void CREvtMem::free(void* ptr) {
    CREvtMem* mem = sInstance;

    if (mem->mArenaStart <= ptr && mem->mArenaEnd > ptr) {
        return;
    }

    if (ptr != nullptr) {
        mtl::MemManager::deallocate(ptr);
    }
}

u8* CREvtMem::getChunk(u32 index) {
    return sInstance->mChunks[index];
}

} // namespace cf
