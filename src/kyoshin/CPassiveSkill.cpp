// Auto-scaffolded catalog TU for kyoshin/CPassiveSkill
// Replace stubs with high-level C/C++ during decomp.
//
// Unit shape (verified): retail built this TU with -O4,s (optimize for size),
// set once in configure.py. That is what keeps every same-TU helper out of line
// (real `bl`s) and produces the retail stmw/lmw frames - no per-function
// noinline/optimize_for_size pragmas are needed or wanted here.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CPassiveSkill.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "kyoshin/CTitle.hpp"  // setGXColorS10 (canonical C++ declaration)
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/lib.hpp"
#include "kyoshin/CKizunagram.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// CLayoutRegion is declared in monolib/lib/CLayoutRegion.hpp;
// its real constructor is used below instead of a premangled C-linkage import.
#include "kyoshin/code_80135FDC_State.hpp"

// void* CLayoutRegionScope ct/dt vs header spellings).
#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/CUICfManager.hpp"


// Per-character eight-byte row selectors (retail .rodata, 0x40 bytes).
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

// Skill-info sub-struct initializer (defined later in this TU). C linkage so the call
// reloc is the plain retail name.
// Skill-info sub-struct copier / second-layout init (defined later in this
// TU). C linkage so the call relocs from CPassiveSkillInfo::init are the plain retail
// names.

// Skill-info update for the embedded CPassiveSkillInfo.

// Line update tail (defined later in this TU). C linkage so the call relocs from
// CPassiveSkillLine::enterState14 / CPassiveSkillLine::stepState14 are the plain retail
// name.

// State-0xB line step (defined later in this TU). C linkage so the call reloc
// from CPassiveSkillLine::stepStateB is the plain retail name.

// Cursor step helper (defined later in this TU).


// State-step helpers defined later in this TU. C linkage so the call relocs
// are the plain retail names (CPassiveSkillLine::enterState8 / CPassiveSkillLine::enterState3 / CPassiveSkillLine::updateSkillTabs).
// CPassiveSkillRegion_syncSlotPanes is a plain global (MWCC does not mangle global-scope names).

// Cursor/skill-info step forward declarations (defined later in this TU).
// Cursor/skill-menu step helpers called by the menu-close targets below. C linkage so
// the call relocs are the plain retail names; the plain-C++ definitions later in this
// TU inherit the linkage.

// +0x28 sub-object updates (learned-close / enter-state-A / syswin advance).
// C linkage so the call reloc is the plain retail name.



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
// Cursor animation step: skip when no layout; dispatch on mActive as a real switch
// (retail lowers the two-case byte test to a cmpi/beq compare chain; sequential ifs
// produce inverted bne-over bodies).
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
// Release the cursor's primary layout: drop it through the layout vtable's delete slot
// (index 0 at vtable+0x8 with flag 1) and null the pointer.
void UI::CPassiveSkillCur::releaseLayout() {
    UI::CPassiveSkillCur* obj = this;
    if (obj->mpLayout != 0) {
        delete obj->mpLayout;
        obj->mpLayout = 0;
    }
}

// Not in the retail image (nothing calls it, so the linker dropped it). Known from the
// 0.0f that retail's constant pool has at this place, from the state 1 that stepAnim handles
// and nothing sets, and from its counterpart CBaseCur::SetActive (CCur.cpp). name-guess.
void UI::CPassiveSkillCur::startOpenAnim() {
    mActive = 1;
    mpLayout->SetAnimationEnable(mpAnimTrans0, 0);
    mpLayout->SetAnimationEnable(mpAnimTrans1, 1);
    mpAnimTrans1->SetFrame(0.0f);
}

// Pane/region helper (retail CPassiveSkillRegion_syncSlotPanes): for each of the two
// pane names ("nul_curs00" / "nul_curs01"), look the pane up in the
// region layout's root pane and show it only when arg matches the slot index.
void UI::CPassiveSkillCur::syncSlotPanes(u8 arg) {
    UI::CPassiveSkillCur* obj = this;
    const char* names[2] = {"nul_curs00", "nul_curs01"};
    for (u8 i = 0; i < 2; i++) {
        nw4r::lyt::Pane* pane =
            obj->mpLayout->GetRootPane()->FindPaneByName(names[i], true);
        pane->SetVisible(i == arg);
    }
}
// Cursor step helper (retail CPassiveSkillCur::finishOpenAnim): frame check succeeds,
// deactivate/hide the cursor, swap the enabled transform back to mpAnimTrans0 and
// rewind its frame.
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
// Cursor layout init (retail CPassiveSkillLayoutInit_init): create the main layout
// from the accessor, bind the two animation transforms (second disabled, first
// enabled), animate once, then find the three panes (hiding the first) and store the
// other two finders at +0x10/+0x14.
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
// Release the layout pointer at +0x4 of the second-layout holder (aliases
// CPassiveSkillCur.mLoaded when called on the +0x20 region).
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

// Light the right arrow. mIsNext is tested right after the store; retail keeps the
// dead branch.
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

// Skill-info constructor: zeroes the layout/animation pointers, sets the byte
// flags (+0x19..0x1B = 1) and frame float, then inits the +0x20 block (with a
// null accessor).
UI::CPassiveSkillInfo::CPassiveSkillInfo(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mpLayout(0), mAnimIn(0), mAnimInfoIn(0), mAnimChange(0),
      mState(UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_IDLE), mIdle(1), mInDone(1), mShowArrows(1), mChangeFrame(0.0f), mArrows(0) {}

// Retail's ~CPassiveSkillLine calls this empty body with a real `bl`.
UI::CPassiveSkillInfo::~CPassiveSkillInfo() {}

// Skill-info init (retail CPassiveSkillInfo::init): create the main layout, bind the
// three animation transforms, attach the font, push the name text into the six skill
// panes, configure the animation states, build the +0x20 second layout sub-struct,
// then set the skill-name pane flag and text, attach the character name texture and
// size its pane from the texture dimensions, and hide the party-count panes when the
// party has at most one member.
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
    nw4r::ut::PackedFont* font9C = CUICfManager::getBattleFont02();
    if (font9C != 0) {
        setLayoutTextBoxFont(mpLayout, "txt_value01", font9C);
        setLayoutTextBoxFont(mpLayout, "txt_value02", font9C);
        setLayoutTextBoxFont(mpLayout, "txt_value02_01", font9C);
        setLayoutTextBoxFont(mpLayout, "txt_value03", font9C);
        setLayoutTextBoxFont(mpLayout, "txt_value04", font9C);
        setLayoutTextBoxFont(mpLayout, "txt_value05", font9C);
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
    TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696d67, texName, 0));
    if (res != 0) {
        PaneSetTexPaletteByName(mpLayout, "pic_soatbtn", res);
        // Hoist the texture dimension reads ahead of the pane lookup so they
        // stay in the saved registers across the virtual call (retail keeps
        // width in r29 / height in r30 during the FindPaneByName dispatch).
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


// Cursor animation dispatch: while a layout is attached, step the cursor
// state machine (states 1/2 -> cursor steps, 4/5 -> cursor steps, 6/7 ->
// skill-info steps), then always advance the layout animation and run the
// +0x20 skill-info animation step.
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

// Draw the skill-info cursor: early-return shape per retail -- bail before drawing
// anything when the main layout at +0x8 is null; otherwise draw it, then require both
// gate flags (+0x1B and +0x38) via separate early returns before drawing the +0x24
// second layout.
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

// Release both cursor layouts: drop the primary layout at +0x8 through its vtable
// delete slot, then release the second-layout holder at +0x20 via the +0x4 release
// helper (CPassiveSkillLayoutRef_release).
void UI::CPassiveSkillInfo::releaseBoth() {
    UI::CPassiveSkillInfo* obj = this;
    if (obj->mpLayout != 0) {
        delete obj->mpLayout;
        obj->mpLayout = 0;
    }
    (obj->mArrows).releaseLayout();
}

// Cursor step: set the state byte to 1, clear the +0x19/+0x1A flags, then
// bind and enable the +0xC animation transform on the layout at +0x8.
void UI::CPassiveSkillInfo::bindAnim0() {
    UI::CPassiveSkillInfo* obj = this;
    obj->mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_OPEN_START;
    obj->mIdle = 0;
    obj->mInDone = 0;
    obj->mpLayout->BindAnimation(obj->mAnimIn);
    obj->mpLayout->SetAnimationEnable(obj->mAnimIn, 1);
}

// Cursor step: same as CPassiveSkillCur_bindAnim0 but with state 4 and the +0x10
// animation transform.
void UI::CPassiveSkillInfo::bindAnim1() {
    UI::CPassiveSkillInfo* obj = this;
    obj->mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_CLOSE_START;
    obj->mIdle = 0;
    obj->mInDone = 0;
    obj->mpLayout->BindAnimation(obj->mAnimInfoIn);
    obj->mpLayout->SetAnimationEnable(obj->mAnimInfoIn, 1);
}

// Cursor step: set the state byte to 6, clear the +0x19 flag, then bind and enable the
// +0x14 animation transform on the layout at +0x8.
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

// Set the skill-name textures for the embedded info object's two slots: look up the
// message ids for the two character ids in the shared BDAT table, resolve each to its
// 'timg' texture resource and attach it to the info layout's two named panes
// (pool+0x1f1 / pool+0x1fc) when found. C linkage so
// CPassiveSkillLine::refreshNameTex's call reloc is the plain retail
// `CPassiveSkillInfo::setNameTex` (retail has no C++ mangled callee here).
void UI::CPassiveSkillInfo::setNameTex(u8 id1, u8 id2) {
    if (id1 == 0 || id2 == 0) {
        return;
    }
    BdatHeader* table = ::cf::CfBdat::spBtlPcListFileData;
    u16 v1 = BdatGetU16Direct(table, "tag_icon", id1);
    u16 v2 = BdatGetU16Direct(table, "tag_icon", id2);
    char* text1 = MakeTplNameSysFile(v1);
    TPLPalette* res1 = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696d67, text1, 0));
    if (res1 != 0) {
        PaneSetTexPaletteByName(mpLayout, "pic_face02", res1);
    }
    char* text2 = MakeTplNameSysFile(v2);
    TPLPalette* res2 = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696d67, text2, 0));
    if (res2 != 0) {
        PaneSetTexPaletteByName(mpLayout, "pic_face01", res2);
    }
}

// Redraw the detail panes for the selected cell: 0 = link slot, 1 = tree grid,
// 2 = grid of the character being linked (SP of spId), 3 = another character's
// skill (row = skill id, 0 = none; col = not learned yet; spId = affinity).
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
            case 0: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf40_kiz_pcicon_e00.tpl", 0)); break;
            case 1: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf40_kiz_pcicon_d00.tpl", 0)); break;
            case 2: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf40_kiz_pcicon_c00.tpl", 0)); break;
            case 3: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf40_kiz_pcicon_b00.tpl", 0)); break;
            case 4: res = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf40_kiz_pcicon_a00.tpl", 0)); break;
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

// Skill-info update for the embedded CPassiveSkillInfo (retail
// CPassiveSkillInfo::toggleNamePanes).
void UI::CPassiveSkillInfo::toggleNamePanes() {
    // Toggle both skill-name panes: find them by name in the main layout's
    // root pane, then flip each pane's visibility to its current inverse,
    // and finally toggle the +0x1B mode byte.
    nw4r::lyt::Pane* pane0 =
        mpLayout->GetRootPane()->FindPaneByName("nul_sort", true);
    nw4r::lyt::Pane* pane1 =
        mpLayout->GetRootPane()->FindPaneByName("nul_chsele", true);
    pane0->SetVisible(!pane0->IsVisible());
    pane1->SetVisible(!pane1->IsVisible());
    // Retail flips the byte with the `!= 1` idiom (xori/addic/subfe).
    mShowArrows = (u8)((mShowArrows ^ 1) != 0);
}

// Set the cursor's skill-name pane text: look up message 135 from the shared string
// table, then push it into the layout pane named at pool+0x1a9.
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

// Drive the cursor's second layout root pane with a translation. Retail takes the
// translation by value and re-materializes it into a frame local before handing the
// address to the layout translate helper.
void UI::CPassiveSkillInfo::setRootPos(nw4r::math::VEC3 pos) {
    UI::CPassiveSkillInfo* obj = this;
    nw4r::math::VEC3 local = pos;
    obj->mArrows.mpLayout->GetRootPane()->SetTranslate(local);
}

// Cursor step (state 2): when the first anim transform's frame check
// succeeds, set the step state to 2, clear the +0x1A flag, advance the layout
// animation, bind the first anim transform, then unbind and re-enable the
// second one.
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

// Cursor step (state 5): when the second anim transform's frame check
// succeeds, set the step state to 5, clear the +0x1A flag, advance the layout
// animation, then unbind the second transform and bind/re-enable the first
// one (mirror of CPassiveSkillCur_stepToState2).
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

// Skill-info step: when the +0x14 anim transform's frame check succeeds, set
// the step state to 3, advance the layout animation and unbind the transform;
// then copy the anim transform's current frame into the +0x1C float.
void UI::CPassiveSkillInfo::stepToState3() {
    if (advanceAnimTransform(mAnimChange, 1.0f) != 0) {
        mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_OPENED;
        mIdle = 1;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimChange);
    }
    mChangeFrame = mAnimChange->GetFrame();
}

// Skill-info step: same as CPassiveSkillInfo::stepToState3 but using the other frame-check
// helper (AnimRewindFrame).
void UI::CPassiveSkillInfo::stepToState3Alt() {
    if (AnimRewindFrame(mAnimChange, 1.0f) != 0) {
        mState = UI::CPassiveSkillInfo::PASSIVE_INFO_STATE_OPENED;
        mIdle = 1;
        mpLayout->Animate(0);
        mpLayout->UnbindAnimation(mAnimChange);
    }
    mChangeFrame = mAnimChange->GetFrame();
}

// Skill-points summary (retail CPassiveSkillInfo::refreshSP): sum the message ids of
// the character's learned secondary-record slots, format the remaining/total SP into
// the +0x12d pane via sprintf, then set the +0x328/+0x332 panes to the 0x10/0xF
// messages.
void UI::CPassiveSkillInfo::refreshSP(int id) {
    // Declared at the top so the retail allocator keeps its web across the
    // loop (spill-list coloring) and reuses the dead charSkills register (r30) for
    // the post-loop total load; declaring it after the loop colors it last
    // into a lower register (r26).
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

// Skill-learn slot display (retail CPassiveSkillInfo::setCellMessage): when the
// character's (row, slot) record cell is occupied or the character id is null, show
// the generic error message; otherwise compute the grid index for the slot, look up
// its message and SP cost, and push the formatted text into the +0x139 pane. Always
// refresh the three summary panes.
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

// Linearize a 5x5 skill grid into a slot index: (row-1)*25 + col*5 + slot + 1.
void UI::CPassiveSkillInfo::linearizeGridSlot(u8 row, u8 col, u8 slot) {
    return setSlotNamePanes((u8)(1 + slot + col * 5 + (row - 1) * 25));
}

// Skill-name pane setter (retail CPassiveSkillInfo::setSlotNamePanes): for the given
// grid slot, set the +0x356 pane to message 0x11's text; look up the slot's table id
// and either push the id text into the +0x145 pane or set the pane's text from message
// 0x19; then set the +0x35f pane to message 0x10's text and the +0x139 pane to the
// fixed +0x182 string.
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

// Line sub-object constructor (retail symbol __ct__UI_CPassiveSkillLine). Installs the
// vtable, stores the caller arg, zero/one- inits the state fields (+0xE9 starts at 1),
// seeds the +0x100 frame float, then constructs the embedded info (+0x120), its +0x3C
// cursor, the +0x178 CCur18, and finally memsets the +0x20.0xE7 region.
UI::CPassiveSkillLine::CPassiveSkillLine(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mSelfLayout(0), mSelfAnimIn(0), mSelfAnimFadeOut(0), mSelfAnimLoop(0), mFriendLayout(0), mFriendAnimFadeIn(0),
      mState(UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_IDLE), mIdle(1), mFriendCount(0), mPartyIndex(0), mFriendId(0), mSelfRow(0),
      mSelfSlot(0), mFriendRow(0), mFriendSlot(0), mHasSelfCat04(0), mHasSelfCat05(0), mLinkRow(0),
      mLinkSlot(0), mLineHeight(0.0f), mSysWinChoice(0), mIsUnlink(0), mLostArmorSkill(0),
      mInfo(0), mSlotCur(0), mpSysWin(0), mCur(0) {
    memset(cells, 0, sizeof(cells));
}

// CPassiveSkillLine destructor (retail __dt__Q22UI17CPassiveSkillLineFv): the body is
// empty, so MWCC auto-generates the member destruction (CCur18 at +0x178 first, then
// the CPassiveSkillInfo at +0x120, both with the -1 embedded-member flag), the
// this-null guard and the flags>0 operator-delete tail.
UI::CPassiveSkillLine::~CPassiveSkillLine() {}

// Line-subobject rebuild (retail CPassiveSkillLine::rebuildLayouts): called from OnFileEvent after
// the skill-data read. Creates the main layout (+0x8) and three anim
// transforms, binds the device font onto the root pane, creates the secondary
// layout (+0x18), builds the 5x5 cell layouts with per-pane translate setup,
// then reconstructs the embedded mInfo/mCur/CCur18 sub-objects from the loaded
// resources and seeds the category table by character id.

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





// +0x28 sub-object update (retail CPassiveSkillLine::update): dispatch on the +0xE8 menu
// state byte (jump table over 0..0x10; states 0, 0xC and 0xF have no step), then always
// advance the primary/secondary layouts, the embedded info cursor at +0x120
// and the +0x3C region cursor, and finally the +0x178 CCur18.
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

// Skill-menu draw (retail CPassiveSkillLine::draw): draw the primary/secondary layouts,
// then the 5x5 skill grid when the menu state is in {1,2,4.8}, then the embedded info
// sub-object, an extra region layout when the window is closed, and finally the syswin
// + cursor.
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

// Line teardown (retail CPassiveSkillLine::teardown): delete every layout in the 5x5
// skill grid (through its virtual dtor), then the +0x18 secondary and +0x8 primary
// layouts, release the embedded info layouts (+0x120 cursor pair / +0x15C region) and
// run the embedded CCur18 cursor's +0xC teardown virtual.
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

// Busy probe forwarded to the +0x28 line sub-object.
u32 UI::CPassiveSkillLine::isIdle() {
    if (mInfo.mIdle != 0) {
        return mIdle;
    }
    return 0;
}

// +0x28 sub-object update (retail func_80269B68, 0x410 bytes): skill-menu open
// refresh. Sets the menu state to 1, binds the line layout's +0xC animation, steps the
// embedded info cursor (+0x120) and the line state machines, then redraws every
// description pane for the currently selected grid cell (mirrors
// CPassiveSkillInfo::refreshSkillCell's state-0 arm) and refreshes the SP summary.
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

    // Scan the character's five learn slots for the first empty cell.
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
        // All slots occupied: show the "no free slots" message instead.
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

// +0x28 sub-object update used by the menu-close path (retail CPassiveSkillLine::startClose):
// set the menu state to 6, rebind the +0x8 layout's animation from the +0x14
// transform to the +0xC one, then step the embedded info cursor at +0x120 and
// push 0xff into the +0x3C info region. C linkage so the call reloc from
// CPassiveSkill_close is the plain retail name.
void UI::CPassiveSkillLine::startClose() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CLOSING;
    mIdle = 0;
    mSelfLayout->UnbindAnimation(mSelfAnimLoop);
    mSelfLayout->BindAnimation(mSelfAnimIn);
    mSelfLayout->SetAnimationEnable(mSelfAnimIn, 1);
    mInfo.bindAnim1();
    mSlotCur.syncSlotPanes(0xff);
}

// Menu-close line update (retail CPassiveSkillLine_incCharIdx): when the menu state is
// not the closed marker (15), refresh the +0xF3 countdown byte from the shared byte
// (increment, wrapping to 0 past the fresh value), trigger the info pane animation,
// clear the +0xF5/+0xF6 and +0xFD/+0xFE flags and run the line update steps.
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

// +0x28 sub-object update (retail CPassiveSkillLine::decCharIdx): when the menu state
// is not the closed marker (15), count down the +0xF3 timer byte (refreshing it from
// the shared byte when it wraps below zero), trigger the info pane animation, clear
// the +0xF5/+0xF6 and +0xFD/+0xFE flags and run the line update steps. C linkage so
// the call reloc from the +0x28 thunk is plain.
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

// Menu-cursor down (retail CPassiveSkillLine_cursorDown): when the embedded syswin is armed
// and active, move the cursor to the previous slot (wrapping to 1); otherwise
// decrement the state machine's grid/row counters for states 5/0xC/0xF and
// play the UI SFX 1.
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

// Menu-cursor up (retail CPassiveSkillLine::cursorUp): mirror of CPassiveSkillLine_cursorDown with
// incrementing counters; the +0x11D cursor selector wraps to 0 past 1, the
// state-5 counter past 5, and the 0xC/0xF counters past 4.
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

// Menu-cursor right / tab-next (retail CPassiveSkillLine_cursorRight): when the embedded
// syswin is armed (non-null and active) the caller already handled the nav,
// so return early; otherwise advance the state machine's tab/row selectors
// for states 5/0xC/0xF and play the UI SFX 1. The state selectors wrap via
// availability flags (+0xF9/+0xFA for state 5, +0xFB/+0xFC for state 0xF,
// and the +0xFD ladder against the +0xF2 count), mirroring the left/right
// menu-tab movement of CPassiveSkillLine::cursorLeft.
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

// Menu-cursor left / tab-prev (retail CPassiveSkillLine::cursorLeft): mirror of
// CPassiveSkillLine_cursorRight with decrementing tab selectors - state 5 moves through the
// +0xF5 selector via the +0xF9/+0xFA flags, state 0xC walks the +0xFD ladder
// down against the +0xF2 count, state 0xF moves the +0xF7 selector via the
// +0xFB/+0xFC flags; the line update tail runs per state and the UI SFX 1
// plays on every path except the syswin-armed early return.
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

// Menu-close dispatch for the +0x28 line sub-object: when the embedded syswin
// is armed (non-null and active) the caller already handled the close, so
// return early; otherwise pick the state-5 (CPassiveSkillLine::enterState8) or state-0xC
// (CPassiveSkillLine::enterState3) close path and play the shared UI SFX 109 on either.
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

// Callees for CPassiveSkillLine::handleInput (definitions later in this TU unless noted).
// C linkage so the call relocs are the plain retail names.
// Kizuna-chart helpers (defined in CPcKizunagram.cpp) called with the
// character skill charSkills. KizunagramClearChartEntry's trailing argument registers are left
// unset by retail, so only the charSkills pointer is passed.
// (memberized: KizunagramSetActiveSlot -> cf::CActorParamStatusTable::SetActiveSlot; declaration moved into class cf::CActorParamStatusTable)
#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"

// Main input/update handler for the +0x28 skill-line sub-object (retail
// CPassiveSkillLine::handleInput). When the lazily-attached syswin is armed and active it
// consumes the pending purchase/learn confirmation (mSysWinChoice/11E select the
// buy vs learn-all flow), quiets the cursor and advances the window.
// Otherwise it dispatches on the menu state byte (mState):
//   5  - SP-total refresh gate,
//   12 - learn-check dispatch (CPassiveSkillLine::isLearned/CD44 -> confirm handler),
//   15 - confirm on the selected grid cell: push the acquisition messages
//        (item-category 0x85/0x84 variants) or mark the skill learned.
void UI::CPassiveSkillLine::handleInput() {
    if (mpSysWin != 0 && mpSysWin->isOpened() != 0) {
        if (mpSysWin->isIdle() != 0) {
            if (mSysWinChoice == 0) {
                syncEquipState();
                if (mIsUnlink == 0) {
                    // Buy flow: store the selected skill in the slot and mark it learned.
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
                // Occupied slot: the last skill of kinds 0x84/0x85 asks first.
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

// +0x28 sub-object update used by CPassiveSkill_confirm's learned-skill path. Two
// entry conditions: with a lazily-attached syswin present and its +0x34 query nonzero,
// an active window plays the close sound, quiets the embedded cursor and tears the
// syswin down; otherwise a menu in state 15 runs the state-15 helper and plays the
// same sound.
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

// Skill-acquisition confirm handler: with the syswin present and its open
// query clear, requires menu state 12. Walks the grid's mFriendIds entries that
// are not the selected character (mPartyIndex via getPartyPcId) up to the
// +0xFD category slot, then reads that entry's learn record (row from
// sPassiveSkillCharRows, slot +0xFE + 1). Not learned or no cost: sound 5.
// Otherwise the skill byte of the cost row picks the outcome: category
// 0x85/0x84 with at most one copy equipped asks for confirmation through the
// syswin (state 16, two message sets); anything else learns the skill at once
// (clears the chart entry, sets the learned bit, refreshes the grid, sound
// 0x77). Every scan exit refreshes the info panel's state-3 cell.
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
// +0x28 sub-object update used by CPassiveSkill_confirm's fallback path: when the
// lazily-attached CSysWin (mpSysWin) is armed and active, play the open SFX,
// quiet the embedded cursor, and advance the system window.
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

// Menu-open line step (retail CPassiveSkillLine::stepOpenTo5): when the +0xC anim
// transform's frame check succeeds, move the menu to state 5, animate the +0x8 layout
// and swap its bound transform from +0xC to +0x14, run the line-close tail, then find
// two panes by name in the primary layout root, compute the position between them via
// ScalePaneWorldPos and drive the embedded cursor's second layout root pane with it;
// the layout animation always advances and the +0x28 update tail runs. Root-space
// position of `pane` relative to `scale` (by value).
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

// +0x28 sub-object update (retail CPassiveSkillLine::stepToState7): when the +0xC anim
// transform's frame check succeeds, set the menu state to 7, animate and
// unbind it; then always animate the +0x8 layout and run the line tail.
// C linkage so the emitted symbol is the plain retail name.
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

// Skill-menu update (retail CPassiveSkillLine::stepState8): while the embedded info's frame
// float still matches the closing marker, run the line-close tail and push
// 0xff into the +0x3C info region; when the +0x10 anim transform's frame
// check succeeds and the embedded info's active flag is set, animate and
// unbind the +0x8 layout's transform, then run the state-9 line step; the
// layout animation always advances and the update tail runs.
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

// +0x28 sub-object update (retail CPassiveSkillLine::stepState6): state-machine case 6.
// Retail keeps a second copy of the CPassiveSkillLine::stepStateC body: when the +0x1C anim
// transform's frame check succeeds and the embedded info's active flag is
// set, move the menu to state 0xC, animate and unbind the +0x18 layout's
// transform, then run the line update tail. C linkage so the emitted symbol
// is the plain retail name.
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

// +0x28 sub-object update (retail CPassiveSkillLine::stepState4): while the embedded info's
// frame float still matches the closing marker, quiet the line and push 0xff
// into the +0x3C info region; when the +0x1C anim transform's frame check
// succeeds and the info's active flag is set, animate/unbind and run the
// skill-menu state step. C linkage so the emitted symbol is the plain retail
// name.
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

// +0x28 sub-object update (retail CPassiveSkillLine::stepState3): when the +0x10 anim
// transform's frame check succeeds and the embedded info's active flag is
// set, move the menu to state 5, animate the +0x8 layout, unbind the +0x10
// transform, bind/enable the +0x14 one, then run the line-close tail; the
// layout animation always advances and the update tail runs.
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

// Skill-menu update (retail CPassiveSkillLine::stepState14): while the embedded info's frame
// float sits in the open-window band (>= +0x1C marker and <= +0x20 marker),
// reset the skill grid row/col bytes and run the line close steps; when the
// +0x1C anim transform's frame check succeeds and the embedded info's active
// flag is set, animate and unbind the +0x18 layout's transform, then run the
// state-14 line step.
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

// +0x28 sub-object update (retail CPassiveSkillLine::stepState9): state-machine case for the
// +0x10 secondary anim transform: when its frame check succeeds and the
// embedded info's active flag is set, move the menu to state 0xF, animate and
// unbind the +0x8 primary layout's transform, then run the line update tail.
// C linkage so the emitted symbol is the plain retail name.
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

// +0x28 sub-object update: while the embedded info's frame float matches the
// closing marker, run the line-close tail and push 0xff into the +0x3C info
// region; when the +0x10 anim transform's frame check succeeds and the
// embedded info's active flag is set, animate the +0x8 layout, bind the
// +0x10 transform, and run the state-0xB line step.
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

// +0x28 sub-object update (retail CPassiveSkillLine::stepStateC): when the +0x1C anim
// transform's frame check succeeds and the embedded info's active flag is
// set, move the menu to state 0xC, animate and unbind the +0x18 layout's
// transform, then run the line update tail. C linkage so the emitted symbol
// is the plain retail name.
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

// Menu-close path for the +0x28 line: when the lazily-attached syswin
// (mpSysWin) is active, pick the close state from the +0x11E selector
// byte, mark +0x11D, build the cursor target position from the syswin and
// move the embedded CCur18 cursor there, then quiet the cursor.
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

// Menu-close state-5 helper (called by CPassiveSkillLine::closeDispatch). Menu-close
// state-8 helper (called by CPassiveSkillLine::closeDispatch's state-5 dispatch and the
// +0x28 state machine): set the menu state to 8, clear +0xE9, animate the +0x8 layout,
// then unbind the +0x14 transform and bind/enable the +0x10 one; step the embedded
// skill-info cursor at +0x120 and push 0xff into the +0x3C info region.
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

// Skill-menu state step: set the +0xE8 menu-state byte to 4, bind and enable the +0x10
// animation transform on the +0x8 layout, then refresh the skill name text on the
// embedded cursor at +0x120 (layout-compatible with CPassiveSkillCur: Layout* at
// +0x8).
void UI::CPassiveSkillLine::enterState4() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_SELF_FADE_IN;
    mSelfLayout->BindAnimation(mSelfAnimFadeOut);
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 1);
    (mInfo).setNameMsg135();
}

// Skill-menu state step: set the +0xE8 menu-state byte to 3, clear +0xE9, bind/enable
// the +0x1C animation transform on the +0x18 layout, then step the embedded skill-info
// cursor at +0x120 (the embedded CPassiveSkillInfo) and push 0xff into the +0x3C info region
// via CPassiveSkillRegion_syncSlotPanes.
void UI::CPassiveSkillLine::enterState3() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_FADE_OUT;
    mIdle = 0;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.bindState7();
    mSlotCur.syncSlotPanes(0xff);
}

// Line state step: set the +0xE8 menu-state byte to 9, bind and enable the +0x1C
// animation transform on the +0x18 layout, refresh the skill-name pane on the embedded
// cursor at +0x120, then run the line update tail.
void UI::CPassiveSkillLine::enterState9() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_FADE_IN;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.setNameMsg136();
    refreshLearnGrid();
}

// Skill-menu state step: same shape as CPassiveSkillLine::enterState3 but with menu state 0xD.
void UI::CPassiveSkillLine::enterStateD() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE_FRIEND_FADE_OUT;
    mIdle = 0;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.bindState7();
    mSlotCur.syncSlotPanes(0xff);
}

// Skill-menu state step: set the +0xE8 menu-state byte to 0xB, bind/enable the +0x1C
// animation transform on the +0x18 layout, then run the skill-info update, the
// state-0xB helper and the line update tail.
void UI::CPassiveSkillLine::enterStateB() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_FRIEND_RETURN;
    mFriendLayout->BindAnimation(mFriendAnimFadeIn);
    mFriendLayout->SetAnimationEnable(mFriendAnimFadeIn, 1);
    mInfo.toggleNamePanes();
    updateSkillTabs();
    refreshLearnGrid();
}

// Skill-menu state step: set the +0xE8 menu-state byte to 0xA, clear +0xE9,
// bind/enable the +0x10 animation transform on the +0x8 layout, then step the embedded
// skill-info cursor at +0x120 (state-6 step) and push 0xff into the +0x3C info region
// via CPassiveSkillRegion_syncSlotPanes.
void UI::CPassiveSkillLine::enterStateA() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE_FADE_OUT;
    mIdle = 0;
    mSelfLayout->BindAnimation(mSelfAnimFadeOut);
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 1);
    mInfo.bindState6();
    mSlotCur.syncSlotPanes(0xff);
}

// Skill-menu state step: set the +0xE8 menu-state byte to 14, bind and enable the
// +0x10 animation transform on the +0x8 layout, then run the skill-info update and the
// line update tail.
void UI::CPassiveSkillLine::enterState14() {
    mState = UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE_FADE_IN;
    mSelfLayout->BindAnimation(mSelfAnimFadeOut);
    mSelfLayout->SetAnimationEnable(mSelfAnimFadeOut, 1);
    mInfo.toggleNamePanes();
    updateLearnGrid();
}

// Line update step (retail CPassiveSkillLine::refreshNameTex): refresh the skill-name
// textures. Walk the +0xF3 counter to its two neighbouring grid slots (clamping at the
// shared byte's bounds), resolve the current character's name texture from the BDAT
// table and attach it to the +0x4bf/+0x4cb primary and +0x4d7 secondary layout panes,
// then update the embedded info's two skill-name panes.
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
    char* text = MakeTplNameSysFile(msgId);
    void* resource = mArcResAcc->GetResource(0x74696d67, text, 0);
    if (resource != 0) {
        TPLPalette* res = static_cast<TPLPalette*>(resource);
        PaneSetTexPaletteByName(mSelfLayout, "pic_fc_sl00", res);
        PaneSetTexPaletteByName(mSelfLayout, "pic_fc_sl02", res);
        PaneSetTexPaletteByName(mFriendLayout, "pic_fc_sl01", res);
    }
    mInfo.setNameTex(idUp, idDown);
}

// State-0xB line helper (called by CPassiveSkillLine::enterStateB). Skill-grid tab
// update (retail CPassiveSkillLine::updateSkillTabs): show/hide the two skill-row tabs
// and their pane slots, set the row-availability flags from the two BDAT lookups, then
// for each grid cell pick the icon/name textures by the slot category ladder, drive
// the cell layout animation frame from the SP cost ratio, and show the pane matching
// the category.
void UI::CPassiveSkillLine::updateSkillTabs() {
    char bufTab[0x20];
    char buf[0x20];
    mSelfLayout->GetRootPane()->FindPaneByName("nul_fc_slpt", true)->SetVisible(false);
    mSelfLayout->GetRootPane()->FindPaneByName("pic_fcbs_sl00", true)->SetVisible(true);
    u8 id = getPartyPcId(mPartyIndex);
    for (u8 i = 1; i <= 5; i++) {
        sprintf(bufTab, "mf20_skl01_pc%02dcat%02d.tpl", id, i);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, bufTab, 0));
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
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl00_plbs02.tpl", 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis02", res);
        }
        for (u8 i = 0; i < 5; i++) {
            cells[3][i].mpLayout->GetRootPane()->SetVisible(true);
        }
        mHasSelfCat04 = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat04", true)->SetVisible(false);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl00_plbs04.tpl", 0));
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
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl00_plbs03.tpl", 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis03", res);
        }
        for (u8 i = 0; i < 5; i++) {
            cells[4][i].mpLayout->GetRootPane()->SetVisible(true);
        }
        mHasSelfCat05 = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat05", true)->SetVisible(false);
        TPLPalette* res = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl00_plbs05.tpl", 0));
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
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_c00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_c01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_c02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_c03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_c04.tpl", 0)); break;
                }
            } else if (v2b == 1) {
                switch (v1) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a04.tpl", 0)); break;
                }
            } else {
                switch (v1) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b04.tpl", 0)); break;
                }
            }
            if (res2 != 0) {
                sprintf(buf, "pic_icbs_sl%02d_%02d", row + 1, i);
                PaneSetTexPaletteByName(mSelfLayout, buf, res2);
            }
            u16 iconId = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", gridIdx);
            TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, MakeTplNameSysFile(iconId), 0));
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

// Skill-learn grid update (retail CPassiveSkillLine::updateLearnGrid): scan the column entries
// for the row marker to select the active skill id, refresh the name texture
// and the five tab slots, set the row-availability flags, then for each grid
// cell attach the category icon/name textures and drive the pane visibility
// from the learned state and the remaining-SP affordability check.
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
    TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696d67, tplName, 0));
    if (res != 0) {
        PaneSetTexPaletteByName(mSelfLayout, "pic_fc_pt00", res);
    }
    for (u8 i = 1; i <= 5; i++) {
        sprintf(bufA, "mf20_skl01_pc%02dcat%02d.tpl", entry2, i);
        TPLPalette* res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, bufA, 0));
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
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl00_plbs02.tpl", 0));
        if (res3 != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis02", res3);
        }
        mHasFriendCat04 = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat04", true)->SetVisible(false);
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl00_plbs04.tpl", 0));
        if (res3 != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis02", res3);
        }
    }
    u8 vv2 = BdatGetU8Direct(gpPassiveSkillValueBdat, "flag", nextRow);
    if (getGameFlag(vv2 + FLAG_PASSIVE_SKILL) != 0) {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat05", true)->SetVisible(true);
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl00_plbs03.tpl", 0));
        if (res3 != 0) {
            PaneSetTexPaletteByName(mSelfLayout, "pic_bis03", res3);
        }
        mHasFriendCat05 = 1;
    } else {
        mSelfLayout->GetRootPane()->FindPaneByName("nul_cat05", true)->SetVisible(false);
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl00_plbs05.tpl", 0));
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
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_c00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_c01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_c02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_c03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_c04.tpl", 0)); break;
                }
            } else if (v2 == 1) {
                switch (v1) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a04.tpl", 0)); break;
                }
            } else {
                switch (v1) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b04.tpl", 0)); break;
                }
            }
            if (res2 != 0) {
                sprintf(bufB, "pic_icbs_sl%02d_%02d", row + 1, i);
                PaneSetTexPaletteByName(mSelfLayout, bufB, res2);
            }
            u16 msgId2 = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", gridIdx);
            res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, MakeTplNameSysFile(msgId2), 0));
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
            case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_lck00.tpl", 0)); break;
            case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_lck01.tpl", 0)); break;
            case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_lck02.tpl", 0)); break;
            case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_lck03.tpl", 0)); break;
            case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_lck04.tpl", 0)); break;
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
                    TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl00_curs03.tpl", 0));
                    if (tex != 0) {
                        PaneSetTexPalette(cursorPane, tex);
                        PaneMatSetTevColors(cursorPane, &CColorS10(0x48, 0x3a, 0x21, 0), &CColorS10(0xff, 0xff, 0xfa, 0xff));
                    }
                } else {
                    // SP left to the current character once the selected slot
                    // is emptied, against this skill's cost.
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
                        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl00_curs01.tpl", 0));
                        if (tex != 0) {
                            PaneSetTexPalette(cursorPane, tex);
                            PaneMatSetTevColors(cursorPane, &CColorS10(0xff, 0xff, 0xfa, 0), &CColorS10(0xff, 0xff, 0xfa, 0xff));
                        }
                        mCanLink[row][i - 1] = 1;
                    } else {
                        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl00_curs02.tpl", 0));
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

// Skill-learn grid refresh (retail CPassiveSkillLine::refreshLearnGrid): hide the six slot panes
// of the secondary layout, then for each character-column entry that is not
// the current character, show the slot pane and attach the character
// texture; for each of the 5 skill slots pick the icon/name textures by the
// slot category ladder (unlearned / learned-empty / learned-type1 /
// learned-type2), set the slot colours from the pane animation vectors, and
// finally position the slot pane by the learned-slot count.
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
        char* text = MakeTplNameSysFile(msgId);
        TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696d67, text, 0));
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
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_e00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_e01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_e02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_e03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_e04.tpl", 0)); break;
                }
                res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
            } else if (learnCell->word != 0) {
                u8 v2 = BdatGetU8Direct(gpPassiveSkillBdat, "target", learnCell->word);
                if (v2 == 1) {
                    switch (v) {
                    case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a00.tpl", 0)); break;
                    case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a01.tpl", 0)); break;
                    case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a02.tpl", 0)); break;
                    case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a03.tpl", 0)); break;
                    case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_a04.tpl", 0)); break;
                    }
                } else if (v2 == 2) {
                    switch (v) {
                    case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b00.tpl", 0)); break;
                    case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b01.tpl", 0)); break;
                    case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b02.tpl", 0)); break;
                    case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b03.tpl", 0)); break;
                    case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_b04.tpl", 0)); break;
                    }
                }
                msgId = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", learnCell->word);
                text = MakeTplNameSysFile(msgId);
                res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, text, 0));
            } else {
                switch (v) {
                case 1: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_d00.tpl", 0)); break;
                case 2: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_d01.tpl", 0)); break;
                case 3: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_d02.tpl", 0)); break;
                case 4: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_d03.tpl", 0)); break;
                case 5: res2 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf20_skl02_icnbs_d04.tpl", 0)); break;
                }
                res3 = static_cast<TPLPalette*>(mArcResAcc->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0));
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

// Skill-grid cell flag lookup: the cell byte at +0x104 for the signed row/col cursor
// (mFriendRow, mFriendSlot).
int UI::CPassiveSkillLine::canLinkCell() {
    return mCanLink[mFriendRow][mFriendSlot];
}

// Skill-learn check (retail CPassiveSkillLine::isLearned): scan the line's grid column
// entries; for each entry that is not the current skill id, when the slot counter
// reaches the +0xFD row marker, look up the record row in the character skill table
// and test the learned-flag bit at the row's slot (bit 0 of the byte at +0x14 of the
// (fe+1)th 0x20-byte slot of record row+5). Returns 1 on the first learned row, 0 when
// the slot counter exhausts 6 non-matching entries or the grid ends.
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

// Skill-learn check (retail CPassiveSkillLine::isOccupied): same shape as
// CPassiveSkillLine::isLearned but tests the slot word at +0x0 of the row's slot
// instead of the flag byte's bit 0.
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

// TU-private cf enum-list imports (moved here so that headers co-including
// CPassiveSkill.hpp keep their own getEntryAt declarations).
#include "kyoshin/cf/object/CfObjectObj.hpp" // getCfObjectPc

// Equipment-state sync (retail CPassiveSkillLine::syncEquipState): for each of the five
// category/equipment pairs read from the character data, when the equipped item exists
// and its item category matches the character's +0x11F state marker, clear the
// equipped slot through the per-category setter; then wake the character bdat row, and
// for the first three grid rows rebuild the scene's enemy list from the shared
// scene-name table and clear the first matching CfObjectMove.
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

// Skill-grid position refresh (retail CPassiveSkillLine::refreshGridPositions): for each of the 25
// skill-grid cells, format the cell pane name into a local buffer, find that
// pane in the primary layout root, compute its translated position via
// AccumPaneWorldPosB, then translate the five name panes of the cell layout to
// that position and advance the cell layout animation.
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

// Skill-grid alpha refresh (retail CPassiveSkillLine::refreshGridAlpha): read the alpha byte of a
// named pane in the primary layout root, convert it to a frame fraction
// (u8 -> float via the 2^52 magic double, scaled by the divisor), collapse
// it to a step function at 0, scale and truncate to a byte, then write that
// byte into the five name panes of every skill-grid cell layout and advance
// each cell animation.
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

// Skill-count helper (retail CPassiveSkillLine::countSkillId): count how many slot
// cells in the character skill charSkills's primary (rows 0-4) and secondary (rows 5-10)
// record areas hold the given skill id (a non-zero word with a matching halfword id at
// +4).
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

// UI::CPassiveSkill constructor: zero/one-inits the state fields, then
// constructs the +0x28 line and +0x1B8 system window sub-objects.
UI::CPassiveSkill::CPassiveSkill()
    : mArcFile(0), mBdatFile(0), mArcResAcc(0), mLoaded(0), mState(PASSIVE_MENU_STATE_CLOSED), mReady(0),
      mIdle(1), mLine(0), mSysWin(0) {}

// UI::CPassiveSkill destructor: empty body; MWCC auto-generates the member destruction
// (CSysWin at +0x1B8, CPassiveSkillLine at +0x28, UnkClass at +0x8, in reverse
// declaration order) plus the this-null guard and the flags>0 operator-delete tail.
UI::CPassiveSkill::~CPassiveSkill() {}

// Callee declarations (retail plain/mangled names; also declared in
// CArtsInfo.hpp / CCollepedia.hpp for their TUs).
#include "kyoshin/KyoshinHeap.hpp"
// CSysWin::~CSysWin() is declared in kyoshin/CSysWin.hpp; use the real dtor.

// Skill-data load + learned-flag sweep (retail CPassiveSkill_loadSkillData): load the two
// skill data files into the +0x18/+0x1C handles, reset the embedded syswin
// through a temp-construct/copy/destroy cycle, then for characters 0x29..0x3D
// split each grid entry via FetchRelatePair and set the learned bit of the
// entry's 32 per-slot records in the char-data learn table at +0x3534.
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
    // Visibility-gated update: while the menu is open (both gates set), drive
    // the +0x28 sub-object update and, depending on the window state byte
    // (1 = normal, 3 = closing), run the matching +0x28 state transition first.
    // NB: written as a switch - retail emits the small-switch compare chain
    // (beq into case bodies laid out after dispatch, break-jumps to tail);
    // an if/else-if chain produces inverted bne-over branches instead.
    // NB: two separate early-returns (compound || gives the second test
    // inverted bne-over polarity) and a real switch for the state dispatch -
    // retail emits beq-into-case-body chains with break-jumps.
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
    // Tail-call the +0x28 sub-object's update, forwarding arg2 (DrawInfo-like).
    return obj->mLine.draw(drawInfo);
}

// Callee declarations (retail plain/mangled names; also declared in
// CArtsInfo.hpp / CCollepedia.hpp / CEquipItemBox.hpp for their TUs).
// UI::CPassiveSkill teardown (retail CPassiveSkill_teardown): close the shared bdat
// reader, release the two file handles and the arc resource accessor, tear
// down the embedded line sub-object and syswin, release the mem-region
// object, then clear each character's skill-charSkills pointer (rows 1..8).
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
// Return the +0x26 visibility byte once the +0x1B8 system window is ready.
int UI::CPassiveSkill::isReady() {
    UI::CPassiveSkill* obj = this;
    if (obj->mSysWin.isReady() != 0) {
        return obj->mReady;
    }
    return 0;
}

// Return the +0x27 byte once the +0x28 sub-object reports active.
int UI::CPassiveSkill::isIdle() {
    UI::CPassiveSkill* obj = this;
    if (obj->mLine.isIdle() != 0) {
        return obj->mIdle;
    }
    return 0;
}

// Flag helper: 1 when the byte at +0x110 is >= 8.
u32 UI::CPassiveSkill::isFriendPage() {
    UI::CPassiveSkill* obj = this;
    return (u32)obj->mLine.mState >= UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_SELF_FADE_OUT;
}

// Open the skill menu: lazily attach the +0x1B8 CSysWin sub-object pointer at
// +0x19C, mark visible, then tail-call the +0x28 sub-object's update.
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

// Close the skill menu: when the visibility gate is in state 2, bump it to 3,
// clear the +0x27 flag, run the +0x28 sub-object update, and play UI SFX 6.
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
    // Menu-open helper: a learned skill cell (marker 15) updates the +0x28
    // sub-object directly; otherwise the CSysWin window state picks between
    // the two update paths.
    if (skill->mLine.mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) {
        skill->mLine.learnedClose();
    } else if (skill->mSysWin.isOpened() != 0) {
        skill->mLine.syswinAdvance();
    } else {
        skill->mLine.closeDispatch();
    }
}


// Forwards to mLine, each a this-adjusting thunk in retail.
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

// Pick the skill-menu open state
// system window is armed or the +0x180 byte is set, return the closed marker 0/0x5f;
// otherwise key the +0x110 skill cell against the learned marker and the party-size
// flag ((shared byte > 1) via the subfic/srwi carry idiom) to pick one of the eight
// open-state ids, split by whether the menu-open configuration (0x3372/0x3508/0x20
// BDAT values) is satisfied.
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
    // Once the +0x1B8 CSysWin reports ready the menu is considered open.
    if ((obj)->isSysWinOpened() != 0) {
        return 1;
    }
    // Otherwise report whether the skill cell at +0x110 holds the "learned" marker (15).
    return (obj->mLine.mState == UI::CPassiveSkillLine::PASSIVE_SKILL_STATE_CHOICE) ? 1 : 0;
}

// This +0x1B8 this-adjusting thunk is a linker symbol in retail (0x8 bytes: load
// the sub-object and tail-branch), so every call must stay a real `bl`;
// -ipa file folds the 1-line body into its callers otherwise.
__declspec(noinline) int UI::CPassiveSkill::isSysWinOpened() { return mSysWin.isOpened(); }  // noinline-ok: retail calls the 8-byte thunk; every caller precedes it already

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

// Learn-all-skills init (retail CPassiveSkill::learnAllSkills): when the menu is not
// yet initialised (mArcResAcc set, mBdatFile clear), mark the open gates and walk grid
// slots 0x29.0x3D, splitting each slot into (character, entry) via FetchRelatePair and
// setting the learned bit of both the character's entry and the entry's character in
// the char-data learn table at +0x393C.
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


// Callee declarations (retail plain/mangled names; also declared in
// CEquipItemBox.hpp / CCollepedia.hpp for their TUs).
class CEventFile;

// UI::CPassiveSkill file-event handler (retail
// OnFileEvent__13CPassiveSkillFP10CEventFile). Two accepted handles:
// - mArcFile (skill-data read): rebuild the region, wrap the loaded buffer in
//   an arc accessor, construct a temp line from it, member-copy it into the
//   +0x28 sub-object, run its three fixups, then learn-all init.
// - mBdatFile (archive read): close the bdat reader and refresh the six
//   per-category BDAT table pointers, then learn-all init.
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
        this->learnAllSkills();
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
        this->learnAllSkills();
        return 1;
    }
    return 0;
}

// Retail .sbss block (0x18 bytes) owned by this TU: BDAT file handles filled
// by the on-file-event loader above and read by the skill-pane refreshers.
BdatHeader* gpPassiveSkillHelpBdat;
BdatHeader* gpPassiveSkillCharBdat;
BdatHeader* gpPassiveSkillIconBdat;
BdatHeader* gpPassiveSkillBdat;
BdatHeader* gpPassiveSkillValueBdat;
BdatHeader* gpPassiveSkillEffectBdat;


