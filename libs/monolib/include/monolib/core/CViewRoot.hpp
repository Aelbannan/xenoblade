#pragma once

#include <revolution/GX.h>
#include "monolib/monolib_types.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/work/CWorkThread.hpp"
#include "monolib/math/CRect16.hpp"

class CProc;
class CView;
class CDesktop;
class CViewFrame;

// name-guess: CViewRootPool. Fixed 32-entry stack of areas on the screen (same
// layout as CMsgParamRing: inline storage, array pointer, front, size,
// capacity). No RTTI.
struct CViewRootPool {
    CViewRootPool(u32 capacity);
    ~CViewRootPool() {
        mSize = 0;
        mFront = 0;
    }

    bool empty() const { return mSize == 0; }
    void pop() { if (!empty()) --mSize; }
    void push(const ml::CRect16& rect) {
        mArrayPtr[(s32)(mFront + mSize) % mCapacity] = rect;
        mSize++;
    }
    ml::CRect16& back() { return mArrayPtr[(s32)(mFront + mSize - 1) % mCapacity]; }

    ml::CRect16 mEntries[0x20];
    ml::CRect16* mArrayPtr;
    s32 mFront;
    u32 mSize;
    s32 mCapacity;
};
class CViewRoot : public CWorkThread {
public:
    CViewRoot(const char* pName, CWorkThread* pParent);
    virtual ~CViewRoot();

    static CViewRoot* spInstance;
    static u8 sRenderViewDisabled;
    static CViewRoot* create(CWorkThread* pParent);
    static CViewRoot* getInstance();
    static CView* getCurrent();
    static bool isCurrent(const CView* view);
    static bool isCurrentChild(const CView* view, const CView* current);
    static void updateViewRoot();
    static bool isInitialized();
    static void destroyProc(CProc* pProc);
    static void setCurrent(CView* view);
    static void invalidCurrent(CView* view);
    static void updateCache();
    static void renderView();
    static CView* getFullScreenView();
    static CView* getView(WORK_ID id);
    static CView* getRootView(CView* view);
    static void pushScissorRects(const ml::CRect16& viewport, const ml::CRect16& scissor, const ml::CRect16& view);
    static void popScissorRects();

    bool hasHistory(WORK_ID id) {
        reslist<WORK_ID>::iterator last = mViewHistory.end();
        return mViewHistory.find(id) != last;
    }

    void addHistory(const WORK_ID& id) {
        if (!hasHistory(id)) {
            mViewHistory.push_back(id);
        }
    }

    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    CViewRootPool mDrawAreas; //0x1C4 (name-guess)
    CViewRootPool mScissorAreas; //0x2D4 (name-guess)
    CViewRootPool mViewAreas; //0x3E4 (name-guess)
    reslist<WORK_ID> mViewHistory; //0x4F4
    CView* mCurrentView; //0x514
    CProc* mCurrentProc; //0x518 first process of mCurrentView (name-guess)
    CProc* mCurrentRootProc; //0x51C the root process above it (name-guess)
};

