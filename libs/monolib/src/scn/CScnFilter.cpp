// Decompiled for monolib/src/scn/CScnFilter

#include <types.h>
#include <monolib/scn/CScnFilter.hpp>
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnFrame.hpp"

CScnFilter::CScnFilter() {
    mEnabled = 0;
    mDuration = 0;
    mElapsed = 0.0f;
    mEndCallback = 0;
    mFlags.set(3);
}

CScnFilter::~CScnFilter() {
}

// Callback object invoked through vtable slot 0x0C when intensity overflows.
// The slot-2 virtual takes (scene, filter) - retail preserves r4=scene across
// the update and stages r5=filter at entry for this call.
struct CScnFilterCallback {
    virtual void unk_04();
    virtual void onFilterEnd(CScn* scene, CScnFilter* filter);
};

static BOOL isTimeOver(CScnFilter* filter);

void CScnFilter::updateTime(CScn* scene) {
    // Nothing to do without an end, or after it.
    if (mDuration == 0) {
        return;
    }
    if (isTimeOver(this)) {
        return;
    }
    f32 delta = scene->mFrame->mStep;
    mElapsed += delta;
    if (isTimeOver(this)) {
        if (mEndCallback != 0) {
            mEndCallback->onFilterEnd(scene, this);
        }
    }}

static BOOL isTimeOver(CScnFilter* filter) {
    // Explicit if/else, a direct return of the comparison gives other code.
    // retail reads the volatile limit once per call and reuses it for both
    // the zero guard and the int-to-float compare.
    u32 limit = filter->mDuration;
    BOOL over;
    if (limit != 0 && filter->mElapsed > (float)limit) {
        over = TRUE;
    } else {
        over = FALSE;
    }
    return over;
}
