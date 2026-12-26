#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/plugin/pluginGame.hpp"
#include <types.h>
#include "kyoshin/CamShake.hpp" // CamShakeParams
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/plugin/pluginCam.hpp"
#include "monolib/vm/yvm2.h"
#include "monolib/math.hpp"
#include "kyoshin/CArtsSelectContainer.hpp"
#include "monolib/core.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"

static inline f32 fixedToFloat(s32 fixed) {
    return (f32)fixed / 4096.0f;
}

static inline s32 floatToFixed(f32 val) {
    return (s32)(4096.0f * val);
}

static inline s32 radToDegFixed(f32 rad) {
    return (s32)(4096.0f * (rad * ml::rad2deg));
}

int select(VMThread* pThread) {
    s32 mode = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    cf::CfGameManager::setCameraMode(mode);
    return 0;
}

// Back to the camera of the player. Both arguments are yes or no, no is the default: 1 go over to it slowly, 2 keep
// the offset it had.
int restore(VMThread* pThread) {
    s32 blend;
    s32 keepOffset;
    s32 nextArg = 1;

    if (vmArgOmitChk(pThread, 1)) {
        blend = 0;
        nextArg++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, nextArg++);
        blend = vmArgIntGet(nextArg, arg);
    }

    if (vmArgOmitChk(pThread, nextArg)) {
        keepOffset = 0;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, nextArg++);
        keepOffset = vmArgIntGet(nextArg, arg);
    }

    cf::CfGameManager::createFollowCamera(
        blend != 0,
        keepOffset != 0,
        0);
    return 0;
}

int setPos(VMThread* pThread) {
    s32 fixedX = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    s32 fixedY = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    s32 fixedZ = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));

    ml::CVec3 pos;
    pos.x = (f32)fixedX / 4096.0f;
    pos.y = (f32)fixedY / 4096.0f;
    pos.z = (f32)fixedZ / 4096.0f;

    cf::CfCam* cam = cf::CfGameManager::getCamera();
    cam->setPos(&pos);
    cf::CfGameManager::markMapDirty();
    return 0;
}

int setLookat(VMThread* pThread) {
    s32 fixedX = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    s32 fixedY = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    s32 fixedZ = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));

    ml::CVec3 lookat;
    lookat.x = (f32)fixedX / 4096.0f;
    lookat.y = (f32)fixedY / 4096.0f;
    lookat.z = (f32)fixedZ / 4096.0f;

    cf::CfCam* cam = cf::CfGameManager::getCamera();
    cam->setLookat(&lookat);
    cf::CfMapEffectManager::setStepIntervals(0.0f, 1.0f);
    return 0;
}

int setDir(VMThread* pThread) {
    s32 fixedX = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    s32 fixedY = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));

    ml::CVec3 dir;
    dir.x = (f32)fixedX / 4096.0f * ml::deg2rad;
    dir.y = (f32)fixedY / 4096.0f * ml::deg2rad;
    dir.z = 0.0f;

    cf::CfCam* cam = cf::CfGameManager::getCamera();
    cam->setDir(&dir);
    cf::CfGameManager::markMapDirty();
    return 0;
}

int setRotX(VMThread* pThread) {
    s32 fixedAngle = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    f32 value = fixedToFloat(fixedAngle);
    f32 rotX = value * ml::deg2rad;

    cf::CfCam* cam = cf::CfGameManager::getCamera();
    cam->setRotX(rotX);
    return 0;
}

int setRotY(VMThread* pThread) {
    s32 fixedAngle = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));
    f32 value = fixedToFloat(fixedAngle);
    f32 rotY = value * ml::deg2rad;

    cf::CfCam* cam = cf::CfGameManager::getCamera();
    cam->setRotY(rotY);
    return 0;
}

int setFov(VMThread* pThread) {
    s32 fixedFov = vmArgFixedGet(2, vmArgPtrGet(pThread, 1));

    cf::CfCam* cam = cf::CfGameManager::getCamera();
    cam->setFov(fixedToFloat(fixedFov));
    return 0;
}

int setTarget(VMThread* pThread) {
    VMArg* oc = vmArgOCGet(2, vmArgPtrGet(pThread, 1));

    cf::CfCam* cam = cf::CfGameManager::getCamera();
    // The handle word is passed through as the follow target.
    cam->setTarget((cf::CfObject*)oc->value.uintVal);
    cf::CfGameManager::markMapDirty();
    return 0;
}

// Places the camera relative to an object: argument 5 is a joint of it (cfCamJointNames), 0 the object itself.
int setPosOfs(VMThread* pThread) {
    VMArg* oc = vmArgOCGet(2, vmArgPtrGet(pThread, 1));
    s32 fixedX = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    s32 fixedY = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    s32 fixedZ = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));

    s32 joint;
    if (vmArgOmitChk(pThread, 5)) {
        joint = 0;
    } else {
        joint = vmArgIntGet(6, vmArgPtrGet(pThread, 5));
    }

    ml::CVec3 pos;
    pos.x = (f32)fixedX / 4096.0f;
    pos.y = (f32)fixedY / 4096.0f;
    pos.z = (f32)fixedZ / 4096.0f;

    cf::CfCam* cam = cf::CfGameManager::getCamera();
    CScriptObjectTable* objects = CScriptObjectTable::getInstance();
    cf::CfObject* obj = objects->lookup(oc->value.uintVal);
    cam->setPosOfs(obj, &pos, -joint);
    return 0;
}

// The same for the point it looks at.
int setLookatOfs(VMThread* pThread) {
    VMArg* oc = vmArgOCGet(2, vmArgPtrGet(pThread, 1));
    s32 fixedX = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    s32 fixedY = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    s32 fixedZ = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));

    s32 joint;
    if (vmArgOmitChk(pThread, 5)) {
        joint = 0;
    } else {
        joint = vmArgIntGet(6, vmArgPtrGet(pThread, 5));
    }

    ml::CVec3 lookat;
    lookat.x = (f32)fixedX / 4096.0f;
    lookat.y = (f32)fixedY / 4096.0f;
    lookat.z = (f32)fixedZ / 4096.0f;

    cf::CfCam* cam = cf::CfGameManager::getCamera();
    CScriptObjectTable* objects = CScriptObjectTable::getInstance();
    cf::CfObject* obj = objects->lookup(oc->value.uintVal);
    cam->setLookatOfs(obj, &lookat, -joint);
    cf::CfMapEffectManager::setStepIntervals(0.0f, 1.0f);
    return 0;
}

int getPos(VMThread* pThread) {
    s32 index = vmArgIntGet(2, vmArgPtrGet(pThread, 1));

    cf::CfCam* cam = cf::CfGameManager::getCamera();
    CScnItemCamera* camObj = cam->mCamera;

    VMArg ret;

    if (index == 0) {
        ret.type = VM_TYPE_FIXED;
        ret.value.intVal = floatToFixed(camObj->mTransform.mPrevPos.x);
    } else if (index == 1) {
        ret.type = VM_TYPE_FIXED;
        ret.value.intVal = floatToFixed(camObj->mTransform.mPrevPos.y);
    } else if (index == 2) {
        ret.type = VM_TYPE_FIXED;
        ret.value.intVal = floatToFixed(camObj->mTransform.mPrevPos.z);
    }

    vmRetValSet(pThread, &ret);
    return 1;
}

int getRot(VMThread* pThread) {
    s32 index = vmArgIntGet(2, vmArgPtrGet(pThread, 1));

    cf::CfCam* cam = cf::CfGameManager::getCamera();
    CScnItemCamera* camObj = cam->mCamera;

    VMArg ret;

    if (index == 0) {
        ret.type = VM_TYPE_FIXED;
        ret.value.intVal = radToDegFixed(camObj->mTransform.mPrevRot.x);
    } else if (index == 1) {
        ret.type = VM_TYPE_FIXED;
        ret.value.intVal = radToDegFixed(camObj->mTransform.mPrevRot.y);
    } else if (index == 2) {
        ret.type = VM_TYPE_FIXED;
        ret.value.intVal = radToDegFixed(camObj->mTransform.mPrevRot.z);
    }

    vmRetValSet(pThread, &ret);
    return 1;
}

int keyBegin(VMThread* pThread) {
    s32 nextArg = 3;
    s32 third;
    s32 fourth;
    VMArg* arg;
    s32 first = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    s32 second = vmArgIntGet(3, vmArgPtrGet(pThread, 2));

    if (vmArgOmitChk(pThread, nextArg)) {
        third = 0;
        nextArg = 4;
    } else {
        arg = vmArgPtrGet(pThread, nextArg++);
        third = vmArgIntGet(nextArg, arg);
    }

    if (vmArgOmitChk(pThread, nextArg)) {
        fourth = 0;
        nextArg++;
    } else {
        arg = vmArgPtrGet(pThread, nextArg++);
        fourth = vmArgIntGet(nextArg, arg);
    }

    VMArg* oc;
    if (vmArgOmitChk(pThread, nextArg)) {
        oc = nullptr;
    } else {
        arg = vmArgPtrGet(pThread, nextArg++);
        oc = vmArgOCGet(nextArg, arg);
    }

    // Resolve the OC instance to its field object (null when omitted/invalid).
    cf::CfObject* target = nullptr;
    if (oc != nullptr) {
        target = CScriptObjectTable::getInstance()->lookup(oc->value.uintVal);
    }

    cf::CfGameManager::beginCameraKeys(
        first, second, third, (u32)fourth & 0xFFFF, target);
    return 0;
}

int keyEnd(VMThread* pThread) {
    cf::CfGameManager::endCameraKeys();
    return 0;
}

int keyAdd(VMThread* pThread) {
    s32 first = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    s32 fixed1 = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    s32 fixed2 = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    s32 fixed3 = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    s32 fixed4 = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    s32 fixed5 = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));
    s32 fixed6 = vmArgFixedGet(8, vmArgPtrGet(pThread, 7));

    s32 seventh;
    s32 nextArg = 8;
    if (vmArgOmitChk(pThread, nextArg)) {
        seventh = 0;
        nextArg = 9;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, nextArg++);
        seventh = vmArgFixedGet(nextArg, arg);
    }

    s32 extra;
    if (vmArgOmitChk(pThread, nextArg)) {
        extra = 0;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, nextArg++);
        extra = vmArgIntGet(nextArg, arg);
    }
    u32 extraArg = (u32)extra & 0xFFFF;

    // Position, lookat and an optional seventh value.
    struct {
        ml::CVec3 lookat;
        ml::CVec3 pos;
    } cam;
    cam.pos.x = (f32)fixed1 / 4096.0f;
    cam.pos.y = (f32)fixed2 / 4096.0f;
    cam.pos.z = (f32)fixed3 / 4096.0f;
    cam.lookat.x = (f32)fixed4 / 4096.0f;
    cam.lookat.y = (f32)fixed5 / 4096.0f;
    cam.lookat.z = (f32)fixed6 / 4096.0f;

    cf::CfGameManager::addCameraKey(
        first, &cam.pos, &cam.lookat, (f32)seventh / 4096.0f, extraArg);
    return 0;
}

int isKeyMove(VMThread* pThread) {
    // True when the key is moving. Only the type of the value is set.
    VMArg ret;
    ret.type = !cf::CfGameManager::isCameraKeyMoving() + 1;
    vmRetValSet(pThread, &ret);
    return 1;
}

int waitKeyMove(VMThread* pThread) {
    if (cf::CfGameManager::isCameraKeyMoving()) {
        vmWaitModeSet(pThread);
    }
    return 0;
}

int shake(VMThread* pThread) {
    // Args 2..0xE: intensity (int), 11 fixed-point values (fixed1..11), then a
    // bool flag. The shake parameters take the int as the amplitude and the
    // fixed values /4096 as the position/rotation widths and timings (the
    // hold-in time stays 0). The bool is passed separately as the second arg.
    s32 intParam = vmArgIntGet(2, vmArgPtrGet(pThread, 1));
    s32 fixed1 = vmArgFixedGet(3, vmArgPtrGet(pThread, 2));
    s32 fixed2 = vmArgFixedGet(4, vmArgPtrGet(pThread, 3));
    s32 fixed3 = vmArgFixedGet(5, vmArgPtrGet(pThread, 4));
    s32 fixed4 = vmArgFixedGet(6, vmArgPtrGet(pThread, 5));
    s32 fixed5 = vmArgFixedGet(7, vmArgPtrGet(pThread, 6));
    s32 fixed6 = vmArgFixedGet(8, vmArgPtrGet(pThread, 7));
    s32 fixed7 = vmArgFixedGet(9, vmArgPtrGet(pThread, 8));
    s32 fixed8 = vmArgFixedGet(10, vmArgPtrGet(pThread, 9));
    s32 fixed9 = vmArgFixedGet(11, vmArgPtrGet(pThread, 10));
    s32 fixed10 = vmArgFixedGet(12, vmArgPtrGet(pThread, 11));
    s32 fixed11 = vmArgFixedGet(13, vmArgPtrGet(pThread, 12));
    s32 boolParam = vmArgBoolGet(14, vmArgPtrGet(pThread, 13));

    CamShakeParams params;
    memset(&params, 0, sizeof(params));

    params.swingAmplitude = (f32)intParam;
    params.posWidth.x = (f32)fixed1 / 4096.0f;
    params.posWidth.y = (f32)fixed2 / 4096.0f;
    params.posWidth.z = (f32)fixed3 / 4096.0f;
    params.rotWidth.x = (f32)fixed4 / 4096.0f;
    params.rotWidth.y = (f32)fixed5 / 4096.0f;
    params.rotWidth.z = (f32)fixed6 / 4096.0f;
    params.holdInTime = 0.0f;
    params.durationAfterHoldIn = (f32)fixed7 / 4096.0f;
    params.leadInFadeTime = (f32)fixed8 / 4096.0f;
    params.tailFadeTime = (f32)fixed9 / 4096.0f;
    params.endScalePrimary = (f32)fixed10 / 4096.0f;
    params.endScaleSecondary = (f32)fixed11 / 4096.0f;

    CfCamEventManager::startShake(&params, boolParam != 0);
    return 0;
}

int stopShake(VMThread* pThread) {
    CfCamEventManager::endShake(0);
    return 0;
}

// name-guess
static PluginFuncData sCamPluginFuncs[] = {
    { "select", select },
    { "restore", restore },
    { "setPos", setPos },
    { "setDir", setDir },
    { "setLookat", setLookat },
    { "setTarget", setTarget },
    { "setRotX", setRotX },
    { "setRotY", setRotY },
    { "setFov", setFov },
    { "getPos", getPos },
    { "getRot", getRot },
    { "setPosOfs", setPosOfs },
    { "setLookatOfs", setLookatOfs },
    { "keyBegin", keyBegin },
    { "keyEnd", keyEnd },
    { "keyAdd", keyAdd },
    { "isKeyMove", isKeyMove },
    { "waitKeyMove", waitKeyMove },
    { "shake", shake },
    { "stopShake", stopShake },
    { nullptr, nullptr },
};

void pluginCamRegist() {
    vmPluginRegist("cam", sCamPluginFuncs);
}
