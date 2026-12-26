#pragma once

#include <types.h>
#include "monolib/device/CDeviceFont.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// Empty glyph group names for nw4r::ut::PackedFont.
extern const char sNoGlyphGroups[4];

class CDeviceFontInfoExt : public IDeviceFontInfo {
public:
    CDeviceFontInfoExt(u32 fontId, void* pData);
    virtual ~CDeviceFontInfoExt();

    virtual const char* getCharGlyph(const char* pStr, void** ppTexture, u32* pCellX,
                                     u32* pCellY, u32* pGlyphWidth);
    static CDeviceFontInfoExt* create(u32 fontId, void* pData);
    virtual void stepDelete();
    virtual void requestDelete();
    virtual bool isDeleteRequested();
    virtual bool isDeleteReady();

    virtual nw4r::ut::Font* getFont();
    virtual const nw4r::ut::Font* getFontConst();
    virtual u16 getLineHeight();
    virtual u32 getTexFormat();
    virtual u32 getTexHeight();
    virtual u32 getTexWidth();
    virtual s32 getFontId();

    u32 mFontId; // name-guess
    void* mFontData;
    void* mFontInfo;
    u16 mTexWidth;
    u16 mTexHeight;
    u16 mHeight;
    u16 pad_16;
    // name-guess: the destructor deallocates this pointer with MemManager.
    void* mFontBuffer;
    nw4r::ut::PackedFont mPackedFont; // 0x1C..0x58
    u32 mTexFormat;
    u16 mLineHeight;
    u16 pad_5E;
    u32 mDeleteStep; // 0 in use, 1 to 3 since requestDelete(), 3 may be deleted (name-guess)
};
