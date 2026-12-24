#include <types.h>

#include "monolib/core.hpp"
#include "monolib/core/CViewRectData.hpp"
#include "monolib/core/CSplitFrame.hpp"
#include "monolib/device.hpp"
#include "monolib/lib/CLib.hpp"
#include "monolib/work/CWorkThread.hpp"

/* CViewRoot::getCurrent / ::invalidCurrent come from CViewRoot.hpp
 * (monolib/core.hpp) -- no pre-mangled local spellings needed. */


#include "decomp.h"




CView* CView::sCurrentView;

inline bool CView::isSplitView() const {
    return unk45C != nullptr && unk45C->getView1() != nullptr && unk45C->getView2() != nullptr;
}

inline CView* CView::getSplitView1() const {
    return (unk45C != nullptr && unk45C->getView1() != nullptr && unk45C->getView2() != nullptr)
               ? unk45C->getView1()
               : nullptr;
}

inline CView* CView::getSplitView2() const {
    return (unk45C != nullptr && unk45C->getView1() != nullptr && unk45C->getView2() != nullptr)
               ? unk45C->getView2()
               : nullptr;
}

// Keep the not-yet-decompiled wkStandbyLogout check-timeout message alive.

ml::CCol4 CView::sSplitBorderColor(0.4f, 0.5f, 0.6f, 1.0f);

ml::CCol4 CView::sFrameColor = ml::CCol4::white;

CView::CView(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 2), unk278(0), unk27C(0) {
    mGXCacheId = CGXCache::getWhiteColor();
    mAlpha = 1.0f;
    unk45C = nullptr;
    unk460 = 0xb;
    mType = THREAD_CVIEW;
    mFrame.setOwner(this);

    mWorkIDList.reserve(mAllocHandle, 0x10);
    mEventList.reserve(mAllocHandle, 0x10);

    mClearColor.r = 0.6f;
    mClearColor.g = 0.6f;
    mClearColor.b = 0.6f;
    mClearColor.a = 1.0f;
    unk464 = 0;
    unk466 = 0;
    unk468 = 0;
    unk46A = 0;

    mFrame.mFrameColor = sFrameColor;
    mFrame.mColor28 = sSplitBorderColor;
}

CView::~CView() {
    // The attached-work lists and the context ring are real members, so their
    // destructors are compiler-generated (in reverse declaration order) after
    // this body. Walk the attached lists before releasing their nodes.
    for (reslist<WORK_ID>::const_iterator it = mWorkIDList.begin();
         it != mWorkIDList.end(); ++it) {
    }
    for (reslist<IWorkEvent*>::const_iterator it = mEventList.begin();
         it != mEventList.end(); ++it) {
    }
}

void CView::setDefaultFrameColor(const ml::CCol4& color) {
    sFrameColor = color;
}

// Passes the call on to every child that is a view.
void CView::CView_UnkVirtualFunc7() {
    _reslist_node<CWorkThread*>* head = mChildren.mStartNodePtr;
    _reslist_node<CWorkThread*>* node = head->mNext;
    while (node != mChildren.mStartNodePtr) {
        convertToView(node->mItem)->CView_UnkVirtualFunc7();
        node = node->mNext;
    }
}

// Enqueue tag 6 onto this view's own context ring.
void CView::setCurrent() {
    mContextMsg.enqueue(6);
}

s32 CView::hasSplitViews() const {
    return isSplitView();
}

void CView::setRect(const ml::CRect16& rect) {
    if (unk278 & STATE_FIT_PARENT) {
        mFrame.mContent = -mFrame.getFrame2ViewOffset();
        CView* parent = getParentView();
        if (parent != nullptr) {
            mRectData.updateScrollForSize(parent->mRectData.mBoundsSize);
        } else {
            mRectData.updateScrollForSize(ml::CPnt16(CDeviceVI::getFbWidth(), CDeviceVI::getEfbHeight()));
        }
    } else {
        ml::CPnt16 pos;
        ml::CPnt16 offset = mFrame.getFrame2ViewOffset();
        pos.x = rect.mPos.x - offset.x;
        pos.y = rect.mPos.y - offset.y;
        mFrame.mContent = pos;
        mRectData.updateScrollForSize(rect.mSize);
    }

    if (!(unk278 & STATE_KEEP_BOUNDS)) {
        mRectData.setBoundsSize(rect.mSize);
    }
}

// Recomputes the client rect from the frame. Views in split mode take their origin from the
// view offset and their size from the parent or the screen.
void CView::updateViewRect(const ml::CRect16& frame) {
    ml::CRect16 rect = mFrame.getFrame2ViewRect(frame);

    if (unk278 & STATE_FIT_PARENT) {
        mFrame.mContent = -mFrame.getFrame2ViewOffset();
        CView* parent = getParentView();
        if (parent != nullptr) {
            mRectData.updateScrollForSize(parent->mRectData.mBoundsSize);
        } else {
            mRectData.updateScrollForSize(ml::CPnt16(CDeviceVI::getFbWidth(), CDeviceVI::getEfbHeight()));
        }
    } else {
        ml::CPnt16 pos;
        ml::CPnt16 offset = mFrame.getFrame2ViewOffset();
        pos.x = rect.mPos.x - offset.x;
        pos.y = rect.mPos.y - offset.y;
        mFrame.mContent = pos;
        mRectData.updateScrollForSize(rect.mSize);
    }

    if (!(unk278 & STATE_KEEP_BOUNDS)) {
        mRectData.setBoundsSize(rect.mSize);
    }
}

void CView::setDisp(bool show, bool dropCurrent) {
    if (!show) {
        unk278 |= 0x40;
    } else {
        unk278 &= ~0x40;
    }

    if (dropCurrent && !show) {
        CView* current = CViewRoot::getCurrent();
        if (current == this) {
            CViewRoot::invalidCurrent(this);
        }
    }
}

s32 CView::getSplitFrameFlag() {
    if (unk45C != nullptr) {
        return unk45C->mVertical;
    }
    return 0;
}

CView* CView::checkSplitActive() {
    if (isSplitView()) {
        return this->unk45C->getView2();
    }
    return nullptr;
}

s16 CView::getSplitLine() const {
    if (isSplitView()) {
        return unk45C->getSplitLine();
    }
    return 0;
}

void CView::setSplitLine(s16 line) {
    if (isSplitView()) {
        unk45C->setSplitLine(line);
    }
}

// Drain the context ring: classify each pending message and apply side effects.
void CView::updateMsg() {
    while (!mContextMsg.empty()) {
        switch (mContextMsg.front().command) {
            case 0: {
                // Attach a work id, and hand the work down to the child views.
                WORK_ID id = mContextMsg.front().get<WORK_ID>();
                if (mWorkIDList.find(id) == mWorkIDList.end()) {
                    mWorkIDList.push_back(id);
                }
                if (getParentView() != nullptr) {
                    CWorkThread* work = CWorkUtil::getWorkThread(mContextMsg.front().get<WORK_ID>());
                    for (reslist<CWorkThread*>::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
                        CView* view = convertToView(*it);
                        if (view != nullptr) {
                            view->attachRenderWork(work);
                        }
                    }
                }
                break;
            }
            case 1: {
                // Attach an event, and hand it down to the child views.
                IWorkEvent* event = mContextMsg.front().get<IWorkEvent*>();
                if (mEventList.find(event) == mEventList.end()) {
                    mEventList.push_back(event);
                }
                if (getParentView() != nullptr) {
                    u32 param = mContextMsg.front().get<u32>();
                    for (reslist<CWorkThread*>::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
                        CView* view = convertToView(*it);
                        if (view != nullptr) {
                            view->enqueueContextMsg(param);
                        }
                    }
                }
                break;
            }
            case 2: {
                removeWorkID(mContextMsg.front().get<WORK_ID>());
                break;
            }
            case 3:
                unk278 |= STATE_FIT_PARENT | STATE_1;
                break;
            case 4:
                unk278 |= STATE_NO_COLOR_CLEAR;
                break;
            case 5:
                unk278 &= ~STATE_NO_COLOR_CLEAR;
                break;
            case 6:
                CViewRoot::setCurrent(this);
                break;
            case 7:
                if (!mContextMsg.front().get<bool>()) {
                    unk278 |= STATE_SPLIT_FIXED;
                } else {
                    unk278 &= ~STATE_SPLIT_FIXED;
                }
                break;
        }

        mContextMsg.pop();
    }
}

// Queues the thread's work ID (message 0) and the thread itself (message 1).
bool CView::attachRenderWork(CWorkThread* pThread) {
    CMsgParam<10>& queue = mContextMsg;
    queue.enqueue(0, pThread->mWorkID);
    queue.enqueue(1, reinterpret_cast<u32>(pThread));
    return true;
}

// The split views detach the thread as well.
bool CView::detachRenderWork(CWorkThread* pThread) {
    const WORK_ID removedId = pThread->mWorkID;
    _reslist_node<WORK_ID>* head =
        this->mWorkIDList.mStartNodePtr;
    _reslist_node<WORK_ID>* next = head->mNext;
    _reslist_node<WORK_ID>* curr = next;
    while (curr != head) {
        next = curr->mNext;
        if (removedId == curr->mItem) {
            _reslist_node<WORK_ID>* prev = curr->mPrev;
            prev->mNext = next;
            next->mPrev = prev;
            curr->mNext = nullptr;
        }
        curr = next;
    }

    // Pane 1: three-way guard into saved-reg flags, ternary select of pane 1,
    // test, then recompute the guard and the pane for the dispatch itself.
    if (getSplitView1() != nullptr) {
        getSplitView1()->detachRenderWork(pThread);
    }

    // Pane 2: same guard/ternary pair with getView2 as the dispatched pane.
    if (getSplitView2() != nullptr) {
        getSplitView2()->detachRenderWork(pThread);
    }

    // Final hop: forward the event to this view's own virtual slot 0xB8.
    CView_UnkVirtualFunc4(pThread);

    return 1;
}

// Queues message 1 with param as its payload.
bool CView::enqueueContextMsg(u32 param) {
    mContextMsg.enqueue(1, param);
    return true;
}

// The split views detach the event as well.
bool CView::CView_UnkVirtualFunc4(IWorkEvent* event) {
    this->mEventList.remove(event);

    if (getSplitView1() != nullptr) {
        getSplitView1()->CView_UnkVirtualFunc4(event);
    }

    // Pane 2: same guard/ternary pair with getView2 as the dispatched pane.
    if (getSplitView2() != nullptr) {
        getSplitView2()->CView_UnkVirtualFunc4(event);
    }

    return 1;
}

// nullptr when the parent is the view root.
CView* CView::getParentView() {
    if (CViewRoot::getInstance() == wkGetParent()) {
        return nullptr;
    }
    return convertToView(wkGetParent());
}

// True when this view is neither the root current nor under it (inactive chrome).
bool CView::hasCurrent() const {
    bool result = false;
    if (!CViewRoot::isCurrent(this) && !CViewRoot::isCurrentChild(this, CViewRoot::getCurrent())) {
        result = true;
    }
    return result;
}

// Views of this view's process come first, then by the priority of their process, then by
// their own.
void CView::sortChildViews() {
    // Everything is ordered relative to the current view's root process.
    CView* current = CViewRoot::getCurrent();
    if (current == nullptr) {
        return;
    }
    if (current->getWorkIDList().size() == 0) {
        return;
    }

    CProc* currentRoot = CProc::pssGetRoot(CProc::convertToProc(CWorkUtil::getWorkThread(current->getWorkIDList().front())));
    bool swapped;

    // Views of the current root process go behind the others.
    do {
        swapped = false;
        for (reslist<CWorkThread*>::iterator it = getChildren().begin(); it != getChildren().end(); ++it) {
            reslist<CWorkThread*>::iterator next = it;
            next++;
            if (next == getChildren().end()) {
                break;
            }
            CView* view = convertToView(*it);
            CView* nextView = convertToView(*next);
            if (view->getWorkIDList().size() != 0 && nextView->getWorkIDList().size() != 0) {
                CProc* root = CProc::pssGetRoot(CProc::convertToProc(CWorkUtil::getWorkThread(view->getWorkIDList().front())));
                CProc* nextRoot = CProc::pssGetRoot(CProc::convertToProc(CWorkUtil::getWorkThread(nextView->getWorkIDList().front())));
                if (root != nullptr && nextRoot != nullptr && root == currentRoot && nextRoot != currentRoot) {
                    *next = view;
                    *it = nextView;
                    swapped = true;
                }
            }
        }
    } while (swapped);

    // Within the current root process: by the process priority.
    do {
        swapped = false;
        for (reslist<CWorkThread*>::iterator it = getChildren().begin(); it != getChildren().end(); ++it) {
            reslist<CWorkThread*>::iterator next = it;
            next++;
            if (next == getChildren().end()) {
                break;
            }
            CView* view = convertToView(*it);
            CView* nextView = convertToView(*next);
            if (view->getWorkIDList().size() != 0 && nextView->getWorkIDList().size() != 0) {
                CProc* root = CProc::pssGetRoot(CProc::convertToProc(CWorkUtil::getWorkThread(view->getWorkIDList().front())));
                CProc* nextRoot = CProc::pssGetRoot(CProc::convertToProc(CWorkUtil::getWorkThread(nextView->getWorkIDList().front())));
                if (root != nullptr && nextRoot != nullptr && root == currentRoot && nextRoot == currentRoot &&
                    (s32)root->unk1E8 < (s32)nextRoot->unk1E8) {
                    *next = view;
                    *it = nextView;
                    swapped = true;
                }
            }
        }
    } while (swapped);

    // By the view's own priority.
    do {
        swapped = false;
        for (reslist<CWorkThread*>::iterator it = getChildren().begin(); it != getChildren().end(); ++it) {
            reslist<CWorkThread*>::iterator next = it;
            next++;
            if (next == getChildren().end()) {
                break;
            }
            CView* view = convertToView(*it);
            CView* nextView = convertToView(*next);
            if (view->unk460 < nextView->unk460) {
                *next = view;
                *it = nextView;
                swapped = true;
            }
        }
    } while (swapped);
}

ml::CPnt16 CView::getScreenFramePos() const {
    ml::CPnt16 pos;
    pos.x = mFrame.getContent().x;
    pos.y = mFrame.getContent().y;
    for (CView* view = const_cast<CView*>(this)->getParentView(); view != nullptr; view = view->getParentView()) {
        pos += view->mFrame.getViewPos();
    }
    return pos;
}

// Position of the view on the screen: the offsets of all the views above it added up.

// Origin on the screen, with the size of the view.
ml::CRect16 CView::getScreenFrameRect() const {
    return ml::CRect16(getScreenFramePos(), mFrame.getFrameRect().mSize);
}

ml::CPnt16 CView::getScreenPos() const {
    return getScreenFramePos() + mFrame.getFrame2ViewOffset();
}

ml::CRect16 CView::getScreenRect() const {
    ml::CRect16 rect = getRect();
    ml::CPnt16 framePos = getScreenFramePos();
    ml::CPnt16 pos = mFrame.getFrame2ViewPos(framePos);
    rect.mPos.x = pos.x;
    rect.mPos.y = pos.y;
    return rect;
}

// Client area of this view on the screen.
ml::CRect16 CView::getScreenClientRect() const {
    ml::CPnt16 viewPos = mFrame.getFrame2ViewPos(getScreenFramePos());
    s16 x = viewPos.x + mRectData.mInsetLeft;
    s16 y = viewPos.y + mRectData.mInsetTop;
    s16 w = mRectData.mViewSize.x - mRectData.mInsetLeft - mRectData.mInsetRight;
    s16 h = mRectData.mViewSize.y - mRectData.mInsetTop - mRectData.mInsetBottom;
    ml::CPnt16 pos(x, y);
    ml::CPnt16 size(w, h);
    return ml::CRect16(pos, size);
}

// Client area of this view: its size without the insets, with a zero origin.
ml::CRect16 CView::getClientRect() const {
    s16 w = mRectData.mViewSize.x - mRectData.mInsetLeft - mRectData.mInsetRight;
    s16 h = mRectData.mViewSize.y - mRectData.mInsetTop - mRectData.mInsetBottom;
    return ml::CRect16(0, 0, w, h);
}

int CView::CView_UnkVirtualFunc9(const CViewPointer* pointer) {
    return mFrame.CView_UnkVirtualFunc9(pointer);
}

int CView::CView_UnkVirtualFunc8() {
    return mFrame.CView_UnkVirtualFunc8();
}

int CView::CView_UnkVirtualFunc2(const CViewPointer* pointer) {
    return mFrame.updatePointerShape(pointer);
}

void CView::wkUpdate() {
    u32 hasView1;
    u32 hasView2;

    if (unk45C != nullptr && !unk45C->isActive()) {
        if (unk45C != nullptr) {
            delete unk45C;
            unk45C = nullptr;
        }
    }

    updateMsg();

    if (isSplitView()) {
        unk45C->apply();
    }

    if (mChildren.empty() && mWorkIDList.empty() && !isSplitView()) {
        wkSetEvent(EVT_NONE);
    }
}

// The side of this split view that shows the given pane.
inline ml::CRect16 CView::getSplitRect(const CView* view) const {
    if (getSplitView1() == view) {
        return unk45C->getScissorRect1();
    }
    return unk45C->getScissorRect2();
}

// The view rect, or its side of the split line for a pane of a split view.
inline ml::CRect16 CView::getPaneRect() {
    CView* parent = getParentView();
    if (parent == nullptr || !parent->isSplitView()) {
        return getRect();
    }
    return parent->getSplitRect(this);
}

// The pane at the screen position of the view.
inline ml::CRect16 CView::getScissorRect() {
    return ml::CRect16(getScreenRect().mPos, getPaneRect().mSize);
}

// Fills the view with its clear colour, or only its depth when the colour is to stay.
inline void CView::drawBackground() {
    bool depthOnly = checkState(STATE_NO_COLOR_CLEAR);

    CDrawGX draw;
    draw.setZCompare(0);
    draw.setZWriteEnable(1);
    if (depthOnly) {
        GXSetColorUpdate(GX_FALSE);
    } else {
        ml::CCol4 clearColor = mClearColor;
        clearColor.a *= mAlpha;
        draw.setCol(clearColor);
    }
    draw.setGXCacheId(mGXCacheId);
    draw.begin(PRIM_QUADS, 1);
    draw.add(getRect());
    draw.end();
    if (depthOnly) {
        GXSetColorUpdate(GX_TRUE);
    }
}

void CView::renderView() {
    if ((unk278 & STATE_HIDDEN) != 0) {
        return;
    }

    sortChildViews();

    // A view of another process root is skipped while a different view owns the full screen.
    bool skip = false;
    CView* fullScreenView = CViewRoot::getFullScreenView();
    if ((fullScreenView->unk278 & STATE_1) == 0 && fullScreenView != this &&
        getWorkIDList().size() != 0 && fullScreenView->getWorkIDList().size() != 0) {
        CProc* fullScreenRoot = CProc::pssGetRoot(
            CProc::convertToProc(CWorkUtil::getWorkThread(fullScreenView->getWorkIDList().front())));
        CProc* root = CProc::pssGetRoot(
            CProc::convertToProc(CWorkUtil::getWorkThread(getWorkIDList().front())));
        skip = fullScreenRoot != root && root != nullptr && unk460 >= 7;
    }

    if (fullScreenView == this) {
        ml::CCol4 color = mClearColor * getAlpha();
        CDeviceGX::getCacheInstance()->updateCmd2Color(color, 0);
    }

    ml::CRect16 screenRect = getScreenRect();
    if (!getRect().isEmpty() && !screenRect.isEmpty() && !mRectData.isBoundsEmpty()) {
        if (!skip && !isSplitView() && !checkState(STATE_FIT_PARENT)) {
            drawBackground();
        }

        if (!skip) {
            CViewRoot::pushScissorRects(getScreenRect(), getScissorRect(),
                                        ml::CRect16(mRectData.mScroll, mRectData.mBoundsSize));
        }

        if (!skip && !isSplitView()) {
            sCurrentView = this;
            if (isRunning()) {
                wkRender();
            }
            for (reslist<WORK_ID>::iterator it = mWorkIDList.begin(); it != mWorkIDList.end(); ++it) {
                CWorkThread* work = CWorkUtil::getWorkThread(*it);
                if (work != nullptr) {
                    sCurrentView = this;
                    if (work != this && (work->isRunning() || work->isException())) {
                        work->wkRender();
                    }
                }
            }
            sCurrentView = nullptr;
            CDeviceGX::getCacheInstance()->resetGXStateA();
            CViewRoot::updateViewRoot();
            replayQueue(1);
        }

        for (reslist<CWorkThread*>::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
            convertToView(*it)->renderView();
        }

        for (reslist<WORK_ID>::iterator it = mWorkIDList.begin(); it != mWorkIDList.end(); ++it) {
            CWorkThread* work = CWorkUtil::getWorkThread(*it);
            if (work != nullptr) {
                sCurrentView = this;
                if (work != this && work->isRunning()) {
                    work->wkRenderAfter();
                }
            }
        }
        sCurrentView = nullptr;
        CDeviceGX::getCacheInstance()->resetGXStateA();
        CViewRoot::updateViewRoot();
        replayQueue(1);

        if (!skip) {
            CViewRoot::popScissorRects();
        }
    }

    if (!skip) {
        mFrame.render(getParentView());
    }
}

bool CView::wkStandbyLogin() {
    if (CLib::isInitialized() && CViewRoot::isInitialized()) {
        if ((this->unk278 & 8) == 0) {
            mContextMsg.enqueue(6);
        }
        return this->CWorkThread::wkStandbyLogin();
    }
    return false;
}

// Logs out once the children, the attached work and the split views are gone.
bool CView::wkStandbyLogout() {
    // Logout gate: every child thread gone, no attached work IDs left, and
    // any split frame lacking both panes. Stalled logouts hit the watchdog.
    // 30000 frames (~30s) until the check-timeout message fires.
    this->CWorkThread::wkCheckTimeout(
        30000,
        this->mChildren.empty() &&
            this->mWorkIDList.size() == 0 &&
            !(this->unk45C != nullptr &&
              this->unk45C->getView1() != nullptr &&
              this->unk45C->getView2() != nullptr),
        "ログアウトに失敗しました");

    if (this->unk45C != nullptr && !this->unk45C->isActive()) {
        if (this->unk45C != nullptr) {
            delete this->unk45C;
            this->unk45C = nullptr;
        }
    }

    if (this->mChildren.empty() && this->unk45C == nullptr &&
        this->mWorkIDList.size() == 0) {
        CViewRoot::invalidCurrent(this);
        return this->CWorkThread::wkStandbyLogout();
    }
    return false;
}

CView* CView::getCurrentView() {
    return sCurrentView;
}

bool CView::CView_UnkVirtualFunc6() { return 0; }

bool CView::CView_UnkVirtualFunc5() { return 0; }

int CView::CView_UnkVirtualFunc1(const CViewPointer* pointer) {
    return mFrame.CView_UnkVirtualFunc1(pointer);
}
