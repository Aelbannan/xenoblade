// Auto-scaffolded catalog TU for kyoshin/makecrystal/CMCCrystalBox
// Replace stubs with high-level C/C++ during decomp.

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

// name-guess: the BDAT file pointer cached from getFP("MNU_skill") and used
// by updateCrystalBoxSysWin / loadCrystalBoxArchive (the retail .sbss pointer).
BdatHeader* gpCrystalBoxSkillBdat;

// Retail symbols: advanceAnimTransform keeps the mangled C++ name, but AnimRewindFrame
// is the unmangled C name (per retail relocs).



// Layout-anim helpers: retail emits out-of-line `bl` calls to these from the
// anim-completion callbacks; MWCC -O4,p would otherwise inline them into the
// small callers. C linkage carries over from the header declarations.


#include <math.h>
#include "kyoshin/makecrystal/CMCCrystalData.hpp"
struct CItemData;

// ---------------------------------------------------------------------------
// CMCCrystalData (retail 0x802152E0..0x80215710, formerly the code_80213488
// split). It is the head of this TU: its out-of-line empty dtor is inlined
// into ~CMCCrystalBox below (-ipa file) and still emitted as a global symbol.
// ---------------------------------------------------------------------------
// --- imports ---
// Item-table helpers (retail unmangled symbols): declared with the proper
// C-linkage signatures in the shared kyoshin menu header.
// CItem_initItemImplInstances: owner declaration in kyoshin/cf/CItem.hpp.


CMCCrystalData::CMCCrystalData() {
    count = 0;
    category = 9;
    limit = 0;
    current = 0;
    for (u16 i = 0; i < 0x400; ++i) {
        entries[i] = CMCCrystalDataEntry();
    }
}

// Out of line here: retail emits it in this unit right after the ctor. (The
// retail CMCCrystalBox dtor inlines it, which an out-of-line definition
// cannot reproduce; see docs/MWCC_CASES.md.)
CMCCrystalData::~CMCCrystalData() {}




// Retail 0x80213570: rebuild the crystal table. Resets every entry, walks the
// item category and keeps the rows whose item id matches `target`, computes
// the page count as ceil(filled-count / 30), then sorts.
void CMCCrystalData::collectByTarget(u8 target) {
    count = 0;
    for (u16 i = 0; i < 0x400; ++i) {
        entries[i] = CMCCrystalDataEntry();
    }
    int total = (int)CItemBlock_countKindSlots(category);
    u16 i = 0;
    while ((u16)i < total) {
        CItemData* obj =
            CItem_kindPtr(category, (s16)i);
        if (obj != 0 && obj->field_00 != 0) {
                CItemImpl* inst =
                    CItem_initItemImplInstances(obj);
            u32 rid = inst->getRank(obj);
            if (target == (u16)rid) {
                u16 n = count;
                count = n + 1;
                entries[n].id = (s16)i;
            }
        }
        i++;
    }
    // Page count = ceil(filled count / 30), rounded by hand.
    f32 v = (f32)count;
    v = v / 30.0f;
    int t = (int)v;
    f32 frac = v - (f32)t;
    if (0.0f != frac)
        t++;
    limit = (u8)t;
    current = 0;
    sortIdOrder();
    if ((CItemBlock_getFlag120EC(9) & 0xffffU) == 0) {
        sortKeyOrder();
    }
}

void CMCCrystalData::setFlag(int idx, bool val) {
    u16 adj = (u16)(idx + current * 30);
    if (adj >= count) return;
    entries[adj].flag = val;
}

bool CMCCrystalData::getFlag(u8 idx) {
    u16 adj = (u16)(idx + current * 30);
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
    u16 adj = (u16)(idx + current * 30);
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
    u16 adj = (u16)(idx + current * 30);
    if (adj < count) {
        CItemData* obj =
            CItem_kindPtr(category, entries[adj].id);
        if (obj != 0 && obj->field_00 != 0) return obj;
    }
    return 0;
}

// Retail 0x80215710: resolve a crystal item by adjusted index, get its name
// from a freshly-created item instance, and format it into the name buffer.
char* CMCCrystalData::getItemName(int v) {
    int cur = current;
    u16 adj = (u16)(v + cur * 30);          // row-scaled index
    if ((u32)adj < count) {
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

// Retail 0x802157E8: bubble-sort the crystal-state entries.
void CMCCrystalData::sortIdOrder() {
    // Declaration order steers MWCC's saved-register homes toward the retail
    // map {i:r31, swapped:r30, j:r29, pa:r28, d:r27, tmp:r26, a:r25,
    // pb:r24, o1:r23, o2:r22, b:r21}.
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
            // Retail loads *o2 before *o1 and keeps (*o2)>>20 live across
            // the first category call; a's home doubles as that temp.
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

// Retail 0x80215974: bubble-sort the crystal-state entries by their %+4
// key using CItem_kindPtr until no swap occurs in a pass.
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

// Dead-stripped from the retail link: nothing calls it, but its "category" column
// name is still in the .rodata of this unit between getItemName's and
// initCrystalBoxResources' strings.  Reconstructed after its sibling
// CEquipItemGrid::sortEIBBySkillCategory; the name is a guess.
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

// Retail 0x80215A48: crystal-box constructor. Members are constructed in
// declaration order (pointer table, cursors, sort menu, crystal info, scroll
// bar, system window), then the selection/page state is cleared and the
// 5-byte enable table memset.
CMCCrystalBox::CMCCrystalBox(u8 parentType)
    : mFileHandle0(0), mFileHandle1(0), mFileHandle2(0), mArcAcc0(0), mArcAcc1(0),
      mLayout(0), mAnim0(0), mAnim1(0), mAnim2(0), mAnim3(0), mAnim4(0), mAnim5(0),
      mAnim6(0), mAnim7(0), mAnim8(0), loaded(0), state(0), ready(0), active(1),
      mScrollBar(0), sysWin(0), cursorCol(0), cursorRow(0), sortMenuOpen(0), unk2CF(0),
      parentType(parentType), windowKindActive(0), unk2D2(1), kindPhase(0), kindA(0), kindB(0) {
    pageCount = 0;
    pageIndex = 0;
    gridActive = 0;
    gridCursorRow = 0;
    gridCursorCol = 0;
    gridCount = 0;
    cursorCrystalId = 0;
    sortCursor = 0;
    sortTop = 0;
    memset(&field_14EC[0], 0, 5);
}

// Retail 0x80215D64: destroy all placed member subobjects in reverse order.
CMCCrystalBox::~CMCCrystalBox() {}

// Retail 0x80215E3C: crystal-box constructor-style init. Reads the three
// resource archives (sort menu, crystal info, common) through the device file
// handles, then re-initialises every embedded sub-object from a stack temp:
// the temp is constructed, its body copied member-wise (skipping the vtable),
// and the temp destroyed. Finishes by reading the sub-object layout archives
// and clearing the shared BDAT cursor.
void CMCCrystalBox::initCrystalBoxResources() {
    // Resource archives: sort menu (+0x24), crystal info (+0x28), common
    // (+0x2C). The first two use the heap handle, the third the common-archive
    // file after KyoshinHeap_GetField44's handle setup.
    this->mFileHandle0 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM1(), "menu/jp/McCrystalBox.arc", this, 0, 0);
    this->mFileHandle1 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/tpl/ItemIcon.arc", this, 0, 0);
    this->mFileHandle2 = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap_GetField44(), "common/jp/bdat_menu_mes.bin", this, 0, 0);

    // Re-init the sort menu from a default temp: copy every member except the
    // +0x6C s32 array (retail copies the mem region, pointer fields, flags,
    // scrollbar and the three tail bytes).
    this->sortMenu = CSortMenu();

    crystalInfo = CMCCrystalInfo();
    mScrollBar = CScrollBar(0);
    sysWin = CSysWin(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);

    // Read the sub-object layout archives and drive the syswin through its
    // slot-0x88 virtual, then reset the shared BDAT cursor and notify.
    this->sortMenu.Init();
    this->crystalInfo.LoadLayouts();
    this->mScrollBar.loadLayoutArc();
    this->sysWin.loadSystemArc();
    gpCrystalBoxSkillBdat = 0;
    CItemBlock_setFlag120EC(9, 0);
}

// Retail 0x8021611c: per-frame crystal-box state machine. When visible and
// in a non-zero state, dispatch on the state through the jump table, then
// refresh the layout anim, sort menu, crystal info and all cursor sub-views.
void CMCCrystalBox::updateCrystalBoxState() {
    if (this->loaded == 0) return;
    if (this->state == 0) return;
    // Routing per retail jumptable_eu_80535C20 (15 entries): slot 0 routes
    // to the shared tail (empty case), slots 1..14 hold the handlers in
    // order, so the bound immediate is cmpli 14.
    switch (this->state) {
    case 0: break;
    case 1: onCrystalAnimToState2(); break;
    case 2: onCrystalAnimToState3(); break;
    case 3: advanceAnimTransform(this->mAnim2, 1.0f); break;
    case 4: onCrystalAnimToState5(); break;
    case 5: onCrystalAnimToIdle(); break;
    case 6: playCrystalAnim14(); this->state = 7; break;
    case 7: onCrystalAnim14Idle(); break;
    case 8: onCrystalAnimToState9(); break;
    case 9: onCrystalAnim9ToState3(); break;
    case 10: onCrystalAnim11State3(); break;
    case 11: onCrystalAnim12State3(); break;
    case 12: onCrystalAnim13State3(); break;
    case 13: onCrystalAnimToState14(); break;
    case 14: onCrystalAnimResetState3(); break;
    }
    // Refresh tail: run the layout virtual at slot 0x38, then update every
    // placed sub-object.
    this->mLayout->Animate(0);
    this->sortMenu.Move();
    this->crystalInfo.StepState();
    this->mCur07.Update();
    this->mCur09.Update();
    this->mCur18A.Update();
    this->mCur11.Update();
    this->mCur16.Update();
    this->mCur18B.Update();
    this->mScrollBar.UpdateDispatch();
    this->sysWin.dispatchPhase();
}


// Retail 0x80216260: draw the crystal box sub-views.
void CMCCrystalBox::drawCrystalBox(nw4r::lyt::DrawInfo* di) {
    if (this->loaded == 0) return;
    if (this->state == 0) return;
    drawLayout(this->mLayout, di, 0, 1);
    this->crystalInfo.DrawLayout(di);
    this->sortMenu.Draw(di);
    u8 lim = this->data.limit;
    u8 active = lim != 0 ? lim : 1;
    if (active > 1) {
        this->mCur09.DrawLayout(di);   // CCur09
    }
    this->mCur07.DrawLayout(di);       // CCur07
    this->mCur18A.DrawLayout(di);
    this->mCur11.DrawLayout(di);
    this->mCur16.DrawLayout(di);
    this->mCur18B.DrawLayout(di);
    this->mScrollBar.draw(di);      // scrollbar
    this->sysWin.drawLayout(di);      // syswin
}

// Retail 0x8021634c: teardown of the whole crystal box. Closes the file
// handles for the first three resource sub-objects, frees the layout/arc
// resources, then destroys every placed member sub-object.
void CMCCrystalBox::teardownCrystalBox() {
    CBdat::getEntry(2);
    closeFileHandle(&this->mFileHandle0);
    closeFileHandle(&this->mFileHandle1);
    closeFileHandle(&this->mFileHandle2);

    if (this->loaded != 0) {
        this->loaded = 0;
        if (this->mLayout != 0) {
            delete this->mLayout;
            this->mLayout = 0;
        }
        releaseArcResourceAccessor(this->mArcAcc0);
        releaseArcResourceAccessor(this->mArcAcc1);
        this->mMemRegion1.deleteRegion();
        this->mMemRegion2.deleteRegion();
        this->sortMenu.Term();
        this->crystalInfo.Teardown();
        // Deactivate each placed cursor sub-object via its slot-0x0C virtual.
        this->mCur07.cleanup();
        this->mCur09.cleanup();
        this->mCur18A.cleanup();
        this->mCur11.cleanup();
        this->mCur16.cleanup();
        this->mCur18B.cleanup();
        this->mScrollBar.Teardown();
        this->sysWin.termLayout();
    }
}

int CMCCrystalBox::isCrystalBoxReady() {
    if (this->sortMenu.IsReady() == 0) return 0;
    if (this->crystalInfo.isActive() == 0) return 0;
    if (this->mScrollBar.isVisible() == 0) return 0;
    if (this->sysWin.isReady() != 0) return this->ready;
    return 0;
}

int CMCCrystalBox::getCrystalBoxActive() { return this->active; }

int CMCCrystalBox::isCrystalBoxBusy() {
    if (this->windowKindActive != 0) return 1;
    if (this->gridActive != 0) return 1;
    return this->sortMenuOpen;
}

int CMCCrystalBox::getCrystalBoxSysWin() { return this->sysWin.isOpened(); }

// Retail 0x80216558: initialise the crystal box into state 1, mirror the
// current item, and point the scrollbar at the selected vec.
void CMCCrystalBox::openCrystalBox() {
    if (this->state != 0) return;
    this->state = 1;
    this->active = 0;
    rebuildCrystalSortMenu();
    this->crystalInfo.OpenFromClosed();
    u8 idx = this->cursorCol + this->cursorRow * 10;
    CMCCrystalData* d = &this->data;
    // Nested-call form: MWCC evaluates MakeCrystal_GetItemObject (rightmost arg) first
    // like retail.
    this->crystalInfo.ShowItem(d->getSubCategory(idx), d->getItemObject(idx));
    rebuildCrystalGridTable();
    this->mScrollBar.InitRootPane(&nw4r::math::VEC3(-71.0f, 44.0f, 0.0f));
    // Distinct expression shapes per call keep MWCC from CSE-ing the
    // +0x250 base address into one register (retail recomputes it).
    this->mScrollBar.UpdateThumb(8, 0);
    this->mScrollBar.PlaceThumb(0);
    this->mScrollBar.requestScrollIn();
    playCrystalAnim6();
}

void CMCCrystalBox::enterCrystalBoxState4() {
    if (this->state != 3) return;
    if (this->sortMenuOpen != 0) return;
    this->state = 4;
    this->active = 0;
    this->mCur07.SetVisible(0);
    this->mCur09.SetVisible(0);
    this->mCur16.SetVisible(0);
    this->mCur11.SetVisible(0);
    this->crystalInfo.PlayOutro();
    this->mScrollBar.requestScrollOut();
    playCrystalAnim7();
}

// Retail 0x802166E4: set state 6 and reset all sub-views.
void CMCCrystalBox::enterCrystalBoxState6() {
    if (this->state != 3) return;
    if (this->sortMenuOpen != 0) return;
    this->state = 6;
    this->active = 0;
    this->mCur07.SetVisible(0);
    this->mCur09.SetVisible(0);
    this->mCur16.SetVisible(0);
    this->mCur11.SetVisible(0);
    this->mScrollBar.requestScrollOut();
    this->crystalInfo.PlayAnim4();
    playCrystalAnim10();
    playUISound(0x6d);
}

void CMCCrystalBox::enterCrystalBoxState8() {
    if (this->state != 3) return;
    if (this->sortMenuOpen != 0) return;
    this->state = 8;
    this->active = 0;
    this->mCur07.SetVisible(0);
    this->mCur09.SetVisible(0);
    this->mCur16.SetVisible(0);
    this->mCur11.SetVisible(0);
    this->crystalInfo.PlayAnim3A();
    playCrystalAnim9();
    playUISound(0x6d);
}

void CMCCrystalBox::enterCrystalBoxState13() {
    if (this->state != 3) return;
    if (this->sortMenuOpen != 0) return;
    this->state = 0xd;
    this->active = 0;
    this->mCur07.SetVisible(0);
    this->mCur09.SetVisible(0);
    this->mCur16.SetVisible(0);
    this->mCur11.SetVisible(0);
    this->crystalInfo.PlayAnim3B();
    playCrystalAnim10();
}

// Retail 0x802168AC: cursor-up update callback. While the grid counter
// animation runs, step gridCursorRow/gridCursorCol backwards through the 8x8 page; when
// the sort sub-menu is open scroll it up one entry; otherwise step the item
// cursor (cursorRow) down with per-window-kind wrap rules and refresh.
void CMCCrystalBox::stepCrystalBoxCursorPrev() {
    if (this->sysWin.isOpened() != 0) return;
    if (this->gridActive != 0) {
        this->gridCursorRow--;
        if (this->gridCursorRow >= 0) {
            // still inside the row block
        } else {
            this->gridCursorRow = 0;
            this->gridCursorCol--;
            if (this->gridCursorCol < 0) {
                if (this->gridCount >= 8) {
                    this->gridCursorRow = 7;
                    this->gridCursorCol = this->gridCount - 8;
                } else {
                    this->gridCursorRow = this->gridCount - 1;
                    this->gridCursorCol = 0;
                    if (this->gridCursorRow < 0) {
                        this->gridCursorRow = 0;
                    }
                }
            }
        }
        rebuildCrystalGridTable();
        refreshCrystalBoxCursors();
        this->mScrollBar.PlaceThumb(this->gridCursorCol);
        playUISound(1);
    } else if (this->sortMenuOpen != 0) {
        // Sort sub-menu active: scroll up one entry and move the cursor.
        // Distinct expression shapes per call keep MWCC from merging the
        // this+0xFC address computations (retail recomputes each one).
        this->sortMenu.CursorUp();
        nw4r::math::VEC3 pos = this->sortMenu.GetCursorPos();
        this->mCur18A.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        if (this->windowKindActive != 0) return;
        if (this->data.count != 0 &&
            (this->mSelTable.mCount == 8 || getCrystalSelTopCount() ||
             (this->mSelTable.mCount >= 2 && this->data.allFlagsSet()))) {
            return;
        }
        // Step the item cursor down, wrapping -3 back to 2.
        this->cursorRow--;
        if (this->cursorRow < -2) {
            this->cursorRow = 2;
        }
        if (this->mSelTable.mCount >= 2) {
            if (this->cursorRow == -1) this->cursorRow = -2;
        } else if (this->mSelTable.mCount >= 1) {
            if (this->cursorRow < 0) this->cursorRow = 2;
        } else {
            if (this->cursorRow == -2) this->cursorRow = 2;
        }
        refreshCrystalBoxCursors();
        setCrystalNameLabel();
        rebuildCrystalGridTable();
        playUISound(1);
    }
}

// Retail 0x80216AD4: update-callback when the sort sub-menu is open and the
// counter animation is running. gridCursorRow/gridCursorCol are the row/column cursor of
// the 8x8 grid; gridCount is the page size. The >=8 branch advances by one row
// (wraps at the page size), the <8 branch advances within the row. When the
// sort sub-menu is active instead, scroll it down and drive the +0x9C cursor
// through its slot-0x10 virtual; otherwise step the item cursor (cursorRow),
// resolving the new row from the crystal table, and refresh.
void CMCCrystalBox::stepCrystalBoxCursorNext() {
    if (this->sysWin.isOpened() != 0) return;
    if (this->gridActive != 0) {
        s8 limit = this->gridCount;
        if (limit >= 8) {
            this->gridCursorRow++;
            if (this->gridCursorRow >= 8) {
                this->gridCursorRow = 7;
                this->gridCursorCol = this->gridCursorCol + 1;
                if (this->gridCursorCol > limit - 8) {
                    this->gridCursorRow = 0;
                    this->gridCursorCol = 0;
                }
            }
        } else {
            this->gridCursorRow++;
            if (this->gridCursorRow >= limit) {
                this->gridCursorRow = 0;
                this->gridCursorCol = 0;
            }
        }
        rebuildCrystalGridTable();
        refreshCrystalBoxCursors();
        this->mScrollBar.PlaceThumb(this->gridCursorCol);
        playUISound(1);
    } else if (this->sortMenuOpen != 0) {
        // Sort sub-menu active: scroll down one entry and move the cursor.
        this->sortMenu.CursorDown();
        nw4r::math::VEC3 pos = this->sortMenu.GetCursorPos();
        this->mCur18A.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        if (this->windowKindActive != 0) return;
        if (this->data.count != 0 &&
            (this->mSelTable.mCount == 8 || getCrystalSelTopCount() ||
             (this->mSelTable.mCount >= 2 && this->data.allFlagsSet()))) {
            return;
        }
        // Step the item cursor (s8 cursorRow), wrapping at 2.
        this->cursorRow++;
        if (this->cursorRow > 2) {
            this->cursorRow = -2;
        }
        if (this->mSelTable.mCount >= 2) {
            if (this->cursorRow == -1) this->cursorRow = 0;
        } else if (this->mSelTable.mCount >= 1) {
            if (this->cursorRow == -2) this->cursorRow = 0;
        } else {
            if (this->cursorRow == -2) this->cursorRow = -1;
        }
        refreshCrystalBoxCursors();
        setCrystalNameLabel();
        rebuildCrystalGridTable();
        playUISound(1);
    }
}

// Retail 0x80216D14: update-callback mirror of stepCrystalBoxCursorNext with the
// counter animation stepped in the opposite direction: gridCursorCol decrements by
// the page size (8) and the row cursor wraps through the page; when windowKindActive is
// set, the window-kind byte (kindPhase) selects between the -0x2D4/-0x2D5
// decrement paths and drives the +0x64 state / anim; otherwise the item
// cursor is stepped back (cursorRow) with the -0x2CC countdown.
void CMCCrystalBox::stepCrystalBoxPageBack() {
    if (this->sysWin.isOpened() != 0) return;
    if (this->gridActive != 0) {
        if (this->gridCount >= 8) {
            this->gridCursorCol = this->gridCursorCol - 8;
            if (this->gridCursorCol < 0) {
                this->gridCursorRow = this->gridCursorCol + 7;
                this->gridCursorCol = 0;
                if (this->gridCursorRow < 0) {
                    this->gridCursorRow = 0;
                }
            }
        } else {
            this->gridCursorRow = 0;
            this->gridCursorCol = 0;
        }
        rebuildCrystalGridTable();
        refreshCrystalBoxCursors();
        this->mScrollBar.PlaceThumb(this->gridCursorCol);
        playUISound(1);
    } else if (this->sortMenuOpen != 0) {
        // Sort sub-menu active: page up one page and move the cursor.
        this->sortMenu.PageUp();
        nw4r::math::VEC3 pos = this->sortMenu.GetCursorPos();
        this->mCur18A.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        // retail tests the raw byte here (no sign extension)
        if (this->windowKindActive != 0) {
            // Window-kind path: kindPhase 0 decrements the -0x2D4 byte, kindPhase
            // 1 (with enough room) decrements -0x2D5 and re-syncs them, then
            // enters state 11 and plays back animation 12.
            if (this->kindPhase == 2) return;
            u8 g = code80135FDC_getByte_64077();
            if (this->kindPhase == 0) {
                this->kindA--;
                if (this->kindA < 0) {
                    this->kindA = g - 1;
                }
                showCrystalBoxStatus();
                playUISound(1);
            } else if (this->kindPhase == 1) {
                if (g <= 2) return;
                this->kindB--;
                if (this->kindB < 0) {
                    this->kindB = g - 1;
                }
                if (this->kindB == this->kindA) {
                    this->kindB--;
                    if (this->kindB < 0) {
                        this->kindB = g - 1;
                    }
                }
                showCrystalBoxStatus();
                this->state = 11;
                playCrystalAnim12();
                playUISound(1);
            }
        } else {
            // Item cursor path: skip the -2 sentinel; at -1 the countdown
            // reloads the whole list (no sound), otherwise -0x2CC counts
            // down to 9.
            if (this->cursorRow == -2) return;
            if (this->cursorRow == -1) {
                tickCrystalBoxPageBack();
                refreshCrystalBoxCursors();
            } else {
                if (this->cursorCol == 0) {
                    this->cursorCol = 9;
                    confirmCrystalUnselect();
                    refreshCrystalBoxCursors();
                } else {
                    this->cursorCol--;
                    if (this->cursorCol < 0) {
                        this->cursorCol = 9;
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

// Retail 0x80216F9C: update-callback mirror of stepCrystalBoxPageBack with the
// counter animation stepped FORWARD: gridCursorCol increments by the page size (8)
// with carry into gridCursorRow; the window-kind path increments -0x2D4/-0x2D5
// (wrapping at the byte from code80135FDC_getByte_64077) before entering
// state 11; the item-cursor path counts -0x2CC up to 9 then wraps to 0.
void CMCCrystalBox::pageCrystalBoxCursorFwd() {
    if (this->sysWin.isOpened() != 0) return;
    if (this->gridActive != 0) {
        s8 lim = this->gridCount;
        if (lim >= 8) {
            this->gridCursorCol = this->gridCursorCol + 8;
            if (this->gridCursorCol > lim - 8) {
                this->gridCursorRow = this->gridCursorCol - (lim - 8);
                this->gridCursorCol = this->gridCount - 8;
                if (this->gridCursorRow >= 8) {
                    this->gridCursorRow = 7;
                }
            }
        } else {
            this->gridCursorRow = this->gridCount - 1;
            this->gridCursorCol = 0;
            if (this->gridCursorRow < 0) {
                this->gridCursorRow = 0;
            }
        }
        rebuildCrystalGridTable();
        refreshCrystalBoxCursors();
        this->mScrollBar.PlaceThumb(this->gridCursorCol);
        playUISound(1);
    } else if (this->sortMenuOpen != 0) {
        // Sort sub-menu active: page down one page and move the cursor.
        this->sortMenu.PageDown();
        nw4r::math::VEC3 pos = this->sortMenu.GetCursorPos();
        this->mCur18A.setRootPaneTranslate(&pos);
        playUISound(1);
    } else {
        if (this->windowKindActive != 0) {
            // Window-kind path: kindPhase 0 increments -0x2D4 (wrapping at g);
            // kindPhase 1 increments -0x2D5 (also wrapping) and re-syncs the
            // pair when equal, then enters state 11 and plays animation 12.
            if (this->kindPhase == 2) return;
            u8 g = code80135FDC_getByte_64077();
            if (this->kindPhase == 0) {
                this->kindA++;
                if (this->kindA >= g) {
                    this->kindA = 0;
                }
                showCrystalBoxStatus();
                playUISound(1);
            } else if (this->kindPhase == 1) {
                if (g <= 2) return;
                this->kindB++;
                if (this->kindB >= g) {
                    this->kindB = 0;
                }
                if (this->kindB == this->kindA) {
                    this->kindB++;
                    if (this->kindB >= g) {
                        this->kindB = 0;
                    }
                }
                showCrystalBoxStatus();
                this->state = 11;
                playCrystalAnim12();
                playUISound(1);
            }
        } else {
            // Item cursor path: at -1 reload the list, otherwise -0x2CC
            // counts up and wraps at 10.
            if (this->cursorRow == -2) return;
            if (this->cursorRow == -1) {
                tickCrystalBoxPageFwd();
                refreshCrystalBoxCursors();
            } else {
                if (this->cursorCol == 9) {
                    this->cursorCol = 0;
                    confirmCrystalSelect();
                    refreshCrystalBoxCursors();
                } else {
                    this->cursorCol++;
                    if (this->cursorCol >= 10) {
                        this->cursorCol = 0;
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

void CMCCrystalBox::confirmCrystalSelect() {
    if (this->sysWin.isOpened() != 0) return;
    if (this->sortMenuOpen != 0) return;
    if (this->windowKindActive != 0) return;
    if (this->cursorRow == -2) return;

    this->data.nextPage();
    updateCrystalBoxRows();
    setCrystalNameLabel();
    rebuildCrystalGridTable();
    playUISound(0xa);
}

void CMCCrystalBox::confirmCrystalUnselect() {
    if (this->sysWin.isOpened() != 0) return;
    if (this->sortMenuOpen != 0) return;
    if (this->windowKindActive != 0) return;
    if (this->cursorRow == -2) return;

    this->data.prevPage();
    updateCrystalBoxRows();
    setCrystalNameLabel();
    rebuildCrystalGridTable();
    playUISound(0xa);
}
// Retail 0x80217370: open/close the sort sub-menu. When a sub-menu is active
// (sortMenuOpen) it is closed; otherwise the sort menu is opened: two layout panes
// are formatted, copied into the sort menu, the countdown label refreshed, and
// the +0x9C cursor is driven through its slot-0x10 virtual.
void CMCCrystalBox::toggleCrystalSortMenu() {
    if (this->sysWin.isOpened() != 0) return;
    if (this->gridActive != 0) return;
    if (this->windowKindActive != 0) return;
    if (this->cursorRow == -2) return;
    if (this->sortMenuOpen != 0) {
        if (this->sortMenu.IsIdle() == 0) return;
        refreshCrystalBoxCursors();
        this->mCur07.SetVisible(1);
        this->mCur18A.SetVisible(0);
        this->sortMenu.Close();
        this->sortMenuOpen = 0;
        playUISound(6);
    } else {
        if (this->sortMenu.IsIdle() == 0) return;
        nw4r::lyt::Pane* sub = mLayout->GetRootPane();
        // MWCC evaluates the two inline vf_3C argument calls right-to-left,
        // matching retail's pane-fetch order ("nul_proportion" before "nul_sort").
        nw4r::math::VEC3 local = ScalePaneWorldPos(sub->FindPaneByName("nul_sort", 1),
                      sub->FindPaneByName("nul_proportion", 1), sub);
        this->sortMenu.SetPos(&local);
        this->sortMenu.SetSelect((u8)(this->sortCursor + this->sortTop));
        nw4r::math::VEC3 pos = this->sortMenu.GetCursorPos();
        this->mCur18A.setRootPaneTranslate(&pos);
        this->mCur18A.SetVisible(1);
        this->mCur07.SetVisible(0);
        this->sortMenu.Open();
        this->sortMenuOpen = 1;
        this->unk2CF = 0;
        playUISound(3);
    }
}

// Retail 0x80217518: per-frame crystal-box update callback. While the system
// window is open, keep its animation alive (gridActive grid); otherwise close
// the sort menu, step the window-kind counter, or scan the crystal table for
// the selected slot. The scan block is duplicated in source because retail
// holds two inline copies (one for the count!=0 gate, one for the a0
// fallback). Ends by refreshing the page-2 label and beeping 6.
void CMCCrystalBox::advanceCrystalBoxSortMenu(int a) {
    if (this->sortMenu.IsIdle() == 0) return;
    if (this->sysWin.isOpened() != 0) {
        if (this->sysWin.isActive() == 0) {
            return;
        }
        this->sysWin.advancePhase3();
        if (this->gridActive != 0) {
            this->mCur18B.SetVisible(1);
        }
    } else if (this->gridActive != 0) {
        this->gridActive = 0;
        this->gridCursorRow = 0;
        this->gridCursorCol = 0;
        refreshCrystalBoxCursors();
        rebuildCrystalGridTable();
    } else if (this->sortMenuOpen != 0) {
        refreshCrystalBoxCursors();
        this->mCur07.SetVisible(1);
        this->mCur18A.SetVisible(0);
        this->sortMenu.Close();
        this->sortMenuOpen = 0;
    } else if (this->windowKindActive != 0) {
        if (this->state != 3) return;
        if (this->kindPhase == 0) {
            this->windowKindActive = 0;
            this->active = 0;
        } else {
            this->kindPhase = (u8)(this->kindPhase - 1);
            showCrystalBoxStatus();
            refreshCrystalBoxCursors();
            if (this->kindPhase == 0) {
                this->state = 12;
                playCrystalAnim13();
            }
            setPaneVisible(mLayout->GetRootPane()->FindPaneByName("pic_msk01", 1),
                          1);
        }
    } else {
        u16 count = this->data.count;
        u8 a0 = this->mSelTable.mCount;
        CMCCrystalSelTable* selTable = &this->mSelTable;
        if (count != 0 &&
            (a0 == 8 || getCrystalSelTopCount() != 0 ||
             this->data.allFlagsSet() != 0)) {
            // scan #1: walk the 10 rows x 30 columns for the selected slot
            CItemData* sel = selTable->getSelectEntry();
            CMCCrystalData* d = &this->data;
            u8 cur = (u8)d->current;
            u8 last = (u8)((u8)(cur + 1) - 1);
            int found = 0;
            u8 row;
            for (row = 0; row < 10; row++) {
                d->current = row;
                u8 col;
                for (col = 0; col < 30; col++) {
                    if (d->getItemObject(col) == sel) {
                        d->setFlag(col, false);
                        this->cursorRow = col != 0 ? col / 10 : 0;
                        this->cursorCol = col != 0 ? col - this->cursorRow * 10 : 0;
                        refreshCrystalBoxCursors();
                        d->current = row;
                        found = 1;
                        break;
                    }
                }
                if (found != 0) break;
            }
            selTable->release();
            if (found == 0) d->current = last;
            updateCrystalBoxRows();
            setCrystalNameLabel();
            placeCrystalBoxSlots();
            rebuildCrystalGridTable();
        } else {
            if (a0 == 0) {
                this->active = 0;
            } else {
                // scan #2: same search for the a0 != 0 fallback
                CItemData* sel = selTable->getSelectEntry();
            CMCCrystalData* d = &this->data;
            u8 cur = (u8)d->current;
            u8 last = (u8)((u8)(cur + 1) - 1);
            int found = 0;
            u8 row;
            for (row = 0; row < 10; row++) {
                d->current = row;
                u8 col;
                for (col = 0; col < 30; col++) {
                    if (d->getItemObject(col) == sel) {
                        d->setFlag(col, false);
                        this->cursorRow = col != 0 ? col / 10 : 0;
                        this->cursorCol = col != 0 ? col - this->cursorRow * 10 : 0;
                        refreshCrystalBoxCursors();
                        d->current = row;
                        found = 1;
                        break;
                    }
                }
                if (found != 0) break;
            }
            selTable->release();
            if (found == 0) d->current = last;
            updateCrystalBoxRows();
            setCrystalNameLabel();
            placeCrystalBoxSlots();
            rebuildCrystalGridTable();
            }
        }
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName("pic_msk00", 1),
                      selTable->mCount < 2);
    }
    if (a != 0) playUISound(6);
}

// Retail 0x80217940: return the 8-slot selection-table word selected by the
// header (count byte at +0x20, head index at +0x29, slot index byte at
// 0x20+head). Used by the crystal-scan in advanceCrystalBoxSortMenu.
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

// Retail 0x802179D0: aggregate the 8 item-list slots of the scratch head into
// (id, quantity) pairs, bubble-sort them by descending quantity, then publish
// the id list into the head itself (ids at +0x2A, count byte at +0x6A).
void CMCCrystalSelTable::buildIdList() {
    CMCCrystalAggPair pairs[32];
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
                CMCCrystalAggPair& pair = pairs[k];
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
            CMCCrystalAggPair* a = &pairs[j];
            CMCCrystalAggPair* b = &pairs[j + 1];
            if (a->count < b->count) {
                CMCCrystalAggPair t(*a);
                a->set(CMCCrystalAggPair(*b));
                b->set(CMCCrystalAggPair(t));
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
        sortCursor = (u8)sortMenu.GetCursor();
        sortTop = (u8)sortMenu.GetTop();
        advanceCrystalBoxSortMenu(0);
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
        updateCrystalBoxRows();
        setCrystalNameLabel();
        rebuildCrystalSortMenu();
        rebuildCrystalGridTable();
        playUISound(3);
    } else if (windowKindActive != 0) {
        if (state != 3) return;
        if (kindPhase == 2) {
            windowKindActive = 0;
            active = 0;
        } else {
            kindPhase = kindPhase + 1;
            if (kindPhase == 1) {
                kindB = kindA + 1;
                if (kindB >= (int)code80135FDC_getByte_64077()) {
                    kindB = 0;
                }
            }
            showCrystalBoxStatus();
            refreshCrystalBoxCursors();
            if (kindPhase == 1) {
                state = 10;
                playCrystalAnim11();
            }
            if (kindPhase >= 2) {
                setPaneVisible(mLayout->GetRootPane()->FindPaneByName("pic_msk01", 1),
                               0);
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
            placeCrystalBoxSlots();
            if (table->mCount >= 8 || getCrystalSelTopCount() || data->allFlagsSet()) {
                if (table->mCount >= 2) {
                    cursorRow = -2;
                    refreshCrystalBoxCursors();
                }
            }
            setPaneVisible(mLayout->GetRootPane()->FindPaneByName("pic_msk00", 1), table->mCount < 2);
            setCrystalNameLabel();
            rebuildCrystalGridTable();
        } else {
            windowKindActive = 1;
            active = 0;
        }
        playUISound(3);
    }
}

u8 CMCCrystalBox::getCrystalBoxKindA() { return this->kindA; }

u8 CMCCrystalBox::getCrystalBoxKindB() { return this->kindB; }

// Retail 0x802180B4: rebuild the selected-crystal table. Re-initialises the
// 32-slot transient sort table (via initCrystalBoxParamTbl), aggregates the 8-slot
// selection table (+0x1480) into quantity-pair entries, bubble-sorts them by
// quantity, and copies the result into the +0x2D8 sub-table, then refreshes
// the current-item byte and drives the item-implementation virtuals.
CMCCrystalParamTable* CMCCrystalBox::rebuildCrystalBoxSelTable() {
    mParamTable = CMCCrystalParamTable();

    u8 n = 0;
    CMCCrystalBoxParam params[32];
    for (u8 i = 0; i < 32; i++) {
        params[i].set(CMCCrystalBoxParam());
    }

    // Add up the skill values of the placed crystals per skill id.
    CMCCrystalSelTable* table = &this->mSelTable;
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
                params[n++].set(CMCCrystalBoxParam(id, value));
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
                a->set(CMCCrystalBoxParam(*b));
                b->set(CMCCrystalBoxParam(t));
            }
        }
    }

    for (u8 i = 0; i < n; i++) {
        mParamTable.mSlots[mParamTable.mCount++].set(CMCCrystalBoxParam(params[i].m0, params[i].m2));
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

// Table lookup used by the 8-slot selection loop (placeCrystalBoxSlots). Retail calls
// it out-of-line; keep it non-inlined so the caller emits `bl getSelectTableWord`
// instead of the compiler eliminating the read chain.
CItemData* CMCCrystalSelTable::getItem(unsigned int idx) {
    if (idx >= 8) {
        return 0;
    }
    return mItems[(unsigned char)idx];
}


void CMCCrystalBox::tickCrystalBoxPageFwd() {
    if (this->sortMenuOpen != 0) return;
    if (this->windowKindActive != 0) return;

    // Countdown timer at +0x14F2 increments; when it exceeds +0x14F1 it wraps to 0.
    this->pageIndex++;
    if (this->pageIndex >= this->pageCount) {
        this->pageIndex = 0;
    }

    refreshCrystalPagePair(0);
    refreshCrystalBoxName();
    playUISound(0x70);
}

void CMCCrystalBox::tickCrystalBoxPageBack() {
    if (this->sortMenuOpen != 0) return;
    if (this->windowKindActive != 0) return;

    // Countdown timer at +0x14F2; when it wraps sub-range, reload from +0x14F1.
    this->pageIndex--;
    if (this->pageIndex < 0) {
        this->pageIndex = this->pageCount - 1;
    }

    refreshCrystalPagePair(1);
    refreshCrystalBoxName();
    playUISound(0x70);
}

// Retail 0x80218570: initialise the five countdown page labels. Fills the
// page-enable table (1..5) and the page count, then formats each page
// number into two pane-name buffers and toggles each pane's visibility
// from whether that page is enabled / is the selected one. Ends by
// refreshing the neighbouring-page pair (refreshCrystalPagePair).
void CMCCrystalBox::initCrystalPageLabels() {
    char bufA[0x20];
    char bufB[0x20];
    int val;
    u8 idx;
    this->field_14EC[0] = 1;
    this->field_14EC[1] = 2;
    this->field_14EC[2] = 3;
    this->field_14EC[3] = 4;
    this->field_14EC[4] = 5;
    this->pageCount = 5;
    // Retail's loop tests the counter at the bottom (cmplwi/blt).
    u8 i;
    for (i = 0; i < 5; i++) {
        val = (u8)i + 1;
        sprintf(bufA, "pic_tbbcon%02d", val);
        sprintf(bufB, "pic_tbbcof%02d", val);
        idx = i;
        bool selVis = false;
        bool otherVis = false;
        if (this->field_14EC[idx] != 0) {
            if (idx == this->pageIndex) {
                selVis = true;
                otherVis = false;
            } else {
                selVis = false;
                otherVis = true;
            }
        }
        // Retail reloads the layout and its +0x10 sub-object per call.
        setPaneVisible(
            mLayout->GetRootPane()->FindPaneByName(bufA, 1),
            selVis);
        setPaneVisible(
            mLayout->GetRootPane()->FindPaneByName(bufB, 1),
            otherVis);
    }
    refreshCrystalPagePair(0);
}

// Retail 0x802186A8: crystal-box update with a system-window (CSysWin at
// +0x290) tie-in. When the sort menu is idle and the cursor is not in the
// -1 state, either refresh the open window (field_14A0 == 0 with a pending
// crystal) or open/update it with the current item's name; otherwise fall
// back to opening the window for the first time.
void CMCCrystalBox::updateCrystalBoxSysWin() {
    if (this->sortMenu.IsOpen() != 0) return;
    if (this->cursorRow == -1) return;

    if (this->mSelTable.mCount == 0) {
        if (this->sysWin.isOpened() != 0) {
            // Window already open: keep it alive while the crystal animates.
            if (this->gridActive == 0) return;
            if (this->sysWin.isActive() == 0) return;
            this->sysWin.advancePhase3();
            if (this->gridActive == 0) return;
            this->mCur18B.SetVisible(1);
            return;
        }
        // No window: only open it when a crystal exists at the current slot.
        if (this->data.getItemObject(
                          (u8)(this->cursorCol + (u8)this->cursorRow * 10)) == 0) {
            playUISound(5);
            return;
        }
    }

    if (this->gridActive != 0) {
        if (this->sysWin.isOpened() != 0) {
            // Window already open: keep it alive while the crystal animates.
            if (this->sysWin.isActive() == 0) return;
            this->sysWin.advancePhase3();
            if (this->gridActive == 0) return;
            this->mCur18B.SetVisible(1);
            return;
        }
        if (this->cursorCrystalId != 0) {
            // Open the window with the current item name; cursorCrystalId doubles as
            // the 3-arg BdatGetPtrDirect key (retail hoists the r5 load above the
            // branch that also tests it).
            char* msg = BdatGetPtrDirect(gpCrystalBoxSkillBdat,
                                      "help", this->cursorCrystalId);
            this->sysWin.switchKindPane(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);
            this->sysWin.setKindContent(msg, 0);
            this->sysWin.applyKind(1);
            this->sysWin.openPhase1();
            this->mCur18B.SetVisible(0);
            return;
        }
        playUISound(5);
        return;
    }

    // First open: mark active and refresh the list.
    if (this->sysWin.isOpened() != 0) return;
    this->gridActive = 1;
    this->gridCursorRow = 0;
    this->gridCursorCol = 0;
    refreshCrystalBoxCursors();
    rebuildCrystalGridTable();
    playUISound(2);
}

// Retail 0x80218878: return the current crystal-state action id (0x33-0x36)
// or 0x30+active depending on which sub-view / flag is pending.
int CMCCrystalBox::getCrystalBoxAction() {
    if (this->sysWin.isOpened() != 0) return 0x0;
    if (this->sortMenu.IsOpen() != 0) return 0x32;
    if (this->gridActive != 0) return 0x36;
    if (this->cursorRow == -1) return 0x35;
    if (this->cursorRow == -2) return 0x34;
    u8 idx = this->cursorCol + (u8)this->cursorRow * 10;
    if (this->data.getFlag(idx) != 0) return 0x33;
    return 0x30 + (this->mSelTable.mCount != 0);
}

void CMCCrystalBox::deselectCrystalBoxItem() {
    if (this->sysWin.isOpened() != 0) return;
    if (this->gridActive != 0) return;
    if (this->sortMenuOpen != 0) return;
    if (this->windowKindActive != 0) return;
    if (this->mSelTable.mCount != 0) return;
    this->cursorRow = -1;
    refreshCrystalBoxCursors();
    setCrystalNameLabel();
    rebuildCrystalGridTable();
    playUISound(0x2);
}

// Retail 0x802189D4: when sub-object 6's animation finishes, enter state 2
// and play back animation 7.
void CMCCrystalBox::onCrystalAnimToState2() {
    if (advanceAnimTransform(this->mAnim0, 1.0f) != 0) {
        this->state = 2;
        playCrystalAnim7();
    }
}

void CMCCrystalBox::onCrystalAnimToState3() {
    if (advanceAnimTransform(this->mAnim1, 1.0f) == 0) return;
    this->state = 3;
    playCrystalAnim8();
    this->active = 1;
    this->mCur07.SetVisible(1);
    this->mCur09.SetVisible(1);
    refreshCrystalBoxCursors();
}

// Retail 0x80218A94: when sub-object 7's animation finishes, play back
// animation 6 and enter state 5.
void CMCCrystalBox::onCrystalAnimToState5() {
    if (AnimRewindFrame(this->mAnim1, 1.0f) != 0) {
        playCrystalAnim6();
        this->state = 5;
    }
}

void CMCCrystalBox::onCrystalAnimToIdle() {
    if (AnimRewindFrame(this->mAnim0, 1.0f) == 0) return;
    this->active = 1;
    this->state = 0;
    this->mCur07.SetVisible(0);
}

void CMCCrystalBox::onCrystalAnim14Idle() {
    if (advanceAnimTransform(this->mAnim8, 1.0f) == 0) return;
    this->active = 1;
    this->state = 0;
    this->mCur07.SetVisible(0);
}

// Retail 0x80218B90: when sub-object 9's animation finishes, enter state 9
// and play back animation 10.
void CMCCrystalBox::onCrystalAnimToState9() {
    if (advanceAnimTransform(this->mAnim3, 1.0f) != 0) {
        this->state = 9;
        playCrystalAnim10();
    }
}

void CMCCrystalBox::onCrystalAnim9ToState3() {
    if (advanceAnimTransform(this->mAnim4, 1.0f) == 0) return;
    this->active = 1;
    refreshCrystalBoxCursors();
    this->state = 3;
}

// Retail 0x80218C30: when sub-object 11's animation finishes, enter state 3.
void CMCCrystalBox::onCrystalAnim11State3() {
    if (advanceAnimTransform(this->mAnim5, 1.0f) != 0) {
        this->state = 3;
    }
}

void CMCCrystalBox::onCrystalAnim12State3() {
    if (advanceAnimTransform(this->mAnim6, 1.0f) == 0) return;
    this->state = 3;
    this->mAnim6->SetFrame(0.0f);
}

// Retail 0x80218CC4: when sub-object 13's animation finishes, enter state 3.
void CMCCrystalBox::onCrystalAnim13State3() {
    if (advanceAnimTransform(this->mAnim7, 1.0f) != 0) {
        this->state = 3;
    }
}

void CMCCrystalBox::onCrystalAnimToState14() {
    if (AnimRewindFrame(this->mAnim4, 1.0f) == 0) return;
    this->state = 0xe;
    playCrystalAnim9();
}

void CMCCrystalBox::onCrystalAnimResetState3() {
    if (AnimRewindFrame(this->mAnim3, 1.0f) == 0) return;
    this->active = 1;
    this->data.current = 0;   // +0x13DC
    refreshCrystalBoxName();
    this->mLayout->Animate(0);
    playCrystalAnim8();
    refreshCrystalBoxCursors();
    this->mCur09.SetVisible(1);
    this->state = 3;
}

// Retail 0x80216F8C: (re)load the crystal box after its archive lands.
// Gated on the layout being live and a flag inside the loaded resource;
// refreshes the crystal-state row, re-inits the box-head scratch (the
// same helper the ctor uses at +0x1480), copies the scratch into the
// page-slot tables, and enters the visible state.
void CMCCrystalBox::loadCrystalBoxArchive() {
    if (this->mLayout == 0 || this->mArcAcc1 == 0 || gpCrystalBoxSkillBdat == 0) {
        return;
    }
    BuildSlotItemLists(1);
    initCrystalPageLabels();
    this->data.collectByTarget(this->field_14EC[this->pageIndex]);
    mSelTable = CMCCrystalSelTable();

    refreshCrystalBoxName();
    placeCrystalBoxSlots();
    this->ready = 1;
    this->loaded = 1;
}

// Retail 0x80218EF0: resolve the message texture for one crystal slot and
// publish it into the box. When the slot holds an item, its kind picks the
// message id; otherwise the crystal id is looked up through the BDAT table.
void CMCCrystalBox::setCrystalSlotTexture(u16 id, CItemData* item, u8 i) {
    // Retail materialises the null-checked item into a saved register via a
    // conditional move (cmpwi on the param reg + mr/li pair) before the gate.
    CItemData* it = item != 0 ? item : 0;
    TPLPalette* tex = 0;
    if (it != 0) {
        CItemImpl* inst = CItem_initItemImplInstances(it);
        if ((u16)inst->isCylinder(it) == 0) {
            if (it->IsKind9State2() != 0) {
                tex = static_cast<TPLPalette*>(this->mArcAcc1
                          ->GetResource(0x74696D67, MakeTplNameSysFile(0x155), 0));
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
                    tex = static_cast<TPLPalette*>(this->mArcAcc1
                          ->GetResource(0x74696D67, m, 0));
                } else {
                    tex = static_cast<TPLPalette*>(this->mArcAcc0
                          ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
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
                tex = static_cast<TPLPalette*>(this->mArcAcc1
                          ->GetResource(0x74696D67, m, 0));
            } else {
                tex = static_cast<TPLPalette*>(this->mArcAcc0
                          ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
            }
        }
    }
    if (tex == 0) {
        if (id != 0) {
            tex = static_cast<TPLPalette*>(this->mArcAcc1
                      ->GetResource(
                          0x74696D67,
                          MakeTplNameSysFile((u16)BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon_base",
                                                       id)),
                          0));
            if (tex == 0) {
                tex = static_cast<TPLPalette*>(this->mArcAcc0
                          ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
            }
        } else {
            tex = static_cast<TPLPalette*>(this->mArcAcc0
                      ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
        }
    }
    if (tex != 0) {
        char buf[0x20];
        sprintf(buf, "pic_btnbs%02d", i + 1);
        PaneSetTexPaletteByName(this->mLayout, (const char*)buf, tex);
    }
}

// Retail 0x8021928C: mirror of setCrystalSlotTexture with the countdown pane label
// at a different offset.
void CMCCrystalBox::setCrystalSlotTexAlt(u16 id, CItemData* item, u8 i) {
    CItemData* it = item != 0 ? item : 0;
    TPLPalette* tex = 0;
    if (it != 0) {
        CItemImpl* inst = CItem_initItemImplInstances(it);
        if ((u16)inst->isCylinder(it) == 0) {
            if (it->IsKind9State2() != 0) {
                tex = static_cast<TPLPalette*>(this->mArcAcc1
                          ->GetResource(0x74696D67, MakeTplNameSysFile(0x155), 0));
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
                    tex = static_cast<TPLPalette*>(this->mArcAcc1
                              ->GetResource(0x74696D67, m, 0));
                } else {
                    tex = static_cast<TPLPalette*>(this->mArcAcc0
                              ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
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
                tex = static_cast<TPLPalette*>(this->mArcAcc1
                          ->GetResource(0x74696D67, m, 0));
            } else {
                tex = static_cast<TPLPalette*>(this->mArcAcc0
                          ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
            }
        }
    }
    if (tex == 0) {
        if (id != 0) {
            tex = static_cast<TPLPalette*>(this->mArcAcc1
                      ->GetResource(
                          0x74696D67,
                          MakeTplNameSysFile((u16)BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon_base",
                                                       id)),
                          0));
            if (tex == 0) {
                tex = static_cast<TPLPalette*>(this->mArcAcc0
                          ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
            }
        } else {
            tex = static_cast<TPLPalette*>(this->mArcAcc0
                      ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
        }
    }
    if (tex != 0) {
        char buf[0x20];
        sprintf(buf, "pic_setbs%02d", i + 1);
        PaneSetTexPaletteByName(this->mLayout, (const char*)buf, tex);
    }
}

// Retail 0x80219628: resolve the message texture for a crystal slot, then
// publish both the message and the remaining-capacity string. The slot-0x80
// item state picks the "in box" vs "not yet" message sets; a placed item's
// sub-count drives the capacity label.
void CMCCrystalBox::setCrystalSlotCapacity(u16 id, CItemData* item, u8 i) {
    CItemData* it = item != 0 ? item : 0;
    TPLPalette* tex = 0;
    if (it != 0) {
        CItemImpl* inst = CItem_initItemImplInstances(it);
        if ((u16)inst->isCylinder(it) == 0) {
            if (it->IsKind9State2() != 0 || isCrystalKindGem(it) != 0 ||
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
                    tex = static_cast<TPLPalette*>(this->mArcAcc1
                              ->GetResource(0x74696D67, m, 0));
                } else {
                    tex = static_cast<TPLPalette*>(this->mArcAcc0
                              ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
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
                tex = static_cast<TPLPalette*>(this->mArcAcc1
                          ->GetResource(0x74696D67, m, 0));
            } else {
                tex = static_cast<TPLPalette*>(this->mArcAcc0
                          ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
            }
        }
    }
    if (tex == 0) {
        if (id != 0) {
            tex = static_cast<TPLPalette*>(this->mArcAcc1
                      ->GetResource(
                          0x74696D67,
                          MakeTplNameSysFile((u16)BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon",
                                                       id)),
                          0));
            if (tex == 0) {
                tex = static_cast<TPLPalette*>(this->mArcAcc0
                          ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
            }
        } else {
            tex = static_cast<TPLPalette*>(this->mArcAcc0
                      ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
        }
    }
    if (tex != 0) {
        char buf[0x20];
        int i1 = i + 1;
        sprintf(buf, "pic_icon%02d", i1);
        PaneSetTexPaletteByName(this->mLayout, (const char*)buf, tex);
        const char* cap = 0;
        if (it != 0) {
            u32 cnt = CItem_initItemImplInstances(it)
                          ->getRank(it);
            cap = BdatTouchStringCell("MNU_item", "name",
                                30 - ((u8)cnt - 1));
        }
        sprintf(buf, "txt_num%02d", i1);
        LayoutSetTextBoxFmtValue(this->mLayout, buf, cap, 0);
    }
}

// Item-kind check: vtable word bits 16-19 == 9 and byte at +7 has flag 1.
int isCrystalKindGem(CItemData* item) {
    return item->mWord.mKind == 9 && item->mByte7.mState == 1;
}

// Retail 0x80219A64: mirror of setCrystalSlotCapacity with the two countdown pane
// labels at different offsets.
void CMCCrystalBox::setCrystalSlotCapAlt(u16 id, CItemData* item, u8 i) {
    CItemData* it = item != 0 ? item : 0;
    TPLPalette* tex = 0;
    if (it != 0) {
        CItemImpl* inst = CItem_initItemImplInstances(it);
        if ((u16)inst->isCylinder(it) == 0) {
            if (it->IsKind9State2() != 0 || isCrystalKindGem(it) != 0 ||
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
                    tex = static_cast<TPLPalette*>(this->mArcAcc1
                              ->GetResource(0x74696D67, m, 0));
                } else {
                    tex = static_cast<TPLPalette*>(this->mArcAcc0
                              ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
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
                tex = static_cast<TPLPalette*>(this->mArcAcc1
                          ->GetResource(0x74696D67, m, 0));
            } else {
                tex = static_cast<TPLPalette*>(this->mArcAcc0
                          ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
            }
        }
    }
    if (tex == 0) {
        if (id != 0) {
            tex = static_cast<TPLPalette*>(this->mArcAcc1
                      ->GetResource(
                          0x74696D67,
                          MakeTplNameSysFile((u16)BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData,
                                                       "icon",
                                                       id)),
                          0));
            if (tex == 0) {
                tex = static_cast<TPLPalette*>(this->mArcAcc0
                          ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
            }
        } else {
            tex = static_cast<TPLPalette*>(this->mArcAcc0
                      ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
        }
    }
    if (tex != 0) {
        char buf[0x20];
        int i1 = i + 1;
        sprintf(buf, "pic_seticon%02d", i1);
        PaneSetTexPaletteByName(this->mLayout, (const char*)buf, tex);
        const char* cap = 0;
        if (it != 0) {
            u32 cnt = CItem_initItemImplInstances(it)
                          ->getRank(it);
            cap = BdatTouchStringCell("MNU_item", "name",
                                30 - ((u8)cnt - 1));
        }
        sprintf(buf, "txt_num_set%02d", i1);
        LayoutSetTextBoxFmtValue(this->mLayout, buf, cap, 0);
    }
}

// Retail 0x80219E70: refresh the crystal box display / name.
void CMCCrystalBox::refreshCrystalBoxName() {
    CMCCrystalData* d = &this->data;
    if (this->mSelTable.mCount == 0) {
        d->collectByTarget(this->field_14EC[this->pageIndex]);
    }
    u8 pages = d->getPageCount();
    setLayoutTextBoxNumber(this->mLayout, "txt_pg01", pages);
    updateCrystalBoxRows();
    setCrystalNameLabel();
    rebuildCrystalSortMenu();
    this->crystalInfo.isActive();
}

// Retail 0x80219F0C: rebuild the crystal-box display. Depending on the row
// count, the per-row number panes and the countdown label are refreshed, the
// selection table is repopulated from the current page, and every slot pane
// is re-labelled with the message resources from setCrystalSlotTexture / setCrystalSlotCapacity.
void CMCCrystalBox::updateCrystalBoxRows() {
    CMCCrystalData* d = &this->data;
    u8 active = d->getPageCount();
    char buf[0x20];
    char buf2[0x20];
    if (active > 1) {
        // Row-count header pane plus the ten per-row number panes.
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                          "nul_pg", 1),
                      1);
        for (u8 n = 0; n < 10; n++) {
            sprintf(buf, "pic_pghole%02d", n + 1);
            setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                              buf, 1),
                          n < active);
        }
        setLayoutTextBoxNumber(this->mLayout,
                      "txt_pg00", (u8)(d->current + 1));
        nw4r::lyt::Pane* pane =
            mLayout->GetRootPane()->FindPaneByName(
                "pic_pghole_on", 1);
        nw4r::math::VEC3 vec = this->sizePaneTranslate;
        // Slide the highlight one row step per selected crystal and up one
        // step per unused row. The signed/unsigned int -> float conversions
        // emit the retail 2^52+2^31 and 2^52 pool words at their first uses.
        vec.x = vec.x + (16.0f * (u8)(10 - active) + 16.0f * ((u8)(d->current + 1) - 1));
        pane->SetTranslate(vec);
    } else {
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                          "nul_pg", 1),
                      0);
    }
    for (u8 i = 0; i < 0x1E; i++) {
        u16 v = d->getSubCategory(i);
        CItemData* obj = d->getItemObject(i);
        setCrystalSlotTexture(v, obj, i);
        setCrystalSlotCapacity(v, obj, i);
        sprintf(buf2, "pic_off%02d", i + 1);
        // Unsigned counts: retail compares the slot state with cmplw.
        // Inline slot-state call keeps the result out of a callee-saved
        // register (retail passes it straight through).
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                          buf2, 1),
                      d->getFlag(i));
        // Grey out slots whose crystal is not among the currently held page
        // slots (field_14AA); the second state call returning 0 means the
        // slot is empty this page.
        bool found = false;
        if (!d->getFlag(i)) {
            for (u8 k = 0; k < this->mSelTable.mIdCount; k++) {
                u16 id = this->mSelTable.getId(k);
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
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                          buf2, 1),
                      found);
        sprintf(buf2, "pic_rcm%02d_01", i + 1);
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(
                          buf2, 1),
                      found);
    }
}

// Retail 0x8021A2B8: set the current crystal's name label and mirrored info.
void CMCCrystalBox::setCrystalNameLabel() {
    CItemData* q;
    u16 p;
    u8 idx = this->cursorCol + (u8)this->cursorRow * 10;
    CMCCrystalData* d = &this->data;
    char* name = d->getItemName(idx);
    LayoutSetTextBoxFmtValue(this->mLayout,
                  "txt_name", name, 0);
    if (this->crystalInfo.isActive() != 0) {
        if (this->cursorRow < 3) {
            // Retail evaluates MakeCrystal_GetItemObject before MakeCrystal_GetSubCategory and keeps
            // the object pointer result in a saved register across the second
            // call.
            q = d->getItemObject(idx);
            p = d->getSubCategory(idx);
            this->crystalInfo.ShowItem(p, q);
        } else {
            this->crystalInfo.ShowItem(0, 0);
        }
    }
}

// Retail 0x8021A384: refresh the crystal-box labels and sub-cursors. When
// the sort grid is active (gridActive), the grid cursor row is formatted into
// the +0xE4 cursor; otherwise the sort-menu / countdown / normal paths
// format a pane pair and drive the +0x6C/+0xCC cursor; the window-kind
// (windowKindActive) paths scale a quad by a pane float and drive +0xB4/+0xCC.
void CMCCrystalBox::refreshCrystalBoxCursors() {
    // Buffers declared in retail stack order (first-declared -> highest slot).
    char bufD0[0x20];   // sort-menu sprintf
    char bufB0[0x20];   // countdown sprintf
    char buf90[0x20];   // normal sprintf
    char buf70[0x20];   // window-kind <2 sprintf
    char buf50[0x20];   // window-kind >=2 sprintf
    bool flag;          // window-kind <2 guard (retail keeps it in r30; bool: no int->bool convert)
    if (this->gridActive != 0) {
        this->mCur18B.setRootPaneTranslate(&this->crystalInfo.GetListPanePos((u8)this->gridCursorRow));
        this->mCur18B.SetVisible(1);
        this->mCur07.SetVisible(0);
        this->mCur16.SetVisible(0);
        this->mCur11.SetVisible(0);
    } else {
        this->mCur18B.SetVisible(0);
        if (this->windowKindActive == 0) {
            if (this->cursorRow == -2) {
                // sort-menu path: page label + the two panes into +0xCC.
                sprintf(bufD0, "nul_button");
                nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(bufD0, 1);
                nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                this->mCur16.setRootPaneTranslate(&ScalePaneWorldPos(paneA, paneB, mLayout->GetRootPane()));
                this->mCur16.SetVisible(1);
                this->mCur07.SetVisible(0);
            } else if (this->cursorRow == -1) {
                // countdown path: ticker + 1 into +0x6C.
                sprintf(bufB0, "pic_cat%02d", this->pageIndex + 1);
                nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(bufB0, 1);
                nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                this->mCur07.setRootPaneTranslate(&ScalePaneWorldPos(paneA, paneB, mLayout->GetRootPane()));
                this->mCur07.SetVisible(1);
                this->mCur16.SetVisible(0);
            } else {
                // normal path: the current crystal index + 1 into +0x6C.
                sprintf(buf90, "pic_icon%02d",
                        this->cursorCol + this->cursorRow * 10 + 1);
                nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(buf90, 1);
                nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                this->mCur07.setRootPaneTranslate(&ScalePaneWorldPos(paneA, paneB, mLayout->GetRootPane()));
                this->mCur07.SetVisible(1);
                this->mCur16.SetVisible(0);
            }
        } else {
            if (this->kindPhase < 2) {
                // window-kind counter path: scale the quad by the pane float.
                sprintf(buf70, "nul_pcface%02d", this->kindPhase + 1);
                nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(buf70, 1);
                nw4r::math::VEC3 buf44 = AccumPaneWorldPos(paneA);
                nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                buf44.x *= paneB->GetScale().x;
                this->mCur11.setRootPaneTranslate(&buf44);
                this->mCur11.SetVisible(1);
                this->mCur16.SetVisible(0);
                flag = 0;
                if (code80135FDC_getByte_64077() > 2 || this->kindPhase != 1) {
                    flag = 1;
                }
                this->mCur11.ShowTwoPanes(flag);
            } else {
                // window-kind done path: +0xCC cursor.
                sprintf(buf50, "txt_button01");
                nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(buf50, 1);
                nw4r::math::VEC3 buf38 = AccumPaneWorldPos(paneA);
                nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName("nul_proportion", 1);
                buf38.x *= paneB->GetScale().x;
                this->mCur16.setRootPaneTranslate(&buf38);
                this->mCur16.SetVisible(1);
                this->mCur11.SetVisible(0);
            }
        }
    }
}

// Retail 0x8021A7F4: refresh the sort-menu label from the current crystal id.
void CMCCrystalBox::rebuildCrystalSortMenu() {
    int arr[3] = { 0x44, 0x58, 0 };
    unsigned long id = CItemBlock_getFlag120EC(9);
    int idx = (int)id & 0xFFFF;
    char* s1 = BdatTouchStringCell("MNU_item", "name", arr[idx]);
    LayoutSetTextBoxFmtValue(this->mLayout,
                  "txt_soat01", s1, 0);
    if (this->sortMenu.IsReady() != 0) {
        this->sortMenu.Clear();
        u8 i = 0;
        while (1) {
            if (arr[i] <= 0) break;
            this->sortMenu.Add(
                          BdatTouchStringCell("MNU_item",
                                        "name", arr[i]));
            i++;
        }
        this->sortMenu.SetSelect(this->sortCursor + this->sortTop);
    }
}

// Retail 0x8021A8D8: walk the 8-slot selection table at +0x1480 and feed each
// entry (id = high 16 bits of the first word) to the two placement handlers.
void CMCCrystalBox::placeCrystalBoxSlots() {
    CMCCrystalSelTable* selTable = &this->mSelTable;
    unsigned int i;
    for (i = 0; i < 8; i++) {
        CItemData* item = selTable->getItem((unsigned char)i);
        unsigned int raw;
        if (item != 0) {
            raw = item->mWord.mId;
        } else {
            raw = 0;
        }
        unsigned short id = (unsigned short)raw;
        setCrystalSlotTexAlt(id, item, (unsigned char)i);
        setCrystalSlotCapAlt(id, item, (unsigned char)i);
    }
}

// Retail 0x80218B10: rebuild the 8x8 crystal-grid aggregation table. Clears a
// 32-slot transient table of {id, qty, flag} records, merges every item found
// in the 8 page slots (name id via vtable slot 0x4C, quantity via 0x64) plus
// the currently selected crystal (when cursorRow >= 0), bubble-sorts by quantity
// then by flag, and pushes the first 8 entries (offset by the scroll row
// gridCursorCol, highlighting the cursor row gridCursorRow) into the crystal-info pane.
void CMCCrystalBox::rebuildCrystalGridTable() {
    u8 n = 0;
    CMCCrystalGridRec recs[32];
    for (u8 i = 0; i < 32; i++) {
        recs[i].set(CMCCrystalGridRec(0, 0, 0));
    }

    // Add up the skill values of the placed crystals per skill id.
    CMCCrystalSelTable* table = &this->mSelTable;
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
                recs[n++].set(CMCCrystalGridRec(id, value, 0));
            }
        }
    }

    // Add the crystal under the cursor when it is not placed yet; the rows it
    // changes are flagged.
    if (this->cursorRow >= 0) {
        u8 idx = this->cursorCol + this->cursorRow * 10;
        CMCCrystalData* d = &this->data;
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
                        recs[n++].set(CMCCrystalGridRec(id, value, 1));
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
                a->set(CMCCrystalGridRec(*b));
                b->set(CMCCrystalGridRec(t));
            }
        }
    }
    for (u8 i = 0; i < n - 1; i++) {
        for (u8 j = 0; j < n - 1 - i; j++) {
            CMCCrystalGridRec* a = &recs[j];
            CMCCrystalGridRec* b = &recs[j + 1];
            if (a->m4 < b->m4) {
                CMCCrystalGridRec t(*a);
                a->set(CMCCrystalGridRec(*b));
                b->set(CMCCrystalGridRec(t));
            }
        }
    }

    this->crystalInfo.ClearSlots();
    this->cursorCrystalId = 0;
    for (u8 i = 0; i < 8; i++) {
        int row = i + this->gridCursorCol;
        if (row >= n) break;
        CMCCrystalGridRec& rec = recs[row];
        if (i == this->gridCursorRow) {
            this->cursorCrystalId = rec.m0;
        }
        this->crystalInfo.FillSlot(i, rec.m0, rec.m2, rec.m4);
    }
    this->mScrollBar.UpdateThumb(8, n);
    this->mScrollBar.PlaceThumb(this->gridCursorCol);
    this->gridCount = n;
}

// CMCCrystalBox holds a nw4r::lyt::Layout* at +0x38 (== mLayout) with the
// anim transform to play at +0x3C..+0x5F. These play back a bound animation.
void CMCCrystalBox::playCrystalAnim6() {
    this->mLayout->UnbindAllAnimation();
    this->mLayout->BindAnimation(this->mAnim0);
    this->mLayout->SetAnimationEnable(this->mAnim0, true);
    this->mLayout->Animate(0);
}

void CMCCrystalBox::playCrystalAnim7() {
    this->mLayout->UnbindAllAnimation();
    this->mLayout->BindAnimation(this->mAnim1);
    this->mLayout->SetAnimationEnable(this->mAnim1, true);
    this->mLayout->Animate(0);
}

void CMCCrystalBox::playCrystalAnim8() {
    this->mLayout->UnbindAllAnimation();
    this->mLayout->BindAnimation(this->mAnim2);
    this->mLayout->SetAnimationEnable(this->mAnim2, true);
    this->mLayout->Animate(0);
}

void CMCCrystalBox::playCrystalAnim9() {
    this->mLayout->UnbindAllAnimation();
    this->mLayout->BindAnimation(this->mAnim3);
    this->mLayout->SetAnimationEnable(this->mAnim3, true);
    this->mLayout->Animate(0);
}

void CMCCrystalBox::playCrystalAnim10() {
    this->mLayout->UnbindAllAnimation();
    this->mLayout->BindAnimation(this->mAnim4);
    this->mLayout->SetAnimationEnable(this->mAnim4, true);
    this->mLayout->Animate(0);
}

void CMCCrystalBox::playCrystalAnim11() {
    this->mLayout->UnbindAllAnimation();
    this->mLayout->BindAnimation(this->mAnim5);
    this->mLayout->SetAnimationEnable(this->mAnim5, true);
    this->mAnim5->SetFrame(0.0f);
    this->mLayout->Animate(0);
}

void CMCCrystalBox::playCrystalAnim12() {
    this->mLayout->UnbindAllAnimation();
    this->mLayout->BindAnimation(this->mAnim6);
    this->mLayout->SetAnimationEnable(this->mAnim6, true);
    this->mLayout->Animate(0);
}

void CMCCrystalBox::playCrystalAnim13() {
    this->mLayout->UnbindAllAnimation();
    this->mLayout->BindAnimation(this->mAnim7);
    this->mLayout->SetAnimationEnable(this->mAnim7, true);
    this->mAnim7->SetFrame(0.0f);
    this->mLayout->Animate(0);
}

void CMCCrystalBox::playCrystalAnim14() {
    this->mLayout->UnbindAllAnimation();
    this->mLayout->BindAnimation(this->mAnim8);
    this->mLayout->SetAnimationEnable(this->mAnim8, true);
    this->mLayout->Animate(0);
}

// Retail 0x8021B344: refresh the window-kind counter labels. When kindPhase is
// 0 the current counter value formats two numeric panes plus a message;
// when it is 1, three window rows ((value-1)*3 + 0x40..0x42) are formatted,
// the crystal name is resolved through the BDAT table, a rank pane is chosen
// from the id thresholds, and a scale/position pane is sprintf'd with id/30
// and id/20.
void CMCCrystalBox::showCrystalBoxStatus() {
    if (this->kindPhase == 0) {
        char* msg;
        u8 v = GetCollectedFlagByte((u8)this->kindA);
        msg = BdatTouchStringCell("MNU_crystal", "info", v + 10);
        LayoutSetTextBoxFmtValue(this->mLayout, "txt_pccmt01_00", msg, 0);
        msg = BdatTouchStringCell("MNU_crystal", "info", v + 18);
        LayoutSetTextBoxFmtValue(this->mLayout, "txt_pccmt01_01", msg, 0);
        msg = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", v));
        TPLPalette* res = static_cast<TPLPalette*>(this->mArcAcc0
                        ->GetResource(0x74696D67, msg, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(this->mLayout, "pic_pcface01", res);
        }
        LayoutSetTextBoxFmtValue(this->mLayout, "txt_pccmt02_00",
                      "", 0);
        LayoutSetTextBoxFmtValue(this->mLayout, "txt_pccmt02_01",
                      "", 0);
        LayoutSetTextBoxFmtValue(this->mLayout, "txt_pccmt02_02",
                      "", 0);
        TPLPalette* res2 = static_cast<TPLPalette*>(this->mArcAcc0
                         ->GetResource(0x74696D67, "mf00_com00_dmy.tpl", 0));
        if (res2 != 0) {
            PaneSetTexPaletteByName(this->mLayout, "pic_pcface02", res2);
        }
        LayoutSetTextBoxFmtValue(this->mLayout, "txt_kizuna01",
                      "", 0);
    } else if (this->kindPhase == 1) {
        char* msg;
        u8 v = GetCollectedFlagByte((u8)this->kindB);
        int row = (v - 1) * 3;
        msg = BdatTouchStringCell("MNU_crystal", "info", row + 0x40);
        LayoutSetTextBoxFmtValue(this->mLayout, "txt_pccmt02_00", msg, 0);
        msg = BdatTouchStringCell("MNU_crystal", "info", row + 0x41);
        LayoutSetTextBoxFmtValue(this->mLayout, "txt_pccmt02_01", msg, 0);
        msg = BdatTouchStringCell("MNU_crystal", "info", row + 0x42);
        LayoutSetTextBoxFmtValue(this->mLayout, "txt_pccmt02_02", msg, 0);
        msg = MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", v));
        TPLPalette* res = static_cast<TPLPalette*>(this->mArcAcc0
                        ->GetResource(0x74696D67, msg, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(this->mLayout, "pic_pcface02", res);
        }
        int charA = GetCollectedFlagByte((u8)this->kindA);
        int charB = GetCollectedFlagByte((u8)this->kindB);
        u16 id = LookupRelateValue(charA, charB);
        // u16-param view: retail emits clrlwi 16 on the id argument here.
        setLayoutTextBoxNumber(this->mLayout,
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
        TPLPalette* res2 = static_cast<TPLPalette*>(this->mArcAcc0
                         ->GetResource(0x74696D67, s, 0));
        if (res2 != 0) {
            PaneSetTexPaletteByName(this->mLayout, "pic_kizline", res2);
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
        TPLPalette* res3 = static_cast<TPLPalette*>(this->mArcAcc0
                         ->GetResource(0x74696D67, s2, 0));
        if (res3 != 0) {
            PaneSetTexPaletteByName(this->mLayout, "pic_kizuna01", res3);
        }
        // Countdown pane: scale id into a screen coordinate, then format
        // id/30 and id/20 into the +0x365 label. The u32->f32 conversion
        // emits the 2^52 pool word at its retail first-use position; the
        // struct-wrapped buffer sorts before the cvt temp so their stack
        // slots match retail (sp+0x08 / sp+0x28). Divisions stay after the
        // BdatTouchStringCell call (retail order).
        struct { char b[0x20]; } buf;
        u16 val = 0.04f * id + 100.0f;
        char* num = BdatTouchStringCell("MNU_crystal", "info",
                                  0x30);
        sprintf(buf.b, "%d%s%d", (u8)(val / 30), num,
                (u8)(val / 20));
        LayoutSetTextBoxText(this->mLayout, "txt_crnum00",
                      buf.b, 0);
    }
}

// Retail 0x8021B7EC: refresh the two countdown labels. Picks the pair of
// indices (current ticker + the neighbour), formats "N+1" into two panes via
// the layout sub-object's slot-0x3C virtual, and sets each pane's visibility
// from whether the crystal entry is present / selected.
void CMCCrystalBox::refreshCrystalPagePair(int dir) {
    s8 pair[2];
    char bufSel[0x20];   // fmt +0x86 (retail sp+0x30)
    char bufOther[0x20]; // fmt +0x95 (retail sp+0x10)
    pair[0] = this->pageIndex;
    pair[1] = dir != 0 ? this->pageIndex + 1 : this->pageIndex - 1;
    if (pair[1] < 0) pair[1] = this->pageCount - 1;
    else if (pair[1] >= this->pageCount) pair[1] = 0;
    // Retail keeps the counter wide (unmasked cmpli against 2) but masks it
    // for the pair[] subscript.
    for (u32 i = 0; i < 2; i++) {
        sprintf(bufSel, "pic_tbbcon%02d", pair[(u8)i] + 1);
        sprintf(bufOther, "pic_tbbcof%02d", pair[(u8)i] + 1);
        // Both flags are initialised eagerly and re-assigned in each branch,
        // with the entry lookup between the two initialisers (retail order).
        bool flagA = false;
        s32 idx = pair[(u8)i];
        bool flagB = false;
        if (this->field_14EC[idx] != 0) {
            if (idx == this->pageIndex) {
                flagA = true;
                flagB = false;
            } else {
                flagA = false;
                flagB = true;
            }
        }
        // Retail reloads layout and the +0x10 sub-object per call (no CSE).
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(bufSel, 1), flagA);
        setPaneVisible(mLayout->GetRootPane()->FindPaneByName(bufOther, 1), flagB);
    }
}

// Retail 0x80219AF0: aggregate the placed crystal items at +0x1480 into
// (id, quantity) pairs, bubble-sort by descending quantity, and return
// (first pair count - 100). The s32 prototype is load-bearing: the s64 view
// made callers compare the high result word and cost the sort-menu caller 100%.
bool CMCCrystalBox::getCrystalSelTopCount() {
    u8 n = 0;
    CMCCrystalAggPair pairs[32];
    for (u8 i = 0; i < 32; i++) {
        pairs[i].set(CMCCrystalAggPair(0, 0));
    }

    CMCCrystalSelTable* table = &this->mSelTable;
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
                pairs[n++].set(CMCCrystalAggPair(id, value));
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
                a->set(CMCCrystalAggPair(*b));
                b->set(CMCCrystalAggPair(t));
            }
        }
    }

    return pairs[0].count >= 100;
}


// Retail 0x8021BB7C: file-load completion callback. The box issues three async
// reads (main crystal-box layout +0x24, crystal-info arc +0x28, BDAT table
// +0x2C); when the event's handle matches one of them, the matching branch
// builds that resource and returns 1, otherwise 0.
bool CMCCrystalBox::OnFileEvent(CEventFile* event) {
    CFileHandle* evt = event->mFileHandle;
    if (mFileHandle0 == evt) {
        // --- main crystal-box layout arc ---
        mMemRegion1.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x40000,
            "CMCCrystalBox", 0);
        Class_8045F858 host(&mMemRegion1);
        char buf[0x20];
        CFileHandle* fh = mFileHandle0;
        void* data = fh->getData();
        mtl::MemManager::setMemInitFlag(0);
        mArcAcc0 = CLibLayout::createArcResourceAccessor();
        (mArcAcc0)
            ->Attach(data, "arc");
        buildLayout(&mLayout, mArcAcc0, "mf10_cry01_box00.brlyt");
        bindLayoutAnimTransform(mLayout, &mAnim0, mArcAcc0, "mf10_cry01_box00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnim1, mArcAcc0, "mf10_cry01_box00_info_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnim2, mArcAcc0, "mf10_cry01_box00_rmc_roop.brlan");
        bindLayoutAnimTransform(mLayout, &mAnim3, mArcAcc0, "mf10_cry01_box00_box.brlan");
        bindLayoutAnimTransform(mLayout, &mAnim4, mArcAcc0, "mf10_cry01_box00_boxinfo.brlan");
        bindLayoutAnimTransform(mLayout, &mAnim5, mArcAcc0, "mf10_cry01_box00_frnd_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnim6, mArcAcc0, "mf10_cry01_box00_frnd_chn.brlan");
        bindLayoutAnimTransform(mLayout, &mAnim7, mArcAcc0, "mf10_cry01_box00_frd_out.brlan");
        bindLayoutAnimTransform(mLayout, &mAnim8, mArcAcc0, "mf10_cry01_box00_out.brlan");

        // Bind the shared font into the layout's root pane.
        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        void* fontObj = CDeviceFont::getFontInfo(1);
        nw4r::ut::Font* font = ((IDeviceFontInfo*)fontObj)->getFont();
        ApplyFontToTxtPanes(rootPane, font);
        // Row/column count labels from the two shared counters.
        nw4r::ut::PackedFont* font60 = getPackedFont();
        if (font60 != 0) {
            setLayoutTextBoxFont(
                mLayout, "txt_pg00", font60);
            setLayoutTextBoxFont(
                mLayout, "txt_pg01", font60);
            setLayoutTextBoxFont(
                mLayout, "txt_crnum00", font60);
        }
        nw4r::ut::PackedFont* font9C = CUICfManager_getPackedFont9C();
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

        playCrystalAnim6();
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
        u16 id = (u16)BdatGetU16ByTableKey("MNU_kyeassign", msgName, 0x49);
        char* msg = MakeTplNameSysFile(id);
        TPLPalette* res = static_cast<TPLPalette*>(((nw4r::lyt::ArcResourceAccessor*)CUICfManager_getArcResourceAccessor())
                        ->GetResource(0x74696D67, msg, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mLayout,
                          "pic_soatbtn", res);
            // Mirror the timg-resource u16 position header onto the pane. The
            // double deref of res+8 rides as the vf_3C extra arg (r6) and is
            // reused as the base of the two u16 reads (retail schedule).
            TPLHeader* d = res->descriptorArray->textureHeader;
            u16 w2 = d->width;
            u16 w0 = d->height;
            nw4r::lyt::Pane* pane =
                mLayout->GetRootPane()->FindPaneByName("pic_soatbtn", 1);
            if (pane != 0) {
                pane->SetSize(nw4r::lyt::Size((f32)w2, (f32)w0));
            }
        }

        BuildSlotItemLists(1);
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

        u8 v = GetCollectedFlagByte(0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pcname01",
                      BdatTouchStringCell("MNU_crystal", "info", 9), 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pcname02",
                      BdatTouchStringCell("MNU_crystal", "info", 0xa), 0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_00",
                      BdatTouchStringCell("MNU_crystal", "info",
                                    (u8)v + 10),
                      0);
        LayoutSetTextBoxFmtValue(mLayout, "txt_pccmt01_01",
                      BdatTouchStringCell("MNU_crystal", "info",
                                    (u8)v + 0x12),
                      0);

        char* msg2 = MakeTplNameSysFile(
            (u16)BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "icon_type2", (u8)v));
        TPLPalette* res2 = static_cast<TPLPalette*>((mArcAcc0)
                         ->GetResource(0x74696D67, msg2, 0));
        if (res2 != 0) {
            PaneSetTexPaletteByName(mLayout,
                          "pic_pcface01", res2);
        }

        // Mirror the window-size pane's translate onto sizePaneTranslate.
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
        this->mCur09.SetTwoPanes(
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
        Class_8045F858 host2(&mMemRegion2);
        CFileHandle* fh2 = mFileHandle1;
        void* data2 = fh2->getData();
        mtl::MemManager::setMemInitFlag(0);
        mArcAcc1 = CLibLayout::createArcResourceAccessor();
        (mArcAcc1)
            ->Attach(data2, "arc");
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
