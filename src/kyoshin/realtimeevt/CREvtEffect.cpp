// TU: kyoshin/realtimeevt/CREvtEffect
// Class: cf::CREvtEffect (CREvtObj + private CScheduleChild at 0x14), size 0x144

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
#include "kyoshin/code_801862C0.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/IEffectAct.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"

static const char* effTgt = "effTgt";
static const char* effAtr = "effAtr";
static const char* eff = "eff";

// C-linkage imports relocated to CREvtEffect.hpp (see the "C-linkage imports"
// section there). This TU still defines the CREvt* functions below.

// Constructor: CREvtObj(1) (effect kind), then the effect fields.
// The nodes and mEffects[] are left uninitialized (retail).
cf::CREvtEffect::CREvtEffect(CREvtParam* param)
    : CREvtObj(1), mPtr18(0), mParam(param), mModel(0), mAnim(0), mPrevAnim(0),
      mBind(0), mEffectCount(0), mEffNodeId(-1), mAtrNodeId(-1), mTgtNodeId(-1) {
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
    mEffectRes = 0;
    mMonochrome = 0;
    mMonoRgb = 0;

    // Load the effect resource and register it
    void* bdatData = CTaskREvtSequence::getResource(param->mBdatId);
    mEffectRes = bdatData;
    if (bdatData != 0) {
        gEffectSystem.EffSched_LoadRes(bdatData);
    }
}

// Destructor. The CREvtObj base dtor and class operator delete
// follow implicitly.
cf::CREvtEffect::~CREvtEffect() {
    releasePrevAnim();

    // Wait for the effect system to release all running effects
    while (mEffectCount != 0) {
        mEffects[0]->Retire();
    }

    // Release the effect resource, animation and model
    if (mEffectRes != 0) {
        gEffectSystem.EffSched_ReleaseRes(mEffectRes);
    }
    if (mAnim != 0) {
        Scn_ReleaseItem(mAnim);
        mAnim = 0;
    }
    if (mModel != 0) {
        Scn_ReleaseItem(mModel);
        mModel = 0;
    }
}

void cf::CREvtEffect::releasePrevAnim() {
    if (mPrevAnim != 0) {
        Scn_ReleaseItem(mPrevAnim);
        mPrevAnim = 0;
    }
}

void cf::CREvtEffect::updateFrame() {
    refreshChrAnim();
    updateEffects();
}

// Updates animation from model's chr results
void cf::CREvtEffect::refreshChrAnim() {
    if (mAnim == 0) {
        return;
    }

    CScnItemModel* model = mModel;

    // Distinct result locals per anim group: each dies after its Get*
    // trio so model (live across all three) can claim r31 (retail).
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

    // Normalize the alpha in mAtrScale.z: keep the integer part and add one
    // when the fractional part is above the 0.9 threshold.
    f32 alpha = mAtrScale.z;
    if (alpha > 0.0f) {
        int intPart = (int)alpha;
        f32 fracPart = alpha - (f32)intPart;
        if (fracPart > 0.9f) {
            fracPart = 1.0f;
        }
        mAtrScale.z = (f32)(int)mAtrScale.z + fracPart;
    }

    // Copy rotate into mColor.rgb and translate.z into mColor.a
    mColor.r = mAtrRotate.x;
    mColor.g = mAtrRotate.y;
    mColor.b = mAtrRotate.z;
    mColor.a = mAtrTranslate.z;

    // "effTgt" animation -> mTgtTranslate
    nw4r::g3d::ChrAnmResult* resultTgt =
        evalModelNodeAnim(model, effTgt, (f32)CTaskREvtSequence::getStepFrame());
    resultTgt->GetTranslate(&mTgtTranslate);

    // Refresh the spawned effects when the translate.y threshold is crossed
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
    if (mEffectRes == 0) {
        return 0;
    }

    // Language gating: default to language 1 when the console language is exotic.
    // lang is kept raw (upper bits garbage) and masked per use, like retail.
    u8 lang = CDeviceSC::getLanguage();
    if (lang > 5) {
        lang = 1;
    }

    // The bdat entry may declare a specific language (bits 24-31)
    u32 langByte = mParam->mLangInfo >> 24;
    if (langByte != lang && langByte != 0xFF && langByte != 0) {
        return 0;
    }

    // Create the effect instance and register it in the slot array
    CSchedule* effect = gEffectSystem.EffRoot_AddSchedReq(mEffectRes, gmScene, 0, 1, 0);
    if (effect == 0) {
        return 0;
    }

    mEffects[mEffectCount++] = effect;

    // Bind to the callback sub-object (self+0x14), null-guarded like retail
    effect->AttachChild(static_cast<CScheduleChild*>(this));

    // Scale: mAtrScale.y clamped below 0.5 to 1.0
    f32 scale = mAtrScale.y;
    if (scale < 0.5f) {
        scale = 1.0f;
    }

    // Culling mode forces effect state 7
    if (CTaskREvtSequence::isNight()) {
        effect->mChannel = 7;
    }

    effect->setSkip(mAtrScale.x, scale);

    // Priority from the bdat entry
    if (mBind->mPriority >= 0) {
        effect->mPriority = (u8)mBind->mPriority;
    }

    // Copy the entry's name into a local buffer
    IEffectAct* nameObj = CTaskREvtSequence::findEventByName(mBind->mNameId);
    ml::FixStr<32> nameBuf;
    if (nameObj != 0) {
        nameBuf = nameObj->getName();
    }

    // Mark the effect as spawned this frame
    mSpawned = 1;
    mLastFrame = CTaskREvtSequence::getStepFrame();

    // Colour mode of a monochrome picture
    if (mMonochrome == 1) {
        switch (mMonoRgb) {
        case 0:
            effect->mColorChannel = 1;
            break;
        case 1:
            effect->mColorChannel = 2;
            break;
        case 2:
            effect->mColorChannel = 3;
            break;
        }
    } else {
        effect->mColorChannel = 0;
    }

    return 1;
}

void cf::CREvtEffect::updateEffects() {
    if (mBind != 0) {
        // Resolve the entry's name object; used for parent binding below.
        IEffectAct* nameObj = 0;
        s32 nameId = mBind->mNameId;
        if (nameId >= 0) {
            nameObj = CTaskREvtSequence::findEventByName(nameId);
        }

        // Push the current anim state into every running effect.
        for (int i = 0; i < mEffectCount; i++) {
            CSchedule* effect = mEffects[i];

            effect->mSpeed = mAtrTranslate.x;
            effect->mPos = mEffTranslate;
            effect->mRot = mEffRotate * (ml::pi / 180.0f);
            effect->mScale = mEffScale;
            effect->mColor = mColor;

            // Alpha byte, rounded up by 0.1.
            if (mAtrScale.z > 0.1f) {
                effect->mChannel = (u8)(int)(0.1f + mAtrScale.z);
            }

            // Bind the effect to the name object's model when it accepts it.
            if (effect->mAct == 0 && nameObj != 0) {
                if (nameObj->isMtxReady()) {
                    effect->mFlags.mVisible = 1;
                    effect->mAct = nameObj;
                } else {
                    effect->mFlags.mVisible = 0;
                }
            }
        }

        // Random chance to clear the spawn flag.
        if (mSpawned != 0 &&
            gmScene->getFrameDelta() >= 0.001f) {
            mSpawned = 0;
        }

        // Invalidate the last-frame cache once per new frame.
        if (gmScene->getFrameDelta() >= 0.001f &&
            mLastFrame != CTaskREvtSequence::getStepFrame()) {
            mLastFrame = -1;
        }
    }
}

void cf::CREvtEffect::initModel(nw4r::g3d::ResFileData* src, const EvtSeqEffectBind* bind) {
    if (mAnim != 0) {
        // Release the previous animation resource (virtual, vtable[4]).
        releasePrevAnim();

        mPrevAnim = mAnim;
        mAnim = 0;

        // Drain remaining effects unless the event system is already doing so.
        if (!CREvtCamera::followsEvent()) {
            while (mEffectCount != 0) {
                mEffects[0]->Retire();
            }
        }

        mLastFrame = -1;

        // Free the old model when no new source is provided.
        if (src == 0 && mModel != 0) {
            Scn_ReleaseItem(mModel);
            mModel = 0;
        }
    }

    if (src != 0) {
        if (mModel == 0) {
            // Load the monochrome layout model from the static archive.
            StaticDataHandle handle;
            CLibStaticData::getStaticFileData("EFF", &handle, 0);

            mModel = createScnItemModelNw4r(gmScene, static_cast<nw4r::g3d::ResFileData*>(handle.data), 1, 1, 0, 0x50);
            mModel->setAnimSpeed(0.0f);
            mModel->mFlags2.set(SCN_MODEL2_PARTS_FULL_SPEED);

            // Bind the three anim nodes by name.
            mAtrNode = mModel->getNodeMtx(effAtr);
            mEffNode = mModel->getNodeMtx(eff);
            mTgtNode = mModel->getNodeMtx(effTgt);

            // Cache the anim node ids; retail keeps the model in a register
            // across all three calls.
            CScnItemModel* animModel = mModel;
            mEffNodeId = animModel->getNodeId(eff);
            mAtrNodeId = animModel->getNodeId(effAtr);
            mTgtNodeId = animModel->getNodeId(effTgt);

            mModel->setWholeFrames(1);
        }

        // Load the animation.
        CScnItemAnim* anim = gmScene->createItemAnim(src, 0);
        mAnim = anim;
        if (anim != 0) {
            mModel->playChrAnim(anim, 0, 0, 0, 1, -1);

            // Read the duration/type properties from the entry (retail reloads
            // mAnim for each call rather than keeping a local alive).
            mMonochrome = 0;
            mMonoRgb = 0;
            EvtSeqResolveAnmChr(mAnim, "Monochrome", &mMonochrome);
            EvtSeqResolveAnmChr(mAnim, "MonoRGB", &mMonoRgb);
        }
    }

    mBind = bind;
}

// The effect ends: takes it out of the list.
void cf::CREvtEffect::OnScheduleDelete(CSchedule* effect) {
    for (int i = 0; i < mEffectCount; i++) {
        if (mEffects[i] == effect) {
            // Detach from the callback sub-object (self+0x14), null-guarded like retail
            effect->DetachChild(static_cast<CScheduleChild*>(this));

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

