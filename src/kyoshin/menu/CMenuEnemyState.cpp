#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/menu/CMenuEnemyState.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // CfObjectModel::mModel
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>
#include <nw4r/ut/ut_PackedFont.h>

int sprintf(char*, const char*, ...);

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"

#include "monolib/scn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include "decomp.h"
#include <nw4r/math.h>
#include <revolution/GX.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

CMenuEnemyState* CMenuEnemyState::sInstance;

// TEV colour pairs (black, white) of the target marker: the layout's own, then
// enemy, event and NPC. The alphas are copied from the layout's pair in Init.
CColorS10 sEnemyColorQuad0(0, 0, 0, 0);
CColorS10 sEnemyColorQuad1(0, 0, 0, 0);
CColorS10 sEnemyColorQuad2(120, 0, 0, 0);
CColorS10 sEnemyColorQuad3(255, 90, 50, 0);
CColorS10 sEnemyColorQuad4(84, 67, 0, 0);
CColorS10 sEnemyColorQuad5(255, 255, 0, 0);
CColorS10 sEnemyColorQuad6(0, 35, 110, 0);
CColorS10 sEnemyColorQuad7(70, 180, 255, 0);

#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/CBattleManager.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/CUICfManager.hpp"

extern cf::CfObjectPc* getCfObjectPc(cf::CfObjectMove* objMove);
// Last-selected actor id source (was declared in kyoshin/CTaskGame.hpp, which
// is not includable here due to an include-closure conflict).

// Menu sound effect for the enemy-menu.
extern void playUISound(u32);

// The steps of update(); each finishes its animation and moves to the next state.
void CPcSelectCursor::stepShow() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = PC_CURSOR_OPEN;
    }
}
void CPcSelectCursor::stepHide() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = PC_CURSOR_CLOSED;
    }
}
void CPcSelectCursor::stepDecide() {
    if (advanceAnimTransform(mAnimOn, 1.0f) != 0) {
        mAnimOn->SetFrame(0.0f);
        mpLayout->Animate(0);
        mpLayout->SetAnimationEnable(mAnimOn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mState = PC_CURSOR_CLOSING;
    }
}

// Step the show/hide animation, then follow the target while shown.
void CPcSelectCursor::update() {
    switch (mState) {
    case PC_CURSOR_OPENING:
        stepShow();
        break;
    case PC_CURSOR_CLOSING:
        stepHide();
        break;
    case PC_CURSOR_DECIDED:
        stepDecide();
        break;
    }
    if (mState != PC_CURSOR_CLOSED) {
        updatePosition();
    }

    mpLayout->Animate(0);
}

// ---------------------------------------------------------------------------
// CPcSelectCursor ctor (us-8010f540): retail stores the vtable address at
// +0x00 (a plain u32 field in this deliberately non-polymorphic model),
// zeroes mScene, constructs the embedded CLayoutRegion region, zeroes
// the rest, sets mIdle and returns this. The vptr store uses the real
// CPcSelectCursor vtable (__vt__15CPcSelectCursor), emitted by this TU with
// the out-of-line virtual destructor.
// ---------------------------------------------------------------------------
CPcSelectCursor::CPcSelectCursor()
    : mScene(0), mMemRegion() {
    mArcResAcc = 0;
    mpLayout = NULL;
    mAnimIn = NULL;
    mAnimOn = NULL;
    mCursorPane = 0;
    mCursorPic02 = 0;
    mCursorPic03 = 0;
    mCursorFPane = 0;
    mCursorFPic02 = 0;
    mCursorFPic03 = 0;
    mIdle = 1;
    mState = PC_CURSOR_CLOSED;
}

// ---------------------------------------------------------------------------
// CPcSelectCursor dtor (us-8010f5c4): the embedded CLayoutRegion member
// at +0x8 is destroyed (MWCC passes -1), then the object is deleted when the
// incoming delete flag is > 0. Non-polymorphic: no vtable store in retail.
// ---------------------------------------------------------------------------
CPcSelectCursor::~CPcSelectCursor() {
    // member mMemRegion destruction + delete-on-flag are generated by MWCC
}

// build (us-8010f620): CPcSelectCursor layout/anim init. Creates a
// 0x2000 scratch region, builds the layout + two anims from the shared arc
// accessor (mArcResAcc), grabs six named panes off the root pane, then enables
// mAnimIn. Called after the ctor from the owning menu's file-event path.
void CPcSelectCursor::build() {
    this->mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x2000,
                             "CPcSelectCursor", 0);
    CLayoutRegionScope regionGuard(&this->mMemRegion);
    mtl::MemManager::setMemInitFlag(false);

    // Retail reloads mArcResAcc (the arc accessor) and mpLayout per call instead
    // of caching them in locals, so each is re-loaded from the object.
    buildLayout(&this->mpLayout,
                  this->mArcResAcc,
                  "mf80_info00_target_pc.brlyt");
    bindLayoutAnimTransform(this->mpLayout, &this->mAnimIn,
                  this->mArcResAcc,
                  "mf80_info00_target_pc_in.brlan");
    bindLayoutAnimTransform(this->mpLayout, &this->mAnimOn,
                  this->mArcResAcc,
                  "mf80_info00_target_pc_on.brlan");

    this->mCursorPane = this->mpLayout->GetRootPane()->FindPaneByName(
        "nul_crs", true);
    this->mCursorFPane = this->mpLayout->GetRootPane()->FindPaneByName(
        "nul_crs_f", true);
    this->mCursorPic02 = this->mpLayout->GetRootPane()->FindPaneByName(
        "pic_crs02", true);
    this->mCursorPic03 = this->mpLayout->GetRootPane()->FindPaneByName(
        "pic_crs03", true);
    this->mCursorFPic02 = this->mpLayout->GetRootPane()->FindPaneByName(
        "pic_crs_f02", true);
    this->mCursorFPic03 = this->mpLayout->GetRootPane()->FindPaneByName(
        "pic_crs_f03", true);

    this->mpLayout->SetAnimationEnable(this->mAnimOn, false);
    this->mpLayout->SetAnimationEnable(this->mAnimIn, true);
    this->mpLayout->Animate(0);
}

// Cursor first-activation (retail bare EneSt_CursorActivate): when the state word
// is clear, set it and clear the flag byte.
void CPcSelectCursor::activate() {
    CPcSelectCursor* cursor = this;
    if (cursor->mState == PC_CURSOR_CLOSED) {
        cursor->mState = PC_CURSOR_OPENING;
        cursor->mIdle = 0;
    }
}

// Cursor state 2 -> 3 (retail bare EneSt_CursorToState3).
void CPcSelectCursor::close() {
    CPcSelectCursor* cursor = this;
    if (cursor->mState == PC_CURSOR_OPEN) {
        cursor->mState = PC_CURSOR_CLOSING;
        cursor->mIdle = 0;
    }
}

// EneSt_CursorToState4 (us-8010f834): cursor state 2 -> 4; swaps the active anim.
void CPcSelectCursor::decide() {
    CPcSelectCursor* cursor = this;
    if (cursor->mState == PC_CURSOR_OPEN) {
        cursor->mState = PC_CURSOR_DECIDED;
        cursor->mIdle = 0;
        cursor->mpLayout->SetAnimationEnable(cursor->mAnimIn, false);
        cursor->mpLayout->SetAnimationEnable(cursor->mAnimOn, true);
    }
}

// Cursor flag-byte getter (retail bare EneSt_CursorGetFlag).
int CPcSelectCursor::isIdle() {
    CPcSelectCursor* cursor = this;
    return cursor->mIdle;
}

// Cursor select setter + per-frame update tail call (retail bare
// EneSt_CursorSet41: stb + b updatePosition).
void CPcSelectCursor::setTarget(u8 value) {
    CPcSelectCursor* cursor = this;
    cursor->mTarget = value;
    return cursor->updatePosition();
}

// EneSt_CursorReset (us-8010f8c0): reset the cursor (state 0, marker frame,
// anim advance) and mark it ready.
void CPcSelectCursor::reset() {
    CPcSelectCursor* cursor = this;
    cursor->mState = PC_CURSOR_CLOSED;
    cursor->mAnimIn->SetFrame(0.0f);
    cursor->mpLayout->Animate(0);
    cursor->mIdle = 1;
}

// updatePosition (us-8010f91c): CPcSelectCursor per-frame update. Clears the
// highlight bit on all six indicator panes, re-lights the four "target" panes
// when the battle actor list is non-empty, then positions the arrow pane
// (mCursorPane, or mCursorFPane when the battle target matches) over the current enemy
// (findPcByDataId table entry by mTarget, subobject at +0x3E9C): the cursor is
// projected with the scene pose and its Y only moves downward toward the
// enemy's live position.
void CPcSelectCursor::updatePosition() {
    // Retail reloads every pane field from the object (no pane locals).
    this->mCursorPane->SetVisible(false);
    this->mCursorFPane->SetVisible(false);
    this->mCursorPic02->SetVisible(false);
    this->mCursorPic03->SetVisible(false);
    this->mCursorFPic02->SetVisible(false);
    this->mCursorFPic03->SetVisible(false);

    // Battle actor list non-empty -> light the four "target" panes.
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    _reslist_node<cf::CfObjectActor*>* node;
    u32 count;
    _reslist_node<cf::CfObjectActor*>* end = bm->mActorList1.mStartNodePtr;
    node = end->mNext;
    count = 0;
    while (node != end) {
        node = node->mNext;
        count++;
    }
    if (count != 0) {
        this->mCursorPic02->SetVisible(true);
        this->mCursorPic03->SetVisible(true);
        this->mCursorFPic02->SetVisible(true);
        this->mCursorFPic03->SetVisible(true);
    }

    // Arrow pane; enemy subobject via the mTarget party id.
    nw4r::lyt::Pane* arrow = this->mCursorPane;
    // The upcast to the CfObjectMove base is the null-checked +0x3E9C
    // adjustment (mr/beq/addi shape).
    cf::CfObjectMove* target =
        findPcByDataId(cf::CtrlObjectParamWork::getSlots()->ids.arr1[this->mTarget]);
    if (target != NULL) {
        // Retail re-calls getInstance here (second reloc) instead of reusing bm.
        cf::CVisionSub* bt = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (bt != NULL && bt->mTargetId != 0 &&
            target->mObjectId == bt->mTargetId) {
            arrow = this->mCursorFPane;
        }
        arrow->SetVisible(true);

        ml::CMat34* sample = target->getEffectPointMatrix(100);
        ml::CVec3 pos = sample != nullptr ? sample->getTranslation() : *target->getPosVector();

        CScnItemCamera* camera = mScene->findCamera(-1);
        ml::CVec3 screen;
        CamMan_ProjectToScreen(&screen, camera, pos);

        arrow->SetVisible(true);
        if (screen.x <= 0.0f) {
            arrow->SetVisible(false);
        }
        // Keep the arrow on screen, but not above the target's own position.
        screen.x -= 320.0f;
        screen.y -= 224.0f;
        screen.y *= -1.0f;
        screen.z = 0.0f;
        pos = screen;
        if (screen.y > 160.0f) {
            screen.y = 160.0f;
            ml::CVec3 base;
            CamMan_ProjectToScreen(&base, camera, *target->getPosVector());
            base.y -= 224.0f;
            base.y *= -1.0f;
            base.y -= 16.0f;
            if (screen.y < (base.y < screen.y ? screen.y : base.y)) {
                screen.y = base.y < screen.y ? screen.y : base.y;
            }
        }
        arrow->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    }
}

CMenuEnemyState::CMenuEnemyState(CScn* scn)
    : mScene(scn), mInfoLayout(NULL), mInfoAnimLoop(NULL), mNpcPane(0), mEnemyPane(0), mEnemySPane(0),
      mEnemyGPane(0), mGaugePic0(0), mGaugePic1(0), mDebuffPic(0), mBuffPic(0), mSensesPic(0),
      mMarksPane(0), mReady(0), mPcBarWidth(0.0f), mEnemyBarWidth(0.0f),
      mTargetBarWidth(0.0f), mLastTargetId(0), mStatusTimer(0.0f), mDebuffIndex(0),
      mBuffIndex(0), mTargetId(0), mPulseId(0), mPulseFalling(0), mPulseValue(0.5f) {
    mSelectCursor = CPcSelectCursor();
}

// ---------------------------------------------------------------------------
// CMenuEnemyState dtor (us-8010fe9c): retail D0/D1/D2-merged dtor. The
// embedded CLayoutRegion regions (+0x7EC = mSelectCursor.mMemRegion, +0x64) and
// the CProcess base are destroyed explicitly because this TU models them as a
// flat overlay; MWCC inlines the tiny ~CPcSelectCursor (its own null-guard
// becomes the addic./beq on &mSelectCursor) and emits the delete-on-flag for
// the virtual dtor automatically.
// ---------------------------------------------------------------------------
CMenuEnemyState::~CMenuEnemyState() {
}

// ---------------------------------------------------------------------------
// CMenuEnemyState::Init (us-8010ff24): create the 24-panel enemy-indicator
// array (zeroed template copied into each entry), build the per-panel
// gaugeLayout/targetLayout arcs + panes, snapshot the shared colour quads from pane
// 0x147 on the first pass, then set up the main menu layout, the font, the
// ten pane handles and the select-cursor subobject, register the render CB
// and release the scratch region.
// ---------------------------------------------------------------------------
void CMenuEnemyState::Init() {
    // Scratch region for all menu layouts (freed by the RAII guard). Retail
    // re-derives this+0x64 at every use - no cached region pointer.
    mMemRegion.createRegion(
        mtl::MemManager::getHandleMEM2(), 0x3EC00, "CMenuEnemyState", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    nw4r::lyt::Layout** pLayout2;
    u8 i;
    for (i = 0; i < 24; i++) {
        MenuEnemyPanel* panel = &mPanels[i];
        nw4r::lyt::Layout** pLayout1 = &panel->gaugeLayout;
        *panel = MenuEnemyPanel();

        // ---- gaugeLayout arc + panes ----
        buildLayout(pLayout1,
                      CUICfManager::getArcResourceAccessor(),
                      "mf71_battle10_hpgage.brlyt");
        PaneSetVtxColorByName(*pLayout1, "pic_pcbar", 0x0CD8FDFF);
        PaneSetVtxColorByName(*pLayout1, "pic_enbar", 0xFAF01EFF);

        {
            nw4r::lyt::Pane* p = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_tgbar_f", true);
            p->SetVisible(false);
        }
        {
            nw4r::lyt::Pane* p = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_pic_death", true);
            p->SetVisible(false);
        }
        {
            nw4r::lyt::Pane* p = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_panic", true);
            p->SetVisible(false);
        }

        // Re-seat the nul_pc and nul_enemmy panes vertically (x/z kept).
        {
            nw4r::math::VEC3 tmp = (*pLayout1)->GetRootPane()
                ->FindPaneByName("nul_pc", true)->GetTranslate();
            tmp.y = 0.0f;
            (*pLayout1)->GetRootPane()->FindPaneByName("nul_pc", true)->SetTranslate(tmp);
            tmp = (*pLayout1)->GetRootPane()
                ->FindPaneByName("nul_enemmy", true)->GetTranslate();
            tmp.y = 45.0f;
            (*pLayout1)->GetRootPane()->FindPaneByName("nul_enemmy", true)->SetTranslate(tmp);
        }

        // First pass: snapshot the indicator-pane widths for the scale math.
        if (i == 0) {
            mPcBarWidth = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_pcbar", true)->GetSize().width;
            mEnemyBarWidth = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_enbar", true)->GetSize().width;
            mTargetBarWidth = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_tgbar", true)->GetSize().width;
        }

        panel->targetPane = (*pLayout1)->GetRootPane()
            ->FindPaneByName("nul_tg", true);
        panel->panicPic = (*pLayout1)->GetRootPane()
            ->FindPaneByName("pic_panic", true);

        // ---- targetLayout arc + panes ----
        pLayout2 = &panel->targetLayout;
        buildLayout(pLayout2,
                      CUICfManager::getArcResourceAccessor(),
                      "mf80_info00_target.brlyt");

        // First pass: pull the four shared colour quads off pane 0x147 and
        // propagate the last channel into the three alternate quads.
        if (i == 0) {
            nw4r::lyt::Pane* pane = (*pLayout2)->GetRootPane()
                ->FindPaneByName("pic_crs00", true);
            sEnemyColorQuad0 = PaneMatGetS16Quad(pane, 0);
            sEnemyColorQuad1 = PaneMatGetS16Quad(pane, 1);
            sEnemyColorQuad2.a = sEnemyColorQuad0.a;
            sEnemyColorQuad3.a = sEnemyColorQuad1.a;
            sEnemyColorQuad4.a = sEnemyColorQuad0.a;
            sEnemyColorQuad5.a = sEnemyColorQuad1.a;
            sEnemyColorQuad6.a = sEnemyColorQuad0.a;
            sEnemyColorQuad7.a = sEnemyColorQuad1.a;
        }

        panel->bsPic = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_bs", true);
        panel->sensesPic = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_sns", true);
        panel->marksPane = (*pLayout2)->GetRootPane()
            ->FindPaneByName("nul_mkgr", true);
        panel->cursorPic = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_crs00", true);
        panel->cursorPane = (*pLayout2)->GetRootPane()
            ->FindPaneByName("nul_crs", true);
        panel->cursorSmallPic = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_crs_s", true);
    }

    // ---- main menu layout ----
    buildLayout(&mInfoLayout,
                  CUICfManager::getArcResourceAccessor(),
                  "mf80_info00_targetinfo.brlyt");
    bindLayoutAnimTransform(mInfoLayout, &mInfoAnimLoop,
                  CUICfManager::getArcResourceAccessor(),
                  "mf80_info00_targetinfo_roop.brlan");

    // Bind the font: root pane + font object slot 0x24, push back onto root.
    nw4r::lyt::Pane* rootPane = mInfoLayout->GetRootPane();
    ApplyFontToTxtPanes(rootPane, CDeviceFont::getFontInfo(1)->getFont());

    setLayoutTextBoxFont(mInfoLayout, "txt_lv00", CUICfManager::getBattleFont03());
    setLayoutTextBoxFont(mInfoLayout, "txt_lv01", CUICfManager::getBattleFont03());

    mInfoLayout->SetAnimationEnable(mInfoAnimLoop, true);
    mInfoAnimLoop->SetFrame(0.0f);
    mInfoLayout->Animate(0);

    mNpcPane = mInfoLayout->GetRootPane()->FindPaneByName("nul_npc", true);
    mEnemyPane = mInfoLayout->GetRootPane()->FindPaneByName("nul_enemmy", true);
    mEnemySPane = mInfoLayout->GetRootPane()->FindPaneByName("nul_en_s", true);
    mEnemyGPane = mInfoLayout->GetRootPane()->FindPaneByName("nul_en_g", true);
    mGaugePic0 = mInfoLayout->GetRootPane()->FindPaneByName("pic_gr_e00", true);
    mGaugePic1 = mInfoLayout->GetRootPane()->FindPaneByName("pic_gr_e01", true);
    mDebuffPic = mInfoLayout->GetRootPane()->FindPaneByName("pic_status_b", true);
    mBuffPic = mInfoLayout->GetRootPane()->FindPaneByName("pic_status_g", true);
    mSensesPic = mInfoLayout->GetRootPane()->FindPaneByName("pic_sns", true);
    mMarksPane = mInfoLayout->GetRootPane()->FindPaneByName("nul_mkgr", true);

    // Cursor: stash the shared arc accessor + scene, then build the layouts.
    CScn* scn = mScene;
    mSelectCursor.mArcResAcc = CUICfManager::getArcResourceAccessor();
    mSelectCursor.mScene = scn;
    mSelectCursor.build();

    mReady = 1;

    mScene->addRenderCB(this, 8, 0);

    mMemRegion.validateHeap();
}

// ---------------------------------------------------------------------------
// CMenuEnemyState::Term (us-8011074c): wait for VI draw completion, detach the
// IScnRender callback at +0x5C, delete all panel/layout objects (double
// null-guard is the retail MWCC idiom for delete-then-null), release the two
// scratch regions and clear the singleton.
// ---------------------------------------------------------------------------
void CMenuEnemyState::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    for (u8 i = 0; i < 24; i++) {
        MenuEnemyPanel& p = mPanels[i];
        // `delete` emits its own null-check, so the single outer if gives the
        // retail two `beq`s (skip-all + skip-delete) around the vtable dtor.
        if (p.gaugeLayout != 0) {
            delete p.gaugeLayout;
            p.gaugeLayout = 0;
        }
        if (p.targetLayout != 0) {
            delete p.targetLayout;
            p.targetLayout = 0;
        }
    }

    if (mInfoLayout != 0) {
        delete mInfoLayout;
        mInfoLayout = 0;
    }
    if (mSelectCursor.mpLayout != 0) {
        delete mSelectCursor.mpLayout;
        mSelectCursor.mpLayout = 0;
    }

    mSelectCursor.mMemRegion.deleteRegion();
    mMemRegion.deleteRegion();
    CMenuEnemyState::sInstance = 0;
}

// Fade the selected target's model in and out.
inline void CMenuEnemyState::pulseTarget(cf::CfObject* obj, u32 targetId) {
    cf::CfObjectModel* model = static_cast<cf::CfObjectModel*>(obj);
    if (model == NULL) {
        return;
    }
    if (mPulseFalling != 0) {
        mPulseValue -= 0.05f;
        if (mPulseValue <= 0.5f) {
            mPulseValue = 0.5f;
        }
    } else {
        mPulseValue += 0.05f;
        if (mPulseValue >= 1.0f) {
            mPulseValue = 1.0f;
            mPulseFalling = 1;
        }
    }

    if (targetId != mPulseId) {
        mPulseFalling = 0;
        mPulseValue = 0.5f;
        cf::CfObject* previous = findObjectById(static_cast<int>(mPulseId));
        if (previous != NULL) {
            if (previous != NULL) {
                static_cast<cf::CfObjectModel*>(previous)->resetAmbientColor();
            }
        }
        mPulseId = targetId;
    }

    static ml::CVec3 pulse;
    float size = nw4r::math::SinFIdx(40.743664f * (ml::pi * mPulseValue));
    pulse.x = size;
    pulse.y = size;
    pulse.z = 1.0f;
    model->setAmbientColor(&pulse.x);
}

void CMenuEnemyState::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & 0xAFA40000u) {
        return;
    }
    if (cf::CfGameManager::isSceneActive()) {
        return;
    }

    {
    // Pulse / target-highlight setup. Every failure path falls through to the
    // noTarget consume point, so obj's live range ends where noTarget = 0 is
    // written and MWCC coalesces them into one register.
    {
        cf::CfObjectMove* leader = cf::CfGameManager::getPlayer(0);
        bool noTarget = true;
        if (leader != NULL) {
            u32 targetId = cf::CfObjectSelectorData::getInstance()->getTargetId();
            if (targetId != 0) {
                cf::CfObject* obj = findObjectById(static_cast<int>(targetId));
                if (obj != NULL && obj->isKind(cf::CfObject::KIND_ENE)) {
                    pulseTarget(obj, targetId);
                    noTarget = false;
                }
            }
        }
        if (noTarget) {
            if (mPulseId != 0) {
                cf::CfObject* h = findObjectById(static_cast<int>(mPulseId));
                if (h != NULL) {
                    if (h != NULL) {
                        static_cast<cf::CfObjectModel*>(h)->resetAmbientColor();
                    }
                }
                mPulseId = 0;
            }
        }
    }

    this->refreshMenu();

    // Retail pre-loop materialization (80110A88..AA4): pc call, then
    // f30/r30/f31/r29/f28/r28/r27/r31 - declare in that dependence order.
    cf::CfObjectPc* pc =
        getCfObjectPc(cf::CfGameManager::getPlayer(0));
    for (u8 i = 0; i < 24; i++) {
        MenuEnemyPanel& panel = mPanels[i];

        if (panel.visible == 0) {
            continue;
        }

        if (panel.isSelected == 0) {
            if (isEnemyIconShown()) {
                panel.bsPic->SetVisible(true);
                panel.sensesPic->SetVisible(true);
                panel.marksPane->SetVisible(true);
            }
        }

        u32 actorId = panel.actorId;
        cf::CfObject* handle = findObjectById(static_cast<int>(actorId));
        if (handle == NULL) {
            panel.visible = 0;
            continue;
        }

        // r24 in retail's loop = result of getObjectActor (not the early target).
        cf::CfObjectActor* actor2 = getObjectActor(handle);
        int skipDist = 0;
        bool hasModel = actor2 != NULL && actor2->getSubModel() != NULL;
        if (hasModel && actor2->getSubModel()->mFlags.bit(26)) {
            skipDist = 1;
        }

        if ((actor2 != NULL && 0.0f == actor2->getHp() && panel.isPc == 0) || skipDist) {
            panel.visible = 0;
            continue;
        }

        // Distance cull + frustum test only when isSelected==0 and pc!=NULL.
        // Retail skips both when either gate fails (falls through to flag work).
        if (panel.isSelected == 0 && pc != NULL) {
            if ((*pc->getPosVector() - *handle->getPosVector()).lenSq() > 10000.0f) {
                panel.visible = 0;
                continue;
            }

            CScnItemCamera* camera = mScene->findCamera(-1);
            ml::CVec3 eye = camera->mTransform.mPrevPos;
            ml::CVec3 target = camera->mTarget;
            ml::CVec3 pos = *handle->getPosVector();
            if (!CheckViewAngle60(eye, target, pos)) {
                panel.visible = 0;
                continue;
            }
        }

        if (panel.isSelected == 0) {
            if (panel.isEnemy != 0) {
                if (actor2 != NULL) {

                    panel.bsPic->SetVisible(true);
                    panel.sensesPic->SetVisible(false);

                    switch (*actor2->getDetects()) {
                    case 1:
                    case 2:
                    case 3:
                    case 4:
                        panel.sensesPic->SetVisible(true);
                        break;
                    }

                    panel.marksPane->SetVisible(actor2->isAssist());
                }
            } else {
                panel.bsPic->SetVisible(false);
                panel.sensesPic->SetVisible(false);
                panel.marksPane->SetVisible(false);
            }
        }

        this->updatePanelHighlight(&panel);

        {
            ml::CMat34* sample = handle->getEffectPointMatrix(100);
            ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *handle->getPosVector();
            ml::CVec3 posB = *handle->getPosVector();

            if (handle->isKind(cf::CfObject::KIND_POINT) || handle->isKind(cf::CfObject::KIND_ATTR)) {
                // Map icons sit one unit higher.
                if (handle != NULL
                    && static_cast<cf::CfObjectPoint*>(handle)->getKind() == cf::CfObjectPoint::CF_OBJECT_POINT_KIND_MAP_ICON) {
                    posA.y += 1.0f;
                }
            }

            this->positionPanel(&panel, posA, posB);
        }

        if (panel.isPoint == 0 && actor2 != NULL) {
            this->refreshNameColor(&panel);

            if (panel.isPc != 0) {
                panel.hideGauge = cf::CBattleManager::getInstance()->mActorList1.size() == 0;
            } else {
                u32 localVal = *actor2->mObjectState->getStateData();
                panel.hideGauge = !testActorStatus(actor2, &localVal, 0x803);
            }

            if (!panel.hideGauge) {
                this->scalePaneWidths(&panel, actor2->getHp(), actor2->getMaxHp());
                this->updateIndicator(&panel, actor2->getHp(), actor2->getMaxHp());

                this->searchHighlightTexture(&panel, actor2);
            }
        }

        if (panel.isSelected == 0) {
            if (!isEnemyIconShown()) {
                panel.bsPic->SetVisible(false);
                panel.sensesPic->SetVisible(false);
                panel.marksPane->SetVisible(false);
            }
        } else {
            panel.bsPic->SetVisible(false);
            panel.sensesPic->SetVisible(false);
            panel.marksPane->SetVisible(false);
        }
    }

    if (mPanels[23].visible != 0) {
        // The selected target has its own panel; drop its ordinary one.
        for (u8 i = 0; i < 23; i++) {
            MenuEnemyPanel& panel = mPanels[i];
            if (panel.visible != 0 && panel.actorId == mPanels[23].actorId) {
                panel.visible = 0;
                break;
            }
        }
    }

    advanceAnimTransform(mInfoAnimLoop, 1.0f);
    mInfoLayout->Animate(0);

    mSelectCursor.update();
    }
}

void CMenuEnemyState::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & 0xAFA40000u) {
        return;
    }

    {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);

        u32 indices[0x18];
        u8 fill;
        for (fill = 0; fill < 0x18; fill++) {
            indices[fill] = fill;
        }

        // Bubble-sort the panel indices by depth; stop early when a
        // pass makes no swap.
        {
            u8 pass = 0;
            u32 left;
            for (left = 0x17; left != 0; left--) {
                u8 swapped = 0;
                u8 j;
                for (j = 0; (s32)j < 0x17 - (s32)pass; j++) {
                    u32 idxA = indices[j];
                    u32 idxB = indices[j + 1];
                    if (mPanels[idxA].depth > mPanels[idxB].depth) {
                        indices[j] ^= indices[j + 1];
                        swapped = 1;
                        indices[j + 1] ^= indices[j];
                        indices[j] ^= indices[j + 1];
                    }
                }
                if (swapped == 0) {
                    break;
                }
                pass++;
            }
        }

        // NV decl order entry, order, i -> r30/r29/r28 (MWCC_CASES 8c6).
        // u32 counter; cast to u8 only when indexing. Compare stays cmpli (no
        // terminal clrlwi) so .text is retail 0x274.
        // Declare order before i so saved-reg claim gives order=r29, i=r28
        // (docs/register_mapping.md Rule A / mwcc-wii-1.1 claim descending).
        {
            u32* order;
            u32 i;
            order = indices;
            i = 0;
            do {
                MenuEnemyPanel& p = mPanels[order[static_cast<u8>(i)]];
                if (p.visible != 0 && p.inView != 0) {
                    if (p.isSelected != 0) {
                        drawLayout(mInfoLayout, &drawInfo, 0, 1);
                    }
                    {
                        int drawFlag = (p.isSelected == 0) ? 0 : 1;
                        drawFlag = (drawFlag == 0) ? 1 : 0;
                        drawLayout(p.targetLayout, &drawInfo, drawFlag, 1);
                    }
                    if (!p.hideGauge) {
                        drawLayout(p.gaugeLayout, &drawInfo, 0, 1);
                    }
                }
                i++;
            } while (i < 0x18);
        }

        if (mSelectCursor.mState != PC_CURSOR_CLOSED) {
            drawLayout(mSelectCursor.mpLayout, &drawInfo, 0, 1);
        }
    }
}

// Create-or-reuse the singleton. When it does not exist yet and the shared arc
// accessor is available, allocate it from the work heap, construct it with the
// scene and register it under the parent process. If it already exists,
// forward (existing, objectId) to EneSt_RegisterPanel. Returns the singleton (or 0
// when the accessor was missing).
CMenuEnemyState* CMenuEnemyState::create(CProcess* parent, CScn* scene, u32 objectId) {
    if (sInstance == NULL) {
        if (CUICfManager::getArcResourceAccessor() == 0) {
            return NULL;
        }
        CMenuEnemyState* menu = new (CWorkThreadSystem::getWorkMem()) CMenuEnemyState(scene);
        sInstance = menu;
        menu->Regist(parent, false);
    } else {
        sInstance->registerPanel(objectId);
    }
    return sInstance;
}

// retail: lwz r3, CMenuEnemyState::sInstance; blr
CMenuEnemyState* CMenuEnemyState::getInstance() { return CMenuEnemyState::sInstance; }

// EneSt_RegisterPanel (us-80111554): register a new enemy indicator panel. Scans
// the first 16 mPanels for an existing entry with the same actor id (returns
// if found), finds the first invisible panel, then fills it from the actor
// object's flag bits, positions it via positionPanel, picks the colour/scale
// quad from the sdata globals (or the isEnemy/isNpc/isPoint-selected s16 pairs)
// and applies the actor2 slot/type textures.
void CMenuEnemyState::registerPanel(u32 actorId) {
    CMenuEnemyState* state = this;
    if (state->mReady == 0) return;

    // Already registered -> nothing to do. Direct indexing (no address
    // local): retail strength-keeps the mulli-by-stride per scan slot.
    u8 idx;
    for (idx = 0; idx < 24; idx++) {
        const MenuEnemyPanel& panel = state->mPanels[idx];
        if (panel.visible != 0 && panel.actorId == actorId) {
            return;
        }
    }

    // First free slot (only 23 are scanned in retail).
    s32 freeIdx = -1;
    for (idx = 0; idx < 23; idx++) {
        if (state->mPanels[idx].visible == 0) {
            freeIdx = idx;
            break;
        }
    }
    if (freeIdx == -1) return;

    cf::CfObject* obj = findObjectById(static_cast<int>(actorId));
    if (obj == NULL) return;

    // Retail keeps one base (r30) for the panel entry.
    MenuEnemyPanel* panel = &state->mPanels[freeIdx];
    // Mirror the actor's flag word bits onto the panel state bytes.
    panel->isPc = static_cast<u8>((obj->mKindFlags >> 1) & 1);
    panel->isEnemy = static_cast<u8>((obj->mKindFlags >> 2) & 1);
    panel->isNpc = static_cast<u8>((obj->mKindFlags >> 3) & 1);
    panel->isPoint = static_cast<u8>((obj->mKindFlags >> 14) & 1);
    panel->isTbox = 0;
    if (panel->isPoint == 0) {
        panel->isPoint = static_cast<u8>((obj->mKindFlags >> 15) & 1);
    }

    panel->actorId = actorId;
    panel->visible = 1;
    panel->depth = 0.0f;
    panel->hideGauge = true;
    panel->level = 0;
    panel->isSelected = 0;

    ml::CMat34* sample = obj->getEffectPointMatrix(100);
    ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *obj->getPosVector();
    ml::CVec3 posB = *obj->getPosVector();
    positionPanel(panel, posA, posB);

    // The marker is tinted by what the target is.
    CColorS10 black = sEnemyColorQuad0;
    CColorS10 white = sEnemyColorQuad1;
    if (panel->isEnemy != 0) {
        black = sEnemyColorQuad2;
        white = sEnemyColorQuad3;
    } else if (panel->isNpc != 0) {
        black = sEnemyColorQuad4;
        white = sEnemyColorQuad5;
    } else if (panel->isPoint != 0) {
        black = sEnemyColorQuad6;
        white = sEnemyColorQuad7;
    }
    PaneMatSetTevColors(panel->cursorPic, &black, &white);

    panel->sensesPic->SetVisible(false);
    panel->marksPane->SetVisible(false);
    panel->cursorPane->SetVisible(false);
    panel->cursorSmallPic->SetVisible(false);
    panel->bsPic->SetVisible(false);

    if (panel->isPoint != 0) return;

    cf::CfObjectActor* actor2 = (getObjectActor(obj));
    if (actor2 == NULL) return;

    panel->hideGauge = actor2->hasActorStatus(0x802);

    panel->level = actor2->getLevel();

    highlightPane(panel, panel->isPc ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

    // Slot-type texture by the vt[0x258] value (1/2/3 select a name offset).
    TPLPalette* tex = NULL;
    switch (*actor2->getDetects()) {
    case 1:
        tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(0x74696D67, "mf80_tginf00_enmk00.tpl", 0));
        break;
    case 2:
        tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(0x74696D67, "mf80_tginf00_enmk01.tpl", 0));
        break;
    case 3:
        tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                  ->GetResource(0x74696D67, "mf80_tginf00_enmk02.tpl", 0));
        break;
    default:
        break;
    }
    if (tex != NULL) {
        PaneSetTexPalette(panel->sensesPic, tex);
        panel->sensesPic->SetVisible(true);
    }

    bool byteVal = actor2->isAssist();
    nw4r::lyt::Pane* f34 = panel->marksPane;
    f34->SetVisible(byteVal);
}

// CMenuEnemyState +0x54 marker (retail bare EneSt_MarkUnk54).
void CMenuEnemyState::requestRemove() {
    CMenuEnemyState* state = this;
    state->mRemoveRequest = 1;
}

// positionPanel (us-80111b5c): position one enemy indicator panel. Projects
// posA with the scene pose into v, lights the two indicator panes, then for
// isSelected==0 builds the marker scale from the (1,1,0) normal transform and
// the posA/t offsets and writes posA + the scaled pose vector into the
// targetLayout root pane; otherwise zeroes the vector fields. Then the position
// marker v is clamped (y only moves downward) and written into the gaugeLayout
// root pane (and targetLayout/mInfoLayout panes when isSelected != 0).
void CMenuEnemyState::positionPanel(MenuEnemyPanel* panel, ml::CVec3& pos, ml::CVec3& basePos) {
    CScnItemCamera* camera = mScene->findCamera(-1);
    ml::CVec3 screen;
    CamMan_ProjectToScreen(&screen, camera, pos);
    panel->depth = screen.z;

    panel->gaugeLayout->GetRootPane()->SetVisible(true);
    panel->targetLayout->GetRootPane()->SetVisible(true);
    if (screen.x <= 0.0f) {
        panel->gaugeLayout->GetRootPane()->SetVisible(false);
        panel->targetLayout->GetRootPane()->SetVisible(false);
    }

    if (panel->isSelected == 0) {
        // One unit right and up of the target on screen gives the pixel size there.
        ml::CVec3 unit(1.0f, 1.0f, 0.0f);
        nw4r::math::VEC3TransformNormal(unit, camera->mTransform.mLocalMat, unit);
        camera->projectToScreen(unit, pos + unit);
        float scaleX = 1.0f / ml::math::abs(screen.x - unit.x);
        float scaleY = 1.0f / ml::math::abs(screen.y - unit.y);
        if (!CDeviceVI::isWideAspectRatio()) {
            scaleX *= 1.3333334f;
        }
        panel->targetLayout->GetRootPane()->SetTranslate(*static_cast<const nw4r::math::VEC3*>(pos));
        float toDegrees = 180.0f / ml::pi;
        panel->targetLayout->GetRootPane()->SetRotate(
            *static_cast<const nw4r::math::VEC3*>(camera->mTransform.mPrevRot * toDegrees));
        panel->targetLayout->GetRootPane()->SetScale(nw4r::math::VEC2(scaleX, scaleY));
    } else {
        panel->targetLayout->GetRootPane()->SetRotate(*static_cast<const nw4r::math::VEC3*>(ml::CVec3::zero));
        panel->targetLayout->GetRootPane()->SetScale(nw4r::math::VEC2(1.0f, 1.0f));
    }

    panel->inView = 1;
    ml::CVec3 eye = camera->mTransform.mPrevPos;
    ml::CVec3 target = camera->mTarget;
    ml::CVec3 viewPos = pos;
    if (!CheckViewAngle60(eye, target, viewPos)) {
        panel->inView = 0;
    }

    // Keep the marker on screen, but not above the target's own position.
    screen.x -= 320.0f;
    screen.y -= 224.0f;
    screen.y *= -1.0f;
    screen.z = 0.0f;
    ml::CVec3 markPos = screen;
    if (panel->isSelected != 0) {
        if (screen.y > 118.0f) {
            screen.y = 118.0f;
            ml::CVec3 base;
            CamMan_ProjectToScreen(&base, camera, basePos);
            base.y -= 224.0f;
            base.y *= -1.0f;
            base.y -= 48.0f;
            if (screen.y < (base.y < screen.y ? screen.y : base.y)) {
                screen.y = base.y < screen.y ? screen.y : base.y;
                panel->cursorPane->SetVisible(false);
            }
        }
    } else if (panel->isPc != 0) {
        if (screen.y > 160.0f) {
            screen.y = 160.0f;
            ml::CVec3 base;
            CamMan_ProjectToScreen(&base, camera, basePos);
            base.y -= 224.0f;
            base.y *= -1.0f;
            base.y -= 16.0f;
            if (screen.y < (base.y < screen.y ? screen.y : base.y)) {
                screen.y = base.y < screen.y ? screen.y : base.y;
                panel->cursorPane->SetVisible(false);
            }
        }
    } else {
        if (screen.y > 118.0f) {
            screen.y = 118.0f;
            ml::CVec3 base;
            CamMan_ProjectToScreen(&base, camera, basePos);
            base.y -= 224.0f;
            base.y *= -1.0f;
            base.y -= 48.0f;
            if (screen.y < (base.y < screen.y ? screen.y : base.y)) {
                screen.y = base.y < screen.y ? screen.y : base.y;
                panel->cursorPane->SetVisible(false);
            }
        }
    }

    panel->gaugeLayout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    if (panel->isSelected != 0) {
        panel->targetLayout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    }
    if (panel->isSelected != 0) {
        mInfoLayout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    }
}

// updatePanelHighlight (us-801120c4): per-panel highlight update. Selects the
// highlight style by isNpc/isPoint/isTbox/isEnemy, loads the matching name text
// (or formats the actor2 sub-id with sprintf), refreshes the highlight-slot
// textures (scanStatusIcons) and closes with the targetPane scale reset.
void CMenuEnemyState::updatePanelHighlight(MenuEnemyPanel* panel) {
    panel->isSelected = 0;
    cf::CfObject* obj =
        findObjectById(static_cast<int>(panel->actorId));
    if (obj == NULL) return;

    // Only the last-selected enemy gets the full highlight path. (Retail
    // reloads the panel/this pane fields at every site - no cached locals.)
    panel->cursorPane->SetVisible(false);
    if (panel->isEnemy != 0) {
        panel->bsPic->SetVisible(true);
    }
    highlightPane(panel, panel->isPc ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

    u32 targetId = cf::CfObjectSelectorData::getInstance()->mPrimary.mResult;
    if (targetId != panel->actorId) {
        return;
    }
    cf::CfObject* lastObj = findObjectById(
        static_cast<int>(cf::CfObjectSelectorData::getInstance()->mPrimary.mResult));
    if (lastObj == NULL) return;

    u32 sub74 = lastObj->getObjectId();
    panel->cursorPane->SetVisible(true);
    panel->bsPic->SetVisible(false);
    this->highlightPane(panel, HIGHLIGHT_TARGET);
    panel->isSelected = 1;
    if (this->mLastTargetId != sub74) {
        this->mLastTargetId = sub74;
    }

    this->mNpcPane->SetVisible(false);
    this->mEnemyPane->SetVisible(false);
    this->mEnemySPane->SetVisible(false);
    this->mEnemyGPane->SetVisible(false);

    if (panel->isNpc != 0 || panel->isPoint != 0) {
        this->mNpcPane->SetVisible(true);
        if (panel->isTbox != 0) {
            char* npcName = BdatTouchStringCell("MNU_battle", "name", 8);
            LayoutSetTextBoxFmtValue(this->mInfoLayout, "txt_name_npc", npcName, 0);
        } else if (panel->isPoint != 0) {
            LayoutSetTextBoxFmtValue(this->mInfoLayout, "txt_name_npc",
                          obj->CObjectParam_getObjectName(),
                          0);
        } else {
            LayoutSetTextBoxFmtValue(this->mInfoLayout, "txt_name_npc",
                          GetBdatNameByNumId(obj->CObjectParam_getObjectName()),
                          0);
        }
    } else if (panel->isEnemy != 0) {
        this->mEnemyPane->SetVisible(true);
        cf::CfObjectActor* actor2 = (getObjectActor(obj));
        u32 special = 0;
        if ((obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
            // int local so the 0x96b/0x9c9 compares emit signed cmpwi.
            int id = obj->mDataIndex;
            if ((u32)(id - 0x967) <= 1 || id == 0x96b || id == 0x9c9) {
                special = 1;
            }
        }
        // Retail compares the pane id with signed cmpw.
        // Real virtual calls - retail dispatches through r12.
        s32 a2id = static_cast<s32>(static_cast<u32>(
            actor2->getLevel()));
        if (special != 0) {
            LayoutSetTextBoxFmtValue(this->mInfoLayout, "txt_lv00",
                          BdatTouchStringCell("MNU_battle",
                                        "name", 7),
                          0);
        } else {
            char buf[4];
            sprintf(buf, "%03d", a2id);
            LayoutSetTextBoxText(this->mInfoLayout, "txt_lv00", buf, 0);
        }
        a2id = static_cast<s32>(static_cast<u32>(
            actor2->getLevel()));
        if (static_cast<s32>(panel->level) != a2id) {
            panel->level = static_cast<u32>(
                actor2->getLevel());
            this->refreshNameColor(panel);
        }
        LayoutSetTextBoxFmtValue(this->mInfoLayout, "txt_name_enemmy",
                      actor2->CObjectParam_getObjectName(),
                      0);
        PaneSetVtxColorByName(this->mInfoLayout, "txt_name_enemmy", 0xEDE7DAFF);
        this->scanStatusIcons(actor2);

        cf::CfObjectEne* sub = getObjectEne(obj);
        if (sub != NULL) {
            u8 v = BdatGetU8Direct(::cf::CfBdat::spCurBtlEneListFileData, "frame",
                                 sub->mDataIndex);
            // Retail clrlwi's the result - keep the u8 narrowing.
            switch (v) {
            case 1:
                this->mEnemySPane->SetVisible(true);
                break;
            case 2:
                this->mEnemyGPane->SetVisible(true);
                break;
            }
        }

        if (actor2->hasActorStatus(0xa) != 0 ||
            actor2->hasActorStatus(9) != 0) {
            // Slot 164: MWCC prepends 2 dtor entries to the view vtable
            // (dispatch offset = n*4 + 8), so 0x298 == m164.
            cf::CActorMove* v298 = actor2->getMove();
            if (v298->mArts != NULL) {
                cf::CAttackParam* o50 = v298->mArts;
                if ((o50->mFlags & (1 << 30)) != 0) {
                    float rest = o50->mCastLeft;
                    if (0.0f == rest) {
                        LayoutSetTextBoxFmtValue(this->mInfoLayout, "txt_name_enemmy",
                                      o50->mName.mString, 0);
                        PaneSetVtxColorByName(this->mInfoLayout, "txt_name_enemmy", 0xF52819FF);
                    }
                }
            }
        }
    }
    nw4r::lyt::Pane* v = panel->targetPane;
    nw4r::math::VEC3 tmp = v->GetTranslate();
    tmp.y = 36.0f;
    v->SetTranslate(tmp);
}

// EneSt_ScalePaneWidths (us-801125e4): scale the widths of the three enemy-indicator
// panes by a clamped v128/v12c ratio, then animate the panel layout. t starts
// at the anim marker and is only replaced when both input floats exceed it.
void CMenuEnemyState::scalePaneWidths(MenuEnemyPanel* panel, f32 v128, f32 v12c) {
    CMenuEnemyState* state = this;
    f32 t = 0.0f;
    if (v12c > 0.0f && v128 > 0.0f) {
        t = v128 / v12c;
        if (t > 1.0f) {
            t = 1.0f;
        }
    }


    // One named Size temp (copy-inited from the first pane's size - no
    // zero-init stores) shared by all three sites; retail keeps a single
    // 0x8/0xc spill pair.
    nw4r::lyt::Pane* p;
    p = panel->gaugeLayout->GetRootPane()->FindPaneByName(
        "pic_pcbar", true);
    nw4r::lyt::Size sz = p->GetSize();
    sz.width = state->mPcBarWidth * t;
    p->SetSize(sz);

    p = panel->gaugeLayout->GetRootPane()->FindPaneByName(
        "pic_enbar", true);
    sz.height = p->GetSize().height;
    sz.width = state->mEnemyBarWidth * t;
    p->SetSize(sz);

    p = panel->gaugeLayout->GetRootPane()->FindPaneByName(
        "pic_tgbar", true);
    sz.height = p->GetSize().height;
    sz.width = state->mTargetBarWidth * t;
    p->SetSize(sz);

    panel->gaugeLayout->Animate(0);
}

// highlightPane (us-8011272c): highlight one of the three enemy-indicator
// panes - two found by name off panel->gaugeLayout's root pane, the third is
// panel->targetPane. `which` 0-3 selects which pane gets its +0xBB bit-0 set
// (the others are cleared); case 3 additionally plays a layout sound and
// nudges a scale vec3 on targetPane. Called from EneSt_UpdateIndicator with which=3.
// (arg1 is not referenced by retail.)
void CMenuEnemyState::highlightPane(MenuEnemyPanel* panel, int which) {

    nw4r::lyt::Pane* f1 = panel->gaugeLayout->GetRootPane()->FindPaneByName("nul_pc", true);
    nw4r::lyt::Pane* f2 = panel->gaugeLayout->GetRootPane()->FindPaneByName("nul_enemmy", true);
    nw4r::lyt::Pane* f3 = panel->targetPane;

    switch (which) {
    case HIGHLIGHT_NONE:
        f1->SetVisible(false);
        f2->SetVisible(false);
        f3->SetVisible(false);
        break;
    case HIGHLIGHT_PC:
        f1->SetVisible(true);
        f2->SetVisible(false);
        f3->SetVisible(false);
        break;
    case HIGHLIGHT_ENEMY:
        f1->SetVisible(false);
        f2->SetVisible(true);
        f3->SetVisible(false);
        break;
    case HIGHLIGHT_TARGET:
        f1->SetVisible(false);
        f2->SetVisible(false);
        f3->SetVisible(true);
        PaneSetVtxColorByName(panel->gaugeLayout, "pic_tgbar",
                      (panel->isPc != 0) ? 0x0CD8FDFF : 0xFAF01EFF);
        if (panel->isPc != 0) {
            nw4r::lyt::Pane* v = panel->targetPane;
            nw4r::math::VEC3 tmp = v->GetTranslate();
            tmp.y = 0.0f;
            v->SetTranslate(tmp);
        } else if (panel->isEnemy != 0 && panel->isSelected == 0) {
            nw4r::lyt::Pane* v = panel->targetPane;
            nw4r::math::VEC3 tmp = v->GetTranslate();
            tmp.y = 45.0f;
            v->SetTranslate(tmp);
        }
        break;
    }
}

// EneSt_UpdateIndicator (us-8011294c): per-frame enemy-indicator update. Clears the
// three pane highlights, decides whether this enemy is the current target
// (either via the battle manager's status bits or by comparing the panel's
// actor against the battle target), and on a hit re-highlights pane e7 with
// an hp-ratio scaled width plus a colour-coded sound, optionally resets pane
// f3's y, and rescales pane 11d.
void CMenuEnemyState::updateIndicator(MenuEnemyPanel* panel, f32 v128, f32 v12c) {
    CMenuEnemyState* state = this;

    // Clear bit0 on all three indicator panes (two by name off gaugeLayout's
    // root pane, the third is the stored panicPic handle). paneE7 stays live:
    // it is re-highlighted below on the target path.
    nw4r::lyt::Pane* paneE7 =
        panel->gaugeLayout->GetRootPane()->FindPaneByName("pic_tgbar_f", true);
    paneE7->SetVisible(false);
    {
        nw4r::lyt::Pane* p = panel->gaugeLayout->GetRootPane()->FindPaneByName("pic_pic_death", true);
        p->SetVisible(false);
    }
    panel->panicPic->SetVisible(false);

    cf::CVisionSub* bmRes = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (bmRes == NULL) {
        return;
    }

    // Target decision: status bit17 requires the persistent-flag panel,
    // otherwise the panel actor must be the battle manager's current target.
    // Written bit-clear-first so MWCC lays the compare path as fallthrough
    // and branches forward over it to the isPc check (retail layout).
    if ((bmRes->mFlags & 0x20000) == 0) {
        cf::CfObject* cur =
            findObjectById(static_cast<int>(panel->actorId));
        if (cur == NULL) {
            return;
        }
        u32 targetId = bmRes->mTargetId;
        if (targetId == 0) {
            return;
        }
        cf::CfObject* tgt =
            findObjectById(static_cast<int>(targetId));
        if (tgt == NULL || cur != tgt) {
            return;
        }
    } else if (panel->isPc == 0) {
        return;
    }

    state->highlightPane(panel, HIGHLIGHT_TARGET);
    paneE7->SetVisible(true);

    // Pane e7: width scaled by the hp-adjusted ratio, colour-picked sound.
    // The double damage adjustment is formed before the divisor test so the
    // fsubs pair sits between the compare and the branch (retail schedule).
    // hp-adjusted ratio: the double difference is formed before the tests.
    f32 hpDiff = v128 - static_cast<f32>(bmRes->getVisionDamage());
    f32 ratio = 0.0f;
    if (v12c > 0.0f && hpDiff > 0.0f) {
        ratio = hpDiff / v12c;
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }
    }
    nw4r::lyt::Size size = paneE7->GetSize();
    size.width = state->mTargetBarWidth * ratio;
    paneE7->SetSize(size);
    PaneSetVtxColorByName(panel->gaugeLayout, "pic_tgbar_f",
                  (panel->isPc != 0) ? 0x0CD8FDFF : 0xFAF01EFF);

    // Pane f3: only when either battle-status bit is set - re-highlight and
    // reset its y (x/z preserved through the temp).
    if (((bmRes->mFlags & 0x400) != 0) || ((bmRes->mFlags & 0x20000) != 0)) {
        nw4r::lyt::Pane* pp = panel->gaugeLayout->GetRootPane()
                ->FindPaneByName("pic_pic_death", true);
        pp->SetVisible(true);
        nw4r::math::VEC3 tmp = pp->GetTranslate();
        tmp.y = 2.0f;
        pp->SetTranslate(tmp);
    }

    // Pane 11d: always rescaled by the plain clamped ratio + fixed sound.
    f32 ratio2 = 0.0f;
    if (v12c > 0.0f && v128 > 0.0f) {
        ratio2 = v128 / v12c;
        if (ratio2 > 1.0f) {
            ratio2 = 1.0f;
        }
    }
    {
        nw4r::lyt::Pane* pp11d =
            panel->gaugeLayout->GetRootPane()->FindPaneByName("pic_tgbar", true);
        size.height = pp11d->GetSize().height;
        size.width = state->mTargetBarWidth * ratio2;
        pp11d->SetSize(size);
    }
    PaneSetVtxColorByName(panel->gaugeLayout, "pic_tgbar", 0xD81610FF);
}

// refreshNameColor (us-80112c4c): refresh the enemy-name colour pane. When the
// panel's actor is a "special" enemy (word64 bit 2 + actor id), force the
// highlight colour; otherwise pick the colour from the diff between the
// panel's level and the player-target id. Then scan the enemy slot list for a
// matching id and light the cursorSmallPic pane.
void CMenuEnemyState::refreshNameColor(MenuEnemyPanel* panel) {
    if (panel->isEnemy == 0) return;

    cf::CfObjectPc* pc = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    if (pc == NULL) return;
    // Retail keeps this value in r29 and later reuses the same register for
    // the level difference (subf r29,r29,r0), so one variable serves both.
    s32 tgt = (s32)pc->getLevel();

    // Retail initialises the special flag (r28) before the actor lookup.
    s32 special = 0;
    cf::CfObject* obj =
        findObjectById(static_cast<int>(panel->actorId));
    if (obj != NULL && (obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
        // Signed int id: retail uses cmpwi against 0x96b/0x9c9.
        int id = obj->mDataIndex;
        if ((u32)(id - 0x967) <= 1 || id == 0x96b || id == 0x9c9) {
            special = 1;
        }
    }

    if (special != 0) {
        nw4r::lyt::Pane* pane = panel->targetLayout->GetRootPane()->FindPaneByName(
            "pic_gr", true);
        PaneSetVtxColorPairs(pane, 0xFF5A3CFF, 0xFF5A3CFF);
        if (panel->isSelected != 0) {
            // Retail hoists the second call's pane pointer (r28) ahead of the
            // first call's argument setup.
            nw4r::lyt::Pane* p90 = this->mGaugePic1;
            PaneSetVtxColorPairs(this->mGaugePic0, 0xFF5A3CFF, 0xFF5A3C00);
            PaneSetVtxColorPairs(p90, 0xFF5A3CFF, 0xFF5A3C00);
        }
    } else {
        nw4r::lyt::Pane* pane = panel->targetLayout->GetRootPane()->FindPaneByName(
            "pic_gr", true);
        tgt = static_cast<s32>(panel->level) - tgt;
        if (tgt >= 6) {
            PaneSetVtxColorPairs(pane, 0xFF5A3CFF, 0xFF5A3CFF);
        } else if (tgt >= 3) {
            PaneSetVtxColorPairs(pane, 0xD2D228FF, 0xD2D228FF);
        } else if (tgt <= -6) {
            PaneSetVtxColorPairs(pane, 0, 0);
        } else if (tgt <= -3) {
            PaneSetVtxColorPairs(pane, 0x288CFFFF, 0x288CFFFF);
        } else {
            PaneSetVtxColorPairs(pane, 0xD2D2D2FF, 0xD2D2D2FF);
        }
        if (panel->isSelected != 0) {
            // Both pane pointers are common to every branch; retail hoists
            // both loads above the branch chain (calls would clobber them).
            nw4r::lyt::Pane* p8C = this->mGaugePic0;
            nw4r::lyt::Pane* p90 = this->mGaugePic1;
            if (tgt >= 6) {
                PaneSetVtxColorPairs(p8C, 0xFF5A3CFF, 0xFF5A3C00);
                PaneSetVtxColorPairs(p90, 0xFF5A3CFF, 0xFF5A3C00);
            } else if (tgt >= 3) {
                PaneSetVtxColorPairs(p8C, 0xD2D228FF, 0xD2D22800);
                PaneSetVtxColorPairs(p90, 0xD2D228FF, 0xD2D22800);
            } else if (tgt <= -6) {
                PaneSetVtxColorPairs(p8C, 0, 0);
                PaneSetVtxColorPairs(p90, 0, 0);
            } else if (tgt <= -3) {
                PaneSetVtxColorPairs(p8C, 0x288CFFFF, 0x288CFF00);
                PaneSetVtxColorPairs(p90, 0x288CFFFF, 0x288CFF00);
            } else {
                PaneSetVtxColorPairs(p8C, 0xD2D2D2FF, 0xD2D2D200);
                PaneSetVtxColorPairs(p90, 0xD2D2D2FF, 0xD2D2D200);
            }
        }
    }

    // Enemy slot list scan: light cursorSmallPic when a slot holds the same actor id.
    // (Retail reloads panel->cursorSmallPic for the clear and the set.)
    panel->cursorSmallPic->SetVisible(false);
    u32 lastId = cf::CfObjectSelectorData::getInstance()->mPrimary.mResult;
    cf::CfObject* lastObj =
        findObjectById(static_cast<int>(lastId));
    if (lastObj != NULL) {
        cf::CfObjectEne* sub = getObjectEne(lastObj);
        if (sub != NULL) {
            cf::CfPartyInfo* list = findPartyInfoOf(sub);
            if (list != NULL) {
                for (u32 i = 0; i < 0x10; i++) {
                    cf::CfObjectEne* e = static_cast<cf::CfObjectEne*>(
                        list->getMember(static_cast<u8>(i)));
                    if (e != NULL && e != sub && e->mObjectId == panel->actorId) {
                        // Retail clears bit 0 then sets it (rlwinm + ori).
                        panel->cursorSmallPic->SetVisible(true);
                        break;
                    }
                }
            }
        }
    }
}

// scanStatusIcons (us-80112fa4): enemy-slot highlight scan. When the highlight
// timer (mStatusTimer) passes its threshold, reset it and scan the actor's slots
// (from mDebuffIndex+1, wrapping at 0x20) for a valid id, loading the matching
// texture and flagging mDebuffPic. Then rebuild the 32-entry id table plus the
// 0x20 sentinel from actor2->unk1528 and scan mBuffPic from mBuffIndex+1
// (wrapping at 0x21) the same way.
void CMenuEnemyState::scanStatusIcons(cf::CfObjectActor* actor2) {
    this->mStatusTimer += 1.0f;
    if (this->mStatusTimer > 60.0f) {
        this->mStatusTimer = 0.0f;
        u8 idx = (u8)(this->mDebuffIndex + 1);
        for (;;) {
            if (idx >= 0x20) {
                idx = 0;
            }
            nw4r::lyt::Pane* f94 = this->mDebuffPic;
            f94->SetVisible(false);
            cf::CBattleStateEntry* res = actor2->getDebuffEntry(idx);
            if (res->mFlags != 0x800 && res->mId != 0 && res->mId != 0xF &&
                res->mId != 0x10 && res->mId != 0x12) {
                u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData,
                                       "icon", res->mId);
                if (id != 0) {
                    char* name = MakeTplNameSysFile(id);
                    nw4r::lyt::ArcResourceAccessor* accessor =
                        CUICfManager::getArcResourceAccessor();
                    TPLPalette* tex = static_cast<TPLPalette*>(accessor->GetResource(0x74696D67, name, 0));
                    if (tex != 0) {
                        f94->SetVisible(true);
                        PaneSetTexPalette(f94, tex);
                        this->mDebuffIndex = idx;
                        break;
                    }
                }
            }
            if ((s32)(u8)idx == (s32)this->mDebuffIndex) {
                break;
            }
            idx++;
        }

        {
            u16 arr16[0x21];
            for (u8 i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* res = actor2->getBuffEntry(i);
                arr16[i] = (res->mFlags == 0x800) ? 0 : res->mId;
            }
            arr16[0x20] = (u16)actor2->mHeldStatusId;

            u8 idx2 = (u8)(this->mBuffIndex + 1);
            for (;;) {
                if (idx2 >= 0x21) {
                    idx2 = 0;
                }
                nw4r::lyt::Pane* f98 = this->mBuffPic;
                f98->SetVisible(false);
                u16 v = arr16[idx2];
                if (v != 0) {
                    if (idx2 == 0x20) {
                        char* name = MakeTplNameSysFile(0x13d);
                        nw4r::lyt::ArcResourceAccessor* accessor =
                            CUICfManager::getArcResourceAccessor();
                        TPLPalette* tex = static_cast<TPLPalette*>(accessor->GetResource(0x74696D67, name, 0));
                        if (tex != 0) {
                            f98->SetVisible(true);
                            PaneSetTexPalette(f98, tex);
                            this->mBuffIndex = idx2;
                            break;
                        }
                    } else {
                        u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData,
                                               "icon", v);
                        if (id != 0) {
                            char* name = MakeTplNameSysFile(id);
                            nw4r::lyt::ArcResourceAccessor* accessor =
                                CUICfManager::getArcResourceAccessor();
                            TPLPalette* tex = static_cast<TPLPalette*>(accessor->GetResource(0x74696D67, name, 0));
                            if (tex != 0) {
                                f98->SetVisible(true);
                                PaneSetTexPalette(f98, tex);
                                this->mBuffIndex = idx2;
                                break;
                            }
                        }
                    }
                }
                if ((s32)(u8)idx2 == (s32)this->mBuffIndex) {
                    break;
                }
                idx2++;
            }
        }
    }
}

// refreshMenu (us-8011328c): per-frame enemy-menu refresh driven by the
// last-selected actor id (CfObjectSelectorData::getInstance). The 24th panel (mPanels[23], aka
// panel at this+0x778) mirrors the current selection; when it is already
// visible and the selection changed, or when it is hidden, the previous
// matching panel entry is cleared and the panel is re-registered from the
// actor's flag bits, position, colour quads and actor2 slot/type textures
// (same core as EneSt_RegisterPanel, then the highlight-scan panes and the scan
// timer are reset).
void CMenuEnemyState::refreshMenu() {
    u32 lastId;
    MenuEnemyPanel* panel;
    panel = &this->mPanels[23];
    lastId = cf::CfObjectSelectorData::getInstance()->mPrimary.mResult;

    if (panel->visible != 0) {
        // Already showing: clear and re-register when the selection changed.
        if (lastId == 0) {
            panel->visible = 0;
            this->mTargetId = lastId;
            playUISound(0x58);
            return;
        }
        if (this->mTargetId == lastId) return;

        panel->visible = 0;
        this->mTargetId = 0;
        cf::CfObject* obj =
            findObjectById(static_cast<int>(lastId));
        if (obj == NULL) return;
        this->mTargetId = lastId;

        // Mirror the actor's flag word bits onto the panel state bytes
        // (retail emits lwz+extrwi per bit).
                panel->isPc = ((obj->mKindFlags >> 1) & 1);
        panel->isEnemy = ((obj->mKindFlags >> 2) & 1);
        panel->isNpc = ((obj->mKindFlags >> 3) & 1);
        panel->isPoint = ((obj->mKindFlags >> 14) & 1);
        panel->isTbox = 0;
        panel->isTargetPoint = 0;
        panel->isSymbolMark = 0;
        if (panel->isPoint == 0) {
            panel->isPoint = ((obj->mKindFlags >> 15) & 1);
        }
        if (panel->isPoint == 0) {
            u8 fv = ((obj->mKindFlags >> 8) & 1);
            panel->isPoint = fv;
            panel->isTbox = fv;
        }
        if (panel->isPoint != 0 && panel->isTbox == 0 && obj != NULL) {
            switch (static_cast<cf::CfObjectPoint*>(obj)->mFlag91) {
            case cf::CfObjectPoint::CF_OBJECT_POINT_KIND_TARGET:
                panel->isTargetPoint = 1;
                break;
            case cf::CfObjectPoint::CF_OBJECT_POINT_KIND_SYMBOL_MARK:
                panel->isSymbolMark = 1;
                break;
            }
        }

        panel->actorId = lastId;
        panel->visible = 1;
        panel->depth = 0.0f;
        panel->hideGauge = true;
        panel->level = 0;
        panel->isSelected = 1;

        ml::CMat34* sample = obj->getEffectPointMatrix(100);
        ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *obj->getPosVector();
        ml::CVec3 posB = *obj->getPosVector();
        positionPanel(panel, posA, posB);

        // The marker is tinted by what the target is.
        CColorS10 black = sEnemyColorQuad0;
        CColorS10 white = sEnemyColorQuad1;
        if (panel->isEnemy != 0) {
            black = sEnemyColorQuad2;
            white = sEnemyColorQuad3;
        } else if (panel->isNpc != 0) {
            black = sEnemyColorQuad4;
            white = sEnemyColorQuad5;
        } else if (panel->isPoint != 0) {
            black = sEnemyColorQuad6;
            white = sEnemyColorQuad7;
        }
        PaneMatSetTevColors(panel->cursorPic, &black, &white);

        // Clear the highlight bits on the panel + shared panes.
        panel->sensesPic->SetVisible(false);
        panel->marksPane->SetVisible(false);
        panel->cursorPane->SetVisible(false);
        panel->cursorSmallPic->SetVisible(false);
        panel->bsPic->SetVisible(false);
        nw4r::lyt::Pane* markPane = this->mSensesPic;
        markPane->SetVisible(false);
        this->mMarksPane->SetVisible(false);

        if (panel->isPoint == 0) {
            cf::CfObjectActor* actor2 = (getObjectActor(obj));
            if (actor2 != NULL) {
                panel->hideGauge = actor2->hasActorStatus(0x802);

                panel->level = actor2->getLevel();

                highlightPane(panel, panel->isPc ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

                // Slot-type texture by the vt[0x258] value (1/2/3 -> name).
                TPLPalette* tex = NULL;
                switch (*actor2->getDetects()) {
                case 1:
                    tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                              ->GetResource(0x74696D67, "mf80_tginf00_enmk00.tpl", 0));
                    break;
                case 2:
                    tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                              ->GetResource(0x74696D67, "mf80_tginf00_enmk01.tpl", 0));
                    break;
                case 3:
                    tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                              ->GetResource(0x74696D67, "mf80_tginf00_enmk02.tpl", 0));
                    break;
                }
                if (tex != NULL) {
                    PaneSetTexPalette(markPane, tex);
                    markPane->SetVisible(true);
                }

                nw4r::lyt::Pane* visiblePane = this->mMarksPane;
                visiblePane->SetVisible(actor2->isAssist());
            }
        }

        // Reset the highlight-scan panes and the scan timer.
        this->mDebuffPic->SetVisible(false);
        this->mBuffPic->SetVisible(false);
        this->mStatusTimer = 60.0f;
        this->mDebuffIndex = 0;
        this->mBuffIndex = 0;
        playUISound(0x59);
    } else {
        // Hidden: clear the old matching panel entry, then re-register.
        if (lastId == 0) {
            panel->visible = 0;
            this->mTargetId = lastId;
            return;
        }
        if (this->mTargetId == lastId) return;

        for (u8 i = 0; i < 23; i++) {
            MenuEnemyPanel& other = this->mPanels[i];
            if (other.visible != 0 && other.actorId == lastId) {
                other.visible = 0;
                break;
            }
        }

        panel->visible = 0;
        this->mTargetId = 0;
        cf::CfObject* obj =
            findObjectById(static_cast<int>(lastId));
        if (obj == NULL) return;
        this->mTargetId = lastId;

        // Mirror the actor's flag word bits onto the panel state bytes.
                panel->isPc = ((obj->mKindFlags >> 1) & 1);
        panel->isEnemy = ((obj->mKindFlags >> 2) & 1);
        panel->isNpc = ((obj->mKindFlags >> 3) & 1);
        panel->isPoint = ((obj->mKindFlags >> 14) & 1);
        panel->isTbox = 0;
        if (panel->isPoint == 0) {
            panel->isPoint = ((obj->mKindFlags >> 15) & 1);
        }
        if (panel->isPoint == 0) {
            u8 fv = ((obj->mKindFlags >> 8) & 1);
            panel->isPoint = fv;
            panel->isTbox = fv;
        }

        panel->actorId = lastId;
        panel->visible = 1;
        panel->depth = 0.0f;
        panel->hideGauge = true;
        panel->level = 0;
        panel->isSelected = 1;

        ml::CMat34* sample = obj->getEffectPointMatrix(100);
        ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *obj->getPosVector();
        ml::CVec3 posB = *obj->getPosVector();
        positionPanel(panel, posA, posB);

        // The marker is tinted by what the target is.
        CColorS10 black = sEnemyColorQuad0;
        CColorS10 white = sEnemyColorQuad1;
        if (panel->isEnemy != 0) {
            black = sEnemyColorQuad2;
            white = sEnemyColorQuad3;
        } else if (panel->isNpc != 0) {
            black = sEnemyColorQuad4;
            white = sEnemyColorQuad5;
        } else if (panel->isPoint != 0) {
            black = sEnemyColorQuad6;
            white = sEnemyColorQuad7;
        }
        PaneMatSetTevColors(panel->cursorPic, &black, &white);

        // Clear the highlight bits on the panel + shared panes.
        panel->sensesPic->SetVisible(false);
        panel->marksPane->SetVisible(false);
        panel->cursorPane->SetVisible(false);
        panel->cursorSmallPic->SetVisible(false);
        panel->bsPic->SetVisible(false);
        nw4r::lyt::Pane* markPane = this->mSensesPic;
        markPane->SetVisible(false);
        this->mMarksPane->SetVisible(false);

        if (panel->isPoint == 0) {
            cf::CfObjectActor* actor2 = (getObjectActor(obj));
            if (actor2 != NULL) {
                panel->hideGauge = actor2->hasActorStatus(0x802);

                panel->level = actor2->getLevel();

                highlightPane(panel, panel->isPc ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

                // Slot-type texture by the vt[0x258] value (1/2/3 -> name).
                TPLPalette* tex2 = NULL;
                switch (*actor2->getDetects()) {
                case 1:
                    tex2 = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                               ->GetResource(0x74696D67, "mf80_tginf00_enmk00.tpl", 0));
                    break;
                case 2:
                    tex2 = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                               ->GetResource(0x74696D67, "mf80_tginf00_enmk01.tpl", 0));
                    break;
                case 3:
                    tex2 = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()
                               ->GetResource(0x74696D67, "mf80_tginf00_enmk02.tpl", 0));
                    break;
                }
                if (tex2 != NULL) {
                    PaneSetTexPalette(markPane, tex2);
                    markPane->SetVisible(true);
                }

                nw4r::lyt::Pane* visiblePane = this->mMarksPane;
                visiblePane->SetVisible(actor2->isAssist());
            }
        }

        // Reset the highlight-scan panes and the scan timer.
        this->mDebuffPic->SetVisible(false);
        this->mBuffPic->SetVisible(false);
        this->mStatusTimer = 60.0f;
        this->mDebuffIndex = 0;
        this->mBuffIndex = 0;
        playUISound(0x57);
    }
}

// EneSt_SearchHighlightTexture (us-80113d84): panel-highlight texture search. Scans the
// actor's 32 sub8 slots for a u16 id matching one of the four byte patterns
// taken from sEnemyHighlightUnknown3C; on a match, loads the corresponding texture
// (tbl32 index) through the shared arc accessor and raises field48's bit-0.
// When the flag is set, the 5-float vector on field48 (+0x2C..+0x48) is
// re-derived from the panel's highlight state. (arg1 is unused.)
void CMenuEnemyState::searchHighlightTexture(MenuEnemyPanel* panel, cf::CfObjectActor* actor2) {
    CMenuEnemyState* state = this;
    nw4r::lyt::Pane* obj48 = panel->panicPic;
    obj48->SetVisible(false);

    const u8 kinds[4] = { 0x0F, 0x09, 0x10, 0x12 };
    const char* names[4] = {
        "mf71_btl00_pnmk00.tpl",
        "mf71_btl00_pnmk01.tpl",
        "mf71_btl00_pnmk02.tpl",
        "mf71_btl00_pnmk03.tpl",
    };

    for (u8 oi = 0; oi < 4; oi++) {
        for (u8 ii = 0; ii < 0x20; ii++) {
            cf::CBattleStateEntry* res = actor2->getDebuffEntry(ii);
            // Retail reads the pattern byte after the id check (short-circuit)
            // and the texture index inside the load call.
            if (res->mId != 0 && res->mId == kinds[oi]) {
                nw4r::lyt::ArcResourceAccessor* accessor =
                    CUICfManager::getArcResourceAccessor();
                TPLPalette* tex = static_cast<TPLPalette*>(accessor->GetResource(
                    0x74696D67, names[oi], 0));
                if (tex != 0) {
                    obj48->SetVisible(true);
                    PaneSetTexPalette(obj48, tex);
                    break;
                }
            }
        }
        if (obj48->IsVisible()) {
            break;
        }
    }

    if (obj48->IsVisible()) {
        // Re-derive the pane translate and scale from panel state.
        nw4r::math::VEC3 v3 = obj48->GetTranslate();
        nw4r::math::VEC2 v2 = obj48->GetScale();
        v3.z = 0.0f;
        if (panel->isSelected != 0) {
            v3.x = 94.0f;
            v3.y = 96.0f;
            v2.x = 1.0f;
            v2.y = 1.0f;
        } else {
            v2.x = 0.7f;
            v2.y = 0.7f;
            if (panel->isPc != 0) {
                nw4r::lyt::Pane* p44 = panel->targetPane;
                if (p44->IsVisible()) {
                    v3.x = 46.0f;
                    v3.y = 0.0f;
                } else {
                    v3.x = 37.0f;
                    v3.y = 0.0f;
                }
            } else if (panel->isEnemy != 0) {
                nw4r::lyt::Pane* p44 = panel->targetPane;
                if (p44->IsVisible()) {
                    v3.x = 46.0f;
                    v3.y = 45.0f;
                } else {
                    v3.x = 31.0f;
                    v3.y = 45.0f;
                }
            }
        }
        obj48->SetTranslate(v3);
        obj48->SetScale(v2);
    }
}

// Shared empty predicate of the menu interface (retail emits it at the end of this unit).
bool func_801135C8() { return false; }
