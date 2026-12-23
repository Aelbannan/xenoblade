#include <types.h>

#include "monolib/core.hpp"
#include "monolib/core/CViewRectData.hpp"
#include "monolib/core/CSplitFrame.hpp"
#include "monolib/device.hpp"
#include "monolib/work/CWorkThread.hpp"

/* CViewRoot::getCurrent / ::invalidCurrent come from CViewRoot.hpp
 * (monolib/core.hpp) -- no pre-mangled local spellings needed. */


// reslist<IWorkEvent*> / _reslist_base<IWorkEvent*> / CMsgParam<10> vtables are
// emitted by MWCC itself from the FORCEKEEP construction below (their dtor
// slots reference template-mangled symbols that cannot be spelled in C++);
// UNIT_RULES["CView.o"] renames them to lbl_eu_8056B6D8 / lbl_eu_8056B6F0 /
// lbl_eu_8056B6CC and the __RTTI__ typeinfos to lbl_eu_80663588 / 80663590 /
// 80663580.

#include "decomp.h"

// === Blob monolibdata1/1d dissolve: CView.cpp owns .rodata 0x805225E0-
// 0x80522650, .sdata 0x80663578-0x806635A0, .data 0x8056B5C0-0x8056B700,
// .bss 0x80656EC8-0x80656EE8, .sbss 0x806655C8-0x806655D0. ===

// The CView / CFontLayer / template RTTI locators, class-info and vtables are
// compiler-emitted (CView's out-of-line destructor is the key function); the
// template weak vtables keep their retail label wiring through the CView.o
// UNIT_RULES entry on the link path.
//
// CView's reslist<WORK_ID> / reslist<IWorkEvent*> / CMsgParam<10> members are
// constructed and destroyed by the inlined template code, which odr-uses the
// weak out-of-line destructors and vtables retail keeps in this slice.




// Real JP name sCurrentView__5CView (retail slot 8 bytes: 4-byte pointer +
// proven zero tail padding).
CView* CView::sCurrentView;

inline u32 CView::isSplitView() const {
    u32 hasView1;
    u32 hasView2;

    hasView2 = 0;
    hasView1 = 0;
    if (unk45C != nullptr && unk45C->getView1() != nullptr) {
        hasView1 = 1;
    }
    if (hasView1 != 0 && unk45C->getView2() != nullptr) {
        hasView2 = 1;
    }
    return hasView2;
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

void CView::setDefaultFrameColor(const ml::CCol4& color) {
    sFrameColor = color;
}

CView* CView::getCurrentView() {
    return sCurrentView;
}

// Enqueue tag 6 onto this view's own context ring.
void CView::setCurrent() {
    mContextMsg.enqueue(6);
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

// Queues the thread's work ID (message 0) and the thread itself (message 1).
bool CView::attachRenderWork(CWorkThread* pThread) {
    mContextMsg.enqueue(0, pThread->mWorkID);
    mContextMsg.enqueue(1, reinterpret_cast<u32>(pThread));
    return true;
}

int CView::CView_UnkVirtualFunc2(const CViewPointer* pointer) {
    return mFrame.updatePointerShape(pointer);
}

// Queues message 1 with param as its payload.
bool CView::enqueueContextMsg(u32 param) {
    mContextMsg.enqueue(1, param);
    return true;
}

// us-804409a8: three bubble passes over the child-view list, ordering views
// whose first attached work resolves to this view's proc root ahead of others,
// then by root priority (unk1E8), then by the view's own unk460.
void CView::sortChildViews() {
    // Everything is ordered relative to the current view's root process.
    CView* current = CViewRoot::getCurrent();
    if (current == nullptr) {
        return;
    }
    if (current->mWorkIDList.size() == 0) {
        return;
    }

    CProc* currentRoot = CProc::pssGetRoot(CProc::convertToProc(CWorkUtil::getWorkThread(current->getFirstWorkID())));
    bool swapped;

    // Views of the current root process go behind the others.
    do {
        swapped = false;
        for (reslist<CWorkThread*>::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
            reslist<CWorkThread*>::iterator next = it;
            next++;
            if (next == mChildren.end()) {
                break;
            }
            CView* view = convertToView(*it);
            CView* nextView = convertToView(*next);
            if (view->mWorkIDList.size() != 0 && nextView->mWorkIDList.size() != 0) {
                CProc* root = CProc::pssGetRoot(CProc::convertToProc(CWorkUtil::getWorkThread(view->getFirstWorkID())));
                CProc* nextRoot = CProc::pssGetRoot(CProc::convertToProc(CWorkUtil::getWorkThread(nextView->getFirstWorkID())));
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
        for (reslist<CWorkThread*>::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
            reslist<CWorkThread*>::iterator next = it;
            next++;
            if (next == mChildren.end()) {
                break;
            }
            CView* view = convertToView(*it);
            CView* nextView = convertToView(*next);
            if (view->mWorkIDList.size() != 0 && nextView->mWorkIDList.size() != 0) {
                CProc* root = CProc::pssGetRoot(CProc::convertToProc(CWorkUtil::getWorkThread(view->getFirstWorkID())));
                CProc* nextRoot = CProc::pssGetRoot(CProc::convertToProc(CWorkUtil::getWorkThread(nextView->getFirstWorkID())));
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
        for (reslist<CWorkThread*>::iterator it = mChildren.begin(); it != mChildren.end(); ++it) {
            reslist<CWorkThread*>::iterator next = it;
            next++;
            if (next == mChildren.end()) {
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
                WORK_ID id = mContextMsg.front().get<WORK_ID>();
                mWorkIDList.remove(id);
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


// us-8044237c: standby logout gate. Logout only proceeds once every child
// thread is gone, no attached work remains, and any split frame has already
// been torn down. A stalled logout is reported through the watchdog.
// (Defined as a retail-named free function: CWorkThread's virtual slot is
// shared and the member cannot be declared in the read-only shared header.)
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

void CView::renderView() {
    if ((unk278 & STATE_HIDDEN) != 0) {
        return;
    }

    sortChildViews();

    // A view of another process root is skipped while a different view owns the full screen.
    bool skip = false;
    CView* fullScreenView = CViewRoot::getFullScreenView();
    if ((fullScreenView->unk278 & STATE_1) == 0 && fullScreenView != this &&
        mWorkIDList.size() != 0 && fullScreenView->mWorkIDList.size() != 0) {
        CProc* fullScreenRoot = CProc::pssGetRoot(
            CProc::convertToProc(CWorkUtil::getWorkThread(fullScreenView->mWorkIDList.front())));
        CProc* root = CProc::pssGetRoot(
            CProc::convertToProc(CWorkUtil::getWorkThread(mWorkIDList.front())));
        if (fullScreenRoot != root && root != nullptr && unk460 >= 7) {
            skip = true;
        }
    }

    if (fullScreenView == this) {
        CDeviceGX::getCacheInstance()->updateCmd2Color(
            ml::CCol4(mClearColor.r * mAlpha, mClearColor.g * mAlpha, mClearColor.b * mAlpha, mClearColor.a), 0);
    }

    ml::CRect16 screenRect = getScreenRect();
    ml::CRect16 rect = getRect();
    if (!rect.isEmpty() && !screenRect.isEmpty() && !mRectData.isBoundsEmpty()) {
        if (!skip && !isSplitView() && (unk278 & STATE_FIT_PARENT) == 0) {
            bool depthOnly = (unk278 & STATE_NO_COLOR_CLEAR) != 0;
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

        if (!skip) {
            ml::CRect16 viewport = getScreenRect();
            ml::CPnt16 pos = getScreenRect().mPos;
            // A pane of a split view is clipped to its side of the split line.
            ml::CRect16 pane;
            CView* parent = getParentView();
            if (parent == nullptr || !parent->isSplitView()) {
                pane = getRect();
            } else if (parent->getSplitView1() == this) {
                pane = parent->unk45C->getScissorRect1();
            } else {
                pane = parent->unk45C->getScissorRect2();
            }
            ml::CRect16 scissor(pos, pane.mSize);
            ml::CRect16 view(mRectData.mScrollX, mRectData.mScrollY, mRectData.mBoundsSize.x, mRectData.mBoundsSize.y);
            CViewRoot::pushScissorRects(&viewport, &scissor, &view);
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

// True when this view is neither the root current nor under it (inactive chrome).
bool CView::hasCurrent() const {
    bool result = false;
    if (!CViewRoot::isCurrent(this) && !CViewRoot::isCurrentChild(this, CViewRoot::getCurrent())) {
        result = true;
    }
    return result;
}

// High-level C++ gate (mirrors setSplitLine's logic: line is returned only
// when both child views exist). The former whole-function asm was removed
// 2026-09-17 - PLAN.md §17.6 has no whole-function carve-out (goto gates only).
// Residual: 78.4% due to the retail prologue interleave (lwz unk45C hoisted
// before the callee-save stores), a known high-level-C++ cap.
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
// us-8044bfc0: walks the work-event list at +0x60 (head node stored at
// +0x60, nodes are {next; +8 = item}; circular - terminates when the walk
// returns to the head); for each node calls vtable+0xC4 on the item when its
// +0x50 code is in [48,53), otherwise on NULL (retail keeps the call for the
// NULL/invalid case - genuine low-memory read on Wii).
// Each child goes through CView::convertToView (null + [THREAD_CVIEW,
// THREAD_CVIEW_MAX) range check); the inline helper's early-return shape
// gives retail's two raw cmpi's and the separate NULL-arm block.
void CView::CView_UnkVirtualFunc7() {
    _reslist_node<CWorkThread*>* head = mChildren.mStartNodePtr;
    _reslist_node<CWorkThread*>* node = head->mNext;
    while (node != mChildren.mStartNodePtr) {
        convertToView(node->mItem)->CView_UnkVirtualFunc7();
        node = node->mNext;
    }
}
// us-80440380: same skeleton as UnkVirtualFunc4, but it strips the event's
// WORK_ID (CWorkThread::mWorkID @0x4C) from the view's work-ID reslist
// (mWorkIDList), then re-dispatches the event to each split-frame pane through
// virtual slot 0xB4 and finally to this view via slot 0xB8.
// Every textual getView1/getView2 occurrence is a fresh call in retail (opaque
// callee), hence the repeated short-circuit guard/ternary pairs.
bool CView::detachRenderWork(CWorkThread* pThread) {
    // Unlink every node whose WORK_ID matches, marking removed nodes mNext=NULL
    // (explicitly expanded reslist<WORK_ID>::remove, statement-ordered to match
    // retail's register allocation).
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

// us-804406b8: remove the given event from this view's attached-event reslist
// (mEventList), then -- if any split frame has both panes -- re-dispatch the event
// to pane 1's and pane 2's view through virtual slot 0xB8. Each textual
// occurrence of getView1/getView2 is a fresh call in retail (opaque callee, no
// caching), hence the repeated short-circuit conditions.
bool CView::CView_UnkVirtualFunc4(IWorkEvent* event) {
    // Unlink every node whose item matches, marking removed nodes mNext=NULL
    // (inlined reslist<IWorkEvent*>::remove).
    this->mEventList.remove(event);

    // Pane 1: retail computes the three-way guard into saved-reg flags,
    // selects pane 1 through a ternary, tests it, then recomputes the guard
    // and the pane for the dispatch itself.
    if (getSplitView1() != nullptr) {
        getSplitView1()->CView_UnkVirtualFunc4(event);
    }

    // Pane 2: same guard/ternary pair with getView2 as the dispatched pane.
    if (getSplitView2() != nullptr) {
        getSplitView2()->CView_UnkVirtualFunc4(event);
    }

    return 1;
}

// Retail stubs (0x8 bytes): addi r3,r3,476 (cast to the embedded
// CViewFrame base) followed by a sibcall 'b' to the base implementation.
int CView::CView_UnkVirtualFunc1(const CViewPointer* pointer) {
    return mFrame.CView_UnkVirtualFunc1(pointer);
}
int CView::CView_UnkVirtualFunc8() {
    return mFrame.CView_UnkVirtualFunc8();
}
int CView::CView_UnkVirtualFunc9(const CViewPointer* pointer) {
    return mFrame.CView_UnkVirtualFunc9(pointer);
}

// us-8043CE90: byte flag at +0x8 of the split-frame object, gated on the
// split-frame pointer being set.
s32 CView::getSplitFrameFlag() {
    if (unk45C != nullptr) {
        return unk45C->mVertical;
    }
    return 0;
}

// us-8043CEAC: split-frame view checks with explicit flags -- each condition
// crosses a subsequent call, so the results live in saved regs in retail.
CView* CView::checkSplitActive() {
    if (isSplitView()) {
        return this->unk45C->getView2();
    }
    return nullptr;
}

// us-8043CAFC: like CEAC -- returns whether BOTH split-frame views exist.
s32 CView::hasSplitViews() const {
    return isSplitView();
}


// us-8043E46C: walker that accumulates each ancestor's content origin + view
// offset straight into rect (no tail-offset application, no size stores).
// Retail computes dy before dx each iteration and re-reads rect.mPos from
// memory (no cached start locals), so keep those orderings here.
ml::CPnt16 CView::getScreenFramePos() const {
    ml::CPnt16 pos;
    pos.x = mFrame.mContent.x;
    pos.y = mFrame.mContent.y;
    for (CView* view = const_cast<CView*>(this)->getParentView(); view != nullptr; view = view->getParentView()) {
        pos += view->mFrame.getViewPos();
    }
    return pos;
}

// CLib/CViewRoot init guards are static class members (monolib headers).
#include "monolib/lib/CLib.hpp"

// The parent as a view (nullptr when the parent is the view root). Small and
// defined early in the TU, so MWCC inlines it into the later parent walks
// (renderView, the *RectToView family).
CView* CView::getParentView() {
    CWorkThread* parent = mParent;
    if (CViewRoot::getInstance() == parent) {
        return nullptr;
    }
    return convertToView(mParent);
}

// us-80442278: standby login. Guards on CLib/CViewRoot init, enqueues a raw
// tag-6 context-ring message when the split-mode bit (unk278 bit 3) is CLEAR,
// then forwards to the CWorkThread base login. Bit set skips straight to the
// base call.
bool CView::wkStandbyLogin() {
    if (CLib::isInitialized() && CViewRoot::isInitialized()) {
        if ((this->unk278 & 8) == 0) {
            mContextMsg.enqueue(6);
        }
        return this->CWorkThread::wkStandbyLogin();
    }
    return false;
}


bool CView::CView_UnkVirtualFunc6() { return 0; }
bool CView::CView_UnkVirtualFunc5() { return 0; }


// us-80441420: rect with zero origin and size = other->mRectData view size
// minus its insets (left/right, top/bottom). Retail has no `this` use -- the
// member-scoped name is emitted as a free function (rect=r3, other=r4).
void CView::fitRectToView(ml::CRect& rect, CView* other) {
    // Best-known shape: both size chains compound, then the zero origin via
    // chained assignment. Byte diff vs retail is exactly one scheduler
    // transposition (retail issues 'sth r0,0(r3)' between the two final
    // subfs); every statement layout tried keeps either this swap, extsh
    // insertion, or reg drift.
    s16 w = other->mRectData.mViewSize.x - other->mRectData.mInsetLeft -
            other->mRectData.mInsetRight;
    s16 h = other->mRectData.mViewSize.y - other->mRectData.mInsetTop -
            other->mRectData.mInsetBottom;
    rect.mPos.y = rect.mPos.x = 0;
    rect.mSize.x = w;
    rect.mSize.y = h;
}

// ------------------------------------------------------------------
// Parent-chain position walkers. All four share the same upward walk:
// follow mParent while the parent passes the view-type filter and is not
// the CViewRoot singleton, accumulating each frame's view offset plus its
// content origin into (x, y). Retail emits the first step unrolled and
// computes the next node at the END of the loop body (bottom-tested), so
// each function below duplicates that structure.
// ------------------------------------------------------------------

// View-type filter used by the walkers -- retail uses the inline
// CView::convertToView predicate (rejects type < THREAD_CVIEW or >= MAX).
// us-80440f24: accumulated content origin + final frame's view-offset size.
ml::CRect16 CView::getScreenFrameRect() const {
    return ml::CRect16(getScreenFramePos(), mFrame.getFrameRect().mSize);
}

// us-80441044: accumulated content origin offset by this frame's own view
// offset (position only, no size).
ml::CPnt16 CView::getScreenPos() const {
    return getScreenFramePos() + mFrame.getFrame2ViewOffset();
}

// us-80441164: provisional rect from this frame's offsets and view size,
// then the walk recomputes the absolute origin.
ml::CRect16 CView::getScreenRect() const {
    ml::CRect16 rect = getRect();
    ml::CPnt16 framePos = getScreenFramePos();
    ml::CPnt16 pos = mFrame.getFrame2ViewPos(framePos);
    rect.mPos.x = pos.x;
    rect.mPos.y = pos.y;
    return rect;
}

// us-804412c0: like 8043E7CC but the size is shrunk by the view insets and
// the origin shifted by the left/top insets.
void CView::insetRectToView(ml::CRect& rect, CView* other) {
    CView* cur;
    s16 x = other->mFrame.mContent.x;
    s16 y = other->mFrame.mContent.y;

    cur = other->getParentView();
    while (cur != nullptr) {
        ml::CPnt16 pos = cur->mFrame.getViewPos();
        x += pos.x;
        y += pos.y;
        cur = cur->getParentView();
    }

    // The origin is the accumulated content origin plus this frame's view
    // offset, shifted by the left/top insets; the size loses both insets.
    ml::CPnt16 tail = other->mFrame.getFrame2ViewOffset();
    s16 py = y + tail.y;
    s16 px = x + tail.x;
    s16 posX = px + other->mRectData.mInsetLeft;
    s16 posY = py + other->mRectData.mInsetTop;
    s16 sizeX = other->mRectData.mViewSize.x - other->mRectData.mInsetLeft -
                other->mRectData.mInsetRight;
    s16 sizeY = other->mRectData.mViewSize.y - other->mRectData.mInsetTop -
                other->mRectData.mInsetBottom;
    rect.mPos.x = (s16)posX;
    rect.mPos.y = (s16)posY;
    rect.mSize.x = (s16)sizeX;
    rect.mSize.y = (s16)sizeY;
}

// us-8043f664: recompute this view's rect data from its frame. Bit0 of
// unk278 selects split-mode (negated view offset as content origin, size
// from parent or render mode); otherwise size = frame rect extent. Bit4
// (0x10) skips the setBoundsSize max-size clamp.
void CView::updateViewRect(const ml::CRect16& frame) {
    // setRect() on the client area of `frame`; retail has it inlined here.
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
