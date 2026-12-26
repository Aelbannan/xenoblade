
#include <types.h>
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/lib/CLibStaticData.hpp"
#include <string.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/math/math_types.h>
#include "kyoshin/realtimeevt/CREvtEffect.hpp"
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/realtimeevt/CREvtCamera.hpp"
#include "kyoshin/CArtsSelectContainer.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/IEffectAct.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"

static const char* effTgt = "effTgt";
static const char* effAtr = "effAtr";
static const char* eff = "eff";

// The nodes and mEffects are not initialised.
cf::CREvtEffect::CREvtEffect(CREvtParam* param)
    : CREvtObj(TYPE_EFFECT), mPtr18(nullptr), mParam(param), mModel(nullptr), mAnim(nullptr), mPrevAnim(nullptr),
      mBind(nullptr), mEffectCount(0), mEffNodeId(-1), mAtrNodeId(-1), mTgtNodeId(-1) {
    mAtrTranslate.x = 0.0f;
    mAtrTranslate.y = 0.0f;
    mAtrTranslate.z = 0.0f;
    mAtrRotate.x = 0.0f;
    mAtrRotate.y = 0.0f;
    mAtrRotate.z = 0.0f;
    mAtrScale.x = 0.0f;
    mAtrScale.y = 0.0f;
    mAtrScale.z = 0.0f;

    mEffScale.x = 1.0f;
    mEffScale.y = 1.0f;
    mEffScale.z = 1.0f;

    mEffRotate.x = 0.0f;
    mEffRotate.y = 0.0f;
    mEffRotate.z = 0.0f;
    mEffTranslate.x = 0.0f;
    mEffTranslate.y = 0.0f;
    mEffTranslate.z = 0.0f;
    mTgtTranslate.x = 0.0f;
    mTgtTranslate.y = 0.0f;
    mTgtTranslate.z = 0.0f;

    mColor.r = 1.0f;
    mColor.g = 1.0f;
    mColor.b = 1.0f;
    mColor.a = 1.0f;

    mLastFrame = -1;
    mSpawned = 0;
    mEffectRes = nullptr;
    mMonochrome = 0;
    mMonoRgb = 0;

    SchedResData* file = static_cast<SchedResData*>(CTaskREvtSequence::getResource(param->mResourceIdx));
    mEffectRes = file;
    if (file != nullptr) {
        gEffectSystem.loadRes(file);
    }
}

cf::CREvtEffect::~CREvtEffect() {
    releasePrevAnim();

    // Retire takes the effect out of mEffects (OnScheduleDelete).
    while (mEffectCount != 0) {
        mEffects[0]->Retire();
    }

    // Release the effect resource, animation and model
    if (mEffectRes != nullptr) {
        gEffectSystem.releaseRes(mEffectRes);
    }
    if (mAnim != nullptr) {
        CScn::releaseItem(mAnim);
        mAnim = nullptr;
    }
    if (mModel != nullptr) {
        CScn::releaseItem(mModel);
        mModel = nullptr;
    }
}

void cf::CREvtEffect::releasePrevAnim() {
    if (mPrevAnim != nullptr) {
        CScn::releaseItem(mPrevAnim);
        mPrevAnim = nullptr;
    }
}

void cf::CREvtEffect::updateFrame() {
    refreshChrAnim();
    updateEffects();
}

// Takes what the animation says at the current frame.
void cf::CREvtEffect::refreshChrAnim() {
    if (mAnim == nullptr) {
        return;
    }

    CScnItemModel* model = mModel;

    // A local of its own for each group.
    nw4r::g3d::ChrAnmResult* resultEff =
        evalModelNodeAnim(model, eff, (f32)CTaskREvtSequence::getStepFrame());
    resultEff->GetTranslate(mEffTranslate);
    resultEff->GetRotateDeg(mEffRotate);
    resultEff->GetScale(mEffScale);

    nw4r::g3d::ChrAnmResult* resultAtr =
        evalModelNodeAnim(model, effAtr, (f32)CTaskREvtSequence::getStepFrame());
    resultAtr->GetTranslate(&mAtrTranslate);
    resultAtr->GetRotateDeg(&mAtrRotate);
    resultAtr->GetScale(&mAtrScale);

    // The channel: a value just below a whole number counts as that number.
    f32 channel = mAtrScale.z;
    if (channel > 0.0f) {
        int intPart = (int)channel;
        f32 fracPart = channel - (f32)intPart;
        if (fracPart > 0.9f) {
            fracPart = 1.0f;
        }
        mAtrScale.z = (f32)(int)mAtrScale.z + fracPart;
    }

    // The rotation of "effAtr" is the colour, its translation z the alpha.
    mColor.r = mAtrRotate.x;
    mColor.g = mAtrRotate.y;
    mColor.b = mAtrRotate.z;
    mColor.a = mAtrTranslate.z;

    nw4r::g3d::ChrAnmResult* resultTgt =
        evalModelNodeAnim(model, effTgt, (f32)CTaskREvtSequence::getStepFrame());
    resultTgt->GetTranslate(&mTgtTranslate);

    // Its translation y starts an effect, once per frame of the step; while time stands still only the first one.
    if (mAtrTranslate.y > 0.95f) {
        if (mLastFrame != CTaskREvtSequence::getStepFrame()) {
            if (gmScene->getFrameDelta() >= 0.001f ||
                (gmScene->getFrameDelta() < 0.001f &&
                 mSpawned == 0)) {
                spawnEffect();
            }
        }
    }
}

bool cf::CREvtEffect::spawnEffect() {
    // Max 32 concurrent effects
    if (mEffectCount >= 32) {
        return 0;
    }
    if (mEffectRes == nullptr) {
        return 0;
    }

    // Other languages than those of the game count as language 1. lang is cut to u8 at each use.
    u8 lang = CDeviceSC::getLanguage();
    if (lang > 5) {
        lang = 1;
    }

    // An effect may be for one language only.
    u32 langByte = mParam->mLangInfo >> 24;
    if (langByte != lang && langByte != 0xFF && langByte != 0) {
        return 0;
    }

    CSchedule* effect = gEffectSystem.addSchedReq(mEffectRes, gmScene, 0, 1, 0);
    if (effect == nullptr) {
        return 0;
    }

    mEffects[mEffectCount++] = effect;

    effect->AttachChild(this);

    // Step interval; without one every frame counts.
    f32 interval = mAtrScale.y;
    if (interval < 0.5f) {
        interval = 1.0f;
    }

    // At night, unless the animation gives a channel.
    if (CTaskREvtSequence::isNight()) {
        effect->mChannel = 7;
    }

    effect->setSkip(mAtrScale.x, interval);

    if (mBind->mPriority >= 0) {
        effect->mPriority = (u8)mBind->mPriority;
    }

    // The name is not used.
    IEffectAct* act = CTaskREvtSequence::findEffectAct(mBind->mNameId);
    ml::FixStr<32> nameBuf;
    if (act != nullptr) {
        nameBuf = act->getName();
    }

    // Mark the effect as spawned this frame
    mSpawned = 1;
    mLastFrame = CTaskREvtSequence::getStepFrame();

    // Colour mode of a monochrome picture
    if (mMonochrome == 1) {
        switch (mMonoRgb) {
        case 0:
            effect->mColorChannel = COLOR_CHANNEL_RED;
            break;
        case 1:
            effect->mColorChannel = COLOR_CHANNEL_GREEN;
            break;
        case 2:
            effect->mColorChannel = COLOR_CHANNEL_BLUE;
            break;
        }
    } else {
        effect->mColorChannel = COLOR_CHANNEL_ALL;
    }

    return 1;
}

void cf::CREvtEffect::updateEffects() {
    if (mBind != nullptr) {
        // The model that the effects are bound to.
        IEffectAct* act = nullptr;
        s32 nameId = mBind->mNameId;
        if (nameId >= 0) {
            act = CTaskREvtSequence::findEffectAct(nameId);
        }

        // Push the current anim state into every running effect.
        for (int i = 0; i < mEffectCount; i++) {
            CSchedule* effect = mEffects[i];

            effect->mSpeed = mAtrTranslate.x;
            effect->mPos = mEffTranslate;
            effect->mRot = mEffRotate * (ml::pi / 180.0f);
            effect->mScale = mEffScale;
            effect->mColor = mColor;

            // The channel, when there is one.
            if (mAtrScale.z > 0.1f) {
                effect->mChannel = (u8)(int)(0.1f + mAtrScale.z);
            }

            // An effect is invisible until the model it is bound to has its matrices.
            if (effect->mAct == nullptr && act != nullptr) {
                if (act->isMtxReady()) {
                    effect->mFlags.mVisible = 1;
                    effect->mAct = act;
                } else {
                    effect->mFlags.mVisible = 0;
                }
            }
        }

        // Time goes on: the next frame may start an effect again.
        if (mSpawned != 0 &&
            gmScene->getFrameDelta() >= 0.001f) {
            mSpawned = 0;
        }

        // And so may the last one, when the sequence comes back to it.
        if (gmScene->getFrameDelta() >= 0.001f &&
            mLastFrame != CTaskREvtSequence::getStepFrame()) {
            mLastFrame = -1;
        }
    }
}

// Takes the animation of a step; the model that it moves is made for the first one.
void cf::CREvtEffect::setEventData(nw4r::g3d::ResFileData* data, const EvtSeqEffectBind* bind) {
    if (mAnim != nullptr) {
        releasePrevAnim();

        mPrevAnim = mAnim;
        mAnim = nullptr;

        // A cut ends all effects.
        if (!CREvtCamera::isSameShot()) {
            while (mEffectCount != 0) {
                mEffects[0]->Retire();
            }
        }

        mLastFrame = -1;

        if (data == nullptr && mModel != nullptr) {
            CScn::releaseItem(mModel);
            mModel = nullptr;
        }
    }

    if (data != nullptr) {
        if (mModel == nullptr) {
            StaticDataHandle handle;
            CLibStaticData::getStaticFileData("EFF", &handle, nullptr);

            mModel = createScnItemModelNw4r(gmScene, static_cast<nw4r::g3d::ResFileData*>(handle.data), 1, 1, 0, 0x50);
            mModel->setAnimSpeed(0.0f);
            mModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);

            mAtrNode = mModel->getNodeMtx(effAtr);
            mEffNode = mModel->getNodeMtx(eff);
            mTgtNode = mModel->getNodeMtx(effTgt);

            // One local for the three calls.
            CScnItemModel* animModel = mModel;
            mEffNodeId = animModel->getNodeId(eff);
            mAtrNodeId = animModel->getNodeId(effAtr);
            mTgtNodeId = animModel->getNodeId(effTgt);

            mModel->setWholeFrames(1);
        }

        CScnItemAnim* anim = gmScene->createItemAnim(data, nullptr);
        mAnim = anim;
        if (anim != nullptr) {
            mModel->playChrAnim(anim, 0, 0, 0, 1, -1);

            // mAnim is read again for each call.
            mMonochrome = 0;
            mMonoRgb = 0;
            EvtSeqGetUserInt(mAnim, "Monochrome", &mMonochrome);
            EvtSeqGetUserInt(mAnim, "MonoRGB", &mMonoRgb);
        }
    }

    mBind = bind;
}

// The effect is gone: takes it out of the array.
void cf::CREvtEffect::OnScheduleDelete(CSchedule* effect) {
    for (int i = 0; i < mEffectCount; i++) {
        if (mEffects[i] == effect) {
            effect->DetachChild(this);

            // Shift the remaining effects down and drop the count
            for (; i < mEffectCount - 1; i++) {
                mEffects[i] = mEffects[i + 1];
            }
            mEffectCount = mEffectCount - 1;
            break;
        }
    }
}

CScnItemModel* cf::CREvtEffect::getModel() {
    return mModel;
}

void cf::CREvtEffect::start() {
}

