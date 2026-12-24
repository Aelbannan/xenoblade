#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"

#include "kyoshin/makecrystal/CMCCrystalBox.hpp"

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"

#include <string.h>
#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// Skill table of the menu messages (names and help texts), found once its file has
// loaded.
BdatHeader* gpCrystalBoxSkillBdat;

#include <math.h>
#include "kyoshin/makecrystal/CMCCrystalData.hpp"
struct CItemData;

CMCCrystalData::CMCCrystalData() {
    count = 0;
    category = 9;
    limit = 0;
    current = 0;
    for (u16 i = 0; i < 0x400; ++i) {
        entries[i] = CMCCrystalDataEntry();
    }
}

CMCCrystalData::~CMCCrystalData() {}

// Lists the crystals of one rank and sorts them by the chosen order.
void CMCCrystalData::collectByTarget(u8 target) {
    count = 0;
    for (u16 i = 0; i < 0x400; ++i) {
        entries[i] = CMCCrystalDataEntry();
    }
    int total = CItemBlock_countKindSlots(category);
    u16 i = 0;
    while (i < total) {
        CItemData* obj =
            CItem_kindPtr(category, i);
        if (obj != 0 && obj->field_00 != 0) {
                CItemImpl* inst =
                    CItem_initItemImplInstances(obj);
            u32 rid = inst->getRank(obj);
            if (target == (u16)rid) {
                u16 n = count;
                count = n + 1;
                entries[n].id = i;
            }
        }
        i++;
    }
    // Page count = ceil(filled count / 30), rounded by hand.
    f32 v = count;
    v = v / 30.0f;
    int t = v;
    f32 frac = v - t;
    if (0.0f != frac)
        t++;
    limit = t;
    current = 0;
    sortIdOrder();
    if ((CItemBlock_getFlag120EC(9) & 0xffffU) == 0) {
        sortKeyOrder();
    }
}

void CMCCrystalData::setFlag(int idx, bool val) {
    u16 adj = (idx + current * 30);
    if (adj >= count) return;
    entries[adj].flag = val;
}

bool CMCCrystalData::getFlag(u8 idx) {
    u16 adj = (idx + current * 30);
    if (adj < count)
        return entries[adj].flag;
    return 0;
}

int CMCCrystalData::allFlagsSet() {
    u16 n = count;
    for (u16 i = 0; i < n; ++i) {
        if (entries[i].flag == 0) {
            return 0;
        }
    }
    return 1;
}

void CMCCrystalData::nextPage() {
    current++;
    if (current < limit) return;
    current = 0;
}

void CMCCrystalData::prevPage() {
    current--;
    if (current < 0) current = limit - 1;
}

u16 CMCCrystalData::getSubCategory(u8 idx) {
    u16 adj = (idx + current * 30);
    if (adj < count) {
        CItemData* obj =
            CItem_kindPtr(category, entries[adj].id);
        if (obj != 0) {
            u32 v = obj->field_00;
            if (v != 0) return v >> 20;
        }
    }
    return 0;
}

CItemData* CMCCrystalData::getItemObject(u8 idx) {
    u16 adj = (idx + current * 30);
    if (adj < count) {
        CItemData* obj =
            CItem_kindPtr(category, entries[adj].id);
        if (obj != 0 && obj->field_00 != 0) return obj;
    }
    return 0;
}

char* CMCCrystalData::getItemName(int v) {
    int cur = current;
    u16 adj = (v + cur * 30);
    if (adj < count) {
        CItemData* obj = CItem_kindPtr(category, entries[adj].id);
        if (obj != 0 && obj->field_00 != 0) {
            CItemImpl* inst = CItem_initItemImplInstances(obj);
            const char* itemName = inst->getName(obj);
            sprintf(name, "%s", itemName);
            return name;
        }
    }
    return 0;
}

// Swap the 4-byte payload (s16 + u8) of two crystal-data entries.
void CMCCrystalData::swapEntry(CMCCrystalDataEntry* a, CMCCrystalDataEntry* b) {
    short b_lo;
    bool b_hi;
    bool a_hi;
    short a_lo;
    a_lo = a->id;
    a_hi = a->flag;
    b_hi = b->flag;
    b_lo = b->id;
    a->id = b_lo;
    a->flag = b_hi;
    b->id = a_lo;
    b->flag = a_hi;
}

// Cylinders first by element, then crystals; bubble sort, ends early once nothing
// moved.
void CMCCrystalData::sortIdOrder() {
    u16 i;
    int swapped;
    u16 j;
    CMCCrystalDataEntry* pa;
    u32 a;
    CMCCrystalDataEntry* pb;
    CItemData* o1;
    CItemData* o2;
    u32 b;

    for (i = 0; i < count - 1; i++) {
        swapped = 0;
        for (j = 0; j < count - 1 - i; j++) {
            pa = &entries[j];
            pb = &entries[j + 1];
            o1 = CItem_kindPtr(9, pa->id);
            o2 = CItem_kindPtr(9, pb->id);
            a = o2->mWord.mId;
            BdatGetItemId(o1->mWord.mId);
            BdatGetItemId(a);
            a = o1->IsKind9State2();
            b = o2->IsKind9State2();
            // A non-zero boxed getter zeroes that side's key.
            if ((u16)CItem_initItemImplInstances(o1)->isCylinder(o1) != 0) {
                a = 0;
            }
            if ((u16)CItem_initItemImplInstances(o2)->isCylinder(o2) != 0) {
                b = 0;
            }
            if (a != 0 || b != 0) {
                if (a > b) {
                    swapEntry(pa, pb);
                    swapped = 1;
                }
            } else {
                // Both keys zero: fall back to the entry flag byte's bits
                // 2..7 (shift+mask folds to one rlwinm).
                                if (o1->mByte7.mAtr > o2->mByte7.mAtr) {
                    swapEntry(pa, pb);
                    swapped = 1;
                }
            }
        }
        if (swapped == 0) break;
    }
}

// Sorts by mHalf04, smallest first.
void CMCCrystalData::sortKeyOrder() {
    u16 o = 0;
    while (o < count - 1) {
        int swapped = 0;
        u16 i = 0;
        while (i < (count - 1) - o) {
            CMCCrystalDataEntry* pa = &entries[i];
            CMCCrystalDataEntry* pb = &entries[i + 1];
            CItemData* obj1 = CItem_kindPtr(9, pa->id);
            CItemData* obj2 = CItem_kindPtr(9, pb->id);
            u32 av = obj1->mHalf04;
            u32 bv = obj2->mHalf04;
            if (av > bv) {
                swapEntry(pa, pb);
                swapped = 1;
            }
            i++;
        }
        if (swapped == 0) break;
        o++;
    }
}

// name-guess: nothing calls it, only its column name is left in the strings of the
// game.
void CMCCrystalData::sortCategoryOrder(int skillCategory) {
    for (u16 i = 0; i < count - 1; i++) {
        int swapped = 0;
        for (u16 j = 0; j < count - 1 - i; j++) {
            CMCCrystalDataEntry* pa = &entries[j];
            CMCCrystalDataEntry* pb = &entries[j + 1];
            CItemData* obj1 = CItem_kindPtr(9, pa->id);
            CItemData* obj2 = CItem_kindPtr(9, pb->id);
            u16 skill1 = CItem_initItemImplInstances(obj1)->getSkillId(obj1);
            u16 skill2 = CItem_initItemImplInstances(obj2)->getSkillId(obj2);
            u8 c1 = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", skill1);
            u8 c2 = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "category", skill2);
            if ((c1 == skillCategory) < (c2 == skillCategory)) {
                swapEntry(pa, pb);
                swapped = 1;
            }
        }
        if (swapped == 0) break;
    }
}

CMCCrystalBox::CMCCrystalBox(u8 parentType)
    : mFileHandle0(0), mFileHandle1(0), mFileHandle2(0), mArcAcc0(0), mArcAcc1(0),
      mLayout(0), mAnimIn(0), mAnimInfoIn(0), mAnimRecommend(0), mAnimBox(0), mAnimBoxInfo(0), mAnimPartnerIn(0),
      mAnimPartnerChange(0), mAnimPartnerOut(0), mAnimOut(0), loaded(0), state(0), ready(0), active(1),
      mScrollBar(0), sysWin(0), cursorCol(0), cursorRow(0), sortMenuOpen(0), unk2CF(0),
      parentType(parentType), pairSelectOpen(0), unk2D2(1), pairStep(0), mainMember(0), partner(0) {
    rankTabCount = 0;
    rankTab = 0;
    gridActive = 0;
    gridCursorRow = 0;
    gridCursorCol = 0;
    gridCount = 0;
    cursorCrystalId = 0;
    sortCursor = 0;
    sortTop = 0;
    memset(&tabRanks[0], 0, 5);
}

CMCCrystalBox::~CMCCrystalBox() {}

void CMCCrystalBox::initCrystalBoxResources() {
    // Resource archives: sort menu (+0x24), crystal info (+0x28), common
    // (+0x2C). The first two use the heap handle, the third the common-archive
    // file after KyoshinHeap::getMenuBdatBuffer's handle setup.
    mFileHandle0 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM1(), "menu/jp/McCrystalBox.arc", this, 0, 0);
    mFileHandle1 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/tpl/ItemIcon.arc", this, 0, 0);
    mFileHandle2 = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_mes.bin", this, 0, 0);

    sortMenu = CSortMenu();

    crystalInfo = CMCCrystalInfo();
    mScrollBar = CScrollBar(0);
    sysWin = CSysWin(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);

    // Read the sub-object layout archives and drive the syswin through its
    // slot-0x88 virtual, then reset the shared BDAT cursor and notify.
    sortMenu.Init();
    crystalInfo.LoadLayouts();
    mScrollBar.loadLayoutArc();
    sysWin.loadSystemArc();
    gpCrystalBoxSkillBdat = 0;
    CItemBlock_setFlag120EC(9, 0);
}

void CMCCrystalBox::updateCrystalBoxState() {
    if (loaded == 0) return;
    if (state == STATE_CLOSED) return;
    switch (state) {
    case STATE_CLOSED: break;
    case STATE_OPEN: stepOpen(); break;
    case STATE_OPEN_INFO: stepOpenInfo(); break;
    case STATE_READY: advanceAnimTransform(mAnimRecommend, 1.0f); break;
    case STATE_CLOSE_INFO: stepCloseInfo(); break;
    case STATE_CLOSE: stepClose(); break;
    case STATE_LEAVE_START: playOutAnim(); state = STATE_LEAVE; break;
    case STATE_LEAVE: stepLeave(); break;
    case STATE_PAIR_OPEN: stepPairOpen(); break;
    case STATE_PAIR_OPEN_INFO: stepPairOpenInfo(); break;
    case STATE_PARTNER_IN: stepPartnerIn(); break;
    case STATE_PARTNER_CHANGE: stepPartnerChange(); break;
    case STATE_PARTNER_OUT: stepPartnerOut(); break;
    case STATE_PAIR_CLOSE_INFO: stepPairCloseInfo(); break;
    case STATE_PAIR_CLOSE: stepPairClose(); break;
    }
    // Refresh tail: run the layout virtual at slot 0x38, then update every
    // placed sub-object.
    mLayout->Animate(0);
    sortMenu.Move();
    crystalInfo.StepState();
    mCur07.Update();
    mCur09.Update();
    mCur18A.Update();
    mCur11.Update();
    mCur16.Update();
    mCur18B.Update();
    mScrollBar.UpdateDispatch();
    sysWin.dispatchPhase();
}

void CMCCrystalBox::drawCrystalBox(nw4r::lyt::DrawInfo* di) {
    if (loaded == 0) return;
    if (state == STATE_CLOSED) return;
    drawLayout(mLayout, di, 0, 1);
    crystalInfo.DrawLayout(di);
    sortMenu.Draw(di);
    u8 lim = data.limit;
    u8 active = lim != 0 ? lim : 1;
    if (active > 1) {
        mCur09.DrawLayout(di);
    }
    mCur07.DrawLayout(di);
    mCur18A.DrawLayout(di);
    mCur11.DrawLayout(di);
    mCur16.DrawLayout(di);
    mCur18B.DrawLayout(di);
    mScrollBar.draw(di);
    sysWin.drawLayout(di);
}

void CMCCrystalBox::teardownCrystalBox() {
    CBdat::clearEntry(2);
    closeFileHandle(&mFileHandle0);
    closeFileHandle(&mFileHandle1);
    closeFileHandle(&mFileHandle2);

    if (loaded != 0) {
        loaded = 0;
        if (mLayout != 0) {
            delete mLayout;
            mLayout = 0;
        }
        releaseArcResourceAccessor(mArcAcc0);
        releaseArcResourceAccessor(mArcAcc1);
        mMemRegion1.deleteRegion();
        mMemRegion2.deleteRegion();
        sortMenu.Term();
        crystalInfo.Teardown();
        // Deactivate each placed cursor sub-object via its slot-0x0C virtual.
        mCur07.cleanup();
        mCur09.cleanup();
        mCur18A.cleanup();
        mCur11.cleanup();
        mCur16.cleanup();
        mCur18B.cleanup();
        mScrollBar.Teardown();
        sysWin.termLayout();
    }
}

int CMCCrystalBox::isCrystalBoxReady() {
    if (sortMenu.IsReady() == 0) return 0;
    if (crystalInfo.isActive() == 0) return 0;
    if (mScrollBar.isVisible() == 0) return 0;
    if (sysWin.isReady() != 0) return ready;
    return 0;
}

int CMCCrystalBox::getCrystalBoxActive() { return active; }

int CMCCrystalBox::isCrystalBoxBusy() {
    if (pairSelectOpen != 0) return 1;
    if (gridActive != 0) return 1;
    return sortMenuOpen;
}

int CMCCrystalBox::getCrystalBoxSysWin() { return sysWin.isOpened(); }

void CMCCrystalBox::openCrystalBox() {
    if (state != STATE_CLOSED) return;
    state = STATE_OPEN;
    active = 0;
    rebuildCrystalSortMenu();
    crystalInfo.OpenFromClosed();
    u8 idx = cursorCol + cursorRow * 10;
    CMCCrystalData* d = &data;
    crystalInfo.ShowItem(d->getSubCategory(idx), d->getItemObject(idx));
    rebuildCrystalGridTable();
    mScrollBar.InitRootPane(&nw4r::math::VEC3(-71.0f, 44.0f, 0.0f));
    mScrollBar.UpdateThumb(8, 0);
    mScrollBar.PlaceThumb(0);
    mScrollBar.requestScrollIn();
    playInAnim();
}

void CMCCrystalBox::closeCrystalBox() {
    if (state != STATE_READY) return;
    if (sortMenuOpen != 0) return;
    state = STATE_CLOSE_INFO;
    active = 0;
    mCur07.SetVisible(0);
    mCur09.SetVisible(0);
    mCur16.SetVisible(0);
    mCur11.SetVisible(0);
    crystalInfo.PlayOutro();
    mScrollBar.requestScrollOut();
    playInfoInAnim();
}

void CMCCrystalBox::leaveCrystalBox() {
    if (state != STATE_READY) return;
    if (sortMenuOpen != 0) return;
    state = STATE_LEAVE_START;
    active = 0;
    mCur07.SetVisible(0);
    mCur09.SetVisible(0);
    mCur16.SetVisible(0);
    mCur11.SetVisible(0);
    mScrollBar.requestScrollOut();
    crystalInfo.PlayAnim4();
    playBoxInfoAnim();
    playUISound(0x6d);
}

void CMCCrystalBox::openPairSelect() {
    if (state != STATE_READY) return;
    if (sortMenuOpen != 0) return;
    state = STATE_PAIR_OPEN;
    active = 0;
    mCur07.SetVisible(0);
    mCur09.SetVisible(0);
    mCur16.SetVisible(0);
    mCur11.SetVisible(0);
    crystalInfo.PlayAnim3A();
    playBoxAnim();
    playUISound(0x6d);
}

void CMCCrystalBox::closePairSelect() {
    if (state != STATE_READY) return;
    if (sortMenuOpen != 0) return;
    state = STATE_PAIR_CLOSE_INFO;
    active = 0;
    mCur07.SetVisible(0);
    mCur09.SetVisible(0);
    mCur16.SetVisible(0);
    mCur11.SetVisible(0);
    crystalInfo.PlayAnim3B();
    playBoxInfoAnim();
}

void CMCCrystalBox::stepCrystalBoxCursorPrev() {
    if (sysWin.isOpened() != 0) return;
    if (gridActive != 0) {
        gridCursorRow--;
        if (gridCursorRow >= 0) {
            // still inside the row block
        } else {
            gridCursorRow = 0;
            gridCursorCol--;
            if (gridCursorCol < 0) {
                if (gridCount >= 8) {
                    gridCursorRow = 7;
                    gridCursorCol = gridCount - 8;
                } else {
                    gridCursorRow = gridCount - 1;
                    gridCursorCol = 0;
                    if (gridCursorRow < 0) {
                        gridCursorRow = 0;
                    }
                }
            }
        }
        rebuildCrystalGridTable();
        refreshCrystalBoxCursors();
        mScrollBar.PlaceThumb(gridCursorCol);
        playUISound(1);
    } else if (sortMenuOpen != 0) {
        sortMenu.CursorUp();
        nw4r::math::VEC3 pos = sortMenu.GetCursorPos();
        mCur18A.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        if (pairSelectOpen != 0) return;
        if (data.count != 0 &&
            (mSelTable.mCount == 8 || hasFullSkill() ||
             (mSelTable.mCount >= 2 && data.allFlagsSet()))) {
            return;
        }
        // Step the item cursor down, wrapping -3 back to 2.
        cursorRow--;
        if (cursorRow < -2) {
            cursorRow = 2;
        }
        if (mSelTable.mCount >= 2) {
            if (cursorRow == -1) cursorRow = -2;
        } else if (mSelTable.mCount >= 1) {
            if (cursorRow < 0) cursorRow = 2;
        } else {
            if (cursorRow == -2) cursorRow = 2;
        }
        refreshCrystalBoxCursors();
        setCrystalNameLabel();
        rebuildCrystalGridTable();
        playUISound(1);
    }
}

void CMCCrystalBox::stepCrystalBoxCursorNext() {
    if (sysWin.isOpened() != 0) return;
    if (gridActive != 0) {
        s8 limit = gridCount;
        if (limit >= 8) {
            gridCursorRow++;
            if (gridCursorRow >= 8) {
                gridCursorRow = 7;
                gridCursorCol = gridCursorCol + 1;
                if (gridCursorCol > limit - 8) {
                    gridCursorRow = 0;
                    gridCursorCol = 0;
                }
            }
        } else {
            gridCursorRow++;
            if (gridCursorRow >= limit) {
                gridCursorRow = 0;
                gridCursorCol = 0;
            }
        }
        rebuildCrystalGridTable();
        refreshCrystalBoxCursors();
        mScrollBar.PlaceThumb(gridCursorCol);
        playUISound(1);
    } else if (sortMenuOpen != 0) {
        // Sort sub-menu active: scroll down one entry and move the cursor.
        sortMenu.CursorDown();
        nw4r::math::VEC3 pos = sortMenu.GetCursorPos();
        mCur18A.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        if (pairSelectOpen != 0) return;
        if (data.count != 0 &&
            (mSelTable.mCount == 8 || hasFullSkill() ||
             (mSelTable.mCount >= 2 && data.allFlagsSet()))) {
            return;
        }
        // Step the item cursor (s8 cursorRow), wrapping at 2.
        cursorRow++;
        if (cursorRow > 2) {
            cursorRow = -2;
        }
        if (mSelTable.mCount >= 2) {
            if (cursorRow == -1) cursorRow = 0;
        } else if (mSelTable.mCount >= 1) {
            if (cursorRow == -2) cursorRow = 0;
        } else {
            if (cursorRow == -2) cursorRow = -1;
        }
        refreshCrystalBoxCursors();
        setCrystalNameLabel();
        rebuildCrystalGridTable();
        playUISound(1);
    }
}

void CMCCrystalBox::stepCrystalBoxPageBack() {
    if (sysWin.isOpened() != 0) return;
    if (gridActive != 0) {
        if (gridCount >= 8) {
            gridCursorCol = gridCursorCol - 8;
            if (gridCursorCol < 0) {
                gridCursorRow = gridCursorCol + 7;
                gridCursorCol = 0;
                if (gridCursorRow < 0) {
                    gridCursorRow = 0;
                }
            }
        } else {
            gridCursorRow = 0;
            gridCursorCol = 0;
        }
        rebuildCrystalGridTable();
        refreshCrystalBoxCursors();
        mScrollBar.PlaceThumb(gridCursorCol);
        playUISound(1);
    } else if (sortMenuOpen != 0) {
        // Sort sub-menu active: page up one page and move the cursor.
        sortMenu.PageUp();
        nw4r::math::VEC3 pos = sortMenu.GetCursorPos();
        mCur18A.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        if (pairSelectOpen != 0) {
            // Window-kind path: pairStep 0 decrements the -0x2D4 byte, pairStep
            // 1 (with enough room) decrements -0x2D5 and re-syncs them, then
            // enters state 11 and plays back animation 12.
            if (pairStep == 2) return;
            u8 g = getPartyCount();
            if (pairStep == 0) {
                mainMember--;
                if (mainMember < 0) {
                    mainMember = g - 1;
                }
                showPairInfo();
                playUISound(1);
            } else if (pairStep == 1) {
                if (g <= 2) return;
                partner--;
                if (partner < 0) {
                    partner = g - 1;
                }
                if (partner == mainMember) {
                    partner--;
                    if (partner < 0) {
                        partner = g - 1;
                    }
                }
                showPairInfo();
                state = STATE_PARTNER_CHANGE;
                playPartnerChangeAnim();
                playUISound(1);
            }
        } else {
            // Item cursor path: skip the -2 sentinel; at -1 the countdown
            // reloads the whole list (no sound), otherwise -0x2CC counts
            // down to 9.
            if (cursorRow == -2) return;
            if (cursorRow == -1) {
                prevRankTab();
                refreshCrystalBoxCursors();
            } else {
                if (cursorCol == 0) {
                    cursorCol = 9;
                    prevCrystalPage();
                    refreshCrystalBoxCursors();
                } else {
                    cursorCol--;
                    if (cursorCol < 0) {
                        cursorCol = 9;
                    }
                    refreshCrystalBoxCursors();
                    setCrystalNameLabel();
                    rebuildCrystalGridTable();
                }
                playUISound(1);
            }
        }
    }
}

void CMCCrystalBox::pageCrystalBoxCursorFwd() {
    if (sysWin.isOpened() != 0) return;
    if (gridActive != 0) {
        s8 lim = gridCount;
        if (lim >= 8) {
            gridCursorCol = gridCursorCol + 8;
            if (gridCursorCol > lim - 8) {
                gridCursorRow = gridCursorCol - (lim - 8);
                gridCursorCol = gridCount - 8;
                if (gridCursorRow >= 8) {
                    gridCursorRow = 7;
                }
            }
        } else {
            gridCursorRow = gridCount - 1;
            gridCursorCol = 0;
            if (gridCursorRow < 0) {
                gridCursorRow = 0;
            }
        }
        rebuildCrystalGridTable();
        refreshCrystalBoxCursors();
        mScrollBar.PlaceThumb(gridCursorCol);
        playUISound(1);
    } else if (sortMenuOpen != 0) {
        // Sort sub-menu active: page down one page and move the cursor.
        sortMenu.PageDown();
        nw4r::math::VEC3 pos = sortMenu.GetCursorPos();
        mCur18A.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        if (pairSelectOpen != 0) {
            // Window-kind path: pairStep 0 increments -0x2D4 (wrapping at g);
            // pairStep 1 increments -0x2D5 (also wrapping) and re-syncs the
            // pair when equal, then enters state 11 and plays animation 12.
            if (pairStep == 2) return;
            u8 g = getPartyCount();
            if (pairStep == 0) {
                mainMember++;
                if (mainMember >= g) {
                    mainMember = 0;
                }
                showPairInfo();
                playUISound(1);
            } else if (pairStep == 1) {
                if (g <= 2) return;
                partner++;
                if (partner >= g) {
                    partner = 0;
                }
                if (partner == mainMember) {
                    partner++;
                    if (partner >= g) {
                        partner = 0;
                    }
                }
                showPairInfo();
                state = STATE_PARTNER_CHANGE;
                playPartnerChangeAnim();
                playUISound(1);
            }
        } else {
            // Item cursor path: at -1 reload the list, otherwise -0x2CC
            // counts up and wraps at 10.
            if (cursorRow == -2) return;
            if (cursorRow == -1) {
                nextRankTab();
                refreshCrystalBoxCursors();
            } else {
                if (cursorCol == 9) {
                    cursorCol = 0;
                    nextCrystalPage();
                    refreshCrystalBoxCursors();
                } else {
                    cursorCol++;
                    if (cursorCol >= 10) {
                        cursorCol = 0;
                    }
                    refreshCrystalBoxCursors();
                    setCrystalNameLabel();
                    rebuildCrystalGridTable();
                }
                playUISound(1);
            }
        }
    }
}

void CMCCrystalBox::nextCrystalPage() {
    if (sysWin.isOpened() != 0) return;
    if (sortMenuOpen != 0) return;
    if (pairSelectOpen != 0) return;
    if (cursorRow == -2) return;

    data.nextPage();
    updateBoxSlots();
    setCrystalNameLabel();
    rebuildCrystalGridTable();
    playUISound(0xa);
}

void CMCCrystalBox::prevCrystalPage() {
    if (sysWin.isOpened() != 0) return;
    if (sortMenuOpen != 0) return;
    if (pairSelectOpen != 0) return;
    if (cursorRow == -2) return;

    data.prevPage();
    updateBoxSlots();
    setCrystalNameLabel();
    rebuildCrystalGridTable();
    playUISound(0xa);
}
void CMCCrystalBox::toggleCrystalSortMenu() {
    if (sysWin.isOpened() != 0) return;
    if (gridActive != 0) return;
    if (pairSelectOpen != 0) return;
    if (cursorRow == -2) return;
    if (sortMenuOpen != 0) {
        if (sortMenu.IsIdle() == 0) return;
        refreshCrystalBoxCursors();
        mCur07.SetVisible(1);
        mCur18A.SetVisible(0);
        sortMenu.Close();
        sortMenuOpen = 0;
        playUISound(6);
    } else {
        if (sortMenu.IsIdle() == 0) return;
        nw4r::lyt::Pane* sub = mLayout->GetRootPane();
        nw4r::math::VEC3 local = ScalePaneWorldPos(sub->FindPaneByName("nul_sort", 1),
                      sub->FindPaneByName("nul_proportion", 1), sub);
        sortMenu.SetPos(&local);
        sortMenu.SetSelect((sortCursor + sortTop));
        nw4r::math::VEC3 pos = sortMenu.GetCursorPos();
        mCur18A.setRootPaneTranslate(&pos);
        mCur18A.SetVisible(1);
        mCur07.SetVisible(0);
        sortMenu.Open();
        sortMenuOpen = 1;
        unk2CF = 0;
        playUISound(3);
    }
}

void CMCCrystalBox::cancelCrystalBox(int a) {
    if (sortMenu.IsIdle() == 0) return;
    if (sysWin.isOpened() != 0) {
        if (sysWin.isActive() == 0) {
            return;
        }
        sysWin.advancePhase3();
        if (gridActive != 0) {
            mCur18B.SetVisible(1);
        }
    } else if (gridActive != 0) {
        gridActive = 0;
        gridCursorRow = 0;
        gridCursorCol = 0;
        refreshCrystalBoxCursors();
        rebuildCrystalGridTable();
    } else if (sortMenuOpen != 0) {
        refreshCrystalBoxCursors();
        mCur07.SetVisible(1);
        mCur18A.SetVisible(0);
        sortMenu.Close();
        sortMenuOpen = 0;
    } else if (pairSelectOpen != 0) {
        if (state != STATE_READY) return;
        if (pairStep == 0) {
            pairSelectOpen = 0;
            active = 0;
        } else {
            pairStep = (pairStep - 1);
            showPairInfo();
            refreshCrystalBoxCursors();
            if (pairStep == 0) {
                state = STATE_PARTNER_OUT;
                playPartnerOutAnim();
            }
            mLayout->GetRootPane()->FindPaneByName("pic_msk01", 1)->SetVisible(true);
        }
    } else {
        u16 count = data.count;
        u8 placed = mSelTable.mCount;
        CMCCrystalSelTable* selTable = &mSelTable;
        // Take the crystal placed last out again and move the cursor back to it.
        if (count != 0 && (placed == 8 || hasFullSkill() || data.allFlagsSet())) {
            CItemData* item = selTable->getSelectEntry();
            CMCCrystalData* d = &data;
            u8 cur = d->current;
            u8 last = ((u8)(cur + 1) - 1);
            bool found = false;
            for (u8 page = 0; page < 10; page++) {
                d->current = page;
                for (u8 slot = 0; slot < 30; slot++) {
                    if (d->getItemObject(slot) == item) {
                        d->setFlag(slot, false);
                        cursorRow = slot != 0 ? slot / 10 : 0;
                        cursorCol = slot != 0 ? slot - cursorRow * 10 : 0;
                        refreshCrystalBoxCursors();
                        d->current = page;
                        found = true;
                        break;
                    }
                }
                if (found) break;
            }
            selTable->release();
            if (!found) d->current = last;
            updateBoxSlots();
            setCrystalNameLabel();
            updatePlacedSlots();
            rebuildCrystalGridTable();
        } else if (placed == 0) {
            active = 0;
        } else {
            CItemData* item = selTable->getSelectEntry();
            CMCCrystalData* d = &data;
            u8 cur = d->current;
            u8 last = ((u8)(cur + 1) - 1);
            bool found = false;
            for (u8 page = 0; page < 10; page++) {
                d->current = page;
                for (u8 slot = 0; slot < 30; slot++) {
                    if (d->getItemObject(slot) == item) {
                        d->setFlag(slot, false);
                        cursorRow = slot != 0 ? slot / 10 : 0;
                        cursorCol = slot != 0 ? slot - cursorRow * 10 : 0;
                        refreshCrystalBoxCursors();
                        d->current = page;
                        found = true;
                        break;
                    }
                }
                if (found) break;
            }
            selTable->release();
            if (!found) d->current = last;
            updateBoxSlots();
            setCrystalNameLabel();
            updatePlacedSlots();
            rebuildCrystalGridTable();
        }
        mLayout->GetRootPane()->FindPaneByName("pic_msk00", 1)->SetVisible(selTable->mCount < 2);
    }
    if (a != 0) playUISound(6);
}

CItemData* CMCCrystalSelTable::getSelectEntry() {
    if (mCount == 0) return 0;
    return mItems[mOrder[mTop - 1]];
}

void CMCCrystalSelTable::release() {
    // Unclaim the item placed by the last step and drop the step.
    if (mCount == 0) return;

    if (mItems[mOrder[mTop - 1]] == 0) return;

    mItems[mOrder[mTop - 1]] = 0;
    u8 cnt = mCount;
    mCount = cnt - 1;
    // Clear the last placement slot, then pop the step: the post-decrement
    // supplies the pre-drop index to the array store.
    mOrder[mTop--] = -1;
    buildIdList();
}

// Adds up the skill values of the placed crystals and lists the skill ids, highest
// value first.
void CMCCrystalSelTable::buildIdList() {
    CMCCrystalIdCount pairs[32];
    u8 n = 0;

    // Add up the skill values of the placed crystals per skill id.
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = mItems[i];
        if (item == 0) continue;
        for (u8 j = 0; j < 4; j++) {
            u32 id = CItem_initItemImplInstances(item)->getSlotSkillId(item, j);
            if ((u16)id == 0) continue;
            int value = CItem_initItemImplInstances(item)->getSlotSkillValue(item, j);
            bool found = false;
            for (u8 k = 0; k < n; k++) {
                CMCCrystalIdCount& pair = pairs[k];
                if (pair.id == (u16)id) {
                    pair.count = pair.count + value;
                    found = true;
                    break;
                }
            }
            if (!found) {
                pairs[n].id = id;
                pairs[n].count = value;
                n++;
            }
        }
    }

    // Largest total first.
    for (u8 i = 0; i < n - 1; i++) {
        for (u8 j = 0; j < n - 1 - i; j++) {
            CMCCrystalIdCount* a = &pairs[j];
            CMCCrystalIdCount* b = &pairs[j + 1];
            if (a->count < b->count) {
                CMCCrystalIdCount t(*a);
                *a = CMCCrystalIdCount(*b);
                *b = CMCCrystalIdCount(t);
            }
        }
    }

    mIdCount = 0;
    if (n != 0) {
        mIds[mIdCount++] = pairs[0].id;
        for (u8 k = 1; k < n; k++) {
            mIds[mIdCount++] = pairs[k].id;
        }
    }
}

void CMCCrystalBox::handleCrystalBoxConfirm()
{
    if (sysWin.isOpened() != 0) {
        if (sysWin.isActive() == 0) return;
        sysWin.advancePhase3();
        if (gridActive != 0) {
            mCur18B.SetVisible(1);
        }
    } else if (gridActive != 0) {
        return;
    } else if (sortMenuOpen != 0) {
        if (sortMenu.IsIdle() == 0) return;
        u8 sel = sortMenu.GetSelect();
        CItemBlock_setFlag120EC(9, sel);
        sortCursor = sortMenu.GetCursor();
        sortTop = sortMenu.GetTop();
        cancelCrystalBox(0);
        CMCCrystalData* data = &this->data;
        data->sortIdOrder();
        if ((CItemBlock_getFlag120EC(9) & 0xffffU) == 0) {
            data->sortKeyOrder();
        }
        cursorCol = 0;
        if (cursorRow > 0) {
            cursorRow = 0;
        }
        refreshCrystalBoxCursors();
        data->current = 0;
        updateBoxSlots();
        setCrystalNameLabel();
        rebuildCrystalSortMenu();
        rebuildCrystalGridTable();
        playUISound(3);
    } else if (pairSelectOpen != 0) {
        if (state != STATE_READY) return;
        if (pairStep == 2) {
            pairSelectOpen = 0;
            active = 0;
        } else {
            pairStep = pairStep + 1;
            if (pairStep == 1) {
                partner = mainMember + 1;
                if (partner >= getPartyCount()) {
                    partner = 0;
                }
            }
            showPairInfo();
            refreshCrystalBoxCursors();
            if (pairStep == 1) {
                state = STATE_PARTNER_IN;
                playPartnerInAnim();
            }
            if (pairStep >= 2) {
                mLayout->GetRootPane()->FindPaneByName("pic_msk01", 1)->SetVisible(false);
            }
        }
        playUISound(3);
    } else {
        if (cursorRow == -1) return;
        if (cursorRow != -2) {
            u8 idx = cursorCol + cursorRow * 10;
            CMCCrystalData* data = &this->data;
            CItemData* item = data->getItemObject(idx);
            if (item == 0) return;
            CMCCrystalSelTable* table = &mSelTable;
            if (data->getFlag(idx)) {
                table->removeItem(item);
                data->setFlag(idx, false);
            } else {
                table->addItem(item);
                data->setFlag(idx, true);
            }

            refreshCrystalBoxName();
            updatePlacedSlots();
            if (table->mCount >= 8 || hasFullSkill() || data->allFlagsSet()) {
                if (table->mCount >= 2) {
                    cursorRow = -2;
                    refreshCrystalBoxCursors();
                }
            }
            mLayout->GetRootPane()->FindPaneByName("pic_msk00", 1)->SetVisible(table->mCount < 2);
            setCrystalNameLabel();
            rebuildCrystalGridTable();
        } else {
            pairSelectOpen = 1;
            active = 0;
        }
        playUISound(3);
    }
}

u8 CMCCrystalBox::getMainMember() { return mainMember; }

u8 CMCCrystalBox::getPartner() { return partner; }

// Adds up the skill values of the placed crystals for the furnace and takes the
// crystals out of the inventory.
CMCCrystalParamTable* CMCCrystalBox::rebuildCrystalBoxSelTable() {
    mParamTable = CMCCrystalParamTable();

    u8 n = 0;
    CMCCrystalBoxParam params[32];
    for (u8 i = 0; i < 32; i++) {
        params[i] = CMCCrystalBoxParam();
    }

    // Add up the skill values of the placed crystals per skill id.
    CMCCrystalSelTable* table = &mSelTable;
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = table->getItem(i);
        if (item == 0 || item->field_00 == 0) continue;
        for (u8 j = 0; j < 4; j++) {
            u16 id = CItem_initItemImplInstances(item)->getSlotSkillId(item, j);
            if ((int)id <= 0) continue;
            int value = CItem_initItemImplInstances(item)->getSlotSkillValue(item, j);
            bool found = false;
            for (u8 k = 0; k < n; k++) {
                CMCCrystalBoxParam& param = params[k];
                if (param.m0 == (int)id) {
                    param.m2 = param.m2 + value;
                    found = true;
                    break;
                }
            }
            if (!found) {
                params[n++] = CMCCrystalBoxParam(id, value);
            }
        }
    }

    // Largest total first.
    for (u8 i = 0; i < n - 1; i++) {
        for (u8 j = 0; j < n - 1 - i; j++) {
            CMCCrystalBoxParam* a = &params[j];
            CMCCrystalBoxParam* b = &params[j + 1];
            if (a->m2 < b->m2) {
                CMCCrystalBoxParam t(*a);
                *a = CMCCrystalBoxParam(*b);
                *b = CMCCrystalBoxParam(t);
            }
        }
    }

    for (u8 i = 0; i < n; i++) {
        mParamTable.mSlots[mParamTable.mCount++] = CMCCrystalBoxParam(params[i].m0, params[i].m2);
    }

    // The new crystal takes the rank of the first placed one.
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = table->getItem(i);
        if (item == 0 || item->field_00 == 0) continue;
        mParamTable.mItemId = CItem_initItemImplInstances(item)->getRank(item);
        break;
    }
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = table->getItem(i);
        if (item == 0 || item->field_00 == 0) continue;
        CItem_initItemImplInstances(item)->clear(item);
    }

    return &mParamTable;
}

void CMCCrystalBox::nextRankTab() {
    if (sortMenuOpen != 0) return;
    if (pairSelectOpen != 0) return;

    // Countdown timer at +0x14F2 increments; when it exceeds +0x14F1 it wraps to 0.
    rankTab++;
    if (rankTab >= rankTabCount) {
        rankTab = 0;
    }

    updateRankTabs(0);
    refreshCrystalBoxName();
    playUISound(0x70);
}

void CMCCrystalBox::prevRankTab() {
    if (sortMenuOpen != 0) return;
    if (pairSelectOpen != 0) return;

    // Countdown timer at +0x14F2; when it wraps sub-range, reload from +0x14F1.
    rankTab--;
    if (rankTab < 0) {
        rankTab = rankTabCount - 1;
    }

    updateRankTabs(1);
    refreshCrystalBoxName();
    playUISound(0x70);
}

void CMCCrystalBox::initRankTabs() {
    char bufA[0x20];
    char bufB[0x20];
    int val;
    u8 idx;
    tabRanks[0] = 1;
    tabRanks[1] = 2;
    tabRanks[2] = 3;
    tabRanks[3] = 4;
    tabRanks[4] = 5;
    rankTabCount = 5;
    u8 i;
    for (i = 0; i < 5; i++) {
        val = i + 1;
        sprintf(bufA, "pic_tbbcon%02d", val);
        sprintf(bufB, "pic_tbbcof%02d", val);
        idx = i;
        bool selVis = false;
        bool otherVis = false;
        if (tabRanks[idx] != 0) {
            if (idx == rankTab) {
                selVis = true;
                otherVis = false;
            } else {
                selVis = false;
                otherVis = true;
            }
        }
        mLayout->GetRootPane()->FindPaneByName(bufA, 1)->SetVisible(selVis);
        mLayout->GetRootPane()->FindPaneByName(bufB, 1)->SetVisible(otherVis);
    }
    updateRankTabs(0);
}

void CMCCrystalBox::showSkillHelp() {
    if (sortMenu.IsOpen() != 0) return;
    if (cursorRow == -1) return;

    if (mSelTable.mCount == 0) {
        if (sysWin.isOpened() != 0) {
            // Window already open: keep it alive while the crystal animates.
            if (gridActive == 0) return;
            if (sysWin.isActive() == 0) return;
            sysWin.advancePhase3();
            if (gridActive == 0) return;
            mCur18B.SetVisible(1);
            return;
        }
        // No window: only open it when a crystal exists at the current slot.
        if (data.getItemObject(
                          (cursorCol + cursorRow * 10)) == 0) {
            playUISound(5);
            return;
        }
    }

    if (gridActive != 0) {
        if (sysWin.isOpened() != 0) {
            // Window already open: keep it alive while the crystal animates.
            if (sysWin.isActive() == 0) return;
            sysWin.advancePhase3();
            if (gridActive == 0) return;
            mCur18B.SetVisible(1);
            return;
        }
        if (cursorCrystalId != 0) {
            char* msg = BdatGetPtrDirect(gpCrystalBoxSkillBdat,
                                      "help", cursorCrystalId);
            sysWin.switchKindPane(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);
            sysWin.setKindContent(msg, 0);
            sysWin.applyKind(1);
            sysWin.openPhase1();
            mCur18B.SetVisible(0);
            return;
        }
        playUISound(5);
        return;
    }

    // First open: mark active and refresh the list.
    if (sysWin.isOpened() != 0) return;
    gridActive = 1;
    gridCursorRow = 0;
    gridCursorCol = 0;
    refreshCrystalBoxCursors();
    rebuildCrystalGridTable();
    playUISound(2);
}

int CMCCrystalBox::getCrystalBoxAction() {
    if (sysWin.isOpened() != 0) return 0x0;
    if (sortMenu.IsOpen() != 0) return 0x32;
    if (gridActive != 0) return 0x36;
    if (cursorRow == -1) return 0x35;
    if (cursorRow == -2) return 0x34;
    u8 idx = cursorCol + cursorRow * 10;
    if (data.getFlag(idx) != 0) return 0x33;
    return 0x30 + (mSelTable.mCount != 0);
}

void CMCCrystalBox::deselectCrystalBoxItem() {
    if (sysWin.isOpened() != 0) return;
    if (gridActive != 0) return;
    if (sortMenuOpen != 0) return;
    if (pairSelectOpen != 0) return;
    if (mSelTable.mCount != 0) return;
    cursorRow = -1;
    refreshCrystalBoxCursors();
    setCrystalNameLabel();
    rebuildCrystalGridTable();
    playUISound(0x2);
}

void CMCCrystalBox::stepOpen() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        state = STATE_OPEN_INFO;
        playInfoInAnim();
    }
}

void CMCCrystalBox::stepOpenInfo() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) == 0) return;
    state = STATE_READY;
    playRecommendAnim();
    active = 1;
    mCur07.SetVisible(1);
    mCur09.SetVisible(1);
    refreshCrystalBoxCursors();
}

void CMCCrystalBox::stepCloseInfo() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        playInAnim();
        state = STATE_CLOSE;
    }
}

void CMCCrystalBox::stepClose() {
    if (AnimRewindFrame(mAnimIn, 1.0f) == 0) return;
    active = 1;
    state = STATE_CLOSED;
    mCur07.SetVisible(0);
}

void CMCCrystalBox::stepLeave() {
    if (advanceAnimTransform(mAnimOut, 1.0f) == 0) return;
    active = 1;
    state = STATE_CLOSED;
    mCur07.SetVisible(0);
}

void CMCCrystalBox::stepPairOpen() {
    if (advanceAnimTransform(mAnimBox, 1.0f) != 0) {
        state = STATE_PAIR_OPEN_INFO;
        playBoxInfoAnim();
    }
}

void CMCCrystalBox::stepPairOpenInfo() {
    if (advanceAnimTransform(mAnimBoxInfo, 1.0f) == 0) return;
    active = 1;
    refreshCrystalBoxCursors();
    state = STATE_READY;
}

void CMCCrystalBox::stepPartnerIn() {
    if (advanceAnimTransform(mAnimPartnerIn, 1.0f) != 0) {
        state = STATE_READY;
    }
}

void CMCCrystalBox::stepPartnerChange() {
    if (advanceAnimTransform(mAnimPartnerChange, 1.0f) == 0) return;
    state = STATE_READY;
    mAnimPartnerChange->SetFrame(0.0f);
}

void CMCCrystalBox::stepPartnerOut() {
    if (advanceAnimTransform(mAnimPartnerOut, 1.0f) != 0) {
        state = STATE_READY;
    }
}

void CMCCrystalBox::stepPairCloseInfo() {
    if (AnimRewindFrame(mAnimBoxInfo, 1.0f) == 0) return;
    state = STATE_PAIR_CLOSE;
    playBoxAnim();
}

void CMCCrystalBox::stepPairClose() {
    if (AnimRewindFrame(mAnimBox, 1.0f) == 0) return;
    active = 1;
    data.current = 0;
    refreshCrystalBoxName();
    mLayout->Animate(0);
    playRecommendAnim();
    refreshCrystalBoxCursors();
    mCur09.SetVisible(1);
    state = STATE_READY;
}

// Runs after every file; does its work once the last of the three has arrived.
void CMCCrystalBox::loadCrystalBoxArchive() {
    if (mLayout == 0 || mArcAcc1 == 0 || gpCrystalBoxSkillBdat == 0) {
        return;
    }
    updatePartyList(1);
    initRankTabs();
    data.collectByTarget(tabRanks[rankTab]);
    mSelTable = CMCCrystalSelTable();

    refreshCrystalBoxName();
    updatePlacedSlots();
    ready = 1;
    loaded = 1;
}

void CMCCrystalBox::setBoxSlotBase(u16 id, CItemData* item, u8 i) {
    CItemData* it = item != 0 ? item : 0;
    TPLPalette* tex = 0;
    if (it != 0) {
        CItemImpl* inst = CItem_initItemImplInstances(it);
        if ((u16)inst->isCylinder(it) == 0) {
            if (it->IsKind9State2() != 0) {
                tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg', MakeTplNameSysFile(0x155), 0));
            } else {
                const char* m = 0;
                switch (it->mByte7.mAtr) {
                case 4: m = MakeTplNameSysFile(0x144); break;
                case 5: m = MakeTplNameSysFile(0x145); break;
                case 6: m = MakeTplNameSysFile(0x146); break;
                case 7: m = MakeTplNameSysFile(0x147); break;
                case 8: m = MakeTplNameSysFile(0x148); break;
                case 9: m = MakeTplNameSysFile(0x149); break;
                }
                if (m != 0) {
                    tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg', m, 0));
                } else {
                    tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
                }
            }
        } else {
            const char* m = 0;
            switch (it->mByte7.mAtr) {
            case 4: m = MakeTplNameSysFile(0x144); break;
            case 5: m = MakeTplNameSysFile(0x145); break;
            case 6: m = MakeTplNameSysFile(0x146); break;
            case 7: m = MakeTplNameSysFile(0x147); break;
            case 8: m = MakeTplNameSysFile(0x148); break;
            case 9: m = MakeTplNameSysFile(0x149); break;
            }
            if (m != 0) {
                tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg', m, 0));
            } else {
                tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
            }
        }
    }
    if (tex == 0) {
        if (id != 0) {
            tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg',
                          MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon_base",
                                                       id)),
                          0));
            if (tex == 0) {
                tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
        }
    }
    if (tex != 0) {
        char buf[0x20];
        sprintf(buf, "pic_btnbs%02d", i + 1);
        PaneSetTexPaletteByName(mLayout, buf, tex);
    }
}

void CMCCrystalBox::setPlacedSlotBase(u16 id, CItemData* item, u8 i) {
    CItemData* it = item != 0 ? item : 0;
    TPLPalette* tex = 0;
    if (it != 0) {
        CItemImpl* inst = CItem_initItemImplInstances(it);
        if ((u16)inst->isCylinder(it) == 0) {
            if (it->IsKind9State2() != 0) {
                tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg', MakeTplNameSysFile(0x155), 0));
            } else {
                const char* m = 0;
                switch (it->mByte7.mAtr) {
                case 4: m = MakeTplNameSysFile(0x144); break;
                case 5: m = MakeTplNameSysFile(0x145); break;
                case 6: m = MakeTplNameSysFile(0x146); break;
                case 7: m = MakeTplNameSysFile(0x147); break;
                case 8: m = MakeTplNameSysFile(0x148); break;
                case 9: m = MakeTplNameSysFile(0x149); break;
                }
                if (m != 0) {
                    tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg', m, 0));
                } else {
                    tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
                }
            }
        } else {
            const char* m = 0;
            switch (it->mByte7.mAtr) {
            case 4: m = MakeTplNameSysFile(0x144); break;
            case 5: m = MakeTplNameSysFile(0x145); break;
            case 6: m = MakeTplNameSysFile(0x146); break;
            case 7: m = MakeTplNameSysFile(0x147); break;
            case 8: m = MakeTplNameSysFile(0x148); break;
            case 9: m = MakeTplNameSysFile(0x149); break;
            }
            if (m != 0) {
                tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg', m, 0));
            } else {
                tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
            }
        }
    }
    if (tex == 0) {
        if (id != 0) {
            tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg',
                          MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon_base",
                                                       id)),
                          0));
            if (tex == 0) {
                tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
        }
    }
    if (tex != 0) {
        char buf[0x20];
        sprintf(buf, "pic_setbs%02d", i + 1);
        PaneSetTexPaletteByName(mLayout, buf, tex);
    }
}

void CMCCrystalBox::setBoxSlotIcon(u16 id, CItemData* item, u8 i) {
    CItemData* it = item != 0 ? item : 0;
    TPLPalette* tex = 0;
    if (it != 0) {
        CItemImpl* inst = CItem_initItemImplInstances(it);
        if ((u16)inst->isCylinder(it) == 0) {
            if (it->IsKind9State2() != 0 || it->IsKind9State1() != 0 ||
                it->mWord.mKind == 9) {
                const char* m = 0;
                switch ((u16)CItem_initItemImplInstances(it)
                            ->getRank(it)) {
                case 1: m = MakeTplNameSysFile(0x191); break;
                case 2: m = MakeTplNameSysFile(0x190); break;
                case 3: m = MakeTplNameSysFile(0x18f); break;
                case 4: m = MakeTplNameSysFile(0x18e); break;
                case 5: m = MakeTplNameSysFile(0x18d); break;
                }
                if (m != 0) {
                    tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg', m, 0));
                } else {
                    tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
                }
            }
        } else {
            const char* m = 0;
            switch ((u16)CItem_initItemImplInstances(it)
                        ->getRank(it)) {
            case 1: m = MakeTplNameSysFile(0x19c); break;
            case 2: m = MakeTplNameSysFile(0x19b); break;
            case 3: m = MakeTplNameSysFile(0x19a); break;
            case 4: m = MakeTplNameSysFile(0x199); break;
            case 5: m = MakeTplNameSysFile(0x198); break;
            }
            if (m != 0) {
                tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg', m, 0));
            } else {
                tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
            }
        }
    }
    if (tex == 0) {
        if (id != 0) {
            tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg',
                          MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon",
                                                       id)),
                          0));
            if (tex == 0) {
                tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
        }
    }
    if (tex != 0) {
        char buf[0x20];
        int i1 = i + 1;
        sprintf(buf, "pic_icon%02d", i1);
        PaneSetTexPaletteByName(mLayout, buf, tex);
        const char* cap = 0;
        if (it != 0) {
            u32 cnt = CItem_initItemImplInstances(it)
                          ->getRank(it);
            cap = BdatTouchStringCell("MNU_item", "name",
                                30 - ((u8)cnt - 1));
        }
        sprintf(buf, "txt_num%02d", i1);
        LayoutSetTextBoxFmtValue(mLayout, buf, cap, 0);
    }
}

void CMCCrystalBox::setPlacedSlotIcon(u16 id, CItemData* item, u8 i) {
    CItemData* it = item != 0 ? item : 0;
    TPLPalette* tex = 0;
    if (it != 0) {
        CItemImpl* inst = CItem_initItemImplInstances(it);
        if ((u16)inst->isCylinder(it) == 0) {
            if (it->IsKind9State2() != 0 || it->IsKind9State1() != 0 ||
                it->mWord.mKind == 9) {
                const char* m = 0;
                switch ((u16)CItem_initItemImplInstances(it)
                            ->getRank(it)) {
                case 1: m = MakeTplNameSysFile(0x191); break;
                case 2: m = MakeTplNameSysFile(0x190); break;
                case 3: m = MakeTplNameSysFile(0x18f); break;
                case 4: m = MakeTplNameSysFile(0x18e); break;
                case 5: m = MakeTplNameSysFile(0x18d); break;
                }
                if (m != 0) {
                    tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg', m, 0));
                } else {
                    tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
                }
            }
        } else {
            const char* m = 0;
            switch ((u16)CItem_initItemImplInstances(it)
                        ->getRank(it)) {
            case 1: m = MakeTplNameSysFile(0x19c); break;
            case 2: m = MakeTplNameSysFile(0x19b); break;
            case 3: m = MakeTplNameSysFile(0x19a); break;
            case 4: m = MakeTplNameSysFile(0x199); break;
            case 5: m = MakeTplNameSysFile(0x198); break;
            }
            if (m != 0) {
                tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg', m, 0));
            } else {
                tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
            }
        }
    }
    if (tex == 0) {
        if (id != 0) {
            tex = static_cast<TPLPalette*>(mArcAcc1->GetResource('timg',
                          MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon",
                                                       id)),
                          0));
            if (tex == 0) {
                tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
            }
        } else {
            tex = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
        }
    }
    if (tex != 0) {
        char buf[0x20];
        int i1 = i + 1;
        sprintf(buf, "pic_seticon%02d", i1);
        PaneSetTexPaletteByName(mLayout, buf, tex);
        const char* cap = 0;
        if (it != 0) {
            u32 cnt = CItem_initItemImplInstances(it)
                          ->getRank(it);
            cap = BdatTouchStringCell("MNU_item", "name",
                                30 - ((u8)cnt - 1));
        }
        sprintf(buf, "txt_num_set%02d", i1);
        LayoutSetTextBoxFmtValue(mLayout, buf, cap, 0);
    }
}

void CMCCrystalBox::refreshCrystalBoxName() {
    CMCCrystalData* d = &data;
    if (mSelTable.mCount == 0) {
        d->collectByTarget(tabRanks[rankTab]);
    }
    u8 pages = d->getPageCount();
    setLayoutTextBoxNumber(mLayout, "txt_pg01", pages);
    updateBoxSlots();
    setCrystalNameLabel();
    rebuildCrystalSortMenu();
    crystalInfo.isActive();
}

void CMCCrystalBox::updateBoxSlots() {
    CMCCrystalData* d = &data;
    u8 active = d->getPageCount();
    char buf[0x20];
    char buf2[0x20];
    if (active > 1) {
        // Row-count header pane plus the ten per-row number panes.
        mLayout->GetRootPane()->FindPaneByName(
                          "nul_pg", 1)->SetVisible(true);
        for (u8 n = 0; n < 10; n++) {
            sprintf(buf, "pic_pghole%02d", n + 1);
            mLayout->GetRootPane()->FindPaneByName(
                              buf, 1)->SetVisible(n < active);
        }
        setLayoutTextBoxNumber(mLayout,
                      "txt_pg00", (u8)(d->current + 1));
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName(
                "pic_pghole_on", 1);
        nw4r::math::VEC3 vec = sizePaneTranslate;
        // The page dots are centred; the marker moves one dot width per page.
        vec.x = vec.x + (16.0f * (u8)(10 - active) + 16.0f * ((u8)(d->current + 1) - 1));
        pane->SetTranslate(vec);
    } else {
        mLayout->GetRootPane()->FindPaneByName(
                          "nul_pg", 1)->SetVisible(false);
    }
    for (u8 i = 0; i < 0x1E; i++) {
        u16 v = d->getSubCategory(i);
        CItemData* obj = d->getItemObject(i);
        setBoxSlotBase(v, obj, i);
        setBoxSlotIcon(v, obj, i);
        sprintf(buf2, "pic_off%02d", i + 1);
        mLayout->GetRootPane()->FindPaneByName(
                          buf2, 1)->SetVisible(d->getFlag(i));
        // Grey out slots whose crystal is not among the currently held page
        // slots (field_14AA); the second state call returning 0 means the
        // slot is empty this page.
        bool found = false;
        if (!d->getFlag(i)) {
            for (u8 k = 0; k < mSelTable.mIdCount; k++) {
                u16 id = mSelTable.getId(k);
                if (obj != 0) {
                    for (u8 j = 0; j < 4; j++) {
                        if (id == (u16)CItem_initItemImplInstances(obj)->getSlotSkillId(obj, j)) {
                            found = true;
                            break;
                        }
                    }
                    if (found) break;
                }
            }
        }
        sprintf(buf2, "pic_rcm%02d_00", i + 1);
        mLayout->GetRootPane()->FindPaneByName(
                          buf2, 1)->SetVisible(found);
        sprintf(buf2, "pic_rcm%02d_01", i + 1);
        mLayout->GetRootPane()->FindPaneByName(
                          buf2, 1)->SetVisible(found);
    }
}

void CMCCrystalBox::setCrystalNameLabel() {
    CItemData* q;
    u16 p;
    u8 idx = cursorCol + cursorRow * 10;
    CMCCrystalData* d = &data;
    char* name = d->getItemName(idx);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_name", name, 0);
    if (crystalInfo.isActive() != 0) {
        if (cursorRow < 3) {
            q = d->getItemObject(idx);
            p = d->getSubCategory(idx);
            crystalInfo.ShowItem(p, q);
        } else {
            crystalInfo.ShowItem(0, 0);
        }
    }
}

void CMCCrystalBox::refreshCrystalBoxCursors() {
    char craftName[0x20];
    char tabName[0x20];
    char slotName[0x20];
    char faceName[0x20];
    char startName[0x20];
    bool selectable;
    if (gridActive != 0) {
        mCur18B.setRootPaneTranslate(&crystalInfo.GetListPanePos((u8)gridCursorRow));
        mCur18B.SetVisible(1);
        mCur07.SetVisible(0);
        mCur16.SetVisible(0);
        mCur11.SetVisible(0);
    } else {
        mCur18B.SetVisible(0);
        if (pairSelectOpen == 0) {
            if (cursorRow == -2) {
                // sort-menu path: page label + the two panes into +0xCC.
                sprintf(craftName, "nul_button");
                nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(craftName, 1);
                nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                mCur16.setRootPaneTranslate(&ScalePaneWorldPos(paneA, paneB, mLayout->GetRootPane()));
                mCur16.SetVisible(1);
                mCur07.SetVisible(0);
            } else if (cursorRow == -1) {
                // countdown path: ticker + 1 into +0x6C.
                sprintf(tabName, "pic_cat%02d", rankTab + 1);
                nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(tabName, 1);
                nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                mCur07.setRootPaneTranslate(&ScalePaneWorldPos(paneA, paneB, mLayout->GetRootPane()));
                mCur07.SetVisible(1);
                mCur16.SetVisible(0);
            } else {
                // normal path: the current crystal index + 1 into +0x6C.
                sprintf(slotName, "pic_icon%02d",
                        cursorCol + cursorRow * 10 + 1);
                nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(slotName, 1);
                nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                mCur07.setRootPaneTranslate(&ScalePaneWorldPos(paneA, paneB, mLayout->GetRootPane()));
                mCur07.SetVisible(1);
                mCur16.SetVisible(0);
            }
        } else {
            if (pairStep < 2) {
                // window-kind counter path: scale the quad by the pane float.
                sprintf(faceName, "nul_pcface%02d", pairStep + 1);
                nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(faceName, 1);
                nw4r::math::VEC3 buf44 = AccumPaneWorldPos(paneA);
                nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                buf44.x *= paneB->GetScale().x;
                mCur11.setRootPaneTranslate(&buf44);
                mCur11.SetVisible(1);
                mCur16.SetVisible(0);
                selectable = false;
                if (getPartyCount() > 2 || pairStep != 1) {
                    selectable = true;
                }
                mCur11.ShowTwoPanes(selectable);
            } else {
                // window-kind done path: +0xCC cursor.
                sprintf(startName, "txt_button01");
                nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(startName, 1);
                nw4r::math::VEC3 buf38 = AccumPaneWorldPos(paneA);
                nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                buf38.x *= paneB->GetScale().x;
                mCur16.setRootPaneTranslate(&buf38);
                mCur16.SetVisible(1);
                mCur11.SetVisible(0);
            }
        }
    }
}

void CMCCrystalBox::rebuildCrystalSortMenu() {
    int arr[3] = { 0x44, 0x58, 0 };
    unsigned long id = CItemBlock_getFlag120EC(9);
    int idx = id & 0xFFFF;
    char* s1 = BdatTouchStringCell("MNU_item", "name", arr[idx]);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_soat01", s1, 0);
    if (sortMenu.IsReady() != 0) {
        sortMenu.Clear();
        u8 i = 0;
        while (1) {
            if (arr[i] <= 0) break;
            sortMenu.Add(
                          BdatTouchStringCell("MNU_item",
                                        "name", arr[i]));
            i++;
        }
        sortMenu.SetSelect(sortCursor + sortTop);
    }
}

void CMCCrystalBox::updatePlacedSlots() {
    CMCCrystalSelTable* selTable = &mSelTable;
    unsigned int i;
    for (i = 0; i < 8; i++) {
        CItemData* item = selTable->getItem((unsigned char)i);
        unsigned int raw;
        if (item != 0) {
            raw = item->mWord.mId;
        } else {
            raw = 0;
        }
        unsigned short id = raw;
        setPlacedSlotBase(id, item, i);
        setPlacedSlotIcon(id, item, i);
    }
}

void CMCCrystalBox::rebuildCrystalGridTable() {
    u8 n = 0;
    CMCCrystalGridRec recs[32];
    for (u8 i = 0; i < 32; i++) {
        recs[i] = CMCCrystalGridRec(0, 0, 0);
    }

    // Add up the skill values of the placed crystals per skill id.
    CMCCrystalSelTable* table = &mSelTable;
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = table->getItem(i);
        if (item == 0 || item->field_00 == 0) continue;
        for (u8 j = 0; j < 4; j++) {
            u16 id = CItem_initItemImplInstances(item)->getSlotSkillId(item, j);
            if ((int)id <= 0) continue;
            int value = CItem_initItemImplInstances(item)->getSlotSkillValue(item, j);
            bool found = false;
            for (u8 k = 0; k < n; k++) {
                CMCCrystalGridRec& rec = recs[k];
                if (rec.m0 == (int)id) {
                    rec.m2 = rec.m2 + value;
                    found = true;
                    break;
                }
            }
            if (!found) {
                recs[n++] = CMCCrystalGridRec(id, value, 0);
            }
        }
    }

    // Add the crystal under the cursor when it is not placed yet; the rows it
    // changes are flagged.
    if (cursorRow >= 0) {
        u8 idx = cursorCol + cursorRow * 10;
        CMCCrystalData* d = &data;
        if (!d->getFlag(idx)) {
            CItemData* item = d->getItemObject(idx);
            if (item != 0 && item->field_00 != 0) {
                for (u8 j = 0; j < 4; j++) {
                    u16 id = CItem_initItemImplInstances(item)->getSlotSkillId(item, j);
                    if ((int)id <= 0) continue;
                    int value = CItem_initItemImplInstances(item)->getSlotSkillValue(item, j);
                    bool found = false;
                    for (u8 k = 0; k < n; k++) {
                        CMCCrystalGridRec& rec = recs[k];
                        if (rec.m0 == (int)id) {
                            rec.m2 = rec.m2 + value;
                            rec.m4 = 1;
                            found = true;
                            break;
                        }
                    }
                    if (!found) {
                        recs[n++] = CMCCrystalGridRec(id, value, 1);
                    }
                }
            }
        }
    }

    // Largest total first, then the flagged rows first.
    for (u8 i = 0; i < n - 1; i++) {
        for (u8 j = 0; j < n - 1 - i; j++) {
            CMCCrystalGridRec* a = &recs[j];
            CMCCrystalGridRec* b = &recs[j + 1];
            if (a->m2 < b->m2) {
                CMCCrystalGridRec t(*a);
                *a = CMCCrystalGridRec(*b);
                *b = CMCCrystalGridRec(t);
            }
        }
    }
    for (u8 i = 0; i < n - 1; i++) {
        for (u8 j = 0; j < n - 1 - i; j++) {
            CMCCrystalGridRec* a = &recs[j];
            CMCCrystalGridRec* b = &recs[j + 1];
            if (a->m4 < b->m4) {
                CMCCrystalGridRec t(*a);
                *a = CMCCrystalGridRec(*b);
                *b = CMCCrystalGridRec(t);
            }
        }
    }

    crystalInfo.ClearSlots();
    cursorCrystalId = 0;
    for (u8 i = 0; i < 8; i++) {
        int row = i + gridCursorCol;
        if (row >= n) break;
        CMCCrystalGridRec& rec = recs[row];
        if (i == gridCursorRow) {
            cursorCrystalId = rec.m0;
        }
        crystalInfo.FillSlot(i, rec.m0, rec.m2, rec.m4);
    }
    mScrollBar.UpdateThumb(8, n);
    mScrollBar.PlaceThumb(gridCursorCol);
    gridCount = n;
}

// CMCCrystalBox holds a nw4r::lyt::Layout* at +0x38 (== mLayout) with the
// anim transform to play at +0x3C..+0x5F. These play back a bound animation.
void CMCCrystalBox::playInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimIn);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playInfoInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimInfoIn);
    mLayout->SetAnimationEnable(mAnimInfoIn, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playRecommendAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimRecommend);
    mLayout->SetAnimationEnable(mAnimRecommend, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playBoxAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimBox);
    mLayout->SetAnimationEnable(mAnimBox, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playBoxInfoAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimBoxInfo);
    mLayout->SetAnimationEnable(mAnimBoxInfo, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playPartnerInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimPartnerIn);
    mLayout->SetAnimationEnable(mAnimPartnerIn, true);
    mAnimPartnerIn->SetFrame(0.0f);
    mLayout->Animate(0);
}

void CMCCrystalBox::playPartnerChangeAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimPartnerChange);
    mLayout->SetAnimationEnable(mAnimPartnerChange, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::playPartnerOutAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimPartnerOut);
    mLayout->SetAnimationEnable(mAnimPartnerOut, true);
    mAnimPartnerOut->SetFrame(0.0f);
    mLayout->Animate(0);
}

void CMCCrystalBox::playOutAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimOut);
    mLayout->SetAnimationEnable(mAnimOut, true);
    mLayout->Animate(0);
}

void CMCCrystalBox::showPairInfo() {
    if (pairStep == 0) {
        char* msg;
        u8 v = getPartyPcId(mainMember);
        msg = BdatTouchStringCell("MNU_crystal", "info", v + 10);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_00", msg, 0);
        msg = BdatTouchStringCell("MNU_crystal", "info", v + 18);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_01", msg, 0);
        msg = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", v));
        TPLPalette* res = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', msg, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mLayout, "pic_pcface01", res);
        }
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_00",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_01",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_02",
                      "", 0);
        TPLPalette* res2 = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', "mf00_com00_dmy.tpl", 0));
        if (res2 != 0) {
            PaneSetTexPaletteByName(mLayout, "pic_pcface02", res2);
        }
        LayoutSetTextBoxFmtValue(mLayout, "txt_kizuna01",
                      "", 0);
    } else if (pairStep == 1) {
        char* msg;
        u8 v = getPartyPcId(partner);
        int row = (v - 1) * 3;
        msg = BdatTouchStringCell("MNU_crystal", "info", row + 0x40);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_00", msg, 0);
        msg = BdatTouchStringCell("MNU_crystal", "info", row + 0x41);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_01", msg, 0);
        msg = BdatTouchStringCell("MNU_crystal", "info", row + 0x42);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_02", msg, 0);
        msg = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", v));
        TPLPalette* res = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', msg, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mLayout, "pic_pcface02", res);
        }
        int charA = getPartyPcId(mainMember);
        int charB = getPartyPcId(partner);
        u16 id = LookupRelateValue(charA, charB);
        setLayoutTextBoxNumber(mLayout,
                                                "txt_kizuna01", id);
        // Rank message thresholds (1000/2000/3000/5000/10001).
        const char* s = 0;
        if (id < 0xBB8) {
            if (id < 0x7D0) {
                if (id < 0x3E8) {
                    s = "mf40_kiz_pclin_e.tpl";
                } else {
                    s = "mf40_kiz_pclin_d.tpl";
                }
            } else {
                s = "mf40_kiz_pclin_c.tpl";
            }
        } else if (id < 0x2711) {
            if (id < 0x1388) {
                s = "mf40_kiz_pclin_b.tpl";
            } else {
                s = "mf40_kiz_pclin_a.tpl";
            }
        }
        TPLPalette* res2 = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', s, 0));
        if (res2 != 0) {
            PaneSetTexPaletteByName(mLayout, "pic_kizline", res2);
        }
        // Second rank message set with the complementary thresholds.
        const char* s2 = 0;
        if (id < 0xBB8) {
            if (id < 0x7D0) {
                if (id < 0x3E8) {
                    s2 = "mf40_kiz_pcicon_e00.tpl";
                } else {
                    s2 = "mf40_kiz_pcicon_d00.tpl";
                }
            } else {
                s2 = "mf40_kiz_pcicon_c00.tpl";
            }
        } else if (id < 0x2711) {
            if (id < 0x1388) {
                s2 = "mf40_kiz_pcicon_b00.tpl";
            } else {
                s2 = "mf40_kiz_pcicon_a00.tpl";
            }
        }
        TPLPalette* res3 = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', s2, 0));
        if (res3 != 0) {
            PaneSetTexPaletteByName(mLayout, "pic_kizuna01", res3);
        }
        struct { char b[0x20]; } buf;
        u16 val = 0.04f * id + 100.0f;
        char* num = BdatTouchStringCell("MNU_crystal", "info",
                                  0x30);
        sprintf(buf.b, "%d%s%d", (u8)(val / 30), num,
                (u8)(val / 20));
        LayoutSetTextBoxText(mLayout, "txt_crnum00",
                      buf.b, 0);
    }
}

void CMCCrystalBox::updateRankTabs(int dir) {
    s8 pair[2];
    char bufSel[0x20];
    char bufOther[0x20];
    pair[0] = rankTab;
    pair[1] = dir != 0 ? rankTab + 1 : rankTab - 1;
    if (pair[1] < 0) pair[1] = rankTabCount - 1;
    else if (pair[1] >= rankTabCount) pair[1] = 0;
    for (u32 i = 0; i < 2; i++) {
        sprintf(bufSel, "pic_tbbcon%02d", pair[(u8)i] + 1);
        sprintf(bufOther, "pic_tbbcof%02d", pair[(u8)i] + 1);
        bool flagA = false;
        s32 idx = pair[(u8)i];
        bool flagB = false;
        if (tabRanks[idx] != 0) {
            if (idx == rankTab) {
                flagA = true;
                flagB = false;
            } else {
                flagA = false;
                flagB = true;
            }
        }
        mLayout->GetRootPane()->FindPaneByName(bufSel, 1)->SetVisible(flagA);
        mLayout->GetRootPane()->FindPaneByName(bufOther, 1)->SetVisible(flagB);
    }
}

// True once the best skill of the placed crystals has reached 100 percent.
bool CMCCrystalBox::hasFullSkill() {
    u8 n = 0;
    CMCCrystalAggPair pairs[32];
    for (u8 i = 0; i < 32; i++) {
        pairs[i] = CMCCrystalAggPair(0, 0);
    }

    CMCCrystalSelTable* table = &mSelTable;
    for (u8 i = 0; i < 8; i++) {
        CItemData* item = table->getItem(i);
        if (item == NULL || item->field_00 == 0) continue;
        for (u8 j = 0; j < 4; j++) {
            u16 id = CItem_initItemImplInstances(item)->getSlotSkillId(item, j);
            if ((int)id <= 0) continue;
            int value = CItem_initItemImplInstances(item)->getSlotSkillValue(item, j);
            bool found = false;
            for (u8 k = 0; k < n; k++) {
                CMCCrystalAggPair& pair = pairs[k];
                if (pair.id == (int)id) {
                    pair.count = pair.count + value;
                    found = true;
                    break;
                }
            }
            if (!found) {
                pairs[n++] = CMCCrystalAggPair(id, value);
            }
        }
    }

    // Largest total first.
    for (u8 i = 0; i < n - 1; i++) {
        for (u8 j = 0; j < n - 1 - i; j++) {
            CMCCrystalAggPair* a = &pairs[j];
            CMCCrystalAggPair* b = &pairs[j + 1];
            if (a->count < b->count) {
                CMCCrystalAggPair t(*a);
                *a = CMCCrystalAggPair(*b);
                *b = CMCCrystalAggPair(t);
            }
        }
    }

    return pairs[0].count >= 100;
}

bool CMCCrystalBox::OnFileEvent(CEventFile* event) {
    CFileHandle* evt = event->mFileHandle;
    if (mFileHandle0 == evt) {
        // --- main crystal-box layout arc ---
        mMemRegion1.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x40000,
            "CMCCrystalBox", 0);
        CLayoutRegionScope host(&mMemRegion1);
        char buf[0x20];
        CFileHandle* fh = mFileHandle0;
        void* data = fh->getData();
        mtl::MemManager::setMemInitFlag(0);
        mArcAcc0 = CLibLayout::createArcResourceAccessor();
        mArcAcc0->Attach(data, "arc");
        buildLayout(&mLayout, mArcAcc0, "mf10_cry01_box00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnimIn, mArcAcc0, "mf10_cry01_box00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcAcc0, "mf10_cry01_box00_info_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimRecommend, mArcAcc0, "mf10_cry01_box00_rmc_roop.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimBox, mArcAcc0, "mf10_cry01_box00_box.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimBoxInfo, mArcAcc0, "mf10_cry01_box00_boxinfo.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimPartnerIn, mArcAcc0, "mf10_cry01_box00_frnd_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimPartnerChange, mArcAcc0, "mf10_cry01_box00_frnd_chn.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimPartnerOut, mArcAcc0, "mf10_cry01_box00_frd_out.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimOut, mArcAcc0, "mf10_cry01_box00_out.brlan");

        // Bind the shared font into the layout's root pane.
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        nw4r::ut::Font* font = fontObj->getFont();
        ApplyFontToTxtPanes(rootPane, font);
        // Row/column count labels from the two shared counters.
        nw4r::ut::PackedFont* font60 = getBattleFont01();
        if (font60 != 0) {
            setLayoutTextBoxFont(
                mLayout, "txt_pg00", font60);
            setLayoutTextBoxFont(
                mLayout, "txt_pg01", font60);
            setLayoutTextBoxFont(
                mLayout, "txt_crnum00", font60);
        }
        nw4r::ut::PackedFont* font9C = getBattleFont02();
        if (font9C != 0) {
            for (u8 i = 1; i <= 30; i++) {
                sprintf(buf, "txt_num%02d", i);
                setLayoutTextBoxFont(
                    mLayout, buf, font9C);
            }
            for (u8 i = 1; i <= 8; i++) {
                sprintf(buf, "txt_num_set%02d", i);
                setLayoutTextBoxFont(
                    mLayout, buf, font9C);
            }
            setLayoutTextBoxFont(
                mLayout, "txt_kizuna01", font9C);
        }

        playInAnim();
        mLayout->Animate(0);

        // Static labels for the window-kind counter rows.
        LayoutSetTextBoxFmtValue(mLayout, "txt_button00",
                      BdatTouchStringCell("MNU_crystal", "info", 2), 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_button01",
                      BdatTouchStringCell("MNU_crystal", "info", 4), 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_setbc01",
                      BdatTouchStringCell("MNU_crystal", "info", 3), 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_fr00",
                      BdatTouchStringCell("MNU_crystal", "info", 0x2e), 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_fr01",
                      BdatTouchStringCell("MNU_crystal", "info", 0x2f), 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_soattit",
                      BdatTouchStringCell("MNU_item", "name", 4), 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_soat01",
                      "", 0);

        // Window title: pick the message by game-manager flag, resolve the
        // timg texture and publish it onto the pane.
        const char* msgName = cf::CfGameManager::isClassicController(-1)
                                  ? "fileID_2"
                                  : "fileID_1";
        u16 id = BdatGetU16ByTableKey("MNU_kyeassign", msgName, 0x49);
        char* msg = MakeTplNameSysFile(id);
        TPLPalette* res = static_cast<TPLPalette*>((CUICfManager_getArcResourceAccessor())
                        ->GetResource('timg', msg, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mLayout,
                          "pic_soatbtn", res);
            TPLHeader* d = res->descriptorArray->textureHeader;
            u16 w2 = d->width;
            u16 w0 = d->height;
            nw4r::lyt::Pane* pane =
                mLayout->GetRootPane()->FindPaneByName("pic_soatbtn", 1);
            if (pane != 0) {
                pane->SetSize(nw4r::lyt::Size(w2, w0));
            }
        }

        updatePartyList(1);
        LayoutSetTextBoxFmtValue(mLayout, "txt_kizuna01",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_00",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_01",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_00",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_01",
                      "", 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt02_02",
                      "", 0);

        u8 v = getPartyPcId(0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pcname01",
                      BdatTouchStringCell("MNU_crystal", "info", 9), 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pcname02",
                      BdatTouchStringCell("MNU_crystal", "info", 0xa), 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_00",
                      BdatTouchStringCell("MNU_crystal", "info",
                                    v + 10),
                      0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_01",
                      BdatTouchStringCell("MNU_crystal", "info",
                                    v + 0x12),
                      0);

        char* msg2 = MakeTplNameSysFile(
            BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", v));
        TPLPalette* res2 = static_cast<TPLPalette*>(mArcAcc0->GetResource('timg', msg2, 0));
        if (res2 != 0) {
            PaneSetTexPaletteByName(mLayout,
                          "pic_pcface01", res2);
        }

        nw4r::lyt::Pane* sizePane =
            mLayout->GetRootPane()->FindPaneByName("pic_pghole10", 1);
        sizePaneTranslate = sizePane->GetTranslate();

        // Re-init all six cursor sub-objects from temps (accessor or the
        // shared resource manager), then poke each member's slot-0x08 virtual.
        mCur07 = CCur07(mArcAcc0);
        mCur07.initLayout();

        mCur09 = CCur09(mArcAcc0);
        mCur09.initLayout();

        // Two direction vectors for the +0x84 cursor.s quad.
        mCur09.SetTwoPanes(
            nw4r::math::VEC3(370.0f, -57.0f, 0.0f),
            nw4r::math::VEC3(-58.0f, -57.0f, 0.0f));

        mCur18A = CCur18(CUICfManager_getArcResourceAccessor());
        mCur18A.initLayout();

        mCur11 = CCur11(mArcAcc0);
        mCur11.initLayout();

        mCur16 = CCur16(mArcAcc0);
        mCur16.initLayout();

        mCur18B = CCur18(CUICfManager_getArcResourceAccessor());
        mCur18B.initLayout();

        loadCrystalBoxArchive();
        mFileHandle0 = 0;
        mMemRegion1.validateHeap();
        return true;
    }
    if (mFileHandle1 == evt) {
        // --- crystal-info arc ---
        mMemRegion2.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x100,
            "CMCCrystalBoxTex", 0);
        CLayoutRegionScope host2(&mMemRegion2);
        CFileHandle* fh2 = mFileHandle1;
        void* data2 = fh2->getData();
        mtl::MemManager::setMemInitFlag(0);
        mArcAcc1 = CLibLayout::createArcResourceAccessor();
        mArcAcc1->Attach(data2, "arc");
        loadCrystalBoxArchive();
        mFileHandle1 = 0;
        mMemRegion2.validateHeap();
        return true;
    }
    if (mFileHandle2 == evt) {
        // --- BDAT table file ---
        CFileHandle* fh3 = mFileHandle2;
        void* data3 = fh3->getData();
        Bdat_GetTable_AA34();
        if (getFP("MNU_item_mes_a") == 0) {
            CBdat::setBdatEntry(2, data3);
        }
        Bdat_GetTable_AA34();
        gpCrystalBoxSkillBdat = getFP("MNU_skill");
        loadCrystalBoxArchive();
        mFileHandle2 = 0;
        return true;
    }
    return false;
}
