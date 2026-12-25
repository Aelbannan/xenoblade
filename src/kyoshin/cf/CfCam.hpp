#pragma once

#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/CamShake.hpp" // CamShakeParams
#include "kyoshin/menu/CMenuZeal.hpp"
#include <types.h>
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <monolib/math/CVec3.hpp>
#include <monolib/math/CMat33.hpp>
#include <monolib/math/CQuat.hpp>
#include <monolib/math/CCol4.hpp>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include <monolib/scn/CScnItemCamera.hpp>
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CfCamUtil.hpp"

class CScn;

// Tuning tables and shared camera state, defined in CfCam.cpp. The names are descriptive guesses.
extern float cfCamYawSpeeds[5];
extern float cfCamPitchSpeeds[5];
extern float cfCamZoomSpeeds[5];
extern float cfCamFollowDistance;
extern float cfCamFollowDistanceMirror;
extern ml::CVec3 cfCamFollowRelativePos;       // x: pitch, y: yaw
extern ml::CVec3 cfCamFollowRelativePosMirror; // only x is used
extern ml::CVec3 cfCamProbeVec;                // hit position of the last probe
extern ml::CVec3 cfCamProbeNormal;             // hit normal of the last probe
extern ml::CVec3 cfCamLookatOffset;
extern ml::CVec3 sCameraDefaults;              // default look-at offset
extern ml::CVec3 cfCamWaterPos;                // point of the water the eye was lifted from. name-guess
extern ml::CVec3 cfCamWaterNormal;             // its normal; both are only written
extern u8 cfCamInitGate;
extern CamShakeParams sCamShakeParamsA;
extern CamShakeParams sCamShakeParamsB;
extern CamShakeParams sCamShakeParamsC;
extern const char* cfCamJointNamePtrTable[7];
extern const char* sCamBdatTableNameTable[3];
extern cf::CfCamSaveState cfCamStateBackupBuffer;

f32 wrapAnglePi(f32 value); // wrap an angle into [-pi, pi) (CActParamAnim.cpp)

namespace cf {

// Scene camera rotation (weak; emitted at the end of CfCam.o).
inline ml::CVec3* CfCam::getDir() {
    return &mCamera->mTransform.mPrevRot;
}

} // namespace cf
