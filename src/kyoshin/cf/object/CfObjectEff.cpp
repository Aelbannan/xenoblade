// Auto-scaffolded catalog TU for kyoshin/cf/object/CfObjectEff
// Replace stubs with high-level C/C++ during decomp.
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/code_800F42AC.hpp"
#include "kyoshin/realtimeevt/CREvtEffect.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"

// Global camera-flag query (code_800F42AC.cpp; TU-local import).

// Effect downcast: the object when its +0x64 effect bit is set, else null. Each
// object unit opens with its own (getEffOwner__, getValidObject, ...).
void* CollObjHasFlag64Bit5(void* param_1) {
    if (param_1 != NULL && (((cf::CfObject*)param_1)->mKindFlags & cf::CfObject::KIND_EFFECT)) {
        return param_1;
    }
    return NULL;
}

namespace cf {

CfObjectEff::CfObjectEff() {
    // The CObjectState/CObjectParam/CfObject base ctors are inline
    // (CfObject.hpp); MWCC stores the CfObject vtable, devirtualizes the
    // slot-0x5C call and raises 0x100000 before this body runs.
    // Derived ctor: MWCC stores both CfObjectEff vptrs (primary and the
    // CScheduleChild one at +0x90), then the effect slots are initialised.
    mChildEff = nullptr;
    mField98 = nullptr;
    mField9C = nullptr;
    mFieldA0 = nullptr;
    mFlagsA4 = 1;
    mCountA6 = 0;
    mFieldA8 = nullptr;
    mFieldAC = nullptr;
    mFieldB0 = nullptr;
    mFieldB4 = 0;
    mFieldB8 = nullptr;
    mFieldBC = nullptr;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        mFlagsA4 |= 0x2;
    }
}
} // namespace cf

// cf::CfObject::resetState is inline (CfObject.hpp); its weak copy lands here.

// cf::CfObject::~CfObject is inline (CfObject.hpp); its weak copy lands here.

// cf::CfObject::release is inline (CfObject.hpp); its weak copy lands here.

namespace cf {
int CfObjectEff::initialize(CfObjectImpl* impl) {
    setImpl(impl);
    return 1;
}
u32 CfObjectEff::hasChildEffs_() { return mChildEff != nullptr; }
void CfObjectEff::detachChildEf() {
    if (mChildEff != nullptr) {
        mChildEff->DetachChild(static_cast<CScheduleChild*>(this));
        mChildEff->Retire();
        mChildEff = nullptr;
    }
}
} // namespace cf

namespace cf {
void CfObjectEff::release() {
    if (mFieldB0 != nullptr) {
        mFieldB0->releaseEffect(this);
        mFieldB0 = nullptr;
    }
    if (mImpl != nullptr) {
        mImpl->resetFull();
        if (mImpl != nullptr) {
            delete mImpl;
            mImpl = nullptr;
        }
    }
    if (hasChildEffs_() != 0) {
        if (mField9C != nullptr) {
            reinterpret_cast<cf::CfObjectModel*>(mField9C)->removeEffect(this);
        }
        if (mFieldA0 != nullptr) {
            reinterpret_cast<cf::CfObjectModel*>(mFieldA0)->removeEffect(this);
        }
        detachChildEf();
    }
    mResToken = 0;
    mFlags68 &= 0x40000000;
}
} // namespace cf

void cf::CfObjectModel::removeEffect(void*) {}

namespace cf {
// Real member form of retail detachPrtnrA___Q22cf11CfObjectEffFv: its Fv
// suffix was an uneducated guess (the body consumes an object pointer).
// Detaches `obj` from either the 0x9C or 0xA0 slot when the active sub-object
// is set: tears the sub-object down, clears the slot and sets flag 0x40.
bool cf::CfObjectEff::detachPrtnrA_(cf::CfObjectModel* obj) {
    if (hasChildEffs_() != 0) {
        if (mField9C == obj) {
            detachChildEf();
            mField9C = 0;
            u32 flags = mFlags68;
            mFlags68 = flags | 0x40;
            return true;
        }
        if (mFieldA0 == obj) {
            detachChildEf();
            mFieldA0 = 0;
            u32 flags = mFlags68;
            mFlags68 = flags | 0x40;
            return true;
        }
    }
    return false;
}
// Real member form of retail detachBoundO___Q22cf11CfObjectEffFv: its Fv
// suffix was an uneducated guess (the body consumes an object pointer).
bool cf::CfObjectEff::detachBoundO_(u8* arg) {
    if (hasChildEffs_() != 0 && arg == mField98) {
        detachChildEf();
        u32 flags = mFlags68;
        mField9C = 0;
        mField98 = 0;
        mFlags68 = flags | 0x40;
        return true;
    }
    return false;
}
void CfObjectEff::vfunc6C(const ml::CVec3* vec) {
    // Forwards to the driver impl's slot +0xA8 (tail virtual call).
    if (mImpl != 0) {
        mImpl->noopA8(vec);
    }
}
// Replaces the driver impl: delete the old one, then bind and initialise
// the new one.
void CfObjectEff::setImpl(CfObjectImpl* impl) {
    if (mImpl != 0) {
        delete mImpl;
        mImpl = 0;
    }
    mImpl = impl;
    if (impl != 0) {
        impl->bindDriver(this);
        mImpl->initFields();
    }
}
// Slot 0x158: effect enable flag (0x100000 in mFlags68).
void CfObjectEff::setVisible(int flag) {
    if (flag)
        this->mFlags68 |= 0x100000;
    else
        this->mFlags68 &= ~0x100000;
}
// Real member form of retail setChildFlag___Q22cf11CfObjectEffFv: its Fv
// suffix was an uneducated guess (the body consumes an int flag).
void cf::CfObjectEff::setChildFlag_(int flag) {
    if (mChildEff != nullptr) {
        // Bit 10 (0x400) of the child's u16 at +0x0 doubles as an enabled flag;
        // the != comparison makes MWCC form the neg/or truth-mask and insert
        // its sign bit via rlwimi, matching retail.
        mChildEff->field_0x00.b10 = flag != 0;
    }
    if (flag)
        mFlagsA4 |= 0x1;
    else
        mFlagsA4 &= ~0x1;
}
} // namespace cf

void cf::CfObjectEff::setChildB59__(s8 val) {
    if (mChildEff != nullptr)
        mChildEff->mChannel = val;
}

void cf::CfObjectEff::setChildScl__(float first, float second) {
    if (mChildEff != nullptr)
        return mChildEff->SetStepIntervals(first, second);
}

namespace cf {
void CfObjectEff::setActSpeed(float v) {
    CSchedule* child = mChildEff;
    if (child != nullptr) child->field_0x50 = v;
}
} // namespace cf

void cf::CfObjectEff::setChildF50G_(float v) {
    CSchedule* child = mChildEff;
    if (child != nullptr) child->field_0x50 = v;
}

void cf::CfObjectEff::setChildV40__(const ml::CCol4* src) {
    CSchedule* child = mChildEff;
    if (child == nullptr) return;
    // Retail moves the tint as four interleaved 32-bit words (lwz r0/stw r0
    // per component). Neither a float nor a CCol4 struct copy produces that
    // shape (both batch the loads), so the copy stays word-wise. Open residual.
    const u32* s = reinterpret_cast<const u32*>(src);
    u32* d = reinterpret_cast<u32*>(&child->mColor);
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
    d[3] = s[3];
}

namespace cf {
// Slot 0x9C: position into the child effect and the object.
void CfObjectEff::setPos(const ml::CVec3* vec) {
    CSchedule* child = this->mChildEff;
    if (child != nullptr) {
        child->mPos = *vec;
    }
    this->mPos = *vec;
}


} // namespace cf

// Slot 0xA8: pure forward to slot 0x9C (r4 stays live -> bctr tail call).
void cf::CfObjectEff::warp(const ml::CVec3* vec) {
    setPos(vec);
}

// Slot 0xB4: ground-snap through the base implementation, then copy the
// position into the child.
void cf::CfObjectEff::setPosOnGround(const ml::CVec3* src, float scale) {
    this->CfObject::setPosOnGround(src, scale);
    CSchedule* child = this->mChildEff;
    this->mFlags68 |= 0x100;
    // Early-return shape: the retail branch targets the shared epilogue.
    if (child == nullptr)
        return;
    child->mPos = *src;
}

// Slot 0xB8: pure forward to slot 0xB4 (r4/f1 stays live -> bctr tail call).
void cf::CfObjectEff::warpToGround(const ml::CVec3* pos, float scale) {
    setPosOnGround(pos, scale);
}

namespace cf {
// Slot 0xA0: snap to (x, 0.5, z).
void CfObjectEff::setPosXZ(float a, float b) {
    float arr[3];
    arr[0] = a;
    arr[1] = 0.5f;
    arr[2] = b;
    this->setPosOnGround(reinterpret_cast<ml::CVec3*>(arr),
                                    1000.0f);
}

// Slot 0xBC: rotation into the child effect and the object.
void CfObjectEff::setRot(const ml::CVec3* vec) {
    CSchedule* child = this->mChildEff;
    if (child != nullptr) {
        child->mRot = *vec;
    }
    this->mRot = *vec;
}
ml::CVec3* CfObjectEff::getRot() {
    if (mChildEff != nullptr)
        return &mChildEff->mRot;
    return &mRot;
}
// Slot 0xC4: rotation Y (child vector rebuilt with the new Y).
void CfObjectEff::setRotY(float a) {
    CSchedule* child = this->mChildEff;
    if (child != nullptr) {
        ml::CVec3 rot(child->mRot.x, a, child->mRot.z);
        child->mRot = rot;
    }
    this->mRot.y = a;
}
} // namespace cf

float cf::CfObjectEff::getRotY() {
    if (mChildEff != nullptr) {
        return mChildEff->mRot.y;
    }
    return mRot.y;
}

namespace cf {
// Slot 0xD0: degrees -> slot 0xC4.
void CfObjectEff::setRotYDeg(float value) {
    // Scale the value by the global factor, then dispatch through vtable
    // slot 0xC4 (setRotY - float scale, matches the
    // retail occupant ACDFC(float) at that slot).
    this->setRotY(value * ml::deg2rad);
}
float CfObjectEff::getRotYDeg() {
    float result = getRotY();
    return result * ml::rad2deg;
}
} // namespace cf

void cf::CfObjectEff::setObjScale(float value) {
    if (!(this->mFlagsA4 & 0x4)) {
        CSchedule* child = this->mChildEff;
        if (child != nullptr) {
            // Word-copy the float bits into the child's three 0x34 slots; the
            // local's address spills it to the stack (stfs/lwz/stw) like retail.
            ml::CVec3 v;
            v.x = value;
            v.y = value;
            v.z = value;
            child->mScale = v;
        }
        this->mObjScale = value;
    }
}

void cf::CfObjectEff::setChild34Sc_(const ml::CVec3* scale) {
    if (mFlagsA4 & 0x4) return;
    CSchedule* child = mChildEff;
    if (child != nullptr) {
        child->mScale = *scale;
    }
    static_cast<cf::CfObject*>(this)->mObjScale = scale->x;
}

float cf::CfObjectEff::getObjScale() {
    if (mChildEff != nullptr) {
        return mChildEff->mScale.y;
    }
    return static_cast<cf::CfObject*>(this)->mObjScale;
}

namespace cf {
// Real virtual setEffLockFg_(u32) for retail setEffLockFg___Q22cf11CfObjectEffFv;
// its Fv suffix was an uneducated guess (the raw u32 bit is consumed directly).
void cf::CfObjectEff::setEffLockFg_(u32 flag) {
    if (flag)
        mFlagsA4 |= 0x4;
    else
        mFlagsA4 &= ~0x4;
}
} // namespace cf

// r4 = object, r5 = partner. Stores both on the owner, then when a child
// effect exists and only the object is set, resolves the partner via
// CfObjectModel::getEffectAct before writing it to the child.
void cf::CfObjectEff::bindPartnerO_(CfObjectModel* object, IEffectAct* partner) {
    mFieldAC = partner;
    mField9C = object;
    if (mChildEff != nullptr) {
        if (object != nullptr && partner == nullptr) {
            partner = object->getEffectAct();
        }
        mChildEff->field_0x14 = partner;
    }
}
void cf::CfObjectEff::setTargetObj_(CfObjectModel* target) {
    if (mChildEff != nullptr) {
        if (target != nullptr)
            mChildEff->field_0x18 = target->getEffectAct();
        else
            mChildEff->field_0x18 = nullptr;
    }
    mFieldA0 = target;
}

void cf::CfObjectEff::setChild5CFl_(int flag) {
    if (mChildEff == nullptr) return;
    mChildEff->field_0x5c = (flag != 0);
}

namespace cf {
void (CfObjectEff::*CfObjectEff::sUpdateFuncs[2])() = {
    &CfObjectEff::createEffect,
    &CfObjectEff::decCounterA6,
};

void CfObjectEff::createEffect() {
    // Gated by the game-manager flag; the effect type is packed in the top
    // 5 bits of mResToken. The 0x10/0x11 types also require the source's +0xC
    // word to be clear, otherwise the whole update is skipped.
    if (cf::CfGameManager::getEffectFlagState() == 0) return;
    if (this->mFlags68 & 0x40) return;
    u32 type = this->mResToken >> 27;
    ResInfoEntry* source = nullptr;
    if (type == 0xe) {
        source = CfRes_getEffectEntry();
    } else if (type == 0xc) {
        source = CfRes_getMapObjEntry();
    } else if (type == 0xf) {
        source = this->mFieldA8;
    } else if (type >= 0x10 && type <= 0x11) {
        source = this->mFieldA8;
        if (source != 0 &&
            source->field_0x0C != 0) {
            return;
        }
    }
    if (source == 0) {
        this->mFlags68 |= 0x40;
        return;
    }
    bool valid = true;
    if (source->field_0x2C->isInUse(source) == 0) {
        valid = false;
    }
    if (!valid) return;
    u8* bdat = CfRes_findEntryById(source, this->mResToken);
    if (bdat == 0) bdat = CfRes_findKypEntryA(source);
    if (bdat != 0 && &gEffectSystem != nullptr) {
        // Drop dead partner objects before creating the effect.
        if (this->mField9C != 0 && lookupWorkAtAddr(this->mField9C) == 0) {
            this->mField9C = 0;
            this->mFlags68 |= 0x40;
            this->field_0x8E++;
            return;
        }
        if (this->mFieldA0 != 0 && lookupWorkAtAddr(this->mFieldA0) == 0) {
            this->mFieldA0 = 0;
            this->mFlags68 |= 0x40;
            this->field_0x8E++;
            return;
        }
        CScn* scene = this->mFieldBC;
        u32 work = this->mFlagsA4 & 1;
        if (scene == 0) scene = CfRes_getScene();
        if (this->mDataIndex != 0) {
            this->mChildEff =
                gEffectSystem.EffRoot_AddSchedReq(bdat, scene, this->mDataIndex - 1, work, 0);
        }
        this->mField98 = bdat;
        if (this->mChildEff != 0) {
            this->setPos(
                &this->mPos);
            this->setRot(&this->mRot);
            this->setObjScale(this->mObjScale);
            this->bindPartnerO_(this->mField9C, this->mFieldAC);
            this->setTargetObj_(this->mFieldA0);
            const char* name = this->mChildEff->FindName();
            this->CObjectParam_setObjectName(name);
            this->mFieldB4 = 1;
            this->mChildEff->AttachChild(static_cast<CScheduleChild*>(this));
        } else {
            this->mFlags68 |= 0x40;
        }
    }
    this->field_0x8E++;
}

void CfObjectEff::decCounterA6() {
    if (mCountA6 == 0) return;
    mCountA6--;
    if (mCountA6 != 0) return;
    mFlags68 |= 0x40;
}


void CfObjectEff::update() {
    // Dispatch through the ptmf table (0x18 bytes before the CfObjectEff
    // vtable) while the u16 counter at 0x8E stays below 2.
    if (field_0x8E < 2) {
        (this->*sUpdateFuncs[field_0x8E])();
    }
    if (mImpl != nullptr) {
        mImpl->updateState();
    }
    if (mChildEff != nullptr) {
        // Sync the child's flag bit 14 (0x4000) with the slot-0x160 status
        // (isVisible, no args: retail leaves r4 live across both
        // calls). `active` is materialized before the opaque virtual call, so
        // MWCC keeps the neg/or/srwi booleanize idiom and compares with xor.
        // Bitfield read converted to bool: MWCC emits the extrwi +
        // neg/or/srwi booleanize for this shape.
        bool flagSet = mChildEff->field_0x00.b14;
        int status = this->isVisible();
        if (flagSet ^ status) {
            status = this->isVisible();
            mChildEff->field_0x00.b14 = status;
        }
    }
    if (mFieldA0 != nullptr && lookupWorkAtAddr(mFieldA0) == 0) {
        mFieldA0 = nullptr;
        if (mChildEff != nullptr) {
            mChildEff->field_0x18 = nullptr;
        }
    }
}
int CfObjectEff::isVisible() {
    return ((mFlags68 >> 20) & 1);
}
} // namespace cf


// Iterates the effect chain, downcasting each node's CfObject to CfObjectEff
// and calling detachPrtnrA_ (slot 0x198) with it; the call's side effects
// are the point (both branches advance to the same node).
void cf::CfObjectEff::notifyDetach_(CfObjectModel* target) {
    // Static member called through the instance: getInstance() is still evaluated.
    reslist<cf::CfObject*>* list = cf::CfGameManager::getInstance()->clearGimmickFlags();
    _reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext;
    while (node != list->mStartNodePtr) {
        _reslist_node<cf::CfObject*>* next = node->mNext;
        cf::CfObjectEff* obj = dynamic_cast<cf::CfObjectEff*>(node->mItem);
        if (obj->detachPrtnrA_(target) != 0) {
            node = next;
        } else {
            node = node->mNext;
        }
    }
}

void cf::CfObjectEff::detachTrgPrt_(IEffectAct* arg) {
    if (arg == 0) return;
    // Static member called through the instance: getInstance() is still evaluated.
    reslist<cf::CfObject*>* list = cf::CfGameManager::getInstance()->clearGimmickFlags();
    _reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext;
    while (node != list->mStartNodePtr) {
        cf::CfObjectEff* obj = static_cast<cf::CfObjectEff*>(node->mItem);
        if (obj->mChildEff != nullptr) {
            if (obj->mChildEff->field_0x14 == arg) {
                obj->mChildEff->field_0x14 = nullptr;
                obj->mFieldB8 = arg;
            }
        } else {
            if (obj->mFieldAC == arg) {
                obj->mFieldAC = nullptr;
                obj->mFieldB8 = arg;
            }
        }
        node = node->mNext;
    }
}
// Reattaches a detached target: walks the effect chain and restores `arg1`
// into either the child's partner slot or the owner's 0xAC slot wherever
// `arg0` was parked in the 0xB8 detached-target slot, then clears 0xB8.
void cf::CfObjectEff::reattachTrg__(IEffectAct* arg0, IEffectAct* arg1) {
    if (arg0 == 0) return;
    // Static member called through the instance: getInstance() is still evaluated.
    reslist<cf::CfObject*>* list = cf::CfGameManager::getInstance()->clearGimmickFlags();
    _reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext;
    while (node != list->mStartNodePtr) {
        cf::CfObjectEff* obj = static_cast<cf::CfObjectEff*>(node->mItem);
        if (obj->mChildEff != nullptr) {
            if (obj->mFieldB8 == arg0) {
                obj->mChildEff->field_0x14 = arg1;
                obj->mFieldB8 = nullptr;
            }
        } else {
            if (obj->mFieldB8 == arg0) {
                obj->mFieldAC = arg1;
                obj->mFieldB8 = nullptr;
            }
        }
        node = node->mNext;
    }
}

namespace cf {
// Eff's appended virtual at vtable +0x18C (retail 0x800ADF58).
// Release path: detaches the child effect, clears the 0xB0 object, pokes the
// 0x9C/0xA0 objects' slot-0x1BC (gated by the arg's 0x14 validity word and
// the live-object check), then drops the child and sets flag 0x40.
void cf::CfObjectEff::OnScheduleDelete(CSchedule* arg) {
    this->mChildEff->DetachChild(static_cast<CScheduleChild*>(this));
    if (this->mFieldB0 != nullptr) {
        this->mFieldB0->releaseEffect(this);
        this->mFieldB0 = nullptr;
    }
    if (this->mField9C != nullptr &&
        arg->field_0x14 != 0 &&
        lookupWorkAtAddr(this->mField9C) != 0) {
        this->mField9C->removeEffect(this);
    }
    if (this->mFieldA0 != nullptr && lookupWorkAtAddr(this->mFieldA0) != 0) {
        this->mFieldA0->removeEffect(this);
    }
    this->mChildEff = nullptr;
    u32 flags = this->mFlags68;
    this->mFlags68 = flags | 0x40;
}
CfObjectEff::~CfObjectEff() {
    // MWCC stores both vptrs, dispatches the slot-0x68 cleanup and inlines
    // ~CScheduleChild / ~CfObject plus the delete flag guard.
    this->release();
}
// Real member form of retail testFlagA4_____Q22cf11CfObjectEffFv: its Fv
// suffix was an uneducated guess (the body consumes a u16 mask).
bool cf::CfObjectEff::testFlagA4___(u16 flags) {
    return (mFlagsA4 & flags) != 0;
}


} // namespace cf




void cf::CfObjectEff::snapRotYDeg(float deg) { setRotYDeg(deg); }

void cf::CfObjectEff::snapRotY(float value) { setRotY(value); }



// absorb: split1 retail data sections
// generated from retail object bytes (reloc-zeroed)

