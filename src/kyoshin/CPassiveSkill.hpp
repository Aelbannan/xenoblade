#pragma once

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>
#include "kyoshin/CSysWin.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

/* 0x1C-byte structure initialized by CPassiveSkillInit_init: a caller-provided pointer
 * at +0x0, zeroed words, and byte flags (+0x19 starts at 1). The +0x8/+0xC/
 * +0x10/+0x14 words are pointers: +0x8/+0xC are anim transforms (frames at
 * +0x10 enabled/set by CPassiveSkillInit_stepMode1), and +0x10/+0x14 are panes shown via
 * setPaneVisible. */
struct UI_PassiveSkillInit {
    UI_PassiveSkillInit(nw4r::lyt::ArcResourceAccessor* accessor);
    ~UI_PassiveSkillInit() {}
    void releaseLayout();
    void stepMode0();
    void stepMode1();
    void triggerPane10();

    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x00 - resource accessor
    nw4r::lyt::Layout* field_4;      // +0x04 - layout animated via vtbl 0x38 by CPassiveSkillInit_step
    nw4r::lyt::AnimTransform* field_8; // +0x08 - anim transform enabled/frame-set by CPassiveSkillInit_stepMode1
    nw4r::lyt::AnimTransform* field_C; // +0x0C - anim transform whose frame is set
    nw4r::lyt::Pane* field_10;       // +0x10 - pane toggled by CPassiveSkillInit_triggerPane10
    nw4r::lyt::Pane* field_14;       // +0x14 - pane toggled by CPassiveSkillInit_triggerPane14
    u8 field_18;                     // +0x18
    u8 field_19;                     // +0x19 - active flag (init 1)
    u8 field_1A;                     // +0x1A
    u8 field_1B;                     // +0x1B - mode byte
};

namespace UI {

class CPassiveSkillCur {
public:
    /* 0x18-byte slot cursor (mf00_reg00_curs05 layout). Embedded in
     * CPassiveSkillLine at +0x15C; built by CPassiveSkillCur::initLayout and
     * toggled per slot by CPassiveSkillRegion_syncSlotPanes. */
    CPassiveSkillCur(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CPassiveSkillCur();
    void releaseLayout();
    void initLayout();
    void stepAnim();
    void finishOpenAnim();

    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x04
    nw4r::lyt::Layout* mpLayout;                // +0x08
    nw4r::lyt::AnimTransform* mpAnimTrans0;     // +0x0C
    nw4r::lyt::AnimTransform* mpAnimTrans1;     // +0x10
    u8 mActive;                                 // +0x14
    u8 mVisible;                                // +0x15
    u8 field_16;                                // +0x16
};


// 0x20-byte skill slot in the character skill blob (charData+0x3534): a
// word at +0 (non-zero = occupied), a u16 id at +4 (matched by
// CPassiveSkillLine::countSkillId), and a flag byte at +0x14 whose bit 0 is the learned
// marker checked by CPassiveSkillLine::isLearned.
struct CPSkillSlot {
    u32 word;             // +0x00
    u16 id;               // +0x04
    u8 _pad6[0xE];        // +0x06..0x13
    u8 byte14;            // +0x14
    u8 _pad15[0xB];       // +0x15..0x1F
};

// 0xC4-byte skill record: 6 slots (index 1..5 used) + padding.
struct CPSkillRecord {
    CPSkillSlot slots[6]; // +0x00..0xBF
    u8 _padC0[0x4];       // +0xC0..0xC3
};

// Skill blob at charData+0x3534: 5 primary records then 6 secondary ones
// (the secondary area starts at +0x3D4 = 5 * 0xC4; CPassiveSkillLine::isLearned /
// CPassiveSkillLine::isOccupied index records2 by the table row, CPassiveSkillLine::countSkillId scans both).
struct CPSkillCharState {
    CPSkillRecord records[5];   // +0x00..0x3D3
    CPSkillRecord records2[6];  // +0x3D4..0x86B
    u8 _pad86C[0x18];           // +0x86C..0x883
    u32 totalSP;                // +0x884 - total available SP
    u32 costs[8];               // +0x888 - per-row SP costs
};

// 8-byte skill-grid cell embedded at CPassiveSkillLine+0x20 (the ctor's
// memset 0xC8 zeroes the whole 5x5 grid; CPassiveSkillLine::teardown deletes each
// layout through its virtual dtor). The +0x04 slot holds the cell layout's
// animation transform, whose frame CPassiveSkillLine::updateSkillTabs drives via SetFrame.
struct CPSkillGridCell {
    nw4r::lyt::Layout* mpLayout;        // +0x00
    nw4r::lyt::AnimTransform* mpAnimTrans; // +0x04
};


// Skill-learn record view for CPassiveSkill::learnAllSkills's learn-all loop (records2[row].slots[1].byte14 of
// the CPSkillCharState at charData+0x3534): rows are
// 0xC4 bytes apart starting at charData+0x393C, and bit 0 of the byte at
// +0x393C is the learned marker.
struct CPSkillLearnRecord {
    u8 _pad0[0x393C];    // +0x00..0x393B
    u8 byte393C;         // +0x393C - learned flag (bit 0)
};

class CPassiveSkillInfo {
public:
    /* 0x3C-byte skill-info panel (mf20_skl02_inf layout). Embedded in
     * CPassiveSkillLine at +0x120. The state byte at +0x18 drives
     * CPassiveSkillCur_dispatch's open/close steps; +0x20 is the second
     * (pane-toggle) layout block. */
    CPassiveSkillInfo(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CPassiveSkillInfo();
    void releaseBoth();
    void setNameMsg135();
    void init();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void setNameTex(u8 id1, u8 id2);
    void toggleNamePanes();
    void stepToState3();
    void stepToState3Alt();

    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x04
    nw4r::lyt::Layout* mpLayout;                // +0x08 - main layout
    nw4r::lyt::AnimTransform* mpAnimTrans0;     // +0x0C - "_in"
    nw4r::lyt::AnimTransform* mpAnimTrans1;     // +0x10 - "_info_in"
    nw4r::lyt::AnimTransform* mpAnimTrans2;     // +0x14 - "_change"
    u8 mState;                                  // +0x18 - open/close step state
    u8 field_19;                                // +0x19 - active flag
    u8 field_1A;                                // +0x1A
    u8 field_1B;                                // +0x1B - draw gate flag
    f32 field_1C;                               // +0x1C - frame float
    UI_PassiveSkillInit mInit;                  // +0x20 - second layout block
};

class CPassiveSkillLine {
public:
    CPassiveSkillLine(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CPassiveSkillLine();
    void incCharIdx();
    void cursorDown();
    void cursorRight();
    void openRefresh();
    void refreshSkillCell(int state, int id,
                              int row, int col, int spId);
    void refreshSP(int id);
    void setCellMessage(int charId, int row, int slot);
    void setSlotNamePanes(u8 index);
    void rebuildLayouts();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void teardown();
    u32 isBusy();
    void startClose();
    void decCharIdx();
    void cursorUp();
    void cursorLeft();
    void closeDispatch();
    void handleInput();
    void learnedClose();
    void syswinAdvance();
    void maybeEnterState2();
    void stepOpenTo5();
    void stepToState7();
    void resetToState0();
    void stepState8();
    void stepState6();
    void stepState4();
    void stepState3();
    void stepState14();
    void stepState9();
    void stepStateB();
    void stepStateC();
    void closeMoveCur();
    void enterState8();
    void enterState4();
    void enterState3();
    void enterState9();
    void enterStateD();
    void enterStateB();
    void enterStateA();
    void enterState14();
    void refreshNameTex();
    void updateSkillTabs();
    void updateLearnGrid();
    void refreshLearnGrid();
    void updateStatePanes();
    u8 isLearned();
    u8 isOccupied();
    void syncEquipState();
    void refreshGridPositions();
    void refreshGridAlpha();
    u8 countSkillId(int id);
    void linearizeGridSlot(u8 row, u8 col, u8 slot);
    u8 getCellFlag();

    nw4r::lyt::ArcResourceAccessor* mArg; // +0x004 - resource accessor (set by the ctor)
    nw4r::lyt::Layout* field_8;          // +0x008 - layout driven by CPassiveSkillLine::enterState4
    nw4r::lyt::AnimTransform* field_C;   // +0x00C - anim transform checked by CPassiveSkillLine::stepToState7, bound by CPassiveSkillLine::startClose
    nw4r::lyt::AnimTransform* field_10;  // +0x010 - anim transform bound/enabled by CPassiveSkillLine::enterState4
    nw4r::lyt::AnimTransform* field_14;  // +0x014 - anim transform unbound by CPassiveSkillLine::startClose
    nw4r::lyt::Layout* field_18;         // +0x018 - secondary layout (CPassiveSkillLine::enterState9)
    nw4r::lyt::AnimTransform* field_1C;  // +0x01C - secondary anim transform (CPassiveSkillLine::enterState9)
    CPSkillGridCell cells[5][5];         // +0x020..0x0E7 - 5x5 skill grid (zeroed by ctor memset 0xC8)
    u8 field_E8;                         // +0x0E8 - menu state byte (set to 4 by CPassiveSkillLine::enterState4)
    u8 field_E9;                         // +0x0E9 - menu state byte
    u8 field_EA[0x8];                    // +0x0EA..0x0F1 - grid column skill ids (CPassiveSkillLine::isLearned/CPassiveSkillLine::isOccupied)
    u8 field_F2;                         // +0x0F2 - zeroed by the ctor
    u8 field_F3;                         // +0x0F3 - countdown byte (CPassiveSkillLine::decCharIdx)
    u8 field_F4;                         // +0x0F4 - zeroed by the ctor
    u8 field_F5;                         // +0x0F5 - cleared by CPassiveSkillLine::decCharIdx
    u8 field_F6;                         // +0x0F6 - cleared by CPassiveSkillLine::decCharIdx
    u8 field_F7;                         // +0x0F7 - skill grid row byte (cleared by CPassiveSkillLine::stepState14)
    u8 field_F8;                         // +0x0F8 - skill grid col byte (cleared by CPassiveSkillLine::stepState14)
    u8 field_F9;                         // +0x0F9 - zeroed by the ctor
    u8 field_FA;                         // +0x0FA - zeroed by the ctor
    u8 field_FB;                         // +0x0FB - tab-availability flag (read by CPassiveSkillLine_cursorRight/CPassiveSkillLine::cursorLeft)
    u8 field_FC;                         // +0x0FC - tab-availability flag (read by CPassiveSkillLine_cursorRight/CPassiveSkillLine::cursorLeft)
    u8 field_FD;                         // +0x0FD - cleared by CPassiveSkillLine::decCharIdx
    u8 field_FE;                         // +0x0FE - cleared by CPassiveSkillLine::decCharIdx
    f32 field_100;                       // +0x100 - frame float (0.0f, set by the ctor)
    u8 field_104[0x19];                  // +0x104..0x11C - per-cell affordable/learned flag (row*5+i-1)
    u8 field_11D;                        // +0x11D - set to 1 by CPassiveSkillLine::closeMoveCur
    u8 field_11E;                        // +0x11E - close-mode selector (1 -> state 0xC, else 0xF)
    u8 field_11F;                        // +0x11F - zeroed by the ctor
    CPassiveSkillInfo mInfo;             // +0x120 - embedded info panel
    CPassiveSkillCur mSlotCur;           // +0x15C - slot cursor
    CSysWin* mpSysWin;                   // +0x174 - lazily-set pointer to the owner's CSysWin
    CCur18 mCur;                         // +0x178 - embedded CCur18 cursor
};

class CPassiveSkill : public IWorkEvent {
public:
    CPassiveSkill();
    virtual ~CPassiveSkill();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void loadSkillData();
    void setByte180(u8 value);
    void markClosing();
    void markClosed();
    void learnAllSkills();
    void teardown();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void update();
    int getVisibleIfReady();
    int getActiveIfBusy();
    u32 cellAtLeast8();
    void open();
    void close();
    void confirm();
    u8 pickOpenState();
    s32 isSyswinOrLearned();
    void thunk28_68594();
    void thunk28_67E2C();
    void thunk28_68250();
    void thunk28_67C44();
    void thunk28_68518();
    void thunk28_67BA0();
    void thunk28_67CE0();
    void thunk28_67F88();
    void thunk28_68C38();
    int thunk1b8_CSysWin_getUnk34();

    u8 _pad4[0x4];               // +0x004..0x007
    UnkClass_8045F564 mUnk8;     // +0x008 - embedded mem-region class (0x10 bytes)
    u32 field_18;                // +0x018
    u32 field_1C;                // +0x01C
    u32 field_20;                // +0x020
    u8 field_24;                 // +0x024
    u8 field_25;                 // +0x025
    u8 field_26;                 // +0x026
    u8 field_27;                 // +0x027
    CPassiveSkillLine mLine;     // +0x028 - embedded line sub-object (0x190 bytes)
    CSysWin mSysWin;             // +0x1B8 - embedded system window
};

} // namespace UI

// CPassiveSkillLine_incCharIdx / cursorDown / cursorRight are now UI::CPassiveSkillLine members.
// (line-neutral)
// (line-neutral)


// Layout-release helpers are now class members on CPassiveSkillCur / UI_PassiveSkillInit / CPassiveSkillInfo.
// (line-neutral)
// (line-neutral)
// (line-neutral)

struct UI_PassiveSkillInit;
// Skill-info animation helpers are now UI_PassiveSkillInit / UI::CPassiveSkillInfo members.
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)

// (line-neutral)
// (line-neutral)
// (line-neutral)






// Retail .sdata2 0.0f frame constant (0x80668904). Every TU-local 0.0f pools behind
// the syncSlotPanes name template, while retail has it at +0x04 ahead of the
// template (first-use source unknown), so the uses reference the retail word.
extern const float lbl_eu_80668904;

// CPassiveSkill_* and UI_CPassiveSkill_thunk28_* are now UI::CPassiveSkill members above.
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)

// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)


// C-ABI CSysWin helper (defined in CSysWin.cpp; CSysWinSelect.hpp's copy can't
// be included here because its CScn clashes with harness_catalog.hpp's). The
// retail symbol is unmangled, so the declaration needs C linkage to make the
// call reloc plain `CSysWin_isReady` (same pattern as CItemBoxLine.hpp).


// CSysWin window-state helper (CSysWin.cpp). Retail symbol unmangled.

// CSysWin window-active helper (CSysWin.cpp). Retail symbol unmangled.

// Cursor-position builder for the syswin (CSysWin.cpp, retail symbol
// unmangled); writes a VEC3 that the CCur18 "Move" virtual consumes.

// Cursor quiet helper (CCur.cpp, takes the embedded CCur18 cursor). Retail
// symbol unmangled.

// Cursor per-frame update (CCur.cpp; retail symbol unmangled).

// CSysWin window advance/close helper (CSysWin.cpp). Retail symbol unmangled.

// +0x1B8 sub-object state query (retail UI_CPassiveSkill_thunk1b8_CSysWin_getUnk34).
// Defined as an extern "C" global so call sites emit the plain retail reloc
// name (the C++ member mangling would drift at the reloc gate).
// UI_CPassiveSkill_thunk1b8_CSysWin_getUnk34 is now UI::CPassiveSkill::thunk1b8_CSysWin_getUnk34.

// Skill-row table (split .rodata) indexed by (id-1)*8 + grid-entry - 1 by
// CPassiveSkillLine::isLearned / CPassiveSkillLine::isOccupied; the byte selects the character-data record
// row (CtrlObjectParam_GetCharEntry result + 0x3534).
extern const u8 sPassiveSkillCharRows[0x40];

// C-library vararg formatter (flat retail symbol; same convention as
// CUICfManager.hpp / CArtsInfo.hpp).
extern "C" int sprintf(char* str, const char* fmt, ...);


// Texture-dimension record read by CPassiveSkillInfo::init: the 'timg' texture
// resource's +0x8 chain pointer leads (via +0x0) to a pair of u16 dims.
struct CPSkillTexCoords {
    u16 c0;   // +0x00
    u16 c2;   // +0x02
};

// Chain record at CPSkillTexRes+0x8: its +0x0 gives the coord record above.
struct CPSkillTexChain {
    CPSkillTexCoords* pCoords;   // +0x00
};

// Head of the 'timg' texture resource: the +0x8 pointer is the chain record.
struct CPSkillTexRes {
    u8 _pad0[0x8];            // +0x00..0x07
    CPSkillTexChain* chain;   // +0x08
};

// Cursor draw helper (CCur.cpp; retail symbol unmangled).


// Pane-animation colour fetch (retail symbol unmangled): reads the 4 s16
// animation vector of a named pane (index 0 = base, 1 = alternate).

// RGB-colour builder: declared once with C++ linkage in kyoshin/CTitle.hpp;
// callers include that header instead of carrying a local extern copy.

// Bind a texture resource to a pane (retail symbol unmangled).

// Pane colour setter (retail symbol unmangled): applies the two colours to
// the pane (CItemBoxLine.hpp convention; PaneMatSetTevColorsByName is the layout form).

// setPaneVisible (declared in CQuestWindow_Pane.hpp) sets a pane's visible
// flag; isPaneVisible queries it and is declared once in CTitleAHelp.hpp.

// Message-table lookup used by CPassiveSkillLine::setSlotNamePanes (retail symbol unmangled):
// returns the u16 id for (table, label, category).

// Character-data lookup by id (retail symbol unmangled; also declared in
// CMapSel.hpp / CItemBoxGrid.hpp).
#include "kyoshin/cf/CtrlRemoteApi.hpp"

// Character index splitter used by CPassiveSkill::learnAllSkills (retail symbol unmangled;
// 3-arg form also declared in CPcKizunagram.hpp).

// Shared BDAT character table pointer (.sdata; value resolved at link time).

// Shared arc resource accessor (retail symbol unmangled; also in CPresentWin.hpp).

// Skill grid data tables (.sdata pointers; values resolved at link time).
// gpPassiveSkillBdat is passed as the message table to BdatGetU16Direct by
// CPassiveSkillLine::setSlotNamePanes; CPassiveSkillLine::refreshLearnGrid reads all three (80664880 name lookup,
// 80664888 slot-category lookup, 8066488C learned-slot lookup).
struct BdatFileData;
extern BdatFileData* gpPassiveSkillBdat;
extern BdatFileData* gpPassiveSkillHelpBdat;
extern BdatFileData* gpPassiveSkillIconBdat;
extern BdatFileData* gpPassiveSkillValueBdat;
extern BdatFileData* gpPassiveSkillCharBdat;
extern BdatFileData* gpPassiveSkillEffectBdat;

// +0x28 sub-object update (retail func_80269B68, 0x410 bytes). C linkage so the
// call reloc from CPassiveSkill_open matches retail's plain `CPassiveSkillLine_openRefresh` name
// (MWCC would otherwise mangle the C++ reference to CPassiveSkillLine_openRefresh__FPUc).
// CPassiveSkillLine_openRefresh is now UI::CPassiveSkillLine::openRefresh.

// Equipment lookup helpers for CPassiveSkillLine::syncEquipState (retail symbols unmangled;
// same flat declarations as CItemBoxInfo.hpp / CEquipChange.hpp).
extern "C" void CtrlObjectParam_SetEquipSlot0(void*, int);
extern "C" void CtrlObjectParam_SetEquipSlot1(void*, int);
extern "C" void CtrlObjectParam_SetEquipSlot4(void*, int);
void CtrlObjectParam_SyncParamFromActor(void*);

namespace cf {
class CfObjectMove;
class CfObjEnumList;
}


// First word of a CItem_kindPtr item record: the top 12 bits are the item
// category (CPassiveSkillLine::syncEquipState reads them via BdatGetItemId).
struct CPSkillItem {
    u32 word;    // +0x00
};

