#pragma once

#include <types.h>
#include "monolib/monolib_types.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CRect16.hpp"
#include "monolib/work/CMsgParam.hpp"
#include "revolution/GX.h"
#include "revolution/MTX.h"

// Viewport rect produced by CGXCache::getViewRectGX (four s16 fields).
struct CGXCacheViewportRect {
    s16 x;       // +0x0
    s16 y;       // +0x2
    s16 width;   // +0x4
    s16 height;  // +0x6
};

// GX state-cache interface. CStateCacheMsg hands every changed command to
// its owner through execGXCmd (vtable slot 3); the interface itself leaves
// it pure (retail __vt__11IStateCache slot 3 is null). The ctor is defined
// after CGXCache::CGXCache in CGXCache.cpp, so retail calls it out of line.
//size: 0x4
class IStateCache {
public:
    IStateCache();
    virtual ~IStateCache() {}
    virtual void execGXCmd(u32 sel, void* data) = 0;
};

// CGXCache's command ring: a CMsgParam<32> queue plus the IStateCache it
// dispatches to (0x498). Retail constructs it out of line from
// CGXCache::CGXCache with the owning cache, and destroys it through the
// inlined ~CMsgParam<32> / ring-clear chain. The class name is inferred;
// its layout and ctor/dtor are retail.
//size: 0x49C
class CStateCacheMsg {
public:
    CStateCacheMsg(IStateCache* owner);

    void dispatchCmdGX(u32 cmd);
    u32* getCmdPayload(u32 cmd);
    u32* findRingEntry(u32 cmd);

    // Inline ring helpers (defined in CGXCache.cpp, expanded at each call).
    template <u32 CMD> u32 findCmd();
    template <s32 CMD> u32 findCmdS();
    void setWordCmd9(const u32* wid, int flag);
    template <u32 CMD> void setRectCmd(const u32* pair);

    CMsgParam<32> mMsg;   //0x0
    IStateCache* mOwner;  //0x498
};

//size: 0x51C
class CGXCache : public IStateCache {
public:
    CGXCache();
    virtual ~CGXCache();
    virtual void execGXCmd(u32 sel, void* data);
    void updateCmd2Color(const ml::CCol4& color, int flag);
    void setBlendState(int param1, int param2);
    void updateCmd1Words(u32 w0, u32 w1, u32 w2, u32 w3, int flag);
    void setZCompareMD(int param1, int param2);
    void setZWriteMode(int param1, int param2);
    void setAlphaBlend(int param1, int param2);
    void setZCompLoc(int param1, int param2);
    void setColorUpdate(int param1, int param2);
    void setTevColorNo(const ml::CCol4& color, int flag);
    void setTevColorTx(const ml::CCol4& color, int flag);
    void setDirectColA(int param);
    void setDirectColB(int param);
    void cacheScissor(void* a, void* b, void* c);
    bool bindTextureGX(GXTexObj* texObj, u16 w, u16 h);
    ml::CCol4* getClearColor();
    s16* getSubRectPtr();
    BOOL getAdjustFlag();
    void clearStubFunc(u32 cmd);
    void updateOrthoGX();
    void setOrthoProj();
    void setPerspProj(f32 fovy, f32 znear, f32 zfar);
    void makePerspProj(Mtx44 projOut, f32 fovy, f32 nearZ, f32 farZ);
    int scaleRingWidth(int param);
    CGXCacheViewportRect* getViewRectGX();
    u32 getWhiteColor();
    void disableTexGen();
    void resetMtxState();
    void resetTevState();
    void resetGXStateA();
    void resetGXFull();

    //0x0: vtable
    //0x0-0x4: IStateCache
    CStateCacheMsg unk4;      //0x4
    ml::CRect16 rect4A0;      //0x4A0..0x4A7 (scissor rect: x, y, w, h)
    ml::CRect16 rect4A8;      //0x4A8
    ml::CRect16 rect4B0;      //0x4B0
    ml::CRect16 rect4B8;      //0x4B8 (mSize = scissor deltas, read for the aspect ratio)
    Mtx44 mProjMtx;           //0x4C0..0x4FF
    s16 unk500;               //0x500
    s16 unk502;               //0x502..0x503
    GXTexObj* unk504;         //0x504 (last texture bound by bindTextureGX)
    u32 unk508;               //0x508..0x50B
    u32 unk50C;               //0x50C
    s16 mRectLeft;            //0x510 (sub-rect left edge)
    s16 mRectTop;             //0x512 (sub-rect top edge)
    s16 mRectRight;           //0x514 (sub-rect right edge)
    s16 mRectBottom;          //0x516 (sub-rect bottom edge)
    u8 mAdjustProj;           //0x518 (refit projection to sub-rect when set)
    u8 unk519[3];             //0x519..0x51B
};
