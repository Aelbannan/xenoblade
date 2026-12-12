// cf::CfObjectImplTbox - treasure-box object driver (state ticks, effect
// release, destructor; the destructor is the key function, so its vtable is
// emitted here).

// CfObjectMove.hpp redeclares cf::CfGameManager::getPlayer with extern "C",
// which conflicts with the static member declaration in CfGameManager.hpp
// (MWCC err 10505) when both headers land in one TU. Rename the stale
// declaration away for this TU only - nothing here calls it and the retail
// symbol is unaffected.
#define getPlayer__Q22cf13CfGameManagerFi getPlayer_staleDecl_CfObjectImplTbox
#include "kyoshin/cf/object/CfObjectMove.hpp"
#undef getPlayer__Q22cf13CfGameManagerFi

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cfsys/CfObjectImplTbox.hpp"
#include "libs/monolib/src/scn/CScn_8049603C.hpp" // Scn_QueryUnk80State (single owner decl)
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectEffSymbols.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"

// CfGameManager gate query (retail 0x8007F91C): use the canonical static
// member declaration from the owning header, not a TU-local free spelling.
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

#include <nw4r/math/math_types.h>

class CScn;

// createNpcActor/setChildV40__/bindPartnerO_/CfSoundMan_PlayLinkedParam: declared in
// CfObjectImplTbox.hpp with retail-accurate linkage. Scn_QueryUnk80State: single owner
// decl in libs/monolib/src/scn/CScn_8049603C.hpp.

// (No vtable helper structs: the position slots are real CfObject virtuals
// with retail arity - UVF23 at +0xAC returns the position vector, UVF19 at
// +0x9C takes it by const pointer - so both sites call this->method(...).)

// The bound driver seen as a CfObjectMove. Retail has one driver class
// behind mDriver; the views are not unified yet, so each use casts.
static inline cf::CfObjectMove* tboxDriver(cf::CfObjectImplMove* impl) {
    return (cf::CfObjectMove*)impl->mDriver;
}

cf::CfObjectImplTbox::StateFn cf::CfObjectImplTbox::sStateFuncs[2] = {
    &cf::CfObjectImplTbox::tickState0,
    &cf::CfObjectImplTbox::tickState1,
};

// Forward a new state to the attached child effect when it changed.
void cf::CfObjectImplTbox::syncChildState(s16 state) {
    if (mChild != nullptr) {
        if (mChildState != state) {
            setChildB59__(mChild, (s8)state);
            mChildState = state;
        }
    }
}

// State 0 handler: checks target data flags and either spawns a positional
// effect + sound, or creates a CfObjectEff attached to this controller.
void cf::CfObjectImplTbox::tickState0() {
    cf::CfObjectMove* obj = tboxDriver(this);
    if (obj->mTarget[0] == nullptr) {
        return;
    }
    UnkTargetData* target = (UnkTargetData*)obj->mTarget[0];

    // Branch 1: field_0x4EC has bit 1 (0x2) set
    if (target->field_0x4EC & 2) {
        mState++;

        // Only proceed if field_0x3C4 is below the threshold
        if (target->field_0x3C4 < 0.001f) {
            // Position-vector getter at CfObject vtable +0xAC (UVF23). The
            // static type is CfObject* so the call binds the real virtual
            // (CfObjectModel/CfObjectMove declare a non-virtual homonym).
            ml::CVec3* pos = static_cast<cf::CfObject*>(obj)->CfObject_getPosVector();

            obj = tboxDriver(this);
            if (obj != nullptr) {
                UnkTargetData* rtarget = (UnkTargetData*)obj->mTarget[0];
                int type = 46;   // 0x2e
                int mode = 217;  // 0xd9

                if (rtarget->field_0x3C4 > -4.0f ||
                    rtarget->field_0x4F8 < 0.9f) {
                    type = 45;   // 0x2d
                    mode = 216;  // 0xd8
                }

                cf::CfObjectEff* eff =
                    (cf::CfObjectEff*)cf::CfGameManager::createNpcActor(type);
                if (eff != nullptr) {
                    // Nudge the fetched position up by 0.01. ml::CVec3::add is
                    // { temp; VEC3Add(temp, lhs, rhs); out.set(temp); } - the ps
                    // result lands in a helper temp, then a scalar copy.
                    ml::CVec3 out;
                    ml::CVec3::add(out, *pos, ml::CVec3(0.0f, 0.01f, 0.0f));
                    // Position sink at CfObject vtable +0x9C (UVF19): position
                    // passed by const pointer.
                    eff->CfObject_setMoveTargetVec(&out);

                    // Load position from the +0x98 model (mSubObj98)
                    UnkPosContainer* posContainer =
                        (UnkPosContainer*)tboxDriver(this)->mSubObj98;
                    float posVec[4];
                    posVec[0] = posContainer->posX;
                    posVec[1] = posContainer->posY;
                    posVec[2] = posContainer->posZ;
                    posVec[3] = 1.0f; // 1.0
                    setChildV40__(eff, posVec);
                }

                // Play sound effect at the fetched position
                UnkCamObj* camObj = (UnkCamObj*)Scn_QueryUnk80State(gmScene);
                CfSoundMan_PlayLinkedParam(0, mode, (u32)(uintptr_t)pos, 1.0f - camObj->field_0xC,
                              30.0f);
            }
        }

        cf::CfObjectMove* obj = tboxDriver(this);
        if (obj->field_0x90 != 0) {
            target->field_0x504 = 0.1f; // 0.1
            target->field_0x50C = 0.4f; // 0.4
        }
    } else if (target->field_0xC & 2) {
        // Branch 2: field_0x4EC bit 1 not set, check field_0xC bit 1.
        if (!cf::CfGameManager::isTimerActive()) {
            if (mChild == nullptr) {
                cf::CfObjectEff* eff =
                    (cf::CfObjectEff*)cf::CfGameManager::createNpcActor(190); // 0xbe
                if (eff != nullptr) {
                    // The effect's owner is this impl's IObjectInfo base.
                    eff->mFieldB0 = (u8*)static_cast<IObjectInfo*>(this);

                    mChild = eff;
                    bindPartnerO_((cf::CfObjectEff*)eff, (u8*)tboxDriver(this), (u8*)0);

                    // +0xE0 getter returns +0x60 in f1; +0xDC setter stores it into eff+0x60.
                    eff->CfObject_setObjScale(tboxDriver(this)->CfObject_getObjScale());

                    if (mChild != nullptr && mChildState != 2) {
                        setChildB59__(mChild, 2);
                        mChildState = 2;
                    }

                    // Load position from the +0x98 model (mSubObj98)
                    UnkPosContainer* posContainer =
                        (UnkPosContainer*)tboxDriver(this)->mSubObj98;
                    float posVec[4];
                    posVec[0] = posContainer->posX;
                    posVec[1] = posContainer->posY;
                    posVec[2] = posContainer->posZ;
                    posVec[3] = 1.0f; // 1.0
                    setChildV40__(eff, posVec);
                }
            }
        }
    }
}

// State 1 handler: create and attach a CfObjectEff child when none exists.
void cf::CfObjectImplTbox::tickState1() {
    cf::CfObjectMove* obj = tboxDriver(this);
    if (obj->mTarget[0] == nullptr) {
        return;
    }

    if (cf::CfGameManager::isTimerActive()) {
        return;
    }

    if (mChild != nullptr) {
        return;
    }

    cf::CfObjectEff* eff =
        (cf::CfObjectEff*)cf::CfGameManager::createNpcActor(190); // 0xbe
    if (eff == nullptr) {
        return;
    }

    // The effect's owner is this impl's IObjectInfo base.
    eff->mFieldB0 = (u8*)static_cast<IObjectInfo*>(this);

    mChild = eff;
    bindPartnerO_((cf::CfObjectEff*)eff, (u8*)tboxDriver(this), (u8*)0);

    obj = tboxDriver(this);
    // +0xE0 getter returns +0x60 in f1; +0xDC setter stores it into eff+0x60.
    eff->CfObject_setObjScale(obj->CfObject_getObjScale());

    if (mChild != nullptr && mChildState != 2) {
        setChildB59__(mChild, 2);
        mChildState = 2;
    }

    // Load position from the +0x98 model (mSubObj98)
    obj = tboxDriver(this);
    UnkPosContainer* posContainer = (UnkPosContainer*)obj->mSubObj98;
    float posVec[4];
    posVec[0] = posContainer->posX;
    posVec[1] = posContainer->posY;
    posVec[2] = posContainer->posZ;
    posVec[3] = lbl_eu_806689E8; // 1.0
    setChildV40__(eff, posVec);
}

void cf::CfObjectImplTbox::initFields() {
    mField20 = -1;
    mLinkEff = nullptr;
    mChild = nullptr;
    mChildState = 0;
}

// Detach the child effect (clear its owner, flag it for removal).
void cf::CfObjectImplTbox::resetFull() {
    if (mChild == 0) return;
    mChild->mFieldB0 = 0;
    mChild->mFlags68 |= 0x40;
    mChild = 0;
}

// Run the current state's tick, then sync flag bit 20 from the driver to the
// child effect and push the timer-dependent child state.
void cf::CfObjectImplTbox::updateState() {
    // Dispatch through the state ptmf table (state 0->tickState0,
    // 1->tickState1); states >= 2 are ignored.
    if (mState < 2) {
        (this->*sStateFuncs[mState])();
    }

    cf::CfObjectMove* obj = tboxDriver(this);
    if (obj == nullptr) {
        return;
    }

    u32 moveFlags = obj->mFlags68;
    // Bit 25 set means effect already cleaned up - skip
    if (moveFlags & 0x40) {
        return;
    }

    cf::CfObjectEff* eff = mChild;
    if (eff == nullptr) {
        return;
    }

    // Synchronize bit 20 (0x00100000) from move flags to effect flags.
    // The extracted-bit form keeps the bit value in r3 for the re-test
    // below (retail: extrwi. + cmpwi r3,0).
    s32 bit = (moveFlags >> 20) & 1;
    if (bit) {
        eff->mFlags68 |= 0x00100000;
    } else {
        eff->mFlags68 &= ~0x00100000;
    }

    // If bit 20 was set, query game manager and update child effect state
    if (bit != 0) {
        // The static member leaves r3 (the extracted bit) live across the
        // call, as retail does.
        if (cf::CfGameManager::isTimerActive()) {
            if (mChild != nullptr && mChildState != 1) {
                setChildB59__(mChild, 1);
                mChildState = 1;
            }
        } else {
            if (mChild != nullptr && mChildState != 2) {
                setChildB59__(mChild, 2);
                mChildState = 2;
            }
        }
    }
}

// Drop the child link when the released effect is ours, then let Move
// release its own link.
void cf::CfObjectImplTbox::releaseEffect(cf::CfObjectEff* eff) {
    if (eff == mChild) {
        eff->mFieldB0 = 0;
        mChild = 0;
    }
    CfObjectImplMove::releaseEffect(eff);
}

cf::CfObjectImplTbox::~CfObjectImplTbox() {}
