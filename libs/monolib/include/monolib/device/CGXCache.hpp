#pragma once

#include <types.h>
#include <string.h>
#include "monolib/monolib_types.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat44.hpp"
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
// it pure (retail __vt__11IStateCache slot 3 is null).
//size: 0x4
class IStateCache {
public:
    virtual ~IStateCache() {}
    virtual void execGXCmd(u32 cmd, void* data) = 0;
};

// CGXCache's command ring: a CMsgParam<32> queue plus the IStateCache it
// dispatches to (0x498). Retail constructs it out of line from
// CGXCache::CGXCache with the owning cache, and destroys it through the
// inlined ~CMsgParam<32> / ring-clear chain. The class name is inferred;
// its layout and ctor/dtor are retail.
//size: 0x49C
class CStateCacheMsg {
public:
    // What each command sets, read from CGXCache::execGXCmd (names inferred).
    enum CMD {
        CMD_BLEND_TYPE,
        CMD_BLEND,
        CMD_CLEAR_COLOR,
        CMD_CLEAR_Z,
        CMD_Z_COMP_LOC,
        CMD_Z_WRITE,
        CMD_Z_COMPARE,
        CMD_COLOR_UPDATE,
        CMD_ALPHA_UPDATE,
        CMD_TEV_MODE,
        CMD_TEV_COLOR,
        CMD_VIEWPORT,
        CMD_SCISSOR,
        CMD_CULL,
    };

    CStateCacheMsg(IStateCache* owner) : mOwner(owner) {}
    ~CStateCacheMsg() {}

    void dispatchCmdGX(u32 cmd);
    u32* getCmdPayload(u32 cmd);
    u32* findRingEntry(u32 cmd);

    // Position of a command in the queue, or -1. The two returns give retail's loop exit.
    u32 findCmd(u32 cmd) {
        for (u32 i = 0; i < mMsg.mRing.mSize; i++) {
            if (mMsg.mRing[i].command == cmd) return i;
        }
        return 0xFFFFFFFF;
    }

    // Changes a command's payload and passes it on to the owner. Without force, nothing
    // happens if the payload is already the same.
    template <typename T>
    void setCmd(u32 cmd, const T& value, int force) {
        u32 i = findCmd(cmd);
        if (force == 0) {
            bool same = memcmp(&mMsg.mRing[i].template get<T>(), &value, sizeof(T)) == 0;
            if (same) {
                return;
            }
        }
        mMsg.mRing[i].type = CMsgParamEntry::typeOf(value);
        mMsg.mRing[i].template get<T>() = value;
        dispatchCmdGX(cmd);
    }

    CMsgParam<32> mMsg;   //0x0
    IStateCache* mOwner;  //0x498
};

//size: 0x51C
class CGXCache : public IStateCache {
public:
    CGXCache();
    virtual ~CGXCache();
    virtual void execGXCmd(u32 cmd, void* data);
    void updateCmd2Color(const ml::CCol4& color, int flag);
    void setBlendState(int value, int force);
    void updateCmd1Words(u32 w0, u32 w1, u32 w2, u32 w3, int flag);
    void setZCompareMD(int value, int force);
    void setZWriteMode(int value, int force);
    void setAlphaBlend(int value, int force);
    void setZCompLoc(int value, int force);
    void setColorUpdate(int value, int force);
    void setTevColorNo(const ml::CCol4& color, int flag);
    void setTevColorTx(const ml::CCol4& color, int flag);
    void setDirectColA(int param);
    void setDirectColB(int param);
    // Size of the current view.
    s16 getViewWidth() const { return rect4B8.mSize.x; }
    s16 getViewHeight() const { return rect4B8.mSize.y; }
    void cacheScissor(const ml::CRect16* viewport, const ml::CRect16* scissor, const ml::CRect16* view);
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
    static u32 getWhiteColor();
    void disableTexGen();
    void resetMtxState();
    void resetTevState();
    void resetGXStateA();
    void resetGXFull();
    void resetColorState();
    void resetCopyState();
    void resetScissor();

    //0x0: vtable
    //0x0-0x4: IStateCache
    CStateCacheMsg unk4;      //0x4
    ml::CRect16 rect4A0;      //0x4A0..0x4A7 (scissor rect: x, y, w, h)
    ml::CRect16 rect4A8;      //0x4A8
    ml::CRect16 rect4B0;      //0x4B0
    ml::CRect16 rect4B8;      //0x4B8 (mSize = scissor deltas, read for the aspect ratio)
    ml::CMat44 mProjMtx;      //0x4C0..0x4FF
    s16 unk500;               //0x500
    s16 unk502;               //0x502..0x503
    GXTexObj* unk504;         //0x504 (last texture bound by bindTextureGX)
    u32 unk508;               //0x508..0x50B
    u32 unk50C;               //0x50C
    ml::CRect16 mSubRect;     //0x510 (area the projection is refitted to; mSize is used as right/bottom edge)
    bool mAdjustProj;         //0x518 (refit projection to sub-rect when set)
    u8 unk519[3];             //0x519..0x51B
};
