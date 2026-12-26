#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfCamEvent.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "monolib/util/MemManager.hpp"
#include "nw4r/db/db_assert.h"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include <string.h>
#include <math.h>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"

using namespace cf;

// Take over the pose of the follow camera.
void CfCamEvent::resetConsts() {
    CfCamEventState* state = &mState;
    memset(state, 0, sizeof(*state));
    state->pos = mSmoothEye;
    state->lookat = mLookatSrc;
    state->fov = mFov;
    state->distance = camVecToAngles(&mSmoothEye, &mLookatSrc, &state->dir);
    state->dir.z = 0.0f;
}

void CfCamEvent::resetView(int flag) {
    resetConsts();
    mMoveTimer = 0.0f;
    clearFollowFlags();
}

void CfCamEvent::setType(int type) {
    mType = type;
    mState.dir = *getDir();
}

// The interface for the type of the camera (look-at by default).
CfCamIntf* CfCamEvent::getCamIntf() {
    static CfCamDirectionIntf sDirection;
    static CfCamLookatIntf sLookat;
    static CfCamTargetIntf sTarget;

    s32 type = mType;
    CfCamIntf* result = &sLookat;
    if (type == TYPE_LOOKAT) {
        return &sLookat;
    }
    if (type == TYPE_DIRECTION) {
        return &sDirection;
    }
    if (type == TYPE_TARGET) {
        return &sTarget;
    }
    return result;
}

// The direction from the position to the look-at point, worked out anew.
ml::CVec3* CfCamEvent::getDir() {
    CfCamEventState* state = &mState;
    camVecToAngles(&state->pos, &state->lookat, &state->dir);
    return &state->dir;
}

void CfCamEvent::setPos(const ml::CVec3* pos) {
    getCamIntf()->setPos(this, pos);
}

void CfCamEvent::setLookat(const ml::CVec3* lookat) {
    mState.lookat = *lookat;
    getCamIntf()->setLookat(this, lookat);
}

void CfCamEvent::setRotX(f32 rot) {
    ml::CVec3* dir = &mState.dir;
    dir->x = rot;
    getCamIntf()->setDir(this, dir);
}

void CfCamEvent::setRotY(f32 rot) {
    ml::CVec3* dir = &mState.dir;
    dir->y = rot;
    getCamIntf()->setDir(this, dir);
}

void CfCamEvent::setDir(const ml::CVec3* dir) {
    mState.unk2C = 0.0f;
    this->clearFlag(CAM_TURNING | CAM_PITCH_FADING);
    mState.dir = *dir;
    getCamIntf()->setDir(this, dir);
}

// Set the position to a point given in the axes of `src`.
void CfCamEvent::setPosOfs(CfObject* src, ml::CVec3* pos, int sel) {
    if (src != nullptr) {
        ml::CVec3 aim = camGetObjectPoint(src, *pos, sel);
        setPos(&aim);
    }
}

// The same for the look-at point.
void CfCamEvent::setLookatOfs(CfObject* src, ml::CVec3* pos, int sel) {
    if (src != nullptr) {
        ml::CVec3 aim = camGetObjectPoint(src, *pos, sel);
        setLookat(&aim);
    }
}

void CfCamEvent::setFov(float fov) {
    mState.fov = fov;
}

float CfCamEvent::getFov() {
    return mState.fov;
}

// Tests one bit of gmGameFlags. `!= 0` in place of `!!` changes the code.
inline bool testGameFlag(u32 mask) {
    return !!(gmGameFlags & mask);
}

// Once per frame: keep the camera out of the water and the walls (always in a battle, otherwise when the camera table
// asks for it), and hand the pose to the scene camera. When the view turns by 5 degrees or more at once, the swinging
// parts of the NPCs are reset in the next frame.
void CfCamEvent::update() {
    cf::CfGameManager::stubEmptyE(0x2000);

    if (testFlag(CAM_EVENT_DRIVEN) != 0 ||
        cf::CfGameManager::testDebugFlag(cf::CfGameManager::DEBUG_FLAG_CAMERA) != 0) {
        if (testFlag(CAM_EVENT_DRIVEN) != 0) {
            this->nopVirtFloat(getFov());
            return;
        }
    }

    CScn* scene = cf::CfRes::getScene();
    if (scene == nullptr || scene->getFrameDelta() == 0.0f) {
        return;
    }

    mEye = mState.pos;
    ml::CVec3 eye(mEye);
    ml::CVec3 lookat(mState.lookat);
    mSourceMove = lookat - mLastSource;
    if (mSourceMove.isErr()) {
        mSourceMove = ml::CVec3::zero;
    }

    CfObject* target = mTargetObj;
    if (!isLiveObject(target)) {
        target = nullptr;
    }
    bool isBattle = false;
    u8 collides = mCollision;
    if (TYPE_BATTLE_FIRST <= mType && mType <= TYPE_BATTLE_LAST) {
        isBattle = true;
    }
    if (testGameFlag(GAME_FLAG_EVENT) || testGameFlag(GAME_FLAG_EVENT_STARTED)) {
        collides = 0;
        isBattle = false;
    } else if (cf::CfGameManager::isInBattle()) {
        isBattle = true;
    }

    if (collides != 0 || isBattle) {
        updateFollowFlags(getMoveObject(target));
        if (isBattle) {
            // Both points stay above the water.
            if (ScnColi_QueryVertical(&lookat, 2.0f, 0.0f, 0, SCN_COLI_WATER, 0) != 0) {
                ml::CVec3 surface;
                ScnColi_CopyHitPos(&surface, 0);
                f32 minY = surface.y + cfCamWaterMargin;
                if (lookat.y < minY) {
                    lookat.y = minY;
                }
            }
            if (ScnColi_QueryVertical(&eye, 3.0f, 0.0f, 0, SCN_COLI_WATER, 0) != 0) {
                ml::CVec3 surface;
                ScnColi_CopyHitPos(&surface, 0);
                f32 minY = 0.1f + surface.y;
                if (eye.y < minY) {
                    eye.y = minY;
                }
            }
            smoothEye(&eye, lookat);
        } else {
            // A wall was in the way: only halfway from the last position.
            if (avoidWalls(&mState.lookat, &eye, &mSmoothEye, 0) != 0) {
                eye = (eye - mSmoothEye) * 0.5f + mSmoothEye;
                mHeightOfs = 0.0f;
            }
        }
    }

    // The third row is the direction of the view.
    ml::CMat34 lastMtx = mScnCamera->mTransform.mLocalMat;
    applyToCamera(eye, lookat, 0, mState.fov, mState.dir.z);
    mSmoothEye = eye;
    mCameraMtx = mScnCamera->mTransform.mLocalMat;
    mLastSource = lookat;
    mCamLookat = lookat;
    if (!isBattle) {
        mLastAim = lookat;
    }
    f32 cosAngle = ml::CVec3::dot(lastMtx.getRow(2),
                                mScnCamera->mTransform.mLocalMat.getRow(2));
    f32 angle = ml::math::acos(cosAngle);
    if (angle * ml::rad2deg >= 5.0f) {
        mDynamicsResetDelay = 1;
    }
    if (mDynamicsResetDelay > 0 && --mDynamicsResetDelay == 0) {
        for (reslist<CfObject*>::iterator it = CfGameManager::getNpcList()->begin();
             it != CfGameManager::getNpcList()->end(); ++it) {
            CfObjectModel* npc = static_cast<CfObjectModel*>(*it);
            if (npc->mModel != nullptr) {
                if ((npc->mObjectFlags & cf::CfObject::OBJ_DYNAMICS_RESET_OFF) == 0) {
                    npc->mModel->resetDynamics();
                }
                npc->mModel->setDynamicsSteps(1);
                npc->mModel->resetSwing();
            }
        }
    }
}

inline CfCamEvent::CfCamEvent(CfObject* target, CScnItemCamera* camera)
    : CfCamFollow(target, camera) {
    mDynamicsResetDelay = 0;
    mCollision = 0;
    mType = TYPE_LOOKAT;
    mState.dir = ml::CVec3::zero;
    copyCamState(CfGameManager::getFollowCamera());
    resetConsts();
    CfGameManager::markMapDirty();
}

CfCamEvent* CfCamEvent::create(CfObject* target, CScnItemCamera* camera) {
    return new (cf::CfRes::getHeapHandle()) CfCamEvent(target, camera);
}

void CfCamDirectionIntf::update(CfCamEvent* cam) {
}

void CfCamDirectionIntf::setPos(CfCamEvent* cam, const ml::CVec3* pos) {
    cam->mEye = *pos;
    cam->mState.pos = *pos;
}

// The look-at point moves with the direction.
void CfCamDirectionIntf::setDir(CfCamEvent* cam, const ml::CVec3* dir) {
    ml::CVec3 result = camPosMinusOffset(cam->mState.pos, *dir, cam->mState.distance);
    cam->mState.lookat = result;
    cam->mState.dir = *dir;
}

void CfCamDirectionIntf::setLookat(CfCamEvent* cam, const ml::CVec3* lookat) {
    ml::CVec3 result;
    camVecToAngles(&cam->mState.pos, &cam->mState.lookat, &result);
    result.z = 0.0f;
    cam->mState.lookat = *lookat;
    cam->mState.dir = result;
}

void CfCamLookatIntf::update(CfCamEvent* cam) {
}

void CfCamLookatIntf::setPos(CfCamEvent* cam, const ml::CVec3* pos) {
    cam->mEye = *pos;
    cam->mState.pos = *pos;
    cam->mState.dir.z = 0.0f;
}

// The position moves with the direction.
void CfCamLookatIntf::setDir(CfCamEvent* cam, const ml::CVec3* dir) {
    ml::CVec3 result = camPosFromLookat(cam->mState.lookat, *dir, cam->mState.distance);
    cam->mState.pos = result;
    cam->mState.dir = *dir;
}

void CfCamLookatIntf::setLookat(CfCamEvent* cam, const ml::CVec3* lookat) {
    cam->mState.lookat = *lookat;
    cam->mState.dir.z = 0.0f;
}

void CfCamTargetIntf::update(CfCamEvent* cam) {
}

void CfCamTargetIntf::setPos(CfCamEvent* cam, const ml::CVec3* pos) {
    cam->mEye = *pos;
    cam->mState.pos = *pos;
    cam->mState.dir.z = 0.0f;
}

void CfCamTargetIntf::setDir(CfCamEvent* cam, const ml::CVec3* dir) {
    ml::CVec3 result = camPosFromLookat(cam->mState.lookat, *dir, cam->mState.distance);
    cam->mState.pos = result;
    cam->mState.dir = *dir;
}

void CfCamTargetIntf::setLookat(CfCamEvent* cam, const ml::CVec3* lookat) {
    cam->mState.lookat = *lookat;
    cam->mState.dir.z = 0.0f;
}
