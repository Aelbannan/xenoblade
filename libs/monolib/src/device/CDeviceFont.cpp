// CDeviceFont - font device work thread.
//
// The device owns one CDeviceFontLayer child work thread per CFontLayer
// owner. The static functions below forward to the layer of the given owner;
// a null owner means the device's own layer.

#include "monolib/device/CDeviceFont.hpp"

#include <string.h>
#include <wchar.h>

#include <revolution/ENC.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <nw4r/ut/ut_TextWriterBase.h>

#include "monolib/device/CDevice.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFontInfoExt.hpp"
#include "monolib/device/CDeviceFontInfoRom.hpp"
#include "monolib/device/CDeviceFontLayer.hpp"
#include "monolib/device/CDeviceFontLoader.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lib/CLib.hpp"
#include "monolib/work/CWorkUtil.hpp"
#include "monolib/core/CFontLayer.hpp"
#include "monolib/core/CDesktop.hpp"

const char* sEuFontPath = "font/font_eu5.brfna";
const char* sMenuFontPath = "font/MenuFont.brfna";

CDeviceFont* spDeviceFont = nullptr;
u32 sDeviceFontInitCount = 0;
const char* spDeviceFontSharedText = nullptr;
u32 sDeviceFontFrameCount = 0;

// The shared text in UTF-16, for wkRender.
wchar_t sDeviceFontUtf16Buf[0x200];

inline CDeviceFontLayer* CDeviceFont::findLayer(CFontLayer* owner) {
    for (reslist<CWorkThread*>::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
        CDeviceFontLayer* layer = CDeviceFontLayer::convertToFontLayer(*it);
        if (layer != nullptr && layer->mOwner == owner) {
            return layer;
        }
    }
    return nullptr;
}

CDeviceFont::CDeviceFont(const char* pName, CWorkThread* pParent)
    : CDeviceBase(pName, pParent, 0x200) {
    mFontLayer = nullptr;
    mFontState = FONT_STATE_WAIT_DEVICE;
    spDeviceFont = this;
    mInfoList.reserve(mAllocHandle, 8);
    sDeviceFontInitCount = 0;
}

CDeviceFont::~CDeviceFont() {
    spDeviceFont = nullptr;
}

CDeviceFont* CDeviceFont::getInstance() {
    return spDeviceFont;
}

CFontLayer* CDeviceFont::getFontLayer() {
    CDeviceFont* font = spDeviceFont;
    if (font == nullptr) {
        return nullptr;
    }
    return font->mFontLayer;
}

// Creates a layer for `owner`. Returns 0 while there is no font device.
u32 CDeviceFont::createLayer(CFontLayer* owner) {
    CDeviceFont* font = spDeviceFont;
    if (font == nullptr) return 0;

    CDeviceFontLayer* layer = CDeviceFontLayer::create("CDeviceFontLayer", font);
    layer->mOwner = owner;
    return 1;
}

// Marks the layer of `owner` for removal. Called by CFontLayer's destructor;
// null does not stand for the device's own layer here.
u32 CDeviceFont::destroyLayer(CFontLayer* owner) {
    if (spDeviceFont == nullptr) return 0;

    CDeviceFontLayer* layer = getInstance()->findLayer(owner);
    if (layer == nullptr) return 0;
    layer->mRemoveRequest = 1;
    return 1;
}

void CDeviceFont::queueText(CFontLayer* owner, int x, int y, const char* str) {
    if (spDeviceFont == nullptr) return;
    if (owner == nullptr) owner = spDeviceFont->mFontLayer;

    CDeviceFontLayer* layer = getInstance()->findLayer(owner);
    if (layer == nullptr) return;
    layer->queueText(x, y, str);
}

u32 CDeviceFont::getScaledTextHeight(CFontLayer* owner) {
    if (spDeviceFont == nullptr) return 0;
    if (owner == nullptr) owner = spDeviceFont->mFontLayer;

    CDeviceFontLayer* layer = getInstance()->findLayer(owner);
    if (layer == nullptr) return 0;
    return layer->getScaledTextHeight();
}

void CDeviceFont::setTextColor(CFontLayer* owner, const ml::CCol4* col) {
    if (spDeviceFont == nullptr) return;
    if (owner == nullptr) owner = spDeviceFont->mFontLayer;

    CDeviceFontLayer* layer = getInstance()->findLayer(owner);
    if (layer == nullptr) return;
    layer->setTextColor(col);
}

void CDeviceFont::setFontScale(CFontLayer* owner, f32 scaleX, f32 scaleY) {
    if (spDeviceFont == nullptr) return;
    if (owner == nullptr) owner = spDeviceFont->mFontLayer;

    CDeviceFontLayer* layer = getInstance()->findLayer(owner);
    if (layer == nullptr) return;
    layer->setFontScale(scaleX, scaleY);
}

void CDeviceFont::setFontId(CFontLayer* owner, u32 id) {
    if (spDeviceFont == nullptr) return;
    if (owner == nullptr) owner = spDeviceFont->mFontLayer;

    CDeviceFontLayer* layer = getInstance()->findLayer(owner);
    if (layer == nullptr) return;
    layer->setFontId(id);
}

void CDeviceFont::setShadow(CFontLayer* owner, u32 mode) {
    if (spDeviceFont == nullptr) return;
    if (owner == nullptr) owner = spDeviceFont->mFontLayer;

    CDeviceFontLayer* layer = getInstance()->findLayer(owner);
    if (layer == nullptr) return;
    layer->setShadow(mode);
}

// The linker removed this function from the game; its body and its name are a guess. Evidence: the Japanese version has
// a function of 0x11C bytes here, the size of this one with an int width and without the spacing, and the constant pool
// of the unit begins with the conversions from int and from u32. The loop is that of CDeviceFontLayer::measureTextWidth.
// Width of one line of text.
u32 CDeviceFont::getTextWidth(const char* str, u32 fontId, f32 scale) {
    if (spDeviceFont == nullptr) return 0;

    IDeviceFontInfo* info = getFontInfo(fontId);
    if (info == nullptr) return 0;

    u32 width = 0;
    while (*str != 0) {
        void* tex;
        u32 texX, texY, glyphWidth;
        str = info->getCharGlyph(str, &tex, &texX, &texY, &glyphWidth);
        if (fontId != 0) {
            glyphWidth += 2;
        }
        width = (u32)((f32)(int)glyphWidth * scale + (f32)width);
    }
    return width;
}

nw4r::ut::Font* CDeviceFont::getFont(CFontLayer* owner, u32 index) {
    if (spDeviceFont == nullptr) return nullptr;
    if (owner == nullptr) owner = spDeviceFont->mFontLayer;

    CDeviceFontLayer* layer = getInstance()->findLayer(owner);
    if (layer == nullptr) return nullptr;
    return layer->getFont(index);
}

// The usable font with this id, or else the first usable one.
IDeviceFontInfo* CDeviceFont::getFontInfo(u32 fontId) {
    if (spDeviceFont == nullptr) return nullptr;

    for (reslist<IDeviceFontInfo*>::iterator it = spDeviceFont->mInfoList.begin(); it != spDeviceFont->mInfoList.end(); ++it) {
        if (!(*it)->isStateNonZero() && (*it)->getFlags() == (s32)fontId) {
            return *it;
        }
    }
    for (reslist<IDeviceFontInfo*>::iterator it = spDeviceFont->mInfoList.begin(); it != spDeviceFont->mInfoList.end(); ++it) {
        if (!(*it)->isStateNonZero()) {
            return *it;
        }
    }
    return nullptr;
}

// The usable font with this id, or null.
IDeviceFontInfo* CDeviceFont::findFontByDevice(u32 id) {
    if (spDeviceFont == nullptr) return nullptr;

    for (reslist<IDeviceFontInfo*>::iterator it = spDeviceFont->mInfoList.begin(); it != spDeviceFont->mInfoList.end(); ++it) {
        if (!(*it)->isStateNonZero() && (*it)->getFlags() == (s32)id) {
            return *it;
        }
    }
    return nullptr;
}

void CDeviceFont::replayQueue(CFontLayer* owner, int flush) {
    if (spDeviceFont == nullptr) return;
    if (owner == nullptr) owner = spDeviceFont->mFontLayer;

    CDeviceFontLayer* layer = getInstance()->findLayer(owner);
    if (layer == nullptr) return;
    layer->replayQueue(flush);
}

// Adds a font from font file data; wkUpdate then sets it up (mFontState = FONT_STATE_SET_UP).
u32 CDeviceFont::createFontInfo(u32 id, void* pData) {
    if (spDeviceFont == nullptr) return 0;

    IDeviceFontInfo* info = CDeviceFontInfoExt::create(id, pData);
    spDeviceFont->mInfoList.push_back(info);
    spDeviceFont->mFontState = FONT_STATE_SET_UP;
    return 1;
}

void CDeviceFont::wkUpdate() {
    for (reslist<IDeviceFontInfo*>::iterator it = mInfoList.begin(); it != mInfoList.end(); ++it) {
        (*it)->advanceState();
    }
    for (reslist<IDeviceFontInfo*>::iterator it = mInfoList.begin(); it != mInfoList.end(); ++it) {
        if ((*it)->isStateReady() != 0) {
            if (*it != nullptr) {
                delete *it;
                *it = nullptr;
            }
            mInfoList.erase(it);
            break;
        }
    }

    switch (mFontState) {
    case FONT_STATE_WAIT_DEVICE:
        if (CDeviceFile::getInstance() != nullptr && CDeviceFile::isInitialized()) {
            CDeviceFontLoader* loader = CDeviceFontLoader::create("CDeviceFontLoader", this);
            if (isLanguageJapanese()) {
                loader->setFontPath(1, sMenuFontPath);
            } else {
                loader->setFontPath(1, sEuFontPath);
            }
            mFontState = FONT_STATE_LOADING;
        }
        break;
    case FONT_STATE_SET_UP:
        if (CWorkRoot::getException() == nullptr) {
            for (reslist<IDeviceFontInfo*>::iterator it = spDeviceFont->mInfoList.begin(); it != spDeviceFont->mInfoList.end(); ++it) {
                if ((*it)->getFlags() == 0) {
                    (*it)->initState();
                    break;
                }
            }
            mFontState = FONT_STATE_DONE;
        }
        break;
    }
}

// Draws the text of the exception that this device shows: it fades in, centred on a dark quad,
// with a black outline.

void CDeviceFont::wkRender() {
    // Drops the exception once the counter turns positive.
    if (CDesktop::getInstance() != nullptr) {
        if (CWorkRoot::getException() == (CException*)this) {
            if ((s32)++sDeviceFontInitCount > 0) {
                CWorkRoot::setException(nullptr);
            }
        }
    }

    if (spDeviceFontSharedText == nullptr) {
        return;
    }

    CDeviceVI::setBlack(false);

    // Frame counter cycling at 2000 frames.
    sDeviceFontFrameCount++;
    if ((s32)sDeviceFontFrameCount >= 2000) {
        sDeviceFontFrameCount = 0;
    }

    // Fade-in alpha ramp over the first 1000 counted frames.
    f32 fade = 1.0f;
    fade = 0.6f * (static_cast<s32>(sDeviceFontFrameCount - 1000) / 1000.0f) + 0.4f;
    if (fade < 0.0f) {
        fade = 1.0f - fade;
    }
    if (fade < 0.3f) {
        fade = 0.3f;
    } else if (fade > 1.0f) {
        fade = 1.0f;
    }

    // Convert the shared UTF-8 source into the UTF-16 render buffer.
    u32 destLen = 0x200;
    memset(sDeviceFontUtf16Buf, 0, sizeof(sDeviceFontUtf16Buf));
    if (ENCConvertStringUtf8ToUtf16((u16*)sDeviceFontUtf16Buf, &destLen,
                                    (const u8*)spDeviceFontSharedText,
                                    (u32*)nullptr) != ENC_OK) {
        return;
    }

    nw4r::ut::WideTextWriter writer;
    writer.SetupGX();
    writer.SetDrawFlag(0x110);
    writer.SetScale(1.0f, 1.2658228f);
    writer.SetCharSpace(2.0f);
    writer.SetCharSpace(1.0f);
    writer.SetScale(0.8f, 1.0126582f);

    if (getFontInfo(0)->getFont() == nullptr) {
        return;
    }
    writer.SetFont(*getFontInfo(0)->getFont());

    f32 scaledW = 0.5f * CDeviceVI::getRenderModeObj()->fbWidth;
    f32 scaledH = 0.5f * CDeviceVI::getRenderModeObj()->efbHeight;

    writer.SetupGX();

    // One shared matrix buffer: identity position matrix, then overwritten
    // with the orthographic projection.
    Mtx44 mtx;
    PSMTXIdentity(mtx);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);

    f32 width = CDeviceVI::getRenderModeObj()->fbWidth;
    C_MTXOrtho(mtx, 0.0f, CDeviceVI::getRenderModeObj()->efbHeight, 0.0f, width, 0.0f, -16777216.0f);
    GXSetProjection(mtx, GX_ORTHOGRAPHIC);

    // Shadow pass: four black copies around the final position.
    writer.SetTextColor(nw4r::ut::Color(0, 0, 0, 255));


    writer.SetCursor(scaledW - 1.0f, scaledH - 1.0f,
                     -1.0f);
    writer.Print(sDeviceFontUtf16Buf);

    writer.SetCursor(scaledW + 1.0f, scaledH - 1.0f,
                     -1.0f);
    writer.Print(sDeviceFontUtf16Buf);

    writer.SetCursor(scaledW - 1.0f, scaledH + 1.0f,
                     -1.0f);
    writer.Print(sDeviceFontUtf16Buf);

    writer.SetCursor(scaledW + 1.0f, scaledH + 1.0f,
                     -1.0f);
    writer.Print(sDeviceFontUtf16Buf);

    // Centre pass: gray level and alpha both follow the fade.
    u8 r;
    u8 g;
    u8 b;
    b = 255.0f * fade;
    g = 255.0f * fade;
    r = 255.0f * fade;
    writer.SetTextColor(nw4r::ut::Color(r, g, b, 255));

    writer.SetCursor(scaledW, scaledH, 0.0f);
    writer.Print(sDeviceFontUtf16Buf);
}

// Adds the font in the console's ROM.
static inline void addRomFontInfo() {
    if (spDeviceFont == nullptr) return;
    IDeviceFontInfo* info = CDeviceFontInfoRom::create();
    spDeviceFont->mInfoList.push_back(info);
}

bool CDeviceFont::wkStandbyLogin() {
    if (CDevice::isColdStartReady()) {
        CDeviceFontLayer::allocFontHeap();

        addRomFontInfo();

        mFontLayer = new (mtl::MemManager::getHandleMEM1()) CFontLayer;
        CWorkRoot::setException((CException*)this);
        return CWorkThread::wkStandbyLogin();
    }
    return false;
}

bool CDeviceFont::wkStandbyLogout() {
    // Delete the exception font layer (0x1E8) if one was created.
    if (mFontLayer != nullptr) {
        delete mFontLayer;
        mFontLayer = nullptr;
    }

    // Log out only once the children, the work system and the libraries are gone.
    if (mChildren.empty() && CWorkSystem::getInstance() == nullptr && CLib::getInstance() == nullptr) {
        CDeviceFontLayer::freeFontHeap();

        for (reslist<IDeviceFontInfo*>::iterator it = mInfoList.begin(); it != mInfoList.end(); ++it) {
            if (*it != nullptr) {
                delete *it;
                *it = nullptr;
            }
        }
        mInfoList.clear();
        return CWorkThread::wkStandbyLogout();
    }
    return false;
}

// Sets the UTF-8 text wkRender draws (the disc-error message).
void CDeviceFont::setSharedText(const char* text) {
    spDeviceFontSharedText = text;
}
