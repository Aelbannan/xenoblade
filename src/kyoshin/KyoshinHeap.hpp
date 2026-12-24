#pragma once

#include <types.h>
#include "monolib/util/MemManager.hpp"

// The game's heap regions (CF_MEM1 / CF_MEM2 / CF_BDAT), the fixed buffers cut
// from them and the block lists for resources, stage data and preloaded maps.
// Defined in kyoshin/code_800A75FC.cpp. The names are guesses from the callers:
// mostly the cf::IResInfo* class that returns a buffer as its resource base.
class KyoshinHeap {
public:
    KyoshinHeap();
    ~KyoshinHeap();

    static KyoshinHeap* getInstance();

    static void init();
    static void shutdown();

    // Fixed buffers, one per kind of resource.
    static void* getMapBuffer();    // IResInfoMap
    static void* getLodBuffer();    // IResInfoLOD
    static void* getObjBuffer();    // IResInfoObj
    static void* getIdBuffer();     // IResInfoID
    static void* getLgtEnvBuffer(); // the map's light environment
    static void* getScriptWork0();  // VM memory of the three script slots
    static void* getScriptWork1();
    static void* getScriptWork2();
    static void* getEffectBuffer();   // IResInfoEffect
    static void* getTBoxBuffer();     // IResInfoTBox
    static void* getSeBuffer0();      // IResInfoSe, sound records 0 and 1
    static void* getSeBuffer1();
    static void* getMapBdatBuffer();  // IResInfoMapBdat
    static void* getMenuBdatBuffer(); // common/jp/bdat_menu_*.bin
    static void* getFxBuffer(int index); // work of the two sound effect buses

    // Player characters (IResInfoPc). The part number is the resource's part type.
    // Parts 1-5 lie in the character's own buffer; their sizes and offsets depend
    // on the character id and are asked for with part type - 1.
    static u8* getPcBuffer(int index);
    static u8* getPcBufferPart6(int index);
    static u32 getPcPartSize(unsigned int pcId, unsigned int part);
    static u32 getPcPartOffset(unsigned int pcId, unsigned int part);
    static u8* getPcSharedPart8(int index);
    static u8* getPcSharedPart0(int index);
    static u8* getPcSharedPart7(int index);
    static u8* getPcSoundBuffer(int index);  // part 9
    static u8* getPcEffectBuffer(int index); // part 10

    // In all allocators below a negative size allocates from the end.

    // Resources loaded by cf::CfRes.
    static void* allocRes(int size);
    static BOOL containsRes(void* block);
    static BOOL setResInfo(void* block, int index, u32 value);
    static void freeRes(void* block);
    static u32 getMaxFreeRes();
    static u32 getFreeResUnits();

    // Preloaded map (IResInfoPreloadMap). It gets one block over the whole list, or
    // a smaller one when event models need the rest; allocPreload switches to that.
    static void* getPreloadBuffer(); // whichever of the two is there
    static u32 getPreloadSharedSize();
    static void* getPreloadShared();
    static void* allocPreload(int size, int checkOnly);
    static BOOL containsPreload(void* block);
    static BOOL hasPreloadWhole();
    static void* getPreloadWhole();
    static BOOL setPreloadInfo(void* block, int index, u32 value);
    static void freePreload(void* block, int unused);
    static void resetPreload();

    // Stage data: each call replaces the buffer of its kind.
    static void resetStage();
    static void* allocMapBuffer(int size);
    static void* allocMapMpfBuffer(int size);
    static void* allocLodBuffer(int size);
    static void* allocObjBuffer(int size);

private:
    void CreateRegions();
    void release();
    void clear();

    mtl::ALLOC_HANDLE mMem1Handle; // 0x00
    mtl::ALLOC_HANDLE mMem2Handle; // 0x04
    mtl::ALLOC_HANDLE mBdatHandle; // 0x08
    u8 unk0C[4];
    void* mMapBuffer;       // 0x10
    void* mMapMpfBuffer;    // 0x14
    void* mLodBuffer;       // 0x18
    void* mLgtEnvBuffer;    // 0x1C
    void* mIdBuffer;        // 0x20
    void* mStageHeapBuffer; // 0x24
    void* mPreloadHeapBuffer; // 0x28
    u8* mPcHeapBuffer;      // 0x2C
    void* field_0x30;       // only cleared
    void* mObjBuffer;       // 0x34
    void* mSeBuffer0;       // 0x38
    void* mSeBuffer1;       // 0x3C
    void* mMapBdatBuffer;   // 0x40
    void* mMenuBdatBuffer;  // 0x44
    u8 unk48[4];
    u8* mFxBuffers;         // 0x4C
    void* mTBoxBuffer;      // 0x50
    void* mPreloadWhole;    // 0x54
    void* mPreloadShared;   // 0x58
    u8* mPcBuffers[13];     // 0x5C: the first 7 are set
    u8* mPcSharedBuffers;   // 0x90: three
    u8* mPcSoundBuffers;    // 0x94: three
    u8* mPcEffectBuffers;   // 0x98: three
    void* mResHeapBuffer;   // 0x9C
    void* mScriptWork[3];   // 0xA0
    void* mEffectBuffer;    // 0xAC
    int mObjBufferSize;     // 0xB0: size argument of the last allocObjBuffer
};
