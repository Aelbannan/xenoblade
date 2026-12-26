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
extern ml::CVec3 cfCamFollowAngles;       // x: pitch, y: yaw
extern ml::CVec3 cfCamFollowAnglesMirror; // only x is used
extern ml::CVec3 cfCamHitPos;                // hit of the last camQuerySegment or camQueryVertical
extern ml::CVec3 cfCamHitNormal;             // its normal
extern ml::CVec3 cfCamLookatOffset;
extern ml::CVec3 cfCamDefaultLookatOffset;              // default look-at offset
extern ml::CVec3 cfCamWaterPos;                // point of the water the eye was lifted from. name-guess
extern ml::CVec3 cfCamWaterNormal;             // its normal; both are only written
extern u8 cfCamIgnoreOptions;
extern CamShakeParams sCamShakeParamsA;
extern CamShakeParams sCamShakeParamsB;
extern CamShakeParams sCamShakeParamsC;
extern const char* cfCamJointNames[7];
extern const char* cfCamHeightNames[3];
extern cf::CfCamSaveState cfCamSavedState;

f32 wrapAnglePi(f32 value); // wrap an angle into [-pi, pi) (CActParamAnim.cpp)

namespace cf {

// Scene camera rotation (weak; emitted at the end of CfCam.o).
inline ml::CVec3* CfCam::getDir() {
    return &mCamera->mTransform.mPrevRot;
}

} // namespace cf
