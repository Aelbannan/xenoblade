#include <harness_catalog.h>
#include "monolib/scn/CScnNw4r.hpp"
#include "monolib/scn/CScn.hpp"
#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/g3d_anmclr.h>
#include <nw4r/g3d/g3d_anmobj.h>
#include <nw4r/g3d/g3d_anmscn.h>
#include <nw4r/g3d/g3d_anmtexpat.h>
#include <nw4r/g3d/g3d_anmtexsrt.h>
#include <nw4r/g3d/g3d_fog.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/g3d/g3d_scnobj.h>
#include <nw4r/g3d/g3d_scnroot.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/math/math_triangular.h>
#include <revolution/MTX.h>
#include "monolib/math/CCol3.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"
#include <new>
#include "monolib/scn/code_804BD8E8.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "monolib/scn/CScnBloom.hpp"
#include "monolib/scn/CScnBloomView.hpp"
#include "libs/monolib/src/scn/CScnFilterMan.hpp"
#include "monolib/math/CVec4.hpp"
#include "monolib/scn/code_804BF59C.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/reslist.hpp"

CScnEnvLgtCtrlResList::CScnEnvLgtCtrlResList(CScn* owner)
    : mOwner(owner), mCtrls() {
    mBlend = 0;
    mBloom = 0;
    mSceneBloom = 0;
    mBlendTint = 0.4f;
    mBlendLevel = 0.5f;
    mTime = 0;
    mSurfaceCount = 0;
    mCtrls.reserve(mOwner->getGroupHandle(), 8);
    mFlags.clear();
}

CScnEnvLgtCtrlResList::~CScnEnvLgtCtrlResList() {
    for (reslist<IScnEnvCtl*>::iterator it = mCtrls.begin(); it != mCtrls.end(); ++it) {
        if (*it != 0) {
            delete *it;
            *it = 0;
        }
    }
    mCtrls.clear();
    mCtrls.destroy();
    if (mFlags.test(FLAG_FILTERS)) {
        if (mBlend != 0) {
            delete mBlend;
            mBlend = 0;
        }
        if (mBloom != 0) {
            delete mBloom;
            mBloom = 0;
        }
    }
}

// Creates or deletes the blend and bloom filters.
void CScnEnvLgtCtrlResList::enableFilters(int enable) {
    if (enable != 0) {
        if (!mFlags.test(FLAG_FILTERS)) {
            mBlend = new (mOwner->getGroupHandle()) CScnBlend;
            mBloom = new (mOwner->getGroupHandle()) CScnBloom;
            mSceneBloom = mOwner->getBloom();
            mOwner->mFilterMan->appendFilter(mBlend);
            CScnFilter* filter = mBloom;
            mOwner->mFilterMan->appendFilter(filter);
            mFlags.set(FLAG_FILTERS);
            resetFilters();
            mSceneBloom->mFlags &= ~1;
            mBlend->mFlags.reset(2);
            mBloom->mFlags.reset(2);
        }
    } else {
        if (mFlags.test(FLAG_FILTERS)) {
            mOwner->mFilterMan->toggleFilter(mBlend);
            CScnFilter* filter = mBloom;
            mOwner->mFilterMan->toggleFilter(filter);
            if (mBlend != 0) {
                delete mBlend;
                mBlend = 0;
            }
            if (mBloom != 0) {
                delete mBloom;
                mBloom = 0;
            }
            mSceneBloom = 0;
            mFlags.reset(FLAG_FILTERS);
        }
    }
}
void CScnEnvLgtCtrlResList::showBlend(int show) {
    CScnBlend* blend = mBlend;
    if (blend == 0) return;
    if (show != 0)
        blend->mFlags.set(2);
    else
        blend->mFlags.reset(2);
}
void CScnEnvLgtCtrlResList::showSceneBloom(int show) {
    CScnBloomView* bloom = mSceneBloom;
    if (bloom == 0) return;
    if (show != 0)
        bloom->mFlags |= 1;
    else
        bloom->mFlags &= ~1;
}

// Steps every controller. Returns whether there is one.
u32 CScnEnvLgtCtrlResList::advanceControllers() {
    u32 ret = 0;
    for (reslist<IScnEnvCtl*>::iterator it = mCtrls.begin(); it != mCtrls.end(); ++it) {
        f32 delta = mOwner->getFrameDelta();
        (*it)->advance(delta);
        ret = 1;
    }
    if (ret != 0) {
        mFlags.set(FLAG_ADVANCED);
    } else {
        mFlags.reset(FLAG_ADVANCED);
    }
    return ret;
}

// Resets the slots of `env` and lets every controller fill them, seen from the current camera.
void CScnEnvLgtCtrlResList::dispatchEnv(CLightEnv* env) {
    CScnItemCamera* camView = mOwner->mCamWork->findItem(mOwner->mCamWork->mCamId);
    ml::CCol4 ambient;
    ml::CCol4 color;
    for (u32 i = 0; i < 4; i++) {
        env->selectSlot(i);
        color.r = 0.0f;
        color.g = 0.0f;
        color.b = 0.0f;
        color.a = 1.0f;
        env->blendSlotAmbient(&color);
        env->resetSlotIndex();
    }
    CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
    while (node != mCtrls.mStartNodePtr) {
        if (node->mItem->isRunning()) {
            node->mItem->exportAmbient(env);
            if (node->mItem->getMapAmbient(&ambient)) {
                mOwner->mVirtualLight->setMapAmbient(&ambient, 1.0f);
            }
            if (node->mItem->getIndoorAmbient(&ambient)) {
                mOwner->mVirtualLight->setIndoorAmbient(&ambient, 1.0f);
            }
        }
        node = node->mNext;
    }
    node = mCtrls.mStartNodePtr->mPrev;
    while (node != mCtrls.mStartNodePtr) {
        if (node->mItem->isRunning()) {
            node->mItem->exportLights(env, &camView->mTransform.mPrevPos);
        }
        node = node->mPrev;
    }
}

// Collects the ambient colour and the lights around `pos` from every controller.
void CScnEnvLgtCtrlResList::exportToModel(CScnEnvLgtData* data, const ml::CVec3* pos,
                   float radius) {
    u32 count = 0;
    data->clearLights();
    CScnEnvLgtCtrlListNode* node;
    for (node = mCtrls.mStartNodePtr->mNext; node != mCtrls.mStartNodePtr; node = node->mNext) {
        if (node->mItem->isRunning()) {
            node->mItem->exportModelAmbient(data);
        }
    }
    for (node = mCtrls.mStartNodePtr->mPrev; node != mCtrls.mStartNodePtr; node = node->mPrev) {
        if (node->mItem->isRunning()) {
            count = node->mItem->exportModelLights(data, pos, count, radius);
        }
    }
    data->onUpdate();
    data->mLightCount = count;
}

// Sets the time of day, in frames.
void CScnEnvLgtCtrlResList::setTime(u32 time) {
    CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
    while (node != mCtrls.mStartNodePtr) {
        node->mItem->setTime(time);
        node = node->mNext;
    }
    mTime = time;
}

// Gives the fog states to the scene and starts with the outdoor fog.
void CScnEnvLgtCtrlResList::importFogs() {
    mFlags.reset(FLAG_INDOOR_FOG);
    mFlags.set(FLAG_OUTDOOR_FOG);
    CScn* owner;
    CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
    while (node != mCtrls.mStartNodePtr) {
        if (node->mItem->isRunning()) {
            owner = mOwner;
            node->mItem->importFogs(getScnG3dRoot(owner), owner->mFogMan->mMonochrome);
        }
        node = node->mNext;
    }
}

void CScnEnvLgtCtrlResList::loadModelLights(CScnEnvLgtData* lights) {
    mOwner->mLightMan->loadModelLights(lights);
}

// Back to the lights of the scene and the outdoor fog. Fog 30 is pushed out of sight.
void CScnEnvLgtCtrlResList::loadSceneLights() {
    mOwner->mLightMan->loadSceneLights();
    mFlags.reset(FLAG_NO_FOG);
    if (!mFlags.test(FLAG_OUTDOOR_FOG)) {
        CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
        while (node != mCtrls.mStartNodePtr) {
            if (node->mItem->isRunning()) {
                node->mItem->loadOutdoorFog(getScnG3dRoot(mOwner));
            }
            node = node->mNext;
        }
        mFlags.set(FLAG_OUTDOOR_FOG);
        mFlags.reset(FLAG_INDOOR_FOG);
    }
    if (mFlags.test(FLAG_FOG_30)) {
        GXColor col = {0xFF, 0xFF, 0xFF, 0xFF};
        nw4r::g3d::Fog fog = getScnG3dRoot(mOwner)
                ->GetFog(0x1e);
        fog.SetFogType(GX_FOG_NONE);
        GXColor colParam = col;
        fog.SetFogColor(colParam);
        fog.SetZ(1000000.0f, 1000001.0f);
        fog.SetNearFar(1000000.0f, 1000001.0f);
    }
}

void CScnEnvLgtCtrlResList::useIndoorFog() {
    mFlags.reset(FLAG_NO_FOG);
    if (!mFlags.test(FLAG_INDOOR_FOG)) {
        CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
        while (node != mCtrls.mStartNodePtr) {
            if (node->mItem->isRunning()) {
                node->mItem->loadIndoorFog(getScnG3dRoot(mOwner));
            }
            node = node->mNext;
        }
        mFlags.set(FLAG_INDOOR_FOG);
        mFlags.reset(FLAG_OUTDOOR_FOG);
    }
}

void CScnEnvLgtCtrlResList::useOutdoorFog() {
    mFlags.reset(FLAG_NO_FOG);
    if (!mFlags.test(FLAG_OUTDOOR_FOG)) {
        CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
        while (node != mCtrls.mStartNodePtr) {
            if (node->mItem->isRunning()) {
                node->mItem->loadOutdoorFog(getScnG3dRoot(mOwner));
            }
            node = node->mNext;
        }
        mFlags.set(FLAG_OUTDOOR_FOG);
        mFlags.reset(FLAG_INDOOR_FOG);
    }
}

void CScnEnvLgtCtrlResList::useNoFog() {
    mFlags.reset(FLAG_INDOOR_FOG | FLAG_OUTDOOR_FOG);
    if (!mFlags.test(FLAG_NO_FOG)) {
        mFlags.set(FLAG_NO_FOG);
        nw4r::g3d::ScnRoot* root = getScnG3dRoot(mOwner);
        nw4r::g3d::Fog fog = root->GetFog(0);
        fog.SetFogType(GX_FOG_NONE);
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

void CScnEnvLgtCtrlResList::blendFogs(float indoorRate) {
    mFlags.reset(FLAG_INDOOR_FOG | FLAG_OUTDOOR_FOG | FLAG_NO_FOG);
    CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
    while (node != mCtrls.mStartNodePtr) {
        if (node->mItem->isRunning()) {
            node->mItem->loadBlendedFog(getScnG3dRoot(mOwner), indoorRate);
        }
        node = node->mNext;
    }
}

// Creates the controller of an 'STGL' resource. An exclusive one suspends the controllers that do not
// have FLAG_KEEP; the only controller gets the light that the flash follows.
IScnEnvCtl* CScnEnvLgtCtrlResList::createController(void* data, s32 lightCap) {
    reslist<IScnEnvCtl*>* list = &mCtrls;
    IScnEnvCtl* obj = createEnvLgtCtrl(
        mOwner->getGroupHandle(), static_cast<CScnEnvLgtCtrlHeader*>(data), lightCap);
    if (obj != NULL) {
        list->push_back(obj);
        mFlags.set(FLAG_HAS_CONTROLLERS);
        if (obj->isExclusive()) {
            for (CScnEnvLgtCtrlListNode* n = mCtrls.mStartNodePtr->mNext;
                 n != mCtrls.mStartNodePtr; n = n->mNext) {
                if (n->mItem->isKept() == 0) {
                    n->mItem->setSuspended(1);
                }
            }
        }
    }
    resetFilters();
    if (list->size() == 1) {
        for (CScnEnvLgtCtrlListNode* n = mCtrls.mStartNodePtr->mNext; n != mCtrls.mStartNodePtr; n = n->mNext) {
            n->mItem->pickFlashLight(1);
        }
    }
    return obj;
}

// Deletes a controller. The others resume when no exclusive controller is left.
void CScnEnvLgtCtrlResList::removeController(IScnEnvCtl* target) {
    CScnEnvLgtCtrlListNode* node;
    bool freed = false;
    if (target != NULL) {
        CScnEnvLgtCtrlListNode* sentinel = mCtrls.mStartNodePtr;
        node = sentinel->mNext;
        while (node != sentinel && node->mItem != target) {
            node = node->mNext;
        }
        if (node != sentinel) {
            if (node->mItem->isExclusive() != 0) {
                freed = true;
            }
            IScnEnvCtl* item = node->mItem;
            if (item != 0) {
                delete item;
                node->mItem = 0;
            }
            CScnEnvLgtCtrlListNode* prev = node->mPrev;
            CScnEnvLgtCtrlListNode* next = node->mNext;
            prev->mNext = next;
            next->mPrev = prev;
            node->mNext = 0;
        }
    }
    if (freed) {
        node = mCtrls.mStartNodePtr->mNext;
        while (node != mCtrls.mStartNodePtr) {
            if (node->mItem->isExclusive() != 0) {
                freed = false;
                break;
            }
            node = node->mNext;
        }
        if (freed) {
            node = mCtrls.mStartNodePtr->mNext;
            while (node != mCtrls.mStartNodePtr) {
                node->mItem->setSuspended(0);
                node = node->mNext;
            }
        }
    }
    CScnEnvLgtCtrlListNode* n;
    int count;
    CScnEnvLgtCtrlListNode* sentinel = mCtrls.mStartNodePtr;
    n = sentinel->mNext;
    count = 0;
    while (n != sentinel) {
        n = n->mNext;
        count++;
    }
    if (count == 0) {
        mFlags.reset(FLAG_HAS_CONTROLLERS);
    }
    resetFilters();
}

// Blends to flash slot `slot` - 1, or back when it is 0, over `duration` frames.
void CScnEnvLgtCtrlResList::setFlash(s32 slot, float duration) {
    if (slot != 0) {
        CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
        while (node != mCtrls.mStartNodePtr) {
            if (node->mItem->isRunning()) {
                node->mItem->setFlash(1, slot - 1, duration);
            }
            node = node->mNext;
        }
    } else {
        CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
        while (node != mCtrls.mStartNodePtr) {
            if (node->mItem->isRunning()) {
                node->mItem->setFlash(0, 0, duration);
            }
            node = node->mNext;
        }
    }
}

// Switches a light on (`clear`) or off.
void CScnEnvLgtCtrlResList::setLightBit(int bit, int clear) {
    CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
    while (node != mCtrls.mStartNodePtr) {
        node->mItem->enableLight(bit, clear);
        node = node->mNext;
    }
}

// Fades a light in (`dir`) or out over `duration` frames.
void CScnEnvLgtCtrlResList::startLightFade(int slot, int dir, float duration) {
    CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
    while (node != mCtrls.mStartNodePtr) {
        node->mItem->fadeLight(slot, dir, duration);
        node = node->mNext;
    }
}

// Raises and lowers the blend with the time of day, eases both
// levels towards their targets and gives them to the blend filter: the sign of the
// second one picks the blend mode.
void CScnEnvLgtCtrlResList::updateBlend(int indoor) {
    // The blend rises between the first two times and falls between the last two.
    static int riseStart = 0x4650;
    static int riseEnd = 0x5460;
    static int fallStart = 0x10428;
    static int fallEnd = 0x10B30;

    f32 speed = 0.06f;
    f32 level = 0.5f;
    f32 tint;
    if (riseStart >= mTime || fallEnd <= mTime) {
        tint = 0.15f;
    } else if (indoor != 0) {
        tint = 0.15f;
    } else if (riseStart < mTime && mTime < riseEnd) {
        f32 t = (f32)(mTime - riseStart) / (f32)(riseEnd - riseStart);
        tint = 0.4f * t + 0.15f * (1.0f - t);
    } else if (fallStart < mTime && mTime < fallEnd) {
        f32 t = (f32)(mTime - fallStart) / (f32)(fallEnd - fallStart);
        tint = 0.4f * (1.0f - t) + 0.15f * t;
    } else {
        tint = 0.4f;
    }
    mBlendLevel += speed * (level - mBlendLevel);
    mBlendTint += speed * (tint - mBlendTint);
    f32 f2;
    if (mBlendLevel < 0.0f) {
        mBlend->mBlendType = 3;
        f2 = -mBlendLevel;
    } else {
        mBlend->mBlendType = 1;
        f2 = mBlendLevel;
    }
    ml::CCol3 tintColor(mBlendTint, mBlendTint, mBlendTint);
    mBlend->mRect.color = ml::CCol4(1.0f, 1.0f, 1.0f, f2);
    mBlend->mRect.tint = tintColor;
}

// A ray down from the camera tells whether it is indoors; the state follows after more than five
// frames of the other answer. Then
// every light resource in use sets up the filters and the fog, and filters nobody uses are
// turned off.
void CScnEnvLgtCtrlResList::updateFilters() {
    if (mFlags.test(FLAG_ADVANCED)) {
        mOwner->mFogMan->setMode(CScnFogMan::MODE_LIGHT);
    }
    if (!mFlags.test(FLAG_FILTERS)) {
        return;
    }
    CScnCameraMan* cam = mOwner->mCamWork;
    CScnItemCamera* camera = cam->findItem(cam->mCamId);
    int indoor = 0;
    if (mFlags.test(FLAG_TEST_INDOOR)) {
        if (mOwner->mVirtualLight->mEnabled) {
            ml::CVec3 pos = camera->mTransform.mPrevPos + ml::CVec3(0.0f, 1.0f, 0.0f);
            if (ScnColi_QueryVertical(&pos, -20.0f, 0.0f, 0x6a01, 0, 0)) {
                if (ScnColi_IsIndoor()) {
                    indoor = 1;
                    if (!mFlags.test(FLAG_INDOOR)) {
                        if (mSurfaceCount++ <= 5) indoor = 0;
                    } else {
                        mSurfaceCount = 0;
                    }
                } else {
                    indoor = 0;
                    if (mFlags.test(FLAG_INDOOR)) {
                        if (mSurfaceCount++ <= 5) indoor = 1;
                    } else {
                        mSurfaceCount = 0;
                    }
                }
                if (ScnColi_AnyHitHasFlag(0x20)) {
                    mFlags.set(FLAG_GROUND_NO_FOG);
                } else {
                    mFlags.reset(FLAG_GROUND_NO_FOG);
                }
            } else if (mFlags.test(FLAG_INDOOR)) {
                indoor = 1;
            }
            if (indoor != 0) {
                mFlags.set(FLAG_INDOOR);
            } else {
                mFlags.reset(FLAG_INDOOR);
            }
        } else {
            mFlags.reset(FLAG_INDOOR);
        }
    }

    indoor = isIndoor();
    CScnEnvLgtCtrlListNode* node;
    bool hitA = false;
    bool hitB = false;
    mOwner->mVirtualLight->blendIndoor(indoor);
    u32 fog = 0;
    node = mCtrls.mStartNodePtr->mNext;
    while (node != mCtrls.mStartNodePtr) {
        if (node->mItem->isRunning()) {
            hitA = hitA | node->mItem->applyBlend(mBlend, indoor);
            node->mItem->applySceneBloom(mSceneBloom, indoor);
            hitB = hitB | node->mItem->applyBloom(mBloom, indoor);
            node->mItem->getActiveFog(&fog);
        }
        node = node->mNext;
    }
    if (indoor == 0) {
        fog = 0;
    }
    if (mFlags.test(FLAG_FOG_30)) {
        fog = 30;
    }
    mOwner->mFogMan->mActiveFog = fog;
    if (hitB == 0) {
        mBloom->mFlags.reset(2);
    }
    if (hitA == 0) {
        if (mFlags.test(FLAG_TEST_INDOOR)) {
            updateBlend(indoor);
            hitA = 1;
        }
        if (hitA == 0) {
            mBlend->mFlags.reset(2);
        }
    }
}

// Moves the point light slots to the camera.
void CScnEnvLgtCtrlResList::updateSlots() {
    CScnCameraMan* cam = mOwner->mCamWork;
    CScnItemCamera* camView = cam->findItem(cam->mCamId);
    CScnEnvLgtCtrlListNode* node = mCtrls.mStartNodePtr->mNext;
    while (node != mCtrls.mStartNodePtr) {
        if (node->mItem->isRunning()) {
            node->mItem->updateSlots(&camView->mTransform.mPrevPos);
        }
        node = node->mNext;
    }
}

// Default parameters of the filters.
void CScnEnvLgtCtrlResList::resetFilters() {
    if (!mFlags.test(FLAG_FILTERS)) {
        return;
    }
    u32 one = 1;
    u32 maskF = 0xf;
    u32 valEB = 0xeb;
    u32 four = 4;
    u32 zero = 0;

    mSceneBloom->mColor = ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f);
    mSceneBloom->mBlurColor = ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f);
    mSceneBloom->mBlurTint = ml::CVec3(0.5f, 0.5f, 0.5f);
    mSceneBloom->mFlags &= ~4;
    mSceneBloom->mFourTap = one;
    mSceneBloom->mBlurStep = 2.0f;
    mSceneBloom->mPassNum = 3;
    mSceneBloom->mMinLevel = maskF;
    mSceneBloom->mMaxLevel = valEB;
    mSceneBloom->mBlendType = one;
    mSceneBloom->mBlendSrc = four;
    mSceneBloom->mBlendDst = one;
    mSceneBloom->mBlendOp = zero;
    mSceneBloom->mBlurBlendType = one;
    mSceneBloom->mBlurBlendSrc = four;
    mSceneBloom->mBlurBlendDst = one;
    mSceneBloom->mBlurBlendOp = zero;

    mBlend->mBlendType = one;
    mBlend->mBlendSrc = four;
    mBlend->mBlendDst = one;
    mBlend->mBlendOp = zero;
    mBlend->setRenderToTexture(1);
    mBlend->mTexFormat = four;
    mBlend->setHalfSize(1);
    mBlend->mRect.color = ml::CCol4(1.0f, 1.0f, 1.0f, 0.5f);
    mBlend->mRect.tint = ml::CCol3(0.4f, 0.4f, 0.4f);

    mBloom->mBlendType = one;
    mBloom->mBlendSrc = four;
    mBloom->mBlendDst = one;
    mBloom->mBlendOp = zero;
    mBloom->mTexFormat = four;
    mBloom->mBlurTexFormat = four;
    mBloom->mTileDivisor = 8;
    mBloom->CScnBloomBase::mFourTap = zero;
    mBloom->mPassNum = 2;
    mBloom->mBlurStep = 1.5f;
    mBloom->mColor = ml::CCol4(1.0f, 1.0f, 1.0f, 1.0f);
    mBloom->mMinLevel = maskF;
    mBloom->mMaxLevel = valEB;
}
