#pragma once

#include <types.h>

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CBaseCur.hpp"

#include <nw4r/lyt.h>
#include <revolution/gx/GXTypes.h>
#include "kyoshin/code_80135FDC_State.hpp"

// Forward decls (nw4r math VEC3 is only used as a pointer in the cursor view).
namespace nw4r { namespace math { struct VEC3; } }

/*
 * Title-screen UI widget. Layout (0x88 bytes):
 *   +0x00: vtable pointer (__vt__6CTitle, IWorkEvent-derived)
 *   +0x04: UnkClass_8045F564 scratch mem region (0x10)
 *   +0x14: CFileHandle* - async load handle
 *   +0x18: ArcResourceAccessor* - built from the loaded arc
 *   +0x1C: u8 - layout-ready flag
 *   +0x20: u32 (opaque; used as a pointer w/ vtable by CTitle_confirmSelection)
 *   +0x24: u8 - phase/state
 *   +0x25: s8 - menu selection index (-1 = none)
 *   +0x2C: CTitleLogo (0x1C)
 *   +0x48: CTitleMenu (0x28)
 *   +0x70: CCur18 cursor (0x18, opaque)
 */
class CTitleLogo {
public:
    CTitleLogo();
    virtual ~CTitleLogo() {}

    /* 0x04 */ nw4r::lyt::ArcResourceAccessor* mAccessor;
    /* 0x08 */ nw4r::lyt::Layout* mLayout;
    /* 0x0C */ nw4r::lyt::AnimTransform* mAnimTrans0;
    /* 0x10 */ nw4r::lyt::AnimTransform* mAnimTrans1;
    /* 0x14 */ nw4r::lyt::AnimTransform* mAnimTrans2;
    /* 0x18 */ u8 field_0x18; // active flag
    /* 0x19 */ u8 field_0x19; // phase flag (init 1)
    /* 0x1A */ u8 field_0x1A; // state machine index (0..3)

    void build(nw4r::lyt::ArcResourceAccessor* arcResAcc);
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void release();
    void activate();
    void beginOutro();
    void stepState1();
    void bindIntro();
    void bindAnim1();
    void bindAnim2();

    // State handlers dispatched through sStateFuncs[field_0x1A].
    void nop();
    void onAnim0Done();
    void tickAnim1();
    void onAnim2Done();
    static void (CTitleLogo::*sStateFuncs[4])();
};

class CTitleMenu {
public:
    CTitleMenu();
    virtual ~CTitleMenu() {}

    /* 0x04 */ nw4r::lyt::ArcResourceAccessor* mAccessor;
    /* 0x08 */ nw4r::lyt::Layout* mLayout;
    /* 0x0C */ nw4r::lyt::AnimTransform* mAnimTrans0;
    /* 0x10 */ nw4r::lyt::AnimTransform* mAnimTrans1;
    /* 0x14 */ nw4r::lyt::AnimTransform* mAnimTrans2;
    /* 0x18 */ nw4r::lyt::AnimTransform* mAnimTrans3;
    /* 0x1C */ nw4r::lyt::AnimTransform* mAnimTrans4;
    /* 0x20 */ nw4r::lyt::AnimTransform* mAnimTrans5;
    /* 0x24 */ u8 field_0x24; // active flag
    /* 0x25 */ u8 field_0x25; // phase flag (init 1)
    /* 0x26 */ u8 field_0x26; // state machine index (0..6)

    void build(nw4r::lyt::ArcResourceAccessor* arcResAcc);
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void release();
    void activate();
    void beginOutro();
    void advanceToState4();
    void beginFinal();
    void stepState4();
    void bindIntro();
    void bindAnim1();
    void bindAnim2();
    void bindAnim3();
    void bindAnim4();
    void bindOutro();
    nw4r::math::VEC3 calcCursorPos(u8 val);

    // State handlers dispatched through sStateFuncs[field_0x26].
    void nop();
    void onAnim0Done();
    void tickAnim1();
    void onAnim2Done();
    void onAnim3Done();
    void tickAnim4();
    void onAnim5Done();
    static void (CTitleMenu::*sStateFuncs[7])();
};

// Opaque controller behind CTitle::field_0x20: only the virtual at vtable
// +0x0C (declared index 1) is invoked from this TU - it receives the menu
// selection index. All-pure so MWCC emits no vtable for the view itself.
class CTitleAction {
public:
    virtual void vf00() = 0;                 // index 0 -> +0x08
    virtual void vf01(int selection) = 0;    // index 1 -> +0x0C
};

class CTitle : public IWorkEvent {
public:
    CTitle();
    virtual ~CTitle();
    virtual bool OnFileEvent(CEventFile* pEventFile) override;

    /* 0x04 */ UnkClass_8045F564 mMemRegion;
    /* 0x14 */ CFileHandle* mFileHandle;
    /* 0x18 */ nw4r::lyt::ArcResourceAccessor* mAccessor;
    /* 0x1C */ u8 field_0x1C; // 1 once the layout is built
    /* 0x1D */ u8 field_0x1D[0x03]; // padding
    /* 0x20 */ CTitleAction* field_0x20;
    /* 0x24 */ u8 field_0x24; // phase/state
    /* 0x25 */ s8 field_0x25; // menu selection index (-1 = none)
    /* 0x26 */ u8 field_0x26[0x06]; // padding
    /* 0x2C */ CTitleLogo mLogo;
    /* 0x48 */ CTitleMenu mMenu;
    /* 0x70 */ CCur18 mCur;

    void startLoad();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void teardown();
    int isLoadDone();
    int isAnimDone();
    void showMenu();
    void beginLogoOutro();
    void beginMenuOutro();
    void moveCursorUp();
    void moveCursorDown();
    int confirmSelection();
    void stepLogoMenu();

    // State handlers dispatched through sStateFuncs[field_0x24].
    void nopA();
    void setState2IfFlag();
    void nopB();
    void showTitle();
    void enterSelection();
    void nopC();
    void resetState();
    static void (CTitle::*sStateFuncs[7])();
}; // sizeof 0x88

// C-linkage imports / retail short-name decls (retail stripped manglings in
// this TU; keep linkage/signatures verbatim). noinline: retail calls each sub
// ctor via bl, so the call must survive.
extern "C" UnkClass_8045F564* __ct__17UnkClass_8045F564Fv(UnkClass_8045F564* self);
void CTitle_fileEventCallback(void* a, unsigned int b, unsigned char v);
int NandTitleFile(void (*pCallback)(void*, unsigned int, unsigned char));
// Menu-cursor SFX cue (mangles to playUISound__FUl).
// Cursor-position builder (retail calls it via bl, so keep it out of line).

extern u32 gmPauseFlags;
#include "kyoshin/CTitleAHelp.hpp"  // setGXColorS10 (defined in CTitleAHelp.cpp)


namespace cf {

class CfObjectMove;

// +0x04 battle sub-object of a getCfObjectPc result (CfObjectPc): its vtable
// +0x30 virtual (declared index 10 with the 2-entry RTTI prefix) returns a
// word holder whose first word is the actor id queried by testActorStatus.
class CHelpBattleSub4 {
public:
    virtual void vf00() = 0;  // index 0
    virtual void vf04() = 0;  // index 1
    virtual void vf08() = 0;  // index 2
    virtual void vf0C() = 0;  // index 3
    virtual void vf10() = 0;  // index 4
    virtual void vf14() = 0;  // index 5
    virtual void vf18() = 0;  // index 6
    virtual void vf1C() = 0;  // index 7
    virtual void vf20() = 0;  // index 8
    virtual void vf24() = 0;  // index 9
    virtual u32* vf30() = 0;  // index 10 -> vtable offset 0x30
};

// Minimal view of a getCfObjectPc result (CfObjectPc): only +0x04 used.
class CHelpBattleObj {
public:
    u8 pad00[0x4];                  // 0x00
    CHelpBattleSub4* field_0x4;     // 0x04
};



} // namespace cf

// Convert a CfObjectMove to its containing battle object (declared in
// CfObjectObj.cpp); C++ linkage mangles to the retail name
// getCfObjectPc__FPQ22cf12CfObjectMove.
cf::CHelpBattleObj* getCfObjectPc(cf::CfObjectMove* objMove);