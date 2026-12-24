#define IWORK_EVENT_INLINE_DTOR
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/menu/CMenuEnemyState.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // CfObjectModel::mSubObj98 flags7A4
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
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

// findObjectById(BOOL)/getCfObjectPc(CfObjectMove*) declared (not extern "C")
// - MWCC's own C++ mangling matches the retail linker names
// (findObjectById__Fi / getCfObjectPc__FPQ22cf12CfObjectMove).
extern cf::CfObjectPc* getCfObjectPc(cf::CfObjectMove* objMove);
// Last-selected actor id source (was declared in kyoshin/CTaskGame.hpp, which
// is not includable here due to an include-closure conflict).

// Menu sound effect for the enemy-menu.
extern void playUISound(u32);

// The steps of update(); each finishes its animation and moves to the next state.
void CPcSelectCursor::stepShow() {
    if (advanceAnimTransform(anim20, 1.0f) != 0) {
        byte40 = 1;
        field44 = 2;
    }
}
void CPcSelectCursor::stepHide() {
    if (AnimRewindFrame(anim20, 1.0f) != 0) {
        byte40 = 1;
        field44 = 0;
    }
}
void CPcSelectCursor::stepDecide() {
    if (advanceAnimTransform(anim24, 1.0f) != 0) {
        anim24->SetFrame(0.0f);
        layout1C->Animate(0);
        layout1C->SetAnimationEnable(anim24, false);
        layout1C->SetAnimationEnable(anim20, true);
        field44 = 3;
    }
}

// Step the show/hide animation, then follow the target while shown.
void CPcSelectCursor::update() {
    switch (field44) {
    case 1:
        stepShow();
        break;
    case 3:
        stepHide();
        break;
    case 4:
        stepDecide();
        break;
    }
    if (field44 != 0) {
        EneSt_CursorUpdate();
    }

    layout1C->Animate(0);
}

// ---------------------------------------------------------------------------
// CPcSelectCursor ctor (us-8010f540): retail stores the vtable address at
// +0x00 (a plain u32 field in this deliberately non-polymorphic model),
// zeroes field04, constructs the embedded UnkClass_8045F564 region, zeroes
// the rest, sets byte40 and returns this. The vptr store uses the real
// CPcSelectCursor vtable (__vt__15CPcSelectCursor), emitted by this TU with
// the out-of-line virtual destructor.
// ---------------------------------------------------------------------------
CPcSelectCursor::CPcSelectCursor()
    : field04(0), mem08() {
    field18 = 0;
    layout1C = NULL;
    anim20 = NULL;
    anim24 = NULL;
    field28 = 0;
    field2C = 0;
    field30 = 0;
    field34 = 0;
    field38 = 0;
    field3C = 0;
    byte40 = 1;
    field44 = 0;
}

// ---------------------------------------------------------------------------
// CPcSelectCursor dtor (us-8010f5c4): the embedded UnkClass_8045F564 member
// at +0x8 is destroyed (MWCC passes -1), then the object is deleted when the
// incoming delete flag is > 0. Non-polymorphic: no vtable store in retail.
// ---------------------------------------------------------------------------
CPcSelectCursor::~CPcSelectCursor() {
    // member mem08 destruction + delete-on-flag are generated by MWCC
}

// EneSt_CursorBuild (us-8010f620): CPcSelectCursor layout/anim init. Creates a
// 0x2000 scratch region, builds the layout + two anims from the shared arc
// accessor (field18), grabs six named panes off the root pane, then enables
// anim20. Called after the ctor from the owning menu's file-event path.
void CPcSelectCursor::EneSt_CursorBuild() {
    this->mem08.createRegion(mtl::MemManager::getHandleMEM2(), 0x2000,
                             "CPcSelectCursor", 0);
    Class_8045F858 regionGuard(&this->mem08);
    mtl::MemManager::setMemInitFlag(false);

    // Retail reloads field18 (the arc accessor) and layout1C per call instead
    // of caching them in locals, so each is re-loaded from the object.
    buildLayout(&this->layout1C,
                  this->field18,
                  "mf80_info00_target_pc.brlyt");
    bindLayoutAnimTransform(this->layout1C, &this->anim20,
                  this->field18,
                  "mf80_info00_target_pc_in.brlan");
    bindLayoutAnimTransform(this->layout1C, &this->anim24,
                  this->field18,
                  "mf80_info00_target_pc_on.brlan");

    this->field28 = this->layout1C->GetRootPane()->FindPaneByName(
        "nul_crs", true);
    this->field34 = this->layout1C->GetRootPane()->FindPaneByName(
        "nul_crs_f", true);
    this->field2C = this->layout1C->GetRootPane()->FindPaneByName(
        "pic_crs02", true);
    this->field30 = this->layout1C->GetRootPane()->FindPaneByName(
        "pic_crs03", true);
    this->field38 = this->layout1C->GetRootPane()->FindPaneByName(
        "pic_crs_f02", true);
    this->field3C = this->layout1C->GetRootPane()->FindPaneByName(
        "pic_crs_f03", true);

    this->layout1C->SetAnimationEnable(this->anim24, false);
    this->layout1C->SetAnimationEnable(this->anim20, true);
    this->layout1C->Animate(0);
}

// Cursor first-activation (retail bare EneSt_CursorActivate): when the state word
// is clear, set it and clear the flag byte.
void CPcSelectCursor::activate() {
    CPcSelectCursor* cursor = this;
    if (cursor->field44 == 0) {
        cursor->field44 = 1;
        cursor->byte40 = 0;
    }
}

// Cursor state 2 -> 3 (retail bare EneSt_CursorToState3).
void CPcSelectCursor::toState3() {
    CPcSelectCursor* cursor = this;
    if (cursor->field44 == 2) {
        cursor->field44 = 3;
        cursor->byte40 = 0;
    }
}

// EneSt_CursorToState4 (us-8010f834): cursor state 2 -> 4; swaps the active anim.
void CPcSelectCursor::toState4() {
    CPcSelectCursor* cursor = this;
    if (cursor->field44 == 2) {
        cursor->field44 = 4;
        cursor->byte40 = 0;
        cursor->layout1C->SetAnimationEnable(cursor->anim20, false);
        cursor->layout1C->SetAnimationEnable(cursor->anim24, true);
    }
}

// Cursor flag-byte getter (retail bare EneSt_CursorGetFlag).
int CPcSelectCursor::getFlag() {
    CPcSelectCursor* cursor = this;
    return cursor->byte40;
}

// Cursor select setter + per-frame update tail call (retail bare
// EneSt_CursorSet41: stb + b EneSt_CursorUpdate).
void CPcSelectCursor::setByte41(u8 value) {
    CPcSelectCursor* cursor = this;
    cursor->byte41 = value;
    return cursor->EneSt_CursorUpdate();
}

// EneSt_CursorReset (us-8010f8c0): reset the cursor (state 0, marker frame,
// anim advance) and mark it ready.
void CPcSelectCursor::reset() {
    CPcSelectCursor* cursor = this;
    cursor->field44 = 0;
    cursor->anim20->SetFrame(0.0f);
    cursor->layout1C->Animate(0);
    cursor->byte40 = 1;
}

// EneSt_CursorUpdate (us-8010f91c): CPcSelectCursor per-frame update. Clears the
// highlight bit on all six indicator panes, re-lights the four "target" panes
// when the battle actor list is non-empty, then positions the arrow pane
// (field28, or field34 when the battle target matches) over the current enemy
// (findObjB28ById table entry by byte41, subobject at +0x3E9C): the cursor is
// projected with the scene pose and its Y only moves downward toward the
// enemy's live position.
void CPcSelectCursor::EneSt_CursorUpdate() {
    // Retail reloads every pane field from the object (no pane locals).
    this->field28->SetVisible(false);
    this->field34->SetVisible(false);
    this->field2C->SetVisible(false);
    this->field30->SetVisible(false);
    this->field38->SetVisible(false);
    this->field3C->SetVisible(false);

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
        this->field2C->SetVisible(true);
        this->field30->SetVisible(true);
        this->field38->SetVisible(true);
        this->field3C->SetVisible(true);
    }

    // Arrow pane; enemy subobject via the byte41 party id.
    nw4r::lyt::Pane* arrow = this->field28;
    // The upcast to the CfObjectMove base is the null-checked +0x3E9C
    // adjustment (mr/beq/addi shape).
    cf::CfObjectMove* target =
        findObjB28ById(CtrlObjectParam_GetSlotTableBase()->ids.arr1[this->byte41]);
    if (target != NULL) {
        // Retail re-calls getInstance here (second reloc) instead of reusing bm.
        cf::CVisionSub* bt = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (bt != NULL && bt->field_04 != 0 &&
            target->field_0x74 == bt->field_04) {
            arrow = this->field34;
        }
        arrow->SetVisible(true);

        ml::CMat34* sample = target->CfObject_getPosSample(100);
        ml::CVec3 pos = sample != nullptr ? sample->getTranslation() : *target->CfObject_getPosVector();

        CScnItemCamera* camera = field04->findCamera(-1);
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
            CamMan_ProjectToScreen(&base, camera, *target->CfObject_getPosVector());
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
    : unk60(scn), unk74(NULL), unk78(NULL), field7C(0), field80(0), field84(0),
      field88(0), field8C(0), field90(0), field94(0), field98(0), field9C(0),
      fieldA0(0), field7C4(0), field7C8(0.0f), field7CC(0.0f),
      field7D0(0.0f), field7D4(0), field7D8(0.0f), field7DC(0),
      field7E0(0), field82C(0), unk830(0), unk834(0), unk838(0.5f) {
    selectCursor = CPcSelectCursor();
}

// ---------------------------------------------------------------------------
// CMenuEnemyState dtor (us-8010fe9c): retail D0/D1/D2-merged dtor. The
// embedded UnkClass_8045F564 regions (+0x7EC = selectCursor.mem08, +0x64) and
// the CProcess base are destroyed explicitly because this TU models them as a
// flat overlay; MWCC inlines the tiny ~CPcSelectCursor (its own null-guard
// becomes the addic./beq on &selectCursor) and emits the delete-on-flag for
// the virtual dtor automatically.
// ---------------------------------------------------------------------------
CMenuEnemyState::~CMenuEnemyState() {
}

// ---------------------------------------------------------------------------
// CMenuEnemyState::Init (us-8010ff24): create the 24-panel enemy-indicator
// array (zeroed template copied into each entry), build the per-panel
// layout1/layout2 arcs + panes, snapshot the shared colour quads from pane
// 0x147 on the first pass, then set up the main menu layout, the font, the
// ten pane handles and the select-cursor subobject, register the render CB
// and release the scratch region.
// ---------------------------------------------------------------------------
void CMenuEnemyState::Init() {
    // Scratch region for all menu layouts (freed by the RAII guard). Retail
    // re-derives this+0x64 at every use - no cached region pointer.
    mem64.createRegion(
        mtl::MemManager::getHandleMEM2(), 0x3EC00, "CMenuEnemyState", 0);
    Class_8045F858 regionGuard(&mem64);

    nw4r::lyt::Layout** pLayout2;
    u8 i;
    for (i = 0; i < 24; i++) {
        MenuEnemyPanel* panel = &panels[i];
        nw4r::lyt::Layout** pLayout1 = &panel->layout1;
        *panel = MenuEnemyPanel();

        // ---- layout1 arc + panes ----
        buildLayout(pLayout1,
                      CUICfManager_getArcResourceAccessor(),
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
            field7C8 = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_pcbar", true)->GetSize().width;
            field7CC = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_enbar", true)->GetSize().width;
            field7D0 = (*pLayout1)->GetRootPane()
                ->FindPaneByName("pic_tgbar", true)->GetSize().width;
        }

        panel->unk44 = (*pLayout1)->GetRootPane()
            ->FindPaneByName("nul_tg", true);
        panel->unk48 = (*pLayout1)->GetRootPane()
            ->FindPaneByName("pic_panic", true);

        // ---- layout2 arc + panes ----
        pLayout2 = &panel->layout2;
        buildLayout(pLayout2,
                      CUICfManager_getArcResourceAccessor(),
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

        panel->obj1 = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_bs", true);
        panel->obj2 = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_sns", true);
        panel->obj3 = (*pLayout2)->GetRootPane()
            ->FindPaneByName("nul_mkgr", true);
        panel->unk38 = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_crs00", true);
        panel->unk3C = (*pLayout2)->GetRootPane()
            ->FindPaneByName("nul_crs", true);
        panel->unk40 = (*pLayout2)->GetRootPane()
            ->FindPaneByName("pic_crs_s", true);
    }

    // ---- main menu layout ----
    buildLayout(&unk74,
                  CUICfManager_getArcResourceAccessor(),
                  "mf80_info00_targetinfo.brlyt");
    bindLayoutAnimTransform(unk74, &unk78,
                  CUICfManager_getArcResourceAccessor(),
                  "mf80_info00_targetinfo_roop.brlan");

    // Bind the font: root pane + font object slot 0x24, push back onto root.
    nw4r::lyt::Pane* rootPane = unk74->GetRootPane();
    ApplyFontToTxtPanes(rootPane, static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1))->getFont());

    setLayoutTextBoxFont(unk74, "txt_lv00", CUICfManager_getPackedFontD8());
    setLayoutTextBoxFont(unk74, "txt_lv01", CUICfManager_getPackedFontD8());

    unk74->SetAnimationEnable(unk78, true);
    unk78->SetFrame(0.0f);
    unk74->Animate(0);

    field7C = unk74->GetRootPane()->FindPaneByName("nul_npc", true);
    field80 = unk74->GetRootPane()->FindPaneByName("nul_enemmy", true);
    field84 = unk74->GetRootPane()->FindPaneByName("nul_en_s", true);
    field88 = unk74->GetRootPane()->FindPaneByName("nul_en_g", true);
    field8C = unk74->GetRootPane()->FindPaneByName("pic_gr_e00", true);
    field90 = unk74->GetRootPane()->FindPaneByName("pic_gr_e01", true);
    field94 = unk74->GetRootPane()->FindPaneByName("pic_status_b", true);
    field98 = unk74->GetRootPane()->FindPaneByName("pic_status_g", true);
    field9C = unk74->GetRootPane()->FindPaneByName("pic_sns", true);
    fieldA0 = unk74->GetRootPane()->FindPaneByName("nul_mkgr", true);

    // Cursor: stash the shared arc accessor + scene, then build the layouts.
    CScn* scn = unk60;
    selectCursor.field18 = CUICfManager_getArcResourceAccessor();
    selectCursor.field04 = scn;
    selectCursor.EneSt_CursorBuild();

    field7C4 = 1;

    unk60->addRenderCB(this, 8, 0);

    mem64.validateHeap();
}

// ---------------------------------------------------------------------------
// CMenuEnemyState::Term (us-8011074c): wait for VI draw completion, detach the
// IScnRender callback at +0x5C, delete all panel/layout objects (double
// null-guard is the retail MWCC idiom for delete-then-null), release the two
// scratch regions and clear the singleton.
// ---------------------------------------------------------------------------
void CMenuEnemyState::Term() {
    CDeviceVI::waitForDrawDone();

    unk60->removeRenderCB(this);

    for (u8 i = 0; i < 24; i++) {
        MenuEnemyPanel& p = panels[i];
        // `delete` emits its own null-check, so the single outer if gives the
        // retail two `beq`s (skip-all + skip-delete) around the vtable dtor.
        if (p.layout1 != 0) {
            delete p.layout1;
            p.layout1 = 0;
        }
        if (p.layout2 != 0) {
            delete p.layout2;
            p.layout2 = 0;
        }
    }

    if (unk74 != 0) {
        delete unk74;
        unk74 = 0;
    }
    if (selectCursor.layout1C != 0) {
        delete selectCursor.layout1C;
        selectCursor.layout1C = 0;
    }

    selectCursor.mem08.deleteRegion();
    mem64.deleteRegion();
    CMenuEnemyState::sInstance = 0;
}

// Fade the selected target's model in and out.
inline void CMenuEnemyState::pulseTarget(cf::CfObject* obj, u32 targetId) {
    cf::CfObjectModel* model = static_cast<cf::CfObjectModel*>(obj);
    if (model == NULL) {
        return;
    }
    if (unk834 != 0) {
        unk838 -= 0.05f;
        if (unk838 <= 0.5f) {
            unk838 = 0.5f;
        }
    } else {
        unk838 += 0.05f;
        if (unk838 >= 1.0f) {
            unk838 = 1.0f;
            unk834 = 1;
        }
    }

    if (targetId != unk830) {
        unk834 = 0;
        unk838 = 0.5f;
        cf::CfObject* previous = findObjectById(static_cast<int>(unk830));
        if (previous != NULL) {
            if (previous != NULL) {
                static_cast<cf::CfObjectModel*>(previous)->notifyReady();
            }
        }
        unk830 = targetId;
    }

    static ml::CVec3 pulse;
    float size = nw4r::math::SinFIdx(40.743664f * (ml::pi * unk838));
    pulse.x = size;
    pulse.y = size;
    pulse.z = 1.0f;
    CfModel_GetSpeedRate(model, &pulse.x);
}

void CMenuEnemyState::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (!IsMenuState621F0()) {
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
            u32 targetId = Selector_GetInstance()->getTargetId();
            if (targetId != 0) {
                cf::CfObject* obj = findObjectById(static_cast<int>(targetId));
                if (obj != NULL && obj->isKind(0x4)) {
                    pulseTarget(obj, targetId);
                    noTarget = false;
                }
            }
        }
        if (noTarget) {
            if (unk830 != 0) {
                cf::CfObject* h = findObjectById(static_cast<int>(unk830));
                if (h != NULL) {
                    if (h != NULL) {
                        static_cast<cf::CfObjectModel*>(h)->notifyReady();
                    }
                }
                unk830 = 0;
            }
        }
    }

    this->EneSt_RefreshMenu();

    // Retail pre-loop materialization (80110A88..AA4): pc call, then
    // f30/r30/f31/r29/f28/r28/r27/r31 - declare in that dependence order.
    cf::CfObjectPc* pc =
        getCfObjectPc(cf::CfGameManager::getPlayer(0));
    for (u8 i = 0; i < 24; i++) {
        MenuEnemyPanel& panel = panels[i];

        if (panel.visible == 0) {
            continue;
        }

        if (panel.panelType == 0) {
            if (GetSysStateFlag23()) {
                panel.obj1->SetVisible(true);
                panel.obj2->SetVisible(true);
                panel.obj3->SetVisible(true);
            }
        }

        u32 actorId = panel.actorId;
        cf::CfObject* handle = findObjectById(static_cast<int>(actorId));
        if (handle == NULL) {
            panel.visible = 0;
            continue;
        }

        // r24 in retail's loop = result of MapFx_ResolveOwner (not the early target).
        cf::CfObjectActor* actor2 = MapFx_ResolveOwner(handle);
        int skipDist = 0;
        if (actor2 != NULL && actor2->mSubObj98 != NULL && actor2->mSubObj98->flags7A4.bit(26)) {
            skipDist = 1;
        }

        if ((actor2 != NULL && 0.0f == actor2->CActorParam_getHp() && panel.unk1C == 0) || skipDist) {
            panel.visible = 0;
            continue;
        }

        // Distance cull + frustum test only when panelType==0 and pc!=NULL.
        // Retail skips both when either gate fails (falls through to flag work).
        if (panel.panelType == 0 && pc != NULL) {
            if ((*pc->CfObject_getPosVector() - *handle->CfObject_getPosVector()).lenSq() > 10000.0f) {
                panel.visible = 0;
                continue;
            }

            CScnItemCamera* camera = unk60->findCamera(-1);
            ml::CVec3 eye = camera->mTransform.mPrevPos;
            ml::CVec3 target = camera->mTarget;
            ml::CVec3 pos = *handle->CfObject_getPosVector();
            if (!CheckViewAngle60(eye, target, pos)) {
                panel.visible = 0;
                continue;
            }
        }

        if (panel.panelType == 0) {
            if (panel.unk1D != 0) {
                if (actor2 != NULL) {

                    panel.obj1->SetVisible(true);
                    panel.obj2->SetVisible(false);

                    s32 kind = *actor2->CActorParam_getMarkKindPtr();
                    if (kind >= 1 && kind <= 4) {
                        panel.obj2->SetVisible(true);
                    }

                    panel.obj3->SetVisible(actor2->CActorParam_isMarkVisible());
                }
            } else {
                panel.obj1->SetVisible(false);
                panel.obj2->SetVisible(false);
                panel.obj3->SetVisible(false);
            }
        }

        this->EneSt_UpdatePanelHighlight(&panel);

        {
            ml::CMat34* sample = handle->CfObject_getPosSample(100);
            ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *handle->CfObject_getPosVector();
            ml::CVec3 posB = *handle->CfObject_getPosVector();

            if (handle->isKind(0x4000) || handle->isKind(0x8000)) {
                // Map icons sit one unit higher.
                if (handle != NULL
                    && static_cast<cf::CfObjectPoint*>(handle)->getKind() == cf::CfObjectPoint::CF_OBJECT_POINT_KIND_MAP_ICON) {
                    posA.y += 1.0f;
                }
            }

            this->EneSt_PositionPanel(&panel, posA, posB);
        }

        if (panel.unk1F == 0 && actor2 != NULL) {
            this->EneSt_RefreshNameColor(&panel);

            if (panel.unk1C != 0) {
                panel.drawLayout0Flag = cf::CBattleManager::getInstance()->mActorList1.size() ? 0 : 1;
            } else {
                u32 localVal = *actor2->CActorState::unk4->getStateData();
                panel.drawLayout0Flag = testActorStatus(actor2, &localVal, 0x803) ? 0 : 1;
            }

            if (panel.drawLayout0Flag == 0) {
                f32 v12c = actor2->CActorParam_getDamageScale();
                f32 v128 = actor2->CActorParam_getHp();
                this->scalePaneWidths(&panel, v128, v12c);

                v12c = actor2->CActorParam_getDamageScale();
                v128 = actor2->CActorParam_getHp();
                this->updateIndicator(&panel, v128, v12c);

                this->searchHighlightTexture(&panel, actor2);
            }
        }

        if (panel.panelType == 0) {
            if (!GetSysStateFlag23()) {
                panel.obj1->SetVisible(false);
                panel.obj2->SetVisible(false);
                panel.obj3->SetVisible(false);
            }
        } else {
            panel.obj1->SetVisible(false);
            panel.obj2->SetVisible(false);
            panel.obj3->SetVisible(false);
        }
    }

    if (panels[23].visible != 0) {
        // The selected target has its own panel; drop its ordinary one.
        for (u8 i = 0; i < 23; i++) {
            MenuEnemyPanel& panel = panels[i];
            if (panel.visible != 0 && panel.actorId == panels[23].actorId) {
                panel.visible = 0;
                break;
            }
        }
    }

    advanceAnimTransform(unk78, 1.0f);
    unk74->Animate(0);

    selectCursor.update();
    }
}

void CMenuEnemyState::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (!IsMenuState621F0()) {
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

        // Bubble-sort the panel indices by animMarker; stop early when a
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
                    if (panels[idxA].animMarker > panels[idxB].animMarker) {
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
                MenuEnemyPanel& p = panels[order[static_cast<u8>(i)]];
                if (p.visible != 0 && p.unk29 != 0) {
                    if (p.panelType != 0) {
                        drawLayout(unk74, &drawInfo, 0, 1);
                    }
                    {
                        int drawFlag = (p.panelType == 0) ? 0 : 1;
                        drawFlag = (drawFlag == 0) ? 1 : 0;
                        drawLayout(p.layout2, &drawInfo, drawFlag, 1);
                    }
                    if (p.drawLayout0Flag == 0) {
                        drawLayout(p.layout1, &drawInfo, 0, 1);
                    }
                }
                i++;
            } while (i < 0x18);
        }

        if (selectCursor.field44 != 0) {
            drawLayout(selectCursor.layout1C, &drawInfo, 0, 1);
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
        if (CUICfManager_getArcResourceAccessor() == 0) {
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
CMenuEnemyState* EneSt_GetSingleton() { return CMenuEnemyState::sInstance; }

// EneSt_RegisterPanel (us-80111554): register a new enemy indicator panel. Scans
// the first 16 panels for an existing entry with the same actor id (returns
// if found), finds the first invisible panel, then fills it from the actor
// object's flag bits, positions it via EneSt_PositionPanel, picks the colour/scale
// quad from the sdata globals (or the unk1D/unk1E/unk1F-selected s16 pairs)
// and applies the actor2 slot/type textures.
void CMenuEnemyState::registerPanel(u32 actorId) {
    CMenuEnemyState* state = this;
    if (state->field7C4 == 0) return;

    // Already registered -> nothing to do. Direct indexing (no address
    // local): retail strength-keeps the mulli-by-stride per scan slot.
    u8 idx;
    for (idx = 0; idx < 24; idx++) {
        const MenuEnemyPanel& panel = state->panels[idx];
        if (panel.visible != 0 && panel.actorId == actorId) {
            return;
        }
    }

    // First free slot (only 23 are scanned in retail).
    s32 freeIdx = -1;
    for (idx = 0; idx < 23; idx++) {
        if (state->panels[idx].visible == 0) {
            freeIdx = idx;
            break;
        }
    }
    if (freeIdx == -1) return;

    cf::CfObject* obj = findObjectById(static_cast<int>(actorId));
    if (obj == NULL) return;

    // Retail keeps one base (r30) for the panel entry.
    MenuEnemyPanel* panel = &state->panels[freeIdx];
    // Mirror the actor's flag word bits onto the panel state bytes.
    panel->unk1C = static_cast<u8>((obj->unk64 >> 1) & 1);
    panel->unk1D = static_cast<u8>((obj->unk64 >> 2) & 1);
    panel->unk1E = static_cast<u8>((obj->unk64 >> 3) & 1);
    panel->unk1F = static_cast<u8>((obj->unk64 >> 14) & 1);
    panel->unk20 = 0;
    if (panel->unk1F == 0) {
        panel->unk1F = static_cast<u8>((obj->unk64 >> 15) & 1);
    }

    panel->actorId = actorId;
    panel->visible = 1;
    panel->animMarker = 0.0f;
    panel->drawLayout0Flag = 1;
    panel->unk24 = 0;
    panel->panelType = 0;

    ml::CMat34* sample = obj->CfObject_getPosSample(100);
    ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *obj->CfObject_getPosVector();
    ml::CVec3 posB = *obj->CfObject_getPosVector();
    EneSt_PositionPanel(panel, posA, posB);

    // The marker is tinted by what the target is.
    CColorS10 black = sEnemyColorQuad0;
    CColorS10 white = sEnemyColorQuad1;
    if (panel->unk1D != 0) {
        black = sEnemyColorQuad2;
        white = sEnemyColorQuad3;
    } else if (panel->unk1E != 0) {
        black = sEnemyColorQuad4;
        white = sEnemyColorQuad5;
    } else if (panel->unk1F != 0) {
        black = sEnemyColorQuad6;
        white = sEnemyColorQuad7;
    }
    PaneMatSetTevColors(panel->unk38, &black, &white);

    panel->obj2->SetVisible(false);
    panel->obj3->SetVisible(false);
    panel->unk3C->SetVisible(false);
    panel->unk40->SetVisible(false);
    panel->obj1->SetVisible(false);

    if (panel->unk1F != 0) return;

    cf::CfObjectActor* actor2 = (MapFx_ResolveOwner(obj));
    if (actor2 == NULL) return;

    u32 v = *actor2->CActorState::unk4->getStateData();
    panel->drawLayout0Flag = static_cast<u8>(testActorStatus(actor2, &v, 0x802));

    panel->unk24 = actor2->CActorParam_getActorLevel();

    EneSt_HighlightPane(panel, panel->unk1C ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

    // Slot-type texture by the vt[0x258] value (1/2/3 select a name offset).
    TPLPalette* tex = NULL;
    switch (*actor2->CActorParam_getMarkKindPtr()) {
    case 1:
        tex = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()
                  ->GetResource(0x74696D67, "mf80_tginf00_enmk00.tpl", 0));
        break;
    case 2:
        tex = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()
                  ->GetResource(0x74696D67, "mf80_tginf00_enmk01.tpl", 0));
        break;
    case 3:
        tex = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()
                  ->GetResource(0x74696D67, "mf80_tginf00_enmk02.tpl", 0));
        break;
    default:
        break;
    }
    if (tex != NULL) {
        PaneSetTexPalette(panel->obj2, tex);
        panel->obj2->SetVisible(true);
    }

    bool byteVal = actor2->CActorParam_isMarkVisible();
    nw4r::lyt::Pane* f34 = panel->obj3;
    f34->SetVisible(byteVal);
}

// CMenuEnemyState +0x54 marker (retail bare EneSt_MarkUnk54).
void CMenuEnemyState::markUnk54() {
    CMenuEnemyState* state = this;
    state->mField54 = 1;
}

// EneSt_PositionPanel (us-80111b5c): position one enemy indicator panel. Projects
// posA with the scene pose into v, lights the two indicator panes, then for
// panelType==0 builds the marker scale from the (1,1,0) normal transform and
// the posA/t offsets and writes posA + the scaled pose vector into the
// layout2 root pane; otherwise zeroes the vector fields. Then the position
// marker v is clamped (y only moves downward) and written into the layout1
// root pane (and layout2/unk74 panes when panelType != 0).
void CMenuEnemyState::EneSt_PositionPanel(MenuEnemyPanel* panel, ml::CVec3& pos, ml::CVec3& basePos) {
    CScnItemCamera* camera = unk60->findCamera(-1);
    ml::CVec3 screen;
    CamMan_ProjectToScreen(&screen, camera, pos);
    panel->animMarker = screen.z;

    panel->layout1->GetRootPane()->SetVisible(true);
    panel->layout2->GetRootPane()->SetVisible(true);
    if (screen.x <= 0.0f) {
        panel->layout1->GetRootPane()->SetVisible(false);
        panel->layout2->GetRootPane()->SetVisible(false);
    }

    if (panel->panelType == 0) {
        // One unit right and up of the target on screen gives the pixel size there.
        ml::CVec3 unit(1.0f, 1.0f, 0.0f);
        nw4r::math::VEC3TransformNormal(unit, camera->mTransform.mLocalMat, unit);
        camera->projectToScreen(unit, pos + unit);
        float scaleX = 1.0f / ml::math::abs(screen.x - unit.x);
        float scaleY = 1.0f / ml::math::abs(screen.y - unit.y);
        if (!CDeviceVI::isWideAspectRatio()) {
            scaleX *= 1.3333334f;
        }
        panel->layout2->GetRootPane()->SetTranslate(*static_cast<const nw4r::math::VEC3*>(pos));
        float toDegrees = 180.0f / ml::pi;
        panel->layout2->GetRootPane()->SetRotate(
            *static_cast<const nw4r::math::VEC3*>(camera->mTransform.mPrevRot * toDegrees));
        panel->layout2->GetRootPane()->SetScale(nw4r::math::VEC2(scaleX, scaleY));
    } else {
        panel->layout2->GetRootPane()->SetRotate(*static_cast<const nw4r::math::VEC3*>(ml::CVec3::zero));
        panel->layout2->GetRootPane()->SetScale(nw4r::math::VEC2(1.0f, 1.0f));
    }

    panel->unk29 = 1;
    ml::CVec3 eye = camera->mTransform.mPrevPos;
    ml::CVec3 target = camera->mTarget;
    ml::CVec3 viewPos = pos;
    if (!CheckViewAngle60(eye, target, viewPos)) {
        panel->unk29 = 0;
    }

    // Keep the marker on screen, but not above the target's own position.
    screen.x -= 320.0f;
    screen.y -= 224.0f;
    screen.y *= -1.0f;
    screen.z = 0.0f;
    ml::CVec3 markPos = screen;
    if (panel->panelType != 0) {
        if (screen.y > 118.0f) {
            screen.y = 118.0f;
            ml::CVec3 base;
            CamMan_ProjectToScreen(&base, camera, basePos);
            base.y -= 224.0f;
            base.y *= -1.0f;
            base.y -= 48.0f;
            if (screen.y < (base.y < screen.y ? screen.y : base.y)) {
                screen.y = base.y < screen.y ? screen.y : base.y;
                panel->unk3C->SetVisible(false);
            }
        }
    } else if (panel->unk1C != 0) {
        if (screen.y > 160.0f) {
            screen.y = 160.0f;
            ml::CVec3 base;
            CamMan_ProjectToScreen(&base, camera, basePos);
            base.y -= 224.0f;
            base.y *= -1.0f;
            base.y -= 16.0f;
            if (screen.y < (base.y < screen.y ? screen.y : base.y)) {
                screen.y = base.y < screen.y ? screen.y : base.y;
                panel->unk3C->SetVisible(false);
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
                panel->unk3C->SetVisible(false);
            }
        }
    }

    panel->layout1->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    if (panel->panelType != 0) {
        panel->layout2->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    }
    if (panel->panelType != 0) {
        unk74->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));
    }
}

// EneSt_UpdatePanelHighlight (us-801120c4): per-panel highlight update. Selects the
// highlight style by unk1E/unk1F/unk20/unk1D, loads the matching name text
// (or formats the actor2 sub-id with sprintf), refreshes the highlight-slot
// textures (EneSt_ScanSlotHighlight) and closes with the unk44 scale reset.
void CMenuEnemyState::EneSt_UpdatePanelHighlight(MenuEnemyPanel* panel) {
    panel->panelType = 0;
    cf::CfObject* obj =
        findObjectById(static_cast<int>(panel->actorId));
    if (obj == NULL) return;

    // Only the last-selected enemy gets the full highlight path. (Retail
    // reloads the panel/this pane fields at every site - no cached locals.)
    panel->unk3C->SetVisible(false);
    if (panel->unk1D != 0) {
        panel->obj1->SetVisible(true);
    }
    EneSt_HighlightPane(panel, panel->unk1C ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

    u32 targetId = Selector_GetInstance()->mPrimary.mResult;
    if (targetId != panel->actorId) {
        return;
    }
    cf::CfObject* lastObj = findObjectById(
        static_cast<int>(Selector_GetInstance()->mPrimary.mResult));
    if (lastObj == NULL) return;

    u32 sub74 = lastObj->getTargetId();
    panel->unk3C->SetVisible(true);
    panel->obj1->SetVisible(false);
    this->EneSt_HighlightPane(panel, HIGHLIGHT_TARGET);
    panel->panelType = 1;
    if (this->field7D4 != sub74) {
        this->field7D4 = sub74;
    }

    this->field7C->SetVisible(false);
    this->field80->SetVisible(false);
    this->field84->SetVisible(false);
    this->field88->SetVisible(false);

    if (panel->unk1E != 0 || panel->unk1F != 0) {
        this->field7C->SetVisible(true);
        if (panel->unk20 != 0) {
            char* npcName = BdatTouchStringCell("MNU_battle", "name", 8);
            LayoutSetTextBoxFmtValue(this->unk74, "txt_name_npc", npcName, 0);
        } else if (panel->unk1F != 0) {
            LayoutSetTextBoxFmtValue(this->unk74, "txt_name_npc",
                          static_cast<char*>(obj->CObjectParam_getParamPtr()),
                          0);
        } else {
            LayoutSetTextBoxFmtValue(this->unk74, "txt_name_npc",
                          GetBdatNameByNumId(static_cast<char*>(obj->CObjectParam_getParamPtr())),
                          0);
        }
    } else if (panel->unk1D != 0) {
        this->field80->SetVisible(true);
        cf::CfObjectActor* actor2 = (MapFx_ResolveOwner(obj));
        u32 special = 0;
        if ((obj->unk64 & (1 << 2)) != 0) {
            // int local so the 0x96b/0x9c9 compares emit signed cmpwi.
            int id = obj->unk8C_3;
            if ((u32)(id - 0x967) <= 1 || id == 0x96b || id == 0x9c9) {
                special = 1;
            }
        }
        // Retail compares the pane id with signed cmpw.
        // Real virtual calls - retail dispatches through r12.
        s32 a2id = static_cast<s32>(static_cast<u32>(
            actor2->CActorParam_getActorLevel()));
        if (special != 0) {
            LayoutSetTextBoxFmtValue(this->unk74, "txt_lv00",
                          BdatTouchStringCell("MNU_battle",
                                        "name", 7),
                          0);
        } else {
            char buf[4];
            sprintf(buf, "%03d", a2id);
            LayoutSetTextBoxText(this->unk74, "txt_lv00", buf, 0);
        }
        a2id = static_cast<s32>(static_cast<u32>(
            actor2->CActorParam_getActorLevel()));
        if (static_cast<s32>(panel->unk24) != a2id) {
            panel->unk24 = static_cast<u32>(
                actor2->CActorParam_getActorLevel());
            this->EneSt_RefreshNameColor(panel);
        }
        LayoutSetTextBoxFmtValue(this->unk74, "txt_name_enemmy",
                      const_cast<char*>(actor2->CActorParam_getActorName()),
                      0);
        PaneSetVtxColorByName(this->unk74, "txt_name_enemmy", 0xEDE7DAFF);
        this->EneSt_ScanSlotHighlight(actor2);

        cf::CfObjectEne* sub = getEffOwner__(obj);
        if (sub != NULL) {
            u8 v = BdatGetU8Direct(::cf::CfBdat::spCurBtlEneListFileData, "frame",
                                 sub->unk8C_3);
            // Retail clrlwi's the result - keep the u8 narrowing.
            switch (v) {
            case 1:
                this->field84->SetVisible(true);
                break;
            case 2:
                this->field88->SetVisible(true);
                break;
            }
        }

        u32 v1 = *actor2->CActorState::unk4->getStateData();
        u32 v2;
        if (testActorStatus(actor2, &v1, 0xa) != 0 ||
            (v2 = *actor2->CActorState::unk4->getStateData(),
             testActorStatus(actor2, &v2, 9) != 0)) {
            // Slot 164: MWCC prepends 2 dtor entries to the view vtable
            // (dispatch offset = n*4 + 8), so 0x298 == m164.
            cf::CActorParam_UnkStruct1* v298 = actor2->CActorParam_getBattleStats();
            if (v298->unk50 != NULL) {
                cf::CAttackParam* o50 = v298->unk50;
                if ((o50->unk78 & (1 << 30)) != 0) {
                    float rest = o50->unk7C;
                    if (0.0f == rest) {
                        LayoutSetTextBoxFmtValue(this->unk74, "txt_name_enemmy",
                                      reinterpret_cast<char*>(o50), 0);
                        PaneSetVtxColorByName(this->unk74, "txt_name_enemmy", 0xF52819FF);
                    }
                }
            }
        }
    }
    nw4r::lyt::Pane* v = panel->unk44;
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
    p = panel->layout1->GetRootPane()->FindPaneByName(
        "pic_pcbar", true);
    nw4r::lyt::Size sz = p->GetSize();
    sz.width = state->field7C8 * t;
    p->SetSize(sz);

    p = panel->layout1->GetRootPane()->FindPaneByName(
        "pic_enbar", true);
    sz.height = p->GetSize().height;
    sz.width = state->field7CC * t;
    p->SetSize(sz);

    p = panel->layout1->GetRootPane()->FindPaneByName(
        "pic_tgbar", true);
    sz.height = p->GetSize().height;
    sz.width = state->field7D0 * t;
    p->SetSize(sz);

    panel->layout1->Animate(0);
}

// EneSt_HighlightPane (us-8011272c): highlight one of the three enemy-indicator
// panes - two found by name off panel->layout1's root pane, the third is
// panel->unk44. `which` 0-3 selects which pane gets its +0xBB bit-0 set
// (the others are cleared); case 3 additionally plays a layout sound and
// nudges a scale vec3 on unk44. Called from EneSt_UpdateIndicator with which=3.
// (arg1 is not referenced by retail.)
void CMenuEnemyState::EneSt_HighlightPane(MenuEnemyPanel* panel, int which) {

    nw4r::lyt::Pane* f1 = panel->layout1->GetRootPane()->FindPaneByName("nul_pc", true);
    nw4r::lyt::Pane* f2 = panel->layout1->GetRootPane()->FindPaneByName("nul_enemmy", true);
    nw4r::lyt::Pane* f3 = panel->unk44;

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
        PaneSetVtxColorByName(panel->layout1, "pic_tgbar",
                      (panel->unk1C != 0) ? 0x0CD8FDFF : 0xFAF01EFF);
        if (panel->unk1C != 0) {
            nw4r::lyt::Pane* v = panel->unk44;
            nw4r::math::VEC3 tmp = v->GetTranslate();
            tmp.y = 0.0f;
            v->SetTranslate(tmp);
        } else if (panel->unk1D != 0 && panel->panelType == 0) {
            nw4r::lyt::Pane* v = panel->unk44;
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

    // Clear bit0 on all three indicator panes (two by name off layout1's
    // root pane, the third is the stored unk48 handle). paneE7 stays live:
    // it is re-highlighted below on the target path.
    nw4r::lyt::Pane* paneE7 =
        panel->layout1->GetRootPane()->FindPaneByName("pic_tgbar_f", true);
    paneE7->SetVisible(false);
    {
        nw4r::lyt::Pane* p = panel->layout1->GetRootPane()->FindPaneByName("pic_pic_death", true);
        p->SetVisible(false);
    }
    panel->unk48->SetVisible(false);

    cf::CVisionSub* bmRes = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (bmRes == NULL) {
        return;
    }

    // Target decision: status bit17 requires the persistent-flag panel,
    // otherwise the panel actor must be the battle manager's current target.
    // Written bit-clear-first so MWCC lays the compare path as fallthrough
    // and branches forward over it to the unk1C check (retail layout).
    if ((bmRes->field_824 & 0x20000) == 0) {
        cf::CfObject* cur =
            findObjectById(static_cast<int>(panel->actorId));
        if (cur == NULL) {
            return;
        }
        u32 targetId = bmRes->field_04;
        if (targetId == 0) {
            return;
        }
        cf::CfObject* tgt =
            findObjectById(static_cast<int>(targetId));
        if (tgt == NULL || cur != tgt) {
            return;
        }
    } else if (panel->unk1C == 0) {
        return;
    }

    state->EneSt_HighlightPane(panel, HIGHLIGHT_TARGET);
    paneE7->SetVisible(true);

    // Pane e7: width scaled by the hp-adjusted ratio, colour-picked sound.
    // The double damage adjustment is formed before the divisor test so the
    // fsubs pair sits between the compare and the branch (retail schedule).
    // hp-adjusted ratio: the double difference is formed before the tests.
    f32 hpDiff = v128 - static_cast<f32>(bmRes->getSummedInt());
    f32 ratio = 0.0f;
    if (v12c > 0.0f && hpDiff > 0.0f) {
        ratio = hpDiff / v12c;
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }
    }
    nw4r::lyt::Size size = paneE7->GetSize();
    size.width = state->field7D0 * ratio;
    paneE7->SetSize(size);
    PaneSetVtxColorByName(panel->layout1, "pic_tgbar_f",
                  (panel->unk1C != 0) ? 0x0CD8FDFF : 0xFAF01EFF);

    // Pane f3: only when either battle-status bit is set - re-highlight and
    // reset its y (x/z preserved through the temp).
    if (((bmRes->field_824 & 0x400) != 0) || ((bmRes->field_824 & 0x20000) != 0)) {
        nw4r::lyt::Pane* pp = panel->layout1->GetRootPane()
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
            panel->layout1->GetRootPane()->FindPaneByName("pic_tgbar", true);
        size.height = pp11d->GetSize().height;
        size.width = state->field7D0 * ratio2;
        pp11d->SetSize(size);
    }
    PaneSetVtxColorByName(panel->layout1, "pic_tgbar", 0xD81610FF);
}

// EneSt_RefreshNameColor (us-80112c4c): refresh the enemy-name colour pane. When the
// panel's actor is a "special" enemy (word64 bit 2 + actor id), force the
// highlight colour; otherwise pick the colour from the diff between the
// panel's unk24 and the player-target id. Then scan the enemy slot list for a
// matching id and light the unk40 pane.
void CMenuEnemyState::EneSt_RefreshNameColor(MenuEnemyPanel* panel) {
    if (panel->unk1D == 0) return;

    cf::CfObjectPc* pc = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    if (pc == NULL) return;
    // Retail keeps this value in r29 and later reuses the same register for
    // the unk24 difference (subf r29,r29,r0), so one variable serves both.
    s32 tgt = (s32)pc->CActorParam_getActorLevel();

    // Retail initialises the special flag (r28) before the actor lookup.
    s32 special = 0;
    cf::CfObject* obj =
        findObjectById(static_cast<int>(panel->actorId));
    if (obj != NULL && (obj->unk64 & (1 << 2)) != 0) {
        // Signed int id: retail uses cmpwi against 0x96b/0x9c9.
        int id = obj->unk8C_3;
        if ((u32)(id - 0x967) <= 1 || id == 0x96b || id == 0x9c9) {
            special = 1;
        }
    }

    if (special != 0) {
        nw4r::lyt::Pane* pane = panel->layout2->GetRootPane()->FindPaneByName(
            "pic_gr", true);
        PaneSetVtxColorPairs(pane, 0xFF5A3CFF, 0xFF5A3CFF);
        if (panel->panelType != 0) {
            // Retail hoists the second call's pane pointer (r28) ahead of the
            // first call's argument setup.
            nw4r::lyt::Pane* p90 = this->field90;
            PaneSetVtxColorPairs(this->field8C, 0xFF5A3CFF, 0xFF5A3C00);
            PaneSetVtxColorPairs(p90, 0xFF5A3CFF, 0xFF5A3C00);
        }
    } else {
        nw4r::lyt::Pane* pane = panel->layout2->GetRootPane()->FindPaneByName(
            "pic_gr", true);
        tgt = static_cast<s32>(panel->unk24) - tgt;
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
        if (panel->panelType != 0) {
            // Both pane pointers are common to every branch; retail hoists
            // both loads above the branch chain (calls would clobber them).
            nw4r::lyt::Pane* p8C = this->field8C;
            nw4r::lyt::Pane* p90 = this->field90;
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

    // Enemy slot list scan: light unk40 when a slot holds the same actor id.
    // (Retail reloads panel->unk40 for the clear and the set.)
    panel->unk40->SetVisible(false);
    u32 lastId = Selector_GetInstance()->mPrimary.mResult;
    cf::CfObject* lastObj =
        findObjectById(static_cast<int>(lastId));
    if (lastObj != NULL) {
        cf::CfObjectEne* sub = getEffOwner__(lastObj);
        if (sub != NULL) {
            cf::CfPartyInfo* list = lookupCA0By45C0(sub);
            if (list != NULL) {
                for (u32 i = 0; i < 0x10; i++) {
                    cf::CfObjectEne* e = static_cast<cf::CfObjectEne*>(
                        list->GetEnemySlotAt(static_cast<u8>(i)));
                    if (e != NULL && e != sub && e->field_0x74 == panel->actorId) {
                        // Retail clears bit 0 then sets it (rlwinm + ori).
                        panel->unk40->SetVisible(true);
                        break;
                    }
                }
            }
        }
    }
}

// EneSt_ScanSlotHighlight (us-80112fa4): enemy-slot highlight scan. When the highlight
// timer (field7D8) passes its threshold, reset it and scan the actor's slots
// (from field7DC+1, wrapping at 0x20) for a valid id, loading the matching
// texture and flagging field94. Then rebuild the 32-entry id table plus the
// 0x20 sentinel from actor2->unk1528 and scan field98 from field7E0+1
// (wrapping at 0x21) the same way.
void CMenuEnemyState::EneSt_ScanSlotHighlight(cf::CfObjectActor* actor2) {
    this->field7D8 += 1.0f;
    if (this->field7D8 > 60.0f) {
        this->field7D8 = 0.0f;
        u8 idx = (u8)(this->field7DC + 1);
        for (;;) {
            if (idx >= 0x20) {
                idx = 0;
            }
            nw4r::lyt::Pane* f94 = this->field94;
            f94->SetVisible(false);
            cf::CBattleStateEntry* res = actor2->CBattleState_getEventEntry(idx);
            if (res->unk30 != 0x800 && res->unk0C != 0 && res->unk0C != 0xF &&
                res->unk0C != 0x10 && res->unk0C != 0x12) {
                u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData,
                                       "icon", res->unk0C);
                if (id != 0) {
                    char* name = MakeTplNameSysFile(id);
                    nw4r::lyt::ArcResourceAccessor* accessor =
                        CUICfManager_getArcResourceAccessor();
                    TPLPalette* tex = static_cast<TPLPalette*>(accessor->GetResource(0x74696D67, name, 0));
                    if (tex != 0) {
                        f94->SetVisible(true);
                        PaneSetTexPalette(f94, tex);
                        this->field7DC = idx;
                        break;
                    }
                }
            }
            if ((s32)(u8)idx == (s32)this->field7DC) {
                break;
            }
            idx++;
        }

        {
            u16 arr16[0x21];
            for (u8 i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* res = actor2->CBattleState_fetchStatusEntry(i);
                arr16[i] = (res->unk30 == 0x800) ? 0 : res->unk0C;
            }
            arr16[0x20] = (u16)actor2->unk1528;

            u8 idx2 = (u8)(this->field7E0 + 1);
            for (;;) {
                if (idx2 >= 0x21) {
                    idx2 = 0;
                }
                nw4r::lyt::Pane* f98 = this->field98;
                f98->SetVisible(false);
                u16 v = arr16[idx2];
                if (v != 0) {
                    if (idx2 == 0x20) {
                        char* name = MakeTplNameSysFile(0x13d);
                        nw4r::lyt::ArcResourceAccessor* accessor =
                            CUICfManager_getArcResourceAccessor();
                        TPLPalette* tex = static_cast<TPLPalette*>(accessor->GetResource(0x74696D67, name, 0));
                        if (tex != 0) {
                            f98->SetVisible(true);
                            PaneSetTexPalette(f98, tex);
                            this->field7E0 = idx2;
                            break;
                        }
                    } else {
                        u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData,
                                               "icon", v);
                        if (id != 0) {
                            char* name = MakeTplNameSysFile(id);
                            nw4r::lyt::ArcResourceAccessor* accessor =
                                CUICfManager_getArcResourceAccessor();
                            TPLPalette* tex = static_cast<TPLPalette*>(accessor->GetResource(0x74696D67, name, 0));
                            if (tex != 0) {
                                f98->SetVisible(true);
                                PaneSetTexPalette(f98, tex);
                                this->field7E0 = idx2;
                                break;
                            }
                        }
                    }
                }
                if ((s32)(u8)idx2 == (s32)this->field7E0) {
                    break;
                }
                idx2++;
            }
        }
    }
}

// EneSt_RefreshMenu (us-8011328c): per-frame enemy-menu refresh driven by the
// last-selected actor id (Selector_GetInstance). The 24th panel (panels[23], aka
// panel at this+0x778) mirrors the current selection; when it is already
// visible and the selection changed, or when it is hidden, the previous
// matching panel entry is cleared and the panel is re-registered from the
// actor's flag bits, position, colour quads and actor2 slot/type textures
// (same core as EneSt_RegisterPanel, then the highlight-scan panes and the scan
// timer are reset).
void CMenuEnemyState::EneSt_RefreshMenu() {
    u32 lastId;
    MenuEnemyPanel* panel;
    panel = &this->panels[23];
    lastId = Selector_GetInstance()->mPrimary.mResult;

    if (panel->visible != 0) {
        // Already showing: clear and re-register when the selection changed.
        if (lastId == 0) {
            panel->visible = 0;
            this->field82C = lastId;
            playUISound(0x58);
            return;
        }
        if (this->field82C == lastId) return;

        panel->visible = 0;
        this->field82C = 0;
        cf::CfObject* obj =
            findObjectById(static_cast<int>(lastId));
        if (obj == NULL) return;
        this->field82C = lastId;

        // Mirror the actor's flag word bits onto the panel state bytes
        // (retail emits lwz+extrwi per bit).
                panel->unk1C = ((obj->unk64 >> 1) & 1);
        panel->unk1D = ((obj->unk64 >> 2) & 1);
        panel->unk1E = ((obj->unk64 >> 3) & 1);
        panel->unk1F = ((obj->unk64 >> 14) & 1);
        panel->unk20 = 0;
        panel->unk21 = 0;
        panel->unk22 = 0;
        if (panel->unk1F == 0) {
            panel->unk1F = ((obj->unk64 >> 15) & 1);
        }
        if (panel->unk1F == 0) {
            u8 fv = ((obj->unk64 >> 8) & 1);
            panel->unk1F = fv;
            panel->unk20 = fv;
        }
        if (panel->unk1F != 0 && panel->unk20 == 0 && obj != NULL) {
            switch (static_cast<cf::CfObjectPoint*>(obj)->mFlag91) {
            case cf::CfObjectPoint::CF_OBJECT_POINT_KIND_TARGET:
                panel->unk21 = 1;
                break;
            case cf::CfObjectPoint::CF_OBJECT_POINT_KIND_SYMBOL_MARK:
                panel->unk22 = 1;
                break;
            }
        }

        panel->actorId = lastId;
        panel->visible = 1;
        panel->animMarker = 0.0f;
        panel->drawLayout0Flag = 1;
        panel->unk24 = 0;
        panel->panelType = 1;

        ml::CMat34* sample = obj->CfObject_getPosSample(100);
        ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *obj->CfObject_getPosVector();
        ml::CVec3 posB = *obj->CfObject_getPosVector();
        EneSt_PositionPanel(panel, posA, posB);

        // The marker is tinted by what the target is.
        CColorS10 black = sEnemyColorQuad0;
        CColorS10 white = sEnemyColorQuad1;
        if (panel->unk1D != 0) {
            black = sEnemyColorQuad2;
            white = sEnemyColorQuad3;
        } else if (panel->unk1E != 0) {
            black = sEnemyColorQuad4;
            white = sEnemyColorQuad5;
        } else if (panel->unk1F != 0) {
            black = sEnemyColorQuad6;
            white = sEnemyColorQuad7;
        }
        PaneMatSetTevColors(panel->unk38, &black, &white);

        // Clear the highlight bits on the panel + shared panes.
        panel->obj2->SetVisible(false);
        panel->obj3->SetVisible(false);
        panel->unk3C->SetVisible(false);
        panel->unk40->SetVisible(false);
        panel->obj1->SetVisible(false);
        nw4r::lyt::Pane* markPane = this->field9C;
        markPane->SetVisible(false);
        this->fieldA0->SetVisible(false);

        if (panel->unk1F == 0) {
            cf::CfObjectActor* actor2 = (MapFx_ResolveOwner(obj));
            if (actor2 != NULL) {
                u32 v = *actor2->CActorState::unk4->getStateData();
                panel->drawLayout0Flag = static_cast<u8>(testActorStatus(actor2, &v, 0x802));

                panel->unk24 = actor2->CActorParam_getActorLevel();

                EneSt_HighlightPane(panel, panel->unk1C ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

                // Slot-type texture by the vt[0x258] value (1/2/3 -> name).
                TPLPalette* tex = NULL;
                switch (*actor2->CActorParam_getMarkKindPtr()) {
                case 1:
                    tex = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()
                              ->GetResource(0x74696D67, "mf80_tginf00_enmk00.tpl", 0));
                    break;
                case 2:
                    tex = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()
                              ->GetResource(0x74696D67, "mf80_tginf00_enmk01.tpl", 0));
                    break;
                case 3:
                    tex = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()
                              ->GetResource(0x74696D67, "mf80_tginf00_enmk02.tpl", 0));
                    break;
                }
                if (tex != NULL) {
                    PaneSetTexPalette(markPane, tex);
                    markPane->SetVisible(true);
                }

                nw4r::lyt::Pane* visiblePane = this->fieldA0;
                visiblePane->SetVisible(actor2->CActorParam_isMarkVisible());
            }
        }

        // Reset the highlight-scan panes and the scan timer.
        this->field94->SetVisible(false);
        this->field98->SetVisible(false);
        this->field7D8 = 60.0f;
        this->field7DC = 0;
        this->field7E0 = 0;
        playUISound(0x59);
    } else {
        // Hidden: clear the old matching panel entry, then re-register.
        if (lastId == 0) {
            panel->visible = 0;
            this->field82C = lastId;
            return;
        }
        if (this->field82C == lastId) return;

        for (u8 i = 0; i < 23; i++) {
            MenuEnemyPanel& other = this->panels[i];
            if (other.visible != 0 && other.actorId == lastId) {
                other.visible = 0;
                break;
            }
        }

        panel->visible = 0;
        this->field82C = 0;
        cf::CfObject* obj =
            findObjectById(static_cast<int>(lastId));
        if (obj == NULL) return;
        this->field82C = lastId;

        // Mirror the actor's flag word bits onto the panel state bytes.
                panel->unk1C = ((obj->unk64 >> 1) & 1);
        panel->unk1D = ((obj->unk64 >> 2) & 1);
        panel->unk1E = ((obj->unk64 >> 3) & 1);
        panel->unk1F = ((obj->unk64 >> 14) & 1);
        panel->unk20 = 0;
        if (panel->unk1F == 0) {
            panel->unk1F = ((obj->unk64 >> 15) & 1);
        }
        if (panel->unk1F == 0) {
            u8 fv = ((obj->unk64 >> 8) & 1);
            panel->unk1F = fv;
            panel->unk20 = fv;
        }

        panel->actorId = lastId;
        panel->visible = 1;
        panel->animMarker = 0.0f;
        panel->drawLayout0Flag = 1;
        panel->unk24 = 0;
        panel->panelType = 1;

        ml::CMat34* sample = obj->CfObject_getPosSample(100);
        ml::CVec3 posA = sample != nullptr ? sample->getTranslation() : *obj->CfObject_getPosVector();
        ml::CVec3 posB = *obj->CfObject_getPosVector();
        EneSt_PositionPanel(panel, posA, posB);

        // The marker is tinted by what the target is.
        CColorS10 black = sEnemyColorQuad0;
        CColorS10 white = sEnemyColorQuad1;
        if (panel->unk1D != 0) {
            black = sEnemyColorQuad2;
            white = sEnemyColorQuad3;
        } else if (panel->unk1E != 0) {
            black = sEnemyColorQuad4;
            white = sEnemyColorQuad5;
        } else if (panel->unk1F != 0) {
            black = sEnemyColorQuad6;
            white = sEnemyColorQuad7;
        }
        PaneMatSetTevColors(panel->unk38, &black, &white);

        // Clear the highlight bits on the panel + shared panes.
        panel->obj2->SetVisible(false);
        panel->obj3->SetVisible(false);
        panel->unk3C->SetVisible(false);
        panel->unk40->SetVisible(false);
        panel->obj1->SetVisible(false);
        nw4r::lyt::Pane* markPane = this->field9C;
        markPane->SetVisible(false);
        this->fieldA0->SetVisible(false);

        if (panel->unk1F == 0) {
            cf::CfObjectActor* actor2 = (MapFx_ResolveOwner(obj));
            if (actor2 != NULL) {
                u32 v2 = *actor2->CActorState::unk4->getStateData();
                panel->drawLayout0Flag = static_cast<u8>(testActorStatus(actor2, &v2, 0x802));

                panel->unk24 = actor2->CActorParam_getActorLevel();

                EneSt_HighlightPane(panel, panel->unk1C ? HIGHLIGHT_PC : HIGHLIGHT_ENEMY);

                // Slot-type texture by the vt[0x258] value (1/2/3 -> name).
                TPLPalette* tex2 = NULL;
                switch (*actor2->CActorParam_getMarkKindPtr()) {
                case 1:
                    tex2 = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()
                               ->GetResource(0x74696D67, "mf80_tginf00_enmk00.tpl", 0));
                    break;
                case 2:
                    tex2 = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()
                               ->GetResource(0x74696D67, "mf80_tginf00_enmk01.tpl", 0));
                    break;
                case 3:
                    tex2 = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()
                               ->GetResource(0x74696D67, "mf80_tginf00_enmk02.tpl", 0));
                    break;
                }
                if (tex2 != NULL) {
                    PaneSetTexPalette(markPane, tex2);
                    markPane->SetVisible(true);
                }

                nw4r::lyt::Pane* visiblePane = this->fieldA0;
                visiblePane->SetVisible(actor2->CActorParam_isMarkVisible());
            }
        }

        // Reset the highlight-scan panes and the scan timer.
        this->field94->SetVisible(false);
        this->field98->SetVisible(false);
        this->field7D8 = 60.0f;
        this->field7DC = 0;
        this->field7E0 = 0;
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
    nw4r::lyt::Pane* obj48 = panel->unk48;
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
            cf::CBattleStateEntry* res = actor2->CBattleState_getEventEntry(ii);
            // Retail reads the pattern byte after the id check (short-circuit)
            // and the texture index inside the load call.
            if (res->unk0C != 0 && res->unk0C == kinds[oi]) {
                nw4r::lyt::ArcResourceAccessor* accessor =
                    CUICfManager_getArcResourceAccessor();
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
        if (panel->panelType != 0) {
            v3.x = 94.0f;
            v3.y = 96.0f;
            v2.x = 1.0f;
            v2.y = 1.0f;
        } else {
            v2.x = 0.7f;
            v2.y = 0.7f;
            if (panel->unk1C != 0) {
                nw4r::lyt::Pane* p44 = panel->unk44;
                if (p44->IsVisible()) {
                    v3.x = 46.0f;
                    v3.y = 0.0f;
                } else {
                    v3.x = 37.0f;
                    v3.y = 0.0f;
                }
            } else if (panel->unk1D != 0) {
                nw4r::lyt::Pane* p44 = panel->unk44;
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
extern "C" bool func_801135C8() { return false; }
