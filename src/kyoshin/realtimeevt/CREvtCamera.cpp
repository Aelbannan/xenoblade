// Auto-scaffolded catalog TU for kyoshin/realtimeevt/CREvtCamera
// High-level C/C++ reconstruction.

#include <stdlib.h>
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/realtimeevt/CREvtCamera.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/math/CVec4.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"
#include "monolib/lib/CLibStaticData.hpp"


// External function declarations

CREvtCamera* cf::CREvtCamera::sInstance;

// name-guess: retail .sdata pointer at 0x80662448 targets the "camAtr" name.
const char* sCamAtrAnimName = "camAtr";
// name-guess: retail .sdata pointer at 0x8066244C targets the "cam" name.
const char* sCamAnimName = "cam";

// Constructor: base CREvtObj(0) (camera kind).
cf::CREvtCamera::CREvtCamera(CREvtCameraParam* param)
    : CREvtObj(0), mField14(0), mParam(param), mModel(0), mAnim(0), mPrevAnim(0),
      mBind(0), mFov(30.0f), mCamAttrNode(0), mCamNode(0), mMonochrome(0),
      mMonoRgb(0), mEnvLight(0), mHasMatrix(0), mFollowsEvent(0), mHideLodCount(0), mShowLodCount(0),
      mHideMpf(0), mHiddenLodCount(0), mLodsHidden(0), mAnimLength(-1), mNearZ(0.1f),
      mFarZ(85000.0f) {
    // Mirror the game manager's camera settings into this camera. Each
    // getCamera() call is a separate retrieval (MWCC cannot CSE calls).
    if (cf::CfGameManager::getCamera()) {
        if (cf::CfGameManager::getCamera()->mCamera) {
            mFov = cf::CfGameManager::getCamera()->getFov();
            mNearZ = cf::CfGameManager::getCamera()->mCamera->mNearZ;
            mFarZ = cf::CfGameManager::getCamera()->mCamera->mFarZ;
        }
    }

    CREvtCamera::sInstance = this;
}

// Destructor: clears the singleton, hands the
// camera settings back to the game manager, releases the animation handle
// and scene items; the CREvtObj base dtor and class operator delete follow
// implicitly.
cf::CREvtCamera::~CREvtCamera() {
    // Declared up front (not in the nested block): block-scoped locals add
    // redundant destroy-base ranges to the retail exception table.
    f32 z, y, x;
    CREvtCamera::sInstance = 0;

    // Each getCamera() call is a separate retrieval (MWCC cannot CSE
    // function calls) - retail makes 3 calls before cfCam_setClear04.
    if (cf::CfGameManager::getCamera()) {
        if (cf::CfGameManager::getCamera()->mCamera) {
            (cf::CfGameManager::getCamera())->setFlag(0x04000000, 0);

            if (mHasMatrix) {
                // Mirror the camera position into the game manager.
                // Block-local temps reproduce retail's load-all/store-all
                // scheduling (z/y/x declaration order -> retail's reverse
                // load order into f0/f1/f2).
                z = mCamMtx[2][3];
                y = mCamMtx[1][3];
                x = mCamMtx[0][3];
                ml::CVec3 pos(x, y, z);
                cf::CfGameManager::getCamera()->setPos(&pos);
            }

            cf::CfGameManager::getCamera()->setFov(mFov);

            // Restore the player object's stored fields. Declaring both
            // locals first then assigning keeps MWCC's f30/f31 allocation
            // on declaration order while emitting the loads in assignment
            // order (0x444 before 0x440, matching retail).
            f32 nearZ, farZ;
            farZ = mFarZ;
            nearZ = mNearZ;
            CScnItemCamera* player = cf::CfGameManager::getCamera()->mCamera;
            player->mNearZ = nearZ;
            player->mFarZ = farZ;
            player->depthUp();
        }
    }

    // vtable+0x10: release the animation handle (releasePrevAnim).
    releasePrevAnim();

    if (mAnim) {
        if (gmScene) Scn_ReleaseItem(mAnim);
        mAnim = 0;
    }
    if (mModel) {
        if (gmScene) Scn_ReleaseItem(mModel);
        mModel = 0;
    }
}

// Hides the LOD objects of the camera's mHideLods, or gives all hidden ones back the state they had.
void cf::CREvtCamera::hideLods(int hide) {
    if (!CREvtCamera::sInstance) return;

    if (hide) {
        for (s32 i = 0; i < (s32)CREvtCamera::sInstance->mHideLodCount; i++) {
            s16 lodId = CREvtCamera::sInstance->mHideLods[i];
            u8 isActive = CTaskLOD::isLODVisible(lodId);
            if (!CREvtCamera::sInstance->isLodHidden(lodId)) {
                CREvtCamera::sInstance->mLodWasVisible[CREvtCamera::sInstance->mHiddenLodCount] = isActive;
                CREvtCamera::sInstance->mHiddenLods[CREvtCamera::sInstance->mHiddenLodCount++] = lodId;
            }
            if (isActive) CTaskLOD::hideLOD(lodId);
        }
        CREvtCamera::sInstance->mLodsHidden = 1;
    } else {
        if (CREvtCamera::sInstance->mLodsHidden) {
            for (s32 i = 0; i < (s32)CREvtCamera::sInstance->mHiddenLodCount; i++) {
                s16 lodId = CREvtCamera::sInstance->mHiddenLods[i];
                u8 isActive = CTaskLOD::isLODVisible(lodId);
                if (CREvtCamera::sInstance->mLodWasVisible[i]) {
                    if (!isActive) CTaskLOD::showLOD(lodId);
                } else {
                    if (isActive) CTaskLOD::hideLOD(lodId);
                }
            }
            CREvtCamera::sInstance->mLodsHidden = 0;
        }
    }
}

// Shows the LOD objects of mShowLods and starts their animation.
void cf::CREvtCamera::showLods() {
    if (!CREvtCamera::sInstance) return;
    for (s32 i = 0; i < (s32)CREvtCamera::sInstance->mShowLodCount; i++) {
        s16 lodId = CREvtCamera::sInstance->mShowLods[i];
        CTaskLOD::showLOD(lodId);
        CTaskLOD::setLODPlaying(lodId, 1);
    }
}

// Loads the camera scene model from static file data and grabs the two
// animation handles ("Cam" matrices) from it.
void cf::CREvtCamera::start() {
    StaticDataHandle handle;
    CLibStaticData::getStaticFileData("CAM", &handle, 0);
    if (handle.data) {
        CScnItemModel* obj = gmScene->loadModel((nw4r::g3d::ResFileData*)handle.data, -1, 1);
        mModel = obj;
        obj->setWholeFrames(1);
        mModel->setAnimSpeed(0.0f);
        mModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);
        mCamAttrNode = (u32)mModel->getNodeMtx(sCamAtrAnimName);
        mCamNode = (u32)mModel->getNodeMtx(sCamAnimName);
    }
}

// Updates the camera from the scene model's animation results: samples the
// "Cam" matrices at the current time, mirrors the camera position into the
// game manager, and applies the result to the active camera object.
void cf::CREvtCamera::updateFrame() {
    if (cf::CfGameManager::getCamera()) {
        (cf::CfGameManager::getCamera())->setFlag(0x04000000, 1);
    }
    if (!mModel) return;
    if (cf::CfGameManager::isSceneLoading()) return;

    CScnItemModel* sceneObj = mModel;
    nw4r::g3d::ChrAnmResult* result =
        evalModelNodeAnim(sceneObj, sCamAnimName, (f32)(s32)CTaskREvtSequence::getStepFrame());
    result->GetRotTrans((nw4r::math::MTX34*)mCamMtx);
    mHasMatrix = 1;
    result = evalModelNodeAnim(sceneObj, sCamAtrAnimName, (f32)(s32)CTaskREvtSequence::getStepFrame());
    result->GetRotTrans((nw4r::math::MTX34*)mCamAttr);

    CScnItemCamera* camera = gmScene->findCamera(-1);
    if (!camera) return;

    if (cf::CfGameManager::getCamera()) {
        cf::CfGameManager::getCamera()->setFov(mCamAttr[2][3]);
    }
    camera->setFovY(mCamAttr[2][3]);
    camera->setNearFar(mCamAttr[0][3], mCamAttr[1][3]);
    camera->loadMtx((const ml::CMat34*)mCamMtx);
    mHasMatrix = 1;
}

void cf::CREvtCamera::releasePrevAnim() {
    if (mPrevAnim) {
        Scn_ReleaseItem(mPrevAnim);
        mPrevAnim = 0;
    }
}

// CREvtCamera::setupEvent
void cf::CREvtCamera::setupEvent(nw4r::g3d::ResFileData* eventData, const EvtSeqCamBind* bind) {
    // Mirror the event-file descriptor's flag word into mFollowsEvent.
    if (mBind) {
        mFollowsEvent = mBind->mFlags != 0;
    } else {
        mFollowsEvent = 0;
    }

    mHideLodCount = 0;
    mShowLodCount = 0;
    if (mModel) {
        mMonochrome = 0;
        mMonoRgb = 0;
        mEnvLight = 0;
        if (mAnim) {
            releasePrevAnim();
            mPrevAnim = mAnim;
            mAnim = 0;
        }
        if (eventData) {
            CScnItemAnim* taskObj = gmScene->createItemAnim(eventData, 0);
            mAnim = taskObj;
            mModel->playChrAnim(taskObj, 0, 0, 0, 1, -1);
            mAnimLength = (s32)(u32)mModel->getAnimFrameNum();
            EvtSeqResolveAnmChr(mAnim, "Monochrome", &mMonochrome);
            EvtSeqResolveAnmChr(mAnim, "MonoRGB", &mMonoRgb);
            EvtSeqResolveAnmChr(mAnim, "envLGT", &mEnvLight);
            EvtSeqResolveAnmChr(mAnim, "HideMPF", &mHideMpf);

            if (!CREvtCamera::sInstance->mFollowsEvent) {
                cf::CTaskREvent* manager = CTaskREvent::getInstance();
                manager->mFlushDelay = 1;
            }

            const char* timeStr;
            if (EvtSeqFindResAddr(mAnim, "Time", &timeStr)) {
                u16 time = atoi(timeStr);
                int minute = time % 100;
                int hour = time / 100;
                u16 h = hour;
                u16 m = minute;
                if (h == 99 && m == 99) {
                    CTaskREvtSequence::restoreClock();
                } else {
                    cf::CfGameManager::setClock((u16)hour, (u16)minute, 0);
                    CTaskEnvironment::getInstance()->SetClock((u16)hour, (u16)minute, 0);
                }
            }

            s32 taskCount;
            const s32* taskBuf;
            if (EvtSeqResolveAnmChr2(mAnim, "HideLOD", &taskBuf, &taskCount)) {
                for (s32 i = 0; i < taskCount; i++) {
                    mHideLods[mHideLodCount++] = taskBuf[i];
                }
            }
            if (EvtSeqResolveAnmChr2(mAnim, "ShowLOD", &taskBuf, &taskCount)) {
                for (s32 i = 0; i < taskCount; i++) {
                    mShowLods[mShowLodCount++] = taskBuf[i];
                }
            }
        }
    }
    mBind = bind;
}

u32 cf::CREvtCamera::hasNoEnvLight() {
    return CREvtCamera::sInstance->mEnvLight ? 0 : 1;
}

u32 cf::CREvtCamera::followsEvent() {
    return CREvtCamera::sInstance->mFollowsEvent;
}

u32 cf::CREvtCamera::isMonochrome() {
    return CREvtCamera::sInstance->mMonochrome == 1 ? 1 : 0;
}

u32 cf::CREvtCamera::hidesMpf() {
    return CREvtCamera::sInstance->mHideMpf == 1 ? 1 : 0;
}

u32 cf::CREvtCamera::hidesMpfPaint() {
    return CREvtCamera::sInstance->mHideMpf == 2 ? 1 : 0;
}

// isLoaded (CREvtObj, 0x80181DA4): always true.
int cf::CREvtObj::isLoaded() { return 1; }

// getModel: the scene model pointer.
CScnItemModel* cf::CREvtCamera::getModel() { return mModel; }
