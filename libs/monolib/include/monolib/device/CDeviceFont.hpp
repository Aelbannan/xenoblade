#pragma once

#include <types.h>

#include "monolib/device/CDeviceBase.hpp"
#include "monolib/util/reslist.hpp"

#include <nw4r/lyt/lyt_layout.h>

class CDeviceFontLayer;
class CFontLayer;
namespace ml { struct CCol4; }
namespace nw4r { namespace ut { class Font; } }

// A font of the font device: CDeviceFontInfoRom (id 0) or CDeviceFontInfoExt. A font to be deleted
// (requestDelete) is found no more, and the device deletes it two updates later.
class __declspec(novtable) IDeviceFontInfo {
public:
    virtual ~IDeviceFontInfo() {}                                       // 0x8
    virtual s32 getFontId() = 0;                                        // 0xC (name-guess)
    virtual u32 getTexWidth() = 0;                                         // 0x10
    virtual u32 getTexHeight() = 0;                                          // 0x14
    virtual u32 getTexFormat() = 0;                                    // 0x18
    virtual u16 getLineHeight() = 0;                                    // 0x1C
    virtual const char* getCharGlyph(const char* str, void** texOut,
                                     u32* xOut, u32* yOut,
                                     u32* widthOut) = 0;                 // 0x20
    virtual nw4r::ut::Font* getFont() = 0;                              // 0x24
    virtual const nw4r::ut::Font* getFontConst() = 0;                   // 0x28
    virtual void stepDelete() = 0;                                      // 0x2C (name-guess)
    virtual void requestDelete() = 0;                                   // 0x30 (name-guess)
    virtual bool isDeleteRequested() = 0;                               // 0x34 (name-guess)
    virtual bool isDeleteReady() = 0;                                   // 0x38 (name-guess)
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
    static void setTextColor(CFontLayer* owner, const ml::CCol4* col);
    static void setFontScale(CFontLayer* owner, f32 scaleX, f32 scaleY);
    static void setFontId(CFontLayer* owner, u32 id);
    static void setShadow(CFontLayer* owner, u32 mode);
    static void replayQueue(CFontLayer* owner, int flush);
    static u32 destroyLayer(CFontLayer* owner);
    static u32 getTextWidth(const char* str, u32 fontId, f32 scale); // name-guess: removed by the linker
    static nw4r::ut::Font* getFont(CFontLayer* owner, u32 index);

    static IDeviceFontInfo* getFontInfo(u32 fontId);
    static IDeviceFontInfo* findFontInfo(u32 id); // name-guess
    static void setSharedText(const char* text);
    static u32 createFontInfo(u32 id, void* pData);

    // name-guess: the font layer that belongs to `owner`, or null.
    CDeviceFontLayer* findLayer(CFontLayer* owner);

    // name-guess: waiting for the file device, loading the menu font, dropping the font of the ROM
    // once no exception needs it
    enum FontState {
        FONT_STATE_WAIT_DEVICE,
        FONT_STATE_LOADING,
        FONT_STATE_DROP_ROM_FONT,
        FONT_STATE_DONE
    };

    //0x0: vtable
    //0x0-1c8: CDeviceBase
    reslist<IDeviceFontInfo*> mInfoList; //0x1C8
    CFontLayer* mFontLayer;              //0x1E8 device-owned (exception) layer
    s32 mFontState; // 0x1EC FontState
};
