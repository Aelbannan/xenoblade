// Translation unit: monolib/src/core/CFontLayer
// CFontLayer constructor, destructor, and thin forwarders to CDeviceFont.
//
// A CFontLayer owns one CDeviceFontLayer child thread of the font device;
// the device looks it up by owner, so every forwarder passes `this` as the
// owner key followed by its own arguments.

#include <types.h>
#include <stdio.h>
#include <stdarg.h>
#include "monolib/core/CFontLayer.hpp"
#include "monolib/device/CDeviceFont.hpp"

CFontLayer::CFontLayer() {
    CDeviceFont::createLayer(this);
}

CFontLayer::~CFontLayer() {
    CDeviceFont::destroyLayer(this);
}

// Format the text into a stack buffer and queue it at (x, y).
void CFontLayer::print(int x, int y, const char* fmt, ...) {
    char buffer[0x200];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    CDeviceFont::queueText(this, x, y, buffer);
}

u32 CFontLayer::getScaledTextHeight() {
    return CDeviceFont::getScaledTextHeight(this);
}

void CFontLayer::setBackgroundColor(const ml::CCol4* col) {
    CDeviceFont::setBackgroundColor(this, col);
}

void CFontLayer::setFontScale(f32 scaleX, f32 scaleY) {
    CDeviceFont::setFontScale(this, scaleX, scaleY);
}

void CFontLayer::setFontId(u32 id) {
    CDeviceFont::setFontId(this, id);
}

void CFontLayer::queueLineMode(u32 mode) {
    CDeviceFont::queueLineMode(this, mode);
}

void CFontLayer::replayQueue(int flush) {
    CDeviceFont::replayQueue(this, flush);
}

nw4r::ut::Font* CFontLayer::getFontSlotData(u32 index) {
    return CDeviceFont::getFontSlotData(this, index);
}
