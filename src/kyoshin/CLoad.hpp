#pragma once

#include <types.h>
#include <nw4r/lyt.h>
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"

class CFileHandle;
class CEventFile;

// The loading screen.
class CLoad : public IWorkEvent {
public:
    CLoad(u8 layoutNo);
    virtual ~CLoad();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    /* 0x04 */ CLayoutRegion mMemRegion;
    /* 0x14 */ CFileHandle* mFileHandle;
    /* 0x18 */ nw4r::lyt::ArcResourceAccessor* mAccessor;
    /* 0x1C */ nw4r::lyt::Layout* mLayout;
    /* 0x20 */ nw4r::lyt::AnimTransform* mAnimIn;
    /* 0x24 */ nw4r::lyt::AnimTransform* mAnimLoop;
    /* 0x28 */ bool mIsLoaded;   // set once the layout was built from the archive
    /* 0x29 */ bool mDrawEnabled;   // cleared while the save menu is open
    /* 0x2A */ u8 mAnimStep;   // an AnimStep
    /* 0x2B */ bool mIsReady;
    /* 0x2C */ bool mIdle;  // neither fading in nor out
    /* 0x2D */ u8 mLayoutNo; // which layout: 0 = mf00_load00, 1 = mf00_load01 (gem crafting)

    enum AnimStep {
        ANIM_STEP_IDLE = 0,
        ANIM_STEP_FADE_IN = 1,
        ANIM_STEP_LOOP = 2,
        ANIM_STEP_FADE_OUT = 3
    };

    void load();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void term();
    bool isLoadReady();
    bool isLoaded();
    bool isIdle();
    void fadeIn();
    void fadeOut();
    void stepFadeIn();
    void stepFadeOut();
    void markReady();
};

