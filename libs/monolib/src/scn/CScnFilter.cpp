
#include <types.h>
#include <monolib/scn/CScnFilter.hpp>
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnFrame.hpp"

CScnFilter::CScnFilter() {
    mPriority = 0;
    mDuration = 0;
    mElapsed = 0.0f;
    mEndCallback = nullptr;
    mFlags.set(FLAG_UPDATE | FLAG_DRAW);
}

CScnFilter::~CScnFilter() {
}

// Told when the time of a filter is over.
struct CScnFilterCallback {
    virtual void unk_04();
    virtual void onFilterEnd(CScn* scene, CScnFilter* filter);
};

static bool isTimeOver(CScnFilter* filter);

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
        if (mEndCallback != nullptr) {
            mEndCallback->onFilterEnd(scene, this);
        }
    }
}

static bool isTimeOver(CScnFilter* filter) {
    u32 limit = filter->mDuration;
    bool over;
    if (limit != 0 && filter->mElapsed > (float)limit) {
        over = true;
    } else {
        over = false;
    }
    return over;
}
