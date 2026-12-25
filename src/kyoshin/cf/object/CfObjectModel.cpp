#include "monolib/scn/CScn.hpp"
#include <types.h>
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "monolib/math/CAttrTransform.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/g3d_scnmdlsmpl.h>
#include <nw4r/db/db_assert.h>
#include "kyoshin/cf/CfResImpl.hpp"  // complete type for delete below
#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

namespace {
// (The former SubObjB0 destroy-view is gone: the dtor deletes the +0xB0
// word through the real owner CfResTboxImpl, whose slot +0x08 is the
// deleting destructor. Both dtor cleanup calls go through the real
// CfObject::release virtual (slot +0x68).)
} // namespace

cf::CfObjectModel::CfObjectModel() {
    mModelData = 0;
    mMotionData = 0;
    mModel = 0;
    mMotion = 0;
    mTransparency = 0.0f;
    mAppearAlpha = 1.0f;
    mCameraAlpha = 1.0f;
    mRangeAlpha = 1.0f;
    mRes = 0;
    mLookAtObject = 0;
    mLookAtNode = 0;
    mKeepLookAt = 0;
    mLookAtTurn = 1;
    mSavedEffectActs = 0;
}

int cf::CfObjectModel::initialize(CfObjectImpl* impl) {
    this->setImpl(impl);  // vtable +0x70
    this->mObjectFlags |= OBJ_DRAW_ENABLED;
    return 1;
}

cf::CfObjectModel::~CfObjectModel() {
    if (mObjectFlags & OBJ_IN_SCRIPT) {
        CArtsSelectContainer::getInstance()->remove(this);
    }
    release();
    if (mRes != 0) {
        delete mRes;
        mRes = 0;
    }
}

// Teardown: unregister from the effect chain, release the +0x38 sub-object,
// run the model-specific cleanup pair (vtable 0x17C then 0x178) and reset
// the +0x70/+0x90/+0x94 words plus the +0x68 flag mask.
void cf::CfObjectModel::release() {
    cf::CfObjectEff::detachFromAll(this);
    if (mImpl != 0) {
        mImpl->resetFull();
        if (mImpl != 0) {
            delete mImpl;
            mImpl = 0;
        }
    }
    releaseMotion();  // vtable +0x17C
    releaseModel();  // vtable +0x178
    u32 flags = mObjectFlags;
    mModelData = 0;
    flags &= OBJ_IN_SCRIPT | OBJ_VISIBLE;
    mMotionData = 0;
    this->mResToken = 0;
    mObjectFlags = flags;
}

// Vtable +0x178 (Move calls it qualified as its base step).
void cf::CfObjectModel::releaseModel() {
    if (mModel != 0) {
        Scn_ReleaseItem((CScnItem*)mModel);
        mModel = 0;
    }
}

void cf::CfObjectModel::releaseMotion() {}

void cf::CfObjectModel::releaseModelAndMotion() {
    releaseMotion();  // vtable +0x17C
    releaseModel();  // vtable +0x178
    mModelData = 0;
    mMotionData = 0;
}

// Replaces the +0x38 driver impl: reset and delete the old one, store the
// new one, bind it to this object and initialise it.
void cf::CfObjectModel::setImpl(CfObjectImpl* impl) {
    if (mImpl != 0) {
        mImpl->resetFull();
    }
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

// Kind of the object as a flag, from the type in the top five bits of its resource token; the low 16 bits of mKindFlags
// when that names none.
u32 cf::CfObject::getKindFlags() {
    u32 word70 = mResToken;
    u32 result = this->mKindFlags & 0xFFFF;
    if (word70 == 0) {
        return result;
    }
    u32 kind = word70 >> 27;
    if (kind - 2 > 4) {
        return result;
    }
    switch (kind) {
    case 2:
        return 2;
    case 3:
        return 8;
    case 4:
        return 4;
    case 6:
        return 0x80;
    }
    return result;
}

// As in the base class, but the token of the model name goes before mResToken.
u32 cf::CfObjectModel::getKindFlags() {
    u32 result = this->mKindFlags & 0xFFFF;
    u32 word = mResToken;
    const char* p = this->getModelName();  // vtable +0x180
    if (p != 0) {
        u32 q = parseTokenFile(p);
        if (q != 0) {
            word = q;
        }
    }
    if (word != 0) {
        u32 kind = word >> 27;
        if (kind - 2 <= 4) {
            switch (kind) {
            case 2:
                result = 2;
                break;
            case 3:
                result = 8;
                break;
            case 4:
                result = 4;
                break;
            case 6:
                result = 0x80;
                break;
            }
        }
    }
    return result;
}

u32 cf::CfObject::hasPcKind() {
    cf::CfObject* obj = this;
    return (obj->getKindFlags() >> 1) & 1;
}

u32 cf::CfObject::hasEneKind() {
    cf::CfObject* obj = this;
    return (obj->getKindFlags() >> 2) & 1;
}

u32 cf::CfObject::hasNpcKind() {
    cf::CfObject* obj = this;
    return (obj->getKindFlags() >> 3) & 1;
}

u32 cf::CfObject::hasObjKind() {
    cf::CfObject* obj = this;
    return (obj->getKindFlags() >> 7) & 1;
}

void cf::CfObjectModel::setPos(const ml::CVec3* vec) {
    if (this->mModel != 0) {
        ml::CAttrTransform* transform = this->mModel->getTransform();
        transform->mPos = *vec;
        transform->update();
    }
    this->mPos = *vec;
}

void cf::CfObjectModel::warp(const ml::CVec3* vec) {
    if (this->mModel != 0) {
        ml::CAttrTransform* transform = this->mModel->getTransform();
        transform->mPos = *vec;
        transform->update();
    }
    this->mPos = *vec;
}


// Puts the object on the ground below the position; what counts as ground depends on the kind. A PC goes one unit lower
// when the point has a hit with 0x40000 but none with 0x44a05 from a little higher.
void cf::CfObject::setPosOnGround(const ml::CVec3* pos, float scale) {
    ml::CVec3 probe;
    ml::CVec3 hitPos;
    ml::CVec3 normal;

    u32 filter = 0x44a09;
    if (this->isKind(KIND_PC)) {
        filter = 0x4a05;
    } else if (this->isKind(KIND_ENE)) {
        filter = 0x44a11;
    }

    if (this->isKind(KIND_PC)) {
        probeGroundDown(pos, &probe, filter, scale, 0.0f);

        // Probe down from the hit point...
        int found = ScnColi_QueryVertical(&probe, -0.5f, 0.7071f, 0, 0x40000, 0);
        if (found != 0) {
            ScnColi_CopyHitPos(&hitPos, 0);
            ScnColi_CopyHitNormal(&normal, 0);
            // ...then re-probe from a lifted copy of the hit point.
            ml::CVec3 lifted = probe + ml::CVec3(0.0f, 0.19f, 0.0f);
            if (ScnColi_QueryVertical(&lifted, -1.3900001f, 0.7071f, 0x44a05, 0, 0)) {
                found = 0;
            }
        }
        if (found != 0) {
            probe.y -= 1.0f;
        }
    } else {
        probeGroundDown(pos, &probe, filter, scale, 0.0f);
    }
    this->setPos(&probe);
}

void cf::CfObjectModel::setPosXZ(float a, float b) {
    ml::CVec3 pos(a, 0.5f, b);
    this->setPosOnGround(&pos, 1000.0f);
}

// Return a pointer-typed word: the sub-object's derived value +0xB8, or
// this +0x3C when there is no sub-object.
ml::CVec3* cf::CfObjectModel::getPosVector() {
    if (mModel != 0) {
        return &mModel->getTransform()->mPrevPos;
    }
    return &mPos;
}

ml::CVec3* cf::CfObjectModel::getModelPos() { CScnItemModelNw4r* p = this->mModel; if (p != 0) { return &p->mPos; } return &this->mPos; }

void cf::CfObjectModel::setRot(const ml::CVec3* vec) {
    if (this->mModel != 0) {
        ml::CAttrTransform* transform = this->mModel->getTransform();
        transform->mRot = *vec;
        transform->update();
    }
    mRot = *vec;
}

ml::CVec3* cf::CfObjectModel::getRot() {
    if (mModel) {
        return &mModel->getTransform()->mPrevRot;
    } else {
        return &mRot;
    }
}

void cf::CfObjectModel::setRotY(float value) {
    if (this->mModel != 0) {
        ml::CAttrTransform* transform = this->mModel->getTransform();
        transform->mRot.y = value;
        transform->update();
    }
    this->mRot.y = value;
}

float cf::CfObjectModel::getRotY() {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != 0) {
        ml::CAttrTransform* transform = sub->getTransform();
        return transform->mPrevRot.y;
    } else {
        return this->mRot.y;
    }
}

void cf::CfObjectModel::setRotYDeg(float f) {
    // Degrees -> radians, then tail-call the virtual
    // setRotY (vtable+0xC4) with the scaled value.
    this->setRotY(f * ml::deg2rad);
}

// Scale the getRotY result by the global scale factor.
float cf::CfObjectModel::getRotYDeg() {
    float value = getRotY();
    return value * ml::rad2deg;
}

void cf::CfObjectModel::setObjScale(float f) {
    CScnItemModelNw4r* p = this->mModel;
    if (p != 0) {
        p->mScale.x = f;
        p->mScale.y = f;
        p->mScale.z = f;
    }
    this->mObjScale = f;
}

float cf::CfObjectModel::getObjScale() { return this->mObjScale; }

// The effects bound to the model (0 without a model).
IEffectAct* cf::CfObjectModel::getEffectAct() {
    CScnItemModelNw4r* sub = mModel;
    if (sub != 0) {
        return sub->getEffectAct();
    }
    return 0;
}

// Height of the model, a fixed value without one.
float cf::CfObjectModel::getHeight() const {
    if (this->mModel == 0) {
        return 0.0f;
    }
    ml::CVec3 outA, outB;
    getModelNodeBounds(this->mModel, &outA, &outB);
    return outB.y - outA.y;
}

// World matrix of the node, null when the model has none of that name.
ml::CMat34* cf::CfObjectModel::findNodeMatrix(const char* name) const {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub == 0) {
        return 0;
    }
    nw4r::g3d::ResMdl resMdl(sub->mResMdl);
    nw4r::g3d::ScnMdlSimple* table = sub->mScnMdl;
    nw4r::g3d::ResNode node = resMdl.GetResNode(name);
    if (node.ptr() == 0) {
        return 0;
    }
    return reinterpret_cast<ml::CMat34*>(table->GetWldMtxArray() + node.GetMtxID());
}

ml::CMat34* cf::CfObjectModel::getNodeMatrix(u32 idx) const {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub == 0) {
        return 0;
    }
    nw4r::g3d::ResMdl resMdl(sub->mResMdl);
    nw4r::g3d::ScnMdlSimple* table = sub->mScnMdl;
    nw4r::g3d::ResNode node = resMdl.GetResNode(idx);
    if (node.ptr() == 0) {
        return 0;
    }
    return reinterpret_cast<ml::CMat34*>(table->GetWldMtxArray() + node.GetMtxID());
}

// Return the sub-object's bound world matrix (+0x14AC) when a sub-object
// exists and its +0x7A4 0x40000000 flag is set, else 0.
ml::CMat34* cf::CfObjectModel::getMoveNodeMatrix() {
    CScnItemModelNw4r* sub = this->mModel;
    u32 flag = (sub != 0) && sub->mFlags.test(SCN_MODEL_MTX_READY);
    if (flag != 0) {
        return sub->mMoveNodeMtx;
    }
    return 0;
}

// Matrix of an effect point of the model.
ml::CMat34* cf::CfObjectModel::getEffectPointMatrix(int arg) const {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub == 0) {
        return 0;
    }
    IEffectAct* acts = sub->getEffectAct();
    return acts->getEffectPointMtx((u32)arg);
}

// The object's own name when it has one, else the name of its model.
const char* cf::CfObjectModel::CObjectParam_getObjectName() {
    if (this->CObjectParam_hasObjectName() != 0) {
        return this->mObjName;
    }
    return this->getModelName();
}

const char* cf::CfObjectModel::getModelName() {
    if (this->mModel != 0) {
        return this->mModel->getName();
    }
    return "";
}

// If the sub-object's +0x7A4 bit-1 flag differs from the requested flag,
// forward (sub, flag) to the model visibility helper as a tail call.
void cf::CfObjectModel::showModel(u32 flag) {
    cf::CfObjectModel* model = this;
    CScnItemModelNw4r* sub = model->mModel;
    if (sub != 0) {
        u32 shown = sub->isVisible();
        if (shown != flag) {
            sub->setVisible(flag);
        }
    }
}

void cf::CfObjectModel::setVisible(int flag) {
    if (flag != 0) {
        this->mObjectFlags |= OBJ_VISIBLE;
    } else {
        this->mObjectFlags &= ~OBJ_VISIBLE;
    }
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != 0) {
        u32 shown = sub->isVisible();
        if (shown != flag) {
            sub->setVisible(flag);
        }
    }
}

// The model is only told when that changes something. The condition is computed twice, a local changes the code.
void cf::CfObjectModel::setDrawEnabled(int flag) {
    if (flag != 0) {
        this->mObjectFlags |= OBJ_DRAW_ENABLED;
    } else {
        this->mObjectFlags &= ~OBJ_DRAW_ENABLED;
    }
    int bit20 = (this->mObjectFlags >> 20) & 1;
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != 0) {
        u32 shown = sub->isVisible();
        if (shown != ((flag != 0) && (bit20 != 0))) {
            sub->setVisible((flag != 0) && (bit20 != 0));
        }
    }
}

void cf::CfObjectModel::setTransparency(float value) {
    CScnItemModelNw4r* sub = this->mModel;
    this->mTransparency = value;
    if (sub == 0) {
        return;
    }
    static_cast<CScnItemModel*>(sub)->setTransparency(value);
}

void cf::CfObjectModel::setAppearAlpha(float val) { mAppearAlpha = val; }

void cf::CfObjectModel::setCameraAlpha(float val) { mCameraAlpha = val; }

void cf::CfObjectModel::setRangeAlpha(float val) { mRangeAlpha = val; }

void cf::CfObjectModel::lookAt(const ml::CVec3* pos) {
    if (this->mModel != 0) {
        this->mModel->setLookParts(1, this->mLookAtTurn);
        this->mModel->setLookTarget(pos);
    }
}

// Looks at a node of another object and remembers both.
void cf::CfObjectModel::lookAtNode(cf::CfObject* other, const char* name) {
    if (this->mKeepLookAt == 0) {
        this->mLookAtObject = 0;
        this->mLookAtNode = 0;
        this->mLookAtTurn = 1;
    }
    if (this->mModel == 0) {
        return;
    }
    if (other != 0) {
        // Two conditions: one with `||` changes the code.
        if (((cf::CfObjectModel*)other)->mModel == 0) {
            return;
        }
        if (name == 0) {
            return;
        }

        // Resolve the name through the source object; fall back to "move"
        // when the lookup reports failure.
        if (other->findNodeMatrix(name) == nullptr) {
            name = "move";
        }

        ml::CVec3 pos;
        CScnItemModelNw4r* srcSub = ((cf::CfObjectModel*)other)->mModel;
        if (srcSub != 0) {
            float* mtx = (float*)static_cast<CScnItemModel*>(srcSub)->getNodeMtx(name);
            pos = ml::CVec3(mtx[3], mtx[7], mtx[11]);
        } else {
            pos = ml::CVec3::zero;
        }
        this->lookAt(&pos);
        this->mLookAtObject = (cf::CfObjectModel*)other;
        this->mLookAtNode = name;
        return;
    }
    // Release the current binding when inactive.
    if (this->mKeepLookAt == 0) {
        this->mModel->setLookParts(0, 1);
    }
}

void cf::CfObjectModel::keepLookAtNode(cf::CfObject* other, const char* name) {
    // Store (other != 0) at mKeepLookAt, then tail-call the virtual
    // lookAtNode (vtable+0x1AC; UnkVirtualFunc14 is the Fv alias)
    // with the same args.
    this->mKeepLookAt = (u8)(other != nullptr);
    this->lookAtNode(other, name);
}

u32 cf::CfObjectModel::isLookingAt() {
    cf::CfObjectModel* model = this;
    // Return bit 0 of the sub-object's +0x7A8 flag word (0 when no sub-object).
    CScnItemModelNw4r* sub = model->mModel;
    if (sub != 0) {
        return sub->mFlags2.bit(0);
    }
    return 0;
}

u32 cf::CfObjectModel::isModelShown() {
    // Return bit 1 of the sub-object's +0x7A4 flag word (0 when no sub-object).
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != 0) {
        return sub->mFlags.bit(1);
    }
    return 0;
}

// Whether the model is shown, not fully transparent and not faded out.
int cf::CfObjectModel::isVisible() {
    int result = 0;
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != 0) {
        result = 0;
        if (sub->mFlags.test(SCN_MODEL_VISIBLE)) {
            if (this->getTransparency() < 1.0f &&
                this->getAppearAlpha() > 0.0f) {
                result = 1;
            }
        }
    }
    return result;
}

void cf::CfObjectModel::resetAmbientColor() {
    if (mModel != 0) {
        mModel->restoreAmbient();
        float vec[3];
        vec[0] = 1.0f;
        vec[1] = 1.0f;
        vec[2] = 1.0f;
        mModel->setLightSetAmbient(vec, 0);
    }
}

// Ambient light colour of the model, three floats (red to white in Flusher.hpp).
void cf::CfObjectModel::setAmbientColor(const f32* rgb) {
    if (mModel != 0) {
        mModel->setAmbient(rgb);
    }
}

// Return bit 4 of the sub-object's +0x7A4 flag word (0 when no sub-object).
// Free-function form keeps the Unk Fv linker name the hand-built vtables
// reference; the header virtual is isMono.
u32 cf::CfObjectModel::isMono() {
    if (this->mModel != 0) {
        return this->mModel->mFlags.bit(4);
    }
    return 0;
}

// Slot 0x190: forward the red-mono flag (script setMono -> gmSetMono) to
// the sub model's vfuncB4, which swaps its colour mapping.
void cf::CfObjectModel::setMono(u32 enable) {
    if (this->mModel != 0) {
        this->mModel->setMonochrome(enable);
    }
}

// Sets the model and puts the effects on it that detachEffects took off the old one. The second test of arg is
// redundant.
void cf::CfObjectModel::setModel(CScnItemModelNw4r* arg) {
    cf::CfObjectModel* model = this;
    model->mModel = arg;
    if (arg != 0 && model->mSavedEffectActs != 0) {
        IEffectAct* v = (arg != 0) ? arg->getEffectAct() : 0;
        cf::CfObjectEff::restoreEffectAct(model->mSavedEffectActs, v);
    }
    model->mSavedEffectActs = 0;
}

// Before the model goes: takes the effects off it and keeps them, setModel puts them on the new model. The test `c0 ==
// v` can not be true, c0 is 0 there.
void cf::CfObjectModel::detachEffects() {
    CScnItemModelNw4r* sub = mModel;
    IEffectAct* v = (sub != 0) ? sub->getEffectAct() : 0;
    if (v != 0) {
        IEffectAct* c0 = mSavedEffectActs;
        if (c0 == 0 && c0 != v) {
            CScnItemModelNw4r* sub2 = mModel;
            IEffectAct* v2 = (sub2 != 0) ? sub2->getEffectAct() : 0;
            mSavedEffectActs = v2;
            cf::CfObjectEff::parkEffectAct(v2);
        }
    }
}

int cf::CfObjectModel::requestModel(u32 id) { return 0; }

void cf::CfObject::setPosXZ(float a, float b) {
    // The first virtual of CfObject that is not inline, so the vtable is emitted here.
    float c = 0.0f;
    mPos.x = a;
    mPos.z = b;
    mPos.y = c;
}

int findWeaponMount(const char* name) {
    return lookupExwpTag(name);
}

const char* getWeaponMountName(u16 index) {
    return cf::CfBdat::getBdatStringEntry(index);
}

cf::CfObjectMove* getMoveObject(cf::CfObject* object) {
    if (object != 0) {
        u32 flags = object->mKindFlags;
        if ((flags & 0x2) != 0 || (flags & 0x4) != 0 || (flags & 0x8) != 0 ||
            (flags & 0x80) != 0 || (flags & 0x100) != 0) {
            return static_cast<cf::CfObjectMove*>(object);
        }
    }
    return 0;
}
