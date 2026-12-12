// Camera-control pad interfaces: the cf::ICamControl base implementations,
// the Remote / Gc / Classic leaves, and the pad-type dispatcher that hands
// out one lazily constructed instance per controller kind.
//
// One retail TU: the three vtables are emitted together in reverse
// declaration order (Classic, Gc, Remote) right after the dispatcher's
// static table, and the instances are the dispatcher's function-local
// statics (guard byte + 4-byte object holding only the vptr).

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/ICamControl.hpp"
#include "monolib/core/CPadManager.hpp"

// Remote pad "connected / usable" query. C-ABI symbol (defined in CfCam).
extern "C" int cfCam_padAbsent(int controllerId);

// Tail-call alias for CfGameManager::getCurrentPad().
CPad* cf::ICamControl::fetchPad() {
    return cf::CfGameManager::getCurrentPad();
}

u32 cf::ICamControl::isPadBit4(int controllerId) {
    CPad* st = this->fetchPad();
    if (cfCam_padAbsent(controllerId) != 0) {
        u32 flags = st->mHeldButtonFlags;
        if ((flags >> 4) & 1) {
            if ((flags & (1 << 5)) != 0) {
                return 0; // both set -> 0
            }
        }
        return (flags >> 4) & 1; // bit4-clear or bit5-clear -> 0 or 1
    }
    return 0;
}

u32 cf::ICamControl::isPadBit5(int controllerId) {
    CPad* st = this->fetchPad();
    if (cfCam_padAbsent(controllerId) != 0) {
        u32 flags = st->mHeldButtonFlags;
        if ((flags & (1 << 4)) != 0 && (flags & (1 << 5)) != 0) {
            return false;
        }
        return (flags & (1 << 5)) != 0; // bit 26 (MSB)
    }
    return false;
}

u32 cf::ICamControl::isShortPress11() {
    CPad* st = this->fetchPad();
    return ((st->mShortPressButtonFlags & (1 << 11)) & ~st->mLongHoldButtonFlags) != 0;
}

u32 cf::ICamControl::isPressed12(int controllerId) {
    CPad* st = this->fetchPad();
    if (cfCam_padAbsent(controllerId) != 0 && (st->mPressedButtonFlags & (1 << 12)) != 0) {
        return true;
    }
    return false;
}

u32 cf::ICamControlRemote::isHeld2(int arg) {
    CPad* st = this->fetchPad();
    return ((st->mHeldButtonFlags >> 2) & 1) != 0;
}

u32 cf::ICamControlRemote::isHeld3(int arg) {
    CPad* st = this->fetchPad();
    return ((st->mHeldButtonFlags >> 3) & 1) != 0;
}

u32 cf::ICamControlRemote::isHeld0(int arg) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & 1) != 0;
}

u32 cf::ICamControlRemote::isHeld1(int arg) {
    CPad* st = this->fetchPad();
    return ((st->mHeldButtonFlags >> 1) & 1) != 0;
}

u32 cf::ICamControl::isLongHold11(int arg) {
    CPad* st = this->fetchPad();
    return ((st->mLongHoldButtonFlags >> 11) & 1) != 0;
}

namespace cf {

u32 ICamControlGc::isHeld2(int arg) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags >> 19) & 1;
}

u32 ICamControlGc::isHeld3(int arg) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags >> 20) & 1;
}

u32 ICamControlGc::isHeld0(int arg) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags >> 17) & 1;
}

u32 ICamControlGc::isHeld1(int arg) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags >> 18) & 1;
}

} // namespace cf

// vtable +0x08 override: the main controller pad (index 0).
CPad* cf::ICamControlClassic::fetchPad() {
    return cf::CfGameManager::getPad(0);
}

// vtable +0x0C override (retail EB0 body): bit 4 of the pressed flags.
u32 cf::ICamControlClassic::isShortPress11() {
    return (this->fetchPad()->mPressedButtonFlags >> 27) & 1;
}

// vtable +0x10 override (retail EE4 body): nonzero when both held bit 4 and
// pressed bit 7 are set.
u32 cf::ICamControlClassic::isPressed12(int controllerId) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & 0x08000000) && (st->mPressedButtonFlags & 0x01000000);
}

// vtable +0x14 override (retail F34 body): tri-state on held bits.
u32 cf::ICamControlClassic::isPadBit4(int controllerId) {
    u32 v = this->fetchPad()->mHeldButtonFlags;
    u32 b10 = (v >> 21) & 1;
    if (b10 && (v & 0x00400000)) return 0;   // bit 9
    return (v & 0x08000000) && b10;          // bit 4
}

// vtable +0x18 override (retail F94 body): tri-state on held bits.
u32 cf::ICamControlClassic::isPadBit5(int controllerId) {
    CPad* st = this->fetchPad();
    u32 v = st->mHeldButtonFlags;
    if ((v & 0x00200000) && (v & 0x00400000)) return 0;   // bits 10, 9
    return (v & 0x08000000) && (v & 0x00400000);          // bits 4, 9
}

// vtable +0x1C override (retail FF4 body): bit 12 of the held flags.
u32 cf::ICamControlClassic::isHeld2(int arg) {
    return (this->fetchPad()->mHeldButtonFlags >> 19) & 1;
}

// vtable +0x20 override (retail 5028 body): bit 11 of the held flags.
u32 cf::ICamControlClassic::isHeld3(int arg) {
    return (this->fetchPad()->mHeldButtonFlags >> 20) & 1;
}

// vtable +0x24 override (retail 505C body): bit 14 of the held flags.
u32 cf::ICamControlClassic::isHeld0(int arg) {
    return (this->fetchPad()->mHeldButtonFlags >> 17) & 1;
}

// vtable +0x28 override (retail 5090 body): bit 13 of the held flags.
u32 cf::ICamControlClassic::isHeld1(int arg) {
    return (this->fetchPad()->mHeldButtonFlags >> 18) & 1;
}

// vtable +0x2C override (retail 50C4 body): chained OR of bit conditions.
u32 cf::ICamControlClassic::isLongHold11(int arg) {
    CPad* st = this->fetchPad();
    int a = 1;
    int b = 1;
    int c = 1;
    u32 v = st->mHeldButtonFlags;
    if ((v & 0x00080000) == 0 && (v & 0x00100000) == 0) c = 0;  // bits 12, 11
    if (c == 0 && (v & 0x00020000) == 0) b = 0;                 // bit 14
    if (b == 0 && (v & 0x00040000) == 0) a = 0;                 // bit 13
    return a;
}

// ---------------------------------------------------------------------------
// Pad-type dispatcher: one instance per controller kind, constructed on first
// use (function-local statics; the inlined ctor is the vptr store), selected
// by the active pad's type. The camPad* helpers forward the controller id
// (padId, passed as void* by retail callers) through the chosen instance's virtual slots.
// ---------------------------------------------------------------------------
cf::ICamControl* initCamControlInstances() {
    static cf::ICamControlRemote sDefault;
    static cf::ICamControlClassic sClassic;
    static cf::ICamControlGc sGc;
    static cf::ICamControl* sTable[4] = {&sDefault, &sClassic, &sGc, 0};

    // Classic controller -> slot 1, GC pad -> slot 2, otherwise default.
    int index = 0;
    int padType = cf::CfGameManager::getCurrentPad()->mPadType;
    if (padType == PAD_TYPE_CLASSIC) {
        index = 1;
    } else if (padType == PAD_TYPE_GC) {
        index = 2;
    }

    return sTable[index];
}

int camPadPress12(void* padId) { return initCamControlInstances()->isPressed12(reinterpret_cast<int>(padId)); }
int camPadBit4Reg(void* padId) { return initCamControlInstances()->isPadBit4(reinterpret_cast<int>(padId)); }
int camPadBit5Reg(void* padId) { return initCamControlInstances()->isPadBit5(reinterpret_cast<int>(padId)); }
int camPadIsHeld2(void* padId) { return initCamControlInstances()->isHeld2(reinterpret_cast<int>(padId)); }
int camPadIsHeld3(void* padId) { return initCamControlInstances()->isHeld3(reinterpret_cast<int>(padId)); }
int camPadIsHeld0(void* padId) { return initCamControlInstances()->isHeld0(reinterpret_cast<int>(padId)); }
int camPadIsHeld1(void* padId) { return initCamControlInstances()->isHeld1(reinterpret_cast<int>(padId)); }
int camPadLngHld11(void* padId) { return initCamControlInstances()->isLongHold11(reinterpret_cast<int>(padId)); }
