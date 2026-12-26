#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

#include "monolib/coli/ColiShape.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include <types.h>
#include "kyoshin/cf/CfTFile.hpp"

#include "kyoshin/cf/CfResObjImpl.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CtrlEnemy.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CtrlNpc.hpp"
#include "kyoshin/cf/CtrlPc.hpp"

#include "monolib/math.hpp"
#include "monolib/util/MemManager.hpp"
#include <nw4r/math.h>
#include <math.h>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "monolib/scn/CScnItemCamera.hpp"

#include "kyoshin/cf/CfCamBase.hpp"

#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/cf/CfRes.hpp"





namespace cf {


CfObjectMove::CfObjectMove() : mAnimTarget(nullptr) {
    mController = nullptr;
    mActId = cf::ACTION_IDLE;
    mStartBranch = -1;
    mActBits.mNoBlend = 0;
    mActBits.mEye = EYE_NOT_SET;
    mActBits.mModeChange = 0;
    mControllerKind = -1;
    mShadowJointMode = 1;
    mMoveMode = -1;
    mPrevMoveMode = -1;
    mGroupId = 0;
    mBattleMotion = nullptr;
    mWeaponMotion = nullptr;
    mEffectResEntry = nullptr;
    float f = 0.0f;
    mRunSpeed = f;
    mWalkSpeed = f;
    mSpeedRate = f;
    mFadeTime = f;
    mBlocksView = 0;
    mWeaponResFile = nullptr;
    mWeaponMotionData = nullptr;
    mBattleMotionData = nullptr;
    mWeaponDrawn = 0;
    mShownTransparency = f;
    mTarget[2] = nullptr;
    mTarget[1] = nullptr;
    memset(mWeaponMounts, 0, sizeof(mWeaponMounts));
    memset(mWeaponIds, 0, sizeof(mWeaponIds));
    memset(mWeaponModels, 0, sizeof(mWeaponModels));
    setObjState(cf::ACTOR_STATE_IDLE);
}
} // namespace cf

namespace cf {

cf::CfObjectMove::~CfObjectMove() {
    release();
    if (sColiManager != nullptr) {
        sColiManager->removeNode(&this->mColi);
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::update() {
    updateResource();
    updateFade();
    if (!cf::CfGameManager::isSceneStopped()) {
        updatePosition();
        tickSubAnims();
    }
    if (isLookingAt()) {
        if (mLookAtObject != nullptr) {
            lookAtNode(mLookAtObject, mLookAtNode);
        }
    }
    if (mImpl != nullptr) {
        // The impl stands still during an event, but not when only a voice plays. NPCs and enemies
        // go on while GAME_FLAG_EVENT_STARTED is set.
        bool frozen = gmTestGameFlags(GAME_FLAG_EVENT_STARTED | GAME_FLAG_REALTIME_EVENT);
        if (gmGameFlags & GAME_FLAG_VOICE_EVENT) {
            frozen = 0;
        }
        if (!frozen) {
            mImpl->update();
        } else if (((mKindFlags & KIND_NPC) || (mKindFlags & KIND_ENE)) && gmTestGameFlags(GAME_FLAG_EVENT_STARTED)) {
            mImpl->update();
        }
        if ((mKindFlags & KIND_PC) || (mKindFlags & KIND_ENE)) {
            bool hasShownModel = 0;
            if (mModel != nullptr) {
                hasShownModel = !mModel->mFlags.test(SCN_MODEL_TAKEN_OUT);
            }
            if (static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect() != nullptr) {
                bool isSeeThrough = 0;
                if (mModel != nullptr && mModel->getTransparency() > 0.9f) {
                    isSeeThrough = 1;
                }
                bool showEffects = !frozen && isVisible() && hasShownModel && !isSeeThrough;
                static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect()->setVisible(showEffects);
            }
        }
    }
}
} // namespace cf

namespace cf {


void cf::CfObjectMove::vfunc6C(const ml::CVec3* vec) {
    if (mImpl != nullptr) {
        mImpl->vfuncA8(vec);
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::release() {
    this->releaseMotion();
    this->releaseModel();
    if (this->mTarget[0] != nullptr) {
        this->mTarget[0]->initAnimState();
        this->mTarget[0] = nullptr;
    }
    if (this->mController != nullptr) {
        delete this->mController;
        this->mController = nullptr;
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::releaseModel() {
    this->releaseWeapon(0);
    this->releaseWeapon(1);
    for (int i = 0; i < 2; i++) {
        cf::CActParamAnimGame* t = this->mTarget[i + 1];
        if (t != nullptr) {
            if (t != nullptr) {
                delete t;
                this->mTarget[i + 1] = nullptr;
            }
        }
    }
    cf::CfObjectImplMove* impl = static_cast<cf::CfObjectImplMove*>(this->mImpl);
    if (impl != nullptr && this->mSavedEffectActs != nullptr) {
        if (impl->getCharEffect() != nullptr) {
            cf::CCharEffect* effects = static_cast<cf::CfObjectImplMove*>(this->mImpl)->getCharEffect();
            effects->detachModel(this->mModel);
        }
    }
    this->CfObjectModel::releaseModel();
    this->mObjectFlags &= ~OBJ_ANIM_READY;
    this->mColi.releaseShapes();
    if (this->mTarget[0] != nullptr) {
        this->mTarget[0]->initAnimState();
        this->mTarget[0] = nullptr;
    }
}
} // namespace cf

namespace cf {


void cf::CfObjectMove::releaseMotion() {
    this->releaseWeaponMotion();
    if (this->mMotion != nullptr) {
        if (this->mTarget[0] != nullptr) {
            this->mTarget[0]->releaseAnimObj(this->mMotion);
        }
        CScn::releaseItem(this->mMotion);
        this->mMotion = nullptr;
    }
    if (this->mBattleMotion != nullptr) {
        if (this->mTarget[0] != nullptr) {
            this->mTarget[0]->releaseAnimObj(this->mBattleMotion);
        }
        CScn::releaseItem(this->mBattleMotion);
        this->mBattleMotion = nullptr;
    }
    this->CfObjectModel::releaseMotion();
    this->releaseEffectRes();
    this->mRes->cancelRequests();
}
} // namespace cf


namespace cf {


void cf::CfObjectMove::releaseWeaponMotion() {
    if (mWeaponMotion != nullptr) {
        for (int i = 0; i < 2; i++) {
            ::CActParamAnim* t = mTarget[i + 1];
            if (t != nullptr) {
                t->releaseAnimObj(mWeaponMotion);
            }
        }
        CScn::releaseItem(mWeaponMotion);
        mWeaponMotion = nullptr;
        mWeaponMotionData = nullptr;
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::releaseEffectRes() {
    mRes->releaseEffectRes();
    mEffectResEntry = nullptr;
    mEffectResToken = 0;
}
} // namespace cf



void cf::CfObjectMove::fadeIn(float frames) {
    if (isFadeInLocked()) {
        return;
    }
    mFadeTime = frames;
    mObjectFlags = (mObjectFlags & ~OBJ_FADE_OUT) | (OBJ_FADE_IN | OBJ_VISIBLE);
}


void cf::CfObjectMove::fadeOut(float frames) {
    mFadeTime = frames;
    mObjectFlags = (mObjectFlags & ~OBJ_FADE_IN) | OBJ_FADE_OUT;
}

void cf::CfObjectMove::appear() {
    // updateFade raises and lowers mAppearAlpha.
    mObjectFlags = (mObjectFlags & ~OBJ_DISAPPEAR) | (OBJ_VISIBLE | OBJ_APPEAR);
    if (mModel != nullptr) {
        mModel->setVisible(1);
    }
    if (sColiManager != nullptr) {
        sColiManager->addNode(&mColi);
    }
}

void cf::CfObjectMove::disappear() {
    // With PAUSE_FLAG_TIME_SKIP it is gone at once.
    u32 flags = mObjectFlags;
    flags = (flags & ~OBJ_APPEAR) | OBJ_DISAPPEAR;
    mObjectFlags = flags;
    if (gmPauseFlags & PAUSE_FLAG_TIME_SKIP) {
        // Named, so that it is loaded before the flag is stored.
        float v = 0.0f;
        mObjectFlags = flags & ~OBJ_DISAPPEAR;
        mAppearAlpha = v;
    }
    if (sColiManager != nullptr) {
        sColiManager->removeNode(&mColi);
    }
}

namespace cf {



void cf::CfObjectMove::stopFade() {
    f32 value = 0.0f;
    mFadeTime = value;
    mObjectFlags = mObjectFlags & ~(OBJ_FADE_IN | OBJ_FADE_OUT);
}
} // namespace cf

// Seconds before the resource may load (counted down in frames).
void cf::CfObjectMove::setLoadDelay(float seconds) {
    mRes->mLoadDelay = 30.0f * seconds;
}

bool cf::CfObjectMove::isNearCamera() {
    // Whether the camera is in or close to the object: an enemy by its collision volume, a treasure box within 1.8,
    // others with a margin, which is larger for those the camera does not follow.
    bool result = false;
    CScnItemCamera* res = CfRes::getScene()->findCamera(-1);
    if (res != nullptr) {
        if (isKind(KIND_ENE)) {
            u32 w = this->mColi.mFlags;
            this->mColi.mFlags = w | COLI_NODE_IGNORE_NO_QUERY;
            result = this->mColi.hitSphere(res->mTransform.mPrevPos, 1.0f, 0, nullptr);
            this->mColi.mFlags &= ~COLI_NODE_IGNORE_NO_QUERY;
        } else {
            if (isKind(KIND_TBOX)) {
                ml::CVec3 diff = res->mTransform.mPrevPos - *this->getPosVector();
                f32 distSq = nw4r::math::VEC3LenSq(diff);
                result = distSq < 1.8f * 1.8f;
            } else {
                f32 dist = 0.4f;
                if (CfCamEventManager::isBattleType()) {
                    cf::CfCam* mgr = cf::CfGameManager::getCamera();
                    if (mgr == nullptr || this != mgr->getTarget()) {
                        dist += 1.4f;
                    }
                } else if (this != cf::CfGameManager::getPlayer(0)) {
                    dist += 1.4f;
                }
                result = this->mColi.hitSphere(res->mTransform.mPrevPos, dist, 1, nullptr);
            }
        }
    }
    return result;
}


// Fade mCameraAlpha: to 0 while `blocksView` says the object blocks the view, to 0.7
// with OBJ_CAMERA_CLOSE, else back to 1.
void cf::CfObjectMove::updateCameraAlpha(u32 blocksView) {
    if (blocksView != 0) {
        mCameraAlpha -= 0.1f;
        if (mCameraAlpha < 0.0f) {
            mCameraAlpha = 0.0f;
        }
        return;
    }
    if ((mObjectFlags & cf::CfObject::OBJ_CAMERA_CLOSE) != 0) {
        if (ml::math::abs(mCameraAlpha - 0.7f) <= ml::epsilon) {
            mCameraAlpha = 0.7f;
        }
        if (mCameraAlpha > 0.7f) {
            mCameraAlpha -= 0.03f;
            if (mCameraAlpha < 0.7f) {
                mCameraAlpha = 0.7f;
            }
        } else {
            mCameraAlpha += 0.06f;
            if (mCameraAlpha > 0.7f) {
                mCameraAlpha = 0.7f;
            }
        }
    } else {
        mCameraAlpha += 0.06f;
        if (mCameraAlpha > 1.0f) {
            mCameraAlpha = 1.0f;
        }
    }
}

namespace cf {




// Every frame: appearing and disappearing, and fading in and out.
void cf::CfObjectMove::updateFade() {
    float v = gmScene->getFrameDelta();

    // The flags are read again for each change, the tested value is not reused.
    if (isFlagSet(OBJ_DISAPPEAR)) {
        float f = this->mAppearAlpha - 0.05f * v;
        this->mAppearAlpha = f;
        if (f <= 0.0f) {
            this->mAppearAlpha = 0.0f;
            this->mObjectFlags &= ~OBJ_DISAPPEAR;
            if (sColiManager != nullptr) {
                sColiManager->removeNode(&this->mColi);
            }
        }
    } else if (isFlagSet(OBJ_APPEAR)) {
        float f = this->mAppearAlpha + 0.05f * v;
        this->mAppearAlpha = f;
        if (f >= 1.0f) {
            this->mAppearAlpha = 1.0f;
            this->mObjectFlags &= ~OBJ_APPEAR;
            if (sColiManager != nullptr) {
                sColiManager->addNode(&this->mColi);
            }
        }
    }
    if (this->mModel != nullptr) {
        float spd = this->mFadeTime;
        if (spd == 0.0f) {
            spd = 1.0f;
        }
        float factor = 1.0f / spd;
        if (isFlagSet(OBJ_FADE_OUT)) {
            float f = factor * v + this->mTransparency;
            this->mTransparency = f;
            if (f >= 1.0f) {
                this->mTransparency = 1.0f;
                this->mObjectFlags &= ~OBJ_FADE_OUT;
            }
        } else if (isFlagSet(OBJ_FADE_IN)) {
            float f = this->mTransparency - factor * v;
            this->mTransparency = f;
            if (f <= 0.0f) {
                this->mTransparency = 0.0f;
                this->mObjectFlags &= ~OBJ_FADE_IN;
            }
        }
        this->updateTransparency();
    }
}
} // namespace cf

void cf::CfObjectMove::updateTransparency() {
    if (this->mModel == nullptr) {
        return;
    }
    if ((gmGameFlags & (GAME_FLAG_EVENT_STARTED | GAME_FLAG_REALTIME_EVENT)) == 0) {
        u32 flags = this->mKindFlags;
        if ((flags & cf::CfObject::KIND_PC) != 0 || (flags & cf::CfObject::KIND_ENE) != 0 ||
            (flags & cf::CfObject::KIND_NPC) != 0 ||
            (flags & cf::CfObject::KIND_HUMAN_NPC) != 0 || (flags & cf::CfObject::KIND_TBOX) != 0) {
            int r = 0;
            if (this->mBlocksView != 0 || this->isNearCamera()) {
                r = 1;
            }
            this->updateCameraAlpha(r);
        }
    }
    float v = 1.0f - this->mRangeAlpha * (this->mCameraAlpha *
              ((1.0f - this->mTransparency) * this->mAppearAlpha));
    if (v > 0.0f) {
        if ((this->mObjectFlags & OBJ_VISIBLE) != 0) {
            this->showModel(1);
        }
    }
    this->mShownTransparency = v;
    this->mModel->setTransparency(v);
    cf::CfObjectImplMove* impl = static_cast<cf::CfObjectImplMove*>(this->mImpl);
    if (impl != nullptr) {
        if (impl->getCharEffect() != nullptr) {
            cf::CCharEffect* effects = static_cast<cf::CfObjectImplMove*>(this->mImpl)->getCharEffect();
            effects->setAlpha(1.0f - v);
        }
    }
}


void cf::CfObjectMove::moveByController() {
    if (mController == nullptr) {
        return;
    }
    // Snapshot the position, then let the controller produce this frame's input.
    ml::CVec3 origPos = *getPosVector();
    CActInput* input = mController;
    input->mMoveRate = 0.0f;
    input->updateInput();
    f32 angle;
    f32 rate = input->mMoveRate;
    angle = input->mMoveAngle;
    if (cf::CfGameManager::getPlayer(0) == this && !isReady()) {
        rate = 0.0f;
        mColi.setPos(&mPos);
    }
    int force = 0;
    cf::CfObjectEne* enemy = getObjectEne(this);
    if (enemy != nullptr && (enemy->mSpawnFlags & cf::CfObjectEne::SPAWN_HELD)) {
        force = 1;
    } else if (isKind(KIND_NPC) && mMoveMode == MOVE_MODE_POINTS) {
        force = 1;
    }
    if (ml::math::abs(rate) > ml::epsilon || force != 0) {
        // Step along the input direction, resolve it against the collision
        // node, then settle on the ground.
        f32 speed = 0.009259259f * (rate * *getRunSpeed());
        ml::CVec3 step;
        step.x = speed * nw4r::math::SinRad(angle);
        step.z = speed * nw4r::math::CosRad(angle);
        step.y = 0.0f;
        ml::CVec3 pushBack;
        mColi.resolveMove(&pushBack, getPosVector(), &step);
        nw4r::math::VEC3Add(step, step, pushBack);
        if (!isKind(KIND_AIRBORNE)) {
            step.y -= 0.1f;
        }
        u32 mask = SCN_COLI_SKIP_NPC | SCN_COLI_WATER;
        if (isKind(KIND_PC)) {
            mask = SCN_COLI_SKIP_PC | SCN_COLI_WATER;
        } else if (isKind(KIND_ENE)) {
            mask = SCN_COLI_SKIP_ENE | SCN_COLI_WATER;
        }
        f32 groundBias = isKind(KIND_AIRBORNE) ? 0.0f : -0.1f;
        ScnColi_MoveOnGround(&mPos, &step, mask, 0, 0, 0,
                      0.7f, 1.4f, groundBias, ScnColi_slopeCos45, 0.3f);
    }
    mMoveDelta = mPos - origPos;
}

void cf::CfObjectMove::updatePosition() {
    if (mModel != nullptr && mMotion != nullptr && (mObjectFlags & OBJ_ANIM_READY) != 0) {
        // The animation drives the object, unless an NPC's model asks for the
        // controller to do it.
        cf::CActParamAnimGame* anim = mTarget[0];
        ml::CVec3 oldPos = anim->mPos;
        if (isKind(KIND_NPC) && mModel->mFlags.test(SCN_MODEL_CULLED) &&
            (gmGameFlags & (GAME_FLAG_EVENT_STARTED | GAME_FLAG_TALK_EVENT)) == 0 &&
            checkObjState(cf::ACTOR_STATE_TURNS) == 0) {
            moveByController();
            mTarget[0]->teleport(mPos);
        } else if (isVisible()) {
            mTarget[0]->tickAnimFrame();
            mPos = mTarget[0]->mPos;
            mMoveDelta = mPos - oldPos;
            mRot.y = mTarget[0]->mRotY;
        } else {
            moveByController();
            mTarget[0]->teleport(mPos);
        }
        if (isFlagSet(OBJ_NO_GRAVITY_ONCE)) {
            mTarget[0]->setNoGravity(1);
            mObjectFlags &= ~cf::CfObject::OBJ_NO_GRAVITY_ONCE;
        } else {
            mTarget[0]->setNoGravity(isFlagSet(OBJ_GRAVITY_OFF));
        }
    } else if (mController != nullptr) {
        ml::CVec3 oldPos = mPos;
        moveByController();
        mMoveDelta = mPos - oldPos;
        mRot.y = mController->mMoveAngle;
    } else {
        mMoveDelta = ml::CVec3::zero;
        mColi.setPos(&mPos);
    }
}


void cf::CfObjectMove::setupModel() {
    if (mModel == nullptr) {
        return;
    }
    int isFirstModel = mTarget[0] == nullptr;
    mColi.setModel(mModel);
    if (mMotion != nullptr && mTarget[0] == nullptr) {
        mTarget[0] = &mAnimGame;
        mTarget[0]->initAnimState();
        mTarget[0]->mObj = this;
        u32 kind = mKindFlags;
        if ((kind & cf::CfObject::KIND_PC) != 0) {
            if (cf::CfGameManager::getPlayer(0) == this) {
                mTarget[0]->setPcCollision();
                mTarget[0]->mClimbFlags |= cf::CActParamAnimGame::CLIMB_PLAYER;
            } else {
                mTarget[0]->setPcCollisionRaised();
            }
            mTarget[0]->mMoveFlags |= cf::CActParamAnimGame::MOVE_SHADOW_RAY;
            mTarget[0]->mMoveFlags = (mTarget[0]->mMoveFlags & ~(cf::CActParamAnimGame::MOVE_GROUNDED |
                cf::CActParamAnimGame::MOVE_LANDED)) | cf::CActParamAnimGame::MOVE_FALLING;
        } else if ((kind & cf::CfObject::KIND_ENE) != 0) {
            mTarget[0]->setEneCollision();
        } else if ((kind & cf::CfObject::KIND_NPC) != 0 || (kind & cf::CfObject::KIND_HUMAN_NPC) != 0) {
            mTarget[0]->setNpcCollision();
        } else if ((kind & cf::CfObject::KIND_TBOX) != 0) {
            mTarget[0]->setPcCollision();
        }
    }
    if (mTarget[0] != nullptr) {
        mObjectFlags |= OBJ_ANIM_READY;
        if ((mLoadFlags & LOAD_BATTLE_MOTION) != 0 && (mKindFlags & KIND_PC) != 0) {
            // Both are read before the call.
            CScnItemAnim* motion = mBattleMotion;
            CScnItemModel* model = mModel;
            ActParamStream* anim = getBattleMotionData();
            mTarget[0]->attachAnimObj(model, motion, anim);
            mTarget[0]->pushAnimNode(mMotion, mMotionData);
        } else {
            mTarget[0]->attachAnimObj(mModel, mMotion, mMotionData);
        }
    }
    if (isFlagSet(OBJ_KEEP_POS)) {
        mObjectFlags &= ~(OBJ_KEEP_POS | OBJ_PUT_ON_GROUND);
        warp(&mPos);
    } else if (isFlagSet(OBJ_PUT_ON_GROUND)) {
        mObjectFlags &= ~OBJ_PUT_ON_GROUND;
        warpToGround(&mPos, (mKindFlags & KIND_PC) != 0 ? 10.0f : 10000.0f);
    } else {
        warp(&mPos);
    }
    snapRotY(mRot.y);
    setRot(&mRot);
    if (mTarget[0] != nullptr) {
        if (isFirstModel) {
            if (mController != nullptr) {
                mTarget[0]->setInput(mController);
            }
            mTarget[0]->setMoveRate(*getRunSpeed());
            mTarget[0]->mRunSpeed = 0.5f * *getRunSpeed();
            mTarget[0]->setEventReceiver(mImpl);
            if ((mKindFlags & KIND_TBOX) != 0) {
                mTarget[0]->mSwimHeightOverride = 0.1f;
                mTarget[0]->mSwimDepthOverride = 0.4f;
            }
        }
        // Starts the action that was asked for before the motion was there. An NPC keeps it.
        int noBlend = mActBits.mNoBlend;
        mTarget[0]->startAnimSlot(mActId,
                      noBlend != 0, mStartBranch, 0);
        if ((mKindFlags & KIND_NPC) == 0) {
            mActId = cf::ACTION_IDLE;
            mStartBranch = -1;
            mActBits.mNoBlend = 0;
        }
    }
    if ((mObjectFlags & OBJ_GRAVITY_OFF) != 0) {
        setGravityOff(1);
    }
    if ((mObjectFlags & OBJ_POS_LOCKED) != 0) {
        setPosLocked(1);
    }
    mModel->setAnimSpeed(1.0f);
    setTransparency(mTransparency);
    setRangeAlpha(1.0f);
    if (isFlagSet(OBJ_VISIBLE)) {
        setShadowVisible(isFlagSet(OBJ_SHADOW));
    }
    if (!isFlagSet(OBJ_SHADOW) && mModel->hasShadowTable()) {
        setShadowVisible(1);
    }
    if ((mKindFlags & KIND_ENE) != 0) {
        IScnPolyShadow* p = mModel->mPolyShadow;
        if (p != nullptr) {
            p->setSlopeLimit(1, ScnColi_slopeCos45);
        }
    }
    u32 eyeState = mActBits.mEye;
    if (eyeState != EYE_NOT_SET) {
        mModel->setEyeState(eyeState);
    }
    setVisible((mObjectFlags & OBJ_VISIBLE) != 0);
    if (hasPcKind() || hasNpcKind()) {
        mModel->setFixedLight(0, 0);
    } else if (hasEneKind()) {
        mModel->setFixedLight(1, 0);
    } else if (hasObjKind()) {
        mModel->setFixedLight(2, 0);
        u32 lightFlags = getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, "mapATR", gCurFldMapRow).b;
        if ((lightFlags & 0x2) != 0) {
            mModel->mEnvLight.mFlags.reset(CScnEnvLgtData::FLAG_GROUND);
        }
        if ((lightFlags & 0x8) != 0) {
            mModel->mEnvLight.forceIndoor(1);
        }
    }
    if (mImpl != nullptr) {
        mImpl->onModelReady();
    }
}

// This copy of the function is emitted here, like some others of CScnItemModel in game files.
bool CScnItemModelNw4r::hasShadowTable() {
    return mMaruShadow.mFlags.bit(3);
}

// Gives each weapon model its own motion: creates the player if it is missing, attaches the model with the weapon
// motions and starts the current action on it.
void cf::CfObjectMove::setupWeaponActs() {
    for (int i = 0; i < 2; i++) {
        CScnItemModel* slot = getAttachModel(i);
        if (slot != nullptr && mWeaponMotion != nullptr) {
            if (mTarget[i + 1] == nullptr) {
                cf::CActParamAnimGame* obj = new (CfRes::getHeapHandle()) cf::CActParamAnimGame(this);
                mTarget[i + 1] = obj;
                obj->mSubIndex = i;
                mTarget[i + 1]->setEventReceiver(mImpl);
                mTarget[i + 1]->mParentObj = this;
            }
            if (mTarget[i + 1] != nullptr) {
                mTarget[i + 1]->setStateFlags();
                ActParamStream* anim = getWeaponMotionData();
                mTarget[i + 1]->attachAnimObj(slot, mWeaponMotion, anim);
                if (mTarget[0] != nullptr) {
                    mTarget[i + 1]->startAnimSlot(mTarget[0]->getCurrentActionId(), 0, -1, 0);
                }
            }
        }
    }
    if (mModel != nullptr) {
        mModel->setOwnLight(1);
    }
}

namespace cf {







// Replaces the controller, deletes the old one and passes the running speed on to the motion. The nested
// tests of mController are redundant.
void cf::CfObjectMove::setController(CActInput* controller) {
    if (mController != nullptr) {
        if (controller != mController) {
            if (mController != nullptr) {
                delete mController;
                mController = nullptr;
            }
            mController = nullptr;
        }
    }
    if (mTarget[0] != nullptr) {
        mTarget[0]->setInput(controller);
        mController = controller;
        float runSpeed = *getRunSpeed();
        ::CActParamAnim* anim = (::CActParamAnim*)mTarget[0];
        anim->mMaxSpeed = runSpeed;
        anim->mMoveKmh = anim->mSpeedRate * runSpeed;
        float runSpeed2 = *getRunSpeed();
        ::CActParamAnim* anim2 = (::CActParamAnim*)mTarget[0];
        anim2->mRunSpeed = 0.5f * runSpeed2;
    } else {
        mController = controller;
    }
}
} // namespace cf

namespace cf {

// Gives the object the controller of a kind (ControllerKind).
void cf::CfObjectMove::createController(int kind) {
    // Two conditions: one with `||` changes the code.
    if (this->mControllerKind == kind) {
        return;
    }
    if (kind == -1) {
        return;
    }
    this->mControllerKind = (s16)kind;
    cf::CtrlBase* obj = nullptr;
    u32 heap = CfRes::getHeapHandle();
    if (kind == CONTROLLER_ENEMY) {
        obj = new (CfRes::getAllocHandle()) cf::CtrlEnemy(this);
    } else if (kind == CONTROLLER_NPC) {
        obj = new (CfRes::getAllocHandle()) cf::CtrlNpc(this);
    } else if (kind == CONTROLLER_PC) {
        obj = new (CfRes::getHeapHandle()) cf::CtrlPc(this, 0);
    } else {
        float f = this->getRotY();
        if (CONTROLLER_REMOTE <= kind && kind <= CONTROLLER_REMOTE_LAST) {
            obj = new (heap) cf::CtrlRemote(this, kind);
        } else if (CONTROLLER_PAD <= kind && kind <= CONTROLLER_PAD_LAST) {
            obj = new (heap) cf::CtrlPad(this, kind);
        }
        if (this->mController != nullptr) {
            this->mController->mMoveAngle = f;
        }
    }
    this->setController(obj);
}
} // namespace cf

namespace cf {

// How an NPC moves.
void cf::CfObjectMove::setMoveMode(int mode) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(this->mController);
    if (target != nullptr) {
        this->mPrevMoveMode = (u8)target->mMoveMode;
        this->mMoveMode = (u8)mode;
        if (mode == MOVE_MODE_WALK) {
            target->setMoveMode(MOVE_MODE_WALK);
        } else if (mode == MOVE_MODE_WALK_AND_STAND) {
            target->setMoveMode(MOVE_MODE_WALK_AND_STAND);
        } else if (mode == MOVE_MODE_POINTS) {
            target->setMoveMode(MOVE_MODE_POINTS);
        } else if (mode == MOVE_MODE_CORP_MOTION) {
            target->setMoveMode(MOVE_MODE_CORP_MOTION);
        } else if (mode == MOVE_MODE_LOOP_MOTION) {
            target->setMoveMode(MOVE_MODE_LOOP_MOTION);
        } else {
            target->setMoveMode(MOVE_MODE_STAND);
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::setGravityOff(int flag) {
    if (flag != 0) {
        mObjectFlags |= OBJ_GRAVITY_OFF;
    } else {
        mObjectFlags &= ~OBJ_GRAVITY_OFF;
    }
    if (mTarget[0] != nullptr) {
        mTarget[0]->setNoGravity(flag);
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::setPosLocked(int flag) {
    if (flag != 0) {
        this->mObjectFlags |= OBJ_POS_LOCKED;
    } else {
        this->mObjectFlags &= ~OBJ_POS_LOCKED;
    }
    ::CActParamAnim* view = (::CActParamAnim*)this->mTarget[0];
    if (view != nullptr) {
        if (flag != 0) {
            view->mFlags.set(CActParamAnim::ANIM_PLACED_BY_OWNER);
        } else {
            view->mFlags.reset(CActParamAnim::ANIM_PLACED_BY_OWNER);
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::syncNpcColi() {
    if ((mKindFlags & KIND_NPC) != 0) {
        mColi.setPos(&mPos);
    }
}
} // namespace cf

namespace cf {

// Forwards to the CfObjectModel implementation.
void cf::CfObjectMove::setPos(const ml::CVec3* vec) {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != nullptr) {
        target->setModelPos(*vec);
    }
    CfObjectModel::setPos(vec);
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::warp(const ml::CVec3* vec) {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != nullptr) {
        target->teleport(*vec);
        if (this->mModel != nullptr) {
            this->mModel->resetDynamics();
        }
    }
    CfObjectModel::warp(vec);
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::setPosOnGround(const ml::CVec3* vec, float amount) {
    if (!isKind(KIND_AIRBORNE)) {
        // Written as a positive condition: the negated one with `||` changes the code.
        if (isKind(KIND_AREA_NPC) &&
            isKind(KIND_NPC) &&
            amount > 4.0f && gmMapId == 4u &&
            gmAreaId == 1u) {
            ml::CVec3 start = *vec + ml::CVec3(0.0f, 2.4f, 0.0f);
            CfObject::setPosOnGround(&start, amount);
        } else {
            CfObject::setPosOnGround(vec, amount);
        }
        this->mObjectFlags |= OBJ_PUT_ON_GROUND;
    }
    if (this->mTarget[0] != nullptr) {
        this->mTarget[0]->setModelPos(this->mPos);
        if (this->mModel != nullptr) {
            this->mModel->resetDynamics();
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::warpToGround(const ml::CVec3* vec, float amount) {
    if (!isKind(KIND_AIRBORNE)) {
        // As in setPosOnGround.
        if (isKind(KIND_AREA_NPC) &&
            isKind(KIND_NPC) &&
            amount > 4.0f && gmMapId == 4u &&
            gmAreaId == 1u) {
            ml::CVec3 start = *vec + ml::CVec3(0.0f, 2.4f, 0.0f);
            CfObject::setPosOnGround(&start, amount);
        } else {
            CfObject::setPosOnGround(vec, amount);
        }
        this->mObjectFlags |= OBJ_PUT_ON_GROUND;
    }
    if (this->mTarget[0] != nullptr) {
        this->mTarget[0]->teleport(this->mPos);
        if (this->mModel != nullptr) {
            this->mModel->resetDynamics();
        }
    }
}
} // namespace cf

namespace cf {

ml::CVec3* cf::CfObjectMove::getPosVector() {
    if (mModel != nullptr && mMotion != nullptr && (mObjectFlags & OBJ_ANIM_READY) != 0) {
        ::CActParamAnim* target = mTarget[0];
        return &target->mPos;
    }
    return CfObjectModel::getPosVector();
}
} // namespace cf

namespace cf {


void cf::CfObjectMove::setRot(const ml::CVec3* vec) {
    // A map object that is tilted does not turn by its motion.
    if ((this->mKindFlags & KIND_OBJ) != 0) {
        if (ml::math::abs(vec->x) > ml::epsilon ||
            ml::math::abs(vec->z) > ml::epsilon) {
            ::CActParamAnim* anim = (::CActParamAnim*)this->mTarget[0];
            if (anim != nullptr) {
                anim->mFlags.set(CActParamAnim::ANIM_NO_TURN);
            }
        }
    }
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != nullptr && (this->mObjectFlags & OBJ_ANIM_READY) != 0) {
        target->setTurnAngle(vec->y);
    }
    this->CfObjectModel::setRot(vec);
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::setRotY(float value) {
    CfObjectModel::setRotY(value);
    ::CActParamAnim* target = (::CActParamAnim*)mTarget[0];
    if (target != nullptr && (mObjectFlags & OBJ_ANIM_READY) != 0) {
        target->setTurnAngle(value);
    }
    cf::CtrlNpc* moveTarget = static_cast<cf::CtrlNpc*>(mController);
    if (moveTarget != nullptr) {
        moveTarget->mMoveAngle = value;
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::snapRotY(float value) {
    CfObjectModel::setRotY(value);
    ::CActParamAnim* target = (::CActParamAnim*)mTarget[0];
    if (target != nullptr && (mObjectFlags & OBJ_ANIM_READY) != 0) {
        target->snapRotY(value);
        ((::CActParamAnim*)mTarget[0])->mFlags.set(CActParamAnim::ANIM_KEEP_HEADING);
    }
    cf::CtrlNpc* moveTarget = static_cast<cf::CtrlNpc*>(mController);
    if (moveTarget != nullptr) {
        moveTarget->mMoveAngle = value;
    }
}
} // namespace cf


void cf::CfObjectMove::setRotYDeg(float f) {
    this->setRotY(f * ml::deg2rad);
}


void cf::CfObjectMove::snapRotYDeg(float f) {
    this->snapRotY(f * ml::deg2rad);
}

namespace cf {

// Whether the action has ended, also when there is no motion.
bool cf::CfObjectMove::isActEnd() {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != nullptr) {
        return target->hasReachedEnd(0);
    }
    return true;
}
} // namespace cf

namespace cf {

ml::CVec3* cf::CfObjectMove::getMoveDelta() { return &mMoveDelta; }
} // namespace cf

namespace cf {

void cf::CfObjectMove::setRunSpeed(float value) {
    ::CActParamAnim* target = mTarget[0];
    mRunSpeed = value;
    if (target != nullptr) {
        target->mMaxSpeed = value;
        target->mMoveKmh = target->mSpeedRate * value;
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::setWalkSpeed(float value) {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    this->mWalkSpeed = value;
    if (target != nullptr) {
        target->mRunSpeed = value;
    }
}
} // namespace cf

namespace cf {

const char* cf::CfObjectMove::getObjectName() {
    return this->CfObjectModel::getObjectName();
}
} // namespace cf


void cf::CfObjectMove::setEye(u32 value) {
    mActBits.mEye = value;
    if (mModel != nullptr) {
        mModel->setEyeState(mActBits.mEye);
    }
}

void cf::CfObjectMove::startAct(int actionId, int noBlend, int branch, int forceMain) {
    // Kept for a model that is not there yet; an npc keeps it for good.
    ::CActParamAnim* target = mTarget[0];
    mActId = actionId;
    mStartBranch = branch;
    mActBits.mNoBlend = noBlend;
    if (target != nullptr) {
        target->startAnimSlot(actionId, noBlend, branch, forceMain);
        if ((mKindFlags & KIND_NPC) == 0) {
            mActId = cf::ACTION_IDLE;
            mStartBranch = -1;
            mActBits.mNoBlend = 0;
        }
    }
}

void cf::CfObjectMove::resetAct() {
    mActId = cf::ACTION_IDLE;
    mStartBranch = -1;
    mActBits.mNoBlend = 0;
}

namespace cf {




void cf::CfObjectMove::setActSpeed(float value) {
    for (int i = 0; i < 3; i++) {
        ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[i];
        if (target != nullptr) {
            target->mPlaySpeed = value;
        }
    }
}
} // namespace cf

namespace cf {

// Play speed of the action, that of the game without a motion.
float cf::CfObjectMove::getActSpeed() {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != nullptr) {
        return target->mPlaySpeed;
    }
    return getPlayClockRate();
}
} // namespace cf

namespace cf {



void cf::CfObjectMove::setActSpeedScale(float value) {
    for (int i = 0; i < 3; i++) {
        ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[i];
        if (target != nullptr) {
            target->mPlaySpeedScale = value;
        }
    }
}
} // namespace cf

namespace cf {

float cf::CfObjectMove::getActSpeedScale() {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != nullptr) {
        return target->mPlaySpeedScale;
    }
    return getPlayClockRate();
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::movePoints(u32 begin, u32 end, int count, const ml::CVec3* points, float angle) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(this->mController);
    if (target != nullptr) {
        target->movePoints(begin, end, count, points, angle);
    }
}
} // namespace cf

namespace cf {

// Lets the NPC go to a place.
void cf::CfObjectMove::moveTo(const ml::CVec3* vec, float time, float angle, bool run) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(this->mController);
    if (target != nullptr) {
        target->moveTo(vec, time, angle, run);
    }
}
} // namespace cf

void cf::CfObjectMove::setScheduleType(u8 enable) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(mController);
    if (target != nullptr) {
        target->setScheduleType(enable);
    }
}

namespace cf {

// Whether the NPC has reached the place, also without a controller.
bool CfObjectMove::isMoveEnd() const {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(mController);
    bool result = true;
    if (target != nullptr) {
        result = target->isMoveEnd();
    }
    return result;
}
} // namespace cf

namespace cf {

// Range in which the NPC walks (script walkR).
void cf::CfObjectMove::setWalkRadius(float value) {
    cf::CtrlNpc* o = static_cast<cf::CtrlNpc*>(this->mController);
    if (o != nullptr) {
        o->mWalkRadius = value;
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::setWalkIdleTime(int v) {
    cf::CtrlNpc* o = static_cast<cf::CtrlNpc*>(this->mController);
    if (o) o->mWalkIdleTime = v;
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::initWalk(const ml::CVec3* vec) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(this->mController);
    if (target != nullptr) {
        target->initWalk(vec);
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::loopMotion(int motionId) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(this->mController);
    if (target != nullptr) {
        target->loopMotion(motionId);
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::corpMotion(int animMain, int animAlt1, int animAlt2) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(this->mController);
    if (target != nullptr) {
        target->corpMotion(animMain, animAlt1, animAlt2);
    }
}
} // namespace cf

// Script dispShadow; OBJ_SHADOW remembers it for the next model.
void cf::CfObjectMove::setShadowVisible(int flag) {
    if (flag != 0) {
        mObjectFlags |= OBJ_SHADOW;
    } else {
        mObjectFlags &= ~OBJ_SHADOW;
    }
    if (mModel != nullptr) {
        if (flag != 0) {
            mModel->setShadowType(CScnItemModel::SHADOW_ROUND);
            if (mModel != nullptr) {
                IScnPolyShadow* p = mModel->mPolyShadow;
                if (p != nullptr) {
                    static_cast<CScnMaruShadowNw4r*>(p)->mJointMode = (u8)mShadowJointMode;
                }
            }
        } else {
            mModel->setShadowType(CScnItemModel::SHADOW_NONE);
        }
    }
}

// Load the motions for the drawn weapon, or drop them.
void cf::CfObjectMove::useBattleMotion(int flag) {
    if (flag != 0) {
        mLoadFlags |= LOAD_BATTLE_MOTION;
        requestBattleMotion();
    } else {
        if (mBattleMotion != nullptr) {
            if (mTarget[0] != nullptr) {
                mTarget[0]->releaseAnimObj(mBattleMotion);
            }
            CScn::releaseItem(mBattleMotion);
            mBattleMotion = nullptr;
        }
        mLoadFlags &= ~LOAD_BATTLE_MOTION;
    }
}

namespace cf {

void cf::CfObjectMove::startEffect(int slot, CfObjectModel* target, int effectId, u16 interval, u8 flags) {
    cf::CfObjectImplMove* impl = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (impl != nullptr) {
        if (impl->getCharEffect() != nullptr) {
            cf::CCharEffect* effects = static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect();
            effects->startEffect(slot, target, effectId, interval, flags);
        }
    }
}
} // namespace cf

namespace cf {

// getCharEffect is called twice in all of these functions.
void cf::CfObjectMove::killEffect(u32 slot) {
    cf::CfObjectImplMove* impl = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (impl != nullptr) {
        if (impl->getCharEffect() != nullptr) {
            cf::CCharEffect* effects = static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect();
            effects->killEffect(slot);
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::stopEffect(u32 slot) {
    cf::CfObjectImplMove* impl = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (impl != nullptr) {
        if (impl->getCharEffect() != nullptr) {
            cf::CCharEffect* effects = static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect();
            effects->stopEffect(slot);
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::clearWeaponEffects() {
    cf::CfObjectImplMove* impl = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (impl != nullptr) {
        if (impl->getCharEffect() != nullptr) {
            static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect()->clearWeaponEffects();
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::killAllEffects() {
    for (int i = 0; i < 0x2C; i++) {
        this->killEffect(i);
    }
}
} // namespace cf

namespace cf {

bool cf::CfObjectMove::hasEffect(u32 slot) {
    cf::CfObjectImplMove* impl = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (impl != nullptr) {
        if (impl->getCharEffect() != nullptr) {
            cf::CCharEffect* effects = static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect();
            return effects->hasEffect(slot);
        }
    }
    return false;
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::setEffectsVisible(u32 visible) {
    cf::CfObjectImplMove* impl = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (impl != nullptr) {
        if (impl->getCharEffect() != nullptr) {
            cf::CCharEffect* effects = static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect();
            effects->setVisible(visible);
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::removeEffect(cf::CfObjectEff* effect) {
    cf::CfObjectImplMove* impl = static_cast<cf::CfObjectImplMove*>(this->mImpl);
    if (impl != nullptr) {
        if (impl->getCharEffect() != nullptr) {
            cf::CCharEffect* effects = static_cast<cf::CfObjectImplMove*>(this->mImpl)->getCharEffect();
            effects->removeEffect(effect);
        }
    }
}
} // namespace cf

// Put the collision volume into the collision task, or take it out (script setColi).
void cf::CfObjectMove::setColiEnabled(int enabled) {
    if (sColiManager != nullptr) {
        if (enabled != 0) {
            sColiManager->addNode(&mColi);
        } else {
            sColiManager->removeNode(&mColi);
        }
    }
}

namespace cf {


// The CfGameManager loader result, or 0.
cf::CfObjectEff* cf::CfObjectMove::createEffect(u32 effectId) {
    bool cond = (this->mEffectResEntry != nullptr && this->mEffectResToken != 0);
    if (cond) {
        return cf::CfGameManager::createEffectFromRes(effectId, this->mEffectResEntry, this->mEffectResToken);
    }
    return nullptr;
}
} // namespace cf

namespace cf {

// The range is not used.
bool cf::CfObject::requestVoice(int voiceId, u32 priority, float volume, float range) {
    CfObjectImplMove* sub = static_cast<CfObjectImplMove*>(mImpl);
    if (sub != nullptr) {
        return sub->mVoice.playGated(volume, voiceId, priority);
    }
    return false;
}
} // namespace cf

bool cf::CfObjectMove::isVoicePlaying(int value) {
    // Whether the voice `value` is playing, or any voice for a negative value.
    CfObjectImplMove* sub = static_cast<CfObjectImplMove*>(mImpl);
    if (sub != nullptr) {
        if (value >= 0) {
            return (sub->mVoice.mVoiceId - value) == 0;
        }
        return sub->mVoice.mVoiceId >= 0;
    }
    return false;
}

// Priority of the voice that is playing, -1 for none.
int cf::CfObjectMove::getVoicePriority() {
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (sub != nullptr) {
        if (sub->mVoice.mVoiceId >= 0) {
            return sub->mVoice.mPriority;
        }
        return -1;
    }
    return -1;
}

namespace cf {

void cf::CfObjectMove::stopVoice() {
    CfObjectImplMove* sub = static_cast<CfObjectImplMove*>(mImpl);
    if (sub != nullptr) {
        sub->mVoice.stop();
    }
}
} // namespace cf


u16 cf::CfObjectMove::getResEntryNo() { return mRes->mEntryNo; }

void cf::CfObjectMove::setResEntryNo(u16 entryNo) {
    mRes->mEntryNo = entryNo;
}

int cf::CfObjectMove::getResEntryIndex() { return mRes->mEntryIndex; }

void cf::CfObjectMove::setResEntryIndex(s16 index) {
    mRes->mEntryIndex = index;
}

int cf::CfObjectMove::getSharedSlot() { return mRes->mSharedSlot; }

void cf::CfObjectMove::setSharedSlot(s16 slot) {
    mRes->mSharedSlot = slot;
}

namespace cf {

bool cf::CfObjectMove::isReady() {
    return this->mRes->isReady();
}
} // namespace cf

namespace cf {

bool cf::CfObjectMove::isModelLoaded() {
    return this->mRes->isModelLoaded();
}
} // namespace cf


 // namespace cf

namespace cf {

void cf::CfObjectMove::setResId(u32 idx, u32 value) {
    this->mRes->setResId(idx, value);
}
} // namespace cf

namespace cf {

u32 cf::CfObjectMove::getResId(u32 idx) {
    this->mRes->getResId(idx);
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::updateResource() {
    this->mRes->update();
    this->mRes->countEntryUsers();
}
} // namespace cf

// Inlined into useBattleMotion, the copy here is stripped. Evidence: CfResImpl::requestBattleMotion stands right after
// countEntryUsers.
void cf::CfObjectMove::requestBattleMotion() {
    mRes->requestBattleMotion();
}

namespace cf {


// Takes the weapon model off the character, with its effects, and releases it.
void cf::CfObjectMove::releaseWeapon(int index) {
    if (index < 2) {
        if (mWeaponModels[index] != nullptr) {
            if (mModel != nullptr) {
                mModel->unlinkFromNode(mWeaponModels[index]);
            }
            cf::CfObjectImplMove* impl = static_cast<cf::CfObjectImplMove*>(mImpl);
            if (impl != nullptr) {
                if (impl->getCharEffect() != nullptr) {
                    cf::CCharEffect* effect = static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect();
                    effect->detachModel(mWeaponModels[index]);
                }
            }
            CScn::releaseItem(mWeaponModels[index]);
            mWeaponModels[index] = nullptr;
        }
        if (index == 1) {
            mLoadFlags &= ~LOAD_WEAPON1;
        } else {
            mLoadFlags &= ~LOAD_WEAPON0;
        }
    }
}
} // namespace cf

namespace cf {

// Forwards to the CfObjectModel implementation.
void cf::CfObjectMove::setVisible(int flag) {
    CfObjectModel::setVisible(flag);
    if ((this->mKindFlags & KIND_NPC) != 0 && flag == 0 && sColiManager != nullptr) {
        // Never true, flag is 0 here.
        if (flag != 0) {
            sColiManager->addNode(&this->mColi);
        } else {
            sColiManager->removeNode(&this->mColi);
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::setWeaponVisible(int flag) {
    if (flag != 0) {
        this->mObjectFlags |= OBJ_WEAPON_VISIBLE;
    } else {
        this->mObjectFlags &= ~OBJ_WEAPON_VISIBLE;
    }
    for (int i = 0; i < 2; i++) {
        CScnItemModelNw4r* s = static_cast<CScnItemModelNw4r*>(this->mWeaponModels[i]);
        if (s != nullptr) {
            u32 shown = s->isVisible();
            if (shown != flag) {
                s->setVisible(flag);
            }
        }
    }
}
} // namespace cf

namespace cf {

int cf::CfObjectMove::requestModel(u32 id) {
    return this->mRes->requestModel(id);
}
} // namespace cf

namespace cf {


int cf::CfObjectMove::loadModel(u32 id) {
    releaseMotion();
    releaseModel();
    releaseWeapon(0);
    releaseWeapon(1);
    mModelData = nullptr;
    mMotionData = nullptr;
    return requestModel(id);
}
} // namespace cf

namespace cf {

int cf::CfObjectMove::loadMotion(u32 motionId) {
    releaseMotion();
    mMotionData = nullptr;
    return mRes->requestMotion(motionId);
}
} // namespace cf

// Inlined into the equipWeapon functions, the copy here is stripped. Evidence: CfResImpl::requestWeapon
// stands right after requestMotion.
void cf::CfObjectMove::requestWeapon(u32 id, u32 hand) {
    mRes->requestWeapon(id, hand);
}

// Where a weapon hangs while it is not drawn: number of the mount node
// (weapon table, column def_mount). hand: 0 right, 1 left.
u32 getWeaponDefMount(u32 id, u32 hand) {
    return getWeaponMount(id, "def_mount", hand);
}

// Name of the mount node of the weapon in one hand.
const char* cf::CfObjectMove::getDefMountName(u32 hand) {
    u32 result = getWeaponMount(mWeaponIds[hand], "def_mount", hand);
    return cf::CfBdat::getExwpTag((u16)result);
}


const char* cf::CfObjectMove::getBatMountName(u32 hand) {
    u32 result = getWeaponMount(mWeaponIds[hand], "bat_mount", hand);
    return cf::CfBdat::getExwpTag((u16)result);
}

// The same in battle (column bat_mount).
u32 getWeaponBatMount(u32 id, u32 hand) {
    return getWeaponMount(id, "bat_mount", hand);
}

void cf::CfObjectMove::setResSuspended(int suspended) {
    mRes->setSuspended(suspended);
}

namespace cf {

// Gives the character the weapon `arg1`; `arg2` names the place where it is fixed. Without a model for the weapon the
// place is emptied.
int cf::CfObjectMove::equipWeapon0(u32 weaponId, const char* mount) {
    int r = (int)cf::CfBdat::toWeaponRes(weaponId);
    this->mWeaponIds[0] = (u16)weaponId;
    this->mWeaponMounts[0] = (u16)getWeaponMount(weaponId, "def_mount", 0);
    if (r == 0) {
        this->releaseWeapon(0);
    } else {
        this->mWeaponMounts[0] = (u16)lookupExwpTag(mount);
        this->setResId(6, (u32)r);
        if (this->mModel != nullptr) {
            this->requestWeapon((u32)r, 0);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

// The same with the number of the place instead of its name.
int cf::CfObjectMove::equipWeapon0(u32 weaponId, u32 mount) {
    int r;
    const char* name = cf::CfBdat::getExwpTag((u16)mount);
    r = (int)cf::CfBdat::toWeaponRes(weaponId);
    this->mWeaponIds[0] = (u16)weaponId;
    this->mWeaponMounts[0] = (u16)getWeaponMount(weaponId, "def_mount", 0);
    if (r == 0) {
        this->releaseWeapon(0);
    } else {
        this->mWeaponMounts[0] = (u16)lookupExwpTag(name);
        this->setResId(6, (u32)r);
        if (this->mModel != nullptr) {
            this->requestWeapon((u32)r, 0);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

int cf::CfObjectMove::equipWeapon1(u32 weaponId, const char* mount) {
    int r = (int)cf::CfBdat::toWeaponRes(weaponId);
    this->mWeaponIds[1] = (u16)weaponId;
    this->mWeaponMounts[1] = (u16)getWeaponMount(weaponId, "def_mount", 1);
    if (r == 0) {
        this->releaseWeapon(1);
    } else {
        this->mWeaponMounts[1] = (u16)lookupExwpTag(mount);
        this->setResId(7, (u32)r);
        if (this->mModel != nullptr) {
            this->requestWeapon((u32)r, 1);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

// As equipWeapon0 for the other hand.
int cf::CfObjectMove::equipWeapon1(u32 weaponId, u32 mount) {
    int r;
    const char* name = cf::CfBdat::getExwpTag((u16)mount);
    r = (int)cf::CfBdat::toWeaponRes(weaponId);
    this->mWeaponIds[1] = (u16)weaponId;
    this->mWeaponMounts[1] = (u16)getWeaponMount(weaponId, "def_mount", 1);
    if (r == 0) {
        this->releaseWeapon(1);
    } else {
        this->mWeaponMounts[1] = (u16)lookupExwpTag(name);
        this->setResId(7, (u32)r);
        if (this->mModel != nullptr) {
            this->requestWeapon((u32)r, 1);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

// Moves the weapon to another node of the character. The conditions are tested twice.
void cf::CfObjectMove::setWeaponMount(const char* value, u32 index) {
    int result = lookupExwpTag(value);
    if (result > 0) {
        if (this->mModel != nullptr && this->mWeaponModels[index] != nullptr) {
            if (this->mModel != nullptr && this->mWeaponModels[index] != nullptr) {
                this->mModel->unlinkFromNode(this->mWeaponModels[index]);
            }
            this->mModel->linkToNamedNode(this->mWeaponModels[index], value, nullptr);
        }
    }
    this->mWeaponMounts[index] = (u16)result;
}
} // namespace cf

// name-guess: resource and sound calls handed to mRes.
void cf::CfObjectMove::playSound(int soundId, int relayId, int priority, f32 volume, f32 maxVolume) {
    mRes->playSound(soundId, relayId, priority, volume, maxVolume);
}

void cf::CfObjectMove::stopSound(int soundId, int fade) {
    mRes->stopSound(soundId, fade);
}

// Nothing calls it and it is stripped. Evidence: CfResImpl::pauseSound stands right after stopSound.
void cf::CfObjectMove::pauseSound(int soundId, bool pause, int fade) {
    mRes->pauseSound(soundId, pause, fade);
}

int cf::CfObjectMove::getSoundRecord() {
    return mRes->getSoundRecord();
}

void cf::CfObjectMove::releaseRes() {
    mRes->release();
}

void cf::CfObjectMove::reloadRes() {
    mRes->forceReload();
}

u32 cf::CfObjectMove::getSizeUnits() {
    return mRes->getSizeUnits();
}

namespace cf {


void cf::CfObjectMove::setModeChange(unsigned long bit) {
    mActBits.mModeChange = bit;
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::setTransparency(float value) {
    CfObjectModel::setTransparency(value);
    cf::CfObjectImplMove* impl = static_cast<cf::CfObjectImplMove*>(this->mImpl);
    if (impl != nullptr) {
        if (impl->getCharEffect() != nullptr) {
            cf::CCharEffect* effects = static_cast<cf::CfObjectImplMove*>(this->mImpl)->getCharEffect();
            effects->setAlpha(1.0f - value);
        }
    }
}
} // namespace cf

namespace cf {

// The object itself when it is an npc, else null.
cf::CfObjectMove* cf::CfObjectMove::getNpc() {
    if (this != nullptr && (mKindFlags & KIND_NPC) != 0) {
        return this;
    }
    return nullptr;
}
} // namespace cf

