// TU: monolib/src/effect/code_804C8684
//
// These functions exist in the retail binary but are no-ops
// (each compiles to a single blr instruction).

#include <harness_catalog.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/effect/EffectRoot.hpp"

static ml::CCol4 sEffInitColor0(1.0f, 0.0f, 0.0f, 0.8f);
static ml::CCol4 sEffInitColor1(1.0f, 1.0f, 1.0f, 0.8f);
static ml::CVec3 sEffInitVec(5.0f, 395.0f, 0.0f);

extern "C" void EffCtl_EmptyStub84(CScn*) {}
void EffCtl_EmptyStub88(void) {}
void EffCtl_EmptyStub8C(void) {}

// name-guess: retail exposes one 8-byte .sbss object here with only the first
// byte named by a store; the remaining word has no independent retail symbol.
struct EffCtlFlagState {
    u8 flag;      // 0x00
    u32 field_0x4; // 0x04
};

extern EffCtlFlagState sEffCtlFlagState;

extern "C" void EffCtl_StoreFlagAndParams(u8 flag, const ml::CVec3* src) {
    sEffCtlFlagState.flag = flag;
    if (src) {
        sEffInitVec = *src;
    }
}

// name-guess: the shared effect-system work object (0x88 B), driven by
// CTaskGameEff (EffSys_*) and read by the schedule/trail/resource code.
EffectRoot gEffectSystem;
// [.sbss] 0x806659A0-0x806659A8 (8B)
EffCtlFlagState sEffCtlFlagState;  // sbss byte 0 + word 1
