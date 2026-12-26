#pragma once

#include <types.h>

#include <nw4r/lyt.h>
#include "monolib/work/IWorkEvent.hpp"

// The small menu with up to three answers for a cell of the item box.

class CItemBoxGridSubMenu : public IWorkEvent {
public:
    nw4r::lyt::ArcResourceAccessor* mAccessor;       // 0x04 -- resource accessor
    nw4r::lyt::Layout* mLayout;                      // 0x08 -- layout
    nw4r::lyt::AnimTransform* mAnimDefault;          // 0x0C -- default animation
    nw4r::lyt::Pane* mRootPane;                      // 0x10 -- first child pane
    nw4r::lyt::TextBox* mTxtBoxA;                    // 0x14 -- textbox A
    nw4r::lyt::TextBox* mTxtBoxB;                    // 0x18 -- textbox B
    nw4r::lyt::TextBox* mTxtBoxC;                    // 0x1C -- textbox C
    bool mIsVisible;                                 // 0x20 -- whether drawn/interactive
    bool mIsOpened;                                  // 0x21 -- whether fully opened
    u8 mAnimState;                                   // 0x22 -- 0=closed, 1=opening, 2=open, 3=closing
    u8 mSubState;                                    // 0x23 -- 0=idle, 1/2/3 = sub-action
    s8 mSelectedIdx;                                 // 0x24 -- index of selected item, -1 = none

    CItemBoxGridSubMenu();
    virtual ~CItemBoxGridSubMenu();

    void initLayout(nw4r::lyt::ArcResourceAccessor* accessor);
    void move();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void termLayout();
    void beginClose();
    void clearSelection();
    void advanceOpen();
    void advanceClose();

    bool isVisible();
    bool isOpened();
    void selectPrev();
    void beginOpen();
    void selectNext();
    void setupOptions(int itemKind);

    enum AnimState {
        ANIM_STATE_CLOSED = 0,
        ANIM_STATE_OPENING = 1,
        ANIM_STATE_OPEN = 2,
        ANIM_STATE_CLOSING = 3
    };
    u8 getOptionCount();

    nw4r::math::VEC3 getCursorPos();
};

