#pragma once

// CPresentWin class definition only, so owners that embed a CPresentWin by
// value (CItemBoxGrid) can include it without CPresentWin.hpp's helpers.
#include <types.h>
#include <nw4r/lyt.h>
#include "monolib/work/IWorkEvent.hpp"

class CPresentWin : public IWorkEvent {
public:
    CPresentWin();
    virtual ~CPresentWin();

    void init(nw4r::lyt::ArcResourceAccessor* accessor);
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void term();
    u32 isActive();
    u32 isSettled();
    void open();
    void advanceState();
    void showRank();
    void setAnimText(u16 idx);
    void stepCounterBack();
    void stepCounter();
    void dispatchCounterStepBack();
    void togglePath();
    u32 getPath();
    u32 isBusy();
    u8 getRankA();
    u8 getRankB();
    void stepOpenAnim();
    void stepCloseAnim();
    void stepResultAnim();
    void repaintItemA();
    void repaintItemB();
    void collectData();
    u8 lookupRank(u32 index);

    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x04
    nw4r::lyt::Layout* mpLayout;              // 0x08
    nw4r::lyt::AnimTransform* mpAnimTrans0;    // 0x0C
    nw4r::lyt::AnimTransform* mpAnimTrans1;    // 0x10
    nw4r::lyt::Pane* mPane14;                  // 0x14
    nw4r::lyt::Pane* mPane18;                  // 0x18
    nw4r::lyt::Pane* mPane1C;                  // 0x1C
    nw4r::lyt::Pane* mPane20;                  // 0x20
    nw4r::lyt::Pane* mPane24;                  // 0x24
    nw4r::lyt::Pane* mPane28;                  // 0x28
    nw4r::lyt::Pane* mPane2C;                  // 0x2C
    u8 mField30;                               // 0x30
    u8 mField31;                               // 0x31
    u8 mField32;                               // 0x32
    u8 mField33;                               // 0x33
    u16 mField34;                              // 0x34-0x35 (item id read by showPresentRank)
    u8 mField36;                               // 0x36
    u8 mField37;                               // 0x37
    u8 mField38;                               // 0x38
    u8 mDataArray[8];                          // 0x39-0x40 (indexed by lookupPresentRank)
    u8 mDataCount;                             // 0x41
};
