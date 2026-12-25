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
 * SetVisible. */
struct UI_PassiveSkillInit {
    UI_PassiveSkillInit(nw4r::lyt::ArcResourceAccessor* accessor);
    ~UI_PassiveSkillInit() {}
    void releaseLayout();
    void initLayout();
    void step();
    void stepLoop();
    void stepOn();
    void startPrev(); // name-guess
    void startNext(); // name-guess

    nw4r::lyt::ArcResourceAccessor* mArcResAcc;         // +0x00
    nw4r::lyt::Layout* mpLayout;                        // +0x04 "mf00_reg00_curs01"
    nw4r::lyt::AnimTransform* mAnimLoop;                // +0x08 "_roop"
    nw4r::lyt::AnimTransform* mAnimOn;                  // +0x0C "_on"
    nw4r::lyt::Pane* mArrowLeft;                        // +0x10 "pic_arrow01_l01", lit for the previous character
    nw4r::lyt::Pane* mArrowRight;                       // +0x14 "pic_arrow01_r01", lit for the next character
    u8 mVisible;                                        // +0x18
    u8 mIdle;                                           // +0x19
    u8 mIsNext;                                         // +0x1A name-guess: which arrow is lit
    u8 mPhase;                                          // +0x1B 0 mAnimLoop, 1 mAnimOn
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
    void startOpenAnim();
    void syncSlotPanes(u8 arg);
    void finishOpenAnim();
    // By value: updateStatePanes copies each ScalePaneWorldPos result into an
    // argument slot before the call (same shape as CItemBoxPage::SetPos).
    void setPos(nw4r::math::VEC3 pos) {
        mpLayout->GetRootPane()->SetTranslate(pos);
    }

    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x04
    nw4r::lyt::Layout* mpLayout;                // +0x08
    nw4r::lyt::AnimTransform* mpAnimTrans0;     // +0x0C
    nw4r::lyt::AnimTransform* mpAnimTrans1;     // +0x10
    u8 mActive;                                 // +0x14
    u8 mVisible;                                // +0x15
    u8 field_16;                                // +0x16
};


// 8-byte skill-grid cell embedded at CPassiveSkillLine+0x20 (the ctor's
// memset 0xC8 zeroes the whole 5x5 grid; CPassiveSkillLine::teardown deletes each
// layout through its virtual dtor). The +0x04 slot holds the cell layout's
// animation transform, whose frame CPassiveSkillLine::updateSkillTabs drives via SetFrame.
struct CPSkillGridCell {
    nw4r::lyt::Layout* mpLayout;        // +0x00
    nw4r::lyt::AnimTransform* mpAnimTrans; // +0x04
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
    void dispatch();
    void bindAnim0();
    void bindAnim1();
    void bindState6();
    void bindState7();
    void setNameMsg136();
    void setRootPos(nw4r::math::VEC3 pos);
    void stepToState2();
    void stepToState3B();
    void stepToState5();
    void stepToState0();
    // Retail callers in CPassiveSkillLine pass &mInfo (addi r3, rX, 0x120).
    void refreshSkillCell(u8 state, u8 id, u8 row, u8 col, u8 spId);
    void refreshSP(int id);
    void setCellMessage(u8 charId, u8 row, u8 slot);
    void linearizeGridSlot(u8 row, u8 col, u8 slot);
    void setSlotNamePanes(u8 index);

    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x04
    nw4r::lyt::Layout* mpLayout;                        // +0x08 "mf20_skl02_inf"
    nw4r::lyt::AnimTransform* mAnimIn;                  // +0x0C "_in"
    nw4r::lyt::AnimTransform* mAnimInfoIn;              // +0x10 "_info_in"
    nw4r::lyt::AnimTransform* mAnimChange;              // +0x14 "_change"
    u8 mState;                                          // +0x18 a State
    u8 mIdle;                                           // +0x19 no animation runs
    u8 mInDone;                                         // +0x1A name-guess: mAnimIn is over, the skill tree can open
    u8 mShowArrows;                                     // +0x1B name-guess: off while a skill to link is chosen
    f32 mChangeFrame;                                   // +0x1C frame of mAnimChange, read by CPassiveSkillLine
    UI_PassiveSkillInit mArrows;                        // +0x20

    enum State {
        PASSIVE_INFO_STATE_IDLE = 0,
        PASSIVE_INFO_STATE_OPEN_START = 1,
        PASSIVE_INFO_STATE_OPEN_ANIM = 2,
        PASSIVE_INFO_STATE_OPENED = 3,
        PASSIVE_INFO_STATE_CLOSE_START = 4,
        PASSIVE_INFO_STATE_CLOSE_ANIM = 5,
        PASSIVE_INFO_STATE_ADVANCE = 6,
        PASSIVE_INFO_STATE_REWIND = 7
    };
};

class CPassiveSkillLine {
public:
    CPassiveSkillLine(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CPassiveSkillLine();
    void incCharIdx();
    void cursorDown();
    void cursorRight();
    void openRefresh();
    void rebuildLayouts();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void teardown();
    u32 isIdle();
    void startClose();
    void decCharIdx();
    void cursorUp();
    void cursorLeft();
    void closeDispatch();
    void handleInput();
    void confirmAcquire();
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
    int isLearned();
    int isOccupied();
    void syncEquipState();
    void refreshGridPositions();
    void refreshGridAlpha();
    u8 countSkillId(int id);
    int canLinkCell(); // name-guess

    nw4r::lyt::ArcResourceAccessor* mArcResAcc;         // +0x004
    nw4r::lyt::Layout* mSelfLayout;                     // +0x008 "mf20_skl00_slf", the character's own tree
    nw4r::lyt::AnimTransform* mSelfAnimIn;              // +0x00C "_in"
    nw4r::lyt::AnimTransform* mSelfAnimFadeOut;         // +0x010 "_fade_out"
    nw4r::lyt::AnimTransform* mSelfAnimLoop;            // +0x014 "_roop"
    nw4r::lyt::Layout* mFriendLayout;                   // +0x018 "mf20_skl01_frnd", the skills of the others
    nw4r::lyt::AnimTransform* mFriendAnimFadeIn;        // +0x01C "_fade_in"
    CPSkillGridCell cells[5][5];         // +0x020..0x0E7 - 5x5 skill grid (zeroed by ctor memset 0xC8)
    u8 mState;                                          // +0x0E8 a State
    u8 mIdle;                                           // +0x0E9 no animation runs
    u8 mFriendIds[0x8];                                 // +0x0EA name-guess: ..0x0F1 characters on the friend page
    u8 mFriendCount;                                    // +0x0F2
    s8 mPartyIndex;                                     // +0x0F3 character shown
    s8 mFriendId;                                       // +0x0F4 name-guess: character whose skill is being linked
    s8 mSelfRow;                                        // +0x0F5
    s8 mSelfSlot;                                       // +0x0F6
    s8 mFriendRow;                                      // +0x0F7
    s8 mFriendSlot;                                     // +0x0F8
    u8 mHasSelfCat04;                                   // +0x0F9 "nul_cat04" is shown
    u8 mHasSelfCat05;                                   // +0x0FA "nul_cat05" is shown
    u8 mHasFriendCat04;                                 // +0x0FB
    u8 mHasFriendCat05;                                 // +0x0FC
    s8 mLinkRow;                                        // +0x0FD name-guess: row on the friend page: which character
    s8 mLinkSlot;                                       // +0x0FE name-guess
    f32 mLineHeight;                                    // +0x100 height of "pic_line_pt01"
    u8 mCanLink[5][5];                                  // +0x104 name-guess: ..0x11C the skill can be linked, by row and slot
    s8 mSysWinChoice;                                   // +0x11D 0 yes, 1 no
    u8 mIsUnlink;                                       // +0x11E name-guess: what the open question is about: 0 link, 1 take off
    u8 mLostArmorSkill;                                 // +0x11F name-guess: armour skill (0x84, 0x85) that goes away with the link
    CPassiveSkillInfo mInfo;             // +0x120 - embedded info panel
    CPassiveSkillCur mSlotCur;           // +0x15C - slot cursor
    CSysWin* mpSysWin;                   // +0x174 - lazily-set pointer to the owner's CSysWin
    CCur18 mCur;                         // +0x178 - embedded CCur18 cursor

    // The states of mState; the friend page starts at SELF_FADE_OUT. The names are name-guess.
    enum State {
        PASSIVE_SKILL_STATE_IDLE = 0,
        PASSIVE_SKILL_STATE_OPEN = 1,
        PASSIVE_SKILL_STATE_OPEN_PENDING = 2,
        PASSIVE_SKILL_STATE_FRIEND_FADE_OUT = 3,
        PASSIVE_SKILL_STATE_SELF_FADE_IN = 4,
        PASSIVE_SKILL_STATE_OPENED = 5,
        PASSIVE_SKILL_STATE_CLOSING = 6,
        PASSIVE_SKILL_STATE_CLOSE_PENDING = 7,
        PASSIVE_SKILL_STATE_SELF_FADE_OUT = 8,
        PASSIVE_SKILL_STATE_FRIEND_FADE_IN = 9,
        PASSIVE_SKILL_STATE_CHOICE_FADE_OUT = 10,
        PASSIVE_SKILL_STATE_FRIEND_RETURN = 11,
        PASSIVE_SKILL_STATE_FRIEND_PAGE = 12,
        PASSIVE_SKILL_STATE_CHOICE_FRIEND_FADE_OUT = 13,
        PASSIVE_SKILL_STATE_CHOICE_FADE_IN = 14,
        PASSIVE_SKILL_STATE_CHOICE = 15,
        PASSIVE_SKILL_STATE_CONFIRM = 16
    };
};

class CPassiveSkill : public IWorkEvent {
public:
    CPassiveSkill();
    virtual ~CPassiveSkill();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void loadSkillData();
    void setArrowsVisible(u8 value);
    void finishOpen();
    void finishClose();
    void learnAllSkills();
    void teardown();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void update();
    int isReady();
    int isIdle();
    u32 isFriendPage(); // name-guess
    void open();
    void close();
    void confirm();
    u8 pickOpenState();
    s32 isSysWinOrChoice(); // name-guess
    void handleInput();
    void cursorUp();
    void cursorLeft();
    void decCharIdx();
    void closeDispatch();
    void incCharIdx();
    void cursorDown();
    void cursorRight();
    void confirmAcquire();
    int isSysWinOpened();

    u8 _pad4[0x4];               // +0x004..0x007
    CLayoutRegion mMemRegion;                           // +0x008 layout objects
    CFileHandle* mArcFile;                              // +0x018 menu/jp/PassiveSkill.arc
    CFileHandle* mBdatFile;                             // +0x01C common/jp/bdat_menu_psv.bin
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;         // +0x020
    u8 mLoaded;                                         // +0x024
    u8 mState;                                          // +0x025 a State
    u8 mReady;                                          // +0x026
    u8 mIdle;                                           // +0x027 no opening or closing animation runs
    CPassiveSkillLine mLine;     // +0x028 - embedded line sub-object (0x190 bytes)
    CSysWin mSysWin;             // +0x1B8 - embedded system window

    // The states of mState. The names are name-guess.
    enum State {
        PASSIVE_MENU_STATE_CLOSED = 0,
        PASSIVE_MENU_STATE_OPENING = 1,
        PASSIVE_MENU_STATE_OPEN = 2,
        PASSIVE_MENU_STATE_CLOSING = 3
    };
};

} // namespace UI

// CPassiveSkillLine_incCharIdx / cursorDown / cursorRight are now UI::CPassiveSkillLine members.


// Layout-release helpers are now class members on CPassiveSkillCur / UI_PassiveSkillInit / CPassiveSkillInfo.

struct UI_PassiveSkillInit;
// Skill-info animation helpers are now UI_PassiveSkillInit / UI::CPassiveSkillInfo members.


// Rows of the "MNU_passive" message table that name the type of a skill (names are guesses).
enum PassiveSkillTypeMsg {
    PASSIVE_MSG_TYPE_OTHER = 0x14,
    PASSIVE_MSG_TYPE_1 = 0x15, // type 1, and the skills of the link slots
};

// Skill-row table (split .rodata) indexed by (id-1)*8 + grid-entry - 1 by
// CPassiveSkillLine::isLearned / CPassiveSkillLine::isOccupied; the byte selects the character-data record
// row (CtrlObjectParam_GetCharEntry result + 0x3534).
extern const u8 sPassiveSkillCharRows[8][8];

#include <stdio.h>


// Cursor draw helper (CCur.cpp; retail symbol unmangled).


// Pane-animation colour fetch (retail symbol unmangled): reads the 4 s16
// animation vector of a named pane (index 0 = base, 1 = alternate).

// RGB-colour builder: declared once with C++ linkage in kyoshin/CTitle.hpp;
// callers include that header instead of carrying a local extern copy.

// Bind a texture resource to a pane (retail symbol unmangled).

// Pane colour setter (retail symbol unmangled): applies the two colours to
// the pane (CItemBoxLine.hpp convention; PaneMatSetTevColorsByName is the layout form).

// Message-table lookup used by CPassiveSkillInfo::setSlotNamePanes (retail symbol unmangled):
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
// CPassiveSkillInfo::setSlotNamePanes; CPassiveSkillLine::refreshLearnGrid reads all three (80664880 name lookup,
// 80664888 slot-category lookup, 8066488C learned-slot lookup).
struct BdatHeader;
extern BdatHeader* gpPassiveSkillBdat;
extern BdatHeader* gpPassiveSkillHelpBdat;
extern BdatHeader* gpPassiveSkillIconBdat;
extern BdatHeader* gpPassiveSkillValueBdat;
extern BdatHeader* gpPassiveSkillCharBdat;
extern BdatHeader* gpPassiveSkillEffectBdat;

// Equipment lookup helpers for CPassiveSkillLine::syncEquipState (retail symbols unmangled;
// same flat declarations as CItemBoxInfo.hpp / CEquipChange.hpp).

namespace cf {
class CfObjectMove;
class CfObjEnumList;
}


