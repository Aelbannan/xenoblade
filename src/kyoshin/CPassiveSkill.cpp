
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CPassiveSkill.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "kyoshin/CTitle.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/lib.hpp"
#include "kyoshin/CKizunagram.hpp"
#include <nw4r/ut/ut_PackedFont.h>

#include "kyoshin/code_80135FDC_State.hpp"

#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/CUICfManager.hpp"

// The row of an affinity link in charSlots, by character and partner.
const u8 sPassiveSkillCharRows[8][8] = {
    { 0, 0, 5, 1, 2, 4, 3, 5 },
    { 0, 0, 5, 1, 2, 4, 3, 5 },
    { 0, 1, 0, 2, 3, 5, 4, 0 },
    { 0, 1, 5, 0, 2, 4, 3, 5 },
    { 0, 1, 5, 2, 0, 4, 3, 5 },
    { 0, 1, 5, 2, 3, 0, 4, 5 },
    { 0, 1, 5, 2, 3, 4, 0, 5 },
    { 0, 1, 0, 2, 3, 5, 4, 0 },
};

// Cursor constructor (visible=1, everything else 0).
UI::CPassiveSkillCur::CPassiveSkillCur(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mpLayout(0), mpAnimTrans0(0), mpAnimTrans1(0),
      mActive(0), mVisible(1), field_16(0) {}

UI::CPassiveSkillCur::~CPassiveSkillCur() {}

// Cursor layout init: create the layout from the shared arc resource accessor, bind
// the two animation transforms, then start with the second transform disabled and the
// first enabled before animating once.
void UI::CPassiveSkillCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs05.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf00_reg00_curs05_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf00_reg00_curs05_on.brlan");
    mpLayout->SetAnimationEnable(mpAnimTrans1, 0);
    mpLayout->SetAnimationEnable(mpAnimTrans0, 1);
    mpLayout->Animate(0);
}
// Steps the opening or the looping animation.
void UI::CPassiveSkillCur::stepAnim() {
    if (mpLayout == 0) {
        return;
    }
    switch (mActive) {
    case 0:
        advanceAnimTransform(mpAnimTrans0, 1.0f);
        break;
    case 1:
        finishOpenAnim();
        break;
    }
    mpLayout->Animate(0);
}
void UI::CPassiveSkillCur::releaseLayout() {
    UI::CPassiveSkillCur* obj = this;
    if (obj->mpLayout != 0) {
        delete obj->mpLayout;
        obj->mpLayout = 0;
    }
}

// Not in the retail image (nothing calls it, so the linker dropped it). Known from a 0.0f in the constant pool,
// from the state 1 that stepAnim handles and nothing sets, and from its counterpart CBaseCur::SetActive (CCur.cpp).
// name-guess.
void UI::CPassiveSkillCur::startOpenAnim() {
    mActive = 1;
    mpLayout->SetAnimationEnable(mpAnimTrans0, 0);
    mpLayout->SetAnimationEnable(mpAnimTrans1, 1);
    mpAnimTrans1->SetFrame(0.0f);
}

// Shows only the cursor frame with this number; 0xFF hides both.
void UI::CPassiveSkillCur::syncSlotPanes(u8 arg) {
    UI::CPassiveSkillCur* obj = this;
    const char* names[2] = {"nul_curs00", "nul_curs01"};
    for (u8 i = 0; i < 2; i++) {
        nw4r::lyt::Pane* pane =
            obj->mpLayout->GetRootPane()->FindPaneByName(names[i], true);
        pane->SetVisible(i == arg);
    }
}
// After the opening animation, hides the cursor and goes back to the loop.
void UI::CPassiveSkillCur::finishOpenAnim() {
    if (advanceAnimTransform(mpAnimTrans1, 1.0f) != 0) {
        mActive = 0;
        mVisible = 1;
        mpLayout->SetAnimationEnable(mpAnimTrans1, 0);
        mpLayout->SetAnimationEnable(mpAnimTrans0, 1);
        mpAnimTrans0->SetFrame(0.0f);
    }
}
// The two arrows beside the character: they loop, and one lights up when the character changes.
UI_PassiveSkillInit::UI_PassiveSkillInit(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mpLayout(0), mAnimLoop(0), mAnimOn(0), mArrowLeft(0), mArrowRight(0),
      mVisible(0), mIdle(1), mIsNext(0), mPhase(0) {}
// Creates the arrow layout and looks up its panes.
void UI_PassiveSkillInit::initLayout() {
    UI_PassiveSkillInit* obj = this;
    buildLayout(&obj->mpLayout, obj->mArcResAcc, "mf00_reg00_curs01.brlyt");
    bindLayoutAnimTransform(obj->mpLayout, &obj->mAnimLoop, obj->mArcResAcc, "mf00_reg00_curs01_roop.brlan");
    bindLayoutAnimTransform(obj->mpLayout, &obj->mAnimOn, obj->mArcResAcc, "mf00_reg00_curs01_on.brlan");
    obj->mpLayout->SetAnimationEnable(obj->mAnimOn, 0);
    obj->mpLayout->SetAnimationEnable(obj->mAnimLoop, 1);
    obj->mpLayout->Animate(0);
    nw4r::lyt::Pane* pane0 =
        obj->mpLayout->GetRootPane()->FindPaneByName("nul_00", true);
    pane0->SetVisible(false);
    obj->mArrowLeft =
        obj->mpLayout->GetRootPane()->FindPaneByName("pic_arrow01_l01", true);
    obj->mArrowRight =
        obj->mpLayout->GetRootPane()->FindPaneByName("pic_arrow01_r01", true);
    obj->mArrowLeft->SetVisible(false);
    obj->mArrowRight->SetVisible(false);
}
void UI_PassiveSkillInit::releaseLayout() {
    UI_PassiveSkillInit* obj = this;
    if (obj->mpLayout != 0) {
        delete obj->mpLayout;
        obj->mpLayout = 0;
    }
}

// Step the animation that runs in this phase.
void UI_PassiveSkillInit::step() {
    UI_PassiveSkillInit* init = this;
    if (init->mVisible == 0) {
        return;
    }
    switch (init->mPhase) {
    case 0:
        (init)->stepLoop();
        break;
    case 1:
        (init)->stepOn();
        break;
    }
    init->mpLayout->Animate(0);
}

// Lights the right arrow. mIsNext is tested right after it is set; the original has the dead branch.
void UI_PassiveSkillInit::startNext() {
    UI_PassiveSkillInit* obj = this;
    if (obj->mPhase == 1) {
        obj->mAnimOn->SetFrame(0.0f);
        obj->mIsNext = 1;
        if (obj->mIsNext == 1) {
            obj->mArrowRight->SetVisible(true);
        } else {
            obj->mArrowRight->SetVisible(false);
            return;
        }
    } else {
        obj->mIdle = 0;
        obj->mIsNext = 1;
    }
}

// Light the left arrow; the same dead branch as in startNext.
void UI_PassiveSkillInit::startPrev() {
    UI_PassiveSkillInit* obj = this;
    if (obj->mPhase == 1) {
        obj->mAnimOn->SetFrame(0.0f);
        obj->mIsNext = 0;
        if (obj->mIsNext != 0) {
            obj->mArrowLeft->SetVisible(false);
            return;
        }
        obj->mArrowLeft->SetVisible(true);
    } else {
        obj->mIdle = 0;
        obj->mIsNext = 0;
    }
}

// Phase 0: loop, until startPrev or startNext clears mIdle; then switch to "_on" and show the arrow.
void UI_PassiveSkillInit::stepLoop() {
    UI_PassiveSkillInit* obj = this;
    advanceAnimTransform(obj->mAnimLoop, 1.0f);
    if (obj->mIdle != 0) {
        return;
    }
    obj->mpLayout->SetAnimationEnable(obj->mAnimLoop, 0);
    obj->mpLayout->SetAnimationEnable(obj->mAnimOn, 1);
    obj->mAnimOn->SetFrame(0.0f);
    obj->mPhase = 1;
    if (obj->mIsNext != 0) {
        obj->mArrowRight->SetVisible(true);
    } else {
        obj->mArrowLeft->SetVisible(true);
    }
}

// Phase 1: at the end of "_on" go back to the loop and hide both arrows.
void UI_PassiveSkillInit::stepOn() {
    UI_PassiveSkillInit* obj = this;
    if (advanceAnimTransform(obj->mAnimOn, 1.0f) != 0) {
        obj->mpLayout->SetAnimationEnable(obj->mAnimOn, 0);
        obj->mpLayout->SetAnimationEnable(obj->mAnimLoop, 1);
        obj->mAnimLoop->SetFrame(0.0f);
        obj->mPhase = 0;
        obj->mIdle = 1;
        obj->mArrowLeft->SetVisible(false);
        obj->mArrowRight->SetVisible(false);
    }
}

// The arrow layout is created later, so its accessor is null here.
UI::CPassiveSkillInfo::CPassiveSkillInfo(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mpLayout(0), mAnimIn(0), mAnimInfoIn(0), mAnimChange(0),
      mState(UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_IDLE), mIdle(1), mInDone(1), mShowArrows(1), mChangeFrame(0.0f), mArrows(0) {}

UI::CPassiveSkillInfo::~CPassiveSkillInfo() {}

// Creates the info window and shows the name and face of the character. With one party member the change hints are
// hidden.
void UI::CPassiveSkillInfo::init() {
    buildLayout(&mpLayout,
                  mArcResAcc,
                  "mf20_skl02_inf.brlyt");
    bindLayoutAnimTransform(mpLayout,
                  &mAnimIn,
                  mArcResAcc,
                  "mf20_skl02_inf_in.brlan");
    bindLayoutAnimTransform(mpLayout,
                  &mAnimInfoIn,
                  mArcResAcc,
                  "mf20_skl02_inf_info_in.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimChange,
                  mArcResAcc,
                  "mf20_skl02_inf_change.brlan");
    // Bind the font handle into the layout's root pane.
    nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
    IDeviceFontInfo* font = CDeviceFont::getFontInfo(1);
    ApplyFontToTxtPanes(rootPane, font->getFont());
    nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
    if (battleFont02 != 0) {
        setLayoutTextBoxFont(mpLayout, "txt_value01", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value02", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value02_01", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value03", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value04", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value05", battleFont02);
    }
    mpLayout->SetAnimationEnable(
        mAnimInfoIn, 0);
    mpLayout->SetAnimationEnable(mAnimChange, 0);
    mpLayout->SetAnimationEnable(
        mAnimIn, 1);
    mpLayout->Animate(0);
    mpLayout->UnbindAllAnimation();
    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp06",
                  "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp07",
                  "", 0);
    mArrows = UI_PassiveSkillInit(mArcResAcc);
    mArrows.initLayout();
    bool flag = false;
    u32 isZero = (getGameFlag(FLAG_TUTORIAL + 0x33) == 0);
    if (isZero) {
        // flag stays 0
    } else {
        u8 tmp = 0;
        if (getGameFlag(FLAG_GAME_CLEAR) != 0 && getGameFlag(FLAG_SCENARIO) < 0x38) {
            tmp = 1;
        }
        if (tmp == 0) {
            flag = true;
        }
    }
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(
        "nul_sort", true);
    pane->SetVisible(flag);
    char* text = BdatTouchStringCell("MNU_kyeassign", "help", 0x87);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", text, 0);
    const char* sel = cf::CfGameManager::isClassicController(-1) != 0
                          ? "fileID_2"
                          : "fileID_1";
    u16 msgId = BdatGetU16ByTableKey("MNU_kyeassign", sel, 0x87);
    char* texName = MakeTplNameSysFile(msgId);
    TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, 0));
    if (res != 0) {
        PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", res);
        TPLHeader* header = res->descriptorArray->textureHeader;
        u16 width = header->width;
        u16 height = header->height;
        nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName(
            "pic_soatbtn", true);
        if (pane2 != 0) {
            nw4r::lyt::Size out(width, height);
            pane2->SetSize(out);
        }
    }
    if (getPartyCount() <= 1) {
        nw4r::lyt::Pane* paneA = mpLayout->GetRootPane()->FindPaneByName(
            "pic_pcbs01", true);
        paneA->SetVisible(false);
        nw4r::lyt::Pane* paneB = mpLayout->GetRootPane()->FindPaneByName(
            "pic_pcbs02", true);
        paneB->SetVisible(false);
    }
}

// Steps the state of the window and its animations.
void UI::CPassiveSkillInfo::dispatch() {
    UI::CPassiveSkillInfo* info = this;
    if (info->mpLayout == 0) {
        return;
    }
    switch (info->mState) {
    case UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_OPEN_START:
        info->stepToState2();
        break;
    case UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_OPEN_ANIM:
        info->stepToState3B();
        break;
    case UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_CLOSE_START:
        info->stepToState5();
        break;
    case UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_CLOSE_ANIM:
        info->stepToState0();
        break;
    case UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_ADVANCE:
        info->stepToState3();
        break;
    case UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_REWIND:
        info->stepToState3Alt();
        break;
    }
    info->mpLayout->Animate(0);
    info->mArrows.step();
}

// Draws the window, and the arrows when they are shown.
void UI::CPassiveSkillInfo::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mpLayout == 0) {
        return;
    }
    drawLayout(mpLayout, drawInfo, 0, 1);
    if (mShowArrows == 0) {
        return;
    }
    if (mArrows.mVisible == 0) {
        return;
    }
    drawLayout(mArrows.mpLayout, drawInfo, 0, 1);
}

void UI::CPassiveSkillInfo::releaseBoth() {
    UI::CPassiveSkillInfo* obj = this;
    if (obj->mpLayout != 0) {
        delete obj->mpLayout;
        obj->mpLayout = 0;
    }
    (obj->mArrows).releaseLayout();
}

// Starts the opening animation.
void UI::CPassiveSkillInfo::bindAnim0() {
    UI::CPassiveSkillInfo* obj = this;
    obj->mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_OPEN_START;
    obj->mIdle = 0;
    obj->mInDone = 0;
    obj->mpLayout->BindAnimation(obj->mAnimIn);
    obj->mpLayout->SetAnimationEnable(obj->mAnimIn, 1);
}

// Starts the closing animation.
void UI::CPassiveSkillInfo::bindAnim1() {
    UI::CPassiveSkillInfo* obj = this;
    obj->mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_CLOSE_START;
    obj->mIdle = 0;
    obj->mInDone = 0;
    obj->mpLayout->BindAnimation(obj->mAnimInfoIn);
    obj->mpLayout->SetAnimationEnable(obj->mAnimInfoIn, 1);
}

// Starts the change animation.
void UI::CPassiveSkillInfo::bindState6() {
    UI::CPassiveSkillInfo* obj = this;
    obj->mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_ADVANCE;
    obj->mIdle = 0;
    obj->mpLayout->BindAnimation(obj->mAnimChange);
    obj->mpLayout->SetAnimationEnable(obj->mAnimChange, 1);
}

// Cursor step: same as CPassiveSkillStep_bindState6 but with state 7.
void UI::CPassiveSkillInfo::bindState7() {
    UI::CPassiveSkillInfo* obj = this;
    obj->mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_REWIND;
    obj->mIdle = 0;
    obj->mpLayout->BindAnimation(obj->mAnimChange);
    obj->mpLayout->SetAnimationEnable(obj->mAnimChange, 1);
}

// Shows the faces of the previous and the next party member.
void UI::CPassiveSkillInfo::setNameTex(u8 id1, u8 id2) {
    if (id1 == 0 || id2 == 0) {
        return;
    }
    BdatHeader* table = ::cf::CfBdat::spBtlPcListFileData;
    u16 v1 = BdatGetU16Direct(table, "tag_icon", id1);
    u16 v2 = BdatGetU16Direct(table, "tag_icon", id2);
    char* texName1 = MakeTplNameSysFile(v1);
    TPLPalette* res1 = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName1, 0));
    if (res1 != 0) {
        PaneSetTexPaletteByName(mpLayout, "pic_face02", res1);
    }
    char* texName2 = MakeTplNameSysFile(v2);
    TPLPalette* res2 = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName2, 0));
    if (res2 != 0) {
        PaneSetTexPaletteByName(mpLayout, "pic_face01", res2);
    }
}

// Fills the detail panes for the selected cell: 0 = link slot, 1 = own skill tree, 2 = tree of the character being
// linked (SP of spId), 3 = another character's skill (row = skill id, 0 = none; col = not learned yet; spId = affinity).
void UI::CPassiveSkillInfo::refreshSkillCell(u8 state, u8 id, u8 row, u8 col, u8 spId) {
    switch (state) {
    case 0: {
        char buf[0x20];
        u8 idx = (u8)(row + (id - 1) * 5 + 1);
        char* text = BdatGetPtrDirect(gpPassiveSkillCharBdat, "name", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", text, 0);
        text = BdatGetPtrDirect(gpPassiveSkillCharBdat, "help", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", text, 0);
        text = BdatTouchStringCell("MNU_passive", "name", PASSIVE_MSG_TYPE_1);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", text, 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", 0);
        u8 v1 = BdatGetU8Direct(gpPassiveSkillValueBdat, "skill", idx);
        text = BdatGetPtrDirect(gpPassiveSkillEffectBdat, "name", v1);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", text, 0);
        u8 v2 = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", v1);
        CPcKizunaSlot* rec = &cf::CtrlObjectParamWork::getCharEntry(id)->mStatusTable.linkSlots[row];
        u8 found = 1;
        for (u8 i = 1; i <= 5; i++) {
            if (rec->entries[i].word == 0) {
                sprintf(buf, "val%d", i);
                u8 v3 = BdatGetU8Direct(gpPassiveSkillValueBdat, buf, idx);
                if (v3 != 0 && rec->entries[i].word != 0xe && rec->entries[i].word != 0x4b &&
                    rec->entries[i].word != 0xa5 && rec->entries[i].word != 0xc8) {
                    char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", t12, 0);
                    char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
                    if (v2 == 1) {
                        sprintf(buf, "%d", v3);
                    } else {
                        sprintf(buf, "%d%s", v3, t6);
                    }
                    LayoutSetTextBoxText(mpLayout, "txt_value04", buf, 0);
                } else {
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", 0);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", 0);
                }
                found = 0;
                break;
            }
        }
        if (found != 0) {
            u8 v3 = BdatGetU8Direct(gpPassiveSkillValueBdat, "val6", idx);
            if (v3 != 0) {
                char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", t12, 0);
                char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
                if (v2 == 1) {
                    sprintf(buf, "%d", v3);
                } else {
                    sprintf(buf, "%d%s", v3, t6);
                }
                LayoutSetTextBoxText(mpLayout, "txt_value04", buf, 0);
            } else {
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", 0);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", 0);
            }
        }
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", 0);
        refreshSP(id);
        setCellMessage(0, row, col);
        break;
    }
    case 1: {
        char buf[0x20];
        u8 idx = (u8)(1 + col + row * 5 + (id - 1) * 25);
        char* text = BdatGetPtrDirect(gpPassiveSkillBdat, "name", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", text, 0);
        text = BdatGetPtrDirect(gpPassiveSkillHelpBdat, "help", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", text, 0);
        u8 v0 = BdatGetU8Direct(gpPassiveSkillHelpBdat, "type", idx);
        char* tSel = BdatTouchStringCell("MNU_passive", "name", v0 == 1 ? PASSIVE_MSG_TYPE_1 : PASSIVE_MSG_TYPE_OTHER);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", tSel, 0);
        u8 v1 = BdatGetU8Direct(gpPassiveSkillBdat, "val2", idx);
        char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
        if (v1 == 0) {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", 0);
        } else {
            sprintf(buf, "%d%s", v1, t6);
            LayoutSetTextBoxText(mpLayout, "txt_value03", buf, 0);
        }
        u8 v2 = BdatGetU8Direct(gpPassiveSkillBdat, "skill", idx);
        text = BdatGetPtrDirect(gpPassiveSkillEffectBdat, "name", v2);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", text, 0);
        u8 v3 = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", v2);
        u8 v4 = BdatGetU8Direct(gpPassiveSkillBdat, "val1", idx);
        if (v4 != 0 && idx != 0xe && idx != 0x4b && idx != 0xa5 && idx != 0xc8) {
            char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", t12, 0);
            t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
            if (v3 == 1) {
                sprintf(buf, "%d", v4);
            } else {
                sprintf(buf, "%d%s", v4, t6);
            }
            LayoutSetTextBoxText(mpLayout, "txt_value04", buf, 0);
        } else {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", 0);
        }
        u8 v5 = BdatGetU8Direct(gpPassiveSkillBdat, "time", idx);
        if (v5 != 0) {
            char* t13 = BdatTouchStringCell("MNU_passive", "name", 0x13);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", t13, 0);
            char* t5 = BdatTouchStringCell("MNU_passive", "name", 0x5);
            sprintf(buf, "%d%s", v5, t5);
            LayoutSetTextBoxText(mpLayout, "txt_value05", buf, 0);
        } else {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", 0);
        }
        refreshSP(id);
        setCellMessage(id, row, col);
        break;
    }
    case 2: {
        char buf[0x20];
        u8 idx = (u8)(1 + col + row * 5 + (id - 1) * 25);
        char* text = BdatGetPtrDirect(gpPassiveSkillBdat, "name", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", text, 0);
        text = BdatGetPtrDirect(gpPassiveSkillHelpBdat, "help", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", text, 0);
        u8 v0 = BdatGetU8Direct(gpPassiveSkillHelpBdat, "type", idx);
        char* tSel = BdatTouchStringCell("MNU_passive", "name", v0 == 1 ? PASSIVE_MSG_TYPE_1 : PASSIVE_MSG_TYPE_OTHER);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", tSel, 0);
        u8 v1 = BdatGetU8Direct(gpPassiveSkillBdat, "val2", idx);
        char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
        if (v1 == 0) {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", 0);
        } else {
            sprintf(buf, "%d%s", v1, t6);
            LayoutSetTextBoxText(mpLayout, "txt_value03", buf, 0);
        }
        u8 v2 = BdatGetU8Direct(gpPassiveSkillBdat, "skill", idx);
        text = BdatGetPtrDirect(gpPassiveSkillEffectBdat, "name", v2);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", text, 0);
        u8 v3 = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", v2);
        u8 v4 = BdatGetU8Direct(gpPassiveSkillBdat, "val1", idx);
        if (v4 != 0 && idx != 0xe && idx != 0x4b && idx != 0xa5 && idx != 0xc8) {
            char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", t12, 0);
            t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
            if (v3 == 1) {
                sprintf(buf, "%d", v4);
            } else {
                sprintf(buf, "%d%s", v4, t6);
            }
            LayoutSetTextBoxText(mpLayout, "txt_value04", buf, 0);
        } else {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", 0);
        }
        u8 v5 = BdatGetU8Direct(gpPassiveSkillBdat, "time", idx);
        if (v5 != 0) {
            char* t13 = BdatTouchStringCell("MNU_passive", "name", 0x13);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", t13, 0);
            char* t5 = BdatTouchStringCell("MNU_passive", "name", 0x5);
            sprintf(buf, "%d%s", v5, t5);
            LayoutSetTextBoxText(mpLayout, "txt_value05", buf, 0);
        } else {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", 0);
        }
        refreshSP(spId);
        linearizeGridSlot(id, row, col);
        break;
    }
    case 3: {
        char buf[0x20];
        if (col != 0) {
            char* t19 = BdatTouchStringCell("MNU_passive", "name", 0x19);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", t19, 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", t19, 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", t19, 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", t19, 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", 0);
            char* t18 = BdatTouchStringCell("MNU_passive", "name", 0x18);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp07", t18, 0);
            TPLPalette* res = 0;
            switch (spId) {
            case 0: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_e00.tpl", 0)); break;
            case 1: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_d00.tpl", 0)); break;
            case 2: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_c00.tpl", 0)); break;
            case 3: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_b00.tpl", 0)); break;
            case 4: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_a00.tpl", 0)); break;
            }
            if (res != 0) {
                PaneSetTexPaletteByName(mpLayout, "pic_kizicon", res);
                mpLayout->GetRootPane()->FindPaneByName("pic_kizicon", true)->SetVisible(true);
            }
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp06", "", 0);
        } else {
            if (row != 0) {
                char* text = BdatGetPtrDirect(gpPassiveSkillBdat, "name", row);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", text, 0);
                text = BdatGetPtrDirect(gpPassiveSkillHelpBdat, "help", row);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", text, 0);
                u8 v0 = BdatGetU8Direct(gpPassiveSkillHelpBdat, "type", row);
                char* tSel = BdatTouchStringCell("MNU_passive", "name", v0 == 1 ? PASSIVE_MSG_TYPE_1 : PASSIVE_MSG_TYPE_OTHER);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", tSel, 0);
                u8 v1 = BdatGetU8Direct(gpPassiveSkillBdat, "val2", row);
                char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
                if (v1 == 0) {
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", 0);
                } else {
                    sprintf(buf, "%d%s", v1, t6);
                    LayoutSetTextBoxText(mpLayout, "txt_value03", buf, 0);
                }
                u8 v2 = BdatGetU8Direct(gpPassiveSkillBdat, "skill", row);
                text = BdatGetPtrDirect(gpPassiveSkillEffectBdat, "name", v2);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", text, 0);
                u8 v3 = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", v2);
                u8 v4 = BdatGetU8Direct(gpPassiveSkillBdat, "val1", row);
                if (v4 != 0 && row != 0xe && row != 0x4b && row != 0xa5 && row != 0xc8) {
                    char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", t12, 0);
                    t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
                    if (v3 == 1) {
                        sprintf(buf, "%d", v4);
                    } else {
                        sprintf(buf, "%d%s", v4, t6);
                    }
                    LayoutSetTextBoxText(mpLayout, "txt_value04", buf, 0);
                } else {
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", 0);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", 0);
                }
                u8 v5 = BdatGetU8Direct(gpPassiveSkillBdat, "time", row);
                if (v5 != 0) {
                    char* t13 = BdatTouchStringCell("MNU_passive", "name", 0x13);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", t13, 0);
                    char* t5 = BdatTouchStringCell("MNU_passive", "name", 0x5);
                    sprintf(buf, "%d%s", v5, t5);
                    LayoutSetTextBoxText(mpLayout, "txt_value05", buf, 0);
                } else {
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", 0);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", 0);
                }
                char* t16 = BdatTouchStringCell("MNU_passive", "name", 0x16);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp06", t16, 0);
            } else {
                char* t19 = BdatTouchStringCell("MNU_passive", "name", 0x19);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", t19, 0);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", t19, 0);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", t19, 0);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", 0);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", t19, 0);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", 0);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", 0);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", 0);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", 0);
                char* t17 = BdatTouchStringCell("MNU_passive", "name", 0x17);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp06", t17, 0);
            }
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp07", "", 0);
            mpLayout->GetRootPane()->FindPaneByName("pic_kizicon", true)->SetVisible(false);
        }
        refreshSP(id);
        setSlotNamePanes(row);
        break;
    }
    }
}

// Swaps the sort hint and the other button hint, and shows or hides the arrows.
void UI::CPassiveSkillInfo::toggleNamePanes() {
    nw4r::lyt::Pane* pane0 =
        mpLayout->GetRootPane()->FindPaneByName("nul_sort", true);
    nw4r::lyt::Pane* pane1 =
        mpLayout->GetRootPane()->FindPaneByName("nul_chsele", true);
    pane0->SetVisible(!pane0->IsVisible());
    pane1->SetVisible(!pane1->IsVisible());
    mShowArrows = (u8)((mShowArrows ^ 1) != 0);
}

// Shows the sort hint, message 135 of the key help.
void UI::CPassiveSkillInfo::setNameMsg135() {
    UI::CPassiveSkillInfo* obj = this;
    char* text = BdatTouchStringCell("MNU_kyeassign", "help", 135);
    LayoutSetTextBoxFmtValue(obj->mpLayout, "txt_soat01", text, 0);
}

// Set the cursor's skill-name pane text using message 136 from the shared string table
// (variant of CPassiveSkillCur_setNameMsg135's 135 lookup).
void UI::CPassiveSkillInfo::setNameMsg136() {
    UI::CPassiveSkillInfo* obj = this;
    char* text = BdatTouchStringCell("MNU_kyeassign", "help", 0x88);
    LayoutSetTextBoxFmtValue(obj->mpLayout, "txt_soat01", text, 0);
}

// Moves the arrows; the position is passed by value.
void UI::CPassiveSkillInfo::setRootPos(nw4r::math::VEC3 pos) {
    UI::CPassiveSkillInfo* obj = this;
    nw4r::math::VEC3 local = pos;
    obj->mArrows.mpLayout->GetRootPane()->SetTranslate(local);
}

// When the opening animation has ended, goes to the loop.
void UI::CPassiveSkillInfo::stepToState2() {
    UI::CPassiveSkillInfo* obj = this;
    if (advanceAnimTransform(obj->mAnimIn, 1.0f) != 0) {
        obj->mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_OPEN_ANIM;
        obj->mInDone = 1;
        obj->mpLayout->Animate(0);
        obj->mpLayout->UnbindAnimation(obj->mAnimIn);
        obj->mpLayout->BindAnimation(obj->mAnimInfoIn);
        obj->mpLayout->SetAnimationEnable(obj->mAnimInfoIn, 1);
    }
}

// Cursor step: when the second anim transform's frame check succeeds, set the
// step state to 3, advance the layout animation, and unbind the transform.
void UI::CPassiveSkillInfo::stepToState3B() {
    UI::CPassiveSkillInfo* obj = this;
    if (advanceAnimTransform(obj->mAnimInfoIn, 1.0f) != 0) {
        obj->mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_OPENED;
        obj->mIdle = 1;
        obj->mpLayout->Animate(0);
        obj->mpLayout->UnbindAnimation(obj->mAnimInfoIn);
    }
}

// When the closing animation has ended, the window is closed.
void UI::CPassiveSkillInfo::stepToState5() {
    UI::CPassiveSkillInfo* obj = this;
    if (AnimRewindFrame(obj->mAnimInfoIn, 1.0f) != 0) {
        obj->mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_CLOSE_ANIM;
        obj->mInDone = 1;
        obj->mpLayout->Animate(0);
        obj->mpLayout->UnbindAnimation(obj->mAnimInfoIn);
        obj->mpLayout->BindAnimation(obj->mAnimIn);
        obj->mpLayout->SetAnimationEnable(obj->mAnimIn, 1);
    }
}

// Cursor step: when the first anim transform's frame check succeeds, set the
// step state to 0, advance the layout animation, and unbind the transform.
void UI::CPassiveSkillInfo::stepToState0() {
    UI::CPassiveSkillInfo* obj = this;
    if (AnimRewindFrame(obj->mAnimIn, 1.0f) != 0) {
        obj->mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_IDLE;
        obj->mIdle = 1;
        obj->mpLayout->Animate(0);
        obj->mpLayout->UnbindAnimation(obj->mAnimIn);
    }
}

// Runs the change animation and keeps its frame, since the line refreshes its panes at certain frames.
void UI::CPassiveSkillInfo::stepToState3() {
    if (advanceAnimTransform(mAnimChange, 1.0f) != 0) {
        mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_OPENED;
        mIdle = 1;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimChange);
    }
    mChangeFrame = mAnimChange->GetFrame();
}

// The same as stepToState3, with the animation running backwards.
void UI::CPassiveSkillInfo::stepToState3Alt() {
    if (AnimRewindFrame(mAnimChange, 1.0f) != 0) {
        mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_OPENED;
        mIdle = 1;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimChange);
    }
    mChangeFrame = mAnimChange->GetFrame();
}

// Shows the free and the total link points: every linked skill costs its point_SP.
void UI::CPassiveSkillInfo::refreshSP(int id) {
    // Declared before the loop: declared after it the registers differ.
    u32 total;
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry((u8)id)->mStatusTable;
    CPcKizunaSlot* rec;
    u32 sum = 0;
    for (u8 row = 0; row < 6; row++) {
        rec = &charSkills->charSlots[row];
        for (u8 slot = 1; slot <= 5; slot++) {
            if (rec->entries[slot].word != 0) {
                sum += BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", rec->entries[slot].word);
            }
        }
    }
    total = charSkills->mLinkPoints;
    char* text = BdatTouchStringCell("MNU_passive", "name", 4);
    char buf[0x1C];
    sprintf(buf, "%d%s%d", total - sum, text, total);
    LayoutSetTextBoxText(mpLayout, "txt_value01", buf, 0);
    char* text2 = BdatTouchStringCell("MNU_passive", "name", 0x10);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_unt01", text2, 0);
    char* text3 = BdatTouchStringCell("MNU_passive", "name", 0xf);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_hd01", text3, 0);
}

// Shows the skill points of the row and the cost of the cell. Without a character, or for a learned cell, both are
// the placeholder message 0x19.
void UI::CPassiveSkillInfo::setCellMessage(u8 charId, u8 row, u8 slot) {
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(charId)->mStatusTable;
    CPcKizunaSlot* rec = &charSkills->linkSlots[row];
    if (rec->entries[slot + 1].word != 0 || charId == 0) {
        char* msg4 = BdatTouchStringCell("MNU_passive", "name", 4);
        char* msgE = BdatTouchStringCell("MNU_passive", "name", 0xe);
        char* msg19 = BdatTouchStringCell("MNU_passive", "name", 0x19);
        char errBuf[0x28];
        sprintf(errBuf, "%s%s%s%s", msg19, msg4, msg19, msgE);
        LayoutSetTextBoxText(mpLayout, "txt_value02", errBuf, 0);
    } else {
        u8 result = BdatGetU8Direct(gpPassiveSkillBdat, "point_PP", (u8)(1 + (slot + row * 5) + (charId - 1) * 25));
        u16 v100 = (u16)(result * 100);
        u16 cost = 0;
        if (slot == 0) {
            cost = (u16)charSkills->mRowSp[(u8)row];
        } else if (rec->entries[(u8)slot].word != 0) {
            cost = (u16)charSkills->mRowSp[(u8)row];
        }
        char* msg4 = BdatTouchStringCell("MNU_passive", "name", 4);
        char* msgE = BdatTouchStringCell("MNU_passive", "name", 0xe);
        char buf[0x20];
        sprintf(buf, "%d%s%d%s", cost, msg4, v100, msgE);
        LayoutSetTextBoxText(mpLayout, "txt_value02", buf, 0);
    }
    char* msgD = BdatTouchStringCell("MNU_passive", "name", 0xd);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_hd02", msgD, 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02_01", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_unt02", "", 0);
}

// Shows the link cost of the cell of the 5x5 tree.
void UI::CPassiveSkillInfo::linearizeGridSlot(u8 row, u8 col, u8 slot) {
    return setSlotNamePanes((u8)(1 + slot + col * 5 + (row - 1) * 25));
}

// Shows the link cost of a skill, or the placeholder message 0x19 when it has none.
void UI::CPassiveSkillInfo::setSlotNamePanes(u8 index) {
    char* text = BdatTouchStringCell("MNU_passive", "name", 0x11);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_hd02", text, 0);
    u16 id = BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", index);
    if (id == 0) {
        char* text2 = BdatTouchStringCell("MNU_passive", "name", 0x19);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value02_01", text2, 0);
    } else {
        setLayoutTextBoxNumber(mpLayout, "txt_value02_01", id);
    }
    char* text3 = BdatTouchStringCell("MNU_passive", "name", 0x10);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_unt02", text3, 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", "", 0);
}

// All layouts are created later, by rebuildLayouts.
UI::CPassiveSkillLine::CPassiveSkillLine(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mSelfLayout(0), mSelfAnimIn(0), mSelfAnimFadeOut(0), mSelfAnimLoop(0), mFriendLayout(0), mFriendAnimFadeIn(0),
      mState(UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_IDLE), mIdle(1), mFriendCount(0), mPartyIndex(0), mFriendId(0), mSelfRow(0),
      mSelfSlot(0), mFriendRow(0), mFriendSlot(0), mHasSelfCat04(0), mHasSelfCat05(0), mLinkRow(0),
      mLinkSlot(0), mLineHeight(0.0f), mSysWinChoice(0), mIsUnlink(0), mLostArmorSkill(0),
      mInfo(0), mSlotCur(0), mpSysWin(0), mCur(0) {
    memset(cells, 0, sizeof(cells));
}

UI::CPassiveSkillLine::~CPassiveSkillLine() {}

// Creates the layouts of both pages, the 25 cells, the info window and the cursor, and lists the party members.

void UI::CPassiveSkillLine::rebuildLayouts() {
    nw4r::lyt::ArcResourceAccessor* arc;
    buildLayout(&mSelfLayout, mArcResAcc, "mf20_skl00_slf.brlyt");
    bindLayoutAnimTransform(mSelfLayout, &mSelfAnimIn,
                            mArcResAcc, "mf20_skl00_slf_in.brlan");
    bindLayoutAnimTransform(mSelfLayout, &mSelfAnimFadeOut,
                            mArcResAcc, "mf20_skl00_slf_fade_out.brlan");
    bindLayoutAnimTransform(mSelfLayout, &mSelfAnimLoop,
                            mArcResAcc, "mf20_skl00_slf_roop.brlan");
    nw4r::lyt::Pane* rootPane = mSelfLayout->GetRootPane();
    IDeviceFontInfo* font = CDeviceFont::getFontInfo(1);
    ApplyFontToTxtPanes(rootPane, font->getFont());
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 0);
    mSelfLayout->SetAnimationEnable(mSelfAnimLoop, 0);
    mSelfLayout->SetAnimationEnable(mSelfAnimIn, 1);
    mSelfLayout->Animate(0);
    mSelfLayout->UnbindAllAnimation();

    buildLayout(&mFriendLayout, mArcResAcc, "mf20_skl01_frnd.brlyt");
    bindLayoutAnimTransform(mFriendLayout, &mFriendAnimFadeIn,
                            mArcResAcc, "mf20_skl01_frnd_fade_in.brlan");
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mFriendLayout->Animate(0);
    mFriendLayout->UnbindAllAnimation();

    updatePartyList(1);
    for (u8 row = 0; row < 5; row++) {
        for (u8 col = 0; col < 5; col++) {
            nw4r::lyt::Layout** layout = &cells[row][col].mpLayout;
            nw4r::lyt::AnimTransform** anim = &cells[row][col].mpAnimTrans;
            buildLayout(layout, mArcResAcc,
                        "mf20_skl03_msk.brlyt");
            bindLayoutAnimTransform((*layout), anim,
                                    mArcResAcc, "mf20_skl03_msk_full.brlan");
            (*layout)->SetAnimationEnable(*anim, 1);
            (*layout)->Animate(0);
            char buf[0x20];
            sprintf(buf, "pic_icbs_sl%02d_%02d", row + 1, col + 1);
            nw4r::lyt::Pane* pane = mSelfLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::math::VEC3 pos = AccumPaneWorldPosB(pane);
            (*layout)->GetRootPane()->FindPaneByName("pic_lock00", true)->SetTranslate(pos);
            (*layout)->GetRootPane()->FindPaneByName("pic_lock01", true)->SetTranslate(pos);
            (*layout)->GetRootPane()->FindPaneByName("pic_lock02", true)->SetTranslate(pos);
            (*layout)->GetRootPane()->FindPaneByName("pic_lock03", true)->SetTranslate(pos);
            (*layout)->GetRootPane()->FindPaneByName("pic_lock04", true)->SetTranslate(pos);
            (*layout)->Animate(0);
        }
    }

    mInfo = UI::CPassiveSkillInfo(mArcResAcc);
    mInfo.init();
    mSlotCur = UI::CPassiveSkillCur(mArcResAcc);
    mSlotCur.initLayout();
    mSlotCur.syncSlotPanes(0xff);
    mCur = CCur18(CUICfManager::getArcResourceAccessor());
    mCur.initLayout();

    u16 level = getGameFlag(FLAG_SCENARIO);
    if (getGameFlag(FLAG_GAME_CLEAR) != 0) {
        mFriendIds[0] = 1; mFriendIds[1] = 2; mFriendIds[2] = 5; mFriendIds[3] = 4;
        mFriendIds[4] = 7; mFriendIds[5] = 6; mFriendIds[6] = 8; mFriendIds[7] = 0;
        mFriendCount = 7;
    } else if (level >= 275) {
        mFriendIds[0] = 1; mFriendIds[1] = 2; mFriendIds[2] = 5; mFriendIds[3] = 4;
        mFriendIds[4] = 7; mFriendIds[5] = 6; mFriendIds[6] = 8; mFriendIds[7] = 0;
        mFriendCount = 7;
    } else if (level >= 137) {
        mFriendIds[0] = 1; mFriendIds[1] = 2; mFriendIds[2] = 5; mFriendIds[3] = 4;
        mFriendIds[4] = 7; mFriendIds[5] = 6; mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 6;
    } else if (level >= 128) {
        mFriendIds[0] = 1; mFriendIds[1] = 2; mFriendIds[2] = 5; mFriendIds[3] = 4;
        mFriendIds[4] = 7; mFriendIds[5] = 0; mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 5;
    } else if (level >= 100) {
        mFriendIds[0] = 1; mFriendIds[1] = 2; mFriendIds[2] = 5; mFriendIds[3] = 4;
        mFriendIds[4] = 0; mFriendIds[5] = 0; mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 4;
    } else if (level >= 69) {
        mFriendIds[0] = 1; mFriendIds[1] = 2; mFriendIds[2] = 5; mFriendIds[3] = 0;
        mFriendIds[4] = 0; mFriendIds[5] = 0; mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 3;
    } else if (level >= 42) {
        mFriendIds[0] = 1; mFriendIds[1] = 2; mFriendIds[2] = 0; mFriendIds[3] = 0;
        mFriendIds[4] = 0; mFriendIds[5] = 0; mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 2;
    } else if (level >= 11) {
        mFriendIds[0] = 1; mFriendIds[1] = 2; mFriendIds[2] = 3; mFriendIds[3] = 0;
        mFriendIds[4] = 0; mFriendIds[5] = 0; mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 3;
    } else {
        mFriendIds[0] = 1; mFriendIds[1] = 2; mFriendIds[2] = 0; mFriendIds[3] = 0;
        mFriendIds[4] = 0; mFriendIds[5] = 0; mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 2;
    }

    nw4r::lyt::Pane* line = mFriendLayout->GetRootPane()->FindPaneByName("pic_line_pt01", true);
    nw4r::lyt::Size size = line->GetSize();
    mLineHeight = size.height;
    mSelfLayout->GetRootPane()->FindPaneByName("nul_fc_slpt", true)->SetVisible(false);
}

// Steps the page state and all animations.
void UI::CPassiveSkillLine::update() {
    if (mSelfLayout == 0) {
        return;
    }
    switch (mState) {
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPEN:
        maybeEnterState2();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPEN_PENDING:
        stepOpenTo5();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPENED:
        advanceAnimTransform(mSelfAnimLoop, 1.0f);
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CLOSING:
        stepToState7();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CLOSE_PENDING:
        resetToState0();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_SELF_FADE_OUT:
        stepState8();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_FADE_IN:
        stepState6();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_FADE_OUT:
        stepState4();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_SELF_FADE_IN:
        stepState3();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE_FRIEND_FADE_OUT:
        stepState14();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE_FADE_IN:
        stepState9();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE_FADE_OUT:
        stepStateB();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_RETURN:
        stepStateC();
        break;
    case UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CONFIRM:
        closeMoveCur();
        break;
    }
    mSelfLayout->Animate(0);
    mFriendLayout->Animate(0);
    mInfo.dispatch();
    mSlotCur.stepAnim();
    if (mpSysWin != 0) {
        mpSysWin->dispatchPhase();
    }
    mCur.Update();
}

// Draws the pages, the 25 cells, the info window, the cursor and the system window.
void UI::CPassiveSkillLine::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mSelfLayout == 0) {
        return;
    }
    drawLayout(mSelfLayout, drawInfo, 0, 1);
    drawLayout(mFriendLayout, drawInfo, 0, 1);
    u8 state = mState;
    if ((u8)(state + 0xFC) <= 4 || (u8)(state + 0xFF) <= 1) {
        for (u8 row = 0; row < 5; row++) {
            for (u8 col = 0; col < 5; col++) {
                drawLayout(cells[row][col].mpLayout, drawInfo, 0, 1);
            }
        }
    }
    mInfo.draw(drawInfo);
    if (mInfo.mArrows.mVisible == 0 && mpSysWin != 0 &&
        mpSysWin->isOpened() == 0 &&
        mSlotCur.mpLayout != 0) {
        drawLayout(mSlotCur.mpLayout, drawInfo, 0, 1);
    }
    if (mpSysWin != 0) {
        mpSysWin->drawLayout(drawInfo);
        if (mpSysWin->isOpened() != 0 &&
            mpSysWin->isIdle() != 0) {
            mCur.DrawLayout(drawInfo);
        }
    }
}

void UI::CPassiveSkillLine::teardown() {
    for (u8 row = 0; row < 5; row++) {
        for (u8 col = 0; col < 5; col++) {
            if (cells[row][col].mpLayout != 0) {
                delete cells[row][col].mpLayout;
                cells[row][col].mpLayout = 0;
            }
        }
    }
    if (mFriendLayout != 0) {
        delete mFriendLayout;
        mFriendLayout = 0;
    }
    if (mSelfLayout != 0) {
        delete mSelfLayout;
        mSelfLayout = 0;
    }
    (mInfo).releaseBoth();
    mSlotCur.releaseLayout();
    mCur.cleanup();
}

u32 UI::CPassiveSkillLine::isIdle() {
    if (mInfo.mIdle != 0) {
        return mIdle;
    }
    return 0;
}

// Starts the opening and fills the panes for the selected skill row.
void UI::CPassiveSkillLine::openRefresh() {
    UI::CPassiveSkillLine* line = this;
    line->mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPEN;
    line->mIdle = 0;
    line->mSelfLayout->BindAnimation(line->mSelfAnimIn);
    line->mSelfLayout->SetAnimationEnable(line->mSelfAnimIn, 1);
    line->mInfo.bindAnim0();
    line->refreshNameTex();
    line->updateSkillTabs();

    u8 row = line->mSelfRow;
    u8 chId = getPartyPcId(line->mPartyIndex);
    int t = (chId - 1) * 5;
    u8 idx = (u8)(row + t + 1);
    char buf[0x20];

    char* text = BdatGetPtrDirect(gpPassiveSkillCharBdat, "name", idx);
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_nm01", text, 0);
    text = BdatGetPtrDirect(gpPassiveSkillCharBdat, "help", idx);
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp01", text, 0);
    text = BdatTouchStringCell("MNU_passive", "name", PASSIVE_MSG_TYPE_1);
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp02", text, 0);
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_value03",
                  "", 0);
    u8 v1 = BdatGetU8Direct(gpPassiveSkillValueBdat, "skill", idx);
    text = BdatGetPtrDirect(gpPassiveSkillEffectBdat, "name", v1);
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp03", text, 0);
    u8 v2 = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", v1);

    // Look for the first skill of the row that is not learned.
    CPcKizunaSlot* rec =
        &cf::CtrlObjectParamWork::getCharEntry(chId)->mStatusTable.slots[row];
    u8 i, found;
    for (found = 1, i = 1; i <= 5; i++) {
        if (rec->entries[i].word == 0) {
            sprintf(buf, "val%d", i);
            u8 v3 = BdatGetU8Direct(gpPassiveSkillValueBdat, buf, idx);
            if (v3 != 0 && rec->entries[i].word != 0xe && rec->entries[i].word != 0x4b &&
                rec->entries[i].word != 0xa5 && rec->entries[i].word != 0xc8) {
                char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
                LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp04", t12, 0);
                char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
                if (v2 == 1) {
                    sprintf(buf, "%d", v3);
                } else {
                    sprintf(buf, "%d%s", v3, t6);
                }
                LayoutSetTextBoxText(line->mInfo.mpLayout, "txt_value04", buf, 0);
            } else {
                LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp04",
                              "", 0);
                LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_value04",
                              "", 0);
            }
            found = 0;
            break;
        }
    }
    if (found != 0) {
        // All five are learned: show the sixth value of the row, if it has one.
        u8 v3 = BdatGetU8Direct(gpPassiveSkillValueBdat, "val6", idx);
        if (v3 != 0) {
            char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
            LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp04", t12, 0);
            char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
            if (v2 == 1) {
                sprintf(buf, "%d", v3);
            } else {
                sprintf(buf, "%d%s", v3, t6);
            }
            LayoutSetTextBoxText(line->mInfo.mpLayout, "txt_value04", buf, 0);
        } else {
            LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp04",
                          "", 0);
            LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_value04",
                          "", 0);
        }
    }
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp05",
                  "", 0);
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_value05",
                  "", 0);
    line->mInfo.refreshSP(chId);
    line->mInfo.setCellMessage(0, row, 0);
}

// Starts the closing animation.
void UI::CPassiveSkillLine::startClose() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CLOSING;
    mIdle = 0;
    mSelfLayout->UnbindAnimation(mSelfAnimLoop);
    mSelfLayout->BindAnimation(mSelfAnimIn);
    mSelfLayout->SetAnimationEnable(mSelfAnimIn, 1);
    mInfo.bindAnim1();
    mSlotCur.syncSlotPanes(0xff);
}

// Goes to the next party member, except while a skill is being chosen.
void UI::CPassiveSkillLine::incCharIdx() {
    UI::CPassiveSkillLine* line = this;
    if (line->mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
        return;
    }
    u8 fresh = getPartyCount();
    line->mPartyIndex++;
    if (line->mPartyIndex >= fresh) {
        line->mPartyIndex = 0;
    }
    line->mInfo.mArrows.startNext();
    line->mSelfRow = 0;
    line->mSelfSlot = 0;
    line->refreshNameTex();
    line->updateSkillTabs();
    line->mLinkRow = 0;
    line->mLinkSlot = 0;
    line->refreshLearnGrid();
    line->updateStatePanes();
    playUISound(0xA);
}

// Goes to the previous party member, except while a skill is being chosen.
void UI::CPassiveSkillLine::decCharIdx() {
    if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
        return;
    }
    u8 fresh = getPartyCount();
    u8 remaining = (u8)(mPartyIndex - 1);
    mPartyIndex = remaining;
    if ((s8)remaining < 0) {
        mPartyIndex = (u8)(fresh - 1);
    }
    mInfo.mArrows.startPrev();
    mSelfRow = 0;
    mSelfSlot = 0;
    refreshNameTex();
    updateSkillTabs();
    mLinkRow = 0;
    mLinkSlot = 0;
    refreshLearnGrid();
    updateStatePanes();
    playUISound(0xA);
}

// Moves the cursor by one slot; in the system window it moves between the two answers.
void UI::CPassiveSkillLine::cursorDown() {
    UI::CPassiveSkillLine* line = this;
    if (line->mpSysWin != 0 && line->mpSysWin->isOpened() != 0) {
        if (line->mpSysWin->isIdle() != 0) {
            line->mSysWinChoice--;
            if (line->mSysWinChoice < 0) {
                line->mSysWinChoice = 1;
            }
            nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(line->mpSysWin, line->mSysWinChoice);
            line->mCur.setRootPaneTranslate(&pos);
            playUISound(1);
        }
        return;
    }
    if (line->mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPENED) {
        line->mSelfSlot--;
        if (line->mSelfSlot < 0) {
            line->mSelfSlot = 5;
        }
        line->updateStatePanes();
    } else if (line->mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        line->mLinkSlot--;
        if (line->mLinkSlot < 0) {
            line->mLinkSlot = 4;
        }
        line->updateStatePanes();
    } else if (line->mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
        line->mFriendSlot--;
        if (line->mFriendSlot < 0) {
            line->mFriendSlot = 4;
        }
        line->updateStatePanes();
    }
    playUISound(1);
}

// The same as cursorDown in the other direction.
void UI::CPassiveSkillLine::cursorUp() {
    if (mpSysWin != 0 && mpSysWin->isOpened() != 0) {
        if (mpSysWin->isIdle() != 0) {
            mSysWinChoice++;
            if (mSysWinChoice >= 2) {
                mSysWinChoice = 0;
            }
            nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(mpSysWin, mSysWinChoice);
            mCur.setRootPaneTranslate(&pos);
            playUISound(1);
        }
        return;
    }
    if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPENED) {
        mSelfSlot++;
        if (mSelfSlot >= 6) {
            mSelfSlot = 0;
        }
        updateStatePanes();
    } else if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        mLinkSlot++;
        if (mLinkSlot >= 5) {
            mLinkSlot = 0;
        }
        updateStatePanes();
    } else if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
        mFriendSlot++;
        if (mFriendSlot >= 5) {
            mFriendSlot = 0;
        }
        updateStatePanes();
    }
    playUISound(1);
}

// Moves the cursor to the next row. The order is not that of the row numbers; rows that are locked or have no friend
// are skipped.
void UI::CPassiveSkillLine::cursorRight() {
    UI::CPassiveSkillLine* line = this;
    CSysWin* syswin = line->mpSysWin;
    if (syswin != 0 && syswin->isOpened() != 0) {
        return;
    }
    if (line->mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPENED) {
        switch (line->mSelfRow) {
        case 0:
            line->mSelfRow = 1;
            break;
        case 1:
            if (line->mHasSelfCat04 != 0) {
                line->mSelfRow = 3;
            } else if (line->mHasSelfCat05 != 0) {
                line->mSelfRow = 4;
            } else {
                line->mSelfRow = 2;
            }
            break;
        case 2:
            line->mSelfRow = 0;
            break;
        case 3:
            if (line->mHasSelfCat05 != 0) {
                line->mSelfRow = 4;
            } else {
                line->mSelfRow = 2;
            }
            break;
        case 4:
            line->mSelfRow = 2;
            break;
        }
        line->updateStatePanes();
    } else if (line->mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        u8 v = (u8)(line->mFriendCount - 1);
        switch (line->mLinkRow) {
        case 0:
            if (v > 2) {
                line->mLinkRow = 2;
            } else if (v > 1) {
                line->mLinkRow = 1;
            }
            break;
        case 1:
            line->mLinkRow = 0;
            break;
        case 2:
            if (v > 4) {
                line->mLinkRow = 4;
            } else if (v > 3) {
                line->mLinkRow = 3;
            } else {
                line->mLinkRow = 1;
            }
            break;
        case 3:
            line->mLinkRow = 1;
            break;
        case 4:
            if (v > 5) {
                line->mLinkRow = 5;
            } else {
                line->mLinkRow = 3;
            }
            break;
        case 5:
            line->mLinkRow = 3;
            break;
        }
        line->updateStatePanes();
    } else if (line->mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
        switch (line->mFriendRow) {
        case 0:
            line->mFriendRow = 1;
            break;
        case 1:
            if (line->mHasFriendCat04 != 0) {
                line->mFriendRow = 3;
            } else if (line->mHasFriendCat05 != 0) {
                line->mFriendRow = 4;
            } else {
                line->mFriendRow = 2;
            }
            break;
        case 2:
            line->mFriendRow = 0;
            break;
        case 3:
            if (line->mHasFriendCat05 != 0) {
                line->mFriendRow = 4;
            } else {
                line->mFriendRow = 2;
            }
            break;
        case 4:
            line->mFriendRow = 2;
            break;
        }
        line->updateStatePanes();
    }
    playUISound(1);
}

// The same as cursorRight in the other direction.
void UI::CPassiveSkillLine::cursorLeft() {
    CSysWin* syswin = mpSysWin;
    if (syswin != 0 && syswin->isOpened() != 0) {
        return;
    }
    if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPENED) {
        switch (mSelfRow) {
        case 0:
            mSelfRow = 2;
            break;
        case 1:
            mSelfRow = 0;
            break;
        case 2:
            if (mHasSelfCat05 != 0) {
                mSelfRow = 4;
            } else if (mHasSelfCat04 != 0) {
                mSelfRow = 3;
            } else {
                mSelfRow = 1;
            }
            break;
        case 3:
            mSelfRow = 1;
            break;
        case 4:
            if (mHasSelfCat04 != 0) {
                mSelfRow = 3;
            } else {
                mSelfRow = 1;
            }
            break;
        }
        updateStatePanes();
    } else if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        u8 v = (u8)(mFriendCount - 1);
        switch (mLinkRow) {
        case 0:
            if (v > 1) {
                mLinkRow = 1;
            }
            break;
        case 1:
            if (v > 3) {
                mLinkRow = 3;
            } else if (v > 2) {
                mLinkRow = 2;
            } else {
                mLinkRow = 0;
            }
            break;
        case 2:
            mLinkRow = 0;
            break;
        case 3:
            if (v > 5) {
                mLinkRow = 5;
            } else if (v > 4) {
                mLinkRow = 4;
            } else {
                mLinkRow = 2;
            }
            break;
        case 4:
            mLinkRow = 2;
            break;
        case 5:
            mLinkRow = 4;
            break;
        }
        updateStatePanes();
    } else if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
        switch (mFriendRow) {
        case 0:
            mFriendRow = 2;
            break;
        case 1:
            mFriendRow = 0;
            break;
        case 2:
            if (mHasFriendCat05 != 0) {
                mFriendRow = 4;
            } else if (mHasFriendCat04 != 0) {
                mFriendRow = 3;
            } else {
                mFriendRow = 1;
            }
            break;
        case 3:
            mFriendRow = 1;
            break;
        case 4:
            if (mHasFriendCat04 != 0) {
                mFriendRow = 3;
            } else {
                mFriendRow = 1;
            }
            break;
        }
        updateStatePanes();
    }
    playUISound(1);
}

// Goes between the own page and the friend page.
void UI::CPassiveSkillLine::closeDispatch() {
    CSysWin* syswin = mpSysWin;
    if (syswin != 0 && syswin->isOpened() != 0) {
        return;
    }
    if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPENED) {
        enterState8();
        playUISound(0x6d);
    } else if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        enterState3();
        playUISound(0x6d);
    }
}

#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"

// Confirm button: answers the system window, makes the selected row the active one, opens the choice for a link slot,
// or links the chosen skill. Asks first when armour would have to be taken off.
void UI::CPassiveSkillLine::handleInput() {
    if (mpSysWin != 0 && mpSysWin->isOpened() != 0) {
        if (mpSysWin->isIdle() != 0) {
            if (mSysWinChoice == 0) {
                syncEquipState();
                if (mIsUnlink == 0) {
                    // Link the chosen skill.
                    u8 ch = getPartyPcId(mPartyIndex);
                    u8 tab = mFriendId;
                    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(ch)->mStatusTable;
                    u8 row = sPassiveSkillCharRows[ch - 1][tab - 1];
                    charSkills->KizunagramStoreWorkEntry(row, mLinkSlot + 1,
                                                         (u8)(1 + mFriendSlot + mFriendRow * 5 + (tab - 1) * 0x19));
                    charSkills->charSlots[row].entries[mLinkSlot + 1].byte14 |= 1;
                    scanAwardSegmentSlots(charSkills);
                    enterStateA();
                    playUISound(0x93);
                } else if (mIsUnlink == 1) {
                    // Unlearn flow: clear the selected entry of the selected character.
                    u8 ch = getPartyPcId(mPartyIndex);
                    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(ch)->mStatusTable;
                    u8 cost, notLearned;
                    u8 catIdx = 0;
                    cost = 0;
                    notLearned = 0;
                    for (u8 i = 0; i < mFriendCount; i++) {
                        u8 slotCh = mFriendIds[i];
                        if (slotCh == ch) continue;
                        if (catIdx == mLinkRow) {
                            u8 row = sPassiveSkillCharRows[ch - 1][slotCh - 1];
                            CPcKizunaSlotEntry* entry = &charSkills->charSlots[row].entries[mLinkSlot + 1];
                            cost = entry->word;
                            notLearned = !(entry->byte14 & 1);
                            if (!notLearned && cost != 0) {
                                mLostArmorSkill = 0;
                                charSkills->KizunagramClearChartEntry(row, mLinkSlot + 1);
                                entry->byte14 |= 1;
                                updateSkillTabs();
                                refreshLearnGrid();
                                cost = 0;
                                notLearned = !(entry->byte14 & 1);
                                playUISound(0x77);
                            }
                            break;
                        }
                        catIdx++;
                        if (catIdx >= 6) break;
                    }
                    mInfo.refreshSkillCell(3, ch, cost, notLearned, mLinkSlot);
                }
            } else {
                playUISound(6);
            }
            mCur.SetVisible(0);
            mpSysWin->advancePhase3();
        }
    } else if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPENED) {
        u8 ch = getPartyPcId(mPartyIndex);
        cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(ch)->mStatusTable;
        if (mSelfRow == charSkills->mActiveSlot) {
            playUISound(5);
        } else {
            charSkills->SetActiveSlot(mSelfRow);
            updateSkillTabs();
            playUISound(0x12);
        }
    } else if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        if (isLearned() != 0) {
            if (isOccupied() != 0) {
                confirmAcquire();
            } else {
                enterStateD();
                playUISound(3);
            }
        } else {
            playUISound(5);
        }
    } else if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
        if (canLinkCell() != 0) {
            u8 ch = getPartyPcId(mPartyIndex);
            u8 tab = mFriendId;
            cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(ch)->mStatusTable;
            int linked = tab - 1;
            CPcKizunaSlot* slot = &charSkills->charSlots[sPassiveSkillCharRows[ch - 1][linked]];
            if (slot->entries[mLinkSlot + 1].word != 0) {
                // The slot is taken: losing skill 0x84 or 0x85 asks first.
                u8 skill = BdatGetU8Direct(gpPassiveSkillBdat, "skill", slot->entries[mLinkSlot + 1].word);
                if (skill == 0x85) {
                    mLostArmorSkill = skill;
                    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CONFIRM;
                    mIsUnlink = 0;
                    char* message = BdatTouchStringCell("MNU_passive", "name", 0x1a);
                    char* yes = BdatTouchStringCell("MNU_passive", "name", 0x1c);
                    char* no = BdatTouchStringCell("MNU_passive", "name", 0x1d);
                    mpSysWin->setKindContent(message, 0);
                    mpSysWin->setTwoTextValues(yes, no);
                    mpSysWin->applyKind(0);
                    mpSysWin->openPhase1();
                    mCur.SetVisible(0);
                    playUISound(3);
                } else if (skill == 0x84) {
                    mLostArmorSkill = skill;
                    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CONFIRM;
                    mIsUnlink = 0;
                    char* message = BdatTouchStringCell("MNU_passive", "name", 0x1b);
                    char* yes = BdatTouchStringCell("MNU_passive", "name", 0x1c);
                    char* no = BdatTouchStringCell("MNU_passive", "name", 0x1d);
                    mpSysWin->setKindContent(message, 0);
                    mpSysWin->setTwoTextValues(yes, no);
                    mpSysWin->applyKind(0);
                    mpSysWin->openPhase1();
                    mCur.SetVisible(0);
                    playUISound(3);
                } else {
                    mLostArmorSkill = 0;
                    charSkills->KizunagramStoreWorkEntry(sPassiveSkillCharRows[ch - 1][linked], mLinkSlot + 1,
                                                         (u8)(1 + mFriendSlot + mFriendRow * 5 + linked * 0x19));
                    slot->entries[mLinkSlot + 1].byte14 |= 1;
                    scanAwardSegmentSlots(charSkills);
                    enterStateA();
                    playUISound(0x93);
                }
            } else {
                mLostArmorSkill = 0;
                charSkills->KizunagramStoreWorkEntry(sPassiveSkillCharRows[ch - 1][linked], mLinkSlot + 1,
                                                         (u8)(1 + mFriendSlot + mFriendRow * 5 + linked * 0x19));
                slot->entries[mLinkSlot + 1].byte14 |= 1;
                scanAwardSegmentSlots(charSkills);
                enterStateA();
                playUISound(0x93);
            }
        } else {
            playUISound(5);
        }
    }
}

// Cancel button: closes the system window, or leaves the choice.
void UI::CPassiveSkillLine::learnedClose() {
    if (mpSysWin != 0 && mpSysWin->isOpened() != 0) {
        if (mpSysWin->isIdle() != 0) {
            playUISound(6);
            mCur.SetVisible(0);
            mpSysWin->advancePhase3();
        }
    } else {
        if (mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
            enterStateA();
            playUISound(6);
        }
    }
}

// Empties the selected link slot. Asks first when it holds the last copy of skill 0x84 or 0x85.
void UI::CPassiveSkillLine::confirmAcquire() {
    if (mpSysWin != 0) {
        if (mpSysWin->isOpened() != 0) {
            return;
        }
    }
    if (mState != UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        return;
    }
    u8 ch = getPartyPcId(mPartyIndex);
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(ch)->mStatusTable;
    u8 catIdx = 0;
    u8 i;
    u8 cost = 0;
    u8 notLearned = 0;
    for (i = 0; i < mFriendCount; i++) {
        u8 slotCh = mFriendIds[i];
        if (slotCh == ch) {
            continue;
        }
        if (catIdx == mLinkRow) {
            const u8* rowTab = sPassiveSkillCharRows[ch - 1];
            u8 row = rowTab[slotCh - 1];
            CPcKizunaSlotEntry* entry = charSkills->charSlots[row].GetEntry(mLinkSlot + 1);
            cost = entry->word;
            notLearned = !(entry->byte14 & 1);
            if (!notLearned) {
                if (cost != 0) {
                u8 skill = BdatGetU8Direct(gpPassiveSkillBdat, "skill", cost);
                if (skill == 0x85 && countSkillId(skill) <= 1) {
                    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CONFIRM;
                    mIsUnlink = 1;
                    mLostArmorSkill = skill;
                    char* msgA = BdatTouchStringCell("MNU_passive", "name", 0x1a);
                    char* msgB = BdatTouchStringCell("MNU_passive", "name", 0x1c);
                    char* msgC = BdatTouchStringCell("MNU_passive", "name", 0x1d);
                    mpSysWin->setKindContent(msgA, 0);
                    mpSysWin->setTwoTextValues(msgB, msgC);
                    mpSysWin->applyKind(0);
                    mpSysWin->openPhase1();
                    mCur.SetVisible(0);
                } else if (skill == 0x84 && countSkillId(skill) <= 1) {
                    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CONFIRM;
                    mIsUnlink = 1;
                    mLostArmorSkill = skill;
                    char* msgA = BdatTouchStringCell("MNU_passive", "name", 0x1b);
                    char* msgB = BdatTouchStringCell("MNU_passive", "name", 0x1c);
                    char* msgC = BdatTouchStringCell("MNU_passive", "name", 0x1d);
                    mpSysWin->setKindContent(msgA, 0);
                    mpSysWin->setTwoTextValues(msgB, msgC);
                    mpSysWin->applyKind(0);
                    mpSysWin->openPhase1();
                    mCur.SetVisible(0);
                } else {
                    mLostArmorSkill = 0;
                    charSkills->KizunagramClearChartEntry(row, mLinkSlot + 1);
                    entry->byte14 |= 1;
                    updateSkillTabs();
                    refreshLearnGrid();
                    cost = 0;
                    notLearned = !(entry->byte14 & 1);
                    playUISound(0x77);
                }
                } else {
                    playUISound(5);
                }
            } else {
                playUISound(5);
            }
            break;
        }
        catIdx++;
        if (catIdx >= 6) {
            break;
        }
    }
    mInfo.refreshSkillCell(3, ch, cost, notLearned, mLinkSlot);
}
// Cancels the system window.
void UI::CPassiveSkillLine::syswinAdvance() {
    if (mpSysWin == 0) {
        return;
    }
    if (mpSysWin->isOpened() == 0) {
        return;
    }
    if (mpSysWin->isIdle() == 0) {
        return;
    }
    playUISound(6);
    mCur.SetVisible(0);
    mpSysWin->advancePhase3();
}

void UI::CPassiveSkillLine::maybeEnterState2() {
    if (mInfo.mInDone != 0) {
        mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPEN_PENDING;
    }
}

// Position of a pane relative to `scale`. Used by stepOpenTo5, which goes to the opened page once the opening
// animation has ended.
static inline nw4r::math::VEC3 scaledPanePos(nw4r::lyt::Pane* pane, nw4r::lyt::Pane* scale,
                                             nw4r::lyt::Pane* root) {
    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, scale, root);
    return pos;
}

void UI::CPassiveSkillLine::stepOpenTo5() {
    if (advanceAnimTransform(mSelfAnimIn, 1.0f) != 0) {
        mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPENED;
        mIdle = 1;
        mSelfLayout->Animate(0);
        mSelfLayout->UnbindAnimation(mSelfAnimIn);
        mSelfLayout->BindAnimation(mSelfAnimLoop);
        mSelfLayout->SetAnimationEnable(mSelfAnimLoop, 1);
        updateStatePanes();
        nw4r::lyt::Pane* paneA =
            mSelfLayout->GetRootPane()->FindPaneByName("pic_fcbs_sl00", true);
        nw4r::lyt::Pane* paneB =
            mSelfLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        mInfo.setRootPos(scaledPanePos(paneA, paneB, mSelfLayout->GetRootPane()));
    }
    mSelfLayout->Animate(0);
    refreshGridPositions();
}

// Runs the closing animation, then waits for the menu to close.
void UI::CPassiveSkillLine::stepToState7() {
    if (AnimRewindFrame(mSelfAnimIn, 1.0f) != 0) {
        mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CLOSE_PENDING;
        mSelfLayout->Animate(0);
        mSelfLayout->UnbindAnimation(mSelfAnimIn);
    }
    mSelfLayout->Animate(0);
    refreshGridPositions();
}

void UI::CPassiveSkillLine::resetToState0() {
    if (mInfo.mIdle == 0) {
        return;
    }
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_IDLE;
    mIdle = 1;
}

// Own page fades out; its panes change at frame 4. Then the friend page fades in.
void UI::CPassiveSkillLine::stepState8() {
    f32 frame = mInfo.mChangeFrame;
    if (4.0f == frame) {
        updateStatePanes();
        mSlotCur.syncSlotPanes(0xff);
    }
    if (advanceAnimTransform(mSelfAnimFadeOut, 1.0f) != 0) {
        if (mInfo.mIdle != 0) {
            mSelfLayout->Animate(0);
            mSelfLayout->UnbindAnimation(mSelfAnimFadeOut);
            enterState9();
        }
    }
    mSelfLayout->Animate(0);
    refreshGridAlpha();
}

// Friend page fades in, then takes input. The original has this body twice, here and in stepStateC.
void UI::CPassiveSkillLine::stepState6() {
    if (advanceAnimTransform(mFriendAnimFadeIn, 1.0f) != 0) {
        if (mInfo.mIdle != 0) {
            mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_PAGE;
            mIdle = 1;
            mFriendLayout->Animate(0);
            mFriendLayout->UnbindAnimation(mFriendAnimFadeIn);
            updateStatePanes();
        }
    }
}

// Friend page fades out; its panes change at frame 4. Then the own page fades in.
void UI::CPassiveSkillLine::stepState4() {
    f32 frame = mInfo.mChangeFrame;
    if (4.0f == frame) {
        updateStatePanes();
        mSlotCur.syncSlotPanes(0xff);
    }
    if (AnimRewindFrame(mFriendAnimFadeIn, 1.0f) != 0) {
        if (mInfo.mIdle != 0) {
            mFriendLayout->Animate(0);
            mFriendLayout->UnbindAnimation(mFriendAnimFadeIn);
            enterState4();
        }
    }
}

// Own page fades in, then takes input.
void UI::CPassiveSkillLine::stepState3() {
    if (AnimRewindFrame(mSelfAnimFadeOut, 1.0f) != 0 && mInfo.mIdle != 0) {
        mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_OPENED;
        mIdle = 1;
        mSelfLayout->Animate(0);
        mSelfLayout->UnbindAnimation(mSelfAnimFadeOut);
        mSelfLayout->BindAnimation(mSelfAnimLoop);
        mSelfLayout->SetAnimationEnable(mSelfAnimLoop, 1);
        updateStatePanes();
    }
    mSelfLayout->Animate(0);
    refreshGridAlpha();
}

// Friend page fades out; between frames 3 and 5 the panes change to the skills to choose from.
void UI::CPassiveSkillLine::stepState14() {
    f32 frame = mInfo.mChangeFrame;
    if (frame >= 3.0f && frame <= 5.0f) {
        mFriendRow = 0;
        mFriendSlot = 0;
        updateLearnGrid();
        updateStatePanes();
        mSlotCur.syncSlotPanes(0xff);
    }
    if (AnimRewindFrame(mFriendAnimFadeIn, 1.0f) != 0) {
        if (mInfo.mIdle != 0) {
            mFriendLayout->Animate(0);
            mFriendLayout->UnbindAnimation(mFriendAnimFadeIn);
            enterState14();
        }
    }
}

// Skills to choose from fade in, then take input.
void UI::CPassiveSkillLine::stepState9() {
    if (AnimRewindFrame(mSelfAnimFadeOut, 1.0f) != 0) {
        if (mInfo.mIdle != 0) {
            mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE;
            mIdle = 1;
            mSelfLayout->Animate(0);
            mSelfLayout->UnbindAnimation(mSelfAnimFadeOut);
            updateStatePanes();
        }
    }
}

// Skills to choose from fade out; the panes change at frame 4. Then the friend page returns.
void UI::CPassiveSkillLine::stepStateB() {
    f32 frame = mInfo.mChangeFrame;
    if (4.0f == frame) {
        updateStatePanes();
        mSlotCur.syncSlotPanes(0xff);
    }
    if (advanceAnimTransform(mSelfAnimFadeOut, 1.0f) != 0) {
        if (mInfo.mIdle != 0) {
            mSelfLayout->Animate(0);
            mSelfLayout->UnbindAnimation(mSelfAnimFadeOut);
            enterStateB();
        }
    }
}

// Friend page returns, then takes input.
void UI::CPassiveSkillLine::stepStateC() {
    if (advanceAnimTransform(mFriendAnimFadeIn, 1.0f) != 0) {
        if (mInfo.mIdle != 0) {
            mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_PAGE;
            mIdle = 1;
            mFriendLayout->Animate(0);
            mFriendLayout->UnbindAnimation(mFriendAnimFadeIn);
            updateStatePanes();
        }
    }
}

// Once the system window is open, puts the cursor on its second answer.
void UI::CPassiveSkillLine::closeMoveCur() {
    if (mpSysWin != 0 && mpSysWin->isIdle() != 0) {
        if (mIsUnlink == 1) {
            mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_PAGE;
        } else {
            mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE;
        }
        mSysWinChoice = 1;
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(mpSysWin, 1);
        mCur.setRootPaneTranslate(&pos);
        mCur.SetVisible(1);
    }
}

// Own page starts to fade out.
void UI::CPassiveSkillLine::enterState8() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_SELF_FADE_OUT;
    mIdle = 0;
    mSelfLayout->Animate(0);
    mSelfLayout->UnbindAnimation(mSelfAnimLoop);
    mSelfLayout->BindAnimation(mSelfAnimFadeOut);
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 1);
    mInfo.bindState6();
    mSlotCur.syncSlotPanes(0xff);
}

// Own page starts to fade in.
void UI::CPassiveSkillLine::enterState4() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_SELF_FADE_IN;
    mSelfLayout->BindAnimation(mSelfAnimFadeOut);
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 1);
    (mInfo).setNameMsg135();
}

// Friend page starts to fade out, back to the own page.
void UI::CPassiveSkillLine::enterState3() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_FADE_OUT;
    mIdle = 0;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.bindState7();
    mSlotCur.syncSlotPanes(0xff);
}

// Friend page starts to fade in.
void UI::CPassiveSkillLine::enterState9() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_FADE_IN;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.setNameMsg136();
    refreshLearnGrid();
}

// Friend page starts to fade out, to the choice of a skill.
void UI::CPassiveSkillLine::enterStateD() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE_FRIEND_FADE_OUT;
    mIdle = 0;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.bindState7();
    mSlotCur.syncSlotPanes(0xff);
}

// Friend page starts to return after the choice.
void UI::CPassiveSkillLine::enterStateB() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_RETURN;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.toggleNamePanes();
    updateSkillTabs();
    refreshLearnGrid();
}

// Skills to choose from start to fade out.
void UI::CPassiveSkillLine::enterStateA() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE_FADE_OUT;
    mIdle = 0;
    mSelfLayout->BindAnimation(mSelfAnimFadeOut);
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 1);
    mInfo.bindState6();
    mSlotCur.syncSlotPanes(0xff);
}

// Skills to choose from start to fade in.
void UI::CPassiveSkillLine::enterState14() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE_FADE_IN;
    mSelfLayout->BindAnimation(mSelfAnimFadeOut);
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 1);
    mInfo.toggleNamePanes();
    updateLearnGrid();
}

// Shows the faces of the current, the previous and the next party member.
void UI::CPassiveSkillLine::refreshNameTex() {
    u8 v = mPartyIndex;
    s8 up = (s8)(v + 1);
    s8 down = (s8)(v - 1);
    if (up >= getPartyCount()) {
        up = 0;
    }
    if (down < 0) {
        down = (s8)(getPartyCount() - 1);
    }
    u8 id = getPartyPcId(v);
    u8 idUp = getPartyPcId((u8)up);
    u8 idDown = getPartyPcId((u8)down);
    u16 msgId = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", id);
    char* texName = MakeTplNameSysFile(msgId);
    void* resource = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, 0);
    if (resource != 0) {
        TPLPalette* res = static_cast<TPLPalette*>(resource);
        PaneSetTexPaletteByName(mSelfLayout, "pic_fc_sl00", res);
        PaneSetTexPaletteByName(mSelfLayout, "pic_fc_sl02", res);
        PaneSetTexPaletteByName(mFriendLayout, "pic_fc_sl01", res);
    }
    mInfo.setNameTex(idUp, idDown);
}

// Fills the own page: the five rows (the last two only when their flag is set) and the 25 cells with their icons
// and progress.
void UI::CPassiveSkillLine::updateSkillTabs() {
    char bufTab[0x20];
    char buf[0x20];
    mSelfLayout->GetRootPane()->FindPaneByName("nul_fc_slpt", true)->SetVisible(false);
    mSelfLayout->GetRootPane()->FindPaneByName("pic_fcbs_sl00", true)->SetVisible(true);
    u8 id = getPartyPcId(mPartyIndex);
    for (u8 i = 1; i <= 5; i++) {
        sprintf(bufTab, "mf20_skl01_pc%02dcat%02d.tpl", id, i);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, bufTab, 0));
        if (res != 0) {
            sprintf(bufTab, "pic_cat%02d", i);
            PaneSetTexPaletteByName(mSelfLayout, bufTab, res);
        }
    }
    mHasSelfCat04 = 0;
    mHasSelfCat05 = 0;
    u32 t16 = (u32)(id - 1);
    u8 idxA = t16 * 5 + 4;
    u8 idxB = id * 5;
    u8 v = BdatGetU8Direct(gpPassiveSkillValueBdat, "flag", idxA);
    if (getGameFlag(v + FLAG_PASSIVE_SKILL) != 0) {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat04", true)->SetVisible(true);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs02.tpl", 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis02", res);
        }
        for (u8 i = 0; i < 5; i++) {
            cells[3][i].mpLayout->GetRootPane()->SetVisible(true);
        }
        mHasSelfCat04 = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat04", true)->SetVisible(false);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs04.tpl", 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis02", res);
        }
        for (u8 i = 0; i < 5; i++) {
            cells[3][i].mpLayout->GetRootPane()->SetVisible(false);
        }
    }
    u8 v2 = BdatGetU8Direct(gpPassiveSkillValueBdat, "flag", idxB);
    if (getGameFlag(v2 + FLAG_PASSIVE_SKILL) != 0) {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat05", true)->SetVisible(true);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs03.tpl", 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis03", res);
        }
        for (u8 i = 0; i < 5; i++) {
            cells[4][i].mpLayout->GetRootPane()->SetVisible(true);
        }
        mHasSelfCat05 = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat05", true)->SetVisible(false);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs05.tpl", 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis03", res);
        }
        for (u8 i = 0; i < 5; i++) {
            cells[4][i].mpLayout->GetRootPane()->SetVisible(false);
        }
    }
    cf::CActorParamStatusTable* charSkills = cf::CtrlObjectParamWork::getCharEntry(id)->getStatusTable();
    u32 cur = charSkills->mActiveSlot;
    for (u8 row = 0; row < 5; row++) {
        sprintf(buf, "pic_ef%02d_00", row + 1);
        nw4r::lyt::Pane* paneA = mSelfLayout->GetRootPane()->FindPaneByName(buf, true);
        sprintf(buf, "pic_ef%02d_01", row + 1);
        nw4r::lyt::Pane* paneB = mSelfLayout->GetRootPane()->FindPaneByName(buf, true);
        paneA->SetVisible(row == cur);
        paneB->SetVisible(row == cur);
    }
    for (u8 row = 0; row < 5; row++) {
        for (u8 i = 1; i <= 5; i++) {
            u8 gridIdx = i + row * 5 + (id - 1) * 25;
            u8 v1 = BdatGetU8Direct(gpPassiveSkillBdat, "shape", gridIdx);
            u8 v2b = BdatGetU8Direct(gpPassiveSkillBdat, "target", gridIdx);
            u16 value = BdatGetU8Direct(gpPassiveSkillBdat, "point_PP", gridIdx);
            value *= 100;
            TPLPalette* res2 = 0;
            if (charSkills->linkSlots[row].entries[i].word == 0) {
                switch (v1) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c04.tpl", 0)); break;
                }
            } else if (v2b == 1) {
                switch (v1) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a04.tpl", 0)); break;
                }
            } else {
                switch (v1) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b04.tpl", 0)); break;
                }
            }
            if (res2 != 0) {
                sprintf(buf, "pic_icbs_sl%02d_%02d", row + 1, i);
                PaneSetTexPaletteByName(mSelfLayout, buf, res2);
            }
            u16 iconId = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", gridIdx);
            TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(iconId), 0));
            if (res3 != 0) {
                sprintf(buf, "pic_ic_sl%02d_%02d", row + 1, i);
                PaneSetTexPaletteByName(mSelfLayout, buf, res3);
                CColorS10 black = PaneMatGetS16QuadByName(mSelfLayout, buf, 0);
                CColorS10 white = PaneMatGetS16QuadByName(mSelfLayout, buf, 1);
                if (charSkills->linkSlots[row].entries[i].word == 0) {
                    CColorS10* whiteColor = &CColorS10(0xf0, 0xf0, 0xeb, white.a);
                    CColorS10* blackColor = &CColorS10(0xf0, 0xf0, 0xeb, black.a);
                    PaneMatSetTevColorsByName(mSelfLayout, buf, blackColor, whiteColor);
                } else {
                    CColorS10* whiteColor = &CColorS10(0x2a, 0x22, 0x18, white.a);
                    CColorS10* blackColor = &CColorS10(0x2a, 0x22, 0x18, black.a);
                    PaneMatSetTevColorsByName(mSelfLayout, buf, blackColor, whiteColor);
                }
            }
            sprintf(buf, "pic_msk_sl%02d_%02d", row + 1, i);
            mSelfLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(false);
            nw4r::lyt::Layout* cellLayout = cells[row][i - 1].mpLayout;
            nw4r::lyt::AnimTransform* anim = cells[row][i - 1].mpAnimTrans;
            anim->SetFrame(0.0f);
            cellLayout->Animate(0);
            if (charSkills->linkSlots[row].entries[i].word == 0) {
                if (i == 1) {
                    s32 cost = charSkills->mRowSp[row];
                    f32 paid = cost;
                    f32 required = value;
                    f32 ratio = cost != 0 ? paid / required : 0.0f;
                    f32 lastFrame = anim->GetFrameSize() - 1.0f;
                    anim->SetFrame(lastFrame * ratio);
                    cellLayout->Animate(0);
                } else if (charSkills->linkSlots[row].GetEntry(i - 1)->word != 0) {
                    s32 cost = charSkills->mRowSp[row];
                    f32 paid = cost;
                    f32 required = value;
                    f32 ratio = cost != 0 ? paid / required : 0.0f;
                    f32 lastFrame = anim->GetFrameSize() - 1.0f;
                    anim->SetFrame(lastFrame * ratio);
                    cellLayout->Animate(0);
                }
            } else {
                anim->SetFrame(anim->GetFrameSize() - 1.0f);
                cellLayout->Animate(0);
            }
            sprintf(buf, "pic_curs_sl%02d_%02d", row + 1, i);
            mSelfLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(false);
            cellLayout->GetRootPane()->FindPaneByName("pic_lock00", true)->SetVisible(false);
            cellLayout->GetRootPane()->FindPaneByName("pic_lock01", true)->SetVisible(false);
            cellLayout->GetRootPane()->FindPaneByName("pic_lock02", true)->SetVisible(false);
            cellLayout->GetRootPane()->FindPaneByName("pic_lock03", true)->SetVisible(false);
            cellLayout->GetRootPane()->FindPaneByName("pic_lock04", true)->SetVisible(false);
            switch (v1) {
            case 1: cellLayout->GetRootPane()->FindPaneByName("pic_lock00", true)->SetVisible(true); break;
            case 2: cellLayout->GetRootPane()->FindPaneByName("pic_lock01", true)->SetVisible(true); break;
            case 3: cellLayout->GetRootPane()->FindPaneByName("pic_lock02", true)->SetVisible(true); break;
            case 4: cellLayout->GetRootPane()->FindPaneByName("pic_lock03", true)->SetVisible(true); break;
            case 5: cellLayout->GetRootPane()->FindPaneByName("pic_lock04", true)->SetVisible(true); break;
            }
        }
    }
}

// Fills the page with the skills of a friend and marks the ones that can be linked.
void UI::CPassiveSkillLine::updateLearnGrid() {
    mSelfLayout->GetRootPane()->FindPaneByName("nul_fc_slpt", true)->SetVisible(true);
    mSelfLayout->GetRootPane()->FindPaneByName("pic_fcbs_sl00", true)->SetVisible(false);
    char bufB[0x20];
    char bufA[0x20];
    u8 entry2 = getPartyPcId(mPartyIndex);
    u8 id = entry2;
    u8 catBase = (id - 1) * 8;
    u8 v = 0;
    u8 cnt = 0;
    for (u8 idx = 0; idx < mFriendCount; idx++) {
        u8 entry = mFriendIds[idx];
        if (entry == id) {
            continue;
        }
        if (cnt == mLinkRow) {
            entry2 = entry;
            for (u8 i = 1; i <= 5; i++) {
                if (i == mLinkSlot + 1) {
                    sprintf(bufB, "rvs_effect%02d", i);
                    v = BdatGetU8Direct(gpPassiveSkillIconBdat, bufB, catBase + entry);
                    break;
                }
            }
            break;
        }
        cnt++;
        if (cnt >= 6) {
            break;
        }
    }
    mFriendId = entry2;
    u16 msgId = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", entry2);
    const char* tplName = MakeTplNameSysFile(msgId);
    TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, tplName, 0));
    if (res != 0) {
        PaneSetTexPaletteByName(mSelfLayout, "pic_fc_pt00", res);
    }
    for (u8 i = 1; i <= 5; i++) {
        sprintf(bufA, "mf20_skl01_pc%02dcat%02d.tpl", entry2, i);
        TPLPalette* res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, bufA, 0));
        if (res2 != 0) {
            sprintf(bufA, "pic_cat%02d", i);
            PaneSetTexPaletteByName(mSelfLayout, bufA, res2);
        }
    }
    mHasFriendCat04 = 0;
    mHasFriendCat05 = 0;
    u8 flagRow = (entry2 - 1) * 5 + 4;
    u8 nextRow = entry2 * 5;
    u8 vv = BdatGetU8Direct(gpPassiveSkillValueBdat, "flag", flagRow);
    if (getGameFlag(vv + FLAG_PASSIVE_SKILL) != 0) {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat04", true)->SetVisible(true);
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs02.tpl", 0));
        if (res3 != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis02", res3);
        }
        mHasFriendCat04 = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat04", true)->SetVisible(false);
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs04.tpl", 0));
        if (res3 != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis02", res3);
        }
    }
    u8 vv2 = BdatGetU8Direct(gpPassiveSkillValueBdat, "flag", nextRow);
    if (getGameFlag(vv2 + FLAG_PASSIVE_SKILL) != 0) {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat05", true)->SetVisible(true);
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs03.tpl", 0));
        if (res3 != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis03", res3);
        }
        mHasFriendCat05 = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat05", true)->SetVisible(false);
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs05.tpl", 0));
        if (res3 != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis03", res3);
        }
    }
    cf::CActorParamStatusTable* charSkills = cf::CtrlObjectParamWork::getCharEntry(entry2)->getStatusTable();
    for (u8 row = 0; row < 5; row++) {
        sprintf(bufB, "pic_ef%02d_00", row + 1);
        nw4r::lyt::Pane* paneA = mSelfLayout->GetRootPane()->FindPaneByName(bufB, true);
        sprintf(bufB, "pic_ef%02d_01", row + 1);
        nw4r::lyt::Pane* paneB = mSelfLayout->GetRootPane()->FindPaneByName(bufB, true);
        paneA->SetVisible(false);
        paneB->SetVisible(false);
    }
    for (u8 row = 0; row < 5; row++) {
        for (u8 i = 1; i <= 5; i++) {
            u8 gridIdx = i + row * 5 + (entry2 - 1) * 25;
            u8 v1 = BdatGetU8Direct(gpPassiveSkillBdat, "shape", gridIdx);
            u8 v2 = BdatGetU8Direct(gpPassiveSkillBdat, "target", gridIdx);
            BdatGetU8Direct(gpPassiveSkillBdat, "point_PP", gridIdx);
            TPLPalette* res2 = 0;
            if (charSkills->linkSlots[row].entries[i].word == 0) {
                switch (v1) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c04.tpl", 0)); break;
                }
            } else if (v2 == 1) {
                switch (v1) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a04.tpl", 0)); break;
                }
            } else {
                switch (v1) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b04.tpl", 0)); break;
                }
            }
            if (res2 != 0) {
                sprintf(bufB, "pic_icbs_sl%02d_%02d", row + 1, i);
                PaneSetTexPaletteByName(mSelfLayout, bufB, res2);
            }
            u16 msgId2 = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", gridIdx);
            res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(msgId2), 0));
            if (res2 != 0) {
                sprintf(bufB, "pic_ic_sl%02d_%02d", row + 1, i);
                PaneSetTexPaletteByName(mSelfLayout, bufB, res2);
                CColorS10 black = PaneMatGetS16QuadByName(mSelfLayout, bufB, 0);
                CColorS10 white = PaneMatGetS16QuadByName(mSelfLayout, bufB, 1);
                if (charSkills->linkSlots[row].entries[i].word == 0) {
                    CColorS10* whiteColor = &CColorS10(0xf0, 0xf0, 0xeb, white.a);
                    CColorS10* blackColor = &CColorS10(0xf0, 0xf0, 0xeb, black.a);
                    PaneMatSetTevColorsByName(mSelfLayout, bufB, blackColor, whiteColor);
                } else {
                    CColorS10* whiteColor = &CColorS10(0x2a, 0x22, 0x18, white.a);
                    CColorS10* blackColor = &CColorS10(0x2a, 0x22, 0x18, black.a);
                    PaneMatSetTevColorsByName(mSelfLayout, bufB, blackColor, whiteColor);
                }
            }
            sprintf(bufB, "pic_msk_sl%02d_%02d", row + 1, i);
            mSelfLayout->GetRootPane()->FindPaneByName(bufB, true)->SetVisible(charSkills->linkSlots[row].entries[i].word == 0);
            switch (v1) {
            case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_lck00.tpl", 0)); break;
            case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_lck01.tpl", 0)); break;
            case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_lck02.tpl", 0)); break;
            case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_lck03.tpl", 0)); break;
            case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_lck04.tpl", 0)); break;
            }
            if (res2 != 0) {
                nw4r::lyt::Pane* lockPane = mSelfLayout->GetRootPane()->FindPaneByName(bufB, true);
                if (lockPane != 0) {
                    PaneSetTexPaletteByName(mSelfLayout, bufB, res2);
                    CColorS10 black = PaneMatGetS16QuadByName(mSelfLayout, bufB, 0);
                    CColorS10 white = PaneMatGetS16QuadByName(mSelfLayout, bufB, 1);
                    PaneMatSetTevColors(lockPane, &CColorS10(0, 0, 0, black.a), &CColorS10(0, 0, 0, white.a));
                    lockPane->SetAlpha(0xa0);
                }
            }

            // Cursor frame: shown on the cells of the selected shape and on
            // the cells the current character has already linked.
            sprintf(bufB, "pic_curs_sl%02d_%02d", row + 1, i);
            mSelfLayout->GetRootPane()->FindPaneByName(bufB, true)->SetVisible(v1 == v);
            u8 ch = getPartyPcId(mPartyIndex);
            u8 tab = mFriendId;
            CPcKizunaSlot* linked =
                &cf::CtrlObjectParamWork::getCharEntry(ch)->mStatusTable.charSlots[sPassiveSkillCharRows[ch - 1][tab - 1]];
            BOOL found = FALSE;
            for (u8 slot = 1; slot <= 5; slot++) {
                u32 skill = linked->entries[slot].word;
                if (skill == gridIdx) {
                    found = TRUE;
                    mSelfLayout->GetRootPane()->FindPaneByName(bufB, true)->SetVisible(true);
                    break;
                }
            }
            mCanLink[row][i - 1] = 0;
            if (mSelfLayout->GetRootPane()->FindPaneByName(bufB, true)->IsVisible() != 0) {
                sprintf(bufB, "pic_curs_sl%02d_%02d", row + 1, i);
                nw4r::lyt::Pane* cursorPane = mSelfLayout->GetRootPane()->FindPaneByName(bufB, true);
                if (found) {
                    TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_curs03.tpl", 0));
                    if (tex != 0) {
                        PaneSetTexPalette(cursorPane, tex);
                        PaneMatSetTevColors(cursorPane, &CColorS10(0x48, 0x3a, 0x21, 0), &CColorS10(0xff, 0xff, 0xfa, 0xff));
                    }
                } else {
                    // Link points left to the character once the selected slot is empty, against the cost of this skill.
                    cf::CActorParamStatusTable* own = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex))->getStatusTable();
                    int used = 0;
                    for (u8 r = 0; r < 6; r++) {
                        for (u8 s = 1; s <= 5; s++) {
                            if (own->getCharSlot(r)->GetEntry(s)->word != 0) {
                                used += BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", own->getCharSlot(r)->GetEntry(s)->word);
                            }
                        }
                    }
                    u8 ownCh = getPartyPcId(mPartyIndex);
                    u8 ownRow = sPassiveSkillCharRows[ownCh - 1][mFriendId - 1];
                    if (own->charSlots[ownRow].GetEntry(mLinkSlot + 1)->word != 0) {
                        used -= BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", own->charSlots[ownRow].GetEntry(mLinkSlot + 1)->word);
                    }
                    int remaining = own->mLinkPoints;
                    remaining -= used;
                    u16 cost = BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", (u8)(i + row * 5 + (mFriendId - 1) * 25));
                    sprintf(bufB, "pic_msk_sl%02d_%02d", row + 1, i);
                    if (remaining >= cost && mSelfLayout->GetRootPane()->FindPaneByName(bufB, true)->IsVisible() == 0) {
                        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_curs01.tpl", 0));
                        if (tex != 0) {
                            PaneSetTexPalette(cursorPane, tex);
                            PaneMatSetTevColors(cursorPane, &CColorS10(0xff, 0xff, 0xfa, 0), &CColorS10(0xff, 0xff, 0xfa, 0xff));
                        }
                        mCanLink[row][i - 1] = 1;
                    } else {
                        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_curs02.tpl", 0));
                        if (tex != 0) {
                            PaneSetTexPalette(cursorPane, tex);
                            PaneMatSetTevColors(cursorPane, &CColorS10(0xaa, 0x19, 0x19, 0), &CColorS10(0xff, 0xff, 0xfa, 0xff));
                        }
                    }
                }
            }
        }
    }
}

// Fills the friend page: for every other party member the face and the five link slots with their icons and colours.
void UI::CPassiveSkillLine::refreshLearnGrid() {
    u8 id = getPartyPcId(mPartyIndex);
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(id)->mStatusTable;
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt01", true)->SetVisible(false);
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt02", true)->SetVisible(false);
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt03", true)->SetVisible(false);
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt04", true)->SetVisible(false);
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt05", true)->SetVisible(false);
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt06", true)->SetVisible(false);
    u8 catBase = (id - 1) * 8;
    char buf[0x20];
    u8 slotCount = 0;
    for (u8 idx = 0; idx < mFriendCount; idx++) {
        u8 entry = mFriendIds[idx];
        if (entry == id) {
            continue;
        }
        sprintf(buf, "nul_pt%02d", slotCount + 1);
        mFriendLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(true);
        u16 msgId = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", entry);
        char* texName = MakeTplNameSysFile(msgId);
        TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, 0));
        if (res != 0) {
            sprintf(buf, "pic_fc_pt%02d", slotCount + 1);
            PaneSetTexPaletteByName(mFriendLayout, buf, res);
        }
        u8 row = sPassiveSkillCharRows[id - 1][entry - 1];
        u8 learnedCount = 0;
        for (u8 s = 1; s <= 5; s++) {
            sprintf(buf, "rvs_effect%02d", s);
            u8 v = BdatGetU8Direct(gpPassiveSkillIconBdat, buf, catBase + entry);
            CPcKizunaSlotEntry* learnCell = charSkills->charSlots[row].GetEntry(s);
            TPLPalette* res2 = 0;
            TPLPalette* res3;
            if ((learnCell->byte14 & 1) == 0) {
                switch (v) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_e00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_e01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_e02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_e03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_e04.tpl", 0)); break;
                }
                res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0));
            } else if (learnCell->word != 0) {
                u8 v2 = BdatGetU8Direct(gpPassiveSkillBdat, "target", learnCell->word);
                if (v2 == 1) {
                    switch (v) {
                    case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a00.tpl", 0)); break;
                    case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a01.tpl", 0)); break;
                    case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a02.tpl", 0)); break;
                    case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a03.tpl", 0)); break;
                    case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a04.tpl", 0)); break;
                    }
                } else if (v2 == 2) {
                    switch (v) {
                    case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b00.tpl", 0)); break;
                    case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b01.tpl", 0)); break;
                    case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b02.tpl", 0)); break;
                    case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b03.tpl", 0)); break;
                    case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b04.tpl", 0)); break;
                    }
                }
                msgId = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", learnCell->word);
                texName = MakeTplNameSysFile(msgId);
                res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, 0));
            } else {
                switch (v) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_d00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_d01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_d02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_d03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_d04.tpl", 0)); break;
                }
                res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0));
            }
            if (res2 != 0) {
                sprintf(buf, "pic_icbs_pt%02d_%02d", slotCount + 1, s);
                PaneSetTexPaletteByName(mFriendLayout, buf, res2);
            }
            if (res3 != 0) {
                sprintf(buf, "pic_ic_pt%02d_%02d", slotCount + 1, s);
                PaneSetTexPaletteByName(mFriendLayout, buf, res3);
                CColorS10 black = PaneMatGetS16QuadByName(mFriendLayout, buf, 0);
                CColorS10 white = PaneMatGetS16QuadByName(mFriendLayout, buf, 1);
                if ((learnCell->byte14 & 1) == 0) {
                    CColorS10* whiteColor = &CColorS10(0xf0, 0xf0, 0xeb, white.a);
                    CColorS10* blackColor = &CColorS10(0xf0, 0xf0, 0xeb, black.a);
                    PaneMatSetTevColorsByName(mFriendLayout, buf, blackColor, whiteColor);
                } else {
                    CColorS10* whiteColor = &CColorS10(0x2a, 0x22, 0x18, white.a);
                    CColorS10* blackColor = &CColorS10(0x2a, 0x22, 0x18, black.a);
                    PaneMatSetTevColorsByName(mFriendLayout, buf, blackColor, whiteColor);
                }
            }
            if (s > 1 && (learnCell->byte14 & 1) != 0) {
                learnedCount++;
            }
        }
        sprintf(buf, "pic_line_pt%02d", slotCount + 1);
        nw4r::lyt::Pane* pane = mFriendLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::lyt::Size pos = pane->GetSize();
        pos.height = mLineHeight + 43.0f * learnedCount;
        pane->SetSize(pos);

        slotCount++;
        if (slotCount >= 6) {
            break;
        }
    }
}

// Move the cursor to the selected cell of the open screen and redraw its
// detail panes.
void UI::CPassiveSkillLine::updateStatePanes() {
    char buf[0x20];
    CPcKizunaSlot* rec;
    if (mState <= PASSIVE_SKILL_STATE_OPENED) {
        if (mSelfSlot == 0) {
            sprintf(buf, "pic_cat%02d", mSelfRow + 1);
            mSlotCur.syncSlotPanes(0);
        } else {
            sprintf(buf, "pic_icbs_sl%02d_%02d", mSelfRow + 1, mSelfSlot);
            mSlotCur.syncSlotPanes(1);
        }
        nw4r::lyt::Pane* cell = mSelfLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::lyt::Pane* scale = mSelfLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(cell, scale, mSelfLayout->GetRootPane());
        mSlotCur.setPos(pos);
        s8 col = mSelfSlot;
        if (col != 0) {
            u8 id = getPartyPcId(mPartyIndex);
            mInfo.refreshSkillCell(1, id, mSelfRow, col - 1, 0);
        } else {
            u8 row = mSelfRow;
            u8 id = getPartyPcId(mPartyIndex);
            char valueBuf[0x20];
            u8 idx = (u8)(row + (id - 1) * 5 + 1);
            char* text = BdatGetPtrDirect(gpPassiveSkillCharBdat, "name", idx);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_nm01", text, 0);
            text = BdatGetPtrDirect(gpPassiveSkillCharBdat, "help", idx);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp01", text, 0);
            text = BdatTouchStringCell("MNU_passive", "name", PASSIVE_MSG_TYPE_1);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp02", text, 0);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value03", "", 0);
            u8 v1 = BdatGetU8Direct(gpPassiveSkillValueBdat, "skill", idx);
            text = BdatGetPtrDirect(gpPassiveSkillEffectBdat, "name", v1);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp03", text, 0);
            u8 v2 = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", v1);
            rec = &cf::CtrlObjectParamWork::getCharEntry(id)->mStatusTable.linkSlots[row];
            u8 i, found;
            for (found = 1, i = 1; i <= 5; i++) {
                if (rec->entries[i].word == 0) {
                    sprintf(valueBuf, "val%d", i);
                    u8 v3 = BdatGetU8Direct(gpPassiveSkillValueBdat, valueBuf, idx);
                    if (v3 != 0 && rec->entries[i].word != 0xe && rec->entries[i].word != 0x4b &&
                        rec->entries[i].word != 0xa5 && rec->entries[i].word != 0xc8) {
                        char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
                        LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04", t12, 0);
                        char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
                        if (v2 == 1) {
                            sprintf(valueBuf, "%d", v3);
                        } else {
                            sprintf(valueBuf, "%d%s", v3, t6);
                        }
                        LayoutSetTextBoxText(mInfo.mpLayout, "txt_value04", valueBuf, 0);
                    } else {
                        LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04", "", 0);
                        LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value04", "", 0);
                    }
                    found = 0;
                    break;
                }
            }
            if (found != 0) {
                u8 v3 = BdatGetU8Direct(gpPassiveSkillValueBdat, "val6", idx);
                if (v3 != 0) {
                    char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
                    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04", t12, 0);
                    char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
                    if (v2 == 1) {
                        sprintf(valueBuf, "%d", v3);
                    } else {
                        sprintf(valueBuf, "%d%s", v3, t6);
                    }
                    LayoutSetTextBoxText(mInfo.mpLayout, "txt_value04", valueBuf, 0);
                } else {
                    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04", "", 0);
                    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value04", "", 0);
                }
            }
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp05", "", 0);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value05", "", 0);
            mInfo.refreshSP(id);
            mInfo.setCellMessage(0, row, 0);
        }
    } else if (mState <= PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        sprintf(buf, "pic_icbs_pt%02d_%02d", mLinkRow + 1, mLinkSlot + 1);
        mSlotCur.syncSlotPanes(1);
        nw4r::lyt::Pane* cell = mFriendLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::lyt::Pane* scale = mFriendLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(cell, scale, mFriendLayout->GetRootPane());
        mSlotCur.setPos(pos);
        u8 id = getPartyPcId(mPartyIndex);
        cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(id)->mStatusTable;
        u8 cnt = 0;
        u8 skill = 0;
        u8 notLearned = 0;
        for (u8 i = 0; i < mFriendCount; i++) {
            u8 entry = mFriendIds[i];
            if (entry == id) {
                continue;
            }
            if (cnt == mLinkRow) {
                u8 row = sPassiveSkillCharRows[id - 1][entry - 1];
                CPcKizunaSlotEntry* rec = &charSkills->charSlots[row].entries[mLinkSlot + 1];
                skill = rec->word;
                notLearned = !(rec->byte14 & 1);
            }
            cnt++;
            if (cnt >= 6) {
                break;
            }
        }
        mInfo.refreshSkillCell(3, id, skill, notLearned, mLinkSlot);
    } else if (mState <= PASSIVE_SKILL_STATE_CHOICE) {
        sprintf(buf, "pic_icbs_sl%02d_%02d", mFriendRow + 1, mFriendSlot + 1);
        mSlotCur.syncSlotPanes(1);
        nw4r::lyt::Pane* cell = mSelfLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::lyt::Pane* scale = mSelfLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(cell, scale, mSelfLayout->GetRootPane());
        mSlotCur.setPos(pos);
        u8 id = getPartyPcId(mPartyIndex);
        mInfo.refreshSkillCell(2, mFriendId, mFriendRow, mFriendSlot, id);
    }
}

// Whether the skill under the cursor can be linked.
int UI::CPassiveSkillLine::canLinkCell() {
    return mCanLink[mFriendRow][mFriendSlot];
}

// Whether the link slot under the cursor is open.
int UI::CPassiveSkillLine::isLearned() {
    u8 id = getPartyPcId(mPartyIndex);
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(id)->mStatusTable;
    const u8* table = sPassiveSkillCharRows[id - 1];
    u8 count = mFriendCount;
    u8 i = 0;
    for (u8 j = 0; j < count; j++) {
        u8 entry = mFriendIds[j];
        if (entry == id) {
            continue;
        }
        if (i == mLinkRow) {
            u8 row = table[entry - 1];
            CPcKizunaSlotEntry* slot = charSkills->charSlots[row].GetEntry(mLinkSlot + 1);
            if ((slot->byte14 & 1) != 0) {
                return 1;
            }
        }
        i++;
        if (i >= 6) {
            break;
        }
    }
    return 0;
}

// Whether the link slot under the cursor holds a skill.
int UI::CPassiveSkillLine::isOccupied() {
    u8 id = getPartyPcId(mPartyIndex);
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(id)->mStatusTable;
    const u8* table = sPassiveSkillCharRows[id - 1];
    u8 count = mFriendCount;
    u8 i = 0;
    for (u8 j = 0; j < count; j++) {
        u8 entry = mFriendIds[j];
        if (entry == id) {
            continue;
        }
        if (i == mLinkRow) {
            u8 row = table[entry - 1];
            CPcKizunaSlotEntry* slot = charSkills->charSlots[row].GetEntry(mLinkSlot + 1);
            if (slot->word != 0) {
                return 1;
            }
        }
        i++;
        if (i >= 6) {
            break;
        }
    }
    return 0;
}

#include "kyoshin/cf/object/CfObjectObj.hpp" // getCfObjectPc

// Takes off the armour that was only allowed by the lost skill (0x85 for arm_type 3, 0x84 for arm_type 2) and
// updates the models.
void UI::CPassiveSkillLine::syncEquipState() {
    u8 charId = getPartyPcId(mPartyIndex);
    cf::CtrlObjectParamEntry* data =
        cf::CtrlObjectParamWork::getCharEntry(charId);
    s16 ids[5];
    ids[0] = data->equip.items[0];
    ids[1] = data->equip.items[1];
    ids[2] = data->equip.items[2];
    ids[3] = data->equip.items[3];
    ids[4] = data->equip.items[4];
    u8 cats[5] = {4, 5, 6, 7, 8};
    for (u8 i = 0; i < 5; i++) {
        s16 v = ids[i];
        if (v == -1) {
            continue;
        }
        int b = cats[i];
        CItemData* item = CItemBlock::getKindItem(b, v);
        if (item == 0 || item->mBits == 0) {
            continue;
        }
        u16 cat = BdatGetItemId(item->mWord.mId);
        u8 flag = 0;
        u8 result = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", cat);
        if (mLostArmorSkill == 0x85) {
            if (result == 3) {
                flag = 1;
            }
        } else if (mLostArmorSkill == 0x84 && result == 2) {
            flag = 1;
        }
        if (flag != 0) {
            switch (b) {
            case 4:
                data->setEquipSlot0(-1);
                break;
            case 5:
                data->setEquipSlot1(-1);
                break;
            case 6:
                data->setEquipSlot2(-1);
                break;
            case 7:
                data->setEquipSlot3(-1);
                break;
            case 8:
                data->setEquipSlot4(-1);
                break;
            }
        }
    }
    data->syncParamFromActor();
    if (mPartyIndex < 3) {
        u32 names[3] = {0x10, 0x100000, 0x200000};
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(names[mPartyIndex], 0);
        if (holder.get()->mObjList.mCount >= 1) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
            cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(slot->object);
            if (move != 0) {
                cf::CfObjectPc* pc = getCfObjectPc(move);
                if (pc != 0) {
                    pc->setupFrame(0);
                }
            }
        }
    }
}

// Puts the 25 cells on the panes that mark their places.
void UI::CPassiveSkillLine::refreshGridPositions() {
    char buf[0x28];
    u8 row;
    u8 col;
    for (row = 0; row < 5; row++) {
        for (col = 0; col < 5; col++) {
            UI::CPSkillGridCell* cell = &cells[row][col];
            sprintf(buf, "pic_icbs_sl%02d_%02d", row + 1, col + 1);
            nw4r::lyt::Pane* pane =
                mSelfLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::math::VEC3 pos = AccumPaneWorldPosB(pane);
            cell->mpLayout->GetRootPane()->FindPaneByName(
                    "pic_lock00", true)->SetTranslate(pos);
            cell->mpLayout->GetRootPane()->FindPaneByName(
                    "pic_lock01", true)->SetTranslate(pos);
            cell->mpLayout->GetRootPane()->FindPaneByName(
                    "pic_lock02", true)->SetTranslate(pos);
            cell->mpLayout->GetRootPane()->FindPaneByName(
                    "pic_lock03", true)->SetTranslate(pos);
            cell->mpLayout->GetRootPane()->FindPaneByName(
                    "pic_lock04", true)->SetTranslate(pos);
            cell->mpLayout->Animate(0);
        }
    }
}

// Fades the lock pictures of the cells together with the page.
void UI::CPassiveSkillLine::refreshGridAlpha() {
    u8 v = mSelfLayout->GetRootPane()
                ->FindPaneByName("nul_all", true)
                ->GetAlpha();
    // The pane alpha is a byte fraction of 255.
    f32 f = (f32)v;
    f /= 255.0f;
    if (f > 1.0f) {
        f = 1.0f;
    } else {
        f32 zero = 0.0f;
        if (f < zero) {
            f = zero;
        }
    }
    UI::CPSkillGridCell* cellRow;
    s32 scaled = (s32)(160.0f * f);
    for (u8 row = 0; row < 5; row++) {
        cellRow = &cells[row][0];
        for (u8 col = 0; col < 5; col++) {
            cellRow[col].mpLayout->GetRootPane()
                ->FindPaneByName("pic_lock00", true)
                ->SetAlpha((u8)scaled);
            cellRow[col].mpLayout->GetRootPane()
                ->FindPaneByName("pic_lock01", true)
                ->SetAlpha((u8)scaled);
            cellRow[col].mpLayout->GetRootPane()
                ->FindPaneByName("pic_lock02", true)
                ->SetAlpha((u8)scaled);
            cellRow[col].mpLayout->GetRootPane()
                ->FindPaneByName("pic_lock03", true)
                ->SetAlpha((u8)scaled);
            cellRow[col].mpLayout->GetRootPane()
                ->FindPaneByName("pic_lock04", true)
                ->SetAlpha((u8)scaled);
            cellRow[col].mpLayout->Animate(0);
        }
    }
}

// How often the character has the skill, own and linked ones counted.
u8 UI::CPassiveSkillLine::countSkillId(int id) {
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex))->mStatusTable;
    u8 count = 0;
    CPcKizunaSlot* rec;
    for (u8 row = 0; row < 5; row++) {
        rec = &charSkills->linkSlots[row];
        for (u8 slot = 1; slot <= 5; slot++) {
            if (rec->entries[slot].word != 0) {
                u16 cell = rec->entries[slot].field04;
                if (cell == id) {
                    count++;
                }
            }
        }
    }
    for (u8 row = 0; row < 6; row++) {
        rec = &charSkills->charSlots[row];
        for (u8 slot = 1; slot <= 5; slot++) {
            if (rec->entries[slot].word != 0) {
                u16 cell = rec->entries[slot].field04;
                if (cell == id) {
                    count++;
                }
            }
        }
    }
    return count;
}

// The window and the line are filled once the files are loaded.
UI::CPassiveSkill::CPassiveSkill()
    : mArcFile(0), mBdatFile(0), mArcResAcc(0), mLoaded(0), mState(PASSIVE_MENU_STATE_CLOSED), mReady(0),
      mIdle(1), mLine(0), mSysWin(0) {}

UI::CPassiveSkill::~CPassiveSkill() {}

#include "kyoshin/KyoshinHeap.hpp"

// Loads the menu files. The affinity of each of the 21 pairs opens one to five link slots on both sides, at 1000,
// 2000, 3000 and 5000 points.
void UI::CPassiveSkill::loadSkillData() {
    UI::CPassiveSkill* obj = this;
    obj->mArcFile = CDeviceFile::readFile(
        (mtl::ALLOC_HANDLE)mtl::MemManager::getHandleMEM2(), "menu/jp/PassiveSkill.arc",
        obj, 0, 0);
    obj->mBdatFile = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_psv.bin",
        obj, 0, 0);

    obj->mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
    obj->mSysWin.loadSystemArc();
    for (u8 i = 1; i <= 0x15; i++) {
        u8 ch = (u8)(i + 0x28);
        u16 v = getGameFlag(ch);
        u8 b1 = 0;
        u8 b0 = 0;
        FetchRelatePair(&b1, &b0, ch);

        cf::CActorParamStatusTable* charSkills1 = &cf::CtrlObjectParamWork::getCharEntry(b1)->mStatusTable;
        u8 cat1 = 0;
        u8 row1 = sPassiveSkillCharRows[b1 - 1][b0 - 1];
        if (v < 3000) {
            if (v < 2000) {
                if (v < 1000) {
                    cat1 = 1;
                } else {
                    cat1 = 2;
                }
            } else {
                cat1 = 3;
            }
        } else if (v < 10001) {
            if (v < 5000) {
                cat1 = 4;
            } else {
                cat1 = 5;
            }
        }
        for (u8 s = 1; s <= cat1; s++) {
            CPcKizunaSlotEntry* entry = charSkills1->charSlots[row1].GetEntry(s);
            if ((entry->byte14 & 1) == 0) {
                entry->byte14 |= 1;
            }
        }

        cf::CActorParamStatusTable* charSkills2 = &cf::CtrlObjectParamWork::getCharEntry(b0)->mStatusTable;
        u8 cat2 = 0;
        u8 row2 = sPassiveSkillCharRows[b0 - 1][b1 - 1];
        if (v < 3000) {
            if (v < 2000) {
                if (v < 1000) {
                    cat2 = 1;
                } else {
                    cat2 = 2;
                }
            } else {
                cat2 = 3;
            }
        } else if (v < 10001) {
            if (v < 5000) {
                cat2 = 4;
            } else {
                cat2 = 5;
            }
        }
        for (u8 s = 1; s <= cat2; s++) {
            CPcKizunaSlotEntry* entry = charSkills2->charSlots[row2].GetEntry(s);
            if ((entry->byte14 & 1) == 0) {
                entry->byte14 |= 1;
            }
        }
    }
}
void UI::CPassiveSkill::update() {
    UI::CPassiveSkill* obj = this;
    // Two early returns and a switch: a joined condition or if/else changes the branches.
    if (obj->mLoaded == 0) {
        return;
    }
    if (obj->mState == PASSIVE_MENU_STATE_CLOSED) {
        return;
    }
    switch (obj->mState) {
    case PASSIVE_MENU_STATE_OPENING:
        obj->finishOpen();
        break;
    case PASSIVE_MENU_STATE_CLOSING:
        obj->finishClose();
        break;
    }
    obj->mLine.update();
}

void UI::CPassiveSkill::draw(nw4r::lyt::DrawInfo* drawInfo) {
    UI::CPassiveSkill* obj = this;
    if (obj->mLoaded == 0) {
        return;
    }
    if (obj->mState == PASSIVE_MENU_STATE_CLOSED) {
        return;
    }
    return obj->mLine.draw(drawInfo);
}

void UI::CPassiveSkill::teardown() {
    UI::CPassiveSkill* obj = this;
    CBdat::clearEntry(2);
    closeFileHandle(&obj->mArcFile);
    closeFileHandle(&obj->mBdatFile);
    obj->mLoaded = 0;
    obj->mLine.teardown();
    obj->mSysWin.termLayout();
    releaseArcResourceAccessor(obj->mArcResAcc);
    obj->mArcResAcc = 0;
    obj->mMemRegion.deleteRegion();
    for (u8 i = 1; i <= 8; i++) {
        cf::CtrlObjectParamWork::getCharEntry(i)->syncParamFromActorEx(1);
    }
}
int UI::CPassiveSkill::isReady() {
    UI::CPassiveSkill* obj = this;
    if (obj->mSysWin.isReady() != 0) {
        return obj->mReady;
    }
    return 0;
}

int UI::CPassiveSkill::isIdle() {
    UI::CPassiveSkill* obj = this;
    if (obj->mLine.isIdle() != 0) {
        return obj->mIdle;
    }
    return 0;
}

// Whether the friend page or the choice is shown.
u32 UI::CPassiveSkill::isFriendPage() {
    UI::CPassiveSkill* obj = this;
    return (u32)obj->mLine.mState >= UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_SELF_FADE_OUT;
}

// Opens the menu.
void UI::CPassiveSkill::open() {
    UI::CPassiveSkill* obj = this;
    if (obj->mState != PASSIVE_MENU_STATE_CLOSED) {
        return;
    }
    if (obj->mLine.mpSysWin == 0) {
        obj->mLine.mpSysWin = &obj->mSysWin;
    }
    obj->mState = PASSIVE_MENU_STATE_OPENING;
    obj->mIdle = 0;
    (obj->mLine).openRefresh();
}

// Closes the menu.
void UI::CPassiveSkill::close() {
    UI::CPassiveSkill* obj = this;
    if (obj->mState == PASSIVE_MENU_STATE_OPEN) {
        obj->mState = PASSIVE_MENU_STATE_CLOSING;
        obj->mIdle = 0;
        obj->mLine.startClose();
        playUISound(6);
    }
}
void UI::CPassiveSkill::confirm() {
    UI::CPassiveSkill* skill = this;
    // Cancel button: leaves the choice, or closes the system window.
    if (skill->mLine.mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
        skill->mLine.learnedClose();
    } else if (skill->mSysWin.isOpened() != 0) {
        skill->mLine.syswinAdvance();
    } else {
        skill->mLine.closeDispatch();
    }
}

void UI::CPassiveSkill::handleInput() {
    UI::CPassiveSkill* obj = this; obj->mLine.handleInput(); }
void UI::CPassiveSkill::cursorDown() {
    UI::CPassiveSkill* obj = this; (obj->mLine).cursorDown(); }
void UI::CPassiveSkill::cursorUp() {
    UI::CPassiveSkill* obj = this; obj->mLine.cursorUp(); }
void UI::CPassiveSkill::cursorRight() {
    UI::CPassiveSkill* obj = this; (obj->mLine).cursorRight(); }
void UI::CPassiveSkill::cursorLeft() {
    UI::CPassiveSkill* obj = this; obj->mLine.cursorLeft(); }
void UI::CPassiveSkill::incCharIdx() {
    UI::CPassiveSkill* obj = this; (obj->mLine).incCharIdx(); }
void UI::CPassiveSkill::decCharIdx() {
    UI::CPassiveSkill* obj = this; obj->mLine.decCharIdx(); }
void UI::CPassiveSkill::closeDispatch() {
    UI::CPassiveSkill* obj = this; obj->mLine.closeDispatch(); }

// Number of the button help for the current page. It depends on tutorial flag 0x33, on the page and on whether there
// is more than one party member; 0 while the system window is open, 0x5F while the arrows are shown.
u8 UI::CPassiveSkill::pickOpenState() {
    UI::CPassiveSkill* skill = this;
    if (skill->mSysWin.isOpened() != 0) {
        return 0;
    }
    if (skill->mLine.mInfo.mArrows.mVisible != 0) {
        return 0x5f;
    }
    u8 b = getPartyCount();
    int flag = (int)((u32)(1 - b) >> 31);
    {
        bool off = getGameFlag(FLAG_TUTORIAL + 0x33) == 0;
        if (off ||
            (getGameFlag(FLAG_GAME_CLEAR) != 0 && getGameFlag(FLAG_SCENARIO) < 0x38)) {
            u8 cell = skill->mLine.mState;
            if (cell == 0xf) {
                return 0x62;
            }
            if (cell >= 8) {
                return flag != 0 ? 0x61 : 0x64;
            }
            return flag != 0 ? 0x60 : 0x63;
        }
        u8 cell = skill->mLine.mState;
        if (cell == 0xf) {
            return 0x5c;
        }
        if (cell >= 8) {
            return flag != 0 ? 0x5b : 0x5e;
        }
        return flag != 0 ? 0x5a : 0x5d;
    }
}

void UI::CPassiveSkill::setArrowsVisible(u8 val) {
    UI::CPassiveSkill* obj = this; obj->mLine.mInfo.mArrows.mVisible = val; }
void UI::CPassiveSkill::confirmAcquire() {
    UI::CPassiveSkill* obj = this; obj->mLine.confirmAcquire(); }
s32 UI::CPassiveSkill::isSysWinOrChoice() {
    UI::CPassiveSkill* obj = this;
    if ((obj)->isSysWinOpened() != 0) {
        return 1;
    }
    return (obj->mLine.mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) ? 1 : 0;
}

// Must stay out of line: the original calls this short body.
__declspec(noinline) int UI::CPassiveSkill::isSysWinOpened() { return mSysWin.isOpened(); }  // noinline-ok: the original calls it from here on

// Mark the window closing (menu busy) / closed.
void UI::CPassiveSkill::finishOpen() {
    if ((s32)mLine.isIdle() != 0) {
        mState = PASSIVE_MENU_STATE_OPEN;
        mIdle = 1;
    }
}

// Mark the window closing (menu busy) / closed.
void UI::CPassiveSkill::finishClose() {
    if ((s32)mLine.isIdle() != 0) {
        mState = PASSIVE_MENU_STATE_CLOSED;
        mIdle = 1;
    }
}

// Once both files are loaded, opens the first link slot of all 21 pairs on both sides.
void UI::CPassiveSkill::learnAllSkills() {
    if (mArcResAcc == 0 || mBdatFile != 0) {
        return;
    }
    mReady = 1;
    mLoaded = 1;
    for (u8 i = 1; i <= 0x15; i++) {
            u8 ch = (u8)(i + 0x28);
            getGameFlag(ch);
            u8 b1 = 0;
            u8 b0 = 0;
            FetchRelatePair(&b1, &b0, ch);
            cf::CtrlObjectParamEntry* data1 = cf::CtrlObjectParamWork::getCharEntry(b1);
            u8 row1 = sPassiveSkillCharRows[b1 - 1][b0 - 1];
            CPcKizunaSlotEntry* rec1 = &data1->mStatusTable.charSlots[row1].entries[1];
            if ((rec1->byte14 & 1) == 0) {
                rec1->byte14 |= 1;
            }
            cf::CtrlObjectParamEntry* data2 = cf::CtrlObjectParamWork::getCharEntry(b0);
            u8 row2 = sPassiveSkillCharRows[b0 - 1][b1 - 1];
            CPcKizunaSlotEntry* rec2 = &data2->mStatusTable.charSlots[row2].entries[1];
            if ((rec2->byte14 & 1) == 0) {
                rec2->byte14 |= 1;
            }
    }
}

class CEventFile;

// The layout archive builds the line; the table file sets the six tables. learnAllSkills runs after both.
bool UI::CPassiveSkill::OnFileEvent(CEventFile* ev) {
    CFileHandle* handle = ev->mFileHandle;
    if (mArcFile == handle) {
        mMemRegion.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x40000,
            "CPassiveSkill", 0);
        CLayoutRegionScope guard(&mMemRegion);
        CFileHandle* fh = mArcFile;
        u8* buf = fh->mData;
        fh->mData = 0;
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(
            buf, "arc");

        mLine = UI::CPassiveSkillLine(mArcResAcc);
        mLine.rebuildLayouts();
        learnAllSkills();
        mArcFile = 0;
        mMemRegion.validateHeap();
        return 1;
    }

    if (mBdatFile == handle) {
        CFileHandle* fh2 = mBdatFile;
        u8* data = fh2->mData;
        fh2->mData = 0;
        CBdat::setBdatEntry(2, data);
        gpPassiveSkillHelpBdat = CBdat::getInstance()->getFP("MNU_PSskil");
        gpPassiveSkillCharBdat = CBdat::getInstance()->getFP("MNU_PSlink");
        gpPassiveSkillIconBdat = CBdat::getInstance()->getFP("MNU_PSset");
        gpPassiveSkillBdat = CBdat::getInstance()->getFP("BTL_PSVskill");
        gpPassiveSkillValueBdat = CBdat::getInstance()->getFP("BTL_PSVlink");
        gpPassiveSkillEffectBdat = CBdat::getInstance()->getFP("BTL_PSSlist");
        mBdatFile = 0;
        learnAllSkills();
        return 1;
    }
    return 0;
}

// Tables of the menu, set by OnFileEvent.
BdatHeader* gpPassiveSkillHelpBdat;
BdatHeader* gpPassiveSkillCharBdat;
BdatHeader* gpPassiveSkillIconBdat;
BdatHeader* gpPassiveSkillBdat;
BdatHeader* gpPassiveSkillValueBdat;
BdatHeader* gpPassiveSkillEffectBdat;

