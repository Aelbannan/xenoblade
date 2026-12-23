#include "monolib/core/CViewRoot.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/core/CDesktop.hpp"
#include "monolib/core/CProc.hpp"
#include "monolib/core/CDesktop.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CGXCache.hpp"
#include "monolib/device/CDevice.hpp"
#include "monolib/core/CProcRoot.hpp"
#include "monolib/lib/CLib.hpp"
#include "monolib/work/CWorkUtil.hpp"
#include "monolib/work/CMsgParam.hpp"
#include "monolib/util/MemManager.hpp"
#include "decomp.h"

// sbss data owned by this TU: the root pointer and the render-disable flag.
// The remaining three bytes of the retail 8-byte slot are linker tail padding.
CViewRoot* CViewRoot::spInstance;
u8 CViewRoot::sRenderViewDisabled;

CViewRootPool::CViewRootPool(u32 capacity) {
    mCapacity = capacity;
    mArrayPtr = mEntries;
    mSize = 0;
    mFront = 0;
}

CViewRoot::CViewRoot(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0x80),
      mPool0(0x20), mPool1(0x20), mPool2(0x20) {
    mCurrentView = NULL;
    mAttachedProc0 = NULL;
    mAttachedProc1 = NULL;

    spInstance = this;
    mType = THREAD_CVIEWROOT;

    mViewHistory.reserve(mAllocHandle, 0x80);
    sRenderViewDisabled = 0;
}

// Members are torn down in reverse order after the body: the history
// reslist, then the three render pools (pool2, pool1, pool0), then the
// CWorkThread base.
CViewRoot::~CViewRoot() {
    spInstance = nullptr;
}

CViewRoot* CViewRoot::getInstance() {
    return spInstance;
}

bool CViewRoot::isInitialized() {
    if (spInstance == nullptr) {
        return false;
    }
    return spInstance->isRunning();
}

CView* CViewRoot::getCurrent() {
    CViewRoot* root = getInstance();

    if(root == nullptr){
        return nullptr;
    }

    return root->mCurrentView;
}

void CViewRoot::destroyProc(CProc* proc) {
    CViewRoot* root = getInstance();

    if(root == nullptr){
        return;
    }

    if(root->mAttachedProc1 != proc && root->mAttachedProc0 != proc){
        return;
    }

    root->mAttachedProc1 = nullptr;
    getInstance()->mAttachedProc0 = nullptr;
}

void CViewRoot::setCurrent(CView* view) {
    if (getInstance() == nullptr) {
        return;
    }
    if ((view->mFlags & THREAD_FLAG_NO_EVENT) != 0) {
        return;
    }
    if (view->mWorkIDList.size() == 0) {
        return;
    }
    if (getInstance()->mCurrentView == view) {
        return;
    }

    const reslist<WORK_ID>& workIds = view->mWorkIDList;
    CProc* proc = CProc::convertToProc(CWorkUtil::getWorkThread(*workIds.begin()));
    CProc* rootProc = CProc::pssGetRoot(proc);
    if (proc == nullptr) {
        return;
    }

    // Stay with the current view while its process is running and clean.
    if (spInstance->mCurrentView != nullptr && spInstance->mAttachedProc0 != nullptr &&
        spInstance->mAttachedProc1 == rootProc && spInstance->mAttachedProc0->unk1E8 == 0 &&
        proc->unk1E8 != 0) {
        return;
    }

    spInstance->mCurrentView = view;
    spInstance->mAttachedProc1 = rootProc;
    spInstance->mAttachedProc0 = proc;

    WORK_ID id = view->mWorkID;
    reslist<WORK_ID>::iterator last = spInstance->mViewHistory.end();
    if (std::find(spInstance->mViewHistory.begin(), last, id) == last) {
        spInstance->mViewHistory.push_back(id);
    }
}

// Takes the view out of the history; the view with the lowest unk460 in the rest becomes current.
void CViewRoot::invalidCurrent(CView* view) {
    if (spInstance == nullptr) {
        return;
    }

    WORK_ID id = view->mWorkID;
    reslist<WORK_ID>::iterator found = spInstance->mViewHistory.find(id);
    if (found != spInstance->mViewHistory.end()) {
        spInstance->mViewHistory.erase(found);
    }

    if (spInstance->mViewHistory.size() != 0) {
        reslist<WORK_ID>::iterator best = spInstance->mViewHistory.begin();
        for (reslist<WORK_ID>::iterator it = best; it != spInstance->mViewHistory.end(); ++it) {
            CView* cur = getView(*it);
            if (cur->unk460 <= getView(*best)->unk460) {
                best = it;
            }
        }
        spInstance->mCurrentView = getView(*best);
    } else {
        spInstance->mCurrentView = nullptr;
    }
}

// True if `current` is somewhere below `view`.
bool CViewRoot::isCurrentChild(const CView* view, const CView* current) {
    if (spInstance == nullptr) {
        return false;
    }
    if (current == nullptr) {
        return false;
    }

    for (reslist<CWorkThread*>::const_iterator it = view->mChildren.begin(); it != view->mChildren.end(); ++it) {
        CView* child = CView::convertToView(*it);
        if (current == child) {
            return true;
        }
        if (isCurrentChild(child, current)) {
            return true;
        }
    }
    return false;
}

bool CViewRoot::isCurrent(const CView* view) {
    CViewRoot* root = spInstance;
    if (root == nullptr) {
        return false;
    }

    CView* current = root->mCurrentView;
    int result = 0;
    if (current != nullptr) {
        if (current == view) {
            result = 1;
        }
    }
    return (bool)result;
}

CView* CViewRoot::getFullScreenView() {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CView* desktopView = CDesktop::getView();
    if (desktopView == nullptr) {
        return nullptr;
    }

    for (reslist<CWorkThread*>::iterator it = desktopView->mChildren.begin(); it != desktopView->mChildren.end(); ++it) {
        CView* view = CView::convertToView(*it);
        if (!view->isRunning() || view->isNoEvent()) {
            continue;
        }
        if ((view->unk278 & CView::STATE_FIT_PARENT) != 0) {
            return view;
        }

        ml::CRect16 rect = view->getRect();
        if ((view->unk278 & CView::STATE_NO_COLOR_CLEAR) == 0 && rect.mPos.x == 0 && rect.mPos.y == 0 &&
            rect.mSize.x == CDeviceVI::getRenderModeObj()->fbWidth && rect.mSize.y == CDeviceVI::getRenderModeObj()->efbHeight) {
            return view;
        }
    }
    return desktopView;
}

// Queues the drawing area, the scissor area and the view area, and makes them current.
void CViewRoot::pushScissorRects(const ml::CRect16* viewport, const ml::CRect16* scissor, const ml::CRect16* view) {
    if (spInstance != nullptr) {
        spInstance->mPool0.push(*viewport);
        spInstance->mPool1.push(*scissor);
        spInstance->mPool2.push(*view);
        CDeviceGX::getCacheInstance()->cacheScissor(viewport, scissor, view);
    }
}

// Drops the current areas and goes back to the ones before.
void CViewRoot::popScissorRects() {
    if (spInstance != nullptr) {
        spInstance->mPool0.pop();
        spInstance->mPool2.pop();
        spInstance->mPool1.pop();
        if (spInstance->mPool0.empty() || spInstance->mPool1.empty() || spInstance->mPool2.empty()) {
            return;
        }
        CDeviceGX::getCacheInstance()->cacheScissor(&spInstance->mPool0.back(), &spInstance->mPool1.back(), &spInstance->mPool2.back());
    }
}

// Sends the current areas to GX again.
void CViewRoot::updateViewRoot() {
    if (spInstance != nullptr && !spInstance->mPool0.empty()) {
        CDeviceGX::getCacheInstance()->cacheScissor(&spInstance->mPool0.back(), &spInstance->mPool1.back(), &spInstance->mPool2.back());
    }
}

CView* CViewRoot::getView(WORK_ID id) {
    if(spInstance == nullptr){
        return nullptr;
    }

    CWorkThread* thread = nullptr;
    for(reslist<CWorkThread*>::iterator it = spInstance->mChildren.begin(); it != spInstance->mChildren.end(); ++it){
        thread = CWorkUtil::getWorkThread(id);
        if(thread != nullptr){
            break;
        }
    }
    return CView::convertToView(thread);
}

// The view above `view` whose parent is the desktop's view; NULL when the chain ends at the
// view root.
CView* CViewRoot::getRootView(CView* view) {
    if (spInstance == nullptr) {
        return nullptr;
    }
    CWorkThread* parent = view->mParent;
    if (parent == spInstance) {
        return nullptr;
    }
    if (parent == CDesktop::getView()) {
        return view;
    }
    return getRootView(CView::convertToView(view->mParent));
}

void CViewRoot::renderView() {
    if (spInstance == nullptr) {
        return;
    }

    if (sRenderViewDisabled != 0) {
        return;
    }

    if ((spInstance->mFlags & THREAD_FLAG_NO_EVENT) != 0) {
        return;
    }

    if (CDesktop::getInstance() == nullptr) {
        return;
    }

    for (reslist<CWorkThread*>::iterator it = spInstance->mChildren.begin(); it != spInstance->mChildren.end(); ++it) {
        CView* view = CView::convertToView(*it);
        if (view->isRunning()) {
            view->renderView();
        }
    }
}

bool CViewRoot::wkStandbyLogin() {
    if (CDevice::isAllReady() && CLib::isInitialized()) {
        ml::CRect16 screen(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, CDeviceVI::getRenderModeObj()->efbHeight);
        ml::CRect16 view(0, 0, screen.mSize.x, screen.mSize.y);
        pushScissorRects(&screen, &screen, &view);
        return CWorkThread::wkStandbyLogin();
    }

    return false;
}

bool CViewRoot::wkStandbyLogout() {
    if (mChildren.empty() && CProcRoot::getInstance() == nullptr) {
        popScissorRects();
        return CWorkThread::wkStandbyLogout();
    }

    return false;
}

CViewRoot* CViewRoot::create(CWorkThread* pParent) {
    const char* name = "CViewRoot";
    CViewRoot* root = new (CWorkThreadSystem::getWorkMem()) CViewRoot(name, pParent);

    CWorkUtil::entryWork(root, pParent, false);
    root->handleExceptionRetry(0);

    return root;
}
