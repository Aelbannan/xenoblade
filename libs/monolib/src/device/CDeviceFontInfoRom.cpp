// The font of the console's ROM, loaded with OSInitFont.

#include <types.h>
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceFontInfoRom.hpp"
#include <revolution/os/OSFont.h>

// name-guess: current ROM font-info singleton, set in the ctor and cleared in
// the dtor.
CDeviceFontInfoRom* spDeviceFontInfoRom;

CDeviceFontInfoRom::CDeviceFontInfoRom(void)
    : mFontId(0),
      mFontData(nullptr),
      mFontInfo(nullptr),
      mDeleteStep(0),
      mRomFont(),
      mFontBuffer(nullptr) {
    mFontData = static_cast<OSFontHeader*>(mtl::MemManager::allocate_tail(
        mtl::MemManager::getHandleStatic(), 0x145000, 0x20));

    if (OSInitFont(mFontData)) {
        mFontInfo = mFontData;
    }

    u32 bufSize = nw4r::ut::RomFont::GetRequireBufferSize();
    mFontBuffer = mtl::MemManager::allocate_tail(
        mtl::MemManager::getHandleStatic(), bufSize, 0x20);
    mRomFont.Load(mFontBuffer);

    spDeviceFontInfoRom = this;
}

CDeviceFontInfoRom::~CDeviceFontInfoRom(void) {
    mRomFont.Unload();

    if (mFontBuffer != nullptr) {
        mtl::MemManager::deallocate(mFontBuffer);
        mFontBuffer = nullptr;
    }

    if (mFontData != nullptr) {
        mtl::MemManager::deallocate(mFontData);
        mFontData = nullptr;
    }

    spDeviceFontInfoRom = nullptr;
}

const char* CDeviceFontInfoRom::getCharGlyph(const char* str, void** texOut,
                                             u32* xOut, u32* yOut, u32* widthOut) {
    return OSGetFontTexture(str, texOut, xOut, yOut, widthOut);
}

CDeviceFontInfoRom* CDeviceFontInfoRom::create() {
    CDeviceFont* font = CDeviceFont::getInstance();
    return new (font->mAllocHandle) CDeviceFontInfoRom();
}

void CDeviceFontInfoRom::stepDelete(void) {
    // Increment mDeleteStep when it is 1 or 2 (unsigned range check)
    if (mDeleteStep - 1 <= 1) {
        mDeleteStep++;
    }
}

void CDeviceFontInfoRom::requestDelete(void) {
    if (mDeleteStep == 0) {
        mDeleteStep++;
    }
}

bool CDeviceFontInfoRom::isDeleteRequested() {
    return mDeleteStep != 0;
}

bool CDeviceFontInfoRom::isDeleteReady(void) {
    return (int)mDeleteStep >= 3;
}

nw4r::ut::Font* CDeviceFontInfoRom::getFont() { return &mRomFont; }

const nw4r::ut::Font* CDeviceFontInfoRom::getFontConst() { return &mRomFont; }

u16 CDeviceFontInfoRom::getLineHeight() {
    return mFontInfo->cellHeight;
}

u32 CDeviceFontInfoRom::getTexFormat() {
    return mFontInfo->sheetFormat;
}

u32 CDeviceFontInfoRom::getTexHeight() {
    return mFontInfo->sheetHeight;
}

u32 CDeviceFontInfoRom::getTexWidth() {
    return mFontInfo->sheetWidth;
}

s32 CDeviceFontInfoRom::getFontId() {
    return mFontId;
}

// name-guess: nothing reads it.
u32 sDeviceFontInfoRomReserved;
