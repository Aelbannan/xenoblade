// The cursors of the menus. Each class loads its own layout.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/CCur.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

const char* sCurPaneNameTable[4] = {
    "nul_curs06s", "nul_curs06l", "nul_curs07s", "nul_curs07l",
};

// CBaseCur constructor
CBaseCur::CBaseCur(nw4r::lyt::ArcResourceAccessor* arcResAcc) {
    mArcResAcc = arcResAcc;
    mpLayout = nullptr;
    mpAnimTrans0 = nullptr;
    mpAnimTrans1 = nullptr;
    mActive = 0;
    mVisible = 0;
}

CBaseCur::~CBaseCur() {}

// Per-frame cursor update.
void CBaseCur::Update() {
    if (mpLayout == nullptr) {
        return;
    }
    switch (mActive) {
    case 0:
        advanceAnimTransform(mpAnimTrans0, 1.0f);
        break;
    case 1:
        checkDeactivate();
        break;
    }
    mpLayout->Animate(0);
}

// CBaseCur::DrawLayout: draw cursor layout
void CBaseCur::DrawLayout(nw4r::lyt::DrawInfo* drawInfo) {
    if (mpLayout == nullptr) return;
    if (mVisible == 0) return;
    drawLayout(mpLayout, drawInfo, 0, 1);
}

// CBaseCur::cleanup: deinitialize cursor
void CBaseCur::cleanup() {
    mVisible = 0;
    mpAnimTrans0 = nullptr;
    mpAnimTrans1 = nullptr;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

// CBaseCur::setRootPaneTranslate: forward translation to root pane
void CBaseCur::setRootPaneTranslate(const nw4r::math::VEC3* trans) {
    mpLayout->GetRootPane()->SetTranslate(*trans);
}

// CBaseCur::SetVisible: set cursor visibility
void CBaseCur::SetVisible(u8 val) {
    mVisible = val;
}

// CBaseCur::SetActive: activate cursor
void CBaseCur::SetActive() {
    mActive = 1;
    ActivateTail();
}

// CBaseCur::checkDeactivate: check anim finish and deactivate
void CBaseCur::checkDeactivate() {
    if (advanceAnimTransform(mpAnimTrans1, 1.0f) != 0) {
        mActive = 0;
        DeactivateTail();
    }
}

// Goes back to the looping animation.
void CBaseCur::DeactivateTail() {
    mpLayout->UnbindAnimation(mpAnimTrans1);
    mpLayout->BindAnimation(mpAnimTrans0);
    mpLayout->SetAnimationEnable(mpAnimTrans0, true);
    mpAnimTrans0->SetFrame(0.0f);
    mpLayout->Animate(0);
}

// Plays the animation of a confirmed choice.
void CBaseCur::ActivateTail() {
    mpLayout->UnbindAnimation(mpAnimTrans0);
    mpLayout->BindAnimation(mpAnimTrans1);
    mpLayout->SetAnimationEnable(mpAnimTrans1, true);
    mpAnimTrans1->SetFrame(0.0f);
    mpLayout->Animate(0);
}

// Nothing of CCur08 is in the retail image but its three names in the strings of this file.
CCur08::CCur08(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur08::~CCur08() {}

void CCur08::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs08.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs08_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs08_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// CCur07 constructor
CCur07::CCur07(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

// CCur07 destructor
CCur07::~CCur07() {}

// CCur07::initLayout: load layout curs07 and two anim transforms
void CCur07::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs07.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs07_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs07_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// CCur09 constructor
CCur09::CCur09(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

// CCur09 destructor
CCur09::~CCur09() {}

// CCur09::initLayout: load layout curs09 and one anim transform
void CCur09::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs09.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs09_roop.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// Places the two page arrows.
void CCur09::SetTwoPanes(nw4r::math::VEC3 trans0, nw4r::math::VEC3 trans1) {
    mpLayout->GetRootPane()->FindPaneByName("pic_pgarw_r", true)->SetTranslate(trans0);
    mpLayout->GetRootPane()->FindPaneByName("pic_pgarw_l", true)->SetTranslate(trans1);
}

// CCur11 constructor
CCur11::CCur11(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

// CCur11 destructor
CCur11::~CCur11() {}

// CCur11::initLayout: load layout curs11 and two anim transforms
void CCur11::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs11.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs11_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs11_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// Shows or hides the two arrows.
void CCur11::ShowTwoPanes(bool visible) {
    if (mpLayout == nullptr) return;
    mpLayout->GetRootPane()->FindPaneByName("pic_arrow08_l00", true)->SetVisible(visible);
    mpLayout->GetRootPane()->FindPaneByName("pic_arrow08_r00", true)->SetVisible(visible);
}

// CCur14 constructor
CCur14::CCur14(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

// CCur14 destructor
CCur14::~CCur14() {}

// CCur14::initLayout: load layout curs14 and two anim transforms
void CCur14::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs14.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs14_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs14_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// CCur15 constructor
CCur15::CCur15(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

// CCur15 destructor
CCur15::~CCur15() {}

// CCur15::initLayout: load layout curs15 and two anim transforms
void CCur15::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs15.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs15_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs15_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// CCur16 constructor
CCur16::CCur16(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

// CCur16 destructor
CCur16::~CCur16() {}

// CCur16::initLayout: load layout curs16 and two anim transforms
void CCur16::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs16.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs16_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs16_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// Nothing of CCur17 is in the retail image but its three names in the strings of this file.
CCur17::CCur17(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur17::~CCur17() {}

void CCur17::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs17.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs17_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs17_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// CCur18 constructor
CCur18::CCur18(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

// CCur18 destructor
CCur18::~CCur18() {}

// CCur18::initLayout: load layout curs18 and two anim transforms
void CCur18::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs18.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs18_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs18_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// Nothing of CCur21 is in the retail image but its three names in the strings of this file.
CCur21::CCur21(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur21::~CCur21() {}

void CCur21::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs21.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs21_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs21_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// CCur22 constructor
CCur22::CCur22(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

// CCur22 destructor
CCur22::~CCur22() {}

// CCur22::initLayout: load layout curs22 and two anim transforms
void CCur22::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs22.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs22_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs22_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// CCur22::HighlightPane: show the pane at `index` and hide the other three
void CCur22::HighlightPane(u8 index) {
    for (u8 i = 0; i < 4; i++) {
        bool visible = false;
        if (i == index) {
            visible = true;
        }
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(sCurPaneNameTable[i], true);
        pane->SetVisible(visible);
    }
}

// Moves one of the four panes, or with index 4 the whole cursor.
void CCur22::PlacePaneByIndex(const nw4r::math::VEC3* trans, u8 index) {
    if (index == 4) {
        mpLayout->GetRootPane()->SetTranslate(*trans);
    } else {
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(sCurPaneNameTable[index], true);
        pane->SetTranslate(*trans);
    }
}

// Shows one of the four panes. The second argument is not used.
void CCur22::ShowPane(u8 index, u8) {
    if (index >= 4) return;
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(sCurPaneNameTable[index], true);
    pane->SetVisible(true);
}

// CSubCur constructor
CSubCur::CSubCur(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

// CSubCur destructor
CSubCur::~CSubCur() {}

// CSubCur::initLayout: load layout subcur and two anim transforms
void CSubCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf01_main22_subcursor.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf01_main22_subcursor_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf01_main22_subcursor_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// Shows or hides the two arrows.
void CSubCur::ShowTwoSubPanes(bool visible) {
    if (mpLayout == nullptr) return;
    mpLayout->GetRootPane()->FindPaneByName("pic_arrow_l00", true)->SetVisible(visible);
    mpLayout->GetRootPane()->FindPaneByName("pic_arrow_r00", true)->SetVisible(visible);
}

// Whether both arrows are shown.
int CSubCur::BothSubPanesOn() {
    if (mpLayout == nullptr) return 0;
    u32 result0 = mpLayout->GetRootPane()->FindPaneByName("pic_arrow_l00", true)->IsVisible();
    u32 result1 = mpLayout->GetRootPane()->FindPaneByName("pic_arrow_r00", true)->IsVisible();
    return (result0 != 0 && result1 != 0) ? 1 : 0;
}

