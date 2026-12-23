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
    // Inlined CWorkThread::isRunning() body (see CWorkRoot.cpp).
    bool exception = spInstance->isException();
    bool result = false;
    if (!exception) {
        bool stateOK = (spInstance->mState == THREAD_STATE_LOGIN || spInstance->mState == THREAD_STATE_RUN);
        if (stateOK) {
            result = true;
        }
    }
    return result;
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

    CProc* proc = CProc::convertToProc(CWorkUtil::getWorkThread(view->getFirstWorkID()));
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
    if (spInstance->mViewHistory.find(id) == spInstance->mViewHistory.end()) {
        spInstance->mViewHistory.push_back(id);
    }
}

// Remove the current view's history entry, then promote the history entry
// whose view has the lowest unk460 value to be the new current view. The
// per-entry view lookup is CViewRoot::getView inlined by retail (children
// scan calling CWorkUtil::getWorkThread until it hits, then convertToView).
// workId is assigned before the history-sentinel load so MWCC colors it
// ahead of the walk node (retail: id=r3, sentinel=r4, node=r5).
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
        for (reslist<WORK_ID>::iterator it = spInstance->mViewHistory.begin(); it != spInstance->mViewHistory.end(); ++it) {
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

// Walk view's child tree looking for `current`. Retail unrolls three levels
// then recurses. Mid-level gates are lbl/current only (bne + found=0 + b);
// no child/grand null checks before descending.
bool CViewRoot::isCurrentChild(const CView* view, const CView* current) {
    _reslist_node<CWorkThread*>* node;
    _reslist_node<CWorkThread*>* gnode;
    _reslist_node<CWorkThread*>* hnode;
    CView* child;
    CView* grand;
    CView* great;
    int found;

    if (spInstance == nullptr) {
        return false;
    }
    if (current == nullptr) {
        return false;
    }

    node = view->mChildren.mStartNodePtr->mNext;
    while (node != view->mChildren.mStartNodePtr) {
        child = CView::convertToView(node->mItem);
        if (current == child) {
            return true;
        }

        if (spInstance == nullptr) {
            found = 0;
            goto after_l1;
        }
        if (current == nullptr) {
            found = 0;
            goto after_l1;
        }

        gnode = child->mChildren.mStartNodePtr->mNext;
        while (gnode != child->mChildren.mStartNodePtr) {
            grand = CView::convertToView(gnode->mItem);
            if (current == grand) {
                found = 1;
                goto after_l1;
            }

            if (spInstance == nullptr) {
                found = 0;
                goto after_l2;
            }
            if (current == nullptr) {
                found = 0;
                goto after_l2;
            }

            hnode = grand->mChildren.mStartNodePtr->mNext;
            while (hnode != grand->mChildren.mStartNodePtr) {
                great = CView::convertToView(hnode->mItem);
                if (current == great) {
                    found = 1;
                    goto after_l2;
                }
                if (isCurrentChild(great, current)) {
                    found = 1;
                    goto after_l2;
                }
                hnode = hnode->mNext;
            }
            found = 0;
        after_l2:
            if (found != 0) {
                found = 1;
                goto after_l1;
            }
            gnode = gnode->mNext;
        }
        found = 0;
    after_l1:
        if (found != 0) {
            return true;
        }
        node = node->mNext;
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
    s16 viewWidth;
    s16 viewHeight;
    CView* childView;
    _reslist_node<CWorkThread*>* walkNode;

    u32 viewFlags;
    u32 msgQualified;
    u32 keepGoing;
    bool loginRunKeep;
    int rState;
    s16 posSumY;
    s16 posSumX;
    GXRenderModeObj* renderMode;
    CView* desktopView;

    if (spInstance == nullptr) {
        return nullptr;
    }

    desktopView = CDesktop::getView();

    if (desktopView == nullptr) {
        return nullptr;
    }

    walkNode = desktopView->mChildren.mStartNodePtr->mNext;

    while (walkNode != desktopView->mChildren.mStartNodePtr) {
        childView = CView::convertToView((CWorkThread*)walkNode->mItem);

        // One flags load into viewFlags (retail r7) for EXCEPTION + later NO_EVENT.
        viewFlags = childView->mFlags;
        if (viewFlags & THREAD_FLAG_EXCEPTION) {
            msgQualified = true;
        } else {
            msgQualified = (childView->mMsgQueue.find(EVT_EXCEPTION) >= 0);
        }

        // keepGoing=0 before the branch: retail cmpwi/li/bne shape.
        keepGoing = 0;
        if (msgQualified != 0) {
        } else {
            loginRunKeep = 1;
            rState = childView->mState;
            if (rState == THREAD_STATE_LOGIN) {
            } else if (rState == THREAD_STATE_RUN) {
            } else {
                loginRunKeep = 0;
            }
            if (loginRunKeep != 0) {
                keepGoing = 1;
            }
        }
        if (keepGoing == 0) {
            goto getFullScreenView_next;
        }

        if ((viewFlags & THREAD_FLAG_NO_EVENT) != 0) {
            goto getFullScreenView_next;
        }

        if ((childView->unk278 & 1) != 0) {
            return childView;
        }

        {
            ml::CPnt16 frameOffset = childView->mFrame.getFrame2ViewOffset();

            posSumY = childView->mFrame.mContent.x + frameOffset.x;
            posSumX = childView->mFrame.mContent.y + frameOffset.y;
            viewWidth = childView->mRectData.mViewSize.x;
            viewHeight = childView->mRectData.mViewSize.y;
        }

        if ((childView->unk278 & 4) != 0) {
            goto getFullScreenView_next;
        }

        if (posSumY != 0) {
            goto getFullScreenView_next;
        }

        if (posSumX != 0) {
            goto getFullScreenView_next;
        }

        renderMode = CDeviceVI::getRenderModeObj();

        if (viewWidth != renderMode->fbWidth) {
            goto getFullScreenView_next;
        }

        renderMode = CDeviceVI::getRenderModeObj();

        if (viewHeight != renderMode->efbHeight) {
            goto getFullScreenView_next;
        }

        return childView;

getFullScreenView_next:
        walkNode = walkNode->mNext;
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
    CViewRoot* root = spInstance;

    if(root == nullptr){
        return nullptr;
    }

    _reslist_node<CWorkThread*>* sentinel = root->mChildren.mStartNodePtr;
    _reslist_node<CWorkThread*>* node = sentinel->mNext;
    CWorkThread* thread = nullptr;

    while(node != spInstance->mChildren.mStartNodePtr){
        thread = CWorkUtil::getWorkThread(id);

        if(thread != nullptr){
            break;
        }

        node = node->mNext;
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

    _reslist_node<CWorkThread*>* walkNode = spInstance->mChildren.mStartNodePtr->mNext;

    while (walkNode != spInstance->mChildren.mStartNodePtr) {
        CView* childView = CView::convertToView(walkNode->mItem);

        int exception = childView->isException();

        // Render non-exceptional children that are logged-in/running.
        int doRender =
            exception == 0 &&
            (childView->mState == THREAD_STATE_LOGIN || childView->mState == THREAD_STATE_RUN);

        if (doRender != 0) {
            childView->renderView();
        }
        walkNode = walkNode->mNext;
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
