// A light of a realtime event.

#include <types.h>
#include <nw4r/math.h>
#include <revolution/MTX.h>
#include "kyoshin/realtimeevt/CREvtLight.hpp"
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/realtimeevt/CREvtCamera.hpp"
#include "include/kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/scn/CScn.hpp"  // CScn::mLgtCtrl (env-controller list owner)
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"  // CScn::mLgtCtrl owner
#include "libs/monolib/src/scn/IScnEnvCtl.hpp"             // env-light controller interface

cf::CREvtLight::CREvtLight(CREvtLightParam* param) : CREvtObj(TYPE_LIGHT) {
    field_14 = 0;
    mParam = param;
    mLightCtrl = nullptr;
}

cf::CREvtLight::~CREvtLight() {
    // No local for the old resource: it changes the exception table.
    if (mLightCtrl != nullptr) {
        CScnEnvLgtCtrlResList* mgr = gmScene->mLgtCtrl;
        mgr->removeController(mLightCtrl);
        mLightCtrl = nullptr;
        if (cf::CfGameManager::getMap() != nullptr) {
            if (cf::CfGameManager::getMap()->mEnvLgtCtrl != nullptr) {
                cf::CfGameManager::getMap()->mEnvLgtCtrl->setActive(1);
            }
        }
    }
}

// Takes the light file of a step; null for none. While there is one with "envLGT" of the camera set, the light of the
// map is off.
void cf::CREvtLight::setEventData(void* resource, const EvtSeqLightBind* bind) {
    if (mLightCtrl != nullptr) {
        CScnEnvLgtCtrlResList* mgr = gmScene->mLgtCtrl;
        mgr->removeController(mLightCtrl);
        mLightCtrl = nullptr;

        if (cf::CfGameManager::getMap() != nullptr) {
            if (cf::CfGameManager::getMap()->mEnvLgtCtrl != nullptr) {
                IScnEnvCtl* mapLight = cf::CfGameManager::getMap()->mEnvLgtCtrl;
                mapLight->setActive(1);
            }
        }
    }

    if (resource != nullptr) {
        CScnEnvLgtCtrlResList* mgr = gmScene->mLgtCtrl;
        mLightCtrl = mgr->createController(resource, 7);

        if (cf::CfGameManager::getMap() != nullptr) {
            if (cf::CfGameManager::getMap()->mEnvLgtCtrl != nullptr) {
                IScnEnvCtl* mapLight = cf::CfGameManager::getMap()->mEnvLgtCtrl;
                mapLight->setActive(CREvtCamera::hasNoEnvLight());
            }
        }
    }

    mBind = bind;
}

void cf::CREvtLight::updateFrame() {}

void cf::CREvtLight::start() {}

// Distance to the other object.
f32 cf::CfObject::getDistTo(cf::CfObject* target) {
    nw4r::math::VEC3* pos = *target->getPosVector();
    nw4r::math::VEC3 diff = *pos - *static_cast<nw4r::math::VEC3*>(mPos);
    nw4r::math::VEC3 mag;
    Vec* pMag = mag;
    pMag->x = diff.x;
    pMag->y = diff.y;
    pMag->z = diff.z;
    return PSVECMag(pMag);
}

// Where the other object is, by the angle from the way this one faces: front, side or back.
int cf::CfObject::getAngleState(cf::CfObject* target) {
    ml::CVec3* rawPos = target->getPosVector();
    nw4r::math::VEC3* pos = *rawPos;

    // From this object to the target.
    nw4r::math::VEC3 toTarget = *pos - *static_cast<nw4r::math::VEC3*>(mPos);
    Vec diff;
    diff.x = toTarget.x;
    diff.y = toTarget.y;
    diff.z = toTarget.z;

    f32 angle = nw4r::math::Atan2FIdx(diff.x, diff.z);

    f32 scaled = 0.024543693f * angle;
    f32 result = scaled - mRot.y;

    // Brings the angle back into the range.
    while (ml::pi <= result) {
        result -= ml::tau;
    }
    while (result < -ml::pi) {
        result += ml::tau;
    }

    f32 sideThreshold = 60.0f * ml::deg2rad;
    f32 backThreshold = 2.0f * sideThreshold;

    if (result > backThreshold) {
        return ANGLE_BACK;
    }
    if (result > sideThreshold) {
        return ANGLE_SIDE;
    }
    if (result < -backThreshold) {
        return ANGLE_BACK;
    }
    if (result < -sideThreshold) {
        return ANGLE_SIDE;
    }
    return ANGLE_FRONT;
}
