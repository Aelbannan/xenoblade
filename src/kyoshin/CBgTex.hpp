#pragma once

#include <types.h>

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>

// SDA globals (retail names; defined in common/sbss splits).
extern s32 sBgTexRefCount;
extern nw4r::lyt::ArcResourceAccessor* sCbgTexArcAccessor;

// Background layout texture widget; receives archive completion through IWorkEvent.
struct CBgTex : public IWorkEvent {

    CLayoutRegion mMemRegion; // 0x4
    CFileHandle* mFileHandle; // 0x14
    nw4r::lyt::Layout* mLayout; // 0x18
    bool mLayoutReady; // 0x1C
    u8 mLoaded; // 0x1D
    u8 mPtmMode; // 0x1E

    CBgTex(u8 arg);
    void createLayout();
    bool load();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void release();
    int isLoaded();
    void markLoaded();
    virtual ~CBgTex();
    virtual bool OnFileEvent(CEventFile* pEventFile);
};
