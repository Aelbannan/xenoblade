#pragma once

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>

#include "kyoshin/CBaseCur.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

/* Cursor widget embedded at +0x34 (loads layout "curs22"). Its constructor
   and destructor are defined in the CCur unit. */

class CEventFile;

class CPartyState : public IWorkEvent {
public:
    CPartyState();
    virtual ~CPartyState();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    int isPartySettled();
    int isPartyIdle();
    int isPartyReady();
    int isPartyHighlightSet();
    int isPartyCloseRequested();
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
    void positionPane(float f1, float f2, u32 arg4, const char* name);

    CLayoutRegion mMemRegion;               // 0x04 (0x10 bytes)
    CFileHandle* mFileHandle;                   // 0x14
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x18
    nw4r::lyt::Layout* mLayout;                 // 0x1C
    nw4r::lyt::AnimTransform* mAnimTrans1;      // 0x20
    nw4r::lyt::AnimTransform* mAnimTrans0;      // 0x24
    // 0x28 - panel built/active gate (CPartyState::advancePanel/CPartyState::draw) // name-guess
    u8 mPanelActive;
    s32 mPanelState;                            // 0x2C - panel advance state (0 idle .. 5 closing; retail compares signed) // name-guess
    u8 mIsPartySettled;                         // 0x30 - isPartySettled() flag // name-guess
    u8 mIsPartyIdle;                            // 0x31 - isPartyIdle() flag // name-guess
    CCur22 mCur22;                              // 0x34 (0x18 bytes)
    u8 mPartySelectIndex;                       // 0x4C - current selected party member index (getPartySelectIndex) // name-guess
    s8 mHighlightIndex;                         // 0x4D - highlighted slot, -1 = none (isPartyHighlightSet) // name-guess
    u8 mCloseRequested;                         // 0x4E - isPartyCloseRequested() flag // name-guess
    u8 field_0x4F[0x56 - 0x4F];                 // 0x4F - 7 per-member slot bytes (pane-name index)
    u8 mSlotWriteCount;                         // 0x56 - slot-write counter (CPartyState::rebuildSelect) // name-guess
    u8 mIsPartyReady;                           // 0x57 - isPartyReady() flag // name-guess
};

// 5-float position table copy used by CPartyState::positionPane (matches the retail's
// mtctr-2 + tail copy loop).
struct CPartyStateFiveFloats {
    float f[5];
};

/* ---- imports (declared here, never locally in the .cpp) ---- */

// UI sound effect; retail symbol is the C++ mangled playUISound__FUl.

// nw4r anim-transform frame checker; retail symbol is the C++ mangled
// advanceAnimTransform__FPQ34nw4r3lyt13AnimTransformf.

// Layout/accessor release helpers (C++ mangled retail symbols, mirroring the
// canonical declarations in code_80135FDC.hpp, which conflicts with
// CEquipItemBox.hpp's BdatTouchStringCell in this TU).

// Party-select helpers.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

#include "kyoshin/cf/CtrlRemoteApi.hpp"

// Party-slot data-table pointers (.sdata).

// Layout + anim builders (retail symbols are the C++ mangled names).

// cf::CfGameManager helper. US retail keeps the no-arg Fv suffix but the call
// site passes two arguments; declare the retail symbol verbatim under C
// linkage (a C++ declaration would re-mangle the suffix into an overload).

// Scene object behind the common-archive alloc handle (virtual at vtable
// 0x2C of *gmScene; returns an mtl alloc handle).
class CScn;

// Cursor per-frame update (defined in the CCur unit).

#include <stdio.h>

// Character-data lookup.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

// CPartyState vtable (.data) - stored at +0 by the constructor. Declared as
// an array so MWCC uses full 32-bit (lis/addi) addressing like the retail.

// Animation target frame for CPartyState::finishIntroAnim.
// const lets MWCC hoist the lfs to the function top (matches the matched
// CItemBoxInfo/CCollepedia frame-check shapes).
