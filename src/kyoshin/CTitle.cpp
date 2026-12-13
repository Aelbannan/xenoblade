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
// CTitleLogo::bindIntro when the logo becomes active).
#pragma optimize_for_size on // -O4,s forces the retail stmw r30 block frame
// noinline: retail keeps bl from OnFileEvent, so the call must survive;
__declspec(noinline) void CTitleLogo::build(nw4r::lyt::ArcResourceAccessor* arcResAcc) {
    mAccessor = arcResAcc;
    buildLayout(&mLayout, mAccessor, "mf99_title00.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTrans0, mAccessor, "mf99_title00_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimTrans1, mAccessor, "mf99_title00_roop.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimTrans2, mAccessor, "mf99_title00_out.brlan");
    mLayout->UnbindAllAnimation();
}
#pragma optimize_for_size off

// CTitleLogo per-frame update: run the state-machine entry selected by
// field_0x1A, then advance the layout animation.
// extern "C": retail keeps these callsites as unmangled R_PPC_REL24 relocs
// from CTitle::update.
void CTitleLogo::update() {
    if (mLayout == 0 || field_0x18 == 0) {
        return;
    }
    (this->*CTitleLogo::sStateFuncs[field_0x1A])();
    mLayout->Animate(0);
}
void CTitleLogo::draw(nw4r::lyt::DrawInfo* drawInfo) {  // noinline: retail keeps bl from CTitle::draw
    if (mLayout == 0 || field_0x18 == 0) {
        return;
    }
    drawLayout(
        mLayout, drawInfo, 0, 1);
}

// Release the logo layout: delete the +0x08 member, then clear it.
// delete emits the deleting-dtor vcall (flag 1) and MWCC inserts its own
// null-check before it, giving the retail branch-over-branch gate.
void CTitleLogo::release() {
    if (mLayout != NULL) {
        delete mLayout;
        mLayout = NULL;
    }
}

#pragma optimize_for_size on  // -O4,s forces the retail stmw r30 block frame
__declspec(noinline) void CTitleLogo::activate() {  // noinline: retail keeps bl from CTitle_showTitle
    if (field_0x1A == 0) {
        field_0x1A = 1;
        bindIntro();
        field_0x18 = 1;
        field_0x19 = 0;
    }
}
#pragma optimize_for_size off

void CTitleLogo::beginOutro() {
    if (field_0x1A == 2) {
        field_0x1A = 3;
        bindAnim2();
        field_0x19 = 0;
    }
}

// Logo state 1: park the first animation on its final frame (frame count minus
// the per-frame delta), advance the layout, then step into state 2 and mark
// the phase flag so the caller can proceed.
void CTitleLogo::stepState1() {
    if (field_0x1A == 1) {
        mAnimTrans0->SetFrame((float)mAnimTrans0->GetFrameSize() - 1.0f);
        mLayout->Animate(0);
        field_0x1A = 2;
        bindAnim1();
        field_0x19 = 1;
    }
}

void CTitleLogo::nop() {}

// When the +0xC layout is visible, raise the +0x1A state to 2, run the
// +0x6C hook, and set the +0x19 flag.
void CTitleLogo::onAnim0Done() {
    if (advanceAnimTransform(mAnimTrans0, 1.0f)) {
        field_0x1A = 2;
        this->bindAnim1();
        field_0x19 = 1;
    }
}


void CTitleLogo::tickAnim1() { advanceAnimTransform(mAnimTrans1, 1.0f); }

// Logo state step: when animation 2 finishes, reset the state machine,
// rebind the intro animation, and clear/set the phase flags.
void CTitleLogo::onAnim2Done() {
    if (advanceAnimTransform(mAnimTrans2, 1.0f) != 0) {
        field_0x1A = 0;
        this->bindIntro();
        field_0x18 = 0;
        field_0x19 = 1;
    }
}

// Logo intro: bind the logo "in" animation, reset it to frame 0, and advance
// the layout once so it is ready to play.
void CTitleLogo::bindIntro() {
    mLayout->UnbindAnimation(mAnimTrans2);
    mLayout->BindAnimation(mAnimTrans0);
    mLayout->SetAnimationEnable(mAnimTrans0, true);
    mAnimTrans0->SetFrame(0.0f);
    mLayout->Animate(0);
}

// Logo phase 2: unbind the intro animation, bind animation 1, reset it to
// frame 0, and advance the layout (mirrors CTitleLogo::bindIntro with the next slot).
void CTitleLogo::bindAnim1() {
    mLayout->UnbindAnimation(mAnimTrans0);
    mLayout->BindAnimation(mAnimTrans1);
    mLayout->SetAnimationEnable(mAnimTrans1, true);
    mAnimTrans1->SetFrame(0.0f);
    mLayout->Animate(0);
}

// Logo phase 3: same switch pattern, moving from animation 1 to animation 2.
void CTitleLogo::bindAnim2() {
    mLayout->UnbindAnimation(mAnimTrans1);
    mLayout->BindAnimation(mAnimTrans2);
    mLayout->SetAnimationEnable(mAnimTrans2, true);
    mAnimTrans2->SetFrame(0.0f);
    mLayout->Animate(0);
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
__declspec(noinline) void CTitleMenu::build(nw4r::lyt::ArcResourceAccessor* arcResAcc) {
    GXColorS10 colorB;
    GXColorS10 colorA;
    mAccessor = arcResAcc;
    buildLayout(&mLayout, mAccessor, "mf99_title01.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimTrans0, mAccessor, "mf99_title01_anykey_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimTrans1, mAccessor, "mf99_title01_anykey_roop.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimTrans2, mAccessor, "mf99_title01_anykey_on.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimTrans3, mAccessor, "mf99_title01_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimTrans4, mAccessor, "mf99_title01_roop.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimTrans5, mAccessor, "mf99_title01_out.brlan");
    mLayout->UnbindAllAnimation();
    if ((gmPauseFlags & 0x40000000) != 0) {
        // MWCC evaluates args right-to-left: colorA is built first.
        PaneMatSetTevColorsByName(mLayout, "pic_menu01_00",
                      setGXColorS10(&colorB, 0x80, 0x80, 0x80, 0x00),
                      setGXColorS10(&colorA, 0x80, 0x80, 0x80, 0xff));
    }
}
#pragma optimize_for_size off

// CTitleMenu per-frame update: run the state-machine entry selected by
// field_0x26, then advance the layout animation (same gate shape as
// CTitleLogo::update).
void CTitleMenu::update() {
    if (mLayout == 0 || field_0x24 == 0) {
        return;
    }
    (this->*CTitleMenu::sStateFuncs[field_0x26])();
    mLayout->Animate(0);
}

void CTitleMenu::draw(nw4r::lyt::DrawInfo* drawInfo) {  // noinline: retail keeps bl from CTitle::draw
    if (mLayout == 0 || field_0x24 == 0) {
        return;
    }
    drawLayout(
        mLayout, drawInfo, 0, 1);
}


// branch is dead - MWCC CSEs the compare but keeps both branches).
// Retail calls this via bl from the teardown path, so keep it out of line;
// C linkage binds to the retail unmangled name.
void CTitleMenu::release() {
    if (mLayout == NULL) {
        return;
    }
    delete mLayout;
    mLayout = NULL;
}

#pragma optimize_for_size on  // -O4,s forces the retail stmw r30 block frame
__declspec(noinline) void CTitleMenu::activate() {
    if (field_0x26 == 0) {
        field_0x26 = 1;
        bindIntro();
        field_0x24 = 1;
        field_0x25 = 0;
    }
}
#pragma optimize_for_size off

void CTitleMenu::beginOutro() {
    if (field_0x26 == 2) {
        field_0x26 = 3;
        bindAnim2();
        field_0x25 = 0;
    }
}

__declspec(noinline) void CTitleMenu::advanceToState4() {
    if (field_0x26 != 3)
        return;
    field_0x26 = 4;
    bindAnim3();
    field_0x24 = 1;
    field_0x25 = 0;
}

void CTitleMenu::beginFinal() {
    if (field_0x26 == 5) {
        field_0x26 = 6;
        bindOutro();
        field_0x25 = 0;
    }
}

// Build the cursor target position for a menu entry: format the pane name
// into a stack buffer, look up both panes under the layout root, then let
// ScalePaneWorldPos combine their transforms into dest.
// -O4,s forces the retail [stmw]/lmw r28-r31 block frame.
#pragma optimize_for_size on
__declspec(noinline) nw4r::math::VEC3 CTitleMenu::calcCursorPos(u8 val) {
    char buf[0x28];
    sprintf(buf, "nul_menu%02d", val);
    nw4r::lyt::Pane* pPaneA = mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pPaneB = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos;
    ScalePaneWorldPos(&pos, pPaneA, pPaneB, mLayout->GetRootPane());
    return pos;
}
#pragma optimize_for_size off

// Menu state 4: park animation 3 on its final frame (frame count minus the
// per-frame delta), advance the layout, step into state 5, and mark the
// phase flag so the caller can proceed.
void CTitleMenu::stepState4() {
    if (field_0x26 == 4) {
        mAnimTrans3->SetFrame((float)mAnimTrans3->GetFrameSize() - 1.0f);
        mLayout->Animate(0);
        field_0x26 = 5;
        bindAnim4();
        field_0x25 = 1;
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
        this->bindAnim4();
        field_0x25 = 1;
    }
}

void CTitleMenu::tickAnim4() { advanceAnimTransform(mAnimTrans4, 1.0f); }

// Menu state step: when animation 5 finishes, reset the state machine,
// run the menu intro hook, and clear/set the phase flags.
void CTitleMenu::onAnim5Done() {
    if (advanceAnimTransform(mAnimTrans5, 1.0f) != 0) {
        field_0x26 = 0;
        this->bindAnim3();
        field_0x24 = 0;
        field_0x25 = 1;
    }
}

// Menu intro: unbind the last animation, bind animation 0, reset it to
// frame 0, and advance the layout once so it is ready to play.
void CTitleMenu::bindIntro() {
    mLayout->UnbindAnimation(mAnimTrans5);
    mLayout->BindAnimation(mAnimTrans0);
    mLayout->SetAnimationEnable(mAnimTrans0, true);
    mAnimTrans0->SetFrame(0.0f);
    mLayout->Animate(0);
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
void CTitleMenu::bindAnim2() {
    mLayout->UnbindAnimation(mAnimTrans1);
    mLayout->BindAnimation(mAnimTrans2);
    mLayout->SetAnimationEnable(mAnimTrans2, true);
    mAnimTrans2->SetFrame(0.0f);
    mLayout->Animate();
}

// Menu phase 4: unbind animation 2, bind animation 3, enable it, park it on
// its start frame, and advance the layout once.
void CTitleMenu::bindAnim3() {
    mLayout->UnbindAnimation(mAnimTrans2);
    mLayout->BindAnimation(mAnimTrans3);
    mLayout->SetAnimationEnable(mAnimTrans3, true);
    mAnimTrans3->SetFrame(0.0f);
    mLayout->Animate();
}

// Menu phase 5: unbind animation 3, bind animation 4, enable it, park it on
// its start frame, and advance the layout once.
void CTitleMenu::bindAnim4() {
    mLayout->UnbindAnimation(mAnimTrans3);
    mLayout->BindAnimation(mAnimTrans4);
    mLayout->SetAnimationEnable(mAnimTrans4, true);
    mAnimTrans4->SetFrame(0.0f);
    mLayout->Animate(0);
}

// Menu outro: unbind animation 4, bind animation 5, enable it, park it on
// its start frame, and advance the layout once.
void CTitleMenu::bindOutro() {
    mLayout->UnbindAnimation(mAnimTrans4);
    mLayout->BindAnimation(mAnimTrans5);
    mLayout->SetAnimationEnable(mAnimTrans5, true);
    mAnimTrans5->SetFrame(0.0f);
    mLayout->Animate(0);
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
void CTitle::startLoad() {
    mFileHandle = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "menu/jp/Title.arc", this, 0, 0);
    CDeviceFile::setHandleFlag1(mFileHandle);
    if (NandTitleFile(CTitle_fileEventCallback) == 0) {
        field_0x25 = 0;
    }
    field_0x1C = 0;
    sCurrentTitle = this;
}

// Per-frame update: dispatch the title state-machine entry selected by
// field_0x24, then update the three embedded sub-objects.
void CTitle::update() {
    (this->*CTitle::sStateFuncs[field_0x24])();
    mLogo.update();
    mMenu.update();
    mCur.Update();
}

// Draw the three sub-objects (+0x2C, +0x48, +0x70) with the draw info.
#pragma optimize_for_size on  // -O4,s forces the retail stmw r30 block frame
void CTitle::draw(nw4r::lyt::DrawInfo* drawInfo) {
    mLogo.draw(drawInfo);
    mMenu.draw(drawInfo);
    mCur.DrawLayout(drawInfo);
}
#pragma optimize_for_size off

// Teardown: release the async file handle, tear down the logo and menu sub-
// objects, hide the cursor via its +0x0C virtual, release the arc accessor,
// free the scratch mem region, and clear the file-event singleton.
// -O4,s forces the retail stmw r30/r31 block frame.
#pragma optimize_for_size on
void CTitle::teardown() {
    closeFileHandle(&mFileHandle);
    mLogo.release();
    mMenu.release();
    mCur.cleanup();
    releaseArcResourceAccessor(mAccessor);
    mAccessor = 0;
    mMemRegion.deleteRegion();
    sCurrentTitle = 0;
}
#pragma optimize_for_size off

int CTitle::isLoadDone() {
    int r = 0;
    if (field_0x1C != 0 && (s8)field_0x25 != -1) {
        r = 1;
    }
    return r;
}

int CTitle::isAnimDone() {
    int r = 0;
    if (mLogo.field_0x19 != 0 && mMenu.field_0x25 != 0) {
        r = 1;
    }
    return r;
}

void CTitle::showMenu() {
    if (field_0x24 != 0) return;
    field_0x24 = 1;
    mMenu.activate();
}

// State-5 gate: advance +0x24 to 6, then run the +0x2C/+0x48 sub-objects
// and the +0x70 layout with a zero flag.
void CTitle::beginLogoOutro() {
    if (field_0x24 == 5) {
        field_0x24 = 6;
        mLogo.beginOutro();
        mMenu.beginFinal();
        mCur.SetVisible(0);
    }
}

void CTitle::beginMenuOutro() {
    if (field_0x24 != 2) return;
    field_0x24 = 3;
    mMenu.beginOutro();
}

// Selection cursor up: while in the selection phase, step the menu index back
// (wrapping from -1 to 2), reposition the cursor over the new entry, and cue
// the menu SFX.
void CTitle::moveCursorUp() {
    if (field_0x24 == 5) {
        field_0x25 = field_0x25 - 1;
        if (field_0x25 < 0) {
            field_0x25 = 2;
        }
        nw4r::math::VEC3 pos = mMenu.calcCursorPos(field_0x25);
        mCur.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

// Selection cursor down: step the menu index forward (wrapping 3 -> 0),
// reposition the cursor over the new entry, and cue the menu SFX.
void CTitle::moveCursorDown() {
    if (field_0x24 == 5) {
        field_0x25 = field_0x25 + 1;
        if (field_0x25 >= 3) {
            field_0x25 = 0;
        }
        nw4r::math::VEC3 pos = mMenu.calcCursorPos(field_0x25);
        mCur.setRootPaneTranslate(&pos);
        playUISound(1);
    }
}

// Selection confirm (phase 5): dispatch the selection virtual on the +0x20
// controller, cue the confirm/cancel SFX by the current index, and return
// whether the selection index is unset (0).
int CTitle::confirmSelection() {
    if (field_0x24 != 5) {
        return 0;
    }
    field_0x20->vf01(field_0x25);
    int result = 0;
    if (field_0x25 == 1 && (gmPauseFlags & 0x40000000) != 0) {
        result = 1;
    }
    if (result != 0) {
        playUISound(5);
    } else {
        playUISound(4);
    }
    return field_0x25 == 0;
}

// us-802ba270 - init the embedded +0x2C and +0x48 sub-objects.
void CTitle::stepLogoMenu() {
    mLogo.stepState1();
    mMenu.stepState4();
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
        mLogo.activate();
        mMenu.advanceToState4();
    }
}

// Advance to the selection phase: mark phase 5, show the cursor, build the
// cursor target from the current menu entry, and move the cursor to it.
void CTitle::enterSelection() {
    if (mLogo.field_0x19 != 0 && mMenu.field_0x25 != 0) {
        field_0x24 = 5;
        mCur.SetVisible(1);
        nw4r::math::VEC3 pos = mMenu.calcCursorPos(field_0x25);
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
        mLogo.build(mAccessor);
        mMenu.build(mAccessor);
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
