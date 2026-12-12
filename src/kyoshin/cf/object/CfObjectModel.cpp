// Auto-scaffolded catalog TU for kyoshin/cf/object/CfObjectModel
// Replace stubs with high-level C/C++ during decomp.

#include <types.h>
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "monolib/math/CAttrTransform.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/g3d_scnmdlsmpl.h>
#include <nw4r/db/db_assert.h>
#include "kyoshin/cf/CfResTboxImpl.hpp"  // complete type for delete below
#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"

namespace {
// (The former SubObjB0 destroy-view is gone: the dtor deletes the +0xB0
// word through the real owner CfResTboxImpl, whose slot +0x08 is the
// deleting destructor. Both dtor cleanup calls go through the real
// CfObject_UnkVirtualFunc6 virtual (slot +0x68).)
} // namespace

// Complete-object constructor (retail __ct__Q22cf13CfObjectModelFv): the
// inline CfObject base ctor (CfObject.hpp) runs first - its slot-0x5C hook
// dispatches through the CfObject vtable - then MWCC stores the
// CfObjectModel vptr and the model tail 0x90-0xC3 is initialised
// (unit move rates, field_BD = 1).
cf::CfObjectModel::CfObjectModel() {
    field_0x90 = 0;
    field_0x94 = 0;
    mSubObj98 = 0;
    field_0x9C = 0;
    field_A0 = 0.0f;
    mMoveRates.x = 1.0f;
    mMoveRates.y = 1.0f;
    mMoveRates.z = 1.0f;
    mSubObjB0 = 0;
    field_B4 = 0;
    field_B8 = 0;
    field_BC = 0;
    field_BD = 1;
    mFieldC0 = 0;
}

// Retail returns 1 even though the base CfObject header declares the slot as
// void; defined with the verbatim mangled name so the vtable slot 0x58
// (pure-virtual override) still resolves to this symbol.
int cf::CfObjectModel::CfObject_UnkVirtualFunc2() {
    this->CfObject_notifyEventDone();  // vtable +0x70
    this->mFlags68 |= 0x00400000;
    return 1;
}

// Destructor (retail __dt__Q22cf13CfObjectModelFv): unregister from the
// arts-select list when bit 0x40000000 is set, run the slot-0x68 cleanup
// through the model vtable, destroy the +0xB0 resource impl; the inline
// ~CfObject (vptr restore + slot-0x68 again) and the delete-flag wrapper
// are MWCC's.
cf::CfObjectModel::~CfObjectModel() {
    if (mFlags68 & 0x40000000) {
        ArtsSelect_Remove(ArtsSelect_GetContainer(), this);
    }
    CfObject_releaseMoveTargets();
    if (mSubObjB0 != 0) {
        // The +0xB0 resource is a CfRes-family impl (vptr at +0x10,
        // deleting dtor at slot +0x08); delete emits the retail li r4,1
        // + virtual dispatch, and its null guard is retail's second beq.
        delete reinterpret_cast<cf::CfResTboxImpl*>(mSubObjB0);
        mSubObjB0 = 0;
    }
}

// POD deleting destructor (retail symbol is address-derived, no class name):
// delete self only when a delete flag is passed, then return self.
u8* __dt__800BAA24(u8* object, s32 deleteFlag) {
    if (object != 0 && deleteFlag > 0) {
        operator delete(object);
    }
    return object;
}

// Teardown: unregister from the effect chain, release the +0x38 sub-object,
// run the model-specific cleanup pair (vtable 0x17C then 0x178) and reset
// the +0x70/+0x90/+0x94 words plus the +0x68 flag mask.
void cf::CfObjectModel::CfObject_releaseMoveTargets() {
    notifyDetach_((u8*)this);
    if (mSubObj38 != 0) {
        mSubObj38->resetFull();
        if (mSubObj38 != 0) {
            delete mSubObj38;
            mSubObj38 = 0;
        }
    }
    CfObjectModel_releaseModelList();  // vtable +0x17C
    CfObjectModel_releaseModelSub();  // vtable +0x178
    u32 flags = mFlags68;
    field_0x90 = 0;
    flags &= 0x40100000;
    field_0x94 = 0;
    this->mTarget70 = 0;
    mFlags68 = flags;
}

// Vtable +0x178 (Move calls it qualified as its base step).
void cf::CfObjectModel::CfObjectModel_releaseModelSub() {
    if (mSubObj98 != 0) {
        Scn_IsAnimActiveOrNull((CScnItemModel*)mSubObj98);
        mSubObj98 = 0;
    }
}

void cf::CfObjectModel::CfObjectModel_releaseModelList() {}

extern "C" void CfModel_ReleaseAll(cf::CfObjectModel* self) {
    self->CfObjectModel_releaseModelList();  // vtable +0x17C
    self->CfObjectModel_releaseModelSub();  // vtable +0x178
    self->field_0x90 = 0;
    self->field_0x94 = 0;
}

// Replaces the +0x38 driver impl: reset and delete the old one, store the
// new one, bind it to this object and initialise it. Retail symbol is Fv even though the body reads the
// new object from r4 - forced-name form.
void CfObject_notifyEventDone__Q22cf13CfObjectModelFv(cf::CfObjectModel* self, cf::CfObjectImpl* newObj) {
    if (self->mSubObj38 != 0) {
        self->mSubObj38->resetFull();
    }
    if (self->mSubObj38 != 0) {
        delete self->mSubObj38;
        self->mSubObj38 = 0;
    }
    self->mSubObj38 = newObj;
    if (newObj != 0) {
        newObj->bindDriver(self);
        self->mSubObj38->initFields();
    }
}

// Retail returns a flag word even though the base header declares the slot
// void; the mangled name is written verbatim (MWCC does not mangle global
// functions) so vtable references still resolve to this symbol. The word at
// +0x70 (first field of the derived layout) selects the flag via its top 5
// bits; unk64's low 16 bits are the fallback/default value.
u32 cf::CfObject::CfObject_readKindFlagWord() {
    u32 word70 = *(u32*)((u8*)this + 0x70);  // first field of the derived layout
    u32 result = this->unk64 & 0xFFFF;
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
u32 cf::CfObjectModel::CfObject_readKindFlagWord() {
    struct Object70 {
        u8 _pad00[0x70];
        u32 field_70;  // 0x70
    };
    Object70* obj = (Object70*)this;
    u32 result = this->unk64 & 0xFFFF;
    u32 word = obj->field_70;
    void* p = this->CfObjectModel_getModelName();  // vtable +0x180
    if (p != 0) {
        u32 q = Tok_ParseFile(reinterpret_cast<const char*>(p));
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

// Call the cf-chain vtable slot +0x14C (retail CfObject_readKindFlagWord
// returns a flag word) and return bit 1 of it.
u32 CfObj_KindBit1(cf::CfObject* obj) {
    return (obj->CfObject_readKindFlagWord() >> 1) & 1;
}

// Same as CfObj_KindBit1 but returns bit 2 of the flag word.
u32 CfObj_KindBit2(cf::CfObject* obj) {
    return (obj->CfObject_readKindFlagWord() >> 2) & 1;
}

// Same as CfObj_KindBit1 but returns bit 3 of the flag word.
u32 CfObj_KindBit3(cf::CfObject* obj) {
    return (obj->CfObject_readKindFlagWord() >> 3) & 1;
}

// Call the cf-chain vtable slot +0x14C and return bit 7 of the flag word.
u32 CfObj_KindBit7(cf::CfObject* obj) {
    return (obj->CfObject_readKindFlagWord() >> 7) & 1;
}

// Copies the vector into the sub-object transform's position and refreshes
// it, then mirrors the vector into this object's +0x3C position (retail
// symbol is Fv even though the body reads r4).
void cf::CfObjectModel::CfObject_setMoveTargetVec(const ml::CVec3* vec) {
    if (this->mSubObj98 != 0) {
        ml::CAttrTransform* transform = static_cast<ml::CAttrTransform*>(simGetLeafActData(this->mSubObj98));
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
void cf::CfObjectModel::CfObject_syncMoveTarget(const ml::CVec3* vec) {
    if (this->mSubObj98 != 0) {
        ml::CAttrTransform* transform = static_cast<ml::CAttrTransform*>(simGetLeafActData(this->mSubObj98));
        transform->mPos = *vec;
        transform->update();
    }
    this->mPos = *vec;
}

// Collision/ground-query helpers used by UnkVirtualFunc25 below (retail ABI:
// ScnRes_VertRayForward_E398 takes four GPR args plus two FP args; VecMath_GroundProbeDown takes a
// probe vector, result vector, filter word and two floats).
// ScnRes_VertRayForward_E398/BE4B4/BE4E0 come from CActParamAnim.hpp (retail ABI: four
// GPR args plus two FP args on the probe).
extern "C" int VecMath_GroundProbeDown(ml::CVec3* pos, ml::CVec3* out, int filter,
                             float f, float g);

// Base ground-snap entry point. Retail symbol is Fv (the base header declares
// slot +0xB4 parameter-less) but the body consumes the caller's r4/f1 as
// (position, scale). Selects a collision filter word from bits 30/29 of
// +0x64, probes downward from the position, optionally re-probes from a
// lifted point, and finally dispatches vtable slot +0x9C with the probed
// position still live in r4.
extern "C" void CfObject_snapMoveTarget__Q22cf8CfObjectFPQ22ml5CVec3f(
    cf::CfObject* self, ml::CVec3* pos, float scale) {
    ml::CVec3 probe;
    ml::CVec3 hitPos;
    ml::CVec3 normal;
    ml::CVec3 lifted;

    u32 flags = self->unk64;
    // Filter word: default mid variant; bit30 SET picks the narrow one
    // (retail pairs 0x4a05 with the taken path: the beq at +0x38 falls
    // through to the li, and the final beq takes the if-path for the same
    // bit). Bit29 (when bit30 clear) picks the wide one. Each unk64 bit
    // test is normalized through the double-cntlzw booleanize idiom (retail
    // booleanizes twice).
    u32 filter = 0x44a09;
    if ((((u32)__cntlzw((u32)__cntlzw(flags & 0x2) >> 5)) >> 5) != 0) {
        filter = 0x4a05;
    } else if ((((u32)__cntlzw((u32)__cntlzw(flags & 0x4) >> 5)) >> 5) != 0) {
        filter = 0x44a11;
    }

    if ((((u32)__cntlzw((u32)__cntlzw(flags & 0x2) >> 5)) >> 5) != 0) {
        VecMath_GroundProbeDown(pos, &probe, filter, scale, 0.0f);

        // Probe down from the hit point...
        int found = ScnRes_VertRayForward_E398(&probe, 0, 0x40000, 0, -0.5f,
                                  0.7071f);
        if (found != 0) {
            ScnRes_CopyEntryHead(&hitPos, 0);
            ScnRes_CopyEntryMid(&normal, 0);
            // ...then re-probe from a lifted copy of the hit point.
            ml::CVec3 offset(0.0f, 0.19f, 0.0f);
            ml::CVec3 sum = probe + offset;
            lifted.set(sum);
            if (ScnRes_VertRayForward_E398(&lifted, 0x44a05, 0, 0, -1.3900001f,
                              0.7071f)) {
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
    self->CfObject_setMoveTargetVec(&probe);
}

// Retail symbol is Fv (no params) but the body consumes two floats in f1/f2 -
// forced-name form; packs them with a constant into a stack vector and calls
// the cf-chain vtable slot +0xB4 (CfObject_snapMoveTarget, hidden args).
void cf::CfObjectModel::CfObject_setPosXZ(float a, float b) {
    float arr[3];
    arr[1] = 0.5f;
    arr[0] = a;
    arr[2] = b;
    this->CfObject_snapMoveTarget(reinterpret_cast<ml::CVec3*>(arr), 1000.0f);
}

// Return a pointer-typed word: the sub-object's derived value +0xB8, or
// this +0x3C when there is no sub-object.
ml::CVec3* cf::CfObjectModel::CfObject_getPosVector() {
    if (mSubObj98 != 0) {
        return reinterpret_cast<ml::CVec3*>(reinterpret_cast<uintptr_t>(simGetLeafActData(mSubObj98)) + 0xB8);
    }
    return reinterpret_cast<ml::CVec3*>(reinterpret_cast<uintptr_t>(this) + 0x3C);
}

void* cf::CfObjectModel::CfObject_getPosTriple() { cf::CfObjectModelSub98* p = this->mSubObj98; if (p != 0) { return &p->mPos310; } return &this->mPos; }

// Copies the vector into the sub-object transform's rotation and refreshes
// it, then mirrors the vector into this object's +0x48 position (retail
// symbol is Fv even though the body reads r4). The +0x48..+0x53 region is
// exposed by the base header as _pad48/mField4C/_pad50, so the vector write
// goes through a local overlay.
struct ModelVec48 {
    u8 _pad00[0x48];
    ml::CVec3 mVec48;  // 0x48-0x53
};
void cf::CfObjectModel::CfObject_setRotVec(const ml::CVec3* vec) {
    if (this->mSubObj98 != 0) {
        ml::CAttrTransform* transform = static_cast<ml::CAttrTransform*>(simGetLeafActData(this->mSubObj98));
        transform->mRot = *vec;
        transform->update();
    }
    reinterpret_cast<ModelVec48*>(this)->mVec48 = *vec;
}

void* cf::CfObjectModel::CfObject_getField48() {
    if (mSubObj98) {
        return reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(simGetLeafActData(mSubObj98)) + 0xC4);
    } else {
        return &mField48;
    }
}

// Stores the value into the sub-object transform's rotation-Y and refreshes
// it, then stores it at +0x4C (retail symbol is Fv even though the body
// reads f1).
void cf::CfObjectModel::CfObject_setMoveHeadAngle(float value) {
    if (this->mSubObj98 != 0) {
        ml::CAttrTransform* transform = static_cast<ml::CAttrTransform*>(simGetLeafActData(this->mSubObj98));
        transform->mRot.y = value;
        transform->update();
    }
    this->mField4C = value;
}

float cf::CfObjectModel::CfObject_getMoveHeadAngle() {
    void* ptr = this->mSubObj98;
    if (ptr != 0) {
        void* result = simGetLeafActData(ptr);
        return static_cast<ml::CAttrTransform*>(result)->mPrevRot.y;
    } else {
        return this->mField4C;
    }
}

void cf::CfObjectModel::CfObject_syncMoveHead(float f) {
    // Degrees -> radians, then tail-call the virtual
    // CfObject_setMoveHeadAngle (vtable+0xC4) with the scaled value.
    this->CfObject_setMoveHeadAngle(f * ml::deg2rad);
}

// Scale the CfObject_getMoveHeadAngle result by the global scale factor.
float cf::CfObjectModel::CfObject_getScaledAngle() {
    float value = CfObject_getMoveHeadAngle();
    return value * ml::rad2deg;
}

void cf::CfObjectModel::CfObject_setObjScale(float f) {
    cf::CfObjectModelSub98* p = this->mSubObj98;
    if (p != 0) {
        p->mScale304.x = f;
        p->mScale304.y = f;
        p->mScale304.z = f;
    }
    this->mFloat60 = f;
}

float cf::CfObjectModel::CfObject_getObjScale() { return this->mFloat60; }

// Returns bit 4 of the sub-object's +0x7A4 flag word (0 when no sub-object).
extern "C" u32 CfModel_GetEffOwner(cf::CfObjectModel* self) {
    cf::CfObjectModelSub98* sub = self->mSubObj98;
    if (sub != 0) {
        // Retail dispatches to the sub-object's vtable slot +0xA8 and returns
        // its value; Nw4r owner is scnImN4GetEffAct (getEffectActOwner alias).
        return reinterpret_cast<CScnItemModel*>(sub)->getEffectActOwner();
    }
    return 0;
}

// Height difference between the two positions the sub-object helper computes;
// a fixed fallback constant when there is no sub-object.
// const self (forced-name free function): MWCC hoists the mSubObj98 load
// (lwz r3,0x98(r3)) above the LR save (stw r0,0x24(r1)) -- the load-hoist
// family lever (CfObjectMove_queryNpcAdvance / CScnEffectActNw4r getters);
// a non-const member emits stw-then-lwz (2 structural).
float cf::CfObjectModel::CfObject_getHeightDiff() const {
    if (this->mSubObj98 == 0) {
        return 0.0f;
    }
    CfObjectModelVec3 outA, outB;
    TexMan_GetDefaultXf_0A44(this->mSubObj98, &outA, &outB);
    return outB.y - outA.y;
}

// Looks up a named node in the model resource and returns the matching
// per-node matrix slot (nw4r::g3d::ScnMdlSimple::GetWldMtxArray indexed by
// the node mtx id). Retail symbol is Fv but the body reads the
// node name from r4 - forced-name form.
void* cf::CfObjectModel::CfObject_findNodeMatrix(const char* name) const {
    cf::CfObjectModelSub98* sub = this->mSubObj98;
    if (sub == 0) {
        return 0;
    }
    nw4r::g3d::ResMdl resMdl(sub->field_146C);
    nw4r::g3d::ScnMdlSimple* table = sub->field_147C;
    nw4r::g3d::ResNode node = resMdl.GetResNode(name);
    if (node.ptr() == 0) {
        return 0;
    }
    // Dead-but-present assert on the same validity check: MWCC reuses the
    // outer compare's cr0 flag for both branches.
    return table->GetWldMtxArray()[node.GetMtxID()];
}

// Same node-matrix lookup as CfObject_findNodeMatrix but by node index
// (retail symbol is Fv even though the body reads the index from r4).
void* cf::CfObjectModel::CfObject_getIndexedNodeMatrix(u32 idx) const {
    cf::CfObjectModelSub98* sub = this->mSubObj98;
    if (sub == 0) {
        return 0;
    }
    nw4r::g3d::ResMdl resMdl(sub->field_146C);
    nw4r::g3d::ScnMdlSimple* table = sub->field_147C;
    nw4r::g3d::ResNode node = resMdl.GetResNode(idx);
    if (node.ptr() == 0) {
        return 0;
    }
    return table->GetWldMtxArray()[node.GetMtxID()];
}

// Return the sub-object's +0x14AC word when a sub-object exists and its
// +0x7A4 0x40000000 flag is set, else 0. The retail symbol is Fv with a
// value return, so the exact mangled name is written verbatim.
u32 cf::CfObjectModel::CfObject_getSubPosWord() {
    cf::CfObjectModelSub98* sub = this->mSubObj98;
    u32 flag = (sub != 0) && ((sub->field_7A4 & 0x40000000) != 0);
    if (flag != 0) {
        return sub->field_14AC;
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
void* cf::CfObjectModel::CfObject_getPosSample(int arg) const {
    cf::CfObjectModelSub98* sub = this->mSubObj98;
    if (sub == 0) {
        return 0;
    }
    CScnEffectActNw4r* acts = reinterpret_cast<CScnEffectActNw4r*>(
        reinterpret_cast<CScnItemModel*>(sub)->getEffectActOwner());
    return acts->EffectActNw4rFindActById((u32)arg);
}

// Returns this+0x10 when the vtable+0x44 flag is set, else the vtable+0x180
// (CfObjectModel_getModelName) result. Retail symbol is UnkVirtualFunc2.
void* cf::CfObjectModel::CObjectParam_getParamPtr() {
    if (this->CObjectParam_hasObjectName() != 0) {
        return this->mObjName;
    }
    return this->CfObjectModel_getModelName();
}

// Return the sub-object's vtable+0x18 result, or a static null placeholder
// when there is no sub-object (retail tail-calls the sub-object's slot).
void* cf::CfObjectModel::CfObjectModel_getModelName() {
    if (this->mSubObj98 != 0) {
        return (void*)reinterpret_cast<CScnItemModel*>(this->mSubObj98)->getModelNameStr();
    }
    return lbl_eu_804FC548;
}

// If the sub-object's +0x7A4 bit-1 flag differs from the requested flag,
// forward (sub, flag) to the model visibility helper as a tail call.
void CfModel_SyncVisFlag(cf::CfObjectModel* self, u32 flag) {
    cf::CfObjectModelSub98* sub = self->mSubObj98;
    if (sub != 0 && ((sub->field_7A4 >> 1) & 1) != flag) {
        simSetFlag2OnTree((CScnItemModel*)sub, flag);
    }
}

// Sets/clears the +0x68 0x00100000 flag, then forwards (sub, flag) to the
// model visibility helper as a tail call when the sub-object's +0x7A4 bit-1
// flag differs (retail symbol is Fv even though the body reads r4).
void cf::CfObjectModel::setPointEnabled(int flag) {
    if (flag != 0) {
        this->mFlags68 |= 0x00100000;
    } else {
        this->mFlags68 &= ~0x00100000;
    }
    cf::CfObjectModelSub98* sub = this->mSubObj98;
    if (sub != 0 && ((sub->field_7A4 >> 1) & 1) != flag) {
        simSetFlag2OnTree((CScnItemModel*)sub, flag);
    }
}

// Sets/clears the +0x68 0x00400000 flag, then, when a sub-object exists and
// its +0x7A4 bit-1 flag differs from (flag && bit-20 of the updated +0x68
// word), forwards (sub, cond) to the model visibility helper as a tail call
// (retail symbol is Fv even though the body reads r4). bit20 is extracted
// unconditionally (retail computes it before the sub-object null check), and
// cond is materialized twice (once for the compare, once for the call arg).
void cf::CfObjectModel::CfObject_setVisibleFlag(int flag) {
    if (flag != 0) {
        this->mFlags68 |= 0x00400000;
    } else {
        this->mFlags68 &= ~0x00400000;
    }
    int bit20 = (this->mFlags68 >> 20) & 1;
    cf::CfObjectModelSub98* sub = this->mSubObj98;
    if (sub != 0 && ((sub->field_7A4 >> 1) & 1) != ((flag != 0) && (bit20 != 0))) {
        simSetFlag2OnTree((CScnItemModel*)sub, (flag != 0) && (bit20 != 0));
    }
}

// Store the value at +0xA0, then forward it (as a tail call) to the
// sub-object's vtable slot +0x48 when a sub-object is present. The retail
// symbol is Fv (no params) even though the function reads f1, so the exact
// mangled name is written verbatim (MWCC emits names containing __ as-is).
void cf::CfObjectModel::CfObject_syncModelRate(float value) {
    cf::CfObjectModelSub98* sub = this->mSubObj98;
    this->field_A0 = value;
    if (sub == 0) {
        return;
    }
    reinterpret_cast<CScnItemModel*>(sub)->setModelFloatRate(value);
}

void cf::CfObjectModel::CfObject_setProgressHigh(float val) { mMoveRates.x = val; }

void cf::CfObjectModel::CfObjectModel_setModelFloatA8(float val) { mMoveRates.y = val; }

void cf::CfObjectModel::CfObjectModel_setModelRate(float val) { mMoveRates.z = val; }

// Retail symbol is Fv (no params) but the body reads r4 and forwards it to
// the sub-object's vtable slot +0x6C; written with the verbatim mangled
// name. The sub-object is read fresh from +0x98 for each call (retail
// reloads it after the simSetFlags7A8_12 call).
void cf::CfObjectModel::CfObjectModel_aimAtPosition(const ml::CVec3* pos) {
    if (this->mSubObj98 != 0) {
        simSetFlags7A8_12(this->mSubObj98, 1, this->field_BD);
        reinterpret_cast<CScnItemModel*>(this->mSubObj98)->setModelFlag6C((u32)pos);
    }
}

// Retail symbol is Fv (no params) but the body reads r4/r5; written with the
// verbatim mangled name. Copies another object's named node position into
// this object via the sub-object, remembering the source and name.
void cf::CfObjectModel::CfObjectModel_bindModelTo(cf::CfObject* other, const char* name) {
    // Hoisted: retail caches the name in r31 first (prologue or r31,r5),
    // then other in r30 and this in r29.
    const char* target = name;
    if (((cf::CfObjectModel*)this)->field_BC == 0) {
        ((cf::CfObjectModel*)this)->field_B4 = 0;
        ((cf::CfObjectModel*)this)->field_B8 = 0;
        ((cf::CfObjectModel*)this)->field_BD = 1;
    }
    if (((cf::CfObjectModel*)this)->mSubObj98 == 0) {
        return;
    }
    if (other != 0) {
        // Two separate null checks (retail beq's straight to the epilogue
        // for each; an || pair emits an extra branch).
        if (((cf::CfObjectModel*)other)->mSubObj98 == 0) {
            return;
        }
        if (name == 0) {
            return;
        }

        // Resolve the name through the source object; fall back to the retail
        // placeholder label (+1) when the lookup reports failure. The lookup
        // takes the cached target (r31), not the incoming r5.
        if (static_cast<cf::CfObject*>(other)->CfObject_findNodeMatrix(target) == nullptr) {
            target = reinterpret_cast<const char*>(&lbl_eu_804FC548[1]);
        }

        ml::CVec3 pos;
        cf::CfObjectModelSub98* srcSub = ((cf::CfObjectModel*)other)->mSubObj98;
        if (srcSub != 0) {
            float* mtx = (float*)reinterpret_cast<CScnItemModel*>(srcSub)->getNamedNodeMtx(target);
            pos = ml::CVec3(mtx[3], mtx[7], mtx[11]);
        } else {
            pos = zero__Q22ml5CVec3;
        }
        ((cf::CfObjectModel*)this)->CfObjectModel_aimAtPosition(&pos);
        ((cf::CfObjectModel*)this)->field_B4 = (cf::CfObjectModel*)other;
        ((cf::CfObjectModel*)this)->field_B8 = target;
        return;
    }
    // Release the current binding when inactive.
    if (((cf::CfObjectModel*)this)->field_BC == 0) {
        simSetFlags7A8_12(((cf::CfObjectModel*)this)->mSubObj98, 0, 1);
    }
}

void cf::CfObjectModel::CfObjectModel_snapToBone(cf::CfObject* other, const char* name) {
    // Store (other != 0) at field_BC, then tail-call the virtual
    // CfObjectModel_bindModelTo (vtable+0x1AC; UnkVirtualFunc14 is the Fv alias)
    // with the same args.
    this->field_BC = (u8)(other != nullptr);
    this->CfObjectModel_bindModelTo(other, name);
}

u32 CfModel_GetFlag7A8(cf::CfObjectModel* self) {
    // Return bit 0 of the sub-object's +0x7A8 flag word (0 when no sub-object).
    cf::CfObjectModelSub98* sub = self->mSubObj98;
    if (sub != 0) {
        return sub->field_7A8 & 1;
    }
    return 0;
}

u32 cf::CfObjectModel::CfObject_isVisibleFlag() {
    // Return bit 1 of the sub-object's +0x7A4 flag word (0 when no sub-object).
    cf::CfObjectModelSub98* sub = this->mSubObj98;
    if (sub != 0) {
        return (sub->field_7A4 >> 1) & 1;
    }
    return 0;
}

// Returns 1 when a sub-object exists with its +0x7A4 bit-1 set and the
// vtable +0x16C result is below the low constant while the vtable +0x174
// result is above the high constant (0 otherwise). The vtable slots return
// floats in retail though the base header declares them void, so they are
// reached through the real CfObject_getProgressLow/High virtuals. The
// sub-object check reproduces the retail's redundant second li r31,0.
int cf::CfObjectModel::CfObject_UnkVirtualFunc68(const ml::CVec3* vec) {
    (void)vec;
    int result = 0;
    cf::CfObjectModelSub98* sub = this->mSubObj98;
    if (sub != 0) {
        result = 0;
        if ((sub->field_7A4 & 0x2) != 0) {
            if (this->CfObject_getProgressLow() < 1.0f &&
                this->CfObject_getProgressHigh() > 0.0f) {
                result = 1;
            }
        }
    }
    return result;
}

// Refreshes the sub-object's vtable +0x98 slot, then fills a stack vector
// with the global position constant and forwards it (with 0 flags) to the
// sub-object's vtable +0x90 slot. mSubObj98 is read fresh for each call
// (retail reloads +0x98 after the first bctrl).
extern "C" void CfModel_NotifyReady(cf::CfObjectModel* self) {
    if (self->mSubObj98 != 0) {
        reinterpret_cast<CScnItemModel*>(self->mSubObj98)->notifyModelReady();
        float vec[3];
        vec[0] = 1.0f;
        vec[1] = 1.0f;
        vec[2] = 1.0f;
        reinterpret_cast<CScnItemModel*>(self->mSubObj98)->probeModelVec(vec, 0);
    }
}

// Tail-call the sub-object's vtable slot 0x8C (CfObject_getMoveSpeedRate
// in the base vtable layout); the 2nd argument rides along untouched in r4.
extern "C" void CfModel_GetSpeedRate(cf::CfObjectModel* self, f32* vec) {
    if (self->mSubObj98 != 0) {
        ((cf::CfObject*)self->mSubObj98)->CfObject_getMoveSpeedRate();
    }
}

// Return bit 4 of the sub-object's +0x7A4 flag word (0 when no sub-object).
// Free-function form keeps the Unk Fv linker name the hand-built vtables
// reference; the header virtual is CfObjectModel_getSubFlag04 (Wave-60).
u32 cf::CfObjectModel::CfObjectModel_getSubFlag04() {
    if (this->mSubObj98 != 0) {
        return (this->mSubObj98->field_7A4 >> 4) & 1;
    }
    return 0;
}

// Forwards the caller's (pos, scale) to the sub-object's vtable slot +0xB4
// (CfObject_snapMoveTarget) as a tail call: retail leaves r4/f1 live with
// no setup (bctr, 0x20 bytes), so this slot really takes (pos, scale) even
// though the Fv linker name claims no params. Free-function form (same as
// CfObject_getPosSample/70/72 below): the vtable's bare-Fv reference
// resolves to this definition; the widened member decl in the header serves
// call-site codegen only.
void cf::CfObjectModel::CfObjectModel_snapSubTarget(ml::CVec3* pos, float scale) {
    if (this->mSubObj98 != 0) {
        // Sub-object is itself a CfObject; forward r4/f1 untouched.
        cf::CfObject* sub = reinterpret_cast<cf::CfObject*>(this->mSubObj98);
        sub->CfObject_snapMoveTarget(pos, scale);
    }
}

// Installs a new sub-object, then reattaches the old +0xC0 target through
// the effect-manager helper when both exist (the helper receives the new
// sub-object's vtable +0xA8 value), and finally clears +0xC0. The inner
// arg != 0 re-check is redundant but present in retail (MWCC reuses the
// cr1 flag from the entry compare). The +0xC0 word sits past the header's
// declared CfObjectModel end (0xBD), so it is accessed through a local
// overlay struct (CfObjectMap/CfObjectMove derive from CfObjectModel, so
// the shared class layout must not grow).
void CfModel_InstallSub(cf::CfObjectModel* self, cf::CfObjectModelSub98* arg) {
    struct ModelC0 {
        u8 _pad00[0xC0];
        void* field_C0;  // 0xC0
    };
    ModelC0* obj = reinterpret_cast<ModelC0*>(self);
    self->mSubObj98 = arg;
    if (arg != 0 && obj->field_C0 != 0) {
        u32 v = (arg != 0) ? reinterpret_cast<CScnItemModel*>(arg)->getEffectActOwner() : 0;
        reattachTrg__(obj->field_C0, reinterpret_cast<void*>(v));
    }
    obj->field_C0 = 0;
}

// When the sub-object's vtable +0xA8 value is non-zero and the +0xC0 target
// word is empty, re-query the +0xA8 value (sub-object read fresh), install it
// at +0xC0 and notify the effect reattachment helper. The `c0 == v` re-check
// is dead (c0 is 0 there) but present in retail.
extern "C" void CfModel_ReattachTrg(cf::CfObjectModel* self) {
    struct ModelC0 {
        u8 _pad00[0xC0];
        void* field_C0;  // 0xC0
    };
    ModelC0* obj = reinterpret_cast<ModelC0*>(self);
    cf::CfObjectModelSub98* sub = self->mSubObj98;
    u32 v = (sub != 0) ? reinterpret_cast<CScnItemModel*>(sub)->getEffectActOwner() : 0;
    if (v != 0) {
        u32 c0 = reinterpret_cast<u32>(obj->field_C0);
        if (c0 == 0 && c0 != v) {
            cf::CfObjectModelSub98* sub2 = self->mSubObj98;
            u32 v2 = (sub2 != 0) ? reinterpret_cast<CScnItemModel*>(sub2)->getEffectActOwner() : 0;
            obj->field_C0 = reinterpret_cast<void*>(v2);
            detachTrgPrt_(reinterpret_cast<u8*>(v2));
        }
    }
}

void* cf::CfObjectModel::CfObjectModel_checkTargetNode(void* arg) { return 0; }

void cf::CfObject::CfObject_setPosXZ(float a, float b) {
    // CfObject's first out-of-line virtual in retail (the rest of the slots
    // before it are in-class inline), so retail emits the CfObject vtable here.
    float c = 0.0f;
    mPos.x = a;
    mPos.z = b;
    mPos.y = c;
}

extern "C" void CfModel_UpdateBdat() {
    lookupExwpTag();
}

extern "C" const char* CfModel_GetBdatString(u16 index) {
    return cf::CfBdat::getBdatStringEntry(index);
}

// Return the object when any of the +0x64 flag bits (2, 4, 8, 0x80, 0x100)
// is set, else 0 (retail reads cf::CfObject::unk64). The null check and the
// last flag check share the retail return-0 tail (both beq the same block).
// Return the object when any of the +0x64 flag bits (2, 4, 8, 0x80, 0x100)
// is set, else 0 (retail reads cf::CfObject::unk64). Goto-gate shape: the
// null check and the last flag test both branch to the shared return-0 tail
// (retail: two beq to the same block; plain early returns give bclr/duplicated
// tails).
extern "C" cf::CfObject* func_800BBC0C(cf::CfObject* self) {
    u32 flags;
    if (self == 0) goto ret0;
    flags = self->unk64;
    if ((flags & 0x2) != 0) goto found;
    if ((flags & 0x4) != 0) goto found;
    if ((flags & 0x8) != 0) goto found;
    if ((flags & 0x80) != 0) goto found;
    if ((flags & 0x100) != 0) goto found;
    goto ret0;
found:
    return self;
ret0:
    return 0;
}


// Typified retail data (replaces the old generated byte blobs). Layout from
// build/us/asm/kyoshin/cf/object/CfObjectModel.s.
// .rodata 0x8: null-prefixed "move" name; element [1] is read as the node
// name string by CfObjectModel_UnkVirtualFunc7 (retail lbl_eu_804FC548).
__declspec(section ".rodata") __attribute__((aligned(8))) u8 lbl_eu_804FC548[0x8] __attribute__((used)) = {
    0x00, 'm', 'o', 'v', 'e', 0x00, 0x00, 0x00
};
