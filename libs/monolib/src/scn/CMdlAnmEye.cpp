#include "nw4r_g3d.mch"
#include <harness_catalog.h>
#include "monolib/scn/CScn.hpp"
#include <string.h>
#include <monolib/math.hpp>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/db/db_assert.h>
#include "libs/monolib/src/scn/CMdlAnmEye.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// Texture offsets of the three pictures: down for the eye, sideways for the iris.
static const f32 sEyeBlinkOffsets[3] = { 0.0f, 0.336f, 0.672f };
static const f32 sIrisBlinkOffsets[3] = { 0.0f, -0.125f, -0.25f };

const char* sEyeMatName = "mtEye";

CMdlAnmEye::CMdlAnmEye() {
    mModel = nullptr;
    mMatCount = 0;
    mBlinkStep = BLINK_STEP_OPEN;
    mBlinkWait = 0;
    mTime = 0.0f;
    mState = EYE_OPEN;
}

CMdlAnmEye::~CMdlAnmEye() {}

// One material of each kind, by the start of its name.
void CMdlAnmEye::bindModel(CScnItemModelNw4r* model) {
    mModel = model;
    u32 num = nw4r::g3d::ResMdl(model->mResMdl)
                  .GetResMatNumEntries();
    for (u32 i = 0; i < num; i++) {
        const nw4r::g3d::ResMat mat = nw4r::g3d::ResMdl(model->mResMdl)
                .GetResMat(i);
        const char* nm = mat.ofs_to_ptr<char>(mat.ref().name);
        if (nm == strstr(nm, sEyeMatName)) {
            mMatIds[mMatCount] = mat.GetID();
            mMatIsIris[mMatCount++] = 0;
            break;
        }
    }
    for (u32 j = 0; j < num; j++) {
        const nw4r::g3d::ResMat mat = nw4r::g3d::ResMdl(model->mResMdl)
                .GetResMat(j);
        const char* nm = mat.ofs_to_ptr<char>(mat.ref().name);
        if (nm == strstr(nm, getIrisMatName())) {
            mMatIds[mMatCount] = mat.GetID();
            mMatIsIris[mMatCount++] = 1;
            if (mMatCount == 2) break;
        }
    }
}

void CMdlAnmEye::setState(u32 state) {
    mState = state;
}

void CMdlAnmEye::update() {
    if (mState == EYE_OFF) return;
    if (mMatCount == 0) return;
    f32 scale = mModel->getAnimSpeed();
    if (mModel->mFlags2.test(SCN_MODEL2_PARTS_FULL_SPEED)) {
        scale = 1.0f;
    }
    f32 dt = mModel->mParent->getFrameDelta();
    f32 v = mTime + scale * dt;
    mTime = v;
    switch (mBlinkStep) {
    case BLINK_STEP_OPEN:
        if (mState == EYE_OPEN) return;
        if (v >= 10.0f || mState == EYE_CLOSED || mState == EYE_HALF_CLOSED) {
            mTime = 0.0f;
            if (ml::math::mtRand(10) != 4 && mState == EYE_BLINK) {
                s32 r = ml::math::mtRand(7) + 12;
                mBlinkWait++;
                if (mBlinkWait < r) return;
            }
            mBlinkWait = 0;
            mBlinkStep++;
        }
        break;
    case BLINK_STEP_HALF_CLOSED:
        if (mState != EYE_HALF_CLOSED && v >= 0.2f) {
            mTime = 0.0f;
            mBlinkStep++;
        }
        break;
    case BLINK_STEP_CLOSED:
        if (v > 0.2f && mState != EYE_CLOSED) {
            mTime = 0.0f;
            mBlinkStep = BLINK_STEP_OPEN;
        }
        break;
    }
    for (s32 i = 0; i < mMatCount; i++) {
        nw4r::g3d::ScnMdl::CopiedMatAccess cma(mModel->mScnMdl, mMatIds[i]);
        nw4r::g3d::ResTexSrt texSrt = cma.GetResTexSrt(false);
        if (!texSrt.IsValid()) continue;
        nw4r::math::MTX34 mtx;
        if (mMatIsIris[i] == 0) {
            f32 offset = sEyeBlinkOffsets[mBlinkStep];
            mtx._00 = 1.0f; mtx._01 = 0.0f; mtx._02 = 0.0f;
            mtx._03 = 0.0f;
            mtx._10 = 0.0f; mtx._11 = 1.0f; mtx._12 = 0.0f;
            mtx._13 = offset;
            mtx._20 = 0.0f; mtx._21 = 0.0f; mtx._22 = 1.0f;
            mtx._23 = 0.0f;
        } else {
            f32 offset = sIrisBlinkOffsets[mBlinkStep];
            mtx._00 = 1.0f; mtx._01 = 0.0f; mtx._02 = 0.0f;
            mtx._03 = -offset;
            mtx._10 = 0.0f; mtx._11 = 1.0f; mtx._12 = 0.0f;
            mtx._13 = 0.0f;
            mtx._20 = 0.0f; mtx._21 = 0.0f; mtx._22 = 1.0f;
            mtx._23 = 0.0f;
        }
        texSrt.SetEffectMtx(0, &mtx);
        texSrt.SetEffectMtx(1, &mtx);
        texSrt.SetEffectMtx(2, &mtx);
    }
}
