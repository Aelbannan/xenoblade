#pragma once

#include <types.h>

#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "revolution/gx/GXTypes.h"

#include <nw4r/lyt.h>

// The bar with the title of a menu and the help for its buttons.
class CTitleAHelp : public IWorkEvent {
public:
    CTitleAHelp(char*, u8);
    virtual ~CTitleAHelp();
    void load();
    void updateHelp();
    void drawHelp(nw4r::lyt::DrawInfo*);
    void teardown();
    bool isInitialized();
    bool isVisible();
    bool isIdle();
    void beginOpen();
    void beginClose();
    void reopenFromClose();
    void markReplayClose();
    void setNameText(char*);
    void layoutHelpRow(u8);
    void setTitleVisible(bool visible);
    void setInfoText(char*);
    void setCautionVisible(bool visible);
    void setVisible(bool visible);
    void applyPaneTevColors();
    void applyPaneTevColorsAlt();
    void stepIn();
    void stepChange();
    void stepChangeBack();
    void stepOut();
    virtual bool OnFileEvent(CEventFile* pEventFile) override;

    CLayoutRegion mMemRegion;
    CFileHandle* mFileHandle;
    nw4r::lyt::ArcResourceAccessor* mArcResourceAccessor;
    nw4r::lyt::Layout* mLayout;
    nw4r::lyt::AnimTransform* mAnimIn; // "_in"
    nw4r::lyt::AnimTransform* mAnimChange; // "_change"
    bool mVisible; // false until the layout is built, and while the help is switched off
    s32 mState; // a State
    char* mName; // the title
    u8 mHelpId; // row of the key help shown
    bool mReady;
    bool mIdle; // no animation runs
    u8 mReplaying; // opens again once it is closed (name-guess)
    // Named after the animation that runs (name-guess).
    enum State {
        TITLE_HELP_CLOSED = 0,
        TITLE_HELP_IN = 1,
        TITLE_HELP_CHANGE = 2,
        TITLE_HELP_OPEN = 3,
        TITLE_HELP_CHANGE_BACK = 4,
        TITLE_HELP_OUT = 5
    };
};

#include "kyoshin/CItemBoxGrid_Color.hpp"
