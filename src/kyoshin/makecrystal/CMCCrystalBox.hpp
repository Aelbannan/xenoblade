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
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
class CBaseCur;
class CEventFile;

namespace nw4r { namespace lyt { class AnimTransform; class ArcResourceAccessor; class Layout; class Pane; } }


// name-guess: (crystal id, quantity) pair of CMCCrystalSelTable::buildIdList. A different
// type from CMCCrystalAggPair: retail copies it word by word there and never refers to
// that class's assignment, which stands behind getCrystalSelTopCount.
struct CMCCrystalIdCount {
    CMCCrystalIdCount(u16 id = 0, u16 count = 0) : id(id), count(count) {}

    u16 id;     // +0x00
    u16 count;  // +0x02
};

// (crystal id, quantity) pair of getCrystalSelTopCount. Its implicit assignment is
// emitted out of line after that function (retail 0x8021BB68).
class CMCCrystalAggPair {
public:
    CMCCrystalAggPair(u16 id = 0, u16 count = 0) : id(id), count(count) {}
    CMCCrystalAggPair(const CMCCrystalAggPair& other) : id(other.id), count(other.count) {}

    u16 id;     // +0x00
    u16 count;  // +0x02
};

// {id, quantity, flag} record of the crystal-grid aggregation
// (rebuildCrystalGridTable). Assignment and copy ctor are emitted out of line after
// that function (retail 0x8021AE2C / 0x8021AE48).
class CMCCrystalGridRec {
public:
    CMCCrystalGridRec(u16 id = 0, u16 count = 0, u8 flag = 0) : m0(id), m2(count), m4(flag) {}
    CMCCrystalGridRec(const CMCCrystalGridRec& other) : m0(other.m0), m2(other.m2), m4(other.m4) {}
    // Written out: retail emits it before the copy ctor, an implicit one comes after.
    void operator=(const CMCCrystalGridRec& other) {
        m0 = other.m0;
        m2 = other.m2;
        m4 = other.m4;
    }

    u16 m0;  // +0x00 crystal id
    u16 m2;  // +0x02 quantity
    u8  m4;  // +0x04 selected-crystal flag
};




// Placed-item selection table at CMCCrystalBox+0x1480 (retail ctor
// 0x80215CE4, dtor 0x80215D24): 8 item pointers, the placement order, and the
// aggregated crystal-id list built from them.
class CMCCrystalSelTable {
public:
    CMCCrystalSelTable() : mCount(0), mTop(0), mIdCount(0) {
        for (u8 i = 0; i < 8; i++) {
            mItems[i] = 0;
            mOrder[i] = -1;
        }
    }
    ~CMCCrystalSelTable() {}

    // Placed item at idx (0 past the end).
    CItemData* getItem(unsigned int idx) {
        if (idx >= 8) {
            return 0;
        }
        return mItems[(u8)idx];
    }
    // Aggregated crystal id at idx (0 past the end).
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
        if (item == 0 || mCount == 0) return;
        for (u8 i = 0; i < 8; i++) {
            if (mItems[i] == item) {
                mItems[i] = 0;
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
        if (item == 0 || mCount >= 8) return;
        for (u8 i = 0; i < 8; i++) {
            if (mItems[i] == 0) {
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
    u16 mIds[0x20];            // +0x2A aggregated crystal ids
    u8  mIdCount;              // +0x6A
};

// Crystal-box list widget of the make-crystal window (retail vtable
// lbl_eu_80535C60 -> __vt__13CMCCrystalBox: IWorkEvent with ~CMCCrystalBox and
// OnFileEvent overridden; RTTI base list names only IWorkEvent).
class CMCCrystalBox : public IWorkEvent {
public:
    CMCCrystalBox(u8 parentType);
    virtual ~CMCCrystalBox();
    virtual bool OnFileEvent(CEventFile* event);

    void refreshCrystalBoxName();
    void setCrystalNameLabel();
    void initCrystalBoxResources();
    void updateCrystalBoxState();
    void handleCrystalBoxConfirm(); // crystal box confirm stroke
    void drawCrystalBox(nw4r::lyt::DrawInfo* di);
    void teardownCrystalBox();
    int isCrystalBoxReady();
    int getCrystalBoxActive();
    int isCrystalBoxBusy();
    int getCrystalBoxSysWin();
    void openCrystalBox();
    void enterCrystalBoxState4();
    void enterCrystalBoxState6();
    void enterCrystalBoxState8();
    void enterCrystalBoxState13();
    void stepCrystalBoxCursorPrev();
    void stepCrystalBoxCursorNext();
    void stepCrystalBoxPageBack();
    void pageCrystalBoxCursorFwd();
    void confirmCrystalSelect();
    void confirmCrystalUnselect();
    void toggleCrystalSortMenu();
    void advanceCrystalBoxSortMenu(int a);
    CMCCrystalParamTable* rebuildCrystalBoxSelTable();
    u8 getCrystalBoxKindA();
    u8 getCrystalBoxKindB();
    void tickCrystalBoxPageFwd();
    void tickCrystalBoxPageBack();
    void refreshCrystalPagePair(int dir);
    void initCrystalPageLabels();
    void updateCrystalBoxSysWin();
    int getCrystalBoxAction();
    void deselectCrystalBoxItem();
    void onCrystalAnimToState2();
    void onCrystalAnimToState3();
    void onCrystalAnimToState5();
    void onCrystalAnimToIdle();
    void onCrystalAnim14Idle();
    void onCrystalAnimToState9();
    void onCrystalAnim9ToState3();
    void onCrystalAnim11State3();
    void onCrystalAnim12State3();
    void onCrystalAnim13State3();
    void onCrystalAnimToState14();
    void onCrystalAnimResetState3();
    void loadCrystalBoxArchive();
    void setCrystalSlotTexture(u16 id, CItemData* item, u8 i);
    void setCrystalSlotTexAlt(u16 id, CItemData* item, u8 i);
    void setCrystalSlotCapacity(u16 id, CItemData* item, u8 i);
    void setCrystalSlotCapAlt(u16 id, CItemData* item, u8 i);
    void updateCrystalBoxRows();
    void rebuildCrystalSortMenu();
    void placeCrystalBoxSlots();
    void refreshCrystalBoxCursors();
    void rebuildCrystalGridTable();
    void playCrystalAnim6();
    void playCrystalAnim7();
    void playCrystalAnim8();
    void playCrystalAnim9();
    void playCrystalAnim10();
    void playCrystalAnim11();
    void playCrystalAnim12();
    void playCrystalAnim13();
    void playCrystalAnim14();
    void showCrystalBoxStatus();
    bool getCrystalSelTopCount();

    UnkClass_8045F564 mMemRegion1;      // +0x04
    UnkClass_8045F564 mMemRegion2;      // +0x14
    CFileHandle* mFileHandle0;          // +0x24 sort-menu archive
    CFileHandle* mFileHandle1;          // +0x28 crystal-info archive
    CFileHandle* mFileHandle2;          // +0x2C common archive
    nw4r::lyt::ArcResourceAccessor* mArcAcc0; // +0x30
    nw4r::lyt::ArcResourceAccessor* mArcAcc1; // +0x34
    nw4r::lyt::Layout* mLayout;         // +0x38
    nw4r::lyt::AnimTransform* mAnim0;   // +0x3C
    nw4r::lyt::AnimTransform* mAnim1;   // +0x40
    nw4r::lyt::AnimTransform* mAnim2;   // +0x44
    nw4r::lyt::AnimTransform* mAnim3;   // +0x48
    nw4r::lyt::AnimTransform* mAnim4;   // +0x4C
    nw4r::lyt::AnimTransform* mAnim5;   // +0x50
    nw4r::lyt::AnimTransform* mAnim6;   // +0x54
    nw4r::lyt::AnimTransform* mAnim7;   // +0x58
    nw4r::lyt::AnimTransform* mAnim8;   // +0x5C
    u8 loaded;                           // +0x60: set by loadCrystalBoxArchive; gates update/draw
    s32 state;                          // +0x64: anim state-machine state (0 idle, 1..14)
    u8 ready;                           // +0x68: returned by isCrystalBoxReady (set when archive lands)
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
    s8 cursorCol;                          // +0x2CC: item cursor column (idx % 10)
    s8 cursorRow;                          // +0x2CD: item cursor row (idx / 10; -1/-2 sentinels)
    u8 sortMenuOpen;                          // +0x2CE: sort sub-menu open flag
    u8 unk2CF;                          // +0x2CF
    u8 parentType;                          // +0x2D0: parent type
    u8 windowKindActive;                          // +0x2D1: window-kind selection active
    u8 unk2D2;                          // +0x2D2
    s8 kindPhase;                          // +0x2D3: window-kind step (0..2; selects kindA/kindB)
    s8 kindA;                          // +0x2D4: read by getCrystalBoxKindA
    s8 kindB;                          // +0x2D5: read by getCrystalBoxKindB
    CMCCrystalParamTable mParamTable;   // +0x2D6 selected-crystal table
    CMCCrystalData data;                // +0x3D8 crystal-state table
    CMCCrystalSelTable mSelTable;       // +0x1480 placed-item selection table
    u8 field_14EC[5];                   // +0x14EC..0x14F0 (indexed by pageIndex)
    u8 pageCount;                      // +0x14F1: page count (5)
    s8 pageIndex;                      // +0x14F2: current page index/ticker
    nw4r::math::VEC3 sizePaneTranslate; // +0x14F4: size-pane translate (mirrored in showCrystalBoxStatus)
    u8 gridActive;                         // +0x1500: crystal-grid cursor active
    s8 gridCursorRow;                         // +0x1501: 8x8 grid cursor row
    s8 gridCursorCol;                         // +0x1502: 8x8 grid cursor column / scroll offset
    s8 gridCount;                         // +0x1503: grid table row count
    u16 cursorCrystalId;                        // +0x1504: crystal id under the grid cursor row
    u8 sortCursor;                      // +0x1506: saved sort-menu cursor
    u8 sortTop;                      // +0x1507: saved sort-menu top
};

// C-linkage imports
// -----------------
// Retail symbols with C linkage (unmangled names, per retail relocs).
// Previously declared inline in each TU as pseudo-imports; kept here as real
// imports. The names ARE the retail symbol names - keep verbatim.
// Returns the destination pointer (retail reuses it as a call argument).

extern BdatHeader* gpCrystalBoxSkillBdat;
// Selection-table helpers on the +0x1480 box-head scratch (not CMCCrystalBox).
// Crystal-slot refresh callbacks (defined in this TU).
// Item-kind check (defined in this TU).
int isCrystalKindGem(CItemData* item);
// Message-resource / text helpers shared with the other kyoshin menu TUs.


// comes from kyoshin/cf/CfGameManager.hpp; call sites cast the item pointer.
u16 CItemBlock_getFlag120EC(int);
// OnFileEvent (code_80135FDC-unit) imports: unmangled retail symbols keep C
// linkage; getPackedFont uses the plain C++ form that re-derives the retail
// mangled name (cf::CfGameManager::isClassicController comes from its header).
// C++ linkage so MWCC mangles to the retail getPackedFont__Fv.

// State-machine anim-completion callbacks (defined in this TU; retail symbols
// are unmangled). extern "C" first declaration keeps the switch call relocs
// unmangled like retail.

// retail masks the u16 crystal id into the argument register (clrlwi 16), so
// this TU saw a u16 parameter. Literal mangled identifier links to the same
// symbol as setLayoutTextBoxNumber.

// Selection/refresh helpers for the update callbacks and the ctor copy-init.
// Retail symbols are unmangled; declared here so the call relocs bind to the
// retail names. copyCrystalParamRet returns its first argument (callers chain it as
// the copy source for copyCrystalBoxParam); its definition lives in this TU under
// the name copyCrystalParamRet (linked by address via symbols.txt).

// initCrystalBoxResources (ctor-style copy-init) imports.
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
