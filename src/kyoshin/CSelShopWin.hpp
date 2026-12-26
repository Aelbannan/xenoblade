#pragma once

#include <types.h>
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "monolib/core.hpp"
#include "monolib/work.hpp"
#include "monolib/lib.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <nw4r/math/math_types.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

/* Shop window widget; receives its arc through IWorkEvent::OnFileEvent. */
class CSelShopWin : public IWorkEvent {
public:
    CSelShopWin();
    virtual ~CSelShopWin();
    void loadShopWinArc();
    void driveShopWinAnim();
    void drawShopWin(nw4r::lyt::DrawInfo* drawInfo);
    void teardownShopWin();
    void showShopWin();
    void hideShopWin();
    void markShopWinBuilt();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    bool isShopWinLoaded();
    bool isShopWinAnimActive();

    // +0x04
    CLayoutRegion mMemRegion;
    // +0x14
    CFileHandle* mFileHandle;
    // +0x18
    nw4r::lyt::ArcResourceAccessor* mAccessor;
    // +0x1C
    nw4r::lyt::Layout* mLayout;
    // +0x20
    nw4r::lyt::AnimTransform* mAnimTransform;
    // +0x24
    u8 mIsLayoutBuilt;
    // +0x25
    bool mIsLoaded;
    // +0x26 0 idle, 1 opening, 2 open, 3 closing
    // mAnimState (name-guess)
    enum AnimState {
        STATE_CLOSED = 0,
        STATE_OPENING = 1,
        STATE_OPEN = 2,
        STATE_CLOSING = 3
    };

    u8 mAnimState;
    // +0x27
    bool mAnimActive;
    void advanceShopWinOpen();
    void rewindShopWinClose();

    nw4r::math::VEC3 getPanePos(int idx);
};
