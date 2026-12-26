#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include "nw4r/math/math_types.h"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSortMenu.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/makecrystal/CMCCrystalInfo.hpp"
#include "kyoshin/makecrystal/CMCCrystalData.hpp"
#include "kyoshin/makecrystal/CMCCrystalParamTable.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
class CBaseCur;
class CEventFile;

namespace nw4r { namespace lyt { class AnimTransform; class ArcResourceAccessor; class Layout; class Pane; } }

// name-guess: skill id and summed value, used to order the skill list of the placed
// crystals.
struct CMCCrystalIdCount {
    CMCCrystalIdCount(u16 id = 0, u16 value = 0) : id(id), value(value) {}

    u16 id;     // +0x00
    u16 value;  // +0x02
};

// name-guess: skill id and summed value, used to find the best skill of the placed
// crystals.
class CMCCrystalAggPair {
public:
    CMCCrystalAggPair(u16 id = 0, u16 value = 0) : id(id), value(value) {}
    CMCCrystalAggPair(const CMCCrystalAggPair& other) : id(other.id), value(other.value) {}

    u16 id;     // +0x00
    u16 value;  // +0x02
};

// Row of the skill list: skill id, summed value, and whether the crystal under the
// cursor adds to it.
class CMCCrystalSkillRow {
public:
    CMCCrystalSkillRow(u16 id = 0, u16 value = 0, u8 fromCursor = 0) : mSkillId(id), mValue(value), mFromCursor(fromCursor) {}
    CMCCrystalSkillRow(const CMCCrystalSkillRow& other) : mSkillId(other.mSkillId), mValue(other.mValue), mFromCursor(other.mFromCursor) {}
    void operator=(const CMCCrystalSkillRow& other) {
        mSkillId = other.mSkillId;
        mValue = other.mValue;
        mFromCursor = other.mFromCursor;
    }

    u16 mSkillId;    // +0x00 name-guess
    u16 mValue;      // +0x02 sum; name-guess
    u8  mFromCursor; // +0x04 the crystal under the cursor adds to it; name-guess
};

// The crystals placed for crafting: up to 8, the order they were placed in, and the
// ids of their skills.
class CMCCrystalSelTable {
public:
    CMCCrystalSelTable() : mCount(0), mOrderCount(0), mSkillCount(0) {
        for (u8 i = 0; i < 8; i++) {
            mItems[i] = nullptr;
            mOrder[i] = -1;
        }
    }
    ~CMCCrystalSelTable() {}

    // Placed item at idx (0 past the end).
    CItemData* getItem(unsigned int idx) {
        if (idx >= 8) {
            return nullptr;
        }
        return mItems[(u8)idx];
    }
    // Skill id at idx (0 past the end).
    u16 getSkillId(u8 idx) {
        if (idx >= mSkillCount) {
            return 0;
        }
        return mSkillIds[idx];
    }
    CItemData* getLastItem();
    void removeLastItem();
    void buildSkillIds();

    // name-guess: takes a placed item out of its slot and closes the gap in
    // the placement order.
    void removeItem(CItemData* item) {
        if (item == nullptr || mCount == 0) return;
        for (u8 i = 0; i < 8; i++) {
            if (mItems[i] == item) {
                mItems[i] = nullptr;
                mCount--;
                removeOrder(i);
                buildSkillIds();
                break;
            }
        }
    }
    // name-guess
    void removeOrder(u8 slot) {
        u8 k;
        for (u8 i = 0; i < 8; i++) {
            if (mOrder[i] == slot) {
                mOrder[i] = -1;
                for (k = i; k < mOrderCount - 1; k++) {
                    mOrder[k] ^= mOrder[k + 1];
                    mOrder[k + 1] ^= mOrder[k];
                    mOrder[k] ^= mOrder[k + 1];
                }
                mOrderCount--;
            }
        }
    }
    // name-guess: places an item in the first free slot.
    void addItem(CItemData* item) {
        if (item == nullptr || mCount >= 8) return;
        for (u8 i = 0; i < 8; i++) {
            if (mItems[i] == nullptr) {
                mItems[i] = item;
                mCount++;
                mOrder[mOrderCount++] = i;
                buildSkillIds();
                break;
            }
        }
    }

    CItemData* mItems[8];      // +0x00 placed item records
    u8  mCount;                // +0x20
    s8  mOrder[8];             // +0x21 placement order (item slot per step)
    u8  mOrderCount;           // +0x29 placement steps
    u16 mSkillIds[0x20];       // +0x2A skill ids, highest value first
    u8  mSkillCount;           // +0x6A
};

// Crystal box of the gem crafting menu: pick crystals of one rank, then the two
// members who craft.
class CMCCrystalBox : public IWorkEvent {
public:
    // name-guess
    enum State {
        STATE_CLOSED,
        STATE_OPEN,
        STATE_OPEN_INFO,
        STATE_READY,
        STATE_CLOSE_INFO,
        STATE_CLOSE,
        STATE_LEAVE_START,
        STATE_LEAVE,
        STATE_PAIR_OPEN,
        STATE_PAIR_OPEN_INFO,
        STATE_PARTNER_IN,
        STATE_PARTNER_CHANGE,
        STATE_PARTNER_OUT,
        STATE_PAIR_CLOSE_INFO,
        STATE_PAIR_CLOSE,
    };

    // Rows of cursorRow above the three rows of crystals (name-guess)
    enum CursorRow {
        ROW_CRAFT_BUTTON = -2,
        ROW_RANK_TABS = -1
    };

    // Steps of pairStep (name-guess)
    enum PairStep {
        PAIR_MAIN_MEMBER,
        PAIR_PARTNER,
        PAIR_CONFIRM
    };

    CMCCrystalBox(u8 parentType);
    virtual ~CMCCrystalBox();
    virtual bool OnFileEvent(CEventFile* event);

    void refreshBox();
    void refreshCursorItem();
    void loadFiles();
    void update();
    void confirm();
    void draw(nw4r::lyt::DrawInfo* di);
    void term();
    bool isReady();
    int isActive();
    bool isSubMenuOpen();
    int isSysWinOpen();
    void open();
    void close();
    void leave();
    void openPairSelect();
    void closePairSelect();
    void cursorUp();
    void cursorDown();
    void cursorLeft();
    void cursorRight();
    void nextPage();
    void prevPage();
    void toggleSortMenu();
    void cancel(int playSound);
    CMCCrystalParamTable* takePlacedCrystals();
    u8 getMainMember();
    u8 getPartner();
    void nextRankTab();
    void prevRankTab();
    void updateRankTabs(int dir);
    void initRankTabs();
    void inspectSkills();
    int getKeyHelpId();
    void goToRankTabs();
    void stepOpen();
    void stepOpenInfo();
    void stepCloseInfo();
    void stepClose();
    void stepLeave();
    void stepPairOpen();
    void stepPairOpenInfo();
    void stepPartnerIn();
    void stepPartnerChange();
    void stepPartnerOut();
    void stepPairCloseInfo();
    void stepPairClose();
    void onFileLoaded();
    void setBoxSlotBase(u16 id, CItemData* item, u8 i);
    void setPlacedSlotBase(u16 id, CItemData* item, u8 i);
    void setBoxSlotIcon(u16 id, CItemData* item, u8 i);
    void setPlacedSlotIcon(u16 id, CItemData* item, u8 i);
    void updateBoxSlots();
    void refreshSortMenu();
    void updatePlacedSlots();
    void refreshCursors();
    void refreshSkillList();
    void playInAnim();
    void playInfoInAnim();
    void playRecommendAnim();
    void playBoxAnim();
    void playBoxInfoAnim();
    void playPartnerInAnim();
    void playPartnerChangeAnim();
    void playPartnerOutAnim();
    void playOutAnim();
    void showPairInfo();
    bool hasFullSkill();

    CLayoutRegion mMemRegion;       // +0x04
    CLayoutRegion mIconMemRegion;   // +0x14
    CFileHandle* mArcFile;              // +0x24
    CFileHandle* mIconFile;             // +0x28
    CFileHandle* mBdatFile;             // +0x2C
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x30
    nw4r::lyt::ArcResourceAccessor* mIconArcResAcc; // +0x34
    nw4r::lyt::Layout* mLayout;         // +0x38
    nw4r::lyt::AnimTransform* mAnimIn;   // +0x3C
    nw4r::lyt::AnimTransform* mAnimInfoIn;   // +0x40
    nw4r::lyt::AnimTransform* mAnimRecommend;   // +0x44
    nw4r::lyt::AnimTransform* mAnimBox;   // +0x48
    nw4r::lyt::AnimTransform* mAnimBoxInfo;   // +0x4C
    nw4r::lyt::AnimTransform* mAnimPartnerIn;   // +0x50
    nw4r::lyt::AnimTransform* mAnimPartnerChange;   // +0x54
    nw4r::lyt::AnimTransform* mAnimPartnerOut;   // +0x58
    nw4r::lyt::AnimTransform* mAnimOut;   // +0x5C
    u8 loaded;                           // +0x60: set by onFileLoaded; gates update/draw
    s32 state;                          // +0x64: State
    bool ready;                         // +0x68: returned by isReady (set when archive lands)
    u8 active;                           // +0x69: 0 while an animation runs, and set to 0 to leave the box or the pair select
    CCur07 mCur07;                      // +0x6C
    CCur09 mCur09;                      // +0x84
    CCur18 mSortCursor;                 // +0x9C
    CCur11 mCur11;                      // +0xB4
    CCur16 mCur16;                      // +0xCC
    CCur18 mSkillCursor;                // +0xE4
    CSortMenu sortMenu;                 // +0xFC
    CMCCrystalInfo crystalInfo;         // +0x1EC
    CScrollBar mScrollBar;              // +0x250
    CSysWin sysWin;                     // +0x290
    s8 cursorCol;                        // +0x2CC
    s8 cursorRow;                        // +0x2CD: 0 to 2, or a CursorRow
    bool sortMenuOpen;                        // +0x2CE: sort sub-menu open flag
    u8 unk2CF;                          // +0x2CF
    u8 parentType;                          // +0x2D0: parent type
    u8 pairSelectOpen;                  // +0x2D1: choosing the two members who craft
    u8 unk2D2;                          // +0x2D2
    s8 pairStep;                         // +0x2D3: a PairStep
    s8 mainMember;                       // +0x2D4: party position
    s8 partner;                          // +0x2D5: party position
    CMCCrystalParamTable mParamTable;   // +0x2D6 what goes into the furnace
    CMCCrystalData data;                // +0x3D8 the crystals of the chosen rank
    CMCCrystalSelTable mSelTable;       // +0x1480
    u8 tabRanks[5];                   // +0x14EC: crystal rank of each tab (0: tab hidden)
    u8 rankTabCount;                  // +0x14F1
    s8 rankTab;                       // +0x14F2
    nw4r::math::VEC3 lastPageMarkPos; // +0x14F4: place of the last page mark
    u8 skillListActive;                  // +0x1500: the cursor is in the skill list
    s8 skillCursorRow;                   // +0x1501: row inside the 8 shown
    s8 skillTopRow;                   // +0x1502: first row shown
    s8 skillCount;                       // +0x1503: rows in the skill list
    u16 cursorSkillId;                   // +0x1504: skill under the cursor
    u8 sortCursor;                      // +0x1506: saved sort-menu cursor
    u8 sortTop;                      // +0x1507: saved sort-menu top
};

extern BdatHeader* gpCrystalBoxSkillBdat;


#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CItem.hpp"
