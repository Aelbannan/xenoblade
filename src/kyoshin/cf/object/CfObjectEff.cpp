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
    mSchedule = nullptr;
    mResData = nullptr;
    mCaster = nullptr;
    mTargetObject = nullptr;
    mEffectFlags = 1;
    mCountDown = 0;
    mResEntry = nullptr;
    mCasterAct = nullptr;
    mListener = nullptr;
    mIsCreated = 0;
    mParkedAct = nullptr;
    mSceneOverride = nullptr;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        mEffectFlags |= 0x2;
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
u32 CfObjectEff::hasSchedule() { return mSchedule != nullptr; }
void CfObjectEff::detachSchedule() {
    if (mSchedule != nullptr) {
        mSchedule->DetachChild(static_cast<CScheduleChild*>(this));
        mSchedule->Retire();
        mSchedule = nullptr;
    }
}
} // namespace cf

namespace cf {
void CfObjectEff::release() {
    if (mListener != nullptr) {
        mListener->releaseEffect(this);
        mListener = nullptr;
    }
    if (mImpl != nullptr) {
        mImpl->resetFull();
        if (mImpl != nullptr) {
            delete mImpl;
            mImpl = nullptr;
        }
    }
    if (hasSchedule() != 0) {
        if (mCaster != nullptr) {
            reinterpret_cast<cf::CfObjectModel*>(mCaster)->removeEffect(this);
        }
        if (mTargetObject != nullptr) {
            reinterpret_cast<cf::CfObjectModel*>(mTargetObject)->removeEffect(this);
        }
        detachSchedule();
    }
    mResToken = 0;
    mObjectFlags &= OBJ_IN_SCRIPT;
}
} // namespace cf

void cf::CfObjectModel::removeEffect(void*) {}

namespace cf {
// Detaches `obj` from either the 0x9C or 0xA0 slot when the active sub-object
// is set: tears the sub-object down, clears the slot and sets flag 0x40.
bool cf::CfObjectEff::detachObject(cf::CfObjectModel* obj) {
    if (hasSchedule() != 0) {
        if (mCaster == obj) {
            detachSchedule();
            mCaster = 0;
            u32 flags = mObjectFlags;
            mObjectFlags = flags | OBJ_REMOVE;
            return true;
        }
        if (mTargetObject == obj) {
            detachSchedule();
            mTargetObject = 0;
            u32 flags = mObjectFlags;
            mObjectFlags = flags | OBJ_REMOVE;
            return true;
        }
    }
    return false;
}
bool cf::CfObjectEff::detachResource(u8* arg) {
    if (hasSchedule() != 0 && arg == mResData) {
        detachSchedule();
        u32 flags = mObjectFlags;
        mCaster = 0;
        mResData = 0;
        mObjectFlags = flags | OBJ_REMOVE;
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
// Slot 0x158: effect enable flag (0x100000 in mObjectFlags).
void CfObjectEff::setVisible(int flag) {
    if (flag)
        this->mObjectFlags |= OBJ_VISIBLE;
    else
        this->mObjectFlags &= ~OBJ_VISIBLE;
}
void cf::CfObjectEff::setDestroyFlag(int flag) {
    if (mSchedule != nullptr) {
        // Bit 10 (0x400) of the child's u16 at +0x0 doubles as an enabled flag;
        // the != comparison makes MWCC form the neg/or truth-mask and insert
        // its sign bit via rlwimi, matching retail.
        mSchedule->field_0x00.b10 = flag != 0;
    }
    if (flag)
        mEffectFlags |= 0x1;
    else
        mEffectFlags &= ~0x1;
}
} // namespace cf

void cf::CfObjectEff::setSignal(s8 val) {
    if (mSchedule != nullptr)
        mSchedule->mChannel = val;
}

void cf::CfObjectEff::setStepIntervals(float first, float second) {
    if (mSchedule != nullptr)
        return mSchedule->SetStepIntervals(first, second);
}

namespace cf {
void CfObjectEff::setActSpeed(float v) {
    CSchedule* child = mSchedule;
    if (child != nullptr) child->field_0x50 = v;
}
} // namespace cf

void cf::CfObjectEff::setPlaySpeed(float v) {
    CSchedule* child = mSchedule;
    if (child != nullptr) child->field_0x50 = v;
}

void cf::CfObjectEff::setColor(const ml::CCol4* src) {
    CSchedule* child = mSchedule;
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
    CSchedule* child = this->mSchedule;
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
    CSchedule* child = this->mSchedule;
    this->mObjectFlags |= OBJ_PUT_ON_GROUND;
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
    CSchedule* child = this->mSchedule;
    if (child != nullptr) {
        child->mRot = *vec;
    }
    this->mRot = *vec;
}
ml::CVec3* CfObjectEff::getRot() {
    if (mSchedule != nullptr)
        return &mSchedule->mRot;
    return &mRot;
}
// Slot 0xC4: rotation Y (child vector rebuilt with the new Y).
void CfObjectEff::setRotY(float a) {
    CSchedule* child = this->mSchedule;
    if (child != nullptr) {
        ml::CVec3 rot(child->mRot.x, a, child->mRot.z);
        child->mRot = rot;
    }
    this->mRot.y = a;
}
} // namespace cf

float cf::CfObjectEff::getRotY() {
    if (mSchedule != nullptr) {
        return mSchedule->mRot.y;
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
    if (!(this->mEffectFlags & 0x4)) {
        CSchedule* child = this->mSchedule;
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

void cf::CfObjectEff::setScale(const ml::CVec3* scale) {
    if (mEffectFlags & 0x4) return;
    CSchedule* child = mSchedule;
    if (child != nullptr) {
        child->mScale = *scale;
    }
    static_cast<cf::CfObject*>(this)->mObjScale = scale->x;
}

float cf::CfObjectEff::getObjScale() {
    if (mSchedule != nullptr) {
        return mSchedule->mScale.y;
    }
    return static_cast<cf::CfObject*>(this)->mObjScale;
}

namespace cf {
void cf::CfObjectEff::setScaleLocked(u32 flag) {
    if (flag)
        mEffectFlags |= 0x4;
    else
        mEffectFlags &= ~0x4;
}
} // namespace cf

// r4 = object, r5 = partner. Stores both on the owner, then when a child
// effect exists and only the object is set, resolves the partner via
// CfObjectModel::getEffectAct before writing it to the child.
void cf::CfObjectEff::setCaster(CfObjectModel* object, IEffectAct* partner) {
    mCasterAct = partner;
    mCaster = object;
    if (mSchedule != nullptr) {
        if (object != nullptr && partner == nullptr) {
            partner = object->getEffectAct();
        }
        mSchedule->field_0x14 = partner;
    }
}
void cf::CfObjectEff::setTargetObject(CfObjectModel* target) {
    if (mSchedule != nullptr) {
        if (target != nullptr)
            mSchedule->field_0x18 = target->getEffectAct();
        else
            mSchedule->field_0x18 = nullptr;
    }
    mTargetObject = target;
}

void cf::CfObjectEff::setMono(int flag) {
    if (mSchedule == nullptr) return;
    mSchedule->field_0x5c = (flag != 0);
}

namespace cf {
void (CfObjectEff::*CfObjectEff::sUpdateFuncs[2])() = {
    &CfObjectEff::createEffect,
    &CfObjectEff::countDown,
};

void CfObjectEff::createEffect() {
    // Gated by the game-manager flag; the effect type is packed in the top
    // 5 bits of mResToken. The 0x10/0x11 types also require the source's +0xC
    // word to be clear, otherwise the whole update is skipped.
    if (cf::CfGameManager::isMapReady() == 0) return;
    if (this->mObjectFlags & OBJ_REMOVE) return;
    u32 type = this->mResToken >> 27;
    ResInfoEntry* source = nullptr;
    if (type == 0xe) {
        source = CfRes_getEffectEntry();
    } else if (type == 0xc) {
        source = CfRes_getMapObjEntry();
    } else if (type == 0xf) {
        source = this->mResEntry;
    } else if (type >= 0x10 && type <= 0x11) {
        source = this->mResEntry;
        if (source != 0 &&
            source->field_0x0C != 0) {
            return;
        }
    }
    if (source == 0) {
        this->mObjectFlags |= OBJ_REMOVE;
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
        if (this->mCaster != 0 && lookupWorkAtAddr(this->mCaster) == 0) {
            this->mCaster = 0;
            this->mObjectFlags |= OBJ_REMOVE;
            this->field_0x8E++;
            return;
        }
        if (this->mTargetObject != 0 && lookupWorkAtAddr(this->mTargetObject) == 0) {
            this->mTargetObject = 0;
            this->mObjectFlags |= OBJ_REMOVE;
            this->field_0x8E++;
            return;
        }
        CScn* scene = this->mSceneOverride;
        u32 work = this->mEffectFlags & 1;
        if (scene == 0) scene = CfRes_getScene();
        if (this->mDataIndex != 0) {
            this->mSchedule =
                gEffectSystem.EffRoot_AddSchedReq(bdat, scene, this->mDataIndex - 1, work, 0);
        }
        this->mResData = bdat;
        if (this->mSchedule != 0) {
            this->setPos(
                &this->mPos);
            this->setRot(&this->mRot);
            this->setObjScale(this->mObjScale);
            this->setCaster(this->mCaster, this->mCasterAct);
            this->setTargetObject(this->mTargetObject);
            const char* name = this->mSchedule->FindName();
            this->CObjectParam_setObjectName(name);
            this->mIsCreated = 1;
            this->mSchedule->AttachChild(static_cast<CScheduleChild*>(this));
        } else {
            this->mObjectFlags |= OBJ_REMOVE;
        }
    }
    this->field_0x8E++;
}

void CfObjectEff::countDown() {
    if (mCountDown == 0) return;
    mCountDown--;
    if (mCountDown != 0) return;
    mObjectFlags |= OBJ_REMOVE;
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
    if (mSchedule != nullptr) {
        // Sync the child's flag bit 14 (0x4000) with the slot-0x160 status
        // (isVisible, no args: retail leaves r4 live across both
        // calls). `active` is materialized before the opaque virtual call, so
        // MWCC keeps the neg/or/srwi booleanize idiom and compares with xor.
        // Bitfield read converted to bool: MWCC emits the extrwi +
        // neg/or/srwi booleanize for this shape.
        bool flagSet = mSchedule->field_0x00.b14;
        int status = this->isVisible();
        if (flagSet ^ status) {
            status = this->isVisible();
            mSchedule->field_0x00.b14 = status;
        }
    }
    if (mTargetObject != nullptr && lookupWorkAtAddr(mTargetObject) == 0) {
        mTargetObject = nullptr;
        if (mSchedule != nullptr) {
            mSchedule->field_0x18 = nullptr;
        }
    }
}
int CfObjectEff::isVisible() {
    return ((mObjectFlags >> 20) & 1);
}
} // namespace cf


// Iterates the effect chain, downcasting each node's CfObject to CfObjectEff
// and calling detachObject (slot 0x198) with it; the call's side effects
// are the point (both branches advance to the same node).
void cf::CfObjectEff::detachFromAll(CfObjectModel* target) {
    // Static member called through the instance: getInstance() is still evaluated.
    reslist<cf::CfObject*>* list = cf::CfGameManager::getInstance()->getEffectList();
    _reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext;
    while (node != list->mStartNodePtr) {
        _reslist_node<cf::CfObject*>* next = node->mNext;
        cf::CfObjectEff* obj = dynamic_cast<cf::CfObjectEff*>(node->mItem);
        if (obj->detachObject(target) != 0) {
            node = next;
        } else {
            node = node->mNext;
        }
    }
}

void cf::CfObjectEff::parkEffectAct(IEffectAct* arg) {
    if (arg == 0) return;
    // Static member called through the instance: getInstance() is still evaluated.
    reslist<cf::CfObject*>* list = cf::CfGameManager::getInstance()->getEffectList();
    _reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext;
    while (node != list->mStartNodePtr) {
        cf::CfObjectEff* obj = static_cast<cf::CfObjectEff*>(node->mItem);
        if (obj->mSchedule != nullptr) {
            if (obj->mSchedule->field_0x14 == arg) {
                obj->mSchedule->field_0x14 = nullptr;
                obj->mParkedAct = arg;
            }
        } else {
            if (obj->mCasterAct == arg) {
                obj->mCasterAct = nullptr;
                obj->mParkedAct = arg;
            }
        }
        node = node->mNext;
    }
}
// Reattaches a detached target: walks the effect chain and restores `arg1`
// into either the child's partner slot or the owner's 0xAC slot wherever
// `arg0` was parked in the 0xB8 detached-target slot, then clears 0xB8.
void cf::CfObjectEff::restoreEffectAct(IEffectAct* arg0, IEffectAct* arg1) {
    if (arg0 == 0) return;
    // Static member called through the instance: getInstance() is still evaluated.
    reslist<cf::CfObject*>* list = cf::CfGameManager::getInstance()->getEffectList();
    _reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext;
    while (node != list->mStartNodePtr) {
        cf::CfObjectEff* obj = static_cast<cf::CfObjectEff*>(node->mItem);
        if (obj->mSchedule != nullptr) {
            if (obj->mParkedAct == arg0) {
                obj->mSchedule->field_0x14 = arg1;
                obj->mParkedAct = nullptr;
            }
        } else {
            if (obj->mParkedAct == arg0) {
                obj->mCasterAct = arg1;
                obj->mParkedAct = nullptr;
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
    this->mSchedule->DetachChild(static_cast<CScheduleChild*>(this));
    if (this->mListener != nullptr) {
        this->mListener->releaseEffect(this);
        this->mListener = nullptr;
    }
    if (this->mCaster != nullptr &&
        arg->field_0x14 != 0 &&
        lookupWorkAtAddr(this->mCaster) != 0) {
        this->mCaster->removeEffect(this);
    }
    if (this->mTargetObject != nullptr && lookupWorkAtAddr(this->mTargetObject) != 0) {
        this->mTargetObject->removeEffect(this);
    }
    this->mSchedule = nullptr;
    u32 flags = this->mObjectFlags;
    this->mObjectFlags = flags | OBJ_REMOVE;
}
CfObjectEff::~CfObjectEff() {
    // MWCC stores both vptrs, dispatches the slot-0x68 cleanup and inlines
    // ~CScheduleChild / ~CfObject plus the delete flag guard.
    this->release();
}
bool cf::CfObjectEff::testEffectFlags(u16 flags) {
    return (mEffectFlags & flags) != 0;
}


} // namespace cf




void cf::CfObjectEff::snapRotYDeg(float deg) { setRotYDeg(deg); }

void cf::CfObjectEff::snapRotY(float value) { setRotY(value); }



// absorb: split1 retail data sections
// generated from retail object bytes (reloc-zeroed)

