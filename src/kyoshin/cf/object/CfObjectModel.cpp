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
#include "kyoshin/CScriptObjectTable.hpp"
#include "kyoshin/cf/CfGeometry.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

namespace {
} // namespace

cf::CfObjectModel::CfObjectModel() {
    mModelData = nullptr;
    mMotionData = nullptr;
    mModel = nullptr;
    mMotion = nullptr;
    mTransparency = 0.0f;
    mAppearAlpha = 1.0f;
    mCameraAlpha = 1.0f;
    mRangeAlpha = 1.0f;
    mRes = nullptr;
    mLookAtObject = nullptr;
    mLookAtNode = nullptr;
    mKeepLookAt = 0;
    mLookAtTurn = 1;
    mSavedEffectActs = nullptr;
}

int cf::CfObjectModel::initialize(CfObjectImpl* impl) {
    this->setImpl(impl);
    this->mObjectFlags |= OBJ_DRAW_ENABLED;
    return 1;
}

cf::CfObjectModel::~CfObjectModel() {
    if (mObjectFlags & OBJ_IN_SCRIPT) {
        CScriptObjectTable::getInstance()->remove(this);
    }
    release();
    if (mRes != nullptr) {
        delete mRes;
        mRes = nullptr;
    }
}

void cf::CfObjectModel::release() {
    cf::CfObjectEff::detachFromAll(this);
    if (mImpl != nullptr) {
        mImpl->release();
        if (mImpl != nullptr) {
            delete mImpl;
            mImpl = nullptr;
        }
    }
    releaseMotion();
    releaseModel();
    u32 flags = mObjectFlags;
    mModelData = nullptr;
    flags &= OBJ_IN_SCRIPT | OBJ_VISIBLE;
    mMotionData = nullptr;
    this->mResToken = 0;
    mObjectFlags = flags;
}

void cf::CfObjectModel::releaseModel() {
    if (mModel != nullptr) {
        CScn::releaseItem(mModel);
        mModel = nullptr;
    }
}

void cf::CfObjectModel::releaseMotion() {}

void cf::CfObjectModel::releaseModelAndMotion() {
    releaseMotion();
    releaseModel();
    mModelData = nullptr;
    mMotionData = nullptr;
}

// Deletes the old impl and starts the new one.
void cf::CfObjectModel::setImpl(CfObjectImpl* impl) {
    if (mImpl != nullptr) {
        mImpl->release();
    }
    if (mImpl != nullptr) {
        delete mImpl;
        mImpl = nullptr;
    }
    mImpl = impl;
    if (impl != nullptr) {
        impl->setObject(this);
        mImpl->init();
    }
}

// Kind of the object as a flag, from the type in the top five bits of its resource token; the low 16 bits of mKindFlags
// when that names none.
u32 cf::CfObject::getKindFlags() {
    u32 result = this->mKindFlags & 0xFFFF;
    if (mResToken == 0) {
        return result;
    }
    u32 kind = mResToken >> 27;
    if (kind - 2 > 4) {
        return result;
    }
    switch (kind) {
    case RES_KIND_MODEL_PC:
        return KIND_PC;
    case RES_KIND_MODEL_NPC:
        return KIND_NPC;
    case RES_KIND_MODEL_ENE:
        return KIND_ENE;
    case RES_KIND_MODEL_OBJ:
        return KIND_OBJ;
    }
    return result;
}

// As in the base class, but the token of the model name goes before mResToken.
u32 cf::CfObjectModel::getKindFlags() {
    u32 result = this->mKindFlags & 0xFFFF;
    u32 token = mResToken;
    const char* name = this->getModelName();
    if (name != nullptr) {
        u32 nameToken = parseTokenFile(name);
        if (nameToken != 0) {
            token = nameToken;
        }
    }
    if (token != 0) {
        u32 kind = token >> 27;
        if (kind - 2 <= 4) {
            switch (kind) {
            case RES_KIND_MODEL_PC:
                result = KIND_PC;
                break;
            case RES_KIND_MODEL_NPC:
                result = KIND_NPC;
                break;
            case RES_KIND_MODEL_ENE:
                result = KIND_ENE;
                break;
            case RES_KIND_MODEL_OBJ:
                result = KIND_OBJ;
                break;
            }
        }
    }
    return result;
}

bool cf::CfObject::hasPcKind() {
    return (getKindFlags() & KIND_PC) != 0;
}

bool cf::CfObject::hasEneKind() {
    return (getKindFlags() & KIND_ENE) != 0;
}

bool cf::CfObject::hasNpcKind() {
    return (getKindFlags() & KIND_NPC) != 0;
}

bool cf::CfObject::hasObjKind() {
    return (getKindFlags() & KIND_OBJ) != 0;
}

void cf::CfObjectModel::setPos(const ml::CVec3* vec) {
    if (this->mModel != nullptr) {
        ml::CAttrTransform* transform = this->mModel->getTransform();
        transform->mPos = *vec;
        transform->update();
    }
    this->mPos = *vec;
}

void cf::CfObjectModel::warp(const ml::CVec3* vec) {
    if (this->mModel != nullptr) {
        ml::CAttrTransform* transform = this->mModel->getTransform();
        transform->mPos = *vec;
        transform->update();
    }
    this->mPos = *vec;
}


// Puts the object on the ground below the position; what counts as ground depends on the kind. For a party member the
// surface of the water counts, too, and it goes one unit lower where there is no ground close below that.
void cf::CfObject::setPosOnGround(const ml::CVec3* pos, float scale) {
    ml::CVec3 probe;
    ml::CVec3 hitPos;
    ml::CVec3 normal;

    u32 filter = SCN_COLI_SKIP_NPC | SCN_COLI_WATER;
    if (this->isKind(KIND_PC)) {
        filter = SCN_COLI_SKIP_PC;
    } else if (this->isKind(KIND_ENE)) {
        filter = SCN_COLI_SKIP_ENE | SCN_COLI_WATER;
    }

    if (this->isKind(KIND_PC)) {
        probeGroundDown(pos, &probe, filter, scale, 0.0f);

        int isDeepWater = ScnColi_QueryVertical(&probe, -0.5f, 0.7071f, 0, SCN_COLI_WATER, 0);
        if (isDeepWater != 0) {
            ScnColi_CopyHitPos(&hitPos, 0);
            ScnColi_CopyHitNormal(&normal, 0);
            ml::CVec3 lifted = probe + ml::CVec3(0.0f, 0.19f, 0.0f);
            if (ScnColi_QueryVertical(&lifted, -1.3900001f, 0.7071f, SCN_COLI_SKIP_PC | SCN_COLI_WATER, 0, 0)) {
                isDeepWater = 0;
            }
        }
        if (isDeepWater != 0) {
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

ml::CVec3* cf::CfObjectModel::getPosVector() {
    if (mModel != nullptr) {
        return &mModel->getTransform()->mPrevPos;
    }
    return &mPos;
}

ml::CVec3* cf::CfObjectModel::getModelPos() { CScnItemModelNw4r* p = this->mModel; if (p != nullptr) { return &p->mPos; } return &this->mPos; }

void cf::CfObjectModel::setRot(const ml::CVec3* vec) {
    if (this->mModel != nullptr) {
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
    if (this->mModel != nullptr) {
        ml::CAttrTransform* transform = this->mModel->getTransform();
        transform->mRot.y = value;
        transform->update();
    }
    this->mRot.y = value;
}

float cf::CfObjectModel::getRotY() {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != nullptr) {
        ml::CAttrTransform* transform = sub->getTransform();
        return transform->mPrevRot.y;
    } else {
        return this->mRot.y;
    }
}

void cf::CfObjectModel::setRotYDeg(float f) {
    this->setRotY(f * ml::deg2rad);
}

float cf::CfObjectModel::getRotYDeg() {
    float value = getRotY();
    return value * ml::rad2deg;
}

void cf::CfObjectModel::setObjScale(float f) {
    CScnItemModelNw4r* p = this->mModel;
    if (p != nullptr) {
        p->mScale.x = f;
        p->mScale.y = f;
        p->mScale.z = f;
    }
    this->mObjScale = f;
}

float cf::CfObjectModel::getObjScale() { return this->mObjScale; }

// The effects bound to the model (0 without a model).
IEffectAct* cf::CfObjectModel::getEffectAct() {
    if (mModel != nullptr) {
        return mModel->getEffectAct();
    }
    return nullptr;
}

// Height of the model, 0 without one.
float cf::CfObjectModel::getHeight() const {
    if (this->mModel == nullptr) {
        return 0.0f;
    }
    ml::CVec3 outA, outB;
    getModelNodeBounds(this->mModel, &outA, &outB);
    return outB.y - outA.y;
}

// World matrix of the node, null when the model has none of that name.
ml::CMat34* cf::CfObjectModel::findNodeMatrix(const char* name) const {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub == nullptr) {
        return nullptr;
    }
    nw4r::g3d::ResMdl resMdl(sub->mResMdl);
    nw4r::g3d::ScnMdlSimple* table = sub->mScnMdl;
    nw4r::g3d::ResNode node = resMdl.GetResNode(name);
    if (node.ptr() == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<ml::CMat34*>(table->GetWldMtxArray() + node.GetMtxID());
}

ml::CMat34* cf::CfObjectModel::getNodeMatrix(u32 idx) const {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub == nullptr) {
        return nullptr;
    }
    nw4r::g3d::ResMdl resMdl(sub->mResMdl);
    nw4r::g3d::ScnMdlSimple* table = sub->mScnMdl;
    nw4r::g3d::ResNode node = resMdl.GetResNode(idx);
    if (node.ptr() == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<ml::CMat34*>(table->GetWldMtxArray() + node.GetMtxID());
}

ml::CMat34* cf::CfObjectModel::getMoveNodeMatrix() {
    CScnItemModelNw4r* sub = this->mModel;
    bool ready = sub != nullptr && sub->mFlags.test(SCN_MODEL_MTX_READY);
    if (ready) {
        return sub->mMoveNodeMtx;
    }
    return nullptr;
}

// Matrix of an effect point of the model.
ml::CMat34* cf::CfObjectModel::getEffectPointMatrix(int pointId) const {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub == nullptr) {
        return nullptr;
    }
    IEffectAct* acts = sub->getEffectAct();
    return acts->getEffectPointMtx((u32)pointId);
}

// The object's own name when it has one, else the name of its model.
const char* cf::CfObjectModel::getObjectName() {
    if (this->hasObjectName()) {
        return this->mObjName;
    }
    return this->getModelName();
}

const char* cf::CfObjectModel::getModelName() {
    if (this->mModel != nullptr) {
        return this->mModel->getName();
    }
    return "";
}

void cf::CfObjectModel::showModel(u32 flag) {
    CScnItemModelNw4r* sub = mModel;
    if (sub != nullptr) {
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
    if (sub != nullptr) {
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
    int visible = (this->mObjectFlags & OBJ_VISIBLE) != 0;
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != nullptr) {
        u32 shown = sub->isVisible();
        if (shown != ((flag != 0) && (visible != 0))) {
            sub->setVisible((flag != 0) && (visible != 0));
        }
    }
}

void cf::CfObjectModel::setTransparency(float value) {
    CScnItemModelNw4r* sub = this->mModel;
    this->mTransparency = value;
    if (sub == nullptr) {
        return;
    }
    static_cast<CScnItemModel*>(sub)->setTransparency(value);
}

void cf::CfObjectModel::setAppearAlpha(float val) { mAppearAlpha = val; }

void cf::CfObjectModel::setCameraAlpha(float val) { mCameraAlpha = val; }

void cf::CfObjectModel::setRangeAlpha(float val) { mRangeAlpha = val; }

void cf::CfObjectModel::lookAt(const ml::CVec3* pos) {
    if (this->mModel != nullptr) {
        this->mModel->setLookParts(1, this->mLookAtTurn);
        this->mModel->setLookTarget(pos);
    }
}

// Looks at a node of another object and remembers both.
void cf::CfObjectModel::lookAtNode(cf::CfObject* other, const char* name) {
    if (this->mKeepLookAt == 0) {
        this->mLookAtObject = nullptr;
        this->mLookAtNode = nullptr;
        this->mLookAtTurn = 1;
    }
    if (this->mModel == nullptr) {
        return;
    }
    if (other != nullptr) {
        // Two conditions: one with `||` changes the code.
        cf::CfObjectModel* target = static_cast<cf::CfObjectModel*>(other);
        if (target->mModel == nullptr) {
            return;
        }
        if (name == nullptr) {
            return;
        }

        // Looks at the node "move" when the object has none of that name.
        if (other->findNodeMatrix(name) == nullptr) {
            name = "move";
        }

        ml::CVec3 pos;
        CScnItemModelNw4r* srcSub = target->mModel;
        if (srcSub != nullptr) {
            nw4r::math::MTX34* mtx = srcSub->getNodeMtx(name);
            pos = ml::CVec3(mtx->_03, mtx->_13, mtx->_23);
        } else {
            pos = ml::CVec3::zero;
        }
        this->lookAt(&pos);
        this->mLookAtObject = target;
        this->mLookAtNode = name;
        return;
    }
    // Nothing to look at any more.
    if (this->mKeepLookAt == 0) {
        this->mModel->setLookParts(0, 1);
    }
}

void cf::CfObjectModel::keepLookAtNode(cf::CfObject* other, const char* name) {
    this->mKeepLookAt = (u8)(other != nullptr);
    this->lookAtNode(other, name);
}

bool cf::CfObjectModel::isLookingAt() {
    if (mModel != nullptr) {
        return mModel->mFlags2.bit(0);
    }
    return false;
}

bool cf::CfObjectModel::isModelShown() {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != nullptr) {
        return sub->mFlags.bit(1);
    }
    return false;
}

// Whether the model is shown, not fully transparent and not faded out.
bool cf::CfObjectModel::isVisible() {
    bool result = false;
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != nullptr) {
        result = false;
        if (sub->mFlags.test(SCN_MODEL_VISIBLE)) {
            if (this->getTransparency() < 1.0f &&
                this->getAppearAlpha() > 0.0f) {
                result = true;
            }
        }
    }
    return result;
}

void cf::CfObjectModel::resetAmbientColor() {
    if (mModel != nullptr) {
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
    if (mModel != nullptr) {
        mModel->setAmbient(rgb);
    }
}

bool cf::CfObjectModel::isMono() {
    if (this->mModel != nullptr) {
        return this->mModel->mFlags.bit(4);
    }
    return false;
}

void cf::CfObjectModel::setMono(u32 enable) {
    if (this->mModel != nullptr) {
        this->mModel->setMonochrome(enable);
    }
}

// Sets the model and puts the effects on it that detachEffects took off the old one. The second test of model is
// redundant.
void cf::CfObjectModel::setModel(CScnItemModelNw4r* model) {
    mModel = model;
    if (model != nullptr && mSavedEffectActs != nullptr) {
        IEffectAct* effectAct = (model != nullptr) ? model->getEffectAct() : nullptr;
        cf::CfObjectEff::restoreEffectAct(mSavedEffectActs, effectAct);
    }
    mSavedEffectActs = nullptr;
}

// Before the model goes: takes the effects off it and keeps them, setModel puts them on the new model. The test for
// `effectAct` is redundant, mSavedEffectActs is null there.
void cf::CfObjectModel::detachEffects() {
    IEffectAct* effectAct = (mModel != nullptr) ? mModel->getEffectAct() : nullptr;
    if (effectAct != nullptr) {
        if (mSavedEffectActs == nullptr && mSavedEffectActs != effectAct) {
            IEffectAct* savedAct = (mModel != nullptr) ? mModel->getEffectAct() : nullptr;
            mSavedEffectActs = savedAct;
            cf::CfObjectEff::parkEffectAct(savedAct);
        }
    }
}

int cf::CfObjectModel::requestModel(u32 id) { return 0; }

void cf::CfObject::setPosXZ(float x, float z) {
    float y = 0.0f;
    mPos.x = x;
    mPos.z = z;
    mPos.y = y;
}

int findWeaponMount(const char* name) {
    return lookupExwpTag(name);
}

const char* getWeaponMountName(u16 index) {
    return cf::CfBdat::getExwpTag(index);
}

cf::CfObjectMove* getMoveObject(cf::CfObject* object) {
    if (object != nullptr) {
        u32 flags = object->mKindFlags;
        if ((flags & cf::CfObject::KIND_PC) != 0 || (flags & cf::CfObject::KIND_ENE) != 0 ||
            (flags & cf::CfObject::KIND_NPC) != 0 ||
            (flags & cf::CfObject::KIND_OBJ) != 0 || (flags & cf::CfObject::KIND_TBOX) != 0) {
            return static_cast<cf::CfObjectMove*>(object);
        }
    }
    return nullptr;
}
