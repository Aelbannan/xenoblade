#pragma once

#include <types.h>
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"

namespace nw4r { namespace lyt { class Layout; class AnimTransform; class DrawInfo; class ArcResourceAccessor; } }
class CFileHandle;

// The window for choosing a map, with ten rows.
class CMapSel : public IWorkEvent {
public:
    CMapSel();
    virtual ~CMapSel();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    void startLoad();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void term();
    int isLoaded();
    int isIdle();
    void init();
    void beginClose();
    void moveUp();
    void moveDown();
    void movePageUp();
    void movePageDown();
    u8 getSelectedMap();
    void tickOpen();
    void tickOpenList();
    void tickCloseList();
    void tickClose();
    void activate();
    void refreshList();
    void refreshImage();
    void loadImage();
    void requestImage();
    void updateCursor();

    CLayoutRegion mMemRegion;                  // 0x04
    CFileHandle* mFileHandle;                      // 0x14 - layout archive
    CFileHandle* mImageFile;                     // 0x18 - map image
    nw4r::lyt::ArcResourceAccessor* mArcAccessor;  // 0x1C
    TPLPalette* mImage;                      // 0x20 - loaded map image
    nw4r::lyt::Layout* mLayout;                    // 0x24
    nw4r::lyt::AnimTransform* mAnimIn;     // 0x28
    nw4r::lyt::AnimTransform* mAnimInfoIn;     // 0x2C
    u8 mActive;                                    // 0x30
    u8 mState;                                     // 0x31
    u8 mLoaded;                                   // 0x32
    u8 mIdle;                                  // 0x33
    CScrollBar mScrollBar;                         // 0x34
    CCur18 mCursor;                                // 0x74
    s8 mCursorRow;                                 // 0x8C
    s8 mTop;                                       // 0x8D - first map in the window
    u8 mMapIds[0x20];                              // 0x8E - the maps of the list
    u8 mCount;                                     // 0xAE
    u8 mImagePending;                              // 0xAF
    float mImageDelay;                                  // 0xB0 - image load delay

    // First the window comes in, then the list.
    enum MapSelState {
        MAP_SEL_STATE_CLOSED = 0,
        MAP_SEL_STATE_OPENING = 1,
        MAP_SEL_STATE_OPENING_LIST = 2,
        MAP_SEL_STATE_OPEN = 3,
        MAP_SEL_STATE_CLOSING_LIST = 4,
        MAP_SEL_STATE_CLOSING = 5
    };
};

#include "kyoshin/CMapSel.hpp"
#include "kyoshin/MenuUtil.hpp"

#include "kyoshin/plugin/ocBdat.hpp"
#include <stdio.h>
