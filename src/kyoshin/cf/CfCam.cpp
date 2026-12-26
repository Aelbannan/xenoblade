#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfCam.hpp"
#include "kyoshin/cf/IResInfo.hpp"  // isPauseFlagSet
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "monolib/scn/ScnColi.hpp"
#include <types.h>
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/cf/ICamControl.hpp" // cam-control dispatch helpers (owning header)
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CmTextProc.hpp" // textDebugPrint
#include "monolib/coli/ColiShape.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/scn/CScn.hpp" // CScn::getFrameDelta
#include "monolib/util/MemManager.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/CGameOption.hpp"

#include <nw4r/math.h>
#include <math.h>
#include <string.h>
#include "monolib/math.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "monolib/scn/CScnItemCamera.hpp"

#include "monolib/device/CDeviceRemotePad.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include <revolution/mtx/quat.h>
#include <revolution/mtx/mtxvec.h>
#include "kyoshin/menu/CMenuBattleCommu.hpp"
#include "kyoshin/cf/CfRes.hpp"


// Tuning values, named after what they are used for (name-guess). Several share a value, so they are separate
// mutable floats.
float cfCamLiftScale = 1.25f;
float cfCamYawSpeed = 0.07f;
float cfCamYawAccel = 0.3f;
float cfCamPitchAccel = 0.3f;
float cfCamInputDecay = 0.65f;
float cfCamDefaultPitch = 7.5f;
float cfCamFov = 40.0f;
float cfCamWallMargin = 0.5f;
float sCamGroundProbeOffsetY = 0.5f;
float cfCamVar_1p0f = 1.0f;
float cfCamDefaultDistance = 8.0f;
float cfCamMinDistance = 2.0f;
float cfCamVar_20p0f = 20.0f;
float cfCamWarpDistance = 20.0f;
float cfCamVar_0p25f = 0.25f;
float cfCamPitchSpeed = 0.07f;
float cfCamYawStepMax = 24.0f;
u32 cfCamHistoryCount = 4;
float cfCamBlendGain = 0.3f;
float cfCamBlendGainIdle = 0.25f;
float cfCamMaxDistanceLag = 0.5f;
float cfCamTurnFramesMin = 12.0f;
float cfCamTurnFramesMax = 18.0f;
float cfCamTrackFrames = 30.0f;
float cfCamSlopePitchUp = 20.0f;
float cfCamSlopePitchDown = 30.0f;
float cfCamFallPitch = 45.0f;
u32 cfCamHeightType = 1;
float cfCamZoomSpeed = 0.13f;
float cfCamSlopeFrames = 30.0f;
u8 cfCamFlattenHistory = 1;
float cfCamWaterBlend = 0.4f;
// Default camera state. The initialisers run in this order in the static initialiser.
ml::CVec3 sCameraDefaults(0.0f, 1.1f, 0.0f); // default look-at offset
float cfCamHeadPitch = ml::math::degToRad(-4.5f);
float cfCamHeadYawOfs = ml::math::degToRad(20.0f);
float cfCamLiftScaleInv = 1.0f / cfCamLiftScale;
const float cfCamMaxPitch = ml::math::degToRad(70.0f);
float cfCamMinPitch = ml::math::degToRad(-80.0f);
float cfCamTuneScratch5 = 0;
u8 cfCamInitGate = 0;
u8 cfCamTuneInitFlag = 0;
ml::CVec3 cfCamLookatOffset(sCameraDefaults);
float cfCamFollowDistance = cfCamDefaultDistance;
ml::CVec3 cfCamFollowRelativePos(ml::math::degToRad(cfCamDefaultPitch), 0.0f, 0.0f);
float cfCamFollowDistanceMirror = cfCamDefaultDistance;
ml::CVec3 cfCamFollowRelativePosMirror(ml::math::degToRad(cfCamDefaultPitch), 0.0f, 0.0f);
cf::CfCamFollow* cfCamActiveInstance = nullptr;
CfCamEventManager* cfCamEventManagerPtr = nullptr;
ml::CVec3 cfCamProbeVec(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamProbeNormal(0.0f, 1.0f, 0.0f);
ml::CVec3 cfCamUnusedVec(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamWaterPos(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamWaterNormal(0.0f, 0.0f, 0.0f);
cf::CfCamSaveState cfCamStateBackupBuffer;

// Default camera shakes: three separate objects (the static initialiser addresses each from its own
// base); only the first one is used by code that survived the link.
CamShakeParams sCamShakeParamsA = {
    1.0f, ml::CVec3(0.01f, 0.01f, 0.0f), ml::CVec3(0.05f, 0.05f, 0.0f), 0.0f, 1.5f, 1.0f, 0.2f, 1.0f, 1.0f
};
CamShakeParams sCamShakeParamsB = {
    2.0f, ml::CVec3(0.02f, 0.1f, 0.0f), ml::CVec3(0.0f, 1.0f, 0.0f), 0.0f, 1.5f, 0.0f, 1.0f, 0.5f, 0.5f
};
CamShakeParams sCamShakeParamsC = {
    2.0f, ml::CVec3(0.01f, 0.05f, 0.0f), ml::CVec3(0.0f, 0.5f, 0.0f), 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.5f
};
// Camera-depth bdat table names (CfCam::reloadDefaults indexes it by camera id).
const char* sCamBdatTableNameTable[3] = {"High", "Normal", "Low"};

// Set the default look-at height and pitch from the opt_camlist columns at<name> and pitch<name>, where
// the name is the camera height (High, Normal, Low) and the row is the one of the camera's target.
// With resetAngles set the camera also turns back to its default angles (CAM_RESET_PITCH).
void cf::CfCam::reloadDefaults(int heightType, int resetAngles) {
    cfCamHeightType = heightType;
    int col = 1;
    // The getter is called twice.
    if (cf::CfGameManager::getActiveCameraObject() != nullptr) {
        cf::CfCam* cam = cf::CfGameManager::getActiveCameraObject();
        cf::CfObject* ret = cam->getTarget();
        if (ret != nullptr) {
            col = ret->mDataIndex;
        }
    }

    BdatHeader* table = CBdat::getFP("opt_camlist");
    ml::FixStr<32> heightCol("at");
    ml::FixStr<32> pitchCol("pitch");
    const char** suffix = &sCamBdatTableNameTable[heightType];
    heightCol += *suffix;
    pitchCol += *suffix;

    f32 height = 0.01f * getBdatStringColumnValue(table, heightCol.c_str(), col).s;
    f32 pitch = 0.1f * getBdatStringColumnValue(table, pitchCol.c_str(), col).s;
    cfCamLookatOffset.y = height;
    cfCamDefaultPitch = pitch;

    if (resetAngles != 0) {
        cf::CfCam* state = cf::CfGameManager::getCamera();
        if (state != nullptr) {
            state->mFlags.mBits |= CAM_RESET_PITCH;
        }
    }
}

// Take the camera speeds from the game options.
void cf::CfCam::loadTuneTable() {
    const CGameOption* inst = CGameOption::getInstance();
    unsigned int idx3 = inst->mCameraSpeedX;
    cfCamYawSpeed = cfCamYawSpeeds[idx3];
    unsigned int idx2 = inst->mCameraSpeedY;
    cfCamPitchSpeed = cfCamPitchSpeeds[idx2];
    cfCamYawAccel = 0.045f;
    cfCamPitchAccel = 0.045f;
    cfCamInputDecay = 0.65f;
}
// Take the zoom speed from the game options.
void cf::CfCam::loadZoomSpeed() {
    const CGameOption* inst = CGameOption::getInstance();
    unsigned char idx = inst->mCameraZoomSpeed;
    cfCamZoomSpeed = cfCamZoomSpeeds[idx];
}

// name-guess: a second copy of CMat34::getTranslation, used only by updateMotionPos.
inline ml::CVec3 camGetMtxTrans(const ml::CMat34& mtx) {
    return ml::CVec3(mtx.m[0][3], mtx.m[1][3], mtx.m[2][3]);
}

// Set the camera constants and load everything that depends on the game options.
void cf::CfCam::initCamConsts(int heightType, int resetAngles) {
    cfCamDefaultDistance = 8.0f;
    cfCamSlopePitchUp = 2e+01f;
    cfCamSlopePitchDown = 3e+01f;
    cfCamHistoryCount = 4;
    cfCamTurnFramesMin = 12.0f;
    cfCamTurnFramesMax = 18.0f;
    cfCamTuneInitFlag = 0;
    cfCamLiftScale = 1.25f;
    cfCamLiftScaleInv = 1.0f / cfCamLiftScale;
    cfCamMinPitch = ml::deg2rad * -40.0f;
    loadTuneTable();
    loadZoomSpeed();
    reloadDefaults(heightType, resetAngles);
}
// name-guess, stripped. Evidence: its callees isZero, abs, length and `*= float` stand here, between initCamConsts and
// camSineBlend, though nothing before updateLiftOffset calls them. What it did with them is a guess: shorten a vector that
// is longer than the limit.
void cfCam_limitLength(ml::CVec3& vec, f32 limit) {
    if (!vec.isZero()) {
        f32 length = vec.length();
        if (length > limit) {
            vec *= limit / length;
        }
    }
}
// camSineBlend: ease-out blend factor. Past 0.75 the input is mapped to
// 1 - (x - 0.75) / 0.25, clamped into [0,1] and fed through sin(pi/2 * phase);
// below that the factor stays 1. With isTruncated set, a factor above 0.1 is truncated
// to a multiple of 0.01.
float camSineBlend(int isTruncated, float angle) {
    f32 x = angle - 0.75f;
    f32 v = 1.0f;
    if (x > 0.0f) {
        f32 t = 1.0f - x / 0.25f;
        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
        v = ml::math::sin(t * ml::halfpi);
        if (isTruncated != 0 && v > 0.1f) {
            f32 m = fmod(v, 0.01f);
            if (v >= 0.0f) {
                v -= m;
            } else {
                v += m;
            }
        }
    }
    return v;
}
// From here to the end of the file no call is inlined, while CfCam::initCamConsts above inlines its helpers;
// CfGameManager has a single block of that kind, too. The limits of the block are inferred from those calls, not
// proven.
#pragma dont_inline on
// Speeds for the five settings of the camera options, slowest last. They stand after their first users.
float cfCamYawSpeeds[5] = { 0.1f, 0.08f, 0.06f, 0.045f, 0.03f };
float cfCamPitchSpeeds[5] = { 0.07f, 0.05f, 0.03f, 0.02f, 0.01f };
float cfCamZoomSpeeds[5] = { 0.27f, 0.2f, 0.13f, 0.1f, 0.07f };

void cf::CfCam::setFlag(u32 mask, int on) {
    if (on != 0)
        mFlags.mBits |= mask;
    else
        mFlags.mBits &= ~mask;
}
void cf::CfCam::clearFlag(int mask) {
    mFlags.mBits &= ~mask;
}


cf::CfCamFollow::CfCamFollow(cf::CfObject* target, CScnItemCamera* scnCamera)
    : CfCam(scnCamera),
      mEye(0.0f, 0.0f, 0.0f),
      mSmoothEye(0.0f, 0.0f, 0.0f),
      mLastAim(0.0f, 0.0f, 0.0f),
      mTargetObj(target),
      mAngles(0.0f, 0.0f, 0.0f),
      mSourceMove(0.0f, 0.0f, 0.0f),
      mLiftOffset(0.0f, 0.0f, 0.0f) {
    mHeightOfs = 0.0f;
    mFov = cfCamFov;
    mYawInput = 0.0f;
    mPitchInput = 0.0f;
    mNodeOffsetY = 0.0f;
    mAimPitch = 0.0f;
    mAimYaw = 0.0f;
    mSavedPitch = 0.0f;
    mSavedDistance = 8.0f;
    mProgress = 0.0f;
    mProgressStep = 0.1f;
    mPitchOffset = 0.0f;
    mPitchOffsetRate = 0.0f;
    mShakeDelay = 0.0f;
    mFollowRate = 0.4f;
    mPitchReturnStep = 0.0f;
    mMoveTimer = 0.0f;
    mShakeId = 0;
    mClimbTimer = 0;
    mZoomWait = 0;
    mPitchReturnCount = 0;
    mCliffCount = 0;

    cfCamActiveInstance = this;
    mScnCamera = scnCamera;

    mLookatSrc.setZero();
    mNodePos.setZero();
    mNodeOffset.setZero();
    mMotionPos.setZero();
    clearFlags();
    memset(&mHistory[0], 0, 0xC0);

    mHistoryIndex = 0;
    mGroundNormalY = 1.0f;
    mSmoothNormalY = 1.0f;

    setType(1);
    resetCamConsts();

}
// Keeps the pitch for the next follow camera when CAM_TARGET_LOCK is set.
cf::CfCamFollow::~CfCamFollow() {
    if (this->getType() == 1 && this->testFlag(CAM_TARGET_LOCK) != 0) {
        cfCamFollowRelativePos.x = mSavedPitch;
    }
    cfCamActiveInstance = nullptr;
}
// Reset the camera constants to their first values, set the flags that are on by default and reset the
// object.
void cf::CfCamFollow::resetCamConsts() {
    cfCamLookatOffset = sCameraDefaults;
    cfCamYawSpeed = 0.07f;
    cfCamPitchSpeed = 0.07f;
    cfCamYawAccel = 0.3f;
    cfCamPitchAccel = 0.3f;
    cfCamInputDecay = 0.65f;
    cfCamDefaultPitch = 7.5f;
    cfCamFov = 40.0f;
    cfCamTuneScratch5 = 0.0f;
    cfCamWallMargin = 0.5f;
    sCamGroundProbeOffsetY = 0.5f;
    cfCamVar_1p0f = 1.0f;
    cfCamDefaultDistance = 8.0f;
    cfCamMinDistance = 2.0f;
    cfCamVar_20p0f = 20.0f;
    cfCamWarpDistance = 20.0f;
    cfCamVar_0p25f = 0.25f;
    cfCamYawStepMax = 24.0f;
    cfCamMaxDistanceLag = 0.5f;
    cfCamHistoryCount = 4;
    cfCamBlendGain = 0.3f;
    cfCamBlendGainIdle = 0.25f;
    cfCamTurnFramesMin = 12.0f;
    cfCamTurnFramesMax = 18.0f;
    cfCamTrackFrames = 30.0f;
    cfCamSlopePitchUp = 20.0f;
    cfCamSlopePitchDown = 30.0f;
    cfCamFallPitch = 45.0f;
    cfCamZoomSpeed = 0.13f;
    cfCamSlopeFrames = 30.0f;
    this->setFlag(CAM_INVERT_X, 1);
    this->setFlag(CAM_INVERT_Y, 1);
    CfCam::initCamConsts(cfCamHeightType, 0);
    this->setFlag(0x2000000, 1);
    resetCamEntry(0);
}
// Set the object to follow. The default height and pitch depend on it when it is a party member.
void cf::CfCamFollow::setTarget(cf::CfObject* object) {
    mTargetObj = object;
    if (object != nullptr && object->isPcKind()) {
        CfCam::reloadDefaults(cfCamHeightType, 0);
    }
}
bool cf::CfObject::isPcKind() {
    return (mKindFlags & KIND_PC) != 0;
}
// Store the field of view here and in the shared value.
void cf::CfCamFollow::setFov(f32 value) {
    cfCamFov = value;
    mFov = value;
}
void cf::CfCamFollow::updateMotionPos() {
    setFollowFlag(FOLLOW_CLIMBING_ON, 0);
    setFollowFlag(FOLLOW_CLIMBING_OFF, 0);
    if (mTargetObj == nullptr) {
        return;
    }
    ml::CVec3 pos(*mTargetObj->getPosVector());
    const ml::CMat34* mtx = mTargetObj->getMoveNodeMatrix();
    cf::CActParamAnimGame* child = static_cast<cf::CfObjectMove*>(mTargetObj)->getAnimTarget();
    int flag = 0;
    if (child != nullptr && child->isClimbing()) {
        flag = 1;
    }
    setFollowFlag(FOLLOW_CLIMBING, flag);
    if (child != nullptr) {
        int busy = 0;
        if (child->isClimbingOn() || child->isClimbingOff()) {
            busy = 1;
        }
        if (busy == 0 && this->testFollowFlag(FOLLOW_CLIMB_NOTED | FOLLOW_CLIMB_NO_START) == 0 &&
            child->isClimbing()) {
            setFollowFlag(FOLLOW_CLIMB_NO_START, 1);
            this->setFlag(CAM_CLIMB_STARTED, 1);
            mClimbTimer = 15;
            // Not used, but retail makes the copy.
            ml::CVec3 prev(mtx != nullptr ? camGetMtxTrans(*mtx) : mNodePos);
            mNodePos = mtx != nullptr ? camGetMtxTrans(*mtx) : pos;
            mNodeOffset.x = mNodePos.x - pos.x;
            mNodeOffset.z = mNodePos.z - pos.z;
            mNodeOffset.y = mNodePos.y - pos.y;
            mNodeOffsetY = mNodeOffset.y;
        }
    }
    if (child != nullptr && (child->isClimbingOn() || child->isClimbingOff())) {
        ml::CVec3 cur(mtx != nullptr ? camGetMtxTrans(*mtx) : mNodePos);
        ml::CVec3 delta = cur - mNodePos;
        if (child->isClimbingOff()) {
            mNodeOffset.x *= 0.8f;
            mNodeOffset.z *= 0.8f;
            mNodeOffset.y += 0.1f * (mNodeOffsetY - mNodeOffset.y);
            mMotionPos = (mNodePos - mNodeOffset) + delta;
        } else {
            mMotionPos = (mNodePos - mNodeOffset) + delta;
        }
        if (this->testFollowFlag(FOLLOW_MOTION_POS) == 0 &&
            child->isClimbingOn()) {
            this->setFlag(CAM_CLIMB_STARTED, 1);
            setFollowFlag(FOLLOW_CLIMB_NOTED, 1);
            mClimbTimer = 15;
        } else if (this->testFollowFlag(FOLLOW_CLIMBING_OFF) == 0 &&
                   child->isClimbingOff()) {
            this->setFlag(CAM_PITCH_FADING, 1);
        }
        setFollowFlag(FOLLOW_MOTION_POS, 1);
        setFollowFlag(FOLLOW_CLIMBING_ON, child->isClimbingOn());
        setFollowFlag(FOLLOW_CLIMBING_OFF, child->isClimbingOff());
    } else {
        mNodePos = mtx != nullptr ? camGetMtxTrans(*mtx) : pos;
        mMotionPos = pos;
        if (this->testFollowFlag(FOLLOW_CLIMBING) != 0) {
            mNodeOffset.x = mNodePos.x - pos.x;
            mNodeOffset.z = mNodePos.z - pos.z;
            mNodeOffset.y = mNodePos.y - pos.y;
            setFollowFlag(FOLLOW_CLIMB_NOTED, 1);
        } else {
            mNodeOffset = mNodePos - pos;
            mNodeOffsetY = mNodeOffset.y;
            clearFollowFlag(FOLLOW_CLIMB_NO_START);
            clearFollowFlag(FOLLOW_CLIMB_NOTED);
        }
        clearFollowFlag(FOLLOW_MOTION_POS);
    }
}
// Position the camera follows: the target's position, or its motion position (FOLLOW_MOTION_POS), plus the look-at
// offset, kept above the water surface.
ml::CVec3 cf::CfCamFollow::getFollowSrc() {
    if (mTargetObj != nullptr) {
        if (!isLiveObject(mTargetObj)) {
            mTargetObj = nullptr;
            return mLookatSrc;
        }
        if (getMoveObject(mTargetObj) == nullptr) {
            mTargetObj = nullptr;
            return mLookatSrc;
        }
    ml::CVec3 lookat(*mTargetObj->getPosVector());
    cf::CActParamAnimGame* f = static_cast<cf::CfObjectMove*>(mTargetObj)->getAnimTarget();
    if (f != nullptr && testFollowFlag(FOLLOW_MOTION_POS) != 0) {
        lookat = mMotionPos;
    }
    lookat += cfCamLookatOffset;
    int flag = 0;
    ml::CVec3 hitPos;
    ml::CVec3 local_14;
    ml::CVec3 probe(lookat);
    probe.y += 0.3f;
    if (ScnColi_QuerySegment(mTargetObj->getPosVector(), &probe, 0,
                      0x40000, 0) != 0) {
        ScnColi_CopyHitPos(&hitPos, 0);
        f32 h = 0.52f + hitPos.y;
        if (lookat.y < h) {
            lookat.y = h;
            if (cf::CfGameManager::testDebugFlag(8) != 0) {
                textDebugPrint(0x140, 0x70, "CROSS WATER");
            }
            setFollowFlag(FOLLOW_CROSSES_WATER, 1);
            flag = 1;
        }
    } else if (f != nullptr) {
        if (f->isInWater() || testFollowFlag(FOLLOW_NEAR_WATER) != 0) {
            probe = *mTargetObj->getPosVector();
            probe.y += 6.0f;
            if (ScnColi_QuerySegment(mTargetObj->getPosVector(), &probe,
                              0, 0x40000, 0) != 0) {
                ScnColi_CopyHitPos(&hitPos, 0);
                f32 h = 0.52f + hitPos.y;
                if (lookat.y <= h) {
                    lookat.y = h;
                    if (cf::CfGameManager::testDebugFlag(8) != 0) {
                        textDebugPrint(0x140, 0x70, "WATER AT");
                    }
                    flag = 1;
                }
            }
        }
    }
        setFollowFlag(FOLLOW_LOOKAT_RAISED, flag);
        return lookat;
    } else {
        return mLookatSrc;
    }
}
// Put the eye behind the followed position at the given angles and distance, without smoothing.
void cf::CfCamFollow::updateFollowPos(const ml::CVec3* angles, float distance) {
    if (mTargetObj != nullptr) {
        if (!mTargetObj->isReady()) {
            this->setFlag(CAM_JUMP_TO_TARGET, 1);
        }
    }
    ml::CVec3 eye = offsetFromDir(getFollowSrc(), *angles, distance);
    mCamPos = mSmoothEye = mEye = eye;
    mCamPos.y += mHeightOfs;
}
// Eye position for the default pitch (useDefaultPitch set) or the last pitch, behind the target.
ml::CVec3 cf::CfCamFollow::prepFollowVec(const ml::CVec3& center, int useDefaultPitch) {
    f32 yaw = mTargetObj != nullptr ? mTargetObj->getRotY() : 0.0f;
    f32 pitch;
    if (useDefaultPitch != 0) {
        pitch = ml::math::degToRad(cfCamDefaultPitch);
    } else {
        pitch = cfCamFollowRelativePos.x;
    }
    ml::CVec3 angles(pitch, yaw, 0.0f);
    return offsetFromDir(center, angles, cfCamDefaultDistance);
}
// Store the shared follow-distance float into *out, then re-init the global
// camera-relative position vec3.
void cf::CfCam::pullFollowDistance(ml::CVec3* pos, f32* out) {
    *out = cfCamFollowDistance;
    *pos = cfCamFollowRelativePos;
}
// Sets the distance and the pitch of the follow camera.
void cf::CfCam::storeFollowDistance(const ml::CVec3* v, f32 f) {
    float x = v->x;
    cfCamFollowDistanceMirror = f;
    cfCamFollowDistance = f;
    cfCamFollowRelativePosMirror.x = x;
    cfCamFollowRelativePos.x = x;
}
void cf::CfCam::seedFollowDistance() {
    cfCamFollowDistanceMirror = cfCamDefaultDistance;
    cfCamFollowDistance = cfCamDefaultDistance;
    f32 s = ml::math::degToRad(cfCamDefaultPitch);
    cfCamFollowRelativePosMirror.x = s;
    cfCamFollowRelativePos.x = s;
}
void cf::CfCam::syncFollowDistance() {
    cfCamFollowDistanceMirror = cfCamFollowDistance;
    cfCamFollowRelativePosMirror.x = cfCamFollowRelativePos.x;
}
void cf::CfCamFollow::resetCamEntry(int flag) {
    mAimPitch = 0.0f;
    mAimYaw = 0.0f;
    mLiftOffset.setZero();
    mZoomWait = 0xF;
    mCollideTimer = 0.0f;
    mMoveTimer = 0.0f;
    mPitchReturnCount = 0;
    mPitchOffsetRate = 0.0f;
    mFollowRate = 0.4f;
    mCliffCount = 0;
    mNodeOffset.setZero();
    ml::CVec3 src = getFollowSrc();
    mNodePos = mMotionPos = mCamLookat = mBlendLookat = mLastAim = mLastSource = src;
    initFollowState(&mMotionPos);
    if (flag != 0) {
        mAngles.x = ml::math::degToRad(cfCamDefaultPitch);
    } else {
        mAngles.x = cfCamFollowRelativePos.x;
    }
    mSavedPitch = mAngles.x;
    ml::CVec3 pos = prepFollowVec(mBlendLookat, flag);
    mCamPos = mSmoothEye = mEye = pos;
    mCamPos.y += mHeightOfs;
    f32 dist;
    if (flag != 0) {
        dist = cfCamDefaultDistance;
    } else {
        dist = cfCamFollowDistance;
    }
    mDistance = mEyeDistance = dist;
    mSavedDistance = mDistance;
    mDistanceLag = 0.0f;
    mDistanceDiff = 0.0f;
    mTrackCount = 0;
    mClimbTimer = 0;
    clearFollowFlags();
    this->clearFlag(CAM_TURN_BEHIND | CAM_TURN_BY_BUTTON | CAM_EYE_COLLIDED | CAM_PAD_FREE_LATELY | 0x200000 |
                    CAM_TALL_TARGET | CAM_PITCH_RETURNING | CAM_RESET_VIEW | CAM_RESET_PITCH);
}
// Start a turn of the camera to a new place: `turnIn` turns it in, `behindTarget` puts it behind the target,
// `resetDistance` also restores the distance, `clearPitch` clears the pitch offset, `useSaved` returns to the saved
// pitch and distance.
void cf::CfCamFollow::startTurn(ml::CVec3* lookat, int turnIn, int clearPitch, int resetDistance, int behindTarget, int useSaved) {
    if (!this->isActiveSlot()) {
        return;
    }
    if (this->testFlag(CAM_TRANSITION) != 0) {
        return;
    }
    f32 headPitch;
    f32 headYaw;
    f32 yawPitch;
    f32 yawYaw;
    ml::CVec3 pos(*lookat);
    ml::CVec3 oldAim = mEye - pos;
    f32 scale = cfCamDefaultDistance;
    int keepEye = 0;
    ml::CVec3 newEye;
    if (useSaved != 0) {
        // Scripted/cutscene camera: derive the position from the blended
        // heading pair snapshot and override the zoom scale with mSavedDistance.
        scale = this->mSavedDistance;
        resetDistance = 1;
        ml::CVec3 eventAngles(mSavedPitch, mAngles.y, 0.0f);
        newEye = offsetFromDir(*lookat, eventAngles, scale);
        newEye.x = mEye.x;
        newEye.z = mEye.z;
    } else if (turnIn != 0 && behindTarget != 0) {
        // Stick-aim + follow-target: full heading update path.
        newEye = prepFollowVec(*lookat, 1);
        if (this->testFlag(CAM_TARGET_LOCK) != 0 && this->testFollowFlag(FOLLOW_LIFTED) != 0) {
            this->updateHead(lookat, &headPitch, &headYaw, 1, cfCamDefaultDistance);
            mAimPitch = headPitch;
            mAimYaw = wrapAnglePi(headYaw);
            ml::CVec3 headAngles(headPitch, headYaw, 0.0f);
            newEye = offsetFromDir(*lookat, headAngles, mDistance);
        } else if (this->testFlag(CAM_TARGET_LOCK) != 0) {
            this->updateYaw(lookat, &yawPitch, &yawYaw, 1, cfCamDefaultDistance);
            mAimPitch = yawPitch;
            mAimYaw = wrapAnglePi(yawYaw);
            ml::CVec3 yawAngles(yawPitch, yawYaw, 0.0f);
            newEye = offsetFromDir(*lookat, yawAngles, mDistance);
        }
    } else if (turnIn != 0) {
        newEye = prepFollowVec(*lookat, 1);
        newEye.x = mEye.x;
        newEye.z = mEye.z;
        keepEye = 1;
    } else if (behindTarget != 0) {
        // Behind the target, at the current pitch.
        ml::CVec3 moveAngles(mAngles.x, mTargetObj != nullptr ? mTargetObj->getRotY() : 0.0f, 0.0f);
        newEye = offsetFromDir(*lookat, moveAngles, mEyeDistance);
    }
    ml::CVec3 newAim = newEye - pos;
    mStartRot.x =
        oldAim.getPitch();
    mStartRot.y =
        oldAim.getYaw();
    mStartRot.z = 0.0f;
    mEndRot.x =
        newAim.getPitch();
    mEndRot.y =
        newAim.getYaw();
    mEndRot.z = 0.0f;
    CScnItemCamera* camera = mScnCamera->getParent()->findCamera(0);
    mStartFov = camera != nullptr ? camera->getFovY() : cfCamFov;
    normalizeInPlace(&oldAim);
    normalizeInPlace(&newAim);
    f32 dot = ml::CVec3::dot(oldAim, newAim);
    f32 t = ml::math::radToDeg(acosf((1.0f + dot) * 0.5f));
    if (t != t) {
        t = 0.0f; // NaN guard
    }
    f32 blend =
        cfCamTurnFramesMin + t * (cfCamTurnFramesMax - cfCamTurnFramesMin) / 90.0f;
    if (blend < 1.0f) {
        blend = cfCamTurnFramesMin / 2.0f;
    }
    if (keepEye) {
        blend = 4.0f;
    } else if (this->testFlag(CAM_TARGET_LOCK) != 0) {
        f32 range = 12.0f;
        blend = 4.0f + t * range / 90.0f;
        if (blend < 1.0f) {
            blend = 4.0f;
        }
    } else if (useSaved != 0) {
        f32 pitchDiff = mSavedPitch - mAngles.x;
        t = ml::math::abs(pitchDiff);
        f32 ratio = t / ml::math::degToRad(4.0f);
        blend = ratio < 4.0f ? 4.0f : (ratio > 20.0f ? 20.0f : ratio);
    }
    mProgressStep = 1.0f / blend;
    if (t <= ml::epsilon) {
        mProgressStep = 0.5f;
    }
    if (clearPitch != 0) {
        if (ml::math::abs(mPitchOffset) > ml::epsilon) {
            this->setFlag(CAM_PITCH_FADING, 1);
        }
    }
    mDistanceDiff = 0.0f;
    if (resetDistance != 0) {
        mStartDistance = mDistance;
        mEndDistance = scale;
        f32 distDiff = mDistance - scale;
        if (ml::math::abs(distDiff) > ml::epsilon) {
            this->setFlag(CAM_BLEND_DISTANCE, 1);
            mDistanceDiff = mDistance - scale;
        }
    }
    mProgress = 0.0f;
    mMoveTimer = 0.0f;
    this->setTurning();
}
// Start a transition from one eye and look-at pair to the follow camera.
void cf::CfCamFollow::startTransition(const ml::CVec3* argA, const ml::CVec3* argB, f32 dist, int argC, int modeA, int modeB) {
    if (!this->isActiveSlot()) {
        return;
    }
    ml::CVec3 startDir = *argA - *argB;
    cfCamFollowRelativePos.x = mAngles.x;
    ml::CVec3 source = getFollowSrc();
    ml::CVec3 endEye = argC != 0 ? prepFollowVec(source, 0) : buildOffset(source, mAngles, mEyeDistance);
    ml::CVec3 endDir = endEye - source;
    mStartLookat = *argB;
    if (modeA == 0) {
        startDir = endDir;
        mStartLookat = source;
    }
    mStartRot.x = startDir.getPitch();
    mStartRot.y = startDir.getYaw();
    mStartRot.z = 0.0f;
    mEndRot.x = endDir.getPitch();
    mEndRot.y = endDir.getYaw();
    mEndRot.z = 0.0f;
    mStartDistance = startDir.length();
    mEndDistance = endDir.length();
    mStartFov = dist;
    normalizeInPlace(&startDir);
    normalizeInPlace(&endDir);
    f32 dot = ml::CVec3::dot(startDir, endDir);
    f32 t = ml::math::radToDeg(acosf((1.0f + dot) * 0.5f));
    if (t != t) {
        t = 0.0f; // NaN guard
    }
    f32 blend =
        cfCamTurnFramesMin + t * (cfCamTurnFramesMax - cfCamTurnFramesMin) / 90.0f;
    if (blend < 1.0f) {
        blend = cfCamTurnFramesMin;
    }
    f32 denom = blend;
    if (modeB != 0) {
        denom = static_cast<f32>(modeB);
    }
    if (modeA == 0) {
        denom = 1.0f;
    }
    mProgressStep = 1.0f / denom;
    if (modeA == 0) {
        mProgressStep = 1.0f;
    } else if (t <= ml::epsilon) {
        mProgressStep = 0.5f;
    }
    mProgress = 0.0f;
    mMoveTimer = 0.0f;
    this->setFlag(CAM_TRANSITION, 1);
}
// name-guess, stripped: a point of camera space in the world. Evidence: `CMat34 * CVec3` and
// CScnItemCamera::getLocalMtx stand here, before their first callers.
ml::CVec3 cf::CfCamFollow::localToWorld(const ml::CVec3& pos) {
    return mScnCamera->getLocalMtx() * pos;
}
// Whether the pad may turn the camera both ways: neither CAM_NO_PAD_X nor CAM_NO_PAD_Y is set.
bool cf::CfCam::isModeOff() {
    return testFlag(CAM_NO_PAD_X | CAM_NO_PAD_Y) == 0;
}
int cf::CfCam::keepsDirection() { return testFlag(CAM_KEEP_DIRECTION); }
// Fill the position history with one position.
void cf::CfCamFollow::resetHistory(const ml::CVec3* src) {
    mHistoryIndex = 0;
    for (unsigned int i = 0; i < 16; i++) {
        mHistory[i] = *src;
    }
    mGroundNormalY = 1.0f;
    mSmoothNormalY = 1.0f;
}
// Start following at the given position.
void cf::CfCamFollow::initFollowState(const ml::CVec3* src) {
    resetHistory(src);
    mBlendLookat = *src;
    mCamLookat = *src;
    mLastSource = *src;
}
// Take the camera options into the flags: reversed axes, no slope tracking, changed height or speeds.
void cf::CfCamFollow::syncSelFlags() {
    const CGameOption* inst = CGameOption::getInstance();
    this->setFlag(CAM_INVERT_Y, inst->mCameraDirY != 0);
    this->setFlag(CAM_INVERT_X, inst->mCameraDirX != 0);
    this->setFlag(CAM_SLOPE_OFF, inst->mCameraSlope == 0);
    if (inst->mCameraSlope == 0) {
        mPitchOffset = 0.0f;
        mPitchOffsetRate = 0.0f;
    }
    if (cfCamInitGate == 0) {
        CfCam::loadTuneTable();
        CfCam::loadZoomSpeed();
        if ((unsigned int)inst->mCameraHeight != (unsigned int)cfCamHeightType) {
            CfCam::reloadDefaults(inst->mCameraHeight, 1);
        }
    }
}
// Copy the movement state of the target (falling, climbing, swimming and so on) into the follow flags and keep
// the move timer.
void cf::CfCamFollow::syncCamFlags(cf::CfObjectMove* object) {
    cf::CfObjectMove* obj = getMoveObject(object);
    int flag;
    int magFlag;
    cf::CfObjectActor* a = getObjectActor(obj);
    if (a != nullptr) {
        flag = a->hasActorStatus(cf::ACTOR_STATE_JUMP);
    } else {
        flag = 0;
    }
    setFollowFlag(FOLLOW_JUMPING, flag);
    if (obj != nullptr && obj->getAnimTarget() != nullptr) {
        cf::CActParamAnimGame* x = obj->getAnimTarget();
        if (x->isOnJumpGimmick()) {
            if (this->testFollowFlag(FOLLOW_JUMP_GIMMICK) == 0) {
                mShakeDelay = 1e+01f;
            }
        }
        this->testFollowFlag(FOLLOW_SUBMERGED);
        setFollowFlag(FOLLOW_ON_VOLUME, x->isOnVolume());
        setFollowFlag(FOLLOW_JUMP_GIMMICK, x->isOnJumpGimmick());
        setFollowFlag(FOLLOW_FALLING, x->hasMoveFlag(CActParamAnimGame::MOVE_FALLING));
        setFollowFlag(FOLLOW_GROUNDED, x->hasMoveFlag(CActParamAnimGame::MOVE_GROUNDED));
        setFollowFlag(FOLLOW_ON_GROUND, x->testAnimMoveBit());
        setFollowFlag(FOLLOW_IN_WATER, x->isInWater());
        setFollowFlag(FOLLOW_HIT_WALL, x->hasHitWall());
        setFollowFlag(FOLLOW_FLAGGED_FLOOR, x->isOnFlaggedFloor());
        setFollowFlag(FOLLOW_ENTERED_WATER, x->hasMoveFlag(CActParamAnimGame::MOVE_ENTERED_WATER));
        setFollowFlag(FOLLOW_SUBMERGED, x->hasMoveFlag(CActParamAnimGame::MOVE_SUBMERGED));
        magFlag = mSourceMove.length() < 0.01f;
        setFollowFlag(FOLLOW_STANDS_STILL, magFlag);
        if (magFlag != 0) {
            mMoveTimer -= getPlayClockRate();
            if (mMoveTimer <= 0.0f) {
                mMoveTimer = 0.0f;
            }
        } else {
            mMoveTimer = 5.0f;
        }
        setFollowFlag(FOLLOW_MOVED_LATELY, mMoveTimer > 0.0f);
        int stickActive = 0;
        f32 c = x->getWaterY();
        if (ml::math::abs(c) > ml::epsilon) {
            f32 b = x->getWaterDepth();
            if (ml::math::abs(b) > ml::epsilon) {
                stickActive = 1;
            }
        }
        int nearEdge = 0;
        if (stickActive != 0) {
            f32 swimDepth = x->getSwimDepth();
            if (x->getWaterDepth() - swimDepth >= -0.6f) {
                nearEdge = 1;
            }
        }
        setFollowFlag(FOLLOW_NEAR_WATER, nearEdge);
        setFollowFlag(FOLLOW_PUSHED, x->isPushedByObject());
    }
}
// isCamArtsGateClear: follow-target arts-state gate. Resolves the actor state via
// getObjectActor, requires the CfGameManager gate, and returns true only when
// NONE of the 3/4/1 state flags and ALL... i.e. the 8 flag probe reports clear.
bool isCamArtsGateClear(cf::CfObject* obj) {
    cf::CfObjectActor* a = getObjectActor(obj);
    if (a == nullptr) {
        return false;
    }
    if (cf::CfGameManager::isInBattle() == 0) {
        return false;
    }
    if (a->hasActorStatus(cf::ACTOR_STATE_IDLE) != 0) {
        return false;
    }
    if (a->hasActorStatus(cf::ACTOR_STATE_JUMP) != 0) {
        return false;
    }
    if (a->hasActorStatus(cf::ACTOR_STATE_TALK) != 0) {
        return false;
    }
    return a->hasActorStatus(cf::ACTOR_STATE_BATTLE_END) == 0;
}
// With the target camera option on, raise mLiftOffset by the size of the enemy selected in battle; otherwise let it
// fade.
void cf::CfCamFollow::updateLiftOffset(ml::CVec3* lookat) {
    (void)lookat;
    cf::CfObjectActor* target = nullptr;
    // The member is read again for each test.
    if (mTargetObj != nullptr) {
        if (mTargetObj->isPcKind() || mTargetObj->isEneKind()) {
            target = static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(mTargetObj));
        }
    }
    setFollowFlag(FOLLOW_LIFTED, 0);
    const CGameOption* inst = CGameOption::getInstance();
    if (inst->mCameraTarget != 0) {
        // The probe takes the object the camera follows.
        if (isCamArtsGateClear(getTarget()) &&
            target != nullptr &&
            isPauseFlagSet(PAUSE_FLAG_BIT_19) == 0 &&
            this->testFlag(0x20000) == 0 &&
            CfObjectSelectorData::getInstance() != nullptr) {
            cf::CfObject* sel = findObjectById(CfObjectSelectorData::getInstance()->getPrimaryResult());
            if (sel != nullptr) {
                ml::CVec3 offset;
                offset.setZero();
                cf::CfObjectActor* actor = getObjectActor(sel);
                if (actor != nullptr) {
                    // Lift the camera with the target's size class.
                    int flag = 1;
                    int size = actor->CActorParam::getSize();
                    if (size == 3) {
                        offset.y = 0.25f;
                        flag = 0;
                    } else if (size == 4) {
                        offset.y = 0.75f;
                    } else if (size == 5) {
                        offset.y = 0.75f;
                    } else if (size == 6) {
                        offset.y = 1.0f;
                    } else {
                        flag = 0;
                    }
                    if (actor->isAirborne()) {
                        offset.y += 0.5f;
                    }
                    setFollowFlag(FOLLOW_LIFTED, flag);
                }
                ml::CVec3 next = mLiftOffset + ((offset - mLiftOffset) * 0.3f);
                mLiftOffset = next;
            }
        }
    }
    if (this->testFlag(CAM_TALL_TARGET) == 0) {
        mLiftOffset *= 0.8f;
        if (mLiftOffset.lenSq() < 0.0001f) {
            mLiftOffset.setZero();
        }
        setFollowFlag(0x10000000, 0);
    }
}
// Pitch and yaw that look at the target from behind: fixed pitch, yaw from the look-at source. flag == 0 gives
// the yaw relative to the current one.
void cf::CfCamFollow::updateHead(const ml::CVec3* target, float* out1,
                   float* out2, int flag, float dist) {
    ml::CVec3 fromEye = *target - mEye;
    ml::CVec3 fromSource = *target - mLookatSrc;
    *out1 = ml::math::atan2Rad(8.0f * ml::math::sin(cfCamHeadPitch), dist);
    if (flag != 0) {
        *out2 = ml::pi + fromSource.getYaw();
    } else {
        f32 yaw1 = fromEye.getYaw();
        *out2 = ml::pi + (fromSource.getYaw() - yaw1);
    }
    *out2 += cfCamHeadYawOfs;
    *out2 = wrapAnglePi(*out2);
}
// Same with the saved pitch. dist is unused; both callers pass one, as they do to updateHead.
void cf::CfCamFollow::updateYaw(const ml::CVec3* target, float* out1,
                   float* out2, int flag, float dist) {
    ml::CVec3 fromEye = *target - mEye;
    ml::CVec3 fromSource = *target - mLookatSrc;
    *out1 = mSavedPitch;
    if (flag != 0) {
        *out2 = ml::pi + fromSource.getYaw();
    } else {
        *out2 = ml::pi + (fromSource.getYaw() -
                                   fromEye.getYaw());
    }
    *out2 = wrapAnglePi(*out2);
}
// Start or keep the target lock when the camera option asks for it: save pitch and distance, note the pitch
// to return to. Returns whether the option is on.
int cf::CfCamFollow::updateTargetLock(float val) {
    const CGameOption* inst = CGameOption::getInstance();
    if (inst->mCameraTarget != 0) {
        if (this->testFlag(CAM_TARGET_LOCK) == 0) {
            this->setFlag(CAM_TARGET_LOCK, 1);
            if (this->testFlag(CAM_PITCH_RETURNING) != 0) {
                this->clearFlag(CAM_PITCH_RETURNING);
            }
            // The result is not used.
            this->testFollowFlag(FOLLOW_STATE_SAVED);
            if (this->testFlag(CAM_TURN_BY_BUTTON) != 0) {
                this->clearFlag(CAM_TURN_BY_BUTTON);
            }
            if (mPitchReturnCount == 0) {
                mSavedPitch = mAngles.x;
                mSavedDistance = mDistance;
            }
            mPitchReturnCount = 8;
        }
        if (this->testFlag(CAM_TALL_TARGET) == 0) {
            if (this->testFollowFlag(FOLLOW_LIFTED) != 0) {
                this->setFlag(CAM_TALL_TARGET, 1);
                mAimPitch = val;
                mPitchReturnCount = 8;
            }
        } else if (this->testFollowFlag(FOLLOW_LIFTED) == 0) {
            this->clearFlag(CAM_TALL_TARGET);
        }
    }
    return inst->mCameraTarget != 0 ? 1 : 0;
}
// Copy the state of the active follow camera into `state`, or into the shared backup when it is null.
void cf::CfCamFollow::copySavedState(CfCamSaveState* state) {
    CfCamSaveState* dst = state;
    if (state == nullptr) {
        dst = &cfCamStateBackupBuffer;
    }
    CfCamEventManager* mgr = CfCamEventManager::getInstance();
    if (mgr == nullptr) {
        return;
    }
    cf::CfCamFollow* src = static_cast<cf::CfCamFollow*>(mgr->getActiveCam());
    if (src == nullptr) {
        return;
    }
    dst->mLookatSrc = src->mLookatSrc;
    dst->mCamPos = src->mCamPos;
    dst->mEye = src->mEye;
    dst->mSmoothEye = src->mSmoothEye;
    dst->mCamLookat = src->mCamLookat;
    dst->mBlendLookat = src->mBlendLookat;
    dst->mLastSource = src->mLastSource;
    for (int i = 0; i < src->mHistory.size(); i++) {
        dst->mHistory[i] = src->mHistory[i];
    }
    dst->mStartRot = src->mStartRot;
    dst->mEndRot = src->mEndRot;
    dst->mAngles = src->mAngles;
    dst->mSourceMove = src->mSourceMove;
    dst->mStartLookat = src->mStartLookat;
    dst->mNodePos = src->mNodePos;
    dst->mNodeOffset = src->mNodeOffset;
    dst->mMotionPos = src->mMotionPos;
    dst->mLiftOffset = src->mLiftOffset;
    dst->mFlags = src->mFlags;
    dst->mFollowFlags = src->mFollowFlags;
    dst->unk1D8 = src->unk1D8;
    dst->mHeightOfs = src->mHeightOfs;
    dst->mFov = src->mFov;
    dst->mYawInput = src->mYawInput;
    dst->mPitchInput = src->mPitchInput;
    dst->mNodeOffsetY = src->mNodeOffsetY;
    dst->mAimPitch = src->mAimPitch;
    dst->mAimYaw = src->mAimYaw;
    dst->mSavedPitch = src->mSavedPitch;
    dst->mSavedDistance = src->mSavedDistance;
    dst->mProgress = src->mProgress;
    dst->mProgressStep = src->mProgressStep;
    dst->mStartDistance = src->mStartDistance;
    dst->mEndDistance = src->mEndDistance;
    dst->mStartFov = src->mStartFov;
    dst->mTrackCount = src->mTrackCount;
    dst->mDistanceDiff = src->mDistanceDiff;
    dst->mPitchOffset = src->mPitchOffset;
    dst->mPitchOffsetRate = src->mPitchOffsetRate;
    dst->mShakeDelay = src->mShakeDelay;
    dst->mFollowRate = src->mFollowRate;
    dst->mGroundNormalY = src->mGroundNormalY;
    dst->mSmoothNormalY = src->mSmoothNormalY;
    dst->mPitchReturnStep = src->mPitchReturnStep;
    dst->mMoveTimer = src->mMoveTimer;
    dst->mDistance = src->mDistance;
    dst->mDistanceLag = src->mDistanceLag;
    dst->mEyeDistance = src->mEyeDistance;
    dst->mCollideTimer = src->mCollideTimer;
    dst->mHistoryIndex = src->mHistoryIndex;
    dst->mZoomWait = src->mZoomWait;
    dst->mPitchReturnCount = src->mPitchReturnCount;
    dst->mCliffCount = src->mCliffCount;
    src->setFollowFlag(cf::CfCamFollow::FOLLOW_STATE_SAVED, 1);
}
// Copy `state`, or the shared backup when it is null, into the active follow camera.
void cf::CfCamFollow::pushStateToActive(CfCamSaveState* state) {
    CfCamSaveState* src = state;
    if (state == nullptr) {
        src = &cfCamStateBackupBuffer;
    }
    CfCamEventManager* mgr = CfCamEventManager::getInstance();
    if (mgr == nullptr) {
        return;
    }
    cf::CfCamFollow* dst = static_cast<cf::CfCamFollow*>(mgr->getActiveCam());
    if (dst == nullptr) {
        return;
    }
    if (dst->testFollowFlag(cf::CfCamFollow::FOLLOW_STATE_SAVED) == 0) {
        return;
    }
    dst->mLookatSrc = src->mLookatSrc;
    dst->mCamPos = src->mCamPos;
    dst->mEye = src->mEye;
    dst->mSmoothEye = src->mSmoothEye;
    dst->mCamLookat = src->mCamLookat;
    dst->mBlendLookat = src->mBlendLookat;
    dst->mLastSource = src->mLastSource;
    for (int i = 0; i < src->mHistory.size(); i++) {
        dst->mHistory[i] = src->mHistory[i];
    }
    dst->mStartRot = src->mStartRot;
    dst->mEndRot = src->mEndRot;
    dst->mAngles = src->mAngles;
    dst->mSourceMove = src->mSourceMove;
    dst->mStartLookat = src->mStartLookat;
    dst->mNodePos = src->mNodePos;
    dst->mNodeOffset = src->mNodeOffset;
    dst->mMotionPos = src->mMotionPos;
    dst->mLiftOffset = src->mLiftOffset;
    dst->mFlags = src->mFlags;
    dst->mFollowFlags = src->mFollowFlags;
    dst->unk1D8 = src->unk1D8;
    dst->mHeightOfs = src->mHeightOfs;
    dst->mFov = src->mFov;
    dst->mYawInput = src->mYawInput;
    dst->mPitchInput = src->mPitchInput;
    dst->mNodeOffsetY = src->mNodeOffsetY;
    dst->mAimPitch = src->mAimPitch;
    dst->mAimYaw = src->mAimYaw;
    dst->mSavedPitch = src->mSavedPitch;
    dst->mSavedDistance = src->mSavedDistance;
    dst->mProgress = src->mProgress;
    dst->mProgressStep = src->mProgressStep;
    dst->mStartDistance = src->mStartDistance;
    dst->mEndDistance = src->mEndDistance;
    dst->mStartFov = src->mStartFov;
    dst->mTrackCount = src->mTrackCount;
    dst->mDistanceDiff = src->mDistanceDiff;
    dst->mPitchOffset = src->mPitchOffset;
    dst->mPitchOffsetRate = src->mPitchOffsetRate;
    dst->mShakeDelay = src->mShakeDelay;
    dst->mFollowRate = src->mFollowRate;
    dst->mGroundNormalY = src->mGroundNormalY;
    dst->mSmoothNormalY = src->mSmoothNormalY;
    dst->mPitchReturnStep = src->mPitchReturnStep;
    dst->mMoveTimer = src->mMoveTimer;
    dst->mDistance = src->mDistance;
    dst->mDistanceLag = src->mDistanceLag;
    dst->mEyeDistance = src->mEyeDistance;
    dst->mCollideTimer = src->mCollideTimer;
    dst->mHistoryIndex = src->mHistoryIndex;
    dst->mZoomWait = src->mZoomWait;
    dst->mPitchReturnCount = src->mPitchReturnCount;
    dst->mCliffCount = src->mCliffCount;
    dst->clearFollowFlag(cf::CfCamFollow::FOLLOW_STATE_SAVED);
}
// Update of one frame: options, target, transition or history blend, pad input, turn, slope, yaw, pitch and
// smoothing. The result goes to the scene camera and into the values other cameras start from.
void cf::CfCamFollow::frameDriver() {
    f32 yawInput;
    f32 pitchInput;
    f32 yawStep;
    f32 headingStep;
    f32 minAng;
    f32 maxAng;

    if (this->testFlag(CAM_EVENT_DRIVEN) != 0) {
        if (!CfCamEventManager::isBattleType()) {
            this->nopVirtFloat(mFov);
        }
        return;
    }
    CScn* scene = CfRes::getScene();
    if (scene != nullptr && scene->getFrameDelta() == 0.0f) {
        // Time stands still: only hand the last state to the scene camera.
        applyToCamera(mSmoothEye, mCamLookat + mLiftOffset, 1, cfCamFov,
                      0.0f);
        return;
    }
    if (cf::CfGameManager::isPaused()) {
        return;
    }
    clearFollowFlag(FOLLOW_CROSSES_WATER);
    syncSelFlags();
    updateMotionPos();
    if (mTargetObj != nullptr && !mTargetObj->isPcKind()) {
        mTargetObj->isEneKind();
    }

    ml::CVec3 pos;
    ml::CVec3 source = getFollowSrc();
    // Both differences have the same operands.
    ml::CVec3 toSource = source - mLastSource;
    f32 histDist = mGroundNormalY;
    mSourceMove = source - mLastSource;
    if (mSourceMove.isErr()) {
        mSourceMove.setZero();
    }

    cf::CfObjectMove* talkSrc = getMoveObject(mTargetObj);
    syncCamFlags(talkSrc);
    int falling = this->testFollowFlag(FOLLOW_JUMPING) != 0 ? toSource.y < -0.17f : 0;
    if (this->testFlag(CAM_TRANSITION) != 0) {
        runTransition();
        return;
    }
    if (talkSrc != nullptr && talkSrc->getAnimTarget() != nullptr) {
        cf::CActParamAnimGame* anim = talkSrc->getAnimTarget();
        histDist = anim->testAnimMoveBit() != 0 ? ml::math::abs(anim->getFloorNormal()->y) : mGroundNormalY;
    }

    blendCamHistory(histDist, &pos, &source, this->testFollowFlag(FOLLOW_JUMPING));
    readPadInput(&pos, &yawInput, &pitchInput);
    mEyeDistance = mDistance + mDistanceLag;
    mEye = buildOffset(pos, mAngles, mEyeDistance);
    syncFollowSnapshot(&pos, &source);
    updateLiftOffset(&pos);

    if (isCamArtsGateClear(getTarget()) || this->testFlag(CAM_AIM) != 0 ||
        this->testFlag(CAM_TALL_TARGET) != 0 || this->testFollowFlag(FOLLOW_LIFTED) != 0) {
        // Heading driven by the target.
        if (!this->isTurning()) {
            if (this->testFollowFlag(FOLLOW_LIFTED) != 0) {
                this->updateHead(&pos, &yawStep, &headingStep, 0, mDistance);
            } else {
                this->updateYaw(&pos, &yawStep, &headingStep, 0, mDistance);
            }
            updateTargetLock(yawStep);
            if (this->testFlag(CAM_AIM) != 0) {
                mAimYaw = headingStep;
            }
        }
    } else {
        // Back to free control once the target no longer holds the camera.
        int release = 1;
        if (this->testFlag(CAM_TARGET_LOCK | CAM_TALL_TARGET) != 0 && isCamArtsGateClear(getTarget())) {
            release = 0;
        }
        if (release) {
            if (this->testFlag(CAM_TARGET_LOCK | CAM_TALL_TARGET) != 0) {
                if (this->testFlag(CAM_PITCH_RETURNING) == 0 && this->testFollowFlag(FOLLOW_STATE_SAVED) != 0) {
                    clearFollowFlag(FOLLOW_STATE_SAVED);
                }
                this->setFlag(CAM_PITCH_RETURNING, 1);
            }
            this->clearFlag(CAM_TARGET_LOCK | CAM_TALL_TARGET);
        }
    }

    if (this->testFlag(CAM_AIM) == 0) {
        mAimYaw = 0.0f;
    }
    runTurn(&pos);
    trackSlope(&pos);
    cf::CfGameManager::testGameFlags(GAME_FLAG_GAME_OVER);
    if (this->testFlag(CAM_PAD_FREE) != 0) {
        this->isClassicPad();
        if (camPadIsLookHeld(this) != 0 && this->testFollowFlag(FOLLOW_STATE_SAVED) == 0) {
            // Fold the pending offset into the pitch and keep it in range.
            mAngles.x += ml::math::degToRad(mPitchOffset);
            mPitchOffset = 0.0f;
            getPitchRange(&minAng, &maxAng);
            mAngles.x = mAngles.x < minAng ? minAng
                                                   : (mAngles.x > maxAng ? maxAng : mAngles.x);
        }
    }
    updateCamYaw(&pos, yawInput);
    updateCamPitch(&pos, pitchInput);
    updateHeightOfs(falling);

    ml::CVec3 eye(mEye);
    smoothEye(&eye, source + mLiftOffset);
    applyToCamera(mSmoothEye, pos + mLiftOffset, 1,
                  cfCamFov, 0.0f);
    mFov = cfCamFov;
    mCameraMtx = mScnCamera->getLocalMtx();
    mCamLookat = pos;
    mLastSource = source;

    if (this->testFlag(CAM_TARGET_LOCK | CAM_TALL_TARGET) == 0) {
        // Mirror state into the shared globals for other cameras.
        cfCamFollowRelativePos.x = mPitchReturnCount != 0 ? mSavedPitch : mAngles.x;
        cfCamFollowDistance = mDistance;
        cfCamFollowRelativePos.y = mAngles.y;
    }

    // Next entry of the history.
    mHistoryIndex++;
    mHistoryIndex = mHistoryIndex < 0 ? 15 : (mHistoryIndex > 15 ? 0 : mHistoryIndex);
    mHistory[mHistoryIndex] = source;
    mGroundNormalY = histDist;
}

// Smoothed look-at position: mean of the newest history samples, blended per axis by the speed of the source and
// the slope of the ground.
void cf::CfCamFollow::blendCamHistory(float argF, ml::CVec3* outPos, ml::CVec3* target, int flag) {
    // Movement of the target since the last frame.
    f32 d;

    mSourceMove = *target - mLastSource;
    if (mSourceMove.isErr()) {
        mSourceMove.setZero();
    }

    u32 mode = mType;
    if (mode == 0 || (mode == 1 && cfCamHistoryCount == 0)) {
        // Snap: copy the target out and straight into the camera position.
        mBlendLookat = *outPos = *target;
        resetHistory(target);
        return;
    }
    if (mode != 1) {
        return;
    }

    ml::CVec3 diff64 = *target - mBlendLookat;
    bool warped = diff64.lenSq() > cfCamWarpDistance * cfCamWarpDistance;
    if (warped && flag == 0) {
        // The target jumped: snap to it and reset the history ring.
        mBlendLookat = *target;
        resetHistory(target);
    } else {
        // Remote-pad active or gate set -> ramp the step counter up, else decay it.
        if (this->isModeOff() || this->keepsDirection() ||
            this->testFollowFlag(FOLLOW_PUSHED)) {
            if (mTrackCount < (int)cfCamTrackFrames) {
                mTrackCount++;
            }
        } else {
            if (mTrackCount > 0) {
                mTrackCount--;
            }
        }
        // The counter and its limit are computed again at every use.

        f32 scaleDist = 1.0f; // 1.0f
        if (cfCamFlattenHistory != 0 && this->testFollowFlag(FOLLOW_ON_GROUND)) {
            // When the direction to the target differs too much from the camera's and from the last sample, the
            // whole history moves to the target's x and z.
            ml::CVec3 dirA = mBlendLookat - mSmoothEye;
            ml::CVec3 dirB = *target - mSmoothEye;
            dirA.y = 0.0f;
            dirB.y = 0.0f;
            normalizeInPlace(&dirA);
            normalizeInPlace(&dirB);
            ml::CVec3* hist = &mHistory[mHistoryIndex];
            ml::CVec3 histV(*hist);
            ml::CVec3 dirC = histV - mSmoothEye;
            dirC.y = 0.0f;
            normalizeInPlace(&dirC);
            f32 dotA = ml::CVec3::dot(dirA, dirB);
            f32 dotB = ml::CVec3::dot(dirA, dirC);
            f32 delta = dotA - dotB;
            f32 turn = ml::math::abs(delta);
            if (dotA > dotB && turn >= 0.0001f) {
                for (unsigned int i = 0; i < 16; i++) {
                    mHistory[i].x = target->x;
                    mHistory[i].z = target->z;
                }
            }
        }

        // Average the newest `count` history samples around the current
        // camera position to get a blended follow offset.
        int shortBlend = this->testFollowFlag(FOLLOW_IN_WATER);
        int count = 2;
        if (shortBlend == 0) {
            count = cfCamHistoryCount;
        }
        f32 mag18c = mSourceMove.lenSq();
        ml::CVec3 sum;
        sum.x = target->x - mBlendLookat.x;
        sum.z = target->z - mBlendLookat.z;
        sum.y = 0.0f;
        for (int i = 0; i < count; i++) {
            int idx = mHistoryIndex - i;
            if (idx < 0) {
                idx += 16;
            }
            ml::CVec3* slotA = &mHistory[idx];
            sum.x += slotA->x - mBlendLookat.x;
            ml::CVec3* slotB = &mHistory[idx];
            sum.z += slotB->z - mBlendLookat.z;
        }
        float inv = 1.0f / (count + 1);
        // The averages replace x and z; y stays.
        diff64.x = sum.x * inv;
        diff64.z = sum.z * inv;

        if (mTargetObj != nullptr && mag18c < 0.001f && flag == 0) {
            scaleDist = scaleDist * cfCamBlendGainIdle;
        } else {
            // Approach the requested normal.
            d = argF - mSmoothNormalY;
            if (ml::math::abs(d) < 0.95f) {
                mSmoothNormalY += 0.1f * (argF - mSmoothNormalY);
            } else {
                mSmoothNormalY += 0.2f * (argF - mSmoothNormalY);
            }
            f32 gain = cfCamBlendGain;
            if (mag18c > 0.5f) {
                gain = 0.6f * (mag18c - 0.5f) + gain;
                if (gain > 1.0f) {
                    gain = 1.0f;
                }
            }
            scaleDist *= gain;
        }

        // Final blend weight: max of scaleDist and the floor constant,
        // overridden by flag probes on this camera.
        f32 w = scaleDist < 0.7f ? 0.7f : scaleDist;
        if (this->testFollowFlag(FOLLOW_CROSSES_WATER)) {
            w = 0.7f;
        }
        if (this->testFollowFlag(FOLLOW_ON_VOLUME)) {
            w = 1.0f;
        }

        if (mTrackCount > 0 && mTrackCount < (int)cfCamTrackFrames) {
            // Transition window: lerp from the raw target toward the blended
            // position over the remaining step count.
            float t = (float)((int)cfCamTrackFrames - mTrackCount) / cfCamTrackFrames;
            ml::CVec3 work;
            work.x = diff64.x * scaleDist + mBlendLookat.x;
            work.z = diff64.z * scaleDist + mBlendLookat.z;
            work.y = diff64.y * w + mBlendLookat.y;
            mBlendLookat.x = target->x * (1.0f - t) + work.x * t;
            mBlendLookat.z = target->z * (1.0f - t) + work.z * t;
            mBlendLookat.y = diff64.y * w + mBlendLookat.y;
        } else if (this->isModeOff() || this->keepsDirection() ||
                   this->testFollowFlag(FOLLOW_PUSHED)) {
            // Remote pad active: track the target directly on x/z.
            mBlendLookat.x = target->x;
            mBlendLookat.z = target->z;
            mBlendLookat.y = diff64.y * w + mBlendLookat.y;
        } else {
            mBlendLookat.x = diff64.x * scaleDist + mBlendLookat.x;
            mBlendLookat.z = diff64.z * scaleDist + mBlendLookat.z;
            mBlendLookat.y = diff64.y * w + mBlendLookat.y;
        }
    }

    // Hand the updated camera position back to the caller.
    *outPos = mBlendLookat;
}
// Read turn and tilt from the pad, with the reversed axes of the options. Also handles the reset button and
// zooming. Returns whether the camera buttons are free; both outputs are 0 while a menu or an event has
// the pad.
int cf::CfCamFollow::readPadInput(ml::CVec3* lookat, float* out1, float* out2) {
    *out1 = 0.0f;
    *out2 = 0.0f;
    bool busy;
    int uiBusy;
    int result = 0;
    if (this->testFlag(0x20000) == 0 &&
        !CfCamEventManager::isFollowType()) {
        return 0;
    }
    CPad* sub = getActivePad();
    this->clearFlag(CAM_PAD_FREE);
    if (sub->mConnected != 0) {
        result = this->isModeOff();
        if (result != 0) {
            this->setFlag(CAM_PAD_FREE, 1);
        } else {
            this->clearFlag(CAM_PAD_FREE);
        }
        if (this->keepsDirection() == 0) {
            if (this->testFlag(CAM_NO_PAD_X) == 0) {
                if (camPadIsRightHeld(this) != 0) {
                    *out1 = this->testFlag(CAM_INVERT_X) != 0
                                ? -1.0f
                                : 1.0f;
                } else if (camPadIsLeftHeld(this) != 0) {
                    *out1 = this->testFlag(CAM_INVERT_X) != 0
                                ? 1.0f
                                : -1.0f;
                }
                if (this->isClassicPad() != 0) {
                    *out1 *= ml::math::abs(sub->mRStickXRaw);
                }
            }
            if (this->testFlag(CAM_NO_PAD_Y) == 0) {
                if (camPadIsUpHeld(this) != 0) {
                    *out2 = this->testFlag(CAM_INVERT_Y) != 0
                                ? 1.0f
                                : -1.0f;
                } else if (camPadIsDownHeld(this) != 0) {
                    *out2 = this->testFlag(CAM_INVERT_Y) != 0
                                ? -1.0f
                                : 1.0f;
                }
                if (this->isClassicPad() != 0) {
                    *out2 *= ml::math::abs(sub->mRStickYRaw);
                }
            }
        }
        busy = ((int)cf::CfGameManager::isInPresentation() | cf::CfGameManager::isEventRunning() |
                     cf::CfGameManager::isPaused()) != 0;
        uiBusy = 1;
        if (!CMenuBattleCommu::isActive() && CMenuZeal::getInstance() == nullptr) {
            uiBusy = 0;
        }
        if (this->testFlag(CAM_BLEND_DISTANCE) == 0 && !busy &&
            uiBusy == 0) {
            if (camPadIsTurnPressed(this) != 0 && !this->isTurning() &&
                this->testFlag(CAM_TRANSITION) == 0) {
                mZoomWait = 15;
                mCollideTimer = 0.0f;
                this->setFlag(CAM_TURN_BY_BUTTON, 1);
                bool dca0 = isCamArtsGateClear(getTarget());
                if (dca0) {
                    if (this->testFlag(CAM_AIM) == 0) {
                        this->setFlag(CAM_AIM, 1);
                    }
                }
                startTurn(lookat, 1, 1, 1, 1, 0);
                if (dca0 &&
                    this->testFlag(CAM_AIM) != 0) {
                    this->clearFlag(CAM_AIM);
                }
            }
        }
        busy = ((int)cf::CfGameManager::testGameFlags(GAME_MASK_BUSY & ~GAME_FLAG_VISION_EVENT) |
                cf::CfGameManager::isEventRunning() |
                cf::CfGameManager::isPaused()) != 0;
        if (this->testFlag(CAM_AIM | CAM_BLEND_DISTANCE | CAM_TRANSITION) == 0 && uiBusy == 0) {
            if (mZoomWait != 0) {
                mZoomWait -= 1;
            } else if (!busy) {
                if (cf::CfGameManager::isFadeOutDone() == 0) {
                    updateZoom();
                }
            }
        }
        if (busy) {
            *out2 = 0.0f;
            *out1 = 0.0f;
        }
    }
    return result;
}
// Act on the requests other code left in the flags: CAM_JUMP_TO_TARGET, CAM_TURN_BEHIND, CAM_RESET_VIEW and
// CAM_RESET_PITCH start a turn.
void cf::CfCamFollow::syncFollowSnapshot(ml::CVec3* lookat, const ml::CVec3* srcPos) {
    if (this->testFlag(CAM_JUMP_TO_TARGET) != 0 &&
        mTargetObj != nullptr) {
        this->setFlag(CAM_TURN_BEHIND, 1);
        this->clearFlag(CAM_JUMP_TO_TARGET);
        *lookat = mCamLookat = mBlendLookat = mLastAim = mLastSource = *srcPos;
        f32 scale = mTargetObj->getRotY();
        ml::CVec3 v(cfCamFollowRelativePos.x, scale, 0.0f);
        updateFollowPos(&v, cfCamDefaultDistance);
    }
    if (this->testFlag(CAM_CLIMB_STARTED) != 0) {
        this->setFlag(CAM_TURN_BEHIND, 1);
        this->clearFlag(CAM_CLIMB_STARTED);
        mClimbTimer = 0;
    }
    if (this->testFlag(CAM_TURN_BEHIND) != 0 &&
        this->testFlag(CAM_TARGET_LOCK | CAM_TALL_TARGET) == 0 &&
        mPitchReturnCount > 0) {
        this->clearFlag(CAM_TURN_BEHIND);
    }
    if (this->testFlag(CAM_TURN_BEHIND | CAM_RESET_VIEW | CAM_RESET_PITCH) != 0) {
        int resetView = this->testFlag(CAM_RESET_VIEW);
        int resetPitch = this->testFlag(CAM_RESET_PITCH);
        this->clearFlag(CAM_TURN_BEHIND | CAM_RESET_VIEW | CAM_RESET_PITCH);
        mCollideTimer = 0.0f;
        if (!this->isTurning() &&
            this->testFlag(CAM_TRANSITION) == 0) {
            if (resetView != 0) {
                startTurn(lookat, 1, 1, 1, 1, 0);
            } else if (resetPitch != 0) {
                startTurn(lookat, 1, 0, 0, 0, 0);
            } else {
                startTurn(lookat, 0, 0, 0, 1, 0);
            }
        }
    }
}
// Keep the yaw within 65 degrees of the target's back while FOLLOW_CLIMBING is set. Returns whether it changed.
int cf::CfCamFollow::clampHeading(float* angle) {
    int result = 0;
    if (this->testFollowFlag(FOLLOW_CLIMBING) != 0 && mTargetObj != nullptr) {
        f32 w = wrapAnglePi(ml::pi +
                              mTargetObj->getRotY());
        f32 lo = w - 65.0f * ml::halfpi / 90.0f;
        f32 hi = w + 65.0f * ml::halfpi / 90.0f;
        if (*angle < lo - ml::halfpi) {
            *angle += ml::tau;
        } else if (*angle > hi + ml::halfpi) {
            *angle -= ml::tau;
        }
        if (*angle > hi) {
            *angle = hi;
            result = 1;
        } else if (*angle < lo) {
            *angle = lo;
            result = 1;
        }
    }
    return result;
}
// Turn around the target by pad input or toward mAimYaw. Without input the speed decays.
void cf::CfCamFollow::updateCamYaw(const ml::CVec3* lookat, float input) {
    if (input) {
        f32 scale;
        if (this->testFollowFlag(FOLLOW_STANDS_STILL) != 0) {
            scale = 1.3f * cfCamYawAccel;
        } else {
            scale = cfCamYawAccel;
        }
        // Set here: a value at its declaration changes the code.
        f32 lim = 1.0f;
        this->mYawInput = input * scale + this->mYawInput;
        if (this->isClassicPad()) {
            lim = ml::math::abs(input);
        }
        // clamp mYawInput into [-lim, lim]
        mYawInput = mYawInput < -lim ? -lim : (mYawInput > lim ? lim : mYawInput);
    } else {
        this->mYawInput *= cfCamInputDecay;
        f32 mag = ml::math::abs(this->mYawInput);
        if (mag <= ml::epsilon) {
            this->mYawInput = 0.0f;
        }
    }
    if (ml::math::abs(mAimYaw) > ml::epsilon ||
        ml::math::abs(this->mYawInput) > ml::epsilon) {
        ml::CVec3 toEye = mEye - *lookat;
        f32 pitch;
        f32 mag0 = mEyeDistance;
        f32 camY = mAngles.x;
        f32 yaw = toEye.getYaw();
        f32 angle = yaw;
        if (ml::math::abs(mAimYaw) > ml::epsilon) {
            f32 step = 0.2f * mAimYaw;
            // limit is the scaled constant; step is clamped to +/-limit
            f32 limit = ml::math::degToRad(cfCamYawStepMax);
            if (mAimYaw >= 0.0f) {
                if (step > limit) {
                    step = limit;
                }
            } else {
                if (step < -limit) {
                    step = -limit;
                }
            }
            angle = yaw + step;
            mAimYaw -= step;
        } else {
            angle = this->mYawInput * cfCamYawSpeed + yaw;
            clampHeading(&angle);
        }
        pitch = wrapAnglePi(camY);
        angle = wrapAnglePi(angle);
        f32 mag = mag0 * ml::math::cos(pitch);
        f32 sn = ml::math::sin(angle);
        mEye.x = mag * sn + lookat->x;
        mEye.z = mag * ml::math::cos(angle) + lookat->z;
        mAngles.y = angle;
    }
}
// Range of the pitch. Some movement states of the target have a smaller one.
void cf::CfCamFollow::getPitchRange(float* outA, float* outB) {
    *outB = cfCamMaxPitch;
    *outA = cfCamMinPitch;
    f32 d = 1e+01f;
    if (this->testFollowFlag(FOLLOW_IN_WATER) != 0) {
        *outA = ml::math::degToRad(-d);
    } else if (this->testFollowFlag(FOLLOW_LOOKAT_RAISED) != 0) {
        *outA = ml::math::degToRad(-d);
    } else if (this->testFollowFlag(FOLLOW_NEAR_WATER) != 0) {
        *outA = ml::math::degToRad(-d);
    } else if (this->testFollowFlag(FOLLOW_CLIMBING) != 0) {
        *outA = ml::math::degToRad(-4e+01f);
    }
}
// Follow-heading update. Decays mPitchInput from the stick input,
// nudges mPitchOffset toward 0, then blends mAngles (heading) toward the target
// with event/pad-flag overrides and writes the blended vec via CfCamFollow::buildOffset.
void cf::CfCamFollow::updateCamPitch(const ml::CVec3* dir, float input) {
    if (this->testFlag(CAM_PITCH_RETURNING) != 0) {
        input = 0.0f;
    }
    if (input) {
        // decay rate, doubled under FOLLOW_STANDS_STILL
        f32 rate;
        if (this->testFollowFlag(FOLLOW_STANDS_STILL) != 0) {
            rate = 1.3f * cfCamPitchAccel;
        } else {
            rate = cfCamPitchAccel;
        }
        mPitchInput -= input * rate;
        f32 clampLim = 1.0f;
        if (this->isClassicPad()) {
            clampLim = ml::math::abs(input);
        }
        mPitchInput = mPitchInput < -clampLim ? -clampLim : (mPitchInput > clampLim ? clampLim : mPitchInput);

        if (ml::math::abs(mPitchInput) > ml::epsilon) {
            f32 step = 1.0f;
            if (this->testFlag(CAM_SLOPE_PITCH) != 0 || this->mPitchOffset >= 2e+01f) {
                step *= 2.0f;
            }
            // pull mPitchOffset back toward zero by `step`, clamping at 0
            if (mPitchOffset > 0.0f) {
                mPitchOffset -= step;
                if (mPitchOffset < 0.0f) mPitchOffset = 0.0f;
            } else if (mPitchOffset < 0.0f) {
                mPitchOffset += step;
                if (mPitchOffset > 0.0f) mPitchOffset = 0.0f;
            }
        }
    } else {
        mPitchInput *= cfCamInputDecay;
    }

    f32 minAng;
    f32 maxAng;
    getPitchRange(&minAng, &maxAng);
    if (mAngles.x > maxAng) {
        mAngles.x = maxAng;
    }
    if (mAngles.x < minAng) {
        mAngles.x += 0.01f;
        if (mAngles.x > minAng) {
            mAngles.x = minAng;
        }
        minAng = mAngles.x;
    }

    f32 pitch = mAngles.x;
    int snap = 0;
    if (this->testFlag(CAM_TALL_TARGET) != 0 && this->testFollowFlag(FOLLOW_STATE_SAVED) == 0) {
        snap = 1;
    }

    if (ml::math::abs(mPitchInput) > ml::epsilon) {
        pitch = wrapAnglePi(pitch);
        f32 delta = mPitchInput * cfCamPitchSpeed;
        if (this->testFollowFlag(FOLLOW_WATER_AT_EYE) != 0 && this->testFollowFlag(FOLLOW_IN_WATER) != 0) {
            delta *= 0.2f;
        }
        f32 turned = mAngles.x + delta;
        turned = wrapAnglePi(turned < minAng ? minAng : (turned > maxAng ? maxAng : turned));
        mAngles.x = turned;
        if (snap) {
            mAimPitch += turned - pitch;
        }
    } else {
        mPitchInput = 0.0f;
    }

    if (this->testFollowFlag(FOLLOW_STATE_SAVED) == 0) {
        if (snap) {
            mPitchReturnCount = 8;
            mAngles.x += 0.3f * (mAimPitch - mAngles.x);
        } else if (this->testFlag(CAM_TARGET_LOCK) != 0) {
            mPitchReturnCount = 8;
        } else if (mPitchReturnCount > 0) {
            mPitchReturnCount--;
            mAngles.x += 0.15f * (mSavedPitch - mAngles.x);
            if (mPitchReturnCount <= 0) {
                // countdown finished: snap to mSavedPitch once both error terms are tiny
                f32 mag23C = mDistance - mDistance;
                snap = 1;
                if (ml::math::abs(mag23C) > 0.1f) {
                    snap = 0;
                }
                f32 err = this->mSavedPitch - mAngles.x;
                if (ml::math::abs(err) > 0.1f) {
                    snap = 0;
                }
                if (snap) {
                    mAngles.x = this->mSavedPitch;
                    this->clearFlag(CAM_PITCH_RETURNING);
                } else {
                    mPitchReturnCount = mPitchReturnCount + 1;
                }
            }
        }
    }

    f32 ang = mAngles.x;
    if (ang > cfCamMaxPitch) {
        ang = cfCamMaxPitch;
    } else if (ang < minAng) {
        ang = minAng;
    }
    f32 heading = wrapAnglePi(ang);

    ml::CVec3 angles(mAngles);
    ang = heading + ml::math::degToRad(this->mPitchOffset);
    if (ang > cfCamMaxPitch) {
        ang = cfCamMaxPitch;
    } else if (ang < minAng) {
        ang = minAng;
    }
    angles.x = wrapAnglePi(ang);

    ml::CVec3 out = buildOffset(*dir, angles, mEyeDistance);
    mEye = out;
}
// Raise the camera while the target falls, lower it again afterwards.
void cf::CfCamFollow::updateHeightOfs(int flag) {
    if (flag != 0) {
        f32 cap;
        f32 inc;
        f32 d = mHeightOfs;
        inc = 0.007f;
        cap = 0.3f;
        f32 sum = d + inc;
        mHeightOfs = sum;
        if (sum > cap) {
            mHeightOfs = cap;
        }
    } else if (ml::math::abs(mHeightOfs) < ml::epsilon) {
        mHeightOfs = 0.0f;
    } else {
        if (mHeightOfs >= 0.0f) {
            mHeightOfs -= 0.05f;
            if (mHeightOfs < 0.0f) {
                mHeightOfs = 0.0f;
            }
        } else {
            mHeightOfs += 0.05f;
            if (mHeightOfs >= 0.0f) {
                mHeightOfs = 0.0f;
            }
        }
    }
}
// camAccumOffset: builds a scaled offset from (src - dst) and accumulates it
// back into dst via the PS add kernel; when flag is set, src[1] is copied
// straight into dst[1] afterwards.
void camAccumOffset(ml::CVec3* dst, const ml::CVec3* src, int flag, f32 scale) {
    ml::CVec3 step = (*src - *dst) * scale;
    *dst = step + *dst;
    if (flag != 0) {
        dst->y = src->y;
    }
}
// When the line from the eye to the aim hits something, stop the aim just before it. Returns whether it hit.
int cf::CfCamFollow::aimOnCollide(ml::CVec3* lastAim, ml::CVec3* aim) {
    ml::CVec3 move = *aim - *lastAim;
    f32 lenSq = move.lenSq();
    if (lenSq > 9.0f || lenSq < 1e-5f) {
        return 0;
    }
    int hit = ScnColi_QuerySegment(aim, lastAim, 0x4a03, 0, 0) != 0;
    if (hit != 0) {
        ml::CVec3 hitPos;
        ml::CVec3 hitNormal;
        camSeedProbeVec(&hitPos, &hitNormal);
        move.normalizeSub();
        ml::CVec3 margin = hitNormal * 0.1f;
        hitPos += margin;
        *aim = hitPos;
    }
    return hit;
}
void camSeedProbeVec(ml::CVec3* outPos, ml::CVec3* outNormal) {
    ScnColi_CopyHitPos(outPos, 0);
    ScnColi_CopyHitNormal(outNormal, 0);
}
// Move the smoothed eye toward the eye, faster or slower depending on the state, after ground and collision
// correction.
void cf::CfCamFollow::smoothEye(ml::CVec3* a, const ml::CVec3& b) {

    ml::CVec3 aim(b);
    clearFollowFlag(0x2000000);
    if (this->testFollowFlag(FOLLOW_JUMP_GIMMICK) == 0 && mShakeId != 0 &&
        this->testFollowFlag(FOLLOW_FALLING) == 0) {
        CfCamEventManager::clearShakeClamp(mShakeId);
        mShakeId = 0;
    }
    int nearMode = 0;
    if (this->getType() >= 0 && this->getType() <= 1) {
        nearMode = 1;
    }
    int farMode = 0;
    if (this->getType() >= 0x10 && this->getType() <= 0x2B) {
        farMode = 1;
    }
    if (nearMode != 0 || farMode != 0) {
        aimOnCollide(&mLastAim, &aim);
    }
    ml::CVec3 eye(mEye);
    int moved = 0;
    int reset = groundReset(&mEye, &mSmoothEye, &eye);
    if (reset != 0) {
        cfCamWaterBlend = 0.5f;
        eye = mSmoothEye + (eye - mSmoothEye) * cfCamWaterBlend;
        moved = 1;
    }
    if (correctCamGround(&aim, a, &mSmoothEye, reset) != 0) {
        mCollideTimer = 30.0f;
        f32 rate = 0.4f;
        if (reset != 0) {
            f32 aimLenSq = (*a - aim).lenSq();
            
            f32 eyeLenSq = (eye - aim).lenSq();
            if ((this->testFollowFlag(FOLLOW_IN_WATER) != 0 ||
                 this->testFollowFlag(FOLLOW_WATER_AT_EYE) != 0) &&
                a->y < eye.y) {
                if (cf::CfGameManager::testDebugFlag(8) != 0) {
                    textDebugPrint(0x80, 0x104, "water high wa:%.3f map:%.3f %.2f %.2f\n", eyeLenSq, aimLenSq,
                                        a->y, eye.y);
                }
                a->y = eye.y;
            }
        }
        ml::CVec3 diff = *a - mSmoothEye;
        if (!diff.isZero()) {
            f32 len = diff.length();
            f32 excess = len - 16.0f;
            f32 target;
            if (excess > 0.0 && this->testFollowFlag(0x2000000) == 0) {
                target = excess / 16.0f + rate;
                if (target >= 0.9f) {
                    target = 0.9f;
                }
                mCollideTimer = 0.0f;
            } else if (this->testFollowFlag(FOLLOW_STANDS_STILL) != 0) {
                if (len >= 5.0f) {
                    target = 0.4f;
                } else {
                    if ((this->testFollowFlag(FOLLOW_IN_WATER) != 0 &&
                         this->testFollowFlag(FOLLOW_CROSSES_WATER) != 0) ||
                        this->testFollowFlag(FOLLOW_WATER_AT_EYE) != 0) {
                        target = 0.1f;
                    } else if (0x10 <= mType && mType <= 0x2B) {
                        target = 0.3f;
                        mFollowRate += (target - mFollowRate) * 0.3f;
                        mCollideTimer = 0.0f;
                    } else {
                        target = 0.2f;
                    }
                    mFollowRate += (target - mFollowRate) * 0.3f;
                }
            } else {
                this->testFollowFlag(FOLLOW_FACES_CAMERA);
                target = 0.4f;
                mFollowRate += (target - mFollowRate) * 0.5f;
            }
            mFollowRate += (target - mFollowRate) * 0.2f;
            if (cf::CfGameManager::testDebugFlag(8) != 0) {
                textDebugPrint(0x10, 0x198, "blend:%.2f l:%.2f", mFollowRate, len);
            }
            rate = mFollowRate;
        }
        if (this->testFollowFlag(FOLLOW_ON_VOLUME) != 0) {
            mSmoothEye.x += diff.x * rate;
            mSmoothEye.z += diff.z * rate;
            mSmoothEye.y = a->y;
        } else {
            mSmoothEye = mSmoothEye + diff * rate;
        }
        cfCamWaterBlend = 0.4f;
        *a = mSmoothEye;
        moved = 1;
    } else if (reset != 0) {
        if (cf::CfGameManager::testDebugFlag(8) != 0) {
            textDebugPrint(0x10, 0x198, "water:%.2f y:%.3f", cfCamWaterBlend,
                                eye.y - mSmoothEye.y);
        }
        mSmoothEye = mSmoothEye + ((eye - mSmoothEye) * cfCamWaterBlend);
        *a = mSmoothEye;
    }
    mLastAim = aim;
    if (moved == 0) {
        f32 target = 0.4f;
        f32 step = 0.05f;
        if (this->testFollowFlag(FOLLOW_STANDS_STILL) == 0) {
            mCollideTimer = 0.0f;
            step = 0.1f;
        }
        if (mCollideTimer >= 30.0f) {
            mFollowRate = 0.1f;
        }
        if (this->testFollowFlag(FOLLOW_JUMP_GIMMICK) != 0) {
            getPlayClockRate();
            if (mShakeDelay > 0.0f) {
                mShakeDelay -= getPlayClockRate();
                mFollowRate = 0.0f;
                if (mShakeDelay <= 0.0f) {
                    mShakeId = CfCamEventManager::forwardShake(&sCamShakeParamsA, 1);
                }
                return;
            }
            mShakeDelay = 0.0f;
            target = 0.4f;
        } else if (mShakeId != 0 && this->testFollowFlag(FOLLOW_FALLING) != 0) {
            target = 0.4f;
        } else if (this->testFollowFlag(FOLLOW_JUMPING) != 0) {
            mCollideTimer = 0.0f;
            target = 1.0f;
            step = 0.5f;
        }
        if (mCollideTimer <= 0.0f) {
            mCollideTimer = 0.0f;
            mFollowRate += (target - mFollowRate) * step;
        } else {
            mCollideTimer -= getPlayClockRate();
        }
        camAccumOffset(&mSmoothEye, &mEye, this->testFollowFlag(FOLLOW_ON_VOLUME),
                          mFollowRate);
        if (cf::CfGameManager::testDebugFlag(8) != 0) {
            textDebugPrint(0x10, 0x198, "blend:%.2f %.1f", mFollowRate, mCollideTimer);
        }
    }
}
// Zoom by the two zoom buttons between 2 and 15. Zooming out stops at a wall.
void cf::CfCamFollow::updateZoom() {
    if (this->testFlag(CAM_PITCH_RETURNING) != 0) {
        return;
    }
    if (camPadIsZoomInHeld(this) != 0) {
        f32 r = mDistance - cfCamZoomSpeed;
        mDistance = r;
        if (r < 2.0f) {
            mDistance = 2.0f;
        }
    }
    if (camPadIsZoomOutHeld(this) != 0) {
        ml::CVec3 toEye = mSmoothEye - mBlendLookat;
        normalizeInPlace(&toEye);
        ml::CVec3 start = mSmoothEye + (toEye * 1.0f);
        int hit = ScnColi_QuerySegment(&start, &mSmoothEye, 0x44a03, 0, 0) != 0;
        if (hit != 0) {
            return;
        }
        f32 r = mDistance + cfCamZoomSpeed;
        mDistance = r;
        if (r > 15.0f) {
            mDistance = 15.0f;
        }
    }
}
// One step of a transition: blends rotation, look-at position, distance and field of view.
void cf::CfCamFollow::runTransition() {
    mProgress += mProgressStep;
    if (mProgress >= 1.0f) {
        mProgress = 1.0f;
        this->clearFlag(CAM_TRANSITION);
    }
    f32 t = mProgress;

    ml::CMat33 rot;
    ml::CQuat startRot;
    ml::CQuat endRot;
    startRot.setRotZXY(&mStartRot);
    startRot.normalize();
    endRot.setRotZXY(&mEndRot);
    endRot.normalize();
    ml::CQuat curRot = ml::CQuat::slerp(startRot, endRot, t);
    curRot.normalize();
    rot.setRotQuat(curRot);

        f32 outA;
    f32 outB;

    f32 blendDist = mProgress * (mEndDistance - mStartDistance) + mStartDistance;
    ml::CVec3 source = getFollowSrc();
    ml::CVec3 lookat = (source - mStartLookat) * mProgress + mStartLookat;
    setFov(
        mProgress * (4e1f - mStartFov) + mStartFov);

    ml::CVec3 offset;
    offset = rot * ml::CVec3(0.0f, 0.0f, -blendDist);

    mEye.x = lookat.x - offset.x;
    mEye.z = lookat.z - offset.z;
    mEye.y = lookat.y + offset.y;
    mAimYaw = 0.0f;
    mHeightOfs = 0.0f;
    this->testFlag(CAM_TRANSITION);

    mEyeDistance = mDistance + mDistanceLag;
    f32 pitchDiff = mStartRot.x - mEndRot.x;
    int big = ml::math::abs(pitchDiff) > 0.01f;
    camDirToAngles(&lookat, &mEye,
                  &mAngles, big, 0, mEyeDistance);

    ml::CVec3 angles(mAngles);
    getPitchRange(&outA, &outB);
    f32 sum = angles.x + ml::math::degToRad(mPitchOffset);
    angles.x = sum;
    if (sum > cfCamMaxPitch) {
        angles.x = cfCamMaxPitch;
    } else if (sum < outA) {
        angles.x = outA;
    }
    angles.x = wrapAnglePi(angles.x);

    mCamPos = mEye = buildOffset(lookat, angles, mEyeDistance);
    resetHistory(&lookat);
    mBlendLookat = lookat;
    mCamLookat = lookat;
    mLastSource = lookat;
    mLastAim = lookat;
    mFollowRate = 0.1f;
    int isFadedOut = 0;
    CScn* scene = CfRes::getScene();
    if (scene != nullptr) {
        ml::CCol4 fadeColor(*scene->getFadeColor());
        if (fadeColor.a >= 0.9f) {
            isFadedOut = 1;
        }
    }
    if (isFadedOut == 0) {
        ml::CVec3 eye(mEye);
        smoothEye(&eye, lookat);
    } else {
        mSmoothEye = mEye;
    }
    applyToCamera(mSmoothEye, lookat + mLiftOffset, 0, cfCamFov,
                  0.0f);
    cfCamFollowDistance = mDistance;
    cfCamFollowRelativePos.x = mAngles.x;
    cfCamFollowRelativePos.y = mAngles.y;
}
// One step of a turn: blends rotation and distance from start to end and lets the pitch offset fade.
void cf::CfCamFollow::runTurn(ml::CVec3* center) {
    if (this->isTurning()) {
        mProgress += mProgressStep;
        if (mProgress >= 1.0f) {
            mProgress = 1.0f;
            if (this->testFlag(CAM_TURN_BY_BUTTON) != 0) {
                this->clearFlag(CAM_TURN_BY_BUTTON);
            }
        }
    }
    if (this->testFlag(CAM_BLEND_DISTANCE) != 0) {
        mDistance = (1.0f - mProgress) * mDistanceDiff + mEndDistance;
        if (mProgress >= 1.0f) {
            this->clearFlag(CAM_BLEND_DISTANCE);
            mDistance = mEndDistance;
        }
    }
    if (this->isPitchFading()) {
        if (this->testFollowFlag(FOLLOW_CLIMBING_OFF) != 0) {
            mPitchOffset *= 0.8f;
        } else if (ml::math::abs(mPitchOffset) > 0.05f) {
            mPitchOffset *= 0.75f;
        } else {
            mPitchOffset *= 0.4f;
        }
        if (ml::math::abs(mPitchOffset) < ml::epsilon) {
            mPitchOffset = 0.0f;
            this->clearFlag(CAM_PITCH_FADING);
        }
    }
    if (this->isTurning()) {
        if (mProgress >= 1.0f) {
            this->endTurn();
        }
        f32 t = mProgress;
        f32 relSpan = mDistance + mDistanceLag;
        ml::CMat33 rot;
        ml::CQuat startRot;
        ml::CQuat endRot;
        startRot.setRotZXY(&mStartRot);
        startRot.normalize();
        endRot.setRotZXY(&mEndRot);
        endRot.normalize();
        ml::CQuat curRot = ml::CQuat::slerp(startRot, endRot, t);
        curRot.normalize();
        rot.setRotQuat(curRot);
        ml::CVec3 offset;
        offset = rot * ml::CVec3(0.0f, 0.0f, -relSpan);
        mEye.x = center->x - offset.x;
        mEye.z = center->z - offset.z;
        mEye.y = center->y + offset.y;
        mAimYaw = 0.0f;
        mEyeDistance = relSpan;
        f32 pitchDiff = mStartRot.x - mEndRot.x;
        int flag = ml::math::abs(pitchDiff) > 0.01f;
        // The last argument is not used.
        camDirToAngles(center, &mEye,
                      &mAngles, flag, 0,
                      mEyeDistance);
        mEye = buildOffset(*center, mAngles, mEyeDistance);
        f32 v = mProgress * (40.0f - mStartFov) + mStartFov;
        setFov(v);
    }
}
// Write position, look-at position and field of view into the scene camera.
void cf::CfCamFollow::applyToCamera(const ml::CVec3& pos, const ml::CVec3& lookat, int c, float fov, float roll) {
    mCamPos = pos;
    mCamPos.y += mHeightOfs;
    cfCamFollowRelativePos.x = mAngles.x;
    cfCamFollowRelativePos.y = mAngles.y;
    if (this->isActiveSlot()) {
        mScnCamera->pointAt(mCamPos, lookat, roll);
        mScnCamera->setFovY(fov);
    }
}
void cf::CfCamFollow::postUpdate() {}
void cf::CfCam::nopVirtFloat(float f) { (void)f; }
// Test the segment against the map and against the collision objects. The nearer hit goes into cfCamProbeVec
// and cfCamProbeNormal. Returns whether anything was hit.
int camProbePos(const ml::CVec3& from, const ml::CVec3& to, int mask) {
    int ret = ScnColi_QuerySegment(&from, &to, mask, 0, 0);
    int probe = ret != 0;
    if (probe != 0) {
        camSeedProbeVec(&cfCamProbeVec,
                      &cfCamProbeNormal);
    }
    CTaskColiManager* coli = CTaskColiManager::getInstance();
    bool r = coli->querySegment(&from, &to, 5, nullptr);
    if (r != 0) {
        ml::CVec3 hitPos;
        ml::CVec3 hitNormal;
        hitPos = CTaskColiManager::getInstance()->getHitPos();
        hitNormal = CTaskColiManager::getInstance()->getHitNormal();
        if (probe != 0) {
            f32 f = ml::CVec3::distSq(from, cfCamProbeVec);
            if (ml::CVec3::distSq(from, hitPos) < f) {
                cfCamProbeVec = hitPos;
                cfCamProbeNormal = hitNormal;
            }
        } else {
            cfCamProbeVec = hitPos;
            cfCamProbeNormal = hitNormal;
        }
    }
    int result = 0;
    if (probe != 0 || r != 0) {
        result = 1;
    }
    return result;
}
int camProbeClosest(ml::CVec3* out, u32 probeArg, f32 lift, f32 rayArg) {
    bool probe = ScnColi_QueryVertical(out, lift, rayArg, probeArg, 0, 0) != 0;
    if (probe != 0) {
        camSeedProbeVec(&cfCamProbeVec,
                      &cfCamProbeNormal);
    }
    ml::CVec3 top(*out);
    top.y += lift;
    CTaskColiManager* coli = CTaskColiManager::getInstance();
    bool hit = coli->querySegment(out, &top, 5, nullptr);
    if (hit != 0) {
        ml::CVec3 posA;
        ml::CVec3 posB;
        posA = CTaskColiManager::getInstance()->getHitPos();
        posB = CTaskColiManager::getInstance()->getHitNormal();
        if (probe != 0) {
            // keep the shared globals only when the new camera is closer
            f32 best = ml::CVec3::distSq(*out, cfCamProbeVec);
            if (ml::CVec3::distSq(*out, posA) < best) {
                cfCamProbeVec = posA;
                cfCamProbeNormal = posB;
            }
        } else {
            cfCamProbeVec = posA;
            cfCamProbeNormal = posB;
        }
    }
    return probe != 0 || hit != 0 ? 1 : 0;
}
// camCopyProbeHit: copy the two shared camera-relative position globals
// (cfCamProbeVec / &cfCamProbeNormal) into the caller's vectors.
void camCopyProbeHit(ml::CVec3* outPos, ml::CVec3* outNormal) {
    *outPos = cfCamProbeVec;
    *outNormal = cfCamProbeNormal;
}
bool cf::CfCamFollow::canAimFree() {
    return !this->testFlag(CAM_SLOPE_OFF) && !this->testFollowFlag(0x10000000);
}
// Move *out toward the ratio a * c asks for, in bands by its size, never beyond b.
void camScaleClamp(f32* out, double a, f32 b, f32 c) {
    f32 ratio;
    f32 limit = b;
    if (c > 2.0f) {
        c = 2.0f;
    }
    f32 t = (f32)a * c;
    if (ml::math::abs(t) <= 0.1f) {
        *out = 0.3f * t;
    } else {
        f32 g = 0.3f;
        f32 mag = ml::math::abs(t);
        int overCap = mag >= 18.0f;
        if (overCap) {
            g = 0.7f;
            ratio = t / 15.0f;
        } else if (mag >= 1e+01f) {
            g = 0.5f;
            ratio = t / 2e+01f;
        } else if (mag >= 5.0f) {
            g = 0.5f;
            ratio = t / 3e+01f;
        } else {
            ratio = t / 40.0f;
        }
        f32 magRatio = ml::math::abs(ratio);
        f32 magOut = ml::math::abs(*out);
        if (limit * *out < 0.0f) {
            ratio = t / 3e+01f;
            magRatio = ml::math::abs(ratio);
            *out = -*out;
            if (g < 0.5f) {
                g = 0.5f;
            }
        }
        if (magOut < 0.01f) {
            *out = ratio;
        } else if (magRatio > magOut) {
            *out += g * (ratio - *out);
        }
    }
    if (limit * *out < 0.0f) {
        *out = -*out;
    }
    if (ml::math::abs(*out) > ml::math::abs(limit)) {
        *out = limit;
    }
}
// Track the distance to the eye, the slope ahead of the target and cliff edges, and steer the pitch offset
// by them. Returns whether the error of the distance is above the tolerance.
bool cf::CfCamFollow::trackSlope(ml::CVec3* target) {
    int fallMode;
    int probeMode;
    bool far;
    cf::CfObjectActor* owner;
    int missCount;
    ml::CVec3 dir;
    dir = mEye - *target;
    dir.y = 0.0f;
    f32 dist = normalizeReturnLength(&dir);
    if (this->testFollowFlag(FOLLOW_STATE_SAVED) != 0) {
        return false;
    }
    f32 horiz = mEyeDistance * ml::math::cos(mAngles.x);
    f32 distErr = dist - horiz;
    far = ml::math::abs(distErr) > 0.01f;
    clearFollowFlag(FOLLOW_FACES_CAMERA);
    if (cf::CfGameManager::testGameFlags(GAME_FLAG_GAME_OVER)) {
        return far;
    }

    bool manual = this->isModeOff() || this->keepsDirection() ||
                  this->testFollowFlag(FOLLOW_PUSHED) != 0;
    if (manual) {
        if (mTargetObj != nullptr) {
            mEye.x += mSourceMove.x;
            mEye.z += mSourceMove.z;
            mEye = buildOffset(*target, mAngles, mEyeDistance);
        }
    } else {
        if (far) {
            f32 step;
            if (ml::math::abs(distErr) > 0.05f) {
                step = distErr;
            } else {
                step = 0.5f * distErr;
            }
            mEye.x -= dir.x * step;
            mEye.z -= dir.z * step;
        }
        if (this->testFollowFlag(FOLLOW_CLIMBING) != 0 && this->testFollowFlag(FOLLOW_CLIMBING_ON) == 0) {
            ml::CVec3 rel = mEye - *target;
            f32 radius = mEyeDistance;
            f32 pitch = mAngles.x;
            f32 yaw = rel.getYaw();
            if (clampHeading(&yaw) != 0) {
                pitch = wrapAnglePi(pitch);
                yaw = wrapAnglePi(yaw);
                f32 horiz = radius * ml::math::cos(pitch);
                mEye.x = horiz * ml::math::sin(yaw) + target->x;
                mEye.z = horiz * ml::math::cos(yaw) + target->z;
                mAngles.y = yaw;
            }
        }
    }

    if (mTargetObj != nullptr) {
        ml::CVec3 vel(mSourceMove);
        normalizeReturnLength(&vel);
        vel = mSourceMove;
        vel.y = 0.0f;
        f32 hspeed = normalizeReturnLength(&vel);
        f32 facing = ml::CVec3::dot(vel, dir);

        cf::CActParamAnimGame* child = static_cast<cf::CfObjectMove*>(mTargetObj)->getAnimTarget();
        fallMode = 0;
        bool falling = child != nullptr && child->hasFallenOff() && mSourceMove.y < 0.0f;
        if (falling && cf::CfGameManager::isFadeInDone()) {
            fallMode = 1;
        }

        f32 blend = 0.09f;
        if (hspeed > 0.06f) {
            if (ml::math::abs(facing) > 0.1f) {
                if (hspeed > 0.1f) {
                    mDistanceLag += 0.05f;
                } else {
                    mDistanceLag += 0.01f;
                }
                if (mDistanceLag > cfCamMaxDistanceLag) {
                    mDistanceLag = cfCamMaxDistanceLag;
                }
            }
        } else if (hspeed < 0.01f) {
            mDistanceLag -= 0.1f * mDistanceLag;
            if (ml::math::abs(mDistanceLag) < 0.01f) {
                mDistanceLag = 0.0f;
            }
        }

        vel = mSourceMove;
        f32 speed = normalizeReturnLength(&vel);
        owner = getObjectActor(mTargetObj);
        probeMode = 0;
        bool canProbe = owner != nullptr && fallMode == 0 &&
                        owner->hasActorStatus(cf::ACTOR_STATE_JUMP) == 0 &&
                        canAimFree() && this->testFollowFlag(FOLLOW_ON_VOLUME) == 0 &&
                        this->testFollowFlag(FOLLOW_CLIMBING) == 0 &&
                        this->testFlag(CAM_PAD_FREE) == 0;
        if (canProbe && cf::CfGameManager::isFadeInDone()) {
            probeMode = 1;
        }
        bool timer = cf::CfGameManager::isInBattle();
        if (this->isModeOff()) {
            this->setFlag(CAM_PAD_FREE_LATELY, 1);
        } else if (speed >= 0.01f) {
            this->clearFlag(CAM_PAD_FREE_LATELY);
        }

        f32 slopeY = vel.y;
        missCount = 0;
        int dropCount = 0;
        f32 slopeRate = mSmoothNormalY;
        if (this->testFollowFlag(FOLLOW_IN_WATER) == 0 && this->testFollowFlag(FOLLOW_ON_GROUND) != 0 &&
            cf::CfGameManager::isMapReady() && this->testFollowFlag(FOLLOW_JUMP_GIMMICK) == 0 &&
            speed > 0.01f) {
            ml::CVec3* pt;
            int lowIdx;
            f32 low2;
            f32 low = 1.0f;
            low2 = low;
            lowIdx = 0;
            int low2Idx = 0;
            ml::CVec3 probe = *owner->getPosVector() + ml::CVec3(0.0f, 1.1f, 0.0f);
            ml::CVec3 pts[4];
            pt = pts;
            int count = 0;
            for (int i = 0; i < 4; i++) {
                probe.x += 0.8f * vel.x;
                probe.z += 0.8f * vel.z;
                if (camProbeClosest(&probe, 0x44A05, -5.0f, 0.0f) == 0) {
                    break;
                }
                *pt = cfCamProbeVec;
                f32 w = cfCamProbeNormal.y;
                if (w <= low) {
                    low2 = low;
                    low2Idx = lowIdx;
                    low = w;
                    lowIdx = i;
                } else if (w < low2) {
                    low2 = w;
                    low2Idx = i;
                }
                probe.y = 1.1f + cfCamProbeVec.y;
                count++;
                pt++;
            }
            if (count >= 2) {
                ml::CVec3 slope = pts[count - 1] - pts[0];
                if (lowIdx > low2Idx) {
                    slope = pts[lowIdx] - pts[low2Idx];
                } else if (lowIdx == 0 && low2Idx == 0) {
                    slope = pts[1] - pts[0];
                }
                normalizeReturnLength(&slope);
                f32 w = 0.7f * low + 0.3f * low2;
                if (w < 0.96f) {
                    slopeRate = 0.8f * w + 0.2f * mSmoothNormalY;
                } else {
                    slopeRate = 0.4f * w + 0.6f * mSmoothNormalY;
                }
                slopeY = slope.y;
            }
        }

        if (this->testFollowFlag(FOLLOW_IN_WATER) == 0 && probeMode != 0 && !timer &&
            this->testFlag(CAM_PAD_FREE_LATELY) == 0 &&
            cf::CfGameManager::isMapReady() && !cf::CfGameManager::isInTown() &&
            !cf::CfGameManager::isFadeOutDone() && this->testFollowFlag(FOLLOW_JUMP_GIMMICK) == 0 &&
            speed > 0.01f) {
            ml::CVec3 base(*owner->getPosVector());
            if (this->testFollowFlag(FOLLOW_NEAR_WATER) != 0) {
                base.y += 1.8f;
            } else {
                base.y += 1.1f;
            }
            ml::CVec3 fwd = base - mSmoothEye;
            if (fwd.isZero()) {
                f32 heading = owner->cf::CfObject::getRotY();
                fwd.x = ml::math::sin(heading);
                fwd.z = ml::math::cos(heading);
            } else {
                fwd.y = 0.0f;
                normalizeInPlace(&fwd);
            }
            ml::CVec3 unused;
            ml::CVec3 hitPos;
            ml::CVec3 hitAux;
            ml::CVec3 from;
            from = *owner->getPosVector() + fwd * 7.0f;
            bool blocked = false;
            f32 h = 0.4f;
            for (int i = 0; i < 8; i++) {
                ml::CVec3 up(0.0f, h, 0.0f);
                blocked |= camProbePos(*owner->getPosVector() + up, from + up, 0x44A05);
                h += 0.1f;
            }
            if (!blocked) {
                for (int i = 0; i < 8; i++) {
                    from = base;
                    base += fwd * 1.0f;
                    if (camProbePos(base + fwd, from, 0x4A05) != 0) {
                        break;
                    }
                    if (camProbeClosest(&base, 0x4A05, -5.0f, 0.0f) == 0) {
                        missCount++;
                        if (missCount >= 2) {
                            break;
                        }
                        continue;
                    }
                    camCopyProbeHit(&hitPos, &hitAux);
                    if (hitAux.y < ScnColi_slopeCos45) {
                        if (camProbePos(base + fwd * 10.0f, from, 0x4A05) != 0) {
                            break;
                        }
                    }
                    if (hitAux.y < ScnColi_slopeCos45) {
                        dropCount++;
                    } else {
                        missCount = 0;
                        dropCount = 0;
                        hitPos.y += 1.1f;
                        base.y = hitPos.y;
                    }
                }
                if (ml::CVec3::dot(fwd, vel) < 0.0f) {
                    missCount = 0;
                }
            }
        }

        if (this->testFollowFlag(FOLLOW_NEAR_WATER) != 0) {
            missCount = 0;
        }
        int aiming = this->testFollowFlag(FOLLOW_CLIMBING);
        f32 pitchOfs = ml::math::radToDeg(mAngles.x) - cfCamDefaultPitch;
        f32 pitch = pitchOfs + mPitchOffset;
        setFollowFlag(FOLLOW_FACES_CAMERA, facing > 0.0f);
        f32 scale = 1.0f;
        if (mTargetObj != nullptr && mTargetObj->getController() != nullptr) {
            f32 v = static_cast<CActInput*>(mTargetObj->getController())->getInputRate();
            scale = v;
            if (v > 3.0f) {
                scale = 3.0f;
            } else if (v < 0.1f) {
                scale = 0.1f;
            }
        }
        if (missCount < 2) {
            mCliffCount = 0;
        }

        if (probeMode != 0 && (missCount >= 2 || dropCount >= 4)) {
            if (cf::CfGameManager::testDebugFlag(8) != 0) {
                textDebugPrint(0xC0, 0x70, "cliff adj:%d",
                                    missCount > dropCount ? missCount : dropCount);
            }
            if (missCount >= 2) {
                mCliffCount += 2;
            } else {
                mCliffCount += 1;
            }
            s16 n = mCliffCount;
            s16 c;
            if (n < 0) {
                c = 0;
            } else {
                c = 0x1000;
                if (n <= 0x1000) {
                    c = n;
                }
            }
            mCliffCount = c;
            if (mCliffCount >= 2) {
                this->setFlag(CAM_SLOPE_PITCH, 1);
                if (pitch < 35.0f) {
                    mPitchOffset += 1.0f;
                }
            }
        } else if (speed > 0.01f && (probeMode != 0 || aiming != 0)) {
            f32 decay = 0.25f;
            if (this->testFlag(CAM_SLOPE_PITCH) != 0) {
                decay *= 8.0f;
            }
            if (aiming != 0) {
                blend = 0.8f;
            } else {
                blend = camSineBlend(1, slopeRate);
            }
            if (!(this->testFollowFlag(FOLLOW_HIT_WALL) != 0 && speed < 0.25f)) {
                if (ml::math::abs(slopeY) < 0.06f && aiming == 0) {
                    if (mPitchReturnStep <= 0.01f) {
                        mPitchReturnStep = ml::math::abs(mPitchOffset) / 30.0f;
                    } else {
                        f32 r = ml::math::abs(mPitchOffset) / 30.0f;
                        if (r > mPitchReturnStep) {
                            mPitchReturnStep = r;
                        }
                    }
                    if (0.0f == mPitchOffset) {
                        mPitchOffset = 0.0f;
                    } else if (mPitchOffset > 0.0f) {
                        mPitchOffset -= mPitchReturnStep * scale;
                        if (mPitchOffset < 0.0f) {
                            mPitchOffset = 0.0f;
                            mPitchReturnStep = 0.0f;
                        }
                    } else if (mPitchOffset < 0.0f) {
                        mPitchOffset += mPitchReturnStep * scale;
                        if (mPitchOffset > 0.0f) {
                            mPitchOffset = 0.0f;
                            mPitchReturnStep = 0.0f;
                        }
                    }
                    if (this->testFlag(CAM_SLOPE_PITCH) != 0 &&
                        ml::math::abs(mPitchOffset) <= ml::epsilon) {
                        this->clearFlag(CAM_SLOPE_PITCH);
                    }
                } else {
                    f32 gain = 2.0f / cfCamSlopeFrames;
                    if (aiming != 0) {
                        if (ml::math::abs(mSourceMove.y) > ml::math::abs(mSourceMove.x) &&
                            ml::math::abs(mSourceMove.y) > ml::math::abs(mSourceMove.z)) {
                            slopeY = 10.0f * mSourceMove.y;
                            if (slopeY > 0.3f) {
                                slopeY = 0.3f;
                            } else if (slopeY < -0.3f) {
                                slopeY = -0.3f;
                            } else if (ml::math::abs(mSourceMove.y) < 0.005f) {
                                slopeY = 0.0f;
                            }
                        } else {
                            slopeY = 0.0f;
                        }
                    } else if (facing > 0.0f) {
                        slopeY = -slopeY;
                    }
                    bool settling = this->testFlag(CAM_SLOPE_PITCH) != 0 && mPitchOffset > cfCamSlopePitchDown;
                    bool canMove = blend >= 0.05f || this->testFlag(CAM_SLOPE_PITCH) != 0;
                    if (settling) {
                        if (mPitchOffset > 0.0f) {
                            mPitchOffset -= decay;
                            if (mPitchOffset <= cfCamSlopePitchDown) {
                                this->clearFlag(CAM_SLOPE_PITCH);
                            }
                        }
                    } else if (slopeY > 0.0f) {
                        f32 limit = cfCamSlopePitchUp * blend;
                        f32 rate = -slopeY;
                        rate = rate * gain;
                        rate = cfCamSlopePitchUp * rate;
                        camScaleClamp(&mPitchOffsetRate, -limit - pitch, scale * rate, scale);
                        f32 d = mPitchOffsetRate;
                        if (pitch > -limit && canMove) {
                            pitch += d;
                            mPitchOffset += d;
                            if (pitch < -limit) {
                                mPitchOffset = -limit - pitchOfs;
                                this->clearFlag(CAM_SLOPE_PITCH);
                            }
                        } else if (pitch < -limit && canMove && pitchOfs > -limit) {
                            pitch -= d;
                            mPitchOffset -= d;
                            if (pitch > -limit) {
                                mPitchOffset = -limit - pitchOfs;
                                this->clearFlag(CAM_SLOPE_PITCH);
                            }
                        }
                    } else if (slopeY < 0.0f) {
                        f32 limit = 1.2f * (cfCamSlopePitchDown * blend);
                        f32 rate = -slopeY;
                        rate = rate * gain;
                        rate = cfCamSlopePitchDown * rate;
                        camScaleClamp(&mPitchOffsetRate, limit - pitch, scale * rate, scale);
                        f32 d = mPitchOffsetRate;
                        if (pitch < limit && canMove) {
                            pitch += d;
                            mPitchOffset += d;
                            if (pitch > limit) {
                                mPitchOffset = limit - pitchOfs;
                            }
                        } else if (pitch > limit && canMove && pitchOfs < limit) {
                            pitch -= d;
                            mPitchOffset -= d;
                            if (pitch < limit) {
                                mPitchOffset = limit - pitchOfs;
                                this->clearFlag(CAM_SLOPE_PITCH);
                            }
                        }
                    } else if (0.0f == mPitchOffset) {
                        mPitchOffset = 0.0f;
                    } else if (mPitchOffset > 0.0f) {
                        mPitchOffset -= 0.5f;
                        if (mPitchOffset < 0.0f) {
                            mPitchOffset = 0.0f;
                            mPitchReturnStep = 0.0f;
                        }
                    } else if (mPitchOffset < 0.0f) {
                        mPitchOffset += 0.5f;
                        if (mPitchOffset > 0.0f) {
                            mPitchOffset = 0.0f;
                            mPitchReturnStep = 0.0f;
                        }
                    }
                }
            }
        } else if (fallMode != 0) {
            if (canAimFree()) {
                int hits = ScnColi_QueryVertical(mTargetObj->getPosVector(), -2.0f, 0.0f, 0x44A03, 0, 0);
                if (hits > 0) {
                    blend = 0.02f;
                }
                f32 maxPitch = cfCamFallPitch;
                f32 d = blend * (-vel.y * maxPitch);
                pitch += d;
                mPitchOffset += d;
                if (pitch > maxPitch) {
                    mPitchOffset = maxPitch - pitchOfs;
                }
            }
            this->setFlag(CAM_SLOPE_PITCH, 1);
        }
    }
    return far;
}
// Eye position from the look-at position, the pitch and the distance. The yaw is that of the current eye.
ml::CVec3 cf::CfCamFollow::buildOffset(const ml::CVec3& dir, const ml::CVec3& angles, float f) {
    if (cf::CfGameManager::testGameFlags(GAME_FLAG_GAME_OVER) != 0) {
        return mSmoothEye;
    }
    f32 lift = f * ml::math::sin(angles.x);
    f32 push = f * ml::math::cos(angles.x);
    if (cfCamTuneInitFlag != 0) {
        if (angles.x < 0.0f) {
            lift = 0.8f * ml::math::sin(angles.x);
        } else {
            lift *= 1.25f;
        }
    } else {
        if (angles.x < 0.0f) {
            lift *= cfCamLiftScale;
        } else {
            lift *= 1.25f;
        }
    }
    ml::CVec3 blend = mEye - dir;
    blend.y = 0.0f;
    normalizeInPlace(&blend);
    ml::CVec3 res;
    res.x = blend.x * push + dir.x;
    res.z = blend.z * push + dir.z;
    res.y = dir.y + lift;
    return res;
}
// Keep the eye above the water surface. Returns whether it was lifted.
int cf::CfCamFollow::groundReset(ml::CVec3* eye, ml::CVec3* lastEye, ml::CVec3* out) {
    int result = 0;
    ml::CVec3 below(*eye);
    below.y = below.y - sCamGroundProbeOffsetY;
    if (ScnColi_QuerySegment(lastEye, &below, 0, 0x40000, 0) != 0) {
        ml::CVec3 hitPos;
        ml::CVec3 hitNormal;
        camSeedProbeVec(&hitPos, &hitNormal);
        *out = hitPos;
        out->y = out->y + sCamGroundProbeOffsetY;
        cfCamWaterPos = *out;
        cfCamWaterNormal = hitNormal;
        result = 1;
        if (cf::CfGameManager::testDebugFlag(8) != 0) {
            textDebugPrint(0x90, 0x120, "water");
        }
    } else {
        *out = *eye;
    }
    setFollowFlag(FOLLOW_WATER_AT_EYE, result);
    return result;
}
// Keep the eye off the walls between it and the target, off collision objects and above the ground. Returns whether
// it was moved.
int cf::CfCamFollow::correctCamGround(ml::CVec3* aim, ml::CVec3* out, ml::CVec3* pos, int reset) {

    int row; // debug text line
    this->clearFlag(CAM_EYE_COLLIDED);
    int result = 0;
    ml::CVec3 eye(*out);
    ml::CVec3 hitPos;
    ml::CVec3 hitNormal;
    ml::CVec3 end(*out);
    int useBlend = 1;
    bool above = out->y - aim->y > 0.0f;
    int allowSnap = 0;
    bool hit = ScnColi_QuerySegment(aim, &eye, 0x4a03, 0, 0) != 0;

    if (hit) {
        camSeedProbeVec(&hitPos, &hitNormal);
        ScnColi_QuerySegment(aim, &eye, 0x4a03, 0, 1);
        ScnColi_GetHitCount();  // the result is not used
        int i;
        for (i = 0, row = 0x80; i < ScnColi_GetHitCount(); row += 0x10, i++) {
            ml::CVec3* pos = ScnColi_GetHitPos(i);
            ml::CVec3* info = ScnColi_GetHitNormal(i);
            if (above && info->y < -0.9f) {
                useBlend = 0;
            }
            
            f32 distA = (*pos - *aim).length();
            
            f32 distB = (*pos - eye).length();
            if (cf::CfGameManager::testDebugFlag(8) != 0) {
                textDebugPrint(0x30, row, "[%.2f %.2f %.2f] [%.2f %.2f %.2f] l:%.3f %.3f", pos->x,
                              pos->y, pos->z, info->x, info->y, info->z, distA,
                              distB);
            }
        }
    }

    if (hit && this->testFollowFlag(FOLLOW_IN_WATER | FOLLOW_WATER_AT_EYE) != 0) {
        bool blocked = ScnColi_QuerySegment(aim, &eye, 0x44a03, 0, 0) != 0;
        if (!blocked && mAngles.x >= 0.0f) {
            cf::CfObjectMove* actor = getMoveObject(mTargetObj);
            if (actor != nullptr && actor->getAnimTarget() != nullptr) {
                actor->getAnimTarget()->getWaterDepth();
            }
            if (out->y > hitPos.y + cfCamWallMargin || this->testFollowFlag(FOLLOW_FALLING | FOLLOW_SUBMERGED) == 0) {
                hit = false;
            }
        }
    }

    if (hit) {
        end = hitPos + hitNormal * cfCamWallMargin;
    }

    CTaskColiManager* coli = CTaskColiManager::getInstance();
    bool enumRet = coli->querySegment(aim, &end, 5, nullptr);
    f32 scale = cfCamWallMargin;
    if (hit || enumRet != 0) {
        if (enumRet != 0) {
            hitPos = CTaskColiManager::getInstance()->getHitPos();
            hitNormal = CTaskColiManager::getInstance()->getHitNormal();
            useBlend = 1;
        }
        if (useBlend != 0) {
            *out = hitPos + hitNormal * cfCamWallMargin;
        } else {
            // The hit is a ceiling: step back toward the target instead of along its normal.
            ml::CVec3 toTarget = *aim - eye;
            normalizeInPlace(&toTarget);
            *out = hitPos + toTarget * cfCamWallMargin;
        }
        result = 1;
        this->setFlag(CAM_EYE_COLLIDED, 1);
        if (this->testFollowFlag(FOLLOW_STANDS_STILL) != 0
            && this->testFollowFlag(FOLLOW_WATER_AT_EYE) != 0) {
            allowSnap = 1;
        }
    }

    if (!hit || allowSnap != 0) {
        if (ScnColi_QuerySphere(out, 0x4a03, 0, 1, cfCamWallMargin) != 0) {
            ml::CVec3 wallPos;
            ml::CVec3 wallNormal;
            ScnColi_CopyHitPos(&wallPos, 0);
            ScnColi_CopyHitNormal(&wallNormal, 0);
            int ok = 1;
            if (this->testFollowFlag(FOLLOW_IN_WATER) == 0) {
                if (above && wallNormal.y < -0.999f) {
                    ok = 0;
                } else if (ScnColi_GetHitCount() >= 2
                           && ml::math::abs(wallNormal.x) >= 0.999f) {
                    ok = 0;
                }
            }
            if (ok != 0) {
                *out = wallPos + (wallNormal * scale);
                result = 1;
                if (cf::CfGameManager::testDebugFlag(8) != 0) {
                    textDebugPrint(0x10, 0x170, "WALL [%.2f %.2f %.2f]",
                                  wallNormal.x, wallNormal.y, wallNormal.z);
                }
            }
        }
    }

    // Final downward ground clamp: lower the out height when the probe
    // reports ground above it.
    f32 lift = cfCamWallMargin - 0.005f;
    if (ScnColi_QueryVertical(out, -lift, ScnColi_slopeCos45, 0x44a03, 0, 0) != 0) {
        ml::CVec3 groundPos;
        ml::CVec3 groundNormal;
        ScnColi_CopyHitPos(&groundPos, 0);
        ScnColi_CopyHitNormal(&groundNormal, 0);
        if (groundNormal.y > 0.8f && groundPos.y + lift > out->y) {
            out->y = groundPos.y + lift;
        }
    }
    return result;
}
void cf::CfCamFollow::setLookatSrc(const ml::CVec3* src) {
    mLookatSrc = *src;
}
// Eye position from the look-at position, pitch and yaw, and the distance.
ml::CVec3 cf::CfCamFollow::offsetFromDir(const ml::CVec3& lookat, const ml::CVec3& angles, float distance) {
    ml::CVec3 offset;
    f32 s = distance * ml::math::cos(angles.x);
    offset.x = s * -ml::math::sin(angles.y);
    offset.z = s * -ml::math::cos(angles.y);
    offset.y = distance * ml::math::sin(angles.x);
    if (offset.y >= 0.0f) {
        offset.y *= 1.25f;
    } else if (cfCamTuneInitFlag != 0) {
        offset.y = ml::math::sin(angles.x) * 0.8f;
    } else {
        offset.y *= cfCamLiftScale;
    }
    return lookat + offset;
}
// Place the eye relative to an object (see camPickFollowAim for sel).
void cf::CfCamFollow::setPosOfs(cf::CfObject* src, ml::CVec3* pos, int sel) {
    if (src != nullptr) {
        ml::CVec3 aim = camPickFollowAim(src, *pos, sel);
        mSmoothEye = mEye = aim;
    }
}
// Take over the position of another follow camera.
void cf::CfCamFollow::copyCamState(cf::CfCam* src) {
    cf::CfCamFollow* state = dynamic_cast<cf::CfCamFollow*>(src);
    if (state != nullptr) {
        mSmoothEye = state->mSmoothEye;
        mEye = state->mEye;
        mLastSource = state->mLastSource;
        mCamLookat = state->mCamLookat;
        mFov = state->mFov;
        mLookatSrc = state->mCamLookat;
    }
}
// Pitch and yaw from `from` to `to`, undoing the height factors of buildOffset. The pitch is only written when setPitch
// is set.
void camDirToAngles(const ml::CVec3* from, const ml::CVec3* to, ml::CVec3* out, int setPitch, int flag3,
                   f32 heading) {
    // Not used, though the callers pass it.
    (void)heading;
    ml::CVec3 dir = *to - *from;
    f32 len = dir.getLengthXZ();
    out->y = dir.getYaw();
    if (cfCamTuneInitFlag != 0) {
        if (setPitch != 0) {
            if (dir.y >= 0.0f) {
                dir.y *= 0.8f;
                out->x = ml::math::atan2Rad(dir.y, len);
            } else {
                dir.y *= cfCamLiftScaleInv;
                out->x = ml::math::atan2Rad(dir.y, 1.0f);
            }
        }
    } else if (setPitch != 0) {
        if (flag3 != 0) {
            out->x = ml::math::atan2Rad(dir.y, len);
        } else {
            dir.y *= 0.8f;
            out->x = ml::math::atan2Rad(dir.y, len);
        }
    }
}
// camApplyBasis: build a follow-parameter vec3 - init a stack temp, scale it
// by the float arg via CMat33::setRotY, derive the follow offset with
// CMat33::operator*, then hand the result to CVec3::operator+.
ml::CVec3 camApplyBasis(const ml::CVec3& base, const ml::CVec3& offset, float yaw) {
    ml::CMat33 rotation;
    rotation.setRotY(yaw);
    ml::CVec3 rotated = rotation * offset;
    return base + rotated;
}
// Node names, by -sel in camPickFollowAim.
const char* cfCamJointNamePtrTable[7] = {
    "", "JUhead", "JUhd_L", "JUhd_R", "JLhip", "JLft_L", "JLft_R",
};
// Position relative to an object: sel > 0 is an effect point, sel < 0 a joint of cfCamJointNamePtrTable,
// 0 the object itself or, for an empty offset, its movement node.
ml::CVec3 camPickFollowAim(cf::CfObject* src, const ml::CVec3& pos, int sel) {
    if (src != nullptr) {
        ml::CMat33 pad;  // not used
        ml::CVec3 cur(*src->getPosVector());
        if (sel > 0) {
            const ml::CMat34* sample = src->getEffectPointMatrix(sel);
            ml::CVec3 v = sample->getTranslation();
            cur = v;
        } else if (sel < 0) {
            ml::CVec3 v = src->findNodeMatrix(cfCamJointNamePtrTable[-sel])->getTranslation();
            cur = v;
        } else {
            if (pos.isZero()) {
                const ml::CMat34* p = src->getMoveNodeMatrix();
                if (p != nullptr) {
                    ml::CVec3 v = p->getTranslation();
                    cur = v;
                }
            }
        }
        return camApplyBasis(cur, pos, src->getRotY());
    } else {
        return pos;
    }
}

// Transform two world positions into the space of the object.
void cf::CfObject::xformAimPairInv(ml::CVec3* dst1, ml::CVec3* dst2) {
    if (this == nullptr) {
        return;
    }
    ml::CMat34 mtx;
    mtx.setRotY(getRotY());
    mtx.replaceTranslation(*getPosVector());
    mtx.invertRigid();
    ml::CVec3 local1 = mtx * *dst1;
    *dst1 = local1;
    ml::CVec3 local2 = mtx * *dst2;
    *dst2 = local2;
}
// Position of a camera that looks from the direction `dir` at the point. The distance is at least cfCamDefaultDistance.
ml::CVec3 camPosFromLookat(const ml::CVec3& lookat, const ml::CVec3& dir, f32 speed) {
    ml::CMat33 dirFrame;
    dirFrame.setRotZXY(dir);

    // Clamp speed to its configured minimum.
    if (speed < cfCamMinDistance) {
        speed = cfCamDefaultDistance;
    }

    ml::CVec3 scaled = dirFrame * ml::CVec3(0.0f, 0.0f, speed);
    return lookat + scaled;
}
// camPosMinusOffset: like camPosFromLookat, but subtracts the transformed offset
// from `pos` (out = pos - R*offset) instead of adding it to a lookat point.
ml::CVec3 camPosMinusOffset(const ml::CVec3& pos, const ml::CVec3& dir, f32 speed) {
    ml::CMat33 dirFrame;
    dirFrame.setRotZXY(dir);

    // Clamp speed to its configured minimum.
    if (speed < cfCamMinDistance) {
        speed = cfCamDefaultDistance;
    }

    ml::CVec3 scaled = dirFrame * ml::CVec3(0.0f, 0.0f, speed);
    return pos - scaled;
}
// camVecToAngles: direction vector from `from` to `to` (dir = to - from); the
// dir length is returned, and the caller's vec gets a pitch/yaw pair via the
// sin-wrapper ml::math::atan2Rad (the yaw negated).
float camVecToAngles(const ml::CVec3* from, const ml::CVec3* to, ml::CVec3* angles) {
    ml::CVec3 dir = *to - *from;
    float dist = dir.length();
    float r = safeSqrtF(dir.x * dir.x + dir.z * dir.z);
    angles->x = ml::math::atan2Rad(dir.y, r);
    angles->y = -ml::math::atan2Rad(dir.x, -dir.z);
    return dist;
}
// The remote while CAM_REMOTE_PAD is set, otherwise the current pad.
CPad* cf::CfCamFollow::getActivePad() {
    if (this->testFlag(CAM_REMOTE_PAD) != 0) {
        return CDeviceRemotePad::getMainGCPad();
    }
    return cf::CfGameManager::getCurrentPad();
}
bool cf::CfCamFollow::isClassicPad() {
    return cf::CfGameManager::getCurrentPad()->mPadType == PAD_TYPE_CLASSIC;
}
// Whether a camera button (CamButton) is held. The remote pad has other bits for the first four.
int cf::CfCamFollow::runCamAction(int button) {
    if (this->testFlag(CAM_REMOTE_PAD) != 0) {
        switch (button) {
        case CAM_BUTTON_LEFT:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_RSTICK_LEFT);
        case CAM_BUTTON_RIGHT:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_RSTICK_RIGHT);
        case CAM_BUTTON_UP:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_RSTICK_UP);
        case CAM_BUTTON_DOWN:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_RSTICK_DOWN);
        case CAM_BUTTON_ZOOM_A:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_CORE_A);
        case CAM_BUTTON_ZOOM_B:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_CORE_B);
        }
    } else {
        switch (button) {
        case CAM_BUTTON_LEFT:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_LEFT);
        case CAM_BUTTON_RIGHT:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_RIGHT);
        case CAM_BUTTON_UP:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_UP);
        case CAM_BUTTON_DOWN:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_DOWN);
        case CAM_BUTTON_ZOOM_A:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_CORE_A);
        case CAM_BUTTON_ZOOM_B:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_CORE_B);
        }
    }
    return 0;
}
cf::CfCamFollow* cf::CfCamFollow::create(cf::CfObject* target, CScnItemCamera* camera) {
    return new (CfRes::getHeapHandle()) CfCamFollow(target, camera);
}
#pragma dont_inline reset
