// Decompiled for monolib/src/scn/code_8049431C

#include <types.h>
#include <revolution/gx.h>
#include <monolib/core/CViewFrame.hpp>
#include "monolib/scn/ExtendedTexObj.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CGXCache.hpp"

extern "C" {

    extern void* cacheInstance__9CDeviceGX;
}

ExtendedTexObj::ExtendedTexObj(u8* image, u16 w, u16 h, u32 fmt, u8* cursor) {
    GXInitTexObj(&mTexObj, image, w, h, (GXTexFmt)fmt, GX_CLAMP, GX_CLAMP, 0);
    GXInitTexObjFilter(&mTexObj, GX_LINEAR, GX_NEAR);
    mField20 = (u32)image;
    mField24 = GXGetTexBufferSize(w, h, fmt, 0, 0);
    mField28 = (u32)cursor;
}

ExtendedTexObj::~ExtendedTexObj() {}

void ExtendedTexObj::blitViewRect(GXBool mipmap, GXBool clear) {
    CView* view = CView::getCurrentView();
    if (view != 0) {
        ml::CRect rect;
        CView::insetRectToView(rect, view);
        if (rect.mPos.x & 1) { rect.mPos.x++; rect.mSize.x--; }
        if (rect.mPos.y & 1) { rect.mPos.y++; rect.mSize.y--; }
        if (rect.mSize.x & 1) { rect.mSize.x--; }
        if (rect.mSize.y & 1) { rect.mSize.y--; }
        copyRect(&rect, GXGetTexObjWidth(&mTexObj), GXGetTexObjHeight(&mTexObj), mipmap, clear);
    }
}

void ExtendedTexObj::blitRect(ml::CRect* rect, GXBool mipmap, GXBool clear) {
    copyRect(rect, GXGetTexObjWidth(&mTexObj), GXGetTexObjHeight(&mTexObj), mipmap, clear);
}

void ExtendedTexObj::copyRect(const ml::CRect* rect, u16 w, u16 h, GXBool mipmap, GXBool clear) {
    s16 x = rect->mPos.x;
    s16 y = rect->mPos.y;
    s16 rw = rect->mSize.x;
    s16 rh = rect->mSize.y;
    if ((x & 1) != 0)
        x = x - 1;
    if ((y & 1) != 0)
        y = y - 1;
    if ((rw & 1) != 0)
        rw = rw - 1;
    if ((rh & 1) != 0)
        rh = rh - 1;
    if (rw == 0 || rh == 0)
        return;
    CDeviceGX::getCacheInstance()->setZWriteMode(0, 0);
    CDeviceGX::getCacheInstance()->setZCompareMD(0, 0);
    CDeviceGX::getCacheInstance()->setAlphaBlend(0, 0);
    CDeviceGX::getCacheInstance()->updateCmd1Words(1, 4, 5, 0, 0);
    GXSetTexCopySrc((u16)x, (u16)y, (u16)rw, (u16)rh);
    GXSetTexCopyDst(w, h, GXGetTexObjFmt(&mTexObj), mipmap);
    GXCopyTex((void*)mField20, clear);
    GXPixModeSync();
    GXInvalidateTexAll();
    DCFlushRange((void*)mField20, mField24);
}
