// Translation unit: kyoshin/CTimeLightGrp
// CTimeLightGrp: a reslist of virtual light objects plus the time-of-day
// colour that is scaled into every unlocked light. This is the first TU (in
// link order) to instantiate reslist<CVirtualLightObj *>, so its weak
// vtables, RTTI and destructors are the copies retail keeps.

#include "monolib/scn/CScn.hpp"
// Ahead of CTimeLightGrp.hpp: MWCC writes RTTI newest class first, and retail
// has CTimeLightObj before reslist<CVirtualLightObj *>, so the list type was
// already complete when CTimeLightObj was defined.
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
extern "C" void TimeLightPushBack(CTimeLightGrp* grp, CVirtualLightObj* light) {
    grp->mList.push_back(light);
}

extern "C" void TimeLightApplyScaledColor(CTimeLightGrp* grp) {
    // Colour scale (rgb * mScale, alpha kept; same shape as Env_ScaleCol4,
    // inlined here). Declaration order matters: sw must be declared before
    // sy so MWCC assigns sw the register freed by the g multiply.
    float scale = grp->mScale;
    float sz = grp->mColor.b * scale;
    float sw = grp->mColor.a;
    float sy = grp->mColor.g * scale;
    float sx = grp->mColor.r * scale;
    ml::CCol4 col;
    col.b = sz;
    col.r = sx;
    col.g = sy;
    col.a = sw;

    // Write the tint into every unlocked light of the list. obj is declared
    // before the loop so MWCC assigns cur r9 and obj r8 like retail.
    CVirtualLightObj* obj;
    _reslist_node<CVirtualLightObj*>* cur = grp->mList.mStartNodePtr->mNext;
    while (cur != grp->mList.mStartNodePtr) {
        obj = cur->mItem;
        if (obj->mByte19 == 0) {
            obj->mTint = col;
        }
        cur = cur->mNext;
    }
}
