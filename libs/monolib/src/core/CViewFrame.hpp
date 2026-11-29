#pragma once

#include <types.h>
#include "monolib/core/CView.hpp"
#include "monolib/core/CDrawGX.hpp"
#include "monolib/core/CViewRectData.hpp"

class CViewFrame {
public:
    CViewFrame();
    void CView_UnkVirtualFunc1();
    void drawSplitBorder(void* draw);
    void drawFrameBorder();
    void drawBorderEdge(void* draw, void* pos);
    int updateViewFrameRect(int threadType);
    int hitTestFrame(CWorkThread* pThread);
    void detachRenderWork();
    void CView_UnkVirtualFunc9();
    int CView_UnkVirtualFunc8();
    void getFrame2ViewRect(ml::CRect16&, const CViewFrame*);

    // TODO: add fields
    void setViewFrameMode(u32 val);
    void getFrame2ViewOffset(ml::CRect16&, const CViewFrame*);
    void func_8043FD10();
};

