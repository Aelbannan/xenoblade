#pragma once

#include <types.h>
#include <nw4r/ut/ut_Font.h>

class CDeviceFontInfoExt {
public:
    CDeviceFontInfoExt();
    virtual ~CDeviceFontInfoExt();
    // Decodes the first (possibly double-byte) character of pStr to UTF-16,
    // fetches its glyph from the embedded font and copies out its metrics.
    // NOTE: matched as the retail-mangled free symbol
    // getCharGlyph__18CDeviceFontInfoExtFv in CDeviceFontInfoExt.cpp.
    const char* getCharGlyph(const char* pStr, u32** ppTexture, u32* pCellX,
                              u32* pCellY, u32* pGlyphWidth);
    void create();
    void advanceState();
    void initState();
    void isStateNonZero();
    void isStateReady();

    // TODO: add fields
    void* getFont();
    void* getFontConst();
    u16 getLineHeight();
    u32 getBufferSize();
    u16 getMode();
    u16 getState();
    u32 getFlags();

private:
    u32 mFlags;
    u8 field_08[0x14];        // 0x08..0x1C
    nw4r::ut::Font mFont;     // 0x1C
    u8 field_24[0x34];        // 0x24..0x58
    u32 mBufferSize;
    u16 mLineHeight;
    u16 mMode;
    u16 mState;
    u16 field_5E_pad;
    u32 mInitState;
};

