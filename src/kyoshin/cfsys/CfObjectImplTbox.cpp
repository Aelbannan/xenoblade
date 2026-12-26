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
    &cf::CfObjectImplTbox::updateOnLand,
    &cf::CfObjectImplTbox::updateInWater,
};

// Gives the glow of the box a new signal.
void cf::CfObjectImplTbox::setGlowSignal(s16 signal) {
    if (mGlow != nullptr && mGlowSignal != signal) {
        mGlow->setSignal(signal);
        mGlowSignal = signal;
    }
}

// Splash of a box that has dropped into water, like
// CfObjectImplMove::playSplash.
void playTboxSplash(cf::CfObjectImplTbox* impl, const ml::CVec3* pos) {
    if (impl->mMoveObject != nullptr) {
        int effectId = 0x2e;
        int sndId = 0xd9;
        if (impl->mMoveObject->mTarget[0]->mVelocity.y > -4.0f ||
            impl->mMoveObject->mTarget[0]->mWaterDepth < 0.9f) {
            effectId = 0x2d;
            sndId = 0xd8;
        }

        cf::CfObjectEff* eff =
            static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(effectId));
        if (eff != nullptr) {
            ml::CCol4 color;
            eff->setPos(&(*pos + ml::CVec3(0.0f, 0.01f, 0.0f)));
            impl->mMoveObject->getAmbientColor(color);
            eff->setColor(&color);
        }

        cf::CfSoundMan::playLinkedParam(0, sndId, pos,
                                   1.0f - gmScene->getFadeColor()->a, 30.0f);
    }
}

// Starts the glow of the box, not during a battle.
inline void cf::CfObjectImplTbox::startGlow() {
    if (cf::CfGameManager::isInBattle()) {
        return;
    }
    if (mGlow != nullptr) {
        return;
    }

    cf::CfObjectEff* eff =
        static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(190));
    if (eff == nullptr) {
        return;
    }

    eff->mListener = this;
    mGlow = eff;
    eff->setCaster(mMoveObject, nullptr);
    eff->setObjScale(mMoveObject->getObjScale());
    setGlowSignal(2);

    ml::CCol4 color;
    mMoveObject->getAmbientColor(color);
    eff->setColor(&color);
}

// State 0: the box falls or stands on the ground.
void cf::CfObjectImplTbox::updateOnLand() {
    cf::CfObjectMove* obj = mMoveObject;
    if (obj->mTarget[0] == nullptr) {
        return;
    }
    cf::CActParamAnimGame* target = obj->mTarget[0];

    if (target->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) {
        mState++;

        if (target->mVelocity.y < 0.001f) {
            // CfObjectModel hides the virtual function with one of its own.
            playTboxSplash(this, static_cast<cf::CfObject*>(obj)->getPosVector());
        }

        if (mMoveObject->mModelData != nullptr) {
            target->mSwimHeightOverride = 0.1f;
            target->mSwimDepthOverride = 0.4f;
        }
    } else if (target->mFlags.test(CActParamAnim::ANIM_ON_GROUND)) {
        startGlow();
    }
}

// State 1: the box is in water.
void cf::CfObjectImplTbox::updateInWater() {
    if (mMoveObject->mTarget[0] == nullptr) {
        return;
    }
    startGlow();
}

void cf::CfObjectImplTbox::init() {
    mNeckJoint = -1;
    mLinkEff = nullptr;
    mGlow = nullptr;
    mGlowSignal = 0;
}

// Ends the effect of the box.
void cf::CfObjectImplTbox::release() {
    if (mGlow == nullptr) return;
    mGlow->mListener = nullptr;
    mGlow->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
    mGlow = nullptr;
}

void cf::CfObjectImplTbox::update() {
    if (mState < 2) {
        (this->*sStateFuncs[mState])();
    }

    if (mMoveObject == nullptr) {
        return;
    }

    u32 moveFlags = mMoveObject->mObjectFlags;
    if (moveFlags & cf::CfObject::OBJ_REMOVE) {
        return;
    }

    cf::CfObjectEff* eff = mGlow;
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
            setGlowSignal(1);
        } else {
            setGlowSignal(2);
        }
    }
}

void cf::CfObjectImplTbox::releaseEffect(cf::CfObjectEff* eff) {
    if (eff == mGlow) {
        eff->mListener = nullptr;
        mGlow = nullptr;
    }
    CfObjectImplMove::releaseEffect(eff);
}

cf::CfObjectImplTbox::~CfObjectImplTbox() {}
