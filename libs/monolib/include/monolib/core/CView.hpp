#pragma once

#include <types.h>
#include "monolib/work.hpp"
#include "monolib/math.hpp"
#include "monolib/util.hpp"
#include "monolib/core/CViewFrame.hpp"
#include "monolib/core/CViewRectData.hpp"
#include "monolib/core/CFontLayer.hpp"

class CSplitFrame;

//size: 0x470
class CView : public CWorkThread, public CFontLayer {
public:
    // mStateFlags
    enum StateFlags {
        STATE_FIT_PARENT = 1 << 0,     // fills the parent view, no frame
        STATE_NO_FRAME = 1 << 1,       // no frame either
        STATE_NO_COLOR_CLEAR = 1 << 2, // clears depth only
        STATE_NO_LOGIN_FOCUS = 1 << 3, // does not become current at login
        STATE_KEEP_BOUNDS = 1 << 4,
        STATE_SPLIT_FIXED = 1 << 5,
        STATE_HIDDEN = 1 << 6
    };

    // mStyleFlags
    enum StyleFlags {
        STYLE_FRAME = 1 << 0,
        STYLE_TITLE = 1 << 1,
        STYLE_MOVE_ANYWHERE = 1 << 7,
        STYLE_NO_RESIZE = 1 << 8,
        STYLE_NO_MOVE = 1 << 9
    };

    // Messages of mContextMsg, carried out by updateMsg.
    enum Message {
        MSG_ATTACH_WORK,     // WORK_ID
        MSG_ATTACH_EVENT,    // IWorkEvent*
        MSG_DETACH_WORK,     // WORK_ID
        MSG_FIT_PARENT,      // sets STATE_FIT_PARENT and STATE_NO_FRAME
        MSG_NO_COLOR_CLEAR,  // sets STATE_NO_COLOR_CLEAR
        MSG_COLOR_CLEAR,     // clears it
        MSG_SET_CURRENT,
        MSG_SET_SPLIT_FREE   // bool: whether the split line can be moved
    };

    // Priority levels for mPriority (lower values come first when the current view goes away).
    enum Priority {
        PRIORITY_OVERLAY = 2,
        PRIORITY_SKIP_MIN = 7,
        PRIORITY_DEFAULT = 0xb,
        PRIORITY_DESKTOP = 0x13
    };

    CView(const char* pName, CWorkThread* pParent);
    virtual ~CView();
    
    DECL_WORKTHREAD_CREATE(CView);

    virtual void wkUpdate();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    // Virtuals appended after the CWorkThread/IWorkEvent slots land in the
    // CFontLayer secondary sub-vtable (retail: 0xAC..0xCC, see the retail
    // vtable at .data:0x8056B5E0+0xA0).
    virtual int onPointerDrag(const CViewPointer* pointer);
    virtual int updatePointerShape(const CViewPointer* pointer);
    virtual bool detachRenderWork(CWorkThread* pThread);
    virtual bool detachEvent(IWorkEvent* event);
    virtual bool UnkVirtualFunc5();
    virtual bool UnkVirtualFunc6();
    virtual void UnkVirtualFunc7();
    virtual int onPointerRelease();
    virtual int onPointerPress(const CViewPointer* pointer);

    static void setDefaultFrameColor(const ml::CCol4& color);
    static CView* getCurrentView();
    void setRect(const ml::CRect16& rect);
    bool attachRenderWork(CWorkThread* pThread);
    void setDisp(bool show, bool dropCurrent);
    s16 getSplitLine() const;
    void setSplitLine(s16 line);
    void setCurrent();
    bool hasCurrent() const;
    void updateMsg();
    void renderView();
    void updateViewRect(const ml::CRect16& rect);
    bool enqueueContextMsg(u32 param);
    void sortChildViews();
    s32 getSplitFrameFlag();
    CView* checkSplitActive();
    s32 hasSplitViews() const;
    // Inline split-frame helpers (defined in CView.cpp): whether both panes
    // exist, and pane 1 / pane 2 when they do (else nullptr).
    inline bool isSplitView() const;
    inline CView* getSplitView1() const;
    inline CView* getSplitView2() const;
    CView* getParentView();
    float getAlpha() const { return mAlpha; }
    Priority getPriority() const { return mPriority; }
    ml::CRect16 getFrameRect() const { return mFrame.getFrameRect(); }
    s16 getFrameWidth() const { return mFrame.getFrameRect().mSize.x; }
    s16 getFrameHeight() const { return mFrame.getFrameRect().mSize.y; }

    bool checkState(u32 state) const {
        return (mStateFlags & state) != 0;
    }

    // The frame is drawn only while the view is not fitted to its parent.
    bool isFrameVisible() const {
        return (mStyleFlags & STYLE_FRAME) != 0 && (mStateFlags & STATE_FIT_PARENT) == 0 && (mStateFlags & STATE_NO_FRAME) == 0;
    }
    bool isTitleVisible() const {
        return (mStyleFlags & STYLE_TITLE) != 0 && (mStateFlags & STATE_FIT_PARENT) == 0 && (mStateFlags & STATE_NO_FRAME) == 0;
    }
    bool isMoveAnywhere() const {
        return (mStyleFlags & STYLE_MOVE_ANYWHERE) != 0 && (mStateFlags & STATE_FIT_PARENT) == 0 && (mStateFlags & STATE_NO_FRAME) == 0;
    }

    static ml::CCol4 sSplitBorderColor;  // split-line colour (CViewFrame::drawSplitBorder)
    static ml::CCol4 sFrameColor;
    static CView* sCurrentView;

    //Tries to cast the given thread to CView.
    static CView* convertToView(CWorkThread* pThread) {
        if(pThread == nullptr){
            return nullptr;
        }

        int type = pThread->mType;

        //Check if the thread's type is in the CView range
        if(THREAD_CVIEW > type || type >= THREAD_CVIEW_MAX) return nullptr;
        return static_cast<CView*>(pThread);
    }

    
    void getRect(ml::CRect16& rect){
        ml::CPnt16 offset = mFrame.getFrame2ViewOffset();

        rect.mPos.x = offset.x + mFrame.mContent.x;
        rect.mPos.y = offset.y + mFrame.mContent.y;
        rect.mSize.x = mRectData.mViewSize.x;
        rect.mSize.y = mRectData.mViewSize.y;
    }

    // Positions and rects on the screen: every parent's offset is added.
    ml::CPnt16 getScreenFramePos() const;
    ml::CRect16 getScreenFrameRect() const;
    ml::CPnt16 getScreenPos() const;
    ml::CRect16 getScreenRect() const;
    inline void drawBackground();

    // name-guess: takes a detached work out of the list.
    void removeWorkID(WORK_ID id){
        mWorkIDList.remove(id);
    }

    const reslist<WORK_ID>& getWorkIDList() const {
        return mWorkIDList;
    }

    // Sets the view's own name, and the thread name while that is still empty.
    void setName(const char* name){
        mName = name;
        if(CWorkThread::mName.empty()){
            CWorkThread::mName = name;
        }
    }

    // View rect as a value: screen position of the client area and the viewport size.
    ml::CRect16 getRect() const {
        const ml::CPnt16& size = mRectData.mViewSize;
        return ml::CRect16(mFrame.getViewPos(), size);
    }

    inline ml::CRect16 getScissorRect();
    inline ml::CRect16 getPaneRect();
    inline ml::CRect16 getSplitRect(const CView* view) const;

    void setClearColor(const ml::CCol4& color){
        mClearColor = color;
    }

    // name-guess: whether the view clears its colour before it is drawn.
    void setColorClear(bool clear){
        u32 msg = MSG_NO_COLOR_CLEAR;
        if(clear){
            msg = MSG_COLOR_CLEAR;
        }
        mContextMsg.enqueue(msg);
    }

    // Client area (the view without its insets), relative to the view and on the screen.
    ml::CRect16 getClientRect() const;
    ml::CRect16 getScreenClientRect() const;

    //0x0: vtable 1
    //0x4-1C4: CWorkThread
    //0x1C4: vtable 2
    CViewRectDataCore mRectData; //0x1C8
    CViewFrame mFrame; //0x1DC
    reslist<WORK_ID> mWorkIDList; //0x238 (work ids attached to this view)
    reslist<IWorkEvent*> mEventList; //0x258 (events attached to this view)
    u32 mStateFlags; //0x278 StateFlags
    u32 mStyleFlags; //0x27C StyleFlags
    CMsgParam<10> mContextMsg; //0x280
    ml::FixStr<64> mName; //0x400
    ml::CCol4 mClearColor; //0x444 clear colour
    u32 mGXCacheId; //0x454
    float mAlpha; //0x458
    CSplitFrame* mSplitFrame; //0x45C split-frame layout attached to this view
    Priority mPriority; //0x460 name-guess: lower values come first when the current view goes away
    // Only cleared.
    s16 unk464;
    s16 unk466;
    s16 unk468;
    s16 unk46A;
    u8 unk46C[0x470 - 0x46C];
};
