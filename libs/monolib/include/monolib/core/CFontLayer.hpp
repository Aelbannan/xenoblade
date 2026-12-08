#pragma once

#include <types.h>

namespace ml { struct CCol4; }

/// Font layer base class (size 0x4: vtable pointer only).
/// CView inherits from this via multiple inheritance. Each instance owns a
/// CDeviceFontLayer child of the font device; the methods forward to the
/// device with `this` as the owner key.
class CFontLayer {
public:
    CFontLayer();
    virtual ~CFontLayer();

    void print(s16 x, s16 y, const char* fmt, ...);
    u32 getScaledTextHeight();
    void setBackgroundColor(const ml::CCol4* col);
    void setFontScale(f32 scaleX, f32 scaleY);
    void setFontId(u32 id);
    void queueLineMode(u32 mode);
    void replayQueue(int flush);
    void* getFontSlotData(u32 index);
};
