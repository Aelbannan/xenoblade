// The cursors of the menus. Each class loads its own layout.

#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/MenuUtil.hpp"

const char* sCurPaneNameTable[4] = {
    "nul_curs06s", "nul_curs06l", "nul_curs07s", "nul_curs07l",
};

CBaseCur::CBaseCur(nw4r::lyt::ArcResourceAccessor* arcResAcc)
    : mArcResAcc(arcResAcc), mpLayout(nullptr), mpAnimLoop(nullptr), mpAnimOn(nullptr), mActive(0), mVisible(0) {
}

CBaseCur::~CBaseCur() {}

void CBaseCur::Update() {
    if (mpLayout == nullptr) {
        return;
    }
    switch (mActive) {
    case 0:
        advanceAnimTransform(mpAnimLoop, 1.0f);
        break;
    case 1:
        checkDeactivate();
        break;
    }
    mpLayout->Animate(0);
}

void CBaseCur::DrawLayout(nw4r::lyt::DrawInfo* drawInfo) {
    if (mpLayout == nullptr) return;
    if (mVisible == 0) return;
    drawLayout(mpLayout, drawInfo, 0, 1);
}

void CBaseCur::cleanup() {
    mVisible = 0;
    mpAnimLoop = nullptr;
    mpAnimOn = nullptr;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

void CBaseCur::setRootPaneTranslate(const nw4r::math::VEC3* trans) {
    mpLayout->GetRootPane()->SetTranslate(*trans);
}

void CBaseCur::SetVisible(u8 visible) {
    mVisible = visible;
}

// The cursor was confirmed.
void CBaseCur::SetActive() {
    mActive = 1;
    ActivateTail();
}

// Goes back to the loop when the animation of the choice has ended.
void CBaseCur::checkDeactivate() {
    if (advanceAnimTransform(mpAnimOn, 1.0f) != 0) {
        mActive = 0;
        DeactivateTail();
    }
}

// Goes back to the looping animation.
void CBaseCur::DeactivateTail() {
    mpLayout->UnbindAnimation(mpAnimOn);
    mpLayout->BindAnimation(mpAnimLoop);
    mpLayout->SetAnimationEnable(mpAnimLoop, true);
    mpAnimLoop->SetFrame(0.0f);
    mpLayout->Animate(0);
}

// Plays the animation of a confirmed choice.
void CBaseCur::ActivateTail() {
    mpLayout->UnbindAnimation(mpAnimLoop);
    mpLayout->BindAnimation(mpAnimOn);
    mpLayout->SetAnimationEnable(mpAnimOn, true);
    mpAnimOn->SetFrame(0.0f);
    mpLayout->Animate(0);
}

// Nothing of CCur08 is in the retail image but its three names in the strings of this file.
CCur08::CCur08(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur08::~CCur08() {}

void CCur08::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs08.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs08_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs08_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

CCur07::CCur07(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur07::~CCur07() {}

void CCur07::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs07.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs07_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs07_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

CCur09::CCur09(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur09::~CCur09() {}

void CCur09::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs09.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs09_roop.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// Places the two page arrows.
void CCur09::SetTwoPanes(nw4r::math::VEC3 rightPos, nw4r::math::VEC3 leftPos) {
    mpLayout->GetRootPane()->FindPaneByName("pic_pgarw_r", true)->SetTranslate(rightPos);
    mpLayout->GetRootPane()->FindPaneByName("pic_pgarw_l", true)->SetTranslate(leftPos);
}

CCur11::CCur11(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur11::~CCur11() {}

void CCur11::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs11.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs11_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs11_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// Shows or hides the two arrows.
void CCur11::ShowTwoPanes(bool visible) {
    if (mpLayout == nullptr) return;
    mpLayout->GetRootPane()->FindPaneByName("pic_arrow08_l00", true)->SetVisible(visible);
    mpLayout->GetRootPane()->FindPaneByName("pic_arrow08_r00", true)->SetVisible(visible);
}

CCur14::CCur14(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur14::~CCur14() {}

void CCur14::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs14.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs14_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs14_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

CCur15::CCur15(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur15::~CCur15() {}

void CCur15::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs15.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs15_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs15_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

CCur16::CCur16(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur16::~CCur16() {}

void CCur16::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs16.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs16_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs16_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// Nothing of CCur17 is in the retail image but its three names in the strings of this file.
CCur17::CCur17(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur17::~CCur17() {}

void CCur17::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs17.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs17_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs17_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

CCur18::CCur18(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur18::~CCur18() {}

void CCur18::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs18.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs18_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs18_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// Nothing of CCur21 is in the retail image but its three names in the strings of this file.
CCur21::CCur21(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur21::~CCur21() {}

void CCur21::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs21.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs21_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs21_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

CCur22::CCur22(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CCur22::~CCur22() {}

void CCur22::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs22.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs22_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs22_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// Shows the pane at `index` and hides the other three.
void CCur22::HighlightPane(u8 index) {
    for (u8 i = 0; i < 4; i++) {
        bool visible = false;
        if (i == index) {
            visible = true;
        }
        mpLayout->GetRootPane()->FindPaneByName(sCurPaneNameTable[i], true)->SetVisible(visible);
    }
}

// Moves one of the four panes, or with index 4 the whole cursor.
void CCur22::PlacePaneByIndex(const nw4r::math::VEC3* trans, u8 index) {
    if (index == 4) {
        mpLayout->GetRootPane()->SetTranslate(*trans);
    } else {
        mpLayout->GetRootPane()->FindPaneByName(sCurPaneNameTable[index], true)->SetTranslate(*trans);
    }
}

// Shows one of the four panes. The second argument is not used.
void CCur22::ShowPane(u8 index, u8) {
    if (index >= 4) return;
    mpLayout->GetRootPane()->FindPaneByName(sCurPaneNameTable[index], true)->SetVisible(true);
}

CSubCur::CSubCur(nw4r::lyt::ArcResourceAccessor* arcResAcc) : CBaseCur(arcResAcc) {}

CSubCur::~CSubCur() {}

void CSubCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf01_main22_subcursor.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf01_main22_subcursor_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf01_main22_subcursor_on.brlan");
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
bool CSubCur::BothSubPanesOn() {
    if (mpLayout == nullptr) return false;
    u32 isLeftOn = mpLayout->GetRootPane()->FindPaneByName("pic_arrow_l00", true)->IsVisible();
    u32 isRightOn = mpLayout->GetRootPane()->FindPaneByName("pic_arrow_r00", true)->IsVisible();
    return isLeftOn && isRightOn;
}

