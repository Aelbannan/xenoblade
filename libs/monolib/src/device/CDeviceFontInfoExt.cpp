// Auto-scaffolded catalog TU for monolib/src/device/CDeviceFontInfoExt
#include <harness_catalog.h>
#include <string.h>
#include <revolution/enc/encunicode.h>
#include <nw4r/ut/ut_Font.h>
#include "monolib/device/CDeviceFontInfoExt.hpp"
#include "monolib/util/MemManager.hpp"

extern "C" {
// .sbss2:0x8066B558 (4B) | lbl_8066DCF8 - font-name blob; its address is passed
// as the pName/tag to nw4r::ut::PackedFont (retail li r4, lbl_8066DCF8@sda21).
// Zero-filled const+initializer aggregate lands in .sbss2 (NOBITS) per the
// MWCC small-data placement rules (docs/MWCC_CASES.md "Data-only TU").
extern const char lbl_8066DCF8[4] = {0, 0, 0, 0};
}

extern "C" void* getFont__18CDeviceFontInfoExtFv(CDeviceFontInfoExt* self) { return (void*)((u8*)self + 0x1c); }
extern "C" void* getFontConst__18CDeviceFontInfoExtFv(CDeviceFontInfoExt* self) { return (void*)((u8*)self + 0x1c); }
u16 CDeviceFontInfoExt::getLineHeight() { return mLineHeight; }
u32 CDeviceFontInfoExt::getBufferSize() { return mBufferSize; }
u32 CDeviceFontInfoExt::getMode() { return mMode; }
u32 CDeviceFontInfoExt::getState() { return mState; }
s32 CDeviceFontInfoExt::getFlags() { return mFlags; }

void CDeviceFontInfoExt::advanceState() {
    u32 v = mInitState;
    if (v - 1 <= 1) mInitState = v + 1;
}
void CDeviceFontInfoExt::initState() {
    u32 v = mInitState;
    if (v == 0) mInitState = v + 1;
}
u32 CDeviceFontInfoExt::isStateNonZero() {
    u32 v = mInitState;
    return ((u32)(-(s32)v | (s32)v)) >> 31;
}
u32 CDeviceFontInfoExt::isStateReady() {
    s32 v = (s32)mInitState;
    return v >= 3;
}


// Byte-uniform view of CharWidths so the 3-byte copy lowers as halfword+byte.
struct PlainWidths {
    u8 left;
    u8 glyphWidth;
    u8 charWidth;
};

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
    // Lead byte re-read from the buffer keeps the boundary compares on the
    // loaded value.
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
    u32 destLen = 2;
    u32 srcLen = strlen(src);
    ENCConvertStringUtf8ToUtf16(dest, &destLen, (const u8*)src, &srcLen);

    reinterpret_cast<nw4r::ut::Font*>(_1C)->GetGlyph(&glyph, dest[0]);

    *pCellX = glyph.cellX;
    *pCellY = glyph.cellY;
    *ppTexture = glyph.pTexture;
    nw4r::ut::CharWidths widths = glyph.widths;
    *pGlyphWidth = widths.glyphWidth;
    return pStr;
}
CDeviceFontInfoExt* CDeviceFontInfoExt::create() {
    CDeviceFont* font = CDeviceFont::getInstance();
    return new (font->mAllocHandle) CDeviceFontInfoExt();
}

extern "C" void __ct__Q34nw4r2ut10PackedFontFv(void* self);
extern "C" void Destroy__Q34nw4r2ut10PackedFontFv(void* self);
extern "C" void __dt__Q34nw4r2ut10PackedFontFv(void* self, int flag);

CDeviceFontInfoExt::CDeviceFontInfoExt() {
    mFlags = 0;
    mFontData = 0;
    mFontInfo = 0;
    mFontBuffer = 0;
    __ct__Q34nw4r2ut10PackedFontFv((u8*)this + 0x1C);
    mInitState = 0;
}

// CDeviceFontInfoExt::~CDeviceFontInfoExt() (us-8045742c, 0x88) -- mirrors the
// accepted CDeviceFontInfoRom dtor recipe: compiler-emitted vptr re-store,
// PackedFont::Destroy, guarded deallocate of the +0x18 buffer, explicit
// PackedFont dtor call with the MWCC destroy-without-delete flag (-1, cf.
// drawGX()->~CDrawGX()), and the implicit deleting-flag operator delete.
CDeviceFontInfoExt::~CDeviceFontInfoExt() {
    Destroy__Q34nw4r2ut10PackedFontFv((u8*)this + 0x1C);
    if (mFontBuffer != NULL) {
        mtl::MemManager::deallocate(mFontBuffer);
        mFontBuffer = NULL;
    }
    __dt__Q34nw4r2ut10PackedFontFv((u8*)((u32)this + 0x1C), -1);
}

