#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfCam.hpp"
#include "kyoshin/cf/IResInfo.hpp"  // testResInfoFlag
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/cf/ICamControl.hpp" // cam-control dispatch helpers (owning header)
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/code_800C17DC.hpp" // CmText_VariadicNoop
#include "monolib/coli/code_804B2FF0.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/scn/CScn.hpp" // CScn::getFrameDelta / Scn_SetTimeScale
#include "monolib/util/MemManager.hpp"  // canonical mtl::MemManager::allocate

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/code_80296898.hpp"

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
cf::CfCamFollow* cfCamActiveInstance = 0;
CfCamEventManager* cfCamEventManagerPtr = 0;
ml::CVec3 cfCamProbeVec(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamProbeNormal(0.0f, 1.0f, 0.0f);
ml::CVec3 cfCamUnusedVec(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamDebugVecA(0.0f, 0.0f, 0.0f);
ml::CVec3 cfCamDebugVecB(0.0f, 0.0f, 0.0f);
cf::CfCamSaveState cfCamStateBackupBuffer;

// Default camera shakes: three separate objects (the static initialiser addresses each from its own
// base); only the first one is used by code that survived the link.
FxParams sCamShakeParamsA = {
    1.0f, ml::CVec3(0.01f, 0.01f, 0.0f), ml::CVec3(0.05f, 0.05f, 0.0f), 0.0f, 1.5f, 1.0f, 0.2f, 1.0f, 1.0f
};
FxParams sCamShakeParamsB = {
    2.0f, ml::CVec3(0.02f, 0.1f, 0.0f), ml::CVec3(0.0f, 1.0f, 0.0f), 0.0f, 1.5f, 0.0f, 1.0f, 0.5f, 0.5f
};
FxParams sCamShakeParamsC = {
    2.0f, ml::CVec3(0.01f, 0.05f, 0.0f), ml::CVec3(0.0f, 0.5f, 0.0f), 0.0f, 1.0f, 0.0f, 0.5f, 0.5f, 0.5f
};
// Camera-depth bdat table names (cfCam_reloadDefaults indexes it by camera id).
const char* sCamBdatTableNameTable[3] = {"High", "Normal", "Low"};

// Set the default look-at height and pitch from the opt_camlist columns at<name> and pitch<name>, where
// the name is the camera height (High, Normal, Low) and the row is the one of the camera's target.
// With arg2 set the camera also turns back to its default angles (flag 0x20000000).
void cfCam_reloadDefaults(int arg1, int arg2) {
    cfCamHeightType = arg1;
    int col = 1;
    // Two separate calls of the getter, as in retail.
    if (cf::CfGameManager::getActiveCameraObject() != 0) {
        cf::CfCam* cam = cf::CfGameManager::getActiveCameraObject();
        cf::CfObject* ret = cam->getTarget();
        if (ret != 0) {
            col = ret->mDataIndex;
        }
    }

    BdatHeader* table = CBdat::getFP("opt_camlist");
    ml::FixStr<32> heightCol("at");
    ml::FixStr<32> pitchCol("pitch");
    const char** suffix = &sCamBdatTableNameTable[arg1];
    heightCol += *suffix;
    pitchCol += *suffix;

    f32 height = 0.01f * getBdatStringColumnValue(table, heightCol.c_str(), col).s;
    f32 pitch = 0.1f * getBdatStringColumnValue(table, pitchCol.c_str(), col).s;
    cfCamLookatOffset.y = height;
    cfCamDefaultPitch = pitch;

    if (arg2 != 0) {
        cf::CfCam* state = cf::CfGameManager::getCamera();
        if (state != 0) {
            state->mFlags.mBits |= 0x20000000;
        }
    }
}

// Take the camera speeds from the game options.
void cfCam_loadTuneTbl() {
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
void cfCam_loadZoomSpeed() {
    const CGameOption* inst = CGameOption::getInstance();
    unsigned char idx = inst->mCameraZoomSpeed;
    cfCamZoomSpeed = cfCamZoomSpeeds[idx];
}

// Retail has a second copy of CMat34::getTranslation, used only by updateMotionPos; its real name is unknown.
inline ml::CVec3 cfCam_mtxGetTrans(const ml::CMat34& mtx) {
    return ml::CVec3(mtx.m[0][3], mtx.m[1][3], mtx.m[2][3]);
}

// Set the camera constants and load everything that depends on the game options.
void cfCam_initCamConsts(int arg1, int arg2) {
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
    cfCam_loadTuneTbl();
    cfCam_loadZoomSpeed();
    cfCam_reloadDefaults(arg1, arg2);
}
// Dead-stripped from retail: its callees isZero, abs, length and `*= float` stand here, between
// initCamConsts and sineBlend, though nothing before updateLiftOffset calls them. What it did with
// them is a guess: shorten a vector that is longer than the limit.
void cfCam_limitLength(ml::CVec3& vec, f32 limit) {
    if (!vec.isZero()) {
        f32 length = vec.length();
        if (length > limit) {
            vec *= limit / length;
        }
    }
}
// cfCam_sineBlend: ease-out blend factor. Past 0.75 the input is mapped to
// 1 - (x - 0.75) / 0.25, clamped into [0,1] and fed through sin(pi/2 * phase);
// below that the factor stays 1. With arg set, a factor above 0.1 is truncated
// to a multiple of 0.01.
float cfCam_sineBlend(int arg, float angle) {
    f32 x = angle - 0.75f;
    f32 v = 1.0f;
    if (x > 0.0f) {
        f32 t = 1.0f - x / 0.25f;
        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
        v = ml::math::sin(t * ml::halfpi);
        if (arg != 0 && v > 0.1f) {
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
// Retail keeps every call from here to the end of the file out of line, while cfCam_initCamConsts above
// inlines its helpers. CfGameManager shows the same single block. The region and its limits are
// inferred from those calls, not proven.
#pragma dont_inline on
// Speeds for the five settings of the camera options, slowest last. They stand after their first users, as in
// retail.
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


cf::CfCamFollow::CfCamFollow(cf::CfObject* arg1, CScnItemCamera* arg2)
    : CfCam(arg2),
      mEye(0.0f, 0.0f, 0.0f),
      mSmoothEye(0.0f, 0.0f, 0.0f),
      mLastAim(0.0f, 0.0f, 0.0f),
      mTargetObj(arg1),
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
    unk252 = 0;
    mZoomWait = 0;
    mPitchReturnCount = 0;
    mCliffCount = 0;

    cfCamActiveInstance = this;
    mScnCamera = arg2;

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
// cf::CfCamFollow dtor: restores the follow-camera vtable, saves the last
// follow distance into the shared vec3 when a pad is still attached, clears
// the global active-camera pointer; base dtor + delete machinery follows.
cf::CfCamFollow::~CfCamFollow() {
    if (this->getType() == 1 && this->testFlag(0x4000) != 0) {
        cfCamFollowRelativePos.x = mSavedPitch;
    }
    cfCamActiveInstance = 0;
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
    this->setFlag(0x4, 1);
    this->setFlag(0x8, 1);
    cfCam_initCamConsts(cfCamHeightType, 0);
    this->setFlag(0x2000000, 1);
    resetCamEntry(0);
}
// Set the object to follow. The default height and pitch depend on it when it is a party member.
void cf::CfCamFollow::setTarget(cf::CfObject* arg) {
    mTargetObj = arg;
    if (arg != 0 && arg->isPcKind() != 0) {
        cfCam_reloadDefaults(cfCamHeightType, 0);
    }
}
int cf::CfObject::isPcKind() {
    return (mKindFlags >> 1) & 1;
}
// Store the field of view here and in the shared value.
void cf::CfCamFollow::setFov(f32 value) {
    cfCamFov = value;
    mFov = value;
}
void cf::CfCamFollow::updateMotionPos() {
    setFollowFlag(0x800, 0);
    setFollowFlag(0x1000, 0);
    if (mTargetObj == 0) {
        return;
    }
    ml::CVec3 pos(*mTargetObj->getPosVector());
    const ml::CMat34* mtx = mTargetObj->getMoveNodeMatrix();
    cf::CActParamAnimGame* child = static_cast<cf::CfObjectMove*>(mTargetObj)->getAnimTarget();
    int flag = 0;
    if (child != 0 && child->isClimbing() != 0) {
        flag = 1;
    }
    setFollowFlag(0x400, flag);
    if (child != 0) {
        int busy = 0;
        if (child->isClimbingOn() != 0 || child->isClimbingOff() != 0) {
            busy = 1;
        }
        if (busy == 0 && this->testFollowFlag(0xC00000) == 0 &&
            child->isClimbing() != 0) {
            setFollowFlag(0x800000, 1);
            this->setFlag(0x2000, 1);
            unk252 = 15;
            ml::CVec3 prev(mtx != 0 ? cfCam_mtxGetTrans(*mtx) : mNodePos);
            mNodePos = mtx != 0 ? cfCam_mtxGetTrans(*mtx) : pos;
            mNodeOffset.x = mNodePos.x - pos.x;
            mNodeOffset.z = mNodePos.z - pos.z;
            mNodeOffset.y = mNodePos.y - pos.y;
            mNodeOffsetY = mNodeOffset.y;
        }
    }
    if (child != 0 && (child->isClimbingOn() != 0 || child->isClimbingOff() != 0)) {
        ml::CVec3 cur(mtx != 0 ? cfCam_mtxGetTrans(*mtx) : mNodePos);
        ml::CVec3 delta = cur - mNodePos;
        if (child->isClimbingOff() != 0) {
            mNodeOffset.x *= 0.8f;
            mNodeOffset.z *= 0.8f;
            mNodeOffset.y += 0.1f * (mNodeOffsetY - mNodeOffset.y);
            mMotionPos = (mNodePos - mNodeOffset) + delta;
        } else {
            mMotionPos = (mNodePos - mNodeOffset) + delta;
        }
        if (this->testFollowFlag(0x2000) == 0 &&
            child->isClimbingOn() != 0) {
            this->setFlag(0x2000, 1);
            setFollowFlag(0x400000, 1);
            unk252 = 15;
        } else if (this->testFollowFlag(0x1000) == 0 &&
                   child->isClimbingOff() != 0) {
            this->setFlag(0x1000, 1);
        }
        setFollowFlag(0x2000, 1);
        setFollowFlag(0x800, child->isClimbingOn());
        setFollowFlag(0x1000, child->isClimbingOff());
    } else {
        mNodePos = mtx != 0 ? cfCam_mtxGetTrans(*mtx) : pos;
        mMotionPos = pos;
        if (this->testFollowFlag(0x400) != 0) {
            mNodeOffset.x = mNodePos.x - pos.x;
            mNodeOffset.z = mNodePos.z - pos.z;
            mNodeOffset.y = mNodePos.y - pos.y;
            setFollowFlag(0x400000, 1);
        } else {
            mNodeOffset = mNodePos - pos;
            mNodeOffsetY = mNodeOffset.y;
            clearFollowFlag(0x800000);
            clearFollowFlag(0x400000);
        }
        clearFollowFlag(0x2000);
    }
}
// Position the camera follows: the target's position, or its motion position (flag 0x2000), plus the look-at
// offset, kept above the water surface.
ml::CVec3 cf::CfCamFollow::getFollowSrc() {
    if (mTargetObj != 0) {
        if (isLiveObject(mTargetObj) == 0) {
            mTargetObj = 0;
            return mLookatSrc;
        }
        if (getMoveObject(mTargetObj) == 0) {
            mTargetObj = 0;
            return mLookatSrc;
        }
    ml::CVec3 local_2c(*mTargetObj->getPosVector());
    cf::CActParamAnimGame* f = static_cast<cf::CfObjectMove*>(mTargetObj)->getAnimTarget();
    if (f != 0 && testFollowFlag(0x2000) != 0) {
        local_2c = mMotionPos;
    }
    local_2c += cfCamLookatOffset;
    int flag = 0;
    ml::CVec3 local_20;
    ml::CVec3 local_14;
    ml::CVec3 local_8(local_2c);
    local_8.y += 0.3f;
    if (ScnColi_QuerySegment(mTargetObj->getPosVector(), &local_8, 0,
                      0x40000, 0) != 0) {
        ScnColi_CopyHitPos(&local_20, 0);
        f32 h = 0.52f + local_20.y;
        if (local_2c.y < h) {
            local_2c.y = h;
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0x140, 0x70, "CROSS WATER");
            }
            setFollowFlag(0x8000000, 1);
            flag = 1;
        }
    } else if (f != 0) {
        if (f->isInWater() != 0 || testFollowFlag(0x40000) != 0) {
            local_8 = *mTargetObj->getPosVector();
            local_8.y += 6.0f;
            if (ScnColi_QuerySegment(mTargetObj->getPosVector(), &local_8,
                              0, 0x40000, 0) != 0) {
                ScnColi_CopyHitPos(&local_20, 0);
                f32 h = 0.52f + local_20.y;
                if (local_2c.y <= h) {
                    local_2c.y = h;
                    if (cf::CfGameManager::getNullPtrC(8) != 0) {
                        CmText_VariadicNoop(0x140, 0x70, "WATER AT");
                    }
                    flag = 1;
                }
            }
        }
    }
        setFollowFlag(0x20000, flag);
        return local_2c;
    } else {
        return mLookatSrc;
    }
}
// Put the eye behind the followed position at the given angles and distance, without smoothing.
void cf::CfCamFollow::updateFollowPos(const ml::CVec3* arg2, float f1) {
    if (mTargetObj != 0) {
        if (mTargetObj->isReady() == 0) {
            this->setFlag(0x40, 1);
        }
    }
    ml::CVec3 local2 = offsetFromDir(getFollowSrc(), *arg2, f1);
    mCamPos = mSmoothEye = mEye = local2;
    mCamPos.y += mHeightOfs;
}
// Eye position for the default pitch (arg4 set) or the last pitch, behind the target.
ml::CVec3 cf::CfCamFollow::prepFollowVec(const ml::CVec3& arg3, int arg4) {
    // Both arms leave the angle in the same register, then one move into the saved one, as in retail.
    f32 headAngle;
    if (mTargetObj != 0) {
        headAngle = mTargetObj->getRotY();
    } else {
        headAngle = 0.0f;
    }
    f32 f = headAngle;
    f32 s;
    if (arg4 != 0) {
        s = ml::math::degToRad(cfCamDefaultPitch);
    } else {
        s = cfCamFollowRelativePos.x;
    }
    ml::CVec3 local(s, f, 0.0f);
    return offsetFromDir(arg3, local, cfCamDefaultDistance);
}
// Store the shared follow-distance float into *out, then re-init the global
// camera-relative position vec3.
void cfCam_pullFollowD(ml::CVec3* pos, f32* out) {
    *out = cfCamFollowDistance;
    *pos = cfCamFollowRelativePos;
}
// cfCam_storeFollowD: store the follow distance into both .sbss mirrors and the
// first component of the shared camera-relative position into both .bss vec3s.
void cfCam_storeFollowD(const ml::CVec3* v, f32 f) {
    float x = v->x;
    cfCamFollowDistanceMirror = f;
    cfCamFollowDistance = f;
    cfCamFollowRelativePosMirror.x = x;
    cfCamFollowRelativePos.x = x;
}
void cfCam_seedFollowD() {
    cfCamFollowDistanceMirror = cfCamDefaultDistance;
    cfCamFollowDistance = cfCamDefaultDistance;
    f32 s = ml::math::degToRad(cfCamDefaultPitch);
    cfCamFollowRelativePosMirror.x = s;
    cfCamFollowRelativePos.x = s;
}
// cfCam_syncFollowD: copy the shared follow-distance float into the .sbss mirror,
// then re-init the first component of the global camera-relative vec3.
void cfCam_syncFollowD() {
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
    unk252 = 0;
    clearFollowFlags();
    this->clearFlag(0x30F88020);
}
// Start a turn of the camera to a new place: a turns it in, d puts it behind the target, c also restores the
// distance, b clears the pitch offset, e returns to the saved pitch and distance.
void cf::CfCamFollow::startTurn(ml::CVec3* arg, int a, int b, int c, int d, int e) {
    if (this->getFlagBit31() == 0) {
        return;
    }
    if (this->testFlag(0x800) != 0) {
        return;
    }
    f32 headPitch;
    f32 headYaw;
    f32 yawPitch;
    f32 yawYaw;
    f32 pitchDiff;
    f32 distDiff;
    ml::CVec3 pos(*arg);
    ml::CVec3 oldAim = mEye - pos;
    f32 scale = cfCamDefaultDistance;
    int keepEye = 0;
    ml::CVec3 newEye;
    if (e != 0) {
        // Scripted/cutscene camera: derive the position from the blended
        // heading pair snapshot and override the zoom scale with mSavedDistance.
        scale = this->mSavedDistance;
        c = 1;
        ml::CVec3 eventAngles(mSavedPitch, mAngles.y, 0.0f);
        newEye = offsetFromDir(*arg, eventAngles, scale);
        newEye.x = mEye.x;
        newEye.z = mEye.z;
    } else if (a != 0 && d != 0) {
        // Stick-aim + follow-target: full heading update path.
        newEye = prepFollowVec(*arg, 1);
        if (this->testFlag(0x4000) != 0 && this->testFollowFlag(0x20000000) != 0) {
            this->updateHead(arg, &headPitch, &headYaw, 1, cfCamDefaultDistance);
            mAimPitch = headPitch;
            mAimYaw = wrapAnglePi(headYaw);
            ml::CVec3 headAngles(headPitch, headYaw, 0.0f);
            newEye = offsetFromDir(*arg, headAngles, mDistance);
        } else if (this->testFlag(0x4000) != 0) {
            this->updateYaw(arg, &yawPitch, &yawYaw, 1, cfCamDefaultDistance);
            mAimPitch = yawPitch;
            mAimYaw = wrapAnglePi(yawYaw);
            ml::CVec3 yawAngles(yawPitch, yawYaw, 0.0f);
            newEye = offsetFromDir(*arg, yawAngles, mDistance);
        }
    } else if (a != 0) {
        newEye = prepFollowVec(*arg, 1);
        newEye.x = mEye.x;
        newEye.z = mEye.z;
        keepEye = 1;
    } else if (d != 0) {
        // Behind the target, at the current pitch.
        ml::CVec3 moveAngles(mAngles.x, mTargetObj != 0 ? mTargetObj->getRotY() : 0.0f, 0.0f);
        newEye = offsetFromDir(*arg, moveAngles, mEyeDistance);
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
    mStartFov = camera != 0 ? camera->getFovY() : cfCamFov;
    VecMath_NormalizeInPlace(&oldAim);
    VecMath_NormalizeInPlace(&newAim);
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
    } else if (this->testFlag(0x4000) != 0) {
        f32 range = 12.0f;
        blend = 4.0f + t * range / 90.0f;
        if (blend < 1.0f) {
            blend = 4.0f;
        }
    } else if (e != 0) {
        pitchDiff = mSavedPitch - mAngles.x;
        t = ml::math::abs(pitchDiff);
        f32 ratio = t / ml::math::degToRad(4.0f);
        blend = ratio < 4.0f ? 4.0f : (ratio > 20.0f ? 20.0f : ratio);
    }
    mProgressStep = 1.0f / blend;
    if (t <= ml::epsilon) {
        mProgressStep = 0.5f;
    }
    if (b != 0) {
        if (ml::math::abs(mPitchOffset) > ml::epsilon) {
            this->setFlag(0x1000, 1);
        }
    }
    mDistanceDiff = 0.0f;
    if (c != 0) {
        mStartDistance = mDistance;
        mEndDistance = scale;
        distDiff = mDistance - scale;
        if (ml::math::abs(distDiff) > ml::epsilon) {
            this->setFlag(0x400, 1);
            mDistanceDiff = mDistance - scale;
        }
    }
    mProgress = 0.0f;
    mMoveTimer = 0.0f;
    this->setFlagBit9();
}
// Start a transition from one eye and look-at pair to the follow camera.
void cf::CfCamFollow::startTransition(const ml::CVec3* argA, const ml::CVec3* argB, f32 dist, int argC, int modeA, int modeB) {
    if (this->getFlagBit31() == 0) {
        return;
    }
    // The declaration order gives retail's stack layout.
    ml::CVec3 l44 = *argA - *argB;
    cfCamFollowRelativePos.x = mAngles.x;
    ml::CVec3 l38 = getFollowSrc();
    ml::CVec3 l2c = argC != 0 ? prepFollowVec(l38, 0) : buildOffset(l38, mAngles, mEyeDistance);
    ml::CVec3 l20 = l2c - l38;
    mStartLookat = *argB;
    if (modeA == 0) {
        l44 = l20;
        mStartLookat = l38;
    }
    // Each result is stored at once, as in retail.
    mStartRot.x = l44.getPitch();
    mStartRot.y = l44.getYaw();
    mStartRot.z = 0.0f;
    mEndRot.x = l20.getPitch();
    mEndRot.y = l20.getYaw();
    mEndRot.z = 0.0f;
    mStartDistance = l44.length();
    mEndDistance = l20.length();
    mStartFov = dist;
    VecMath_NormalizeInPlace(&l44);
    VecMath_NormalizeInPlace(&l20);
    f32 dot = ml::CVec3::dot(l44, l20);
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
        denom = static_cast<f32>(modeB); // s32->f32 idiom emits retail xoris path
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
    this->setFlag(0x800, 1);
}
// Dead-stripped from retail: `CMat34 * CVec3` and CScnItemCamera::getLocalMtx stand here, before
// their first surviving callers. name-guess: a point of camera space in the world.
ml::CVec3 cf::CfCamFollow::localToWorld(const ml::CVec3& pos) {
    return mScnCamera->getLocalMtx() * pos;
}
// cfCam_padAbsent: remote-pad availability query; forwards the controller id to
// the pad-state check and returns whether it reported "not present" (== 0).
bool cf::CfCam::isModeOff() {
    return testFlag(3) == 0;
}
int cf::CfCam::testFlag100() { return testFlag(0x100); }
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
    this->setFlag(8, inst->mCameraDirY != 0);
    this->setFlag(4, inst->mCameraDirX != 0);
    this->setFlag(0x40000, inst->mCameraSlope == 0);
    if (inst->mCameraSlope == 0) {
        mPitchOffset = 0.0f;
        mPitchOffsetRate = 0.0f;
    }
    if (cfCamInitGate == 0) {
        cfCam_loadTuneTbl();
        cfCam_loadZoomSpeed();
        if ((unsigned int)inst->mCameraHeight != (unsigned int)cfCamHeightType) {
            cfCam_reloadDefaults(inst->mCameraHeight, 1);
        }
    }
}
// Copy the movement state of the target (falling, climbing, swimming and so on) into the follow flags and keep
// the move timer.
void cf::CfCamFollow::syncCamFlags(cf::CfObjectMove* arg) {
    // CfT_PlayRateGet is declared with its real float return in CfTFile.hpp.
    cf::CfObjectMove* obj = getMoveObject(arg);
    int flag;
    int magFlag;
    cf::CActParamAnimGame* x;
    cf::CfObjectActor* a = MapFx_ResolveOwner(obj);
    if (a != 0) {
        flag = a->hasActorStatus(4);
    } else {
        flag = 0;
    }
    setFollowFlag(0x10, flag);
    if (obj != 0 && obj->getAnimTarget() != 0) {
        x = obj->getAnimTarget();
        if (x->isOnJumpGimmick() != 0) {
            if (this->testFollowFlag(1) == 0) {
                mShakeDelay = 1e+01f;
            }
        }
        this->testFollowFlag(0x10000);
        setFollowFlag(8, x->isOnVolume());
        setFollowFlag(1, x->isOnJumpGimmick());
        setFollowFlag(2, x->hasMoveFlag(0x40000));
        setFollowFlag(4, x->hasMoveFlag(0x20000));
        setFollowFlag(0x80, testAnimMoveBit(x));
        setFollowFlag(0x40, x->isInWater());
        setFollowFlag(0x200, x->hasHitWall());
        setFollowFlag(0x20, x->getBit23_4EC());
        setFollowFlag(0x8000, x->hasMoveFlag(0x400000));
        setFollowFlag(0x10000, x->hasMoveFlag(0x40000000));
        magFlag = mSourceMove.length() < 0.01f;
        setFollowFlag(0x100, magFlag);
        if (magFlag != 0) {
            mMoveTimer -= CfT_PlayRateGet();
            if (mMoveTimer <= 0.0f) {
                mMoveTimer = 0.0f;
            }
        } else {
            mMoveTimer = 5.0f;
        }
        setFollowFlag(0x80000, mMoveTimer > 0.0f);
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
            f32 d8c = x->getSwimDepth();
            if (x->getWaterDepth() - d8c >= -0.6f) {
                nearEdge = 1;
            }
        }
        setFollowFlag(0x40000, nearEdge);
        setFollowFlag(0x100000, x->isPushedByObject());
    }
}
// cfCam_artsGateClr: follow-target arts-state gate. Resolves the actor state via
// MapFx_ResolveOwner, requires the CfGameManager gate, and returns true only when
// NONE of the 3/4/1 state flags and ALL... i.e. the 8 flag probe reports clear.
int cfCam_artsGateClr(cf::CfObject* obj) {
    cf::CfObjectActor* a = MapFx_ResolveOwner(obj);
    if (a == 0) {
        return 0;
    }
    if (cf::CfGameManager::isInBattle() == 0) {
        return 0;
    }
    if (a->hasActorStatus(3) != 0) {
        return 0;
    }
    if (a->hasActorStatus(4) != 0) {
        return 0;
    }
    if (a->hasActorStatus(1) != 0) {
        return 0;
    }
    return a->hasActorStatus(8) == 0;
}
// With the target camera option on, raise mLiftOffset by the size of the enemy selected in battle; otherwise let it
// fade.
void cf::CfCamFollow::updateLiftOffset(ml::CVec3* arg) {
    (void)arg;
    cf::CfObjectActor* target = 0;
    // Retail reads the member again at each probe.
    if (mTargetObj != 0) {
        if (mTargetObj->isPcKind() || mTargetObj->isEneKind()) {
            target = static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(mTargetObj));
        }
    }
    setFollowFlag(0x20000000, 0);
    const CGameOption* inst = CGameOption::getInstance();
    if (inst->mCameraTarget != 0) {
        // The probe takes the object the camera follows.
        if (cfCam_artsGateClr(getTarget()) != 0 &&
            target != 0 &&
            testResInfoFlag(0x80000) == 0 &&
            this->testFlag(0x20000) == 0 &&
            Selector_GetInstance() != 0) {
            cf::CfObject* sel = findObjectById(Selector_GetInstance()->getPrimaryResult());
            if (sel != 0) {
                ml::CVec3 offset;
                offset.setZero();
                cf::CfObjectActor* actor = MapFx_ResolveOwner(sel);
                if (actor != 0) {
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
                    if (actor->testKindBit27()) {
                        offset.y += 0.5f;
                    }
                    setFollowFlag(0x20000000, flag);
                }
                ml::CVec3 next = mLiftOffset + ((offset - mLiftOffset) * 0.3f);
                mLiftOffset = next;
            }
        }
    }
    if (this->testFlag(0x400000) == 0) {
        mLiftOffset *= 0.8f;
        f32 lenSq = mLiftOffset.lenSq();
        if (lenSq < 0.0001f) {
            mLiftOffset.setZero();
        }
        setFollowFlag(0x10000000, 0);
    }
}
// Pitch and yaw that look at the target from behind: fixed pitch, yaw from the look-at source. flag == 0 gives
// the yaw relative to the current one.
void cf::CfCamFollow::updateHead(const ml::CVec3* arg2, float* out1,
                   float* out2, int flag, float dist) {
    ml::CVec3 tmp1 = *arg2 - mEye;
    ml::CVec3 tmp2 = *arg2 - mLookatSrc;
    *out1 = ml::math::atan2Rad(8.0f * ml::math::sin(cfCamHeadPitch), dist);
    if (flag != 0) {
        *out2 = ml::pi + tmp2.getYaw();
    } else {
        f32 yaw1 = tmp1.getYaw();
        *out2 = ml::pi + (tmp2.getYaw() - yaw1);
    }
    *out2 += cfCamHeadYawOfs;
    *out2 = wrapAnglePi(*out2);
}
// Same with the saved pitch. dist is unused; both callers pass one, as they do to updateHead.
void cf::CfCamFollow::updateYaw(const ml::CVec3* arg2, float* out1,
                   float* out2, int flag, float dist) {
    ml::CVec3 v2 = *arg2 - mEye;
    ml::CVec3 v1 = *arg2 - mLookatSrc;
    *out1 = mSavedPitch;
    if (flag != 0) {
        *out2 = ml::pi + v1.getYaw();
    } else {
        *out2 = ml::pi + (v1.getYaw() -
                                   v2.getYaw());
    }
    *out2 = wrapAnglePi(*out2);
}
// Start or keep the target lock when the camera option asks for it: save pitch and distance, note the pitch
// to return to. Returns whether the option is on.
int cf::CfCamFollow::updateTargetLock(float val) {
    const CGameOption* inst = CGameOption::getInstance();
    if (inst->mCameraTarget != 0) {
        if (this->testFlag(0x4000) == 0) {
            this->setFlag(0x4000, 1);
            if (this->testFlag(0x800000) != 0) {
                this->clearFlag(0x800000);
            }
            // The result is not used in retail.
            this->testFollowFlag(0x200000);
            if (this->testFlag(0x8000) != 0) {
                this->clearFlag(0x8000);
            }
            if (mPitchReturnCount == 0) {
                mSavedPitch = mAngles.x;
                mSavedDistance = mDistance;
            }
            mPitchReturnCount = 8;
        }
        if (this->testFlag(0x400000) == 0) {
            if (this->testFollowFlag(0x20000000) != 0) {
                this->setFlag(0x400000, 1);
                mAimPitch = val;
                mPitchReturnCount = 8;
            }
        } else if (this->testFollowFlag(0x20000000) == 0) {
            this->clearFlag(0x400000);
        }
    }
    return inst->mCameraTarget != 0 ? 1 : 0;
}
// Copy the state of the active follow camera into `state`, or into the shared backup when it is null.
void cf::CfCamFollow::copySavedState(CfCamSaveState* state) {
    CfCamSaveState* dst = state;
    if (state == 0) {
        dst = &cfCamStateBackupBuffer;
    }
    CfCamEventManager* mgr = CfCamEventManager::getInstance();
    if (mgr == 0) {
        return;
    }
    cf::CfCamFollow* src = static_cast<cf::CfCamFollow*>(mgr->getActiveCam());
    if (src == 0) {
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
    src->setFollowFlag(0x200000, 1);
}
// Copy `state`, or the shared backup when it is null, into the active follow camera.
void cf::CfCamFollow::pushStateToActive(CfCamSaveState* state) {
    CfCamSaveState* src = state;
    if (state == 0) {
        src = &cfCamStateBackupBuffer;
    }
    CfCamEventManager* mgr = CfCamEventManager::getInstance();
    if (mgr == 0) {
        return;
    }
    cf::CfCamFollow* dst = static_cast<cf::CfCamFollow*>(mgr->getActiveCam());
    if (dst == 0) {
        return;
    }
    if (dst->testFollowFlag(0x200000) == 0) {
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
    dst->clearFollowFlag(0x200000);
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

    if (this->testFlag(0x4000000) != 0) {
        if (CamEvtIsBattleType() == 0) {
            this->nopVirtFloat(mFov);
        }
        return;
    }
    CScn* scene = CfRes_getScene();
    if (scene != 0 && scene->getFrameDelta() == 0.0f) {
        // Time stands still: only hand the last state to the scene camera.
        applyToCamera(mSmoothEye, mCamLookat + mLiftOffset, 1, cfCamFov,
                      0.0f);
        return;
    }
    if (cf::CfGameManager::getE28Bit24() != 0) {
        return;
    }
    clearFollowFlag(0x8000000);
    syncSelFlags();
    updateMotionPos();
    if (mTargetObj != 0 && mTargetObj->isPcKind() == 0) {
        mTargetObj->isEneKind();
    }

    ml::CVec3 pos;
    ml::CVec3 source = getFollowSrc();
    // Both subtractions use the same operands, as in retail.
    ml::CVec3 toSource = source - mLastSource;
    f32 histDist = mGroundNormalY;
    mSourceMove = source - mLastSource;
    if (mSourceMove.isErr()) {
        mSourceMove.setZero();
    }

    cf::CfObjectMove* talkSrc = getMoveObject(mTargetObj);
    syncCamFlags(talkSrc);
    int falling = this->testFollowFlag(0x10) != 0 ? toSource.y < -0.17f : 0;
    if (this->testFlag(0x800) != 0) {
        runTransition();
        return;
    }
    if (talkSrc != 0 && talkSrc->getAnimTarget() != 0) {
        cf::CActParamAnimGame* anim = talkSrc->getAnimTarget();
        histDist = testAnimMoveBit(anim) != 0 ? ml::math::abs(anim->getFloorNormal()->y) : mGroundNormalY;
    }

    blendCamHistory(histDist, &pos, &source, this->testFollowFlag(0x10));
    readPadInput(&pos, &yawInput, &pitchInput);
    mEyeDistance = mDistance + mDistanceLag;
    mEye = buildOffset(pos, mAngles, mEyeDistance);
    syncFollowSnapshot(&pos, &source);
    updateLiftOffset(&pos);

    if (cfCam_artsGateClr(getTarget()) != 0 || this->testFlag(0x10) != 0 ||
        this->testFlag(0x400000) != 0 || this->testFollowFlag(0x20000000) != 0) {
        // Heading driven by the target.
        if (this->getFlagBit9() == 0) {
            if (this->testFollowFlag(0x20000000) != 0) {
                this->updateHead(&pos, &yawStep, &headingStep, 0, mDistance);
            } else {
                this->updateYaw(&pos, &yawStep, &headingStep, 0, mDistance);
            }
            updateTargetLock(yawStep);
            if (this->testFlag(0x10) != 0) {
                mAimYaw = headingStep;
            }
        }
    } else {
        // Back to free control once the target no longer holds the camera.
        int release = 1;
        if (this->testFlag(0x404000) != 0 && cfCam_artsGateClr(getTarget()) != 0) {
            release = 0;
        }
        if (release) {
            if (this->testFlag(0x404000) != 0) {
                if (this->testFlag(0x800000) == 0 && this->testFollowFlag(0x200000) != 0) {
                    clearFollowFlag(0x200000);
                }
                this->setFlag(0x800000, 1);
            }
            this->clearFlag(0x404000);
        }
    }

    if (this->testFlag(0x10) == 0) {
        mAimYaw = 0.0f;
    }
    runTurn(&pos);
    trackSlope(&pos);
    cf::CfGameManager::isGlobalCamFlagSet(0x200);
    if (this->testFlag(0x1000000) != 0) {
        this->isClassicPad();
        if (camPadLngHld11(this) != 0 && this->testFollowFlag(0x200000) == 0) {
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

    if (this->testFlag(0x404000) == 0) {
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
    f32 delta;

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
        if (this->isModeOff() || this->testFlag100() ||
            this->testFollowFlag(0x100000)) {
            if (mTrackCount < (int)cfCamTrackFrames) {
                mTrackCount++;
            }
        } else {
            if (mTrackCount > 0) {
                mTrackCount--;
            }
        }
        // Retail computes the counter and the cap again at every use.

        f32 scaleDist = 1.0f; // 1.0f
        if (cfCamFlattenHistory != 0 && this->testFollowFlag(0x80)) {
            // When the direction to the target differs too much from the camera's and from the last sample, the
            // whole history moves to the target's x and z.
            ml::CVec3 dirA = mBlendLookat - mSmoothEye;
            ml::CVec3 dirB = *target - mSmoothEye;
            dirA.y = 0.0f;
            dirB.y = 0.0f;
            VecMath_NormalizeInPlace(&dirA);
            VecMath_NormalizeInPlace(&dirB);
            ml::CVec3* hist = &mHistory[mHistoryIndex];
            ml::CVec3 histV(*hist);
            ml::CVec3 dirC = histV - mSmoothEye;
            dirC.y = 0.0f;
            VecMath_NormalizeInPlace(&dirC);
            f32 dotA = ml::CVec3::dot(dirA, dirB);
            f32 dotB = ml::CVec3::dot(dirA, dirC);
            delta = dotA - dotB;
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
        int shortBlend = this->testFollowFlag(0x40);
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

        if (mTargetObj != 0 && mag18c < 0.001f && flag == 0) {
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
        if (this->testFollowFlag(0x8000000)) {
            w = 0.7f;
        }
        if (this->testFollowFlag(8)) {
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
        } else if (this->isModeOff() || this->testFlag100() ||
                   this->testFollowFlag(0x100000)) {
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
int cf::CfCamFollow::readPadInput(ml::CVec3* arg, float* out1, float* out2) {
    *out1 = 0.0f;
    *out2 = 0.0f;
    bool busy;
    int uiBusy;
    int result = 0;
    if (this->testFlag(0x20000) == 0 &&
        CamEvtIsFollowType() == 0) {
        return 0;
    }
    CPad* sub = getActivePad();
    this->clearFlag(0x1000000);
    if (sub->mConnected != 0) {
        result = this->isModeOff();
        if (result != 0) {
            this->setFlag(0x1000000, 1);
        } else {
            this->clearFlag(0x1000000);
        }
        if (this->testFlag100() == 0) {
            if (this->testFlag(1) == 0) {
                if (camPadIsHeld1(this) != 0) {
                    *out1 = this->testFlag(4) != 0
                                ? -1.0f
                                : 1.0f;
                } else if (camPadIsHeld0(this) != 0) {
                    *out1 = this->testFlag(4) != 0
                                ? 1.0f
                                : -1.0f;
                }
                if (this->isClassicPad() != 0) {
                    *out1 *= ml::math::abs(sub->mRStickXRaw);
                }
            }
            if (this->testFlag(2) == 0) {
                if (camPadIsHeld2(this) != 0) {
                    *out2 = this->testFlag(8) != 0
                                ? 1.0f
                                : -1.0f;
                } else if (camPadIsHeld3(this) != 0) {
                    *out2 = this->testFlag(8) != 0
                                ? -1.0f
                                : 1.0f;
                }
                if (this->isClassicPad() != 0) {
                    *out2 *= ml::math::abs(sub->mRStickYRaw);
                }
            }
        }
        busy = ((int)cf::CfGameManager::testGlobalE24() | cf::CfGameManager::getE24Bit22() |
                     cf::CfGameManager::getE28Bit24()) != 0;
        uiBusy = 1;
        if (CMenuBattleCommu::isActive() == 0 && GetZealObjPtr() == 0) {
            uiBusy = 0;
        }
        if (this->testFlag(0x400) == 0 && !busy &&
            uiBusy == 0) {
            if (camPadPress12(this) != 0 && this->getFlagBit9() == 0 &&
                this->testFlag(0x800) == 0) {
                mZoomWait = 15;
                mCollideTimer = 0.0f;
                this->setFlag(0x8000, 1);
                int dca0 = cfCam_artsGateClr(getTarget());
                if (dca0 != 0) {
                    if (this->testFlag(0x10) == 0) {
                        this->setFlag(0x10, 1);
                    }
                }
                startTurn(arg, 1, 1, 1, 1, 0);
                if (dca0 != 0 &&
                    this->testFlag(0x10) != 0) {
                    this->clearFlag(0x10);
                }
            }
        }
        busy = ((int)cf::CfGameManager::isGlobalCamFlagSet(0xABA40000) | cf::CfGameManager::getE24Bit22() |
                cf::CfGameManager::getE28Bit24()) != 0;
        if (this->testFlag(0xC10) == 0 && uiBusy == 0) {
            if (mZoomWait != 0) {
                mZoomWait -= 1;
            } else if (!busy) {
                if (cf::CfGameManager::isSceneActive() == 0) {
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
// Act on the requests other code left in the flags: 0x40 jumps to the target, 0x20, 0x10000000 and 0x20000000 start
// a turn.
void cf::CfCamFollow::syncFollowSnapshot(ml::CVec3* arg, const ml::CVec3* srcPos) {
    int bit1000;
    int bit2000;
    if (this->testFlag(0x40) != 0 &&
        mTargetObj != 0) {
        this->setFlag(0x20, 1);
        this->clearFlag(0x40);
        *arg = mCamLookat = mBlendLookat = mLastAim = mLastSource = *srcPos;
        f32 scale = mTargetObj->getRotY();
        ml::CVec3 v(cfCamFollowRelativePos.x, scale, 0.0f);
        updateFollowPos(&v, cfCamDefaultDistance);
    }
    if (this->testFlag(0x2000) != 0) {
        this->setFlag(0x20, 1);
        this->clearFlag(0x2000);
        unk252 = 0;
    }
    if (this->testFlag(0x20) != 0 &&
        this->testFlag(0x404000) == 0 &&
        mPitchReturnCount > 0) {
        this->clearFlag(0x20);
    }
    if (this->testFlag(0x30000020) != 0) {
        bit1000 = this->testFlag(0x10000000);
        bit2000 = this->testFlag(0x20000000);
        this->clearFlag(0x30000020);
        mCollideTimer = 0.0f;
        if (this->getFlagBit9() == 0 &&
            this->testFlag(0x800) == 0) {
            if (bit1000 != 0) {
                startTurn(arg, 1, 1, 1, 1, 0);
            } else if (bit2000 != 0) {
                startTurn(arg, 1, 0, 0, 0, 0);
            } else {
                startTurn(arg, 0, 0, 0, 1, 0);
            }
        }
    }
}
// Keep the yaw within 65 degrees of the target's back while flag 0x400 is set. Returns whether it changed.
// The constants are written out at each use, as in retail.
int cf::CfCamFollow::clampHeading(float* angle) {
    int result = 0;
    if (this->testFollowFlag(0x400) != 0 && mTargetObj != 0) {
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
void cf::CfCamFollow::updateCamYaw(const ml::CVec3* arg, float input) {
    f32 lim;
    if (input) {
        f32 scale;
        if (this->testFollowFlag(0x100) != 0) {
            scale = 1.3f * cfCamYawAccel;
        } else {
            scale = cfCamYawAccel;
        }
        // Assigned inside the branch, as in retail.
        lim = 1.0f;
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
        ml::CVec3 l10 = mEye - *arg;
        f32 pitch;
        f32 mag0 = mEyeDistance;
        f32 camY = mAngles.x;
        f32 yaw = l10.getYaw();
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
        mEye.x = mag * sn + arg->x;
        mEye.z = mag * ml::math::cos(angle) + arg->z;
        mAngles.y = angle;
    }
}
// Range of the pitch. Some movement states of the target have a smaller one.
void cf::CfCamFollow::getPitchRange(float* outA, float* outB) {
    *outB = cfCamMaxPitch;
    *outA = cfCamMinPitch;
    f32 d = 1e+01f;
    if (this->testFollowFlag(0x40) != 0) {
        *outA = ml::math::degToRad(-d);
    } else if (this->testFollowFlag(0x20000) != 0) {
        *outA = ml::math::degToRad(-d);
    } else if (this->testFollowFlag(0x40000) != 0) {
        *outA = ml::math::degToRad(-d);
    } else if (this->testFollowFlag(0x400) != 0) {
        *outA = ml::math::degToRad(-4e+01f);
    }
}
// CfCamFollow::updateCamPitch: follow-heading update. Decays mPitchInput from the stick input,
// nudges mPitchOffset toward 0, then blends mAngles (heading) toward the target
// with event/pad-flag overrides and writes the blended vec via CfCamFollow::buildOffset.
void cf::CfCamFollow::updateCamPitch(const ml::CVec3* dir, float input) {
    if (this->testFlag(0x800000) != 0) {
        input = 0.0f;
    }
    if (input) {
        // decay rate, doubled under the 0x100 state flag
        f32 rate;
        if (this->testFollowFlag(0x100) != 0) {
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
            if (this->testFlag(0x10000) != 0 || this->mPitchOffset >= 2e+01f) {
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
    if (this->testFlag(0x400000) != 0 && this->testFollowFlag(0x200000) == 0) {
        snap = 1;
    }

    if (ml::math::abs(mPitchInput) > ml::epsilon) {
        pitch = wrapAnglePi(pitch);
        f32 delta = mPitchInput * cfCamPitchSpeed;
        if (this->testFollowFlag(0x4000) != 0 && this->testFollowFlag(0x40) != 0) {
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

    if (this->testFollowFlag(0x200000) == 0) {
        if (snap) {
            mPitchReturnCount = 8;
            mAngles.x += 0.3f * (mAimPitch - mAngles.x);
        } else if (this->testFlag(0x4000) != 0) {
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
                    this->clearFlag(0x800000);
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
        f32 d;
        f32 sum;
        d = mHeightOfs;
        inc = 0.007f;
        cap = 0.3f;
        sum = d + inc;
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
// cfCam_accumOffset: builds a scaled offset from (src - dst) and accumulates it
// back into dst via the PS add kernel; when flag is set, src[1] is copied
// straight into dst[1] afterwards.
void cfCam_accumOffset(ml::CVec3* dst, const ml::CVec3* src, int flag, f32 scale) {
    ml::CVec3 tmp20 = (*src - *dst) * scale;
    *dst = tmp20 + *dst;
    if (flag != 0) {
        dst->y = src->y;
    }
}
// When the line from the eye to the aim hits something, stop the aim just before it. Returns whether it hit.
int cf::CfCamFollow::aimOnCollide(ml::CVec3* arg2, ml::CVec3* arg3) {
    int hit;
    ml::CVec3 tmp = *arg3 - *arg2;
    f32 lenSq = tmp.lenSq();
    if (lenSq > 9.0f || lenSq < 1e-5f) {
        return 0;
    }
    hit = ScnColi_QuerySegment(arg3, arg2, 0x4a03, 0, 0) != 0;
    if (hit != 0) {
        ml::CVec3 v1;
        ml::CVec3 v2;
        cfCam_seedProbeVec(&v1, &v2);
        tmp.normalizeSub();
        ml::CVec3 v3 = v2 * 0.1f;
        v1 += v3;
        *arg3 = v1;
    }
    return hit;
}
void cfCam_seedProbeVec(ml::CVec3* a, ml::CVec3* b) {
    ScnColi_CopyHitPos(a, 0);
    ScnColi_CopyHitNormal(b, 0);
}
// Move the smoothed eye toward the eye, faster or slower depending on the state, after ground and collision
// correction.
void cf::CfCamFollow::smoothEye(ml::CVec3* a, const ml::CVec3& b) {

    ml::CVec3 aim(b);
    clearFollowFlag(0x2000000);
    if (this->testFollowFlag(1) == 0 && mShakeId != 0 &&
        this->testFollowFlag(2) == 0) {
        CamEvtLookupStateVal(mShakeId);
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
        f32 rate;
        mCollideTimer = 30.0f;
        rate = 0.4f;
        if (reset != 0) {
            f32 aimLenSq;
            f32 eyeLenSq;
            
            aimLenSq = (*a - aim).lenSq();
            
            eyeLenSq = (eye - aim).lenSq();
            if ((this->testFollowFlag(0x40) != 0 ||
                 this->testFollowFlag(0x4000) != 0) &&
                a->y < eye.y) {
                if (cf::CfGameManager::getNullPtrC(8) != 0) {
                    CmText_VariadicNoop(0x80, 0x104, "water high wa:%.3f map:%.3f %.2f %.2f\n", eyeLenSq, aimLenSq,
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
            } else if (this->testFollowFlag(0x100) != 0) {
                if (len >= 5.0f) {
                    target = 0.4f;
                } else {
                    if ((this->testFollowFlag(0x40) != 0 &&
                         this->testFollowFlag(0x8000000) != 0) ||
                        this->testFollowFlag(0x4000) != 0) {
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
                this->testFollowFlag(0x4000000);
                target = 0.4f;
                mFollowRate += (target - mFollowRate) * 0.5f;
            }
            mFollowRate += (target - mFollowRate) * 0.2f;
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0x10, 0x198, "blend:%.2f l:%.2f", mFollowRate, len);
            }
            rate = mFollowRate;
        }
        if (this->testFollowFlag(8) != 0) {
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
        if (cf::CfGameManager::getNullPtrC(8) != 0) {
            CmText_VariadicNoop(0x10, 0x198, "water:%.2f y:%.3f", cfCamWaterBlend,
                                eye.y - mSmoothEye.y);
        }
        mSmoothEye = mSmoothEye + ((eye - mSmoothEye) * cfCamWaterBlend);
        *a = mSmoothEye;
    }
    mLastAim = aim;
    if (moved == 0) {
        f32 target = 0.4f;
        f32 step = 0.05f;
        if (this->testFollowFlag(0x100) == 0) {
            mCollideTimer = 0.0f;
            step = 0.1f;
        }
        if (mCollideTimer >= 30.0f) {
            mFollowRate = 0.1f;
        }
        if (this->testFollowFlag(1) != 0) {
            f32 frameRate = CfT_PlayRateGet();
            if (mShakeDelay > 0.0f) {
                mShakeDelay -= CfT_PlayRateGet();
                mFollowRate = 0.0f;
                if (mShakeDelay <= 0.0f) {
                    mShakeId = CamEvtForwardShakeFlag(&sCamShakeParamsA, 1);
                }
                return;
            }
            mShakeDelay = 0.0f;
            target = 0.4f;
        } else if (mShakeId != 0 && this->testFollowFlag(2) != 0) {
            target = 0.4f;
        } else if (this->testFollowFlag(0x10) != 0) {
            mCollideTimer = 0.0f;
            target = 1.0f;
            step = 0.5f;
        }
        if (mCollideTimer <= 0.0f) {
            mCollideTimer = 0.0f;
            mFollowRate += (target - mFollowRate) * step;
        } else {
            mCollideTimer -= CfT_PlayRateGet();
        }
        cfCam_accumOffset(&mSmoothEye, &mEye, this->testFollowFlag(8),
                          mFollowRate);
        if (cf::CfGameManager::getNullPtrC(8) != 0) {
            CmText_VariadicNoop(0x10, 0x198, "blend:%.2f %.1f", mFollowRate, mCollideTimer);
        }
    }
}
// Zoom by the two zoom buttons between 2 and 15. Zooming out stops at a wall.
void cf::CfCamFollow::updateZoom() {
    if (this->testFlag(0x800000) != 0) {
        return;
    }
    if (camPadBit4Reg(this) != 0) {
        f32 v = mDistance;
        f32 r = v - cfCamZoomSpeed;
        mDistance = r;
        if (r < 2.0f) {
            mDistance = 2.0f;
        }
    }
    if (camPadBit5Reg(this) != 0) {
        ml::CVec3 tmp1 = mSmoothEye - mBlendLookat;
        VecMath_NormalizeInPlace(&tmp1);
        ml::CVec3 tmp3 = mSmoothEye + (tmp1 * 1.0f);
        int hit = ScnColi_QuerySegment(&tmp3, &mSmoothEye, 0x44a03, 0, 0) != 0;
        if (hit != 0) {
            return;
        }
        f32 v = mDistance;
        f32 r = v + cfCamZoomSpeed;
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
        this->clearFlag(0x800);
    }
    f32 t = mProgress;

    // A full CMat33, as in retail's frame.
    ml::CMat33 stackD8;
    ml::CQuat stackC8;
    ml::CQuat stackB8;
    stackC8.setRotZXY(&mStartRot);
    stackC8.normalize();
    stackB8.setRotZXY(&mEndRot);
    stackB8.normalize();
    ml::CQuat stackA8 = ml::CQuat::slerp(stackC8, stackB8, t);
    stackA8.normalize();
    stackD8.setRotQuat(stackA8);

        f32 outA;
    f32 outB;
    f32 stack8;

    f32 blendDist = mProgress * (mEndDistance - mStartDistance) + mStartDistance;
    ml::CVec3 source = getFollowSrc();
    ml::CVec3 stack90 = (source - mStartLookat) * mProgress + mStartLookat;
    setFov(
        mProgress * (4e1f - mStartFov) + mStartFov);

    ml::CVec3 stack84;
    stack84 = stackD8 * ml::CVec3(0.0f, 0.0f, -blendDist);

    mEye.x = stack90.x - stack84.x;
    mEye.z = stack90.z - stack84.z;
    mEye.y = stack90.y + stack84.y;
    mAimYaw = 0.0f;
    mHeightOfs = 0.0f;
    this->testFlag(0x800);

    mEyeDistance = mDistance + mDistanceLag;
    stack8 = mStartRot.x - mEndRot.x;
    int big = ml::math::abs(stack8) > 0.01f;
    cfCam_dirToAngles(&stack90, &mEye,
                  &mAngles, big, 0, mEyeDistance);

    ml::CVec3 stack78(mAngles);
    getPitchRange(&outA, &outB);
    f32 sum = stack78.x + ml::math::degToRad(mPitchOffset);
    stack78.x = sum;
    if (sum > cfCamMaxPitch) {
        stack78.x = cfCamMaxPitch;
    } else if (sum < outA) {
        stack78.x = outA;
    }
    stack78.x = wrapAnglePi(stack78.x);

    mCamPos = mEye = buildOffset(stack90, stack78, mEyeDistance);
    resetHistory(&stack90);
    mBlendLookat = stack90;
    mCamLookat = stack90;
    mLastSource = stack90;
    mLastAim = stack90;
    mFollowRate = 0.1f;
    int hasUnk80 = 0;
    CScn* scene = CfRes_getScene();
    if (scene != NULL) {
        ml::CCol4 stack68(*scene->getFadeColor());
        if (stack68.a >= 0.9f) {
            hasUnk80 = 1;
        }
    }
    if (hasUnk80 == 0) {
        ml::CVec3 stack5C(mEye);
        smoothEye(&stack5C, stack90);
    } else {
        mSmoothEye = mEye;
    }
    applyToCamera(mSmoothEye, stack90 + mLiftOffset, 0, cfCamFov,
                  0.0f);
    cfCamFollowDistance = mDistance;
    cfCamFollowRelativePos.x = mAngles.x;
    cfCamFollowRelativePos.y = mAngles.y;
}
// One step of a turn: blends rotation and distance from start to end and lets the pitch offset fade.
void cf::CfCamFollow::runTurn(ml::CVec3* arg2) {
    if (this->getFlagBit9() != 0) {
        mProgress += mProgressStep;
        if (mProgress >= 1.0f) {
            mProgress = 1.0f;
            if (this->testFlag(0x8000) != 0) {
                this->clearFlag(0x8000);
            }
        }
    }
    if (this->testFlag(0x400) != 0) {
        mDistance = (1.0f - mProgress) * mDistanceDiff + mEndDistance;
        if (mProgress >= 1.0f) {
            this->clearFlag(0x400);
            mDistance = mEndDistance;
        }
    }
    if (this->getFlagBit12() != 0) {
        if (this->testFollowFlag(0x1000) != 0) {
            mPitchOffset *= 0.8f;
        } else if (ml::math::abs(mPitchOffset) > 0.05f) {
            mPitchOffset *= 0.75f;
        } else {
            mPitchOffset *= 0.4f;
        }
        if (ml::math::abs(mPitchOffset) < ml::epsilon) {
            mPitchOffset = 0.0f;
            this->clearFlag(0x1000);
        }
    }
    if (this->getFlagBit9() != 0) {
        if (mProgress >= 1.0f) {
            this->clearFlagBits1200();
        }
        f32 stack8;
        f32 t = mProgress;
        f32 relSpan = mDistance + mDistanceLag;
        ml::CMat33 stack70;
        ml::CQuat stack60;
        ml::CQuat stack50;
        stack60.setRotZXY(&mStartRot);
        stack60.normalize();
        stack50.setRotZXY(&mEndRot);
        stack50.normalize();
        ml::CQuat stack40 = ml::CQuat::slerp(stack60, stack50, t);
        stack40.normalize();
        stack70.setRotQuat(stack40);
        ml::CVec3 stack30;
        stack30 = stack70 * ml::CVec3(0.0f, 0.0f, -relSpan);
        mEye.x = arg2->x - stack30.x;
        mEye.z = arg2->z - stack30.z;
        mEye.y = arg2->y + stack30.y;
        mAimYaw = 0.0f;
        mEyeDistance = relSpan;
        stack8 = mStartRot.x - mEndRot.x;
        int flag = ml::math::abs(stack8) > 0.01f;
        // The last argument is unused, but retail loads it.
        cfCam_dirToAngles(arg2, &mEye,
                      &mAngles, flag, 0,
                      mEyeDistance);
        mEye = buildOffset(*arg2, mAngles, mEyeDistance);
        f32 v = mProgress * (40.0f - mStartFov) + mStartFov;
        setFov(v);
    }
}
// Write position, look-at position and field of view into the scene camera.
void cf::CfCamFollow::applyToCamera(const ml::CVec3& src, const ml::CVec3& arg, int c, float f1, float f2) {
    mCamPos = src;
    mCamPos.y += mHeightOfs;
    cfCamFollowRelativePos.x = mAngles.x;
    cfCamFollowRelativePos.y = mAngles.y;
    if (this->getFlagBit31() != 0) {
        ScnCamPointAt(mScnCamera, mCamPos, arg, f2);
        mScnCamera->setFovY(f1);
    }
}
void cf::CfCamFollow::postUpdate() {}
void cf::CfCam::nopVirtFloat(float f) { (void)f; }
// Test the segment against the map and against the collision objects. The nearer hit goes into cfCamProbeVec
// and cfCamProbeNormal. Returns whether anything was hit.
int cfCam_probeCamPos(const ml::CVec3& arg1, const ml::CVec3& arg2, int arg3) {
    int ret = ScnColi_QuerySegment(&arg1, &arg2, arg3, 0, 0);
    int probe = (int)(((unsigned int)(-ret) | (unsigned int)ret) >> 31);
    if (probe != 0) {
        cfCam_seedProbeVec(&cfCamProbeVec,
                      &cfCamProbeNormal);
    }
    CTaskColiManager* coli = CTaskColiManager::getInstance();
    int r = ColiQuerySegment(coli, &arg1, &arg2, 5, nullptr);
    if (r != 0) {
        ml::CVec3 v1;
        ml::CVec3 v2;
        v1 = CTaskColiManager::getInstance()->getHitPos();
        v2 = CTaskColiManager::getInstance()->getHitNormal();
        if (probe != 0) {
            f32 f = ml::CVec3::distSq(arg1, cfCamProbeVec);
            if (ml::CVec3::distSq(arg1, v1) < f) {
                cfCamProbeVec = v1;
                cfCamProbeNormal = v2;
            }
        } else {
            cfCamProbeVec = v1;
            cfCamProbeNormal = v2;
        }
    }
    int result = 0;
    if (probe != 0 || r != 0) {
        result = 1;
    }
    return result;
}
int cfCam_probeKeepClosest(ml::CVec3* out, u32 probeArg, f32 lift, f32 rayArg) {
    bool probe = ScnColi_QueryVertical(out, lift, rayArg, probeArg, 0, 0) != 0;
    if (probe != 0) {
        cfCam_seedProbeVec(&cfCamProbeVec,
                      &cfCamProbeNormal);
    }
    ml::CVec3 tmp(*out);
    tmp.y += lift;
    CTaskColiManager* coli = CTaskColiManager::getInstance();
    int hit = ColiQuerySegment(coli, out, &tmp, 5, 0);
    if (hit != 0) {
        ml::CVec3 posA;
        ml::CVec3 posB;
        posA = CTaskColiManager::getInstance()->getHitPos();
        posB = CTaskColiManager::getInstance()->getHitNormal();
        if (probe != 0) {
            // keep the shared globals only when the new camera is closer
            f32 best = ml::CVec3::distSq(*out, cfCamProbeVec);
            f32 d = ml::CVec3::distSq(*out, posA);
            if (d < best) {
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
// cfCam_copyProbeHit: copy the two shared camera-relative position globals
// (cfCamProbeVec / &cfCamProbeNormal) into the caller's vectors.
void cfCam_copyProbeHit(ml::CVec3* a, ml::CVec3* b) {
    *a = cfCamProbeVec;
    *b = cfCamProbeNormal;
}
int cf::CfCamFollow::canAimFree() {
    int result = 0;
    if (this->testFlag(0x40000) == 0 && this->testFollowFlag(0x10000000) == 0) {
        result = 1;
    }
    return result;
}
// Move *out toward the ratio a * c asks for, in bands by its size, never beyond b.
void cfCam_scaleClamp(f32* out, double a, f32 b, f32 c) {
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
    int dropCount;
    int aiming;
    f32 speed;
    f32 blend;
    f32 slopeRate;
    ml::CVec3 dir;
    dir = mEye - *target;
    dir.y = 0.0f;
    f32 dist = VecMath_NormalizeRetMag(&dir);
    if (this->testFollowFlag(0x200000) != 0) {
        return false;
    }
    f32 horiz = mEyeDistance * ml::math::cos(mAngles.x);
    f32 distErr = dist - horiz;
    far = ml::math::abs(distErr) > 0.01f;
    clearFollowFlag(0x4000000);
    if (cf::CfGameManager::isGlobalCamFlagSet(0x200)) {
        return far;
    }

    bool manual = this->isModeOff() || this->testFlag100() ||
                  this->testFollowFlag(0x100000) != 0;
    if (manual) {
        if (mTargetObj != 0) {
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
        if (this->testFollowFlag(0x400) != 0 && this->testFollowFlag(0x800) == 0) {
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

    if (mTargetObj != 0) {
        ml::CVec3 vel(mSourceMove);
        VecMath_NormalizeRetMag(&vel);
        vel = mSourceMove;
        vel.y = 0.0f;
        f32 hspeed = VecMath_NormalizeRetMag(&vel);
        f32 facing = ml::CVec3::dot(vel, dir);

        cf::CActParamAnimGame* child = static_cast<cf::CfObjectMove*>(mTargetObj)->getAnimTarget();
        fallMode = 0;
        bool falling = child != 0 && child->hasFallenOff() != 0 && mSourceMove.y < 0.0f;
        if (falling && cf::CfGameManager::isSceneReadyForInput() != 0) {
            fallMode = 1;
        }

        blend = 0.09f;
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
        speed = VecMath_NormalizeRetMag(&vel);
        owner = MapFx_ResolveOwner(mTargetObj);
        cf::CfObjectActor* actor = owner;
        probeMode = 0;
        bool canProbe = owner != 0 && fallMode == 0 &&
                        owner->hasActorStatus(4) == 0 &&
                        canAimFree() != 0 && this->testFollowFlag(8) == 0 &&
                        this->testFollowFlag(0x400) == 0 &&
                        this->testFlag(0x1000000) == 0;
        if (canProbe && cf::CfGameManager::isSceneReadyForInput() != 0) {
            probeMode = 1;
        }
        bool timer = cf::CfGameManager::isInBattle();
        if (this->isModeOff()) {
            this->setFlag(0x100000, 1);
        } else if (speed >= 0.01f) {
            this->clearFlag(0x100000);
        }

        f32 slopeY = vel.y;
        missCount = 0;
        dropCount = 0;
        slopeRate = mSmoothNormalY;
        if (this->testFollowFlag(0x40) == 0 && this->testFollowFlag(0x80) != 0 &&
            cf::CfGameManager::isMapReady() != 0 && this->testFollowFlag(1) == 0 &&
            speed > 0.01f) {
            ml::CVec3* pt;
            int count;
            int lowIdx;
            int low2Idx;
            f32 low2;
            f32 low = 1.0f;
            low2 = low;
            lowIdx = 0;
            low2Idx = 0;
            ml::CVec3 probe = *actor->getPosVector() + ml::CVec3(0.0f, 1.1f, 0.0f);
            ml::CVec3 pts[4];
            pt = pts;
            count = 0;
            for (int i = 0; i < 4; i++) {
                probe.x += 0.8f * vel.x;
                probe.z += 0.8f * vel.z;
                if (cfCam_probeKeepClosest(&probe, 0x44A05, -5.0f, 0.0f) == 0) {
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
                VecMath_NormalizeRetMag(&slope);
                f32 w = 0.7f * low + 0.3f * low2;
                if (w < 0.96f) {
                    slopeRate = 0.8f * w + 0.2f * mSmoothNormalY;
                } else {
                    slopeRate = 0.4f * w + 0.6f * mSmoothNormalY;
                }
                slopeY = slope.y;
            }
        }

        if (this->testFollowFlag(0x40) == 0 && probeMode != 0 && !timer &&
            this->testFlag(0x100000) == 0 &&
            cf::CfGameManager::isMapReady() != 0 && cf::CfGameManager::getE24Bit6() == 0 &&
            !cf::CfGameManager::isSceneActive() && this->testFollowFlag(1) == 0 &&
            speed > 0.01f) {
            ml::CVec3 base(*actor->getPosVector());
            if (this->testFollowFlag(0x40000) != 0) {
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
                VecMath_NormalizeInPlace(&fwd);
            }
            ml::CVec3 unused;
            ml::CVec3 hitPos;
            ml::CVec3 hitAux;
            ml::CVec3 from;
            from = *actor->getPosVector() + fwd * 7.0f;
            bool blocked = false;
            f32 h = 0.4f;
            for (int i = 0; i < 8; i++) {
                ml::CVec3 up(0.0f, h, 0.0f);
                blocked |= cfCam_probeCamPos(*actor->getPosVector() + up, from + up, 0x44A05);
                h += 0.1f;
            }
            if (!blocked) {
                f32 dropLimit = ScnColi_slopeCos45;
                for (int i = 0; i < 8; i++) {
                    from = base;
                    base += fwd * 1.0f;
                    if (cfCam_probeCamPos(base + fwd, from, 0x4A05) != 0) {
                        break;
                    }
                    if (cfCam_probeKeepClosest(&base, 0x4A05, -5.0f, 0.0f) == 0) {
                        missCount++;
                        if (missCount >= 2) {
                            break;
                        }
                        continue;
                    }
                    cfCam_copyProbeHit(&hitPos, &hitAux);
                    if (hitAux.y < dropLimit) {
                        if (cfCam_probeCamPos(base + fwd * 10.0f, from, 0x4A05) != 0) {
                            break;
                        }
                    }
                    if (hitAux.y < dropLimit) {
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

        if (this->testFollowFlag(0x40000) != 0) {
            missCount = 0;
        }
        aiming = this->testFollowFlag(0x400);
        f32 pitchOfs = ml::math::radToDeg(mAngles.x) - cfCamDefaultPitch;
        f32 pitch = pitchOfs + mPitchOffset;
        setFollowFlag(0x4000000, facing > 0.0f);
        f32 scale = 1.0f;
        if (mTargetObj != 0 && mTargetObj->getController() != 0) {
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
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0xC0, 0x70, "cliff adj:%d",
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
                this->setFlag(0x10000, 1);
                if (pitch < 35.0f) {
                    mPitchOffset += 1.0f;
                }
            }
        } else if (speed > 0.01f && (probeMode != 0 || aiming != 0)) {
            f32 decay = 0.25f;
            if (this->testFlag(0x10000) != 0) {
                decay *= 8.0f;
            }
            if (aiming != 0) {
                blend = 0.8f;
            } else {
                blend = cfCam_sineBlend(1, slopeRate);
            }
            if (!(this->testFollowFlag(0x200) != 0 && speed < 0.25f)) {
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
                    if (this->testFlag(0x10000) != 0 &&
                        ml::math::abs(mPitchOffset) <= ml::epsilon) {
                        this->clearFlag(0x10000);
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
                    bool settling = this->testFlag(0x10000) != 0 && mPitchOffset > cfCamSlopePitchDown;
                    bool canMove = blend >= 0.05f || this->testFlag(0x10000) != 0;
                    if (settling) {
                        if (mPitchOffset > 0.0f) {
                            mPitchOffset -= decay;
                            if (mPitchOffset <= cfCamSlopePitchDown) {
                                this->clearFlag(0x10000);
                            }
                        }
                    } else if (slopeY > 0.0f) {
                        f32 limit = cfCamSlopePitchUp * blend;
                        f32 rate = -slopeY;
                        rate = rate * gain;
                        rate = cfCamSlopePitchUp * rate;
                        cfCam_scaleClamp(&mPitchOffsetRate, -limit - pitch, scale * rate, scale);
                        f32 d = mPitchOffsetRate;
                        if (pitch > -limit && canMove) {
                            pitch += d;
                            mPitchOffset += d;
                            if (pitch < -limit) {
                                mPitchOffset = -limit - pitchOfs;
                                this->clearFlag(0x10000);
                            }
                        } else if (pitch < -limit && canMove && pitchOfs > -limit) {
                            pitch -= d;
                            mPitchOffset -= d;
                            if (pitch > -limit) {
                                mPitchOffset = -limit - pitchOfs;
                                this->clearFlag(0x10000);
                            }
                        }
                    } else if (slopeY < 0.0f) {
                        f32 limit = 1.2f * (cfCamSlopePitchDown * blend);
                        f32 rate = -slopeY;
                        rate = rate * gain;
                        rate = cfCamSlopePitchDown * rate;
                        cfCam_scaleClamp(&mPitchOffsetRate, limit - pitch, scale * rate, scale);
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
                                this->clearFlag(0x10000);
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
            if (canAimFree() != 0) {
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
            this->setFlag(0x10000, 1);
        }
    }
    return far;
}
// Eye position from the look-at position, the pitch and the distance. The yaw is that of the current eye.
ml::CVec3 cf::CfCamFollow::buildOffset(const ml::CVec3& dir, const ml::CVec3& angles, float f) {
    if (cf::CfGameManager::isGlobalCamFlagSet(0x200) != 0) {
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
    VecMath_NormalizeInPlace(&blend);
    ml::CVec3 res;
    res.x = blend.x * push + dir.x;
    res.z = blend.z * push + dir.z;
    res.y = dir.y + lift;
    return res;
}
// Keep the eye above the water surface. Returns whether it was lifted.
int cf::CfCamFollow::groundReset(ml::CVec3* arg2, ml::CVec3* arg3, ml::CVec3* arg4) {
    int result = 0;
    ml::CVec3 tmp(*arg2);
    tmp.y = tmp.y - sCamGroundProbeOffsetY;
    if (ScnColi_QuerySegment(arg3, &tmp, 0, 0x40000, 0) != 0) {
        ml::CVec3 v1;
        ml::CVec3 v2;
        cfCam_seedProbeVec(&v1, &v2);
        *arg4 = v1;
        arg4->y = arg4->y + sCamGroundProbeOffsetY;
        cfCamDebugVecA = *arg4;
        cfCamDebugVecB = v2;
        result = 1;
        if (cf::CfGameManager::getNullPtrC(8) != 0) {
            CmText_VariadicNoop(0x90, 0x120, "water");
        }
    } else {
        *arg4 = *arg2;
    }
    setFollowFlag(0x4000, result);
    return result;
}
// Keep the eye off the walls between it and the target, off collision objects and above the ground. Returns whether
// it was moved.
int cf::CfCamFollow::correctCamGround(ml::CVec3* arg2, ml::CVec3* out, ml::CVec3* pos, int reset) {

    int row; // debug text line
    this->clearFlag(0x80000);
    int result = 0;
    ml::CVec3 copyE0(*out);
    ml::CVec3 vD4;
    ml::CVec3 vC8;
    ml::CVec3 vBC(*out);
    int useBlend = 1;
    bool above = out->y - arg2->y > 0.0f;
    int allowSnap = 0;
    bool hit = ScnColi_QuerySegment(arg2, &copyE0, 0x4a03, 0, 0) != 0;

    if (hit) {
        cfCam_seedProbeVec(&vD4, &vC8);
        ScnColi_QuerySegment(arg2, &copyE0, 0x4a03, 0, 1);
        ScnColi_GetHitCount(); // retail calls it once here and drops the result
        int i;
        for (i = 0, row = 0x80; i < ScnColi_GetHitCount(); row += 0x10, i++) {
            ml::CVec3* pos = ScnColi_GetHitPos(i);
            ml::CVec3* info = ScnColi_GetHitNormal(i);
            if (above && info->y < -0.9f) {
                useBlend = 0;
            }
            
            f32 distA = (*pos - *arg2).length();
            
            f32 distB = (*pos - copyE0).length();
            if (cf::CfGameManager::getNullPtrC(8) != 0) {
                CmText_VariadicNoop(0x30, row, "[%.2f %.2f %.2f] [%.2f %.2f %.2f] l:%.3f %.3f", pos->x,
                              pos->y, pos->z, info->x, info->y, info->z, distA,
                              distB);
            }
        }
    }

    if (hit && this->testFollowFlag(0x4040) != 0) {
        bool blocked = ScnColi_QuerySegment(arg2, &copyE0, 0x44a03, 0, 0) != 0;
        if (!blocked && mAngles.x >= 0.0f) {
            cf::CfObjectMove* actor = getMoveObject(mTargetObj);
            if (actor != 0 && actor->getAnimTarget() != 0) {
                actor->getAnimTarget()->getWaterDepth();
            }
            if (out->y > vD4.y + cfCamWallMargin || this->testFollowFlag(0x10002) == 0) {
                hit = false;
            }
        }
    }

    if (hit) {
        vBC = vD4 + vC8 * cfCamWallMargin;
    }

    CTaskColiManager* coli = CTaskColiManager::getInstance();
    int enumRet = ColiQuerySegment(coli, arg2, &vBC, 5, 0);
    f32 scale = cfCamWallMargin;
    if (hit || enumRet != 0) {
        if (enumRet != 0) {
            vD4 = CTaskColiManager::getInstance()->getHitPos();
            vC8 = CTaskColiManager::getInstance()->getHitNormal();
            useBlend = 1;
        }
        if (useBlend != 0) {
            *out = vD4 + vC8 * cfCamWallMargin;
        } else {
            // The hit is a ceiling: step back toward the target instead of along its normal.
            ml::CVec3 dirB0 = *arg2 - copyE0;
            VecMath_NormalizeInPlace(&dirB0);
            *out = vD4 + dirB0 * cfCamWallMargin;
        }
        result = 1;
        this->setFlag(0x80000, 1);
        if (this->testFollowFlag(0x100) != 0
            && this->testFollowFlag(0x4000) != 0) {
            allowSnap = 1;
        }
    }

    if (!hit || allowSnap != 0) {
        if (ScnColi_QuerySphere(out, 0x4a03, 0, 1, cfCamWallMargin) != 0) {
            ml::CVec3 snapA4;
            ml::CVec3 snap98;
            ScnColi_CopyHitPos(&snapA4, 0);
            ScnColi_CopyHitNormal(&snap98, 0);
            int ok = 1;
            if (this->testFollowFlag(0x40) == 0) {
                if (above && snap98.y < -0.999f) {
                    ok = 0;
                } else if (ScnColi_GetHitCount() >= 2
                           && ml::math::abs(snap98.x) >= 0.999f) {
                    ok = 0;
                }
            }
            if (ok != 0) {
                *out = snapA4 + (snap98 * scale);
                result = 1;
                if (cf::CfGameManager::getNullPtrC(8) != 0) {
                    CmText_VariadicNoop(0x10, 0x170, "WALL [%.2f %.2f %.2f]",
                                  snap98.x, snap98.y, snap98.z);
                }
            }
        }
    }

    // Final downward ground clamp: lower the out height when the probe
    // reports ground above it.
    f32 lift = cfCamWallMargin - 0.005f;
    if (ScnColi_QueryVertical(out, -lift, ScnColi_slopeCos45, 0x44a03, 0, 0) != 0) {
        ml::CVec3 clamp8C;
        ml::CVec3 clamp80;
        ScnColi_CopyHitPos(&clamp8C, 0);
        ScnColi_CopyHitNormal(&clamp80, 0);
        if (clamp80.y > 0.8f && clamp8C.y + lift > out->y) {
            out->y = clamp8C.y + lift;
        }
    }
    return result;
}
void cf::CfCamFollow::setLookatSrc(const ml::CVec3* src) {
    mLookatSrc = *src;
}
// Eye position from the look-at position, pitch and yaw, and the distance.
ml::CVec3 cf::CfCamFollow::offsetFromDir(const ml::CVec3& c, const ml::CVec3& d, float f) {
    ml::CVec3 tmp;
    f32 s = f * ml::math::cos(d.x);
    tmp.x = s * -ml::math::sin(d.y);
    tmp.z = s * -ml::math::cos(d.y);
    tmp.y = f * ml::math::sin(d.x);
    if (tmp.y >= 0.0f) {
        tmp.y *= 1.25f;
    } else if (cfCamTuneInitFlag != 0) {
        tmp.y = ml::math::sin(d.x) * 0.8f;
    } else {
        tmp.y *= cfCamLiftScale;
    }
    return c + tmp;
}
// Place the eye relative to an object (see cfCam_pickFollowAim for sel).
void cf::CfCamFollow::setPosOfs(cf::CfObject* src, ml::CVec3* pos, int sel) {
    if (src != 0) {
        ml::CVec3 aim = cfCam_pickFollowAim(src, *pos, sel);
        mSmoothEye = mEye = aim;
    }
}
// Take over the position of another follow camera.
void cf::CfCamFollow::copyCamState(cf::CfCam* src) {
    cf::CfCamFollow* state = dynamic_cast<cf::CfCamFollow*>(src);
    if (state != NULL) {
        mSmoothEye = state->mSmoothEye;
        mEye = state->mEye;
        mLastSource = state->mLastSource;
        mCamLookat = state->mCamLookat;
        mFov = state->mFov;
        mLookatSrc = state->mCamLookat;
    }
}
// Pitch and yaw from arg1 to arg2, undoing the height factors of buildOffset. The pitch is only written when flag2
// is set.
void cfCam_dirToAngles(const ml::CVec3* arg1, const ml::CVec3* arg2, ml::CVec3* out, int flag2, int flag3,
                   f32 heading) {
    // Unused: retail's callers load it, the function never reads it.
    (void)heading;
    ml::CVec3 tmp = *arg2 - *arg1;
    f32 len = tmp.getLengthXZ();
    out->y = tmp.getYaw();
    if (cfCamTuneInitFlag != 0) {
        if (flag2 != 0) {
            if (tmp.y >= 0.0f) {
                tmp.y *= 0.8f;
                out->x = ml::math::atan2Rad(tmp.y, len);
            } else {
                tmp.y *= cfCamLiftScaleInv;
                out->x = ml::math::atan2Rad(tmp.y, 1.0f);
            }
        }
    } else if (flag2 != 0) {
        if (flag3 != 0) {
            out->x = ml::math::atan2Rad(tmp.y, len);
        } else {
            tmp.y *= 0.8f;
            out->x = ml::math::atan2Rad(tmp.y, len);
        }
    }
}
// cfCam_applyBasis: build a follow-parameter vec3 - init a stack temp, scale it
// by the float arg via CMat33::setRotY, derive the follow offset with
// CMat33::operator*, then hand the result to CVec3::operator+.
ml::CVec3 cfCam_applyBasis(const ml::CVec3& b, const ml::CVec3& c, float f) {
    ml::CMat33 tmp1;
    tmp1.setRotY(f);
    ml::CVec3 tmp2 = tmp1 * c;
    return b + tmp2;
}
// Joint-name table (indexed by -sel in cfCam_pickFollowAim); the string
// literals land in .sdata2, the pointer table in .data.
const char* cfCamJointNamePtrTable[7] = {
    "", "JUhead", "JUhd_L", "JUhd_R", "JLhip", "JLft_L", "JLft_R",
};
// Position relative to an object: sel > 0 is an effect point, sel < 0 a joint of cfCamJointNamePtrTable,
// 0 the object itself or, for an empty offset, its movement node.
ml::CVec3 cfCam_pickFollowAim(cf::CfObject* src, const ml::CVec3& pos, int sel) {
    if (src != 0) {
        ml::CMat33 pad; // retail reserves this unused stack space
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
                if (p != 0) {
                    ml::CVec3 v = p->getTranslation();
                    cur = v;
                }
            }
        }
        return cfCam_applyBasis(cur, pos, src->getRotY());
    } else {
        return pos;
    }
}

// Transform two world positions into the space of the object.
void cf::CfObject::xformAimPairInv(ml::CVec3* dst1, ml::CVec3* dst2) {
    if (this == 0) {
        return;
    }
    ml::CMat34 mtx;
    mtx.setRotY(getRotY());
    mtx.replaceTranslation(*getPosVector());
    mtx.invertRigid();
    ml::CVec3 tmp1 = mtx * *dst1;
    *dst1 = tmp1;
    ml::CVec3 tmp2 = mtx * *dst2;
    *dst2 = tmp2;
}
// cfCam_posFromLookat: compute the base camera position for a direction camera.
// Builds a direction frame from `dir` (CMat33::setRotZXY), clamps the speed
// parameter against the .sdata threshold (floor: cfCamDefaultDistance), packs a
// (0, 0, speed) offset via the CVec3(x, y, z) ctor, transforms it into world space
// (CMat33::operator*) and adds it to the lookat point (CVec3::operator+).
ml::CVec3 cfCam_posFromLookat(const ml::CVec3& lookat, const ml::CVec3& dir, f32 speed) {
    ml::CMat33 dirFrame;
    dirFrame.setRotZXY(dir);

    // Clamp speed to its configured minimum.
    if (speed < cfCamMinDistance) {
        speed = cfCamDefaultDistance;
    }

    ml::CVec3 scaled = dirFrame * ml::CVec3(0.0f, 0.0f, speed);
    return lookat + scaled;
}
// cfCam_posMinusOff: like cfCam_posFromLookat, but subtracts the transformed offset
// from `pos` (out = pos - R*offset) instead of adding it to a lookat point.
ml::CVec3 cfCam_posMinusOff(const ml::CVec3& pos, const ml::CVec3& dir, f32 speed) {
    ml::CMat33 dirFrame;
    dirFrame.setRotZXY(dir);

    // Clamp speed to its configured minimum.
    if (speed < cfCamMinDistance) {
        speed = cfCamDefaultDistance;
    }

    ml::CVec3 scaled = dirFrame * ml::CVec3(0.0f, 0.0f, speed);
    return pos - scaled;
}
// cfCam_vecToAngles: direction vector from `from` to `to` (tmp = to - from); the
// tmp length is returned, and the caller's vec gets a pitch/yaw pair via the
// sin-wrapper ml::math::atan2Rad (the yaw negated).
float cfCam_vecToAngles(const ml::CVec3* from, const ml::CVec3* to, ml::CVec3* angles) {
    ml::CVec3 tmp = *to - *from;
    float dist = tmp.length();
    float r = VecMath_SafeSqrtF(tmp.x * tmp.x + tmp.z * tmp.z);
    angles->x = ml::math::atan2Rad(tmp.y, r);
    angles->y = -ml::math::atan2Rad(tmp.x, -tmp.z);
    return dist;
}
// The remote pad while flag 0x8000000 is set, otherwise the current pad.
CPad* cf::CfCamFollow::getActivePad() {
    if (this->testFlag(0x8000000) != 0) {
        return CDeviceRemotePad::getMainGCPad();
    }
    return cf::CfGameManager::getCurrentPad();
}
bool cf::CfCamFollow::isClassicPad() {
    return cf::CfGameManager::getCurrentPad()->mPadType == PAD_TYPE_CLASSIC;
}
// Whether a camera button is held: 0 to 3 turn and tilt, 4 and 5 zoom. The remote pad has other bits for the
// first four.
int cf::CfCamFollow::runCamAction(int id) {
    if (this->testFlag(0x8000000) != 0) {
        switch (id) {
        case 0:
            return getActivePad()->testHeld(0x20000);
        case 1:
            return getActivePad()->testHeld(0x40000);
        case 2:
            return getActivePad()->testHeld(0x80000);
        case 3:
            return getActivePad()->testHeld(0x100000);
        case 4:
            return getActivePad()->testHeld(0x10);
        case 5:
            return getActivePad()->testHeld(0x20);
        }
    } else {
        switch (id) {
        case 0:
            return getActivePad()->testHeld(0x1);
        case 1:
            return getActivePad()->testHeld(0x2);
        case 2:
            return getActivePad()->testHeld(0x4);
        case 3:
            return getActivePad()->testHeld(0x8);
        case 4:
            return getActivePad()->testHeld(0x10);
        case 5:
            return getActivePad()->testHeld(0x20);
        }
    }
    return 0;
}
cf::CfCamFollow* cf::CfCamFollow::create(cf::CfObject* target, CScnItemCamera* camera) {
    return new (CfRes_getHeapHandle()) CfCamFollow(target, camera);
}
#pragma dont_inline reset
