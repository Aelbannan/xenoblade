#include <types.h>
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnMem.hpp"
#include "monolib/scn/CScnRootNw4r.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "monolib/scn/CScnBloomView.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include <stdlib.h>
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"

CScnRootNw4r::CScnRootNw4r(CScn* scn, const ScnInitParam* param) : CScnRoot(scn) {
    mScnRoot = nullptr;
    mBloom = nullptr;
    mFrameDone = 0;
    mRedrawReq = 0;
    mGroupNo = 0;
    mPairCount = 0;
    mQueuedCount = 0;
    mAllocTail = 0;
    mGroup[0].mHandle = mtl::INVALID_HANDLE;
    mGroup[1].mHandle = mtl::INVALID_HANDLE;
    mGroup[2].mHandle = mtl::INVALID_HANDLE;
    mGroup[3].mHandle = mtl::INVALID_HANDLE;

    f32 smallPercent = 20.0f;
    u32 maxScnObj = 200;
    u16 groupMax[10];
    for (u32 i = 0; i < 10; i++) {
        groupMax[i] = 160;
    }

    if (param != nullptr) {
        smallPercent = param->mSmallPercent;
        maxScnObj = param->mMaxScnObj;
        for (u32 i = 0; i < 10; i++) {
            groupMax[i] = param->mGroupMax[i];
        }
    }

    // Size the scene-root buffers from the owning region's size.
    smallPercent *= 0.01f;
    CScnMem* mem = mpScn->mMem;
    s32 memSize = labs(mem->mAllocSize);

    s32 sizeS = ((s32)((f32)memSize * smallPercent) & 0x1F)
                    ? (s32)((f32)memSize * smallPercent) + 0x20 - ((s32)((f32)memSize * smallPercent) & 0x1F)
                    : (s32)((f32)memSize * smallPercent);
    s32 size = memSize - sizeS;
    s32 sizeP = 0;
    if (size >= 0x80000) {
        sizeP = (s32)((f32)size * 0.08f);
        if (sizeP & 0xF) {
            sizeP = sizeP + 0x10 - (sizeP & 0xF);
        }
        size -= sizeP;
    }

    // Four regions of the scene's memory, or MEM2 when it gets none.
    if (smallPercent > 0.0f) {
        mGroup[0].mHandle = mtl::MemManager::create(mem->mAllocId, size - 0x100, "NW4R Mem");
    } else {
        mGroup[0].mHandle = mtl::MemManager::getHandleMEM2();
    }
    mGroup[0].mFuncs.allocFunc = (MEMAllocatorAllocFunc)RootNw4r_AllocBuf;
    mGroup[0].mFuncs.freeFunc = (MEMAllocatorFreeFunc)RootNw4r_FreeBuf;
    mAlloc[0].funcs = &mGroup[0].mFuncs;
    mAlloc[0].heap = nullptr;
    mAlloc[0].heapParam1 = (u32)this;
    mAlloc[0].heapParam2 = mGroup[0].mHandle;

    if (smallPercent > 0.0f) {
        mGroup[1].mHandle = mtl::MemManager::create(mpScn->mMem->mAllocId, sizeP - 0x100, "NW4R Mem(P)");
    } else {
        mGroup[1].mHandle = mtl::MemManager::getHandleMEM2();
    }
    mGroup[1].mFuncs.allocFunc = (MEMAllocatorAllocFunc)RootNw4r_AllocBuf;
    mGroup[1].mFuncs.freeFunc = (MEMAllocatorFreeFunc)RootNw4r_FreeBuf;
    mAlloc[1].funcs = &mGroup[1].mFuncs;
    mAlloc[1].heap = nullptr;
    mAlloc[1].heapParam1 = (u32)this;
    mAlloc[1].heapParam2 = mGroup[1].mHandle;

    if (smallPercent > 0.0f) {
        mGroup[2].mHandle = mtl::MemManager::create(mpScn->mMem->mAllocId, sizeS - 0x100, "NW4R Mem(S)");
    } else {
        mGroup[2].mHandle = mtl::MemManager::getHandleMEM2();
    }
    mGroup[2].mFuncs.allocFunc = (MEMAllocatorAllocFunc)RootNw4r_AllocBuf;
    mGroup[2].mFuncs.freeFunc = (MEMAllocatorFreeFunc)RootNw4r_FreeBuf;
    mAlloc[2].funcs = &mGroup[2].mFuncs;
    mAlloc[2].heap = nullptr;
    mAlloc[2].heapParam1 = (u32)this;
    mAlloc[2].heapParam2 = mGroup[2].mHandle;

    if (smallPercent > 0.0f) {
        mGroup[3].mHandle = mtl::MemManager::create(mGroup[2].mHandle, sizeS / 2, "NW4R Mem(A)");
    } else {
        mGroup[3].mHandle = mtl::MemManager::getHandleMEM2();
    }
    mGroup[3].mFuncs.allocFunc = (MEMAllocatorAllocFunc)RootNw4r_AllocBuf;
    mGroup[3].mFuncs.freeFunc = (MEMAllocatorFreeFunc)RootNw4r_FreeBuf;
    mAlloc[3].funcs = &mGroup[3].mFuncs;
    mAlloc[3].heap = nullptr;
    mAlloc[3].heapParam1 = (u32)this;
    mAlloc[3].heapParam2 = mGroup[3].mHandle;

    // MEM1 and MEM2.
    mFuncs[0].allocFunc = (MEMAllocatorAllocFunc)RootNw4r_AllocBuf;
    mFuncs[0].freeFunc = (MEMAllocatorFreeFunc)RootNw4r_FreeBuf;
    mAlloc[4].funcs = &mFuncs[0];
    mAlloc[4].heap = nullptr;
    mAlloc[4].heapParam1 = (u32)this;
    mAlloc[4].heapParam2 = mtl::MemManager::getHandleMEM1();

    mFuncs[1].allocFunc = (MEMAllocatorAllocFunc)RootNw4r_AllocBuf;
    mFuncs[1].freeFunc = (MEMAllocatorFreeFunc)RootNw4r_FreeBuf;
    mAlloc[5].funcs = &mFuncs[0];
    mAlloc[5].heap = nullptr;
    mAlloc[5].heapParam1 = (u32)this;
    mAlloc[5].heapParam2 = mtl::MemManager::getHandleMEM2();

    mScnRoot = nw4r::g3d::ScnRoot::Construct(&mAlloc[1], nullptr, 10, maxScnObj, 0x20, 4);

    mBloom = new (getGroupHandle()) CScnBloomView(scn);

    // The draw groups. The object itself gets their callbacks.
    for (u32 i = 0; i < 10; i++) {
        MEMAllocator* alloc = (mGroup[2].mHandle == mtl::INVALID_HANDLE)
                                  ? &mAlloc[0]
                                  : &mAlloc[2];
        nw4r::g3d::ScnGroup* group = nw4r::g3d::ScnGroup::Construct(alloc, nullptr, groupMax[i]);
        mScnRoot->PushBack(group);
        group->SetScnObjCallback(this);
        group->EnableScnObjCallbackTiming(nw4r::g3d::ScnObj::CALLBACK_TIMING_A);
        group->EnableScnObjCallbackExecOp(nw4r::g3d::ScnObj::EXECOP_CALC_WORLD);
    }

}

u32 CScnRootNw4r::getGroupHandle() {
    u32 handle = mGroup[2].mHandle;
    u32 result;
    if (handle != mtl::INVALID_HANDLE) {
        result = handle;
    } else {
        result = getBaseHandle();
    }
    return result;
}

// Destroys what is still in the scene.
CScnRootNw4r::~CScnRootNw4r() {
    while (mScnRoot->Size() != 0) {
        nw4r::g3d::G3dObj::DynamicCast<nw4r::g3d::ScnGroup>(mScnRoot->PopBack())->Destroy();
    }
    mScnRoot->Destroy();

    CScnBloomView* bloom = mBloom;
    mScnRoot = nullptr;
    if (bloom != nullptr) {
        delete bloom;
        mBloom = nullptr;
    }

    if (mGroup[0].mHandle != mtl::MemManager::getHandleMEM2()) {
        mtl::MemManager::erase(mGroup[0].mHandle);
    }
    mGroup[0].mHandle = mtl::INVALID_HANDLE;

    if (mGroup[1].mHandle != mtl::MemManager::getHandleMEM2()) {
        mtl::MemManager::erase(mGroup[1].mHandle);
    }
    mGroup[1].mHandle = mtl::INVALID_HANDLE;

    if (mGroup[3].mHandle != mtl::MemManager::getHandleMEM2()) {
        mtl::MemManager::erase(mGroup[3].mHandle);
    }
    mGroup[3].mHandle = mtl::INVALID_HANDLE;

    if (mGroup[2].mHandle != mtl::MemManager::getHandleMEM2()) {
        mtl::MemManager::erase(mGroup[2].mHandle);
    }
    mGroup[2].mHandle = mtl::INVALID_HANDLE;

}

void CScnRootNw4r::ApplyCamera(CScnItemCamera* cam) {
    nw4r::g3d::Camera camera = mScnRoot->GetCamera(cam->mIndex);
    camera.SetProjectionMtxDirectly((const nw4r::math::MTX44*)&cam->mProjMtx2);
    camera.SetCameraMtxDirectly(*cam->mTransform.mLocalMatInv);

    CGXCacheViewportRect* viewport = CDeviceGX::getCacheInstance()->getViewRectGX();
    camera.SetViewport(viewport->x, viewport->y, viewport->width, viewport->height);

    CGXCache* scissor = CDeviceGX::getCacheInstance();
    camera.SetScissor((u32)scissor->mScissor.mPos.x, (u32)scissor->mScissor.mPos.y,
                      (u32)scissor->mScissor.mSize.x, (u32)scissor->mScissor.mSize.y);

    mScnRoot->SetCurrentCamera(cam->mIndex);
}

void CScnRootNw4r::unqueueModel(CScnItemModel* model) {
    u32 count = mQueuedCount;
    for (u32 i = 0; i < count; i++) {
        if (mQueuedModels[i] == model) {
            for (u32 j = i; j < mQueuedCount - 1; j++) {
                mQueuedModels[j] = mQueuedModels[j + 1];
            }
            mQueuedCount = mQueuedCount - 1;
            return;
        }
    }
}

// Puts the model into its draw group, or into the queue while the scene takes no models. Returns 1
// unless the group refused it.
s32 CScnRootNw4r::addModel(CScnItemModelNw4r* model) {
    u8 canAdd = mpScn->mCanAddModels;
    if (canAdd == 0) {
        mQueuedModels[mQueuedCount++] = model;
        return 1;
    }

    s16 idx = model->mDrawGroup;
    nw4r::g3d::ScnGroup* group = nw4r::g3d::G3dObj::DynamicCast<nw4r::g3d::ScnGroup>((*getScnRoot())[idx]);

    if (model->mGroup != nullptr) {
        if (group->Insert(group->Size(), model->mGroup)) {
            mAttachCount++;
            return 1;
        }
    } else {
        if (group->Insert(group->Size(), model->mScnMdl)) {
            mAttachCount++;
            return 1;
        }
    }
    return 0;
}

// Takes the model out of its draw group. Returns 1 when it was in there.
s32 CScnRootNw4r::removeModel(CScnItemModelNw4r* model) {
    s16 idx = model->mDrawGroup;
    nw4r::g3d::ScnGroup* group = nw4r::g3d::G3dObj::DynamicCast<nw4r::g3d::ScnGroup>((*getScnRoot())[idx]);

    if (model->mGroup != nullptr) {
        if (group->Remove(model->mGroup)) {
            mAttachCount--;
            return 1;
        }
    } else {
        if (group->Remove(model->mScnMdl)) {
            mAttachCount--;
            return 1;
        }
    }
    return 0;
}

void CScnRootNw4r::UpdateFrame() {
    if (mScnRoot == nullptr) {
        return;
    }

    mGroupNo = 0;
    CScn::setCurrentScene(mpScn);

    nw4r::g3d::AnmScn* anm = mScnRoot->mpAnmScn;
    if (anm != nullptr) {
        anm->SetUpdateRate(mpScn->getFrameDelta());
    }

    mpScn->mLgtCtrl->updateSlots();
    mScnRoot->UpdateFrame();
    mScnRoot->CalcWorld();
    mScnRoot->CalcMaterial();
    CScn::setCurrentScene(nullptr);
    mFrameDone = 1;
}

void CScnRootNw4r::DrawFrame() {
    if (mScnRoot == nullptr) {
        return;
    }
    if (mFrameDone == 0) {
        return;
    }

    mpScn->mCamWork->refreshCurrentCamera();

    s32 skip = 0;
    CGXCache* cache = (CGXCache*)CDeviceGX::getCacheInstance();
    if (cache->mScissor.mSize.x <= 0 || cache->mScissor.mSize.y <= 0) {
        skip = 1;
    }
    if (skip != 0) {
        return;
    }

    ICulling* culling = mpScn->mCulling;
    if (culling != nullptr) {
        culling->update(mpScn->findCamera(-1));
    }

    mpScn->mLgtCtrl->updateFilters();
    mpScn->mLightMan->apply();
    mpScn->mFogMan->applyFog();
    mpScn->mItemPool->applyAll();

    mScnRoot->CalcView();
    mScnRoot->GatherDrawScnObj();

    DrawDispatch(0);
    DrawDispatch(1);

    mpScn->mLgtCtrl->useOutdoorFog();
}

// Phase 0 draws the scene, phase 1 redraws it when an item asks for it and applies the bloom.
void CScnRootNw4r::DrawDispatch(int phase) {
    if (phase == 0) {
        mInBloomPass = 0;
        nw4r::g3d::G3dReset();
        mScnRoot->DrawOpa();
        mScnRoot->DrawXlu();

        CScnItemList* list = mpScn->mItemPool->lookupSubPool(CScnItem::ITEM_MODEL);
        CDeviceGX::getCacheInstance()->resetGXStateA();
        CViewRoot::updateViewRoot();

        if (MaruShadowSetupTexturePipe(mpScn) != 0) {
            for (CScnItemList::iterator it = list->begin(); it != list->end(); ++it) {
                CScnItemModel* item = static_cast<CScnItemModel*>(*it);
                if (item->mPolyShadow != nullptr) {
                    item->mPolyShadow->draw(static_cast<CScnItemModelNw4r*>(item));
                }
            }
        }
    } else if (phase == 1) {
        if (!(mBloom->mFlags & CScnBloomView::FLAG_ON)) {
            return;
        }
        mInBloomPass = 1;

        CScnItemList* list = mpScn->mItemPool->lookupSubPool(CScnItem::ITEM_MODEL);
        // Only the nodes with bloom are shown while the scene is drawn again.
        int pending = mRedrawReq;
        mRedrawReq = 0;
        for (CScnItemList::iterator it = list->begin(); it != list->end(); ++it) {
            pending = (static_cast<CScnItemModel*>(*it)->setBloomNodesOnly(1) | pending) != 0;
        }

        if (pending != 0) {
            mBloom->renderFullRes();
            nw4r::g3d::G3dReset();
            mScnRoot->DrawOpa();
            mScnRoot->DrawXlu();
            mBloom->renderCached();
        } else if (mBloom->mFlags & CScnBloomView::FLAG_BLUR_PASS) {
            mBloom->renderHalfRes();
        }

        for (CScnItemList::iterator it = list->begin(); it != list->end(); ++it) {
            static_cast<CScnItemModel*>(*it)->setBloomNodesOnly(0);
        }
        mInBloomPass = 0;
    }
}

// Puts the queued models into their draw groups.
void CScnRootNw4r::AttachQueued() {
    for (int i = 0; i < mQueuedCount; i++) {
        addModel(mQueuedModels[i]);
    }
    mQueuedCount = 0;
}

MEMAllocator* CScnRootNw4r::getAlloc() { return &mAlloc[0]; }

MEMAllocator* CScnRootNw4r::getAllocP() { return &mAlloc[1]; }

MEMAllocator* CScnRootNw4r::getAllocS() {
    if (mGroup[2].mHandle == mtl::INVALID_HANDLE) return &mAlloc[0];
    return &mAlloc[2];
}

MEMAllocator* CScnRootNw4r::getAllocA() {
    if (mGroup[3].mHandle == mtl::INVALID_HANDLE) return &mAlloc[0];
    return &mAlloc[3];
}

MEMAllocator* CScnRootNw4r::getAllocMEM2() { return &mAlloc[5]; }

// Falls back to MEM2 when the region is nearly full.
void* RootNw4r_AllocBuf(MEMAllocator* alloc, u32 size) {
    CScnRootNw4r* root = (CScnRootNw4r*)alloc->heapParam1;
    u32 handle = alloc->heapParam2;
    u8 tail = root->mAllocTail;

    if (mtl::MemManager::getMaxAllocSize(handle) < size * 2) {
        handle = mtl::MemManager::getHandleMEM2();
        tail = 1;
    }

    if (tail != 0) {
        return mtl::MemManager::allocate_tail(handle, size, 0x20);
    }
    return mtl::MemManager::allocate_head(handle, size, 0x20);
}

void RootNw4r_FreeBuf(MEMAllocator* alloc, void* p) {
    if (p != nullptr) {
        mtl::MemManager::deallocate(p);
    }
}

void CScnRootNw4r::ExecCallback_CALC_WORLD(nw4r::g3d::ScnObj::Timing timing,
                                           nw4r::g3d::ScnObj* obj, u32 param,
                                           void* info) {
    if (obj != nullptr) {
        obj->IsDerivedFrom(nw4r::g3d::ScnGroup::GetTypeObjStatic());
    }

    for (u32 i = 0; i < mPairCount; i++) {
        if (mRenderPairGroups[i] == mGroupNo) {
            mRenderPairs[i]->cbRenderPair(mpScn, mGroupNo);
        }
    }
    mGroupNo = mGroupNo + 1;
}

void CScnRootNw4r::AddPair(IScnRenderPair* cb, u32 group) {
    mRenderPairs[mPairCount] = cb;
    mRenderPairGroups[mPairCount++] = group;
}

void CScnRootNw4r::RemovePair(IScnRenderPair* cb, s32 group) {
    u32 count = mPairCount;
    for (u32 i = 0; i < count; i++) {
        IScnRenderPair* cur = mRenderPairs[i];
        if (cur == cb && group == mRenderPairGroups[i]) {
            for (u32 j = i; j < mPairCount - 1; j++) {
                mRenderPairs[j] = mRenderPairs[j + 1];
                mRenderPairGroups[j] = mRenderPairGroups[j + 1];
            }
            mPairCount = mPairCount - 1;
            return;
        }
    }
}

CScnBloomView* CScnRootNw4r::getBloom() { return mBloom; }

u32 CScnRootNw4r::getAllocHandle() {
    u32 handle = mGroup[1].mHandle;
    u32 result;
    if (handle != mtl::INVALID_HANDLE) {
        result = handle;
    } else {
        result = getBaseHandle();
    }
    return result;
}
