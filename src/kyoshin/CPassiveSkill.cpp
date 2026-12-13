// Embedded CCur18 members are destroyed implicitly by CPassiveSkillLine's dtor.
#define CCUR18_MEMBER_DTOR
#define IWORK_EVENT_INLINE_DTOR
// Auto-scaffolded catalog TU for kyoshin/CPassiveSkill
// Replace stubs with high-level C/C++ during decomp.
//
// Unit shape (verified): retail built this TU with -O4,s (optimize for size),
// set once in configure.py. That is what keeps every same-TU helper out of line
// (real `bl`s) and produces the retail stmw/lmw frames - no per-function
// noinline/optimize_for_size pragmas are needed or wanted here.

// ScalePaneWorldPos: CSysWin.hpp declares the sret spelling (void(VEC3*,...));
// this TU needs the value-returning spelling (VEC3(Pane*,Pane*,Pane*)) so
// the nested-call form allocates the sret buffer and the by-value argument
// copy in retail's stack-slot order. Same PPC ABI (hidden pointer in r3).
// The value view lives in its own namespace (extern "C" keeps the retail
// symbol) so it cannot collide with CSysWin.hpp's pointer-form decl - same
// pattern as CMenuArtsSet.cpp's artsFAD0View.
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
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

// UnkClass_8045F564 is declared in monolib/lib/UnkClass_8045F564.hpp;
// its real constructor is used below instead of a premangled C-linkage import.
#include "kyoshin/code_80135FDC_State.hpp"
// Authority: CPcKizunagramBig owned by CPcKizunagram.hpp (defines TU).
// Shields for extern "C" drift (retail evidence: this TU uses u8 BdatGetU8Direct,

// void* Class_8045F858 ct/dt vs header spellings).
#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CfEnumListHolder.hpp"


// Per-character eight-byte row selectors (retail .rodata, 0x40 bytes).
const u8 sPassiveSkillCharRows[0x40] = {
    0x00, 0x00, 0x05, 0x01, 0x02, 0x04, 0x03, 0x05,
    0x00, 0x00, 0x05, 0x01, 0x02, 0x04, 0x03, 0x05,
    0x00, 0x01, 0x00, 0x02, 0x03, 0x05, 0x04, 0x00,
    0x00, 0x01, 0x05, 0x00, 0x02, 0x04, 0x03, 0x05,
    0x00, 0x01, 0x05, 0x02, 0x00, 0x04, 0x03, 0x05,
    0x00, 0x01, 0x05, 0x02, 0x03, 0x00, 0x04, 0x05,
    0x00, 0x01, 0x05, 0x02, 0x03, 0x04, 0x00, 0x05,
    0x00, 0x01, 0x00, 0x02, 0x03, 0x05, 0x04, 0x00,
};

// Skill-info sub-struct initializer (defined later in this TU). C linkage so the call
// reloc is the plain retail name.
// Skill-info sub-struct copier / second-layout init (defined later in this
// TU). C linkage so the call relocs from CPassiveSkillInfo_init are the plain retail
// names.
extern "C" void CPassiveSkillLayoutInit_init(UI_PassiveSkillInit* obj);

// Skill-info update for the embedded CPassiveSkillInfo.
void CPassiveSkillInfo_toggleNamePanes(UI::CPassiveSkillInfo* obj);

// Line update tail (defined later in this TU). C linkage so the call relocs from
// CPassiveSkillLine_enterState14 / CPassiveSkillLine_stepState14 are the plain retail
// name.
extern "C" void CPassiveSkillLine_updateLearnGrid(UI::CPassiveSkillLine* obj);

// State-0xB line step (defined later in this TU). C linkage so the call reloc
// from CPassiveSkillLine_stepStateB is the plain retail name.
void CPassiveSkillLine_enterStateB(UI::CPassiveSkillLine* obj);

// Cursor step helper (defined later in this TU).
void CPassiveSkillCur_finishOpenAnim(UI::CPassiveSkillCur* obj);
extern "C" void CPassiveSkillCur_stepAnim(UI::CPassiveSkillCur* obj);

void CPassiveSkillLine_decCharIdx(UI::CPassiveSkillLine* line);
void CPassiveSkillLine_cursorUp(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_cursorLeft(UI::CPassiveSkillLine* line);
void CPassiveSkillLine_closeDispatch(UI::CPassiveSkillLine* line);
void CPassiveSkillLine_handleInput(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_confirmAcquire(void* obj);

// State-step helpers defined later in this TU. C linkage so the call relocs
// are the plain retail names (CPassiveSkillLine_enterState8 / CPassiveSkillLine_enterState3 / CPassiveSkillLine_updateSkillTabs).
// CPassiveSkillRegion_syncSlotPanes is a plain global (MWCC does not mangle global-scope names).
void CPassiveSkillLine_enterState8(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_enterState3(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_updateSkillTabs(UI::CPassiveSkillLine* obj);
void CPassiveSkillRegion_syncSlotPanes(UI::CPassiveSkillCur* obj, u8 arg);

// Cursor/skill-info step forward declarations (defined later in this TU).
extern "C" void CPassiveSkillCur_stepToState2(UI::CPassiveSkillInfo* obj);
extern "C" void CPassiveSkillCur_stepToState3(UI::CPassiveSkillInfo* obj);
extern "C" void CPassiveSkillCur_stepToState5(UI::CPassiveSkillInfo* obj);
extern "C" void CPassiveSkillCur_stepToState0(UI::CPassiveSkillInfo* obj);
extern "C" void CPassiveSkillInfo_stepToState3(UI::CPassiveSkillInfo* obj);
extern "C" void CPassiveSkillInfo_stepToState3Alt(UI::CPassiveSkillInfo* obj);
extern "C" void CPassiveSkillInit_step(UI_PassiveSkillInit* init);
// Cursor/skill-menu step helpers called by the menu-close targets below. C linkage so
// the call relocs are the plain retail names; the plain-C++ definitions later in this
// TU inherit the linkage.
extern "C" void CPassiveSkillCur_bindAnim1(UI::CPassiveSkillInfo* obj);
extern "C" void CPassiveSkillLine_enterState4(UI::CPassiveSkillLine* obj);
extern "C" void CPassiveSkillLine_enterState9(UI::CPassiveSkillLine* obj);
extern "C" void CPassiveSkillLine_enterState14(UI::CPassiveSkillLine* obj);
extern "C" void CPassiveSkillLine_refreshNameTex(UI::CPassiveSkillLine* obj);
extern "C" void CPassiveSkillLine_updateStatePanes(UI::CPassiveSkillLine* obj);
extern "C" void CPassiveSkillLine_refreshGridPositions(UI::CPassiveSkillLine* obj);
extern "C" void CPassiveSkillLine_refreshGridAlpha(UI::CPassiveSkillLine* obj);

// +0x28 sub-object updates (learned-close / enter-state-A / syswin advance).
void CPassiveSkillLine_learnedClose(UI::CPassiveSkillLine* line);
extern "C" void CPassiveSkillLine_enterStateA(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_syswinAdvance(UI::CPassiveSkillLine* obj);
// C linkage so the call reloc is the plain retail name.
void CPassiveSkillLine_refreshLearnGrid(UI::CPassiveSkillLine* obj);
void CPassiveSkill_markClosing(UI::CPassiveSkill* obj);
void CPassiveSkill_markClosed(UI::CPassiveSkill* obj);



// Cursor constructor (visible=1, everything else 0).
UI::CPassiveSkillCur::CPassiveSkillCur(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mpLayout(0), mpAnimTrans0(0), mpAnimTrans1(0),
      mActive(0), mVisible(1), field_16(0) {}

UI::CPassiveSkillCur::~CPassiveSkillCur() {}


// Cursor layout init: create the layout from the shared arc resource accessor, bind
// the two animation transforms, then start with the second transform disabled and the
// first enabled before animating once.
void CPassiveSkillCur_initLayout(UI::CPassiveSkillCur* obj) {
    buildLayout(&obj->mpLayout, obj->mArcResAcc, "mf00_reg00_curs05.brlyt");
    bindLayoutAnimTransform(obj->mpLayout, &obj->mpAnimTrans0, obj->mArcResAcc, "mf00_reg00_curs05_roop.brlan");
    bindLayoutAnimTransform(obj->mpLayout, &obj->mpAnimTrans1, obj->mArcResAcc, "mf00_reg00_curs05_on.brlan");
    obj->mpLayout->SetAnimationEnable(obj->mpAnimTrans1, 0);
    obj->mpLayout->SetAnimationEnable(obj->mpAnimTrans0, 1);
    obj->mpLayout->Animate(0);
}
// Cursor animation step: skip when no layout; dispatch on mActive as a real switch
// (retail lowers the two-case byte test to a cmpi/beq compare chain; sequential ifs
// produce inverted bne-over bodies).
void CPassiveSkillCur_stepAnim(UI::CPassiveSkillCur* obj) {
    if (obj->mpLayout == 0) {
        return;
    }
    switch (obj->mActive) {
    case 0:
        advanceAnimTransform(obj->mpAnimTrans0, 1.0f);
        break;
    case 1:
        CPassiveSkillCur_finishOpenAnim(obj);
        break;
    }
    obj->mpLayout->Animate(0);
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

// Pane/region helper (retail CPassiveSkillRegion_syncSlotPanes): for each of the two
// pane names ("nul_curs00" / "nul_curs01"), look the pane up in the
// region layout's root pane and show it only when arg matches the slot index.
void CPassiveSkillRegion_syncSlotPanes(UI::CPassiveSkillCur* obj, u8 arg) {
    const char* names[2] = {"nul_curs00", "nul_curs01"};
    for (u8 i = 0; i < 2; i++) {
        nw4r::lyt::Pane* pane =
            obj->mpLayout->GetRootPane()->FindPaneByName(names[i], true);
        setPaneVisible(pane, i == arg);
    }
}
// Cursor step helper (retail CPassiveSkillCur_finishOpenAnim): frame check succeeds,
// deactivate/hide the cursor, swap the enabled transform back to mpAnimTrans0 and
// rewind its frame.
void CPassiveSkillCur_finishOpenAnim(UI::CPassiveSkillCur* obj) {
    if (advanceAnimTransform(obj->mpAnimTrans1, 1.0f) != 0) {
        obj->mActive = 0;
        obj->mVisible = 1;
        obj->mpLayout->SetAnimationEnable(obj->mpAnimTrans1, 0);
        obj->mpLayout->SetAnimationEnable(obj->mpAnimTrans0, 1);
        obj->mpAnimTrans0->SetFrame(lbl_eu_80668904);
    }
}
// Init a 0x1C-byte structure: caller pointer at +0x0, zeroed words, byte flags with
// the active flag (+0x19) starting at 1.
UI_PassiveSkillInit::UI_PassiveSkillInit(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), field_4(0), field_8(0), field_C(0), field_10(0), field_14(0),
      field_18(0), field_19(1), field_1A(0), field_1B(0) {}
// Cursor layout init (retail CPassiveSkillLayoutInit_init): create the main layout
// from the accessor, bind the two animation transforms (second disabled, first
// enabled), animate once, then find the three panes (hiding the first) and store the
// other two finders at +0x10/+0x14.
void CPassiveSkillLayoutInit_init(UI_PassiveSkillInit* obj) {
    buildLayout(&obj->field_4, obj->mArcResAcc, "mf00_reg00_curs01.brlyt");
    bindLayoutAnimTransform(obj->field_4, &obj->field_8, obj->mArcResAcc, "mf00_reg00_curs01_roop.brlan");
    bindLayoutAnimTransform(obj->field_4, &obj->field_C, obj->mArcResAcc, "mf00_reg00_curs01_on.brlan");
    obj->field_4->SetAnimationEnable(obj->field_C, 0);
    obj->field_4->SetAnimationEnable(obj->field_8, 1);
    obj->field_4->Animate(0);
    nw4r::lyt::Pane* pane0 =
        obj->field_4->GetRootPane()->FindPaneByName("nul_00", true);
    setPaneVisible(pane0, 0);
    obj->field_10 =
        obj->field_4->GetRootPane()->FindPaneByName("pic_arrow01_l01", true);
    obj->field_14 =
        obj->field_4->GetRootPane()->FindPaneByName("pic_arrow01_r01", true);
    setPaneVisible(obj->field_10, 0);
    setPaneVisible(obj->field_14, 0);
}
// Release the layout pointer at +0x4 of the second-layout holder (aliases
// CPassiveSkillCur.field_24 when called on the +0x20 region).
void UI_PassiveSkillInit::releaseLayout() {
    UI_PassiveSkillInit* obj = this;
    if (obj->field_4 != 0) {
        delete obj->field_4;
        obj->field_4 = 0;
    }
}

// Skill-info animation step: while the +0x18 active flag is set, dispatch on the +0x1B
// mode byte (0 = CPassiveSkillInit_stepMode0 path, 1 = CPassiveSkillInit_stepMode1
// path) and then advance the +0x4 layout animation (vtbl 0x38, Animate(0)).
void CPassiveSkillInit_step(UI_PassiveSkillInit* init) {
    if (init->field_18 == 0) {
        return;
    }
    switch (init->field_1B) {
    case 0:
        (init)->stepMode0();
        break;
    case 1:
        (init)->stepMode1();
        break;
    }
    init->field_4->Animate(0);
}

// Animation trigger: when the init flag is 1, rewind the anim transform, mark the
// sub-state active and show the skill pane. The sub-state byte is re-tested right
// after the store; retail keeps the folded hide-call as an unreachable `bl`.
void CPassiveSkillInit_triggerPane14(UI_PassiveSkillInit* obj) {
    if (obj->field_1B == 1) {
        obj->field_C->SetFrame(lbl_eu_80668904);
        obj->field_1A = 1;
        if (obj->field_1A == 1) {
            setPaneVisible(obj->field_14, 1);
        } else {
            setPaneVisible(obj->field_14, 0);
            return;
        }
    } else {
        obj->field_19 = 0;
        obj->field_1A = 1;
    }
}

// Same trigger as CPassiveSkillInit_triggerPane14 but drives the other pane (+0x10);
// the sub-state byte is re-tested after the store (retail's folded hide-call leaves
// the unreachable `bl` between the branches).
void UI_PassiveSkillInit::triggerPane10() {
    UI_PassiveSkillInit* obj = this;
    if (obj->field_1B == 1) {
        obj->field_C->SetFrame(lbl_eu_80668904);
        obj->field_1A = 0;
        if (obj->field_1A != 0) {
            setPaneVisible(obj->field_10, 0);
            return;
        }
        setPaneVisible(obj->field_10, 1);
    } else {
        obj->field_19 = 0;
        obj->field_1A = 0;
    }
}

// Skill-info pane step (mode-0 path of CPassiveSkillInit_step): while the +0x19 active
// flag is clear, run the frame-check on the +0x8 anim transform (result
// discarded), then disable the +0x8 transform, enable and rewind the +0xC one,
// set the mode byte, and show the +0x14/+0x10 pane depending on the +0x1A flag.
void UI_PassiveSkillInit::stepMode0() {
    UI_PassiveSkillInit* obj = this;
    advanceAnimTransform(obj->field_8, 1.0f);
    if (obj->field_19 != 0) {
        return;
    }
    obj->field_4->SetAnimationEnable(obj->field_8, 0);
    obj->field_4->SetAnimationEnable(obj->field_C, 1);
    obj->field_C->SetFrame(lbl_eu_80668904);
    obj->field_1B = 1;
    if (obj->field_1A != 0) {
        setPaneVisible(obj->field_14, 1);
    } else {
        setPaneVisible(obj->field_10, 1);
    }
}

// Skill-info pane step (mode-1 path of CPassiveSkillInit_step): when the +0xC anim
// transform's frame check succeeds, disable it, enable and rewind the +0x8
// transform, clear the mode byte, set the active flag, then hide the
// +0x10/+0x14 panes.
void UI_PassiveSkillInit::stepMode1() {
    UI_PassiveSkillInit* obj = this;
    if (advanceAnimTransform(obj->field_C, 1.0f) != 0) {
        obj->field_4->SetAnimationEnable(obj->field_C, 0);
        obj->field_4->SetAnimationEnable(obj->field_8, 1);
        obj->field_8->SetFrame(lbl_eu_80668904);
        obj->field_1B = 0;
        obj->field_19 = 1;
        setPaneVisible(obj->field_10, 0);
        setPaneVisible(obj->field_14, 0);
    }
}

// Skill-info constructor: zeroes the layout/animation pointers, sets the byte
// flags (+0x19..0x1B = 1) and frame float, then inits the +0x20 block (with a
// null accessor).
UI::CPassiveSkillInfo::CPassiveSkillInfo(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArcResAcc(accessor), mpLayout(0), mpAnimTrans0(0), mpAnimTrans1(0), mpAnimTrans2(0),
      mState(0), field_19(1), field_1A(1), field_1B(1), field_1C(lbl_eu_80668904), mInit(0) {}

// Member destruction of CPassiveSkillLine::mInfo must stay a real `bl` to this
// empty body (retail keeps a __dt__ reloc at +0x34 of the Line dtor); MWCC's
// front end folds an empty member dtor into the containing dtor regardless of
// -O4,p/-O4,s, -ipa on/off, -inline noauto, or definition order (Info dtor moved
// below the Line dtor: no change), so the declspec is the only lever left.
__declspec(noinline) UI::CPassiveSkillInfo::~CPassiveSkillInfo() {}  // noinline-ok: TU boundary ok (both in this split), definition-order move tried (no effect), unit flags -O4,p/-O4,s/-ipa off/-inline noauto tried; front end folds the empty member dtor

// Skill-info init (retail CPassiveSkillInfo_init): create the main layout, bind the
// three animation transforms, attach the font, push the name text into the six skill
// panes, configure the animation states, build the +0x20 second layout sub-struct,
// then set the skill-name pane flag and text, attach the character name texture and
// size its pane from the texture dimensions, and hide the party-count panes when the
// party has at most one member.
void CPassiveSkillInfo_init(UI::CPassiveSkillInfo* obj) {
    buildLayout(&obj->mpLayout,
                  obj->mArcResAcc,
                  "mf20_skl02_inf.brlyt");
    bindLayoutAnimTransform(obj->mpLayout,
                  &obj->mpAnimTrans0,
                  obj->mArcResAcc,
                  "mf20_skl02_inf_in.brlan");
    bindLayoutAnimTransform(obj->mpLayout,
                  &obj->mpAnimTrans1,
                  obj->mArcResAcc,
                  "mf20_skl02_inf_info_in.brlan");
    bindLayoutAnimTransform(obj->mpLayout, &obj->mpAnimTrans2,
                  obj->mArcResAcc,
                  "mf20_skl02_inf_change.brlan");
    // Bind the font handle into the layout's root pane.
    nw4r::lyt::Pane* rootPane = obj->mpLayout->GetRootPane();
    IDeviceFontInfo* font = static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1, obj->mpLayout));
    ApplyFontToTxtPanes(rootPane, font->getFont());
    u32 textVal = (u32)CUICfManager_getPackedFont9C();
    if (textVal != 0) {
        setLayoutTextBoxFont(obj->mpLayout, "txt_value01", textVal);
        setLayoutTextBoxFont(obj->mpLayout, "txt_value02", textVal);
        setLayoutTextBoxFont(obj->mpLayout, "txt_value02_01", textVal);
        setLayoutTextBoxFont(obj->mpLayout, "txt_value03", textVal);
        setLayoutTextBoxFont(obj->mpLayout, "txt_value04", textVal);
        setLayoutTextBoxFont(obj->mpLayout, "txt_value05", textVal);
    }
    obj->mpLayout->SetAnimationEnable(
        reinterpret_cast<nw4r::lyt::AnimTransform*>(obj->mpAnimTrans1), 0);
    obj->mpLayout->SetAnimationEnable(obj->mpAnimTrans2, 0);
    obj->mpLayout->SetAnimationEnable(
        reinterpret_cast<nw4r::lyt::AnimTransform*>(obj->mpAnimTrans0), 1);
    obj->mpLayout->Animate(0);
    obj->mpLayout->UnbindAllAnimation();
    LayoutSetTextBoxFmtValue(obj->mpLayout, "txt_exp06",
                  "", 0);
    LayoutSetTextBoxFmtValue(obj->mpLayout, "txt_exp07",
                  "", 0);
    obj->mInit = UI_PassiveSkillInit(obj->mArcResAcc);
    CPassiveSkillLayoutInit_init(&obj->mInit);
    bool flag = false;
    u32 isZero = (CtrlRemote_TouchBitByArg(0x3372) == 0);
    if (isZero) {
        // flag stays 0
    } else {
        u8 tmp = 0;
        if (CtrlRemote_TouchBitByArg(0x3508) != 0 && CtrlRemote_TouchBitByArg(0x20) < 0x38) {
            tmp = 1;
        }
        if (tmp == 0) {
            flag = true;
        }
    }
    nw4r::lyt::Pane* pane = obj->mpLayout->GetRootPane()->FindPaneByName(
        "nul_sort", true);
    setPaneVisible(pane, flag);
    char* text = BdatTouchStringCell("MNU_kyeassign", "help", 0x87);
    LayoutSetTextBoxFmtValue(obj->mpLayout, "txt_soat01", text, 0);
    const char* sel = cf::CfGameManager::isClassicController(-1) != 0
                          ? "fileID_2"
                          : "fileID_1";
    u16 msgId = BdatGetU16ByTableKey("MNU_kyeassign", sel, 0x87);
    char* texName = MakeTplNameSysFile(msgId);
    TPLPalette* res = (TPLPalette*)(TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource(0x74696d67, texName, 0);
    if (res != 0) {
        PaneSetTexPaletteByName(obj->mpLayout, "pic_soatbtn", res);
        // Hoist the texture dimension reads ahead of the pane lookup so they
        // stay in the saved registers across the virtual call (retail keeps
        // c2 in r29 / c0 in r30 during the FindPaneByName dispatch).
        CPSkillTexCoords* coords =
            reinterpret_cast<CPSkillTexRes*>(res)->chain->pCoords;
        u16 c2 = coords->c2;
        u16 c0 = coords->c0;
        nw4r::lyt::Pane* pane2 = obj->mpLayout->GetRootPane()->FindPaneByName(
            "pic_soatbtn", true);
        if (pane2 != 0) {
            nw4r::lyt::Size out(c2, c0);
            pane2->SetSize(out);
        }
    }
    if ((u8)code80135FDC_getByte_64077() <= 1) {
        nw4r::lyt::Pane* paneA = obj->mpLayout->GetRootPane()->FindPaneByName(
            "pic_pcbs01", true);
        setPaneVisible(paneA, 0);
        nw4r::lyt::Pane* paneB = obj->mpLayout->GetRootPane()->FindPaneByName(
            "pic_pcbs02", true);
        setPaneVisible(paneB, 0);
    }
}


// Cursor animation dispatch: while a layout is attached, step the cursor
// state machine (states 1/2 -> cursor steps, 4/5 -> cursor steps, 6/7 ->
// skill-info steps), then always advance the layout animation and run the
// +0x20 skill-info animation step.
void CPassiveSkillCur_dispatch(UI::CPassiveSkillInfo* info) {
    if (info->mpLayout == 0) {
        return;
    }
    switch (info->mState) {
    case 1:
        CPassiveSkillCur_stepToState2(info);
        break;
    case 2:
        CPassiveSkillCur_stepToState3(info);
        break;
    case 4:
        CPassiveSkillCur_stepToState5(info);
        break;
    case 5:
        CPassiveSkillCur_stepToState0(info);
        break;
    case 6:
        CPassiveSkillInfo_stepToState3(reinterpret_cast<UI::CPassiveSkillInfo*>(info));
        break;
    case 7:
        CPassiveSkillInfo_stepToState3Alt(reinterpret_cast<UI::CPassiveSkillInfo*>(info));
        break;
    }
    info->mpLayout->Animate(0);
    CPassiveSkillInit_step(reinterpret_cast<UI_PassiveSkillInit*>(&info->mInit));
}

// Draw the skill-info cursor: early-return shape per retail -- bail before drawing
// anything when the main layout at +0x8 is null; otherwise draw it, then require both
// gate flags (+0x1B and +0x38) via separate early returns before drawing the +0x24
// second layout.
void CPassiveSkillInfo_draw(UI::CPassiveSkillInfo* obj, nw4r::lyt::DrawInfo* drawInfo) {
    if (obj->mpLayout == 0) {
        return;
    }
    drawLayout(obj->mpLayout, drawInfo, 0, 1);
    if (obj->field_1B == 0) {
        return;
    }
    if (obj->mInit.field_18 == 0) {
        return;
    }
    drawLayout(obj->mInit.field_4, drawInfo, 0, 1);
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
    (obj->mInit).releaseLayout();
}

// Cursor step: set the state byte to 1, clear the +0x19/+0x1A flags, then
// bind and enable the +0xC animation transform on the layout at +0x8.
void CPassiveSkillCur_bindAnim0(UI::CPassiveSkillInfo* obj) {
    obj->mState = 1;
    obj->field_19 = 0;
    obj->field_1A = 0;
    obj->mpLayout->BindAnimation(obj->mpAnimTrans0);
    obj->mpLayout->SetAnimationEnable(obj->mpAnimTrans0, 1);
}

// Cursor step: same as CPassiveSkillCur_bindAnim0 but with state 4 and the +0x10
// animation transform.
void CPassiveSkillCur_bindAnim1(UI::CPassiveSkillInfo* obj) {
    obj->mState = 4;
    obj->field_19 = 0;
    obj->field_1A = 0;
    obj->mpLayout->BindAnimation(obj->mpAnimTrans1);
    obj->mpLayout->SetAnimationEnable(obj->mpAnimTrans1, 1);
}

// Cursor step: set the state byte to 6, clear the +0x19 flag, then bind and enable the
// +0x14 animation transform on the layout at +0x8.
void CPassiveSkillStep_bindState6(UI::CPassiveSkillInfo* obj) {
    obj->mState = 6;
    obj->field_19 = 0;
    obj->mpLayout->BindAnimation(obj->mpAnimTrans2);
    obj->mpLayout->SetAnimationEnable(obj->mpAnimTrans2, 1);
}

// Cursor step: same as CPassiveSkillStep_bindState6 but with state 7.
void CPassiveSkillStep_bindState7(UI::CPassiveSkillInfo* obj) {
    obj->mState = 7;
    obj->field_19 = 0;
    obj->mpLayout->BindAnimation(obj->mpAnimTrans2);
    obj->mpLayout->SetAnimationEnable(obj->mpAnimTrans2, 1);
}

// Set the skill-name textures for the embedded info object's two slots: look up the
// message ids for the two character ids in the shared BDAT table, resolve each to its
// 'timg' texture resource and attach it to the info layout's two named panes
// (pool+0x1f1 / pool+0x1fc) when found. C linkage so
// CPassiveSkillLine_refreshNameTex's call reloc is the plain retail
// `CPassiveSkillInfo_setNameTex` (retail has no C++ mangled callee here).
void CPassiveSkillInfo_setNameTex(UI::CPassiveSkillInfo* info, u8 id1, u8 id2) {
    if (id1 == 0 || id2 == 0) {
        return;
    }
    const BdatFileData* table = (const BdatFileData*)::cf::CfBdat::spBtlPcListFileData;
    u16 v1 = BdatGetU16Direct(table, "tag_icon", id1);
    u16 v2 = BdatGetU16Direct(table, "tag_icon", id2);
    char* text1 = MakeTplNameSysFile(v1);
    TPLPalette* res1 = (TPLPalette*)(TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource(0x74696d67, text1, 0);
    if (res1 != 0) {
        PaneSetTexPaletteByName(info->mpLayout, "pic_face02", res1);
    }
    char* text2 = MakeTplNameSysFile(v2);
    TPLPalette* res2 = (TPLPalette*)(TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource(0x74696d67, text2, 0);
    if (res2 != 0) {
        PaneSetTexPaletteByName(info->mpLayout, "pic_face01", res2);
    }
}

// Forward declarations for the skill-pane setters called by CPassiveSkillLine_refreshSkillCell
// (defined later in this TU).
void CPassiveSkillLine_refreshSP(UI::CPassiveSkillLine* obj, int id);
void CPassiveSkillLine_setCellMessage(UI::CPassiveSkillLine* obj, int charId, int row, int slot);
void CPassiveSkill_linearizeGridSlot(UI::CPassiveSkillLine* obj, u8 row, u8 col, u8 slot);
extern "C" void CPassiveSkillLine_setSlotNamePanes(UI::CPassiveSkillLine* obj, u8 index);

// Skill-menu selection state handler (retail CPassiveSkillLine_refreshSkillCell): dispatch on the
// menu state byte to refresh the name/desc/cost/icon panes for a selected
// skill-grid cell. Each state uses a different BDAT table set and ends with
// the shared summary refresh (CPassiveSkillLine_refreshSP + a grid-slot setter).
void CPassiveSkillLine_refreshSkillCell(UI::CPassiveSkillLine* obj, int state, int id,
                              int row, int col, int spId) {
    char buf3[0x20];  // slot-name buffer (sp+0x68)
    char buf2[0x20];  // slot-name buffer (sp+0x48)
    char buf1[0x20];  // slot-name buffer (sp+0x28)
    char buf0[0x20];  // slot-name buffer (sp+0x08)
    switch (state) {
    case 0: {
        u8 idx = (u8)(row + (id - 1) * 5 + 1);
        char* text = BdatGetPtrDirect(gpPassiveSkillCharBdat, "name", idx);
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_nm01", text, 0);
        text = BdatGetPtrDirect(gpPassiveSkillCharBdat, "help", idx);
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp01", text, 0);
        text = BdatTouchStringCell("MNU_passive", "name", 0x15);
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp02", text, 0);
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_value03", "", 0);
        u8 v1 = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, "skill", idx);
        text = BdatGetPtrDirect(gpPassiveSkillEffectBdat, "name", (u8)v1);
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp03", text, 0);
        u8 v2 = BdatGetU8Direct((const void*)gpPassiveSkillEffectBdat, "val_type", (u8)v1);
        UI::CPSkillRecord* rec = reinterpret_cast<UI::CPSkillRecord*>(
            reinterpret_cast<u8*>(&reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(id))->artsGroups[row]));
        u8 found = 1;
        for (u8 i = 1; i <= 5; i++) {
            if (rec->slots[i].word == 0) {
                sprintf(buf3, "val%d", i);
                u8 v3 = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, (const char*)buf3, idx);
                if (v3 != 0 && rec->slots[i].word != 0xe && rec->slots[i].word != 0x4b &&
                    rec->slots[i].word != 0xa5 && rec->slots[i].word != 0xc8) {
                    char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
                    LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp04", t12, 0);
                    char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
                    if (v2 == 1) {
                        sprintf(buf3, "%d", (u8)v3);
                    } else {
                        sprintf(buf3, "%d%s", (u8)v3, t6);
                    }
                    LayoutSetTextBoxText(obj->field_8, "txt_value04", buf3, 0);
                } else {
                    LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp04", "", 0);
                    LayoutSetTextBoxFmtValue(obj->field_8, "txt_value04", "", 0);
                }
                found = 0;
                break;
            }
        }
        if (found != 0) {
            u8 v3 = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, "val6", idx);
            if (v3 != 0) {
                char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
                LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp04", t12, 0);
                char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
                if (v2 == 1) {
                    sprintf(buf3, "%d", (u8)v3);
                } else {
                    sprintf(buf3, "%d%s", (u8)v3, t6);
                }
                LayoutSetTextBoxText(obj->field_8, "txt_value04", buf3, 0);
            } else {
                LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp04", "", 0);
                LayoutSetTextBoxFmtValue(obj->field_8, "txt_value04", "", 0);
            }
        }
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp05", "", 0);
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_value05", "", 0);
        CPassiveSkillLine_refreshSP(obj, id);
        CPassiveSkillLine_setCellMessage(obj, 0, row, col);
        break;
    }
    case 1:
    case 2: {
        u8 idx = (u8)(col + row * 5 + (id - 1) * 0x19 + 1);
        char* text = BdatGetPtrDirect(gpPassiveSkillBdat, "name", idx);
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_nm01", text, 0);
        text = BdatGetPtrDirect(gpPassiveSkillHelpBdat, "help", idx);
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp01", text, 0);
        u8 v0 = BdatGetU8Direct((const void*)gpPassiveSkillHelpBdat, "type", idx);
        char* tSel = BdatTouchStringCell("MNU_passive", "name", v0 == 1 ? 0x15 : 0x14);
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp02", tSel, 0);
        u8 v1 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "val2", idx);
        char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
        if (v1 == 0) {
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_value03", "", 0);
        } else {
            sprintf(buf2, "%d%s", (u8)v1, t6);
            LayoutSetTextBoxText(obj->field_8, "txt_value03", buf2, 0);
        }
        u8 v2 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "skill", idx);
        text = BdatGetPtrDirect(gpPassiveSkillEffectBdat, "name", (u8)v2);
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp03", text, 0);
        u8 v3 = BdatGetU8Direct((const void*)gpPassiveSkillEffectBdat, "val_type", (u8)v2);
        u8 v4 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "val1", idx);
        if (v4 != 0 && idx != 0xe && idx != 0x4b && idx != 0xa5 && idx != 0xc8) {
            char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp04", t12, 0);
            if (v3 == 1) {
                sprintf(buf2, "%d", (u8)v4);
            } else {
                sprintf(buf2, "%d%s", (u8)v4, t6);
            }
            LayoutSetTextBoxText(obj->field_8, "txt_value04", buf2, 0);
        } else {
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp04", "", 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_value04", "", 0);
        }
        u8 v5 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "time", idx);
        if (v5 != 0) {
            char* t13 = BdatTouchStringCell("MNU_passive", "name", 0x13);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp05", t13, 0);
            char* t5 = BdatTouchStringCell("MNU_passive", "name", 0x5);
            sprintf(buf2, "%d%s", (u8)v5, t5);
            LayoutSetTextBoxText(obj->field_8, "txt_value05", buf2, 0);
        } else {
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp05", "", 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_value05", "", 0);
        }
        if (state == 1) {
            CPassiveSkillLine_refreshSP(obj, id);
            CPassiveSkillLine_setCellMessage(obj, id, row, col);
        } else {
            CPassiveSkillLine_refreshSP(obj, spId);
            CPassiveSkill_linearizeGridSlot(obj, (u8)id, (u8)row, (u8)col);
        }
        break;
    }
    default: {
        if (col != 0) {
            char* t19 = BdatTouchStringCell("MNU_passive", "name", 0x19);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_nm01", t19, 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp01", t19, 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp02", t19, 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_value03", "", 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp03", t19, 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp04", "", 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_value04", "", 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp05", "", 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_value05", "", 0);
            char* t18 = BdatTouchStringCell("MNU_passive", "name", 0x18);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp07", t18, 0);
            TPLPalette* res = 0;
            switch (spId) {
            case 0: res = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf40_kiz_pcicon_e00.tpl", 0); break;
            case 1: res = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf40_kiz_pcicon_d00.tpl", 0); break;
            case 2: res = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf40_kiz_pcicon_c00.tpl", 0); break;
            case 3: res = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf40_kiz_pcicon_b00.tpl", 0); break;
            case 4: res = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf40_kiz_pcicon_a00.tpl", 0); break;
            }
            if (res != 0) {
                PaneSetTexPaletteByName(obj->field_8, "pic_kizicon", (TPLPalette*)res);
                setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("pic_kizicon", true), 1);
            }
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp06", "", 0);
        } else if (row != 0) {
            char* text = BdatGetPtrDirect(gpPassiveSkillBdat, "name", row);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_nm01", text, 0);
            text = BdatGetPtrDirect(gpPassiveSkillHelpBdat, "help", row);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp01", text, 0);
            u8 v0 = BdatGetU8Direct((const void*)gpPassiveSkillHelpBdat, "type", row);
            char* tSel = BdatTouchStringCell("MNU_passive", "name", v0 == 1 ? 0x15 : 0x14);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp02", tSel, 0);
            u8 v1 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "val2", row);
            char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
            if (v1 == 0) {
                LayoutSetTextBoxFmtValue(obj->field_8, "txt_value03", "", 0);
            } else {
                sprintf(buf0, "%d%s", (u8)v1, t6);
                LayoutSetTextBoxText(obj->field_8, "txt_value03", buf0, 0);
            }
            u8 v2 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "skill", row);
            text = BdatGetPtrDirect(gpPassiveSkillEffectBdat, "name", (u8)v2);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp03", text, 0);
            u8 v3 = BdatGetU8Direct((const void*)gpPassiveSkillEffectBdat, "val_type", (u8)v2);
            u8 v4 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "val1", row);
            if (v4 != 0 && row != 0xe && row != 0x4b && row != 0xa5 && row != 0xc8) {
                char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
                LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp04", t12, 0);
                if (v3 == 1) {
                    sprintf(buf0, "%d", (u8)v4);
                } else {
                    sprintf(buf0, "%d%s", (u8)v4, t6);
                }
                LayoutSetTextBoxText(obj->field_8, "txt_value04", buf0, 0);
            } else {
                LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp04", "", 0);
                LayoutSetTextBoxFmtValue(obj->field_8, "txt_value04", "", 0);
            }
            u8 v5 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "time", row);
            if (v5 != 0) {
                char* t13 = BdatTouchStringCell("MNU_passive", "name", 0x13);
                LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp05", t13, 0);
                char* t5 = BdatTouchStringCell("MNU_passive", "name", 0x5);
                sprintf(buf0, "%d%s", (u8)v5, t5);
                LayoutSetTextBoxText(obj->field_8, "txt_value05", buf0, 0);
            } else {
                LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp05", "", 0);
                LayoutSetTextBoxFmtValue(obj->field_8, "txt_value05", "", 0);
            }
            char* t16 = BdatTouchStringCell("MNU_passive", "name", 0x16);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp06", t16, 0);
        } else {
            char* t19 = BdatTouchStringCell("MNU_passive", "name", 0x19);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_nm01", t19, 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp01", t19, 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp02", t19, 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_value03", "", 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp03", t19, 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp04", "", 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_value04", "", 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp05", "", 0);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_value05", "", 0);
            char* t17 = BdatTouchStringCell("MNU_passive", "name", 0x17);
            LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp06", t17, 0);
        }
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_exp07", "", 0);
        setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("pic_kizicon", true), 0);
        CPassiveSkillLine_refreshSP(obj, id);
        CPassiveSkillLine_setSlotNamePanes(obj, row);
        break;
    }
    }
}

// Skill-info update for the embedded CPassiveSkillInfo (retail
// CPassiveSkillInfo_toggleNamePanes).
void CPassiveSkillInfo_toggleNamePanes(UI::CPassiveSkillInfo* obj) {
    // Toggle both skill-name panes: find them by name in the main layout's
    // root pane, then flip each pane's visibility to its current inverse,
    // and finally toggle the +0x1B mode byte.
    nw4r::lyt::Pane* pane0 =
        obj->mpLayout->GetRootPane()->FindPaneByName("nul_sort", true);
    nw4r::lyt::Pane* pane1 =
        obj->mpLayout->GetRootPane()->FindPaneByName("nul_chsele", true);
    setPaneVisible(pane0, !isPaneVisible(pane0));
    setPaneVisible(pane1, !isPaneVisible(pane1));
    // Retail flips the byte with the `!= 1` idiom (xori/addic/subfe).
    obj->field_1B = (u8)((obj->field_1B ^ 1) != 0);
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
void CPassiveSkillCur_setNameMsg136(UI::CPassiveSkillInfo* obj) {
    char* text = BdatTouchStringCell("MNU_kyeassign", "help", 0x88);
    LayoutSetTextBoxFmtValue(obj->mpLayout, "txt_soat01", text, 0);
}

// Drive the cursor's second layout root pane with a translation. Retail takes the
// translation by value and re-materializes it into a frame local before handing the
// address to the layout translate helper.
void CPassiveSkillCur_setRootPos(UI::CPassiveSkillInfo* obj, nw4r::math::VEC3 pos) {
    nw4r::math::VEC3 local = pos;
    CBaseCur::SetPaneTranslate(obj->mInit.field_4->GetRootPane(), &local);
}

// Cursor step (state 2): when the first anim transform's frame check
// succeeds, set the step state to 2, clear the +0x1A flag, advance the layout
// animation, bind the first anim transform, then unbind and re-enable the
// second one.
void CPassiveSkillCur_stepToState2(UI::CPassiveSkillInfo* obj) {
    if (advanceAnimTransform(obj->mpAnimTrans0, 1.0f) != 0) {
        obj->mState = 2;
        obj->field_1A = 1;
        obj->mpLayout->Animate(0);
        obj->mpLayout->UnbindAnimation(obj->mpAnimTrans0);
        obj->mpLayout->BindAnimation(obj->mpAnimTrans1);
        obj->mpLayout->SetAnimationEnable(obj->mpAnimTrans1, 1);
    }
}

// Cursor step: when the second anim transform's frame check succeeds, set the
// step state to 3, advance the layout animation, and unbind the transform.
void CPassiveSkillCur_stepToState3(UI::CPassiveSkillInfo* obj) {
    if (advanceAnimTransform(obj->mpAnimTrans1, 1.0f) != 0) {
        obj->mState = 3;
        obj->field_19 = 1;
        obj->mpLayout->Animate(0);
        obj->mpLayout->UnbindAnimation(obj->mpAnimTrans1);
    }
}

// Cursor step (state 5): when the second anim transform's frame check
// succeeds, set the step state to 5, clear the +0x1A flag, advance the layout
// animation, then unbind the second transform and bind/re-enable the first
// one (mirror of CPassiveSkillCur_stepToState2).
void CPassiveSkillCur_stepToState5(UI::CPassiveSkillInfo* obj) {
    if (AnimRewindFrame(obj->mpAnimTrans1, 1.0f) != 0) {
        obj->mState = 5;
        obj->field_1A = 1;
        obj->mpLayout->Animate(0);
        obj->mpLayout->UnbindAnimation(obj->mpAnimTrans1);
        obj->mpLayout->BindAnimation(obj->mpAnimTrans0);
        obj->mpLayout->SetAnimationEnable(obj->mpAnimTrans0, 1);
    }
}

// Cursor step: when the first anim transform's frame check succeeds, set the
// step state to 0, advance the layout animation, and unbind the transform.
void CPassiveSkillCur_stepToState0(UI::CPassiveSkillInfo* obj) {
    if (AnimRewindFrame(obj->mpAnimTrans0, 1.0f) != 0) {
        obj->mState = 0;
        obj->field_19 = 1;
        obj->mpLayout->Animate(0);
        obj->mpLayout->UnbindAnimation(obj->mpAnimTrans0);
    }
}

// Skill-info step: when the +0x14 anim transform's frame check succeeds, set
// the step state to 3, advance the layout animation and unbind the transform;
// then copy the anim transform's current frame into the +0x1C float.
void CPassiveSkillInfo_stepToState3(UI::CPassiveSkillInfo* obj) {
    if (advanceAnimTransform(obj->mpAnimTrans2, 1.0f) != 0) {
        obj->mState = 3;
        obj->field_19 = 1;
        obj->mpLayout->Animate(0);
        obj->mpLayout->UnbindAnimation(obj->mpAnimTrans2);
    }
    obj->field_1C = obj->mpAnimTrans2->GetFrame();
}

// Skill-info step: same as CPassiveSkillInfo_stepToState3 but using the other frame-check
// helper (AnimRewindFrame).
void CPassiveSkillInfo_stepToState3Alt(UI::CPassiveSkillInfo* obj) {
    if (AnimRewindFrame(obj->mpAnimTrans2, 1.0f) != 0) {
        obj->mState = 3;
        obj->field_19 = 1;
        obj->mpLayout->Animate(0);
        obj->mpLayout->UnbindAnimation(obj->mpAnimTrans2);
    }
    obj->field_1C = obj->mpAnimTrans2->GetFrame();
}

// Skill-points summary (retail CPassiveSkillLine_refreshSP): sum the message ids of
// the character's learned secondary-record slots, format the remaining/total SP into
// the +0x12d pane via sprintf, then set the +0x328/+0x332 panes to the 0x10/0xF
// messages.
void CPassiveSkillLine_refreshSP(UI::CPassiveSkillLine* obj, int id) {
    // Declared at the top so the retail allocator keeps its web across the
    // loop (spill-list coloring) and reuses the dead charSkills register (r30) for
    // the post-loop total load; declaring it after the loop colors it last
    // into a lower register (r26).
    u32 total;
    UI::CPSkillCharState* charSkills = reinterpret_cast<UI::CPSkillCharState*>(
        reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry((u8)id))->artsGroups));
    UI::CPSkillRecord* rec;
    u32 sum = 0;
    for (u8 row = 0; row < 6; row++) {
        rec = &charSkills->records2[row];
        for (u8 slot = 1; slot <= 5; slot++) {
            if (rec->slots[slot].word != 0) {
                sum += BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", rec->slots[slot].word);
            }
        }
    }
    total = charSkills->totalSP;
    char* text = BdatTouchStringCell("MNU_passive", "name", 4);
    char buf[0x1C];
    sprintf(buf, "%d%s%d", total - sum, text, total);
    LayoutSetTextBoxText(obj->field_8, "txt_value01", buf, 0);
    char* text2 = BdatTouchStringCell("MNU_passive", "name", 0x10);
    LayoutSetTextBoxFmtValue(obj->field_8, "txt_unt01", text2, 0);
    char* text3 = BdatTouchStringCell("MNU_passive", "name", 0xf);
    LayoutSetTextBoxFmtValue(obj->field_8, "txt_hd01", text3, 0);
}

// Skill-learn slot display (retail CPassiveSkillLine_setCellMessage): when the
// character's (row, slot) record cell is occupied or the character id is null, show
// the generic error message; otherwise compute the grid index for the slot, look up
// its message and SP cost, and push the formatted text into the +0x139 pane. Always
// refresh the three summary panes.
void CPassiveSkillLine_setCellMessage(UI::CPassiveSkillLine* obj, int charId, int row, int slot) {
    UI::CPSkillCharState* charSkills = reinterpret_cast<UI::CPSkillCharState*>(
        reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(charId))->artsGroups));
    UI::CPSkillRecord* rec = &charSkills->records[row];
    if (rec->slots[slot + 1].word != 0 || charId == 0) {
        char* msg4 = BdatTouchStringCell("MNU_passive", "name", 4);
        char* msgE = BdatTouchStringCell("MNU_passive", "name", 0xe);
        char* msg19 = BdatTouchStringCell("MNU_passive", "name", 0x19);
        char errBuf[0x28];
        sprintf(errBuf, "%s%s%s%s", msg19, msg4, msg19, msgE);
        LayoutSetTextBoxText(obj->field_8, "txt_value02", errBuf, 0);
    } else {
        u8 result = BdatGetU8Direct(gpPassiveSkillBdat, "point_PP", (u8)(1 + slot + row * 5 + (charId - 1) * 0x19));
        u16 v100 = (u16)(result * 100);
        u16 cost = 0;
        if (slot == 0) {
            cost = (u16)charSkills->costs[(u8)row];
        } else if (rec->slots[(u8)slot].word != 0) {
            cost = (u16)charSkills->costs[(u8)row];
        }
        char* msg4 = BdatTouchStringCell("MNU_passive", "name", 4);
        char* msgE = BdatTouchStringCell("MNU_passive", "name", 0xe);
        char buf[0x20];
        sprintf(buf, "%d%s%d%s", cost, msg4, v100, msgE);
        LayoutSetTextBoxText(obj->field_8, "txt_value02", buf, 0);
    }
    char* msgD = BdatTouchStringCell("MNU_passive", "name", 0xd);
    LayoutSetTextBoxFmtValue(obj->field_8, "txt_hd02", msgD, 0);
    LayoutSetTextBoxFmtValue(obj->field_8, "txt_value02_01", "", 0);
    LayoutSetTextBoxFmtValue(obj->field_8, "txt_unt02", "", 0);
}

// Skill-name pane setter for the +0x28 line (retail
// CPassiveSkillLine_setSlotNamePanes): the layout it drives is the line's +0x8 field.
// C linkage so the definition symbol and CPassiveSkill_linearizeGridSlot's call reloc
// are the plain retail name.
extern "C" void CPassiveSkillLine_setSlotNamePanes(UI::CPassiveSkillLine* obj,
                                                   u8 index);

// Linearize a 5x5 skill grid into a slot index: (row-1)*25 + col*5 + slot + 1.
void CPassiveSkill_linearizeGridSlot(UI::CPassiveSkillLine* obj, u8 row, u8 col, u8 slot) {
    return CPassiveSkillLine_setSlotNamePanes(obj,
                         (u8)(1 + slot + col * 5 + (row - 1) * 25));
}

// Skill-name pane setter (retail CPassiveSkillLine_setSlotNamePanes): for the given
// grid slot, set the +0x356 pane to message 0x11's text; look up the slot's table id
// and either push the id text into the +0x145 pane or set the pane's text from message
// 0x19; then set the +0x35f pane to message 0x10's text and the +0x139 pane to the
// fixed +0x182 string.
void CPassiveSkillLine_setSlotNamePanes(UI::CPassiveSkillLine* obj, u8 index) {
    char* text = BdatTouchStringCell("MNU_passive", "name", 0x11);
    LayoutSetTextBoxFmtValue(obj->field_8, "txt_hd02", text, 0);
    u16 id = BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", index);
    if (id == 0) {
        char* text2 = BdatTouchStringCell("MNU_passive", "name", 0x19);
        LayoutSetTextBoxFmtValue(obj->field_8, "txt_value02_01", text2, 0);
    } else {
        setLayoutTextBoxNumber(obj->field_8, "txt_value02_01", id);
    }
    char* text3 = BdatTouchStringCell("MNU_passive", "name", 0x10);
    LayoutSetTextBoxFmtValue(obj->field_8, "txt_unt02", text3, 0);
    LayoutSetTextBoxFmtValue(obj->field_8, "txt_value02", "", 0);
}

// Line sub-object constructor (retail symbol __ct__UI_CPassiveSkillLine). Installs the
// vtable, stores the caller arg, zero/one- inits the state fields (+0xE9 starts at 1),
// seeds the +0x100 frame float, then constructs the embedded info (+0x120), its +0x3C
// cursor, the +0x178 CCur18, and finally memsets the +0x20.0xE7 region.
UI::CPassiveSkillLine::CPassiveSkillLine(nw4r::lyt::ArcResourceAccessor* accessor)
    : mArg(accessor), field_8(0), field_C(0), field_10(0), field_14(0), field_18(0), field_1C(0),
      field_E8(0), field_E9(1), field_F2(0), field_F3(0), field_F4(0), field_F5(0),
      field_F6(0), field_F7(0), field_F8(0), field_F9(0), field_FA(0), field_FD(0),
      field_FE(0), field_100(lbl_eu_80668904), field_11D(0), field_11E(0), field_11F(0),
      mInfo(0), mSlotCur(0), mpSysWin(0), mCur(0) {
    memset(cells, 0, sizeof(cells));
}

// CPassiveSkillLine destructor (retail __dt__Q22UI17CPassiveSkillLineFv): the body is
// empty, so MWCC auto-generates the member destruction (CCur18 at +0x178 first, then
// the CPassiveSkillInfo at +0x120, both with the -1 embedded-member flag), the
// this-null guard and the flags>0 operator-delete tail.
UI::CPassiveSkillLine::~CPassiveSkillLine() {}

// Line-subobject rebuild (retail CPassiveSkillLine_rebuildLayouts): called from OnFileEvent after
// the skill-data read. Creates the main layout (+0x8) and three anim
// transforms, binds the device font onto the root pane, creates the secondary
// layout (+0x18), builds the 5x5 cell layouts with per-pane translate setup,
// then reconstructs the embedded mInfo/mCur/CCur18 sub-objects from the loaded
// resources and seeds the category table by character id.

void CPassiveSkillLine_rebuildLayouts(UI::CPassiveSkillLine* obj) {
    nw4r::lyt::ArcResourceAccessor* arc;
    buildLayout(&obj->field_8, (nw4r::lyt::ArcResourceAccessor*)obj->mArg, "mf20_skl00_slf.brlyt");
    bindLayoutAnimTransform(obj->field_8, &obj->field_C,
                            (nw4r::lyt::ArcResourceAccessor*)obj->mArg, "mf20_skl00_slf_in.brlan");
    bindLayoutAnimTransform(obj->field_8, &obj->field_10,
                            (nw4r::lyt::ArcResourceAccessor*)obj->mArg, "mf20_skl00_slf_fade_out.brlan");
    bindLayoutAnimTransform(obj->field_8, &obj->field_14,
                            (nw4r::lyt::ArcResourceAccessor*)obj->mArg, "mf20_skl00_slf_roop.brlan");
    nw4r::lyt::Pane* rootPane = obj->field_8->GetRootPane();
    IDeviceFontInfo* font = static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1, obj->field_8));
    ApplyFontToTxtPanes(rootPane, font->getFont());
    obj->field_8->SetAnimationEnable(obj->field_10, 0);
    obj->field_8->SetAnimationEnable(obj->field_14, 0);
    obj->field_8->SetAnimationEnable(obj->field_C, 1);
    obj->field_8->Animate(0);
    obj->field_8->UnbindAllAnimation();

    buildLayout(&obj->field_18, (nw4r::lyt::ArcResourceAccessor*)obj->mArg, "mf20_skl01_frnd.brlyt");
    bindLayoutAnimTransform(obj->field_18, &obj->field_1C,
                            (nw4r::lyt::ArcResourceAccessor*)obj->mArg, "mf20_skl01_frnd_fade_in.brlan");
    obj->field_18->SetAnimationEnable(obj->field_1C, 1);
    obj->field_18->Animate(0);
    obj->field_18->UnbindAllAnimation();

    BuildSlotItemLists(1);
    for (u8 row = 0; row < 5; row++) {
        for (u8 col = 0; col < 5; col++) {
            buildLayout(&obj->cells[row][col].mpLayout, (nw4r::lyt::ArcResourceAccessor*)obj->mArg,
                        "mf20_skl03_msk.brlyt");
            bindLayoutAnimTransform(obj->cells[row][col].mpLayout, &obj->cells[row][col].mpAnimTrans,
                                    (nw4r::lyt::ArcResourceAccessor*)obj->mArg, "mf20_skl03_msk_full.brlan");
            obj->cells[row][col].mpLayout->SetAnimationEnable(obj->cells[row][col].mpAnimTrans, 1);
            obj->cells[row][col].mpLayout->Animate(0);
            char buf[0x20];
            sprintf(buf, "pic_icbs_sl%02d_%02d", row + 1, col + 1);
            nw4r::lyt::Pane* pane = obj->field_8->GetRootPane()->FindPaneByName(buf, true);
            nw4r::math::VEC3 pos;
            AccumPaneWorldPosB(&pos, pane);
            CBaseCur::SetPaneTranslate(
                obj->cells[row][col].mpLayout->GetRootPane()->FindPaneByName("pic_lock00", true), &pos);
            CBaseCur::SetPaneTranslate(
                obj->cells[row][col].mpLayout->GetRootPane()->FindPaneByName("pic_lock01", true), &pos);
            CBaseCur::SetPaneTranslate(
                obj->cells[row][col].mpLayout->GetRootPane()->FindPaneByName("pic_lock02", true), &pos);
            CBaseCur::SetPaneTranslate(
                obj->cells[row][col].mpLayout->GetRootPane()->FindPaneByName("pic_lock03", true), &pos);
            CBaseCur::SetPaneTranslate(
                obj->cells[row][col].mpLayout->GetRootPane()->FindPaneByName("pic_lock04", true), &pos);
            obj->cells[row][col].mpLayout->Animate(0);
        }
    }

    obj->mInfo = UI::CPassiveSkillInfo(obj->mArg);
    CPassiveSkillInfo_init(&obj->mInfo);
    obj->mSlotCur = UI::CPassiveSkillCur(obj->mArg);
    CPassiveSkillCur_initLayout(&obj->mSlotCur);
    CPassiveSkillRegion_syncSlotPanes(&obj->mSlotCur, 0xff);
    obj->mCur = CCur18(CUICfManager_getArcResourceAccessor());
    obj->mCur.initLayout();

    u16 level = CtrlRemote_TouchBitByArg(0x20);
    if (CtrlRemote_TouchBitByArg(0x3508) != 0) {
        obj->field_EA[0] = 1; obj->field_EA[1] = 2; obj->field_EA[2] = 5; obj->field_EA[3] = 4;
        obj->field_EA[4] = 7; obj->field_EA[5] = 6; obj->field_EA[6] = 8; obj->field_EA[7] = 0;
        obj->field_F2 = 7;
    } else if (level >= 275) {
        obj->field_EA[0] = 1; obj->field_EA[1] = 2; obj->field_EA[2] = 5; obj->field_EA[3] = 4;
        obj->field_EA[4] = 7; obj->field_EA[5] = 6; obj->field_EA[6] = 8; obj->field_EA[7] = 0;
        obj->field_F2 = 7;
    } else if (level >= 137) {
        obj->field_EA[0] = 1; obj->field_EA[1] = 2; obj->field_EA[2] = 5; obj->field_EA[3] = 4;
        obj->field_EA[4] = 7; obj->field_EA[5] = 6; obj->field_EA[6] = 0; obj->field_EA[7] = 0;
        obj->field_F2 = 6;
    } else if (level >= 128) {
        obj->field_EA[0] = 1; obj->field_EA[1] = 2; obj->field_EA[2] = 5; obj->field_EA[3] = 4;
        obj->field_EA[4] = 7; obj->field_EA[5] = 0; obj->field_EA[6] = 0; obj->field_EA[7] = 0;
        obj->field_F2 = 5;
    } else if (level >= 100) {
        obj->field_EA[0] = 1; obj->field_EA[1] = 2; obj->field_EA[2] = 5; obj->field_EA[3] = 4;
        obj->field_EA[4] = 0; obj->field_EA[5] = 0; obj->field_EA[6] = 0; obj->field_EA[7] = 0;
        obj->field_F2 = 4;
    } else if (level >= 69) {
        obj->field_EA[0] = 1; obj->field_EA[1] = 2; obj->field_EA[2] = 5; obj->field_EA[3] = 0;
        obj->field_EA[4] = 0; obj->field_EA[5] = 0; obj->field_EA[6] = 0; obj->field_EA[7] = 0;
        obj->field_F2 = 3;
    } else if (level >= 42) {
        obj->field_EA[0] = 1; obj->field_EA[1] = 2; obj->field_EA[2] = 0; obj->field_EA[3] = 0;
        obj->field_EA[4] = 0; obj->field_EA[5] = 0; obj->field_EA[6] = 0; obj->field_EA[7] = 0;
        obj->field_F2 = 2;
    } else if (level >= 11) {
        obj->field_EA[0] = 1; obj->field_EA[1] = 2; obj->field_EA[2] = 3; obj->field_EA[3] = 0;
        obj->field_EA[4] = 0; obj->field_EA[5] = 0; obj->field_EA[6] = 0; obj->field_EA[7] = 0;
        obj->field_F2 = 3;
    } else {
        obj->field_EA[0] = 1; obj->field_EA[1] = 2; obj->field_EA[2] = 0; obj->field_EA[3] = 0;
        obj->field_EA[4] = 0; obj->field_EA[5] = 0; obj->field_EA[6] = 0; obj->field_EA[7] = 0;
        obj->field_F2 = 2;
    }

    nw4r::lyt::Pane* line = obj->field_18->GetRootPane()->FindPaneByName("pic_line_pt01", true);
    nw4r::lyt::Size size = line->GetSize();
    obj->field_100 = size.height;
    setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("nul_fc_slpt", true), false);
}

// Copy a UI::CPassiveSkillInfo's non-vtable state (words +0x4.+0x14, bytes +0x18.+0x1B,
// float +0x1C) and the +0x20 sub-struct via CPassiveSkillInit_copy, returning the
// destination.


// Forward declarations for the CPassiveSkillLine_update state-machine dispatch (defined
// later in this TU).
// extern "C" on all dispatch targets: the retail call relocs from
// CPassiveSkillLine_update use the plain (unmangled) names.
void CPassiveSkillLine_maybeEnterState2(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_stepOpenTo5(UI::CPassiveSkillLine* line);
void CPassiveSkillLine_stepToState7(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_resetToState0(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_stepState8(UI::CPassiveSkillLine* line);
void CPassiveSkillLine_stepState6(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_stepState4(UI::CPassiveSkillLine* line);
void CPassiveSkillLine_stepState3(UI::CPassiveSkillLine* line);
void CPassiveSkillLine_stepState14(UI::CPassiveSkillLine* line);
void CPassiveSkillLine_stepState9(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_stepStateB(UI::CPassiveSkillLine* line);
void CPassiveSkillLine_stepStateC(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_closeMoveCur(UI::CPassiveSkillLine* obj);

// +0x28 sub-object update (retail CPassiveSkillLine_update): dispatch on the +0xE8 menu
// state byte (jump table over 0..0x10; states 0, 0xC and 0xF have no step), then always
// advance the primary/secondary layouts, the embedded info cursor at +0x120
// and the +0x3C region cursor, and finally the +0x178 CCur18.
void CPassiveSkillLine_update(UI::CPassiveSkillLine* line) {
    if (line->field_8 == 0) {
        return;
    }
    switch (line->field_E8) {
    case 1:
        CPassiveSkillLine_maybeEnterState2(line);
        break;
    case 2:
        CPassiveSkillLine_stepOpenTo5(line);
        break;
    case 5:
        advanceAnimTransform(line->field_14, 1.0f);
        break;
    case 6:
        CPassiveSkillLine_stepToState7(line);
        break;
    case 7:
        CPassiveSkillLine_resetToState0(line);
        break;
    case 8:
        CPassiveSkillLine_stepState8(line);
        break;
    case 9:
        CPassiveSkillLine_stepState6(line);
        break;
    case 3:
        CPassiveSkillLine_stepState4(line);
        break;
    case 4:
        CPassiveSkillLine_stepState3(line);
        break;
    case 0xD:
        CPassiveSkillLine_stepState14(line);
        break;
    case 0xE:
        CPassiveSkillLine_stepState9(line);
        break;
    case 0xA:
        CPassiveSkillLine_stepStateB(line);
        break;
    case 0xB:
        CPassiveSkillLine_stepStateC(line);
        break;
    case 0x10:
        CPassiveSkillLine_closeMoveCur(line);
        break;
    }
    line->field_8->Animate(0);
    line->field_18->Animate(0);
    CPassiveSkillCur_dispatch(&line->mInfo);
    CPassiveSkillCur_stepAnim(reinterpret_cast<UI::CPassiveSkillCur*>(&line->mSlotCur));
    if (line->mpSysWin != 0) {
        reinterpret_cast<CSysWin*>(line->mpSysWin)->dispatchPhase();
    }
    line->mCur.Update();
}

// Skill-menu draw (retail CPassiveSkillLine_draw): draw the primary/secondary layouts,
// then the 5x5 skill grid when the menu state is in {1,2,4.8}, then the embedded info
// sub-object, an extra region layout when the window is closed, and finally the syswin
// + cursor.
void CPassiveSkillLine_draw(UI::CPassiveSkillLine* obj,
                                                   nw4r::lyt::DrawInfo* drawInfo) {
    if (obj->field_8 == 0) {
        return;
    }
    drawLayout(obj->field_8, drawInfo, 0, 1);
    drawLayout(obj->field_18, drawInfo, 0, 1);
    u8 state = obj->field_E8;
    if ((u8)(state + 0xFC) <= 4 || (u8)(state + 0xFF) <= 1) {
        for (u8 row = 0; row < 5; row++) {
            for (u8 col = 0; col < 5; col++) {
                drawLayout(obj->cells[row][col].mpLayout, drawInfo, 0, 1);
            }
        }
    }
    CPassiveSkillInfo_draw(&obj->mInfo, drawInfo);
    if (obj->mInfo.mInit.field_18 == 0 && obj->mpSysWin != 0 &&
        reinterpret_cast<CSysWin*>(obj->mpSysWin)->isOpened() == 0 &&
        obj->mSlotCur.mpLayout != 0) {
        drawLayout(obj->mSlotCur.mpLayout, drawInfo, 0, 1);
    }
    if (obj->mpSysWin != 0) {
        reinterpret_cast<CSysWin*>(obj->mpSysWin)->drawLayout(reinterpret_cast<nw4r::lyt::DrawInfo*>(drawInfo));
        if (reinterpret_cast<CSysWin*>(obj->mpSysWin)->isOpened() != 0 &&
            reinterpret_cast<CSysWin*>(obj->mpSysWin)->isActive() != 0) {
            obj->mCur.DrawLayout(drawInfo);
        }
    }
}

// Line teardown (retail CPassiveSkillLine_teardown): delete every layout in the 5x5
// skill grid (through its virtual dtor), then the +0x18 secondary and +0x8 primary
// layouts, release the embedded info layouts (+0x120 cursor pair / +0x15C region) and
// run the embedded CCur18 cursor's +0xC teardown virtual.
void CPassiveSkillLine_teardown(UI::CPassiveSkillLine* obj) {
    for (u8 row = 0; row < 5; row++) {
        for (u8 col = 0; col < 5; col++) {
            if (obj->cells[row][col].mpLayout != 0) {
                delete obj->cells[row][col].mpLayout;
                obj->cells[row][col].mpLayout = 0;
            }
        }
    }
    if (obj->field_18 != 0) {
        delete obj->field_18;
        obj->field_18 = 0;
    }
    if (obj->field_8 != 0) {
        delete obj->field_8;
        obj->field_8 = 0;
    }
    (obj->mInfo).releaseBoth();
    (reinterpret_cast<UI::CPassiveSkillCur*>(&obj->mSlotCur)->releaseLayout());
    obj->mCur.cleanup();
}

// Busy probe forwarded to the +0x28 line sub-object.
u32 CPassiveSkillLine_isBusy(UI::CPassiveSkillLine* obj) {
    if (obj->mInfo.field_19 != 0) {
        return obj->field_E9;
    }
    return 0;
}

// +0x28 sub-object update (retail func_80269B68, 0x410 bytes): skill-menu open
// refresh. Sets the menu state to 1, binds the line layout's +0xC animation, steps the
// embedded info cursor (+0x120) and the line state machines, then redraws every
// description pane for the currently selected grid cell (mirrors
// CPassiveSkillLine_refreshSkillCell's state-0 arm) and refreshes the SP summary.
void UI::CPassiveSkillLine::openRefresh() {
    UI::CPassiveSkillLine* line = this;
    line->field_E8 = 1;
    line->field_E9 = 0;
    line->field_8->BindAnimation(line->field_C);
    line->field_8->SetAnimationEnable(line->field_C, 1);
    CPassiveSkillCur_bindAnim0(&line->mInfo);
    CPassiveSkillLine_refreshNameTex(line);
    CPassiveSkillLine_updateSkillTabs(line);

    u8 row = line->field_F5;
    u8 chId = GetCollectedFlagByte(line->field_F3);
    int t = (chId - 1) * 5;
    u8 idx = (u8)(row + t + 1);
    char buf[0x20];

    char* text = BdatGetPtrDirect(gpPassiveSkillCharBdat, "name", idx);
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_nm01", text, 0);
    text = BdatGetPtrDirect(gpPassiveSkillCharBdat, "help", idx);
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp01", text, 0);
    text = BdatTouchStringCell("MNU_passive", "name", 0x15);
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp02", text, 0);
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_value03",
                  "", 0);
    u8 v1 = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, "skill", idx);
    text = BdatGetPtrDirect(gpPassiveSkillEffectBdat, "name", (u8)v1);
    LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp03", text, 0);
    u8 v2 = BdatGetU8Direct((const void*)gpPassiveSkillEffectBdat, "val_type", (u8)v1);

    // Scan the character's five learn slots for the first empty cell.
    u8* base = (u8*)CtrlObjectParam_GetCharEntry((u8)chId) + row * 0xc4;
    UI::CPSkillRecord* rec = reinterpret_cast<UI::CPSkillRecord*>(base + 0x3534);
    u8 i, found;
    for (found = 1, i = 1; i <= 5; i++) {
        if (rec->slots[i].word == 0) {
            sprintf(buf, "val%d", (u8)i);
            u8 v3 = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, (const char*)buf, idx);
            if (v3 != 0 && rec->slots[i].word != 0xe && rec->slots[i].word != 0x4b &&
                rec->slots[i].word != 0xa5 && rec->slots[i].word != 0xc8) {
                char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
                LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp04", t12, 0);
                char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
                if (v2 == 1) {
                    sprintf(buf, "%d", (u8)v3);
                } else {
                    sprintf(buf, "%d%s", (u8)v3, t6);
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
        u8 v3 = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, "val6", idx);
        if (v3 != 0) {
            char* t12 = BdatTouchStringCell("MNU_passive", "name", 0x12);
            LayoutSetTextBoxFmtValue(line->mInfo.mpLayout, "txt_exp04", t12, 0);
            char* t6 = BdatTouchStringCell("MNU_passive", "name", 0x6);
            if (v2 == 1) {
                sprintf(buf, "%d", (u8)v3);
            } else {
                sprintf(buf, "%d%s", (u8)v3, t6);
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
    CPassiveSkillLine_refreshSP(reinterpret_cast<UI::CPassiveSkillLine*>(&line->mInfo), (u8)chId);
    CPassiveSkillLine_setCellMessage(reinterpret_cast<UI::CPassiveSkillLine*>(&line->mInfo), 0, row, 0);
}

// +0x28 sub-object update used by the menu-close path (retail CPassiveSkillLine_startClose):
// set the menu state to 6, rebind the +0x8 layout's animation from the +0x14
// transform to the +0xC one, then step the embedded info cursor at +0x120 and
// push 0xff into the +0x3C info region. C linkage so the call reloc from
// CPassiveSkill_close is the plain retail name.
void CPassiveSkillLine_startClose(UI::CPassiveSkillLine* obj) {
    obj->field_E8 = 6;
    obj->field_E9 = 0;
    obj->field_8->UnbindAnimation(obj->field_14);
    obj->field_8->BindAnimation(obj->field_C);
    obj->field_8->SetAnimationEnable(obj->field_C, 1);
    CPassiveSkillCur_bindAnim1(&obj->mInfo);
    CPassiveSkillRegion_syncSlotPanes(&obj->mSlotCur, 0xff);
}

// Menu-close line update (retail CPassiveSkillLine_incCharIdx): when the menu state is
// not the closed marker (15), refresh the +0xF3 countdown byte from the shared byte
// (increment, wrapping to 0 past the fresh value), trigger the info pane animation,
// clear the +0xF5/+0xF6 and +0xFD/+0xFE flags and run the line update steps.
void UI::CPassiveSkillLine::incCharIdx() {
    UI::CPassiveSkillLine* line = this;
    if (line->field_E8 == 0xF) {
        return;
    }
    u8 fresh = code80135FDC_getByte_64077();
    u8 v = (u8)(line->field_F3 + 1);
    line->field_F3 = v;
    if ((s8)v >= (u8)fresh) {
        line->field_F3 = 0;
    }
    CPassiveSkillInit_triggerPane14(reinterpret_cast<UI_PassiveSkillInit*>(&line->mInfo.mInit));
    line->field_F5 = 0;
    line->field_F6 = 0;
    CPassiveSkillLine_refreshNameTex(line);
    CPassiveSkillLine_updateSkillTabs(line);
    line->field_FD = 0;
    line->field_FE = 0;
    CPassiveSkillLine_refreshLearnGrid(line);
    CPassiveSkillLine_updateStatePanes(line);
    playUISound(0xA);
}

// +0x28 sub-object update (retail CPassiveSkillLine_decCharIdx): when the menu state
// is not the closed marker (15), count down the +0xF3 timer byte (refreshing it from
// the shared byte when it wraps below zero), trigger the info pane animation, clear
// the +0xF5/+0xF6 and +0xFD/+0xFE flags and run the line update steps. C linkage so
// the call reloc from the +0x28 thunk is plain.
void CPassiveSkillLine_decCharIdx(UI::CPassiveSkillLine* line) {
    if (line->field_E8 == 0xF) {
        return;
    }
    u8 fresh = code80135FDC_getByte_64077();
    u8 remaining = (u8)(line->field_F3 - 1);
    line->field_F3 = remaining;
    if ((s8)remaining < 0) {
        line->field_F3 = (u8)(fresh - 1);
    }
    (reinterpret_cast<UI_PassiveSkillInit*>(&line->mInfo.mInit)->triggerPane10());
    line->field_F5 = 0;
    line->field_F6 = 0;
    CPassiveSkillLine_refreshNameTex(line);
    CPassiveSkillLine_updateSkillTabs(line);
    line->field_FD = 0;
    line->field_FE = 0;
    CPassiveSkillLine_refreshLearnGrid(line);
    CPassiveSkillLine_updateStatePanes(line);
    playUISound(0xA);
}

// Menu-cursor down (retail CPassiveSkillLine_cursorDown): when the embedded syswin is armed
// and active, move the cursor to the previous slot (wrapping to 1); otherwise
// decrement the state machine's grid/row counters for states 5/0xC/0xF and
// play the UI SFX 1.
void UI::CPassiveSkillLine::cursorDown() {
    UI::CPassiveSkillLine* line = this;
    if (line->mpSysWin != 0 && reinterpret_cast<CSysWin*>(line->mpSysWin)->isOpened() != 0) {
        if (reinterpret_cast<CSysWin*>(line->mpSysWin)->isActive() != 0) {
            u8 v = (u8)(line->field_11D - 1);
            line->field_11D = v;
            if ((s8)v < 0) {
                line->field_11D = 1;
            }
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(reinterpret_cast<nw4r::math::VEC3*>(&pos), reinterpret_cast<CSysWin*>(line->mpSysWin), line->field_11D);
            line->mCur.setRootPaneTranslate(&pos);
            playUISound(1);
        }
        return;
    }
    if (line->field_E8 == 5) {
        u8 v = (u8)(line->field_F6 - 1);
        line->field_F6 = v;
        if ((s8)v < 0) {
            line->field_F6 = 5;
        }
        CPassiveSkillLine_updateStatePanes(line);
    } else if (line->field_E8 == 0xC) {
        u8 v = (u8)(line->field_FE - 1);
        line->field_FE = v;
        if ((s8)v < 0) {
            line->field_FE = 4;
        }
        CPassiveSkillLine_updateStatePanes(line);
    } else if (line->field_E8 == 0xF) {
        u8 v = (u8)(line->field_F8 - 1);
        line->field_F8 = v;
        if ((s8)v < 0) {
            line->field_F8 = 4;
        }
        CPassiveSkillLine_updateStatePanes(line);
    }
    playUISound(1);
}

// Menu-cursor up (retail CPassiveSkillLine_cursorUp): mirror of CPassiveSkillLine_cursorDown with
// incrementing counters; the +0x11D cursor selector wraps to 0 past 1, the
// state-5 counter past 5, and the 0xC/0xF counters past 4.
void CPassiveSkillLine_cursorUp(UI::CPassiveSkillLine* line) {
    if (line->mpSysWin != 0 && reinterpret_cast<CSysWin*>(line->mpSysWin)->isOpened() != 0) {
        if (reinterpret_cast<CSysWin*>(line->mpSysWin)->isActive() != 0) {
            u8 v = (u8)(line->field_11D + 1);
            line->field_11D = v;
            if ((s8)v >= 2) {
                line->field_11D = 0;
            }
            nw4r::math::VEC3 pos;
            CSysWin::getPaneScreenPos(reinterpret_cast<nw4r::math::VEC3*>(&pos), reinterpret_cast<CSysWin*>(line->mpSysWin), line->field_11D);
            line->mCur.setRootPaneTranslate(&pos);
            playUISound(1);
        }
        return;
    }
    if (line->field_E8 == 5) {
        u8 v = (u8)(line->field_F6 + 1);
        line->field_F6 = v;
        if ((s8)v >= 6) {
            line->field_F6 = 0;
        }
        CPassiveSkillLine_updateStatePanes(line);
    } else if (line->field_E8 == 0xC) {
        u8 v = (u8)(line->field_FE + 1);
        line->field_FE = v;
        if ((s8)v >= 5) {
            line->field_FE = 0;
        }
        CPassiveSkillLine_updateStatePanes(line);
    } else if (line->field_E8 == 0xF) {
        u8 v = (u8)(line->field_F8 + 1);
        line->field_F8 = v;
        if ((s8)v >= 5) {
            line->field_F8 = 0;
        }
        CPassiveSkillLine_updateStatePanes(line);
    }
    playUISound(1);
}

// Menu-cursor right / tab-next (retail CPassiveSkillLine_cursorRight): when the embedded
// syswin is armed (non-null and active) the caller already handled the nav,
// so return early; otherwise advance the state machine's tab/row selectors
// for states 5/0xC/0xF and play the UI SFX 1. The state selectors wrap via
// availability flags (+0xF9/+0xFA for state 5, +0xFB/+0xFC for state 0xF,
// and the +0xFD ladder against the +0xF2 count), mirroring the left/right
// menu-tab movement of CPassiveSkillLine_cursorLeft.
void UI::CPassiveSkillLine::cursorRight() {
    UI::CPassiveSkillLine* line = this;
    CSysWin* syswin = line->mpSysWin;
    if (syswin != 0 && reinterpret_cast<CSysWin*>(syswin)->isOpened() != 0) {
        return;
    }
    if (line->field_E8 == 5) {
        switch ((s8)line->field_F5) {
        case 0:
            line->field_F5 = 1;
            break;
        case 1:
            if (line->field_F9 != 0) {
                line->field_F5 = 3;
            } else if (line->field_FA != 0) {
                line->field_F5 = 4;
            } else {
                line->field_F5 = 2;
            }
            break;
        case 2:
            line->field_F5 = 0;
            break;
        case 3:
            if (line->field_FA != 0) {
                line->field_F5 = 4;
            } else {
                line->field_F5 = 2;
            }
            break;
        case 4:
            line->field_F5 = 2;
            break;
        }
        CPassiveSkillLine_updateStatePanes(line);
    } else if (line->field_E8 == 0xC) {
        u8 v = (u8)(line->field_F2 - 1);
        switch ((s8)line->field_FD) {
        case 0:
            if (v > 2) {
                line->field_FD = 2;
            } else if (v > 1) {
                line->field_FD = 1;
            }
            break;
        case 1:
            line->field_FD = 0;
            break;
        case 2:
            if (v > 4) {
                line->field_FD = 4;
            } else if (v > 3) {
                line->field_FD = 3;
            } else {
                line->field_FD = 1;
            }
            break;
        case 3:
            line->field_FD = 1;
            break;
        case 4:
            if (v > 5) {
                line->field_FD = 5;
            } else {
                line->field_FD = 3;
            }
            break;
        case 5:
            line->field_FD = 3;
            break;
        }
        CPassiveSkillLine_updateStatePanes(line);
    } else if (line->field_E8 == 0xF) {
        switch ((s8)line->field_F7) {
        case 0:
            line->field_F7 = 1;
            break;
        case 1:
            if (line->field_FB != 0) {
                line->field_F7 = 3;
            } else if (line->field_FC != 0) {
                line->field_F7 = 4;
            } else {
                line->field_F7 = 2;
            }
            break;
        case 2:
            line->field_F7 = 0;
            break;
        case 3:
            if (line->field_FC != 0) {
                line->field_F7 = 4;
            } else {
                line->field_F7 = 2;
            }
            break;
        case 4:
            line->field_F7 = 2;
            break;
        }
        CPassiveSkillLine_updateStatePanes(line);
    }
    playUISound(1);
}

// Menu-cursor left / tab-prev (retail CPassiveSkillLine_cursorLeft): mirror of
// CPassiveSkillLine_cursorRight with decrementing tab selectors - state 5 moves through the
// +0xF5 selector via the +0xF9/+0xFA flags, state 0xC walks the +0xFD ladder
// down against the +0xF2 count, state 0xF moves the +0xF7 selector via the
// +0xFB/+0xFC flags; the line update tail runs per state and the UI SFX 1
// plays on every path except the syswin-armed early return.
void CPassiveSkillLine_cursorLeft(UI::CPassiveSkillLine* line) {
    CSysWin* syswin = line->mpSysWin;
    if (syswin != 0 && reinterpret_cast<CSysWin*>(syswin)->isOpened() != 0) {
        return;
    }
    if (line->field_E8 == 5) {
        switch ((s8)line->field_F5) {
        case 0:
            line->field_F5 = 2;
            break;
        case 1:
            line->field_F5 = 0;
            break;
        case 2:
            if (line->field_FA != 0) {
                line->field_F5 = 4;
            } else if (line->field_F9 != 0) {
                line->field_F5 = 3;
            } else {
                line->field_F5 = 1;
            }
            break;
        case 3:
            line->field_F5 = 1;
            break;
        case 4:
            if (line->field_F9 != 0) {
                line->field_F5 = 3;
            } else {
                line->field_F5 = 1;
            }
            break;
        }
        CPassiveSkillLine_updateStatePanes(line);
    } else if (line->field_E8 == 0xC) {
        u8 v = (u8)(line->field_F2 - 1);
        switch ((s8)line->field_FD) {
        case 0:
            if (v > 1) {
                line->field_FD = 1;
            }
            break;
        case 1:
            if (v > 3) {
                line->field_FD = 3;
            } else if (v > 2) {
                line->field_FD = 2;
            } else {
                line->field_FD = 0;
            }
            break;
        case 2:
            line->field_FD = 0;
            break;
        case 3:
            if (v > 5) {
                line->field_FD = 5;
            } else if (v > 4) {
                line->field_FD = 4;
            } else {
                line->field_FD = 2;
            }
            break;
        case 4:
            line->field_FD = 2;
            break;
        case 5:
            line->field_FD = 4;
            break;
        }
        CPassiveSkillLine_updateStatePanes(line);
    } else if (line->field_E8 == 0xF) {
        switch ((s8)line->field_F7) {
        case 0:
            line->field_F7 = 2;
            break;
        case 1:
            line->field_F7 = 0;
            break;
        case 2:
            if (line->field_FC != 0) {
                line->field_F7 = 4;
            } else if (line->field_FB != 0) {
                line->field_F7 = 3;
            } else {
                line->field_F7 = 1;
            }
            break;
        case 3:
            line->field_F7 = 1;
            break;
        case 4:
            if (line->field_FB != 0) {
                line->field_F7 = 3;
            } else {
                line->field_F7 = 1;
            }
            break;
        }
        CPassiveSkillLine_updateStatePanes(line);
    }
    playUISound(1);
}

// Menu-close dispatch for the +0x28 line sub-object: when the embedded syswin
// is armed (non-null and active) the caller already handled the close, so
// return early; otherwise pick the state-5 (CPassiveSkillLine_enterState8) or state-0xC
// (CPassiveSkillLine_enterState3) close path and play the shared UI SFX 109 on either.
void CPassiveSkillLine_closeDispatch(UI::CPassiveSkillLine* line) {
    CSysWin* syswin = line->mpSysWin;
    if (syswin != 0 && reinterpret_cast<CSysWin*>(syswin)->isOpened() != 0) {
        return;
    }
    if (line->field_E8 == 5) {
        CPassiveSkillLine_enterState8(line);
        playUISound(0x6d);
    } else if (line->field_E8 == 0xC) {
        CPassiveSkillLine_enterState3(line);
        playUISound(0x6d);
    }
}

// Callees for CPassiveSkillLine_handleInput (definitions later in this TU unless noted).
// C linkage so the call relocs are the plain retail names.
using UI::CPSkillCharState;
using UI::CPSkillSlot;
extern "C" void CPassiveSkillLine_syncEquipState(UI::CPassiveSkillLine* obj);
extern "C" u8 CPassiveSkill_getCellFlag(UI::CPassiveSkillLine* obj);
extern "C" u8 CPassiveSkillLine_isLearned(UI::CPassiveSkillLine* obj);
extern "C" u8 CPassiveSkillLine_isOccupied(UI::CPassiveSkillLine* obj);
extern "C" void CPassiveSkillLine_enterStateD(UI::CPassiveSkillLine* obj);
extern "C" void CPassiveSkillLine_enterStateA(UI::CPassiveSkillLine* obj);
void CPassiveSkillLine_refreshSkillCell(UI::CPassiveSkillLine* obj, int state, int id,
                            int row, int col, int spId);
// Kizuna-chart helpers (defined in CPcKizunagram.cpp) called with the
// character skill charSkills. KizunagramClearChartEntry's trailing argument registers are left
// unset by retail, so only the charSkills pointer is passed.
// (memberized: KizunagramSetActiveSlot -> CPcKizunagramBig::SetActiveSlot; declaration moved into class CPcKizunagramBig)
void SysWinLog_ScanSegmentSlots(u8* obj);

// Main input/update handler for the +0x28 skill-line sub-object (retail
// CPassiveSkillLine_handleInput). When the lazily-attached syswin is armed and active it
// consumes the pending purchase/learn confirmation (field_11D/11E select the
// buy vs learn-all flow), quiets the cursor and advances the window.
// Otherwise it dispatches on the menu state byte (field_E8):
//   5  - SP-total refresh gate,
//   12 - learn-check dispatch (CPassiveSkillLine_isLearned/CD44 -> confirm handler),
//   15 - confirm on the selected grid cell: push the acquisition messages
//        (item-category 0x85/0x84 variants) or mark the skill learned.
void CPassiveSkillLine_handleInput(UI::CPassiveSkillLine* obj) {
    if (obj->mpSysWin != 0 && reinterpret_cast<CSysWin*>(obj->mpSysWin)->isOpened() != 0) {
        if (reinterpret_cast<CSysWin*>(obj->mpSysWin)->isActive() != 0) {
            if ((s8)obj->field_11D == 0) {
                CPassiveSkillLine_syncEquipState(obj);
                if (obj->field_11E == 0) {
                    // Buy flow: reload the selected cell and set the learned
                    // marker on the character's secondary record slot.
                    u8 ch = GetCollectedFlagByte(obj->field_F3);
                    u8 f4 = obj->field_F4;
                    CPSkillCharState* charSkills = reinterpret_cast<CPSkillCharState*>(
                        reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(ch))->artsGroups));
                    s8 fe = (s8)obj->field_FE;
                    u8 row = sPassiveSkillCharRows[(ch - 1) * 8 + f4 - 1];
                    ((CPcKizunagramBig*)charSkills)->KizunagramStoreWorkEntry(row, fe + 1, obj->field_F8 + obj->field_F7 * 5 + (f4 - 1) * 0x19 + 1);
                    CPSkillSlot* slot = &charSkills->records2[row].slots[fe + 1];
                    slot->byte14 |= 1;
                    SysWinLog_ScanSegmentSlots((u8*)charSkills);
                    CPassiveSkillLine_enterStateA(obj);
                    playUISound(0x93);
                } else if (obj->field_11E == 1) {
                    // Learn-all flow: walk the grid column entries, find the
                    // field_FD-th non-matching entry, and pay its SP cost.
                    u8 ch = GetCollectedFlagByte(obj->field_F3);
                    CPSkillCharState* charSkills = reinterpret_cast<CPSkillCharState*>(
                        reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(ch))->artsGroups));
                    s8 fe = (s8)obj->field_FE;
                    u8 f2 = obj->field_F2;
                    u32 costLo = 0;
                    u32 freeFlag = 0;
                    u8 j = 0;
                    for (u8 i = 0; i < f2;) {
                        if (obj->field_EA[i] != ch) {
                            if (j == obj->field_FD) {
                                u8 row = sPassiveSkillCharRows[(ch - 1) * 8 + i];
                                CPSkillSlot* slot =
                                    &charSkills->records2[row].slots[fe + 1];
                                costLo = slot->word & 0xFF;
                                freeFlag = (slot->byte14 & 1) == 0;
                                if (freeFlag != 0 && costLo != 0) {
                                    obj->field_11F = 0;
                                    ((CPcKizunagramBig*)charSkills)->KizunagramClearChartEntry(row, fe + 1);
                                    slot->byte14 |= 1;
                                    CPassiveSkillLine_updateSkillTabs(obj);
                                    CPassiveSkillLine_refreshLearnGrid(obj);
                                    costLo = 0;
                                    freeFlag = (slot->byte14 & 1) == 0;
                                    playUISound(0x77);
                                }
                                break;
                            }
                            j++;
                            if (j >= 6) {
                                break;
                            }
                        }
                        i++;
                    }
                    CPassiveSkillLine_refreshSkillCell(
                        reinterpret_cast<UI::CPassiveSkillLine*>(&obj->mInfo),
                        3, ch, costLo, freeFlag, obj->field_FE);
                }
            } else {
                playUISound(6);
            }
            obj->mCur.SetVisible(0);
            reinterpret_cast<CSysWin*>(obj->mpSysWin)->advancePhase3();
        }
        return;
    }
    if (obj->field_E8 == 5) {
        // SP-summary refresh: if the stored total still matches the current
        // one there is nothing to update.
        u8 ch = GetCollectedFlagByte(obj->field_F3);
        CPSkillCharState* charSkills = reinterpret_cast<CPSkillCharState*>(
            reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(ch))->artsGroups));
        if ((s8)obj->field_F5 == (s32)charSkills->costs[5]) {
            playUISound(5);
            return;
        }
        ((CPcKizunagramBig*)charSkills)->SetActiveSlot((s8)obj->field_F5);
        CPassiveSkillLine_updateSkillTabs(obj);
        playUISound(0x12);
        return;
    }
    if (obj->field_E8 == 12) {
        if (CPassiveSkillLine_isLearned(obj) != 0) {
            if (CPassiveSkillLine_isOccupied(obj) != 0) {
                CPassiveSkillLine_confirmAcquire(obj);
                return;
            }
            CPassiveSkillLine_enterStateD(obj);
            playUISound(3);
            return;
        }
        playUISound(5);
        return;
    }
    if (obj->field_E8 != 15) {
        return;
    }
    if (CPassiveSkill_getCellFlag(obj) == 0) {
        playUISound(5);
        return;
    }
    {
        u8 ch = GetCollectedFlagByte(obj->field_F3);
        u8 f4 = obj->field_F4;
        CPSkillCharState* charSkills = reinterpret_cast<CPSkillCharState*>(
            reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(ch))->artsGroups));
        s8 fe = (s8)obj->field_FE;
        u8 skillId = sPassiveSkillCharRows[(ch - 1) * 8 + f4 - 1];
        CPSkillSlot* slot = &charSkills->records2[skillId].slots[fe + 1];
        if (slot->word != 0) {
            // Occupied slot: look up the acquisition message category and
            // either push the confirm dialogs or apply a free/unlearned
            // acquisition directly.
            u8 itemCat = BdatGetU8Direct((const void*)gpPassiveSkillBdat,
                                       "skill", slot->word);
            obj->field_11F = itemCat;
            if (itemCat == 0x85 || itemCat == 0x84) {
                obj->field_E8 = 0x10;
                obj->field_11E = 0;
                char* msgA = BdatTouchStringCell("MNU_passive",
                                           "name",
                                           itemCat == 0x85 ? 0x1a : 0x1b);
                char* msgB = BdatTouchStringCell("MNU_passive",
                                           "name", 0x1c);
                char* msgC = BdatTouchStringCell("MNU_passive",
                                           "name", 0x1d);
                reinterpret_cast<CSysWin*>(obj->mpSysWin)->setKindContent(reinterpret_cast<char*>(msgA), 0);
                reinterpret_cast<CSysWin*>(obj->mpSysWin)->setTwoTextValues(reinterpret_cast<char*>(msgB), reinterpret_cast<char*>(msgC));
                reinterpret_cast<CSysWin*>(static_cast<CSysWin*>(obj->mpSysWin))->applyKind(0);
                reinterpret_cast<CSysWin*>(obj->mpSysWin)->openPhase1();
                obj->mCur.SetVisible(0);
                playUISound(3);
                return;
            }
            obj->field_11F = 0;
            ((CPcKizunagramBig*)charSkills)->KizunagramStoreWorkEntry(skillId, fe + 1, obj->field_F8 + obj->field_F7 * 5 + (f4 - 1) * 0x19 + 1);
            CPSkillSlot* slot2 = &charSkills->records2[skillId].slots[fe + 1];
            slot2->byte14 |= 1;
            SysWinLog_ScanSegmentSlots((u8*)charSkills);
            CPassiveSkillLine_enterStateA(obj);
            playUISound(0x93);
            return;
        }
        // Empty slot: acquire without the message flow.
        obj->field_11F = 0;
        ((CPcKizunagramBig*)charSkills)->KizunagramStoreWorkEntry(skillId, fe + 1, obj->field_F8 + obj->field_F7 * 5 + (f4 - 1) * 0x19 + 1);
        slot->byte14 |= 1;
        SysWinLog_ScanSegmentSlots((u8*)charSkills);
        CPassiveSkillLine_enterStateA(obj);
        playUISound(0x93);
    }
    return;
}

// +0x28 sub-object update used by CPassiveSkill_confirm's learned-skill path. Two
// entry conditions: with a lazily-attached syswin present and its +0x34 query nonzero,
// an active window plays the close sound, quiets the embedded cursor and tears the
// syswin down; otherwise a menu in state 15 runs the state-15 helper and plays the
// same sound.
void CPassiveSkillLine_learnedClose(UI::CPassiveSkillLine* line) {
    if (line->mpSysWin != 0 && reinterpret_cast<CSysWin*>(line->mpSysWin)->isOpened() != 0) {
        if (reinterpret_cast<CSysWin*>(line->mpSysWin)->isActive() != 0) {
            playUISound(6);
            line->mCur.SetVisible(0);
            reinterpret_cast<CSysWin*>(line->mpSysWin)->advancePhase3();
        }
    } else {
        if (line->field_E8 == 15) {
            CPassiveSkillLine_enterStateA(line);
            playUISound(6);
        }
    }
}

// Callee declarations (retail names; also declared in CCol6System.hpp /
// CCollepedia.hpp / CPcKizunagram.hpp for their TUs).
u8 CPassiveSkillLine_countSkillId(UI::CPassiveSkillLine* obj, int id);

// Skill-acquisition confirm handler (retail CPassiveSkillLine_confirmAcquire): with the syswin
// present and its +0x34 query clear, requires menu state 12. Scans the grid's
// field_EA category entries for the selected character (field_F3 via
// GetCollectedFlagByte), matches the +0xFD slot against the +0xFE category, and reads
// the learned bit / cost word from the character's learn record (row from
// gpPassiveSkillBdat's table). On a learned entry: set state 16, push three
// messages, open the syswin close sequence and quiet the cursor. Category 133
// vs 132 variants select different message sets. Otherwise: clear the +0x287
// flag, run the state-15 helper, play the sounds and run the update tail.
// Callee declarations (retail names; also declared in CCol6System.hpp /
// CCollepedia.hpp / CPcKizunagram.hpp for their TUs).
u8 CPassiveSkillLine_countSkillId(UI::CPassiveSkillLine* obj, int id);

// Skill-acquisition confirm handler (retail CPassiveSkillLine_confirmAcquire): with the syswin
// present and its +0x34 query clear, requires menu state 12. Scans the grid's
// field_EA category entries for the selected character (field_F3 via
// GetCollectedFlagByte), matches the +0xFD category slot against the +0xFE entry,
// and reads the learned bit / cost from the character's learn record row.
// Learned entries with SP cost: set state 16, push three messages, open the
// syswin close sequence and quiet the cursor (two message-set variants by
// item category 0x85/0x84). Unlearned or free: play a sound, run the state-15
void CPassiveSkillLine_confirmAcquire(void* rawObj) {
    UI::CPassiveSkillLine* obj = static_cast<UI::CPassiveSkillLine*>(rawObj);
    if (obj->mpSysWin != 0) {
        if (reinterpret_cast<CSysWin*>(obj->mpSysWin)->isOpened() != 0) {
            return;
        }
    }
    if (obj->field_E8 != 12) {
        return;
    }
    u8 ch = GetCollectedFlagByte(obj->field_F3);
    u8* learnBase = reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(ch))->artsGroups);
    u8 catIdx = 0;
    for (u8 i7 = 0; i7 < obj->field_F2;) {
        if (obj->field_EA[i7] == ch) {
            i7++;
            continue;
        }
        if ((u8)catIdx != (u8)(s8)obj->field_FD) {
            catIdx++;
            if (catIdx >= 6) {
                break;
            }
            continue;
        }
        u8 row = reinterpret_cast<const u8*>(gpPassiveSkillBdat)[
            (u8)(ch - 1) * 8 + obj->field_EA[i7] - 1];
        u8* entry = learnBase + row * 0xC4 + (((s8)obj->field_FE + 1) << 5);
        u32 cost = *reinterpret_cast<const u32*>(entry + 0x3D4);
        u8 learnedBit = *(entry + 0x3E8) & 1;
        if (learnedBit == 0) {
            playUISound(5);
            return;
        }
        if (cost == 0) {
            playUISound(5);
            return;
        }
        u16 msgId =
            BdatGetU8Direct((const void*)gpPassiveSkillBdat, "skill", cost);
        u8 itemCat = (u8)msgId;
        u8 count = CPassiveSkillLine_countSkillId(obj, 0);
        char* msgA;
        char* msgB;
        char* msgC;
        if (itemCat == 0x85 && count <= 1) {
            obj->field_E8 = 0x10;
            obj->field_11E = 1;
            msgA = BdatTouchStringCell("MNU_passive",
                                 "name", 0x1a);
            msgB = BdatTouchStringCell("MNU_passive",
                                 "name", 0x1c);
            msgC = BdatTouchStringCell("MNU_passive",
                                 "name", 0x1d);
        } else if (itemCat == 0x84 && count <= 1) {
            obj->field_E8 = 0x10;
            msgA = BdatTouchStringCell("MNU_passive",
                                 "name", 0x1b);
            msgB = BdatTouchStringCell("MNU_passive",
                                 "name", 0x1c);
            msgC = BdatTouchStringCell("MNU_passive",
                                 "name", 0x1d);
        } else {
            obj->field_11F = 0;
            break;
        }
        reinterpret_cast<CSysWin*>(obj->mpSysWin)->setKindContent(reinterpret_cast<char*>(msgA), 0);
        reinterpret_cast<CSysWin*>(obj->mpSysWin)->setTwoTextValues(reinterpret_cast<char*>(msgB), reinterpret_cast<char*>(msgC));
        reinterpret_cast<CSysWin*>(static_cast<CSysWin*>(obj->mpSysWin))->applyKind(0);
        reinterpret_cast<CSysWin*>(obj->mpSysWin)->openPhase1();
        obj->mCur.SetVisible(0);
        break;
    }
}
// +0x28 sub-object update used by CPassiveSkill_confirm's fallback path: when the
// lazily-attached CSysWin (mpSysWin) is armed and active, play the open SFX,
// quiet the embedded cursor, and advance the system window.
void CPassiveSkillLine_syswinAdvance(UI::CPassiveSkillLine* obj) {
    if (obj->mpSysWin == 0) {
        return;
    }
    if (reinterpret_cast<CSysWin*>(obj->mpSysWin)->isOpened() == 0) {
        return;
    }
    if (reinterpret_cast<CSysWin*>(obj->mpSysWin)->isActive() == 0) {
        return;
    }
    playUISound(6);
    obj->mCur.SetVisible(0);
    reinterpret_cast<CSysWin*>(obj->mpSysWin)->advancePhase3();
}

void CPassiveSkillLine_maybeEnterState2(UI::CPassiveSkillLine* obj){
    if (obj->mInfo.field_1A != 0) {
        obj->field_E8 = 2;
    }
}

// Menu-open line step (retail CPassiveSkillLine_stepOpenTo5): when the +0xC anim
// transform's frame check succeeds, move the menu to state 5, animate the +0x8 layout
// and swap its bound transform from +0xC to +0x14, run the line-close tail, then find
// two panes by name in the primary layout root, compute the position between them via
// ScalePaneWorldPos and drive the embedded cursor's second layout root pane with it;
// the layout animation always advances and the +0x28 update tail runs. Root-space
// position of `pane` relative to `scale` (by value).
static inline nw4r::math::VEC3 scaledPanePos(nw4r::lyt::Pane* pane, nw4r::lyt::Pane* scale,
                                             nw4r::lyt::Pane* root) {
    nw4r::math::VEC3 pos;
    ScalePaneWorldPos(&pos, pane, scale, root);
    return pos;
}

void CPassiveSkillLine_stepOpenTo5(UI::CPassiveSkillLine* line) {
    if (advanceAnimTransform(line->field_C, 1.0f) != 0) {
        line->field_E8 = 5;
        line->field_E9 = 1;
        line->field_8->Animate(0);
        line->field_8->UnbindAnimation(line->field_C);
        line->field_8->BindAnimation(line->field_14);
        line->field_8->SetAnimationEnable(line->field_14, 1);
        CPassiveSkillLine_updateStatePanes(line);
        nw4r::lyt::Pane* paneA =
            line->field_8->GetRootPane()->FindPaneByName("pic_fcbs_sl00", true);
        nw4r::lyt::Pane* paneB =
            line->field_8->GetRootPane()->FindPaneByName("nul_proportion", true);
        CPassiveSkillCur_setRootPos(&line->mInfo,
                                    scaledPanePos(paneA, paneB, line->field_8->GetRootPane()));
    }
    line->field_8->Animate(0);
    CPassiveSkillLine_refreshGridPositions(line);
}

// +0x28 sub-object update (retail CPassiveSkillLine_stepToState7): when the +0xC anim
// transform's frame check succeeds, set the menu state to 7, animate and
// unbind it; then always animate the +0x8 layout and run the line tail.
// C linkage so the emitted symbol is the plain retail name.
void CPassiveSkillLine_stepToState7(UI::CPassiveSkillLine* obj) {
    if (AnimRewindFrame(obj->field_C, 1.0f) != 0) {
        obj->field_E8 = 7;
        obj->field_8->Animate(0);
        obj->field_8->UnbindAnimation(obj->field_C);
    }
    obj->field_8->Animate(0);
    CPassiveSkillLine_refreshGridPositions(obj);
}

void CPassiveSkillLine_resetToState0(UI::CPassiveSkillLine* obj) {
    if (obj->mInfo.field_19 == 0) {
        return;
    }
    obj->field_E8 = 0;
    obj->field_E9 = 1;
}

// Skill-menu update (retail CPassiveSkillLine_stepState8): while the embedded info's frame
// float still matches the closing marker, run the line-close tail and push
// 0xff into the +0x3C info region; when the +0x10 anim transform's frame
// check succeeds and the embedded info's active flag is set, animate and
// unbind the +0x8 layout's transform, then run the state-9 line step; the
// layout animation always advances and the update tail runs.
void CPassiveSkillLine_stepState8(UI::CPassiveSkillLine* line) {
    f32 frame = line->mInfo.field_1C;
    if (4.0f == frame) {
        CPassiveSkillLine_updateStatePanes(line);
        CPassiveSkillRegion_syncSlotPanes(&line->mSlotCur, 0xff);
    }
    if (advanceAnimTransform(line->field_10, 1.0f) != 0) {
        if (line->mInfo.field_19 != 0) {
            line->field_8->Animate(0);
            line->field_8->UnbindAnimation(line->field_10);
            CPassiveSkillLine_enterState9(line);
        }
    }
    line->field_8->Animate(0);
    CPassiveSkillLine_refreshGridAlpha(line);
}

// +0x28 sub-object update (retail CPassiveSkillLine_stepState6): state-machine case 6.
// Retail keeps a second copy of the CPassiveSkillLine_stepStateC body: when the +0x1C anim
// transform's frame check succeeds and the embedded info's active flag is
// set, move the menu to state 0xC, animate and unbind the +0x18 layout's
// transform, then run the line update tail. C linkage so the emitted symbol
// is the plain retail name.
void CPassiveSkillLine_stepState6(UI::CPassiveSkillLine* obj) {
    if (advanceAnimTransform(obj->field_1C, 1.0f) != 0) {
        if (obj->mInfo.field_19 != 0) {
            obj->field_E8 = 0xC;
            obj->field_E9 = 1;
            obj->field_18->Animate(0);
            obj->field_18->UnbindAnimation(obj->field_1C);
            CPassiveSkillLine_updateStatePanes(obj);
        }
    }
}

// +0x28 sub-object update (retail CPassiveSkillLine_stepState4): while the embedded info's
// frame float still matches the closing marker, quiet the line and push 0xff
// into the +0x3C info region; when the +0x1C anim transform's frame check
// succeeds and the info's active flag is set, animate/unbind and run the
// skill-menu state step. C linkage so the emitted symbol is the plain retail
// name.
void CPassiveSkillLine_stepState4(UI::CPassiveSkillLine* line) {
    f32 frame = line->mInfo.field_1C;
    if (4.0f == frame) {
        CPassiveSkillLine_updateStatePanes(line);
        CPassiveSkillRegion_syncSlotPanes(&line->mSlotCur, 0xff);
    }
    if (AnimRewindFrame(line->field_1C, 1.0f) != 0) {
        if (line->mInfo.field_19 != 0) {
            line->field_18->Animate(0);
            line->field_18->UnbindAnimation(line->field_1C);
            CPassiveSkillLine_enterState4(line);
        }
    }
}

// +0x28 sub-object update (retail CPassiveSkillLine_stepState3): when the +0x10 anim
// transform's frame check succeeds and the embedded info's active flag is
// set, move the menu to state 5, animate the +0x8 layout, unbind the +0x10
// transform, bind/enable the +0x14 one, then run the line-close tail; the
// layout animation always advances and the update tail runs.
void CPassiveSkillLine_stepState3(UI::CPassiveSkillLine* line) {
    if (AnimRewindFrame(line->field_10, 1.0f) != 0 && line->mInfo.field_19 != 0) {
        line->field_E8 = 5;
        line->field_E9 = 1;
        line->field_8->Animate(0);
        line->field_8->UnbindAnimation(line->field_10);
        line->field_8->BindAnimation(line->field_14);
        line->field_8->SetAnimationEnable(line->field_14, 1);
        CPassiveSkillLine_updateStatePanes(line);
    }
    line->field_8->Animate(0);
    CPassiveSkillLine_refreshGridAlpha(line);
}

// Skill-menu update (retail CPassiveSkillLine_stepState14): while the embedded info's frame
// float sits in the open-window band (>= +0x1C marker and <= +0x20 marker),
// reset the skill grid row/col bytes and run the line close steps; when the
// +0x1C anim transform's frame check succeeds and the embedded info's active
// flag is set, animate and unbind the +0x18 layout's transform, then run the
// state-14 line step.
void CPassiveSkillLine_stepState14(UI::CPassiveSkillLine* line) {
    f32 frame = line->mInfo.field_1C;
    if (frame >= 3.0f && frame <= 5.0f) {
        line->field_F7 = 0;
        line->field_F8 = 0;
        CPassiveSkillLine_updateLearnGrid(line);
        CPassiveSkillLine_updateStatePanes(line);
        CPassiveSkillRegion_syncSlotPanes(&line->mSlotCur, 0xff);
    }
    if (AnimRewindFrame(line->field_1C, 1.0f) != 0) {
        if (line->mInfo.field_19 != 0) {
            line->field_18->Animate(0);
            line->field_18->UnbindAnimation(line->field_1C);
            CPassiveSkillLine_enterState14(line);
        }
    }
}

// +0x28 sub-object update (retail CPassiveSkillLine_stepState9): state-machine case for the
// +0x10 secondary anim transform: when its frame check succeeds and the
// embedded info's active flag is set, move the menu to state 0xF, animate and
// unbind the +0x8 primary layout's transform, then run the line update tail.
// C linkage so the emitted symbol is the plain retail name.
void CPassiveSkillLine_stepState9(UI::CPassiveSkillLine* obj) {
    if (AnimRewindFrame(obj->field_10, 1.0f) != 0) {
        if (obj->mInfo.field_19 != 0) {
            obj->field_E8 = 0xF;
            obj->field_E9 = 1;
            obj->field_8->Animate(0);
            obj->field_8->UnbindAnimation(obj->field_10);
            CPassiveSkillLine_updateStatePanes(obj);
        }
    }
}

// +0x28 sub-object update: while the embedded info's frame float matches the
// closing marker, run the line-close tail and push 0xff into the +0x3C info
// region; when the +0x10 anim transform's frame check succeeds and the
// embedded info's active flag is set, animate the +0x8 layout, bind the
// +0x10 transform, and run the state-0xB line step.
void CPassiveSkillLine_stepStateB(UI::CPassiveSkillLine* line) {
    f32 frame = line->mInfo.field_1C;
    if (4.0f == frame) {
        CPassiveSkillLine_updateStatePanes(line);
        CPassiveSkillRegion_syncSlotPanes(&line->mSlotCur, 0xff);
    }
    if (advanceAnimTransform(line->field_10, 1.0f) != 0) {
        if (line->mInfo.field_19 != 0) {
            line->field_8->Animate(0);
            line->field_8->UnbindAnimation(line->field_10);
            CPassiveSkillLine_enterStateB(line);
        }
    }
}

// +0x28 sub-object update (retail CPassiveSkillLine_stepStateC): when the +0x1C anim
// transform's frame check succeeds and the embedded info's active flag is
// set, move the menu to state 0xC, animate and unbind the +0x18 layout's
// transform, then run the line update tail. C linkage so the emitted symbol
// is the plain retail name.
void CPassiveSkillLine_stepStateC(UI::CPassiveSkillLine* obj) {
    if (advanceAnimTransform(obj->field_1C, 1.0f) != 0) {
        if (obj->mInfo.field_19 != 0) {
            obj->field_E8 = 0xC;
            obj->field_E9 = 1;
            obj->field_18->Animate(0);
            obj->field_18->UnbindAnimation(obj->field_1C);
            CPassiveSkillLine_updateStatePanes(obj);
        }
    }
}

// Menu-close path for the +0x28 line: when the lazily-attached syswin
// (mpSysWin) is active, pick the close state from the +0x11E selector
// byte, mark +0x11D, build the cursor target position from the syswin and
// move the embedded CCur18 cursor there, then quiet the cursor.
void CPassiveSkillLine_closeMoveCur(UI::CPassiveSkillLine* obj) {
    if (obj->mpSysWin != 0 && reinterpret_cast<CSysWin*>(obj->mpSysWin)->isActive() != 0) {
        if (obj->field_11E == 1) {
            obj->field_E8 = 0xC;
        } else {
            obj->field_E8 = 0xF;
        }
        obj->field_11D = 1;
        nw4r::math::VEC3 pos;
        CSysWin::getPaneScreenPos(reinterpret_cast<nw4r::math::VEC3*>(&pos), reinterpret_cast<CSysWin*>(obj->mpSysWin), 1);
        obj->mCur.setRootPaneTranslate(&pos);
        obj->mCur.SetVisible(1);
    }
}

// Menu-close state-5 helper (called by CPassiveSkillLine_closeDispatch). Menu-close
// state-8 helper (called by CPassiveSkillLine_closeDispatch's state-5 dispatch and the
// +0x28 state machine): set the menu state to 8, clear +0xE9, animate the +0x8 layout,
// then unbind the +0x14 transform and bind/enable the +0x10 one; step the embedded
// skill-info cursor at +0x120 and push 0xff into the +0x3C info region.
void CPassiveSkillLine_enterState8(UI::CPassiveSkillLine* obj) {
    obj->field_E8 = 8;
    obj->field_E9 = 0;
    obj->field_8->Animate(0);
    obj->field_8->UnbindAnimation(obj->field_14);
    obj->field_8->BindAnimation(obj->field_10);
    obj->field_8->SetAnimationEnable(obj->field_10, 1);
    CPassiveSkillStep_bindState6(&obj->mInfo);
    CPassiveSkillRegion_syncSlotPanes(&obj->mSlotCur, 0xff);
}

// Skill-menu state step: set the +0xE8 menu-state byte to 4, bind and enable the +0x10
// animation transform on the +0x8 layout, then refresh the skill name text on the
// embedded cursor at +0x120 (layout-compatible with CPassiveSkillCur: Layout* at
// +0x8).
void CPassiveSkillLine_enterState4(UI::CPassiveSkillLine* obj) {
    obj->field_E8 = 4;
    obj->field_8->BindAnimation(obj->field_10);
    obj->field_8->SetAnimationEnable(obj->field_10, 1);
    (obj->mInfo).setNameMsg135();
}

// Skill-menu state step: set the +0xE8 menu-state byte to 3, clear +0xE9, bind/enable
// the +0x1C animation transform on the +0x18 layout, then step the embedded skill-info
// cursor at +0x120 (the embedded CPassiveSkillInfo) and push 0xff into the +0x3C info region
// via CPassiveSkillRegion_syncSlotPanes.
void CPassiveSkillLine_enterState3(UI::CPassiveSkillLine* obj) {
    obj->field_E8 = 3;
    obj->field_E9 = 0;
    obj->field_18->BindAnimation(obj->field_1C);
    obj->field_18->SetAnimationEnable(obj->field_1C, 1);
    CPassiveSkillStep_bindState7(&obj->mInfo);
    CPassiveSkillRegion_syncSlotPanes(&obj->mSlotCur, 0xff);
}

// Line state step: set the +0xE8 menu-state byte to 9, bind and enable the +0x1C
// animation transform on the +0x18 layout, refresh the skill-name pane on the embedded
// cursor at +0x120, then run the line update tail.
void CPassiveSkillLine_enterState9(UI::CPassiveSkillLine* obj) {
    obj->field_E8 = 9;
    obj->field_18->BindAnimation(obj->field_1C);
    obj->field_18->SetAnimationEnable(obj->field_1C, 1);
    CPassiveSkillCur_setNameMsg136(&obj->mInfo);
    CPassiveSkillLine_refreshLearnGrid(obj);
}

// Skill-menu state step: same shape as CPassiveSkillLine_enterState3 but with menu state 0xD.
void CPassiveSkillLine_enterStateD(UI::CPassiveSkillLine* obj) {
    obj->field_E8 = 0xD;
    obj->field_E9 = 0;
    obj->field_18->BindAnimation(obj->field_1C);
    obj->field_18->SetAnimationEnable(obj->field_1C, 1);
    CPassiveSkillStep_bindState7(&obj->mInfo);
    CPassiveSkillRegion_syncSlotPanes(&obj->mSlotCur, 0xff);
}

// Skill-menu state step: set the +0xE8 menu-state byte to 0xB, bind/enable the +0x1C
// animation transform on the +0x18 layout, then run the skill-info update, the
// state-0xB helper and the line update tail.
void CPassiveSkillLine_enterStateB(UI::CPassiveSkillLine* obj) {
    obj->field_E8 = 0xB;
    obj->field_18->BindAnimation(obj->field_1C);
    obj->field_18->SetAnimationEnable(obj->field_1C, 1);
    CPassiveSkillInfo_toggleNamePanes(&obj->mInfo);
    CPassiveSkillLine_updateSkillTabs(obj);
    CPassiveSkillLine_refreshLearnGrid(obj);
}

// Skill-menu state step: set the +0xE8 menu-state byte to 0xA, clear +0xE9,
// bind/enable the +0x10 animation transform on the +0x8 layout, then step the embedded
// skill-info cursor at +0x120 (state-6 step) and push 0xff into the +0x3C info region
// via CPassiveSkillRegion_syncSlotPanes.
void CPassiveSkillLine_enterStateA(UI::CPassiveSkillLine* obj) {
    obj->field_E8 = 0xA;
    obj->field_E9 = 0;
    obj->field_8->BindAnimation(obj->field_10);
    obj->field_8->SetAnimationEnable(obj->field_10, 1);
    CPassiveSkillStep_bindState6(&obj->mInfo);
    CPassiveSkillRegion_syncSlotPanes(&obj->mSlotCur, 0xff);
}

// Skill-menu state step: set the +0xE8 menu-state byte to 14, bind and enable the
// +0x10 animation transform on the +0x8 layout, then run the skill-info update and the
// line update tail.
void CPassiveSkillLine_enterState14(UI::CPassiveSkillLine* obj) {
    obj->field_E8 = 14;
    obj->field_8->BindAnimation(obj->field_10);
    obj->field_8->SetAnimationEnable(obj->field_10, 1);
    CPassiveSkillInfo_toggleNamePanes(&obj->mInfo);
    CPassiveSkillLine_updateLearnGrid(obj);
}

// Line update step (retail CPassiveSkillLine_refreshNameTex): refresh the skill-name
// textures. Walk the +0xF3 counter to its two neighbouring grid slots (clamping at the
// shared byte's bounds), resolve the current character's name texture from the BDAT
// table and attach it to the +0x4bf/+0x4cb primary and +0x4d7 secondary layout panes,
// then update the embedded info's two skill-name panes.
void CPassiveSkillLine_refreshNameTex(UI::CPassiveSkillLine* obj) {
    u8 v = obj->field_F3;
    s8 up = (s8)(v + 1);
    s8 down = (s8)(v - 1);
    if (up >= code80135FDC_getByte_64077()) {
        up = 0;
    }
    if (down < 0) {
        down = (s8)(code80135FDC_getByte_64077() - 1);
    }
    u8 id = GetCollectedFlagByte(v);
    u8 idUp = GetCollectedFlagByte((u8)up);
    u8 idDown = GetCollectedFlagByte((u8)down);
    u16 msgId = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", id);
    char* text = MakeTplNameSysFile(msgId);
    u32 resU = (u32)(reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)
                         ->GetResource(0x74696d67, text, 0));
    if (resU != 0) {
        TPLPalette* res = (TPLPalette*)resU;
        PaneSetTexPaletteByName(obj->field_8, "pic_fc_sl00", res);
        PaneSetTexPaletteByName(obj->field_8, "pic_fc_sl02", res);
        PaneSetTexPaletteByName(obj->field_18, "pic_fc_sl01", res);
    }
    CPassiveSkillInfo_setNameTex(&obj->mInfo, idUp, idDown);
}

// State-0xB line helper (called by CPassiveSkillLine_enterStateB). Skill-grid tab
// update (retail CPassiveSkillLine_updateSkillTabs): show/hide the two skill-row tabs
// and their pane slots, set the row-availability flags from the two BDAT lookups, then
// for each grid cell pick the icon/name textures by the slot category ladder, drive
// the cell layout animation frame from the SP cost ratio, and show the pane matching
// the category.
void CPassiveSkillLine_updateSkillTabs(UI::CPassiveSkillLine* obj) {
    char bufTab[0x20];
    char buf[0x20];
    setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("nul_fc_slpt", true), 0);
    setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("pic_fcbs_sl00", true), 1);
    u8 id = GetCollectedFlagByte(obj->field_F3);
    for (u8 i = 1; i <= 5; i++) {
        sprintf(bufTab, "mf20_skl01_pc%02dcat%02d.tpl", id, i);
        TPLPalette* res = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, bufTab, 0);
        if (res != 0) {
            sprintf(bufTab, "pic_cat%02d", i);
            PaneSetTexPaletteByName(obj->field_8, (const char*)bufTab, (TPLPalette*)res);
        }
    }
    obj->field_F9 = 0;
    obj->field_FA = 0;
    u32 t16 = (u32)((u8)id - 1);
    // Retail indexes the BDAT table words by the entry number (byte-scaled
    // indexed lwz off the sda21 base) instead of passing the table base.
    int idxA = (int)(t16 * 5 + 4);
    int idxB = (int)(id * 5);
    u8 v = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, "flag", (u8)idxA);
    if (CtrlRemote_TouchBitByArg((u8)v + 0x3509) != 0) {
        setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("nul_cat04", true), 1);
        TPLPalette* res = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl00_plbs02.tpl", 0);
        if (res != 0) {
            PaneSetTexPaletteByName(obj->field_8, "pic_bis02", (TPLPalette*)res);
        }
        for (u8 i = 0; i < 5; i++) {
            setPaneVisible(obj->cells[3][i].mpLayout->GetRootPane(), 1);
        }
        obj->field_F9 = 1;
    } else {
        setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("nul_cat04", true), 0);
        TPLPalette* res = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl00_plbs04.tpl", 0);
        if (res != 0) {
            PaneSetTexPaletteByName(obj->field_8, "pic_bis02", (TPLPalette*)res);
        }
        for (u8 i = 0; i < 5; i++) {
            setPaneVisible(obj->cells[3][i].mpLayout->GetRootPane(), 0);
        }
    }
    u8 v2 = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, "flag", (u8)idxB);
    if (CtrlRemote_TouchBitByArg(v2 + 0x3509) != 0) {
        setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("nul_cat05", true), 1);
        TPLPalette* res = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl00_plbs03.tpl", 0);
        if (res != 0) {
            PaneSetTexPaletteByName(obj->field_8, "pic_bis03", (TPLPalette*)res);
        }
        for (u8 i = 0; i < 5; i++) {
            setPaneVisible(obj->cells[4][i].mpLayout->GetRootPane(), 1);
        }
        obj->field_FA = 1;
    } else {
        setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("nul_cat05", true), 0);
        TPLPalette* res = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl00_plbs05.tpl", 0);
        if (res != 0) {
            PaneSetTexPaletteByName(obj->field_8, "pic_bis03", (TPLPalette*)res);
        }
        for (u8 i = 0; i < 5; i++) {
            setPaneVisible(obj->cells[4][i].mpLayout->GetRootPane(), 0);
        }
    }
    cf::CtrlObjectParamEntry* data = reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(id));
    u32 cur = data->field_3DD0;
    UI::CPSkillCharState* charSkills = reinterpret_cast<UI::CPSkillCharState*>(data->artsGroups);
    for (u8 row = 0; row < 5; row++) {
        sprintf(buf, "pic_ef%02d_00", row + 1);
        nw4r::lyt::Pane* paneA = obj->field_8->GetRootPane()->FindPaneByName(buf, true);
        sprintf(buf, "pic_ef%02d_01", row + 1);
        nw4r::lyt::Pane* paneB = obj->field_8->GetRootPane()->FindPaneByName(buf, true);
        setPaneVisible(paneA, row == cur);
        setPaneVisible(paneB, row == cur);
    }
    u32 gridBase = t16 * 25;
    for (u8 row = 0; row < 5; row++) {
        u8 rowP1 = row + 1;
        u32 rowIdxBase = row * 5 + gridBase;
        UI::CPSkillRecord* rec = &charSkills->records[row];
        for (u8 i = 1; i <= 5; i++) {
            int gridIdx = i + rowIdxBase;
            u8 v1 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "shape", (u8)gridIdx);
            u8 v2b = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "target", (u8)gridIdx);
            u8 v3 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "point_PP", (u8)gridIdx);
            u32 word = rec->slots[i].word;
            u16 value = (u16)(v3 * 0x64);
            TPLPalette* res2 = 0;
            if (word == 0) {
                switch (v1) {
                case 1: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_c00.tpl", 0); break;
                case 2: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_c01.tpl", 0); break;
                case 3: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_c02.tpl", 0); break;
                case 4: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_c03.tpl", 0); break;
                case 5: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_c04.tpl", 0); break;
                }
            } else if (v2b == 1) {
                switch (v1) {
                case 1: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a00.tpl", 0); break;
                case 2: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a01.tpl", 0); break;
                case 3: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a02.tpl", 0); break;
                case 4: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a03.tpl", 0); break;
                case 5: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a04.tpl", 0); break;
                }
            } else {
                switch (v1) {
                case 1: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b00.tpl", 0); break;
                case 2: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b01.tpl", 0); break;
                case 3: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b02.tpl", 0); break;
                case 4: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b03.tpl", 0); break;
                case 5: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b04.tpl", 0); break;
                }
            }
            if (res2 != 0) {
                sprintf(buf, "pic_icbs_sl%02d_%02d", rowP1, i);
                PaneSetTexPaletteByName(obj->field_8, (const char*)buf, (TPLPalette*)res2);
            }
            u32 msgId = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", (u8)gridIdx);
            char* text = MakeTplNameSysFile((u16)msgId);
            TPLPalette* res3 = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, text, 0);
            if (res3 != 0) {
                sprintf(buf, "pic_ic_sl%02d_%02d", rowP1, i);
                PaneSetTexPaletteByName(obj->field_8, (const char*)buf, (TPLPalette*)res3);
                GXColorS10 fs0 = PaneMatGetS16QuadByName(obj->field_8, buf, 0);
                GXColorS10 fs1 = fs0;
                GXColorS10 fs2 = PaneMatGetS16QuadByName(obj->field_8, buf, 1);
                GXColorS10 fs3 = fs2;
                // Each branch declares its own colour pair so MWCC gives
                // them distinct stack slots (retail r1+0x20/0x18 vs
                // r1+0x10/0x8).
                if (word == 0) {
                    GXColorS10 c1, c2;
                    GXColorS10* col1 = setGXColorS10(&c1, 0xf0, 0xf0, 0xeb, fs3.a);
                    GXColorS10* col2 = setGXColorS10(&c2, 0xf0, 0xf0, 0xeb, fs1.a);
                    PaneMatSetTevColorsByName(obj->field_8, buf, col2, col1);
                } else {
                    GXColorS10 c1, c2;
                    GXColorS10* col1 = setGXColorS10(&c1, 0x2a, 0x22, 0x18, fs3.a);
                    GXColorS10* col2 = setGXColorS10(&c2, 0x2a, 0x22, 0x18, fs1.a);
                    PaneMatSetTevColorsByName(obj->field_8, buf, col2, col1);
                }
            }
            sprintf(buf, "pic_msk_sl%02d_%02d", rowP1, i);
            setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName(buf, true), 0);
            nw4r::lyt::Layout* cellLayout = obj->cells[row][i - 1].mpLayout;
            nw4r::lyt::AnimTransform* anim = obj->cells[row][i - 1].mpAnimTrans;
            anim->SetFrame(lbl_eu_80668904);
            cellLayout->Animate(0);
            if (word == 0) {
                if (i == 1) {
                    // Retail converts cost/value through the 0x4330-magic
                    // doubles (signed xoris trick for cost, plain u16 for
                    // value) instead of direct int->float casts.
                    s32 cost = charSkills->costs[(u8)row];
                    f32 ratio;
                    if (cost == 0) {
                        ratio = lbl_eu_80668904;
                    } else {
                        ratio = (f32)cost / (f32)value;
                    }
                    anim->SetFrame(((f32)anim->GetFrameSize() - 1.0f) * ratio);
                    cellLayout->Animate(0);
                } else if (rec->slots[i - 1].word != 0) {
                    s32 cost = charSkills->costs[(u8)row];
                    f32 ratio;
                    if (cost == 0) {
                        ratio = lbl_eu_80668904;
                    } else {
                        ratio = (f32)cost / (f32)value;
                    }
                    anim->SetFrame(((f32)anim->GetFrameSize() - 1.0f) * ratio);
                    cellLayout->Animate(0);
                }
            } else {
                anim->SetFrame((f32)anim->GetFrameSize() - 1.0f);
                cellLayout->Animate(0);
            }
            sprintf(buf, "pic_curs_sl%02d_%02d", rowP1, i);
            setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName(buf, true), 0);
            setPaneVisible(cellLayout->GetRootPane()->FindPaneByName("pic_lock00", true), 0);
            setPaneVisible(cellLayout->GetRootPane()->FindPaneByName("pic_lock01", true), 0);
            setPaneVisible(cellLayout->GetRootPane()->FindPaneByName("pic_lock02", true), 0);
            setPaneVisible(cellLayout->GetRootPane()->FindPaneByName("pic_lock03", true), 0);
            setPaneVisible(cellLayout->GetRootPane()->FindPaneByName("pic_lock04", true), 0);
            switch (v1) {
            case 1: setPaneVisible(cellLayout->GetRootPane()->FindPaneByName("pic_lock00", true), 1); break;
            case 2: setPaneVisible(cellLayout->GetRootPane()->FindPaneByName("pic_lock01", true), 1); break;
            case 3: setPaneVisible(cellLayout->GetRootPane()->FindPaneByName("pic_lock02", true), 1); break;
            case 4: setPaneVisible(cellLayout->GetRootPane()->FindPaneByName("pic_lock03", true), 1); break;
            case 5: setPaneVisible(cellLayout->GetRootPane()->FindPaneByName("pic_lock04", true), 1); break;
            }
        }
    }
}

// Skill-learn grid update (retail CPassiveSkillLine_updateLearnGrid): scan the column entries
// for the row marker to select the active skill id, refresh the name texture
// and the five tab slots, set the row-availability flags, then for each grid
// cell attach the category icon/name textures and drive the pane visibility
// from the learned state and the remaining-SP affordability check.
void CPassiveSkillLine_updateLearnGrid(UI::CPassiveSkillLine* obj) {
    setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("nul_fc_slpt", true), 1);
    setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("pic_fcbs_sl00", true), 0);
    // Buffer size/order and statement order matter: MWCC lays the two 0x20
    // scratch buffers at sp+0xa8/sp+0xc8 inside the 0x140 frame, and the
    // entry2 -> catBase -> v -> cnt sequence fixes the r16/r14/r17/r6 alloc.
    char bufB[0x20];
    char bufA[0x20];
    u8 id = GetCollectedFlagByte(obj->field_F3);
    u8 entry2 = id;
    u32 catBase = ((u32)((u8)id - 1) & 0x1F) * 8;
    u8 v = 0;
    u8 cnt = 0;
    for (u8 idx = 0; idx < obj->field_F2; idx++) {
        u8 entry = obj->field_EA[idx];
        if (entry == id) {
            continue;
        }
        if ((u8)cnt == (s8)obj->field_FD) {
            entry2 = entry;
            for (u8 i = 1; i <= 5; i++) {
                if ((u8)i == (s8)obj->field_FE + 1) {
                    sprintf(bufB, "rvs_effect%02d", i);
                    v = BdatGetU8Direct((const void*)gpPassiveSkillIconBdat, (const char*)bufB, catBase + entry);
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
    obj->field_F4 = entry2;
    u32 msgId = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", entry2);
    char* text = MakeTplNameSysFile((u16)msgId);
    TPLPalette* res = (TPLPalette*)(TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource(0x74696d67, text, 0);
    if (res != 0) {
        PaneSetTexPaletteByName(obj->field_8, "pic_fc_pt00", (TPLPalette*)res);
    }
    for (u8 i = 1; i <= 5; i++) {
        sprintf(bufA, "mf20_skl01_pc%02dcat%02d.tpl", entry2, i);
        TPLPalette* res2 = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, bufA, 0);
        if (res2 != 0) {
            sprintf(bufA, "pic_cat%02d", i);
            PaneSetTexPaletteByName(obj->field_8, (const char*)bufA, (TPLPalette*)res2);
        }
    }
    obj->field_FB = 0;
    obj->field_FC = 0;
    u32 t16 = (u32)((u8)entry2 - 1);
    u8 r0 = (u8)(t16 * 5 + 4);
    u8 nextRow = (u8)(entry2 * 5);
    u8 vv = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, "flag", r0);
    if (CtrlRemote_TouchBitByArg((u8)vv + 0x3509) != 0) {
        setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("nul_cat04", true), 1);
        TPLPalette* res3 = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl00_plbs02.tpl", 0);
        if (res3 != 0) {
            PaneSetTexPaletteByName(obj->field_8, "pic_bis02", (TPLPalette*)res3);
        }
        obj->field_FB = 1;
    } else {
        setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("nul_cat04", true), 0);
        TPLPalette* res3 = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl00_plbs04.tpl", 0);
        if (res3 != 0) {
            PaneSetTexPaletteByName(obj->field_8, "pic_bis02", (TPLPalette*)res3);
        }
    }
    u8 vv2 = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, "flag", nextRow);
    if (CtrlRemote_TouchBitByArg(vv2 + 0x3509) != 0) {
        setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("nul_cat05", true), 1);
        TPLPalette* res3 = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl00_plbs03.tpl", 0);
        if (res3 != 0) {
            PaneSetTexPaletteByName(obj->field_8, "pic_bis03", (TPLPalette*)res3);
        }
        obj->field_FC = 1;
    } else {
        setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName("nul_cat05", true), 0);
        TPLPalette* res3 = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl00_plbs05.tpl", 0);
        if (res3 != 0) {
            PaneSetTexPaletteByName(obj->field_8, "pic_bis03", (TPLPalette*)res3);
        }
    }
    UI::CPSkillCharState* charSkills = reinterpret_cast<UI::CPSkillCharState*>(
        reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry((u8)entry2))->artsGroups));
    for (u8 row = 0; row < 5; row++) {
        sprintf(bufB, "pic_ef%02d_00", row + 1);
        nw4r::lyt::Pane* paneA = obj->field_8->GetRootPane()->FindPaneByName(bufB, true);
        sprintf(bufB, "pic_ef%02d_01", row + 1);
        nw4r::lyt::Pane* paneB = obj->field_8->GetRootPane()->FindPaneByName(bufB, true);
        setPaneVisible(paneA, 0);
        setPaneVisible(paneB, 0);
    }
    u32 gridBase = (u32)((u8)entry2 - 1) * 0x19;
    u8 v0 = (u8)v;
    for (u8 row = 0; row < 5; row++) {
        u8 rowP1 = row + 1;
        u32 rowIdxBase = row * 5;
        UI::CPSkillRecord* rec = &charSkills->records[row];
        for (u8 i = 1; i <= 5; i++) {
            u32 gridIdx = (u8)(i + rowIdxBase + gridBase);
            u8 v1 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "shape", gridIdx);
            u8 v2 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "target", gridIdx);
            BdatGetU8Direct((const void*)gpPassiveSkillBdat, "point_PP", gridIdx);
            u32 word = rec->slots[i].word;
            TPLPalette* res2 = 0;
            if (word == 0) {
                switch (v1) {
                case 1: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_c00.tpl", 0); break;
                case 2: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_c01.tpl", 0); break;
                case 3: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_c02.tpl", 0); break;
                case 4: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_c03.tpl", 0); break;
                case 5: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_c04.tpl", 0); break;
                }
            } else if (v2 == 1) {
                switch (v1) {
                case 1: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a00.tpl", 0); break;
                case 2: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a01.tpl", 0); break;
                case 3: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a02.tpl", 0); break;
                case 4: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a03.tpl", 0); break;
                case 5: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a04.tpl", 0); break;
                }
            } else {
                switch (v1) {
                case 1: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b00.tpl", 0); break;
                case 2: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b01.tpl", 0); break;
                case 3: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b02.tpl", 0); break;
                case 4: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b03.tpl", 0); break;
                case 5: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b04.tpl", 0); break;
                }
            }
            if (res2 != 0) {
                sprintf(bufB, "pic_icbs_sl%02d_%02d", rowP1, i);
                PaneSetTexPaletteByName(obj->field_8, (const char*)bufB, (TPLPalette*)res2);
            }
            u32 msgId2 = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", gridIdx);
            char* text2 = MakeTplNameSysFile((u16)msgId2);
            TPLPalette* res3 = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, text2, 0);
            if (res3 != 0) {
                sprintf(bufB, "pic_ic_sl%02d_%02d", rowP1, i);
                PaneSetTexPaletteByName(obj->field_8, (const char*)bufB, (TPLPalette*)res3);
                GXColorS10 fs0 = PaneMatGetS16QuadByName(obj->field_8, bufB, 0);
                GXColorS10 fs1 = fs0;
                GXColorS10 fs2 = PaneMatGetS16QuadByName(obj->field_8, bufB, 1);
                GXColorS10 fs3 = fs2;
                GXColorS10 c1, c2;
                if (word == 0) {
                    GXColorS10* col1 = setGXColorS10(&c1, 0xf0, 0xf0, 0xeb, fs3.a);
                    GXColorS10* col2 = setGXColorS10(&c2, 0xf0, 0xf0, 0xeb, fs1.a);
                    PaneMatSetTevColorsByName(obj->field_8, bufB, col2, col1);
                } else {
                    GXColorS10* col1 = setGXColorS10(&c1, 0x2a, 0x22, 0x18, fs3.a);
                    GXColorS10* col2 = setGXColorS10(&c2, 0x2a, 0x22, 0x18, fs1.a);
                    PaneMatSetTevColorsByName(obj->field_8, bufB, col2, col1);
                }
            }
            sprintf(bufB, "pic_msk_sl%02d_%02d", rowP1, i);
            nw4r::lyt::Pane* pane6 = obj->field_8->GetRootPane()->FindPaneByName(bufB, true);
            setPaneVisible(pane6, (u32)(word == 0));
            TPLPalette* res4 = 0;
            switch (v1) {
            case 1: res4 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_lck00.tpl", 0); break;
            case 2: res4 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_lck01.tpl", 0); break;
            case 3: res4 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_lck02.tpl", 0); break;
            case 4: res4 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_lck03.tpl", 0); break;
            case 5: res4 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_lck04.tpl", 0); break;
            }
            if (res4 != 0) {
                nw4r::lyt::Pane* pane2 = obj->field_8->GetRootPane()->FindPaneByName(bufB, true);
                if (pane2 != 0) {
                    PaneSetTexPaletteByName(obj->field_8, (const char*)bufB, (TPLPalette*)res4);
                    GXColorS10 fs0 = PaneMatGetS16QuadByName(obj->field_8, bufB, 0);
                    GXColorS10 fs1 = fs0;
                    GXColorS10 fs2 = PaneMatGetS16QuadByName(obj->field_8, bufB, 1);
                    GXColorS10 fs3 = fs2;
                    GXColorS10 c1, c2;
                    GXColorS10* col1 = setGXColorS10(&c1, 0, 0, 0, fs3.a);
                    GXColorS10* col2 = setGXColorS10(&c2, 0, 0, 0, fs1.a);
                    PaneMatSetTevColors(pane2, col2, col1);
                    pane2->SetAlpha(0xa0);
                }
            }
            sprintf(bufB, "pic_curs_sl%02d_%02d", rowP1, i);
            nw4r::lyt::Pane* pane3 = obj->field_8->GetRootPane()->FindPaneByName(bufB, true);
            setPaneVisible(pane3, (u32)(v0 == v1));
            u8 id3 = GetCollectedFlagByte(obj->field_F3);
            u8 id2b = obj->field_F4;
            u8* data3 = (u8*)CtrlObjectParam_GetCharEntry(id3);
            u8 rowR = sPassiveSkillCharRows[(u8)id3 * 8 + (u8)id2b - 9];
            u32* cellWords = reinterpret_cast<u32*>(data3 + rowR * 0xc4 + 0x3908);
            u8 found = 0;
            for (u8 i2 = 1; i2 <= 5; i2++) {
                if (cellWords[i2 * 8] == gridIdx) {
                    setPaneVisible(obj->field_8->GetRootPane()->FindPaneByName(bufB, true), 1);
                    found = 1;
                    break;
                }
            }
            obj->field_104[row * 5 + i - 1] = 0;
            if (isPaneVisible(pane3) != 0) {
                sprintf(bufB, "pic_curs_sl%02d_%02d", rowP1, i);
                nw4r::lyt::Pane* pane5 = obj->field_8->GetRootPane()->FindPaneByName(bufB, true);
                if (found != 0) {
                    TPLPalette* res5 = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl00_curs03.tpl", 0);
                    if (res5 != 0) {
                        PaneSetTexPalette(pane5, (TPLPalette*)(reinterpret_cast<u32>(res5)));
                        GXColorS10 c1, c2;
                        GXColorS10* col1 = setGXColorS10(&c1, 0xff, 0xff, 0xfa, 0xff);
                        GXColorS10* col2 = setGXColorS10(&c2, 0x48, 0x3a, 0x21, 0);
                        PaneMatSetTevColors(pane5, col2, col1);
                    }
                } else {
                    u32 sum = 0;
                    for (u8 row2 = 0; row2 < 6; row2++) {
                        UI::CPSkillRecord* rec2 = &charSkills->records2[row2];
                        for (u8 i2 = 1; i2 <= 5; i2++) {
                            if (rec2->slots[i2].word != 0) {
                                sum += BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", rec2->slots[i2].word);
                            }
                        }
                    }
                    u8 id3b = GetCollectedFlagByte(obj->field_F3);
                    u8 rowR2 = sPassiveSkillCharRows[(u8)id3b * 8 + (u8)obj->field_F4 - 9];
                    UI::CPSkillRecord* rec3 = &charSkills->records2[rowR2];
                    if (rec3->slots[(s8)obj->field_FE + 1].word != 0) {
                        sum -= BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", rec3->slots[(s8)obj->field_FE + 1].word);
                    }
                    s32 remaining = (s32)charSkills->totalSP - (s32)sum;
                    u8 costIdx = (u8)(((u32)(u8)obj->field_F4 - 1) * 0x19 + rowIdxBase + i);
                    u32 costId = BdatGetU16Direct(gpPassiveSkillBdat, "point_SP", costIdx);
                    sprintf(bufB, "pic_msk_sl%02d_%02d", rowP1, i);
                    if (remaining >= (s32)(u16)(u16)costId) {
                        nw4r::lyt::Pane* pane6b = obj->field_8->GetRootPane()->FindPaneByName(bufB, true);
                        if (isPaneVisible(pane6b) == 0) {
                            TPLPalette* res6 = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl00_curs01.tpl", 0);
                            if (res6 != 0) {
                                PaneSetTexPalette(pane6b, (TPLPalette*)(reinterpret_cast<u32>(res6)));
                                GXColorS10 c1, c2;
                                GXColorS10* col1 = setGXColorS10(&c1, 0xff, 0xff, 0xfa, 0xff);
                                GXColorS10* col2 = setGXColorS10(&c2, 0xff, 0xff, 0xfa, 0);
                                PaneMatSetTevColors(pane6b, col2, col1);
                            }
                            obj->field_104[row * 5 + i - 1] = 1;
                        }
                    } else {
                        TPLPalette* res7 = (TPLPalette*)(TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl00_curs02.tpl", 0);
                        if (res7 != 0) {
                            PaneSetTexPalette(pane5, (TPLPalette*)(reinterpret_cast<u32>(res7)));
                            GXColorS10 c1, c2;
                            GXColorS10* col1 = setGXColorS10(&c1, 0xff, 0xff, 0xfa, 0xff);
                            GXColorS10* col2 = setGXColorS10(&c2, 0xaa, 0x19, 0x19, 0);
                            PaneMatSetTevColors(pane5, col2, col1);
                        }
                    }
                }
            }
        }
    }
}

// Skill-learn grid refresh (retail CPassiveSkillLine_refreshLearnGrid): hide the six slot panes
// of the secondary layout, then for each character-column entry that is not
// the current character, show the slot pane and attach the character
// texture; for each of the 5 skill slots pick the icon/name textures by the
// slot category ladder (unlearned / learned-empty / learned-type1 /
// learned-type2), set the slot colours from the pane animation vectors, and
// finally position the slot pane by the learned-slot count.
void CPassiveSkillLine_refreshLearnGrid(UI::CPassiveSkillLine* obj) {
    u8 id = GetCollectedFlagByte(obj->field_F3);
    UI::CPSkillCharState* charSkills = reinterpret_cast<UI::CPSkillCharState*>(
        reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry((u8)id))->artsGroups));
    setPaneVisible(obj->field_18->GetRootPane()->FindPaneByName("nul_pt01", true), 0);
    setPaneVisible(obj->field_18->GetRootPane()->FindPaneByName("nul_pt02", true), 0);
    setPaneVisible(obj->field_18->GetRootPane()->FindPaneByName("nul_pt03", true), 0);
    setPaneVisible(obj->field_18->GetRootPane()->FindPaneByName("nul_pt04", true), 0);
    setPaneVisible(obj->field_18->GetRootPane()->FindPaneByName("nul_pt05", true), 0);
    setPaneVisible(obj->field_18->GetRootPane()->FindPaneByName("nul_pt06", true), 0);
    u32 t = id - 1;
    u32 catBase = (t & 0x1F) * 8;
    const u8* table = &sPassiveSkillCharRows[t * 8];
    char buf[0x28];
    u8 slotCount = 0;
    for (u8 idx = 0; idx < obj->field_F2; idx++) {
        u8 entry = obj->field_EA[idx];
        if (entry == id) {
            continue;
        }
        int slot = slotCount + 1;
        sprintf(buf, "nul_pt%02d", slot);
        setPaneVisible(obj->field_18->GetRootPane()->FindPaneByName(buf, true), 1);
        u16 msgId = BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", entry);
        char* text = MakeTplNameSysFile(msgId);
        TPLPalette* res = (TPLPalette*)(TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource(0x74696d67, text, 0);
        if (res != 0) {
            sprintf(buf, "pic_fc_pt%02d", slot);
            PaneSetTexPaletteByName(obj->field_18, (const char*)buf, (TPLPalette*)res);
        }
        u8 row = table[entry - 1];
        UI::CPSkillRecord* rec = &charSkills->records2[row];
        u32 cat = catBase + entry;
        u8 learnedCount = 0;
        for (u8 s = 1; s <= 5; s++) {
            sprintf(buf, "rvs_effect%02d", s);
            u8 v = BdatGetU8Direct((const void*)gpPassiveSkillIconBdat, (const char*)buf, cat);
            UI::CPSkillSlot* slotPtr = &rec->slots[s];
            TPLPalette* res2 = 0;
            TPLPalette* res3;
            if ((slotPtr->byte14 & 1) == 0) {
                switch (v) {
                case 1: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_e00.tpl", 0); break;
                case 2: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_e01.tpl", 0); break;
                case 3: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_e02.tpl", 0); break;
                case 4: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_e03.tpl", 0); break;
                case 5: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_e04.tpl", 0); break;
                }
                res3 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0);
            } else if (slotPtr->word != 0) {
                u8 v2 = BdatGetU8Direct((const void*)gpPassiveSkillBdat, "target", slotPtr->word);
                if (v2 == 1) {
                    switch (v) {
                    case 1: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a00.tpl", 0); break;
                    case 2: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a01.tpl", 0); break;
                    case 3: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a02.tpl", 0); break;
                    case 4: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a03.tpl", 0); break;
                    case 5: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_a04.tpl", 0); break;
                    }
                } else if (v2 == 2) {
                    switch (v) {
                    case 1: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b00.tpl", 0); break;
                    case 2: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b01.tpl", 0); break;
                    case 3: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b02.tpl", 0); break;
                    case 4: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b03.tpl", 0); break;
                    case 5: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_b04.tpl", 0); break;
                    }
                }
                msgId = BdatGetU16Direct(gpPassiveSkillHelpBdat, "icon", slotPtr->word);
                text = MakeTplNameSysFile(msgId);
                res3 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, text, 0);
            } else {
                switch (v) {
                case 1: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_d00.tpl", 0); break;
                case 2: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_d01.tpl", 0); break;
                case 3: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_d02.tpl", 0); break;
                case 4: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_d03.tpl", 0); break;
                case 5: res2 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf20_skl02_icnbs_d04.tpl", 0); break;
                }
                res3 = (TPLPalette*)reinterpret_cast<nw4r::lyt::ArcResourceAccessor*>(obj->mArg)->GetResource(0x74696d67, "mf00_com00_dmy.tpl", 0);
            }
            if (res2 != 0) {
                sprintf(buf, "pic_icbs_pt%02d_%02d", slot, s);
                PaneSetTexPaletteByName(obj->field_18, (const char*)buf, (TPLPalette*)res2);
            }
            if (res3 != 0) {
                sprintf(buf, "pic_ic_pt%02d_%02d", slot, s);
                PaneSetTexPaletteByName(obj->field_18, (const char*)buf, (TPLPalette*)res3);
                GXColorS10 fs0 = PaneMatGetS16QuadByName(obj->field_18, buf, 0);
                GXColorS10 fs1 = fs0;
                GXColorS10 fs2 = PaneMatGetS16QuadByName(obj->field_18, buf, 1);
                GXColorS10 fs3 = fs2;
                GXColorS10 c1, c2;
                if ((slotPtr->byte14 & 1) == 0) {
                    GXColorS10* col1 = setGXColorS10(&c1, 0xf0, 0xf0, 0xeb, fs3.a);
                    GXColorS10* col2 = setGXColorS10(&c2, 0xf0, 0xf0, 0xeb, fs1.a);
                    PaneMatSetTevColorsByName(obj->field_18, buf, col2, col1);
                } else {
                    GXColorS10* col1 = setGXColorS10(&c1, 0x2a, 0x22, 0x18, fs3.a);
                    GXColorS10* col2 = setGXColorS10(&c2, 0x2a, 0x22, 0x18, fs1.a);
                    PaneMatSetTevColorsByName(obj->field_18, buf, col2, col1);
                }
            }
            if (s > 1 && (slotPtr->byte14 & 1) != 0) {
                learnedCount++;
            }
        }
        sprintf(buf, "pic_line_pt%02d", slot);
        nw4r::lyt::Pane* pane = obj->field_18->GetRootPane()->FindPaneByName(buf, true);
        nw4r::lyt::Size pos = pane->GetSize();
        pos.height = obj->field_100 + 43.0f * learnedCount;
        pane->SetSize(pos);

        slotCount++;
        if (slotCount >= 6) {
            break;
        }
    }
}

// Line update tail (retail CPassiveSkillLine_updateStatePanes); body lives at
// 0x8026C4A4, not yet matched.
void CPassiveSkillLine_updateStatePanes(UI::CPassiveSkillLine* obj) {
    char buf[0x50];

    if (obj->field_E8 <= 5) {
    // States 1..5.
    if ((s8)obj->field_F6 == 0) {
        sprintf(buf, "pic_cat%02d", (s8)obj->field_F5 + 1);
        CPassiveSkillRegion_syncSlotPanes(&obj->mSlotCur, 0);
    } else {
        sprintf(buf, "pic_icbs_sl%02d_%02d", (s8)obj->field_F5 + 1);
        CPassiveSkillRegion_syncSlotPanes(&obj->mSlotCur, 1);
    }
    nw4r::lyt::Pane* paneE =
        obj->field_8->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* paneF = obj->field_8->GetRootPane()->FindPaneByName(
        "nul_proportion", true);
    nw4r::math::VEC3 pos;
    ScalePaneWorldPos(&pos, paneE, paneF, obj->field_8->GetRootPane());
    CBaseCur::SetPaneTranslate(obj->mInfo.mInit.field_4->GetRootPane(), &pos);
    if ((s8)obj->field_F6 != 0) {
        u8 chId = GetCollectedFlagByte((s8)obj->field_F3);
        CPassiveSkillLine_refreshSkillCell(obj, 1, chId, (u8)(chId - 1), (s8)obj->field_F5,
                      0);
        return;
    }
    u8 slotId = GetCollectedFlagByte((s8)obj->field_F3);
    int row5v = (s8)obj->field_F5 - 1;
        u8 v = (u8)(slotId + row5v * 5 + 1);
    char* msg = BdatGetPtrDirect(gpPassiveSkillCharBdat, "name", v);
    LayoutSetTextBoxFmtValue(obj->mInfo.mpLayout, "txt_nm01", msg, 0);
    char* msg2 = BdatGetPtrDirect(gpPassiveSkillCharBdat, "name", v);
    LayoutSetTextBoxFmtValue(obj->mInfo.mpLayout, "txt_exp01", msg2, 0);
    char* msg3 = BdatTouchStringCell("MNU_passive", "name", 0x15);
    LayoutSetTextBoxFmtValue(obj->mInfo.mpLayout, "txt_exp02", msg3, 0);
    LayoutSetTextBoxFmtValue(obj->mInfo.mpLayout, "txt_value03",
                  "", 0);
    u16 cost = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, "skill", v);
    char* msg4 = BdatGetPtrDirect(gpPassiveSkillEffectBdat, "name", cost);
    LayoutSetTextBoxFmtValue(obj->mInfo.mpLayout, "txt_exp03", msg4, 0);
    u16 v100 = BdatGetU8Direct((const void*)gpPassiveSkillEffectBdat, "val_type", cost);
    CtrlObjectParam_GetCharEntry((u8)slotId);
    UI::CPSkillRecord* rec = &reinterpret_cast<UI::CPSkillCharState*>(
        reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry((u8)slotId))->artsGroups))->records[(s8)obj->field_F5];
    for (u8 si = 1; si <= 5; si++) {
        u32 word = rec->slots[si].word;
        if (word != 0) {
            char* msgS = BdatGetPtrDirect(gpPassiveSkillValueBdat, "name", v);
            sprintf(buf, "val%d", (u8)si);
            u16 sp = BdatGetU8Direct((const void*)gpPassiveSkillValueBdat, (const char*)buf, v);
            if (sp != 0 && sp != 0xe && sp != 0x4b && sp != 0xa5 && sp != 0xc8) {
                char* msgA = BdatTouchStringCell("MNU_passive",
                                           "name", 0x12);
                LayoutSetTextBoxFmtValue(obj->mInfo.mpLayout, "txt_exp04",
                              msgA, 0);
                char* msgB = BdatTouchStringCell("MNU_passive",
                                           "name", 6);
                if (cost == 1) {
                    sprintf(buf, "%d", v100);
                } else {
                    sprintf(buf, "%d%s", v100);
                }
                LayoutSetTextBoxText(obj->mInfo.mpLayout, "txt_value04",
                              buf, 0);
            } else {
                LayoutSetTextBoxFmtValue(obj->mInfo.mpLayout, "txt_exp04",
                              "", 0);
                LayoutSetTextBoxFmtValue(obj->mInfo.mpLayout, "txt_value04",
                              "", 0);
            }
            break;
        }
    }
    LayoutSetTextBoxFmtValue(obj->mInfo.mpLayout, "txt_exp05",
                  "", 0);
    LayoutSetTextBoxFmtValue(obj->mInfo.mpLayout, "txt_value05",
                  "", 0);
    CPassiveSkillLine_refreshSP(obj, (u8)slotId);
    CPassiveSkillLine_setCellMessage(obj, 0, (s8)obj->field_F5, 0);
        return;
    }
    if (obj->field_E8 <= 0xC) {
// States 6..0xC: rebuild the +0xFD/+0xFE pane pair and sweep the
// character's field_EA category table.
sprintf(buf, "pic_icbs_pt%02d_%02d", (s8)obj->field_FD + 1,
    (s8)obj->field_FE + 1);
CPassiveSkillRegion_syncSlotPanes(&obj->mSlotCur, 1);
nw4r::lyt::Pane* paneC =
obj->field_8->GetRootPane()->FindPaneByName(buf, true);
nw4r::lyt::Pane* paneD = obj->field_8->GetRootPane()->FindPaneByName(
"nul_proportion", true);
nw4r::math::VEC3 pos;
ScalePaneWorldPos(&pos, paneC, paneD, obj->field_8->GetRootPane());
CBaseCur::SetPaneTranslate(obj->mInfo.mInit.field_4->GetRootPane(), &pos);
u8 ch = GetCollectedFlagByte((s8)obj->field_F3);
CtrlObjectParam_GetCharEntry(ch);
const u8* rowTab = &sPassiveSkillCharRows[(u8)(ch - 1) * 8];
u8 found = 0;
u8 cat = 0;
u8 cost = 0;
for (u8 i2 = 0; i2 < (s8)obj->field_F3; i2++) {
if (obj->field_EA[i2] == ch) {
    continue;
}
if ((s8)obj->field_FD != i2) {
    continue;
}
u8 row = rowTab[obj->field_EA[i2]];
cost = row;
cat = (u8)(obj->field_FE + 1);
UI::CPSkillSlot* rec = &reinterpret_cast<UI::CPSkillCharState*>(
    reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(ch))->artsGroups))->records2[row].slots[1];
u8 flag = rec->byte14;
found = (u8)(((flag & 1) == 0) ? 0 : (u32)((~(u32)(flag & 1) >> 24) & 0xFF));
found = (u8)(rec->byte14 & 1) == 0 ? 0 : found;
break;
}
CPassiveSkillLine_refreshSkillCell(obj, 3, found, ch, cat, cost);
return;
        return;
    }
// States 0xD..0xF: refresh the +0xF7/+0xF8 cell panes.
sprintf(buf, "pic_icbs_sl%02d_%02d", (s8)obj->field_F7 + 1,
        (s8)obj->field_F8 + 1);
CPassiveSkillRegion_syncSlotPanes(&obj->mSlotCur, 1);
nw4r::lyt::Pane* paneA =
    obj->field_8->GetRootPane()->FindPaneByName(buf, true);
nw4r::lyt::Pane* paneB = obj->field_8->GetRootPane()->FindPaneByName(
    "nul_proportion", true);
nw4r::math::VEC3 pos;
ScalePaneWorldPos(&pos, paneA, paneB, obj->field_8->GetRootPane());
    CBaseCur::SetPaneTranslate(obj->mInfo.mInit.field_4->GetRootPane(), &pos);
CPassiveSkillLine_refreshSkillCell(obj, 2, 0, GetCollectedFlagByte((s8)obj->field_F3),
              (s8)obj->field_F7, (s8)obj->field_F8);
        return;
}


// Skill-grid cell flag lookup: the cell byte at +0x104 for the signed row/col cursor
// (row*5 + col).
u8 CPassiveSkill_getCellFlag(UI::CPassiveSkillLine* obj) {
    s32 off = (s8)obj->field_F7 * 5;
    return obj->field_104[off + (s8)obj->field_F8];
}

// Skill-learn check (retail CPassiveSkillLine_isLearned): scan the line's grid column
// entries; for each entry that is not the current skill id, when the slot counter
// reaches the +0xFD row marker, look up the record row in the character skill table
// and test the learned-flag bit at the row's slot (bit 0 of the byte at +0x14 of the
// (fe+1)th 0x20-byte slot of record row+5). Returns 1 on the first learned row, 0 when
// the slot counter exhausts 6 non-matching entries or the grid ends.
u8 CPassiveSkillLine_isLearned(UI::CPassiveSkillLine* obj) {
    u8 id = GetCollectedFlagByte(obj->field_F3);
    UI::CPSkillCharState* charSkills = reinterpret_cast<UI::CPSkillCharState*>(
        reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(id))->artsGroups));
    const u8* table = &sPassiveSkillCharRows[(id - 1) * 8];
    u8 count = obj->field_F2;
    u8 i = 0;
    for (u8 j = 0; j < count; j++) {
        u8 entry = obj->field_EA[j];
        if (entry == id) {
            continue;
        }
        if (i == (s8)obj->field_FD) {
            u8 row = table[entry - 1];
            UI::CPSkillSlot* slot = reinterpret_cast<UI::CPSkillSlot*>(
                reinterpret_cast<u8*>(&charSkills->records2[row]) +
                (u32)((s8)obj->field_FE + 1) * sizeof(UI::CPSkillSlot));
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

// Skill-learn check (retail CPassiveSkillLine_isOccupied): same shape as
// CPassiveSkillLine_isLearned but tests the slot word at +0x0 of the row's slot
// instead of the flag byte's bit 0.
u8 CPassiveSkillLine_isOccupied(UI::CPassiveSkillLine* obj) {
    u8 id = GetCollectedFlagByte(obj->field_F3);
    UI::CPSkillCharState* charSkills = reinterpret_cast<UI::CPSkillCharState*>(
        reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(id))->artsGroups));
    const u8* table = &sPassiveSkillCharRows[(id - 1) * 8];
    u8 count = obj->field_F2;
    u8 i = 0;
    for (u8 j = 0; j < count; j++) {
        u8 entry = obj->field_EA[j];
        if (entry == id) {
            continue;
        }
        if (i == (s8)obj->field_FD) {
            u8 row = table[entry - 1];
            UI::CPSkillSlot* slot = reinterpret_cast<UI::CPSkillSlot*>(
                reinterpret_cast<u8*>(&charSkills->records2[row]) +
                (u32)((s8)obj->field_FE + 1) * sizeof(UI::CPSkillSlot));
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
// CPassiveSkill.hpp keep their own getEntryAt / getCfObjectPc declarations).
// One slot of the CfObjEnumList element array (getEntryAt result): the
// CfObjectMove pointer sits at +0x04.
struct CPSkillEnumListSlot {
    u8 _pad0[0x4];             // +0x00..0x03
    cf::CfObjectMove* move;    // +0x04
};

// cf enum-list helpers used by CPassiveSkillLine_syncEquipState (retail symbols unmangled;
// declared with typed holders in this header only - no co-included header
// re-declares them).
extern "C" void startEnumObjects(void*, u32, u32);
extern "C" CPSkillEnumListSlot* getEntryAt(void*, u32);
namespace cf { class CfObjectPc; }
// getCfObjectPc(cf::CfObjectMove*) is declared by the co-included CTitle.hpp
// with a CHelpBattleObj* view return type, so the real CfObjectPc* form
// cannot be redeclared here; import the retail name directly.
extern "C" cf::CfObjectPc* getCfObjectPc__FPQ22cf12CfObjectMove(cf::CfObjectMove* move);
void CfObjectPc_setupFrame(cf::CfObjectPc* obj, u32 arg);

// Equipment-state sync (retail CPassiveSkillLine_syncEquipState): for each of the five
// category/equipment pairs read from the character data, when the equipped item exists
// and its item category matches the character's +0x11F state marker, clear the
// equipped slot through the per-category setter; then wake the character bdat row, and
// for the first three grid rows rebuild the scene's enemy list from the shared
// scene-name table and clear the first matching CfObjectMove.
void CPassiveSkillLine_syncEquipState(UI::CPassiveSkillLine* obj) {
    u8 charId = GetCollectedFlagByte(obj->field_F3);
    cf::CtrlObjectParamEntry* data =
        reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(charId));
    s16 ids[5];
    ids[0] = data->shortArr[0];
    ids[1] = data->shortArr[1];
    ids[2] = data->shortArr[2];
    ids[3] = data->shortArr[3];
    ids[4] = data->shortArr[4];
    u8 cats[5] = {4, 5, 6, 7, 8};
    for (u8 i = 0; i < 5; i++) {
        s16 v = ids[i];
        if (v == -1) {
            continue;
        }
        int b = cats[i];
        CPSkillItem* item = (CPSkillItem*)CItem_kindPtr(b, v);
        if (item == 0 || item->word == 0) {
            continue;
        }
        u16 cat = BdatGetItemId(item->word >> 20);
        u8 flag = 0;
        u8 result = BdatGetU8Direct((const void*)::cf::CfBdat::spItmEquipListFileData, "arm_type", cat);
        if (obj->field_11F == 0x85) {
            if (result == 3) {
                flag = 1;
            }
        } else if (obj->field_11F == 0x84 && result == 2) {
            flag = 1;
        }
        if (flag != 0) {
            switch (b) {
            case 4:
                CtrlObjectParam_SetEquipSlot0(data, -1);
                break;
            case 5:
                CtrlObjectParam_SetEquipSlot1(data, -1);
                break;
            case 6:
                reinterpret_cast<cf::CtrlObjectParamData*>(data)->setArgType2((void*)-1);
                break;
            case 7:
                reinterpret_cast<cf::CtrlObjectParamData*>(data)->setArgType3((void*)-1);
                break;
            case 8:
                CtrlObjectParam_SetEquipSlot4(data, -1);
                break;
            }
        }
    }
    CtrlObjectParam_SyncParamFromActor(data);
    if ((s8)obj->field_F3 < 3) {
        u32 names[3] = {0x10, 0x100000, 0x200000};
        CfEnumListHolder holder;
        startEnumObjects(holder.get(), names[(s8)obj->field_F3], 0);
        if (holder.get()->mPtrCount >= 1) {
            CPSkillEnumListSlot* slot = getEntryAt(holder.get(), 0);
            cf::CfObjectMove* move = slot->move;
            if (move != 0) {
                cf::CfObjectPc* pc = getCfObjectPc__FPQ22cf12CfObjectMove(move);
                if (pc != 0) {
                    CfObjectPc_setupFrame(pc, 0);
                }
            }
        }
    }
}

// Skill-grid position refresh (retail CPassiveSkillLine_refreshGridPositions): for each of the 25
// skill-grid cells, format the cell pane name into a local buffer, find that
// pane in the primary layout root, compute its translated position via
// AccumPaneWorldPosB, then translate the five name panes of the cell layout to
// that position and advance the cell layout animation.
void CPassiveSkillLine_refreshGridPositions(UI::CPassiveSkillLine* obj) {
    char buf[0x28];
    u8 row;
    u8 col;
    for (row = 0; row < 5; row++) {
        for (col = 0; col < 5; col++) {
            UI::CPSkillGridCell* cell = &obj->cells[row][col];
            sprintf(buf, "pic_icbs_sl%02d_%02d", row + 1, col + 1);
            nw4r::lyt::Pane* pane =
                obj->field_8->GetRootPane()->FindPaneByName(buf, true);
            nw4r::math::VEC3 pos;
            AccumPaneWorldPosB(&pos, pane);
            CBaseCur::SetPaneTranslate(
                cell->mpLayout->GetRootPane()->FindPaneByName(
                    "pic_lock00", true),
                &pos);
            CBaseCur::SetPaneTranslate(
                cell->mpLayout->GetRootPane()->FindPaneByName(
                    "pic_lock01", true),
                &pos);
            CBaseCur::SetPaneTranslate(
                cell->mpLayout->GetRootPane()->FindPaneByName(
                    "pic_lock02", true),
                &pos);
            CBaseCur::SetPaneTranslate(
                cell->mpLayout->GetRootPane()->FindPaneByName(
                    "pic_lock03", true),
                &pos);
            CBaseCur::SetPaneTranslate(
                cell->mpLayout->GetRootPane()->FindPaneByName(
                    "pic_lock04", true),
                &pos);
            cell->mpLayout->Animate(0);
        }
    }
}

// Skill-grid alpha refresh (retail CPassiveSkillLine_refreshGridAlpha): read the alpha byte of a
// named pane in the primary layout root, convert it to a frame fraction
// (u8 -> float via the 2^52 magic double, scaled by the divisor), collapse
// it to a step function at 0, scale and truncate to a byte, then write that
// byte into the five name panes of every skill-grid cell layout and advance
// each cell animation.
void CPassiveSkillLine_refreshGridAlpha(UI::CPassiveSkillLine* obj) {
    u8 v = obj->field_8->GetRootPane()
                ->FindPaneByName("nul_all", true)
                ->GetAlpha();
    // The pane alpha is a byte fraction of 255.
    f32 f = (f32)v / 255.0f;
    if (f > 1.0f) {
        f = 1.0f;

        f = lbl_eu_80668904;
    }
    UI::CPSkillGridCell* cellRow;
    s32 scaled = (s32)(160.0f * f);
    for (u8 row = 0; row < 5; row++) {
        cellRow = &obj->cells[row][0];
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

// Skill-count helper (retail CPassiveSkillLine_countSkillId): count how many slot
// cells in the character skill charSkills's primary (rows 0-4) and secondary (rows 5-10)
// record areas hold the given skill id (a non-zero word with a matching halfword id at
// +4).
u8 CPassiveSkillLine_countSkillId(UI::CPassiveSkillLine* obj, int id) {
    UI::CPSkillCharState* charSkills = reinterpret_cast<UI::CPSkillCharState*>(
        reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(GetCollectedFlagByte(obj->field_F3)))->artsGroups));
    u8 count = 0;
    UI::CPSkillRecord* rec;
    for (u8 row = 0; row < 5; row++) {
        rec = &charSkills->records[row];
        for (u8 slot = 1; slot <= 5; slot++) {
            if (rec->slots[slot].word != 0) {
                u16 cell = rec->slots[slot].id;
                if (cell == id) {
                    count++;
                }
            }
        }
    }
    for (u8 row = 0; row < 6; row++) {
        rec = &charSkills->records2[row];
        for (u8 slot = 1; slot <= 5; slot++) {
            if (rec->slots[slot].word != 0) {
                u16 cell = rec->slots[slot].id;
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
    : field_18(0), field_1C(0), field_20(0), field_24(0), field_25(0), field_26(0),
      field_27(1), mLine(0), mSysWin(0) {}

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
    obj->field_18 = (u32)CDeviceFile::readFile(
        (mtl::ALLOC_HANDLE)mtl::MemManager::getHandleMEM2(), "menu/jp/PassiveSkill.arc",
        (IWorkEvent*)obj, 0, 0);
    obj->field_1C = (u32)CDeviceFile::readCommonArchiveFile(
        (mtl::ALLOC_HANDLE)KyoshinHeap_GetField44(), "common/jp/bdat_menu_psv.bin",
        (IWorkEvent*)obj, 0, 0);

    obj->mSysWin = CSysWin(2);
    obj->mSysWin.loadSystemArc();
    for (u8 i = 1; i <= 0x15; i++) {
        u8 ch = (u8)(i + 0x28);
        u16 v = CtrlRemote_TouchBitByArg(ch);
        u8 b1 = 0;
        u8 b0 = 0;
        FetchRelatePair(&b1, &b0, ch);

        u8* recBase1 = reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(b1))->artsGroups);
        u8 cat1 = 0;
        u32 idx1 = (b1 - 1) * 8;
        u8 row1 = sPassiveSkillCharRows[idx1 + b0 - 1];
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
        {
            u8* rec1 = recBase1 + row1 * 0xC4 + 980;
            for (u32 slot = 1; slot <= cat1; slot++) {
                u8* entry = rec1 + ((slot << 5) & 0x1FE0);
                if ((entry[20] & 1) == 0) {
                    entry[20] |= 1;
                }
            }
        }

        u8* recBase2 = reinterpret_cast<u8*>(reinterpret_cast<cf::CtrlObjectParamEntry*>(CtrlObjectParam_GetCharEntry(b0))->artsGroups);
        u8 cat2 = 0;
        u32 idx2 = (b0 - 1) * 8;
        u8 row2 = sPassiveSkillCharRows[idx2 + b1 - 1];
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
        {
            u8* rec2 = recBase2 + row2 * 0xC4 + 980;
            for (u32 slot = 1; slot <= cat2; slot++) {
                u8* entry = rec2 + ((slot << 5) & 0x1FE0);
                if ((entry[20] & 1) == 0) {
                    entry[20] |= 1;
                }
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
    if (obj->field_24 == 0) {
        return;
    }
    if (obj->field_25 == 0) {
        return;
    }
    switch (obj->field_25) {
    case 1:
        CPassiveSkill_markClosing(obj);
        break;
    case 3:
        CPassiveSkill_markClosed(obj);
        break;
    }
    CPassiveSkillLine_update(&obj->mLine);
}

void UI::CPassiveSkill::draw(nw4r::lyt::DrawInfo* drawInfo) {
    UI::CPassiveSkill* obj = this;
    if (obj->field_24 == 0) {
        return;
    }
    if (obj->field_25 == 0) {
        return;
    }
    // Tail-call the +0x28 sub-object's update, forwarding arg2 (DrawInfo-like).
    return CPassiveSkillLine_draw(&obj->mLine, drawInfo);
}

// Callee declarations (retail plain/mangled names; also declared in
// CArtsInfo.hpp / CCollepedia.hpp / CEquipItemBox.hpp for their TUs).
extern "C" void CtrlObjectParam_SyncParamFromActorEx(void*, u32);
// UI::CPassiveSkill teardown (retail CPassiveSkill_teardown): close the shared bdat
// reader, release the two file handles and the arc resource accessor, tear
// down the embedded line sub-object and syswin, release the mem-region
// object, then clear each character's skill-charSkills pointer (rows 1..8).
void UI::CPassiveSkill::teardown() {
    UI::CPassiveSkill* obj = this;
    CBdat::getEntry(2);
    closeFileHandle((CFileHandle**)&obj->field_18);
    closeFileHandle((CFileHandle**)&obj->field_1C);
    obj->field_24 = 0;
    CPassiveSkillLine_teardown(&obj->mLine);
    reinterpret_cast<CSysWin*>(&obj->mSysWin)->termLayout();
    releaseArcResourceAccessor((nw4r::lyt::ArcResourceAccessor*)obj->field_20);
    obj->field_20 = 0;
    obj->mUnk8.deleteRegion();
    for (u8 i = 1; i <= 8; i++) {
        CtrlObjectParam_SyncParamFromActorEx(CtrlObjectParam_GetCharEntry(i), 1);
    }
}
// Return the +0x26 visibility byte once the +0x1B8 system window is ready.
int UI::CPassiveSkill::getVisibleIfReady() {
    UI::CPassiveSkill* obj = this;
    if (obj->mSysWin.isReady() != 0) {
        return obj->field_26;
    }
    return 0;
}

// Return the +0x27 byte once the +0x28 sub-object reports active.
int UI::CPassiveSkill::getActiveIfBusy() {
    UI::CPassiveSkill* obj = this;
    if (CPassiveSkillLine_isBusy(&obj->mLine) != 0) {
        return obj->field_27;
    }
    return 0;
}

// Flag helper: 1 when the byte at +0x110 is >= 8.
u32 UI::CPassiveSkill::cellAtLeast8() {
    UI::CPassiveSkill* obj = this;
    return (u32)obj->mLine.field_E8 >= 8;
}

// Open the skill menu: lazily attach the +0x1B8 CSysWin sub-object pointer at
// +0x19C, mark visible, then tail-call the +0x28 sub-object's update.
void UI::CPassiveSkill::open() {
    UI::CPassiveSkill* obj = this;
    if (obj->field_25 != 0) {
        return;
    }
    if (obj->mLine.mpSysWin == 0) {
        obj->mLine.mpSysWin = &obj->mSysWin;
    }
    obj->field_25 = 1;
    obj->field_27 = 0;
    (obj->mLine).openRefresh();
}

// Close the skill menu: when the visibility gate is in state 2, bump it to 3,
// clear the +0x27 flag, run the +0x28 sub-object update, and play UI SFX 6.
void UI::CPassiveSkill::close() {
    UI::CPassiveSkill* obj = this;
    if (obj->field_25 == 2) {
        obj->field_25 = 3;
        obj->field_27 = 0;
        CPassiveSkillLine_startClose(&obj->mLine);
        playUISound(6);
    }
}
void UI::CPassiveSkill::confirm() {
    UI::CPassiveSkill* skill = this;
    // Menu-open helper: a learned skill cell (marker 15) updates the +0x28
    // sub-object directly; otherwise the CSysWin window state picks between
    // the two update paths.
    if (skill->mLine.field_E8 == 15) {
        CPassiveSkillLine_learnedClose(&skill->mLine);
    } else if (skill->mSysWin.isOpened() != 0) {
        CPassiveSkillLine_syswinAdvance(&skill->mLine);
    } else {
        CPassiveSkillLine_closeDispatch(&skill->mLine);
    }
}


// this-adjusting thunk: forward to the sub-object at +0x28 (retail `UI_CPassiveSkill_thunk28_68594`).
void UI::CPassiveSkill::thunk28_68594() {
    UI::CPassiveSkill* obj = this; CPassiveSkillLine_handleInput(&obj->mLine); }
void UI::CPassiveSkill::thunk28_67CE0() {
    UI::CPassiveSkill* obj = this; (obj->mLine).cursorDown(); }
void UI::CPassiveSkill::thunk28_67E2C() {
    UI::CPassiveSkill* obj = this; CPassiveSkillLine_cursorUp(&obj->mLine); }
void UI::CPassiveSkill::thunk28_67F88() {
    UI::CPassiveSkill* obj = this; (obj->mLine).cursorRight(); }
void UI::CPassiveSkill::thunk28_68250() {
    UI::CPassiveSkill* obj = this; CPassiveSkillLine_cursorLeft(&obj->mLine); }
void UI::CPassiveSkill::thunk28_67BA0() {
    UI::CPassiveSkill* obj = this; (obj->mLine).incCharIdx(); }
void UI::CPassiveSkill::thunk28_67C44() {
    UI::CPassiveSkill* obj = this; CPassiveSkillLine_decCharIdx(&obj->mLine); }
void UI::CPassiveSkill::thunk28_68518() {
    UI::CPassiveSkill* obj = this; CPassiveSkillLine_closeDispatch(&obj->mLine); }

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
    if (skill->mLine.mInfo.mInit.field_18 != 0) {
        return 0x5f;
    }
    u8 b = code80135FDC_getByte_64077();
    int flag = (int)((u32)(1 - b) >> 31);
    {
        bool off = CtrlRemote_TouchBitByArg(0x3372) == 0;
        if (off ||
            (CtrlRemote_TouchBitByArg(0x3508) != 0 && CtrlRemote_TouchBitByArg(0x20) < 0x38)) {
            u8 cell = skill->mLine.field_E8;
            if (cell == 0xf) {
                return 0x62;
            }
            if (cell >= 8) {
                return flag != 0 ? 0x61 : 0x64;
            }
            return flag != 0 ? 0x60 : 0x63;
        }
        u8 cell = skill->mLine.field_E8;
        if (cell == 0xf) {
            return 0x5c;
        }
        if (cell >= 8) {
            return flag != 0 ? 0x5b : 0x5e;
        }
        return flag != 0 ? 0x5a : 0x5d;
    }
}

void UI::CPassiveSkill::setByte180(u8 val) {
    UI::CPassiveSkill* obj = this; obj->mLine.mInfo.mInit.field_18 = val; }
void UI::CPassiveSkill::thunk28_68C38() {
    UI::CPassiveSkill* obj = this; CPassiveSkillLine_confirmAcquire(&obj->mLine); }
s32 UI::CPassiveSkill::isSyswinOrLearned() {
    UI::CPassiveSkill* obj = this;
    // Once the +0x1B8 CSysWin reports ready the menu is considered open.
    if ((obj)->thunk1b8_CSysWin_getUnk34() != 0) {
        return 1;
    }
    // Otherwise report whether the skill cell at +0x110 holds the "learned" marker (15).
    return (obj->mLine.field_E8 == 15) ? 1 : 0;
}

// This +0x1B8 this-adjusting thunk is a linker symbol in retail (0x8 bytes: load
// the sub-object and tail-branch), so every call must stay a real `bl`;
// -ipa file folds the 1-line body into its callers otherwise.
__declspec(noinline) int UI::CPassiveSkill::thunk1b8_CSysWin_getUnk34() { return this->mSysWin.isOpened(); }  // noinline-ok: order already retail (caller above); header decl attribute dropped; -O4,s unit flag set; -ipa off/on is the only remaining lever and costs CPassiveSkillLine_stepOpenTo5

// Mark the window closing (menu busy) / closed.
void CPassiveSkill_markClosing(UI::CPassiveSkill* obj) {
    if ((s32)CPassiveSkillLine_isBusy(&obj->mLine) != 0) {
        obj->field_25 = 2;
        obj->field_27 = 1;
    }
}

// Mark the window closing (menu busy) / closed.
void CPassiveSkill_markClosed(UI::CPassiveSkill* obj) {
    if ((s32)CPassiveSkillLine_isBusy(&obj->mLine) != 0) {
        obj->field_25 = 0;
        obj->field_27 = 1;
    }
}

// Learn-all-skills init (retail CPassiveSkill_learnAllSkills): when the menu is not
// yet initialised (field_20 set, field_1C clear), mark the open gates and walk grid
// slots 0x29.0x3D, splitting each slot into (character, entry) via FetchRelatePair and
// setting the learned bit of both the character's entry and the entry's character in
// the char-data learn table at +0x393C.
void CPassiveSkill_learnAllSkills(UI::CPassiveSkill* obj) {
    if (obj->field_20 == 0 || obj->field_1C != 0) {
        return;
    }
    obj->field_26 = 1;
    obj->field_24 = 1;
    for (u8 i = 1; i <= 0x15; i++) {
            u8 ch = (u8)(i + 0x28);
            CtrlRemote_TouchBitByArg(ch);
            u8 b1 = 0;
            u8 b0 = 0;
            FetchRelatePair(&b1, &b0, ch);
            u8* data1 = (u8*)CtrlObjectParam_GetCharEntry(b1);
            u32 idx1 = b1 * 8;
            u8 row1 = sPassiveSkillCharRows[idx1 + b0 - 9];
            UI::CPSkillLearnRecord* rec1 = reinterpret_cast<UI::CPSkillLearnRecord*>(
                data1 + row1 * 0xC4);
            if ((rec1->byte393C & 1) == 0) {
                rec1->byte393C |= 1;
            }
            u8* data2 = (u8*)CtrlObjectParam_GetCharEntry(b0);
            u32 idx2 = b0 * 8;
            u8 row2 = sPassiveSkillCharRows[idx2 + b1 - 9];
            UI::CPSkillLearnRecord* rec2 = reinterpret_cast<UI::CPSkillLearnRecord*>(
                data2 + row2 * 0xC4);
            if ((rec2->byte393C & 1) == 0) {
                rec2->byte393C |= 1;
            }
    }
}


// Callee declarations (retail plain/mangled names; also declared in
// CEquipItemBox.hpp / CCollepedia.hpp for their TUs).
class CEventFile;

// UI::CPassiveSkill file-event handler (retail
// OnFileEvent__13CPassiveSkillFP10CEventFile). Two accepted handles:
// - field_18 (skill-data read): rebuild the region, wrap the loaded buffer in
//   an arc accessor, construct a temp line from it, member-copy it into the
//   +0x28 sub-object, run its three fixups, then learn-all init.
// - field_1C (archive read): close the bdat reader and refresh the six
//   per-category BDAT table pointers, then learn-all init.
bool UI::CPassiveSkill::OnFileEvent(CEventFile* ev) {
    u32 handle = (u32)ev->mFileHandle;
    if (field_18 == handle) {
        mUnk8.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x40000,
            "CPassiveSkill", 0);
        Class_8045F858 guard(&mUnk8);
        CFileHandle* fh = (CFileHandle*)field_18;
        u8* buf = (u8*)fh->mData;
        fh->mData = 0;
        mtl::MemManager::setMemInitFlag(false);
        field_20 = (u32)CLibLayout::createArcResourceAccessor();
        ((nw4r::lyt::ArcResourceAccessor*)field_20)->Attach(
            buf, "arc");

        mLine = UI::CPassiveSkillLine((nw4r::lyt::ArcResourceAccessor*)field_20);
        CPassiveSkillLine_rebuildLayouts(reinterpret_cast<UI::CPassiveSkillLine*>(&mLine));
        CPassiveSkill_learnAllSkills(this);
        field_18 = 0;
        mUnk8.validateHeap();
        return 1;
    }

    if (field_1C != handle) {
        return 0;
    }
    {
        CFileHandle* fh2 = (CFileHandle*)field_1C;
        fh2->mData = 0;
        CBdat::setBdatEntry(2, 0);
        Bdat_GetTable_AA34();
        gpPassiveSkillHelpBdat = (BdatFileData*)getFP("MNU_PSskil");
        Bdat_GetTable_AA34();
        gpPassiveSkillCharBdat = (BdatFileData*)getFP("MNU_PSlink");
        Bdat_GetTable_AA34();
        gpPassiveSkillIconBdat = (BdatFileData*)getFP("MNU_PSset");
        Bdat_GetTable_AA34();
        gpPassiveSkillBdat = (BdatFileData*)getFP("BTL_PSVskill");
        Bdat_GetTable_AA34();
        gpPassiveSkillValueBdat = (BdatFileData*)getFP("BTL_PSVlink");
        Bdat_GetTable_AA34();
        gpPassiveSkillEffectBdat = (BdatFileData*)getFP("BTL_PSSlist");
        field_1C = 0;
        CPassiveSkill_learnAllSkills(this);
        return 1;
    }
}

// Retail .sbss block (0x18 bytes) owned by this TU: BDAT file handles filled
// by the on-file-event loader above and read by the skill-pane refreshers.
BdatFileData* gpPassiveSkillHelpBdat;
BdatFileData* gpPassiveSkillCharBdat;
BdatFileData* gpPassiveSkillIconBdat;
BdatFileData* gpPassiveSkillBdat;
BdatFileData* gpPassiveSkillValueBdat;
BdatFileData* gpPassiveSkillEffectBdat;


