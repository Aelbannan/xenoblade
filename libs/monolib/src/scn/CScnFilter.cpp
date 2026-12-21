// Decompiled for monolib/src/scn/CScnFilter

#include <types.h>
#include <monolib/scn/CScnFilter.hpp>
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnFrame.hpp"

CScnFilter::CScnFilter() {
    mEnabled = 0;
    mUnk0C = 0;
    mIntensity = 0.0f;
    mUnk14 = 0;
    mFlags = (u32)mEnabled | 3;
}

CScnFilter::~CScnFilter() {
}

// Callback object invoked through vtable slot 0x0C when intensity overflows.
// The slot-2 virtual takes (scene, filter) - retail preserves r4=scene across
// the update and stages r5=filter at entry for this call.
struct CScnFilterCallback {
    virtual void unk_04();
    virtual void unk_08(CScn* scene, CScnFilter* filter);
};

static BOOL check_over(CScnFilter* filter);

void CScnFilter::updateIntensity(CScn* scene) {
    // proceed only while the filter is active and not yet saturated
    if (mUnk0C == 0) {
        return;
    }
    if (check_over(this)) {
        return;
    }
    // accumulate this frame's delta into the filter intensity
    f32 delta = scene->mFrame84->mStep;
    mIntensity += delta;
    if (check_over(this)) {
        if (mUnk14 != 0) {
            mUnk14->unk_08(scene, this);
        }
    }}

static BOOL check_over(CScnFilter* filter) {
    // intensity limit check; the direct (float)u32 cast emits MWCC's
    // 0x43300000 2^52 stack-trick (stw/stw/lfd/lfd/fsubs) inline.
    // Explicit if/else assignment => MWCC li-diamond, no accumulator preinit
    // (MWCC_CASES us-80374610 bool-diamond rule).
    // retail reads the volatile limit once per call and reuses it for both
    // the zero guard and the int-to-float compare.
    u32 limit = filter->mUnk0C;
    BOOL over;
    if (limit != 0 && filter->mIntensity > (float)limit) {
        over = TRUE;
    } else {
        over = FALSE;
    }
    return over;
}
