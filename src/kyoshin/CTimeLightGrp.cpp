// Auto-scaffolded catalog TU for kyoshin/CTimeLightGrp
// High-level C++ reconstruction from retail ASM.

#include "monolib/scn/CScn.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/util/reslist.hpp"
#include "kyoshin/CTimeLightGrp.hpp"


// ================== __dt__13CTimeLightGrpFv ==================
// Complete-object destructor. Installs the derived vtable, clears the light
// list, then destroys the embedded reslist subobject (restores its base
// vtable, re-clears the now-empty ring, and frees the node array when the
// list owns it). mode > 0 frees self.
// CTimeLightGrp inherits from _reslist_base<CVirtualLightObjPtr>.
// The retail layout has _reslist_base fields starting at +0x08, with
// a CTimeLightGrp-level vtable and parent pointer at +0x00/+0x04.
//
// MWCC places the secondary base at +0x08 and stores lbl_eu_80526430
// as a "data pointer" in the vtable slot during normal operation,
// restoring the true base vtable (lbl_eu_80526448) only during destruction.

// ================== __ct__CTimeLightGrp ==================
extern "C" CTimeLightGrp* __ct__CTimeLightGrp(CTimeLightGrp* self, CScn* parent) {
    CTimeLightGrp* p = self;
    _reslist_base<CVirtualLightObjPtr>* base = &self->mList;
    int i;

    // CTimeLightGrp fields
    p->mVtable = lbl_eu_80526418;
    p->mParent = parent;
    *(void**)base = lbl_eu_80526448;

    // Base init (inlined _reslist_base ctor)
    base->mList = nullptr;
    base->mCapacity = 0;
    base->unk1C = false;
    base->mStartNodePtr = &base->mStartNode;
    base->mStartNodePtr->mNext = &base->mStartNode;
    base->mStartNodePtr->mPrev = base->mStartNode.mNext;

    // Override base vtable with CTimeLightGrp vtable at +0x08
    // Retail stores lbl_eu_80526430 here (data pointer).
    // But the destructor restores lbl_eu_80526448.
    // MWCC: this is a secondary vtable optimization.
    *(void**)base = lbl_eu_80526430;

    // Zero extra float fields
    p->mColor.r = 1.0f;
    p->mColor.g = 1.0f;
    p->mColor.b = 1.0f;
    p->mColor.a = 1.0f;
    p->mScale = 1.0f;

    // Allocate and initialise node array
    base->mList = (_reslist_node<CVirtualLightObjPtr>*)
        ::operator new[](
            0x180, parent->getAllocHandle());

    for (i = 0; i < 32; i++) {
        base->mList[i].mNext = nullptr;
    }
    base->mCapacity = 32;
    return self;
}

// ================== CTimeLightObj::~CTimeLightObj (us-8005a6a4) ==================
CTimeLightObj::~CTimeLightObj() {}

// ================== __dt___reslist_base_CVirtualLightObj ==================
// Complete object destructor for the _reslist_base<CVirtualLightObj> base of
// CTimeLightGrp (+0x08 subobject). Reinstalls the base vtable, unlinks every
// chained node (nulling each node's next as walked), re-links the sentinel to
// itself, frees the pool array when the ownership flag (0x1c) is clear, and
// applies the deleting-dtor tail (operator delete) when mode > 0. Returns this.
extern "C" void* __dt___reslist_base_CVirtualLightObj(void* self, int mode) {
    _reslist_base<CVirtualLightObjPtr>* base = (_reslist_base<CVirtualLightObjPtr>*)self;
    if (base != nullptr) {
        // Reinstall the base vtable (restored during destruction).
        *(void**)base = lbl_eu_80526448;

        // Unlink every chained node; the sentinel pointer is re-read each
        // iteration (the node store may alias it).
        _reslist_node<CVirtualLightObjPtr>* node = base->mStartNodePtr->mNext;
        while (node != base->mStartNodePtr) {
            _reslist_node<CVirtualLightObjPtr>* cur = node;
            node = cur->mNext;
            cur->mNext = nullptr;
        }
        base->mStartNodePtr->mNext = base->mStartNodePtr;
        base->mStartNodePtr->mPrev = base->mStartNodePtr;

        // Free backing array if the ownership flag is clear and pointer is non-null
        if (base->unk1C == false && base->mList != nullptr) {
            operator delete[](base->mList);
            base->mList = nullptr;
        }

        // Deleting-dtor tail: free self if mode > 0
        if (mode > 0) {
            operator delete(base);
        }
    }
    return self;
}

// Complete-object destructor of the standalone reslist<CVirtualLightObj>
// (same teardown as the embedded _reslist_base copy inside CTimeLightGrp,
// with all fields 8 bytes lower since there is no secondary-base offset).
extern "C" void* __dt__reslist_CVirtualLightObj(reslist<CVirtualLightObjPtr>* list, int mode) {
    if (list != nullptr) {
        // Doubly-nested guard: MWCC CSEs the duplicated test into one
        // cmpwi + two beq's with different targets (retail shows the dead
        // second branch).
        if (list != nullptr) {
            // Reinstall the base vtable (restored during destruction).
            *(void**)list = lbl_eu_80526448;
            list->clear();

            // Free the backing array when this list owns it.
            if (list->unk1C == false && list->mList != nullptr) {
                operator delete[](list->mList);
                list->mList = nullptr;
            }
        }

        // Deleting-dtor tail.
        if (mode > 0) operator delete(list);
    }
    return list;
}

CTimeLightGrp::~CTimeLightGrp() {
    mVtable = lbl_eu_80526418;
    mList.clearList();
    // Implicit destruction of mList follows here.
}

// ================== TimeLightPushBack ==================
// reslist<CVirtualLightObjPtr>::push_back, inlined.
extern "C" void TimeLightPushBack(CTimeLightGrp* grp, CVirtualLightObj* light) {
    grp->mList.push_back(reinterpret_cast<CVirtualLightObjPtr>(light));
}

// ================== TimeLightApplyScaledColor ==================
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
    _reslist_node<CVirtualLightObjPtr>* cur = grp->mList.mStartNodePtr->mNext;
    while (cur != grp->mList.mStartNodePtr) {
        obj = reinterpret_cast<CVirtualLightObj*>(cur->mItem);
        if (obj->mByte19 == 0) {
            obj->mTint = col;
        }
        cur = cur->mNext;
    }
}
