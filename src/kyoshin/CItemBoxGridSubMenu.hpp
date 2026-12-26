#pragma once

#include <types.h>

#include <nw4r/lyt.h>
#include "monolib/work/IWorkEvent.hpp"

// The small menu with the options for an item of the box: use it or give it away, or throw it away.

class CItemBoxGridSubMenu : public IWorkEvent {
public:
    nw4r::lyt::ArcResourceAccessor* mAccessor;       // 0x04 -- resource accessor
    nw4r::lyt::Layout* mLayout;                      // 0x08 -- layout
    nw4r::lyt::AnimTransform* mAnimIn;          // 0x0C -- opening animation, run backwards to close
    nw4r::lyt::Pane* mProportionPane;                // 0x10 -- pane "nul_proportion", scales the menu to the screen
    nw4r::lyt::TextBox* mOptionText1;                // 0x14 -- first option
    nw4r::lyt::TextBox* mOptionText2;                // 0x18 -- second option
    nw4r::lyt::TextBox* mOptionText3;                // 0x1C -- third option
    bool mIsVisible;                                 // 0x20 -- whether drawn/interactive
    bool mIsIdle;                                    // 0x21 -- no opening or closing animation runs
    u8 mAnimState;                                   // 0x22 -- an AnimState
    u8 mOptionCount;                                 // 0x23 -- 0 before setupOptions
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
    bool isIdle();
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
    // name-guess: what the box does with the item.
    enum Action {
        ACTION_NONE = 0,
        ACTION_THROW_AWAY = 1,
        ACTION_USE = 2 // read an arts book, give a present
    };
    u8 getChosenAction();

    nw4r::math::VEC3 getCursorPos();
};

