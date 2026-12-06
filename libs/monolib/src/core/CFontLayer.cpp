// Translation unit: monolib/src/core/CFontLayer
// Contains CFontLayer constructor, destructor, and thin forwarding functions
// that delegate to CDeviceFont.
//
// NOTE: CFontLayer and CDeviceFont share the same object address by layout, so
// every forward below passes the `this`/`self` pointer through unchanged.
// The CDeviceFont member functions referenced here are not declared by the
// locked include header, so they are imported as extern "C" declarations using
// their exact retail mangled names (extern "C" preserves the literal symbol
// while still allowing MWCC to set up the argument registers).

#include <types.h>
#include <stdio.h>
#include <stdarg.h>
#include "monolib/core/CFontLayer.hpp"
#include "monolib/device/CDeviceFont.hpp"

extern "C" {

void notifyLayerDestroy__11CDeviceFontFv(CDeviceFont* self);
void dispatchLayerBB4__11CDeviceFontFv(
    CDeviceFont* self, const char* a, const char* b, const char* str);
void getLayerStatus__11CDeviceFontFv(CDeviceFont* self);
void dispatchLayer3FF0__11CDeviceFontFv(CDeviceFont* self);
void dispatchLayer41F8__11CDeviceFontFv(CDeviceFont* self);
void dispatchLayer438C__11CDeviceFontFv(CDeviceFont* self);
void dispatchLayer4508__11CDeviceFontFv(CDeviceFont* self);
void getLayerData__11CDeviceFontFv(CDeviceFont* self);
void dispatchLayer4B70__11CDeviceFontFv(CDeviceFont* self);
}

CFontLayer::CFontLayer() {
    ((CDeviceFont*)this)->func_804525F0();
}

CFontLayer::~CFontLayer() {
    notifyLayerDestroy__11CDeviceFontFv((CDeviceFont*)this);
}

// Thin variadic forwarding: build a formatted string on the stack and push it
// to the device font layer along with the first two arguments.
extern "C" void printFormatted__10CFontLayerFv(
    CFontLayer* self, const char* a, const char* b, const char* fmt, ...) {
    char buffer[0x200];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    dispatchLayerBB4__11CDeviceFontFv((CDeviceFont*)self, a, b, buffer);
}

void CFontLayer::resetCursor() {
    getLayerStatus__11CDeviceFontFv((CDeviceFont*)this);
}

void CFontLayer::clearBuffer() {
    dispatchLayer3FF0__11CDeviceFontFv((CDeviceFont*)this);
}

void CFontLayer::updateLayout() {
    dispatchLayer41F8__11CDeviceFontFv((CDeviceFont*)this);
}

void CFontLayer::drawText() {
    dispatchLayer438C__11CDeviceFontFv((CDeviceFont*)this);
}

void CFontLayer::flushBuffer() {
    dispatchLayer4508__11CDeviceFontFv((CDeviceFont*)this);
}

void CFontLayer::fontFlush(int channel) {
    reinterpret_cast<CDeviceFont*>(this)->dispatchLayer4B70();
}

void CFontLayer::setupDraw() {
    getLayerData__11CDeviceFontFv((CDeviceFont*)this);
}
