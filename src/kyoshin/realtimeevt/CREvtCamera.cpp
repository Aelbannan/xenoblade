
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

CREvtCamera* cf::CREvtCamera::sInstance;

// name-guess.
const char* sCamAtrAnimName = "camAtr";
const char* sCamAnimName = "cam";

cf::CREvtCamera::CREvtCamera(CREvtCameraParam* param)
    : CREvtObj(TYPE_CAMERA), mField14(0), mParam(param), mModel(nullptr), mAnim(nullptr), mPrevAnim(nullptr),
      mBind(nullptr), mFov(30.0f), mCamAttrNode(nullptr), mCamNode(nullptr), mMonochrome(0),
      mMonoRgb(0), mEnvLight(0), mHasMatrix(0), mIsSameShot(0), mHideLodCount(0), mShowLodCount(0),
      mHideMpf(0), mHiddenLodCount(0), mLodsHidden(0), mAnimLength(-1), mNearZ(0.1f),
      mFarZ(85000.0f) {
    // Takes over the settings of the game camera.
    if (cf::CfGameManager::getCamera()) {
        if (cf::CfGameManager::getCamera()->mCamera) {
            mFov = cf::CfGameManager::getCamera()->getFov();
            mNearZ = cf::CfGameManager::getCamera()->mCamera->mNearZ;
            mFarZ = cf::CfGameManager::getCamera()->mCamera->mFarZ;
        }
    }

    CREvtCamera::sInstance = this;
}

cf::CREvtCamera::~CREvtCamera() {
    CREvtCamera::sInstance = nullptr;

    // Gives the settings back to the game camera.
    if (cf::CfGameManager::getCamera()) {
        if (cf::CfGameManager::getCamera()->mCamera) {
            (cf::CfGameManager::getCamera())->setFlag(cf::CfCam::CAM_EVENT_DRIVEN, 0);

            if (mHasMatrix) {
                ml::CVec3 pos = mCamMtx.getTranslation();
                cf::CfGameManager::getCamera()->setPos(&pos);
            }

            cf::CfGameManager::getCamera()->setFov(mFov);

            // Gives the camera its clip planes back.
            f32 nearZ, farZ;
            farZ = mFarZ;
            nearZ = mNearZ;
            CScnItemCamera* camera = cf::CfGameManager::getCamera()->mCamera;
            camera->mNearZ = nearZ;
            camera->mFarZ = farZ;
            camera->updateViewEdges();
        }
    }

    releasePrevAnim();

    if (mAnim) {
        if (gmScene) CScn::releaseItem(mAnim);
        mAnim = nullptr;
    }
    if (mModel) {
        if (gmScene) CScn::releaseItem(mModel);
        mModel = nullptr;
    }
}

// Hides the LOD objects of the camera's mHideLods, or gives all hidden ones back the state they had.
void cf::CREvtCamera::hideLods(int hide) {
    if (!CREvtCamera::sInstance) return;

    if (hide) {
        for (s32 i = 0; i < (s32)CREvtCamera::sInstance->mHideLodCount; i++) {
            s16 lodId = CREvtCamera::sInstance->mHideLods[i];
            u8 isVisible = CTaskLOD::isLODVisible(lodId);
            if (!CREvtCamera::sInstance->isLodHidden(lodId)) {
                CREvtCamera::sInstance->mLodWasVisible[CREvtCamera::sInstance->mHiddenLodCount] = isVisible;
                CREvtCamera::sInstance->mHiddenLods[CREvtCamera::sInstance->mHiddenLodCount++] = lodId;
            }
            if (isVisible) CTaskLOD::hideLOD(lodId);
        }
        CREvtCamera::sInstance->mLodsHidden = 1;
    } else {
        if (CREvtCamera::sInstance->mLodsHidden) {
            for (s32 i = 0; i < (s32)CREvtCamera::sInstance->mHiddenLodCount; i++) {
                s16 lodId = CREvtCamera::sInstance->mHiddenLods[i];
                u8 isVisible = CTaskLOD::isLODVisible(lodId);
                if (CREvtCamera::sInstance->mLodWasVisible[i]) {
                    if (!isVisible) CTaskLOD::showLOD(lodId);
                } else {
                    if (isVisible) CTaskLOD::hideLOD(lodId);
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

// Loads the camera model, whose nodes the animations of the steps move.
void cf::CREvtCamera::start() {
    StaticDataHandle handle;
    CLibStaticData::getStaticFileData("CAM", &handle, nullptr);
    if (handle.data) {
        CScnItemModel* model = gmScene->loadModel((nw4r::g3d::ResFileData*)handle.data, -1, 1);
        mModel = model;
        model->setWholeFrames(1);
        mModel->setAnimSpeed(0.0f);
        mModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);
        mCamAttrNode = mModel->getNodeMtx(sCamAtrAnimName);
        mCamNode = mModel->getNodeMtx(sCamAnimName);
    }
}

// Gives the camera of the game the matrix, the clip planes and the field of view that the animation has now.
void cf::CREvtCamera::updateFrame() {
    if (cf::CfGameManager::getCamera()) {
        (cf::CfGameManager::getCamera())->setFlag(cf::CfCam::CAM_EVENT_DRIVEN, 1);
    }
    if (!mModel) return;
    if (cf::CfGameManager::isSceneStopped()) return;

    CScnItemModel* model = mModel;
    nw4r::g3d::ChrAnmResult* result =
        evalModelNodeAnim(model, sCamAnimName, (f32)(s32)CTaskREvtSequence::getStepFrame());
    result->GetRotTrans(mCamMtx);
    mHasMatrix = 1;
    result = evalModelNodeAnim(model, sCamAtrAnimName, (f32)(s32)CTaskREvtSequence::getStepFrame());
    result->GetRotTrans(mCamAttr);

    CScnItemCamera* camera = gmScene->findCamera(-1);
    if (!camera) return;

    if (cf::CfGameManager::getCamera()) {
        cf::CfGameManager::getCamera()->setFov(mCamAttr.m[2][3]);
    }
    camera->setFovY(mCamAttr.m[2][3]);
    camera->setNearFar(mCamAttr.m[0][3], mCamAttr.m[1][3]);
    camera->loadMtx(&mCamMtx);
    mHasMatrix = 1;
}

void cf::CREvtCamera::releasePrevAnim() {
    if (mPrevAnim) {
        CScn::releaseItem(mPrevAnim);
        mPrevAnim = nullptr;
    }
}

// Takes the camera animation of a step, with the times and LOD objects that stand in its user data.
void cf::CREvtCamera::setEventData(nw4r::g3d::ResFileData* eventData, const EvtSeqCamBind* bind) {
    // mBind is still that of the step before.
    if (mBind) {
        mIsSameShot = mBind->mFlags != 0;
    } else {
        mIsSameShot = 0;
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
            mAnim = nullptr;
        }
        if (eventData) {
            CScnItemAnim* anim = gmScene->createItemAnim(eventData, nullptr);
            mAnim = anim;
            mModel->playChrAnim(anim, 0, 0, 0, 1, -1);
            mAnimLength = (s32)(u32)mModel->getAnimFrameNum();
            EvtSeqGetUserInt(mAnim, "Monochrome", &mMonochrome);
            EvtSeqGetUserInt(mAnim, "MonoRGB", &mMonoRgb);
            EvtSeqGetUserInt(mAnim, "envLGT", &mEnvLight);
            EvtSeqGetUserInt(mAnim, "HideMPF", &mHideMpf);

            if (!CREvtCamera::sInstance->mIsSameShot) {
                cf::CTaskREvent* manager = CTaskREvent::getInstance();
                manager->mFlushDelay = 1;
            }

            const char* timeStr;
            if (EvtSeqGetUserString(mAnim, "Time", &timeStr)) {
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

            s32 lodCount;
            const s32* lodIds;
            if (EvtSeqGetUserInts(mAnim, "HideLOD", &lodIds, &lodCount)) {
                for (s32 i = 0; i < lodCount; i++) {
                    mHideLods[mHideLodCount++] = lodIds[i];
                }
            }
            if (EvtSeqGetUserInts(mAnim, "ShowLOD", &lodIds, &lodCount)) {
                for (s32 i = 0; i < lodCount; i++) {
                    mShowLods[mShowLodCount++] = lodIds[i];
                }
            }
        }
    }
    mBind = bind;
}

bool cf::CREvtCamera::hasNoEnvLight() {
    return CREvtCamera::sInstance->mEnvLight ? 0 : 1;
}

u32 cf::CREvtCamera::isSameShot() {
    return CREvtCamera::sInstance->mIsSameShot;
}

bool cf::CREvtCamera::isMonochrome() {
    return CREvtCamera::sInstance->mMonochrome == 1;
}

u32 cf::CREvtCamera::hidesMpf() {
    return CREvtCamera::sInstance->mHideMpf == 1;
}

u32 cf::CREvtCamera::hidesMpfPaint() {
    return CREvtCamera::sInstance->mHideMpf == 2;
}

bool cf::CREvtObj::isLoaded() { return true; }

CScnItemModel* cf::CREvtCamera::getModel() { return mModel; }
