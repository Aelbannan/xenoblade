#include "nw4r_g3d.mch"
#include <harness_catalog.h>
#include "monolib/scn/CScn.hpp"
#include <string.h>
#include <monolib/math.hpp>
#include <nw4r/math.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resnode.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include "nw4r/g3d/g3d_scnmdl.h"
#include <nw4r/db/db_assert.h>
#include "libs/monolib/src/scn/CMdlMouth.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// Offset of the mouth pictures in the texture, by how far the mouth is open.
extern const f32 CMdlMouthSrtOffsets[3];

const char* sMouthNodeName = "JUjaw";
const char* sMouthMaterialName = "mtIris03";

CMdlMouth::CMdlMouth() {
    mModel = 0;
    mTalking = 0;
    mNodeId = -1;
    f32 z = 0.0f;
    mPhase = z;
    mPhaseSpeed = z;
    mAmplitude = z;
    mOpen = z;
    mMatId = -1;
    mDelay = 0;
    mScale = 1.0f;
}

CMdlMouth::~CMdlMouth() {}

void CMdlMouth::bindModel(CScnItemModelNw4r* model) {
    mModel = model;
    mTalking = 0;
    mNodeId = -1;
    f32 z = 0.0f;
    mOpen = z;
    mPhase = z;
    mPhaseSpeed = z;
    mAmplitude = z;
    mMatId = -1;
    mDelay = 0;
    mScale = 1.0f;

    nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(model->mResMdl).GetResNode(sMouthNodeName);
    if (node.IsValid()) {
        mNodeId = node.GetID();
        mRestRotZ = node.GetRotate().z;
        addModelCallbackNode(model, mNodeId);
    }

    u32 num = nw4r::g3d::ResMdl(model->mResMdl).GetResMatNumEntries();
    for (u32 i = 0; i < num; i++) {
        const nw4r::g3d::ResMat resMat = nw4r::g3d::ResMdl(model->mResMdl).GetResMat(i);
        const char* nm = resMat.ofs_to_ptr<char>(resMat.ref().name);
        if (strstr(nm, sMouthMaterialName) != NULL) {
            mMatId = resMat.GetID();
            break;
        }
    }
}

void CMdlMouth::setTalking(int talking, int close) {
    if (mTalking != talking) {
        mTalking = talking;
        if (talking != 0) {
            mPhaseSpeed = 0.002f * (f32)ml::math::mtRand(100) + 0.2f;
            mAmplitude = 0.006f * (f32)ml::math::mtRand(100) + 0.2f;
        }
        if (talking != 0) {
            mDelay = 2;
        }
        if (close != 0) {
            if (mTalking == 0) {
                f32 z = 0.0f;
                mOpen = z;
                mPhase = z;
                mPhaseSpeed = z;
                mAmplitude = z;
            }
        }
    }
}

void CMdlMouth::setScale(f32 scale) {
    mScale = scale;
}

int CMdlMouth::applyToNode(u32 nodeId, nw4r::g3d::ChrAnmResult* res) {
    if ((u32)mNodeId != nodeId) {
        return 0;
    }
    if (mTalking != 0 && mDelay > 0) {
        mDelay -= 1;
        if (mDelay > 0) {
            return 0;
        }
    }
    if (mTalking == 0) {
        return 1;
    }
    f32 dt = mModel->mParent->getFrameDelta();
    mPhase = mPhaseSpeed * dt + mPhase;
    if (mPhase > ml::pi) {
        // The swing is over: start the next one.
        mPhase = 0.0f;
        mPhaseSpeed = 0.0f;
        if (mTalking != 0) {
            mPhaseSpeed = 0.002f * (f32)ml::math::mtRand(100) + 0.2f;
            mAmplitude = 0.006f * (f32)ml::math::mtRand(100) + 0.2f;
        }
    }
    nw4r::math::VEC3 v;
    f32 o = mPhase;
    f32 s = nw4r::math::SinFIdx(40.743664f * o);
    mOpen = mAmplitude * s * mScale;
    res->GetRotateDeg(&v);
    v.z = 33.0f * mOpen + v.z;
    res->SetRotateDeg(&v);
    return 1;
}

void CMdlMouth::applyToMaterial() {
    if (mMatId < 0) {
        return;
    }
    if (mTalking != 0 && mDelay > 0) {
        mDelay -= 1;
        if (mDelay > 0) {
            return;
        }
    }
    f32 dt = mModel->mParent->getFrameDelta();
    mPhase = mPhaseSpeed * dt + mPhase;
    if (mPhase > ml::pi) {
        // The swing is over: start the next one.
        mPhase = 0.0f;
        mPhaseSpeed = 0.0f;
        if (mTalking != 0) {
            mPhaseSpeed = 0.002f * (f32)ml::math::mtRand(100) + 0.2f;
            mAmplitude = 0.006f * (f32)ml::math::mtRand(100) + 0.2f;
        }
    }
    f32 o = mPhase;
    f32 s = nw4r::math::SinFIdx(40.743664f * o);
    mOpen = mAmplitude * s * mScale;
    s32 idx = (s32)(4.0f * mOpen);
    if ((u32)idx >= 3) {
        idx = 2;
    }
    nw4r::g3d::ScnMdl* scnMdl = mModel->mScnMdl;
    nw4r::g3d::ScnMdl::CopiedMatAccess cma(scnMdl, (u32)mMatId);
    nw4r::g3d::ResTexSrt srt = cma.GetResTexSrt(false);
    if (srt.IsValid()) {
        f32 t = CMdlMouthSrtOffsets[idx];
        nw4r::math::MTX34 m;
        m._00 = 1.0f;
        m._01 = 0.0f;
        m._02 = 0.0f;
        m._03 = t;
        m._10 = 0.0f;
        m._11 = 1.0f;
        m._12 = 0.0f;
        m._13 = 0.0f;
        m._20 = 0.0f;
        m._21 = 0.0f;
        m._22 = 1.0f;
        m._23 = 0.0f;
        srt.SetEffectMtx(0, &m);
        srt.SetEffectMtx(1, &m);
        srt.SetEffectMtx(2, &m);
    }
}

extern const f32 CMdlMouthSrtOffsets[3] = { 0.0f, 0.25f, 0.5f };
