#include "monolib/work.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnMem.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "libs/monolib/src/scn/CScnFilterMan.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "libs/monolib/src/scn/CScnFrame.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "monolib/scn/CScnFadeMan.hpp"
#include "monolib/scn/CScnRoot.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemId.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "monolib/util/reslist.hpp"
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnIdMan.hpp"
#include "monolib/math/CMat44.hpp"
#include <new>

// Scene the current draw pass belongs to (set around CScnRootNw4r draws and
// while a scene runs its work events).
CScn* sCurrentScene;

CScn::CScn()
    : mParentScene(nullptr), mVirtualLight(nullptr), mItemPool(nullptr), mLightMan(nullptr), mCamWork(nullptr),
      mTexWorkMan(nullptr), mFilterMan(nullptr), mIdMan(nullptr), mFogMan(nullptr), mLgtCtrl(nullptr), mFadeMan(nullptr),
      mFrame(nullptr), mMem(nullptr), mRoot(nullptr), mCulling(nullptr), unkB8(0), mRenderCBCount(0), mName(true),
      mStopped(0), mDrawEnabled(1), mModelDrawEnabled(1), mMoveStopped(0), mCanAddModels(1), mPalFixed(0) {}

CScn::~CScn() {
    if (mMem != nullptr) {
        delete mMem;
        mMem = nullptr;
    }
}

bool CScn::releaseItem(CScnItem* item) {
    if (item == nullptr) {
        return 1;
    }
    return item->mParent->mItemPool->unlinkAndReleaseItem(item);
}

void CScn::releaseItem(IEffectAct* act) {
    mItemPool->releaseItemByKey(act);
}

CScnItemModel* CScn::loadModel(nw4r::g3d::ResFileData* data, s32 drawGroup, u32 enable) {
    return CScnItemModel::create(this, data, drawGroup, enable, 0);
}

CScnItemModel* CScn::loadModel(nw4r::g3d::ResFileData* data) {
    return CScnItemModel::create(this, data, -1, 0, 0);
}

// The caller's third argument is dead: the relay always passes 8.
IEffectAct* CScn::createModel(nw4r::g3d::ResFileData* data, int) {
    return CScnItemModel::createEffectAct(this, data, 8);
}

CScnItemAnim* CScn::createItemAnim(nw4r::g3d::ResFileData* data, const char* name) {
    return CScnItemAnim::create(this, data, name);
}

CScnItemId* CScn::createItemId(void* data, const char* name) {
    return CScnItemId::create(this, data, name);
}

void CScn::addRenderCB(IScnRender* cb, u32 prio, u32 flag) {
    mRenderCBs[mRenderCBCount].cb = cb;
    mRenderCBs[mRenderCBCount].prio = prio;
    mRenderCBs[mRenderCBCount].flag = flag;

    u32 count = mRenderCBCount + 1;
    mRenderCBCount = count;

    s32 i = count - 2;
    CScn* p = (CScn*)((u8*)this + i * sizeof(ScnRenderCB));
    for (; i >= 0; i--) {
        ScnRenderCB& a = p->mRenderCBs[0];
        ScnRenderCB& b = ((CScn*)((u8*)p + sizeof(ScnRenderCB)))->mRenderCBs[0];
        if (a.prio > b.prio) {
            IScnRender* tmpCb = a.cb;
            s32 tmpPrio = a.prio;
            u8 tmpFlag = a.flag;

            a.cb = b.cb;
            a.prio = b.prio;
            a.flag = b.flag;

            b.cb = tmpCb;
            b.prio = tmpPrio;
            b.flag = tmpFlag;
        }
        p = (CScn*)((u8*)p - sizeof(ScnRenderCB));
    }
}

void CScn::removeRenderCB(IScnRender* cb) {
    for (int i = 0; i < mRenderCBCount; i++) {
        if (mRenderCBs[i].cb == cb) {
            for (; i < mRenderCBCount - 1; i++) {
                mRenderCBs[i] = mRenderCBs[i + 1];
            }
            mRenderCBCount--;
            return;
        }
    }
}

void CScn::addRenderPair(IScnRenderPair* cb, u32 frame) {
    mRoot->AddPair(cb, frame);
}

void CScn::removeRenderPair(IScnRenderPair* cb, s32 frame) {
    mRoot->RemovePair(cb, frame);
}

u32 CScn::getBaseHandle() {
    return mRoot->getBaseHandle();
}

u32 CScn::getAllocHandle() {
    return mRoot->getAllocHandle();
}

u32 CScn::getGroupHandle() {
    return mRoot->getGroupHandle();
}

void CScn::startFade(u32 frames, const ml::CCol4& color) {
    mFadeMan->startFade(frames, color);
}

u32 CScn::isFadeIdle() {
    return mFadeMan->isFadeIdle();
}

ml::CCol4* CScn::getFadeColor() {
    return mFadeMan->getFadeColor();
}

bool CScn::isFadeInDone() {
    bool result = false;
    if (mFadeMan->isFadeIdle()) {
        if (mFadeMan->getFadeColor()->a == 0.0f)
            result = true;
    }
    return result;
}

// Same shape as isFadeInDone but an ordered >= compare against 1.0f.
bool CScn::isFadeOutDone() {
    bool result = false;
    if (mFadeMan->isFadeIdle()) {
        if (mFadeMan->getFadeColor()->a >= 1.0f)
            result = true;
    }
    return result;
}

u32 CScn::isFadeSettled() {
    return mFadeMan->isFadeSettled();
}

void CScn::swapViewParam(CView* view, u32 idx) {
    mCamWork->swapViewParam(view, idx);
}

// Copies the projection matrix of camera `id`.
void CScn::copyProjMtx(ml::CMat44& out, s32 id) {
    out = getCameraMan()->findItem(id)->mProjMtx2;
}

// Get the camera item handle, lazily creating id -1 when missing; returns
// the item's local matrix (+0x9C, sibling Scn_GetCamItemCC returns the
// inverse at +0xCC).
ml::CMat34* CScn::getCameraMtx(s32 id) const {
    CScnItemCamera* r = getCameraMan()->findItem(id);
    if (!r)
        r = getCameraMan()->findItem(-1);
    return &r->mTransform.mLocalMat;
}

// Sibling returning the inverse local matrix (+0xCC).
ml::CMat34* CScn::getCameraMtxInv(s32 id) const {
    CScnItemCamera* r = getCameraMan()->findItem(id);
    if (!r)
        r = getCameraMan()->findItem(-1);
    return &r->mTransform.mLocalMatInv;
}

CScnItemCamera* CScn::findCamera(s32 id) {
    return getCameraMan()->findItem(id);
}

CScnItemCamera* CScn::findViewCamera(CView* view) {
    return getCameraMan()->findViewItem(view);
}

CScnItemCamera* CScn::findViewCamera(CView* view) const {
    return getCameraMan()->findViewItem(view);
}

CView* CScn::getView(s32 id) {
    return static_cast<CView*>(mCamWork->getViewThread((s16)id));
}

// Scene time scale: PAL consoles without the speed fix run at 1.2x.
f32 CScn::getFrameDelta() {
    int pal = 0;
    if (CDeviceVI::isTvFormatPal()) {
        if (mPalFixed == 0)
            pal = 1;
    }
    float mul;
    if (pal != 0)
        mul = 1.2f;
    else
        mul = 1.0f;
    float scale = mFrame->mElapsed;
    return scale * mul;
}

void CScn::setTimeScale(f32 scale) {
    mFrame->mStep = scale;
}

void CScn::setDrawEnabled(u8 flag) {
    mDrawEnabled = flag;
}

void CScn::setModelDrawEnabled(bool flag) { mModelDrawEnabled = flag; }

void CScn::initSubsystems(u32 handle, u32 size, const char* name, const ScnInitParam* param) {
    if (param != nullptr) {
        mInitParam = *param;
    }
    mParentScene = mInitParam.mParentScene;
    mName = name;
    mTexWorkMan = new (mtl::MemManager::getHandleMEM1()) CScnTexWorkMan(
        this, mtl::MemManager::getHandleMEM2(),
        GXGetTexBufferSize(CDeviceVI::getRenderModeObj()->fbWidth,
                           CDeviceVI::getRenderModeObj()->efbHeight + 1,
                           GX_TF_RGBA8, GX_FALSE, 0) * 2);
    mMem = new (CWorkThreadSystem::getWorkMem()) CScnMem();
    mMem->create(this, handle, size);
    mRoot = createScnRootNw4r(this, handle, param);
    u32 group = mRoot->getGroupHandle();
    mFrame = new (group) CScnFrame(this);
    mItemPool = new (group) CScnItemPool(this, 0x180, mInitParam.mMaxAnim, 1, 10, 8);
    mVirtualLight = new (group) CScnVirtualLight(this);
    mCamWork = new (group) CScnCameraMan(this);
    mFogMan = new (group) CScnFogMan(this);
    mLgtCtrl = new (group) CScnEnvLgtCtrlResList(this);
    mFadeMan = new (group) CScnFadeMan(this);
    mLightMan = new (group) CScnLightMan(this);
    mIdMan = new (group) CScnIdMan(this);
    mFilterMan = new (group) CScnFilterMan(this);
}

void CScn::Init() {}

void CScn::Term() {
    if (mFadeMan != nullptr) {
        delete mFadeMan;
        mFadeMan = nullptr;
    }
    if (mFilterMan != nullptr) {
        delete mFilterMan;
        mFilterMan = nullptr;
    }
    if (mTexWorkMan != nullptr) {
        delete mTexWorkMan;
        mTexWorkMan = nullptr;
    }
    if (mIdMan != nullptr) {
        delete mIdMan;
        mIdMan = nullptr;
    }
    if (mLightMan != nullptr) {
        delete mLightMan;
        mLightMan = nullptr;
    }
    if (mFogMan != nullptr) {
        delete mFogMan;
        mFogMan = nullptr;
    }
    if (mLgtCtrl != nullptr) {
        delete mLgtCtrl;
        mLgtCtrl = nullptr;
    }
    if (mCamWork != nullptr) {
        delete mCamWork;
        mCamWork = nullptr;
    }
    if (mVirtualLight != nullptr) {
        delete mVirtualLight;
        mVirtualLight = nullptr;
    }
    if (mItemPool != nullptr) {
        delete mItemPool;
        mItemPool = nullptr;
    }
    if (mFrame != nullptr) {
        delete mFrame;
        mFrame = nullptr;
    }
    if (mRoot != nullptr) {
        delete mRoot;
        mRoot = nullptr;
    }
}

// Runs every scene subsystem's per-frame
// update, gated by the pause/stop flags.
void CScn::Move() {
    if (mStopped == 0 && mMoveStopped == 0) {
        mFrame->update();
        mLgtCtrl->advanceControllers();
        mItemPool->update();
        mFilterMan->update();
        mFadeMan->update();
        mRoot->UpdateFrame();
        mItemPool->lateUpdateModels();
    }
    mCanAddModels = 0;
}

void CScn::Draw() {
    if (mCamWork->syncCameraToView() != 0) {
        CView* view = getView(mCamWork->mCamId);
        if (view == CView::getCurrentView()) {
            if (mStopped == 0) {
                sCurrentScene = this;

                if (mDrawEnabled != 0) {
                    if (mModelDrawEnabled != 0) {
                        mRoot->DrawFrame();
                    }
                }

                for (int i = 0; i < mRenderCBCount; i++) {
                    if (mDrawEnabled != 0 || mRenderCBs[i].flag != 0) {
                        mRenderCBs[i].cb->cbRenderBefore(this);
                    }
                }

                sCurrentScene = nullptr;
                mCanAddModels = 1;
                mRoot->AttachQueued();
            }
        }
    }
    mCanAddModels = 1;
}

// IWorkEvent overrides: the camera manager and the item pool take the events.
bool CScn::WorkEvent3(CEventScript* pEvent) {
    return mCamWork->WorkEvent3(pEvent);
}

bool CScn::WorkEvent4() {
    return mItemPool->WorkEvent4();
}

void CScn::setCurrentScene(CScn* scene) {
    sCurrentScene = scene;
}

CScn* CScn::getCurrentScene() {
    return sCurrentScene;
}

void registerScnCommands() { CScnCameraMan::registerCommands(); }

void unregisterScnCommands() { CScnCameraMan::unregisterCommands(); }

CScnBloomView* CScn::getBloom() {
    return mRoot->getBloom();
}

// Scene factory: builds and registers a CScnNw4r, then initialises its subsystems.
CScnNw4r* CScnNw4r::create(CProcess* parent, const char* name, u32 size, u32 handle, const ScnInitParam* param) {
    ml::FixStr<32> str(true);
    str.format("%s(%s)", "CScn", name);

    // Default handle sentinel: fall back to the MEM1 region handle.
    if ((u32)(handle + 0x10000) == 0xffff) {
        handle = mtl::MemManager::getHandleMEM1();
    }

    CScnNw4r* scn = new (CWorkThreadSystem::getWorkMem()) CScnNw4r();

    scn->Regist(parent, false);
    scn->initSubsystems(handle, size, str.c_str(), param);
    return scn;
}

void CScn::setPalFixed(u8 flag) {
    mPalFixed = flag;
}
