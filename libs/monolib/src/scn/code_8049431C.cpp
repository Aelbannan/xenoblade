// Decompiled for monolib/src/scn/code_8049431C

#include <types.h>
#include <revolution/gx.h>
#include <monolib/core/CViewFrame.hpp>
#include "libs/monolib/src/scn/ExtendedTexObj.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CGXCache.hpp"

extern "C" {

    extern void setAlphaBlend__8CGXCacheFv(void* self, int, int);
    extern void updateCmd1Words__8CGXCacheFv(void* self, int, int, int, int, int);
    extern void* cacheInstance__9CDeviceGX;
}

extern "C" ExtendedTexObj* TexObj_InitExt(ExtendedTexObj* texObj, u8* image, u16 w, u16 h, u32 fmt, u8* p6) {
    GXInitTexObj(&texObj->mTexObj, image, w, h, (GXTexFmt)fmt, GX_CLAMP, GX_CLAMP, 0);
    GXInitTexObjFilter(&texObj->mTexObj, GX_LINEAR, GX_NEAR);
    texObj->mField20 = (u32)image;
    texObj->mField24 = GXGetTexBufferSize(w, h, fmt, 0, 0);
    texObj->mField28 = (u32)p6;
    return texObj;
}

ExtendedTexObj::~ExtendedTexObj() {}

void TexObj_CopyRect(ExtendedTexObj* texObj, ml::CRect* rect, u16 w, u16 h, GXBool p3, GXBool p4) {
    // Declare (for colors) then assign (for load order): MWCC numbers
    // copy-temps by declaration order but schedules loads by assignment order.
    s16 x;
    u16 dstW;
    s16 y;
    u16 dstH;
    s16 rw;
    s16 rh;
    GXBool clearFmt;
    GXBool clearAll;
    x = rect->mPos.x;
    dstW = w;
    y = rect->mPos.y;
    dstH = h;
    rw = rect->mSize.x;
    rh = rect->mSize.y;
    clearFmt = p3;
    clearAll = p4;
    if ((x & 1) != 0)
        x = x - 1;
    if ((y & 1) != 0)
        y = y - 1;
    if ((rw & 1) != 0)
        rw = rw - 1;
    if ((rh & 1) != 0)
        rh = rh - 1;
    if (rw != 0 && rh != 0) {
        CDeviceGX::getCacheInstance()->setZWriteMode(0, 0);
        CDeviceGX::getCacheInstance()->setZCompareMD(0, 0);
        setAlphaBlend__8CGXCacheFv(cacheInstance__9CDeviceGX, 0, 0);
        updateCmd1Words__8CGXCacheFv(cacheInstance__9CDeviceGX, 1, 4, 5, 0, 0);
        GXSetTexCopySrc((u16)x, (u16)y, (u16)rw, (u16)rh);
        GXSetTexCopyDst(w, h, GXGetTexObjFmt(&texObj->mTexObj), p3);
        GXCopyTex((void*)texObj->mField20, p4);
        GXPixModeSync();
        GXInvalidateTexAll();
        DCFlushRange((void*)texObj->mField20, texObj->mField24);
    }
}

extern "C" void TexObj_BlitRect(ExtendedTexObj* texObj, ml::CRect* rect, GXBool p3, GXBool p4) {
    TexObj_CopyRect(texObj, rect, GXGetTexObjWidth(&texObj->mTexObj), GXGetTexObjHeight(&texObj->mTexObj), p3, p4);
}

extern "C" void TexObj_BlitViewRect(ExtendedTexObj* texObj, GXBool p2, GXBool p3) {
    CView* view = CView::getCurrentView();
    if (view != 0) {
        ml::CRect rect;
        CView::insetRectToView(rect, view);
        if (rect.mPos.x & 1) { rect.mPos.x++; rect.mSize.x--; }
        if (rect.mPos.y & 1) { rect.mPos.y++; rect.mSize.y--; }
        if (rect.mSize.x & 1) { rect.mSize.x--; }
        if (rect.mSize.y & 1) { rect.mSize.y--; }
        TexObj_CopyRect(texObj, &rect, GXGetTexObjWidth(&texObj->mTexObj), GXGetTexObjHeight(&texObj->mTexObj), p2, p3);
    }
}
