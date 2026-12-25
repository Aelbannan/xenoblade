// TU: kyoshin/realtimeevt/CREvtModel
// Class: cf::CREvtModel (derives from cf::CREvtObj, kind 3) - base of the
// realtime-event model objects (map / object / pc models).
//
// Emits the CREvtModel vtable and base list, and,
// through the dynamic_cast in setupShadow, the weak type_info of
// CScnMaruShadowNw4r / IScnPolyShadow (base list 0x80531670). getModel and
// load are defined in CTaskREvtSequence.cpp (retail text order).

#include "nw4r_g3d.mch"
#include "kyoshin/realtimeevt/CREvtModel.hpp"
#include "kyoshin/realtimeevt/CREvtModelMap.hpp"
#include "kyoshin/realtimeevt/CREvtModelObj.hpp"
#include "kyoshin/realtimeevt/CREvtModelPc.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/IScnPolyShadow.hpp"
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/g3d/res/g3d_resdict.h>
#include <nw4r/g3d/res/g3d_resuser.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"


namespace cf {

CREvtModel::CREvtModel(CREvtModelParam* pData, int kind)
    : CREvtObj(3), mModelKind(kind), mFlags(0), mParam(pData), mModel(nullptr), mAnim(nullptr),
      mPrevAnim(nullptr), mMonochrome(0), mMonoRgb(0), mToggleIndex(0) {
    setFlag(0x8);
}

CREvtModel::~CREvtModel() {
    reset();
}

int CREvtModel::reset() {
    if (mFlags & 0x80) {
        return 1;
    }
    releasePrevAnim();
    if (mAnim != nullptr) {
        Scn_ReleaseItem(mAnim);
        mAnim = nullptr;
    }
    if (mModel != nullptr) {
        Scn_ReleaseItem(mModel);
        mModel = nullptr;
    }
    mFlags |= 0x80;
    return 1;
}

void CREvtModel::unload() {
    releasePrevAnim();
    if (mAnim != nullptr) {
        Scn_ReleaseItem(mAnim);
        mAnim = nullptr;
    }
    if (mModel != nullptr) {
        Scn_ReleaseItem(mModel);
        mModel = nullptr;
    }
}

void* CREvtModel::getName() {
    return mParam->mName;
}

void CREvtModel::updateFrame() {
    CREvtObj::updateFrame();
    if (mToggleIndex < 4) {
        CREvtModelParam* data = mParam;
        if (data->mToggleFrame[mToggleIndex] != 0 &&
            CTaskREvtSequence::getFrame() == mParam->mToggleFrame[mToggleIndex]) {
            if (!isFlag(0x400)) {
                setFlag(0x400);
            } else {
                clrFlag(0x400);
            }
            mToggleIndex++;
        }
    }
    if (mModel != nullptr) {
        mModel->mEnvLight.forceIndoor((mFlags >> 10) & 1);
        if (CREvtCamera::isMonochrome() == 0) {
            setMono(mMonochrome == 1);
        } else {
            setMono(mMonochrome != 2);
        }
    }
}

void CREvtModel::start() {
    if (mModel != nullptr) {
        Vec3 pos;
        pos.a[0] = 0.0f;
        pos.a[1] = 0.0f;
        pos.a[2] = 0.0f;
        ((CREvtModelPose*)mModel->getTransform())->translate = pos;
        Vec3 rot;
        rot.a[0] = 0.0f;
        rot.a[1] = 0.0f;
        rot.a[2] = 0.0f;
        ((CREvtModelPose*)mModel->getTransform())->rotate = rot;
    }
}

void CREvtModel::releasePrevAnim() {
    if (mPrevAnim != nullptr) {
        Scn_ReleaseItem(mPrevAnim);
        mPrevAnim = nullptr;
    }
}

int CREvtModel::isParamFlag10() {
    CREvtModelParam* data = mParam;
    if (data == nullptr) { return 0; }
    return (data->mFlags >> 4) & 1;
}

void CREvtModel::setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind) {
    setModelVisible(pBind->mFlags & 1);
    if (mModel == nullptr) {
        return;
    }
    mModel->setVisible(pBind->mFlags & 1);

    if (mAnim != nullptr) {
        releasePrevAnim();
        if (!CREvtCamera::followsEvent()) {
            applyHideParts(mAnim, mModel, 1);
        }
        mPrevAnim = mAnim;
        mAnim = nullptr;
    }

    if (pData != nullptr) {
        mAnim = gmScene->createItemAnim(pData, 0);
        mModel->setDynamicsRestart(!CREvtCamera::followsEvent());
        mModel->playChrAnim(mAnim, 0, 0, 0, 1, -1);
        setupShadow(mModel);
        mModel->setHidden(0);
        mModel->setDynamicsSteps(1);
        mModel->mFlags.set(SCN_MODEL_ALWAYS_SCALED);

        mMonochrome = 0;
        mMonoRgb = 0;
        EvtSeqResolveAnmChr(mAnim, "Monochrome", &mMonochrome);
        EvtSeqResolveAnmChr(mAnim, "MonoRGB", &mMonoRgb);
        if (!CREvtCamera::isMonochrome()) {
            setMono(mMonochrome == 1);
        } else {
            setMono(mMonochrome != 2);
        }

        s32 noDynamics = 0;
        EvtSeqResolveAnmChr(mAnim, "noDynamics", &noDynamics);
        if (noDynamics >= 1) {
            mModel->setDynamicsOff(1);
        }

        s32 lightId = 1;
        EvtSeqResolveAnmChr(mAnim, "LgtID", &lightId);
        mModel->mEnvLight.setFlag(CScnEnvLgtData::FLAG_GROUND, lightId != 0);

        if (!CREvtCamera::followsEvent()) {
            applyHideParts(mAnim, mModel, 0);
        }
        mModel->setHidden(EvtSeqCheckRegionStatus(mAnim));
    } else if (!(mParam->mFlags & 8)) {
        mModel->setHidden(1);
    }
}

void CREvtModel::setModelVisible(u32 visible) {}

void CREvtModel::setMono(int visible) {
    if (mModel != nullptr) { mModel->setMonochrome(visible); }
}

void CREvtModel::setupShadow(CScnItemModel* pModel) {
    s32 type = 0;
    f32 radius = 0.9f;
    f32 pow = 0.35f;
    EvtSeqResolveAnmChr(mAnim, "SdwType", &type);
    if (type > 0) {
        type--;
        EvtSeqFindResFloat(mAnim, "SdwRadius", &radius);
        EvtSeqFindResFloat(mAnim, "SdwPow", &pow);
    } else {
        type = 1;
    }

    if (type == 0) {
        pModel->setShadowType(0);
    } else {
        pModel->setShadowType(1);
    }

    CScnMaruShadowNw4r* shadow = dynamic_cast<CScnMaruShadowNw4r*>(pModel->mPolyShadow);
    if (shadow != nullptr) {
        if (type == 1) {
            shadow->mJointMode = 1;
        } else if (type == 2) {
            shadow->mJointMode = 0;
        }
        shadow->setColor(ml::CCol4(0.0f, 0.0f, 0.0f, pow));
        shadow->mRadiusScale = radius;
    }
}

void CREvtModel::applyHideParts(CScnItemAnim* anim, CScnItemModel* pModel, int flag) {
    int numAnmChr = anim->getChrNum();
    for (int i = 0; i < numAnmChr; i++) {
        nw4r::g3d::ResAnmChr anmChr(anim->getChr(i));
        nw4r::g3d::ResUserData userData = anmChr.GetResUserData();
        if (!userData.IsValid()) {
            continue;
        }
        nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem("HidePT");
        if (!item.IsValid()) {
            continue;
        }
        nw4r::g3d::ResUserDataItemData::ValueType type = item.GetValueType();
        const char* parts = item.GetValueString();
        if (parts != NULL) {
            pModel->setNodeVisible(parts, flag);
        }
    }
    if (flag == 0) {
        if (mParam->mFlags & 0x100) {
            pModel->setNodeVisible("core", 0);
        }
    }
}

// Factory used by CTaskREvtSequence: kind 1 = map model, kind 2 = pc model
// (unless the name is "00"), otherwise an object model.
CREvtModel* CREvtModel::create(CREvtModelParam* pData) {
    u32 type = pData->mKind;
    if (type == 1) {
        return new CREvtModelMap(pData);
    } else if (type == 2) {
        if (pData->mName[6] != '0' ||
            pData->mName[7] != '0') {
            return new CREvtModelPc(pData);
        }
    }
    return new CREvtModelObj(pData);
}

int CREvtModel::isLoaded() {
    return mFlags & 1;
}

int CREvtModel::isReady() {
    return (mFlags >> 4) & 1;
}

int CREvtModel::getLoadFileCount() {
    return 0;
}

} // namespace cf


