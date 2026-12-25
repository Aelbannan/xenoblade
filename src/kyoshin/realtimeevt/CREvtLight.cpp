// TU: kyoshin/realtimeevt/CREvtLight
// Class: cf::CREvtLight (inherits from cf::CREvtObj)
// Own vtable at 0x80533D90
// Total size: 0x24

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



// Resource globals / imports (C ABI from external TUs).

// Constructor: base CREvtObj(2) (light kind), then the light fields.
cf::CREvtLight::CREvtLight(CREvtLightParam* arg) : CREvtObj(2) {
    field_14 = 0;
    mParam = arg;
    mLightCtrl = nullptr;
}

// Destructor (vtable slot 0): releases the light resource and notifies the
// map-effect object; the CREvtObj base dtor and class operator delete
// (CREvtMem arena) follow implicitly.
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

// Replaces the light file; null takes it away.
void cf::CREvtLight::setResource(void* resource, const EvtSeqLightBind* bind) {
    // Release old resource
    if (mLightCtrl != nullptr) {
        CScnEnvLgtCtrlResList* mgr = gmScene->mLgtCtrl;
        mgr->removeController(mLightCtrl);
        mLightCtrl = nullptr;

        if (cf::CfGameManager::getMap() != nullptr) {
                if (cf::CfGameManager::getMap()->mEnvLgtCtrl != nullptr) {
                    IScnEnvCtl* fx = cf::CfGameManager::getMap()->mEnvLgtCtrl;
                    fx->setActive(1);
                }
            }
    }

    // Load new resource
    if (resource != nullptr) {
        CScnEnvLgtCtrlResList* mgr = gmScene->mLgtCtrl;
        mLightCtrl = mgr->createController(resource, 7);

        if (cf::CfGameManager::getMap() != nullptr) {
            if (cf::CfGameManager::getMap()->mEnvLgtCtrl != nullptr) {
                IScnEnvCtl* fx = cf::CfGameManager::getMap()->mEnvLgtCtrl;
                fx->setActive(CREvtCamera::hasNoEnvLight());
            }
        }
    }

    mBind = bind;
}

// updateFrame / start: empty overrides
void cf::CREvtLight::updateFrame() {}

void cf::CREvtLight::start() {}

// Distance to the other object.
f32 cf::CfObject::getDistTo(cf::CfObject* target) {
    nw4r::math::VEC3* pos = reinterpret_cast<nw4r::math::VEC3*>(target->getPosVector());
    nw4r::math::VEC3 diff = *pos - *reinterpret_cast<nw4r::math::VEC3*>(&mPos);
    nw4r::math::VEC3 mag;
    Vec* pMag = mag;
    pMag->x = diff.x;
    pMag->y = diff.y;
    pMag->z = diff.z;
    return PSVECMag(pMag);
}

// Where the other object is, by the angle from this one: 1, 2 or 4.
int cf::CfObject::getAngleState(cf::CfObject* target) {
    // Get target position via CfObject vtable slot 0xAC (getPosVector)
    ml::CVec3* rawPos = target->getPosVector();
    nw4r::math::VEC3* pos = reinterpret_cast<nw4r::math::VEC3*>(rawPos);

    // diff = targetPos - thisPos via VEC3::operator- (paired-single block),
    // then element-copied to a Vec for the angle computation below.
    nw4r::math::VEC3 tmp = *pos - *reinterpret_cast<nw4r::math::VEC3*>(&mPos);
    Vec diff;
    diff.x = tmp.x;
    diff.y = tmp.y;
    diff.z = tmp.z;

    // Compute angle using Atan2FIdx
    f32 angle = nw4r::math::Atan2FIdx(diff.x, diff.z);

    // Two statements, one expression changes the code.
    f32 scaled = 0.024543693f * angle;
    f32 result = scaled - mRot.y;

    // Brings the angle back into the range. Written with the constant first, the other way round changes the code.
    while (ml::pi <= result) {
        result -= ml::tau;
    }
    while (result < -ml::pi) {
        result += ml::tau;
    }

    // Check thresholds
    f32 threshold = 60.0f * ml::deg2rad;
    f32 halfThreshold = 2.0f * threshold;

    if (result > halfThreshold) {
        return 2;
    }
    if (result > threshold) {
        return 4;
    }
    if (result < -halfThreshold) {
        return 2;
    }
    if (result < -threshold) {
        return 4;
    }
    return 1;
}
