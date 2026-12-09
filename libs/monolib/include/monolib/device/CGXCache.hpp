#pragma once

#include <types.h>
#include "monolib/monolib_types.hpp"
#include "monolib/work/CMsgParam.hpp"
#include "revolution/GX.h"

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------
extern "C" { extern char lbl_eu_8056BFE4[]; }
extern "C" { extern char lbl_eu_8056BFF0[]; }
extern "C" void dispatchCmdGX__8CGXCacheFv(void* self, u32 cmd);
extern "C" void disableTexGen__8CGXCacheFv(void* self);
extern "C" void resetTevState__8CGXCacheFv(void* self);
extern "C" void* getCmdPayload__8CGXCacheFv(void* self, u32 cmd);

// Viewport rect produced by CGXCache::getViewRectGX (four s16 fields).
struct CGXCacheViewportRect {
    s16 x;       // +0x0
    s16 y;       // +0x2
    s16 width;   // +0x4
    s16 height;  // +0x6
};

//size: 0x4
class IStateCache {
public:
    virtual ~IStateCache();
};

//size: 0x51c
class CGXCache : public IStateCache {
public:
    CGXCache();
    virtual ~CGXCache();
    void clearStubFunc(u32 r4);
    void bindTextureGX(GXTexObj* pTexObj, u16 r5, u16 r6);
    ml::CCol4* getClearColor();
    void setOrthoProj();
    bool resetGXStateA();
    void resetMtxState();
    void setZCompareMD(int r4, int r5);
    void setZWriteMode(int r4, int r5);
    void setTevColorNo(const ml::CCol4& r4, int r5);
    void setTevColorTx(const ml::CCol4& r4, int r5);
    void setDirectColA(int r4);
    void setDirectColB(int r4);
    void setBlendState(int r4, int r5);
    void setPerspProj(float f1, float f2, float f3);
    int scaleRingWidth(int r4);
    CGXCacheViewportRect* getViewRectGX();

    //0x0: vtable
    //0x0-0x4: IStateCache
    CMsgParam<32> unk4;
    // Message target the ring dispatches found commands to (retail stores the
    // cache itself here from its constructor; CGXCache.cpp's dispatcher calls
    // the object at this address through vtable slot 3).
    void* mMesgTarget; //0x49C
    u8 unk4A0[0x50C - 0x4A0];
    u32 unk50C;
    u8 unk510[0xC];
};
