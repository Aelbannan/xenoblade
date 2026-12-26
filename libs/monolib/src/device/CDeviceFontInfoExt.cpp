// CDeviceFontInfoExt - PackedFont external font info provider
#include <types.h>
#include <string.h>
#include <revolution/enc/encunicode.h>
#include <nw4r/ut/ut_Font.h>
#include "monolib/device/CDevice.hpp"
#include "monolib/device/CDeviceFontInfoExt.hpp"
#include "monolib/util/MemManager.hpp"

const char sNoGlyphGroups[4] = {0, 0, 0, 0};

CDeviceFontInfoExt::CDeviceFontInfoExt(u32 fontId, void* pData)
    : mFontId(fontId),
      mFontData(nullptr),
      mFontInfo(nullptr),
      mFontBuffer(pData),
      mPackedFont(),
      mDeleteStep(0) {
    u32 bufSize = nw4r::ut::PackedFont::GetRequireBufferSize(mFontBuffer, sNoGlyphGroups, 1.0f);
    void* buf = mtl::MemManager::allocate_head(CDevice::getDevSys2Handle(), bufSize, 0x20);
    mPackedFont.Construct(buf, bufSize, mFontBuffer, sNoGlyphGroups);
    if (mFontBuffer != nullptr) {
        mtl::MemManager::deallocate(mFontBuffer);
        mFontBuffer = nullptr;
    }
    mFontBuffer = buf;

    nw4r::ut::Glyph glyph;
    static_cast<nw4r::ut::Font*>(&mPackedFont)->GetGlyph(&glyph, 'A');
    mTexWidth = glyph.texWidth;
    mTexHeight = glyph.texHeight;
    mHeight = glyph.height;
    mTexFormat = glyph.texFormat;
    mLineHeight = glyph.height;
}

CDeviceFontInfoExt::~CDeviceFontInfoExt() {
    mPackedFont.Destroy();
    if (mFontBuffer != nullptr) {
        mtl::MemManager::deallocate(mFontBuffer);
        mFontBuffer = nullptr;
    }
}

// Converts a UTF-8 string into the UTF-16 buffer. (name-guess)
static inline void convertUtf8ToUtf16(const char* src, u16* dest, u32 destSize) {
    u32 destLen = destSize;
    u32 srcLen = strlen(src);
    ENCConvertStringUtf8ToUtf16(dest, &destLen, (const u8*)src, &srcLen);
}

const char* CDeviceFontInfoExt::getCharGlyph(const char* pStr, void** ppTexture,
                                             u32* pCellX, u32* pCellY,
                                             u32* pGlyphWidth) {
    nw4r::ut::Glyph glyph;
    char src[3];
    u16 dest[2];

    reinterpret_cast<u16&>(src[0]) = 0;
    src[2] = 0;
    src[0] = pStr[0];
    ++pStr;
    dest[0] = 0;
    dest[1] = 0;
    // The first byte of a two-byte Shift JIS character.
    u8 lead = static_cast<u8>(src[0]);
    switch ((u32)lead) {
    case 0x81:
    case 0x82:
    case 0x83:
    case 0x84:
    case 0x85:
    case 0x86:
    case 0x87:
    case 0x88:
    case 0x89:
    case 0x8A:
    case 0x8B:
    case 0x8C:
    case 0x8D:
    case 0x8E:
    case 0x8F:
    case 0x90:
    case 0x91:
    case 0x92:
    case 0x93:
    case 0x94:
    case 0x95:
    case 0x96:
    case 0x97:
    case 0x98:
    case 0x99:
    case 0x9A:
    case 0x9B:
    case 0x9C:
    case 0x9D:
    case 0x9E:
    case 0x9F:
    case 0xE0:
    case 0xE1:
    case 0xE2:
    case 0xE3:
    case 0xE4:
    case 0xE5:
    case 0xE6:
    case 0xE7:
    case 0xE8:
    case 0xE9:
    case 0xEA:
    case 0xEB:
    case 0xEC:
    case 0xED:
    case 0xEE:
    case 0xEF:
        src[1] = pStr[0];
        ++pStr;
        break;
    default:
        break;
    }

    // Convert to UTF-16 and fetch that codepoint's glyph from the embedded font.
    convertUtf8ToUtf16(src, dest, 2);

    mPackedFont.GetGlyph(&glyph, dest[0]);

    *pCellX = glyph.cellX;
    *pCellY = glyph.cellY;
    *ppTexture = glyph.pTexture;
    nw4r::ut::CharWidths widths = glyph.widths;
    *pGlyphWidth = widths.glyphWidth;
    return pStr;
}

CDeviceFontInfoExt* CDeviceFontInfoExt::create(u32 fontId, void* pData) {
    CDeviceFont* font = CDeviceFont::getInstance();
    return new (font->mAllocHandle) CDeviceFontInfoExt(fontId, pData);
}

void CDeviceFontInfoExt::stepDelete() {
    u32 v = mDeleteStep;
    if (v - 1 <= 1) mDeleteStep = v + 1;
}
void CDeviceFontInfoExt::requestDelete() {
    u32 v = mDeleteStep;
    if (v == 0) mDeleteStep = v + 1;
}
bool CDeviceFontInfoExt::isDeleteRequested() {
    return mDeleteStep != 0;
}
bool CDeviceFontInfoExt::isDeleteReady() {
    s32 v = (s32)mDeleteStep;
    return v >= 3;
}

nw4r::ut::Font* CDeviceFontInfoExt::getFont() { return &mPackedFont; }
const nw4r::ut::Font* CDeviceFontInfoExt::getFontConst() { return &mPackedFont; }
u16 CDeviceFontInfoExt::getLineHeight() { return mLineHeight; }
u32 CDeviceFontInfoExt::getTexFormat() { return mTexFormat; }
u32 CDeviceFontInfoExt::getTexHeight() { return mTexHeight; }
u32 CDeviceFontInfoExt::getTexWidth() { return mTexWidth; }
s32 CDeviceFontInfoExt::getFontId() { return mFontId; }
