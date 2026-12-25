// Auto-scaffolded catalog TU for kyoshin/cf/object/CfObjectMove
// Replace stubs with high-level C/C++ during decomp.

#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

#include "kyoshin/harness_catalog.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include <types.h>
#include "kyoshin/cf/CfTFile.hpp"

#include "kyoshin/cf/CfResObjImpl.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
// no shield needed (CfResObjImpl.hpp decl spelling aligned).
// Owning-class virtuals for the +0xC4 target (CActParamAnim family: this TU's
// mTargetC4 is the +0xD0 CActParamAnimGame). The former three declaration
// shields have been removed: CActParamAnim.hpp now declares startAnimSlot with
// the canonical (void*, int, int, int, int) shape used by this TU and its other
// callers, and the ScnColi_QueryVertical / getTransform forms visible
// here already agree; no declaration is renamed around this include any more.
// Canonical declarations live with their owning headers only.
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





// Forward declarations of functions defined below in retail order.

namespace cf {


CfObjectMove::CfObjectMove() : mAnimTarget(0) {
    // Base CfObjectModel ctor runs first, then MWCC stores the CfObjectMove
    // vtable, clears the head anim-target slot (mem-init) and constructs the
    // mAnimGame / mColi members. The body initializes the flags/fields (mActFlags becomes
    // 0x14: mNoBlend cleared, bits 4-1 = 0b1010, bit 0 cleared), the
    // 0x70C/0x710/0x6F8 arrays are zeroed, and the base vtable slot +0x18
    // (applyStateFlags) is invoked with flag 3.
    mController = 0;
    mActId = 1;
    mActTag = -1;
    mActBits.mNoBlend = 0;
    mActBits.mEye = 5;
    mActBits.mModeChange = 0;
    mControllerKind = -1;
    mShadowMono = 1;
    mMoveMode = -1;
    mPrevMoveMode = -1;
    mGroupId = 0;
    mBattleMotion = 0;
    mWeaponMotion = 0;
    mEffectResEntry = 0;
    float f = 0.0f;
    mRunSpeed = f;
    mWalkSpeed = f;
    mSpeedRate = f;
    mFadeTime = f;
    mBlocksView = 0;
    mWeaponResFile = 0;
    mWeaponMotionData = 0;
    mBattleMotionData = 0;
    mWeaponDrawn = 0;
    mShownTransparency = f;
    mTarget[2] = 0;
    mTarget[1] = 0;
    memset(mWeaponMounts, 0, sizeof(mWeaponMounts));
    memset(mWeaponIds, 0, sizeof(mWeaponIds));
    memset(mWeaponModels, 0, sizeof(mWeaponModels));
    applyStateFlags(3);
}
} // namespace cf

namespace cf {

cf::CfObjectMove::~CfObjectMove() {
    // Virtual teardown (slot +0x68) and region detach; the mColi / mAnimGame
    // member dtors and the base dtor follow implicitly.
    release();
    if (sColiManager != 0) {
        sColiManager->removeNode(&this->mColi);
    }
}
} // namespace cf

namespace cf {

// Slot 0x60: per-frame move update.
void cf::CfObjectMove::update() {
    // Per-frame movement update: run the base position/state pair, then (when
    // no menu/battle state is active) refresh the movement (updatePosition) and
    // release the two +0xC8/+0xCC targets. With a model sub-object present the
    // +0x1AC slot forwards the +0xB4/+0xB8 words, and the +0x38 sub-object
    // receives the mode-dependent advance notification before the movement
    // value is fed to the CCharEffect slot helper.
    updateResource();
    updateFade();
    if (cf::CfGameManager::isSceneLoading() == 0) {
        updatePosition();
        tickSubAnims();
    }
    if (isLookingAt() != 0) {
        cf::CfObjectModel* src = mLookAtObject;
        if (src != 0) {
            lookAtNode(src, mLookAtNode);
        }
    }
    if (mImpl != 0) {
        // Freeze everyone while the game is paused by an event; NPCs and
        // enemies keep updating under the 0x40000 mode.
        bool frozen = gmTestGameFlags(0x02040000) != 0;
        if (gmGameFlags & 0x10000000) {
            frozen = 0;
        }
        if (!frozen) {
            mImpl->updateState();
        } else if (((mKindFlags & KIND_NPC) || (mKindFlags & KIND_ENE)) && gmTestGameFlags(0x40000)) {
            mImpl->updateState();
        }
        if ((mKindFlags & KIND_PC) || (mKindFlags & KIND_ENE)) {
            bool effReady = 0;
            if (mModel != 0) {
                effReady = !mModel->mFlags.test(SCN_MODEL_TAKEN_OUT);
            }
            if (static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect() != 0) {
                bool scaleHi = 0;
                if (mModel != 0 && mModel->getTransparency() > 0.9f) {
                    scaleHi = 1;
                }
                bool pointEnable = !frozen && isVisible() != 0 && effReady && !scaleHi;
                static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect()->setVisible(pointEnable);
            }
        }
    }
}
} // namespace cf

namespace cf {


// Slot 0x6C override.
void cf::CfObjectMove::vfunc6C(const ml::CVec3* vec) {
    // Forward to the driver impl's slot +0xA8 (tail virtual call).
    if (mImpl != 0) {
        mImpl->noopA8(vec);
    }
}
} // namespace cf

namespace cf {

// Slot 0x68: release the movement targets.
void cf::CfObjectMove::release() {
    // Teardown pair (vtable +0x17C then +0x178), then release the C4 target
    // (vtable +0xE0) and the NPC movement target (vtable +0x8, flag 1),
    // clearing both pointers.
    this->releaseMotion();  // vtable +0x17C
    this->releaseModel();  // vtable +0x178
    if (this->mTarget[0] != 0) {
        // C4 target is the +0xD0 CActParamAnimGame: +0xE0 is CActParamAnim::
        // initAnimState (retail table lbl_eu_80526458, method 54).
        this->mTarget[0]->initAnimState();
        this->mTarget[0] = 0;
    }
    if (this->mController != 0) {
        delete this->mController;
        this->mController = 0;
    }
}
} // namespace cf

namespace cf {

// Slot 0x178: release the model sub-object (base impl is CfObjectModel's
// out-of-line UnkVirtualFunc1 body).
void cf::CfObjectMove::releaseModel() {
    this->releaseWeapon(0);
    this->releaseWeapon(1);
    for (int i = 0; i < 2; i++) {
        cf::CActParamAnimGame* t = this->mTarget[i + 1];
        if (t != 0) {
            if (t != 0) {
                delete t;
                this->mTarget[i + 1] = 0;
            }
        }
    }
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(this->mImpl);
    if (sub != 0 && this->mSavedEffectActs != 0) {
        if (sub->getCharEffect() != 0) {
            cf::CCharEffect* r = static_cast<cf::CfObjectImplMove*>(this->mImpl)->getCharEffect();
            r->detachBySubId(this->mModel);
        }
    }
    this->CfObjectModel::releaseModel();
    this->mObjectFlags &= ~OBJ_ANIM_READY;
    this->mColi.releaseShapes();
    if (this->mTarget[0] != 0) {
        // Same owning-class slot as above (CActParamAnim +0xE0).
        this->mTarget[0]->initAnimState();
        this->mTarget[0] = 0;
    }
}
} // namespace cf

namespace cf {


// Slot 0x17C: release the model lists.
void cf::CfObjectMove::releaseMotion() {
    // Refresh the two animation slots (+0x1CC before the release work,
    // +0x1C8 after), releasing both model lists (+0x9C from the base class
    // and +0x6D4) through the C4 target, then hop the +0xB0 sub-object's
    // vtable slot +0x24.
    this->releaseWeaponMotion();
    if (this->mMotion != 0) {
        if (this->mTarget[0] != 0) {
            this->mTarget[0]->releaseAnimObj(this->mMotion);
        }
        Scn_ReleaseItem(this->mMotion);
        this->mMotion = 0;
    }
    if (this->mBattleMotion != 0) {
        if (this->mTarget[0] != 0) {
            this->mTarget[0]->releaseAnimObj(this->mBattleMotion);
        }
        Scn_ReleaseItem(this->mBattleMotion);
        this->mBattleMotion = 0;
    }
    // Base +0x17C (Model's empty releaseModelList), called non-virtually.
    this->CfObjectModel::releaseMotion();
    this->releaseEffectRes();
    this->mRes->cancelRequests();
}
} // namespace cf


namespace cf {


void cf::CfObjectMove::releaseWeaponMotion() {
    // When the model list (0x6D8) is present, notify each of the two
    // +0xC8/+0xCC targets, release the list, and clear the list fields.
    if (mWeaponMotion != 0) {
        for (int i = 0; i < 2; i++) {
            ::CActParamAnim* t = mTarget[i + 1];
            if (t != 0) {
                t->releaseAnimObj(mWeaponMotion);
            }
        }
        Scn_ReleaseItem(mWeaponMotion);
        mWeaponMotion = 0;
        mWeaponMotionData = 0;
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::releaseEffectRes() {
    // Forward to the +0xB0 sub-object's vtable slot +0x44, then clear the
    // two resource-request fields (retail stores 0 to +0x6DC / +0x6E0).
    mRes->releaseEffectRes();
    mEffectResEntry = 0;
    mEffectResToken = 0;
}
} // namespace cf



void cf::CfObjectMove::fadeIn(float frames) {
    // 0x400 fades in, 0x800 fades out (updateFade), 0x100000 shows the model.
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
    u32 flags = mObjectFlags;
    mObjectFlags = (flags & ~OBJ_DISAPPEAR) | (OBJ_VISIBLE | OBJ_APPEAR);
    if (mModel != 0) {
        mModel->setVisible(1);
    }
    if (sColiManager != 0) {
        sColiManager->addNode(&mColi);
    }
}

void cf::CfObjectMove::disappear() {
    // With bit 0x04000000 of gmPauseFlags it is gone at once.
    u32 flags = mObjectFlags;
    flags = (flags & ~OBJ_APPEAR) | OBJ_DISAPPEAR;
    mObjectFlags = flags;
    if (gmPauseFlags & 0x04000000u) {
        // const-declared SDA global: MWCC hoists the lfs above the flag
        // store and keeps the stw/stfs order, matching retail exactly.
        float v = 0.0f;
        mObjectFlags = flags & ~OBJ_DISAPPEAR;
        mAppearAlpha = v;
    }
    if (sColiManager != 0) {
        sColiManager->removeNode(&mColi);
    }
}

namespace cf {



void cf::CfObjectMove::stopFade() {
    u32 flags = mObjectFlags;
    f32 value = 0.0f;
    mFadeTime = value;
    mObjectFlags = flags & ~(OBJ_FADE_IN | OBJ_FADE_OUT);
}
} // namespace cf

// Seconds before the resource may load (counted down in frames).
void cf::CfObjectMove::setLoadDelay(float seconds) {
    cf::CfResImpl* o = mRes;
    o->mLoadDelay = 30.0f * seconds;
}

int cf::CfObjectMove::isNearCamera() {
    // Distance/state check for the movement update (called by updateTransparency):
    // resolves the scene object, then depending on the mObjectFlags bits either
    // attaches the position region to the scene's target vector (bit 2), or
    // compares the squared distance between the position-query result and the
    // scene target against a threshold (bit 8), or attaches with a fallback
    // distance that grows when the camera/player differs from the object.
    CScnItemCamera* res;
    int result = 0;
    res = CfRes::getScene()->findCamera(-1);
    if (res != 0) {
        CScnItemCamera* scene = res;
        if (isKind(KIND_ENE)) {
            u32 w = this->mColi.mFlags;
            this->mColi.mFlags = w | 0x1000;
            result = this->mColi.hitSphere(scene->mTransform.mPrevPos, 1.0f, 0, 0);
            this->mColi.mFlags &= ~0x1000;
        } else {
            if (isKind(KIND_TBOX)) {
                ml::CVec3 diff = scene->mTransform.mPrevPos - *this->getPosVector();
                f32 distSq = nw4r::math::VEC3LenSq(diff);
                result = distSq < 3.2399998f;
            } else {
                f32 dist = 0.4f;
                if (CfCamEventManager::isBattleType() != 0) {
                    // Retail calls getCamera (0x80082B7C; camera
                    // block at CfGameManager+0xB0). The old func_800821F8
                    // placeholder name was a misattribution: 0x800821F8 is
                    // retail CfGameManager::setObjectFlags64 (a void setter).
                    cf::CfCam* mgr = cf::CfGameManager::getCamera();
                    if (mgr == 0 || this != mgr->getTarget()) {
                        dist += 1.4f;
                    }
                } else if (this != cf::CfGameManager::getPlayer(0)) {
                    dist += 1.4f;
                }
                result = this->mColi.hitSphere(scene->mTransform.mPrevPos, dist, 1, 0);
            }
        }
    }
    return result;
}


// Fade mCameraAlpha: to 0 while `arg` says the object blocks the view, to 0.7
// under bit 0x800000 of mObjectFlags, else back to 1.
void cf::CfObjectMove::updateCameraAlpha(u32 arg) {
    if (arg != 0) {
        mCameraAlpha -= 0.1f;
        if (mCameraAlpha < 0.0f) {
            mCameraAlpha = 0.0f;
        }
        return;
    }
    if ((mObjectFlags & 0x00800000) != 0) {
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




// Slot 0x64: movement-rate update.
void cf::CfObjectMove::updateFade() {
    float v = gmScene->getFrameDelta();

    // while the clamp-path clears re-read the member - retail reloads
    // mObjectFlags (lwz r0,0x68) at each clear, so keep the test value separate.
    // :: on the constants avoids the namespace-cf copy (mangled
    // 0.0f__2cf) so the SDA relocs keep the retail names.
    if (isFlagSet(OBJ_DISAPPEAR)) {
        // Decreasing state: step the +0xA4 rate down toward the low clamp.
        // mObjectFlags is reloaded at each clamp path, matching retail.
        float f = this->mAppearAlpha - 0.05f * v;
        this->mAppearAlpha = f;
        if (f <= 0.0f) {
            this->mAppearAlpha = 0.0f;
            this->mObjectFlags &= ~OBJ_DISAPPEAR;
            if (sColiManager != 0) {
                sColiManager->removeNode(&this->mColi);
            }
        }
    } else if (isFlagSet(OBJ_APPEAR)) {
        // Increasing state: step the +0xA4 rate up toward the high clamp.
        float f = this->mAppearAlpha + 0.05f * v;
        this->mAppearAlpha = f;
        if (f >= 1.0f) {
            this->mAppearAlpha = 1.0f;
            this->mObjectFlags &= ~OBJ_APPEAR;
            if (sColiManager != 0) {
                sColiManager->addNode(&this->mColi);
            }
        }
    }
    if (this->mModel != 0) {
        float spd = this->mFadeTime;
        if (spd == 0.0f) {
            spd = 1.0f;
        }
        float factor = 1.0f / spd;
        if (isFlagSet(OBJ_FADE_OUT)) {
            // Move the +0xA0 position toward the high clamp.
            float f = factor * v + this->mTransparency;
            this->mTransparency = f;
            if (f >= 1.0f) {
                this->mTransparency = 1.0f;
                this->mObjectFlags &= ~OBJ_FADE_OUT;
            }
        } else if (isFlagSet(OBJ_FADE_IN)) {
            // Move the +0xA0 position toward the low clamp.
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
    if (this->mModel == 0) {
        return;
    }
    if ((gmGameFlags & 0x02040000) == 0) {
        u32 flags = this->mKindFlags;
        if ((flags & 0x2) != 0 || (flags & 0x4) != 0 || (flags & 0x8) != 0 ||
            (flags & 0x80000000u) != 0 || (flags & 0x100) != 0) {
            int r = 0;
            if (this->mBlocksView != 0 || this->isNearCamera() != 0) {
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
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(this->mImpl);
    if (sub != 0) {
        if (sub->getCharEffect() != 0) {
            cf::CCharEffect* r = static_cast<cf::CfObjectImplMove*>(this->mImpl)->getCharEffect();
            r->setSlotAlpha(1.0f - v);
        }
    }
}


void cf::CfObjectMove::moveByController() {
    if (mController == 0) {
        return;
    }
    // Snapshot the position, then let the controller produce this frame's input.
    ml::CVec3 origPos = *getPosVector();
    CActInput* input = mController;
    input->mMoveRate = 0.0f;
    input->updateInput();
    f32 angle;
    f32 rate;
    rate = input->mMoveRate;
    angle = input->mMoveAngle;
    if (cf::CfGameManager::getPlayer(0) == this && isReady() == 0) {
        rate = 0.0f;
        mColi.setPos(&mPos);
    }
    int force = 0;
    cf::CfObjectEne* enemy = getObjectEne(this);
    if (enemy != 0 && (enemy->mSpawnFlags & 1)) {
        force = 1;
    } else if (isKind(KIND_NPC) && mMoveMode == 3) {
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
        if (!isKind(0x08000000)) {
            step.y -= 0.1f;
        }
        u32 mask = 0x44A09;
        if (isKind(KIND_PC)) {
            mask = 0x44A05;
        } else if (isKind(KIND_ENE)) {
            mask = 0x44A11;
        }
        f32 groundBias = isKind(0x08000000) ? 0.0f : -0.1f;
        ScnColi_MoveOnGround(&mPos, &step, mask, 0, 0, 0,
                      0.7f, 1.4f, groundBias, ScnColi_slopeCos45, 0.3f);
    }
    mMoveDelta = mPos - origPos;
}

void cf::CfObjectMove::updatePosition() {
    if (mModel != 0 && mMotion != 0 && (mObjectFlags & OBJ_ANIM_READY) != 0) {
        // The animation drives the object, unless an NPC's model asks for the
        // controller to do it.
        cf::CActParamAnimGame* anim = mTarget[0];
        ml::CVec3 oldPos = anim->mPos;
        if (isKind(KIND_NPC) && mModel->mFlags.test(SCN_MODEL_CULLED) && (gmGameFlags & 0x01040000) == 0 &&
            checkStateFlags8(0x1000) == 0) {
            moveByController();
            mTarget[0]->setAnimLastPos(mPos);
        } else if (isVisible() != 0) {
            mTarget[0]->tickAnimFrame();
            mPos = mTarget[0]->mPos;
            mMoveDelta = mPos - oldPos;
            mRot.y = mTarget[0]->mRotY;
        } else {
            moveByController();
            mTarget[0]->setAnimLastPos(mPos);
        }
        if (isFlagSet(0x80000000)) {
            mTarget[0]->setFlag40(1);
            mObjectFlags &= ~0x80000000;
        } else {
            mTarget[0]->setFlag40(isFlagSet(OBJ_GRAVITY_OFF));
        }
    } else if (mController != 0) {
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
    if (mModel == 0) {
        return;
    }
    int wasC4Null = mTarget[0] == 0;
    mColi.setModel(mModel);
    if (mMotion != 0 && mTarget[0] == 0) {
        // Construct the +0xD0 CActParamAnimGame sub-object as the C4 target.
        mTarget[0] = &mAnimGame;
        // Fresh C4 target is the +0xD0 CActParamAnimGame (see above).
        mTarget[0]->initAnimState();
        mTarget[0]->mObj = this;
        u32 flags = mKindFlags;
        if ((flags & 0x2) != 0) {
            if (cf::CfGameManager::getPlayer(0) == this) {
                mTarget[0]->setPcCollision();
                mTarget[0]->mClimbFlags |= 0x400;
            } else {
                mTarget[0]->setPcCollisionRaised();
            }
            mTarget[0]->mMoveFlags |= 0x4000;
            mTarget[0]->mMoveFlags = (mTarget[0]->mMoveFlags & 0xFFF5FFFF) | 0x00040000;
        } else if ((flags & 0x4) != 0) {
            mTarget[0]->setEneCollision();
        } else if ((flags & 0x8) != 0 || (flags & 0x80000000) != 0) {
            mTarget[0]->setNpcCollision();
        } else if ((flags & 0x100) != 0) {
            mTarget[0]->setPcCollision();
        }
    }
    if (mTarget[0] != 0) {
        u32 w6C = mLoadFlags;
        mObjectFlags |= OBJ_ANIM_READY;
        if ((w6C & LOAD_BATTLE_MOTION) != 0 && (mKindFlags & KIND_PC) != 0) {
            // Both model pointers are loaded before the virtual dispatch and
            // stay live across it (retail colours them into r28/r29).
            CScnItemAnim* field6D4 = mBattleMotion;
            CScnItemModel* sub98 = mModel;
            u8* anim = getBattleMotionData();
            mTarget[0]->attachAnimObj(sub98, field6D4, anim);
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
    if (mTarget[0] != 0) {
        if (wasC4Null) {
            if (mController != 0) {
                mTarget[0]->setAnimOwner(mController);
            }
            mTarget[0]->setMoveRate(*getRunSpeed());
            mTarget[0]->mRunSpeed = 0.5f * *getRunSpeed();
            mTarget[0]->setEventReceiver(mImpl);
            if ((mKindFlags & KIND_TBOX) != 0) {
                mTarget[0]->mSwimHeightOverride = 0.1f;
                mTarget[0]->mSwimDepthOverride = 0.4f;
            }
        }
        // Push the mode bytes to the CActParamAnim helper, then reset them
        // unless the busy bit is set.
        int noBlend = mActBits.mNoBlend;
        startAnimSlot(mTarget[0], mActId,
                      noBlend != 0, mActTag, 0);
        if ((mKindFlags & KIND_NPC) == 0) {
            mActId = 1;
            mActTag = -1;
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
    // Real spelling for slot 0x168 (inline alias in CfObject.hpp;
    // identical virtual dispatch to setTransparency).
    setTransparency(mTransparency);
    setRangeAlpha(1.0f);
    if (isFlagSet(OBJ_VISIBLE)) {
        setShadowVisible(isFlagSet(OBJ_SHADOW));
    }
    if (!isFlagSet(OBJ_SHADOW) && mModel->hasShadowTable() != 0) {
        setShadowVisible(1);
    }
    if ((mKindFlags & KIND_ENE) != 0) {
        CScnItemModelNw4r* sub = mModel;
        IScnPolyShadow* p = sub->mPolyShadow;
        if (p != 0) {
            p->setSlopeLimit(1, ScnColi_slopeCos45);
        }
    }
    u32 moveMode = mActBits.mEye;
    if (moveMode != 5) {
        mModel->setEyeState(moveMode);
    }
    setVisible((mObjectFlags & OBJ_VISIBLE) != 0);
    if (hasPcKind() != 0 || hasNpcKind() != 0) {
        mModel->setFixedLight(0, 0);
    } else if (hasEneKind() != 0) {
        mModel->setFixedLight(1, 0);
    } else if (hasObjKind() != 0) {
        mModel->setFixedLight(2, 0);
        u32 lightFlags = getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, "mapATR", gCurFldMapRow).b;
        if ((lightFlags & 0x2) != 0) {
            mModel->mEnvLight.mFlags.reset(CScnEnvLgtData::FLAG_GROUND);
        }
        if ((lightFlags & 0x8) != 0) {
            mModel->mEnvLight.forceIndoor(1);
        }
    }
    if (mImpl != 0) {
        mImpl->startDispatch();
    }
}

// CScnItemModelNw4r::hasShadowTable (vtable slot 0x54): the maru shadow's flag bit 3
// (u16 at +0x1678 = mMaruShadow + 0x28). Retail keeps this member's copy here
// (link order), like CScnItemModel's 0x78/0xC4/0xC8 in kyoshin TUs.
int CScnItemModelNw4r::hasShadowTable() {
    return mMaruShadow.mFlags.bit(3);
}

// Walk the two +0x6F8 animation slots; when the matching +0xC8/+0xCC
// target is missing, allocate and construct it (field_378 = slot index,
// +0x4/+0x34 = the +0x38 sub-object, +0x4F4 = self), then advance the
// animation model (setStateFlags), attach the model list via the vtable
// +0x188 query and attachAnimObj, and reset the C4 target's pages via
// getCurrentActionId + the 5-arg startAnimSlot form. Retail re-reads the
// member target for the object field writes (no register reuse), so the
// writes go through the member re-derivation.
void cf::CfObjectMove::setupWeaponActs() {
    // Walk the two +0x6F8 animation slots; both per-slot reads (the slot
    // array and the +0xC8/+0xCC target pair) index the same i so MWCC
    // strength-reduces them onto one stepped cursor.
    CScnItemModel* slot;
    for (int i = 0; i < 2; i++) {
        slot = getAttachModel(i);
        if (slot != 0 && mWeaponMotion != 0) {
            if (mTarget[i + 1] == 0) {
                // obj declared/zeroed before the allocation sequence (same
                // scheme as createController) so MWCC colours the
                // alloc result deterministically.
                cf::CActParamAnimGame* obj = 0;
                obj = new (CfRes::getHeapHandle())
                    cf::CActParamAnimGame(this);
                // Retail stores the (possibly null) result to the slot
                // BEFORE the field writes, and writes field_378 straight
                // from the alloc result; the remaining fields re-read the
                // member (no register reuse).
                mTarget[i + 1] = obj;
                obj->mSubIndex = i;
                mTarget[i + 1]->setEventReceiver(mImpl);
                mTarget[i + 1]->mParentObj = this;
            }
            if (mTarget[i + 1] != 0) {
                ((cf::CActParamAnimGame*)mTarget[i + 1])->setStateFlags();
                u8* anim = getWeaponMotionData();
                (mTarget[i + 1])->attachAnimObj(slot, mWeaponMotion, anim);
                if (mTarget[0] != 0) {
                    // Retail: bl getCurrentActionId; mr r4,r3; lwz r3,<target>;
                    // li r5/r6/r7; bl startAnimSlot.
                    startAnimSlot(mTarget[i + 1],
                                  mTarget[0]->getCurrentActionId(), 0, -1, 0);
                }
            }
        }
    }
    if (mModel != 0) {
        mModel->setOwnLight(1);
    }
}

namespace cf {







// Slot 0x108. When a 6C0 target exists and differs from the
// incoming target, release the old target (vtable +0x8, flag 1) and clear
// the slot; the redundant nested checks mirror retail's two beq targets.
// Then, when a C4 target exists, set the 6C0 slot to the incoming target,
// run the position query (vtable +0x138) and write its x component into the
// C4 target's scale fields (0x430/0x43C, then 0x434 scaled by
// 0.5f).
void cf::CfObjectMove::setController(CActInput* arg) {
    cf::CfObjectMove* moveObj = this;
    if (moveObj->mController != 0) {
        if (arg != moveObj->mController) {
            if (moveObj->mController != 0) {
                delete moveObj->mController;
                moveObj->mController = 0;
            }
            moveObj->mController = 0;
        }
    }
    if (moveObj->mTarget[0] != 0) {
        moveObj->mTarget[0]->setAnimOwner(arg);
        moveObj->mController = arg;
        float x = *moveObj->getRunSpeed();
        ::CActParamAnim* c4 = (::CActParamAnim*)moveObj->mTarget[0];
        c4->mMaxSpeed = x;
        c4->mMoveKmh = c4->mSpeedRate * x;
        float y = *moveObj->getRunSpeed();
        ::CActParamAnim* c4b = (::CActParamAnim*)moveObj->mTarget[0];
        c4b->mRunSpeed = 0.5f * y;
    } else {
        moveObj->mController = arg;
    }
}
} // namespace cf

namespace cf {

// Slot 0x10C. Allocates and constructs the movement-target object for
// the id, then dispatches it through the vtable +0x108 slot.
void cf::CfObjectMove::createController(int arg) {
    // Two separate guards (retail emits two beq targets to the epilogue; a
    // single ||-condition adds an extra branch).
    if (this->mControllerKind == arg) {
        return;
    }
    if (arg == -1) {
        return;
    }
    this->mControllerKind = (s16)arg;
    // obj declared (and zeroed) before the heap query so MWCC colours it
    // into r31 and the heap handle into r30, as in retail.
    cf::CtrlBase* obj = 0;
    u32 heap = CfRes::getHeapHandle();
    if (arg == 8) {
        // Single target variable: retail assigns the allocation result
        // straight into the tracked slot (no intermediate temporary).
        obj = new (CfRes::getAllocHandle()) cf::CtrlEnemy(this);
    } else if (arg == 9) {
        obj = new (CfRes::getAllocHandle()) cf::CtrlNpc(this);
    } else if (arg == 10) {
        obj = new (CfRes::getHeapHandle()) cf::CtrlPc(this, 0);
    } else {
        float f = this->getRotY();
        if (0 <= arg && arg <= 3) {
            obj = new (heap) cf::CtrlRemote(this, arg);
        } else if (4 <= arg && arg <= 7) {
            obj = new (heap) cf::CtrlPad(this, arg);
        }
        if (this->mController != 0) {
            this->mController->mMoveAngle = f;
        }
    }
    this->setController(obj);
}
} // namespace cf

namespace cf {

// Slot 0x114: forward an action id to the NPC movement target. When a 6C0
// target exists, record the target's +0xC0 action id
// and the incoming id in the +0x6CF/+0x6CE bytes, then dispatch the id to
// CtrlNpc::setMoveMode (ids 1,2,3,5,4 map to themselves; anything else maps to 0).
void cf::CfObjectMove::setMoveMode(int arg) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(this->mController);
    if (target != 0) {
        this->mPrevMoveMode = (u8)target->mMoveMode;
        this->mMoveMode = (u8)arg;
        if (arg == 1) {
            target->setMoveMode(1);
        } else if (arg == 2) {
            target->setMoveMode(2);
        } else if (arg == 3) {
            target->setMoveMode(3);
        } else if (arg == 5) {
            target->setMoveMode(5);
        } else if (arg == 4) {
            target->setMoveMode(4);
        } else {
            target->setMoveMode(0);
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
    if (mTarget[0] != 0) {
        mTarget[0]->setFlag40(flag);
    }
}
} // namespace cf

namespace cf {

// Slot 0x154.
void cf::CfObjectMove::setPosLocked(int flag) {
    if (flag != 0) {
        this->mObjectFlags |= OBJ_POS_LOCKED;
    } else {
        this->mObjectFlags &= ~OBJ_POS_LOCKED;
    }
    ::CActParamAnim* view = (::CActParamAnim*)this->mTarget[0];
    if (view != 0) {
        if (flag != 0) {
            view->mFlags.set(0x100);
        } else {
            view->mFlags.reset(0x100);
        }
    }
}
} // namespace cf

namespace cf {

// Retail CfObjectMove::syncNpcColi: when mKindFlags bit 3 (0x8) is set, reattach the position
// region (+0x60C) to the move position (+0x3C). (Old updatePos method body
// moved verbatim onto the retail unmangled name.)
void cf::CfObjectMove::syncNpcColi() {
    if ((mKindFlags & KIND_NPC) != 0) {
        mColi.setPos(&mPos);
    }
}
} // namespace cf

namespace cf {

// Slot 0x9C: forwards to the CfObjectModel implementation.
void cf::CfObjectMove::setPos(const ml::CVec3* vec) {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0) {
        target->setAnimSubPos(*vec);
    }
    CfObjectModel::setPos(vec);
}
} // namespace cf

namespace cf {

// Slot 0xA8. The C4 target and +0x98 sub-object are
// processed when present before the base call.
void cf::CfObjectMove::warp(const ml::CVec3* vec) {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0) {
        target->setAnimLastPos(*vec);
        if (this->mModel != 0) {
            resetModelDynamics(this->mModel);
        }
    }
    CfObjectModel::warp(vec);
}
} // namespace cf

namespace cf {

// Slot 0xB4.
void cf::CfObjectMove::setPosOnGround(const ml::CVec3* vec, float amount) {
    if (!isKind(0x08000000)) {
        // Positive &&-chain: each guard emits its own compare-and-branch
        // (the negated ||-chain made MWCC add a cror to the fcmpo).
        if (isKind(0x10000000) &&
            isKind(KIND_NPC) &&
            amount > 4.0f && gmMapId == 4u &&
            gmAreaId == 1u) {
            // Sum the incoming vector with the shared offset through
            // CVec3::operator+ (nw4r VEC3Add -> paired-single adds); the
            // copy-ctor init reproduces retail's second stack copy.
            ml::CVec3 arg = *vec + ml::CVec3(0.0f, 2.4f, 0.0f);
            CfObject::setPosOnGround(&arg, amount);
        } else {
            CfObject::setPosOnGround(vec, amount);
        }
        // Both dispatch paths raise busy bit 8.
        this->mObjectFlags |= OBJ_PUT_ON_GROUND;
    }
    if (this->mTarget[0] != 0) {
        // Two-arg call form: retail sets r4 = this+0x3C explicitly.
        this->mTarget[0]->setAnimSubPos(this->mPos);
        if (this->mModel != 0) {
            resetModelDynamics(this->mModel);
        }
    }
}
} // namespace cf

namespace cf {

// Slot 0xB8.
void cf::CfObjectMove::warpToGround(const ml::CVec3* vec, float amount) {
    if (!isKind(0x08000000)) {
        // Same positive &&-chain shape as Func25.
        if (isKind(0x10000000) &&
            isKind(KIND_NPC) &&
            amount > 4.0f && gmMapId == 4u &&
            gmAreaId == 1u) {
            ml::CVec3 arg = *vec + ml::CVec3(0.0f, 2.4f, 0.0f);
            CfObject::setPosOnGround(&arg, amount);
        } else {
            CfObject::setPosOnGround(vec, amount);
        }
        // Both dispatch paths raise busy bit 8 (retail converges here from
        // the base-call branch target before falling into the tail).
        this->mObjectFlags |= OBJ_PUT_ON_GROUND;
    }
    if (this->mTarget[0] != 0) {
        // Two-arg call form: retail sets r4 = this+0x3C (position) explicitly
        // before the call, so pass the position through the function-pointer
        // cast (the header declares the one-arg form used by Func22).
        this->mTarget[0]->setAnimLastPos(this->mPos);
        if (this->mModel != 0) {
            resetModelDynamics(this->mModel);
        }
    }
}
} // namespace cf

namespace cf {

ml::CVec3* cf::CfObjectMove::getPosVector() {
    // Both sub-objects present + busy flag bit 2 (mObjectFlags & 4) -> return a
    // pointer into the C4 target; otherwise defer to the base implementation.
    if (mModel != 0 && mMotion != 0 && (mObjectFlags & OBJ_ANIM_READY) != 0) {
        ::CActParamAnim* target = mTarget[0];
        return &target->mPos;
    }
    return CfObjectModel::getPosVector();
}
} // namespace cf

namespace cf {


// Override of setRot (+0xBC).
void cf::CfObjectMove::setRot(const ml::CVec3* vec) {
    // Z-only movement (X within epsilon but Z outside it) marks the target
    // with the 0x20 flag so its next update re-aims instead of sliding.
    if ((this->mKindFlags & KIND_OBJ) != 0) {
        if (ml::math::abs(vec->x) > ml::epsilon ||
            ml::math::abs(vec->z) > ml::epsilon) {
            ::CActParamAnim* c4 = (::CActParamAnim*)this->mTarget[0];
            if (c4 != 0) {
                c4->mFlags.set(0x20);
            }
        }
    }
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0 && (this->mObjectFlags & OBJ_ANIM_READY) != 0) {
        target->setTurnAngle(vec->y);
    }
    this->CfObjectModel::setRot(vec);
}
} // namespace cf

namespace cf {

// Slot 0xC4: base call, C4-gated setTurnAngle, 6C0 +0xC store.
void cf::CfObjectMove::setRotY(float value) {
    cf::CfObjectMove* moveObj = this;
    CfObjectModel::setRotY(value);
    ::CActParamAnim* target = (::CActParamAnim*)moveObj->mTarget[0];
    if (target != 0 && ((moveObj->mObjectFlags & OBJ_ANIM_READY) != 0)) {
        target->setTurnAngle(value);
    }
    cf::CtrlNpc* moveTarget = static_cast<cf::CtrlNpc*>(moveObj->mController);
    if (moveTarget != 0) {
        moveTarget->mMoveAngle = value;
    }
}
} // namespace cf

namespace cf {

// Slot 0xC8. Base call, then the C4 target's busy flag
// (bit 2) gates a setTurnScale call plus a +0x400 flag set (mTargetC4 is
// re-read after the call), and the 6C0 target's +0xC word receives the value.
void cf::CfObjectMove::snapRotY(float value) {
    cf::CfObjectMove* moveObj = this;
    CfObjectModel::setRotY(value);
    ::CActParamAnim* target = (::CActParamAnim*)moveObj->mTarget[0];
    if (target != 0 && ((moveObj->mObjectFlags & OBJ_ANIM_READY) != 0)) {
        setTurnScale(target, value);
        ((::CActParamAnim*)moveObj->mTarget[0])->mFlags.set(0x400);
    }
    cf::CtrlNpc* moveTarget = static_cast<cf::CtrlNpc*>(moveObj->mController);
    if (moveTarget != 0) {
        moveTarget->mMoveAngle = value;
    }
}
} // namespace cf


// Slot 0xD0: tail-calls slot 0xC4 with a scaled float argument.
void cf::CfObjectMove::setRotYDeg(float f) {
    this->setRotY(f * ml::deg2rad);
}


// Slot 0xD4: tail-calls slot 0xC8 with a scaled float argument.
void cf::CfObjectMove::snapRotYDeg(float f) {
    this->snapRotY(f * ml::deg2rad);
}

namespace cf {

// Slot 0x84: returns 1 on the null path and tail-calls the C4 target's
// vtable +0x80 with a 0 arg. The C4 target
// is the +0xD0 CActParamAnimGame, so +0x80 is CActParamAnim::
// hasReachedEnd (retail table lbl_eu_80526458, method 30) - called on
// the owning type instead of the old CfC4Target single-slot proxy (which
// emitted +0x08: retail reads 128(r12)).
int cf::CfObjectMove::isActEnd() {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0) {
        return target->hasReachedEnd(0);
    }
    return 1;
}
} // namespace cf

namespace cf {

ml::CVec3* cf::CfObjectMove::getMoveDelta() { return &mMoveDelta; }
} // namespace cf

namespace cf {

// Slot 0x134: store to self+0x6E4 and to the C4 target.
void cf::CfObjectMove::setRunSpeed(float value) {
    ::CActParamAnim* target = mTarget[0];
    mRunSpeed = value;
    if (target != 0) {
        target->mMaxSpeed = value;
        target->mMoveKmh = target->mSpeedRate * value;
    }
}
} // namespace cf

namespace cf {

// Slot 0x1D4: store to self and to the C4 target.
void cf::CfObjectMove::setWalkSpeed(float value) {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    this->mWalkSpeed = value;
    if (target != 0) {
        target->mRunSpeed = value;
    }
}
} // namespace cf

namespace cf {

// Override of CObjectParam slot +0x40: forwards to the CfObjectModel body.
const char* cf::CfObjectMove::CObjectParam_getObjectName() {
    return this->CfObjectModel::CObjectParam_getObjectName();
}
} // namespace cf


void cf::CfObjectMove::setEye(u32 value) {
    CScnItemModelNw4r* target = mModel;
    mActBits.mEye = value;
    if (target != 0) {
        target->setEyeState(mActBits.mEye);
    }
}

void cf::CfObjectMove::startAct(int anim, int noBlend, int tag, int seed) {
    // Kept for a model that is not there yet; an npc keeps it for good.
    ::CActParamAnim* target = mTarget[0];
    mActId = anim;
    mActTag = tag;
    mActBits.mNoBlend = noBlend;
    if (target != 0) {
        startAnimSlot(target, anim, noBlend, tag, seed);
        if ((mKindFlags & KIND_NPC) == 0) {
            mActId = 1;
            mActTag = -1;
            // Bitfield clear: MWCC emits the retail rlwinm r0,r0,0,27,23
            // directly (a plain `& ~0xE0` on the byte field folds the mask
            // to 27,31 via byte-range analysis).
            mActBits.mNoBlend = 0;
        }
    }
}

void cf::CfObjectMove::resetAct() {
    // Bitfield clear: MWCC emits the retail rlwinm r0,r0,0,27,23 directly
    // (a plain AND on the byte field folds the mask to 27,31).
    mActId = 1;
    mActTag = -1;
    mActBits.mNoBlend = 0;
}

namespace cf {




void cf::CfObjectMove::setActSpeed(float value) {
    for (int i = 0; i < 3; i++) {
        ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[i];
        if (target != 0) {
            target->mPlaySpeed = value;
        }
    }
}
} // namespace cf

namespace cf {

// Slots 0x8C/0x94: load from the C4 target, else the shared time source.
float cf::CfObjectMove::getActSpeed() {
    // Getter for the value setActSpeed's target writes at
    // +0x388; falls back to the shared time source when no target. The
    // getPlayClockRate is declared with its real float return in CfTFile.hpp.
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0) {
        return target->mPlaySpeed;
    }
    return getPlayClockRate();
}
} // namespace cf

namespace cf {



void cf::CfObjectMove::setActSpeedScale(float value) {
    for (int i = 0; i < 3; i++) {
        ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[i];
        if (target != 0) {
            target->mPlaySpeedScale = value;
        }
    }
}
} // namespace cf

namespace cf {

float cf::CfObjectMove::getActSpeedScale() {
    ::CActParamAnim* target = (::CActParamAnim*)this->mTarget[0];
    if (target != 0) {
        return target->mPlaySpeedScale;
    }
    return getPlayClockRate();
}
} // namespace cf

namespace cf {

// Slot 0x1E0 (script movePoint).
void cf::CfObjectMove::movePoints(u32 begin, u32 end, int count, const ml::CVec3* points, float angle) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(this->mController);
    if (target != 0) {
        target->movePoints(begin, end, count, points, angle);
    }
}
} // namespace cf

namespace cf {

// Forward the move-to request to the NPC movement target.
void cf::CfObjectMove::moveTo(const ml::CVec3* vec, float step, float angle, bool run) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(this->mController);
    if (target != 0) {
        target->moveTo(vec, step, angle, run);
    }
}
} // namespace cf

void cf::CfObjectMove::setScheduleType(u8 enable) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(mController);
    if (target != 0) {
        target->setScheduleType(enable);
    }
}

namespace cf {

// Slot 0x1E8: 1, or the CtrlNpc action-advance query result.
int CfObjectMove::isMoveEnd() const {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(mController);
    int result = 1;
    if (target != 0) {
        result = target->isMoveEnd();
    }
    return result;
}
} // namespace cf

namespace cf {

// Retail setWalkRadius (0x800BEC44, slot 0x1EC): store the
// incoming float to the +0x6C0 movement target's +0xD4 arrival range
// (ocUnit walkR feeds it the walk range).
void cf::CfObjectMove::setWalkRadius(float value) {
    cf::CtrlNpc* o = static_cast<cf::CtrlNpc*>(this->mController);
    if (o != 0) {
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
    if (target != 0) {
        target->initWalk(vec);
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::loopMotion(int arg) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(this->mController);
    if (target != 0) {
        target->loopMotion(arg);
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::corpMotion(int a, int b, int c) {
    cf::CtrlNpc* target = static_cast<cf::CtrlNpc*>(this->mController);
    if (target != 0) {
        target->corpMotion(a, b, c);
    }
}
} // namespace cf

// Script dispShadow; bit 0x20000 of mObjectFlags remembers it for the next model.
void cf::CfObjectMove::setShadowVisible(int flag) {
    if (flag != 0) {
        mObjectFlags |= OBJ_SHADOW;
    } else {
        mObjectFlags &= ~OBJ_SHADOW;
    }
    if (mModel != 0) {
        if (flag != 0) {
            mModel->setShadowType(1);
            CScnItemModelNw4r* sub = mModel;
            if (sub != 0) {
                IScnPolyShadow* p = sub->mPolyShadow;
                if (p != 0) {
                    static_cast<CScnMaruShadowNw4r*>(p)->mJointMode = (u8)mShadowMono;
                }
            }
        } else {
            mModel->setShadowType(0);
        }
    }
}

// Load the motions for the drawn weapon, or drop them.
void cf::CfObjectMove::useBattleMotion(int flag) {
    if (flag != 0) {
        mLoadFlags |= LOAD_BATTLE_MOTION;
        requestBattleMotion();
    } else {
        if (mBattleMotion != 0) {
            if (mTarget[0] != 0) {
                mTarget[0]->releaseAnimObj(mBattleMotion);
            }
            Scn_ReleaseItem(mBattleMotion);
            mBattleMotion = 0;
        }
        mLoadFlags &= ~LOAD_BATTLE_MOTION;
    }
}

namespace cf {

// The +0x38 sub-object's vtable +0xE4 is queried twice; on success the
// query result plus the five args go to CharEffRegisterSlot (int c narrows
// to the s16 slot value with the retail extsh).
void cf::CfObjectMove::startEffect(int a, u32 b, int c, u16 d, u8 e) {
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (sub != 0) {
        if (sub->getCharEffect() != 0) {
            cf::CCharEffect* r = static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect();
            r->registerSlot(a, (cf::CfObjectModel*)b, c, d, e);
        }
    }
}
} // namespace cf

namespace cf {

// Slots 0x208/0x20C/0x214: forward an index to the CCharEffect slot
// helpers. Query the +0x38 sub-object's vtable
// slot +0xE4; on a non-zero result re-run the query (retail reloads the
// sub pointer) and forward the query result plus the incoming index.
void cf::CfObjectMove::killEffect(u32 arg) {
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (sub != 0) {
        if (sub->getCharEffect() != 0) {
            cf::CCharEffect* r = static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect();
            r->setSlotBit(arg);
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::stopEffect(u32 arg) {
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (sub != 0) {
        if (sub->getCharEffect() != 0) {
            cf::CCharEffect* r = static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect();
            r->moveBit(arg);
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::clearStatusEffects() {
    // Query the +0x38 sub-object's vtable slot +0xE4; on a non-zero result
    // re-run the query (retail reloads the sub pointer) and flush the
    // character effect slots.
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (sub != 0) {
        if (sub->getCharEffect() != 0) {
            static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect()->releaseSlots0A10();
        }
    }
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::killAllEffects() {
    // Loop the counter 0..0x2B through the vtable slot +0x208 (the int-taking
    // form of killEffect, declared with retail arity on
    // CfObjectMove, so the call dispatches directly).
    for (int i = 0; i < 0x2C; i++) {
        this->killEffect(i);
    }
}
} // namespace cf

namespace cf {

// Same sub-object +0xE4 double-query scheme as getCameraAlpha,
// returning the CCharEffect slot query result (0 on the null path).
int cf::CfObjectMove::hasEffect(u32 arg) {
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (sub != 0) {
        if (sub->getCharEffect() != 0) {
            cf::CCharEffect* r = static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect();
            return r->isSlotOccupied(arg);
        }
    }
    return 0;
}
} // namespace cf

namespace cf {

void cf::CfObjectMove::setEffectsVisible(u32 arg) {
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(mImpl);
    if (sub != 0) {
        if (sub->getCharEffect() != 0) {
            cf::CCharEffect* r = static_cast<cf::CfObjectImplMove*>(mImpl)->getCharEffect();
            r->setVisible(arg);
        }
    }
}
} // namespace cf

namespace cf {

// Slot 0x1BC. Query the +0x38 sub-object's vtable
// slot +0xE4; on a non-zero result re-run the query (retail reloads the
// sub pointer) and forward the query result plus the incoming arg to
// CharEffRemoveByPtr.
void cf::CfObjectMove::removeEffect(cf::CfObjectEff* effect) {
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(this->mImpl);
    if (sub != 0) {
        if (sub->getCharEffect() != 0) {
            cf::CCharEffect* r = static_cast<cf::CfObjectImplMove*>(this->mImpl)->getCharEffect();
            r->removeByPtr(effect);
        }
    }
}
} // namespace cf

// Put the collision volume into the collision task, or take it out (script setColi).
void cf::CfObjectMove::setColiEnabled(int enabled) {
    if (sColiManager != 0) {
        if (enabled != 0) {
            sColiManager->addNode(&mColi);
        } else {
            sColiManager->removeNode(&mColi);
        }
    }
}

namespace cf {


// Slot 0x220: the CfGameManager loader result, or 0.
cf::CfObjectEff* cf::CfObjectMove::createEffect(u32 param) {
    bool cond = (this->mEffectResEntry != 0 && this->mEffectResToken != 0);
    if (cond) {
        return cf::CfGameManager::createEffectFromRes(param, this->mEffectResEntry, this->mEffectResToken);
    }
    return 0;
}
} // namespace cf

namespace cf {

// Retail requestVoice__Q22cf8CfObjectFiUlff (0x800BF204): forwards the +0x38
// sub-object (+0x28) to the voice dispatcher, or returns false when absent.
// (Old func_800BE898 forced-name label renamed onto the true retail method
// name; CfObject.hpp decl return fixed void -> bool.)
bool cf::CfObject::requestVoice(int a, u32 b, float c, float d) {
    CfObjectImplMove* sub = static_cast<CfObjectImplMove*>(mImpl);
    if (sub != 0) {
        return sub->mVoice.playGated(c, a, b);
    }
    return false;
}
} // namespace cf

int cf::CfObjectMove::isVoicePlaying(int value) {
    // Sub-object state query: returns whether the sub's +0x2C counter equals
    // `value`, or (for negative values) whether the counter is non-negative.
    CfObjectImplMove* sub = static_cast<CfObjectImplMove*>(mImpl);
    if (sub != 0) {
        if (value >= 0) {
            return (sub->mVoice.mVoiceId - value) == 0;
        }
        return ((u32)sub->mVoice.mVoiceId >> 31) ^ 1;
    }
    return 0;
}

// Retail getVoicePriority: sub-object state query - null sub-object or negative
// +0x2C counter yields -1, else the +0x30 word.
int getVoicePriority(cf::CfObjectMove* moveObj) {
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(moveObj->mImpl);
    if (sub != 0) {
        if (sub->mVoice.mVoiceId >= 0) {
            return sub->mVoice.mPriorityCheck;
        }
        return -1;
    }
    return -1;
}

namespace cf {

// Retail CfObjectMove::stopVoice: release the +0x38 sub-object's voice handle.
// (Old freeSub method body moved verbatim onto the retail unmangled name.)
void cf::CfObjectMove::stopVoice() {
    CfObjectImplMove* sub = static_cast<CfObjectImplMove*>(mImpl);
    if (sub != 0) {
        sub->mVoice.stopVoiceB();
    }
}
} // namespace cf


u16 cf::CfObjectMove::getResEntrySerial() { return mRes->mEntrySerial; }

void cf::CfObjectMove::setResEntrySerial(u16 serial) {
    cf::CfResImpl* ptr = mRes;
    ptr->mEntrySerial = serial;
}

int cf::CfObjectMove::getResEntryIndex() { return mRes->mEntryIndex; }

void cf::CfObjectMove::setResEntryIndex(s16 index) {
    cf::CfResImpl* ptr = mRes;
    ptr->mEntryIndex = index;
}

int cf::CfObjectMove::getSharedSlot() { return mRes->mSharedSlot; }

void cf::CfObjectMove::setSharedSlot(s16 slot) {
    cf::CfResImpl* ptr = mRes;
    ptr->mSharedSlot = slot;
}

namespace cf {

int cf::CfObjectMove::isReady() {
    return this->mRes->isReady();
}
} // namespace cf

namespace cf {

int cf::CfObjectMove::isModelLoaded() {
    return this->mRes->isModelLoaded();
}
} // namespace cf


 // namespace cf

namespace cf {

// Slot 0x144.
void cf::CfObjectMove::setResId(u32 idx, u32 value) {
    this->mRes->setResId(idx, value);
}
} // namespace cf

namespace cf {

// Slot 0x148.
u32 cf::CfObjectMove::getResId(u32 idx) {
    this->mRes->getResId(idx);
}
} // namespace cf

namespace cf {

// Slot 0x80.
void cf::CfObjectMove::updateResource() {
    // Double-hop through the +0xB0 sub-object's vtable slots +0x0C and
    // +0x10 (Shift-padded view: the vptr sits at object+0x10). Retail
    // reloads mRes for each call, so keep the two calls as separate
    // member accesses rather than a cached pointer.
    this->mRes->update();
    this->mRes->countEntryUsers();
}
} // namespace cf

// Inlined into useBattleMotion; the out-of-line copy was dead-stripped in
// retail, but it places the weak CfResImpl::requestBattleMotion right after
// countEntryUsers.
void cf::CfObjectMove::requestBattleMotion() {
    mRes->requestBattleMotion();
}

namespace cf {


// Slot 0x1D0. Releases the indexed +0x6F8 slot: stop its animation model through the
// +0x98 sub-object (vtable +0xC8), detach its character-effect slots via
// the +0x38 sub-object's +0xE4 query, release the model list, and clear the
// slot. Then clears the matching +0x6C flag bit (18 for slot 1, 17 for
// slot 0).
void cf::CfObjectMove::releaseWeapon(int index) {
    cf::CfObjectMove* moveObj = this;
    if (index < 2) {
        if (moveObj->mWeaponModels[index] != 0) {
            if (moveObj->mModel != 0) {
                moveObj->mModel->unlinkFromNode(moveObj->mWeaponModels[index]);
            }
            cf::CfObjectImplMove* sub38 = static_cast<cf::CfObjectImplMove*>(moveObj->mImpl);
            if (sub38 != 0) {
                if (sub38->getCharEffect() != 0) {
                    cf::CCharEffect* q = static_cast<cf::CfObjectImplMove*>(moveObj->mImpl)->getCharEffect();
                    q->detachBySubId(moveObj->mWeaponModels[index]);
                }
            }
            Scn_ReleaseItem(moveObj->mWeaponModels[index]);
            moveObj->mWeaponModels[index] = 0;
        }
        if (index == 1) {
            moveObj->mLoadFlags &= ~LOAD_WEAPON1;
        } else {
            moveObj->mLoadFlags &= ~LOAD_WEAPON0;
        }
    }
}
} // namespace cf

namespace cf {

// Slot 0x158: forwards to the CfObjectModel implementation.
void cf::CfObjectMove::setVisible(int flag) {
    CfObjectModel::setVisible(flag);
    if ((this->mKindFlags & KIND_NPC) != 0 && flag == 0 && sColiManager != 0) {
        // flag is provably 0 here, so the attach path never runs; it is
        // retained because retail emits both sides of the inner flag test
        // (one cmpwi in cr1 serves both tests, with attach as the
        // fall-through).
        if (flag != 0) {
            sColiManager->addNode(&this->mColi);
        } else {
            sColiManager->removeNode(&this->mColi);
        }
    }
}
} // namespace cf

namespace cf {

// Slot 0x1C0. Raises bit 21 of mObjectFlags (or
// clears bit 21 when the flag is 0), then walks the two +0x6F8 slots,
// forwarding the flag to each whose +0x7A4 bit 1 differs.
void cf::CfObjectMove::setWeaponVisible(int flag) {
    if (flag != 0) {
        this->mObjectFlags |= OBJ_WEAPON_VISIBLE;
    } else {
        this->mObjectFlags &= ~OBJ_WEAPON_VISIBLE;
    }
    for (int i = 0; i < 2; i++) {
        CScnItemModelNw4r* s = static_cast<CScnItemModelNw4r*>(this->mWeaponModels[i]);
        if (s != 0) {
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


// Slot 0xE4. Teardown/init sequence: base model funcs 2 and 1 (vtable
// +0x17C/+0x178), then the +0x1D0 slot (releaseWeapon) with
// flags 0 and 1, the +0x90/+0x94 word pair is cleared, and the argument goes
// to the +0x18C slot (requestModel), whose result is returned.
int cf::CfObjectMove::loadModel(u32 id) {
    releaseMotion();  // vtable +0x17C
    releaseModel();  // vtable +0x178
    releaseWeapon(0);
    releaseWeapon(1);
    mModelData = 0;
    mMotionData = 0;
    return requestModel(id);
}
} // namespace cf

namespace cf {

// Slot 0xE8: releases the model list (vtable +0x17C), clears the +0x94 word
// and forwards the argument to the +0xB0 sub-object's vtable slot +0x4C.
int cf::CfObjectMove::loadMotion(u32 arg) {
    releaseMotion();
    mMotionData = 0;
    return mRes->requestMotion(arg);
}
} // namespace cf

// Inlined into the CfObject_armAnimSlot* family; the out-of-line copy was
// dead-stripped in retail, but it places the weak CfResImpl::requestWeapon
// right after requestMotion.
void cf::CfObjectMove::requestWeapon(u32 id, u32 hand) {
    mRes->requestWeapon(id, hand);
}

// Where a weapon hangs while it is not drawn: number of the mount node
// (weapon table, column def_mount). hand: 0 right, 1 left.
u32 getWeaponDefMount(u32 id, u32 hand) {
    return bdatBitFromCol(id, "def_mount", hand);
}

// Name of the mount node of the weapon in one hand.
const char* cf::CfObjectMove::getDefMountName(u32 hand) {
    u32 result = bdatBitFromCol(mWeaponIds[hand], "def_mount", hand);
    return cf::CfBdat::getBdatStringEntry((u16)result);
}


const char* cf::CfObjectMove::getBatMountName(u32 hand) {
    u32 result = bdatBitFromCol(mWeaponIds[hand], "bat_mount", hand);
    return cf::CfBdat::getBdatStringEntry((u16)result);
}

// The same in battle (column bat_mount).
u32 getWeaponBatMount(u32 id, u32 hand) {
    return bdatBitFromCol(id, "bat_mount", hand);
}

void cf::CfObjectMove::setResSuspended(int suspended) {
    mRes->setSuspended(suspended);
}

namespace cf {

// Slots 0xEC/0xF8 (bdat id, slot index). Both look up the id via resolveWpnTok, record
// the id and the column-0x7 result in the +0x710/+0x70C u16 arrays, then
// either clear the slot (vtable +0x1D0 with a 0/1 flag) or arm it (vtable
// +0x144 with the bdat result) plus the +0xB0 sub-object's vtable +0x3C.
// func_800BF7A0 uses slot 0 / flags 6,0; func_800BF980 slot 1 / flags 7,1.
int cf::CfObjectMove::equipWeapon0(u32 arg1, const char* arg2) {
    int r = (int)cf::CfBdat::resolveWpnTok(arg1);
    this->mWeaponIds[0] = (u16)arg1;
    this->mWeaponMounts[0] = (u16)bdatBitFromCol(arg1, "def_mount", 0);
    if (r == 0) {
        this->releaseWeapon(0);
    } else {
        this->mWeaponMounts[0] = (u16)lookupExwpTag(arg2);
        this->setResId(6, (u32)r);
        if (this->mModel != 0) {
            this->requestWeapon((u32)r, 0);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

// Slot 0xF0 (bdat id, slot index). Unlike the 39/42 pair the slot
// index is first converted to a name (CfBdat::getBdatStringEntry) and the arm
// path feeds that name back through lookupExwpTag. Slot 0 / flags 6,0.
int cf::CfObjectMove::equipWeapon0(u32 arg1, u32 arg2) {
    int r;
    const char* name;
    name = cf::CfBdat::getBdatStringEntry((u16)arg2);
    r = (int)cf::CfBdat::resolveWpnTok(arg1);
    this->mWeaponIds[0] = (u16)arg1;
    this->mWeaponMounts[0] = (u16)bdatBitFromCol(arg1, "def_mount", 0);
    if (r == 0) {
        this->releaseWeapon(0);
    } else {
        this->mWeaponMounts[0] = (u16)lookupExwpTag(name);
        this->setResId(6, (u32)r);
        if (this->mModel != 0) {
            this->requestWeapon((u32)r, 0);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

int cf::CfObjectMove::equipWeapon1(u32 arg1, const char* arg2) {
    int r = (int)cf::CfBdat::resolveWpnTok(arg1);
    this->mWeaponIds[1] = (u16)arg1;
    this->mWeaponMounts[1] = (u16)bdatBitFromCol(arg1, "def_mount", 1);
    if (r == 0) {
        this->releaseWeapon(1);
    } else {
        this->mWeaponMounts[1] = (u16)lookupExwpTag(arg2);
        this->setResId(7, (u32)r);
        if (this->mModel != 0) {
            this->requestWeapon((u32)r, 1);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

// Slot 0xFC (bdat id, slot index). Same name round-trip as
// equipWeapon0 but slot 1 / flags 7,1. r is declared first so
// MWCC colours it into r31 (retail keeps r in r31, the func_801424A8
// result in r30).
int cf::CfObjectMove::equipWeapon1(u32 arg1, u32 arg2) {
    int r;
    const char* name;
    name = cf::CfBdat::getBdatStringEntry((u16)arg2);
    r = (int)cf::CfBdat::resolveWpnTok(arg1);
    this->mWeaponIds[1] = (u16)arg1;
    this->mWeaponMounts[1] = (u16)bdatBitFromCol(arg1, "def_mount", 1);
    if (r == 0) {
        this->releaseWeapon(1);
    } else {
        this->mWeaponMounts[1] = (u16)lookupExwpTag(name);
        this->setResId(7, (u32)r);
        if (this->mModel != 0) {
            this->requestWeapon((u32)r, 1);
        }
    }
    return 1;
}
} // namespace cf

namespace cf {

// Slot 0x104 (bdat name/id, slot index). Look up the id via
// lookupExwpTag; when positive and the +0x98 sub-object and the indexed
// +0x6F8 slot both exist, stop the slot's animation model (vtable +0xC8) and
// re-arm it with the name (vtable +0xC4, flag 0). Retail re-tests the same
// two conditions around the first call (MWCC reuses the cr1/cr0 results), and
// reloads both sub-object pointers from memory after the call (no callee-saved
// registers free), so the members are re-read at each use site. The id is
// finally stored as a u16 in the +0x70C slot array.
void cf::CfObjectMove::setWeaponMount(const char* value, u32 index) {
    int result = lookupExwpTag(value);
    if (result > 0) {
        if (this->mModel != 0 && this->mWeaponModels[index] != 0) {
            if (this->mModel != 0 && this->mWeaponModels[index] != 0) {
                this->mModel->unlinkFromNode(this->mWeaponModels[index]);
            }
            this->mModel->linkToNamedNode(this->mWeaponModels[index], value, 0);
        }
    }
    this->mWeaponMounts[index] = (u16)result;
}
} // namespace cf

// name-guess: resource and sound calls handed to the resource driver
// (CfResImpl).
void cf::CfObjectMove::playSound(int soundId, int arg3, int priority, f32 volume, f32 maxVolume) {
    mRes->playSound(soundId, arg3, priority, volume, maxVolume);
}

void cf::CfObjectMove::stopSound(int soundId, int fade) {
    mRes->stopSound(soundId, fade);
}

// Nothing calls it, so retail dead-stripped it, but it places the weak
// CfResImpl::pauseSound right after stopSound.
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

// Slot 0x168. Base call first, then the usual +0x38
// sub-object +0xE4 double-query; on success call the camera-time helper
// with (query result, 1.0f - value).
void cf::CfObjectMove::setTransparency(float value) {
    CfObjectModel::setTransparency(value);
    cf::CfObjectImplMove* sub = static_cast<cf::CfObjectImplMove*>(this->mImpl);
    if (sub != 0) {
        if (sub->getCharEffect() != 0) {
            cf::CCharEffect* r = static_cast<cf::CfObjectImplMove*>(this->mImpl)->getCharEffect();
            r->setSlotAlpha(1.0f - value);
        }
    }
}
} // namespace cf

namespace cf {

// The object itself when it is an npc, else null.
cf::CfObjectMove* cf::CfObjectMove::getNpc() {
    if (this != NULL && (mKindFlags & KIND_NPC) != 0) {
        return this;
    }
    return NULL;
}
} // namespace cf

