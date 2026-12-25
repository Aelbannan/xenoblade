// Hooks of the effect system that do nothing in the release build.

#include <harness_catalog.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/effect/EffectRoot.hpp"

static ml::CCol4 sEffInitColor0(1.0f, 0.0f, 0.0f, 0.8f);
static ml::CCol4 sEffInitColor1(1.0f, 1.0f, 1.0f, 0.8f);
static ml::CVec3 sEffInitVec(5.0f, 395.0f, 0.0f);

void EffCtl_EmptyStub84(CScn*) {}
void EffCtl_EmptyStub88(void) {}
void EffCtl_EmptyStub8C(void) {}

// name-guess: written only.
struct EffCtlFlagState {
    u8 flag;       // 0x00
    u32 field_0x4; // 0x04
};

EffCtlFlagState sEffCtlFlagState;

void EffCtl_StoreFlagAndParams(u8 flag, const ml::CVec3* src) {
    sEffCtlFlagState.flag = flag;
    if (src) {
        sEffInitVec = *src;
    }
}
