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

// Complete-object constructor (retail __ct__Q22cf13CfObjectModelFv): the
// inline CfObject base ctor (CfObject.hpp) runs first - its slot-0x5C hook
// dispatches through the CfObject vtable - then MWCC stores the
// CfObjectModel vptr and the model tail 0x90-0xC3 is initialised
// (unit move rates, mLookAtTurn = 1).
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

// Destructor (retail __dt__Q22cf13CfObjectModelFv): unregister from the
// arts-select list when bit 0x40000000 is set, run the slot-0x68 cleanup
// through the model vtable, destroy the +0xB0 resource impl; the inline
// ~CfObject (vptr restore + slot-0x68 again) and the delete-flag wrapper
// are MWCC's.
cf::CfObjectModel::~CfObjectModel() {
    if (mObjectFlags & OBJ_IN_SCRIPT) {
        ArtsSelect_Remove(ArtsSelect_GetContainer(), this);
    }
    release();
    if (mRes != 0) {
        // The +0xB0 resource is a CfRes-family impl (vptr at +0x10,
        // deleting dtor at slot +0x08); delete emits the retail li r4,1
        // + virtual dispatch, and its null guard is retail's second beq.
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

// Retail returns a flag word even though the base header declares the slot
// void; the mangled name is written verbatim (MWCC does not mangle global
// functions) so vtable references still resolve to this symbol. The word at
// +0x70 (first field of the derived layout) selects the flag via its top 5
// bits; mKindFlags's low 16 bits are the fallback/default value.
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

// Returns a packed flag: the +0x70 word's top-5-bit type (2/3/4/6 map to
// 2/8/4/0x80), refreshed from Tok_ParseFile's hash of the vtable+0x180
// result when both are non-zero; the +0x64 low 16 bits are the default.
// Retail returns a u32 even though the base header declares the slot void -
// written with the verbatim mangled name.
u32 cf::CfObjectModel::getKindFlags() {
    u32 result = this->mKindFlags & 0xFFFF;
    u32 word = mResToken;
    const char* p = this->getModelName();  // vtable +0x180
    if (p != 0) {
        u32 q = Tok_ParseFile(p);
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

// Call the cf-chain vtable slot +0x14C (retail getKindFlags
// returns a flag word) and return bit 1 of it.
u32 cf::CfObject::hasPcKind() {
    cf::CfObject* obj = this;
    return (obj->getKindFlags() >> 1) & 1;
}

// Same as CfObj_KindBit1 but returns bit 2 of the flag word.
u32 cf::CfObject::hasEneKind() {
    cf::CfObject* obj = this;
    return (obj->getKindFlags() >> 2) & 1;
}

// Same as CfObj_KindBit1 but returns bit 3 of the flag word.
u32 cf::CfObject::hasNpcKind() {
    cf::CfObject* obj = this;
    return (obj->getKindFlags() >> 3) & 1;
}

// Call the cf-chain vtable slot +0x14C and return bit 7 of the flag word.
u32 cf::CfObject::hasObjKind() {
    cf::CfObject* obj = this;
    return (obj->getKindFlags() >> 7) & 1;
}

// Copies the vector into the sub-object transform's position and refreshes
// it, then mirrors the vector into this object's +0x3C position (retail
// symbol is Fv even though the body reads r4).
void cf::CfObjectModel::setPos(const ml::CVec3* vec) {
    if (this->mModel != 0) {
        ml::CAttrTransform* transform = this->mModel->getLeafActData();
        transform->mPos = *vec;
        transform->update();
    }
    // Retail copies through GPRs (lwz/stw): MWCC emits integer copies for
    // CVec3 (nameless-union float) struct assignments, not lfs/stfs.
    this->mPos = *vec;
}

// Copies the vector into the sub-object transform's position
// it, then mirrors the vector into this object's +0x3C position (retail
// symbol is Fv even though the body reads r4; same body as the +0x9C slot).
void cf::CfObjectModel::warp(const ml::CVec3* vec) {
    if (this->mModel != 0) {
        ml::CAttrTransform* transform = this->mModel->getLeafActData();
        transform->mPos = *vec;
        transform->update();
    }
    this->mPos = *vec;
}


// Base ground-snap entry point (slot +0xB4). Selects a collision filter word from bits 30/29 of
// +0x64, probes downward from the position, optionally re-probes from a
// lifted point, and finally dispatches vtable slot +0x9C with the probed
// position still live in r4.
void cf::CfObject::setPosOnGround(const ml::CVec3* pos, float scale) {
    ml::CVec3 probe;
    ml::CVec3 hitPos;
    ml::CVec3 normal;

    // Filter word: default mid variant; bit30 SET picks the narrow one
    // (retail pairs 0x4a05 with the taken path: the beq at +0x38 falls
    // through to the li, and the final beq takes the if-path for the same
    // bit). Bit29 (when bit30 clear) picks the wide one. Each mKindFlags bit
    // test is normalized through the double-cntlzw booleanize idiom (retail
    // booleanizes twice).
    u32 filter = 0x44a09;
    if (this->isKind(KIND_PC)) {
        filter = 0x4a05;
    } else if (this->isKind(KIND_ENE)) {
        filter = 0x44a11;
    }

    if (this->isKind(KIND_PC)) {
        VecMath_GroundProbeDown(pos, &probe, filter, scale, 0.0f);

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
        // Same call shape with the selected filter (retail reuses the filter
        // word here: r5 is not reloaded on this path, so the else probe uses
        // the default 0x44a09, not a fresh 0x4a05 immediate).
        VecMath_GroundProbeDown(pos, &probe, filter, scale, 0.0f);
    }
    this->setPos(&probe);
}

// Retail symbol is Fv (no params) but the body consumes two floats in f1/f2 -
// forced-name form; packs them with a constant into a stack vector and calls
// the cf-chain vtable slot +0xB4 (setPosOnGround, hidden args).
void cf::CfObjectModel::setPosXZ(float a, float b) {
    float arr[3];
    arr[1] = 0.5f;
    arr[0] = a;
    arr[2] = b;
    this->setPosOnGround(reinterpret_cast<ml::CVec3*>(arr), 1000.0f);
}

// Return a pointer-typed word: the sub-object's derived value +0xB8, or
// this +0x3C when there is no sub-object.
ml::CVec3* cf::CfObjectModel::getPosVector() {
    if (mModel != 0) {
        return &mModel->getLeafActData()->mPrevPos;
    }
    return &mPos;
}

ml::CVec3* cf::CfObjectModel::getModelPos() { CScnItemModelNw4r* p = this->mModel; if (p != 0) { return &p->mPos; } return &this->mPos; }

// Copies the vector into the sub-object transform's rotation and refreshes
// it, then mirrors the vector into this object's +0x48 position (retail
// symbol is Fv even though the body reads r4).
void cf::CfObjectModel::setRot(const ml::CVec3* vec) {
    if (this->mModel != 0) {
        ml::CAttrTransform* transform = this->mModel->getLeafActData();
        transform->mRot = *vec;
        transform->update();
    }
    mRot = *vec;
}

ml::CVec3* cf::CfObjectModel::getRot() {
    if (mModel) {
        return &mModel->getLeafActData()->mPrevRot;
    } else {
        return &mRot;
    }
}

// Stores the value into the sub-object transform's rotation-Y and refreshes
// it, then stores it at +0x4C (retail symbol is Fv even though the body
// reads f1).
void cf::CfObjectModel::setRotY(float value) {
    if (this->mModel != 0) {
        ml::CAttrTransform* transform = this->mModel->getLeafActData();
        transform->mRot.y = value;
        transform->update();
    }
    this->mRot.y = value;
}

float cf::CfObjectModel::getRotY() {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != 0) {
        ml::CAttrTransform* transform = sub->getLeafActData();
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
        return sub->getEffectActOwner();
    }
    return 0;
}

// Height difference between the two positions the sub-object helper computes;
// a fixed fallback constant when there is no sub-object.
// const self (forced-name free function): MWCC hoists the mModel load
// (lwz r3,0x98(r3)) above the LR save (stw r0,0x24(r1)) -- the load-hoist
// family lever (isMoveEnd / CScnEffectActNw4r getters);
// a non-const member emits stw-then-lwz (2 structural).
float cf::CfObjectModel::getHeight() const {
    if (this->mModel == 0) {
        return 0.0f;
    }
    ml::CVec3 outA, outB;
    TexMan_GetDefaultXf_0A44(this->mModel, &outA, &outB);
    return outB.y - outA.y;
}

// Looks up a named node in the model resource and returns the matching
// per-node matrix slot (nw4r::g3d::ScnMdlSimple::GetWldMtxArray indexed by
// the node mtx id). Retail symbol is Fv but the body reads the
// node name from r4 - forced-name form.
ml::CMat34* cf::CfObjectModel::findNodeMatrix(const char* name) const {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub == 0) {
        return 0;
    }
    nw4r::g3d::ResMdl resMdl(sub->field_0x146C);
    nw4r::g3d::ScnMdlSimple* table = sub->field_0x147C;
    nw4r::g3d::ResNode node = resMdl.GetResNode(name);
    if (node.ptr() == 0) {
        return 0;
    }
    // Dead-but-present assert on the same validity check: MWCC reuses the
    // outer compare's cr0 flag for both branches.
    return reinterpret_cast<ml::CMat34*>(table->GetWldMtxArray() + node.GetMtxID());
}

// Same node-matrix lookup as findNodeMatrix but by node index
// (retail symbol is Fv even though the body reads the index from r4).
ml::CMat34* cf::CfObjectModel::getNodeMatrix(u32 idx) const {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub == 0) {
        return 0;
    }
    nw4r::g3d::ResMdl resMdl(sub->field_0x146C);
    nw4r::g3d::ScnMdlSimple* table = sub->field_0x147C;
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
    u32 flag = (sub != 0) && sub->flags7A4.test(0x40000000);
    if (flag != 0) {
        return sub->field_0x14AC;
    }
    return 0;
}

// Forwards the arg through the sub-object's vtable+0xA8 result to the
// effect-act id-table lookup at +0x44 (retail symbol is Fv even though the
// body reads r4). The +0xA8 call takes no args: on the Nw4r scene model it
// dispatches scnImN4GetEffAct, which ignores r4 and returns the embedded
// CScnEffectActNw4r (+0x14C4); retail keeps r4 live across that bctrl and
// restores it into the +0x44 bctrl, whose callee is EffectActNw4rFindActById
// (CScnEffectAct* (u32 idx)). Both dispatches go through the real owning
// classes - no proxy.
ml::CMat34* cf::CfObjectModel::getEffectPointMatrix(int arg) const {
    CScnItemModelNw4r* sub = this->mModel;
    if (sub == 0) {
        return 0;
    }
    IEffectAct* acts = sub->getEffectActOwner();
    return acts->EffectActNw4rFindActById((u32)arg);
}

// The object's own name when it has one, else the name of its model.
const char* cf::CfObjectModel::CObjectParam_getObjectName() {
    if (this->CObjectParam_hasObjectName() != 0) {
        return this->mObjName;
    }
    return this->getModelName();
}

// Return the sub-object's vtable+0x18 result, or an empty name
// when there is no sub-object (retail tail-calls the sub-object's slot).
const char* cf::CfObjectModel::getModelName() {
    if (this->mModel != 0) {
        return this->mModel->getModelNameStr();
    }
    return "";
}

// If the sub-object's +0x7A4 bit-1 flag differs from the requested flag,
// forward (sub, flag) to the model visibility helper as a tail call.
void cf::CfObjectModel::showModel(u32 flag) {
    cf::CfObjectModel* model = this;
    CScnItemModelNw4r* sub = model->mModel;
    if (sub != 0) {
        u32 shown = sub->getFlag2();
        if (shown != flag) {
            sub->setFlag2OnTree(flag);
        }
    }
}

// Sets/clears the +0x68 0x00100000 flag, then forwards (sub, flag) to the
// model visibility helper as a tail call when the sub-object's +0x7A4 bit-1
// flag differs (retail symbol is Fv even though the body reads r4).
void cf::CfObjectModel::setVisible(int flag) {
    if (flag != 0) {
        this->mObjectFlags |= OBJ_VISIBLE;
    } else {
        this->mObjectFlags &= ~OBJ_VISIBLE;
    }
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != 0) {
        u32 shown = sub->getFlag2();
        if (shown != flag) {
            sub->setFlag2OnTree(flag);
        }
    }
}

// Sets/clears the +0x68 0x00400000 flag, then, when a sub-object exists and
// its +0x7A4 bit-1 flag differs from (flag && bit-20 of the updated +0x68
// word), forwards (sub, cond) to the model visibility helper as a tail call
// (retail symbol is Fv even though the body reads r4). bit20 is extracted
// unconditionally (retail computes it before the sub-object null check), and
// cond is materialized twice (once for the compare, once for the call arg).
void cf::CfObjectModel::setDrawEnabled(int flag) {
    if (flag != 0) {
        this->mObjectFlags |= OBJ_DRAW_ENABLED;
    } else {
        this->mObjectFlags &= ~OBJ_DRAW_ENABLED;
    }
    int bit20 = (this->mObjectFlags >> 20) & 1;
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != 0) {
        u32 shown = sub->getFlag2();
        if (shown != ((flag != 0) && (bit20 != 0))) {
            sub->setFlag2OnTree((flag != 0) && (bit20 != 0));
        }
    }
}

// Store the value at +0xA0, then forward it (as a tail call) to the
// sub-object's vtable slot +0x48 when a sub-object is present. The retail
// symbol is Fv (no params) even though the function reads f1, so the exact
// mangled name is written verbatim (MWCC emits names containing __ as-is).
void cf::CfObjectModel::setTransparency(float value) {
    CScnItemModelNw4r* sub = this->mModel;
    this->mTransparency = value;
    if (sub == 0) {
        return;
    }
    reinterpret_cast<CScnItemModel*>(sub)->setModelFloatRate(value);
}

void cf::CfObjectModel::setAppearAlpha(float val) { mAppearAlpha = val; }

void cf::CfObjectModel::setCameraAlpha(float val) { mCameraAlpha = val; }

void cf::CfObjectModel::setRangeAlpha(float val) { mRangeAlpha = val; }

// Retail symbol is Fv (no params) but the body reads r4 and forwards it to
// the sub-object's vtable slot +0x6C; written with the verbatim mangled
// name. The sub-object is read fresh from +0x98 for each call (retail
// reloads it after the setFlags7A8_12 call).
void cf::CfObjectModel::lookAt(const ml::CVec3* pos) {
    if (this->mModel != 0) {
        this->mModel->setFlags7A8_12(1, this->mLookAtTurn);
        this->mModel->setLookTarget(pos);
    }
}

// Retail symbol is Fv (no params) but the body reads r4/r5; written with the
// verbatim mangled name. Copies another object's named node position into
// this object via the sub-object, remembering the source and name.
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
        // Two separate null checks (retail beq's straight to the epilogue
        // for each; an || pair emits an extra branch).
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
            float* mtx = (float*)reinterpret_cast<CScnItemModel*>(srcSub)->getNamedNodeMtx(name);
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
        this->mModel->setFlags7A8_12(0, 1);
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
        return sub->flags7A8.bit(0);
    }
    return 0;
}

u32 cf::CfObjectModel::isModelShown() {
    // Return bit 1 of the sub-object's +0x7A4 flag word (0 when no sub-object).
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != 0) {
        return sub->flags7A4.bit(1);
    }
    return 0;
}

// Returns 1 when a sub-object exists with its +0x7A4 bit-1 set and the
// vtable +0x16C result is below the low constant while the vtable +0x174
// result is above the high constant (0 otherwise). The vtable slots return
// floats in retail though the base header declares them void, so they are
// reached through the real getTransparency/High virtuals. The
// sub-object check reproduces the retail's redundant second li r31,0.
int cf::CfObjectModel::isVisible() {
    int result = 0;
    CScnItemModelNw4r* sub = this->mModel;
    if (sub != 0) {
        result = 0;
        if (sub->flags7A4.test(0x2)) {
            if (this->getTransparency() < 1.0f &&
                this->getAppearAlpha() > 0.0f) {
                result = 1;
            }
        }
    }
    return result;
}

// Refreshes the sub-object's vtable +0x98 slot, then fills a stack vector
// with the global position constant and forwards it (with 0 flags) to the
// sub-object's vtable +0x90 slot. mModel is read fresh for each call
// (retail reloads +0x98 after the first bctrl).
void cf::CfObjectModel::resetAmbientColor() {
    if (mModel != 0) {
        mModel->notifyModelReady();
        float vec[3];
        vec[0] = 1.0f;
        vec[1] = 1.0f;
        vec[2] = 1.0f;
        mModel->probeModelVec(vec, 0);
    }
}

// Ambient light colour of the model, three floats (red to white in Flusher.hpp).
void cf::CfObjectModel::setAmbientColor(const f32* rgb) {
    if (mModel != 0) {
        mModel->vfunc8C(rgb);
    }
}

// Return bit 4 of the sub-object's +0x7A4 flag word (0 when no sub-object).
// Free-function form keeps the Unk Fv linker name the hand-built vtables
// reference; the header virtual is isMono.
u32 cf::CfObjectModel::isMono() {
    if (this->mModel != 0) {
        return this->mModel->flags7A4.bit(4);
    }
    return 0;
}

// Slot 0x190: forward the red-mono flag (script setMono -> setMonoFlag) to
// the sub model's vfuncB4, which swaps its colour mapping.
void cf::CfObjectModel::setMono(u32 enable) {
    if (this->mModel != 0) {
        this->mModel->vfuncB4(enable);
    }
}

// Installs a new sub-object, then reattaches the old +0xC0 target through
// the effect-manager helper when both exist (the helper receives the new
// sub-object's vtable +0xA8 value), and finally clears +0xC0. The inner
// arg != 0 re-check is redundant but present in retail (MWCC reuses the
// cr1 flag from the entry compare). The +0xC0 target is the header's
// mSavedEffectActs member.
void cf::CfObjectModel::setModel(CScnItemModelNw4r* arg) {
    cf::CfObjectModel* model = this;
    model->mModel = arg;
    if (arg != 0 && model->mSavedEffectActs != 0) {
        IEffectAct* v = (arg != 0) ? arg->getEffectActOwner() : 0;
        cf::CfObjectEff::restoreEffectAct(model->mSavedEffectActs, v);
    }
    model->mSavedEffectActs = 0;
}

// Before the model goes: take the effects off it and keep them, setModel puts
// them on the new model. The `c0 == v` re-check is dead (c0 is 0 there) but
// present in retail.
void cf::CfObjectModel::detachEffects() {
    CScnItemModelNw4r* sub = mModel;
    IEffectAct* v = (sub != 0) ? sub->getEffectActOwner() : 0;
    if (v != 0) {
        IEffectAct* c0 = mSavedEffectActs;
        if (c0 == 0 && c0 != v) {
            CScnItemModelNw4r* sub2 = mModel;
            IEffectAct* v2 = (sub2 != 0) ? sub2->getEffectActOwner() : 0;
            mSavedEffectActs = v2;
            cf::CfObjectEff::parkEffectAct(v2);
        }
    }
}

int cf::CfObjectModel::requestModel(u32 id) { return 0; }

void cf::CfObject::setPosXZ(float a, float b) {
    // CfObject's first out-of-line virtual in retail (the rest of the slots
    // before it are in-class inline), so retail emits the CfObject vtable here.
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

// Return the object when any of the +0x64 flag bits (2, 4, 8, 0x80, 0x100)
// is set, else 0 (retail reads cf::CfObject::mKindFlags).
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
