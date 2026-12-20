#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfCamEvent.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // canonical isTimerActive declaration
#include "kyoshin/cf/object/CfObjectModel.hpp"  // gimmick-list payload owner
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate
#include "nw4r/db/db_assert.h"  // canonical nw4r::db::Warning

#include "kyoshin/cf/CfGameManagerData.hpp"
#include <string.h>
#include <math.h>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

using namespace cf;

// Refresh the camera vectors: zero the direction/lookat/pos block, adopt the
// source position and lookat, recompute the direction via cfCam_vecToAngles,
// and capture the resulting distance.
void CfCamEvent::resetCamConsts() {
    CfCamEventState* state = &mState;
    memset(state, 0, sizeof(*state));
    state->pos = field_0x34;
    state->lookat = mLookatSrc;
    state->fov = unk1E0;
    state->distance = cfCam_vecToAngles(&field_0x34, &mLookatSrc, &state->dir.x);
    state->dir.z = 0.0f;
}

// Reset the camera event state: rerun the vector reset, then restore the
// default factor and clear the flag word.
void CfCamEvent::resetCamEntry(int arg) {
    resetCamConsts();
    unk238 = 0.0f;
    unk1D4 = 0;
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
    cfCam_vecToAngles(&state->pos, &state->lookat, &state->dir.x);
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
        ml::CVec3 aim;
        cfCam_pickFollowAim(&aim, src, pos, sel);
        setPos(&aim);
    }
}

// Same as setPosOfs, for the lookat point.
void CfCamEvent::setLookatOfs(CfObject* src, ml::CVec3* pos, int sel) {
    if (src != 0) {
        ml::CVec3 aim;
        cfCam_pickFollowAim(&aim, src, pos, sel);
        setLookat(&aim);
    }
}

void CfCamEvent::setFov(float fov) {
    mState.fov = fov;
}

float CfCamEvent::getFov() {
    return mState.fov;
}

// Per-frame camera event update: refresh the aim/position vectors, run the
// follow hook, recompute the lookat from the source block, and gate a node
// flush on the angle trigger countdown.
void CfCamEvent::frameDriver() {
    // All locals declared at function top: MWCC's allocation order for this
    // function matches the original TU's C-style declaration layout.
    ml::CVec3 aim;
    ml::CVec3 pos;
    ml::CVec3 diff;
    ml::CVec3 probe1;
    ml::CVec3 probe2;
    ml::CMat34 srcBlock;
    CfCamNodeList* nodeList;
    CfCamNode* node;
    cf::CfObjectModel* payload;
    CfObject* o164;
    int follow;
    u8 flagByte;
    u32 evtFlags;

    cf::CfGameManager::stubEmptyE(0x2000);

    // Paused/cutscene gate: when flagged (or the manager state matches), run
    // the follow dispatch once and bail out.
    if ((field_0x04 & 0x04000000) != 0 || cf::CfGameManager::getNullPtrC(8) != 0) {
        if ((field_0x04 & 0x04000000) != 0) {
            this->nopVirtFloat(getFov());
            return;
        }
    }

    CScn* scene = CfRes_getScene();
    if (scene == 0 || scene->getFrameDelta() == 0.0f) {
        return;
    }

    // Refresh the position/aim copies and recompute the error-checked
    // direction vector from the last lookat target.
    mEye = mState.pos;
    aim = mEye;
    pos = mState.lookat;
    diff = pos - field_0x58;
    field_0x18C = diff;
    if (field_0x18C.isErr()) {
        field_0x18C = ml::CVec3::zero;
    }

    o164 = unk164;
    if (lookupWorkAtAddr(o164) == 0) {
        o164 = 0;
    }
    follow = 0;
    flagByte = field_0x294;
    if ((u32)mType >= 0x10 && (u32)mType <= 0x2B) {
        follow = 1;
    }
    evtFlags = gmGameFlags;
    if ((evtFlags & 0x00400000) != 0 || (evtFlags & 0x00040000) != 0) {
        flagByte = 0;
        follow = 0;
    } else if (cf::CfGameManager::isTimerActive() != 0) {
        follow = 1;
    }

    if (flagByte != 0 || follow != 0) {
        syncCamFlags(func_800BBC0C(o164));
        if (follow != 0) {
            // Follow path: keep the aim point on-screen by clamping it
            // against the ground-probe results, then forward to the
            // follow hook.
            if (ScnRes_VertRayForward_E398(&pos, 0, 0x04000000, 0, 2.0f,
                              0.0f) != 0) {
                ScnRes_CopyEntryHead(&probe1, 0);
                if (pos.y < probe1.y + sCamGroundProbeOffsetY) {
                    pos.y = probe1.y + sCamGroundProbeOffsetY;
                }
            }
            ml::CVec3 probe2_unused;
            if (ScnRes_VertRayForward_E398(&aim, 0, 0x04000000, 0, 3.0f,
                              0.0f) != 0) {
                ScnRes_CopyEntryHead(&probe2, 0);
                if (aim.y < 0.1f + probe2.y) {
                    aim.y = 0.1f + probe2.y;
                }
            }
            nop07C0(&aim, &pos);
        } else {
            // Non-follow path: pull the aim point part-way toward the
            // camera position.
            if (correctCamGround(&mState.lookat, &aim, &field_0x34, 0) != 0) {
                diff = aim - field_0x34;
                probe1 = diff * 0.5f;
                aim = field_0x34 + probe1;
                unk1DC = 0.0f;
            }
        }
    }

    // Copy the source block, run the camera-position hook, then compute
    // the yaw angle from the direction vector and gate the node flush on
    // the countdown trigger.
    srcBlock = mScnCamera->mTransform.mLocalMat;
    applyRelPos(&aim, &pos, 0, mState.fov, mState.dir.z);
    field_0x34 = aim;
    unk130 = mScnCamera->mTransform.mLocalMat;
    field_0x58 = pos;
    field_0x40 = pos;
    if (follow == 0) {
        field_0x64 = pos;
    }
    const ml::CMat34& cur = mScnCamera->mTransform.mLocalMat;
    f32 ang = srcBlock.m[2][0] * cur.m[2][0] + srcBlock.m[2][1] * cur.m[2][1] + srcBlock.m[2][2] * cur.m[2][2];
    if (ang < -1.0f) {
        ang = -1.0f;
    } else if (ang > 1.0f) {
        ang = 1.0f;
    }
    if (nw4r::math::AcosRad(ang) * ml::rad2deg < 5.0f) {
        mAngleTriggerCountdown = 1;
    }
    if (mAngleTriggerCountdown > 0 && --mAngleTriggerCountdown == 0) {
        // Flush the camera event nodes once the trigger countdown hits 0.
        nodeList = reinterpret_cast<cf::CfCamNodeList*>(cf::CfGameManager::getFirstGimmick());
        node = nodeList->sentinel->next;
        while (node != reinterpret_cast<cf::CfCamNodeList*>(cf::CfGameManager::getFirstGimmick())->sentinel) {
            payload = static_cast<cf::CfObjectModel*>(node->payload);
            if (payload->mSubObj98 != 0) {
                if ((payload->mFlags68 & 0x8000) == 0) {
                    scnImN4DynStart(payload->mSubObj98);
                }
                simSetValue7E8(payload->mSubObj98, 1);
                scnImN4SetShadFlg(payload->mSubObj98);
            }
            node = node->next;
        }
    }
}

inline CfCamEvent::CfCamEvent(CfObject* target, CScnItemCamera* camera)
    : CfCamFollow(target, camera) {
    mAngleTriggerCountdown = 0;
    field_0x294 = 0;
    mType = 8;
    mState.dir = ml::CVec3::zero;
    copyCamState(CfGameManager::getActiveCameraObject());
    resetCamConsts();
    CfGameManager::cleanupMapEffects();
}

CfCamEvent* CfCamEvent::create(CfObject* target, CScnItemCamera* camera) {
    return new (CfRes_getHeapHandle()) CfCamEvent(target, camera);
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
    ml::CVec3 result;
    cfCam_posMinusOff(&result, &cam->mState.pos, dir, cam->mState.distance);
    cam->mState.lookat = result;
    cam->mState.dir = *dir;
}

// Set the lookat target and derive the direction from the base position.
void CfCamDirectionIntf::setLookat(CfCamEvent* cam, const ml::CVec3* lookat) {
    ml::CVec3 result;
    cfCam_vecToAngles(&cam->mState.pos, &cam->mState.lookat, &result.x);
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
    ml::CVec3 result;
    cfCam_posFromLookat(&result, &cam->mState.lookat, dir, cam->mState.distance);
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
    ml::CVec3 result;
    cfCam_posFromLookat(&result, &cam->mState.lookat, dir, cam->mState.distance);
    cam->mState.pos = result;
    cam->mState.dir = *dir;
}

void CfCamTargetIntf::setLookat(CfCamEvent* cam, const ml::CVec3* lookat) {
    cam->mState.lookat = *lookat;
    cam->mState.dir.z = 0.0f;
}
