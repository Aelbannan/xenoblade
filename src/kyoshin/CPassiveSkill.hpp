#pragma once

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>
#include "kyoshin/CSysWin.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

// The arrows beside the info window for changing the party member.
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
    bool mIdle;                                         // +0x19
    u8 mIsNext;                                         // +0x1A name-guess: which arrow is lit
    u8 mPhase;                                          // +0x1B 0 mAnimLoop, 1 mAnimOn
};

namespace UI {

class CPassiveSkillCur {
public:
    // Cursor of the skill page, with one frame for link slots and one for skills.
    CPassiveSkillCur(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CPassiveSkillCur();
    void releaseLayout();
    void initLayout();
    void stepAnim();
    void startOpenAnim();
    void syncSlotPanes(u8 frame);
    void finishOpenAnim();
    // By value: the caller hands over a copy.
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

// A cell of the 5x5 skill tree.
struct CPSkillGridCell {
    nw4r::lyt::Layout* mpLayout;        // +0x00
    nw4r::lyt::AnimTransform* mpAnimTrans; // +0x04
};

class CPassiveSkillInfo {
public:
    // Info window of the menu: skill name, description, points and values.
    CPassiveSkillInfo(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CPassiveSkillInfo();
    void releaseBoth();
    void setSelfHint();
    void init();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void setNameTex(u8 nextId, u8 prevId);
    void toggleNamePanes();
    void stepAdvance();
    void stepRewind();
    void dispatch();
    void bindAnim0();
    void bindAnim1();
    void startAdvance();
    void startRewind();
    void setFriendHint();
    void setRootPos(nw4r::math::VEC3 pos);
    void stepOpenStart();
    void stepOpenAnim();
    void stepCloseStart();
    void stepCloseAnim();
    // name-guess: what the selected cell is.
    enum CellKind {
        CELL_LINK_SLOT = 0,
        CELL_OWN_SKILL = 1,
        CELL_FRIEND_SKILL = 2, // of the character being linked
        CELL_LINKED_SKILL = 3 // of another character
    };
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
    bool mIdle;                                         // +0x19 no animation runs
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
    void moveUp();
    void moveLeft();
    void openRefresh();
    void rebuildLayouts();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void teardown();
    bool isIdle();
    void startClose();
    void decCharIdx();
    void moveDown();
    void moveRight();
    void switchPage();
    void handleInput();
    void confirmAcquire();
    void learnedClose();
    void syswinAdvance();
    void stepOpen();
    void stepOpenPending();
    void stepClosing();
    void stepClosePending();
    void stepSelfFadeOut();
    void stepFriendFadeIn();
    void stepFriendFadeOut();
    void stepSelfFadeIn();
    void stepChoiceFriendFadeOut();
    void stepChoiceFadeIn();
    void stepChoiceFadeOut();
    void stepFriendReturn();
    void closeMoveCur();
    void startSelfFadeOut();
    void startSelfFadeIn();
    void startFriendFadeOut();
    void startFriendFadeIn();
    void startChoiceFriendFadeOut();
    void startFriendReturn();
    void startChoiceFadeOut();
    void startChoiceFadeIn();
    void refreshNameTex();
    void updateSkillTabs();
    void updateLearnGrid();
    void refreshLearnGrid();
    void updateStatePanes();
    bool isLearned();
    bool isOccupied();
    void syncEquipState();
    void refreshGridPositions();
    void refreshGridAlpha();
    u8 countSkillId(int id);
    bool canLinkCell(); // name-guess

    nw4r::lyt::ArcResourceAccessor* mArcResAcc;         // +0x004
    nw4r::lyt::Layout* mSelfLayout;                     // +0x008 "mf20_skl00_slf", the character's own tree
    nw4r::lyt::AnimTransform* mSelfAnimIn;              // +0x00C "_in"
    nw4r::lyt::AnimTransform* mSelfAnimFadeOut;         // +0x010 "_fade_out"
    nw4r::lyt::AnimTransform* mSelfAnimLoop;            // +0x014 "_roop"
    nw4r::lyt::Layout* mFriendLayout;                   // +0x018 "mf20_skl01_frnd", the skills of the others
    nw4r::lyt::AnimTransform* mFriendAnimFadeIn;        // +0x01C "_fade_in"
    CPSkillGridCell cells[5][5];         // +0x020..0x0E7
    u8 mState;                                          // +0x0E8 a State
    bool mIdle;                                         // +0x0E9 no animation runs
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
    bool mCanLink[5][5];                                // +0x104 name-guess: ..0x11C the skill can be linked, by row and slot
    s8 mSysWinChoice;                                   // +0x11D 0 yes, 1 no
    u8 mIsUnlink;                                       // +0x11E name-guess: what the open question is about: 0 link, 1 take off
    u8 mLostArmorSkill;                                 // +0x11F name-guess: armour skill (0x84, 0x85) that goes away with the link
    CPassiveSkillInfo mInfo;             // +0x120
    CPassiveSkillCur mSlotCur;           // +0x15C - slot cursor
    CSysWin* mpSysWin;                   // +0x174 - lazily-set pointer to the owner's CSysWin
    CCur18 mCur;                         // +0x178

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
    bool isReady();
    bool isIdle();
    bool isFriendPage(); // name-guess
    void open();
    void close();
    void cancel();
    u8 pickOpenState();
    bool isSysWinOrChoice(); // name-guess
    void handleInput();
    void moveDown();
    void moveRight();
    void decCharIdx();
    void switchPage();
    void incCharIdx();
    void moveUp();
    void moveLeft();
    void confirmAcquire();
    bool isSysWinOpened();

    u8 _pad4[0x4];               // +0x004..0x007
    CLayoutRegion mMemRegion;                           // +0x008 layout objects
    CFileHandle* mArcFile;                              // +0x018 menu/jp/PassiveSkill.arc
    CFileHandle* mBdatFile;                             // +0x01C common/jp/bdat_menu_psv.bin
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;         // +0x020
    u8 mLoaded;                                         // +0x024
    u8 mState;                                          // +0x025 a State
    bool mReady;                                        // +0x026
    bool mIdle;                                         // +0x027 no opening or closing animation runs
    CPassiveSkillLine mLine;     // +0x028
    CSysWin mSysWin;             // +0x1B8

    // The states of mState. The names are name-guess.
    enum State {
        PASSIVE_MENU_STATE_CLOSED = 0,
        PASSIVE_MENU_STATE_OPENING = 1,
        PASSIVE_MENU_STATE_OPEN = 2,
        PASSIVE_MENU_STATE_CLOSING = 3
    };
};

} // namespace UI

struct UI_PassiveSkillInit;

// Rows of the "MNU_passive" message table that name the type of a skill (names are guesses).
enum PassiveSkillTypeMsg {
    PASSIVE_MSG_TYPE_OTHER = 0x14,
    PASSIVE_MSG_TYPE_1 = 0x15, // type 1, and the skills of the link slots
};

// The row of an affinity link in charSlots, by character and partner.
extern const u8 sPassiveSkillCharRows[8][8];

#include <stdio.h>

#include "kyoshin/cf/CtrlRemoteApi.hpp"

struct BdatHeader;
extern BdatHeader* gpPassiveSkillBdat;
extern BdatHeader* gpPassiveSkillHelpBdat;
extern BdatHeader* gpPassiveSkillIconBdat;
extern BdatHeader* gpPassiveSkillValueBdat;
extern BdatHeader* gpPassiveSkillCharBdat;
extern BdatHeader* gpPassiveSkillEffectBdat;

namespace cf {
class CfObjectMove;
class CfObjEnumList;
}
