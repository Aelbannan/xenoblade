#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfCamEvent.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // canonical isInBattle declaration
#include "kyoshin/cf/object/CfObjectModel.hpp"  // gimmick-list payload owner
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate
#include "nw4r/db/db_assert.h"  // canonical nw4r::db::Warning

#include "kyoshin/cf/CfGameManagerData.hpp"
#include <string.h>
#include <math.h>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CfRes.hpp"

using namespace cf;

// Refresh the camera vectors: zero the direction/lookat/pos block, adopt the
// source position and lookat, recompute the direction via camVecToAngles,
// and capture the resulting distance.
void CfCamEvent::resetCamConsts() {
    CfCamEventState* state = &mState;
    memset(state, 0, sizeof(*state));
    state->pos = mSmoothEye;
    state->lookat = mLookatSrc;
    state->fov = mFov;
    state->distance = camVecToAngles(&mSmoothEye, &mLookatSrc, &state->dir);
    state->dir.z = 0.0f;
}

// Reset the camera event state: rerun the vector reset, then restore the
// default factor and clear the flag word.
void CfCamEvent::resetCamEntry(int arg) {
    resetCamConsts();
    mMoveTimer = 0.0f;
    clearFollowFlags();
}

// Select a cam type id, then refresh the direction vector.
void CfCamEvent::setType(int type) {
    mType = type;
    mState.dir = *getDir();
}

// The interface for the current cam type (lookat by default).
CfCamIntf* CfCamEvent::getCamIntf() {
    static CfCamDirectionIntf sDirection;
    static CfCamLookatIntf sLookat;
    static CfCamTargetIntf sTarget;

    s32 type = mType;
    CfCamIntf* result = &sLookat;
    if (type == 8) {
        return &sLookat;
    }
    if (type == 9) {
        return &sDirection;
    }
    if (type == 10) {
        return &sTarget;
    }
    return result;
}

// Recompute the direction from the base position to the lookat point.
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
    this->clearFlag(0x1200);
    mState.dir = *dir;
    getCamIntf()->setDir(this, dir);
}

// With a source object, resolve its aim point and use it as the position.
void CfCamEvent::setPosOfs(CfObject* src, ml::CVec3* pos, int sel) {
    if (src != 0) {
        ml::CVec3 aim = camPickFollowAim(src, *pos, sel);
        setPos(&aim);
    }
}

// Same as setPosOfs, for the lookat point.
void CfCamEvent::setLookatOfs(CfObject* src, ml::CVec3* pos, int sel) {
    if (src != 0) {
        ml::CVec3 aim = camPickFollowAim(src, *pos, sel);
        setLookat(&aim);
    }
}

void CfCamEvent::setFov(float fov) {
    mState.fov = fov;
}

float CfCamEvent::getFov() {
    return mState.fov;
}

// Tests one bit of the game flag word. Retail normalises each test to a bool
// (cntlzw/srwi twice) before branching on it.
inline bool testGameFlag(u32 mask) {
    return !!(gmGameFlags & mask);
}

// Per-frame camera event update: refresh the aim/position vectors, run the
// follow hook, recompute the lookat from the source block, and gate a node
// flush on the angle trigger countdown.
void CfCamEvent::frameDriver() {
    cf::CfGameManager::stubEmptyE(0x2000);

    // Paused/cutscene gate: when flagged (or the manager state matches), run
    // the follow dispatch once and bail out.
    if (testFlag(0x04000000) != 0 || cf::CfGameManager::getNullPtrC(8) != 0) {
        if (testFlag(0x04000000) != 0) {
            this->nopVirtFloat(getFov());
            return;
        }
    }

    CScn* scene = cf::CfRes::getScene();
    if (scene == 0 || scene->getFrameDelta() == 0.0f) {
        return;
    }

    // Refresh the position/aim copies and recompute the error-checked
    // direction vector from the last lookat target.
    mEye = mState.pos;
    ml::CVec3 aim(mEye);
    ml::CVec3 pos(mState.lookat);
    mSourceMove = pos - mLastSource;
    if (mSourceMove.isErr()) {
        mSourceMove = ml::CVec3::zero;
    }

    CfObject* o164 = mTargetObj;
    if (isLiveObject(o164) == 0) {
        o164 = 0;
    }
    bool follow = false;
    u8 flagByte = mCollision;
    if (0x10 <= mType && mType <= 0x2B) {
        follow = true;
    }
    if (testGameFlag(0x00400000) || testGameFlag(0x00040000)) {
        flagByte = 0;
        follow = false;
    } else if (cf::CfGameManager::isInBattle() != 0) {
        follow = true;
    }

    if (flagByte != 0 || follow) {
        syncCamFlags(getMoveObject(o164));
        if (follow) {
            // Follow path: keep the aim point on-screen by clamping it
            // against the ground-probe results, then forward to the
            // follow hook.
            if (ScnColi_QueryVertical(&pos, 2.0f, 0.0f, 0, 0x00040000, 0) != 0) {
                ml::CVec3 probe1;
                ScnColi_CopyHitPos(&probe1, 0);
                f32 minY = probe1.y + sCamGroundProbeOffsetY;
                if (pos.y < minY) {
                    pos.y = minY;
                }
            }
            if (ScnColi_QueryVertical(&aim, 3.0f, 0.0f, 0, 0x00040000, 0) != 0) {
                ml::CVec3 probe2;
                ScnColi_CopyHitPos(&probe2, 0);
                f32 minY = 0.1f + probe2.y;
                if (aim.y < minY) {
                    aim.y = minY;
                }
            }
            smoothEye(&aim, pos);
        } else {
            // Non-follow path: pull the aim point part-way toward the
            // camera position.
            if (correctCamGround(&mState.lookat, &aim, &mSmoothEye, 0) != 0) {
                aim = (aim - mSmoothEye) * 0.5f + mSmoothEye;
                mHeightOfs = 0.0f;
            }
        }
    }

    // Copy the source block, run the camera-position hook, then compute
    // the angle between the old and new view axes (third matrix row). A turn
    // of 5 degrees or more arms the countdown for the node flush.
    ml::CMat34 srcBlock = mScnCamera->mTransform.mLocalMat;
    applyToCamera(aim, pos, 0, mState.fov, mState.dir.z);
    mSmoothEye = aim;
    mCameraMtx = mScnCamera->mTransform.mLocalMat;
    mLastSource = pos;
    mCamLookat = pos;
    if (!follow) {
        mLastAim = pos;
    }
    f32 cosAng = ml::CVec3::dot(*(const ml::CVec3*)srcBlock.m[2],
                                *(const ml::CVec3*)mScnCamera->mTransform.mLocalMat.m[2]);
    f32 ang = ml::math::acos(cosAng);
    if (ang * ml::rad2deg >= 5.0f) {
        mAngleTriggerCountdown = 1;
    }
    if (mAngleTriggerCountdown > 0 && --mAngleTriggerCountdown == 0) {
        // Flush the camera event nodes once the trigger countdown hits 0.
        for (reslist<CfObject*>::iterator it = CfGameManager::getNpcList()->begin();
             it != CfGameManager::getNpcList()->end(); ++it) {
            CfObjectModel* payload = static_cast<CfObjectModel*>(*it);
            if (payload->mModel != 0) {
                if ((payload->mObjectFlags & cf::CfObject::OBJ_DYNAMICS_RESET_OFF) == 0) {
                    resetModelDynamics(payload->mModel);
                }
                payload->mModel->setDynamicsSteps(1);
                resetModelSwing(payload->mModel);
            }
        }
    }
}

inline CfCamEvent::CfCamEvent(CfObject* target, CScnItemCamera* camera)
    : CfCamFollow(target, camera) {
    mAngleTriggerCountdown = 0;
    mCollision = 0;
    mType = 8;
    mState.dir = ml::CVec3::zero;
    copyCamState(CfGameManager::getActiveCameraObject());
    resetCamConsts();
    CfGameManager::cleanupMapEffects();
}

CfCamEvent* CfCamEvent::create(CfObject* target, CScnItemCamera* camera) {
    return new (cf::CfRes::getHeapHandle()) CfCamEvent(target, camera);
}

void CfCamDirectionIntf::update(CfCamEvent* cam) {
}

// Copy the position into both the eye and the orbit pivot.
void CfCamDirectionIntf::setPos(CfCamEvent* cam, const ml::CVec3* pos) {
    cam->mEye = *pos;
    cam->mState.pos = *pos;
}

// Set the camera direction and compute the resulting lookat target.
void CfCamDirectionIntf::setDir(CfCamEvent* cam, const ml::CVec3* dir) {
    ml::CVec3 result = camPosMinusOffset(cam->mState.pos, *dir, cam->mState.distance);
    cam->mState.lookat = result;
    cam->mState.dir = *dir;
}

// Set the lookat target and derive the direction from the base position.
void CfCamDirectionIntf::setLookat(CfCamEvent* cam, const ml::CVec3* lookat) {
    ml::CVec3 result;
    camVecToAngles(&cam->mState.pos, &cam->mState.lookat, &result);
    result.z = 0.0f;
    cam->mState.lookat = *lookat;
    cam->mState.dir = result;
}

void CfCamLookatIntf::update(CfCamEvent* cam) {
}

// Copy the position and reset the roll.
void CfCamLookatIntf::setPos(CfCamEvent* cam, const ml::CVec3* pos) {
    cam->mEye = *pos;
    cam->mState.pos = *pos;
    cam->mState.dir.z = 0.0f;
}

// Set the camera direction and compute the resulting base position.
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
