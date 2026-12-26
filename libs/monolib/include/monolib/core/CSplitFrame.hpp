#pragma once

#include <types.h>
#include "monolib/math/CRect16.hpp"
#include "monolib/work/CWorkThreadSystem.hpp" // WORK_ID

class CView;

// Splits a view into two panes, each with a view of its own.
class CSplitFrame {
public:
    virtual ~CSplitFrame();

    CView* getView1();
    CView* getView2();
    bool isActive();
    s16 getSplitLine();
    void apply();
    void setSplitLine(s16 line);

    CView* mParent; // 0x4
    u8 mVertical; // 0x8 nonzero: the panes lie one above the other
    u8 pad_09;
    s16 mSplitX; // 0xa distance of the line from the left
    s16 mSplitY; // 0xc and from the top
    u16 pad_0E;
    WORK_ID mView1; // 0x10
    WORK_ID mView2; // 0x14

    ml::CRect16 getPane1() const;
    ml::CRect16 getPane2() const;

    // Compute the scissor rectangle for the first pane.
    ml::CRect16 getScissorRect1() const;

    // Compute the scissor rectangle for the second pane (beyond the border).
    ml::CRect16 getScissorRect2() const;
};
