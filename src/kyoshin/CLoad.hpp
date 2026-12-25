#pragma once

#include <types.h>
#include <nw4r/lyt.h>
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"

class CFileHandle;
class CEventFile;

// Loading-screen layout controller: owns the lyt layout + animations used
// while a file request completes, driven by CEventFile callbacks.
// IWorkEvent is the retail base: __vt__5CLoad's slots are the base's 32
// event handlers, with ~CLoad and OnFileEvent overriding slots 0 and 2.
class CLoad : public IWorkEvent {
public:
    CLoad(u8 arg);
    virtual ~CLoad();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    /* 0x04 */ CLayoutRegion mMemRegion;
    /* 0x14 */ CFileHandle* mFileHandle;
    /* 0x18 */ nw4r::lyt::ArcResourceAccessor* mAccessor;
    /* 0x1C */ nw4r::lyt::Layout* mLayout;
    /* 0x20 */ nw4r::lyt::AnimTransform* mAnimTrans0;
    /* 0x24 */ nw4r::lyt::AnimTransform* mAnimTrans1;
    /* 0x28 */ u8 mIsLoaded;   // set once the layout was built from the archive
    /* 0x29 */ bool mDrawEnabled;   // draw gate (nonzero = draw allowed)
    /* 0x2A */ u8 mAnimStep;   // animation state machine step (0 idle, 1..3)
    /* 0x2B */ u8 mIsReady;
    /* 0x2C */ u8 mAnimSettled;    // clear while an animation runs, set when done
    /* 0x2D */ u8 mLayoutNo; // which layout: 0 = mf00_load00, 1 = mf00_load01 (gem crafting)

    enum AnimStep {
        ANIM_STEP_IDLE = 0,
        ANIM_STEP_FADE_IN = 1,
        ANIM_STEP_FADE_HOLD = 2,
        ANIM_STEP_RETRY = 3
    };

    void beginFileRequest();
    void updateLayout();
    void drawIfVisible(nw4r::lyt::DrawInfo* drawInfo);
    void teardownLayout();
    // int (not u8): retail callers test the return with a full-word cmpi.
    int isLoadReady();
    int isLoaded();
    int isAnimSettled();
    void startFadeInStep();
    void startRetryStep();
    void advanceFadeHold();
    void finishRetryIdle();
    void markFileArrived();
};

