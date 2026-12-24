// cf::CfObjectImplTbox - treasure-box object driver (state ticks, effect
// release, destructor; the destructor is the key function, so its vtable is
// emitted here).

#include "kyoshin/cf/object/CfObjectMove.hpp"

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cfsys/CfObjectImplTbox.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"

// CfGameManager gate query (retail 0x8007F91C): use the canonical static
// member declaration from the owning header, not a TU-local free spelling.
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

#include <nw4r/math/math_types.h>
#include "kyoshin/cf/object/CfObjectModelInline.hpp"

class CScn;

// createCommonEffect/setColor/setCaster/CfSoundMan_PlayLinkedParam: declared in
// CfObjectImplTbox.hpp with retail-accurate linkage.

// (No vtable helper structs: the position slots are real CfObject virtuals
// with retail arity - UVF23 at +0xAC returns the position vector, UVF19 at
// +0x9C takes it by const pointer - so both sites call this->method(...).)

cf::CfObjectImplTbox::StateFn cf::CfObjectImplTbox::sStateFuncs[2] = {
    &cf::CfObjectImplTbox::tickState0,
    &cf::CfObjectImplTbox::tickState1,
};

// Forward a new state to the attached child effect when it changed.
void cf::CfObjectImplTbox::syncChildState(s16 state) {
    if (mChild != nullptr) {
        if (mChildState != state) {
            mChild->setSignal((s8)state);
            mChildState = state;
        }
    }
}

// Spawn the box's opening effect just above `pos` and play its sound. The
// low-value variant (45/216) is used when either target timer is still high.
// Retail inlines it into tickState0 and dead-strips this copy, but its floats
// still come first in .sdata2, so it is an ordinary external function.
void spawnOpenEffect(cf::CfObjectImplTbox* impl, const ml::CVec3* pos) {
    if (impl->mDriver != nullptr) {
        int type = 46;
        int mode = 217;
        if (impl->mDriver->mTarget[0]->mVec3C0.y > -4.0f ||
            impl->mDriver->mTarget[0]->field4F8 < 0.9f) {
            type = 45;
            mode = 216;
        }

        cf::CfObjectEff* eff =
            static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(type));
        if (eff != nullptr) {
            ml::CCol4 color;
            eff->setPos(&(*pos + ml::CVec3(0.0f, 0.01f, 0.0f)));
            impl->mDriver->getAmbientColor(color);
            eff->setColor(&color);
        }

        CfSoundMan_PlayLinkedParam(0, mode, (u32)(uintptr_t)pos,
                                   1.0f - gmScene->getFadeColor()->a, 30.0f);
    }
}

// Create the box's idle effect and bind it to the driver, unless the game
// timer is running or one is already attached.
static inline void attachChildEffect(cf::CfObjectImplTbox* impl) {
    if (cf::CfGameManager::isInBattle()) {
        return;
    }
    if (impl->mChild != nullptr) {
        return;
    }

    cf::CfObjectEff* eff =
        static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(190));
    if (eff == nullptr) {
        return;
    }

    // The effect's owner is the impl's IObjectInfo base.
    eff->mListener = impl;
    impl->mChild = eff;
    eff->setCaster(impl->mDriver, NULL);
    eff->setObjScale(impl->mDriver->getObjScale());
    impl->syncChildState(2);

    ml::CCol4 color;
    impl->mDriver->getAmbientColor(color);
    eff->setColor(&color);
}

// State 0 handler: waits for the box to open (spawning the opening effect),
// otherwise keeps the idle effect attached.
void cf::CfObjectImplTbox::tickState0() {
    cf::CfObjectMove* obj = mDriver;
    if (obj->mTarget[0] == nullptr) {
        return;
    }
    cf::CActParamAnimGame* target = obj->mTarget[0];

    if (target->field4EC & 2) {
        mState++;

        if (target->mVec3C0.y < 0.001f) {
            // The static type is CfObject* so the call binds the real virtual
            // (CfObjectModel/CfObjectMove declare a non-virtual homonym).
            spawnOpenEffect(this, static_cast<cf::CfObject*>(obj)->getPosVector());
        }

        if (mDriver->mModelData != 0) {
            target->field504 = 0.1f;
            target->field50C = 0.4f;
        }
    } else if (target->field0C.test(2)) {
        attachChildEffect(this);
    }
}

// State 1 handler: keeps the idle effect attached once the box has opened.
void cf::CfObjectImplTbox::tickState1() {
    if (mDriver->mTarget[0] == nullptr) {
        return;
    }
    attachChildEffect(this);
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
    mChild->mListener = 0;
    mChild->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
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

    cf::CfObjectMove* obj = mDriver;
    if (obj == nullptr) {
        return;
    }

    u32 moveFlags = obj->mObjectFlags;
    // Bit 25 set means effect already cleaned up - skip
    if (moveFlags & cf::CfObject::OBJ_REMOVE) {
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
        eff->mObjectFlags |= cf::CfObject::OBJ_VISIBLE;
    } else {
        eff->mObjectFlags &= ~cf::CfObject::OBJ_VISIBLE;
    }

    // If bit 20 was set, query game manager and update child effect state
    if (bit != 0) {
        // The static member leaves r3 (the extracted bit) live across the
        // call, as retail does.
        if (cf::CfGameManager::isInBattle()) {
            if (mChild != nullptr && mChildState != 1) {
                mChild->setSignal(1);
                mChildState = 1;
            }
        } else {
            if (mChild != nullptr && mChildState != 2) {
                mChild->setSignal(2);
                mChildState = 2;
            }
        }
    }
}

// Drop the child link when the released effect is ours, then let Move
// release its own link.
void cf::CfObjectImplTbox::releaseEffect(cf::CfObjectEff* eff) {
    if (eff == mChild) {
        eff->mListener = 0;
        mChild = 0;
    }
    CfObjectImplMove::releaseEffect(eff);
}

cf::CfObjectImplTbox::~CfObjectImplTbox() {}
