// Base of the models of an event. Two of its virtuals are defined in CTaskREvtSequence.cpp.

#include "nw4r_g3d.mch"
#include "kyoshin/realtimeevt/CREvtModel.hpp"
#include "kyoshin/realtimeevt/CREvtModelMap.hpp"
#include "kyoshin/realtimeevt/CREvtModelObj.hpp"
#include "kyoshin/realtimeevt/CREvtModelPc.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnMaruShadowNw4r.hpp"
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/g3d/res/g3d_resdict.h>
#include <nw4r/g3d/res/g3d_resuser.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"


namespace cf {

CREvtModel::CREvtModel(CREvtModelParam* pData, int kind)
    : CREvtObj(TYPE_MODEL), mModelKind(kind), mFlags(0), mParam(pData), mModel(nullptr), mAnim(nullptr),
      mPrevAnim(nullptr), mMonochrome(0), mMonoRgb(0), mToggleIndex(0) {
    setFlag(0x8); // never tested
}

CREvtModel::~CREvtModel() {
    reset();
}

int CREvtModel::reset() {
    if (mFlags & FLAG_RESET) {
        return 1;
    }
    releasePrevAnim();
    if (mAnim != nullptr) {
        CScn::releaseItem(mAnim);
        mAnim = nullptr;
    }
    if (mModel != nullptr) {
        CScn::releaseItem(mModel);
        mModel = nullptr;
    }
    mFlags |= FLAG_RESET;
    return 1;
}

void CREvtModel::unload() {
    releasePrevAnim();
    if (mAnim != nullptr) {
        CScn::releaseItem(mAnim);
        mAnim = nullptr;
    }
    if (mModel != nullptr) {
        CScn::releaseItem(mModel);
        mModel = nullptr;
    }
}

const char* CREvtModel::getName() {
    return mParam->mName;
}

void CREvtModel::updateFrame() {
    CREvtObj::updateFrame();
    if (mToggleIndex < 4) {
        if (mParam->mToggleFrame[mToggleIndex] != 0 &&
            CTaskREvtSequence::getFrame() == mParam->mToggleFrame[mToggleIndex]) {
            if (!isFlag(FLAG_INDOOR)) {
                setFlag(FLAG_INDOOR);
            } else {
                clrFlag(FLAG_INDOOR);
            }
            mToggleIndex++;
        }
    }
    if (mModel != nullptr) {
        mModel->mEnvLight.forceIndoor((mFlags & FLAG_INDOOR) != 0);
        if (!CREvtCamera::isMonochrome()) {
            setMono(mMonochrome == 1);
        } else {
            setMono(mMonochrome != 2);
        }
    }
}

void CREvtModel::start() {
    if (mModel != nullptr) {
        mModel->getTransform()->mPos = ml::CVec3(0.0f, 0.0f, 0.0f);
        mModel->getTransform()->mRot = ml::CVec3(0.0f, 0.0f, 0.0f);
    }
}

void CREvtModel::releasePrevAnim() {
    if (mPrevAnim != nullptr) {
        CScn::releaseItem(mPrevAnim);
        mPrevAnim = nullptr;
    }
}

bool CREvtModel::isNotLoadedAhead() {
    if (mParam == nullptr) { return false; }
    return (mParam->mFlags & CREvtModelParam::FLAG_NOT_AHEAD) != 0;
}

void CREvtModel::setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind) {
    setModelVisible(pBind->mFlags & 1);
    if (mModel == nullptr) {
        return;
    }
    mModel->setVisible(pBind->mFlags & 1);

    if (mAnim != nullptr) {
        releasePrevAnim();
        if (!CREvtCamera::isSameShot()) {
            applyHideParts(mAnim, mModel, 1);
        }
        mPrevAnim = mAnim;
        mAnim = nullptr;
    }

    if (pData != nullptr) {
        mAnim = gmScene->createItemAnim(pData, nullptr);
        mModel->setDynamicsRestart(!CREvtCamera::isSameShot());
        mModel->playChrAnim(mAnim, 0, 0, 0, 1, -1);
        setupShadow(mModel);
        mModel->setHidden(0);
        mModel->setDynamicsSteps(1);
        mModel->mFlags.set(SCN_MODEL_ALWAYS_SCALED);

        mMonochrome = 0;
        mMonoRgb = 0;
        EvtSeqGetUserInt(mAnim, "Monochrome", &mMonochrome);
        EvtSeqGetUserInt(mAnim, "MonoRGB", &mMonoRgb);
        if (!CREvtCamera::isMonochrome()) {
            setMono(mMonochrome == 1);
        } else {
            setMono(mMonochrome != 2);
        }

        s32 noDynamics = 0;
        EvtSeqGetUserInt(mAnim, "noDynamics", &noDynamics);
        if (noDynamics >= 1) {
            mModel->setDynamicsOff(1);
        }

        s32 lightId = 1;
        EvtSeqGetUserInt(mAnim, "LgtID", &lightId);
        mModel->mEnvLight.setFlag(CScnEnvLgtData::FLAG_GROUND, lightId != 0);

        if (!CREvtCamera::isSameShot()) {
            applyHideParts(mAnim, mModel, 0);
        }
        mModel->setHidden(EvtSeqIsHiddenNow(mAnim));
    } else if (!(mParam->mFlags & CREvtModelParam::FLAG_NO_CULLING)) {
        mModel->setHidden(1);
    }
}

void CREvtModel::setModelVisible(u32 visible) {}

void CREvtModel::setMono(int mono) {
    if (mModel != nullptr) { mModel->setMonochrome(mono); }
}

void CREvtModel::setupShadow(CScnItemModel* pModel) {
    s32 type = 0;
    f32 radius = 0.9f;
    f32 pow = 0.35f;
    EvtSeqGetUserInt(mAnim, "SdwType", &type);
    if (type > 0) {
        type--;
        EvtSeqGetUserFloat(mAnim, "SdwRadius", &radius);
        EvtSeqGetUserFloat(mAnim, "SdwPow", &pow);
    } else {
        type = 1;
    }

    if (type == 0) {
        pModel->setShadowType(CScnItemModel::SHADOW_NONE);
    } else {
        pModel->setShadowType(CScnItemModel::SHADOW_ROUND);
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

void CREvtModel::applyHideParts(CScnItemAnim* anim, CScnItemModel* pModel, int visible) {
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
        if (parts != nullptr) {
            pModel->setNodeVisible(parts, visible);
        }
    }
    if (visible == 0) {
        if (mParam->mFlags & CREvtModelParam::FLAG_HIDE_CORE) {
            pModel->setNodeVisible("core", 0);
        }
    }
}

// A character without an outfit number (its name goes on with "00", as in "pc0100..") is an object model, too.
CREvtModel* CREvtModel::create(CREvtModelParam* pData) {
    u32 kind = pData->mKind;
    if (kind == CREvtModelParam::KIND_MAP) {
        return new CREvtModelMap(pData);
    } else if (kind == CREvtModelParam::KIND_PC) {
        if (pData->mName[6] != '0' ||
            pData->mName[7] != '0') {
            return new CREvtModelPc(pData);
        }
    }
    return new CREvtModelObj(pData);
}

bool CREvtModel::isLoaded() {
    return (mFlags & FLAG_LOADED) != 0;
}

bool CREvtModel::isReady() {
    return (mFlags & FLAG_READY) != 0;
}

int CREvtModel::getLoadFileCount() {
    return 0;
}

} // namespace cf


