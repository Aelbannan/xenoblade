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

// The window of a shopkeeper with its three answers.
class CSelShopWin : public IWorkEvent {
public:
    CSelShopWin();
    virtual ~CSelShopWin();
    void load();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void term();
    void open();
    void close();
    void markReady();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    bool isReady();
    bool isIdle();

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
    // +0x24 the layout is built: it is animated and drawn
    u8 mLoaded;
    // +0x25 false while the archive is loading
    bool mReady;
    // name-guess
    enum State {
        STATE_CLOSED = 0,
        STATE_OPENING = 1,
        STATE_OPEN = 2,
        STATE_CLOSING = 3
    };

    // +0x26 a State
    u8 mState;
    // +0x27 no opening or closing animation runs
    bool mIdle;
    void stepOpenAnim();
    void stepCloseAnim();

    nw4r::math::VEC3 getPanePos(int idx);
};
