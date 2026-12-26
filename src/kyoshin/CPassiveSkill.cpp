#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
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

#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/CUICfManager.hpp"

// The row of an affinity link in linkedSlots, by character and partner.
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

UI::CPassiveSkillCur::CPassiveSkillCur(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mpLayout(nullptr), mpAnimLoop(nullptr), mpAnimOn(nullptr),
      mActive(0), mVisible(1), field_16(0) {}

UI::CPassiveSkillCur::~CPassiveSkillCur() {}

// Creates the cursor, which loops from the start.
void UI::CPassiveSkillCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs05.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimLoop, mArcResAcc, "mf00_reg00_curs05_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimOn, mArcResAcc, "mf00_reg00_curs05_on.brlan");
    mpLayout->SetAnimationEnable(mpAnimOn, 0);
    mpLayout->SetAnimationEnable(mpAnimLoop, 1);
    mpLayout->Animate(0);
}
// Steps the opening or the looping animation.
void UI::CPassiveSkillCur::stepAnim() {
    if (mpLayout == nullptr) {
        return;
    }
    switch (mActive) {
    case 0:
        advanceAnimTransform(mpAnimLoop, 1.0f);
        break;
    case 1:
        finishOpenAnim();
        break;
    }
    mpLayout->Animate(0);
}
void UI::CPassiveSkillCur::releaseLayout() {
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

// Not in the retail image (nothing calls it, so the linker dropped it). Known from a 0.0f in the constant pool,
// from the state 1 that stepAnim handles and nothing sets, and from its counterpart CBaseCur::SetActive (CCur.cpp).
// name-guess.
void UI::CPassiveSkillCur::startOpenAnim() {
    mActive = 1;
    mpLayout->SetAnimationEnable(mpAnimLoop, 0);
    mpLayout->SetAnimationEnable(mpAnimOn, 1);
    mpAnimOn->SetFrame(0.0f);
}

// Shows only the cursor frame with this number; 0xFF hides both.
void UI::CPassiveSkillCur::setFrame(u8 frame) {
    const char* names[2] = {"nul_curs00", "nul_curs01"};
    for (u8 i = 0; i < 2; i++) {
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName(names[i], true);
        pane->SetVisible(i == frame);
    }
}
// After the opening animation, hides the cursor and goes back to the loop.
void UI::CPassiveSkillCur::finishOpenAnim() {
    if (advanceAnimTransform(mpAnimOn, 1.0f) != 0) {
        mActive = 0;
        mVisible = 1;
        mpLayout->SetAnimationEnable(mpAnimOn, 0);
        mpLayout->SetAnimationEnable(mpAnimLoop, 1);
        mpAnimLoop->SetFrame(0.0f);
    }
}
// The two arrows beside the character: they loop, and one lights up when the character changes.
PassiveSkillArrows::PassiveSkillArrows(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mpLayout(nullptr), mAnimLoop(nullptr), mAnimOn(nullptr), mArrowLeft(nullptr), mArrowRight(nullptr),
      mVisible(0), mIdle(true), mIsNext(0), mPhase(0) {}
// Creates the arrow layout and looks up its panes.
void PassiveSkillArrows::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf00_reg00_curs01.brlyt");
    bindLayoutAnimTransform(mpLayout, &mAnimLoop, mArcResAcc, "mf00_reg00_curs01_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mAnimOn, mArcResAcc, "mf00_reg00_curs01_on.brlan");
    mpLayout->SetAnimationEnable(mAnimOn, 0);
    mpLayout->SetAnimationEnable(mAnimLoop, 1);
    mpLayout->Animate(0);
    nw4r::lyt::Pane* pane0 =
        mpLayout->GetRootPane()->FindPaneByName("nul_00", true);
    pane0->SetVisible(false);
    mArrowLeft =
        mpLayout->GetRootPane()->FindPaneByName("pic_arrow01_l01", true);
    mArrowRight =
        mpLayout->GetRootPane()->FindPaneByName("pic_arrow01_r01", true);
    mArrowLeft->SetVisible(false);
    mArrowRight->SetVisible(false);
}
void PassiveSkillArrows::releaseLayout() {
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
}

void PassiveSkillArrows::step() {
    if (mVisible == 0) {
        return;
    }
    switch (mPhase) {
    case 0:
        stepLoop();
        break;
    case 1:
        stepOn();
        break;
    }
    mpLayout->Animate(0);
}

// Lights the right arrow. mIsNext is tested right after it is set; the original has the dead branch.
void PassiveSkillArrows::startNext() {
    if (mPhase == 1) {
        mAnimOn->SetFrame(0.0f);
        mIsNext = 1;
        if (mIsNext == 1) {
            mArrowRight->SetVisible(true);
        } else {
            mArrowRight->SetVisible(false);
            return;
        }
    } else {
        mIdle = false;
        mIsNext = 1;
    }
}

// Light the left arrow; the same dead branch as in startNext.
void PassiveSkillArrows::startPrev() {
    if (mPhase == 1) {
        mAnimOn->SetFrame(0.0f);
        mIsNext = 0;
        if (mIsNext != 0) {
            mArrowLeft->SetVisible(false);
            return;
        }
        mArrowLeft->SetVisible(true);
    } else {
        mIdle = false;
        mIsNext = 0;
    }
}

// Phase 0: loop, until startPrev or startNext clears mIdle; then switch to "_on" and show the arrow.
void PassiveSkillArrows::stepLoop() {
    advanceAnimTransform(mAnimLoop, 1.0f);
    if (mIdle) {
        return;
    }
    mpLayout->SetAnimationEnable(mAnimLoop, 0);
    mpLayout->SetAnimationEnable(mAnimOn, 1);
    mAnimOn->SetFrame(0.0f);
    mPhase = 1;
    if (mIsNext != 0) {
        mArrowRight->SetVisible(true);
    } else {
        mArrowLeft->SetVisible(true);
    }
}

// Phase 1: at the end of "_on" go back to the loop and hide both arrows.
void PassiveSkillArrows::stepOn() {
    if (advanceAnimTransform(mAnimOn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimOn, 0);
        mpLayout->SetAnimationEnable(mAnimLoop, 1);
        mAnimLoop->SetFrame(0.0f);
        mPhase = 0;
        mIdle = true;
        mArrowLeft->SetVisible(false);
        mArrowRight->SetVisible(false);
    }
}

// The arrow layout is created later, so its accessor is null here.
UI::CPassiveSkillInfo::CPassiveSkillInfo(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mpLayout(nullptr), mAnimIn(nullptr), mAnimInfoIn(nullptr), mAnimChange(nullptr),
      mState(UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_IDLE), mIdle(true), mInDone(1), mShowArrows(1), mChangeFrame(0.0f), mArrows(nullptr) {}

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
    if (battleFont02 != nullptr) {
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
                  "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp07",
                  "", nullptr);
    mArrows = PassiveSkillArrows(mArcResAcc);
    mArrows.initLayout();
    bool flag = false;
    u32 isZero = (getGameFlag(FLAG_TUTORIAL + 0x33) == 0);
    if (isZero) {
        // flag stays 0
    } else {
        u8 hideTree = 0;
        if (getGameFlag(FLAG_GAME_CLEAR) != 0 && getGameFlag(FLAG_SCENARIO) < 0x38) {
            hideTree = 1;
        }
        if (hideTree == 0) {
            flag = true;
        }
    }
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(
        "nul_sort", true);
    pane->SetVisible(flag);
    char* text = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x87);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", text, nullptr);
    const char* sel = cf::CfGameManager::isClassicController(-1)
                          ? "fileID_2"
                          : "fileID_1";
    u16 msgId = BdatGetU16ByTableKey("MNU_kyeassign", sel, 0x87);
    char* texName = MakeTplNameSysFile(msgId);
    TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
    if (res != nullptr) {
        PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", res);
        TPLHeader* header = res->descriptorArray->textureHeader;
        u16 width = header->width;
        u16 height = header->height;
        nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName(
            "pic_soatbtn", true);
        if (pane2 != nullptr) {
            pane2->SetSize(nw4r::lyt::Size(width, height));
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
    if (mpLayout == nullptr) {
        return;
    }
    switch (mState) {
    case PASSIVE_INFO_STATE_OPEN_START:
        stepOpenStart();
        break;
    case PASSIVE_INFO_STATE_OPEN_ANIM:
        stepOpenAnim();
        break;
    case PASSIVE_INFO_STATE_CLOSE_START:
        stepCloseStart();
        break;
    case PASSIVE_INFO_STATE_CLOSE_ANIM:
        stepCloseAnim();
        break;
    case PASSIVE_INFO_STATE_ADVANCE:
        stepAdvance();
        break;
    case PASSIVE_INFO_STATE_REWIND:
        stepRewind();
        break;
    }
    mpLayout->Animate(0);
    mArrows.step();
}

// Draws the window, and the arrows when they are shown.
void UI::CPassiveSkillInfo::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mpLayout == nullptr) {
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
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    (mArrows).releaseLayout();
}

// Starts the opening animation.
void UI::CPassiveSkillInfo::beginOpen() {
    mState = PASSIVE_INFO_STATE_OPEN_START;
    mIdle = false;
    mInDone = 0;
    mpLayout->BindAnimation(mAnimIn);
    mpLayout->SetAnimationEnable(mAnimIn, 1);
}

// Starts the closing animation.
void UI::CPassiveSkillInfo::beginClose() {
    mState = PASSIVE_INFO_STATE_CLOSE_START;
    mIdle = false;
    mInDone = 0;
    mpLayout->BindAnimation(mAnimInfoIn);
    mpLayout->SetAnimationEnable(mAnimInfoIn, 1);
}

// Starts the change animation.
void UI::CPassiveSkillInfo::startAdvance() {
    mState = PASSIVE_INFO_STATE_ADVANCE;
    mIdle = false;
    mpLayout->BindAnimation(mAnimChange);
    mpLayout->SetAnimationEnable(mAnimChange, 1);
}

// The same as startAdvance, with the animation running backwards.
void UI::CPassiveSkillInfo::startRewind() {
    mState = PASSIVE_INFO_STATE_REWIND;
    mIdle = false;
    mpLayout->BindAnimation(mAnimChange);
    mpLayout->SetAnimationEnable(mAnimChange, 1);
}

// Shows the faces of the previous and the next party member.
void UI::CPassiveSkillInfo::setFaces(u8 nextId, u8 prevId) {
    if (nextId == 0 || prevId == 0) {
        return;
    }
    BdatHeader* table = ::cf::CfBdat::spBtlPcListFileData;
    u16 nextIcon = BdatGetU16Direct(table, "tag_icon", nextId);
    u16 prevIcon = BdatGetU16Direct(table, "tag_icon", prevId);
    char* nextName = MakeTplNameSysFile(nextIcon);
    TPLPalette* nextFace = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, nextName, nullptr));
    if (nextFace != nullptr) {
        PaneSetTexPaletteByName(mpLayout, "pic_face02", nextFace);
    }
    char* prevName = MakeTplNameSysFile(prevIcon);
    TPLPalette* prevFace = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, prevName, nullptr));
    if (prevFace != nullptr) {
        PaneSetTexPaletteByName(mpLayout, "pic_face01", prevFace);
    }
}

// Fills the detail panes for the selected cell. spId: whose SP CELL_FRIEND_SKILL shows, the affinity for
// CELL_LINKED_SKILL. CELL_LINKED_SKILL has the skill in row (0 = none), and col tells that its slot is not open yet.
void UI::CPassiveSkillInfo::refreshSkillCell(u8 kind, u8 pcId, u8 row, u8 col, u8 spId) {
    switch (kind) {
    case CELL_LINK_SLOT: {
        char buf[0x20];
        u8 idx = row + (pcId - 1) * 5 + 1;
        char* text = BdatGetStrDirect(gpPassiveSkillCharBdat, "name", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", text, nullptr);
        text = BdatGetStrDirect(gpPassiveSkillCharBdat, "help", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", text, nullptr);
        text = BdatGetStrByTableKey("MNU_passive", "name", PASSIVE_MSG_TYPE_1);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", text, nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", nullptr);
        u8 effectId = BdatGetU8Direct(gpPassiveSkillValueBdat, "skill", idx);
        text = BdatGetStrDirect(gpPassiveSkillEffectBdat, "name", effectId);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", text, nullptr);
        u8 valueType = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", effectId);
        CPcKizunaSlot* rec = &cf::CtrlObjectParamWork::getCharEntry(pcId)->mStatusTable.treeSlots[row];
        u8 complete = 1;
        for (u8 i = 1; i <= 5; i++) {
            if (rec->entries[i].word == 0) {
                sprintf(buf, "val%d", i);
                u8 effectValue = BdatGetU8Direct(gpPassiveSkillValueBdat, buf, idx);
                if (effectValue != 0 && rec->entries[i].word != 0xe && rec->entries[i].word != 0x4b &&
                    rec->entries[i].word != 0xa5 && rec->entries[i].word != 0xc8) {
                    char* valueLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x12);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", valueLabel, nullptr);
                    char* valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
                    if (valueType == 1) {
                        sprintf(buf, "%d", effectValue);
                    } else {
                        sprintf(buf, "%d%s", effectValue, valueUnit);
                    }
                    LayoutSetTextBoxText(mpLayout, "txt_value04", buf, nullptr);
                } else {
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", nullptr);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", nullptr);
                }
                complete = 0;
                break;
            }
        }
        if (complete != 0) {
            u8 effectValue = BdatGetU8Direct(gpPassiveSkillValueBdat, "val6", idx);
            if (effectValue != 0) {
                char* valueLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x12);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", valueLabel, nullptr);
                char* valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
                if (valueType == 1) {
                    sprintf(buf, "%d", effectValue);
                } else {
                    sprintf(buf, "%d%s", effectValue, valueUnit);
                }
                LayoutSetTextBoxText(mpLayout, "txt_value04", buf, nullptr);
            } else {
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", nullptr);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", nullptr);
            }
        }
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", nullptr);
        showLinkPoints(pcId);
        showSkillPoints(0, row, col);
        break;
    }
    case CELL_OWN_SKILL: {
        char buf[0x20];
        u8 idx = 1 + col + row * 5 + (pcId - 1) * 25;
        char* text = BdatGetStrDirect(gpPassiveSkillBdat, "name", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", text, nullptr);
        text = BdatGetStrDirect(gpPassiveSkillHelpBdat, "help", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", text, nullptr);
        u8 skillType = BdatGetU8Direct(gpPassiveSkillHelpBdat, "type", idx);
        char* typeText = BdatGetStrByTableKey("MNU_passive", "name", skillType == 1 ? PASSIVE_MSG_TYPE_1 : PASSIVE_MSG_TYPE_OTHER);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", typeText, nullptr);
        u8 chance = BdatGetU8Direct(gpPassiveSkillBdat, "val2", idx);
        char* valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
        if (chance == 0) {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", nullptr);
        } else {
            sprintf(buf, "%d%s", chance, valueUnit);
            LayoutSetTextBoxText(mpLayout, "txt_value03", buf, nullptr);
        }
        u8 effectId = BdatGetU8Direct(gpPassiveSkillBdat, "skill", idx);
        text = BdatGetStrDirect(gpPassiveSkillEffectBdat, "name", effectId);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", text, nullptr);
        u8 valueType = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", effectId);
        u8 effectValue = BdatGetU8Direct(gpPassiveSkillBdat, "val1", idx);
        if (effectValue != 0 && idx != 0xe && idx != 0x4b && idx != 0xa5 && idx != 0xc8) {
            char* valueLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x12);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", valueLabel, nullptr);
            valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
            if (valueType == 1) {
                sprintf(buf, "%d", effectValue);
            } else {
                sprintf(buf, "%d%s", effectValue, valueUnit);
            }
            LayoutSetTextBoxText(mpLayout, "txt_value04", buf, nullptr);
        } else {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", nullptr);
        }
        u8 duration = BdatGetU8Direct(gpPassiveSkillBdat, "time", idx);
        if (duration != 0) {
            char* timeLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x13);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", timeLabel, nullptr);
            char* timeUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x5);
            sprintf(buf, "%d%s", duration, timeUnit);
            LayoutSetTextBoxText(mpLayout, "txt_value05", buf, nullptr);
        } else {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", nullptr);
        }
        showLinkPoints(pcId);
        showSkillPoints(pcId, row, col);
        break;
    }
    case CELL_FRIEND_SKILL: {
        char buf[0x20];
        u8 idx = 1 + col + row * 5 + (pcId - 1) * 25;
        char* text = BdatGetStrDirect(gpPassiveSkillBdat, "name", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", text, nullptr);
        text = BdatGetStrDirect(gpPassiveSkillHelpBdat, "help", idx);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", text, nullptr);
        u8 skillType = BdatGetU8Direct(gpPassiveSkillHelpBdat, "type", idx);
        char* typeText = BdatGetStrByTableKey("MNU_passive", "name", skillType == 1 ? PASSIVE_MSG_TYPE_1 : PASSIVE_MSG_TYPE_OTHER);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", typeText, nullptr);
        u8 chance = BdatGetU8Direct(gpPassiveSkillBdat, "val2", idx);
        char* valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
        if (chance == 0) {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", nullptr);
        } else {
            sprintf(buf, "%d%s", chance, valueUnit);
            LayoutSetTextBoxText(mpLayout, "txt_value03", buf, nullptr);
        }
        u8 effectId = BdatGetU8Direct(gpPassiveSkillBdat, "skill", idx);
        text = BdatGetStrDirect(gpPassiveSkillEffectBdat, "name", effectId);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", text, nullptr);
        u8 valueType = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", effectId);
        u8 effectValue = BdatGetU8Direct(gpPassiveSkillBdat, "val1", idx);
        if (effectValue != 0 && idx != 0xe && idx != 0x4b && idx != 0xa5 && idx != 0xc8) {
            char* valueLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x12);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", valueLabel, nullptr);
            valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
            if (valueType == 1) {
                sprintf(buf, "%d", effectValue);
            } else {
                sprintf(buf, "%d%s", effectValue, valueUnit);
            }
            LayoutSetTextBoxText(mpLayout, "txt_value04", buf, nullptr);
        } else {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", nullptr);
        }
        u8 duration = BdatGetU8Direct(gpPassiveSkillBdat, "time", idx);
        if (duration != 0) {
            char* timeLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x13);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", timeLabel, nullptr);
            char* timeUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x5);
            sprintf(buf, "%d%s", duration, timeUnit);
            LayoutSetTextBoxText(mpLayout, "txt_value05", buf, nullptr);
        } else {
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", nullptr);
        }
        showLinkPoints(spId);
        showTreeSkillCost(pcId, row, col);
        break;
    }
    case CELL_LINKED_SKILL: {
        char buf[0x20];
        if (col != 0) {
            char* unknownText = BdatGetStrByTableKey("MNU_passive", "name", 0x19);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", unknownText, nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", unknownText, nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", unknownText, nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", unknownText, nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", nullptr);
            char* kizunaLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x18);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp07", kizunaLabel, nullptr);
            TPLPalette* res = nullptr;
            switch (spId) {
            case 0: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_e00.tpl", nullptr)); break;
            case 1: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_d00.tpl", nullptr)); break;
            case 2: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_c00.tpl", nullptr)); break;
            case 3: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_b00.tpl", nullptr)); break;
            case 4: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf40_kiz_pcicon_a00.tpl", nullptr)); break;
            }
            if (res != nullptr) {
                PaneSetTexPaletteByName(mpLayout, "pic_kizicon", res);
                mpLayout->GetRootPane()->FindPaneByName("pic_kizicon", true)->SetVisible(true);
            }
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp06", "", nullptr);
        } else {
            if (row != 0) {
                char* text = BdatGetStrDirect(gpPassiveSkillBdat, "name", row);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", text, nullptr);
                text = BdatGetStrDirect(gpPassiveSkillHelpBdat, "help", row);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", text, nullptr);
                u8 skillType = BdatGetU8Direct(gpPassiveSkillHelpBdat, "type", row);
                char* typeText = BdatGetStrByTableKey("MNU_passive", "name", skillType == 1 ? PASSIVE_MSG_TYPE_1 : PASSIVE_MSG_TYPE_OTHER);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", typeText, nullptr);
                u8 chance = BdatGetU8Direct(gpPassiveSkillBdat, "val2", row);
                char* valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
                if (chance == 0) {
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", nullptr);
                } else {
                    sprintf(buf, "%d%s", chance, valueUnit);
                    LayoutSetTextBoxText(mpLayout, "txt_value03", buf, nullptr);
                }
                u8 effectId = BdatGetU8Direct(gpPassiveSkillBdat, "skill", row);
                text = BdatGetStrDirect(gpPassiveSkillEffectBdat, "name", effectId);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", text, nullptr);
                u8 valueType = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", effectId);
                u8 effectValue = BdatGetU8Direct(gpPassiveSkillBdat, "val1", row);
                if (effectValue != 0 && row != 0xe && row != 0x4b && row != 0xa5 && row != 0xc8) {
                    char* valueLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x12);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", valueLabel, nullptr);
                    valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
                    if (valueType == 1) {
                        sprintf(buf, "%d", effectValue);
                    } else {
                        sprintf(buf, "%d%s", effectValue, valueUnit);
                    }
                    LayoutSetTextBoxText(mpLayout, "txt_value04", buf, nullptr);
                } else {
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", nullptr);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", nullptr);
                }
                u8 duration = BdatGetU8Direct(gpPassiveSkillBdat, "time", row);
                if (duration != 0) {
                    char* timeLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x13);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", timeLabel, nullptr);
                    char* timeUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x5);
                    sprintf(buf, "%d%s", duration, timeUnit);
                    LayoutSetTextBoxText(mpLayout, "txt_value05", buf, nullptr);
                } else {
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", nullptr);
                    LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", nullptr);
                }
                char* noteText = BdatGetStrByTableKey("MNU_passive", "name", 0x16);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp06", noteText, nullptr);
            } else {
                char* unknownText = BdatGetStrByTableKey("MNU_passive", "name", 0x19);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_nm01", unknownText, nullptr);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp01", unknownText, nullptr);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp02", unknownText, nullptr);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_value03", "", nullptr);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp03", unknownText, nullptr);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp04", "", nullptr);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", nullptr);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp05", "", nullptr);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_value05", "", nullptr);
                char* noteText = BdatGetStrByTableKey("MNU_passive", "name", 0x17);
                LayoutSetTextBoxFmtValue(mpLayout, "txt_exp06", noteText, nullptr);
            }
            LayoutSetTextBoxFmtValue(mpLayout, "txt_exp07", "", nullptr);
            mpLayout->GetRootPane()->FindPaneByName("pic_kizicon", true)->SetVisible(false);
        }
        showLinkPoints(pcId);
        showSkillCost(row);
        break;
    }
    }
}

// Swaps the page hint and the hint for changing the character, and shows or hides the arrows.
void UI::CPassiveSkillInfo::toggleHints() {
    nw4r::lyt::Pane* pageHint =
        mpLayout->GetRootPane()->FindPaneByName("nul_sort", true);
    nw4r::lyt::Pane* charaHint =
        mpLayout->GetRootPane()->FindPaneByName("nul_chsele", true);
    pageHint->SetVisible(!pageHint->IsVisible());
    charaHint->SetVisible(!charaHint->IsVisible());
    mShowArrows = (mShowArrows ^ 1) != 0;
}

// Shows the hint for the own page.
void UI::CPassiveSkillInfo::setSelfHint() {
    char* text = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x87);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", text, nullptr);
}

// Shows the hint for the friend page in the same place.
void UI::CPassiveSkillInfo::setFriendHint() {
    char* text = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x88);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_soat01", text, nullptr);
}

// Moves the arrows; the position is passed by value.
void UI::CPassiveSkillInfo::setRootPos(nw4r::math::VEC3 pos) {
    nw4r::math::VEC3 local = pos;
    mArrows.mpLayout->GetRootPane()->SetTranslate(local);
}

// When the first opening animation has ended, starts the second, which shows the text.
void UI::CPassiveSkillInfo::stepOpenStart() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mState = PASSIVE_INFO_STATE_OPEN_ANIM;
        mInDone = 1;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimIn);
        mpLayout->BindAnimation(mAnimInfoIn);
        mpLayout->SetAnimationEnable(mAnimInfoIn, 1);
    }
}

// When the second opening animation has ended, the window is open.
void UI::CPassiveSkillInfo::stepOpenAnim() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = PASSIVE_INFO_STATE_OPENED;
        mIdle = true;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimInfoIn);
    }
}

// The closing runs the two opening animations backwards, the second one first.
void UI::CPassiveSkillInfo::stepCloseStart() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mState = PASSIVE_INFO_STATE_CLOSE_ANIM;
        mInDone = 1;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimInfoIn);
        mpLayout->BindAnimation(mAnimIn);
        mpLayout->SetAnimationEnable(mAnimIn, 1);
    }
}

// When the first animation is back at its start, the window is closed.
void UI::CPassiveSkillInfo::stepCloseAnim() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = PASSIVE_INFO_STATE_IDLE;
        mIdle = true;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimIn);
    }
}

// Runs the change animation and keeps its frame, since the line refreshes its panes at certain frames.
void UI::CPassiveSkillInfo::stepAdvance() {
    if (advanceAnimTransform(mAnimChange, 1.0f) != 0) {
        mState = PASSIVE_INFO_STATE_OPENED;
        mIdle = true;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimChange);
    }
    mChangeFrame = mAnimChange->GetFrame();
}

// The same as stepAdvance, with the animation running backwards.
void UI::CPassiveSkillInfo::stepRewind() {
    if (AnimRewindFrame(mAnimChange, 1.0f) != 0) {
        mState = PASSIVE_INFO_STATE_OPENED;
        mIdle = true;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimChange);
    }
    mChangeFrame = mAnimChange->GetFrame();
}

// Shows the free and the total link points: every linked skill costs its point_SP.
void UI::CPassiveSkillInfo::showLinkPoints(int pcId) {
    u32 total;
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry((u8)pcId)->mStatusTable;
    CPcKizunaSlot* rec;
    u32 sum = 0;
    for (u8 row = 0; row < 6; row++) {
        rec = &charSkills->linkedSlots[row];
        for (u8 slot = 1; slot <= 5; slot++) {
            if (rec->entries[slot].word != 0) {
                sum += BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", rec->entries[slot].word);
            }
        }
    }
    total = charSkills->mLinkPoints;
    char* text = BdatGetStrByTableKey("MNU_passive", "name", 4);
    char buf[0x1C];
    sprintf(buf, "%d%s%d", total - sum, text, total);
    LayoutSetTextBoxText(mpLayout, "txt_value01", buf, nullptr);
    char* text2 = BdatGetStrByTableKey("MNU_passive", "name", 0x10);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_unt01", text2, nullptr);
    char* text3 = BdatGetStrByTableKey("MNU_passive", "name", 0xf);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_hd01", text3, nullptr);
}

// Shows the skill points of the row and the cost of the cell. Without a character, or for a learned cell, both are
// the placeholder message 0x19.
void UI::CPassiveSkillInfo::showSkillPoints(u8 pcId, u8 row, u8 slot) {
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(pcId)->mStatusTable;
    CPcKizunaSlot* rec = &charSkills->treeSlots[row];
    if (rec->entries[slot + 1].word != 0 || pcId == 0) {
        char* msg4 = BdatGetStrByTableKey("MNU_passive", "name", 4);
        char* msgE = BdatGetStrByTableKey("MNU_passive", "name", 0xe);
        char* msg19 = BdatGetStrByTableKey("MNU_passive", "name", 0x19);
        char errBuf[0x28];
        sprintf(errBuf, "%s%s%s%s", msg19, msg4, msg19, msgE);
        LayoutSetTextBoxText(mpLayout, "txt_value02", errBuf, nullptr);
    } else {
        u8 pointRate = BdatGetU8Direct(gpPassiveSkillBdat, "point_PP", (u8)(1 + (slot + row * 5) + (pcId - 1) * 25));
        u16 pointCost = pointRate * 100;
        u16 sp = 0;
        if (slot == 0) {
            sp = charSkills->mRowSp[row];
        } else if (rec->entries[slot].word != 0) {
            sp = charSkills->mRowSp[row];
        }
        char* msg4 = BdatGetStrByTableKey("MNU_passive", "name", 4);
        char* msgE = BdatGetStrByTableKey("MNU_passive", "name", 0xe);
        char buf[0x20];
        sprintf(buf, "%d%s%d%s", sp, msg4, pointCost, msgE);
        LayoutSetTextBoxText(mpLayout, "txt_value02", buf, nullptr);
    }
    char* msgD = BdatGetStrByTableKey("MNU_passive", "name", 0xd);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_hd02", msgD, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02_01", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_unt02", "", nullptr);
}

// Shows the link cost of a skill in the tree of a character.
void UI::CPassiveSkillInfo::showTreeSkillCost(u8 pcId, u8 row, u8 slot) {
    return showSkillCost(1 + slot + row * 5 + (pcId - 1) * 25);
}

// Shows the link cost of a skill, or the placeholder message 0x19 when it has none.
void UI::CPassiveSkillInfo::showSkillCost(u8 skill) {
    char* text = BdatGetStrByTableKey("MNU_passive", "name", 0x11);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_hd02", text, nullptr);
    u16 cost = BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", skill);
    if (cost == 0) {
        char* text2 = BdatGetStrByTableKey("MNU_passive", "name", 0x19);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value02_01", text2, nullptr);
    } else {
        setLayoutTextBoxNumber(mpLayout, "txt_value02_01", cost);
    }
    char* text3 = BdatGetStrByTableKey("MNU_passive", "name", 0x10);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_unt02", text3, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", "", nullptr);
}

// All layouts are created later, by load.
UI::CPassiveSkillLine::CPassiveSkillLine(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mSelfLayout(nullptr), mSelfAnimIn(nullptr), mSelfAnimFadeOut(nullptr), mSelfAnimLoop(nullptr), mFriendLayout(nullptr), mFriendAnimFadeIn(nullptr),
      mState(UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_IDLE), mIdle(true), mFriendCount(0), mPartyIndex(0), mFriendId(0), mSelfRow(0),
      mSelfSlot(0), mFriendRow(0), mFriendSlot(0), mSelfRow4Open(0), mSelfRow5Open(0), mLinkRow(0),
      mLinkSlot(0), mLineHeight(0.0f), mSysWinChoice(0), mIsUnlink(0), mLostArmorSkill(0),
      mInfo(nullptr), mSlotCur(nullptr), mpSysWin(nullptr), mCur(nullptr) {
    memset(cells, 0, sizeof(cells));
}

UI::CPassiveSkillLine::~CPassiveSkillLine() {}

// Creates the layouts of both pages, the 25 cells, the info window and the cursor, and lists the party members.

void UI::CPassiveSkillLine::load() {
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
    mSlotCur.setFrame(0xff);
    mCur = CCur18(CUICfManager::getArcResourceAccessor());
    mCur.initLayout();

    u16 scenario = getGameFlag(FLAG_SCENARIO);
    if (getGameFlag(FLAG_GAME_CLEAR) != 0) {
        mFriendIds[0] = cf::CHARA_SHULK; mFriendIds[1] = cf::CHARA_REYN;
        mFriendIds[2] = cf::CHARA_SHARLA; mFriendIds[3] = cf::CHARA_DUNBAN;
        mFriendIds[4] = cf::CHARA_MELIA; mFriendIds[5] = cf::CHARA_RIKI;
        mFriendIds[6] = cf::CHARA_FIORA_MECHON; mFriendIds[7] = 0;
        mFriendCount = 7;
    } else if (scenario >= 275) {
        mFriendIds[0] = cf::CHARA_SHULK; mFriendIds[1] = cf::CHARA_REYN;
        mFriendIds[2] = cf::CHARA_SHARLA; mFriendIds[3] = cf::CHARA_DUNBAN;
        mFriendIds[4] = cf::CHARA_MELIA; mFriendIds[5] = cf::CHARA_RIKI;
        mFriendIds[6] = cf::CHARA_FIORA_MECHON; mFriendIds[7] = 0;
        mFriendCount = 7;
    } else if (scenario >= 137) {
        mFriendIds[0] = cf::CHARA_SHULK; mFriendIds[1] = cf::CHARA_REYN;
        mFriendIds[2] = cf::CHARA_SHARLA; mFriendIds[3] = cf::CHARA_DUNBAN;
        mFriendIds[4] = cf::CHARA_MELIA; mFriendIds[5] = cf::CHARA_RIKI;
        mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 6;
    } else if (scenario >= 128) {
        mFriendIds[0] = cf::CHARA_SHULK; mFriendIds[1] = cf::CHARA_REYN;
        mFriendIds[2] = cf::CHARA_SHARLA; mFriendIds[3] = cf::CHARA_DUNBAN;
        mFriendIds[4] = cf::CHARA_MELIA; mFriendIds[5] = 0;
        mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 5;
    } else if (scenario >= 100) {
        mFriendIds[0] = cf::CHARA_SHULK; mFriendIds[1] = cf::CHARA_REYN;
        mFriendIds[2] = cf::CHARA_SHARLA; mFriendIds[3] = cf::CHARA_DUNBAN;
        mFriendIds[4] = 0; mFriendIds[5] = 0;
        mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 4;
    } else if (scenario >= 69) {
        mFriendIds[0] = cf::CHARA_SHULK; mFriendIds[1] = cf::CHARA_REYN;
        mFriendIds[2] = cf::CHARA_SHARLA; mFriendIds[3] = 0;
        mFriendIds[4] = 0; mFriendIds[5] = 0;
        mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 3;
    } else if (scenario >= 42) {
        mFriendIds[0] = cf::CHARA_SHULK; mFriendIds[1] = cf::CHARA_REYN;
        mFriendIds[2] = 0; mFriendIds[3] = 0;
        mFriendIds[4] = 0; mFriendIds[5] = 0;
        mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 2;
    } else if (scenario >= 11) {
        mFriendIds[0] = cf::CHARA_SHULK; mFriendIds[1] = cf::CHARA_REYN;
        mFriendIds[2] = cf::CHARA_FIORA; mFriendIds[3] = 0;
        mFriendIds[4] = 0; mFriendIds[5] = 0;
        mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 3;
    } else {
        mFriendIds[0] = cf::CHARA_SHULK; mFriendIds[1] = cf::CHARA_REYN;
        mFriendIds[2] = 0; mFriendIds[3] = 0;
        mFriendIds[4] = 0; mFriendIds[5] = 0;
        mFriendIds[6] = 0; mFriendIds[7] = 0;
        mFriendCount = 2;
    }

    nw4r::lyt::Pane* line = mFriendLayout->GetRootPane()->FindPaneByName("pic_line_pt01", true);
    nw4r::lyt::Size size = line->GetSize();
    mLineHeight = size.height;
    mSelfLayout->GetRootPane()->FindPaneByName("nul_fc_slpt", true)->SetVisible(false);
}

// Steps the page state and all animations.
void UI::CPassiveSkillLine::update() {
    if (mSelfLayout == nullptr) {
        return;
    }
    switch (mState) {
    case PASSIVE_SKILL_STATE_OPEN:
        stepOpen();
        break;
    case PASSIVE_SKILL_STATE_OPEN_PENDING:
        stepOpenPending();
        break;
    case PASSIVE_SKILL_STATE_OPENED:
        advanceAnimTransform(mSelfAnimLoop, 1.0f);
        break;
    case PASSIVE_SKILL_STATE_CLOSING:
        stepClosing();
        break;
    case PASSIVE_SKILL_STATE_CLOSE_PENDING:
        stepClosePending();
        break;
    case PASSIVE_SKILL_STATE_SELF_FADE_OUT:
        stepSelfFadeOut();
        break;
    case PASSIVE_SKILL_STATE_FRIEND_FADE_IN:
        stepFriendFadeIn();
        break;
    case PASSIVE_SKILL_STATE_FRIEND_FADE_OUT:
        stepFriendFadeOut();
        break;
    case PASSIVE_SKILL_STATE_SELF_FADE_IN:
        stepSelfFadeIn();
        break;
    case PASSIVE_SKILL_STATE_CHOICE_FRIEND_FADE_OUT:
        stepChoiceFriendFadeOut();
        break;
    case PASSIVE_SKILL_STATE_CHOICE_FADE_IN:
        stepChoiceFadeIn();
        break;
    case PASSIVE_SKILL_STATE_CHOICE_FADE_OUT:
        stepChoiceFadeOut();
        break;
    case PASSIVE_SKILL_STATE_FRIEND_RETURN:
        stepFriendReturn();
        break;
    case PASSIVE_SKILL_STATE_CONFIRM:
        waitConfirmOpen();
        break;
    }
    mSelfLayout->Animate(0);
    mFriendLayout->Animate(0);
    mInfo.dispatch();
    mSlotCur.stepAnim();
    if (mpSysWin != nullptr) {
        mpSysWin->dispatchPhase();
    }
    mCur.Update();
}

// Draws the pages, the 25 cells, the info window, the cursor and the system window.
void UI::CPassiveSkillLine::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mSelfLayout == nullptr) {
        return;
    }
    drawLayout(mSelfLayout, drawInfo, 0, 1);
    drawLayout(mFriendLayout, drawInfo, 0, 1);
    if ((u8)(mState + 0xFC) <= 4 || (u8)(mState + 0xFF) <= 1) {
        for (u8 row = 0; row < 5; row++) {
            for (u8 col = 0; col < 5; col++) {
                drawLayout(cells[row][col].mpLayout, drawInfo, 0, 1);
            }
        }
    }
    mInfo.draw(drawInfo);
    if (mInfo.mArrows.mVisible == 0 && mpSysWin != nullptr &&
        !mpSysWin->isOpened() &&
        mSlotCur.mpLayout != nullptr) {
        drawLayout(mSlotCur.mpLayout, drawInfo, 0, 1);
    }
    if (mpSysWin != nullptr) {
        mpSysWin->drawLayout(drawInfo);
        if (mpSysWin->isOpened() &&
            mpSysWin->isIdle()) {
            mCur.DrawLayout(drawInfo);
        }
    }
}

void UI::CPassiveSkillLine::teardown() {
    for (u8 row = 0; row < 5; row++) {
        for (u8 col = 0; col < 5; col++) {
            if (cells[row][col].mpLayout != nullptr) {
                delete cells[row][col].mpLayout;
                cells[row][col].mpLayout = nullptr;
            }
        }
    }
    if (mFriendLayout != nullptr) {
        delete mFriendLayout;
        mFriendLayout = nullptr;
    }
    if (mSelfLayout != nullptr) {
        delete mSelfLayout;
        mSelfLayout = nullptr;
    }
    (mInfo).releaseBoth();
    mSlotCur.releaseLayout();
    mCur.cleanup();
}

bool UI::CPassiveSkillLine::isIdle() {
    if (mInfo.mIdle) {
        return mIdle;
    }
    return false;
}

// Starts the opening and fills the panes for the selected skill row.
void UI::CPassiveSkillLine::beginOpen() {
    mState = PASSIVE_SKILL_STATE_OPEN;
    mIdle = false;
    mSelfLayout->BindAnimation(mSelfAnimIn);
    mSelfLayout->SetAnimationEnable(mSelfAnimIn, 1);
    mInfo.beginOpen();
    updateFaces();
    updateOwnTree();

    u8 row = mSelfRow;
    u8 pcId = getPartyPcId(mPartyIndex);
    int t = (pcId - 1) * 5;
    u8 idx = row + t + 1;
    char buf[0x20];

    char* text = BdatGetStrDirect(gpPassiveSkillCharBdat, "name", idx);
    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_nm01", text, nullptr);
    text = BdatGetStrDirect(gpPassiveSkillCharBdat, "help", idx);
    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp01", text, nullptr);
    text = BdatGetStrByTableKey("MNU_passive", "name", PASSIVE_MSG_TYPE_1);
    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp02", text, nullptr);
    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value03",
                  "", nullptr);
    u8 effectId = BdatGetU8Direct(gpPassiveSkillValueBdat, "skill", idx);
    text = BdatGetStrDirect(gpPassiveSkillEffectBdat, "name", effectId);
    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp03", text, nullptr);
    u8 valueType = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", effectId);

    // Look for the first skill of the row that is not learned.
    CPcKizunaSlot* rec =
        &cf::CtrlObjectParamWork::getCharEntry(pcId)->mStatusTable.slots[row];
    u8 i, complete;
    for (complete = 1, i = 1; i <= 5; i++) {
        if (rec->entries[i].word == 0) {
            sprintf(buf, "val%d", i);
            u8 effectValue = BdatGetU8Direct(gpPassiveSkillValueBdat, buf, idx);
            if (effectValue != 0 && rec->entries[i].word != 0xe && rec->entries[i].word != 0x4b &&
                rec->entries[i].word != 0xa5 && rec->entries[i].word != 0xc8) {
                char* valueLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x12);
                LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04", valueLabel, nullptr);
                char* valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
                if (valueType == 1) {
                    sprintf(buf, "%d", effectValue);
                } else {
                    sprintf(buf, "%d%s", effectValue, valueUnit);
                }
                LayoutSetTextBoxText(mInfo.mpLayout, "txt_value04", buf, nullptr);
            } else {
                LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04",
                              "", nullptr);
                LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value04",
                              "", nullptr);
            }
            complete = 0;
            break;
        }
    }
    if (complete != 0) {
        // All five are learned: show the sixth value of the row, if it has one.
        u8 effectValue = BdatGetU8Direct(gpPassiveSkillValueBdat, "val6", idx);
        if (effectValue != 0) {
            char* valueLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x12);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04", valueLabel, nullptr);
            char* valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
            if (valueType == 1) {
                sprintf(buf, "%d", effectValue);
            } else {
                sprintf(buf, "%d%s", effectValue, valueUnit);
            }
            LayoutSetTextBoxText(mInfo.mpLayout, "txt_value04", buf, nullptr);
        } else {
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04",
                          "", nullptr);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value04",
                          "", nullptr);
        }
    }
    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp05",
                  "", nullptr);
    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value05",
                  "", nullptr);
    mInfo.showLinkPoints(pcId);
    mInfo.showSkillPoints(0, row, 0);
}

// Starts the closing animation.
void UI::CPassiveSkillLine::beginClose() {
    mState = PASSIVE_SKILL_STATE_CLOSING;
    mIdle = false;
    mSelfLayout->UnbindAnimation(mSelfAnimLoop);
    mSelfLayout->BindAnimation(mSelfAnimIn);
    mSelfLayout->SetAnimationEnable(mSelfAnimIn, 1);
    mInfo.beginClose();
    mSlotCur.setFrame(0xff);
}

// Goes to the next party member, except while a skill is being chosen.
void UI::CPassiveSkillLine::nextMember() {
    if (mState == PASSIVE_SKILL_STATE_CHOICE) {
        return;
    }
    u8 count = getPartyCount();
    mPartyIndex++;
    if (mPartyIndex >= count) {
        mPartyIndex = 0;
    }
    mInfo.mArrows.startNext();
    mSelfRow = 0;
    mSelfSlot = 0;
    updateFaces();
    updateOwnTree();
    mLinkRow = 0;
    mLinkSlot = 0;
    updateFriendPage();
    updateCursor();
    playUISound(0xA);
}

// Goes to the previous party member, except while a skill is being chosen.
void UI::CPassiveSkillLine::prevMember() {
    if (mState == PASSIVE_SKILL_STATE_CHOICE) {
        return;
    }
    u8 count = getPartyCount();
    mPartyIndex--;
    if (mPartyIndex < 0) {
        mPartyIndex = count - 1;
    }
    mInfo.mArrows.startPrev();
    mSelfRow = 0;
    mSelfSlot = 0;
    updateFaces();
    updateOwnTree();
    mLinkRow = 0;
    mLinkSlot = 0;
    updateFriendPage();
    updateCursor();
    playUISound(0xA);
}

// Moves the cursor by one slot; in the system window it moves between the two answers.
void UI::CPassiveSkillLine::moveUp() {
    if (mpSysWin != nullptr && mpSysWin->isOpened()) {
        if (mpSysWin->isIdle()) {
            mSysWinChoice--;
            if (mSysWinChoice < 0) {
                mSysWinChoice = 1;
            }
            nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(mpSysWin, mSysWinChoice);
            mCur.setRootPaneTranslate(&pos);
            playUISound(1);
        }
        return;
    }
    if (mState == PASSIVE_SKILL_STATE_OPENED) {
        mSelfSlot--;
        if (mSelfSlot < 0) {
            mSelfSlot = 5;
        }
        updateCursor();
    } else if (mState == PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        mLinkSlot--;
        if (mLinkSlot < 0) {
            mLinkSlot = 4;
        }
        updateCursor();
    } else if (mState == PASSIVE_SKILL_STATE_CHOICE) {
        mFriendSlot--;
        if (mFriendSlot < 0) {
            mFriendSlot = 4;
        }
        updateCursor();
    }
    playUISound(1);
}

// The same as moveUp in the other direction.
void UI::CPassiveSkillLine::moveDown() {
    if (mpSysWin != nullptr && mpSysWin->isOpened()) {
        if (mpSysWin->isIdle()) {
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
    if (mState == PASSIVE_SKILL_STATE_OPENED) {
        mSelfSlot++;
        if (mSelfSlot >= 6) {
            mSelfSlot = 0;
        }
        updateCursor();
    } else if (mState == PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        mLinkSlot++;
        if (mLinkSlot >= 5) {
            mLinkSlot = 0;
        }
        updateCursor();
    } else if (mState == PASSIVE_SKILL_STATE_CHOICE) {
        mFriendSlot++;
        if (mFriendSlot >= 5) {
            mFriendSlot = 0;
        }
        updateCursor();
    }
    playUISound(1);
}

// Moves the cursor to the next row. The order is not that of the row numbers; rows that are locked or have no friend
// are skipped.
void UI::CPassiveSkillLine::moveLeft() {
    if (mpSysWin != nullptr && mpSysWin->isOpened()) {
        return;
    }
    if (mState == PASSIVE_SKILL_STATE_OPENED) {
        switch (mSelfRow) {
        case 0:
            mSelfRow = 1;
            break;
        case 1:
            if (mSelfRow4Open != 0) {
                mSelfRow = 3;
            } else if (mSelfRow5Open != 0) {
                mSelfRow = 4;
            } else {
                mSelfRow = 2;
            }
            break;
        case 2:
            mSelfRow = 0;
            break;
        case 3:
            if (mSelfRow5Open != 0) {
                mSelfRow = 4;
            } else {
                mSelfRow = 2;
            }
            break;
        case 4:
            mSelfRow = 2;
            break;
        }
        updateCursor();
    } else if (mState == PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        u8 friendCount = mFriendCount - 1;
        switch (mLinkRow) {
        case 0:
            if (friendCount > 2) {
                mLinkRow = 2;
            } else if (friendCount > 1) {
                mLinkRow = 1;
            }
            break;
        case 1:
            mLinkRow = 0;
            break;
        case 2:
            if (friendCount > 4) {
                mLinkRow = 4;
            } else if (friendCount > 3) {
                mLinkRow = 3;
            } else {
                mLinkRow = 1;
            }
            break;
        case 3:
            mLinkRow = 1;
            break;
        case 4:
            if (friendCount > 5) {
                mLinkRow = 5;
            } else {
                mLinkRow = 3;
            }
            break;
        case 5:
            mLinkRow = 3;
            break;
        }
        updateCursor();
    } else if (mState == PASSIVE_SKILL_STATE_CHOICE) {
        switch (mFriendRow) {
        case 0:
            mFriendRow = 1;
            break;
        case 1:
            if (mFriendRow4Open != 0) {
                mFriendRow = 3;
            } else if (mFriendRow5Open != 0) {
                mFriendRow = 4;
            } else {
                mFriendRow = 2;
            }
            break;
        case 2:
            mFriendRow = 0;
            break;
        case 3:
            if (mFriendRow5Open != 0) {
                mFriendRow = 4;
            } else {
                mFriendRow = 2;
            }
            break;
        case 4:
            mFriendRow = 2;
            break;
        }
        updateCursor();
    }
    playUISound(1);
}

// The same as moveLeft in the other direction.
void UI::CPassiveSkillLine::moveRight() {
    if (mpSysWin != nullptr && mpSysWin->isOpened()) {
        return;
    }
    if (mState == PASSIVE_SKILL_STATE_OPENED) {
        switch (mSelfRow) {
        case 0:
            mSelfRow = 2;
            break;
        case 1:
            mSelfRow = 0;
            break;
        case 2:
            if (mSelfRow5Open != 0) {
                mSelfRow = 4;
            } else if (mSelfRow4Open != 0) {
                mSelfRow = 3;
            } else {
                mSelfRow = 1;
            }
            break;
        case 3:
            mSelfRow = 1;
            break;
        case 4:
            if (mSelfRow4Open != 0) {
                mSelfRow = 3;
            } else {
                mSelfRow = 1;
            }
            break;
        }
        updateCursor();
    } else if (mState == PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        u8 friendCount = mFriendCount - 1;
        switch (mLinkRow) {
        case 0:
            if (friendCount > 1) {
                mLinkRow = 1;
            }
            break;
        case 1:
            if (friendCount > 3) {
                mLinkRow = 3;
            } else if (friendCount > 2) {
                mLinkRow = 2;
            } else {
                mLinkRow = 0;
            }
            break;
        case 2:
            mLinkRow = 0;
            break;
        case 3:
            if (friendCount > 5) {
                mLinkRow = 5;
            } else if (friendCount > 4) {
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
        updateCursor();
    } else if (mState == PASSIVE_SKILL_STATE_CHOICE) {
        switch (mFriendRow) {
        case 0:
            mFriendRow = 2;
            break;
        case 1:
            mFriendRow = 0;
            break;
        case 2:
            if (mFriendRow5Open != 0) {
                mFriendRow = 4;
            } else if (mFriendRow4Open != 0) {
                mFriendRow = 3;
            } else {
                mFriendRow = 1;
            }
            break;
        case 3:
            mFriendRow = 1;
            break;
        case 4:
            if (mFriendRow4Open != 0) {
                mFriendRow = 3;
            } else {
                mFriendRow = 1;
            }
            break;
        }
        updateCursor();
    }
    playUISound(1);
}

// Goes between the own page and the friend page.
void UI::CPassiveSkillLine::switchPage() {
    if (mpSysWin != nullptr && mpSysWin->isOpened()) {
        return;
    }
    if (mState == PASSIVE_SKILL_STATE_OPENED) {
        startSelfFadeOut();
        playUISound(0x6d);
    } else if (mState == PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        startFriendFadeOut();
        playUISound(0x6d);
    }
}

#include "kyoshin/Award.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"

// Confirm button: answers the system window, makes the selected row the active one, opens the choice for a link slot,
// or links the chosen skill. Asks first when armour would have to be taken off.
void UI::CPassiveSkillLine::confirm() {
    if (mpSysWin != nullptr && mpSysWin->isOpened()) {
        if (mpSysWin->isIdle()) {
            if (mSysWinChoice == 0) {
                takeOffArmor();
                if (mIsUnlink == 0) {
                    // Link the chosen skill.
                    u8 pcId = getPartyPcId(mPartyIndex);
                    u8 friendId = mFriendId;
                    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(pcId)->mStatusTable;
                    u8 row = sPassiveSkillCharRows[pcId - 1][friendId - 1];
                    charSkills->storeLinkedSkill(row, mLinkSlot + 1,
                                                         (u8)(1 + mFriendSlot + mFriendRow * 5 + (friendId - 1) * 0x19));
                    charSkills->linkedSlots[row].entries[mLinkSlot + 1].mFlag |= CPcKizunaSlotEntry::FLAG_OPEN;
                    awardLinkedSkillFromAll(charSkills);
                    startChoiceFadeOut();
                    playUISound(0x93);
                } else if (mIsUnlink == 1) {
                    // Take the skill out of the link slot.
                    u8 pcId = getPartyPcId(mPartyIndex);
                    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(pcId)->mStatusTable;
                    u8 skillRow;
                    u8 friendRow = 0;
                    skillRow = 0;
                    u8 closed = 0;
                    for (u8 i = 0; i < mFriendCount; i++) {
                        u8 friendPcId = mFriendIds[i];
                        if (friendPcId == pcId) continue;
                        if (friendRow == mLinkRow) {
                            u8 row = sPassiveSkillCharRows[pcId - 1][friendPcId - 1];
                            CPcKizunaSlotEntry* entry = &charSkills->linkedSlots[row].entries[mLinkSlot + 1];
                            skillRow = entry->word;
                            closed = !(entry->mFlag & CPcKizunaSlotEntry::FLAG_OPEN);
                            if (!closed && skillRow != 0) {
                                mLostArmorSkill = 0;
                                charSkills->clearLinkedSkill(row, mLinkSlot + 1);
                                entry->mFlag |= CPcKizunaSlotEntry::FLAG_OPEN;
                                updateOwnTree();
                                updateFriendPage();
                                skillRow = 0;
                                closed = !(entry->mFlag & CPcKizunaSlotEntry::FLAG_OPEN);
                                playUISound(0x77);
                            }
                            break;
                        }
                        friendRow++;
                        if (friendRow >= 6) break;
                    }
                    mInfo.refreshSkillCell(CPassiveSkillInfo::CELL_LINKED_SKILL, pcId, skillRow, closed, mLinkSlot);
                }
            } else {
                playUISound(6);
            }
            mCur.SetVisible(0);
            mpSysWin->close();
        }
    } else if (mState == PASSIVE_SKILL_STATE_OPENED) {
        u8 pcId = getPartyPcId(mPartyIndex);
        cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(pcId)->mStatusTable;
        if (mSelfRow == charSkills->mActiveSlot) {
            playUISound(5);
        } else {
            charSkills->SetActiveSlot(mSelfRow);
            updateOwnTree();
            playUISound(0x12);
        }
    } else if (mState == PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        if (isSlotOpen()) {
            if (isSlotTaken()) {
                unlink();
            } else {
                startChoiceFriendFadeOut();
                playUISound(3);
            }
        } else {
            playUISound(5);
        }
    } else if (mState == PASSIVE_SKILL_STATE_CHOICE) {
        if (canLinkCell()) {
            u8 pcId = getPartyPcId(mPartyIndex);
            u8 friendId = mFriendId;
            cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(pcId)->mStatusTable;
            int linked = friendId - 1;
            CPcKizunaSlot* slot = &charSkills->linkedSlots[sPassiveSkillCharRows[pcId - 1][linked]];
            if (slot->entries[mLinkSlot + 1].word != 0) {
                // The slot is taken: losing a skill that allows an armour type asks first.
                u8 skill = BdatGetU8Direct(gpPassiveSkillBdat, "skill", slot->entries[mLinkSlot + 1].word);
                if (skill == cf::SKILL_WEARS_HEAVY_ARMOUR) {
                    mLostArmorSkill = skill;
                    mState = PASSIVE_SKILL_STATE_CONFIRM;
                    mIsUnlink = 0;
                    char* message = BdatGetStrByTableKey("MNU_passive", "name", 0x1a);
                    char* yes = BdatGetStrByTableKey("MNU_passive", "name", 0x1c);
                    char* no = BdatGetStrByTableKey("MNU_passive", "name", 0x1d);
                    mpSysWin->setKindContent(message, nullptr);
                    mpSysWin->setTwoTextValues(yes, no);
                    mpSysWin->applyKind(0);
                    mpSysWin->open();
                    mCur.SetVisible(0);
                    playUISound(3);
                } else if (skill == cf::SKILL_WEARS_MEDIUM_ARMOUR) {
                    mLostArmorSkill = skill;
                    mState = PASSIVE_SKILL_STATE_CONFIRM;
                    mIsUnlink = 0;
                    char* message = BdatGetStrByTableKey("MNU_passive", "name", 0x1b);
                    char* yes = BdatGetStrByTableKey("MNU_passive", "name", 0x1c);
                    char* no = BdatGetStrByTableKey("MNU_passive", "name", 0x1d);
                    mpSysWin->setKindContent(message, nullptr);
                    mpSysWin->setTwoTextValues(yes, no);
                    mpSysWin->applyKind(0);
                    mpSysWin->open();
                    mCur.SetVisible(0);
                    playUISound(3);
                } else {
                    mLostArmorSkill = 0;
                    charSkills->storeLinkedSkill(sPassiveSkillCharRows[pcId - 1][linked], mLinkSlot + 1,
                                                         (u8)(1 + mFriendSlot + mFriendRow * 5 + linked * 0x19));
                    slot->entries[mLinkSlot + 1].mFlag |= CPcKizunaSlotEntry::FLAG_OPEN;
                    awardLinkedSkillFromAll(charSkills);
                    startChoiceFadeOut();
                    playUISound(0x93);
                }
            } else {
                mLostArmorSkill = 0;
                charSkills->storeLinkedSkill(sPassiveSkillCharRows[pcId - 1][linked], mLinkSlot + 1,
                                                         (u8)(1 + mFriendSlot + mFriendRow * 5 + linked * 0x19));
                slot->entries[mLinkSlot + 1].mFlag |= CPcKizunaSlotEntry::FLAG_OPEN;
                awardLinkedSkillFromAll(charSkills);
                startChoiceFadeOut();
                playUISound(0x93);
            }
        } else {
            playUISound(5);
        }
    }
}

// Cancel button: closes the system window, or leaves the choice.
void UI::CPassiveSkillLine::cancel() {
    if (mpSysWin != nullptr && mpSysWin->isOpened()) {
        if (mpSysWin->isIdle()) {
            playUISound(6);
            mCur.SetVisible(0);
            mpSysWin->close();
        }
    } else {
        if (mState == PASSIVE_SKILL_STATE_CHOICE) {
            startChoiceFadeOut();
            playUISound(6);
        }
    }
}

// Empties the selected link slot. Asks first when it holds the last skill that allows an armour type.
void UI::CPassiveSkillLine::unlink() {
    if (mpSysWin != nullptr) {
        if (mpSysWin->isOpened()) {
            return;
        }
    }
    if (mState != PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        return;
    }
    u8 pcId = getPartyPcId(mPartyIndex);
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(pcId)->mStatusTable;
    u8 friendRow = 0;
    u8 skillRow = 0;
    u8 closed = 0;
    for (u8 i = 0; i < mFriendCount; i++) {
        u8 friendPcId = mFriendIds[i];
        if (friendPcId == pcId) {
            continue;
        }
        if (friendRow == mLinkRow) {
            const u8* rowTab = sPassiveSkillCharRows[pcId - 1];
            u8 row = rowTab[friendPcId - 1];
            CPcKizunaSlotEntry* entry = charSkills->linkedSlots[row].GetEntry(mLinkSlot + 1);
            skillRow = entry->word;
            closed = !(entry->mFlag & CPcKizunaSlotEntry::FLAG_OPEN);
            if (!closed) {
                if (skillRow != 0) {
                u8 skill = BdatGetU8Direct(gpPassiveSkillBdat, "skill", skillRow);
                if (skill == cf::SKILL_WEARS_HEAVY_ARMOUR && countSkill(skill) <= 1) {
                    mState = PASSIVE_SKILL_STATE_CONFIRM;
                    mIsUnlink = 1;
                    mLostArmorSkill = skill;
                    char* message = BdatGetStrByTableKey("MNU_passive", "name", 0x1a);
                    char* yes = BdatGetStrByTableKey("MNU_passive", "name", 0x1c);
                    char* no = BdatGetStrByTableKey("MNU_passive", "name", 0x1d);
                    mpSysWin->setKindContent(message, nullptr);
                    mpSysWin->setTwoTextValues(yes, no);
                    mpSysWin->applyKind(0);
                    mpSysWin->open();
                    mCur.SetVisible(0);
                } else if (skill == cf::SKILL_WEARS_MEDIUM_ARMOUR && countSkill(skill) <= 1) {
                    mState = PASSIVE_SKILL_STATE_CONFIRM;
                    mIsUnlink = 1;
                    mLostArmorSkill = skill;
                    char* message = BdatGetStrByTableKey("MNU_passive", "name", 0x1b);
                    char* yes = BdatGetStrByTableKey("MNU_passive", "name", 0x1c);
                    char* no = BdatGetStrByTableKey("MNU_passive", "name", 0x1d);
                    mpSysWin->setKindContent(message, nullptr);
                    mpSysWin->setTwoTextValues(yes, no);
                    mpSysWin->applyKind(0);
                    mpSysWin->open();
                    mCur.SetVisible(0);
                } else {
                    mLostArmorSkill = 0;
                    charSkills->clearLinkedSkill(row, mLinkSlot + 1);
                    entry->mFlag |= CPcKizunaSlotEntry::FLAG_OPEN;
                    updateOwnTree();
                    updateFriendPage();
                    skillRow = 0;
                    closed = !(entry->mFlag & CPcKizunaSlotEntry::FLAG_OPEN);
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
        friendRow++;
        if (friendRow >= 6) {
            break;
        }
    }
    mInfo.refreshSkillCell(CPassiveSkillInfo::CELL_LINKED_SKILL, pcId, skillRow, closed, mLinkSlot);
}
// Cancels the system window.
void UI::CPassiveSkillLine::cancelSysWin() {
    if (mpSysWin == nullptr) {
        return;
    }
    if (!mpSysWin->isOpened()) {
        return;
    }
    if (!mpSysWin->isIdle()) {
        return;
    }
    playUISound(6);
    mCur.SetVisible(0);
    mpSysWin->close();
}

void UI::CPassiveSkillLine::stepOpen() {
    if (mInfo.mInDone != 0) {
        mState = PASSIVE_SKILL_STATE_OPEN_PENDING;
    }
}

// Position of a pane relative to `scale`. Used by stepOpenPending, which goes to the opened page once the opening
// animation has ended.
static inline nw4r::math::VEC3 scaledPanePos(nw4r::lyt::Pane* pane, nw4r::lyt::Pane* scale,
                                             nw4r::lyt::Pane* root) {
    return ScalePaneWorldPos(pane, scale, root);
}

void UI::CPassiveSkillLine::stepOpenPending() {
    if (advanceAnimTransform(mSelfAnimIn, 1.0f) != 0) {
        mState = PASSIVE_SKILL_STATE_OPENED;
        mIdle = true;
        mSelfLayout->Animate(0);
        mSelfLayout->UnbindAnimation(mSelfAnimIn);
        mSelfLayout->BindAnimation(mSelfAnimLoop);
        mSelfLayout->SetAnimationEnable(mSelfAnimLoop, 1);
        updateCursor();
        nw4r::lyt::Pane* paneA =
            mSelfLayout->GetRootPane()->FindPaneByName("pic_fcbs_sl00", true);
        nw4r::lyt::Pane* paneB =
            mSelfLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        mInfo.setRootPos(scaledPanePos(paneA, paneB, mSelfLayout->GetRootPane()));
    }
    mSelfLayout->Animate(0);
    placeCells();
}

// Runs the closing animation, then waits for the menu to close.
void UI::CPassiveSkillLine::stepClosing() {
    if (AnimRewindFrame(mSelfAnimIn, 1.0f) != 0) {
        mState = PASSIVE_SKILL_STATE_CLOSE_PENDING;
        mSelfLayout->Animate(0);
        mSelfLayout->UnbindAnimation(mSelfAnimIn);
    }
    mSelfLayout->Animate(0);
    placeCells();
}

void UI::CPassiveSkillLine::stepClosePending() {
    if (!mInfo.mIdle) {
        return;
    }
    mState = PASSIVE_SKILL_STATE_IDLE;
    mIdle = true;
}

// Own page fades out; its panes change at frame 4. Then the friend page fades in.
void UI::CPassiveSkillLine::stepSelfFadeOut() {
    f32 frame = mInfo.mChangeFrame;
    if (4.0f == frame) {
        updateCursor();
        mSlotCur.setFrame(0xff);
    }
    if (advanceAnimTransform(mSelfAnimFadeOut, 1.0f) != 0) {
        if (mInfo.mIdle) {
            mSelfLayout->Animate(0);
            mSelfLayout->UnbindAnimation(mSelfAnimFadeOut);
            startFriendFadeIn();
        }
    }
    mSelfLayout->Animate(0);
    fadeCells();
}

// Friend page fades in, then takes input. The original has this body twice, here and in stepFriendReturn.
void UI::CPassiveSkillLine::stepFriendFadeIn() {
    if (advanceAnimTransform(mFriendAnimFadeIn, 1.0f) != 0) {
        if (mInfo.mIdle) {
            mState = PASSIVE_SKILL_STATE_FRIEND_PAGE;
            mIdle = true;
            mFriendLayout->Animate(0);
            mFriendLayout->UnbindAnimation(mFriendAnimFadeIn);
            updateCursor();
        }
    }
}

// Friend page fades out; its panes change at frame 4. Then the own page fades in.
void UI::CPassiveSkillLine::stepFriendFadeOut() {
    f32 frame = mInfo.mChangeFrame;
    if (4.0f == frame) {
        updateCursor();
        mSlotCur.setFrame(0xff);
    }
    if (AnimRewindFrame(mFriendAnimFadeIn, 1.0f) != 0) {
        if (mInfo.mIdle) {
            mFriendLayout->Animate(0);
            mFriendLayout->UnbindAnimation(mFriendAnimFadeIn);
            startSelfFadeIn();
        }
    }
}

// Own page fades in, then takes input.
void UI::CPassiveSkillLine::stepSelfFadeIn() {
    if (AnimRewindFrame(mSelfAnimFadeOut, 1.0f) != 0 && mInfo.mIdle) {
        mState = PASSIVE_SKILL_STATE_OPENED;
        mIdle = true;
        mSelfLayout->Animate(0);
        mSelfLayout->UnbindAnimation(mSelfAnimFadeOut);
        mSelfLayout->BindAnimation(mSelfAnimLoop);
        mSelfLayout->SetAnimationEnable(mSelfAnimLoop, 1);
        updateCursor();
    }
    mSelfLayout->Animate(0);
    fadeCells();
}

// Friend page fades out; between frames 3 and 5 the panes change to the skills to choose from.
void UI::CPassiveSkillLine::stepChoiceFriendFadeOut() {
    f32 frame = mInfo.mChangeFrame;
    if (frame >= 3.0f && frame <= 5.0f) {
        mFriendRow = 0;
        mFriendSlot = 0;
        updateFriendTree();
        updateCursor();
        mSlotCur.setFrame(0xff);
    }
    if (AnimRewindFrame(mFriendAnimFadeIn, 1.0f) != 0) {
        if (mInfo.mIdle) {
            mFriendLayout->Animate(0);
            mFriendLayout->UnbindAnimation(mFriendAnimFadeIn);
            startChoiceFadeIn();
        }
    }
}

// Skills to choose from fade in, then take input.
void UI::CPassiveSkillLine::stepChoiceFadeIn() {
    if (AnimRewindFrame(mSelfAnimFadeOut, 1.0f) != 0) {
        if (mInfo.mIdle) {
            mState = PASSIVE_SKILL_STATE_CHOICE;
            mIdle = true;
            mSelfLayout->Animate(0);
            mSelfLayout->UnbindAnimation(mSelfAnimFadeOut);
            updateCursor();
        }
    }
}

// Skills to choose from fade out; the panes change at frame 4. Then the friend page returns.
void UI::CPassiveSkillLine::stepChoiceFadeOut() {
    f32 frame = mInfo.mChangeFrame;
    if (4.0f == frame) {
        updateCursor();
        mSlotCur.setFrame(0xff);
    }
    if (advanceAnimTransform(mSelfAnimFadeOut, 1.0f) != 0) {
        if (mInfo.mIdle) {
            mSelfLayout->Animate(0);
            mSelfLayout->UnbindAnimation(mSelfAnimFadeOut);
            startFriendReturn();
        }
    }
}

// Friend page returns, then takes input.
void UI::CPassiveSkillLine::stepFriendReturn() {
    if (advanceAnimTransform(mFriendAnimFadeIn, 1.0f) != 0) {
        if (mInfo.mIdle) {
            mState = PASSIVE_SKILL_STATE_FRIEND_PAGE;
            mIdle = true;
            mFriendLayout->Animate(0);
            mFriendLayout->UnbindAnimation(mFriendAnimFadeIn);
            updateCursor();
        }
    }
}

// Once the system window is open, puts the cursor on its second answer.
void UI::CPassiveSkillLine::waitConfirmOpen() {
    if (mpSysWin != nullptr && mpSysWin->isIdle()) {
        if (mIsUnlink == 1) {
            mState = PASSIVE_SKILL_STATE_FRIEND_PAGE;
        } else {
            mState = PASSIVE_SKILL_STATE_CHOICE;
        }
        mSysWinChoice = 1;
        nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(mpSysWin, 1);
        mCur.setRootPaneTranslate(&pos);
        mCur.SetVisible(1);
    }
}

// Own page starts to fade out.
void UI::CPassiveSkillLine::startSelfFadeOut() {
    mState = PASSIVE_SKILL_STATE_SELF_FADE_OUT;
    mIdle = false;
    mSelfLayout->Animate(0);
    mSelfLayout->UnbindAnimation(mSelfAnimLoop);
    mSelfLayout->BindAnimation(mSelfAnimFadeOut);
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 1);
    mInfo.startAdvance();
    mSlotCur.setFrame(0xff);
}

// Own page starts to fade in.
void UI::CPassiveSkillLine::startSelfFadeIn() {
    mState = PASSIVE_SKILL_STATE_SELF_FADE_IN;
    mSelfLayout->BindAnimation(mSelfAnimFadeOut);
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 1);
    (mInfo).setSelfHint();
}

// Friend page starts to fade out, back to the own page.
void UI::CPassiveSkillLine::startFriendFadeOut() {
    mState = PASSIVE_SKILL_STATE_FRIEND_FADE_OUT;
    mIdle = false;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.startRewind();
    mSlotCur.setFrame(0xff);
}

// Friend page starts to fade in.
void UI::CPassiveSkillLine::startFriendFadeIn() {
    mState = PASSIVE_SKILL_STATE_FRIEND_FADE_IN;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.setFriendHint();
    updateFriendPage();
}

// Friend page starts to fade out, to the choice of a skill.
void UI::CPassiveSkillLine::startChoiceFriendFadeOut() {
    mState = PASSIVE_SKILL_STATE_CHOICE_FRIEND_FADE_OUT;
    mIdle = false;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.startRewind();
    mSlotCur.setFrame(0xff);
}

// Friend page starts to return after the choice.
void UI::CPassiveSkillLine::startFriendReturn() {
    mState = PASSIVE_SKILL_STATE_FRIEND_RETURN;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.toggleHints();
    updateOwnTree();
    updateFriendPage();
}

// Skills to choose from start to fade out.
void UI::CPassiveSkillLine::startChoiceFadeOut() {
    mState = PASSIVE_SKILL_STATE_CHOICE_FADE_OUT;
    mIdle = false;
    mSelfLayout->BindAnimation(mSelfAnimFadeOut);
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 1);
    mInfo.startAdvance();
    mSlotCur.setFrame(0xff);
}

// Skills to choose from start to fade in.
void UI::CPassiveSkillLine::startChoiceFadeIn() {
    mState = PASSIVE_SKILL_STATE_CHOICE_FADE_IN;
    mSelfLayout->BindAnimation(mSelfAnimFadeOut);
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 1);
    mInfo.toggleHints();
    updateFriendTree();
}

// Shows the faces of the current, the previous and the next party member.
void UI::CPassiveSkillLine::updateFaces() {
    u8 index = mPartyIndex;
    s8 next = index + 1;
    s8 prev = index - 1;
    if (next >= getPartyCount()) {
        next = 0;
    }
    if (prev < 0) {
        prev = getPartyCount() - 1;
    }
    u8 pcId = getPartyPcId(index);
    u8 nextId = getPartyPcId(next);
    u8 prevId = getPartyPcId(prev);
    u16 fileId = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", pcId);
    char* texName = MakeTplNameSysFile(fileId);
    void* resource = mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr);
    if (resource != nullptr) {
        TPLPalette* res = static_cast<TPLPalette*>(resource);
        PaneSetTexPaletteByName(mSelfLayout, "pic_fc_sl00", res);
        PaneSetTexPaletteByName(mSelfLayout, "pic_fc_sl02", res);
        PaneSetTexPaletteByName(mFriendLayout, "pic_fc_sl01", res);
    }
    mInfo.setFaces(nextId, prevId);
}

// Fills the own page: the five rows (the last two only when their flag is set) and the 25 cells with their icons
// and progress.
void UI::CPassiveSkillLine::updateOwnTree() {
    char bufTab[0x20];
    char buf[0x20];
    mSelfLayout->GetRootPane()->FindPaneByName("nul_fc_slpt", true)->SetVisible(false);
    mSelfLayout->GetRootPane()->FindPaneByName("pic_fcbs_sl00", true)->SetVisible(true);
    u8 pcId = getPartyPcId(mPartyIndex);
    for (u8 i = 1; i <= 5; i++) {
        sprintf(bufTab, "mf20_skl01_pc%02dcat%02d.tpl", pcId, i);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, bufTab, nullptr));
        if (res != nullptr) {
            sprintf(bufTab, "pic_cat%02d", i);
            PaneSetTexPaletteByName(mSelfLayout, bufTab, res);
        }
    }
    mSelfRow4Open = 0;
    mSelfRow5Open = 0;
    u32 charIndex = pcId - 1;
    u8 row4 = charIndex * 5 + 4;
    u8 row5 = pcId * 5;
    u8 flag = BdatGetU8Direct(gpPassiveSkillValueBdat, "flag", row4);
    if (getGameFlag(flag + FLAG_PASSIVE_SKILL) != 0) {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat04", true)->SetVisible(true);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs02.tpl", nullptr));
        if (res != nullptr) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis02", res);
        }
        for (u8 i = 0; i < 5; i++) {
            cells[3][i].mpLayout->GetRootPane()->SetVisible(true);
        }
        mSelfRow4Open = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat04", true)->SetVisible(false);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs04.tpl", nullptr));
        if (res != nullptr) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis02", res);
        }
        for (u8 i = 0; i < 5; i++) {
            cells[3][i].mpLayout->GetRootPane()->SetVisible(false);
        }
    }
    u8 flag5 = BdatGetU8Direct(gpPassiveSkillValueBdat, "flag", row5);
    if (getGameFlag(flag5 + FLAG_PASSIVE_SKILL) != 0) {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat05", true)->SetVisible(true);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs03.tpl", nullptr));
        if (res != nullptr) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis03", res);
        }
        for (u8 i = 0; i < 5; i++) {
            cells[4][i].mpLayout->GetRootPane()->SetVisible(true);
        }
        mSelfRow5Open = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat05", true)->SetVisible(false);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs05.tpl", nullptr));
        if (res != nullptr) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis03", res);
        }
        for (u8 i = 0; i < 5; i++) {
            cells[4][i].mpLayout->GetRootPane()->SetVisible(false);
        }
    }
    cf::CActorParamStatusTable* charSkills = cf::CtrlObjectParamWork::getCharEntry(pcId)->getStatusTable();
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
            u8 gridIdx = i + row * 5 + (pcId - 1) * 25;
            u8 shape = BdatGetU8Direct(gpPassiveSkillBdat, "shape", gridIdx);
            u8 targetKind = BdatGetU8Direct(gpPassiveSkillBdat, "target", gridIdx);
            u16 required = BdatGetU8Direct(gpPassiveSkillBdat, "point_PP", gridIdx);
            required *= 100;
            TPLPalette* res2 = nullptr;
            if (charSkills->treeSlots[row].entries[i].word == 0) {
                switch (shape) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c00.tpl", nullptr)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c01.tpl", nullptr)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c02.tpl", nullptr)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c03.tpl", nullptr)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c04.tpl", nullptr)); break;
                }
            } else if (targetKind == 1) {
                switch (shape) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a00.tpl", nullptr)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a01.tpl", nullptr)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a02.tpl", nullptr)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a03.tpl", nullptr)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a04.tpl", nullptr)); break;
                }
            } else {
                switch (shape) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b00.tpl", nullptr)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b01.tpl", nullptr)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b02.tpl", nullptr)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b03.tpl", nullptr)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b04.tpl", nullptr)); break;
                }
            }
            if (res2 != nullptr) {
                sprintf(buf, "pic_icbs_sl%02d_%02d", row + 1, i);
                PaneSetTexPaletteByName(mSelfLayout, buf, res2);
            }
            u16 iconId = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", gridIdx);
            TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(iconId), nullptr));
            if (res3 != nullptr) {
                sprintf(buf, "pic_ic_sl%02d_%02d", row + 1, i);
                PaneSetTexPaletteByName(mSelfLayout, buf, res3);
                CColorS10 black = PaneGetTevColorByName(mSelfLayout, buf, 0);
                CColorS10 white = PaneGetTevColorByName(mSelfLayout, buf, 1);
                if (charSkills->treeSlots[row].entries[i].word == 0) {
                    CColorS10* whiteColor = &CColorS10(0xf0, 0xf0, 0xeb, white.a);
                    CColorS10* blackColor = &CColorS10(0xf0, 0xf0, 0xeb, black.a);
                    PaneSetTevColorsByName(mSelfLayout, buf, blackColor, whiteColor);
                } else {
                    CColorS10* whiteColor = &CColorS10(0x2a, 0x22, 0x18, white.a);
                    CColorS10* blackColor = &CColorS10(0x2a, 0x22, 0x18, black.a);
                    PaneSetTevColorsByName(mSelfLayout, buf, blackColor, whiteColor);
                }
            }
            sprintf(buf, "pic_msk_sl%02d_%02d", row + 1, i);
            mSelfLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(false);
            nw4r::lyt::Layout* cellLayout = cells[row][i - 1].mpLayout;
            nw4r::lyt::AnimTransform* anim = cells[row][i - 1].mpAnimTrans;
            anim->SetFrame(0.0f);
            cellLayout->Animate(0);
            if (charSkills->treeSlots[row].entries[i].word == 0) {
                if (i == 1) {
                    s32 sp = charSkills->mRowSp[row];
                    f32 hasSp = sp;
                    f32 requiredSp = required;
                    f32 ratio = sp != 0 ? hasSp / requiredSp : 0.0f;
                    f32 lastFrame = anim->GetFrameSize() - 1.0f;
                    anim->SetFrame(lastFrame * ratio);
                    cellLayout->Animate(0);
                } else if (charSkills->treeSlots[row].GetEntry(i - 1)->word != 0) {
                    s32 sp = charSkills->mRowSp[row];
                    f32 hasSp = sp;
                    f32 requiredSp = required;
                    f32 ratio = sp != 0 ? hasSp / requiredSp : 0.0f;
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
            switch (shape) {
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
void UI::CPassiveSkillLine::updateFriendTree() {
    mSelfLayout->GetRootPane()->FindPaneByName("nul_fc_slpt", true)->SetVisible(true);
    mSelfLayout->GetRootPane()->FindPaneByName("pic_fcbs_sl00", true)->SetVisible(false);
    char bufB[0x20];
    char bufA[0x20];
    u8 friendId = getPartyPcId(mPartyIndex);
    u8 catBase = (friendId - 1) * 8;
    u8 slotShape = 0;
    u8 friendRow = 0;
    for (u8 idx = 0; idx < mFriendCount; idx++) {
        u8 other = mFriendIds[idx];
        if (other == friendId) {
            continue;
        }
        if (friendRow == mLinkRow) {
            friendId = other;
            for (u8 i = 1; i <= 5; i++) {
                if (i == mLinkSlot + 1) {
                    sprintf(bufB, "rvs_effect%02d", i);
                    slotShape = BdatGetU8Direct(gpPassiveSkillIconBdat, bufB, catBase + other);
                    break;
                }
            }
            break;
        }
        friendRow++;
        if (friendRow >= 6) {
            break;
        }
    }
    mFriendId = friendId;
    u16 fileId = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", friendId);
    const char* tplName = MakeTplNameSysFile(fileId);
    TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, tplName, nullptr));
    if (res != nullptr) {
        PaneSetTexPaletteByName(mSelfLayout, "pic_fc_pt00", res);
    }
    for (u8 i = 1; i <= 5; i++) {
        sprintf(bufA, "mf20_skl01_pc%02dcat%02d.tpl", friendId, i);
        TPLPalette* res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, bufA, nullptr));
        if (res2 != nullptr) {
            sprintf(bufA, "pic_cat%02d", i);
            PaneSetTexPaletteByName(mSelfLayout, bufA, res2);
        }
    }
    mFriendRow4Open = 0;
    mFriendRow5Open = 0;
    u8 row4 = (friendId - 1) * 5 + 4;
    u8 row5 = friendId * 5;
    u8 flag = BdatGetU8Direct(gpPassiveSkillValueBdat, "flag", row4);
    if (getGameFlag(flag + FLAG_PASSIVE_SKILL) != 0) {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat04", true)->SetVisible(true);
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs02.tpl", nullptr));
        if (res3 != nullptr) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis02", res3);
        }
        mFriendRow4Open = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat04", true)->SetVisible(false);
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs04.tpl", nullptr));
        if (res3 != nullptr) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis02", res3);
        }
    }
    u8 flag5 = BdatGetU8Direct(gpPassiveSkillValueBdat, "flag", row5);
    if (getGameFlag(flag5 + FLAG_PASSIVE_SKILL) != 0) {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat05", true)->SetVisible(true);
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs03.tpl", nullptr));
        if (res3 != nullptr) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis03", res3);
        }
        mFriendRow5Open = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat05", true)->SetVisible(false);
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_plbs05.tpl", nullptr));
        if (res3 != nullptr) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis03", res3);
        }
    }
    cf::CActorParamStatusTable* charSkills = cf::CtrlObjectParamWork::getCharEntry(friendId)->getStatusTable();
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
            u8 gridIdx = i + row * 5 + (friendId - 1) * 25;
            u8 shape = BdatGetU8Direct(gpPassiveSkillBdat, "shape", gridIdx);
            u8 targetKind = BdatGetU8Direct(gpPassiveSkillBdat, "target", gridIdx);
            BdatGetU8Direct(gpPassiveSkillBdat, "point_PP", gridIdx);
            TPLPalette* res2 = nullptr;
            if (charSkills->treeSlots[row].entries[i].word == 0) {
                switch (shape) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c00.tpl", nullptr)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c01.tpl", nullptr)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c02.tpl", nullptr)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c03.tpl", nullptr)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_c04.tpl", nullptr)); break;
                }
            } else if (targetKind == 1) {
                switch (shape) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a00.tpl", nullptr)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a01.tpl", nullptr)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a02.tpl", nullptr)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a03.tpl", nullptr)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a04.tpl", nullptr)); break;
                }
            } else {
                switch (shape) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b00.tpl", nullptr)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b01.tpl", nullptr)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b02.tpl", nullptr)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b03.tpl", nullptr)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b04.tpl", nullptr)); break;
                }
            }
            if (res2 != nullptr) {
                sprintf(bufB, "pic_icbs_sl%02d_%02d", row + 1, i);
                PaneSetTexPaletteByName(mSelfLayout, bufB, res2);
            }
            u16 msgId2 = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", gridIdx);
            res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, MakeTplNameSysFile(msgId2), nullptr));
            if (res2 != nullptr) {
                sprintf(bufB, "pic_ic_sl%02d_%02d", row + 1, i);
                PaneSetTexPaletteByName(mSelfLayout, bufB, res2);
                CColorS10 black = PaneGetTevColorByName(mSelfLayout, bufB, 0);
                CColorS10 white = PaneGetTevColorByName(mSelfLayout, bufB, 1);
                if (charSkills->treeSlots[row].entries[i].word == 0) {
                    CColorS10* whiteColor = &CColorS10(0xf0, 0xf0, 0xeb, white.a);
                    CColorS10* blackColor = &CColorS10(0xf0, 0xf0, 0xeb, black.a);
                    PaneSetTevColorsByName(mSelfLayout, bufB, blackColor, whiteColor);
                } else {
                    CColorS10* whiteColor = &CColorS10(0x2a, 0x22, 0x18, white.a);
                    CColorS10* blackColor = &CColorS10(0x2a, 0x22, 0x18, black.a);
                    PaneSetTevColorsByName(mSelfLayout, bufB, blackColor, whiteColor);
                }
            }
            sprintf(bufB, "pic_msk_sl%02d_%02d", row + 1, i);
            mSelfLayout->GetRootPane()->FindPaneByName(bufB, true)
                ->SetVisible(charSkills->treeSlots[row].entries[i].word == 0);
            switch (shape) {
            case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_lck00.tpl", nullptr)); break;
            case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_lck01.tpl", nullptr)); break;
            case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_lck02.tpl", nullptr)); break;
            case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_lck03.tpl", nullptr)); break;
            case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_lck04.tpl", nullptr)); break;
            }
            if (res2 != nullptr) {
                nw4r::lyt::Pane* lockPane = mSelfLayout->GetRootPane()->FindPaneByName(bufB, true);
                if (lockPane != nullptr) {
                    PaneSetTexPaletteByName(mSelfLayout, bufB, res2);
                    CColorS10 black = PaneGetTevColorByName(mSelfLayout, bufB, 0);
                    CColorS10 white = PaneGetTevColorByName(mSelfLayout, bufB, 1);
                    PaneSetTevColors(lockPane, &CColorS10(0, 0, 0, black.a), &CColorS10(0, 0, 0, white.a));
                    lockPane->SetAlpha(0xa0);
                }
            }

            // Cursor frame: shown on the cells of the selected shape and on
            // the cells the current character has already linked.
            sprintf(bufB, "pic_curs_sl%02d_%02d", row + 1, i);
            mSelfLayout->GetRootPane()->FindPaneByName(bufB, true)->SetVisible(shape == slotShape);
            u8 ch = getPartyPcId(mPartyIndex);
            u8 tab = mFriendId;
            CPcKizunaSlot* linked =
                &cf::CtrlObjectParamWork::getCharEntry(ch)->mStatusTable
                    .linkedSlots[sPassiveSkillCharRows[ch - 1][tab - 1]];
            BOOL found = FALSE;
            for (u8 slot = 1; slot <= 5; slot++) {
                u32 skill = linked->entries[slot].word;
                if (skill == gridIdx) {
                    found = TRUE;
                    mSelfLayout->GetRootPane()->FindPaneByName(bufB, true)->SetVisible(true);
                    break;
                }
            }
            mCanLink[row][i - 1] = false;
            if (mSelfLayout->GetRootPane()->FindPaneByName(bufB, true)->IsVisible()) {
                sprintf(bufB, "pic_curs_sl%02d_%02d", row + 1, i);
                nw4r::lyt::Pane* cursorPane = mSelfLayout->GetRootPane()->FindPaneByName(bufB, true);
                if (found) {
                    TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_curs03.tpl", nullptr));
                    if (tex != nullptr) {
                        PaneSetTexPalette(cursorPane, tex);
                        PaneSetTevColors(cursorPane, &CColorS10(0x48, 0x3a, 0x21, 0), &CColorS10(0xff, 0xff, 0xfa, 0xff));
                    }
                } else {
                    // Link points left to the character once the selected slot is empty, against the cost of this skill.
                    cf::CActorParamStatusTable* own = cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex))->getStatusTable();
                    int used = 0;
                    for (u8 r = 0; r < 6; r++) {
                        for (u8 s = 1; s <= 5; s++) {
                            if (own->getLinkedSlot(r)->GetEntry(s)->word != 0) {
                                used += BdatGetU16Direct(gpPassiveSkillBdat, "point_SP",
                                    own->getLinkedSlot(r)->GetEntry(s)->word);
                            }
                        }
                    }
                    u8 ownCh = getPartyPcId(mPartyIndex);
                    u8 ownRow = sPassiveSkillCharRows[ownCh - 1][mFriendId - 1];
                    if (own->linkedSlots[ownRow].GetEntry(mLinkSlot + 1)->word != 0) {
                        used -= BdatGetU16Direct(gpPassiveSkillBdat, "point_SP",
                            own->linkedSlots[ownRow].GetEntry(mLinkSlot + 1)->word);
                    }
                    int remaining = own->mLinkPoints;
                    remaining -= used;
                    u16 cost = BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", (u8)(i + row * 5 + (mFriendId - 1) * 25));
                    sprintf(bufB, "pic_msk_sl%02d_%02d", row + 1, i);
                    if (remaining >= cost && !mSelfLayout->GetRootPane()->FindPaneByName(bufB, true)->IsVisible()) {
                        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_curs01.tpl", nullptr));
                        if (tex != nullptr) {
                            PaneSetTexPalette(cursorPane, tex);
                            PaneSetTevColors(cursorPane, &CColorS10(0xff, 0xff, 0xfa, 0), &CColorS10(0xff, 0xff, 0xfa, 0xff));
                        }
                        mCanLink[row][i - 1] = true;
                    } else {
                        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl00_curs02.tpl", nullptr));
                        if (tex != nullptr) {
                            PaneSetTexPalette(cursorPane, tex);
                            PaneSetTevColors(cursorPane, &CColorS10(0xaa, 0x19, 0x19, 0), &CColorS10(0xff, 0xff, 0xfa, 0xff));
                        }
                    }
                }
            }
        }
    }
}

// Fills the friend page: for every other party member the face and the five link slots with their icons and colours.
void UI::CPassiveSkillLine::updateFriendPage() {
    u8 pcId = getPartyPcId(mPartyIndex);
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(pcId)->mStatusTable;
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt01", true)->SetVisible(false);
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt02", true)->SetVisible(false);
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt03", true)->SetVisible(false);
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt04", true)->SetVisible(false);
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt05", true)->SetVisible(false);
    mFriendLayout->GetRootPane()->FindPaneByName("nul_pt06", true)->SetVisible(false);
    u8 catBase = (pcId - 1) * 8;
    char buf[0x20];
    u8 friendRow = 0;
    for (u8 idx = 0; idx < mFriendCount; idx++) {
        u8 friendId = mFriendIds[idx];
        if (friendId == pcId) {
            continue;
        }
        sprintf(buf, "nul_pt%02d", friendRow + 1);
        mFriendLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(true);
        u16 fileId = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", friendId);
        char* texName = MakeTplNameSysFile(fileId);
        TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
        if (res != nullptr) {
            sprintf(buf, "pic_fc_pt%02d", friendRow + 1);
            PaneSetTexPaletteByName(mFriendLayout, buf, res);
        }
        u8 row = sPassiveSkillCharRows[pcId - 1][friendId - 1];
        u8 openCount = 0;
        for (u8 s = 1; s <= 5; s++) {
            sprintf(buf, "rvs_effect%02d", s);
            u8 shape = BdatGetU8Direct(gpPassiveSkillIconBdat, buf, catBase + friendId);
            CPcKizunaSlotEntry* slot = charSkills->linkedSlots[row].GetEntry(s);
            TPLPalette* res2 = nullptr;
            TPLPalette* res3;
            if ((slot->mFlag & CPcKizunaSlotEntry::FLAG_OPEN) == 0) {
                switch (shape) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_e00.tpl", nullptr)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_e01.tpl", nullptr)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_e02.tpl", nullptr)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_e03.tpl", nullptr)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_e04.tpl", nullptr)); break;
                }
                res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            } else if (slot->word != 0) {
                u8 targetKind = BdatGetU8Direct(gpPassiveSkillBdat, "target", slot->word);
                if (targetKind == 1) {
                    switch (shape) {
                    case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a00.tpl", nullptr)); break;
                    case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a01.tpl", nullptr)); break;
                    case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a02.tpl", nullptr)); break;
                    case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a03.tpl", nullptr)); break;
                    case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_a04.tpl", nullptr)); break;
                    }
                } else if (targetKind == 2) {
                    switch (shape) {
                    case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b00.tpl", nullptr)); break;
                    case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b01.tpl", nullptr)); break;
                    case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b02.tpl", nullptr)); break;
                    case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b03.tpl", nullptr)); break;
                    case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_b04.tpl", nullptr)); break;
                    }
                }
                fileId = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", slot->word);
                texName = MakeTplNameSysFile(fileId);
                res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
            } else {
                switch (shape) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_d00.tpl", nullptr)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_d01.tpl", nullptr)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_d02.tpl", nullptr)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_d03.tpl", nullptr)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf20_skl02_icnbs_d04.tpl", nullptr)); break;
                }
                res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            }
            if (res2 != nullptr) {
                sprintf(buf, "pic_icbs_pt%02d_%02d", friendRow + 1, s);
                PaneSetTexPaletteByName(mFriendLayout, buf, res2);
            }
            if (res3 != nullptr) {
                sprintf(buf, "pic_ic_pt%02d_%02d", friendRow + 1, s);
                PaneSetTexPaletteByName(mFriendLayout, buf, res3);
                CColorS10 black = PaneGetTevColorByName(mFriendLayout, buf, 0);
                CColorS10 white = PaneGetTevColorByName(mFriendLayout, buf, 1);
                if ((slot->mFlag & CPcKizunaSlotEntry::FLAG_OPEN) == 0) {
                    CColorS10* whiteColor = &CColorS10(0xf0, 0xf0, 0xeb, white.a);
                    CColorS10* blackColor = &CColorS10(0xf0, 0xf0, 0xeb, black.a);
                    PaneSetTevColorsByName(mFriendLayout, buf, blackColor, whiteColor);
                } else {
                    CColorS10* whiteColor = &CColorS10(0x2a, 0x22, 0x18, white.a);
                    CColorS10* blackColor = &CColorS10(0x2a, 0x22, 0x18, black.a);
                    PaneSetTevColorsByName(mFriendLayout, buf, blackColor, whiteColor);
                }
            }
            if (s > 1 && (slot->mFlag & CPcKizunaSlotEntry::FLAG_OPEN) != 0) {
                openCount++;
            }
        }
        sprintf(buf, "pic_line_pt%02d", friendRow + 1);
        nw4r::lyt::Pane* pane = mFriendLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::lyt::Size pos = pane->GetSize();
        pos.height = mLineHeight + 43.0f * openCount;
        pane->SetSize(pos);

        friendRow++;
        if (friendRow >= 6) {
            break;
        }
    }
}

// Moves the cursor to the selected cell of the page and shows the cell in the info window.
void UI::CPassiveSkillLine::updateCursor() {
    char buf[0x20];
    CPcKizunaSlot* rec;
    if (mState <= PASSIVE_SKILL_STATE_OPENED) {
        if (mSelfSlot == 0) {
            sprintf(buf, "pic_cat%02d", mSelfRow + 1);
            mSlotCur.setFrame(0);
        } else {
            sprintf(buf, "pic_icbs_sl%02d_%02d", mSelfRow + 1, mSelfSlot);
            mSlotCur.setFrame(1);
        }
        nw4r::lyt::Pane* cell = mSelfLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::lyt::Pane* scale = mSelfLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(cell, scale, mSelfLayout->GetRootPane());
        mSlotCur.setPos(pos);
        s8 col = mSelfSlot;
        if (col != 0) {
            u8 id = getPartyPcId(mPartyIndex);
            mInfo.refreshSkillCell(CPassiveSkillInfo::CELL_OWN_SKILL, id, mSelfRow, col - 1, 0);
        } else {
            u8 row = mSelfRow;
            u8 id = getPartyPcId(mPartyIndex);
            char valueBuf[0x20];
            u8 idx = row + (id - 1) * 5 + 1;
            char* text = BdatGetStrDirect(gpPassiveSkillCharBdat, "name", idx);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_nm01", text, nullptr);
            text = BdatGetStrDirect(gpPassiveSkillCharBdat, "help", idx);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp01", text, nullptr);
            text = BdatGetStrByTableKey("MNU_passive", "name", PASSIVE_MSG_TYPE_1);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp02", text, nullptr);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value03", "", nullptr);
            u8 effectId = BdatGetU8Direct(gpPassiveSkillValueBdat, "skill", idx);
            text = BdatGetStrDirect(gpPassiveSkillEffectBdat, "name", effectId);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp03", text, nullptr);
            u8 valueType = BdatGetU8Direct(gpPassiveSkillEffectBdat, "val_type", effectId);
            rec = &cf::CtrlObjectParamWork::getCharEntry(id)->mStatusTable.treeSlots[row];
            u8 i, complete;
            for (complete = 1, i = 1; i <= 5; i++) {
                if (rec->entries[i].word == 0) {
                    sprintf(valueBuf, "val%d", i);
                    u8 effectValue = BdatGetU8Direct(gpPassiveSkillValueBdat, valueBuf, idx);
                    if (effectValue != 0 && rec->entries[i].word != 0xe && rec->entries[i].word != 0x4b &&
                        rec->entries[i].word != 0xa5 && rec->entries[i].word != 0xc8) {
                        char* valueLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x12);
                        LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04", valueLabel, nullptr);
                        char* valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
                        if (valueType == 1) {
                            sprintf(valueBuf, "%d", effectValue);
                        } else {
                            sprintf(valueBuf, "%d%s", effectValue, valueUnit);
                        }
                        LayoutSetTextBoxText(mInfo.mpLayout, "txt_value04", valueBuf, nullptr);
                    } else {
                        LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04", "", nullptr);
                        LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value04", "", nullptr);
                    }
                    complete = 0;
                    break;
                }
            }
            if (complete != 0) {
                u8 effectValue = BdatGetU8Direct(gpPassiveSkillValueBdat, "val6", idx);
                if (effectValue != 0) {
                    char* valueLabel = BdatGetStrByTableKey("MNU_passive", "name", 0x12);
                    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04", valueLabel, nullptr);
                    char* valueUnit = BdatGetStrByTableKey("MNU_passive", "name", 0x6);
                    if (valueType == 1) {
                        sprintf(valueBuf, "%d", effectValue);
                    } else {
                        sprintf(valueBuf, "%d%s", effectValue, valueUnit);
                    }
                    LayoutSetTextBoxText(mInfo.mpLayout, "txt_value04", valueBuf, nullptr);
                } else {
                    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp04", "", nullptr);
                    LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value04", "", nullptr);
                }
            }
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_exp05", "", nullptr);
            LayoutSetTextBoxFmtValue(mInfo.mpLayout, "txt_value05", "", nullptr);
            mInfo.showLinkPoints(id);
            mInfo.showSkillPoints(0, row, 0);
        }
    } else if (mState <= PASSIVE_SKILL_STATE_FRIEND_PAGE) {
        sprintf(buf, "pic_icbs_pt%02d_%02d", mLinkRow + 1, mLinkSlot + 1);
        mSlotCur.setFrame(1);
        nw4r::lyt::Pane* cell = mFriendLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::lyt::Pane* scale = mFriendLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(cell, scale, mFriendLayout->GetRootPane());
        mSlotCur.setPos(pos);
        u8 id = getPartyPcId(mPartyIndex);
        cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(id)->mStatusTable;
        u8 friendRow = 0;
        u8 skill = 0;
        u8 closed = 0;
        for (u8 i = 0; i < mFriendCount; i++) {
            u8 friendId = mFriendIds[i];
            if (friendId == id) {
                continue;
            }
            if (friendRow == mLinkRow) {
                u8 row = sPassiveSkillCharRows[id - 1][friendId - 1];
                CPcKizunaSlotEntry* rec = &charSkills->linkedSlots[row].entries[mLinkSlot + 1];
                skill = rec->word;
                closed = !(rec->mFlag & CPcKizunaSlotEntry::FLAG_OPEN);
            }
            friendRow++;
            if (friendRow >= 6) {
                break;
            }
        }
        mInfo.refreshSkillCell(CPassiveSkillInfo::CELL_LINKED_SKILL, id, skill, closed, mLinkSlot);
    } else if (mState <= PASSIVE_SKILL_STATE_CHOICE) {
        sprintf(buf, "pic_icbs_sl%02d_%02d", mFriendRow + 1, mFriendSlot + 1);
        mSlotCur.setFrame(1);
        nw4r::lyt::Pane* cell = mSelfLayout->GetRootPane()->FindPaneByName(buf, true);
        nw4r::lyt::Pane* scale = mSelfLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(cell, scale, mSelfLayout->GetRootPane());
        mSlotCur.setPos(pos);
        u8 id = getPartyPcId(mPartyIndex);
        mInfo.refreshSkillCell(CPassiveSkillInfo::CELL_FRIEND_SKILL, mFriendId, mFriendRow, mFriendSlot, id);
    }
}

// Whether the skill under the cursor can be linked.
bool UI::CPassiveSkillLine::canLinkCell() {
    return mCanLink[mFriendRow][mFriendSlot];
}

// Whether the link slot under the cursor is open.
bool UI::CPassiveSkillLine::isSlotOpen() {
    u8 id = getPartyPcId(mPartyIndex);
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(id)->mStatusTable;
    const u8* table = sPassiveSkillCharRows[id - 1];
    u8 count = mFriendCount;
    u8 friendRow = 0;
    for (u8 j = 0; j < count; j++) {
        u8 friendId = mFriendIds[j];
        if (friendId == id) {
            continue;
        }
        if (friendRow == mLinkRow) {
            u8 row = table[friendId - 1];
            CPcKizunaSlotEntry* slot = charSkills->linkedSlots[row].GetEntry(mLinkSlot + 1);
            if ((slot->mFlag & CPcKizunaSlotEntry::FLAG_OPEN) != 0) {
                return true;
            }
        }
        friendRow++;
        if (friendRow >= 6) {
            break;
        }
    }
    return false;
}

// Whether the link slot under the cursor holds a skill.
bool UI::CPassiveSkillLine::isSlotTaken() {
    u8 id = getPartyPcId(mPartyIndex);
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(id)->mStatusTable;
    const u8* table = sPassiveSkillCharRows[id - 1];
    u8 count = mFriendCount;
    u8 friendRow = 0;
    for (u8 j = 0; j < count; j++) {
        u8 friendId = mFriendIds[j];
        if (friendId == id) {
            continue;
        }
        if (friendRow == mLinkRow) {
            u8 row = table[friendId - 1];
            CPcKizunaSlotEntry* slot = charSkills->linkedSlots[row].GetEntry(mLinkSlot + 1);
            if (slot->word != 0) {
                return true;
            }
        }
        friendRow++;
        if (friendRow >= 6) {
            break;
        }
    }
    return false;
}

#include "kyoshin/cf/object/CfObjectObj.hpp" // getCfObjectPc

// Takes off the armour that was only allowed by the lost skill (0x85 heavy armour, 0x84 medium armour) and
// updates the models.
void UI::CPassiveSkillLine::takeOffArmor() {
    u8 pcId = getPartyPcId(mPartyIndex);
    cf::CtrlObjectParamEntry* member =
        cf::CtrlObjectParamWork::getCharEntry(pcId);
    s16 ids[5];
    ids[0] = member->equip.items[cf::CtrlObjectParamEquipStats::SLOT_HEAD];
    ids[1] = member->equip.items[cf::CtrlObjectParamEquipStats::SLOT_BODY];
    ids[2] = member->equip.items[cf::CtrlObjectParamEquipStats::SLOT_ARM];
    ids[3] = member->equip.items[cf::CtrlObjectParamEquipStats::SLOT_WAIST];
    ids[4] = member->equip.items[cf::CtrlObjectParamEquipStats::SLOT_LEGG];
    u8 kinds[5] = {ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
    for (u8 i = 0; i < 5; i++) {
        s16 itemId = ids[i];
        if (itemId == -1) {
            continue;
        }
        int kind = kinds[i];
        CItemData* item = CItemBlock::getKindItem(kind, itemId);
        if (item == nullptr || item->mBits == 0) {
            continue;
        }
        u16 itemRow = BdatGetItemId(item->mWord.mId);
        u8 takeOff = 0;
        u8 armType = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", itemRow);
        if (mLostArmorSkill == cf::SKILL_WEARS_HEAVY_ARMOUR) {
            if (armType == ARM_TYPE_HEAVY) {
                takeOff = 1;
            }
        } else if (mLostArmorSkill == cf::SKILL_WEARS_MEDIUM_ARMOUR && armType == ARM_TYPE_MEDIUM) {
            takeOff = 1;
        }
        if (takeOff != 0) {
            switch (kind) {
            case ITEM_KIND_HEAD:
                member->setEquipSlot0(-1);
                break;
            case ITEM_KIND_BODY:
                member->setEquipSlot1(-1);
                break;
            case ITEM_KIND_ARM:
                member->setEquipSlot2(-1);
                break;
            case ITEM_KIND_WAIST:
                member->setEquipSlot3(-1);
                break;
            case ITEM_KIND_LEGG:
                member->setEquipSlot4(-1);
                break;
            }
        }
    }
    member->copyParamToActor();
    if (mPartyIndex < 3) {
        u32 memberLists[3] = {cf::CfObjEnumList::ENUM_LEADER, cf::CfObjEnumList::ENUM_MEMBER_2,
                        cf::CfObjEnumList::ENUM_MEMBER_3};
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(memberLists[mPartyIndex], 0);
        if (holder.get()->mObjList.mCount >= 1) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
            cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(slot->object);
            if (move != nullptr) {
                cf::CfObjectPc* pc = getCfObjectPc(move);
                if (pc != nullptr) {
                    pc->setupFrame(0);
                }
            }
        }
    }
}

// Puts the 25 cells on the panes that mark their places.
void UI::CPassiveSkillLine::placeCells() {
    char buf[0x28];
    for (u8 row = 0; row < 5; row++) {
        for (u8 col = 0; col < 5; col++) {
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
void UI::CPassiveSkillLine::fadeCells() {
    u8 v = mSelfLayout->GetRootPane()
                ->FindPaneByName("nul_all", true)
                ->GetAlpha();
    // The pane alpha is a byte fraction of 255.
    f32 f = (f32)v;
    f /= 255.0f;
    if (f > 1.0f) {
        f = 1.0f;
    } else {
        if (f < 0.0f) {
            f = 0.0f;
        }
    }
    UI::CPSkillGridCell* cellRow;
    s32 scaled = 160.0f * f;
    for (u8 row = 0; row < 5; row++) {
        cellRow = &cells[row][0];
        for (u8 col = 0; col < 5; col++) {
            cellRow[col].mpLayout->GetRootPane()
                ->FindPaneByName("pic_lock00", true)
                ->SetAlpha(scaled);
            cellRow[col].mpLayout->GetRootPane()
                ->FindPaneByName("pic_lock01", true)
                ->SetAlpha(scaled);
            cellRow[col].mpLayout->GetRootPane()
                ->FindPaneByName("pic_lock02", true)
                ->SetAlpha(scaled);
            cellRow[col].mpLayout->GetRootPane()
                ->FindPaneByName("pic_lock03", true)
                ->SetAlpha(scaled);
            cellRow[col].mpLayout->GetRootPane()
                ->FindPaneByName("pic_lock04", true)
                ->SetAlpha(scaled);
            cellRow[col].mpLayout->Animate(0);
        }
    }
}

// How often the character has the skill, own and linked ones counted.
u8 UI::CPassiveSkillLine::countSkill(int skill) {
    cf::CActorParamStatusTable* charSkills = &cf::CtrlObjectParamWork::getCharEntry(getPartyPcId(mPartyIndex))->mStatusTable;
    u8 count = 0;
    CPcKizunaSlot* rec;
    for (u8 row = 0; row < 5; row++) {
        rec = &charSkills->treeSlots[row];
        for (u8 slot = 1; slot <= 5; slot++) {
            if (rec->entries[slot].word != 0) {
                u16 cell = rec->entries[slot].mSkill;
                if (cell == skill) {
                    count++;
                }
            }
        }
    }
    for (u8 row = 0; row < 6; row++) {
        rec = &charSkills->linkedSlots[row];
        for (u8 slot = 1; slot <= 5; slot++) {
            if (rec->entries[slot].word != 0) {
                u16 cell = rec->entries[slot].mSkill;
                if (cell == skill) {
                    count++;
                }
            }
        }
    }
    return count;
}

// The window and the line are filled once the files are loaded.
UI::CPassiveSkill::CPassiveSkill()
    : mArcFile(nullptr), mBdatFile(nullptr), mArcResAcc(nullptr), mLoaded(0), mState(PASSIVE_MENU_STATE_CLOSED), mReady(false),
      mIdle(true), mLine(nullptr), mSysWin(0) {}

UI::CPassiveSkill::~CPassiveSkill() {}

#include "kyoshin/KyoshinHeap.hpp"

// Loads the menu files. The affinity of each of the 21 pairs opens one to five link slots on both sides, at 1000,
// 2000, 3000 and 5000 points.
void UI::CPassiveSkill::loadSkillData() {
    mArcFile = CDeviceFile::readFile(
        (mtl::ALLOC_HANDLE)mtl::MemManager::getHandleMEM2(), "menu/jp/PassiveSkill.arc",
        this, 0, 0);
    mBdatFile = CDeviceFile::readFileToBuffer(
        KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_psv.bin",
        this, 0, 0);

    mSysWin = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
    mSysWin.loadSystemArc();
    for (u8 i = 1; i <= 0x15; i++) {
        u8 relateFlag = i + FLAG_PC_RELATE;
        u16 affinity = getGameFlag(relateFlag);
        u8 pcId = 0;
        u8 otherPcId = 0;
        FetchRelatePair(&pcId, &otherPcId, relateFlag);

        cf::CActorParamStatusTable* charSkills1 = &cf::CtrlObjectParamWork::getCharEntry(pcId)->mStatusTable;
        u8 slotCount1 = 0;
        u8 row1 = sPassiveSkillCharRows[pcId - 1][otherPcId - 1];
        if (affinity < 3000) {
            if (affinity < 2000) {
                if (affinity < 1000) {
                    slotCount1 = 1;
                } else {
                    slotCount1 = 2;
                }
            } else {
                slotCount1 = 3;
            }
        } else if (affinity < 10001) {
            if (affinity < 5000) {
                slotCount1 = 4;
            } else {
                slotCount1 = 5;
            }
        }
        for (u8 s = 1; s <= slotCount1; s++) {
            CPcKizunaSlotEntry* entry = charSkills1->linkedSlots[row1].GetEntry(s);
            if ((entry->mFlag & CPcKizunaSlotEntry::FLAG_OPEN) == 0) {
                entry->mFlag |= CPcKizunaSlotEntry::FLAG_OPEN;
            }
        }

        cf::CActorParamStatusTable* charSkills2 = &cf::CtrlObjectParamWork::getCharEntry(otherPcId)->mStatusTable;
        u8 slotCount2 = 0;
        u8 row2 = sPassiveSkillCharRows[otherPcId - 1][pcId - 1];
        if (affinity < 3000) {
            if (affinity < 2000) {
                if (affinity < 1000) {
                    slotCount2 = 1;
                } else {
                    slotCount2 = 2;
                }
            } else {
                slotCount2 = 3;
            }
        } else if (affinity < 10001) {
            if (affinity < 5000) {
                slotCount2 = 4;
            } else {
                slotCount2 = 5;
            }
        }
        for (u8 s = 1; s <= slotCount2; s++) {
            CPcKizunaSlotEntry* entry = charSkills2->linkedSlots[row2].GetEntry(s);
            if ((entry->mFlag & CPcKizunaSlotEntry::FLAG_OPEN) == 0) {
                entry->mFlag |= CPcKizunaSlotEntry::FLAG_OPEN;
            }
        }
    }
}
void UI::CPassiveSkill::update() {
    if (mLoaded == 0) {
        return;
    }
    if (mState == PASSIVE_MENU_STATE_CLOSED) {
        return;
    }
    switch (mState) {
    case PASSIVE_MENU_STATE_OPENING:
        finishOpen();
        break;
    case PASSIVE_MENU_STATE_CLOSING:
        finishClose();
        break;
    }
    mLine.update();
}

void UI::CPassiveSkill::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded == 0) {
        return;
    }
    if (mState == PASSIVE_MENU_STATE_CLOSED) {
        return;
    }
    return mLine.draw(drawInfo);
}

void UI::CPassiveSkill::teardown() {
    CBdat::clearEntry(2);
    closeFileHandle(&mArcFile);
    closeFileHandle(&mBdatFile);
    mLoaded = 0;
    mLine.teardown();
    mSysWin.termLayout();
    releaseArcResourceAccessor(mArcResAcc);
    mArcResAcc = nullptr;
    mMemRegion.deleteRegion();
    for (u8 i = 1; i <= 8; i++) {
        cf::CtrlObjectParamWork::getCharEntry(i)->updateParam(1);
    }
}
bool UI::CPassiveSkill::isReady() {
    if (mSysWin.isReady()) {
        return mReady;
    }
    return false;
}

bool UI::CPassiveSkill::isIdle() {
    if (mLine.isIdle()) {
        return mIdle;
    }
    return false;
}

// Whether the friend page or the choice is shown.
bool UI::CPassiveSkill::isFriendPage() {
    return mLine.mState >= UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_SELF_FADE_OUT;
}

// Opens the menu.
void UI::CPassiveSkill::open() {
    if (mState != PASSIVE_MENU_STATE_CLOSED) {
        return;
    }
    if (mLine.mpSysWin == nullptr) {
        mLine.mpSysWin = &mSysWin;
    }
    mState = PASSIVE_MENU_STATE_OPENING;
    mIdle = false;
    mLine.beginOpen();
}

// Closes the menu.
void UI::CPassiveSkill::close() {
    if (mState == PASSIVE_MENU_STATE_OPEN) {
        mState = PASSIVE_MENU_STATE_CLOSING;
        mIdle = false;
        mLine.beginClose();
        playUISound(6);
    }
}
void UI::CPassiveSkill::cancel() {
    // Cancel button: leaves the choice, or closes the system window.
    if (mLine.mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
        mLine.cancel();
    } else if (mSysWin.isOpened()) {
        mLine.cancelSysWin();
    } else {
        mLine.switchPage();
    }
}

void UI::CPassiveSkill::confirm() {
    mLine.confirm(); }
void UI::CPassiveSkill::moveUp() {
    mLine.moveUp(); }
void UI::CPassiveSkill::moveDown() {
    mLine.moveDown(); }
void UI::CPassiveSkill::moveLeft() {
    mLine.moveLeft(); }
void UI::CPassiveSkill::moveRight() {
    mLine.moveRight(); }
void UI::CPassiveSkill::nextMember() {
    mLine.nextMember(); }
void UI::CPassiveSkill::prevMember() {
    mLine.prevMember(); }
void UI::CPassiveSkill::switchPage() {
    mLine.switchPage(); }

// Row of the key help for the current page. It depends on tutorial flag 0x33, on the page and on whether there
// is more than one party member; 0 while the system window is open, 0x5F while the arrows are shown.
u8 UI::CPassiveSkill::getKeyHelpId() {
    if (mSysWin.isOpened()) {
        return 0;
    }
    if (mLine.mInfo.mArrows.mVisible != 0) {
        return 0x5f;
    }
    u8 count = getPartyCount();
    int canSwitch = count > 1;
    {
        bool off = getGameFlag(FLAG_TUTORIAL + 0x33) == 0;
        if (off ||
            (getGameFlag(FLAG_GAME_CLEAR) != 0 && getGameFlag(FLAG_SCENARIO) < 0x38)) {
            u8 state = mLine.mState;
            if (state == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
                return 0x62;
            }
            if (state >= UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_SELF_FADE_OUT) {
                return canSwitch != 0 ? 0x61 : 0x64;
            }
            return canSwitch != 0 ? 0x60 : 0x63;
        }
        u8 state = mLine.mState;
        if (state == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
            return 0x5c;
        }
        if (state >= UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_SELF_FADE_OUT) {
            return canSwitch != 0 ? 0x5b : 0x5e;
        }
        return canSwitch != 0 ? 0x5a : 0x5d;
    }
}

void UI::CPassiveSkill::setArrowsVisible(u8 val) {
    mLine.mInfo.mArrows.mVisible = val; }
void UI::CPassiveSkill::unlink() {
    mLine.unlink(); }
bool UI::CPassiveSkill::isSysWinOrChoice() {
    if (isSysWinOpened()) {
        return true;
    }
    return mLine.mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE;
}

// Must stay out of line: the original calls this short body.
__declspec(noinline) bool UI::CPassiveSkill::isSysWinOpened() { return mSysWin.isOpened(); }  // noinline-ok: the original calls it from here on

// Once the opening animation has ended, the menu is open.
void UI::CPassiveSkill::finishOpen() {
    if (mLine.isIdle()) {
        mState = PASSIVE_MENU_STATE_OPEN;
        mIdle = true;
    }
}

// Once the closing animation has ended, the menu is closed.
void UI::CPassiveSkill::finishClose() {
    if (mLine.isIdle()) {
        mState = PASSIVE_MENU_STATE_CLOSED;
        mIdle = true;
    }
}

// Once both files are loaded, opens the first link slot of all 21 pairs on both sides.
void UI::CPassiveSkill::openFirstSlots() {
    if (mArcResAcc == nullptr || mBdatFile != nullptr) {
        return;
    }
    mReady = true;
    mLoaded = 1;
    for (u8 i = 1; i <= 0x15; i++) {
            u8 relateFlag = i + FLAG_PC_RELATE;
            getGameFlag(relateFlag);
            u8 pcId = 0;
            u8 otherPcId = 0;
            FetchRelatePair(&pcId, &otherPcId, relateFlag);
            cf::CtrlObjectParamEntry* entry1 = cf::CtrlObjectParamWork::getCharEntry(pcId);
            u8 row1 = sPassiveSkillCharRows[pcId - 1][otherPcId - 1];
            CPcKizunaSlotEntry* slot1 = &entry1->mStatusTable.linkedSlots[row1].entries[1];
            if ((slot1->mFlag & CPcKizunaSlotEntry::FLAG_OPEN) == 0) {
                slot1->mFlag |= CPcKizunaSlotEntry::FLAG_OPEN;
            }
            cf::CtrlObjectParamEntry* entry2 = cf::CtrlObjectParamWork::getCharEntry(otherPcId);
            u8 row2 = sPassiveSkillCharRows[otherPcId - 1][pcId - 1];
            CPcKizunaSlotEntry* slot2 = &entry2->mStatusTable.linkedSlots[row2].entries[1];
            if ((slot2->mFlag & CPcKizunaSlotEntry::FLAG_OPEN) == 0) {
                slot2->mFlag |= CPcKizunaSlotEntry::FLAG_OPEN;
            }
    }
}

class CEventFile;

// The layout archive builds the line; the table file sets the six tables. openFirstSlots runs after both.
bool UI::CPassiveSkill::OnFileEvent(CEventFile* ev) {
    CFileHandle* handle = ev->mFileHandle;
    if (mArcFile == handle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x40000,
            "CPassiveSkill", 0);
        CLayoutRegionScope guard(&mMemRegion);
        u8* buf = mArcFile->mData;
        mArcFile->mData = nullptr;
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(
            buf, "arc");

        mLine = UI::CPassiveSkillLine(mArcResAcc);
        mLine.load();
        openFirstSlots();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }

    if (mBdatFile == handle) {
        u8* data = mBdatFile->mData;
        mBdatFile->mData = nullptr;
        CBdat::setBdatEntry(2, data);
        gpPassiveSkillHelpBdat = CBdat::getInstance()->getFP("MNU_PSskil");
        gpPassiveSkillCharBdat = CBdat::getInstance()->getFP("MNU_PSlink");
        gpPassiveSkillIconBdat = CBdat::getInstance()->getFP("MNU_PSset");
        gpPassiveSkillBdat = CBdat::getInstance()->getFP("BTL_PSVskill");
        gpPassiveSkillValueBdat = CBdat::getInstance()->getFP("BTL_PSVlink");
        gpPassiveSkillEffectBdat = CBdat::getInstance()->getFP("BTL_PSSlist");
        mBdatFile = nullptr;
        openFirstSlots();
        return true;
    }
    return false;
}

// Tables of the menu, set by OnFileEvent.
BdatHeader* gpPassiveSkillHelpBdat;
BdatHeader* gpPassiveSkillCharBdat;
BdatHeader* gpPassiveSkillIconBdat;
BdatHeader* gpPassiveSkillBdat;
BdatHeader* gpPassiveSkillValueBdat;
BdatHeader* gpPassiveSkillEffectBdat;

