#pragma once

#include <types.h>

#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>

// A picture that covers the screen and fades in and out.
class CFade : public IWorkEvent {
public:
    CFade();
    virtual ~CFade();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void StartLoad();
    void Update();
    void Draw(nw4r::lyt::DrawInfo* drawInfo);
    void Unload();
    bool IsReady();
    bool IsVisible();
    void In();
    void FadeOut();
    void StepFadeIn();
    void StepFadeOut();
    void MarkLoaded();

    CLayoutRegion mMemRegion;            // 0x04
    CFileHandle* mFileHandle;                // 0x14
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x18
    nw4r::lyt::Layout* mLayout;              // 0x1C
    nw4r::lyt::AnimTransform* mAnimTrans;    // 0x20

    u8 mIsLoaded;   // 0x24 - true after OnFileEvent completes loading
    // mFadeState (name-guess)
    enum FadeState {
        FADE_STATE_IDLE = 0,
        FADE_STATE_FADING_IN = 1,
        FADE_STATE_FADED_IN = 2,
        FADE_STATE_FADING_OUT = 3
    };

    u8 mFadeState;  // 0x25 a FadeState
    bool mReady;    // 0x26 - true after layout is attached and visible
    bool mVisible;  // 0x27 - visibility flag (toggled during fade animation)
};