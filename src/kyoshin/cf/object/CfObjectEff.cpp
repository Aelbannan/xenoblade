#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CVisionSub.hpp"
#include "kyoshin/realtimeevt/CREvtEffect.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"

// The object as an effect, or null.
cf::CfObjectEff* getObjectEff(cf::CfObject* object) { // name-guess
    if (object != nullptr && (object->mKindFlags & cf::CfObject::KIND_EFFECT)) {
        return static_cast<cf::CfObjectEff*>(object);
    }
    return nullptr;
}

namespace cf {

CfObjectEff::CfObjectEff() {
    mSchedule = nullptr;
    mResData = nullptr;
    mCaster = nullptr;
    mTargetObject = nullptr;
    mEffectFlags = EFFECT_AUTO_DELETE;
    mCountDown = 0;
    mResEntry = nullptr;
    mCasterAct = nullptr;
    mListener = nullptr;
    mIsCreated = 0;
    mParkedAct = nullptr;
    mSceneOverride = nullptr;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        mEffectFlags |= EFFECT_FROM_VISION;
    }
}
} // namespace cf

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
            mCaster->removeEffect(this);
        }
        if (mTargetObject != nullptr) {
            mTargetObject->removeEffect(this);
        }
        detachSchedule();
    }
    mResToken = 0;
    mObjectFlags &= OBJ_IN_SCRIPT;
}
} // namespace cf

void cf::CfObjectModel::removeEffect(CfObjectEff*) {}

namespace cf {
// Ends the effect when `obj` is its caster or its target.
bool cf::CfObjectEff::detachObject(cf::CfObjectModel* obj) {
    if (hasSchedule() != 0) {
        if (mCaster == obj) {
            detachSchedule();
            mCaster = nullptr;
            mObjectFlags = mObjectFlags | OBJ_REMOVE;
            return true;
        }
        if (mTargetObject == obj) {
            detachSchedule();
            mTargetObject = nullptr;
            mObjectFlags = mObjectFlags | OBJ_REMOVE;
            return true;
        }
    }
    return false;
}
bool cf::CfObjectEff::detachResource(SchedResData* resource) {
    if (hasSchedule() != 0 && resource == mResData) {
        detachSchedule();
        mCaster = nullptr;
        mResData = nullptr;
        mObjectFlags = mObjectFlags | OBJ_REMOVE;
        return true;
    }
    return false;
}
void CfObjectEff::vfunc6C(const ml::CVec3* vec) {
    if (mImpl != nullptr) {
        mImpl->noopA8(vec);
    }
}
// Replaces the driver impl: delete the old one, then bind and initialise
// the new one.
void CfObjectEff::setImpl(CfObjectImpl* impl) {
    if (mImpl != nullptr) {
        delete mImpl;
        mImpl = nullptr;
    }
    mImpl = impl;
    if (impl != nullptr) {
        impl->bindDriver(this);
        mImpl->initFields();
    }
}
// Effect enable flag (0x100000 in mObjectFlags).
void CfObjectEff::setVisible(int flag) {
    if (flag)
        this->mObjectFlags |= OBJ_VISIBLE;
    else
        this->mObjectFlags &= ~OBJ_VISIBLE;
}
void cf::CfObjectEff::setDestroyFlag(int flag) {
    if (mSchedule != nullptr) {
        // Written with `!= 0`, the plain value changes the code.
        mSchedule->mFlags.mAutoDelete = flag != 0;
    }
    if (flag)
        mEffectFlags |= EFFECT_AUTO_DELETE;
    else
        mEffectFlags &= ~EFFECT_AUTO_DELETE;
}
} // namespace cf

void cf::CfObjectEff::setSignal(s8 val) {
    if (mSchedule != nullptr)
        mSchedule->mChannel = val;
}

void cf::CfObjectEff::setStepIntervals(float first, float second) {
    if (mSchedule != nullptr)
        return mSchedule->setSkip(first, second);
}

namespace cf {
void CfObjectEff::setActSpeed(float v) {
    if (mSchedule != nullptr) mSchedule->mSpeed = v;
}
} // namespace cf

void cf::CfObjectEff::setPlaySpeed(float v) {
    if (mSchedule != nullptr) mSchedule->mSpeed = v;
}

void cf::CfObjectEff::setColor(const ml::CCol4* src) {
    if (mSchedule == nullptr) return;
    mSchedule->mColor = *src;
}

namespace cf {
// Position into the child effect and the object.
void CfObjectEff::setPos(const ml::CVec3* vec) {
    CSchedule* child = this->mSchedule;
    if (child != nullptr) {
        child->mPos = *vec;
    }
    this->mPos = *vec;
}


} // namespace cf

void cf::CfObjectEff::warp(const ml::CVec3* vec) {
    setPos(vec);
}

// Ground-snap through the base implementation, then copy the
// position into the child.
void cf::CfObjectEff::setPosOnGround(const ml::CVec3* src, float scale) {
    this->CfObject::setPosOnGround(src, scale);
    CSchedule* child = this->mSchedule;
    this->mObjectFlags |= OBJ_PUT_ON_GROUND;
    if (child == nullptr)
        return;
    child->mPos = *src;
}

void cf::CfObjectEff::warpToGround(const ml::CVec3* pos, float scale) {
    setPosOnGround(pos, scale);
}

namespace cf {
// Snap to (x, 0.5, z).
void CfObjectEff::setPosXZ(float a, float b) {
    ml::CVec3 pos(a, 0.5f, b);
    this->setPosOnGround(&pos, 1000.0f);
}

// Rotation into the child effect and the object.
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
// Rotation Y (child vector rebuilt with the new Y).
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
void CfObjectEff::setRotYDeg(float value) {
    this->setRotY(value * ml::deg2rad);
}
float CfObjectEff::getRotYDeg() {
    float result = getRotY();
    return result * ml::rad2deg;
}
} // namespace cf

void cf::CfObjectEff::setObjScale(float value) {
    if (!(this->mEffectFlags & EFFECT_SCALE_LOCKED)) {
        CSchedule* child = this->mSchedule;
        if (child != nullptr) {
            child->mScale = ml::CVec3(value, value, value);
        }
        this->mObjScale = value;
    }
}

void cf::CfObjectEff::setScale(const ml::CVec3* scale) {
    if (mEffectFlags & EFFECT_SCALE_LOCKED) return;
    if (mSchedule != nullptr) {
        mSchedule->mScale = *scale;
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
        mEffectFlags |= EFFECT_SCALE_LOCKED;
    else
        mEffectFlags &= ~EFFECT_SCALE_LOCKED;
}
} // namespace cf

// The object that casts the effect. Without a partner it is that object's own effect holder.
void cf::CfObjectEff::setCaster(CfObjectModel* object, IEffectAct* partner) {
    mCasterAct = partner;
    mCaster = object;
    if (mSchedule != nullptr) {
        if (object != nullptr && partner == nullptr) {
            partner = object->getEffectAct();
        }
        mSchedule->mAct = partner;
    }
}
void cf::CfObjectEff::setTargetObject(CfObjectModel* target) {
    if (mSchedule != nullptr) {
        if (target != nullptr)
            mSchedule->mTargetAct = target->getEffectAct();
        else
            mSchedule->mTargetAct = nullptr;
    }
    mTargetObject = target;
}

void cf::CfObjectEff::setMono(int flag) {
    if (mSchedule == nullptr) return;
    mSchedule->mColorChannel = (flag != 0);
}

namespace cf {
void (CfObjectEff::*CfObjectEff::sUpdateFuncs[2])() = {
    &CfObjectEff::createEffect,
    &CfObjectEff::countDown,
};

void CfObjectEff::createEffect() {
    // The kind of effect is in the top 5 bits of mResToken.
    if (cf::CfGameManager::isMapReady() == 0) return;
    if (this->mObjectFlags & OBJ_REMOVE) return;
    u32 type = this->mResToken >> 27;
    ResInfoEntry* source = nullptr;
    if (type == 0xe) {
        source = CfRes::tryGetEffectEntry();
    } else if (type == 0xc) {
        source = CfRes::tryGetMapObjEntry();
    } else if (type == 0xf) {
        source = this->mResEntry;
    } else if (type >= 0x10 && type <= 0x11) {
        source = this->mResEntry;
        if (source != nullptr &&
            source->mFadingData != nullptr) {
            return;
        }
    }
    if (source == nullptr) {
        this->mObjectFlags |= OBJ_REMOVE;
        return;
    }
    bool valid = true;
    if (source->mInfo->isLoaded(source) == 0) {
        valid = false;
    }
    if (!valid) return;
    SchedResData* file = static_cast<SchedResData*>(source->findEntryById(this->mResToken));
    if (file == nullptr) file = source->findArchiveEffect();
    if (file != nullptr && &gEffectSystem != nullptr) {
        // Drop dead partner objects before creating the effect.
        if (this->mCaster != nullptr && isLiveObject(this->mCaster) == 0) {
            this->mCaster = nullptr;
            this->mObjectFlags |= OBJ_REMOVE;
            this->mUpdateStep++;
            return;
        }
        if (this->mTargetObject != nullptr && isLiveObject(this->mTargetObject) == 0) {
            this->mTargetObject = nullptr;
            this->mObjectFlags |= OBJ_REMOVE;
            this->mUpdateStep++;
            return;
        }
        CScn* scene = this->mSceneOverride;
        u32 work = this->mEffectFlags & EFFECT_AUTO_DELETE;
        if (scene == nullptr) scene = CfRes::getScene();
        if (this->mDataIndex != 0) {
            this->mSchedule =
                gEffectSystem.addSchedReq(file, scene, this->mDataIndex - 1, work, 0);
        }
        this->mResData = file;
        if (this->mSchedule != nullptr) {
            this->setPos(
                &this->mPos);
            this->setRot(&this->mRot);
            this->setObjScale(this->mObjScale);
            this->setCaster(this->mCaster, this->mCasterAct);
            this->setTargetObject(this->mTargetObject);
            const char* name = this->mSchedule->FindName();
            this->setObjectName(name);
            this->mIsCreated = 1;
            this->mSchedule->AttachChild(static_cast<CScheduleChild*>(this));
        } else {
            this->mObjectFlags |= OBJ_REMOVE;
        }
    }
    this->mUpdateStep++;
}

void CfObjectEff::countDown() {
    if (mCountDown == 0) return;
    mCountDown--;
    if (mCountDown != 0) return;
    mObjectFlags |= OBJ_REMOVE;
}


void CfObjectEff::update() {
    if (mUpdateStep < 2) {
        (this->*sUpdateFuncs[mUpdateStep])();
    }
    if (mImpl != nullptr) {
        mImpl->updateState();
    }
    if (mSchedule != nullptr) {
        // The effect is told only when the visibility changes. Both values are kept as bool in front of the call.
        bool flagSet = mSchedule->mFlags.mVisible;
        int status = this->isVisible();
        if (flagSet ^ status) {
            status = this->isVisible();
            mSchedule->mFlags.mVisible = status;
        }
    }
    if (mTargetObject != nullptr && isLiveObject(mTargetObject) == 0) {
        mTargetObject = nullptr;
        if (mSchedule != nullptr) {
            mSchedule->mTargetAct = nullptr;
        }
    }
}
int CfObjectEff::isVisible() {
    return ((mObjectFlags >> 20) & 1);
}
} // namespace cf


// Ends every effect whose caster or target is `target`.
void cf::CfObjectEff::detachFromAll(CfObjectModel* target) {
    // Static member called through the instance: getInstance() is still evaluated.
    reslist<cf::CfObject*>* list = cf::CfGameManager::getInstance()->getEffectList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end();) {
        reslist<cf::CfObject*>::iterator next = it;
        next++;
        cf::CfObjectEff* obj = dynamic_cast<cf::CfObjectEff*>(*it);
        if (obj->detachObject(target) != 0) {
            it = next;
        } else {
            ++it;
        }
    }
}

void cf::CfObjectEff::parkEffectAct(IEffectAct* act) {
    if (act == nullptr) return;
    // Static member called through the instance: getInstance() is still evaluated.
    reslist<cf::CfObject*>* list = cf::CfGameManager::getInstance()->getEffectList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEff* obj = static_cast<cf::CfObjectEff*>(*it);
        if (obj->mSchedule != nullptr) {
            if (obj->mSchedule->mAct == act) {
                obj->mSchedule->mAct = nullptr;
                obj->mParkedAct = act;
            }
        } else {
            if (obj->mCasterAct == act) {
                obj->mCasterAct = nullptr;
                obj->mParkedAct = act;
            }
        }
    }
}
// Reattaches a detached target: walks the effect chain and restores `arg1`
// into either the child's partner slot or the owner's 0xAC slot wherever
// `arg0` was parked in the 0xB8 detached-target slot, then clears 0xB8.
void cf::CfObjectEff::restoreEffectAct(IEffectAct* parkedAct, IEffectAct* newAct) {
    if (parkedAct == nullptr) return;
    // Static member called through the instance: getInstance() is still evaluated.
    reslist<cf::CfObject*>* list = cf::CfGameManager::getInstance()->getEffectList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEff* obj = static_cast<cf::CfObjectEff*>(*it);
        if (obj->mSchedule != nullptr) {
            if (obj->mParkedAct == parkedAct) {
                obj->mSchedule->mAct = newAct;
                obj->mParkedAct = nullptr;
            }
        } else {
            if (obj->mParkedAct == parkedAct) {
                obj->mCasterAct = newAct;
                obj->mParkedAct = nullptr;
            }
        }
    }
}

namespace cf {
// The effect is gone: takes this object off those that hold it and marks it for removal.
void cf::CfObjectEff::OnScheduleDelete(CSchedule* schedule) {
    this->mSchedule->DetachChild(static_cast<CScheduleChild*>(this));
    if (this->mListener != nullptr) {
        this->mListener->releaseEffect(this);
        this->mListener = nullptr;
    }
    if (this->mCaster != nullptr &&
        schedule->mAct != nullptr &&
        isLiveObject(this->mCaster) != 0) {
        this->mCaster->removeEffect(this);
    }
    if (this->mTargetObject != nullptr && isLiveObject(this->mTargetObject) != 0) {
        this->mTargetObject->removeEffect(this);
    }
    this->mSchedule = nullptr;
    u32 flags = this->mObjectFlags;
    this->mObjectFlags = flags | OBJ_REMOVE;
}
CfObjectEff::~CfObjectEff() {
    this->release();
}
bool cf::CfObjectEff::testEffectFlags(u16 flags) {
    return (mEffectFlags & flags) != 0;
}


} // namespace cf




void cf::CfObjectEff::snapRotYDeg(float deg) { setRotYDeg(deg); }

void cf::CfObjectEff::snapRotY(float value) { setRotY(value); }


