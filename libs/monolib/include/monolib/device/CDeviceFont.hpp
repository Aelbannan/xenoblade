#pragma once

#include <types.h>

#include "monolib/device/CDeviceBase.hpp"
#include "monolib/util/reslist.hpp"

#include <nw4r/lyt/lyt_layout.h>

class CDeviceFontLayer;
class CFontLayer;
namespace ml { struct CCol4; }

// IDeviceFontInfo - font-info provider interface (impls CDeviceFontInfoRom /
// CDeviceFontInfoExt live in the CDeviceFont unit). Retail vtable: RTTI @0x0,
// 0 @0x4, dtor @0x8, then user virtuals in declaration order. Slot +0x24
// (getFont) yields the font handle bound into layout panes by
// ApplyFontToTxtPanes. novtable: tables live in the data blob; the interface is
// used only through pointers, so no TU emits a vtable for it.
namespace nw4r { namespace ut { class Font; } }

class __declspec(novtable) IDeviceFontInfo {
public:
    virtual ~IDeviceFontInfo() {}                                       // 0x8
    virtual s32 getFlags() = 0;                                         // 0xC
    virtual u32 getState() = 0;                                         // 0x10
    virtual u32 getMode() = 0;                                          // 0x14
    virtual u32 getBufferSize() = 0;                                    // 0x18
    virtual u16 getLineHeight() = 0;                                    // 0x1C
    virtual const char* getCharGlyph(const char* str, void** texOut,
                                     u32* xOut, u32* yOut,
                                     u32* widthOut) = 0;                 // 0x20
    virtual nw4r::ut::Font* getFont() = 0;                              // 0x24
    virtual const nw4r::ut::Font* getFontConst() = 0;                   // 0x28
    virtual void advanceState() = 0;                                    // 0x2C
    virtual void initState() = 0;                                       // 0x30
    virtual u32 isStateNonZero() = 0;                                   // 0x34
    virtual u32 isStateReady() = 0;                                     // 0x38
};

namespace nw4r { namespace lyt { class Layout; } }

//size: 0x1f0
class CDeviceFont : public CDeviceBase {
public:
    CDeviceFont(const char* pName, CWorkThread* pParent);
    virtual ~CDeviceFont();
    static CDeviceFont* getInstance();

    DECL_WORKTHREAD_CREATE(CDeviceFont);

    virtual void wkUpdate();
    virtual void wkRender();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    static CFontLayer* getFontLayer();

    // Per-owner font layers: each CFontLayer owns one CDeviceFontLayer child
    // thread, looked up by owner (null selects the device's own layer).
    static u32 createLayer(CFontLayer* owner);
    static void queueText(CFontLayer* owner, int x, int y, const char* str);
    static u32 getScaledTextHeight(CFontLayer* owner);
    static void setBackgroundColor(CFontLayer* owner, const ml::CCol4* col);
    static void setFontScale(CFontLayer* owner, f32 scaleX, f32 scaleY);
    static void setFontId(CFontLayer* owner, u32 id);
    static void queueLineMode(CFontLayer* owner, u32 mode);
    static void replayQueue(CFontLayer* owner, int flush);
    static u32 destroyLayer(CFontLayer* owner);
    static nw4r::ut::Font* getFontSlotData(CFontLayer* owner, u32 index);

    static IDeviceFontInfo* getFontInfo(u32 fontId);
    static IDeviceFontInfo* findFontByDevice(u32 id);
    static void setSharedText(const char* text);
    static u32 createFontInfo(u32 id, void* pData);

    // name-guess: the font layer that belongs to `owner`, or null.
    CDeviceFontLayer* findLayer(CFontLayer* owner);

    //0x0: vtable
    //0x0-1c8: CDeviceBase
    reslist<IDeviceFontInfo*> mInfoList; //0x1C8
    CFontLayer* mFontLayer;              //0x1E8 device-owned (exception) layer
    s32 field_0x1EC;                     //0x1EC
};
