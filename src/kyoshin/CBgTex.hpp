#pragma once

#include <types.h>

#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>

extern s32 sBgTexRefCount;
extern nw4r::lyt::ArcResourceAccessor* sCbgTexArcAccessor;

// Background layout texture widget; receives archive completion through IWorkEvent.
struct CBgTex : public IWorkEvent {

    CLayoutRegion mMemRegion; // 0x4
    CFileHandle* mFileHandle; // 0x14
    nw4r::lyt::Layout* mLayout; // 0x18
    bool mLayoutReady; // 0x1C
    bool mLoaded; // 0x1D
    u8 mPtmMode; // 0x1E

    CBgTex(u8 ptmMode);
    void createLayout();
    bool load();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void release();
    bool isLoaded();
    void markLoaded();
    virtual ~CBgTex();
    virtual bool OnFileEvent(CEventFile* pEventFile);
};
