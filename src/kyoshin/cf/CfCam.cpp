#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfCam.hpp"
#include "kyoshin/cf/IResInfo.hpp"  // isPauseFlagSet
#include "kyoshin/cf/CfGeometry.hpp"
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
#include "kyoshin/cf/CfObjectManager.hpp"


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
float cfCamWaterMargin = 0.5f;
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
ml::CVec3 cfCamDefaultLookatOffset(0.0f, 1.1f, 0.0f); // default look-at offset
float cfCamTallPitch = ml::math::degToRad(-4.5f);
float cfCamTallYawOffset = ml::math::degToRad(20.0f);
float cfCamLiftScaleInv = 1.0f / cfCamLiftScale;
const float cfCamMaxPitch = ml::math::degToRad(70.0f);
float cfCamMinPitch = ml::math::degToRad(-80.0f);
float cfCamVar_0p0f = 0;
u8 cfCamIgnoreOptions = 0;
u8 cfCamFixedLift = 0;
ml::CVec3 cfCamLookatOffset(cfCamDefaultLookatOffset);
float cfCamFollowDistance = cfCamDefaultDistance;
ml::CVec3 cfCamFollowAngles(ml::math::degToRad(cfCamDefaultPitch), 0.0f, 0.0f);
float cfCamFollowDistanceMirror = cfCamDefaultDistance;
ml::CVec3 cfCamFollowAnglesMirror(ml::math::degToRad(cfCamDefaultPitch), 0.0f, 0.0f);
cf::CfCamFollow* cfCamActiveInstance = nullptr;
CfCamEventManager* cfCamEventManagerPtr = nullptr;
ml::CVec3 cfCamHitPos(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamHitNormal(0.0f, 1.0f, 0.0f);
ml::CVec3 cfCamUnusedVec(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamWaterPos(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamWaterNormal(0.0f, 0.0f, 0.0f);
cf::CfCamSaveState cfCamSavedState;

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
const char* cfCamHeightNames[3] = {"High", "Normal", "Low"};

// Set the default look-at height and pitch from the opt_camlist columns at<name> and pitch<name>, where
// the name is the camera height (High, Normal, Low) and the row is the one of the camera's target.
// With resetAngles set the camera also turns back to its default angles (CAM_RESET_PITCH).
void cf::CfCam::reloadDefaults(int heightType, int resetAngles) {
    cfCamHeightType = heightType;
    int charaId = 1; // name-guess: the row
    // The getter is called twice.
    if (cf::CfGameManager::getFollowCamera() != nullptr) {
        cf::CfCam* cam = cf::CfGameManager::getFollowCamera();
        cf::CfObject* target = cam->getTarget();
        if (target != nullptr) {
            charaId = target->mDataIndex;
        }
    }

    BdatHeader* table = CBdat::getFP("opt_camlist");
    ml::FixStr<32> heightCol("at");
    ml::FixStr<32> pitchCol("pitch");
    const char** heightName = &cfCamHeightNames[heightType];
    heightCol += *heightName;
    pitchCol += *heightName;

    f32 height = 0.01f * getBdatStringColumnValue(table, heightCol.c_str(), charaId).s;
    f32 pitch = 0.1f * getBdatStringColumnValue(table, pitchCol.c_str(), charaId).s;
    cfCamLookatOffset.y = height;
    cfCamDefaultPitch = pitch;

    if (resetAngles != 0) {
        cf::CfCam* cam = cf::CfGameManager::getCamera();
        if (cam != nullptr) {
            cam->mFlags.mBits |= CAM_RESET_PITCH;
        }
    }
}

// Take the camera speeds from the game options.
void cf::CfCam::loadTurnSpeeds() {
    const CGameOption* option = CGameOption::getInstance();
    u32 speedX = option->mCameraSpeedX;
    cfCamYawSpeed = cfCamYawSpeeds[speedX];
    u32 speedY = option->mCameraSpeedY;
    cfCamPitchSpeed = cfCamPitchSpeeds[speedY];
    cfCamYawAccel = 0.045f;
    cfCamPitchAccel = 0.045f;
    cfCamInputDecay = 0.65f;
}
// Take the zoom speed from the game options.
void cf::CfCam::loadZoomSpeed() {
    const CGameOption* option = CGameOption::getInstance();
    u8 speed = option->mCameraZoomSpeed;
    cfCamZoomSpeed = cfCamZoomSpeeds[speed];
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
    cfCamFixedLift = 0;
    cfCamLiftScale = 1.25f;
    cfCamLiftScaleInv = 1.0f / cfCamLiftScale;
    cfCamMinPitch = ml::deg2rad * -40.0f;
    loadTurnSpeeds();
    loadZoomSpeed();
    reloadDefaults(heightType, resetAngles);
}
// name-guess, stripped. Evidence: its callees isZero, abs, length and `*= float` stand here, between initCamConsts and
// camSlopeWeight, though nothing before updateLiftOffset calls them. What it did with them is a guess: shorten a vector
// that is longer than the limit.
void cfCam_limitLength(ml::CVec3& vec, f32 limit) {
    if (!vec.isZero()) {
        f32 length = vec.length();
        if (length > limit) {
            vec *= limit / length;
        }
    }
}
// name-guess. How much a slope counts, by the y of its normal: 1 up to 0.75, then along a sine down to 0 on level
// ground. With isTruncated set, a weight above 0.1 is cut to a multiple of 0.01.
float camSlopeWeight(int isTruncated, float normalY) {
    f32 flatness = normalY - 0.75f;
    f32 weight = 1.0f;
    if (flatness > 0.0f) {
        f32 slope = 1.0f - flatness / 0.25f;
        slope = slope < 0.0f ? 0.0f : (slope > 1.0f ? 1.0f : slope);
        weight = ml::math::sin(slope * ml::halfpi);
        if (isTruncated != 0 && weight > 0.1f) {
            f32 rest = fmod(weight, 0.01f);
            if (weight >= 0.0f) {
                weight -= rest;
            } else {
                weight += rest;
            }
        }
    }
    return weight;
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

    setType(TYPE_FOLLOW_SMOOTH);
    resetConsts();

}
// Keeps the pitch for the next follow camera when CAM_TARGET_LOCK is set.
cf::CfCamFollow::~CfCamFollow() {
    if (this->getType() == TYPE_FOLLOW_SMOOTH && this->testFlag(CAM_TARGET_LOCK) != 0) {
        cfCamFollowAngles.x = mSavedPitch;
    }
    cfCamActiveInstance = nullptr;
}
// Reset the camera constants to their first values, set the flags that are on by default and reset the
// object.
void cf::CfCamFollow::resetConsts() {
    cfCamLookatOffset = cfCamDefaultLookatOffset;
    cfCamYawSpeed = 0.07f;
    cfCamPitchSpeed = 0.07f;
    cfCamYawAccel = 0.3f;
    cfCamPitchAccel = 0.3f;
    cfCamInputDecay = 0.65f;
    cfCamDefaultPitch = 7.5f;
    cfCamFov = 40.0f;
    cfCamVar_0p0f = 0.0f;
    cfCamWallMargin = 0.5f;
    cfCamWaterMargin = 0.5f;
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
    resetView(0);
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
    cf::CActParamAnimGame* anim = static_cast<cf::CfObjectMove*>(mTargetObj)->getAnimTarget();
    int isClimbing = 0;
    if (anim != nullptr && anim->isClimbing()) {
        isClimbing = 1;
    }
    setFollowFlag(FOLLOW_CLIMBING, isClimbing);
    if (anim != nullptr) {
        int isGettingOnOff = 0;
        if (anim->isClimbingOn() || anim->isClimbingOff()) {
            isGettingOnOff = 1;
        }
        if (isGettingOnOff == 0 && !this->testFollowFlag(FOLLOW_CLIMB_NOTED | FOLLOW_CLIMB_NO_START) &&
            anim->isClimbing()) {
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
    if (anim != nullptr && (anim->isClimbingOn() || anim->isClimbingOff())) {
        ml::CVec3 cur(mtx != nullptr ? camGetMtxTrans(*mtx) : mNodePos);
        ml::CVec3 delta = cur - mNodePos;
        if (anim->isClimbingOff()) {
            mNodeOffset.x *= 0.8f;
            mNodeOffset.z *= 0.8f;
            mNodeOffset.y += 0.1f * (mNodeOffsetY - mNodeOffset.y);
            mMotionPos = (mNodePos - mNodeOffset) + delta;
        } else {
            mMotionPos = (mNodePos - mNodeOffset) + delta;
        }
        if (!this->testFollowFlag(FOLLOW_MOTION_POS) &&
            anim->isClimbingOn()) {
            this->setFlag(CAM_CLIMB_STARTED, 1);
            setFollowFlag(FOLLOW_CLIMB_NOTED, 1);
            mClimbTimer = 15;
        } else if (!this->testFollowFlag(FOLLOW_CLIMBING_OFF) &&
                   anim->isClimbingOff()) {
            this->setFlag(CAM_PITCH_FADING, 1);
        }
        setFollowFlag(FOLLOW_MOTION_POS, 1);
        setFollowFlag(FOLLOW_CLIMBING_ON, anim->isClimbingOn());
        setFollowFlag(FOLLOW_CLIMBING_OFF, anim->isClimbingOff());
    } else {
        mNodePos = mtx != nullptr ? camGetMtxTrans(*mtx) : pos;
        mMotionPos = pos;
        if (this->testFollowFlag(FOLLOW_CLIMBING)) {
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
    cf::CActParamAnimGame* anim = static_cast<cf::CfObjectMove*>(mTargetObj)->getAnimTarget();
    if (anim != nullptr && testFollowFlag(FOLLOW_MOTION_POS)) {
        lookat = mMotionPos;
    }
    lookat += cfCamLookatOffset;
    int isRaised = 0;
    ml::CVec3 hitPos;
    ml::CVec3 hitNormal; // not used
    ml::CVec3 above(lookat);
    above.y += 0.3f;
    if (ScnColi_QuerySegment(mTargetObj->getPosVector(), &above, 0,
                      0x40000, 0) != 0) {
        ScnColi_CopyHitPos(&hitPos, 0);
        f32 surface = 0.52f + hitPos.y;
        if (lookat.y < surface) {
            lookat.y = surface;
            if (cf::CfGameManager::testDebugFlag(cf::CfGameManager::DEBUG_FLAG_CAMERA) != 0) {
                textDebugPrint(0x140, 0x70, "CROSS WATER");
            }
            setFollowFlag(FOLLOW_CROSSES_WATER, 1);
            isRaised = 1;
        }
    } else if (anim != nullptr) {
        if (anim->isInWater() || testFollowFlag(FOLLOW_NEAR_WATER)) {
            above = *mTargetObj->getPosVector();
            above.y += 6.0f;
            if (ScnColi_QuerySegment(mTargetObj->getPosVector(), &above,
                              0, 0x40000, 0) != 0) {
                ScnColi_CopyHitPos(&hitPos, 0);
                f32 surface = 0.52f + hitPos.y;
                if (lookat.y <= surface) {
                    lookat.y = surface;
                    if (cf::CfGameManager::testDebugFlag(cf::CfGameManager::DEBUG_FLAG_CAMERA) != 0) {
                        textDebugPrint(0x140, 0x70, "WATER AT");
                    }
                    isRaised = 1;
                }
            }
        }
    }
        setFollowFlag(FOLLOW_LOOKAT_RAISED, isRaised);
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
ml::CVec3 cf::CfCamFollow::getEyeBehindTarget(const ml::CVec3& lookat, int useDefaultPitch) {
    f32 yaw = mTargetObj != nullptr ? mTargetObj->getRotY() : 0.0f;
    f32 pitch;
    if (useDefaultPitch != 0) {
        pitch = ml::math::degToRad(cfCamDefaultPitch);
    } else {
        pitch = cfCamFollowAngles.x;
    }
    ml::CVec3 angles(pitch, yaw, 0.0f);
    return offsetFromDir(lookat, angles, cfCamDefaultDistance);
}
// Distance and angles of the follow camera, for the save.
void cf::CfCam::getFollowDistance(ml::CVec3* angles, f32* distance) {
    *distance = cfCamFollowDistance;
    *angles = cfCamFollowAngles;
}
// Sets the distance and the pitch of the follow camera.
void cf::CfCam::storeFollowDistance(const ml::CVec3* angles, f32 distance) {
    float pitch = angles->x;
    cfCamFollowDistanceMirror = distance;
    cfCamFollowDistance = distance;
    cfCamFollowAnglesMirror.x = pitch;
    cfCamFollowAngles.x = pitch;
}
void cf::CfCam::seedFollowDistance() {
    cfCamFollowDistanceMirror = cfCamDefaultDistance;
    cfCamFollowDistance = cfCamDefaultDistance;
    f32 pitch = ml::math::degToRad(cfCamDefaultPitch);
    cfCamFollowAnglesMirror.x = pitch;
    cfCamFollowAngles.x = pitch;
}
void cf::CfCam::syncFollowDistance() {
    cfCamFollowDistanceMirror = cfCamFollowDistance;
    cfCamFollowAnglesMirror.x = cfCamFollowAngles.x;
}
// Behind the target again, at the default pitch and distance (toDefault set) or at the last ones.
void cf::CfCamFollow::resetView(int toDefault) {
    mAimPitch = 0.0f;
    mAimYaw = 0.0f;
    mLiftOffset.setZero();
    mZoomWait = 15;
    mCollideTimer = 0.0f;
    mMoveTimer = 0.0f;
    mPitchReturnCount = 0;
    mPitchOffsetRate = 0.0f;
    mFollowRate = 0.4f;
    mCliffCount = 0;
    mNodeOffset.setZero();
    ml::CVec3 src = getFollowSrc();
    mNodePos = mMotionPos = mCamLookat = mBlendLookat = mLastAim = mLastSource = src;
    resetLookat(&mMotionPos);
    if (toDefault != 0) {
        mAngles.x = ml::math::degToRad(cfCamDefaultPitch);
    } else {
        mAngles.x = cfCamFollowAngles.x;
    }
    mSavedPitch = mAngles.x;
    ml::CVec3 pos = getEyeBehindTarget(mBlendLookat, toDefault);
    mCamPos = mSmoothEye = mEye = pos;
    mCamPos.y += mHeightOfs;
    f32 dist;
    if (toDefault != 0) {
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
    f32 tallPitch;
    f32 tallYaw;
    f32 battlePitch;
    f32 battleYaw;
    ml::CVec3 pos(*lookat);
    ml::CVec3 oldAim = mEye - pos;
    f32 endDistance = cfCamDefaultDistance;
    int keepEye = 0;
    ml::CVec3 newEye;
    if (useSaved != 0) {
        // Back to the pitch and the distance from before the target lock.
        endDistance = this->mSavedDistance;
        resetDistance = 1;
        ml::CVec3 savedAngles(mSavedPitch, mAngles.y, 0.0f);
        newEye = offsetFromDir(*lookat, savedAngles, endDistance);
        newEye.x = mEye.x;
        newEye.z = mEye.z;
    } else if (turnIn != 0 && behindTarget != 0) {
        // Behind the target, or so that the selected enemy is in view.
        newEye = getEyeBehindTarget(*lookat, 1);
        if (this->testFlag(CAM_TARGET_LOCK) != 0 && this->testFollowFlag(FOLLOW_LIFTED)) {
            this->getTallTargetAngles(lookat, &tallPitch, &tallYaw, 1, cfCamDefaultDistance);
            mAimPitch = tallPitch;
            mAimYaw = wrapAnglePi(tallYaw);
            ml::CVec3 tallAngles(tallPitch, tallYaw, 0.0f);
            newEye = offsetFromDir(*lookat, tallAngles, mDistance);
        } else if (this->testFlag(CAM_TARGET_LOCK) != 0) {
            this->getBattleAngles(lookat, &battlePitch, &battleYaw, 1, cfCamDefaultDistance);
            mAimPitch = battlePitch;
            mAimYaw = wrapAnglePi(battleYaw);
            ml::CVec3 battleAngles(battlePitch, battleYaw, 0.0f);
            newEye = offsetFromDir(*lookat, battleAngles, mDistance);
        }
    } else if (turnIn != 0) {
        newEye = getEyeBehindTarget(*lookat, 1);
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
    f32 degrees = ml::math::radToDeg(acosf((1.0f + dot) * 0.5f));
    if (degrees != degrees) {
        degrees = 0.0f; // NaN guard
    }
    f32 frames =
        cfCamTurnFramesMin + degrees * (cfCamTurnFramesMax - cfCamTurnFramesMin) / 90.0f;
    if (frames < 1.0f) {
        frames = cfCamTurnFramesMin / 2.0f;
    }
    if (keepEye) {
        frames = 4.0f;
    } else if (this->testFlag(CAM_TARGET_LOCK) != 0) {
        f32 range = 12.0f;
        frames = 4.0f + degrees * range / 90.0f;
        if (frames < 1.0f) {
            frames = 4.0f;
        }
    } else if (useSaved != 0) {
        f32 pitchDiff = mSavedPitch - mAngles.x;
        degrees = ml::math::abs(pitchDiff);
        f32 ratio = degrees / ml::math::degToRad(4.0f);
        frames = ratio < 4.0f ? 4.0f : (ratio > 20.0f ? 20.0f : ratio);
    }
    mProgressStep = 1.0f / frames;
    if (degrees <= ml::epsilon) {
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
        mEndDistance = endDistance;
        f32 distDiff = mDistance - endDistance;
        if (ml::math::abs(distDiff) > ml::epsilon) {
            this->setFlag(CAM_BLEND_DISTANCE, 1);
            mDistanceDiff = mDistance - endDistance;
        }
    }
    mProgress = 0.0f;
    mMoveTimer = 0.0f;
    this->setTurning();
}
// Start a transition from one eye and look-at pair to the follow camera.
void cf::CfCamFollow::startTransition(const ml::CVec3* eye, const ml::CVec3* lookat, f32 fov, int behindTarget,
                                      int blend, int blendFrames) {
    if (!this->isActiveSlot()) {
        return;
    }
    ml::CVec3 startDir = *eye - *lookat;
    cfCamFollowAngles.x = mAngles.x;
    ml::CVec3 source = getFollowSrc();
    ml::CVec3 endEye = behindTarget != 0 ? getEyeBehindTarget(source, 0) : buildOffset(source, mAngles, mEyeDistance);
    ml::CVec3 endDir = endEye - source;
    mStartLookat = *lookat;
    if (blend == 0) {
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
    mStartFov = fov;
    normalizeInPlace(&startDir);
    normalizeInPlace(&endDir);
    f32 dot = ml::CVec3::dot(startDir, endDir);
    f32 degrees = ml::math::radToDeg(acosf((1.0f + dot) * 0.5f));
    if (degrees != degrees) {
        degrees = 0.0f; // NaN guard
    }
    f32 frames =
        cfCamTurnFramesMin + degrees * (cfCamTurnFramesMax - cfCamTurnFramesMin) / 90.0f;
    if (frames < 1.0f) {
        frames = cfCamTurnFramesMin;
    }
    f32 duration = frames;
    if (blendFrames != 0) {
        duration = static_cast<f32>(blendFrames);
    }
    if (blend == 0) {
        duration = 1.0f;
    }
    mProgressStep = 1.0f / duration;
    if (blend == 0) {
        mProgressStep = 1.0f;
    } else if (degrees <= ml::epsilon) {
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
bool cf::CfCam::isPadFree() {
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
void cf::CfCamFollow::resetLookat(const ml::CVec3* src) {
    resetHistory(src);
    mBlendLookat = *src;
    mCamLookat = *src;
    mLastSource = *src;
}
// Take the camera options into the flags: reversed axes, no slope tracking, changed height or speeds.
void cf::CfCamFollow::readOptions() {
    const CGameOption* inst = CGameOption::getInstance();
    this->setFlag(CAM_INVERT_Y, inst->mCameraDirY != 0);
    this->setFlag(CAM_INVERT_X, inst->mCameraDirX != 0);
    this->setFlag(CAM_SLOPE_OFF, inst->mCameraSlope == 0);
    if (inst->mCameraSlope == 0) {
        mPitchOffset = 0.0f;
        mPitchOffsetRate = 0.0f;
    }
    if (cfCamIgnoreOptions == 0) {
        CfCam::loadTurnSpeeds();
        CfCam::loadZoomSpeed();
        if ((unsigned int)inst->mCameraHeight != (unsigned int)cfCamHeightType) {
            CfCam::reloadDefaults(inst->mCameraHeight, 1);
        }
    }
}
// Copy the movement state of the target (falling, climbing, swimming and so on) into the follow flags and keep
// the move timer.
void cf::CfCamFollow::updateFollowFlags(cf::CfObjectMove* object) {
    cf::CfObjectMove* obj = getMoveObject(object);
    int isJumping;
    int standsStill;
    cf::CfObjectActor* actor = getObjectActor(obj);
    if (actor != nullptr) {
        isJumping = actor->hasActorStatus(cf::ACTOR_STATE_JUMP);
    } else {
        isJumping = 0;
    }
    setFollowFlag(FOLLOW_JUMPING, isJumping);
    if (obj != nullptr && obj->getAnimTarget() != nullptr) {
        cf::CActParamAnimGame* anim = obj->getAnimTarget();
        if (anim->isOnJumpGimmick()) {
            if (!this->testFollowFlag(FOLLOW_JUMP_GIMMICK)) {
                mShakeDelay = 10.0f;
            }
        }
        this->testFollowFlag(FOLLOW_SUBMERGED);
        setFollowFlag(FOLLOW_ON_VOLUME, anim->isOnVolume());
        setFollowFlag(FOLLOW_JUMP_GIMMICK, anim->isOnJumpGimmick());
        setFollowFlag(FOLLOW_FALLING, anim->hasMoveFlag(CActParamAnimGame::MOVE_FALLING));
        setFollowFlag(FOLLOW_GROUNDED, anim->hasMoveFlag(CActParamAnimGame::MOVE_GROUNDED));
        setFollowFlag(FOLLOW_ON_GROUND, anim->isOnGround());
        setFollowFlag(FOLLOW_IN_WATER, anim->isInWater());
        setFollowFlag(FOLLOW_HIT_WALL, anim->hasHitWall());
        setFollowFlag(FOLLOW_INDOORS, anim->isIndoors());
        setFollowFlag(FOLLOW_ENTERED_WATER, anim->hasMoveFlag(CActParamAnimGame::MOVE_ENTERED_WATER));
        setFollowFlag(FOLLOW_SUBMERGED, anim->hasMoveFlag(CActParamAnimGame::MOVE_SUBMERGED));
        standsStill = mSourceMove.length() < 0.01f;
        setFollowFlag(FOLLOW_STANDS_STILL, standsStill);
        if (standsStill != 0) {
            mMoveTimer -= getPlayClockRate();
            if (mMoveTimer <= 0.0f) {
                mMoveTimer = 0.0f;
            }
        } else {
            mMoveTimer = 5.0f;
        }
        setFollowFlag(FOLLOW_MOVED_LATELY, mMoveTimer > 0.0f);
        int hasWater = 0;
        f32 waterY = anim->getWaterY();
        if (ml::math::abs(waterY) > ml::epsilon) {
            f32 depth = anim->getWaterDepth();
            if (ml::math::abs(depth) > ml::epsilon) {
                hasWater = 1;
            }
        }
        int nearSurface = 0;
        if (hasWater != 0) {
            f32 swimDepth = anim->getSwimDepth();
            if (anim->getWaterDepth() - swimDepth >= -0.6f) {
                nearSurface = 1;
            }
        }
        setFollowFlag(FOLLOW_NEAR_WATER, nearSurface);
        setFollowFlag(FOLLOW_PUSHED, anim->isPushedByObject());
    }
}
// name-guess. Whether the object fights: a battle is on, and the actor does not idle, jump, talk or cheer at its end.
bool camIsFighting(cf::CfObject* obj) {
    cf::CfObjectActor* actor = getObjectActor(obj);
    if (actor == nullptr) {
        return false;
    }
    if (!cf::CfGameManager::isInBattle()) {
        return false;
    }
    if (actor->hasActorStatus(cf::ACTOR_STATE_IDLE)) {
        return false;
    }
    if (actor->hasActorStatus(cf::ACTOR_STATE_JUMP)) {
        return false;
    }
    if (actor->hasActorStatus(cf::ACTOR_STATE_TALK)) {
        return false;
    }
    return !actor->hasActorStatus(cf::ACTOR_STATE_BATTLE_END);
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
    const CGameOption* option = CGameOption::getInstance();
    if (option->mCameraTarget != 0) {
        // Asked through the getter, unlike above.
        if (camIsFighting(getTarget()) &&
            target != nullptr &&
            !isPauseFlagSet(PAUSE_FLAG_BIT_19) &&
            this->testFlag(0x20000) == 0 &&
            CfObjectSelectorData::getInstance() != nullptr) {
            cf::CfObject* enemy = findObjectById(CfObjectSelectorData::getInstance()->getPrimaryResult());
            if (enemy != nullptr) {
                ml::CVec3 offset;
                offset.setZero();
                cf::CfObjectActor* actor = getObjectActor(enemy);
                if (actor != nullptr) {
                    // By the size of the enemy.
                    int isTall = 1;
                    int size = actor->CActorParam::getSize();
                    if (size == 3) {
                        offset.y = 0.25f;
                        isTall = 0;
                    } else if (size == 4) {
                        offset.y = 0.75f;
                    } else if (size == 5) {
                        offset.y = 0.75f;
                    } else if (size == 6) {
                        offset.y = 1.0f;
                    } else {
                        isTall = 0;
                    }
                    if (actor->isAirborne()) {
                        offset.y += 0.5f;
                    }
                    setFollowFlag(FOLLOW_LIFTED, isTall);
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
// name-guess. Angles for a fight with a tall enemy: a low fixed pitch, and a yaw that has the enemy (mLookatSrc)
// behind the followed object. Without isAbsolute the yaw is relative to the current one.
void cf::CfCamFollow::getTallTargetAngles(const ml::CVec3* lookat, float* outPitch, float* outYaw, int isAbsolute,
                                          float distance) {
    ml::CVec3 fromEye = *lookat - mEye;
    ml::CVec3 fromSource = *lookat - mLookatSrc;
    *outPitch = ml::math::atan2Rad(8.0f * ml::math::sin(cfCamTallPitch), distance);
    if (isAbsolute != 0) {
        *outYaw = ml::pi + fromSource.getYaw();
    } else {
        f32 yaw1 = fromEye.getYaw();
        *outYaw = ml::pi + (fromSource.getYaw() - yaw1);
    }
    *outYaw += cfCamTallYawOffset;
    *outYaw = wrapAnglePi(*outYaw);
}
// name-guess. The same for the other enemies, with the saved pitch. The distance is not used.
void cf::CfCamFollow::getBattleAngles(const ml::CVec3* lookat, float* outPitch, float* outYaw, int isAbsolute,
                                      float distance) {
    ml::CVec3 fromEye = *lookat - mEye;
    ml::CVec3 fromSource = *lookat - mLookatSrc;
    *outPitch = mSavedPitch;
    if (isAbsolute != 0) {
        *outYaw = ml::pi + fromSource.getYaw();
    } else {
        *outYaw = ml::pi + (fromSource.getYaw() -
                                   fromEye.getYaw());
    }
    *outYaw = wrapAnglePi(*outYaw);
}
// Start or keep the target lock when the camera option asks for it: save pitch and distance, note the pitch
// to return to. Returns whether the option is on.
int cf::CfCamFollow::updateTargetLock(float pitch) {
    const CGameOption* option = CGameOption::getInstance();
    if (option->mCameraTarget != 0) {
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
            if (this->testFollowFlag(FOLLOW_LIFTED)) {
                this->setFlag(CAM_TALL_TARGET, 1);
                mAimPitch = pitch;
                mPitchReturnCount = 8;
            }
        } else if (!this->testFollowFlag(FOLLOW_LIFTED)) {
            this->clearFlag(CAM_TALL_TARGET);
        }
    }
    return option->mCameraTarget != 0 ? 1 : 0;
}
// Copy the state of the active follow camera into `state`, or into the shared backup when it is null.
void cf::CfCamFollow::saveFollowState(CfCamSaveState* state) {
    CfCamSaveState* dst = state;
    if (state == nullptr) {
        dst = &cfCamSavedState;
    }
    CfCamEventManager* mgr = CfCamEventManager::getInstance();
    if (mgr == nullptr) {
        return;
    }
    cf::CfCamFollow* src = static_cast<cf::CfCamFollow*>(mgr->getFollowCam());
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
void cf::CfCamFollow::restoreFollowState(CfCamSaveState* state) {
    CfCamSaveState* src = state;
    if (state == nullptr) {
        src = &cfCamSavedState;
    }
    CfCamEventManager* mgr = CfCamEventManager::getInstance();
    if (mgr == nullptr) {
        return;
    }
    cf::CfCamFollow* dst = static_cast<cf::CfCamFollow*>(mgr->getFollowCam());
    if (dst == nullptr) {
        return;
    }
    if (!dst->testFollowFlag(cf::CfCamFollow::FOLLOW_STATE_SAVED)) {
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
void cf::CfCamFollow::update() {
    f32 yawInput;
    f32 pitchInput;
    f32 aimPitch;
    f32 aimYaw;
    f32 minPitch;
    f32 maxPitch;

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
    readOptions();
    updateMotionPos();
    if (mTargetObj != nullptr && !mTargetObj->isPcKind()) {
        mTargetObj->isEneKind();
    }

    ml::CVec3 lookat;
    ml::CVec3 source = getFollowSrc();
    // Both differences have the same operands.
    ml::CVec3 toSource = source - mLastSource;
    f32 normalY = mGroundNormalY;
    mSourceMove = source - mLastSource;
    if (mSourceMove.isErr()) {
        mSourceMove.setZero();
    }

    cf::CfObjectMove* object = getMoveObject(mTargetObj);
    updateFollowFlags(object);
    int falling = this->testFollowFlag(FOLLOW_JUMPING) ? toSource.y < -0.17f : 0;
    if (this->testFlag(CAM_TRANSITION) != 0) {
        runTransition();
        return;
    }
    if (object != nullptr && object->getAnimTarget() != nullptr) {
        cf::CActParamAnimGame* anim = object->getAnimTarget();
        normalY = anim->isOnGround() != 0 ? ml::math::abs(anim->getFloorNormal()->y) : mGroundNormalY;
    }

    blendLookat(normalY, &lookat, &source, this->testFollowFlag(FOLLOW_JUMPING));
    readPadInput(&lookat, &yawInput, &pitchInput);
    mEyeDistance = mDistance + mDistanceLag;
    mEye = buildOffset(lookat, mAngles, mEyeDistance);
    handleRequests(&lookat, &source);
    updateLiftOffset(&lookat);

    if (camIsFighting(getTarget()) || this->testFlag(CAM_AIM) != 0 ||
        this->testFlag(CAM_TALL_TARGET) != 0 || this->testFollowFlag(FOLLOW_LIFTED)) {
        // Heading driven by the target.
        if (!this->isTurning()) {
            if (this->testFollowFlag(FOLLOW_LIFTED)) {
                this->getTallTargetAngles(&lookat, &aimPitch, &aimYaw, 0, mDistance);
            } else {
                this->getBattleAngles(&lookat, &aimPitch, &aimYaw, 0, mDistance);
            }
            updateTargetLock(aimPitch);
            if (this->testFlag(CAM_AIM) != 0) {
                mAimYaw = aimYaw;
            }
        }
    } else {
        // Back to free control once the target no longer holds the camera.
        int release = 1;
        if (this->testFlag(CAM_TARGET_LOCK | CAM_TALL_TARGET) != 0 && camIsFighting(getTarget())) {
            release = 0;
        }
        if (release) {
            if (this->testFlag(CAM_TARGET_LOCK | CAM_TALL_TARGET) != 0) {
                if (this->testFlag(CAM_PITCH_RETURNING) == 0 && this->testFollowFlag(FOLLOW_STATE_SAVED)) {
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
    runTurn(&lookat);
    trackSlope(&lookat);
    cf::CfGameManager::testGameFlags(GAME_FLAG_GAME_OVER);
    if (this->testFlag(CAM_PAD_FREE) != 0) {
        this->isClassicPad();
        if (camPadIsLookHeld(this) != 0 && !this->testFollowFlag(FOLLOW_STATE_SAVED)) {
            // Fold the pending offset into the pitch and keep it in range.
            mAngles.x += ml::math::degToRad(mPitchOffset);
            mPitchOffset = 0.0f;
            getPitchRange(&minPitch, &maxPitch);
            mAngles.x = mAngles.x < minPitch ? minPitch
                                                   : (mAngles.x > maxPitch ? maxPitch : mAngles.x);
        }
    }
    updateCamYaw(&lookat, yawInput);
    updateCamPitch(&lookat, pitchInput);
    updateHeightOfs(falling);

    ml::CVec3 eye(mEye);
    smoothEye(&eye, source + mLiftOffset);
    applyToCamera(mSmoothEye, lookat + mLiftOffset, 1,
                  cfCamFov, 0.0f);
    mFov = cfCamFov;
    mCameraMtx = mScnCamera->getLocalMtx();
    mCamLookat = lookat;
    mLastSource = source;

    if (this->testFlag(CAM_TARGET_LOCK | CAM_TALL_TARGET) == 0) {
        // Mirror state into the shared globals for other cameras.
        cfCamFollowAngles.x = mPitchReturnCount != 0 ? mSavedPitch : mAngles.x;
        cfCamFollowDistance = mDistance;
        cfCamFollowAngles.y = mAngles.y;
    }

    // Next entry of the history.
    mHistoryIndex++;
    mHistoryIndex = mHistoryIndex < 0 ? 15 : (mHistoryIndex > 15 ? 0 : mHistoryIndex);
    mHistory[mHistoryIndex] = source;
    mGroundNormalY = normalY;
}

// Smoothed look-at position: mean of the newest history samples, blended per axis by the speed of the source and
// the slope of the ground.
void cf::CfCamFollow::blendLookat(float normalY, ml::CVec3* outLookat, ml::CVec3* target, int isJumping) {
    // Movement of the target since the last frame.
    f32 d;

    mSourceMove = *target - mLastSource;
    if (mSourceMove.isErr()) {
        mSourceMove.setZero();
    }

    u32 type = mType;
    if (type == TYPE_FOLLOW || (type == TYPE_FOLLOW_SMOOTH && cfCamHistoryCount == 0)) {
        // Snap: copy the target out and straight into the camera position.
        mBlendLookat = *outLookat = *target;
        resetHistory(target);
        return;
    }
    if (type != TYPE_FOLLOW_SMOOTH) {
        return;
    }

    ml::CVec3 diff = *target - mBlendLookat;
    bool warped = diff.lenSq() > cfCamWarpDistance * cfCamWarpDistance;
    if (warped && isJumping == 0) {
        // The target jumped: snap to it and reset the history ring.
        mBlendLookat = *target;
        resetHistory(target);
    } else {
        // Count the frames in which the camera is turned by hand or the target is pushed.
        if (this->isPadFree() || this->keepsDirection() ||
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

        f32 rate = 1.0f;
        if (cfCamFlattenHistory != 0 && this->testFollowFlag(FOLLOW_ON_GROUND)) {
            // When the direction to the target differs too much from the camera's and from the last sample, the
            // whole history moves to the target's x and z.
            ml::CVec3 toLookat = mBlendLookat - mSmoothEye;
            ml::CVec3 toTarget = *target - mSmoothEye;
            toLookat.y = 0.0f;
            toTarget.y = 0.0f;
            normalizeInPlace(&toLookat);
            normalizeInPlace(&toTarget);
            ml::CVec3* slot = &mHistory[mHistoryIndex];
            ml::CVec3 newest(*slot);
            ml::CVec3 toNewest = newest - mSmoothEye;
            toNewest.y = 0.0f;
            normalizeInPlace(&toNewest);
            f32 dotTarget = ml::CVec3::dot(toLookat, toTarget);
            f32 dotNewest = ml::CVec3::dot(toLookat, toNewest);
            f32 delta = dotTarget - dotNewest;
            f32 turn = ml::math::abs(delta);
            if (dotTarget > dotNewest && turn >= 0.0001f) {
                for (unsigned int i = 0; i < 16; i++) {
                    mHistory[i].x = target->x;
                    mHistory[i].z = target->z;
                }
            }
        }

        // Mean of the target and the newest `count` samples, relative to the last look-at position.
        bool isInWater = this->testFollowFlag(FOLLOW_IN_WATER);
        int count = 2;
        if (isInWater == 0) {
            count = cfCamHistoryCount;
        }
        f32 moveSq = mSourceMove.lenSq();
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
        float share = 1.0f / (count + 1);
        // The averages replace x and z; y stays.
        diff.x = sum.x * share;
        diff.z = sum.z * share;

        if (mTargetObj != nullptr && moveSq < 0.001f && isJumping == 0) {
            rate = rate * cfCamBlendGainIdle;
        } else {
            // Approach the requested normal.
            d = normalY - mSmoothNormalY;
            if (ml::math::abs(d) < 0.95f) {
                mSmoothNormalY += 0.1f * (normalY - mSmoothNormalY);
            } else {
                mSmoothNormalY += 0.2f * (normalY - mSmoothNormalY);
            }
            f32 gain = cfCamBlendGain;
            if (moveSq > 0.5f) {
                gain = 0.6f * (moveSq - 0.5f) + gain;
                if (gain > 1.0f) {
                    gain = 1.0f;
                }
            }
            rate *= gain;
        }

        // The height follows faster.
        f32 rateY = rate < 0.7f ? 0.7f : rate;
        if (this->testFollowFlag(FOLLOW_CROSSES_WATER)) {
            rateY = 0.7f;
        }
        if (this->testFollowFlag(FOLLOW_ON_VOLUME)) {
            rateY = 1.0f;
        }

        if (mTrackCount > 0 && mTrackCount < (int)cfCamTrackFrames) {
            // Between the two ways of following.
            float t = (float)((int)cfCamTrackFrames - mTrackCount) / cfCamTrackFrames;
            ml::CVec3 blended;
            blended.x = diff.x * rate + mBlendLookat.x;
            blended.z = diff.z * rate + mBlendLookat.z;
            blended.y = diff.y * rateY + mBlendLookat.y;
            mBlendLookat.x = target->x * (1.0f - t) + blended.x * t;
            mBlendLookat.z = target->z * (1.0f - t) + blended.z * t;
            mBlendLookat.y = diff.y * rateY + mBlendLookat.y;
        } else if (this->isPadFree() || this->keepsDirection() ||
                   this->testFollowFlag(FOLLOW_PUSHED)) {
            // Turned by hand: directly above the target.
            mBlendLookat.x = target->x;
            mBlendLookat.z = target->z;
            mBlendLookat.y = diff.y * rateY + mBlendLookat.y;
        } else {
            mBlendLookat.x = diff.x * rate + mBlendLookat.x;
            mBlendLookat.z = diff.z * rate + mBlendLookat.z;
            mBlendLookat.y = diff.y * rateY + mBlendLookat.y;
        }
    }

    *outLookat = mBlendLookat;
}
// Read turn and tilt from the pad, with the reversed axes of the options. Also handles the reset button and
// zooming. Returns whether the camera buttons are free; both outputs are 0 while a menu or an event has
// the pad.
int cf::CfCamFollow::readPadInput(ml::CVec3* lookat, float* outYaw, float* outPitch) {
    *outYaw = 0.0f;
    *outPitch = 0.0f;
    bool isBusy;
    int hasBattleMenu;
    int isFree = 0;
    if (this->testFlag(0x20000) == 0 &&
        !CfCamEventManager::isFollowType()) {
        return 0;
    }
    CPad* pad = getActivePad();
    this->clearFlag(CAM_PAD_FREE);
    if (pad->mConnected != 0) {
        isFree = this->isPadFree();
        if (isFree != 0) {
            this->setFlag(CAM_PAD_FREE, 1);
        } else {
            this->clearFlag(CAM_PAD_FREE);
        }
        if (this->keepsDirection() == 0) {
            if (this->testFlag(CAM_NO_PAD_X) == 0) {
                if (camPadIsRightHeld(this) != 0) {
                    *outYaw = this->testFlag(CAM_INVERT_X) != 0
                                ? -1.0f
                                : 1.0f;
                } else if (camPadIsLeftHeld(this) != 0) {
                    *outYaw = this->testFlag(CAM_INVERT_X) != 0
                                ? 1.0f
                                : -1.0f;
                }
                if (this->isClassicPad()) {
                    *outYaw *= ml::math::abs(pad->mRStickXRaw);
                }
            }
            if (this->testFlag(CAM_NO_PAD_Y) == 0) {
                if (camPadIsUpHeld(this) != 0) {
                    *outPitch = this->testFlag(CAM_INVERT_Y) != 0
                                ? 1.0f
                                : -1.0f;
                } else if (camPadIsDownHeld(this) != 0) {
                    *outPitch = this->testFlag(CAM_INVERT_Y) != 0
                                ? -1.0f
                                : 1.0f;
                }
                if (this->isClassicPad()) {
                    *outPitch *= ml::math::abs(pad->mRStickYRaw);
                }
            }
        }
        isBusy = ((int)cf::CfGameManager::isInPresentation() | cf::CfGameManager::isEventRunning() |
                     cf::CfGameManager::isPaused()) != 0;
        hasBattleMenu = 1;
        if (!CMenuBattleCommu::isActive() && CMenuZeal::getInstance() == nullptr) {
            hasBattleMenu = 0;
        }
        if (this->testFlag(CAM_BLEND_DISTANCE) == 0 && !isBusy &&
            hasBattleMenu == 0) {
            if (camPadIsTurnPressed(this) != 0 && !this->isTurning() &&
                this->testFlag(CAM_TRANSITION) == 0) {
                mZoomWait = 15;
                mCollideTimer = 0.0f;
                this->setFlag(CAM_TURN_BY_BUTTON, 1);
                bool isFighting = camIsFighting(getTarget());
                if (isFighting) {
                    if (this->testFlag(CAM_AIM) == 0) {
                        this->setFlag(CAM_AIM, 1);
                    }
                }
                startTurn(lookat, 1, 1, 1, 1, 0);
                if (isFighting &&
                    this->testFlag(CAM_AIM) != 0) {
                    this->clearFlag(CAM_AIM);
                }
            }
        }
        isBusy = ((int)cf::CfGameManager::testGameFlags(GAME_MASK_BUSY & ~GAME_FLAG_VISION_EVENT) |
                cf::CfGameManager::isEventRunning() |
                cf::CfGameManager::isPaused()) != 0;
        if (this->testFlag(CAM_AIM | CAM_BLEND_DISTANCE | CAM_TRANSITION) == 0 && hasBattleMenu == 0) {
            if (mZoomWait != 0) {
                mZoomWait -= 1;
            } else if (!isBusy) {
                if (!cf::CfGameManager::isFadeOutDone()) {
                    updateZoom();
                }
            }
        }
        if (isBusy) {
            *outPitch = 0.0f;
            *outYaw = 0.0f;
        }
    }
    return isFree;
}
// Act on the requests other code left in the flags: CAM_JUMP_TO_TARGET, CAM_TURN_BEHIND, CAM_RESET_VIEW and
// CAM_RESET_PITCH start a turn.
void cf::CfCamFollow::handleRequests(ml::CVec3* lookat, const ml::CVec3* source) {
    if (this->testFlag(CAM_JUMP_TO_TARGET) != 0 &&
        mTargetObj != nullptr) {
        this->setFlag(CAM_TURN_BEHIND, 1);
        this->clearFlag(CAM_JUMP_TO_TARGET);
        *lookat = mCamLookat = mBlendLookat = mLastAim = mLastSource = *source;
        f32 yaw = mTargetObj->getRotY();
        ml::CVec3 angles(cfCamFollowAngles.x, yaw, 0.0f);
        updateFollowPos(&angles, cfCamDefaultDistance);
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
int cf::CfCamFollow::clampHeading(float* yaw) {
    int isChanged = 0;
    if (this->testFollowFlag(FOLLOW_CLIMBING) && mTargetObj != nullptr) {
        f32 back = wrapAnglePi(ml::pi +
                              mTargetObj->getRotY());
        f32 minYaw = back - 65.0f * ml::halfpi / 90.0f;
        f32 maxYaw = back + 65.0f * ml::halfpi / 90.0f;
        if (*yaw < minYaw - ml::halfpi) {
            *yaw += ml::tau;
        } else if (*yaw > maxYaw + ml::halfpi) {
            *yaw -= ml::tau;
        }
        if (*yaw > maxYaw) {
            *yaw = maxYaw;
            isChanged = 1;
        } else if (*yaw < minYaw) {
            *yaw = minYaw;
            isChanged = 1;
        }
    }
    return isChanged;
}
// Turn around the target by pad input or toward mAimYaw. Without input the speed decays.
void cf::CfCamFollow::updateCamYaw(const ml::CVec3* lookat, float input) {
    if (input) {
        f32 accel;
        if (this->testFollowFlag(FOLLOW_STANDS_STILL)) {
            accel = 1.3f * cfCamYawAccel;
        } else {
            accel = cfCamYawAccel;
        }
        // Set here: a value at its declaration changes the code.
        f32 limit = 1.0f;
        this->mYawInput = input * accel + this->mYawInput;
        if (this->isClassicPad()) {
            limit = ml::math::abs(input);
        }
        mYawInput = mYawInput < -limit ? -limit : (mYawInput > limit ? limit : mYawInput);
    } else {
        this->mYawInput *= cfCamInputDecay;
        f32 size = ml::math::abs(this->mYawInput);
        if (size <= ml::epsilon) {
            this->mYawInput = 0.0f;
        }
    }
    if (ml::math::abs(mAimYaw) > ml::epsilon ||
        ml::math::abs(this->mYawInput) > ml::epsilon) {
        ml::CVec3 toEye = mEye - *lookat;
        f32 pitch;
        f32 distance = mEyeDistance;
        f32 camPitch = mAngles.x;
        f32 yaw = toEye.getYaw();
        f32 angle = yaw;
        if (ml::math::abs(mAimYaw) > ml::epsilon) {
            f32 step = 0.2f * mAimYaw;
            f32 maxStep = ml::math::degToRad(cfCamYawStepMax);
            if (mAimYaw >= 0.0f) {
                if (step > maxStep) {
                    step = maxStep;
                }
            } else {
                if (step < -maxStep) {
                    step = -maxStep;
                }
            }
            angle = yaw + step;
            mAimYaw -= step;
        } else {
            angle = this->mYawInput * cfCamYawSpeed + yaw;
            clampHeading(&angle);
        }
        pitch = wrapAnglePi(camPitch);
        angle = wrapAnglePi(angle);
        f32 radius = distance * ml::math::cos(pitch);
        f32 sinYaw = ml::math::sin(angle);
        mEye.x = radius * sinYaw + lookat->x;
        mEye.z = radius * ml::math::cos(angle) + lookat->z;
        mAngles.y = angle;
    }
}
// Range of the pitch. Some movement states of the target have a smaller one.
void cf::CfCamFollow::getPitchRange(float* outMin, float* outMax) {
    *outMax = cfCamMaxPitch;
    *outMin = cfCamMinPitch;
    f32 low = 10.0f;
    if (this->testFollowFlag(FOLLOW_IN_WATER)) {
        *outMin = ml::math::degToRad(-low);
    } else if (this->testFollowFlag(FOLLOW_LOOKAT_RAISED)) {
        *outMin = ml::math::degToRad(-low);
    } else if (this->testFollowFlag(FOLLOW_NEAR_WATER)) {
        *outMin = ml::math::degToRad(-low);
    } else if (this->testFollowFlag(FOLLOW_CLIMBING)) {
        *outMin = ml::math::degToRad(-40.0f);
    }
}
// Tilt by pad input, toward mAimPitch for a tall enemy, or back to mSavedPitch after the target lock. Input takes the
// pitch of the slope away.
void cf::CfCamFollow::updateCamPitch(const ml::CVec3* lookat, float input) {
    if (this->testFlag(CAM_PITCH_RETURNING) != 0) {
        input = 0.0f;
    }
    if (input) {
        f32 accel;
        if (this->testFollowFlag(FOLLOW_STANDS_STILL)) {
            accel = 1.3f * cfCamPitchAccel;
        } else {
            accel = cfCamPitchAccel;
        }
        mPitchInput -= input * accel;
        f32 limit = 1.0f;
        if (this->isClassicPad()) {
            limit = ml::math::abs(input);
        }
        mPitchInput = mPitchInput < -limit ? -limit : (mPitchInput > limit ? limit : mPitchInput);

        if (ml::math::abs(mPitchInput) > ml::epsilon) {
            f32 step = 1.0f;
            if (this->testFlag(CAM_SLOPE_PITCH) != 0 || this->mPitchOffset >= 20.0f) {
                step *= 2.0f;
            }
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

    f32 minPitch;
    f32 maxPitch;
    getPitchRange(&minPitch, &maxPitch);
    if (mAngles.x > maxPitch) {
        mAngles.x = maxPitch;
    }
    if (mAngles.x < minPitch) {
        mAngles.x += 0.01f;
        if (mAngles.x > minPitch) {
            mAngles.x = minPitch;
        }
        minPitch = mAngles.x;
    }

    f32 pitch = mAngles.x;
    int isTall = 0;
    if (this->testFlag(CAM_TALL_TARGET) != 0 && !this->testFollowFlag(FOLLOW_STATE_SAVED)) {
        isTall = 1;
    }

    if (ml::math::abs(mPitchInput) > ml::epsilon) {
        pitch = wrapAnglePi(pitch);
        f32 delta = mPitchInput * cfCamPitchSpeed;
        if (this->testFollowFlag(FOLLOW_WATER_AT_EYE) && this->testFollowFlag(FOLLOW_IN_WATER)) {
            delta *= 0.2f;
        }
        f32 turned = mAngles.x + delta;
        turned = wrapAnglePi(turned < minPitch ? minPitch : (turned > maxPitch ? maxPitch : turned));
        mAngles.x = turned;
        if (isTall) {
            mAimPitch += turned - pitch;
        }
    } else {
        mPitchInput = 0.0f;
    }

    if (!this->testFollowFlag(FOLLOW_STATE_SAVED)) {
        if (isTall) {
            mPitchReturnCount = 8;
            mAngles.x += 0.3f * (mAimPitch - mAngles.x);
        } else if (this->testFlag(CAM_TARGET_LOCK) != 0) {
            mPitchReturnCount = 8;
        } else if (mPitchReturnCount > 0) {
            mPitchReturnCount--;
            mAngles.x += 0.15f * (mSavedPitch - mAngles.x);
            if (mPitchReturnCount <= 0) {
                // Done when the pitch is there, otherwise one more step. The distance is compared with itself.
                f32 distanceDiff = mDistance - mDistance;
                int isDone = 1;
                if (ml::math::abs(distanceDiff) > 0.1f) {
                    isDone = 0;
                }
                f32 pitchDiff = this->mSavedPitch - mAngles.x;
                if (ml::math::abs(pitchDiff) > 0.1f) {
                    isDone = 0;
                }
                if (isDone) {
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
    } else if (ang < minPitch) {
        ang = minPitch;
    }
    f32 wrapped = wrapAnglePi(ang);

    ml::CVec3 angles(mAngles);
    ang = wrapped + ml::math::degToRad(this->mPitchOffset);
    if (ang > cfCamMaxPitch) {
        ang = cfCamMaxPitch;
    } else if (ang < minPitch) {
        ang = minPitch;
    }
    angles.x = wrapAnglePi(ang);

    ml::CVec3 eye = buildOffset(*lookat, angles, mEyeDistance);
    mEye = eye;
}
// Raise the camera while the target falls, lower it again afterwards.
void cf::CfCamFollow::updateHeightOfs(int isFalling) {
    if (isFalling != 0) {
        f32 max;
        f32 step;
        f32 height = mHeightOfs;
        step = 0.007f;
        max = 0.3f;
        f32 sum = height + step;
        mHeightOfs = sum;
        if (sum > max) {
            mHeightOfs = max;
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
// name-guess. Moves `pos` the share `rate` of the way to `goal`, with takeHeight at the height of the goal.
void camMoveToward(ml::CVec3* pos, const ml::CVec3* goal, int takeHeight, f32 rate) {
    ml::CVec3 step = (*goal - *pos) * rate;
    *pos = step + *pos;
    if (takeHeight != 0) {
        pos->y = goal->y;
    }
}
// When the line from the eye to the aim hits something, stop the aim just before it. Returns whether it hit.
int cf::CfCamFollow::stopAimAtWall(ml::CVec3* lastAim, ml::CVec3* aim) {
    ml::CVec3 move = *aim - *lastAim;
    f32 lenSq = move.lenSq();
    if (lenSq > 9.0f || lenSq < 1e-5f) {
        return 0;
    }
    int hit = ScnColi_QuerySegment(aim, lastAim, SCN_COLI_SKIP_CAMERA, 0, 0) != 0;
    if (hit != 0) {
        ml::CVec3 hitPos;
        ml::CVec3 hitNormal;
        camGetHit(&hitPos, &hitNormal);
        move.normalizeSub();
        ml::CVec3 margin = hitNormal * 0.1f;
        hitPos += margin;
        *aim = hitPos;
    }
    return hit;
}
// Position and normal of the last hit on the map.
void camGetHit(ml::CVec3* outPos, ml::CVec3* outNormal) {
    ScnColi_CopyHitPos(outPos, 0);
    ScnColi_CopyHitNormal(outNormal, 0);
}
// Move the smoothed eye toward the eye, faster or slower depending on the state, after ground and collision
// correction.
void cf::CfCamFollow::smoothEye(ml::CVec3* newEye, const ml::CVec3& lookat) {
    ml::CVec3 aim(lookat);
    clearFollowFlag(0x2000000);
    if (!this->testFollowFlag(FOLLOW_JUMP_GIMMICK) && mShakeId != 0 &&
        !this->testFollowFlag(FOLLOW_FALLING)) {
        CfCamEventManager::endShake(mShakeId);
        mShakeId = 0;
    }
    int isFollowCam = 0;
    if (this->getType() >= TYPE_FOLLOW && this->getType() <= TYPE_FOLLOW_SMOOTH) {
        isFollowCam = 1;
    }
    int isBattleCam = 0;
    if (this->getType() >= TYPE_BATTLE_FIRST && this->getType() <= TYPE_BATTLE_LAST) {
        isBattleCam = 1;
    }
    if (isFollowCam != 0 || isBattleCam != 0) {
        stopAimAtWall(&mLastAim, &aim);
    }
    ml::CVec3 eye(mEye);
    int moved = 0;
    int inWater = liftOverWater(&mEye, &mSmoothEye, &eye);
    if (inWater != 0) {
        cfCamWaterBlend = 0.5f;
        eye = mSmoothEye + (eye - mSmoothEye) * cfCamWaterBlend;
        moved = 1;
    }
    if (avoidWalls(&aim, newEye, &mSmoothEye, inWater) != 0) {
        mCollideTimer = 30.0f;
        f32 rate = 0.4f;
        if (inWater != 0) {
            f32 aimLenSq = (*newEye - aim).lenSq();
            
            f32 eyeLenSq = (eye - aim).lenSq();
            if ((this->testFollowFlag(FOLLOW_IN_WATER) ||
                 this->testFollowFlag(FOLLOW_WATER_AT_EYE)) &&
                newEye->y < eye.y) {
                if (cf::CfGameManager::testDebugFlag(cf::CfGameManager::DEBUG_FLAG_CAMERA) != 0) {
                    textDebugPrint(0x80, 0x104, "water high wa:%.3f map:%.3f %.2f %.2f\n", eyeLenSq, aimLenSq,
                                        newEye->y, eye.y);
                }
                newEye->y = eye.y;
            }
        }
        ml::CVec3 diff = *newEye - mSmoothEye;
        if (!diff.isZero()) {
            f32 len = diff.length();
            f32 excess = len - 16.0f;
            f32 target;
            if (excess > 0.0 && !this->testFollowFlag(0x2000000)) {
                target = excess / 16.0f + rate;
                if (target >= 0.9f) {
                    target = 0.9f;
                }
                mCollideTimer = 0.0f;
            } else if (this->testFollowFlag(FOLLOW_STANDS_STILL)) {
                if (len >= 5.0f) {
                    target = 0.4f;
                } else {
                    if ((this->testFollowFlag(FOLLOW_IN_WATER) &&
                         this->testFollowFlag(FOLLOW_CROSSES_WATER)) ||
                        this->testFollowFlag(FOLLOW_WATER_AT_EYE)) {
                        target = 0.1f;
                    } else if (TYPE_BATTLE_FIRST <= mType && mType <= TYPE_BATTLE_LAST) {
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
            if (cf::CfGameManager::testDebugFlag(cf::CfGameManager::DEBUG_FLAG_CAMERA) != 0) {
                textDebugPrint(0x10, 0x198, "blend:%.2f l:%.2f", mFollowRate, len);
            }
            rate = mFollowRate;
        }
        if (this->testFollowFlag(FOLLOW_ON_VOLUME)) {
            mSmoothEye.x += diff.x * rate;
            mSmoothEye.z += diff.z * rate;
            mSmoothEye.y = newEye->y;
        } else {
            mSmoothEye = mSmoothEye + diff * rate;
        }
        cfCamWaterBlend = 0.4f;
        *newEye = mSmoothEye;
        moved = 1;
    } else if (inWater != 0) {
        if (cf::CfGameManager::testDebugFlag(cf::CfGameManager::DEBUG_FLAG_CAMERA) != 0) {
            textDebugPrint(0x10, 0x198, "water:%.2f y:%.3f", cfCamWaterBlend,
                                eye.y - mSmoothEye.y);
        }
        mSmoothEye = mSmoothEye + ((eye - mSmoothEye) * cfCamWaterBlend);
        *newEye = mSmoothEye;
    }
    mLastAim = aim;
    if (moved == 0) {
        f32 target = 0.4f;
        f32 step = 0.05f;
        if (!this->testFollowFlag(FOLLOW_STANDS_STILL)) {
            mCollideTimer = 0.0f;
            step = 0.1f;
        }
        if (mCollideTimer >= 30.0f) {
            mFollowRate = 0.1f;
        }
        if (this->testFollowFlag(FOLLOW_JUMP_GIMMICK)) {
            getPlayClockRate();
            if (mShakeDelay > 0.0f) {
                mShakeDelay -= getPlayClockRate();
                mFollowRate = 0.0f;
                if (mShakeDelay <= 0.0f) {
                    mShakeId = CfCamEventManager::startShake(&sCamShakeParamsA, 1);
                }
                return;
            }
            mShakeDelay = 0.0f;
            target = 0.4f;
        } else if (mShakeId != 0 && this->testFollowFlag(FOLLOW_FALLING)) {
            target = 0.4f;
        } else if (this->testFollowFlag(FOLLOW_JUMPING)) {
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
        camMoveToward(&mSmoothEye, &mEye, this->testFollowFlag(FOLLOW_ON_VOLUME),
                          mFollowRate);
        if (cf::CfGameManager::testDebugFlag(cf::CfGameManager::DEBUG_FLAG_CAMERA) != 0) {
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
        f32 distance = mDistance - cfCamZoomSpeed;
        mDistance = distance;
        if (distance < 2.0f) {
            mDistance = 2.0f;
        }
    }
    if (camPadIsZoomOutHeld(this) != 0) {
        ml::CVec3 toEye = mSmoothEye - mBlendLookat;
        normalizeInPlace(&toEye);
        ml::CVec3 start = mSmoothEye + toEye * 1.0f;
        int hit = ScnColi_QuerySegment(&start, &mSmoothEye, SCN_COLI_SKIP_CAMERA | SCN_COLI_WATER, 0, 0) != 0;
        if (hit != 0) {
            return;
        }
        f32 distance = mDistance + cfCamZoomSpeed;
        mDistance = distance;
        if (distance > 15.0f) {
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

    f32 minPitch;
    f32 maxPitch;

    f32 distance = mProgress * (mEndDistance - mStartDistance) + mStartDistance;
    ml::CVec3 source = getFollowSrc();
    ml::CVec3 lookat = (source - mStartLookat) * mProgress + mStartLookat;
    setFov(
        mProgress * (40.0f - mStartFov) + mStartFov);

    ml::CVec3 offset;
    offset = rot * ml::CVec3(0.0f, 0.0f, -distance);

    mEye.x = lookat.x - offset.x;
    mEye.z = lookat.z - offset.z;
    mEye.y = lookat.y + offset.y;
    mAimYaw = 0.0f;
    mHeightOfs = 0.0f;
    this->testFlag(CAM_TRANSITION);

    mEyeDistance = mDistance + mDistanceLag;
    f32 pitchDiff = mStartRot.x - mEndRot.x;
    int setPitch = ml::math::abs(pitchDiff) > 0.01f;
    camDirToAngles(&lookat, &mEye,
                  &mAngles, setPitch, 0, mEyeDistance);

    ml::CVec3 angles(mAngles);
    getPitchRange(&minPitch, &maxPitch);
    f32 pitch = angles.x + ml::math::degToRad(mPitchOffset);
    angles.x = pitch;
    if (pitch > cfCamMaxPitch) {
        angles.x = cfCamMaxPitch;
    } else if (pitch < minPitch) {
        angles.x = minPitch;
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
    cfCamFollowAngles.x = mAngles.x;
    cfCamFollowAngles.y = mAngles.y;
}
// One step of a turn: blends rotation and distance from start to end and lets the pitch offset fade.
void cf::CfCamFollow::runTurn(ml::CVec3* lookat) {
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
        if (this->testFollowFlag(FOLLOW_CLIMBING_OFF)) {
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
        f32 distance = mDistance + mDistanceLag;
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
        offset = rot * ml::CVec3(0.0f, 0.0f, -distance);
        mEye.x = lookat->x - offset.x;
        mEye.z = lookat->z - offset.z;
        mEye.y = lookat->y + offset.y;
        mAimYaw = 0.0f;
        mEyeDistance = distance;
        f32 pitchDiff = mStartRot.x - mEndRot.x;
        int setPitch = ml::math::abs(pitchDiff) > 0.01f;
        // The last argument is not used.
        camDirToAngles(lookat, &mEye,
                      &mAngles, setPitch, 0,
                      mEyeDistance);
        mEye = buildOffset(*lookat, mAngles, mEyeDistance);
        f32 fov = mProgress * (40.0f - mStartFov) + mStartFov;
        setFov(fov);
    }
}
// Write position, look-at position and field of view into the scene camera.
void cf::CfCamFollow::applyToCamera(const ml::CVec3& pos, const ml::CVec3& lookat, int unused, float fov, float roll) {
    mCamPos = pos;
    mCamPos.y += mHeightOfs;
    cfCamFollowAngles.x = mAngles.x;
    cfCamFollowAngles.y = mAngles.y;
    if (this->isActiveSlot()) {
        mScnCamera->pointAt(mCamPos, lookat, roll);
        mScnCamera->setFovY(fov);
    }
}
void cf::CfCamFollow::postUpdate() {}
void cf::CfCam::nopVirtFloat(float f) { (void)f; }
// Test the segment against the map and against the collision objects. The nearer hit goes into cfCamHitPos
// and cfCamHitNormal. Returns whether anything was hit.
int camQuerySegment(const ml::CVec3& from, const ml::CVec3& to, int exclude) {
    int count = ScnColi_QuerySegment(&from, &to, exclude, 0, 0);
    int hitsMap = count != 0;
    if (hitsMap != 0) {
        camGetHit(&cfCamHitPos,
                      &cfCamHitNormal);
    }
    CTaskColiManager* coli = CTaskColiManager::getInstance();
    bool hitsObject = coli->querySegment(&from, &to, 5, nullptr);
    if (hitsObject) {
        ml::CVec3 hitPos;
        ml::CVec3 hitNormal;
        hitPos = CTaskColiManager::getInstance()->getHitPos();
        hitNormal = CTaskColiManager::getInstance()->getHitNormal();
        if (hitsMap != 0) {
            f32 mapDist = ml::CVec3::distSq(from, cfCamHitPos);
            if (ml::CVec3::distSq(from, hitPos) < mapDist) {
                cfCamHitPos = hitPos;
                cfCamHitNormal = hitNormal;
            }
        } else {
            cfCamHitPos = hitPos;
            cfCamHitNormal = hitNormal;
        }
    }
    int result = 0;
    if (hitsMap != 0 || hitsObject) {
        result = 1;
    }
    return result;
}
// The same straight up or down from a point.
int camQueryVertical(ml::CVec3* pos, u32 exclude, f32 height, f32 minNormalY) {
    bool hitsMap = ScnColi_QueryVertical(pos, height, minNormalY, exclude, 0, 0) != 0;
    if (hitsMap != 0) {
        camGetHit(&cfCamHitPos,
                      &cfCamHitNormal);
    }
    ml::CVec3 end(*pos);
    end.y += height;
    CTaskColiManager* coli = CTaskColiManager::getInstance();
    bool hitsObject = coli->querySegment(pos, &end, 5, nullptr);
    if (hitsObject) {
        ml::CVec3 hitPos;
        ml::CVec3 hitNormal;
        hitPos = CTaskColiManager::getInstance()->getHitPos();
        hitNormal = CTaskColiManager::getInstance()->getHitNormal();
        if (hitsMap != 0) {
            f32 mapDist = ml::CVec3::distSq(*pos, cfCamHitPos);
            if (ml::CVec3::distSq(*pos, hitPos) < mapDist) {
                cfCamHitPos = hitPos;
                cfCamHitNormal = hitNormal;
            }
        } else {
            cfCamHitPos = hitPos;
            cfCamHitNormal = hitNormal;
        }
    }
    return hitsMap != 0 || hitsObject ? 1 : 0;
}
// The hit of the last camQuerySegment or camQueryVertical.
void camGetNearestHit(ml::CVec3* outPos, ml::CVec3* outNormal) {
    *outPos = cfCamHitPos;
    *outNormal = cfCamHitNormal;
}
bool cf::CfCamFollow::canTrackSlope() {
    return !this->testFlag(CAM_SLOPE_OFF) && !this->testFollowFlag(0x10000000);
}
// name-guess. Moves *rate, the degrees the slope turns the camera per frame, toward a share of the wanted change; the
// larger the change, the larger the share. It never goes beyond `left`, the degrees that are left.
void camUpdatePitchRate(f32* rate, double change, f32 left, f32 scale) {
    f32 ratio;
    f32 limit = left;
    if (scale > 2.0f) {
        scale = 2.0f;
    }
    f32 wanted = (f32)change * scale;
    if (ml::math::abs(wanted) <= 0.1f) {
        *rate = 0.3f * wanted;
    } else {
        f32 gain = 0.3f;
        f32 size = ml::math::abs(wanted);
        int isLarge = size >= 18.0f;
        if (isLarge) {
            gain = 0.7f;
            ratio = wanted / 15.0f;
        } else if (size >= 10.0f) {
            gain = 0.5f;
            ratio = wanted / 20.0f;
        } else if (size >= 5.0f) {
            gain = 0.5f;
            ratio = wanted / 30.0f;
        } else {
            ratio = wanted / 40.0f;
        }
        f32 ratioSize = ml::math::abs(ratio);
        f32 rateSize = ml::math::abs(*rate);
        if (limit * *rate < 0.0f) {
            ratio = wanted / 30.0f;
            ratioSize = ml::math::abs(ratio);
            *rate = -*rate;
            if (gain < 0.5f) {
                gain = 0.5f;
            }
        }
        if (rateSize < 0.01f) {
            *rate = ratio;
        } else if (ratioSize > rateSize) {
            *rate += gain * (ratio - *rate);
        }
    }
    if (limit * *rate < 0.0f) {
        *rate = -*rate;
    }
    if (ml::math::abs(*rate) > ml::math::abs(limit)) {
        *rate = limit;
    }
}
// Track the distance to the eye, the slope ahead of the target and cliff edges, and steer the pitch offset
// by them. Returns whether the error of the distance is above the tolerance.
bool cf::CfCamFollow::trackSlope(ml::CVec3* lookat) {
    int isFalling;
    int isLookingAhead;
    bool isOff;
    cf::CfObjectActor* actor;
    int missing;
    ml::CVec3 dir;
    dir = mEye - *lookat;
    dir.y = 0.0f;
    f32 dist = normalizeReturnLength(&dir);
    if (this->testFollowFlag(FOLLOW_STATE_SAVED)) {
        return false;
    }
    f32 horiz = mEyeDistance * ml::math::cos(mAngles.x);
    f32 distErr = dist - horiz;
    isOff = ml::math::abs(distErr) > 0.01f;
    clearFollowFlag(FOLLOW_FACES_CAMERA);
    if (cf::CfGameManager::testGameFlags(GAME_FLAG_GAME_OVER)) {
        return isOff;
    }

    bool manual = this->isPadFree() || this->keepsDirection() ||
                  this->testFollowFlag(FOLLOW_PUSHED);
    if (manual) {
        if (mTargetObj != nullptr) {
            mEye.x += mSourceMove.x;
            mEye.z += mSourceMove.z;
            mEye = buildOffset(*lookat, mAngles, mEyeDistance);
        }
    } else {
        if (isOff) {
            f32 step;
            if (ml::math::abs(distErr) > 0.05f) {
                step = distErr;
            } else {
                step = 0.5f * distErr;
            }
            mEye.x -= dir.x * step;
            mEye.z -= dir.z * step;
        }
        if (this->testFollowFlag(FOLLOW_CLIMBING) && !this->testFollowFlag(FOLLOW_CLIMBING_ON)) {
            ml::CVec3 rel = mEye - *lookat;
            f32 radius = mEyeDistance;
            f32 pitch = mAngles.x;
            f32 yaw = rel.getYaw();
            if (clampHeading(&yaw) != 0) {
                pitch = wrapAnglePi(pitch);
                yaw = wrapAnglePi(yaw);
                f32 horiz = radius * ml::math::cos(pitch);
                mEye.x = horiz * ml::math::sin(yaw) + lookat->x;
                mEye.z = horiz * ml::math::cos(yaw) + lookat->z;
                mAngles.y = yaw;
            }
        }
    }

    if (mTargetObj != nullptr) {
        ml::CVec3 vel(mSourceMove);
        normalizeReturnLength(&vel);
        vel = mSourceMove;
        vel.y = 0.0f;
        f32 speedXZ = normalizeReturnLength(&vel);
        f32 facing = ml::CVec3::dot(vel, dir);

        cf::CActParamAnimGame* anim = static_cast<cf::CfObjectMove*>(mTargetObj)->getAnimTarget();
        isFalling = 0;
        bool fallsOff = anim != nullptr && anim->hasFallenOff() && mSourceMove.y < 0.0f;
        if (fallsOff && cf::CfGameManager::isFadeInDone()) {
            isFalling = 1;
        }

        f32 weight = 0.09f;
        if (speedXZ > 0.06f) {
            if (ml::math::abs(facing) > 0.1f) {
                if (speedXZ > 0.1f) {
                    mDistanceLag += 0.05f;
                } else {
                    mDistanceLag += 0.01f;
                }
                if (mDistanceLag > cfCamMaxDistanceLag) {
                    mDistanceLag = cfCamMaxDistanceLag;
                }
            }
        } else if (speedXZ < 0.01f) {
            mDistanceLag -= 0.1f * mDistanceLag;
            if (ml::math::abs(mDistanceLag) < 0.01f) {
                mDistanceLag = 0.0f;
            }
        }

        vel = mSourceMove;
        f32 speed = normalizeReturnLength(&vel);
        actor = getObjectActor(mTargetObj);
        isLookingAhead = 0;
        bool canLookAhead = actor != nullptr && isFalling == 0 &&
                        !actor->hasActorStatus(cf::ACTOR_STATE_JUMP) &&
                        canTrackSlope() && !this->testFollowFlag(FOLLOW_ON_VOLUME) &&
                        !this->testFollowFlag(FOLLOW_CLIMBING) &&
                        this->testFlag(CAM_PAD_FREE) == 0;
        if (canLookAhead && cf::CfGameManager::isFadeInDone()) {
            isLookingAhead = 1;
        }
        bool isInBattle = cf::CfGameManager::isInBattle();
        if (this->isPadFree()) {
            this->setFlag(CAM_PAD_FREE_LATELY, 1);
        } else if (speed >= 0.01f) {
            this->clearFlag(CAM_PAD_FREE_LATELY);
        }

        f32 slopeY = vel.y;
        missing = 0;
        int steep = 0;
        f32 normalY = mSmoothNormalY;
        if (!this->testFollowFlag(FOLLOW_IN_WATER) && this->testFollowFlag(FOLLOW_ON_GROUND) &&
            cf::CfGameManager::isMapReady() && !this->testFollowFlag(FOLLOW_JUMP_GIMMICK) &&
            speed > 0.01f) {
            ml::CVec3* point;
            int lowestIdx;
            f32 secondLow;
            f32 lowest = 1.0f;
            secondLow = lowest;
            lowestIdx = 0;
            int secondLowIdx = 0;
            ml::CVec3 ahead = *actor->getPosVector() + ml::CVec3(0.0f, 1.1f, 0.0f);
            ml::CVec3 points[4];
            point = points;
            int count = 0;
            for (int i = 0; i < 4; i++) {
                ahead.x += 0.8f * vel.x;
                ahead.z += 0.8f * vel.z;
                if (camQueryVertical(&ahead, SCN_COLI_SKIP_PC | SCN_COLI_WATER, -5.0f, 0.0f) == 0) {
                    break;
                }
                *point = cfCamHitPos;
                f32 y = cfCamHitNormal.y;
                if (y <= lowest) {
                    secondLow = lowest;
                    secondLowIdx = lowestIdx;
                    lowest = y;
                    lowestIdx = i;
                } else if (y < secondLow) {
                    secondLow = y;
                    secondLowIdx = i;
                }
                ahead.y = 1.1f + cfCamHitPos.y;
                count++;
                point++;
            }
            if (count >= 2) {
                ml::CVec3 slope = points[count - 1] - points[0];
                if (lowestIdx > secondLowIdx) {
                    slope = points[lowestIdx] - points[secondLowIdx];
                } else if (lowestIdx == 0 && secondLowIdx == 0) {
                    slope = points[1] - points[0];
                }
                normalizeReturnLength(&slope);
                f32 y = 0.7f * lowest + 0.3f * secondLow;
                if (y < 0.96f) {
                    normalY = 0.8f * y + 0.2f * mSmoothNormalY;
                } else {
                    normalY = 0.4f * y + 0.6f * mSmoothNormalY;
                }
                slopeY = slope.y;
            }
        }

        if (!this->testFollowFlag(FOLLOW_IN_WATER) && isLookingAhead != 0 && !isInBattle &&
            this->testFlag(CAM_PAD_FREE_LATELY) == 0 &&
            cf::CfGameManager::isMapReady() && !cf::CfGameManager::isInTown() &&
            !cf::CfGameManager::isFadeOutDone() && !this->testFollowFlag(FOLLOW_JUMP_GIMMICK) &&
            speed > 0.01f) {
            ml::CVec3 base(*actor->getPosVector());
            if (this->testFollowFlag(FOLLOW_NEAR_WATER)) {
                base.y += 1.8f;
            } else {
                base.y += 1.1f;
            }
            ml::CVec3 fwd = base - mSmoothEye;
            if (fwd.isZero()) {
                f32 heading = actor->cf::CfObject::getRotY();
                fwd.x = ml::math::sin(heading);
                fwd.z = ml::math::cos(heading);
            } else {
                fwd.y = 0.0f;
                normalizeInPlace(&fwd);
            }
            ml::CVec3 unusedVec;
            ml::CVec3 hitPos;
            ml::CVec3 hitNormal;
            ml::CVec3 from;
            from = *actor->getPosVector() + fwd * 7.0f;
            bool blocked = false;
            f32 height = 0.4f;
            for (int i = 0; i < 8; i++) {
                ml::CVec3 up(0.0f, height, 0.0f);
                blocked |= camQuerySegment(*actor->getPosVector() + up, from + up, SCN_COLI_SKIP_PC | SCN_COLI_WATER);
                height += 0.1f;
            }
            if (!blocked) {
                for (int i = 0; i < 8; i++) {
                    from = base;
                    base += fwd * 1.0f;
                    if (camQuerySegment(base + fwd, from, SCN_COLI_SKIP_PC) != 0) {
                        break;
                    }
                    if (camQueryVertical(&base, SCN_COLI_SKIP_PC, -5.0f, 0.0f) == 0) {
                        missing++;
                        if (missing >= 2) {
                            break;
                        }
                        continue;
                    }
                    camGetNearestHit(&hitPos, &hitNormal);
                    if (hitNormal.y < ScnColi_slopeCos45) {
                        if (camQuerySegment(base + fwd * 10.0f, from, SCN_COLI_SKIP_PC) != 0) {
                            break;
                        }
                    }
                    if (hitNormal.y < ScnColi_slopeCos45) {
                        steep++;
                    } else {
                        missing = 0;
                        steep = 0;
                        hitPos.y += 1.1f;
                        base.y = hitPos.y;
                    }
                }
                if (ml::CVec3::dot(fwd, vel) < 0.0f) {
                    missing = 0;
                }
            }
        }

        if (this->testFollowFlag(FOLLOW_NEAR_WATER)) {
            missing = 0;
        }
        bool isClimbing = this->testFollowFlag(FOLLOW_CLIMBING);
        f32 basePitch = ml::math::radToDeg(mAngles.x) - cfCamDefaultPitch;
        f32 pitch = basePitch + mPitchOffset;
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
        if (missing < 2) {
            mCliffCount = 0;
        }

        if (isLookingAhead != 0 && (missing >= 2 || steep >= 4)) {
            if (cf::CfGameManager::testDebugFlag(cf::CfGameManager::DEBUG_FLAG_CAMERA) != 0) {
                textDebugPrint(0xC0, 0x70, "cliff adj:%d",
                                    missing > steep ? missing : steep);
            }
            if (missing >= 2) {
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
        } else if (speed > 0.01f && (isLookingAhead != 0 || isClimbing != 0)) {
            f32 decay = 0.25f;
            if (this->testFlag(CAM_SLOPE_PITCH) != 0) {
                decay *= 8.0f;
            }
            if (isClimbing != 0) {
                weight = 0.8f;
            } else {
                weight = camSlopeWeight(1, normalY);
            }
            if (!(this->testFollowFlag(FOLLOW_HIT_WALL) && speed < 0.25f)) {
                if (ml::math::abs(slopeY) < 0.06f && isClimbing == 0) {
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
                    if (isClimbing != 0) {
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
                    bool canMove = weight >= 0.05f || this->testFlag(CAM_SLOPE_PITCH) != 0;
                    if (settling) {
                        if (mPitchOffset > 0.0f) {
                            mPitchOffset -= decay;
                            if (mPitchOffset <= cfCamSlopePitchDown) {
                                this->clearFlag(CAM_SLOPE_PITCH);
                            }
                        }
                    } else if (slopeY > 0.0f) {
                        f32 limit = cfCamSlopePitchUp * weight;
                        f32 rate = -slopeY;
                        rate = rate * gain;
                        rate = cfCamSlopePitchUp * rate;
                        camUpdatePitchRate(&mPitchOffsetRate, -limit - pitch, scale * rate, scale);
                        f32 d = mPitchOffsetRate;
                        if (pitch > -limit && canMove) {
                            pitch += d;
                            mPitchOffset += d;
                            if (pitch < -limit) {
                                mPitchOffset = -limit - basePitch;
                                this->clearFlag(CAM_SLOPE_PITCH);
                            }
                        } else if (pitch < -limit && canMove && basePitch > -limit) {
                            pitch -= d;
                            mPitchOffset -= d;
                            if (pitch > -limit) {
                                mPitchOffset = -limit - basePitch;
                                this->clearFlag(CAM_SLOPE_PITCH);
                            }
                        }
                    } else if (slopeY < 0.0f) {
                        f32 limit = 1.2f * (cfCamSlopePitchDown * weight);
                        f32 rate = -slopeY;
                        rate = rate * gain;
                        rate = cfCamSlopePitchDown * rate;
                        camUpdatePitchRate(&mPitchOffsetRate, limit - pitch, scale * rate, scale);
                        f32 d = mPitchOffsetRate;
                        if (pitch < limit && canMove) {
                            pitch += d;
                            mPitchOffset += d;
                            if (pitch > limit) {
                                mPitchOffset = limit - basePitch;
                            }
                        } else if (pitch > limit && canMove && basePitch < limit) {
                            pitch -= d;
                            mPitchOffset -= d;
                            if (pitch < limit) {
                                mPitchOffset = limit - basePitch;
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
        } else if (isFalling != 0) {
            if (canTrackSlope()) {
                int hitCount = ScnColi_QueryVertical(mTargetObj->getPosVector(), -2.0f, 0.0f,
                                                     SCN_COLI_SKIP_CAMERA | SCN_COLI_WATER, 0, 0);
                if (hitCount > 0) {
                    weight = 0.02f;
                }
                f32 maxPitch = cfCamFallPitch;
                f32 d = weight * (-vel.y * maxPitch);
                pitch += d;
                mPitchOffset += d;
                if (pitch > maxPitch) {
                    mPitchOffset = maxPitch - basePitch;
                }
            }
            this->setFlag(CAM_SLOPE_PITCH, 1);
        }
    }
    return isOff;
}
// Eye position from the look-at position, the pitch and the distance. The yaw is that of the current eye.
ml::CVec3 cf::CfCamFollow::buildOffset(const ml::CVec3& lookat, const ml::CVec3& angles, float distance) {
    if (cf::CfGameManager::testGameFlags(GAME_FLAG_GAME_OVER)) {
        return mSmoothEye;
    }
    f32 lift = distance * ml::math::sin(angles.x);
    f32 radius = distance * ml::math::cos(angles.x);
    if (cfCamFixedLift != 0) {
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
    ml::CVec3 toEye = mEye - lookat;
    toEye.y = 0.0f;
    normalizeInPlace(&toEye);
    ml::CVec3 eye;
    eye.x = toEye.x * radius + lookat.x;
    eye.z = toEye.z * radius + lookat.z;
    eye.y = lookat.y + lift;
    return eye;
}
// Keep the eye above the water surface. Returns whether it was lifted.
int cf::CfCamFollow::liftOverWater(ml::CVec3* eye, ml::CVec3* lastEye, ml::CVec3* newEye) {
    int result = 0;
    ml::CVec3 below(*eye);
    below.y -= cfCamWaterMargin;
    if (ScnColi_QuerySegment(lastEye, &below, 0, SCN_COLI_WATER, 0) != 0) {
        ml::CVec3 hitPos;
        ml::CVec3 hitNormal;
        camGetHit(&hitPos, &hitNormal);
        *newEye = hitPos;
        newEye->y += cfCamWaterMargin;
        cfCamWaterPos = *newEye;
        cfCamWaterNormal = hitNormal;
        result = 1;
        if (cf::CfGameManager::testDebugFlag(cf::CfGameManager::DEBUG_FLAG_CAMERA) != 0) {
            textDebugPrint(0x90, 0x120, "water");
        }
    } else {
        *newEye = *eye;
    }
    setFollowFlag(FOLLOW_WATER_AT_EYE, result);
    return result;
}
// Keep the eye off the walls between it and the target, off collision objects and above the ground. Returns whether
// it was moved.
int cf::CfCamFollow::avoidWalls(ml::CVec3* aim, ml::CVec3* newEye, ml::CVec3* lastEye, int inWater) {
    int row; // debug text line
    this->clearFlag(CAM_EYE_COLLIDED);
    int isMoved = 0;
    ml::CVec3 eye(*newEye);
    ml::CVec3 hitPos;
    ml::CVec3 hitNormal;
    ml::CVec3 end(*newEye);
    int alongNormal = 1;
    bool above = newEye->y - aim->y > 0.0f;
    int testSphere = 0;
    bool hitsMap = ScnColi_QuerySegment(aim, &eye, SCN_COLI_SKIP_CAMERA, 0, 0) != 0;

    if (hitsMap) {
        camGetHit(&hitPos, &hitNormal);
        ScnColi_QuerySegment(aim, &eye, SCN_COLI_SKIP_CAMERA, 0, 1);
        ScnColi_GetHitCount();  // the result is not used
        int i;
        for (i = 0, row = 0x80; i < ScnColi_GetHitCount(); row += 0x10, i++) {
            ml::CVec3* point = ScnColi_GetHitPos(i);
            ml::CVec3* normal = ScnColi_GetHitNormal(i);
            if (above && normal->y < -0.9f) {
                alongNormal = 0;
            }
            f32 toAim = (*point - *aim).length();
            f32 toEye = (*point - eye).length();
            if (cf::CfGameManager::testDebugFlag(cf::CfGameManager::DEBUG_FLAG_CAMERA) != 0) {
                textDebugPrint(0x30, row, "[%.2f %.2f %.2f] [%.2f %.2f %.2f] l:%.3f %.3f", point->x,
                               point->y, point->z, normal->x, normal->y, normal->z, toAim, toEye);
            }
        }
    }

    if (hitsMap && this->testFollowFlag(FOLLOW_IN_WATER | FOLLOW_WATER_AT_EYE)) {
        bool blocked = ScnColi_QuerySegment(aim, &eye, SCN_COLI_SKIP_CAMERA | SCN_COLI_WATER, 0, 0) != 0;
        if (!blocked && mAngles.x >= 0.0f) {
            cf::CfObjectMove* actor = getMoveObject(mTargetObj);
            if (actor != nullptr && actor->getAnimTarget() != nullptr) {
                actor->getAnimTarget()->getWaterDepth();
            }
            if (newEye->y > hitPos.y + cfCamWallMargin ||
                !this->testFollowFlag(FOLLOW_FALLING | FOLLOW_SUBMERGED)) {
                hitsMap = false;
            }
        }
    }

    if (hitsMap) {
        end = hitPos + hitNormal * cfCamWallMargin;
    }

    CTaskColiManager* coli = CTaskColiManager::getInstance();
    bool hitsObject = coli->querySegment(aim, &end, 5, nullptr);
    f32 margin = cfCamWallMargin;
    if (hitsMap || hitsObject) {
        if (hitsObject) {
            hitPos = CTaskColiManager::getInstance()->getHitPos();
            hitNormal = CTaskColiManager::getInstance()->getHitNormal();
            alongNormal = 1;
        }
        if (alongNormal != 0) {
            *newEye = hitPos + hitNormal * cfCamWallMargin;
        } else {
            // The hit is a ceiling: step back toward the target instead of along its normal.
            ml::CVec3 toTarget = *aim - eye;
            normalizeInPlace(&toTarget);
            *newEye = hitPos + toTarget * cfCamWallMargin;
        }
        isMoved = 1;
        this->setFlag(CAM_EYE_COLLIDED, 1);
        if (this->testFollowFlag(FOLLOW_STANDS_STILL)
            && this->testFollowFlag(FOLLOW_WATER_AT_EYE)) {
            testSphere = 1;
        }
    }

    if (!hitsMap || testSphere != 0) {
        if (ScnColi_QuerySphere(newEye, SCN_COLI_SKIP_CAMERA, 0, 1, cfCamWallMargin) != 0) {
            ml::CVec3 wallPos;
            ml::CVec3 wallNormal;
            ScnColi_CopyHitPos(&wallPos, 0);
            ScnColi_CopyHitNormal(&wallNormal, 0);
            int isWall = 1;
            if (!this->testFollowFlag(FOLLOW_IN_WATER)) {
                if (above && wallNormal.y < -0.999f) {
                    isWall = 0;
                } else if (ScnColi_GetHitCount() >= 2
                           && ml::math::abs(wallNormal.x) >= 0.999f) {
                    isWall = 0;
                }
            }
            if (isWall != 0) {
                *newEye = wallPos + (wallNormal * margin);
                isMoved = 1;
                if (cf::CfGameManager::testDebugFlag(cf::CfGameManager::DEBUG_FLAG_CAMERA) != 0) {
                    textDebugPrint(0x10, 0x170, "WALL [%.2f %.2f %.2f]",
                                  wallNormal.x, wallNormal.y, wallNormal.z);
                }
            }
        }
    }

    // Not lower than the margin above the ground.
    f32 lift = cfCamWallMargin - 0.005f;
    if (ScnColi_QueryVertical(newEye, -lift, ScnColi_slopeCos45, SCN_COLI_SKIP_CAMERA | SCN_COLI_WATER, 0, 0) != 0) {
        ml::CVec3 groundPos;
        ml::CVec3 groundNormal;
        ScnColi_CopyHitPos(&groundPos, 0);
        ScnColi_CopyHitNormal(&groundNormal, 0);
        if (groundNormal.y > 0.8f && groundPos.y + lift > newEye->y) {
            newEye->y = groundPos.y + lift;
        }
    }
    return isMoved;
}
void cf::CfCamFollow::setLookatSrc(const ml::CVec3* src) {
    mLookatSrc = *src;
}
// Eye position from the look-at position, pitch and yaw, and the distance.
ml::CVec3 cf::CfCamFollow::offsetFromDir(const ml::CVec3& lookat, const ml::CVec3& angles, float distance) {
    ml::CVec3 offset;
    f32 radius = distance * ml::math::cos(angles.x);
    offset.x = radius * -ml::math::sin(angles.y);
    offset.z = radius * -ml::math::cos(angles.y);
    offset.y = distance * ml::math::sin(angles.x);
    if (offset.y >= 0.0f) {
        offset.y *= 1.25f;
    } else if (cfCamFixedLift != 0) {
        offset.y = ml::math::sin(angles.x) * 0.8f;
    } else {
        offset.y *= cfCamLiftScale;
    }
    return lookat + offset;
}
// Place the eye relative to an object (see camGetObjectPoint for sel).
void cf::CfCamFollow::setPosOfs(cf::CfObject* src, ml::CVec3* pos, int sel) {
    if (src != nullptr) {
        ml::CVec3 aim = camGetObjectPoint(src, *pos, sel);
        mSmoothEye = mEye = aim;
    }
}
// Take over the position of another follow camera.
void cf::CfCamFollow::copyCamState(cf::CfCam* src) {
    cf::CfCamFollow* other = dynamic_cast<cf::CfCamFollow*>(src);
    if (other != nullptr) {
        mSmoothEye = other->mSmoothEye;
        mEye = other->mEye;
        mLastSource = other->mLastSource;
        mCamLookat = other->mCamLookat;
        mFov = other->mFov;
        mLookatSrc = other->mCamLookat;
    }
}
// Pitch and yaw from `from` to `to`, undoing the height factors of buildOffset. The pitch is only written when setPitch
// is set.
void camDirToAngles(const ml::CVec3* from, const ml::CVec3* to, ml::CVec3* angles, int setPitch, int isUnscaled,
                    f32 distance) {
    // Not used, though the callers pass it.
    (void)distance;
    ml::CVec3 dir = *to - *from;
    f32 lengthXZ = dir.getLengthXZ();
    angles->y = dir.getYaw();
    if (cfCamFixedLift != 0) {
        if (setPitch != 0) {
            if (dir.y >= 0.0f) {
                dir.y *= 0.8f;
                angles->x = ml::math::atan2Rad(dir.y, lengthXZ);
            } else {
                dir.y *= cfCamLiftScaleInv;
                angles->x = ml::math::atan2Rad(dir.y, 1.0f);
            }
        }
    } else if (setPitch != 0) {
        if (isUnscaled != 0) {
            angles->x = ml::math::atan2Rad(dir.y, lengthXZ);
        } else {
            dir.y *= 0.8f;
            angles->x = ml::math::atan2Rad(dir.y, lengthXZ);
        }
    }
}
// Adds the offset, turned by the yaw, to a position.
ml::CVec3 camAddRotated(const ml::CVec3& base, const ml::CVec3& offset, float yaw) {
    ml::CMat33 rotation;
    rotation.setRotY(yaw);
    ml::CVec3 rotated = rotation * offset;
    return base + rotated;
}
// Node names, by -sel in camGetObjectPoint.
const char* cfCamJointNames[7] = {
    "", "JUhead", "JUhd_L", "JUhd_R", "JLhip", "JLft_L", "JLft_R",
};
// Position relative to an object: sel > 0 is an effect point, sel < 0 a joint of cfCamJointNames,
// 0 the object itself or, for an empty offset, its movement node.
ml::CVec3 camGetObjectPoint(cf::CfObject* object, const ml::CVec3& offset, int sel) {
    if (object != nullptr) {
        ml::CMat33 pad;  // not used
        ml::CVec3 cur(*object->getPosVector());
        if (sel > 0) {
            const ml::CMat34* mtx = object->getEffectPointMatrix(sel);
            ml::CVec3 v = mtx->getTranslation();
            cur = v;
        } else if (sel < 0) {
            ml::CVec3 v = object->findNodeMatrix(cfCamJointNames[-sel])->getTranslation();
            cur = v;
        } else {
            if (offset.isZero()) {
                const ml::CMat34* mtx = object->getMoveNodeMatrix();
                if (mtx != nullptr) {
                    ml::CVec3 v = mtx->getTranslation();
                    cur = v;
                }
            }
        }
        return camAddRotated(cur, offset, object->getRotY());
    } else {
        return offset;
    }
}

// Transform two world positions into the space of the object.
void cf::CfObject::toLocalPoints(ml::CVec3* pos1, ml::CVec3* pos2) {
    if (this == nullptr) {
        return;
    }
    ml::CMat34 mtx;
    mtx.setRotY(getRotY());
    mtx.replaceTranslation(*getPosVector());
    mtx.invertRigid();
    ml::CVec3 local1 = mtx * *pos1;
    *pos1 = local1;
    ml::CVec3 local2 = mtx * *pos2;
    *pos2 = local2;
}
// Position of a camera that looks from the direction `dir` at the point. A distance below cfCamMinDistance
// becomes cfCamDefaultDistance.
ml::CVec3 camPosFromLookat(const ml::CVec3& lookat, const ml::CVec3& dir, f32 distance) {
    ml::CMat33 rotation;
    rotation.setRotZXY(dir);

    if (distance < cfCamMinDistance) {
        distance = cfCamDefaultDistance;
    }

    ml::CVec3 offset = rotation * ml::CVec3(0.0f, 0.0f, distance);
    return lookat + offset;
}
// The same in the opposite direction.
ml::CVec3 camPosMinusOffset(const ml::CVec3& pos, const ml::CVec3& dir, f32 distance) {
    ml::CMat33 rotation;
    rotation.setRotZXY(dir);

    if (distance < cfCamMinDistance) {
        distance = cfCamDefaultDistance;
    }

    ml::CVec3 offset = rotation * ml::CVec3(0.0f, 0.0f, distance);
    return pos - offset;
}
// Pitch and yaw of the direction from `from` to `to`. Returns the distance.
float camVecToAngles(const ml::CVec3* from, const ml::CVec3* to, ml::CVec3* angles) {
    ml::CVec3 dir = *to - *from;
    float distance = dir.length();
    float lengthXZ = safeSqrtF(dir.x * dir.x + dir.z * dir.z);
    angles->x = ml::math::atan2Rad(dir.y, lengthXZ);
    angles->y = -ml::math::atan2Rad(dir.x, -dir.z);
    return distance;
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
int cf::CfCamFollow::isCamButtonHeld(int button) {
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
        case CAM_BUTTON_ZOOM_IN:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_CORE_A);
        case CAM_BUTTON_ZOOM_OUT:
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
        case CAM_BUTTON_ZOOM_IN:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_CORE_A);
        case CAM_BUTTON_ZOOM_OUT:
            return getActivePad()->testHeld(PAD_INPUT_FLAG_CORE_B);
        }
    }
    return 0;
}
cf::CfCamFollow* cf::CfCamFollow::create(cf::CfObject* target, CScnItemCamera* camera) {
    return new (CfRes::getHeapHandle()) CfCamFollow(target, camera);
}
#pragma dont_inline reset
