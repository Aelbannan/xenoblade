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
      mDrawAreas(0x20), mScissorAreas(0x20), mViewAreas(0x20) {
    mCurrentView = nullptr;
    mCurrentProc = nullptr;
    mCurrentRootProc = nullptr;

    spInstance = this;
    mType = THREAD_CVIEWROOT;

    mViewHistory.reserve(mAllocHandle, 0x80);
    sRenderViewDisabled = 0;
}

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

    if(root->mCurrentRootProc != proc && root->mCurrentProc != proc){
        return;
    }

    root->mCurrentRootProc = nullptr;
    getInstance()->mCurrentProc = nullptr;
}

void CViewRoot::setCurrent(CView* view) {
    if (getInstance() == nullptr) {
        return;
    }
    if ((view->mFlags & THREAD_FLAG_EXIT) != 0) {
        return;
    }
    if (view->getWorkIDList().size() == 0) {
        return;
    }
    if (getInstance()->mCurrentView == view) {
        return;
    }

    CProc* proc = CProc::convertToProc(CWorkUtil::getWorkThread(*view->getWorkIDList().begin()));
    CProc* rootProc = CProc::pssGetRoot(proc);
    if (proc == nullptr) {
        return;
    }

    // Stay with the current view while its process comes first (mViewOrder 0) under the same root process.
    if (spInstance->mCurrentView != nullptr && spInstance->mCurrentProc != nullptr &&
        spInstance->mCurrentRootProc == rootProc && spInstance->mCurrentProc->mViewOrder == 0 &&
        proc->mViewOrder != 0) {
        return;
    }

    spInstance->mCurrentView = view;
    spInstance->mCurrentRootProc = rootProc;
    spInstance->mCurrentProc = proc;

    spInstance->addHistory(view->mWorkID);
}

// Takes the view out of the history; the view with the lowest mPriority in the rest becomes current.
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
            if (getView(*it)->getPriority() <= getView(*best)->getPriority()) {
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
        if (!view->isRunning() || view->isExiting()) {
            continue;
        }
        if ((view->mStateFlags & CView::STATE_FIT_PARENT) != 0) {
            return view;
        }

        ml::CRect16 rect = view->getRect();
        if ((view->mStateFlags & CView::STATE_NO_COLOR_CLEAR) == 0 && rect.mPos.x == 0 && rect.mPos.y == 0 &&
            rect.mSize.x == CDeviceVI::getRenderModeObj()->fbWidth && rect.mSize.y == CDeviceVI::getRenderModeObj()->efbHeight) {
            return view;
        }
    }
    return desktopView;
}

// Queues the drawing area, the scissor area and the view area, and makes them current.
void CViewRoot::pushScissorRects(const ml::CRect16& viewport, const ml::CRect16& scissor, const ml::CRect16& view) {
    if (spInstance != nullptr) {
        spInstance->mDrawAreas.push(viewport);
        spInstance->mScissorAreas.push(scissor);
        spInstance->mViewAreas.push(view);
        CDeviceGX::getCacheInstance()->cacheScissor(&viewport, &scissor, &view);
    }
}

// Drops the current areas and goes back to the ones before.
void CViewRoot::popScissorRects() {
    if (spInstance != nullptr) {
        spInstance->mDrawAreas.pop();
        spInstance->mViewAreas.pop();
        spInstance->mScissorAreas.pop();
        if (spInstance->mDrawAreas.empty() || spInstance->mScissorAreas.empty() || spInstance->mViewAreas.empty()) {
            return;
        }
        CDeviceGX::getCacheInstance()->cacheScissor(&spInstance->mDrawAreas.back(), &spInstance->mScissorAreas.back(), &spInstance->mViewAreas.back());
    }
}

// Sends the current areas to GX again.
void CViewRoot::updateViewRoot() {
    if (spInstance != nullptr && !spInstance->mDrawAreas.empty()) {
        CDeviceGX::getCacheInstance()->cacheScissor(&spInstance->mDrawAreas.back(), &spInstance->mScissorAreas.back(), &spInstance->mViewAreas.back());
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
    if (spInstance == view->wkGetParent()) {
        return nullptr;
    }
    if (CDesktop::getView() == view->wkGetParent()) {
        return view;
    }
    return getRootView(CView::convertToView(view->wkGetParent()));
}

void CViewRoot::renderView() {
    if (spInstance == nullptr) {
        return;
    }

    if (sRenderViewDisabled != 0) {
        return;
    }

    if ((spInstance->mFlags & THREAD_FLAG_EXIT) != 0) {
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
        pushScissorRects(screen, screen, view);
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
