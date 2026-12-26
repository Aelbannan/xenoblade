#pragma once

#include "kyoshin/CItemBoxGridApi.hpp"
#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include "nw4r/math/math_types.h"
#include "kyoshin/code_80135FDC_Bdat.hpp"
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
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
class CBaseCur;
class CEventFile;

namespace nw4r { namespace lyt { class AnimTransform; class ArcResourceAccessor; class Layout; class Pane; } }

// name-guess: skill id and summed value, used to order the skill list of the placed
// crystals.
struct CMCCrystalIdCount {
    CMCCrystalIdCount(u16 id = 0, u16 count = 0) : id(id), count(count) {}

    u16 id;     // +0x00
    u16 count;  // +0x02
};

// name-guess: skill id and summed value, used to find the best skill of the placed
// crystals.
class CMCCrystalAggPair {
public:
    CMCCrystalAggPair(u16 id = 0, u16 count = 0) : id(id), count(count) {}
    CMCCrystalAggPair(const CMCCrystalAggPair& other) : id(other.id), count(other.count) {}

    u16 id;     // +0x00
    u16 count;  // +0x02
};

// Row of the skill list: skill id, summed value, and whether the crystal under the
// cursor adds to it.
class CMCCrystalGridRec {
public:
    CMCCrystalGridRec(u16 id = 0, u16 count = 0, u8 flag = 0) : mSkillId(id), mValue(count), mFromCursor(flag) {}
    CMCCrystalGridRec(const CMCCrystalGridRec& other) : mSkillId(other.mSkillId), mValue(other.mValue), mFromCursor(other.mFromCursor) {}
    void operator=(const CMCCrystalGridRec& other) {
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
    CMCCrystalSelTable() : mCount(0), mTop(0), mIdCount(0) {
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
    u16 getId(u8 idx) {
        if (idx >= mIdCount) {
            return 0;
        }
        return mIds[idx];
    }
    CItemData* getSelectEntry();
    void release();
    void buildIdList();

    // name-guess: takes a placed item out of its slot and closes the gap in
    // the placement order.
    void removeItem(CItemData* item) {
        if (item == nullptr || mCount == 0) return;
        for (u8 i = 0; i < 8; i++) {
            if (mItems[i] == item) {
                mItems[i] = nullptr;
                mCount--;
                removeOrder(i);
                buildIdList();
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
                for (k = i; k < mTop - 1; k++) {
                    mOrder[k] ^= mOrder[k + 1];
                    mOrder[k + 1] ^= mOrder[k];
                    mOrder[k] ^= mOrder[k + 1];
                }
                mTop--;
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
                mOrder[mTop++] = i;
                buildIdList();
                break;
            }
        }
    }

    CItemData* mItems[8];      // +0x00 placed item records
    u8  mCount;                // +0x20
    s8  mOrder[8];             // +0x21 placement order (item slot per step)
    u8  mTop;                  // +0x29 placement steps
    u16 mIds[0x20];            // +0x2A skill ids, highest value first
    u8  mIdCount;              // +0x6A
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

    CMCCrystalBox(u8 parentType);
    virtual ~CMCCrystalBox();
    virtual bool OnFileEvent(CEventFile* event);

    void refreshCrystalBoxName();
    void setCrystalNameLabel();
    void initCrystalBoxResources();
    void updateCrystalBoxState();
    void handleCrystalBoxConfirm();
    void drawCrystalBox(nw4r::lyt::DrawInfo* di);
    void teardownCrystalBox();
    bool isCrystalBoxReady();
    int getCrystalBoxActive();
    bool isCrystalBoxBusy();
    int getCrystalBoxSysWin();
    void openCrystalBox();
    void closeCrystalBox();
    void leaveCrystalBox();
    void openPairSelect();
    void closePairSelect();
    void stepCrystalBoxCursorPrev();
    void stepCrystalBoxCursorNext();
    void stepCrystalBoxPageBack();
    void pageCrystalBoxCursorFwd();
    void nextCrystalPage();
    void prevCrystalPage();
    void toggleCrystalSortMenu();
    void cancelCrystalBox(int a);
    CMCCrystalParamTable* rebuildCrystalBoxSelTable();
    u8 getMainMember();
    u8 getPartner();
    void nextRankTab();
    void prevRankTab();
    void updateRankTabs(int dir);
    void initRankTabs();
    void showSkillHelp();
    int getCrystalBoxAction();
    void deselectCrystalBoxItem();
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
    void loadCrystalBoxArchive();
    void setBoxSlotBase(u16 id, CItemData* item, u8 i);
    void setPlacedSlotBase(u16 id, CItemData* item, u8 i);
    void setBoxSlotIcon(u16 id, CItemData* item, u8 i);
    void setPlacedSlotIcon(u16 id, CItemData* item, u8 i);
    void updateBoxSlots();
    void rebuildCrystalSortMenu();
    void updatePlacedSlots();
    void refreshCrystalBoxCursors();
    void rebuildCrystalGridTable();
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

    CLayoutRegion mMemRegion1;      // +0x04
    CLayoutRegion mMemRegion2;      // +0x14
    CFileHandle* mFileHandle0;          // +0x24
    CFileHandle* mFileHandle1;          // +0x28
    CFileHandle* mFileHandle2;          // +0x2C
    nw4r::lyt::ArcResourceAccessor* mArcAcc0; // +0x30
    nw4r::lyt::ArcResourceAccessor* mArcAcc1; // +0x34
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
    u8 loaded;                           // +0x60: set by loadCrystalBoxArchive; gates update/draw
    s32 state;                          // +0x64: State
    bool ready;                         // +0x68: returned by isCrystalBoxReady (set when archive lands)
    u8 active;                           // +0x69: input-active flag (getCrystalBoxActive)
    CCur07 mCur07;                      // +0x6C
    CCur09 mCur09;                      // +0x84
    CCur18 mCur18A;                     // +0x9C
    CCur11 mCur11;                      // +0xB4
    CCur16 mCur16;                      // +0xCC
    CCur18 mCur18B;                     // +0xE4
    CSortMenu sortMenu;                 // +0xFC
    CMCCrystalInfo crystalInfo;         // +0x1EC
    CScrollBar mScrollBar;              // +0x250
    CSysWin sysWin;                     // +0x290
    s8 cursorCol;                        // +0x2CC
    s8 cursorRow;                        // +0x2CD: -1 on the rank tabs, -2 on the craft button
    bool sortMenuOpen;                        // +0x2CE: sort sub-menu open flag
    u8 unk2CF;                          // +0x2CF
    u8 parentType;                          // +0x2D0: parent type
    u8 pairSelectOpen;                  // +0x2D1: choosing the two members who craft
    u8 unk2D2;                          // +0x2D2
    s8 pairStep;                         // +0x2D3: 0 main member, 1 partner, 2 confirm
    s8 mainMember;                       // +0x2D4: party position
    s8 partner;                          // +0x2D5: party position
    CMCCrystalParamTable mParamTable;   // +0x2D6 what goes into the furnace
    CMCCrystalData data;                // +0x3D8 the crystals of the chosen rank
    CMCCrystalSelTable mSelTable;       // +0x1480
    u8 tabRanks[5];                   // +0x14EC: crystal rank of each tab (0: tab hidden)
    u8 rankTabCount;                  // +0x14F1
    s8 rankTab;                       // +0x14F2
    nw4r::math::VEC3 sizePaneTranslate; // +0x14F4: where the page dots end
    u8 gridActive;                       // +0x1500: cursor is in the skill list
    s8 gridCursorRow;                    // +0x1501: row inside the 8 shown
    s8 gridCursorCol;                    // +0x1502: first row shown
    s8 gridCount;                        // +0x1503: rows in the skill list
    u16 cursorCrystalId;                 // +0x1504: skill under the cursor
    u8 sortCursor;                      // +0x1506: saved sort-menu cursor
    u8 sortTop;                      // +0x1507: saved sort-menu top
};

extern BdatHeader* gpCrystalBoxSkillBdat;


#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
