#define IWORK_EVENT_INLINE_DTOR
// Auto-scaffolded catalog TU for kyoshin/CTitle
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/CTitle.hpp"
#include "kyoshin/code_80135FDC.hpp" // buildLayout / bindLayoutAnimTransform layout+anim builders

#include "kyoshin/cf/CfGameManager.hpp" // cf::CfGameManager::getPlayer
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/lib/CLibLayout.hpp"   // CLibLayout::createArcResourceAccessor
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"  // CEventFile::mFileHandle

#include <nw4r/math.h>
#include <stdio.h>
#include "kyoshin/CSysWin.hpp" // ScalePaneWorldPos cursor-position helper
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

// State-dispatch tables (.data, ahead of the vtables as in retail); each
// entry is a 12-byte pointer-to-member record.
void (CTitleLogo::*CTitleLogo::sStateFuncs[4])() = {
    &CTitleLogo::nop,
    &CTitleLogo::onAnim0Done,
    &CTitleLogo::tickAnim1,
    &CTitleLogo::onAnim2Done,
};
void (CTitleMenu::*CTitleMenu::sStateFuncs[7])() = {
    &CTitleMenu::nop,
    &CTitleMenu::onAnim0Done,
    &CTitleMenu::tickAnim1,
    &CTitleMenu::onAnim2Done,
    &CTitleMenu::onAnim3Done,
    &CTitleMenu::tickAnim4,
    &CTitleMenu::onAnim5Done,
};
void (CTitle::*CTitle::sStateFuncs[7])() = {
    &CTitle::nopA,
    &CTitle::setState2IfFlag,
    &CTitle::nopB,
    &CTitle::showTitle,
    &CTitle::enterSelection,
    &CTitle::nopC,
    &CTitle::resetState,
};

// name-guess: the retail .sbss slot holds the live title instance for the
// asynchronous file-event callback; no real name exists in any region's map.
static CTitle* sCurrentTitle;

// TU-local plain functions (defined below in address order) called by the
// state-machine helpers in this file. noinline keeps real bl branches
// (retail calls them, so the call must survive).
void CTitleLogo_bindIntro(CTitleLogo* logo);
extern "C" void CTitleLogo_bindAnim1(CTitleLogo* logo);
// (memberized: CTitleMenu_bindAnim1 -> CTitleMenu::bindAnim1; declaration moved into class CTitleMenu)
void CTitleLogo_bindAnim2(CTitleLogo* logo);
void CTitleMenu_bindIntro(CTitleMenu* menu);
void CTitleMenu_bindAnim4(CTitleMenu* menu);
void CTitleMenu_bindAnim2(CTitleMenu* menu);
void CTitleMenu_bindOutro(CTitleMenu* menu);

// ---------------------------------------------------------------------------
// CTitleLogo: vtable + six zero fields; field_0x19 starts at 1.
// ---------------------------------------------------------------------------
CTitleLogo::CTitleLogo() {
    mAccessor = 0;
    mLayout = 0;
    mAnimTrans0 = 0;
    mAnimTrans1 = 0;
    mAnimTrans2 = 0;
    field_0x18 = 0;
    field_0x19 = 1;
    field_0x1A = 0;
}


// Build the logo layout from the freshly-attached arc: init the layout and
// its three animation transforms, then unbind all (they get rebound by
// CTitleLogo_bindIntro when the logo becomes active).
#pragma optimize_for_size on // -O4,s forces the retail stmw r30 block frame
// noinline: retail keeps bl from OnFileEvent, so the call must survive;
__declspec(noinline) void CTitleLogo_build(CTitleLogo* logo, nw4r::lyt::ArcResourceAccessor* arcResAcc) {
    logo->mAccessor = arcResAcc;
    buildLayout(&logo->mLayout, logo->mAccessor, "mf99_title00.brlyt");
    bindLayoutAnimTransform(logo->mLayout, &logo->mAnimTrans0, logo->mAccessor, "mf99_title00_in.brlan");
    bindLayoutAnimTransform(logo->mLayout, &logo->mAnimTrans1, logo->mAccessor, "mf99_title00_roop.brlan");
    bindLayoutAnimTransform(logo->mLayout, &logo->mAnimTrans2, logo->mAccessor, "mf99_title00_out.brlan");
    logo->mLayout->UnbindAllAnimation();
}
#pragma optimize_for_size off

// CTitleLogo per-frame update: run the state-machine entry selected by
// field_0x1A, then advance the layout animation. The exit-before-body label
// shape reproduces the retail branch-over-branch gate (MWCC_CASES
// sjrbf_PutChunk pattern).
// extern "C": retail keeps these callsites as unmangled R_PPC_REL24 relocs
// from CTitle_update.
void CTitleLogo_update(CTitleLogo* logo) {
    if (logo->mLayout != 0 && logo->field_0x18 != 0) {
        goto body;
    }
    goto exit;
exit:
    return;
body:
    (logo->*CTitleLogo::sStateFuncs[logo->field_0x1A])();
    logo->mLayout->Animate(0);
}
void CTitleLogo_draw(void* pLogo, void* drawInfo) {  // noinline: retail keeps bl from CTitle_draw
    CTitleLogo* logo = (CTitleLogo*)pLogo;
    if (logo->mLayout != 0 && logo->field_0x18 != 0) {
        goto call;
    }
    return;
call:
    drawLayout(
        logo->mLayout, (nw4r::lyt::DrawInfo*)drawInfo, 0, 1);
}

// Release the logo layout: delete the +0x08 member, then clear it.
// delete emits the deleting-dtor vcall (flag 1) and MWCC inserts its own
// null-check before it, giving the retail branch-over-branch gate.
void CTitleLogo_release(CTitleLogo* logo) {
    if (logo->mLayout != NULL) {
        delete logo->mLayout;
        logo->mLayout = NULL;
    }
}

#pragma optimize_for_size on  // -O4,s forces the retail stmw r30 block frame
__declspec(noinline) void CTitleLogo_activate(CTitleLogo* logo) {  // noinline: retail keeps bl from CTitle_showTitle
    if (logo->field_0x1A == 0) {
        logo->field_0x1A = 1;
        CTitleLogo_bindIntro(logo);
        logo->field_0x18 = 1;
        logo->field_0x19 = 0;
    }
}
#pragma optimize_for_size off

void CTitleLogo_beginOutro(CTitleLogo* logo) {
    if (logo->field_0x1A == 2) {
        logo->field_0x1A = 3;
        CTitleLogo_bindAnim2(logo);
        logo->field_0x19 = 0;
    }
}

// Logo state 1: park the first animation on its final frame (frame count minus
// the per-frame delta), advance the layout, then step into state 2 and mark
// the phase flag so the caller can proceed.
void CTitleLogo_stepState1(CTitleLogo* logo) {
    if (logo->field_0x1A == 1) {
        logo->mAnimTrans0->SetFrame((float)logo->mAnimTrans0->GetFrameSize() - 1.0f);
        logo->mLayout->Animate(0);
        logo->field_0x1A = 2;
        CTitleLogo_bindAnim1(logo);
        logo->field_0x19 = 1;
    }
}

void CTitleLogo::nop() {}

// When the +0xC layout is visible, raise the +0x1A state to 2, run the
// +0x6C hook, and set the +0x19 flag.
void CTitleLogo::onAnim0Done() {
    if (advanceAnimTransform(mAnimTrans0, 1.0f)) {
        field_0x1A = 2;
        CTitleLogo_bindAnim1(this);
        field_0x19 = 1;
    }
}


void CTitleLogo::tickAnim1() { advanceAnimTransform(mAnimTrans1, 1.0f); }

// Logo state step: when animation 2 finishes, reset the state machine,
// rebind the intro animation, and clear/set the phase flags.
void CTitleLogo::onAnim2Done() {
    if (advanceAnimTransform(mAnimTrans2, 1.0f) != 0) {
        field_0x1A = 0;
        CTitleLogo_bindIntro(this);
        field_0x18 = 0;
        field_0x19 = 1;
    }
}

// Logo intro: bind the logo "in" animation, reset it to frame 0, and advance
// the layout once so it is ready to play.
void CTitleLogo_bindIntro(CTitleLogo* logo) {
    logo->mLayout->UnbindAnimation(logo->mAnimTrans2);
    logo->mLayout->BindAnimation(logo->mAnimTrans0);
    logo->mLayout->SetAnimationEnable(logo->mAnimTrans0, true);
    logo->mAnimTrans0->SetFrame(0.0f);
    logo->mLayout->Animate(0);
}

// Logo phase 2: unbind the intro animation, bind animation 1, reset it to
// frame 0, and advance the layout (mirrors CTitleLogo_bindIntro with the next slot).
void CTitleLogo_bindAnim1(CTitleLogo* logo) {
    logo->mLayout->UnbindAnimation(logo->mAnimTrans0);
    logo->mLayout->BindAnimation(logo->mAnimTrans1);
    logo->mLayout->SetAnimationEnable(logo->mAnimTrans1, true);
    logo->mAnimTrans1->SetFrame(0.0f);
    logo->mLayout->Animate(0);
}

// Logo phase 3: same switch pattern, moving from animation 1 to animation 2.
void CTitleLogo_bindAnim2(CTitleLogo* logo) {
    logo->mLayout->UnbindAnimation(logo->mAnimTrans1);
    logo->mLayout->BindAnimation(logo->mAnimTrans2);
    logo->mLayout->SetAnimationEnable(logo->mAnimTrans2, true);
    logo->mAnimTrans2->SetFrame(0.0f);
    logo->mLayout->Animate(0);
}

// ---------------------------------------------------------------------------
// CTitleMenu: vtable + nine zero fields; field_0x25 starts at 1.
// ---------------------------------------------------------------------------
CTitleMenu::CTitleMenu() {
    mAccessor = 0;
    mLayout = 0;
    mAnimTrans0 = 0;
    mAnimTrans1 = 0;
    mAnimTrans2 = 0;
    mAnimTrans3 = 0;
    mAnimTrans4 = 0;
    mAnimTrans5 = 0;
    field_0x24 = 0;
    field_0x25 = 1;
    field_0x26 = 0;
}


// Build the title menu layout: attach the accessor, load the layout and all
// six animation transforms, then unbind all (rebound when the menu becomes
// active). On the bit-30 gate, tint the title text via PaneMatSetTevColorsByName with two
// grey colors (opaque + transparent).
// -O4,s forces the retail [stmw]/lmw r29-r31 block frame.
#pragma optimize_for_size on
__declspec(noinline) void CTitleMenu_build(CTitleMenu* menu, nw4r::lyt::ArcResourceAccessor* arcResAcc) {
    GXColorS10 colorB;
    GXColorS10 colorA;
    menu->mAccessor = arcResAcc;
    buildLayout(&menu->mLayout, menu->mAccessor, "mf99_title01.brlyt");
    bindLayoutAnimTransform(menu->mLayout, &menu->mAnimTrans0, menu->mAccessor, "mf99_title01_anykey_in.brlan");
    bindLayoutAnimTransform(menu->mLayout, &menu->mAnimTrans1, menu->mAccessor, "mf99_title01_anykey_roop.brlan");
    bindLayoutAnimTransform(menu->mLayout, &menu->mAnimTrans2, menu->mAccessor, "mf99_title01_anykey_on.brlan");
    bindLayoutAnimTransform(menu->mLayout, &menu->mAnimTrans3, menu->mAccessor, "mf99_title01_in.brlan");
    bindLayoutAnimTransform(menu->mLayout, &menu->mAnimTrans4, menu->mAccessor, "mf99_title01_roop.brlan");
    bindLayoutAnimTransform(menu->mLayout, &menu->mAnimTrans5, menu->mAccessor, "mf99_title01_out.brlan");
    menu->mLayout->UnbindAllAnimation();
    if ((gmPauseFlags & 0x40000000) != 0) {
        // MWCC evaluates args right-to-left: colorA is built first.
        PaneMatSetTevColorsByName(menu->mLayout, "pic_menu01_00",
                      setGXColorS10(&colorB, 0x80, 0x80, 0x80, 0x00),
                      setGXColorS10(&colorA, 0x80, 0x80, 0x80, 0xff));
    }
}
#pragma optimize_for_size off

// CTitleMenu per-frame update: run the state-machine entry selected by
// field_0x26, then advance the layout animation (same gate shape as
// CTitleLogo_update).
void CTitleMenu_update(CTitleMenu* menu) {
    if (menu->mLayout != 0 && menu->field_0x24 != 0) {
        goto body;
    }
    goto exit;
exit:
    return;
body:
    (menu->*CTitleMenu::sStateFuncs[menu->field_0x26])();
    menu->mLayout->Animate(0);
}

void CTitleMenu_draw(void* pMenu, void* drawInfo) {  // noinline: retail keeps bl from CTitle_draw
    CTitleMenu* menu = (CTitleMenu*)pMenu;
    if (menu->mLayout != 0 && menu->field_0x24 != 0) {
        goto call;
    }
    return;
call:
    drawLayout(
        menu->mLayout, (nw4r::lyt::DrawInfo*)drawInfo, 0, 1);
}


// branch is dead - MWCC CSEs the compare but keeps both branches).
// Retail calls this via bl from the teardown path, so keep it out of line;
// C linkage binds to the retail unmangled name.
void CTitleMenu_release(CTitleMenu* menu) {
    if (menu->mLayout == NULL) {
        return;
    }
    delete menu->mLayout;
    menu->mLayout = NULL;
}

#pragma optimize_for_size on  // -O4,s forces the retail stmw r30 block frame
__declspec(noinline) void CTitleMenu_activate(CTitleMenu* menu) {
    if (menu->field_0x26 == 0) {
        menu->field_0x26 = 1;
        CTitleMenu_bindIntro(menu);
        menu->field_0x24 = 1;
        menu->field_0x25 = 0;
    }
}
#pragma optimize_for_size off

void CTitleMenu_beginOutro(CTitleMenu* menu) {
    if (menu->field_0x26 == 2) {
        menu->field_0x26 = 3;
        CTitleMenu_bindAnim2(menu);
        menu->field_0x25 = 0;
    }
}

void CTitleMenu_bindAnim3(CTitleMenu*);
__declspec(noinline) void CTitleMenu_advanceToState4(CTitleMenu* menu) {
    if (menu->field_0x26 != 3)
        return;
    menu->field_0x26 = 4;
    CTitleMenu_bindAnim3(menu);
    menu->field_0x24 = 1;
    menu->field_0x25 = 0;
}

void CTitleMenu_beginFinal(CTitleMenu* menu) {
    if (menu->field_0x26 == 5) {
        menu->field_0x26 = 6;
        CTitleMenu_bindOutro(menu);
        menu->field_0x25 = 0;
    }
}

// Build the cursor target position for a menu entry: format the pane name
// into a stack buffer, look up both panes under the layout root, then let
// ScalePaneWorldPos combine their transforms into dest.
// -O4,s forces the retail [stmw]/lmw r28-r31 block frame.
#pragma optimize_for_size on
__declspec(noinline) void CTitleMenu_calcCursorPos(nw4r::math::VEC3* dest,
                                                    CTitleMenu* menu, u8 val) {
    char buf[0x28];
    sprintf(buf, "nul_menu%02d");
    nw4r::lyt::Pane* pPaneA = menu->mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pPaneB =
        menu->mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    ScalePaneWorldPos(dest, pPaneA, pPaneB, menu->mLayout->GetRootPane());
}
#pragma optimize_for_size off

// Menu state 4: park animation 3 on its final frame (frame count minus the
// per-frame delta), advance the layout, step into state 5, and mark the
// phase flag so the caller can proceed.
void CTitleMenu_stepState4(CTitleMenu* menu) {
    if (menu->field_0x26 == 4) {
        menu->mAnimTrans3->SetFrame((float)menu->mAnimTrans3->GetFrameSize() - 1.0f);
        menu->mLayout->Animate(0);
        menu->field_0x26 = 5;
        CTitleMenu_bindAnim4(menu);
        menu->field_0x25 = 1;
    }
}

void CTitleMenu::nop() {}

// Visibility-gated state set (+0x26 = 2, hook, +0x25 = 1) for the logo's
// second phase.
void CTitleMenu::onAnim0Done() {
    if (advanceAnimTransform(mAnimTrans0, 1.0f)) {
        field_0x26 = 2;
        bindAnim1();
        field_0x25 = 1;
    }
}

void CTitleMenu::tickAnim1() { advanceAnimTransform(mAnimTrans1, 1.0f); }

// When the +0x14 anim transform has finished, set +0x24 = 0 and +0x25 = 1.
void CTitleMenu::onAnim2Done() {
    if (advanceAnimTransform(mAnimTrans2, 1.0f) != 0) {
        field_0x24 = 0;
        field_0x25 = 1;
    }
}

// Visibility-gated state set (+0x26 = 5, hook, +0x25 = 1) via the +0x18
// layout and the shared anim-visibility test.
void CTitleMenu::onAnim3Done() {
    if (advanceAnimTransform(mAnimTrans3, 1.0f)) {
        field_0x26 = 5;
        CTitleMenu_bindAnim4(this);
        field_0x25 = 1;
    }
}

void CTitleMenu::tickAnim4() { advanceAnimTransform(mAnimTrans4, 1.0f); }

// Menu state step: when animation 5 finishes, reset the state machine,
// run the menu intro hook, and clear/set the phase flags.
void CTitleMenu::onAnim5Done() {
    if (advanceAnimTransform(mAnimTrans5, 1.0f) != 0) {
        field_0x26 = 0;
        CTitleMenu_bindAnim3(this);
        field_0x24 = 0;
        field_0x25 = 1;
    }
}

// Menu intro: unbind the last animation, bind animation 0, reset it to
// frame 0, and advance the layout once so it is ready to play.
void CTitleMenu_bindIntro(CTitleMenu* menu) {
    menu->mLayout->UnbindAnimation(menu->mAnimTrans5);
    menu->mLayout->BindAnimation(menu->mAnimTrans0);
    menu->mLayout->SetAnimationEnable(menu->mAnimTrans0, true);
    menu->mAnimTrans0->SetFrame(0.0f);
    menu->mLayout->Animate(0);
}

// Menu phase 2: unbind the intro animation, bind animation 1, reset it to
// frame 0, and advance the layout.
void CTitleMenu::bindAnim1() {
    this->mLayout->UnbindAnimation(this->mAnimTrans0);
    this->mLayout->BindAnimation(this->mAnimTrans1);
    this->mLayout->SetAnimationEnable(this->mAnimTrans1, true);
    this->mAnimTrans1->SetFrame(0.0f);
    this->mLayout->Animate(0);
}

// Menu phase 3: unbind the intro animation, bind animation 2, reset it to
// frame 0, and advance the layout.
void CTitleMenu_bindAnim2(CTitleMenu* menu) {
    menu->mLayout->UnbindAnimation(menu->mAnimTrans1);
    menu->mLayout->BindAnimation(menu->mAnimTrans2);
    menu->mLayout->SetAnimationEnable(menu->mAnimTrans2, true);
    menu->mAnimTrans2->SetFrame(0.0f);
    menu->mLayout->Animate();
}

// Menu phase 4: unbind animation 2, bind animation 3, enable it, park it on
// its start frame, and advance the layout once.
void CTitleMenu_bindAnim3(CTitleMenu* menu) {
    menu->mLayout->UnbindAnimation(menu->mAnimTrans2);
    menu->mLayout->BindAnimation(menu->mAnimTrans3);
    menu->mLayout->SetAnimationEnable(menu->mAnimTrans3, true);
    menu->mAnimTrans3->SetFrame(0.0f);
    menu->mLayout->Animate();
}

// Menu phase 5: unbind animation 3, bind animation 4, enable it, park it on
// its start frame, and advance the layout once.
void CTitleMenu_bindAnim4(CTitleMenu* menu) {
    menu->mLayout->UnbindAnimation(menu->mAnimTrans3);
    menu->mLayout->BindAnimation(menu->mAnimTrans4);
    menu->mLayout->SetAnimationEnable(menu->mAnimTrans4, true);
    menu->mAnimTrans4->SetFrame(0.0f);
    menu->mLayout->Animate(0);
}

// Menu outro: unbind animation 4, bind animation 5, enable it, park it on
// its start frame, and advance the layout once.
void CTitleMenu_bindOutro(CTitleMenu* menu) {
    menu->mLayout->UnbindAnimation(menu->mAnimTrans4);
    menu->mLayout->BindAnimation(menu->mAnimTrans5);
    menu->mLayout->SetAnimationEnable(menu->mAnimTrans5, true);
    menu->mAnimTrans5->SetFrame(0.0f);
    menu->mLayout->Animate(0);
}

// ---------------------------------------------------------------------------
// CTitle: IWorkEvent vtable, mem region, flag fields, then the embedded
// logo/menu/cursor sub-objects (retail order).
// ---------------------------------------------------------------------------
CTitle::CTitle()
    : mFileHandle(0), mAccessor(0), field_0x1C(1), field_0x20(0), field_0x24(0),
      field_0x25(-1), mCur(0) {}

// Member dtors and operator delete (retail names).
// UnkClass_8045F564::~UnkClass_8045F564() is declared in
// monolib/lib/UnkClass_8045F564.hpp; the real member call below keeps the
// retail bl/reloc without a premangled C-linkage import.

// Retail dtor is a plain free function: destroys the +0x70 CCur18 member and
// the +0x04 UnkClass_8045F564 member, then frees the object when the delete
// flag is positive.
#pragma optimize_for_size on
CTitle::~CTitle() {}
#pragma optimize_for_size off

// Kick off the async load of the title layout arc, register the file-event
// callback, and expose this instance to the callback via the sbss singleton.
void CTitle_startLoad(CTitle* title) {
    title->mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "menu/jp/Title.arc", title, 0, 0);
    CDeviceFile::setHandleFlag1(title->mFileHandle);
    if (NandTitleFile(CTitle_fileEventCallback) == 0) {
        title->field_0x25 = 0;
    }
    title->field_0x1C = 0;
    sCurrentTitle = title;
}

// Per-frame update: dispatch the title state-machine entry selected by
// field_0x24, then update the three embedded sub-objects.
void CTitle_update(CTitle* title) {
    (title->*CTitle::sStateFuncs[title->field_0x24])();
    CTitleLogo_update(&title->mLogo);
    CTitleMenu_update(&title->mMenu);
    title->mCur.Update();
}

// Draw the three sub-objects (+0x2C, +0x48, +0x70) with the draw info.
#pragma optimize_for_size on  // -O4,s forces the retail stmw r30 block frame
void CTitle_draw(CTitle* title, void* drawInfo) {
    CTitleLogo_draw(&title->mLogo, drawInfo);
    CTitleMenu_draw(&title->mMenu, drawInfo);
    title->mCur.DrawLayout((nw4r::lyt::DrawInfo*)drawInfo);
}
#pragma optimize_for_size off

// Teardown: release the async file handle, tear down the logo and menu sub-
// objects, hide the cursor via its +0x0C virtual, release the arc accessor,
// free the scratch mem region, and clear the file-event singleton.
// -O4,s forces the retail stmw r30/r31 block frame.
#pragma optimize_for_size on
void CTitle_teardown(CTitle* title) {
    closeFileHandle(&title->mFileHandle);
    CTitleLogo_release(&title->mLogo);
    CTitleMenu_release(&title->mMenu);
    title->mCur.cleanup();
    releaseArcResourceAccessor(title->mAccessor);
    title->mAccessor = 0;
    title->mMemRegion.deleteRegion();
    sCurrentTitle = 0;
}
#pragma optimize_for_size off

int CTitle_isLoadDone(CTitle* title) {
    int r = 0;
    if (title->field_0x1C != 0 && (s8)title->field_0x25 != -1) {
        r = 1;
    }
    return r;
}

int CTitle_isAnimDone(CTitle* title) {
    int r = 0;
    if (title->mLogo.field_0x19 != 0 && title->mMenu.field_0x25 != 0) {
        r = 1;
    }
    return r;
}

void CTitle_showMenu(CTitle* title) {
    if (title->field_0x24 != 0) return;
    title->field_0x24 = 1;
    CTitleMenu_activate(&title->mMenu);
}

// State-5 gate: advance +0x24 to 6, then run the +0x2C/+0x48 sub-objects
// and the +0x70 layout with a zero flag.
void CTitleLogo_beginOutro(CTitleLogo*);
void CTitleMenu_beginFinal(CTitleMenu*);
void CTitle_beginLogoOutro(CTitle* title) {
    if (title->field_0x24 == 5) {
        title->field_0x24 = 6;
        CTitleLogo_beginOutro(&title->mLogo);
        CTitleMenu_beginFinal(&title->mMenu);
        title->mCur.SetVisible(0);
    }
}

void CTitle_beginMenuOutro(CTitle* title) {
    if (title->field_0x24 != 2) return;
    title->field_0x24 = 3;
    CTitleMenu_beginOutro(&title->mMenu);
}

// Selection cursor up: while in the selection phase, step the menu index back
// (wrapping from -1 to 2), reposition the cursor over the new entry, and cue
// the menu SFX.
void CTitle_moveCursorUp(CTitle* title) {
    if (title->field_0x24 == 5) {
        title->field_0x25 = title->field_0x25 - 1;
        if (title->field_0x25 < 0) {
            title->field_0x25 = 2;
        }
        nw4r::math::VEC3 pos;
        CTitleMenu_calcCursorPos(&pos, &title->mMenu, title->field_0x25);
        title->mCur.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

// Selection cursor down: step the menu index forward (wrapping 3 -> 0),
// reposition the cursor over the new entry, and cue the menu SFX.
void CTitle_moveCursorDown(CTitle* title) {
    if (title->field_0x24 == 5) {
        title->field_0x25 = title->field_0x25 + 1;
        if (title->field_0x25 >= 3) {
            title->field_0x25 = 0;
        }
        nw4r::math::VEC3 pos;
        CTitleMenu_calcCursorPos(&pos, &title->mMenu, title->field_0x25);
        title->mCur.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

// Selection confirm (phase 5): dispatch the selection virtual on the +0x20
// controller, cue the confirm/cancel SFX by the current index, and return
// whether the selection index is unset (0).
int CTitle_confirmSelection(CTitle* title) {
    if (title->field_0x24 != 5) {
        return 0;
    }
    title->field_0x20->vf01(title->field_0x25);
    int result = 0;
    if (title->field_0x25 == 1 && (gmPauseFlags & 0x40000000) != 0) {
        result = 1;
    }
    if (result != 0) {
        playUISound(5);
    } else {
        playUISound(4);
    }
    return title->field_0x25 == 0;
}

// us-802ba270 - init the embedded +0x2C and +0x48 sub-objects.
void CTitle_stepLogoMenu(CTitle* title) {
    CTitleLogo_stepState1(&title->mLogo);
    CTitleMenu_stepState4(&title->mMenu);
}

void CTitle::nopA() {}

void CTitle::setState2IfFlag() {
    if (mMenu.field_0x25 == 0) {
        return;
    }
    field_0x24 = 2;
}

void CTitle::nopB() {}

// When the +0x6D flag is clear, set +0x24 = 4 and run the two state steps.
void CTitle::showTitle() {
    if (mMenu.field_0x25 != 0) {
        field_0x24 = 4;
        CTitleLogo_activate(&mLogo);
        CTitleMenu_advanceToState4(&mMenu);
    }
}

// Advance to the selection phase: mark phase 5, show the cursor, build the
// cursor target from the current menu entry, and move the cursor to it.
void CTitle::enterSelection() {
    if (mLogo.field_0x19 != 0 && mMenu.field_0x25 != 0) {
        field_0x24 = 5;
        mCur.SetVisible(1);
        nw4r::math::VEC3 pos;
        CTitleMenu_calcCursorPos(&pos, &mMenu, field_0x25);
        mCur.setRootPaneTranslate(&pos);
    }
}

void CTitle::nopC() {}

void CTitle::resetState() {
    if (mLogo.field_0x19 == 0) return;
    if (mMenu.field_0x25 == 0) return;
    field_0x24 = 0;
}

void CTitle_fileEventCallback(void* a, unsigned int b, unsigned char v) {
    CTitle* p = sCurrentTitle;
    if (p) p->field_0x25 = v;
}

// File-event callback: the title layout arc finished loading. Open a scratch
// region (RAII Class_8045F858 guard), detach the file buffer, attach it to a
// fresh ArcResourceAccessor, and build the logo + menu layouts plus the
// embedded CCur18 cursor (construct on stack, copy the body, destroy).
// -O4,s forces the retail [stmw]/lmw r28-r31 block frame.
#pragma optimize_for_size on
bool CTitle::OnFileEvent(CEventFile* pEventFile) {
    if (mFileHandle == pEventFile->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x10000,
                                "CTitle", 1);
        Class_8045F858 regionGuard(&mMemRegion);
        void* fileData = mFileHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mAccessor = CLibLayout::createArcResourceAccessor();
        mAccessor->Attach(fileData, "arc");
        CTitleLogo_build(&mLogo, mAccessor);
        CTitleMenu_build(&mMenu, mAccessor);
        mCur = CCur18(mAccessor);
        mCur.initLayout();
        field_0x1C = 1;
        mFileHandle = 0;
        mMemRegion.validateHeap();
        return true;
    }
    return false;
}
#pragma optimize_for_size off
