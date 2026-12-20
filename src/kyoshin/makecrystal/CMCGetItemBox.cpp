// TU: kyoshin/makecrystal/CMCGetItemBox
// Class: CMCGetItemBox (IWorkEvent subclass, vtable __vt__13CMCGetItemBox)

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // canonical CItem_initItemImplInstances decl
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/makecrystal/CMCGetItemBox.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CEventFile.hpp"

#include <nw4r/lyt.h>
#include <cstdio>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// Resolve ml::FixStr<128>::format calls to the explicit specialization that
// CfScript.cpp defines (retail symbol format__Q22ml10FixStr<128>FPCce).
template <> void ml::FixStr<128>::format(const char* fmt, ...);

namespace nw4r { namespace lyt { class AnimTransform; } }

#include "kyoshin/CTagProcessor.hpp"

// ---- C-linkage / foreign retail helper declarations ----------------------
// Only unmangled retail symbols (confirmed via config/us/symbols.txt) are
// declared extern "C"; the mangled ones are declared as normal C++ so the
// Itanium-mangled reloc name is emitted (matches the retail reloc).
// Most imports live in the C-linkage imports section of CMCGetItemBox.hpp.
// The six below stay TU-local: CBaseCur::SetVisible (a member) / CSysWin_getUnk34 /
// CSysWin_isActive / sysWinAdvancePhase3 conflict with CModelDispMakeCrystal.cpp's
// own extern "C" decls ((void*, u8) / (void*) forms), and PaneSetTexPaletteByName /
// BdatGetPtrDirect conflict with code_80135FDC.hpp's signatures - hoisting them
// would make that TU ill-formed.
// sysWinSwitchKindPane / sysWinApplyKind come from kyoshin/CSysWin.hpp (CSysWin* forms).
// C++-linkage (mangled) retail symbols.
// Plain-C++ imports for the targets below. MWCC emits the Itanium-mangled
// reloc names at the call sites; the acceptance gate compares reloc sites
// (offset+type) only, not names.
void* sCrystalItemTable = 0;
void* sCrystalMesTable = 0;
void* sItemMesTable = 0;

#include "kyoshin/KyoshinHeap.hpp"
extern "C" void CopyTabSlotVec(nw4r::math::VEC3*, const u16*, u32);
// retail reloc is unmangled
// (the CSysWin slot-0x88 virtual goes through CSysWin::loadSystemArc --
// see kyoshin/CSysWin.hpp.)

// Same-unit helper functions (retail relocs are unmangled -> C linkage).

// Initialise a CMCItemBoxSub: clear the offset table to 0xFFFF, zero the
// counters and index fields, then reset the whole table again.

// -O4,s keeps both passes rolled (pointer-walk + mtctr/bdnz sthx) as in retail.
// C linkage: retail symbol is the plain name (reloc-site gate).
void CMCItemBoxSub::initMCItemSub() {
    // Retail walks a pointer over the table (cmplw loop); the inline bound is
    // CSE-hoisted as an r0 temp, matching retail coloring. Known residual:
    // retail emits the hoisted addi before the param copy; every tested shape
    // keeps the copy first (see attempts stall note us-8029917c).
    s16* p = table;
    do {
        *p++ = -1;
    } while (p < table + 0x80);
    count = 0;
    pad_102 = 0;
    limit = 0;
    counter = 0;
    shortName.mString[0] = 0;
    shortName.mLength = 0;
    name.mString[0] = 0;
    name.mLength = 0;
    listBase = (CItemExt*)0;
    field_1D4 = 0;
    // Second pass over the same table: u16 index drives an mtctr/bdnz loop.
    // -O4,s keeps MWCC from unrolling it (retail stays rolled).
    for (u16 i = 0; i < 0x80; i++) table[i] = -1;
}

// Rebuild the item-box index table: store the entry base/type, reset the
// offset table to 0xFFFF, then re-index every entry whose type word matches
// pad_102, and finally compute the page limit as ceil(filled-count / 30).
// -O4,s keeps the retail stmw r28 frame.
void CMCItemBoxSub::refillMCItemSubTable(u16 type, CItemExt* list, u8 num) {
    listBase = list;
    field_1D4 = num;
    count = 0;
    pad_102 = type;
    for (u16 i = 0; i < 0x80; i++) table[i] = -1;
    // Cached byte limit lets MWCC hoist the bound out of the loop (retail).
    u8 entryCount = field_1D4;
    for (u16 i = 0; i < entryCount; i++) {
        CItemExt* e = &listBase[(u16)i];
        if (e != 0) {
            // Type nibble lives at bit 16 here (retail rlwinm rot 16).
            if (pad_102 == (int)((e->field_00 >> 16) & 0xF)) {
                u16 c = count;
                count = c + 1;
                table[c] = i;
            }
        }
    }
    // Page count = ceil(filled count / 30); each page holds up to 30 items.
    f32 v = (f32)count / 30.0f;
    s32 t = (s32)v;              // floor since v >= 0 (fctiwz truncates)
    f32 frac = v - (f32)t;
    if (0.0f != frac) t++;
    limit = (u8)t;
    if (limit == 0) limit = 1;
    counter = 0;
}

// Advance the counter; wrap to 0 when past the signed byte limit.
void CMCItemBoxSub::nextMCItemSubPage() {
    u8 v = (u8)(counter + 1);
    counter = v;
    if ((s8)v < limit) return;
    counter = 0;
}

// Count the counter down; wrap to (limit-1) when it goes negative.
void CMCItemBoxSub::prevMCItemSubPage() {
    u8 v = (u8)(counter - 1);
    counter = v;
    if ((s8)v >= 0) return;
    counter = (u8)(limit - 1);
}

// Look up the entry at `index` in the offset table and return the derived
// index-table word >> 20, or 0 when out of range.
u16 CMCItemBoxSub::getMCItemSubItemId(u32 index) {
    CItemExt* base = listBase;
    if (base == 0) return 0;
    u16 idx = (u16)(index + (s8)counter * 30);
    if (idx < count) {
        s16 off = table[idx];
        CItemExt* p = base + off;
        if (p != 0) {
            return p->field_00 >> 20;
        }
    }
    return 0;
}

s8 CMCItemBoxSub::getMCItemSubKind(u32 index) {
    CItemExt* base = listBase;
    if (base == 0) return 0;
    u16 idx = (u16)(index + (s8)counter * 30);
    if (idx < count) {
        CItemExt* p = base + table[idx];
        if (p != 0) {
            CItemImpl* inst = CItem_initItemImplInstances((CItemData*)p);
            u32 r = inst->getRank((CItemData*)p);
            return (s8)(u16)r;
        }
    }
    return 0;
}

// Format the selected entry's item-name into the FixStr<64> at sub+0x108
// (object offset 0x41C). Returns that FixStr, or null when out of range.
// -O4,s keeps the retail stmw r28 frame.
char* CMCItemBoxSub::getMCItemSubName(u16 index) {
    CItemExt* base = listBase;
    if (base == 0) return 0;
    u16 idx = (u16)(index + (s8)counter * 30);
    if (idx < count) {
        CItemExt* p = base + table[idx];
        if (p != 0) {
            ((ml::FixStr<64>*)&shortName)->format("%s", CItem_initItemImplInstances((CItemData*)p)->getName((CItemData*)p));
            if (pad_102 == 3) {
                // Gems get their rank's name appended.
                u8 rank = CItem_initItemImplInstances((CItemData*)p)->getRank((CItemData*)p);
                char* rankName = BdatTouchStringCell("MNU_item", "name", 0x1e - (rank - 1));
                CMCSubFixStr64 name;
                name = shortName;
                ((ml::FixStr<64>*)&shortName)->format("%s%s", name.mString, rankName);
            }
            return (char*)&shortName;
        }
    }
    return 0;
}

// Format the selected entry's item text into the FixStr<128> at sub+0x14C
// and return it. Skill items use their drop-crystal comment, kind-9 state-3
// items a fixed MNU_item name, gems their skill caption with the "$1"/"$2"
// tags expanded (Shift-JIS lead bytes are stepped over in pairs), and
// everything else its item-list comment.
char* CMCItemBoxSub::getMCItemSubText(u16 index) {
    CItemExt* base = listBase;
    if (base == 0) return 0;
    // Retail sign-extends the page counter, scales by 30 and folds the u16
    // clamp into an unsigned compare against count.
    u16 idx = (u16)(index + (s8)counter * 30);
    if (idx >= count) goto fail;
    // The s16 table offset sign-extends before the *52 scale.
    CItemExt* p = base + table[idx];
    if (p == 0) goto fail;
    if (IsSkillItem(p) != 0) {
        u32 v = CItem_initItemImplInstances((CItemData*)p)->getDropRow((CItemData*)p);
        char* s = BdatGetPtrDirect((void*)::cf::CfBdat::spItmDropCrystalListFileData, "comment", (u16)v);
        ((ml::FixStr<128>*)&name)->format("%s", s);
    } else if (((CItemData*)p)->IsKind9State3()) {
        char* s = BdatTouchStringCell("MNU_item", "name", 0x9c);
        ((ml::FixStr<128>*)&name)->format("%s", s);
    } else if (pad_102 == 3) {
        // Gem: the skill caption's "$1"/"$2" tags expand to the gem's value
        // and its rank's percent column.
        void* skills = (void*)::cf::CfBdat::spBtlSkillListFileData;
        u16 skill = CItem_initItemImplInstances((CItemData*)p)->getSkillId((CItemData*)p);
        u8 rank = CItem_initItemImplInstances((CItemData*)p)->getRank((CItemData*)p);
        CMCSubFixStr128 text;
        char tailBuf[0x80];
        char buf[0x20];
        char tmp[0x20];
        sprintf(buf, "%d", CItem_initItemImplInstances((CItemData*)p)->getSkillValue((CItemData*)p));
        u8 fmt = BdatGetU8Direct(skills, "rvs_type", (u16)skill);
        ((ml::FixStr<128>*)&name)->format("%s", BdatGetPtrDirect(skills, "rvs_caption", (u16)skill));
        text = name;
        u8 is_jp = 1;
        if (CDeviceSC::getLanguage() != 3 && CDeviceSC::getLanguage() != 2) is_jp = 0;
        char* scan = text.mString;
        while (*scan) {
            if (*scan == '$') {
                memset(tmp, 0, sizeof(tmp));
                switch (*++scan) {
                case '1':
                    scan++;
                    switch (fmt) {
                        case 1: sprintf(tmp, "<col=red>%s<col=def2>", buf); break;
                        case 2: sprintf(tmp, "<col=red>%s<col=def2>", buf); break;
                        case 3:
                            if (is_jp) sprintf(tmp, "<col=red>%s %%<col=def2>", buf);
                            else sprintf(tmp, "<col=red>%s%%<col=def2>", buf);
                            break;
                        case 4:
                            if (is_jp) sprintf(tmp, "<col=red>%s %%<col=def2>", buf);
                            else sprintf(tmp, "<col=red>%s%%<col=def2>", buf);
                            break;
                    }
                    break;
                case '2': {
                    // The rank's percent column.
                    const char* columns[7] = { "", "percent_E", "percent_D", "percent_C",
                                               "percent_B", "percent_A", "percent_S" };
                    scan++;
                    u8 r = BdatGetU8Direct(skills, columns[rank], (u16)skill);
                    if (is_jp) sprintf(tmp, "<col=red>%d %%<col=def2>", r);
                    else sprintf(tmp, "<col=red>%d%%<col=def2>", r);
                    break;
                }
                }
                // Splice the text over the two-char tag: back up the tail,
                // write the text, then restore the tail after it.
                u32 len = 0;
                const char* q = tmp;
                s8 c;
                do {
                    c = (s8)*q;
                    len++;
                    q++;
                } while (c != 0);
                sprintf(tailBuf, "%s", scan);
                scan -= 2;
                sprintf(scan, "%s", tmp);
                scan += len - 1;
                sprintf(scan, "%s", tailBuf);
            } else if ((0x81 <= *scan && *scan <= 0x9F) || (0xE0 <= *scan && *scan <= 0xEF)) {
                scan += 2;
            } else {
                scan += 1;
            }
        }
        name = text;
    } else {
        // Non-gem slot: pick the text table by slot kind, then format.
        void* tbl2 = sCrystalMesTable;
        if ((u8)(pad_102 + 0xFC) <= 5 || pad_102 == 2) tbl2 = sCrystalItemTable;
        u32 n = BdatGetU16Direct((void*)::cf::CfBdat::spItmItemListFileData, "comment", p->field_00 >> 20);
        char* s = BdatGetPtrDirect(tbl2, "comment", (u16)n);
        ((ml::FixStr<128>*)&name)->format("%s", s);
    }
    return (char*)&name;
fail:
    return 0;
}

// Constructor: the compiler stores the class vtable, then the member-init
// list constructs the two scratch regions, the four cursor overlays, the
// system window and the item-box info in declaration order. The body zeroes
// the handles/flags, initialises the item index table and re-seeds the
// widgets from default temporaries (retail builds each default on the stack
// and copies it over the member).
CMCGetItemBox::CMCGetItemBox()
    : memRegion1(),
      memRegion2(),
      fileHandle1(0),
      fileHandle2(0),
      fileHandle3(0),
      fileHandle4(0),
      memManagerPtr(0),
      arcAcc1(0),
      arcAcc2(0),
      layout40(0),
      animTrans1(0),
      animTrans2(0),
      field_4C(0),
      field_4D(CMCGetItemBox::ITEM_BOX_STATE_CLOSED),
      objAt50(0),
      field_54(0),
      mField55(1),
      subObj_58(0),
      subObj_70(0),
      subObj_88(0),
      subObj_A0(0),
      sysWin_B8(0),
      itemBox(0, 0),
      field_300(0),
      field_301(0),
      mField303(0),
      field_304(0),
      field_305(0) {
    sub_314.initMCItemSub();

    // Default item-box info -> embedded member (whole-object assignment).
    itemBox = CItemBoxInfo(0, 0);

    // Default system window -> embedded member.
    sysWin_B8 = CSysWin(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);

    // Fresh item index table -> embedded sub-object.
    sCrystalItemTable = 0;
    sCrystalMesTable = 0;
    sItemMesTable = 0;
    {
        CMCItemBoxSub subTmp;
        subTmp.initMCItemSub();
        sub_314 = subTmp;
    }
}

// Destructor: destroy the embedded widgets in reverse declaration order, then
// the scratch regions; the flags>0 tail frees the object itself.
CMCGetItemBox::~CMCGetItemBox() {}

// Load the four item-box resource files into the file-handle members, init
// the item-box info (0xF4) and dispatch the sys-win initialiser (vtable+0x88).
// -O4,s keeps the retail stmw r30 frame.
void CMCGetItemBox::loadMCGetItemBoxFiles() {
    fileHandle1 = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "menu/jp/McGetItemBox.arc", (IWorkEvent*)this, 0, 0);
    fileHandle2 = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "menu/jp/tpl/ItemIcon.arc", (IWorkEvent*)this, 0, 0);
    fileHandle3 = CDeviceFile::readCommonArchiveFile((mtl::ALLOC_HANDLE)KyoshinHeap_GetField44(),
                                                          "common/jp/bdat_menu_item.bin", (IWorkEvent*)this, 0, 0);
    fileHandle4 = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(),
                                              "common/jp/bdat_menu_mes.bin", (IWorkEvent*)this, 0, 0);
    itemBox.LoadFiles();
    sysWin_B8.loadSystemArc();
}

// Per-frame update: dispatch the layout-animation state machine (states 1/2/4/5),
// then refresh the cursor widgets, the item-box info and the sys-win window.
void CMCGetItemBox::updateMCGetItemBox() {
    if (field_4C == 0) return;
    if (field_4D == CMCGetItemBox::ITEM_BOX_STATE_CLOSED) return;
    switch (field_4D) {
        case CMCGetItemBox::ITEM_BOX_STATE_OPEN_PHASE1: openMCGetItemBoxPhase1(); break;
        case CMCGetItemBox::ITEM_BOX_STATE_OPEN_PHASE2: openMCGetItemBoxPhase2(); break;
        case CMCGetItemBox::ITEM_BOX_STATE_CLOSE_PHASE1: closeMCGetItemBoxPhase1(); break;
        case CMCGetItemBox::ITEM_BOX_STATE_CLOSE_PHASE2: closeMCGetItemBoxPhase2();
    }
    layout40->Animate(0);
    subObj_58.Update();
    subObj_70.Update();
    subObj_88.Update();
    subObj_A0.Update();
    itemBox.UpdateAnims();
    sysWin_B8.dispatchPhase();
}

// Draw the item box: item-box info, layout, the (limit-dependent) cursor
// widgets and the sys-win window.
// -O4,s keeps the retail stmw r30 frame.
void CMCGetItemBox::drawMCGetItemBox(nw4r::lyt::DrawInfo* di) {
    if (field_4C == 0) return;
    if (field_4D == CMCGetItemBox::ITEM_BOX_STATE_CLOSED) return;
    itemBox.DrawLayout(di);
    drawLayout(layout40, di, 0, 1);
    u8 active = sub_314.limit ? sub_314.limit : 1;
    if (active > 1) subObj_70.DrawLayout(di);
    subObj_58.DrawLayout(di);
    subObj_88.DrawLayout(di);
    subObj_A0.DrawLayout(di);
    sysWin_B8.drawLayout(di);
}

// Clean up every resource owned by the item-box widget.
// -O4,s keeps the retail stmw r30 frame.
#pragma push
void CMCGetItemBox::teardownMCGetItemBox() {
    CBdat::getEntry(2);
    CBdat::getEntry(5);
    closeFileHandle(&fileHandle1);
    closeFileHandle(&fileHandle2);
    closeFileHandle(&fileHandle3);
    closeFileHandle(&fileHandle4);
    field_4C = 0;
    if (memManagerPtr != 0) {
        mtl::MemManager::deallocate(memManagerPtr);
        memManagerPtr = 0;
    }
    if (layout40 != 0) {
        delete layout40;
        layout40 = 0;
    }
    releaseArcResourceAccessor((nw4r::lyt::ArcResourceAccessor*)arcAcc1);
    releaseArcResourceAccessor((nw4r::lyt::ArcResourceAccessor*)arcAcc2);
    CTagProcessor* o = objAt50;
    arcAcc1 = 0;
    arcAcc2 = 0;
    if (o != 0) {
        delete o;
        objAt50 = 0;
    }
    memRegion1.deleteRegion();
    memRegion2.deleteRegion();
    subObj_58.cleanup();
    subObj_70.cleanup();
    subObj_88.cleanup();
    subObj_A0.cleanup();
    itemBox.UnloadFiles();
    sysWin_B8.termLayout();
}

// Return 0 unless the item box is active and the sys-win is ready.
// Retail layout: first return-0 inline after the state check (bne over it),
// then the ready!=0 path returns field_54 inline with the final return-0 at the tail.
int CMCGetItemBox::isMCGetItemBoxActive() {
    if (itemBox.GetState() == 0) return 0;
    if (sysWin_B8.isReady() != 0) return field_54;
    return 0;
}

int CMCGetItemBox::isMCGetItemBoxReady() { return mField55; }

int CMCGetItemBox::isMCGetItemBoxGridMode() { return mField303; }

// Open the item box from an external caller: guard on the current state, reset
// the item-box info and refresh both the layout text and the cursor widgets.
// -O4,s keeps the retail stmw r28 frame.
void CMCGetItemBox::openMCGetItemBox(u16 arg, CItemExt* entries, u8 count) {
    if (field_4D != CMCGetItemBox::ITEM_BOX_STATE_CLOSED) return;
    field_4D = CMCGetItemBox::ITEM_BOX_STATE_OPEN_PHASE1;
    mField55 = 0;
    field_300 = 0;
    // Signed lvalue keeps the constant negative (li r0,-1, not li r0,255).
    (s8&)field_301 = -1;
    itemBox.Open();
    initMCGetItemBoxList(arg, entries, count);
    itemBox.HidePanes(arg);
    // Declared in this order so MWCC colors the callee-saved regs like retail
    // (entry->r31, idx->r30, sub->r29).
    CItemExt* entry;
    u8 idx;
    CMCItemBoxSub* sub;
    idx = (u8)(field_301 * 10 + field_300);
    sub = &sub_314;
    entry = sub->getMCItemSubEntry(idx);
    u16 iconId = sub->getMCItemSubItemId(idx);
    itemBox.SetItem(iconId, (CItemData*)entry, 1);
    itemBox.SetNamedText(1, sub->getMCItemSubName(idx));
}

// When the item-box widget is done (state 3), advance to state 4, detach the
// helper widgets and advance the item-box state machine.
void CMCGetItemBox::confirmMCGetItemBox() {
    if (field_4D != CMCGetItemBox::ITEM_BOX_STATE_OPENED) return;
    field_4D = CMCGetItemBox::ITEM_BOX_STATE_CLOSE_PHASE1;
    mField55 = 0;
    subObj_58.SetVisible(0);
    subObj_70.SetVisible(0);
    subObj_88.SetVisible(0);
    itemBox.Close();
    playUISound(0x6);
}

// Move the cursor / page selection. Cursor mode walks the row backwards for a
// non-empty slot; page mode decrements the sort column and refreshes the
// widgets. Both paths end with the UI click sound.
// -O4,s keeps the retail stmw r29 frame.
void CMCGetItemBox::moveMCGetItemBoxLeft() {
    if (sysWin_B8.isOpened() != 0) return;
    if (mField303 != 0) {
        u16* arr = itemBox.mPage.mItemIds;
        s8 idx = (s8)(field_305 - 1);
        while (idx != (s8)field_305) {
            if (idx < 0) idx = 3;
            if (ArrayGet12(arr,
                           (u8)((s8)field_304 * 4 + idx)) != 0) {
                field_305 = (u8)idx;
                break;
            }
            idx--;
        }
        nw4r::math::VEC3 tmp;
        CopyTabSlotVec(&tmp, arr,
                      (u8)((s8)field_304 * 4 + field_305));
        subObj_A0.setRootPaneTranslate(&tmp);
    } else {
        u8 v = (u8)(field_301 - 1);
        field_301 = v;
        if ((s8)v < -1) field_301 = 2;
        moveMCGetItemBoxCursor();
        refreshMCGetItemBoxTexts();
    }
    playUISound(0x1);
}

// Advance the cursor to the next non-empty slot.
// Cursor branch is the fall-through (retail beq jumps to the sort branch).
// -O4,s keeps the retail stmw r29 frame.
void CMCGetItemBox::moveMCGetItemBoxRight() {
    if (sysWin_B8.isOpened() != 0) return;
    if (mField303 != 0) {
        u16* arr = itemBox.mPage.mItemIds;
        s8 idx = (s8)(field_305 + 1);
        while (idx != (s8)field_305) {
            if (idx >= 4) idx = 0;
            if (ArrayGet12(arr,
                           (u8)((s8)field_304 * 4 + idx)) != 0) {
                field_305 = (u8)idx;
                break;
            }
            idx++;
        }
        nw4r::math::VEC3 tmp;
        CopyTabSlotVec(&tmp, arr,
                      (u8)((s8)field_304 * 4 + field_305));
        subObj_A0.setRootPaneTranslate(&tmp);
    } else {
        u8 v = field_301 + 1;
        field_301 = v;
        // Signed lvalue keeps the constant negative: MWCC emits li r0,-1
        // (a plain u8 store folds it to li r0,255).
        if ((s8)v >= 3) (s8&)field_301 = -1;
        moveMCGetItemBoxCursor();
        refreshMCGetItemBoxTexts();
    }
    playUISound(0x1);
}

// -O4,s keeps the retail stmw r29 frame.
void CMCGetItemBox::moveMCGetItemBoxUp() {
    if (sysWin_B8.isOpened() != 0) return;
    if (mField303 != 0) {
        u16* arr = itemBox.mPage.mItemIds;
        s8 idx = (s8)(field_304 - 1);
        while (idx != (s8)field_304) {
            if (idx < 0) idx = 2;
            if (ArrayGet12(arr,
                           (u8)((s8)idx * 4 + field_305)) != 0) {
                field_304 = (u8)idx;
                break;
            }
            idx--;
        }
        nw4r::math::VEC3 tmp;
        CopyTabSlotVec(&tmp, arr,
                      (u8)((s8)field_304 * 4 + field_305));
        subObj_A0.setRootPaneTranslate(&tmp);
    } else {
        // Retail reuses the loaded field_300 for the decrement (subi r3-based).
        u8 s = field_300;
        if ((s8)s == 0) {
            field_300 = 9;
            field_301 = 0;
            prevMCGetItemBoxPage();
            moveMCGetItemBoxCursor();
        } else {
            u8 n = (u8)(s - 1);
            field_300 = n;
            if ((s8)n < 0) field_300 = 9;
            moveMCGetItemBoxCursor();
            refreshMCGetItemBoxTexts();
        }
    }
    playUISound(0x1);
}

#pragma push
void CMCGetItemBox::moveMCGetItemBoxDown() {
    if (sysWin_B8.isOpened() != 0) return;
    if (mField303 != 0) {
        u16* arr = itemBox.mPage.mItemIds;
        // idx walks the rows; the loop condition reloads field_304 every pass.
        s8 idx = (s8)(field_304 + 1);
        while (idx != (s8)field_304) {
            if (idx >= 3) idx = 0;
            if (ArrayGet12(arr,
                           (u8)((s8)idx * 4 + field_305)) != 0) {
                field_304 = (u8)idx;
                break;
            }
            idx++;
        }
        nw4r::math::VEC3 tmp;
        CopyTabSlotVec(&tmp, arr,
                      (u8)((s8)field_304 * 4 + field_305));
        subObj_A0.setRootPaneTranslate(&tmp);
    } else {
        // Retail reuses the loaded field_300 for the decrement (subi r3-based).
        u8 s = field_300;
        if ((s8)s == 9) {
            field_300 = 0;
            field_301 = 0;
            nextMCGetItemBoxPage();
            moveMCGetItemBoxCursor();
        } else {
            u8 n = s + 1;
            field_300 = n;
            if ((s8)n >= 10) field_300 = 0;
            moveMCGetItemBoxCursor();
            refreshMCGetItemBoxTexts();
        }
    }
    playUISound(0x1);
}

// Increment the sub counter, refresh helper widgets, and play a sound when the
// item-box limit is anything other than 1.
// -O4,s keeps the retail stmw r30 frame.
void CMCGetItemBox::nextMCGetItemBoxPage() {
    CMCItemBoxSub* x = &sub_314;
    x->nextMCItemSubPage();
    refreshMCGetItemBoxSlots();
    refreshMCGetItemBoxTexts();
    // Retail: li r0,1 default, conditionally overwritten with the limit (branchy
    // select); splitting the select across blocks makes MWCC forget the byte
    // load was zero-extended, keeping the redundant clrlwi/cmpli pair.
    // u8-local select: assigning the ternary to a u8 makes MWCC materialize
    // the zero-extension (clrlwi) at the join before the compare (retail).
    u8 lim = x->limit != 0 ? x->limit : 1;
    if (lim != 1) playUISound(0xa);
}

// Decrement the sub counter, refresh helper widgets, and play a sound when the
// item-box limit is anything other than 1.
void CMCGetItemBox::prevMCGetItemBoxPage() {
    CMCItemBoxSub* x = &sub_314;
    x->prevMCItemSubPage();
    refreshMCGetItemBoxSlots();
    refreshMCGetItemBoxTexts();
    // Retail: li r0,1 default, conditionally overwritten with the limit (branchy
    // select); the u8-local select makes MWCC forget the byte load was
    // zero-extended, keeping the redundant clrlwi/cmpli pair at the join.
    u8 lim = x->limit != 0 ? x->limit : 1;
    if (lim != 1) playUISound(0xa);
}

// Toggle the item-box help window: close it when active, otherwise detach the
// helper widgets when the layout flag is set.
void CMCGetItemBox::toggleMCGetItemBoxSysWin() {
    if (sysWin_B8.isOpened() != 0) {
        if (sysWin_B8.isActive() != 0) {
            sysWin_B8.advancePhase3();
            subObj_A0.SetVisible(1);
        }
    } else {
        if (mField303 != 0) {
            mField303 = 0;
            subObj_58.SetVisible(1);
            subObj_A0.SetVisible(0);
            playUISound(0x6);
        }
    }
}

// When the sys-win is both present and active, close it and reset the A0 widget.
void CMCGetItemBox::openMCGetItemBoxSysWin() {
    if (sysWin_B8.isOpened() == 0) return;
    if (sysWin_B8.isActive() == 0) return;
    sysWin_B8.advancePhase3();
    subObj_A0.SetVisible(1);
}

// Unless the widget is busy and the sort field is -1, report the selected
// item-box entry's place relative to its full range: 2 when the cursor index
// is inside the entry count, 1 otherwise.
// -O4,s: -O4,s lowers the >= into the retail subfc carry chain.
u32 CMCGetItemBox::getMCGetItemBoxPageState() {
    if (field_4D == CMCGetItemBox::ITEM_BOX_STATE_CLOSED) return 0;
    if ((s8)field_301 == -1) {
        // Retail lowers the place calc to a subfc/carry/subf chain.
        u32 v = (u16)CItemBlock_countEmpty(sub_314.pad_102);
        u32 count = sub_314.count;
        if (v >= count) return 1;
        return 2;
    }
    return 0;
}

// Visit every item-box entry and hand it to the C-linkage cleanup helper.
void CMCGetItemBox::cacheMCGetItemBoxEntries() {
    CMCItemBoxSub* x = &sub_314;
    for (u32 i = 0; (u32)(u16)i < x->count; i++) {
        CItemData_lookupOrAlloc((CItemData*)x->getMCItemSubEntry((u16)i), 0);
    }
}

// Look up the entry at `index` in the offset table and return its pointer.
CItemExt* CMCItemBoxSub::getMCItemSubEntry(u32 index) {
    CItemExt* base = listBase;
    if (base == 0) return 0;
    u32 idx = (u16)(index + (s8)counter * 30);
    if (idx < count) {
        s16 off = table[(u16)idx];
        CItemExt* p = base + off;
        if (p != 0) return p;
    }
    return 0;
}

void CMCGetItemBox::forwardMCSubObj88(u8 visible) {
    subObj_88.SetVisible(visible);
}

// Advance the cursor / tab selection in the item box.
// -O4,s keeps the retail _savegpr_29/_restgpr_29 call-form prologue (three
// callee-saved regs live across calls: box, cursor-table base, index).
void CMCGetItemBox::advanceMCGetItemBox() {
    if (mField303 != 0) {
        if (sysWin_B8.isOpened() != 0) {
            if (sysWin_B8.isActive() != 0) {
                sysWin_B8.advancePhase3();
                subObj_A0.SetVisible(1);
            }
        } else {
            CItemBoxPage* arr = &itemBox.mPage;
            u8 combined = (u8)(field_305 + (s8)field_304 * 4);
            u16 r = ArrayGet12(arr->mItemIds, combined);
            if ((u16)r != 0) {
                u8 v = combined < 0xc ? arr->mBytesA8[combined] : 0;
                void* res;
                if (v == 3) {
                    res = ((CItemBoxPage*)(arr->mItemIds))->GetItemName(combined);
                } else {
                    res = BdatTouchStringCell("MNU_skill",
                                        "help", r);
                }
                sysWin_B8.switchKindPane(CSysWin::SYS_WIN_KIND_PANE_2C_SINGLE);
                sysWin_B8.setKindContent(reinterpret_cast<char*>(res), 0);
                sysWin_B8.applyKind(1);
                sysWin_B8.openPhase1();
                subObj_A0.SetVisible(0);
            }
        }
    } else {
        if (sysWin_B8.isOpened() != 0) return;
        u8 v;
        CItemBoxPage* arr = &itemBox.mPage;
        if (arr->SelectFirstSlot()) {
            v = arr->mSelSlot;
            field_304 = 0.25f * v;
            mField303 = 1;
            field_305 = v - (s8)field_304 * 4;
            subObj_58.SetVisible(0);
            subObj_A0.SetVisible(1);
            nw4r::math::VEC3 tmp;
            CopyTabSlotVec(&tmp, arr->mItemIds, v);
            subObj_A0.setRootPaneTranslate(&tmp);
            playUISound(2);
        } else {
            playUISound(5);
        }
    }
}

// Return a UI part index: 0 when the window exists, 0x36 when the layout flag
// is set, otherwise 0x39/0x3A based on the sign of the sort field.
u32 CMCGetItemBox::getMCGetItemBoxKeyCode() {
    if (sysWin_B8.isOpened() != 0) return 0;
    if (mField303 != 0) return 0x36;
    return 0x39 + ((s8)field_301 == -1);
}

// Open the item box: advance the second layout animation and, once it has
// finished, initialise the state/widgets and refresh the cursor.
void CMCGetItemBox::openMCGetItemBoxPhase2() {
    if (advanceAnimTransform((nw4r::lyt::AnimTransform*)animTrans2, 1.0f) != 0) {
        field_4D = CMCGetItemBox::ITEM_BOX_STATE_OPENED;
        mField55 = 1;
        subObj_58.SetVisible(1);
        subObj_70.SetVisible(1);
        moveMCGetItemBoxCursor();
    }
}

// Advance the first layout animation; when it has finished, enable the two
// anim transforms on the layout and move to state 2.
void CMCGetItemBox::openMCGetItemBoxPhase1() {
    if (advanceAnimTransform((nw4r::lyt::AnimTransform*)animTrans1, 1.0f) != 0) {
        layout40->SetAnimationEnable((nw4r::lyt::AnimTransform*)animTrans1, false);
        layout40->SetAnimationEnable((nw4r::lyt::AnimTransform*)animTrans2, true);
        field_4D = CMCGetItemBox::ITEM_BOX_STATE_OPEN_PHASE2;
    }
}

// Rewind the second layout animation via AnimRewindFrame; when finished, enable
// the two anim transforms on the layout and move to state 5.
void CMCGetItemBox::closeMCGetItemBoxPhase1() {
    if (AnimRewindFrame((nw4r::lyt::AnimTransform*)animTrans2, 1.0f) != 0) {
        layout40->SetAnimationEnable((nw4r::lyt::AnimTransform*)animTrans2, false);
        layout40->SetAnimationEnable((nw4r::lyt::AnimTransform*)animTrans1, true);
        field_4D = CMCGetItemBox::ITEM_BOX_STATE_CLOSE_PHASE2;
    }
}

// Rewind the first layout animation; when it has finished, rearm the
// state bytes and reattach the cursor sub-object.
void CMCGetItemBox::closeMCGetItemBoxPhase2() {
    if (AnimRewindFrame(animTrans1, 1.0f) != 0) {
        mField55 = 1;
        field_4D = CMCGetItemBox::ITEM_BOX_STATE_CLOSED;
        subObj_58.SetVisible(0);
    }
}

// Guard: the item box only accepts input once the layout, the second arc
// accessor and its three state words are all present. One OR-chain; MWCC
// emits four beqlr shortcuts plus an inverted final test around the stores.
void CMCGetItemBox::activateMCGetItemBox() {
    if (layout40 == 0 || arcAcc2 == 0 || sCrystalItemTable == 0 ||
        sCrystalMesTable == 0 || sItemMesTable == 0) {
        return;
    }
    field_54 = 1;
    field_4C = 1;
}

// (uses nw4r::lyt::ArcResourceAccessor::GetResource directly -- vtable
// offset 0x0C, same dispatch; see lyt_arcResourceAccessor.h.)

// (uses IDeviceFontInfo::getFont directly -- vtable offset 0x24, same
// dispatch; see monolib/device/CDeviceFont.hpp.)

// Retail 0x80298AC8: resolve the icon resource for a selected item-box entry
// and stamp it into a numbered layout pane. Mirrors setMCSlotNameTex but uses the
// icon database (BdatGetU8Direct) and the 0x144-0x149 icon-name chain for both
// the gem (type 3) and item (type 9) paths, plus a %d pane-name format at
// &lbl[0x14e].
void CMCGetItemBox::setMCSlotIconTex(u32 idx, CItemExt* entry, u8 n) {
    CItemExt* e = entry != 0 ? entry : 0;
    TPLPalette* h = 0;
    if (e != 0) {
        u32 type = (e->field_00 >> 16) & 0xF;
        if (type == 3) {
            char* name = 0;
            CItemImpl* inst = CItem_initItemImplInstances((CItemData*)e);
            u16 k = inst->getSkillId((CItemData*)e);
            u8 r = (u8)BdatGetU8Direct((const void*)::cf::CfBdat::spBtlSkillListFileData, "atr_type", (u16)k);
            switch (r) {
                case 4: name = MakeTplNameSysFile(0x144); break;
                case 5: name = MakeTplNameSysFile(0x145); break;
                case 6: name = MakeTplNameSysFile(0x146); break;
                case 7: name = MakeTplNameSysFile(0x147); break;
                case 8: name = MakeTplNameSysFile(0x148); break;
                case 9: name = MakeTplNameSysFile(0x149); break;
            }
            if (name != 0)
                h = (TPLPalette*)arcAcc2->GetResource(0x74696d67u, name, 0);
            else
                h = (TPLPalette*)arcAcc1->GetResource(0x74696d67u, "mf00_com00_dmy.tpl", 0);
        } else if (type == 9) {
            CItemImpl* inst = CItem_initItemImplInstances((CItemData*)e);
            u32 cnt = inst->isCylinder((CItemData*)e);
            if ((u16)cnt == 0) {
                // Empty slot: a bdat-managed entry uses the 0x155 chain,
                // otherwise the gem-icon chain keyed on byte 7 >> 2.
                if (IsSkillItem(e) != 0) {
                    h = (TPLPalette*)arcAcc2->GetResource(0x74696d67u, (const char*)MakeTplNameSysFile(0x155), 0);
                } else {
                    char* s = 0;
                    switch ((e->field_07 >> 2) & 0x3F) {
                        case 4: s = MakeTplNameSysFile(0x144); break;
                        case 5: s = MakeTplNameSysFile(0x145); break;
                        case 6: s = MakeTplNameSysFile(0x146); break;
                        case 7: s = MakeTplNameSysFile(0x147); break;
                        case 8: s = MakeTplNameSysFile(0x148); break;
                        case 9: s = MakeTplNameSysFile(0x149); break;
                    }
                    if (s != 0)
                        h = (TPLPalette*)arcAcc2->GetResource(0x74696d67u, s, 0);
                    else
                        h = (TPLPalette*)arcAcc1->GetResource(0x74696d67u, "mf00_com00_dmy.tpl", 0);
                }
            } else {
                char* s = 0;
                switch ((e->field_07 >> 2) & 0x3F) {
                    case 4: s = MakeTplNameSysFile(0x144); break;
                    case 5: s = MakeTplNameSysFile(0x145); break;
                    case 6: s = MakeTplNameSysFile(0x146); break;
                    case 7: s = MakeTplNameSysFile(0x147); break;
                    case 8: s = MakeTplNameSysFile(0x148); break;
                    case 9: s = MakeTplNameSysFile(0x149); break;
                }
                if (s != 0)
                    h = (TPLPalette*)arcAcc2->GetResource(0x74696d67u, s, 0);
                else
                    h = (TPLPalette*)arcAcc1->GetResource(0x74696d67u, "mf00_com00_dmy.tpl", 0);
            }
        }
    }
    if (h == 0) {
        if (idx != 0) {
            char* name = MakeTplNameSysFile((u16)BdatGetU16Direct((void*)::cf::CfBdat::spItmItemListFileData, "icon_base", idx));
            h = (TPLPalette*)arcAcc2->GetResource(0x74696d67u, name, 0);
            if (h == 0)
                h = (TPLPalette*)arcAcc1->GetResource(0x74696d67u, "mf00_com00_dmy.tpl", 0);
        } else {
            h = (TPLPalette*)arcAcc1->GetResource(0x74696d67u, "mf00_com00_dmy.tpl", 0);
        }
    }
    if (h != 0) {
        char buf[0x20];
        sprintf(buf, "pic_btnbs%02d", (int)(n + 1));
        PaneSetTexPaletteByName(layout40, (const char*)buf, h);
    }
}

// Retail 0x80298FB4: item icon-name resolution for the grid cells.
// -O4,s keeps the retail stmw r27 frame.
void CMCGetItemBox::setMCSlotNameTex(u32 idx, CItemExt* entry, u8 n) {
    CItemExt* e = entry != 0 ? entry : 0;
    TPLPalette* h = 0;
    if (e != 0) {
        u32 type = (e->field_00 >> 16) & 0xF;
        if (type == 3) {
            char* name = 0;
            CItemImpl* inst = CItem_initItemImplInstances((CItemData*)e);
            switch ((u16)inst->getRank((CItemData*)e)) {
                case 1: name = MakeTplNameSysFile(0x197); break;
                case 2: name = MakeTplNameSysFile(0x196); break;
                case 3: name = MakeTplNameSysFile(0x195); break;
                case 4: name = MakeTplNameSysFile(0x194); break;
                case 5: name = MakeTplNameSysFile(0x193); break;
                case 6: name = MakeTplNameSysFile(0x192); break;
            }
            if (name != 0)
                h = (TPLPalette*)arcAcc2->GetResource(0x74696d67u, name, 0);
            else
                h = (TPLPalette*)arcAcc1->GetResource(0x74696d67u, "mf00_com00_dmy.tpl", 0);
        } else if (type == 9) {
            CItemImpl* inst = CItem_initItemImplInstances((CItemData*)e);
            if ((u16)inst->isCylinder((CItemData*)e) == 0) {
                // Empty slot: only resolve a name when the entry is a valid
                // type-9 item (bdat-managed or flagged in byte 7).
                do {
                    if (IsSkillItem(e) == 0) {
                        u32 ex = (e->field_00 >> 16) & 0xF;
                        int f = 0;
                        if (ex == 9 && ((u32)(e->field_07 & 3)) == 1) f = 1;
                        if (f == 0 && ex != 9) break;
                    }
                    char* name = 0;
                    CItemImpl* inst2 = CItem_initItemImplInstances((CItemData*)e);
                    switch ((u16)inst2->getRank((CItemData*)e)) {
                        case 1: name = MakeTplNameSysFile(0x191); break;
                        case 2: name = MakeTplNameSysFile(0x190); break;
                        case 3: name = MakeTplNameSysFile(0x18f); break;
                        case 4: name = MakeTplNameSysFile(0x18e); break;
                        case 5: name = MakeTplNameSysFile(0x18d); break;
                    }
                    if (name != 0)
                        h = (TPLPalette*)arcAcc2->GetResource(0x74696d67u, name, 0);
                    else
                        h = (TPLPalette*)arcAcc1->GetResource(0x74696d67u, "mf00_com00_dmy.tpl", 0);
                } while (0);
            } else {
                // Item present: kind-keyed name chain 0x19c..
                char* name = 0;
                CItemImpl* inst2 = CItem_initItemImplInstances((CItemData*)e);
                switch ((u16)inst2->getRank((CItemData*)e)) {
                    case 1: name = MakeTplNameSysFile(0x19c); break;
                    case 2: name = MakeTplNameSysFile(0x19b); break;
                    case 3: name = MakeTplNameSysFile(0x19a); break;
                    case 4: name = MakeTplNameSysFile(0x199); break;
                    case 5: name = MakeTplNameSysFile(0x198); break;
                }
                if (name != 0)
                    h = (TPLPalette*)arcAcc2->GetResource(0x74696d67u, name, 0);
                else
                    h = (TPLPalette*)arcAcc1->GetResource(0x74696d67u, "mf00_com00_dmy.tpl", 0);
            }
        }
    }
    if (h == 0) {
        if (idx != 0) {
            char* name = MakeTplNameSysFile((u16)BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "icon", idx));
            h = (TPLPalette*)arcAcc2->GetResource(0x74696d67u, name, 0);
            if (h == 0)
                h = (TPLPalette*)arcAcc1->GetResource(0x74696d67u, "mf00_com00_dmy.tpl", 0);
        } else {
            h = (TPLPalette*)arcAcc1->GetResource(0x74696d67u, "mf00_com00_dmy.tpl", 0);
        }
    }
    if (h != 0) {
        char buf[0x20];
        sprintf(buf, "pic_icon%02d", (int)(n + 1));
        PaneSetTexPaletteByName(layout40, (const char*)buf, h);
    }
}
// C linkage: unmangled retail reloc from refreshMCGetItemBoxSlots.
void CMCGetItemBox::setMCGetItemBoxLabelText(int kind, u32 idx) {
    char buf1[0x20];   // sp+0x28
    char buf2[0x20];   // sp+0x08
    sprintf(buf1, "txt_num%02d", idx + 1);
    if ((s8)kind == 0) {
        sprintf(buf2, "");
    } else {
        sprintf(buf2, "%s",
                BdatTouchStringCell("MNU_item", "name",
                              0x1e - ((s8)kind - 1)));
    }
    LayoutSetTextBoxText(layout40, buf1, buf2, 0);
}

// Rebuild the item-box index table from the caller's entry list (the item
// type, list and count pass straight through in r4/r5/r6), then refresh the
// layout text. -O4,s keeps the retail stmw r29 frame (box/arg/sub live across calls).
void CMCGetItemBox::initMCGetItemBoxList(u16 arg, CItemExt* entries, u8 count) {
    CMCItemBoxSub* sub = &sub_314;
    sub->refillMCItemSubTable(arg, entries, count);
    // Scoped string-table base: the first use dies at the call (retail computes
    // it straight into the arg reg), while each branch's base lives across the
    // two FindPaneByName calls (retail parks it in a callee-saved reg).
    // Int-temp branchy select + u8 conversion at the call site reproduces the
    // retail li r0,1 / mr / clrlwi chain.
    {
        int count = sub->limit == 0 ? 1 : sub->limit;
        setLayoutTextBoxNumber((nw4r::lyt::Layout*)layout40, "txt_pg01", (u8)count);
    }
    // Retail reloads the layout/root pane before every FindPaneByName call
    // (no root local), keeping pressure at 3 callee-saved registers.
    if (arg == 9) {
        setPaneVisible(layout40->GetRootPane()->FindPaneByName("nul_bxbc_c", true), 0);
        setPaneVisible(layout40->GetRootPane()->FindPaneByName("nul_bxbc_s", true), 1);
    } else {
        setPaneVisible(layout40->GetRootPane()->FindPaneByName("nul_bxbc_c", true), 1);
        setPaneVisible(layout40->GetRootPane()->FindPaneByName("nul_bxbc_s", true), 0);
    }
    refreshMCGetItemBoxSlots();
    refreshMCGetItemBoxTexts();
    if (itemBox.GetState() != 0) {
        itemBox.HidePanes(arg);
    }
}

// Refresh the item-box grid for the current page. When more than one page
// exists, show the page tabs, enable the ones inside the page range, print the
// page number and slide the page-cursor pane from its base position to the
// current page; then restamp all 30 grid cells.
void CMCGetItemBox::refreshMCGetItemBoxSlots() {
    CMCItemBoxSub* sub = &sub_314;
    u8 count = sub->limit != 0 ? sub->limit : 1;
    if (count > 1) {
        setPaneVisible(layout40->GetRootPane()->FindPaneByName("nul_pg", true), true);
        for (u8 i = 0; i < 3; i++) {
            char buf[0x20];
            sprintf(buf, "pic_pghole%02d", i + 1);
            setPaneVisible(layout40->GetRootPane()->FindPaneByName(buf, true), i < count);
        }
        setLayoutTextBoxNumber(layout40, "txt_pg00", (u8)(sub->counter + 1));
        nw4r::lyt::Pane* pagePane = layout40->GetRootPane()->FindPaneByName("pic_pghole_on", true);
        nw4r::math::VEC3 pos = mPageCursorPos;
        u8 page = sub->counter + 1;
        u8 unused = 3 - count;
        pos.x += 16.0f * unused + 16.0f * (page - 1);
        copyVEC3((void*)&pagePane->GetTranslate(), &pos);
    } else {
        setPaneVisible(layout40->GetRootPane()->FindPaneByName("nul_pg", true), false);
    }
    for (u8 i = 0; i < 0x1e; i++) {
        u16 icon = sub->getMCItemSubItemId(i);
        CItemExt* entry = sub->getMCItemSubEntry(i);
        setMCSlotIconTex(icon, entry, i);
        setMCSlotNameTex(icon, entry, i);
        s8 kind = sub->getMCItemSubKind(i);
        setMCGetItemBoxLabelText(kind, i);
    }
}

// Refresh the item-name texts in the layout panes and, when the item box is
// open, re-sync the selected entry's name/icon widgets.
// -O4,s keeps the retail stmw r28 frame.
void CMCGetItemBox::refreshMCGetItemBoxTexts() {
    CMCGetItemBox* box_ = this;
    s8 idx = (s8)(field_301 * 10 + field_300);
    CMCItemBoxSub* sub = &box_->sub_314;
    LayoutSetTextBoxFmtValue(layout40, "txt_name", sub->getMCItemSubName((u16)idx), 0);
    LayoutSetTextBoxFmtValue(layout40, "txt_comment", sub->getMCItemSubText((u16)idx), objAt50);
    if (itemBox.GetState() != 0) {
        CItemExt* entry = sub->getMCItemSubEntry((u16)idx);
        u16 iconId = sub->getMCItemSubItemId((u16)idx);
        box_->itemBox.SetItem(iconId, (CItemData*)entry, 1);
        box_->itemBox.SetNamedText(1, sub->getMCItemSubName((u16)idx));
    }
}

// Refresh the cursor widgets / page label.
// -O4,s keeps the retail stmw r29 frame; the page-label buffer and the two
// branch-local positions get disjoint stack slots (no overlay across branches).
void CMCGetItemBox::moveMCGetItemBoxCursor() {
    char nameBuf[0x20];
    nw4r::math::VEC3 posIf;
    nw4r::math::VEC3 posElse;
    nw4r::lyt::Pane* p1;
    nw4r::lyt::Pane* p2;
    s8 page = (s8)field_301;
    if (page == -1) {
        p1 = layout40->GetRootPane()->FindPaneByName("nul_button00", true);
        p2 = layout40->GetRootPane()->FindPaneByName("nul_proportion", true);
        ScalePaneWorldPos(&posIf, p1, p2, layout40->GetRootPane());
        subObj_88.setRootPaneTranslate(&posIf);
        subObj_88.SetVisible(1);
        subObj_58.SetVisible(0);
    } else {
        sprintf(nameBuf, "pic_icon%02d", (int)(s8)field_300 + (int)page * 10 + 1);
        p1 = layout40->GetRootPane()->FindPaneByName(nameBuf, true);
        p2 = layout40->GetRootPane()->FindPaneByName("nul_proportion", true);
        ScalePaneWorldPos(&posElse, p1, p2, layout40->GetRootPane());
        subObj_58.setRootPaneTranslate(&posElse);
        subObj_88.SetVisible(0);
        subObj_58.SetVisible(1);
    }
}

// Retail 0x8029C200: async file-load callback. Four files can load
// asynchronously: the main item-box layout archive (fileHandle1), a second
// resource archive (fileHandle2), and two bdat data files (fileHandle3/4).
// Branch 1 builds the whole widget: region-guarded buffer, layout + 2 anim
// transforms, font bind, text stamping, cursor sub-objects and activation;
// the other branches only feed bdat tables / the second accessor.
// -O4,s keeps the retail _savegpr_28/_restgpr_28 prologue.
bool CMCGetItemBox::OnFileEvent(CEventFile* pEventFile) {
    nw4r::lyt::Pane* rootPane;
    if (this->fileHandle1 == pEventFile->mFileHandle) {
        // === main item-box layout file loaded ===
        this->memRegion1.createRegion(mtl::MemManager::getHandleMEM2(), 0x20000,
                                      "CMCGetItemBox", 0);
        Class_8045F858 regionGuard1(&this->memRegion1);

        CFileHandle* h1 = this->fileHandle1;
        void* fileData = h1->mData;
        h1->mData = 0;
        mtl::MemManager::setMemInitFlag(false);

        this->objAt50 = new (CLibLayout::getAllocHandle()) CTagProcessor();

        this->arcAcc1 = CLibLayout::createArcResourceAccessor();
        this->arcAcc1->Attach(fileData, "arc");

        buildLayout(&this->layout40, this->arcAcc1, "mf10_cry01_box01.brlyt");
        bindLayoutAnimTransform(this->layout40, &this->animTrans1, this->arcAcc1, "mf10_cry01_box01_in.brlan");
        bindLayoutAnimTransform(this->layout40, &this->animTrans2, this->arcAcc1, "mf10_cry01_box01_info_in.brlan");

        // Bind the loaded font's pane into the layout root. Retail keeps the
        // root pane in a callee-saved register only across these calls.
        u8 i;
        nw4r::ut::PackedFont* font9C;
        nw4r::ut::PackedFont* font;
        rootPane = this->layout40->GetRootPane();
        ApplyFontToTxtPanes(
            rootPane,
            (const nw4r::ut::Font*)((u32)((IDeviceFontInfo*)CDeviceFont::getFontInfo(1, this->layout40))->getFont()));

        font = getPackedFont();
        setLayoutTextBoxFont(this->layout40, "txt_pg00", font);
        setLayoutTextBoxFont(this->layout40, "txt_pg01", font);

        // Stamp every item-slot text pane with the loaded character set.
        font9C = CUICfManager_getPackedFont9C();
        for (i = 1; i <= 0x1e; i++) {
            char buf[0x20];
            sprintf(buf, "txt_num%02d", i);
            setLayoutTextBoxFont(this->layout40, buf, font9C);
        }
        setLayoutTextBoxFont(this->layout40, "txt_buyvalue02", font9C);

        this->layout40->SetAnimationEnable(this->animTrans2, false);
        this->layout40->SetAnimationEnable(this->animTrans1, true);
        this->layout40->Animate();

        // Hand the tag processor to the tag pane (+0xF8). Retail reloads the
        // root pane here rather than keeping it live across the text stamping.
        nw4r::lyt::Pane* tagPane =
            this->layout40->GetRootPane()->FindPaneByName("txt_comment", true);
        if (tagPane != 0)
            ((nw4r::lyt::TextBox*)tagPane)->SetTagProcessor(this->objAt50);

        char* buttonText = BdatTouchStringCell("MNU_sysmes", "name", 6);
        LayoutSetTextBoxFmtValue(this->layout40, "txt_button00", buttonText, 0);

        // Remember the cursor pane's position.
        nw4r::lyt::Pane* curPane =
            this->layout40->GetRootPane()->FindPaneByName("pic_pghole03", true);
        copyVEC3(&mPageCursorPos, &curPane->GetTranslate());

        // Cursor sub-objects: construct on the stack with the arc accessor,
        // copy into the embedded storage, destroy the temp, then run the
        // embedded cursor's slot-2 virtual (update).
        this->subObj_58 = CCur07(this->arcAcc1);
        this->subObj_58.initLayout();

        this->subObj_70 = CCur09(this->arcAcc1);
        this->subObj_70.initLayout();

        // Two anchor vectors on cursor 09: the second pair swaps the x base.
        this->subObj_70.SetTwoPanes(
            &nw4r::math::VEC3(*code80135FDC_setVec3(&nw4r::math::VEC3(), 371.0f, -51.0f, 0.0f)),
            &nw4r::math::VEC3(*code80135FDC_setVec3(&nw4r::math::VEC3(), -58.0f, -51.0f, 0.0f)));

        this->subObj_88 = CCur16(this->arcAcc1);
        this->subObj_88.initLayout();

        this->subObj_A0 = CCur18(CUICfManager_getArcResourceAccessor());
        this->subObj_A0.initLayout();

        activateMCGetItemBox();
        this->fileHandle1 = 0;
        this->memRegion1.validateHeap();
        return true;
    } else if (this->fileHandle2 == pEventFile->mFileHandle) {
        // === second resource archive loaded ===
        this->memRegion2.createRegion(mtl::MemManager::getHandleMEM2(), 0x100,
                                      "CMCGetItemBoxTex", 0);
        Class_8045F858 regionGuard2(&this->memRegion2);

        CFileHandle* h2 = this->fileHandle2;
        void* fileData = h2->mData;
        h2->mData = 0;
        mtl::MemManager::setMemInitFlag(false);

        this->arcAcc2 = CLibLayout::createArcResourceAccessor();
        this->arcAcc2->Attach(fileData, "arc");
        activateMCGetItemBox();
        this->fileHandle2 = 0;
        this->memRegion2.validateHeap();
        return true;
    } else if (this->fileHandle3 == pEventFile->mFileHandle) {
        // === bdat table 2 (crystal names) loaded ===
        CFileHandle* h3 = this->fileHandle3;
        void* fileData = h3->mData;
        h3->mData = 0;
        Bdat_GetTable_AA34();
        // Retail folds the first lookup's offset directly into lis/addi, then
        // caches the table base for the remaining lookups.
        if (getFP("MNU_item_mes_a") == 0) {
            CBdat::setBdatEntry(2, fileData);
        }
        Bdat_GetTable_AA34();
        sCrystalItemTable = getFP("MNU_item_mes_a");
        Bdat_GetTable_AA34();
        sCrystalMesTable = getFP("MNU_item_mes_b");
        activateMCGetItemBox();
        this->fileHandle3 = 0;
        return true;
    } else if (this->fileHandle4 == pEventFile->mFileHandle) {
        // === bdat table 5 (item names) loaded ===
        CFileHandle* h4 = this->fileHandle4;
        void* fileData = h4->mData;
        h4->mData = 0;
        this->memManagerPtr = (u8*)fileData;
        Bdat_GetTable_AA34();
        if (getFP("MNU_skill") == 0) {
            CBdat::setBdatEntry(5, this->memManagerPtr);
        }
        Bdat_GetTable_AA34();
        sItemMesTable = getFP("MNU_skill");
        activateMCGetItemBox();
        this->fileHandle4 = 0;
        return true;
    }

    return false;
}

