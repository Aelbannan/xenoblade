// KyoshinHeap: the game's heap regions (CF_MEM1 / CF_MEM2 / CF_BDAT) and the
// stage sub-lists carved out of them.

#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/code_800A34C8.hpp"

#include <string.h>

// Bytes of the lists and regions. A region is created 0x200 bytes larger to
// leave room for its alignment.
#define HEAP_REGION_PAD 0x200
#define MEM1_REGION_SIZE 0x3B1C00
#define MEM2_REGION_SIZE 0x2872000
#define BDAT_REGION_SIZE 0x48900
#define RES_HEAP_SIZE 0x5E8800
#define STAGE_HEAP_SIZE 0xD00800
#define PRELOAD_HEAP_SIZE 0x70E800

#define PRELOAD_WHOLE_SIZE 0x700000
#define PRELOAD_SHARED_SIZE 0x500000
#define RES_UNIT_SIZE 0xBD000 // cf::CfRes rounds its requests up to this
#define FX_BUFFER_SIZE 0x20000

// Buffers of the player characters: 7 own ones, 3 of each shared kind.
#define PC_NUM_SHARED 3
#define PC_BUFFER_SIZE 0xA6000
#define PC_BUFFER_PART6 0x96000
#define PC_SHARED_SIZE 0x106800
#define PC_SHARED_PART8_SIZE 0x32000
#define PC_SHARED_PART0_SIZE 0xC8000
#define PC_SOUND_SIZE 0x62800
#define PC_EFFECT_SIZE 0x99000
#define PC_NUM_IDS 14

// ---------------------------------------------------------------------------
// Block lists. Each static object gets its destructor registration emitted just
// before it; the singleton's registration and storage follow.
static cf::HeapBlockList sHeapRegionMem1;
static cf::HeapBlockList sHeapRegionMem2;
static cf::HeapBlockList sHeapRegionBdat;
static cf::HeapBlockList sResHeap;
static cf::HeapBlockList sStageHeap;
static cf::HeapBlockList sPreloadHeap;

inline KyoshinHeap::KyoshinHeap() {
    mMem1Handle = mtl::INVALID_HANDLE;
    mMem2Handle = mtl::INVALID_HANDLE;
    mBdatHandle = mtl::INVALID_HANDLE;
    clear();
}

inline KyoshinHeap* KyoshinHeap::getInstance() {
    static KyoshinHeap instance;
    return &instance;
}

inline void KyoshinHeap::clear() {
    mMapBuffer = NULL;
    mIdBuffer = NULL;
    mMapMpfBuffer = NULL;
    mLodBuffer = NULL;
    mLgtEnvBuffer = NULL;
    mObjBuffer = NULL;
    mObjBufferSize = 0;
    mSeBuffer0 = NULL;
    mSeBuffer1 = NULL;
    mTBoxBuffer = NULL;
    memset(mScriptWork, 0, sizeof(mScriptWork));
    memset(mPcBuffers, 0, sizeof(mPcBuffers));
}

// Releases the three regions, then resets the state.
inline void KyoshinHeap::release() {
    if (mMem1Handle != mtl::INVALID_HANDLE) {
        mtl::MemManager::erase(mMem1Handle);
        mMem1Handle = mtl::INVALID_HANDLE;
    }
    if (mMem2Handle != mtl::INVALID_HANDLE) {
        mtl::MemManager::erase(mMem2Handle);
        mMem2Handle = mtl::INVALID_HANDLE;
    }
    if (mBdatHandle != mtl::INVALID_HANDLE) {
        mtl::MemManager::erase(mBdatHandle);
        mBdatHandle = mtl::INVALID_HANDLE;
    }
    clear();
}

KyoshinHeap::~KyoshinHeap() {
    release();
}

// Makes the list one free block over the memory of a new region. The block starts 0x100 bytes in,
// rounded up to 0x20.
static inline void initRegion(cf::HeapBlockList& list, mtl::ALLOC_HANDLE handle, u32 size, u32 id) {
    void* block = mtl::MemManager::getMaxAllocData(handle);
    cf::HeapBlockList* region = &list;
    u32 data = (u32)block + 0x100;
    if (data & 0x1F) {
        data = (data + 0x20) - (data & 0x1F);
    }
    region->init((void*)data, size, id);
}

// Allocates from the start of the list, or from its end when size is negative.
static inline void* allocBlock(cf::HeapBlockList& heap, int size, int flags) {
    if (size == 0) {
        return NULL;
    }
    if (size > 0) {
        return heap.alloc(size, flags);
    }
    return heap.allocTail(-size, flags);
}

static inline BOOL setBlockInfo(cf::HeapBlockList& heap, void* block, int index, u32 value) {
    BOOL result = FALSE;
    if (block != NULL) {
        heap.setInfo(block, index, value);
        result = TRUE;
    }
    return result;
}

static inline void freeBlock(cf::HeapBlockList& heap, void* block) {
    if (block != NULL) {
        heap.free(block);
    }
}

void KyoshinHeap::CreateRegions() {
    // Heap usage figures (percent used, MB used, MB free). Nothing reads them in
    // the release build; retail still makes the calls and starts the u32->float
    // conversions.
    f32 percent = mtl::MemManager::getPercentAlloc(mtl::MemManager::getHandleMEM1());
    f32 usedMb = mtl::MemManager::getBlockSize(mtl::MemManager::getHandleMEM1()) >> 20;
    f32 freeMb = (mtl::MemManager::getRegionSize(mtl::MemManager::getHandleMEM1()) -
                  mtl::MemManager::getBlockSize(mtl::MemManager::getHandleMEM1())) >> 20;
    percent = mtl::MemManager::getPercentAlloc(mtl::MemManager::getHandleMEM2());
    usedMb = mtl::MemManager::getBlockSize(mtl::MemManager::getHandleMEM2()) >> 20;
    freeMb = (mtl::MemManager::getRegionSize(mtl::MemManager::getHandleMEM2()) -
              mtl::MemManager::getBlockSize(mtl::MemManager::getHandleMEM2())) >> 20;

    if (mMem1Handle == mtl::INVALID_HANDLE) {
        mMem1Handle = mtl::MemManager::create(mtl::MemManager::getHandleMEM1(),
                                              MEM1_REGION_SIZE + HEAP_REGION_PAD, "CF_MEM1");
        initRegion(sHeapRegionMem1, mMem1Handle, MEM1_REGION_SIZE, 0);
    }

    if (mMem2Handle == mtl::INVALID_HANDLE) {
        mMem2Handle = mtl::MemManager::create(mtl::MemManager::getHandleMEM2(),
                                              MEM2_REGION_SIZE + HEAP_REGION_PAD, "CF_MEM2");
        initRegion(sHeapRegionMem2, mMem2Handle, MEM2_REGION_SIZE, 1);
    }

    if (mBdatHandle == mtl::INVALID_HANDLE) {
        mBdatHandle = mtl::MemManager::create(mtl::MemManager::getHandleMEM2(),
                                              BDAT_REGION_SIZE + HEAP_REGION_PAD, "CF_BDAT");
        initRegion(sHeapRegionBdat, mBdatHandle, BDAT_REGION_SIZE, 1);
    }

    mIdBuffer = sHeapRegionMem1.alloc(0x300000, 0);
    mScriptWork[0] = sHeapRegionMem1.alloc(0x51000, 0);
    mScriptWork[1] = sHeapRegionMem1.alloc(0x46800, 0);
    mScriptWork[2] = sHeapRegionMem1.alloc(0x10000, 0);
    mLgtEnvBuffer = sHeapRegionMem1.alloc(0xA000, 0);

    mEffectBuffer = sHeapRegionMem2.alloc(0xF4000, 0);
    mPcHeapBuffer = static_cast<u8*>(sHeapRegionMem2.alloc(
        7 * PC_BUFFER_SIZE + PC_NUM_SHARED * (PC_SHARED_SIZE + PC_SOUND_SIZE + PC_EFFECT_SIZE), 0));
    mStageHeapBuffer = sHeapRegionMem2.alloc(STAGE_HEAP_SIZE, 0);
    mSeBuffer0 = sHeapRegionMem2.alloc(0x106000, 0);
    mSeBuffer1 = sHeapRegionMem2.alloc(0x1A0000, 0);
    mTBoxBuffer = sHeapRegionMem2.alloc(0xF800, 0);
    mFxBuffers = static_cast<u8*>(sHeapRegionMem2.alloc(2 * FX_BUFFER_SIZE, 0));
    mResHeapBuffer = sHeapRegionMem2.alloc(RES_HEAP_SIZE, 0);
    mPreloadHeapBuffer = sHeapRegionMem2.alloc(PRELOAD_HEAP_SIZE, 0);

    field_0x30 = NULL;
    mMapBdatBuffer = sHeapRegionBdat.alloc(0x20000, 0);
    mMenuBdatBuffer = sHeapRegionBdat.alloc(0x28000, 0);

    u8* base = mPcHeapBuffer;
    mPcBuffers[0] = base;
    mPcBuffers[1] = base + 1 * PC_BUFFER_SIZE;
    mPcBuffers[2] = base + 2 * PC_BUFFER_SIZE;
    mPcBuffers[3] = base + 3 * PC_BUFFER_SIZE;
    mPcBuffers[4] = base + 4 * PC_BUFFER_SIZE;
    mPcBuffers[5] = base + 5 * PC_BUFFER_SIZE;
    mPcBuffers[6] = base + 6 * PC_BUFFER_SIZE;
    mPcSharedBuffers = base + 7 * PC_BUFFER_SIZE;
    mPcSoundBuffers = base + 7 * PC_BUFFER_SIZE + PC_NUM_SHARED * PC_SHARED_SIZE;
    mPcEffectBuffers = base + 7 * PC_BUFFER_SIZE + PC_NUM_SHARED * (PC_SHARED_SIZE + PC_SOUND_SIZE);

    sResHeap.init(getInstance()->mResHeapBuffer, RES_HEAP_SIZE, 3);
    resetPreload();
    resetStage();

    mPreloadWhole = sPreloadHeap.alloc(PRELOAD_WHOLE_SIZE, 0);
    sPreloadHeap.setInfo(mPreloadWhole, 2, 0x11111111);
    mPreloadShared = NULL;
}

void KyoshinHeap::init() {
    getInstance()->CreateRegions();
}

void KyoshinHeap::shutdown() {
    getInstance()->release();
}

void* KyoshinHeap::getMapBuffer() {
    return getInstance()->mMapBuffer;
}

void* KyoshinHeap::getLodBuffer() {
    return getInstance()->mLodBuffer;
}

void* KyoshinHeap::getObjBuffer() {
    return getInstance()->mObjBuffer;
}

void* KyoshinHeap::getIdBuffer() {
    return getInstance()->mIdBuffer;
}

void* KyoshinHeap::getLgtEnvBuffer() {
    return getInstance()->mLgtEnvBuffer;
}

void* KyoshinHeap::getScriptWork0() {
    return getInstance()->mScriptWork[0];
}

void* KyoshinHeap::getScriptWork1() {
    return getInstance()->mScriptWork[1];
}

void* KyoshinHeap::getScriptWork2() {
    return getInstance()->mScriptWork[2];
}

u8* KyoshinHeap::getPcBufferPart6(int index) {
    return getInstance()->mPcBuffers[index] + PC_BUFFER_PART6;
}

u8* KyoshinHeap::getPcBuffer(int index) {
    return getInstance()->mPcBuffers[index];
}

// One value per character id.
struct PcPartTable {
    u32 values[PC_NUM_IDS];
};

u32 KyoshinHeap::getPcPartSize(unsigned int pcId, unsigned int part) {
    static PcPartTable sOffsets0 = {{ 0x96000, 0x20800, 0x2F800, 0x32000, 0x2F800, 0x2A800, 0x39800, 0x32000, 0x2F800, 0x94000, 0x94000, 0x94000, 0x2F800, 0x2F800 }};
    static PcPartTable sOffsets1 = {{ 0x0, 0x28000, 0x1E000, 0x2D000, 0x23000, 0x2A800, 0x32000, 0x2A800, 0x1E000, 0x800, 0x800, 0x800, 0x23000, 0x23000 }};
    static PcPartTable sOffsets2 = {{ 0x0, 0x1B800, 0x16800, 0xF000, 0x16800, 0x14000, 0x11800, 0x11800, 0x19000, 0x800, 0x800, 0x800, 0x16800, 0x16800 }};
    static PcPartTable sOffsets3 = {{ 0x0, 0x19000, 0x1E000, 0x16800, 0x19000, 0x19000, 0x14000, 0x16800, 0x1E000, 0x800, 0x800, 0x800, 0x19000, 0x19000 }};
    static PcPartTable sOffsets4 = {{ 0x0, 0x19000, 0x14000, 0x11800, 0x14000, 0x14000, 0x5000, 0x11800, 0x11800, 0x800, 0x800, 0x800, 0x14000, 0x14000 }};
    static PcPartTable* sTables[6] = {
        &sOffsets0, &sOffsets1, &sOffsets2, &sOffsets3, &sOffsets4, NULL,
    };
    PcPartTable* table = sTables[part];
    if (pcId >= PC_NUM_IDS) {
        return table->values[0];
    }
    return table->values[pcId];
}

u32 KyoshinHeap::getPcPartOffset(unsigned int pcId, unsigned int part) {
    static PcPartTable sOffsetsZero;
    static PcPartTable sOffsets5 = {{ 0x0, 0x20800, 0x2F800, 0x32000, 0x2F800, 0x2A800, 0x39800, 0x32000, 0x2F800, 0x94000, 0x94000, 0x94000, 0x2F800, 0x2F800 }};
    static PcPartTable sOffsets6 = {{ 0x0, 0x48800, 0x4D800, 0x5F000, 0x52800, 0x55000, 0x6B800, 0x5C800, 0x4D800, 0x94800, 0x94800, 0x94800, 0x52800, 0x52800 }};
    static PcPartTable sOffsets7 = {{ 0x0, 0x64000, 0x64000, 0x6E000, 0x69000, 0x69000, 0x7D000, 0x6E000, 0x66800, 0x95000, 0x95000, 0x95000, 0x69000, 0x69000 }};
    static PcPartTable sOffsets8 = {{ 0x0, 0x7D000, 0x82000, 0x84800, 0x82000, 0x82000, 0x91000, 0x84800, 0x84800, 0x95800, 0x95800, 0x95800, 0x82000, 0x82000 }};
    static PcPartTable* sTables[6] = {
        &sOffsetsZero, &sOffsets5, &sOffsets6, &sOffsets7, &sOffsets8, NULL,
    };
    PcPartTable* table = sTables[part];
    if (pcId >= PC_NUM_IDS) {
        return table->values[0];
    }
    return table->values[pcId];
}

u8* KyoshinHeap::getPcSharedPart8(int index) {
    return getInstance()->mPcSharedBuffers + index * PC_SHARED_SIZE;
}

u8* KyoshinHeap::getPcSharedPart0(int index) {
    u8* buffer = getInstance()->mPcSharedBuffers + index * PC_SHARED_SIZE;
    if (buffer != NULL) {
        buffer += PC_SHARED_PART8_SIZE;
    }
    return buffer;
}

u8* KyoshinHeap::getPcSharedPart7(int index) {
    u8* buffer = getInstance()->mPcSharedBuffers + index * PC_SHARED_SIZE;
    if (buffer != NULL) {
        buffer += PC_SHARED_PART8_SIZE;
    }
    if (buffer != NULL) {
        buffer += PC_SHARED_PART0_SIZE;
    }
    return buffer;
}

u8* KyoshinHeap::getPcSoundBuffer(int index) {
    if (index >= PC_NUM_SHARED) return NULL;
    return getInstance()->mPcSoundBuffers + index * PC_SOUND_SIZE;
}

u8* KyoshinHeap::getPcEffectBuffer(int index) {
    if (index >= PC_NUM_SHARED) return NULL;
    return getInstance()->mPcEffectBuffers + index * PC_EFFECT_SIZE;
}

void* KyoshinHeap::allocRes(int size) {
    return allocBlock(sResHeap, size, 0);
}

BOOL KyoshinHeap::containsRes(void* block) {
    if (block == NULL) return FALSE;
    return sResHeap.contains(block);
}

BOOL KyoshinHeap::setResInfo(void* block, int index, u32 value) {
    return setBlockInfo(sResHeap, block, index, value);
}

void KyoshinHeap::freeRes(void* block) {
    freeBlock(sResHeap, block);
}

u32 KyoshinHeap::getMaxFreeRes() {
    return sResHeap.getMaxFreeSize();
}

u32 KyoshinHeap::getFreeResUnits() {
    return sResHeap.getTotalFreeSize() / RES_UNIT_SIZE;
}

void* KyoshinHeap::getPreloadBuffer() {
    KyoshinHeap* heap = getInstance();
    return heap->mPreloadWhole != NULL ? heap->mPreloadWhole : heap->mPreloadShared;
}

u32 KyoshinHeap::getPreloadSharedSize() {
    return PRELOAD_SHARED_SIZE;
}

void* KyoshinHeap::getPreloadShared() {
    return getInstance()->mPreloadShared;
}

void* KyoshinHeap::allocPreload(int size, int checkOnly) {
    if (size == 0) return NULL;
    KyoshinHeap* heap = getInstance();
    if (heap->mPreloadWhole != NULL) {
        freePreload(heap->mPreloadWhole, 0);
        heap->mPreloadWhole = NULL;
    }
    if (heap->mPreloadShared == NULL) {
        void* shared = sPreloadHeap.alloc(PRELOAD_SHARED_SIZE, 0);
        heap->mPreloadShared = shared;
        if (shared != NULL) {
            sPreloadHeap.setInfo(shared, 2, 0x99999999);
        }
    }
    void* block;
    if (size > 0) {
        block = sPreloadHeap.alloc(size, checkOnly);
    } else {
        block = sPreloadHeap.allocTail(-size, checkOnly);
    }
    if (checkOnly != 0 && block != NULL) {
        freePreload(block, checkOnly);
    }
    return block;
}

BOOL KyoshinHeap::containsPreload(void* block) {
    if (block == NULL) return FALSE;
    return sPreloadHeap.contains(block);
}

BOOL KyoshinHeap::hasPreloadWhole() {
    return getInstance()->mPreloadWhole != NULL;
}

void* KyoshinHeap::getPreloadWhole() {
    KyoshinHeap* heap = getInstance();
    if (heap->mPreloadWhole != NULL) {
        return heap->mPreloadWhole;
    }
    resetPreload();
    void* whole = sPreloadHeap.alloc(PRELOAD_WHOLE_SIZE, 0);
    heap->mPreloadWhole = whole;
    sPreloadHeap.setInfo(whole, 2, 0x11111111);
    return heap->mPreloadWhole;
}

BOOL KyoshinHeap::setPreloadInfo(void* block, int index, u32 value) {
    return setBlockInfo(sPreloadHeap, block, index, value);
}

void KyoshinHeap::freePreload(void* block, int unused) {
    freeBlock(sPreloadHeap, block);
}

void KyoshinHeap::resetPreload() {
    KyoshinHeap* heap = getInstance();
    sPreloadHeap.init(heap->mPreloadHeapBuffer, PRELOAD_HEAP_SIZE, 4);
    heap->mPreloadWhole = NULL;
    heap->mPreloadShared = NULL;
}

void KyoshinHeap::resetStage() {
    KyoshinHeap* heap = getInstance();
    sStageHeap.init(heap->mStageHeapBuffer, STAGE_HEAP_SIZE, 5);
    heap->mMapBuffer = NULL;
    heap->mMapMpfBuffer = NULL;
    heap->mLodBuffer = NULL;
    heap->mObjBuffer = NULL;
    heap->mObjBufferSize = 0;
}

void* KyoshinHeap::allocMapBuffer(int size) {
    KyoshinHeap* heap = getInstance();
    if (heap->mMapBuffer != NULL) {
        freeBlock(sStageHeap, heap->mMapBuffer);
    }
    void* buffer = allocBlock(sStageHeap, size, 0);
    heap->mMapBuffer = buffer;
    return buffer;
}

void* KyoshinHeap::allocMapMpfBuffer(int size) {
    KyoshinHeap* heap = getInstance();
    if (heap->mMapMpfBuffer != NULL) {
        freeBlock(sStageHeap, heap->mMapMpfBuffer);
    }
    void* buffer = allocBlock(sStageHeap, size, 0);
    heap->mMapMpfBuffer = buffer;
    return buffer;
}

// The LOD data and the object data are taken from the end of the list.
void* KyoshinHeap::allocLodBuffer(int size) {
    KyoshinHeap* heap = getInstance();
    if (heap->mLodBuffer != NULL) {
        freeBlock(sStageHeap, heap->mLodBuffer);
    }
    void* buffer = allocBlock(sStageHeap, -size, 0);
    heap->mLodBuffer = buffer;
    return buffer;
}

void* KyoshinHeap::allocObjBuffer(int size) {
    KyoshinHeap* heap = getInstance();
    if (heap->mObjBuffer != NULL) {
        freeBlock(sStageHeap, heap->mObjBuffer);
    }
    void* buffer = allocBlock(sStageHeap, -size, 0);
    heap->mObjBuffer = buffer;
    heap->mObjBufferSize = size;
    return buffer;
}

void* KyoshinHeap::getEffectBuffer() {
    return getInstance()->mEffectBuffer;
}

void* KyoshinHeap::getTBoxBuffer() {
    return getInstance()->mTBoxBuffer;
}

void* KyoshinHeap::getSeBuffer0() {
    return getInstance()->mSeBuffer0;
}

void* KyoshinHeap::getSeBuffer1() {
    return getInstance()->mSeBuffer1;
}

void* KyoshinHeap::getMapBdatBuffer() {
    return getInstance()->mMapBdatBuffer;
}

void* KyoshinHeap::getMenuBdatBuffer() {
    return getInstance()->mMenuBdatBuffer;
}

void* KyoshinHeap::getFxBuffer(int index) {
    KyoshinHeap* heap = getInstance();
    if (index == 0) {
        return heap->mFxBuffers;
    }
    if (index == 1) {
        return heap->mFxBuffers + FX_BUFFER_SIZE;
    }
    return NULL;
}
