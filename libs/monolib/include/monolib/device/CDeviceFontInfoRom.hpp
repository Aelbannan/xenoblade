#pragma once

#include <types.h>

#include "monolib/device/CDeviceFont.hpp"
#include "nw4r/ut/ut_RomFont.h"
#include <revolution/os/OSFont.h>

// The font of the console's ROM. size: 0x34
class CDeviceFontInfoRom : public IDeviceFontInfo {
public:
    CDeviceFontInfoRom();
    virtual ~CDeviceFontInfoRom();

    static CDeviceFontInfoRom* create();

    virtual s32 getFontId();
    virtual u32 getTexWidth();             // OS font sheetWidth
    virtual u32 getTexHeight();              // OS font sheetHeight
    virtual u32 getTexFormat();        // OS font sheetFormat
    virtual u16 getLineHeight();        // OS font cellHeight
    virtual const char* getCharGlyph(const char* str, void** texOut, u32* xOut,
                                     u32* yOut, u32* widthOut);
    virtual nw4r::ut::Font* getFont();            // &mRomFont
    virtual const nw4r::ut::Font* getFontConst(); // &mRomFont
    virtual void stepDelete();
    virtual void requestDelete();
    virtual bool isDeleteRequested();
    virtual bool isDeleteReady();

    // 0x00: IDeviceFontInfo base (vptr)
    u32 mFontId;                 // 0x04 - always 0 (name-guess)
    OSFontHeader* mFontData;     // 0x08 - buffer for the system font
    OSFontHeader* mFontInfo;     // 0x0C - the same, once the font is loaded
    u32 mDeleteStep;             // 0x10 - 0 in use, 1 to 3 since requestDelete(), 3 may be deleted (name-guess)
    nw4r::ut::RomFont mRomFont;  // 0x14 - embedded ROM font instance
    void* mFontBuffer;           // 0x30 - allocated buffer for RomFont
};
