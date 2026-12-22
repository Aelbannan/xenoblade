#pragma once

#include <types.h>
#include <revolution/gx.h>
#include "monolib/core/CViewFrame.hpp"  // ml::CRect

// name-guess: ExtendedTexObj. 0x2C-byte texture-work buffer: created by
// CScnTexWorkMan::allocBuffer (new (work mem) ExtendedTexObj) and deleted by
// CScnTexWorkMan::release. Its ctor, dtor and copy helpers are defined in
// code_8049431C.cpp. The GX texture object is the first member, followed by
// the work-pool bookkeeping.
struct ExtendedTexObj {
    ExtendedTexObj(u8* image, u16 w, u16 h, u32 fmt, u8* cursor);
    ~ExtendedTexObj();

    // Copy the EFB rect (rounded to even pixels) into the texture image.
    void copyRect(const ml::CRect* rect, u16 w, u16 h, GXBool mipmap, GXBool clear);
    void blitRect(ml::CRect* rect, GXBool mipmap, GXBool clear);
    void blitViewRect(GXBool mipmap, GXBool clear);

    GXTexObj mTexObj; // +0x00 (GXInitTexObj target)
    u32 mField20;   // +0x20 (image pointer)
    u32 mField24;   // +0x24 (buffer size)
    u32 mField28;   // +0x28 (allocation cursor snapshot)
};
