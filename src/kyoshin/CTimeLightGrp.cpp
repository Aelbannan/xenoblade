// A list of lights and the time-of-day colour that they get. The first file in link order that uses
// reslist<CVirtualLightObj*>, so retail keeps the list code from here.

#include "monolib/scn/CScn.hpp"
// In front of CTimeLightGrp.hpp: the order of the type information depends on it.
#include "monolib/scn/CScnVirtualLight.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/util/reslist.hpp"
#include "kyoshin/CTimeLightGrp.hpp"

CTimeLightGrp::CTimeLightGrp(CScn* parent)
    : mParent(parent), mColor(1.0f, 1.0f, 1.0f, 1.0f), mScale(1.0f) {
    mList.reserve(parent->getAllocHandle(), 32);
}

CTimeLightGrp::~CTimeLightGrp() {
    mList.clearList();
}

// reslist<CVirtualLightObj *>::push_back, inlined.
void CTimeLightGrp::pushBack(CVirtualLightObj* light) {
    mList.push_back(light);
}

void CTimeLightGrp::applyScaledColor() {
    ml::CCol4 col = mColor * mScale;

    // Every light that is not locked gets the scaled colour.
    for (reslist<CVirtualLightObj*>::iterator it = mList.begin(); it != mList.end(); it++) {
        if ((*it)->mTintLocked == 0) {
            (*it)->mTint = col;
        }
    }
}
