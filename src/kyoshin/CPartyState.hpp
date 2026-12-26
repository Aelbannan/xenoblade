#pragma once

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>

#include "kyoshin/CBaseCur.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

// +0x34: the cursor ("curs22"), defined in CCur.cpp.

class CEventFile;

class CPartyState : public IWorkEvent {
public:
    CPartyState();
    virtual ~CPartyState();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    bool isPartySettled();
    bool isPartyIdle();
    bool isPartyReady();
    bool isPartyHighlightSet();
    bool isPartyCloseRequested();
    int getPartySelectIndex();

    void loadLayoutArc();
    void advancePanel();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void term();
    void setupSelect();
    void startClose();
    void stepSelectBack();
    void stepSelectForward();
    void pageDown();
    void pageUp();
    void cancelSelect();
    // The highlighted member is let go. name-guess
    void clearHighlight();
    // 0 no member is highlighted, 1 another one than the selected one, 2 the selected one. name-guess
    u8 getHighlightState();
    void confirmSelect();
    void stepOpenAnim();
    void finishIntroAnim();
    void stepCloseAnim();
    void finishClose();
    void refreshPanel();
    void refreshCursor();
    void rebuildSelect();
    void swapMembers();
    void refreshHeader();
    void scaleSlotPane(u16 memberIdx, const char* paneName);
    void positionPane(float value, float max, u32 member, const char* name);

    CLayoutRegion mMemRegion;               // 0x04 (0x10 bytes)
    CFileHandle* mFileHandle;                   // 0x14
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x18
    nw4r::lyt::Layout* mLayout;                 // 0x1C
    nw4r::lyt::AnimTransform* mAnimTrans1;      // 0x20
    nw4r::lyt::AnimTransform* mAnimTrans0;      // 0x24
    // 0x28 - panel built/active gate (CPartyState::advancePanel/CPartyState::draw) // name-guess
    u8 mPanelActive;
    // mPanelState (name-guess)
    enum PanelState {
        STATE_CLOSED = 0,
        STATE_OPENING = 1,
        STATE_OPENING_MEMBERS = 2,
        STATE_OPEN = 3,
        STATE_CLOSING_MEMBERS = 4,
        STATE_CLOSING = 5
    };

    s32 mPanelState;                            // 0x2C - a PanelState // name-guess
    bool mIsPartySettled;                       // 0x30 - isPartySettled() flag // name-guess
    bool mIsPartyIdle;                          // 0x31 - isPartyIdle() flag // name-guess
    CCur22 mCur22;                              // 0x34 (0x18 bytes)
    u8 mPartySelectIndex;                       // 0x4C - current selected party member index (getPartySelectIndex) // name-guess
    s8 mHighlightIndex;                         // 0x4D - highlighted slot, -1 = none (isPartyHighlightSet) // name-guess
    bool mCloseRequested;                       // 0x4E - isPartyCloseRequested() flag // name-guess
    u8 mSlotPanes[0x56 - 0x4F];                 // 0x4F - 7 per-member slot bytes (pane-name index)
    u8 mSlotWriteCount;                         // 0x56 - slot-write counter (CPartyState::rebuildSelect) // name-guess
    bool mIsPartyReady;                         // 0x57 - isPartyReady() flag // name-guess
};

// Five places, copied as a whole.
struct CPartyStateFiveFloats {
    float f[5];
};

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

#include "kyoshin/cf/CtrlRemoteApi.hpp"

class CScn;

#include <stdio.h>

// Character-data lookup.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

