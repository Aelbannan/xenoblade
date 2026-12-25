#include "kyoshin/cf/object/CfObjectMove.hpp"

#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cfsys/CfObjectImplTbox.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

#include <nw4r/math/math_types.h>
#include "kyoshin/cf/object/CfObjectModelInline.hpp"

cf::CfObjectImplTbox::StateFn cf::CfObjectImplTbox::sStateFuncs[2] = {
    &cf::CfObjectImplTbox::tickFalling,
    &cf::CfObjectImplTbox::tickLanded,
};

// Gives the effect of the box a new state.
void cf::CfObjectImplTbox::syncChildState(s16 state) {
    if (mChild != nullptr && mChildState != state) {
        mChild->setSignal(state);
        mChildState = state;
    }
}

// Splash of a box that has dropped into water, like
// CfObjectImplMove::presentEffect.
void spawnOpenEffect(cf::CfObjectImplTbox* impl, const ml::CVec3* pos) {
    if (impl->mDriver != nullptr) {
        int type = 46;
        int mode = 217;
        if (impl->mDriver->mTarget[0]->mVelocity.y > -4.0f ||
            impl->mDriver->mTarget[0]->mWaterDepth < 0.9f) {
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

        cf::CfSoundMan::playLinkedParam(0, mode, pos,
                                   1.0f - gmScene->getFadeColor()->a, 30.0f);
    }
}

// Starts the glow of the box, not during a battle.
inline void cf::CfObjectImplTbox::attachChildEffect() {
    if (cf::CfGameManager::isInBattle()) {
        return;
    }
    if (mChild != nullptr) {
        return;
    }

    cf::CfObjectEff* eff =
        static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(190));
    if (eff == nullptr) {
        return;
    }

    eff->mListener = this;
    mChild = eff;
    eff->setCaster(mDriver, nullptr);
    eff->setObjScale(mDriver->getObjScale());
    syncChildState(2);

    ml::CCol4 color;
    mDriver->getAmbientColor(color);
    eff->setColor(&color);
}

// State 0: the box is falling.
void cf::CfObjectImplTbox::tickFalling() {
    cf::CfObjectMove* obj = mDriver;
    if (obj->mTarget[0] == nullptr) {
        return;
    }
    cf::CActParamAnimGame* target = obj->mTarget[0];

    if (target->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) {
        mState++;

        if (target->mVelocity.y < 0.001f) {
            // CfObjectModel hides the virtual function with one of its own.
            spawnOpenEffect(this, static_cast<cf::CfObject*>(obj)->getPosVector());
        }

        if (mDriver->mModelData != nullptr) {
            target->mSwimHeightOverride = 0.1f;
            target->mSwimDepthOverride = 0.4f;
        }
    } else if (target->mFlags.test(CActParamAnim::ANIM_ON_GROUND)) {
        attachChildEffect();
    }
}

// State 1: the box has landed.
void cf::CfObjectImplTbox::tickLanded() {
    if (mDriver->mTarget[0] == nullptr) {
        return;
    }
    attachChildEffect();
}

void cf::CfObjectImplTbox::initFields() {
    mNeckJoint = -1;
    mLinkEff = nullptr;
    mChild = nullptr;
    mChildState = 0;
}

// Ends the effect of the box.
void cf::CfObjectImplTbox::resetFull() {
    if (mChild == nullptr) return;
    mChild->mListener = nullptr;
    mChild->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
    mChild = nullptr;
}

void cf::CfObjectImplTbox::updateState() {
    if (mState < 2) {
        (this->*sStateFuncs[mState])();
    }

    if (mDriver == nullptr) {
        return;
    }

    u32 moveFlags = mDriver->mObjectFlags;
    if (moveFlags & cf::CfObject::OBJ_REMOVE) {
        return;
    }

    cf::CfObjectEff* eff = mChild;
    if (eff == nullptr) {
        return;
    }

    // The effect shows and hides with the box.
    bool visible = moveFlags & cf::CfObject::OBJ_VISIBLE;
    if (visible) {
        eff->mObjectFlags |= cf::CfObject::OBJ_VISIBLE;
    } else {
        eff->mObjectFlags &= ~cf::CfObject::OBJ_VISIBLE;
    }

    if (visible) {
        if (cf::CfGameManager::isInBattle()) {
            syncChildState(1);
        } else {
            syncChildState(2);
        }
    }
}

void cf::CfObjectImplTbox::releaseEffect(cf::CfObjectEff* eff) {
    if (eff == mChild) {
        eff->mListener = nullptr;
        mChild = nullptr;
    }
    CfObjectImplMove::releaseEffect(eff);
}

cf::CfObjectImplTbox::~CfObjectImplTbox() {}
