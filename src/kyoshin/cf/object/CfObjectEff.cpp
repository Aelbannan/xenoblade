// Auto-scaffolded catalog TU for kyoshin/cf/object/CfObjectEff
// Replace stubs with high-level C/C++ during decomp.
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/cf/code_800F42AC.hpp"
#include "kyoshin/realtimeevt/CREvtEffect.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"

// Global camera-flag query (code_800F42AC.cpp; TU-local import).




namespace cf {

// Bank vtable prefix for the mFieldB0 object (owner: the CPcEffect07
// effect bank, lbl_eu_80664398). Retail table lbl_eu_80533744: RTTI at
// +0x00, 0 at +0x04, cf::CPcEffect07 dtor at +0x08, clearPcEffect at +0x0C.
// Tiny owner-named iface (same precedent as CfObjectModelSubB0): only the
// slots this TU dispatches through, with retail arity. The CPcEffect07
// header cannot be included in this TU (its loose extern "C" imports of this
// TU's bindPartnerO_/setTargetObj_/setChildB59__ clash with our defs).
struct CPcEffectBank {
    virtual ~CPcEffectBank();      // +0x08
    virtual void release(void* eff); // +0x0C - detach an effect object
                                     // (clears the caller's +0xB0 slot and
                                     // wipes its bank entry)
};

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

// cf::CfObject::CfObject_UnkVirtualFunc3 is inline (CfObject.hpp); its weak copy lands here.

// cf::CfObject::~CfObject is inline (CfObject.hpp); its weak copy lands here.

// cf::CfObject::CfObject_releaseMoveTargets is inline (CfObject.hpp); its weak copy lands here.

namespace cf {
int CfObjectEff::CfObject_initialize(CfObjectImpl* impl) {
    CfObject_setImpl(impl);
    return 1;
}
u32 CfObjectEff::hasChildEffs_() { return mChildEff != nullptr; }
void CfObjectEff::detachChildEf() {
    if (mChildEff != nullptr) {
        schedDetachChildSlot(mChildEff, static_cast<CScheduleChild*>(this));
        schedClearFlag15Update(mChildEff);
        mChildEff = nullptr;
    }
}
} // namespace cf

void cf::CfObjectModel::CfObjectModel_detachEffectSlot(void*) {}

namespace cf {
// Real member form of retail detachPrtnrA___Q22cf11CfObjectEffFv: its Fv
// suffix was an uneducated guess (the body consumes an object pointer).
// Detaches `obj` from either the 0x9C or 0xA0 slot when the active sub-object
// is set: tears the sub-object down, clears the slot and sets flag 0x40.
bool cf::CfObjectEff::detachPrtnrA_(u8* obj) {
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
void CfObjectEff::CfObject_UnkVirtualFunc7() {
    // Forwards to the driver impl's slot +0xA8 (tail virtual call).
    if (mSubObj38 != 0) {
        mSubObj38->noopA8();
    }
}
// Replaces the driver impl: delete the old one, then bind and initialise
// the new one.
void CfObjectEff::CfObject_setImpl(CfObjectImpl* impl) {
    if (mSubObj38 != 0) {
        delete mSubObj38;
        mSubObj38 = 0;
    }
    mSubObj38 = impl;
    if (impl != 0) {
        impl->bindDriver(this);
        mSubObj38->initFields();
    }
}
// Slot 0x158: effect enable flag (0x100000 in mFlags68).
void CfObjectEff::setPointEnabled(int flag) {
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
        mChildEff->flag400 = flag != 0;
    }
    if (flag)
        mFlagsA4 |= 0x1;
    else
        mFlagsA4 &= ~0x1;
}
} // namespace cf

extern "C" void setChildB59__(void* self, s8 val) {
    cf::CfObjectEff* obj = static_cast<cf::CfObjectEff*>(self);
    if (obj->mChildEff != nullptr)
        obj->mChildEff->unk59 = val;
}

extern "C" void setChildScl__(cf::CfObject* self, float first, float second) {
    cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(self);
    if (eff->mChildEff != nullptr)
        return schedSetStepIntervals(eff->mChildEff, first, second);
}

namespace cf {
void CfObjectEff::CfObject_pushRefreshValue(float v) {
    cf::CfObjectEffChild* child = mChildEff;
    if (child != nullptr) child->field_50 = v;
}
} // namespace cf

extern "C" void setChildF50G_(void* obj, float v) {
    cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(obj);
    cf::CfObjectEffChild* child = eff->mChildEff;
    if (child != nullptr) child->field_50 = v;
}

extern "C" void setChildV40__(void* obj, void* src) {
    cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(obj);
    cf::CfObjectEffChild* child = eff->mChildEff;
    if (child == nullptr) return;
    const u32* s = static_cast<const u32*>(src);
    child->unk40[0] = s[0];
    child->unk40[1] = s[1];
    child->unk40[2] = s[2];
    child->unk40[3] = s[3];
}

namespace cf {
// Slot 0x9C: position into the child effect and the object.
void CfObjectEff::CfObject_setMoveTargetVec(const ml::CVec3* vec) {
    cf::CfObjectEffChild* child = this->mChildEff;
    if (child != nullptr) {
        child->field_1C = *vec;
    }
    this->mPos = *vec;
}


} // namespace cf

// Slot 0xB4: ground-snap through the base implementation, then copy the
// position into the child.
void cf::CfObjectEff::CfObject_snapMoveTarget(const ml::CVec3* src, float scale) {
    this->CfObject::CfObject_snapMoveTarget(src, scale);
    cf::CfObjectEffChild* child = this->mChildEff;
    this->mFlags68 |= 0x100;
    // Early-return shape: the retail branch targets the shared epilogue.
    if (child == nullptr)
        return;
    child->field_1C = *src;
}

namespace cf {
// Slot 0xA0: snap to (x, 0.5, z).
void CfObjectEff::CfObject_setPosXZ(float a, float b) {
    float arr[3];
    arr[0] = a;
    arr[1] = 0.5f;
    arr[2] = b;
    this->CfObject_snapMoveTarget(reinterpret_cast<ml::CVec3*>(arr),
                                    1000.0f);
}

// Slot 0xBC: rotation into the child effect and the object.
void CfObjectEff::CfObject_setRotVec(const ml::CVec3* vec) {
    cf::CfObjectEffChild* child = this->mChildEff;
    if (child != nullptr) {
        child->mRot = *vec;
    }
    this->mRot = *vec;
}
void* CfObjectEff::CfObject_getField48() {
    if (mChildEff != nullptr)
        return &mChildEff->mRot;
    return &mRot;
}
// Slot 0xC4: rotation Y (child vector rebuilt with the new Y).
void CfObjectEff::CfObject_setMoveHeadAngle(float a) {
    cf::CfObjectEffChild* child = this->mChildEff;
    if (child != nullptr) {
        ml::CVec3 rot(child->mRot.x, a, child->mRot.z);
        child->mRot = rot;
    }
    this->mRot.y = a;
}
} // namespace cf

float cf::CfObjectEff::CfObject_getMoveHeadAngle() {
    if (mChildEff != nullptr) {
        return mChildEff->mRot.y;
    }
    return mRot.y;
}

namespace cf {
// Slot 0xD0: degrees -> slot 0xC4.
void CfObjectEff::CfObject_syncMoveHead(float value) {
    // Scale the value by the global factor, then dispatch through vtable
    // slot 0xC4 (CfObject_setMoveHeadAngle - float scale, matches the
    // retail occupant ACDFC(float) at that slot).
    this->CfObject_setMoveHeadAngle(value * ml::deg2rad);
}
float CfObjectEff::CfObject_getScaledAngle() {
    float result = CfObject_getMoveHeadAngle();
    return result * ml::rad2deg;
}
} // namespace cf

void cf::CfObjectEff::CfObject_setObjScale(float value) {
    if (!(this->mFlagsA4 & 0x4)) {
        cf::CfObjectEffChild* child = this->mChildEff;
        if (child != nullptr) {
            // Word-copy the float bits into the child's three 0x34 slots; the
            // local's address spills it to the stack (stfs/lwz/stw) like retail.
            cf::CfObjectEffVec3 v;
            v.x = value;
            v.y = value;
            v.z = value;
            child->unk34[0] = *reinterpret_cast<u32*>(&v.x);
            child->unk34[1] = *reinterpret_cast<u32*>(&v.y);
            child->unk34[2] = *reinterpret_cast<u32*>(&v.z);
        }
        this->mFloat60 = value;
    }
}

void setChild34Sc_(void* obj, const void* src) {
    cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(obj);
    if (eff->mFlagsA4 & 0x4) return;
    cf::CfObjectEffChild* child = eff->mChildEff;
    if (child != nullptr) {
        const u32* s = static_cast<const u32*>(src);
        child->unk34[0] = s[0];
        child->unk34[1] = s[1];
        child->unk34[2] = s[2];
    }
    float f = *static_cast<const float*>(src);
    static_cast<cf::CfObject*>(eff)->mFloat60 = f;
}

float cf::CfObjectEff::CfObject_getObjScale() {
    if (mChildEff != nullptr) {
        return reinterpret_cast<float&>(mChildEff->unk34[1]);
    }
    return static_cast<cf::CfObject*>(this)->mFloat60;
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
// CfModel_GetEffOwner (a lookup) before writing it to the child.
void bindPartnerO_(cf::CfObjectEff* eff, u8* object, u8* partner) {
    eff->mFieldAC = partner;
    eff->mField9C = object;
    if (eff->mChildEff != nullptr) {
        if (object != nullptr && partner == nullptr) {
            partner = static_cast<u8*>(CfModel_GetEffOwner(object));
        }
        eff->mChildEff->field_14 = partner;
    }
}
void setTargetObj_(cf::CfObjectEff* obj, u8* target) {
    if (obj->mChildEff != nullptr) {
        if (target != nullptr)
            obj->mChildEff->field_18 = static_cast<u8*>(CfModel_GetEffOwner(target));
        else
            obj->mChildEff->field_18 = nullptr;
    }
    obj->mFieldA0 = target;
}

void setChild5CFl_(char* obj, int flag) {
    cf::CfObjectEff* eff = reinterpret_cast<cf::CfObjectEff*>(obj);
    if (eff->mChildEff == nullptr) return;
    eff->mChildEff->unk5C = (flag != 0);
}

namespace cf {
void (CfObjectEff::*CfObjectEff::sUpdateFuncs[2])() = {
    &CfObjectEff::createEffect,
    &CfObjectEff::decCounterA6,
};

void CfObjectEff::createEffect() {
    // Gated by the game-manager flag; the effect type is packed in the top
    // 5 bits of mTarget70. The 0x10/0x11 types also require the source's +0xC
    // word to be clear, otherwise the whole update is skipped.
    if (cf::CfGameManager::getEffectFlagState() == 0) return;
    if (this->mFlags68 & 0x40) return;
    u32 type = this->mTarget70 >> 27;
    u8* source = nullptr;
    if (type == 0xe) {
        source = static_cast<u8*>(CfRes_getInstPtr224());
    } else if (type == 0xc) {
        source = static_cast<u8*>(CfRes_getInstPtr170());
    } else if (type == 0xf) {
        source = this->mFieldA8;
    } else if (type >= 0x10 && type <= 0x11) {
        source = this->mFieldA8;
        if (source != 0 &&
            reinterpret_cast<ResInfoEntry*>(source)->field_0x0C != 0) {
            return;
        }
    }
    if (source == 0) {
        this->mFlags68 |= 0x40;
        return;
    }
    bool valid = true;
    if (reinterpret_cast<ResInfoEntry*>(source)->field_0x2C->isInUse((ResInfoEntry*)source) == 0) {
        valid = false;
    }
    if (!valid) return;
    void* bdat = CfRes_findEntryById(source, this->mTarget70);
    if (bdat == 0) bdat = CfRes_findKypEntryA(source);
    if (bdat != 0 && gEffectSystem != 0) {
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
        void* mgr = this->mFieldBC;
        // One u32 slot is reused for the bound flag and later for the
        // mFieldA0 value; MWCC keeps the same callee-saved register for a
        // single variable across both live ranges, matching retail's r30.
        u32 work = this->mFlagsA4 & 1;
        if (mgr == 0) mgr = (void*)CfRes_getD80Flag();
        if (this->unk8C_3 != 0) {
            this->mChildEff = static_cast<cf::CfObjectEffChild*>(
                EffRoot_AddSchedReq(gEffectSystem, bdat, mgr, this->unk8C_3 - 1, work, 0));
        }
        this->mField98 = static_cast<u8*>(bdat);
        if (this->mChildEff != 0) {
            this->CfObject_setMoveTargetVec(
                &this->mPos);
            this->CfObject_setRotVec(&this->mRot);
            this->CfObject_setObjScale(this->mFloat60);
            // The child may have been torn down by the slot calls above;
            // retail re-checks it before each partner write. The partner and
            // source-object loads are hoisted above the guard so MWCC emits
            // them before the branch, matching retail's schedule.
            u8* partner = this->mFieldAC;
            u8* f9c = this->mField9C;
            if (this->mChildEff != 0) {
                if (f9c != 0 && partner == 0) {
                    partner = static_cast<u8*>(CfModel_GetEffOwner(f9c));
                }
                this->mChildEff->field_14 = partner;
            }
            work = reinterpret_cast<u32>(this->mFieldA0);
            if (this->mChildEff != 0) {
                if (work != 0) {
                    this->mChildEff->field_18 = static_cast<u8*>(CfModel_GetEffOwner(reinterpret_cast<void*>(work)));
                } else {
                    this->mChildEff->field_18 = 0;
                }
            }
            this->mFieldA0 = reinterpret_cast<u8*>(work);
            void* result = schedFindEntryByKey(this->mChildEff);
            this->CObjectParam_setObjectName(
                reinterpret_cast<const char*>(result));
            this->mFieldB4 = 1;
            schedAttachChildSlot(this->mChildEff, static_cast<CScheduleChild*>(this));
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


void CfObjectEff::CfObject_UnkVirtualFunc4() {
    // Dispatch through the ptmf table (0x18 bytes before the CfObjectEff
    // vtable) while the u16 counter at 0x8E stays below 2.
    if (field_0x8E < 2) {
        (this->*sUpdateFuncs[field_0x8E])();
    }
    if (mSubObj38 != nullptr) {
        mSubObj38->updateState();
    }
    if (mChildEff != nullptr) {
        // Sync the child's flag bit 14 (0x4000) with slot-0x160's status
        // word. That slot's occupant in the complete-object table is
        // CfObjectEff::checkStsFlag_ (no args); the shared decl carries a
        // defaulted vec arg for the CtrlNpc/Model callers, so this TU reaches
        // it through the same-arity CfObject_checkSubReady alias (virtual
        // dispatch to +0x160, identical to retail's bctrl). Retail leaves r4
        // live across both calls (no li); the alias's default nullptr arg
        // materializes li r4,0 here (+8 bytes, the whole split overage) -
        // a known non-pad residual until the slot's arity is split per TU.
        // `active` is materialized before the opaque virtual call, so MWCC
        // keeps the neg/or/srwi booleanize idiom and compares with xor.
        // Bitfield read converted to bool: MWCC emits the extrwi +
        // neg/or/srwi booleanize for this shape.
        bool flagSet = mChildEff->flag4000;
        int status = this->CfObject_checkSubReady();
        if (flagSet ^ status) {
            status = this->CfObject_checkSubReady();
            mChildEff->flag4000 = status;
        }
    }
    if (mFieldA0 != nullptr && lookupWorkAtAddr(mFieldA0) == 0) {
        mFieldA0 = nullptr;
        if (mChildEff != nullptr) {
            mChildEff->field_18 = nullptr;
        }
    }
}
int CfObjectEff::CfObject_UnkVirtualFunc68(const ml::CVec3* vec) {
    return ((mFlags68 >> 20) & 1);
}
} // namespace cf

// Chain node/mgr views for detachTrgPrt_: the manager returned by
// clearGimmickFlags holds a circular list whose sentinel lives at +0x4; each
// node's +0x8 is a CfObjectEff.
struct EffChainNode {
    EffChainNode* next;   // 0x00
    u32 field_04;         // 0x04
    u8* object;           // 0x08
};
struct EffChainMgr {
    u32 field_00;              // 0x00
    EffChainNode* sentinel;    // 0x04 - circular-list sentinel
};


// Iterates the effect chain, downcasting each node's CfObject to CfObjectEff
// and calling detachPrtnrA_ (slot 0x198) with it; the call's side effects
// are the point (both branches advance to the same node).
void notifyDetach_(u8* target) {
    // Static member called through the instance: getInstance() is still evaluated.
    EffChainMgr* mgr =
        static_cast<EffChainMgr*>(cf::CfGameManager::getInstance()->clearGimmickFlags());
    EffChainNode* node = mgr->sentinel->next;
    while (node != mgr->sentinel) {
        EffChainNode* next = node->next;
        cf::CfObjectEff* obj = dynamic_cast<cf::CfObjectEff*>(reinterpret_cast<cf::CfObject*>(node->object));
        if (obj->detachPrtnrA_(target) != 0) {
            node = next;
        } else {
            node = node->next;
        }
    }
}

void detachTrgPrt_(u8* arg) {
    if (arg == 0) return;
    // Static member called through the instance: getInstance() is still evaluated.
    EffChainMgr* mgr =
        static_cast<EffChainMgr*>(cf::CfGameManager::getInstance()->clearGimmickFlags());
    EffChainNode* node = mgr->sentinel->next;
    while (node != mgr->sentinel) {
        cf::CfObjectEff* obj = reinterpret_cast<cf::CfObjectEff*>(node->object);
        if (obj->mChildEff != nullptr) {
            if (obj->mChildEff->field_14 == arg) {
                obj->mChildEff->field_14 = nullptr;
                obj->mFieldB8 = arg;
            }
        } else {
            if (obj->mFieldAC == arg) {
                obj->mFieldAC = nullptr;
                obj->mFieldB8 = arg;
            }
        }
        node = node->next;
    }
}
// Reattaches a detached target: walks the effect chain and restores `arg1`
// into either the child's partner slot or the owner's 0xAC slot wherever
// `arg0` was parked in the 0xB8 detached-target slot, then clears 0xB8.
extern "C" void reattachTrg__(void* arg0, void* arg1) {
    if (arg0 == 0) return;
    // Static member called through the instance: getInstance() is still evaluated.
    EffChainMgr* mgr =
        static_cast<EffChainMgr*>(cf::CfGameManager::getInstance()->clearGimmickFlags());
    EffChainNode* node = mgr->sentinel->next;
    while (node != mgr->sentinel) {
        cf::CfObjectEff* obj = reinterpret_cast<cf::CfObjectEff*>(node->object);
        if (obj->mChildEff != nullptr) {
            if (obj->mFieldB8 == arg0) {
                obj->mChildEff->field_14 = static_cast<u8*>(arg1);
                obj->mFieldB8 = nullptr;
            }
        } else {
            if (obj->mFieldB8 == arg0) {
                obj->mFieldAC = static_cast<u8*>(arg1);
                obj->mFieldB8 = nullptr;
            }
        }
        node = node->next;
    }
}

namespace cf {
// Eff's appended virtual at vtable +0x18C (retail 0x800ADF58).
// Release path: detaches the child effect, clears the 0xB0 object, pokes the
// 0x9C/0xA0 objects' slot-0x1BC (gated by the arg's 0x14 validity word and
// the live-object check), then drops the child and sets flag 0x40.
void cf::CfObjectEff::OnScheduleDelete(CSchedule* arg) {
    schedDetachChildSlot(this->mChildEff, static_cast<CScheduleChild*>(this));
    if (this->mFieldB0 != nullptr) {
        reinterpret_cast<cf::CPcEffectBank*>(this->mFieldB0)->release(this);
        this->mFieldB0 = nullptr;
    }
    if (this->mField9C != nullptr &&
        arg->field_0x14 != 0 &&
        lookupWorkAtAddr(this->mField9C) != 0) {
        reinterpret_cast<cf::CfObjectModel*>(this->mField9C)->CfObjectModel_detachEffectSlot(this);
    }
    if (this->mFieldA0 != nullptr && lookupWorkAtAddr(this->mFieldA0) != 0) {
        reinterpret_cast<cf::CfObjectModel*>(this->mFieldA0)->CfObjectModel_detachEffectSlot(this);
    }
    this->mChildEff = nullptr;
    u32 flags = this->mFlags68;
    this->mFlags68 = flags | 0x40;
}
CfObjectEff::~CfObjectEff() {
    // MWCC stores both vptrs, dispatches the slot-0x68 cleanup and inlines
    // ~CScheduleChild / ~CfObject plus the delete flag guard.
    this->CfObject_releaseMoveTargets();
}
// Real member form of retail testFlagA4_____Q22cf11CfObjectEffFv: its Fv
// suffix was an uneducated guess (the body consumes a u16 mask).
bool cf::CfObjectEff::testFlagA4___(u16 flags) {
    return (mFlagsA4 & flags) != 0;
}


} // namespace cf


// Container-of helper (retail symbol getEffOwner____FPv): obj points at a
// CfObject-family sub-object embedded at +0x3E9C inside its owner. Returns
// the owner when the +0x64 flag word has bit 4 set, else nullptr. The
// nested null guard returns `obj` (0 there) so MWCC tail-returns via
// `beqlr cr1`, matching retail.
void* getEffOwner__(void* obj) {
    if (obj != 0 && (static_cast<cf::CfObject*>(obj)->unk64 & 0x4) != 0) {
        if (obj == 0) return obj;
        return static_cast<u8*>(obj) - 0x3E9C;
    }
    return 0;
}

// Slot 0xA8: pure forward to slot 0x9C (r4 stays live -> bctr tail call).
void cf::CfObjectEff::CfObject_syncMoveTarget(const ml::CVec3* vec) {
    CfObject_setMoveTargetVec(vec);
}

// Slot 0xB8: pure forward to slot 0xB4 (r4/f1 stay live -> bctr tail call).
void cf::CfObjectEff::CfObject_applyMoveOffset(const ml::CVec3* pos, float scale) {
    CfObject_snapMoveTarget(pos, scale);
}

void cf::CfObjectEff::CfObject_applyMoveYaw(float deg) { CfObject_syncMoveHead(deg); }

void cf::CfObjectEff::CfObject_setMoveYaw(float value) { CfObject_setMoveHeadAngle(value); }


namespace cf {
void CfObjectEff::CfObject_releaseMoveTargets() {
    if (mFieldB0 != nullptr) {
        reinterpret_cast<cf::CPcEffectBank*>(mFieldB0)->release(this);
        mFieldB0 = nullptr;
    }
    if (mSubObj38 != nullptr) {
        mSubObj38->resetFull();
        if (mSubObj38 != nullptr) {
            delete mSubObj38;
            mSubObj38 = nullptr;
        }
    }
    if (hasChildEffs_() != 0) {
        if (mField9C != nullptr) {
            reinterpret_cast<cf::CfObjectModel*>(mField9C)->CfObjectModel_detachEffectSlot(this);
        }
        if (mFieldA0 != nullptr) {
            reinterpret_cast<cf::CfObjectModel*>(mFieldA0)->CfObjectModel_detachEffectSlot(this);
        }
        detachChildEf();
    }
    mTarget70 = 0;
    mFlags68 &= 0x40000000;
}
} // namespace cf

// absorb: split1 retail data sections
// generated from retail object bytes (reloc-zeroed)

