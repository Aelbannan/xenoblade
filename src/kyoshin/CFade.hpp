#pragma once

#include <types.h>

#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>

// Shared string pool (split1 .rodata): fade layout arc filename.
extern const char lbl_eu_8050B5A0[];
// SDA float - fade animation frame target (defined in CFade.cpp as
// const f32 1.0f; the .rodata arc-name string is defined there too;
// OnFileEvent fetches the handle first to keep order).

// Per-map "markerlistNNNN" BDAT table names (indexed by map id), defined in
// CFade.cpp; read by CFloorMap's marker placement.
extern const char* markerNameTable[28];

/* Fade overlay layout widget. Loads and animates a nw4r layout for fade-in/out
effects; receives its archive through IWorkEvent::OnFileEvent. */
class CFade : public IWorkEvent {
public:
    CFade();
    virtual ~CFade();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void StartLoad();
    void Update();
    void Draw(nw4r::lyt::DrawInfo* drawInfo);
    void Unload();
    int IsReady();
    int IsVisible();
    void In();
    void FadeOut();
    void StepFadeIn();
    void StepFadeOut();
    void MarkLoaded();

    UnkClass_8045F564 mMemRegion;            // 0x04
    CFileHandle* mFileHandle;                // 0x14
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x18
    nw4r::lyt::Layout* mLayout;              // 0x1C
    nw4r::lyt::AnimTransform* mAnimTrans;    // 0x20

    u8 mIsLoaded;   // 0x24 - true after OnFileEvent completes loading
    u8 mFadeState;  // 0x25 - 0:idle, 1:fading in, 2:faded in, 3:fading out
    u8 mReady;      // 0x26 - true after layout is attached and visible
    u8 mVisible;    // 0x27 - visibility flag (toggled during fade animation)
};