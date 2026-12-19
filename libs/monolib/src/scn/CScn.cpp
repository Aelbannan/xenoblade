
// Inline-empty ~IWorkEvent for this TU so MWCC elides the empty base-dtor
// call in CScn::~CScn (retail shape; see IWorkEvent.hpp note).
#define IWORK_EVENT_INLINE_DTOR
#include "monolib/work.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "libs/monolib/src/scn/CScn.hpp"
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
#include <new>

// --- CTTask<CScn> out-of-line specializations ---
// The canonical declared-only template emits no bodies; these explicit
// specializations produce the retail standalone Move__13CTTask<4CScn>Fv /
// Draw__13CTTask<4CScn>Fv / __dt__13CTTask<4CScn>Fv symbols.
template<>
void CTTask<CScn>::Move() {
    if (mMoveFunc) {
        (static_cast<CScn*>(this)->*mMoveFunc)();
    }
}

template<>
void CTTask<CScn>::Draw() {
    if (mDrawFunc) {
        (static_cast<CScn*>(this)->*mDrawFunc)();
    }
}

template<>
CTTask<CScn>::~CTTask() {}

// CScn::~CScn() (retail __dt__4CScnFv). MWCC repoints both vtable pointers
// (+0x10 primary, +0x54 IWorkEvent) at __vt__4CScn, destroys the +0x88
// subobject, then runs the ~CProcess base dtor directly (the empty ~CTTask
// specialization above is elided). The deleting-flag tail (operator delete)
// is emitted automatically because the destructor is virtual.
CScn::~CScn() {
    if (unk88 != NULL) {
        if (unk88 != NULL) {  // twin guard matches retail's paired beq
            ((ScnSubDtor*)unk88)->dtorSlot(1);
        }
        unk88 = NULL;
    }
}

// CScn constructor (retail __ct__4CScnFv). The inlined CTTask<CScn> ctor runs
// the CProcess base ctor, installs __vt__13CTTask<4CScn> and nulls the two
// member-function pointers; MWCC then installs the final __vt__4CScn pair
// (+0x10 / +0x54) before the body zeroes the subsystem slots and seeds the
// timing / render-callback fields.
CScn::CScn() {
    unk58 = 0;
    mVirtualLight = NULL;
    mItemPool = NULL;
    mLightMan = NULL;
    mCamWork = NULL;
    unk6C = NULL;
    mFilterMan = NULL;
    unk74 = NULL;
    mFogMan = NULL;
    mLgtCtrl = NULL;
    mFadeMan = NULL;
    mFrame84 = NULL;
    unk88 = NULL;
    mRoot = NULL;
    unk90 = 0;
    unk98 = 10.0f;
    unk9C = 0x100;
    unkB2 = 0x40;
    for (int i = 0; i < 10; i++) {
        unk9E[i] = 0x50;
    }
    unkB4 = NULL;
    unkB8 = 0;
    mRenderCBCount = 0;      //0x3BC
    unk3C0[0] = 0;
    unk3E0 = 0;
    unk_3E4 = 0;
    unk_3E5 = 1;
    unk_3E6 = 1;
    unk_3E7 = 0;
    unk_3E8 = 1;
    unk_3E9 = 0;
}

extern "C" {
CScn* lbl_eu_80665908;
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
        if ((s32)a.prio > (s32)b.prio) {
            IScnRender* tmpCb = a.cb;
            u32 tmpPrio = a.prio;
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
    s32 count = mRenderCBCount;
    u32 i = 0;

    for (; count > 0; count--) {
        if (mRenderCBs[i].cb == cb) {
            for (; (s32)i < (s32)(mRenderCBCount - 1);) {
                IScnRender* nextCb = mRenderCBs[i + 1].cb;
                i++;
                mRenderCBs[i - 1].cb = nextCb;
                mRenderCBs[i - 1].prio = mRenderCBs[i].prio;
                mRenderCBs[i - 1].flag = mRenderCBs[i].flag;
            }
            mRenderCBCount = mRenderCBCount - 1;
            return;
        }
        i++;
    }
}

// CScn::Init() = empty (retail blr)
void CScn::Init() {}

void CScn::Draw() {
    if (mCamWork->syncCameraToView() != 0) {
        CView* view = (CView*)mCamWork->getViewThread(
            (s16)mCamWork->mCamId);
        if (view == CView::getCurrentView()) {
            if (unk_3E4 == 0) {
                lbl_eu_80665908 = this;

                if (unk_3E5 != 0) {
                    if (unk_3E6 != 0) {
                        mRoot->DrawFrame();
                    }
                }

                s32 i = 0;
                for (; i < (s32)mRenderCBCount;) {
                    if (unk_3E5 != 0 || mRenderCBs[i].flag != 0) {
                        mRenderCBs[i].cb->cbRenderBefore(this);
                    }
                    i += 1;
                }

                lbl_eu_80665908 = 0;
                unk_3E8 = 1;
                mRoot->AttachQueued();
            }
        }
    }
    unk_3E8 = 1;
}


bool Scn_ReleaseItem(CScnItem* item) {
    if (item == 0) {
        return 1;
    }
    return CScnItemPool_unlinkAndReleaseItem(item->mParent->mItemPool, item);
}
void CScn::releaseItem(u32 key) {
    CScnItemPool_releaseItemByKey(mItemPool, key);
}
CScnItemModel* CScn::loadModel(nw4r::g3d::ResFileData* data, s32 param, u32 enable) {
    return simFwdAnimSetup102(this, data, param, enable, 0);
}
CScnItemModel* CScn::loadModel(nw4r::g3d::ResFileData* data) {
    return simFwdAnimSetup102(this, data, -1, 0, 0);
}
// The caller's third argument is dead: the relay always passes 8.
CScnItemModel* CScn::createModel(nw4r::g3d::ResFileData* data, int) {
    return simFwdAnimReset(this, data, 8);
}
CScnItemAnim* CScn::createItemAnim(nw4r::g3d::ResFileData* data, const char* name) {
    return __ct__8049E710(this, data, name);
}
CScnItemId* CScn::createItemId(void* data, const char* name) {
    return __ct__804820F8(this, data, name);
}
void CScn::addRenderPair(IScnRender* cb, u32 frame) {
    mRoot->AddPair(cb, frame);
}
void CScn::removeRenderPair(IScnRender* cb, s32 frame) {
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
// Fetches the camera item for `id` and copies its +0x194 projection matrix
// (MTX44, 16 words) into dest. Per-slot coloring recipe (MWCC_CASES.md
// LODMemMan rule): the hi-word temp is DECLARED first (colors r0 like
// retail) while reads/stores run lo-word first (pins emission order); each
// slot uses a fresh declaration pair so slots 1..7 keep the same colors.
void CScn::copyProjMtx(Mtx44 out, s32 id) {
    ScnCamParams* dest = (ScnCamParams*)out;
    // Camera-item lookup by camera id (CScnCameraMan::findItem).
    CScnItemCamera* item =
        (CScnItemCamera*)mCamWork->findItem(id);
    u32* proj = (u32*)item->mProjMtx2;
    // Decl order colors the temps (hi -> r0, lo -> r4 like retail); the
    // read/store order below pins the emission order (lo word first).
    u32 w1;
    u32 w0 = proj[0];
    w1 = proj[1];
    dest->w[1] = w1;
    dest->w[0] = w0;
    {
        u32 h1;
        u32 l1 = proj[2];
        h1 = proj[3];
        dest->w[3] = h1;
        dest->w[2] = l1;
    }
    {
        u32 h2;
        u32 l2 = proj[4];
        h2 = proj[5];
        dest->w[5] = h2;
        dest->w[4] = l2;
    }
    {
        u32 h3;
        u32 l3 = proj[6];
        h3 = proj[7];
        dest->w[7] = h3;
        dest->w[6] = l3;
    }
    {
        u32 h4;
        u32 l4 = proj[8];
        h4 = proj[9];
        dest->w[9] = h4;
        dest->w[8] = l4;
    }
    {
        u32 h5;
        u32 l5 = proj[10];
        h5 = proj[11];
        dest->w[11] = h5;
        dest->w[10] = l5;
    }
    {
        u32 h6;
        u32 l6 = proj[12];
        h6 = proj[13];
        dest->w[13] = h6;
        dest->w[12] = l6;
    }
    {
        u32 h7;
        u32 l7 = proj[14];
        h7 = proj[15];
        dest->w[15] = h7;
        dest->w[14] = l7;
    }
}
// Get the camera item handle, lazily creating id -1 when missing; returns
// the item's local matrix (+0x9C, sibling Scn_GetCamItemCC returns the
// inverse at +0xCC).
ml::CMat34* CScn::getCameraMtx(s32 id) {
    CScnItemCamera* r = (CScnItemCamera*)mCamWork->getItem(id);
    if (!r)
        r = (CScnItemCamera*)mCamWork->getItem(-1);
    return &r->mTransform.mLocalMat;
}

// Sibling returning the inverse local matrix (+0xCC).
ml::CMat34* CScn::getCameraMtxInv(s32 id) {
    CScnItemCamera* r = (CScnItemCamera*)mCamWork->getItem(id);
    if (!r)
        r = (CScnItemCamera*)mCamWork->getItem(-1);
    return &r->mTransform.mLocalMatInv;
}
CScnItemCamera* CScn::findCamera(s32 id) {
    return (CScnItemCamera*)mCamWork->findItem(id);
}
CScnItemCamera* CScn::findViewCamera(CView* view) {
    return (CScnItemCamera*)mCamWork->findViewItem(view);
}
CScnItemCamera* CScn::getViewCamera(CView* view) {
    return (CScnItemCamera*)mCamWork->getViewItem(view);
}
CView* CScn::getView(s32 id) {
    return static_cast<CView*>(mCamWork->getViewThread((s16)id));
}
// Scene time scale: PAL consoles without the speed fix run at 1.2x.
f32 CScn::getFrameDelta() {
    int pal = 0;
    if (CDeviceVI::isTvFormatPal()) {
        if (unk_3E9 == 0)
            pal = 1;
    }
    float mul;
    if (pal != 0)
        mul = 1.2f;
    else
        mul = 1.0f;
    float scale = mFrame84->mElapsed;
    return scale * mul;
}
// retail: lwz r3,0x84(r3); stfs f1,0xC(r3); blr
void CScn::setTimeScale(f32 scale) {
    mFrame84->mStep = scale;
}
void CScn::setPauseFlag(u8 flag) {
    unk_3E5 = flag;
}
// retail: stb r4,0x3e6(r3); blr
void CScn::setStopFlag(u8 flag) { unk_3E6 = flag; }
// IWorkEvent overrides: forward the event to the camera manager / item pool
// (both IWorkEvent-derived). Overriding a secondary-base virtual makes MWCC
// append these real bodies to the end of __vt__4CScn and route the +0x54
// slots through weak @84@ thunks (see MWCC_CASES "MI: overriding a
// secondary-base virtual").
bool CScn::WorkEvent3(UNKTYPE* event) {
    return mCamWork->WorkEvent3(event);
}
bool CScn::WorkEvent4() {
    return mItemPool->WorkEvent4();
}
void Scn_SetCurrentScene(CScn* scene) {
    lbl_eu_80665908 = scene;
}
extern "C" CScn* Scn_GetCurrentScene() {
    return lbl_eu_80665908;
}
void CamMan_EvalScript0_B3FC();
void CamMan_EvalScript_B408();
void execScriptCode(void) { CamMan_EvalScript0_B3FC(); }
void resetScriptCode(void) { CamMan_EvalScript_B408(); }
// Virtual dispatch target: v_i at vtable offset 8+4*i (MWCC RTTI header).


void CScn::setPalFixFlag(u8 flag) {
    unk_3E9 = flag;
}

CScnBloomView* CScn::getBloom() {
    return mRoot->getBloom();
}


// CScn::Term() (retail Term__4CScnFv). Releases every subsystem handle in
// retail order: each non-null field gets its first virtual slot called with
// flag=1 behind a twin guard (paired beq), then the field is nulled. The
// +0x7C light control is destroyed via a direct destructor call instead.
void CScn::Term() {
    if (mFadeMan != NULL) {
        delete mFadeMan;
        mFadeMan = NULL;
    }
    if (mFilterMan != NULL) {
        delete mFilterMan;
        mFilterMan = NULL;
    }
    if (unk6C != NULL) {
        if (unk6C != NULL) {  // twin guard matches retail's paired beq
            ((ScnTermRelease*)unk6C)->release(1);
        }
        unk6C = NULL;
    }
    if (unk74 != NULL) {
        if (unk74 != NULL) {  // twin guard matches retail's paired beq
            ((ScnTermRelease*)unk74)->release(1);
        }
        unk74 = NULL;
    }
    if (mLightMan != NULL) {
        delete mLightMan;
        mLightMan = NULL;
    }
    if (mFogMan != NULL) {
        delete mFogMan;
        mFogMan = NULL;
    }
    // Direct destructor call, not a virtual dispatch.
    if (mLgtCtrl != NULL) {
        delete mLgtCtrl;
        mLgtCtrl = NULL;
    }
    if (mCamWork != NULL) {
        delete mCamWork;
        mCamWork = NULL;
    }
    if (mVirtualLight != NULL) {
        delete mVirtualLight;
        mVirtualLight = NULL;
    }
    if (mItemPool != NULL) {
        delete mItemPool;
        mItemPool = NULL;
    }
    if (mFrame84 != NULL) {
        delete mFrame84;
        mFrame84 = NULL;
    }
    if (mRoot != NULL) {
        delete mRoot;
        mRoot = NULL;
    }
}
// CScn::Move() (retail Move__4CScnFv). Runs every scene subsystem's per-frame
// update, gated by the pause/stop flags.
void CScn::Move() {
    if (unk_3E4 == 0 && unk_3E7 == 0) {
        mFrame84->update();
        scnLgtStepLightItems(mLgtCtrl);
        mItemPool->update();
        mFilterMan->update();
        mFadeMan->update();
        mRoot->UpdateFrame();
        mItemPool->updateItemD0();
    }
    unk_3E8 = 0;
}
// Scene factory. Retail exports it under the flat, unmangled symbol
// create__8CScnNw4rFv (the public header declares it parameterless even
// though every caller passes five arguments), so the definition keeps the
// flat name via C linkage.

// Flat declarations so the emitted relocations carry the retail names.





extern "C" CScnNw4r* create__8CScnNw4rFv(CProcess* parent, char* name,
                                         u32 arg, u32 handle, void* param) {
    // Inline clear(): mString[0] = 0, mLength = 0 (retail stores, no
    // out-of-line FixStr ctor call).
    ml::FixStr<32> str(true);
    str.format("%s(%s)", "CScn", name);

    // Default handle sentinel: fall back to the MEM1 region handle.
    if ((u32)(handle + 0x10000) == 0xffff) {
        handle = mtl::MemManager::getHandleMEM1();
    }

    CScnNw4r* scn = new (CWorkThreadSystem::getWorkMem()) CScnNw4r();

    ((CProcess*)scn)->Regist(parent, false);
    ((CScn*)scn)->initSubsystems(handle, arg, &str, (u32)param);
    return scn;
}

void CScn::initSubsystems(u32 handle, u32 arg, UNKTYPE* str, u32 param) {
    if (param != 0) {
        ScnInitParam* p = (ScnInitParam*)param;
        *(ScnInitParam*)&unk90 = *p;
    }
    unk58 = unk90;
    char* name = (char*)str;
    unk3E0 = strlen(name);
    strcpy(unk3C0, name);
    unk6C = new (mtl::MemManager::getHandleMEM1()) CScnTexWorkMan(
        (u32)this, mtl::MemManager::getHandleMEM2(),
        GXGetTexBufferSize(CDeviceVI::getRenderModeObj()->fbWidth,
                           CDeviceVI::getRenderModeObj()->efbHeight + 1,
                           6, 0, 0) * 2);
    CScnMem* mem = new (CWorkThreadSystem::getWorkMem()) CScnMem();
    unk88 = mem;
    allocScnMem(mem, (u32)this, handle, arg);
    mRoot = createScnRootNw4r(this, handle, (UNKTYPE*)param);
    u32 group = mRoot->getGroupHandle();
    mFrame84 = new (group) CScnFrame((u32)this);
    mItemPool = new (group) CScnItemPool(this, 0x180, unkB2, 1, 10, 8);
    mVirtualLight = new (group) CScnVirtualLight(this);
    mCamWork = new (group) CScnCameraMan(this);
    mFogMan = new (group) CScnFogMan((u32)this);
    mLgtCtrl = new (group) CScnEnvLgtCtrlResList(this);
    mFadeMan = new (group) CScnFadeMan(this);
    mLightMan = new (group) CScnLightMan(this);
    unk74 = new (group) CScnIdMan(this);
    mFilterMan = new (group) CScnFilterMan(this);
}


