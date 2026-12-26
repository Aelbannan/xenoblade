#pragma once

#include <types.h>
#include "monolib/device/CDeviceBase.hpp"
#include "monolib/device/CDeviceVICb.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceRemotePad.hpp"
#include "monolib/device/CGXCache.hpp"
#include <revolution/GX.h>

enum EVerticalFilter {
    VFILTER_NONE,
    VFILTER_1,
    VFILTER_2,
    VFILTER_3
};

//size: 0x798
class CDeviceGX : public CDeviceBase, public CDeviceVICb {
public:
    CDeviceGX(const char* pName, CWorkThread* pParent);
    virtual ~CDeviceGX();
    static bool isInitialized();
    static void setUseDrawSync(bool state);
    static bool usesDrawSync();
    static CDeviceGX* getInstance();
    static void updateVerticalFilter(EVerticalFilter filter);
    virtual void viAfterDrawDone();
    virtual void viBeginFrame();
    static void drawFrame();
    static void copyEfb(void* pDestFrameBuffer);
    static void onRenderWork();
    static int getHeapSize();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();
    static void drawSyncCallback(u16 token);
    static void setValues(GXPixelFmt format, u32 heapSize);


    static inline CGXCache* getCacheInstance(){
        return cacheInstance;
    }

    inline void setUnk260(float f){
        if(f < 0) f = 0;
        else if(f > 2) f = 2;
        unk260 = f;
    }

    static inline void copyEfbToXfb(void* pDestFrameBuffer);
    static inline void calculateCost();

    static inline CDeviceGX* create(const char* pName, CWorkThread* pParent){
        CDeviceGX* device = new (CWorkThreadSystem::getWorkMem()) CDeviceGX(pName, pParent);
        CWorkUtil::entryWork(device, pParent, false);
        device->mFlags |= FLAG_CREATED;
        return device;
    }

    static inline void initialize(){
        setValues(GX_PF_RGB8_Z24, REGION_SIZE);
    }

    //0x0: vtable
    //0x0-1c8: CDeviceBase
    //0x1c8-1cc: CDeviceVICb
    //name-guess: the end of the drawing is found with draw sync tokens and a fifo break point, not with GXDrawDone
    BOOL mUseDrawSync; //0x1CC
    GXFifoObj mFifo; //0x1D0
    u8* mGxHeap; //0x250
    u8* mGxHeapEndAddr; //0x254
    u8 mVFilter[8]; //0x258
    float unk260;
    float mFifoLoad; // 0x264 part of the fifo that the last frame filled, 2 = all of it
    u8 pad_268[4];
    u32 mFifoWritePtr; // 0x26C fifo pointers at the last drawFrame
    u32 mFifoReadPtr; // 0x270
    u8 mClearEfb; // 0x274 clear flag of GXCopyDisp; if 0, drawFrame clears by drawing
    u8 pad_275[3];
    EVerticalFilter mFilter; //0x278
    CGXCache mCache; // 0x27C

    //Graphics callback tokens
    static const u16 token1 = 0xB00B;
    static const u16 token2 = 0xBEEF;

private:
    static const u32 REGION_SIZE = 0x180000;

    static CDeviceGX* spInstance;
    static CGXCache* cacheInstance;
    static GXPixelFmt pixelFormat;
    static int gxHeapSize;
    static float sCostTime;
    static const char* sGpCostName; // name-guess
};
