#pragma once

#include <types.h>
#include "monolib/core/CViewRectData.hpp"
#include "monolib/work/CWorkThread.hpp"

class CView {
public:
    CView();
    virtual ~CView();
    void CView_UnkVirtualFunc7();
    void updateViewRect();
    s32 checkSplitActive();
    void CView_UnkVirtualFunc3();
    void enqueueContextMsg();
    void CView_UnkVirtualFunc4();
    CView* updateViewState();
    void accumRectToView();
    void accumRectToView();
    void clipRectToView();
    void adjustRectForView();
    void applyRectToView();
    void insetRectToView();
    void fitRectToView();
    void wkStandbyLogin();
    void wkStandbyLogout();

    // TODO: add fields
    void setDefaultFrameColor(const ml::CCol4& color);
    s32 hasSplitViews() const;
    void setDisp(bool r4, bool r5);
    u8 getSplitFrameFlag();
    s16 getSplitLine();
    void setSplitLine(s16 line);
    bool hasCurrent() const;
    void CView_UnkVirtualFunc9();
    void CView_UnkVirtualFunc8();
    bool detachRenderWork(CWorkThread* pThread);
    void wkUpdate();
    void getCurrentView();
    bool CView_UnkVirtualFunc6();
    bool CView_UnkVirtualFunc5();
    void CView_UnkVirtualFunc1();
};

class CViewFrame;  // canonical definition lives in monolib/core/CViewFrame.hpp

