// kyoshin/menu/code_80231950 - the arts-set widget internals (CArtsList and
// its three sub-objects: the character selector, the arts-slot window and the
// arts table).
//
// MWCC emits a TU's generated code - the static initialiser and the MI
// adjusting thunks - at the END of its .text, so retail's CMenuArtsSet .text
// stops right after [@88@cbRenderBefore / @88@__dt__] at 0x80231950. The 109
// functions that follow (0x80231950..0x80237600) are this TU: they own the
// CArtsList vtable/base list, its RTTI record, the unit's string pool
// (.rodata 0x8050AA88..0x8050B000), the .sdata2 pool and the arts-list .sbss
// word.
//
// The declarations are shared with CMenuArtsSet.cpp through
// CMenuArtsSetImports.hpp + CMenuArtsSet.hpp; only the definitions live here.

#define IWORK_EVENT_INLINE_DTOR
// Auto-scaffolded catalog TU for kyoshin/menu/CMenuArtsSet
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/CLibLayout.hpp"

#include "kyoshin/menu/CMenuArtsSet.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"  // CtrlObjectParam_SyncParamFromActor (owner)
#include "kyoshin/code_8028130C.hpp" // scenario-log helpers (owning header)
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "monolib/util/MemManager.hpp"        // mtl::MemManager::allocate
#include "monolib/device/CDeviceFile.hpp"      // CDeviceFile::readFile
#include "monolib/device/CDeviceFont.hpp"      // CDeviceFont::getFontInfo
#include "monolib/work/CProcess.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp" // CWorkThreadSystem::getWorkMem
#include <cstddef>
#include <nw4r/lyt.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <nw4r/ut/ut_PackedFont.h>

// Unit-private imports (shared with code_80231950.cpp): see CMenuArtsSetImports.hpp.

// Pad state import: cf::CfGameManager::getCfPadData() comes from the
// harness_catalog include chain; CfPadData.hpp supplies the struct layout.
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"



// C++-linkage draw helper (mangles to the retail symbol).

// Arts archive path string (accessed via sda21 small-data relocation).
extern char lbl_eu_8050AC70[];

// Sub-object ctors (retail unmangled C symbols). extern "C" keeps the
// definition symbol and call-site relocs on the retail name.
SArtsSub8022FA58Short::SArtsSub8022FA58Short(nw4r::lyt::Layout* a, nw4r::lyt::ArcResourceAccessor* b) {
    field_0x00 = a;
    field_0x04 = b;
    field_0x08 = 0;
    field_0x0C = 0;
    field_0x10 = 0;
    field_0x14 = 0;
    field_0x15 = 0;
    field_0x16 = 1;
    field_0x17 = 0;
    field_0x18 = 0;
    field_0x21 = 0;
}

SArtsSub8022FA58Short::~SArtsSub8022FA58Short() {}

// mSubObj124 rebuild (retail C symbol): re-arms every player slot's arts
// record, reloads the info-window layout pair, binds its open/close anims,
// then refreshes all label textboxes and the cursor position.
void SArtsSub8022FA58Short::rebuildUI() {
    // Reset per-slot state for every active player slot.
    BuildSlotItemLists(1);
    for (u8 i = 0; i < code80135FDC_getByte_64077(); i++) {
        u8 v = GetCollectedFlagByte(i);
        if (v != 0) {
            CtrlObjectParam_GetCharEntry(v)->syncParamFromActorEx(1);
        }
    }

    build();

    buildLayout(&field_0x08, field_0x04,
                  lbl_eu_8050AC70);
    char* base = lbl_eu_8050AC70;
    bindLayoutAnimTransform(field_0x08, &field_0x0C,
                  field_0x04, base + 0x18);
    bindLayoutAnimTransform(field_0x08, &field_0x10,
                  field_0x04, base + 0x35);
    field_0x08->SetAnimationEnable(field_0x10, 0);
    field_0x08->SetAnimationEnable(field_0x0C, 1);
    field_0x08->Animate(0);

    // Title textbox: fixed-width name buffer, no formatting.
    char* name = BdatTouchStringCell(base + 0x50, base + 0x5b, 0x17);
    LayoutSetTextBoxFmtValue(field_0x00, base + 0x60, name, 0);

    // Info textbox: formatted entry label via sprintf.
    char* label = BdatTouchStringCell(base + 0x50, base + 0x5b, 0x18);
    char buf[0x18];
    sprintf(buf, base + 0x6a, 0, label);
    LayoutSetTextBoxFmtValue(field_0x00, base + 0x6f, label, 0);

    // Static caption textboxes on the main layout.
    setPaneVisible(field_0x08->GetRootPane()->FindPaneByName(base + 0x78, 1), 0);
    setPaneVisible(field_0x08->GetRootPane()->FindPaneByName(base + 0x7f, 1), 0);
    setPaneVisible(field_0x08->GetRootPane()->FindPaneByName(base + 0x8f, 1), 0);

    // Cursor anchor: resolve both panes on the label layout and convert the
    // first pane's position into root-pane space; retail copies the result
    // temp into pos.
    nw4r::lyt::Pane* anchor =
        field_0x00->GetRootPane()->FindPaneByName(base + 0x9f, 1);
    nw4r::lyt::Pane* rootPane =
        field_0x00->GetRootPane()->FindPaneByName(base + 0xa6, 1);
    nw4r::math::VEC3 tmp = ScalePaneWorldPos(anchor, rootPane, field_0x00->GetRootPane());
    nw4r::math::VEC3 pos = tmp;
    CBaseCur::SetPaneTranslate(field_0x08->GetRootPane(), &pos);

    // Single-player builds also refresh the two help captions.
    if (code80135FDC_getByte_64077() <= 1) {
        setPaneVisible(field_0x00->GetRootPane()->FindPaneByName(base + 0xb5, 1), 0);
        setPaneVisible(field_0x00->GetRootPane()->FindPaneByName(base + 0xc0, 1), 0);
    }

    refreshDisplay();
}

// Switch-case handlers used by SArtsSub8022::advance (same TU, defined below).

void SArtsSub8022FA58Short::release() {
    if (field_0x08) {
        delete field_0x08;
        field_0x08 = 0;
    }
}

void SArtsSub8022FA58Short::advance() {
    switch (field_0x18) {
        case 0: completeLayoutOut(); break;
        case 1: completeLayoutIn(); break;
    }
    field_0x08->Animate(0);
}


// AnimTransform frame-check helper (defined in COption.cpp / CArtsInfo.cpp).
// State-progression byte table (sdata, 8 bytes). Fixed-size decl: incomplete
// array types are not sdata-eligible and force lis/addi instead of sda21.
extern u8 sArtsDemoModeFlag[8];
// Switch-case handlers used by SArtsSub8022::advance (same TU, defined below).

void SArtsSub8022FA58Short::selectNext() {
    field_0x16 = 0;
    field_0x17 = 1;
    u8 next = field_0x14 + 1;
    field_0x14 = next;
    if ((s8)next >= field_0x21) {
        field_0x14 = 0;
    }
    return refreshDisplay();
}

void SArtsSub8022FA58Short::selectPrev() {
    field_0x16 = 0;
    field_0x17 = 0;
    field_0x14--;
    if ((s8)field_0x14 < 0) {
        field_0x14 = (u8)(field_0x21 - 1);
    }
    return refreshDisplay();
}

// CActorParam_getSecondCurrency (vtable +0x200) on the +0x17C CActorParam.
int SArtsSub8022FA58Short::getProgress() {
    cf::CtrlObjectParamEntry* root =
        CtrlObjectParam_GetCharEntry(getId(field_0x14));
    cf::CActorParam* obj = &root->mParam;
    return obj->CActorParam_getSecondCurrency();
}

void SArtsSub8022FA58Short::shiftProgress(int arg2) {
    cf::CtrlObjectParamEntry* root =
        CtrlObjectParam_GetCharEntry(getId(field_0x14));
    cf::CActorParam* obj = &root->mParam;
    obj->CActorParam_setSecondCurrency(obj->CActorParam_getSecondCurrency() - arg2);
    refreshDisplay();
}

// Layout-out completion handler (case-0 sibling of SArtsSub8022::advance's switch):
// run the AnimTransform at 0x0C; when the 0x16 flag is clear, drive both
// sub-panes via the 0x08 layout, reset the 0x10 frame, mark the 0x18 state,
// then show the 0x17-dependent window label found under the layout's root
// pane. (0x0C/0x10 roles are swapped vs the matched
// SArtsSub8022::completeLayoutIn twin.)
void SArtsSub8022FA58Short::completeLayoutOut() {
    float duration = 1.0f;
    advanceAnimTransform(field_0x0C, duration);
    if (field_0x16 == 0) {
        field_0x08->SetAnimationEnable(field_0x0C, 0);
        field_0x08->SetAnimationEnable(field_0x10, 1);
        field_0x10->SetFrame(0.0f);
        field_0x18 = 1;
        if (field_0x17 != 0) {
            setPaneVisible(field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x8F, 1), 1);
        } else {
            setPaneVisible(field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x7F, 1), 1);
        }
    }
}

// Layout-in completion handler (case-1 sibling of SArtsSub8022::advance's switch):
// when the AnimTransform at 0x10 finishes, drive both sub-panes via the
// 0x08 driver, reset the 0x0C float, mark the 0x18/0x16 state, then load
// hide both window labels found under the layout's root pane.
void SArtsSub8022FA58Short::completeLayoutIn() {
    float duration = 1.0f;
    if (advanceAnimTransform(field_0x10, duration) != 0) {
        field_0x08->SetAnimationEnable(field_0x10, 0);
        field_0x08->SetAnimationEnable(field_0x0C, 1);
        field_0x0C->SetFrame(0.0f);
        field_0x18 = 0;
        field_0x16 = 1;
        setPaneVisible(field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x7F, 1), 0);
        setPaneVisible(field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x8F, 1), 0);
    }
}



// Build the arts-selection list: clear the cursor, then append each of the
// first `count` arts entries that pass the (v>8) / (v==4 && locked) filters.
void SArtsSub8022FA58Short::build() {
    field_0x21 = 0;
    u8 count = code80135FDC_getByte_64077();
    for (u8 i = 0; i < count; i++) {
        u8 v = GetCollectedFlagByte(i);
        if (v > 8) continue;
        if (v == 4 && CtrlObjectParam_GetCharEntry(v)->getCurrentRowKey() != 0) continue;
        u8 idx = field_0x21;
        field_0x19[idx] = v;
        field_0x21 = idx + 1;
    }
}

u8 SArtsSub8022FA58Short::getId(u32 idx) {
    if (idx >= field_0x21) {
        return 0;
    }
    return field_0x19[idx];
}

// Refresh the arts-entry list display (three texture swaps + info window):
// resolve a message id for the current / previous / next list entry through
// the shared BDAT table, load the named 'timg' texture through the entry's
// arc accessor (the shared one for the prev/next arms), bind it to the label
// pane, then finally write the manager's progress value and the formatted
// name into the layout.
void SArtsSub8022FA58Short::refreshDisplay() {
    // Current entry: texture comes from the sub-object's own accessor.
    {
        u8 id = getId(field_0x14);
        char* tex =
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, lbl_eu_8050AC70 + 0xcb,
                                        id) &
                          0xFFFF);
        TPLPalette* res = static_cast<TPLPalette*>(field_0x04
                        ->GetResource(0x74696D67u, tex, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(field_0x00,
                          lbl_eu_8050AC70 + 0xd6, res);
        }
    }

    // Previous entry: wraps below 0 into the entry count (count-1). Texture
    // is fetched via the shared CLibLayout accessor.
    {
        s8 prev = field_0x14 - 1;
        if (prev < 0) {
            prev = field_0x21 - 1;
        }
        u8 id = getId((u8)prev);
        char* tex =
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, lbl_eu_8050AC70 + 0xe1,
                                        id) &
                          0xFFFF);
        TPLPalette* res = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67u, tex, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(field_0x00,
                          lbl_eu_8050AC70 + 0xea, res);
        }
    }

    // Next entry: wraps past the end back to entry 0.
    {
        s8 next = field_0x14 + 1;
        if ((s8)next >= field_0x21) {
            next = 0;
        }
        u8 id = getId((u8)next);
        char* tex =
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, lbl_eu_8050AC70 + 0xe1,
                                        id) &
                          0xFFFF);
        TPLPalette* res = static_cast<TPLPalette*>(CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67u, tex, 0));
        if (res != 0) {
            PaneSetTexPaletteByName(field_0x00,
                          lbl_eu_8050AC70 + 0xf5, res);
        }
    }

    // Info window: format the entry name and push the manager progress.
    u8 id = getId(field_0x14);
    cf::CtrlObjectParamEntry* root = CtrlObjectParam_GetCharEntry(id);
    char* buf = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50, lbl_eu_8050AC70 + 0x5b,
                              0x18);
    setLayoutTextBoxNumber(
        field_0x00, lbl_eu_8050AC70 + 0x6f,
        root->mParam.CActorParam_getSecondCurrency());
    LayoutSetTextBoxFmtValue(field_0x00, lbl_eu_8050AC70 + 0x100,
                  buf, 0);
}

SArts3042C::SArts3042C(nw4r::lyt::Layout* a, nw4r::lyt::ArcResourceAccessor* b) {
    field_0x00 = a;
    field_0x04 = b;
    field_0x08 = 0;
    field_0x0C = 0;
    field_0x10 = 0;
    field_0x14 = 0;
    field_0x18 = 0;
    field_0x1C = 0;
    field_0x20 = 4;
    field_0x21 = 4;
    field_0x22 = 0;
    field_0x23 = 1;
    field_0x24 = 0;
    field_0x25 = 2;
    field_0x26 = 0;
    field_0x27 = 0;
    field_0x28 = 1;
}

SArts3042C::~SArts3042C() {}

// Load the layout-pair object (twin of SArts319AC::load): bind the 0x08/0x14
// layout drivers to the arc accessor, attach the four AnimTransforms, park
// both panes via SetAnimationEnable, reset via Animate, hide the two label
// panes (FindPaneByName) then refresh the cursor drivers (SArts3042C::refreshCursor).
void SArts3042C::load() {
    buildLayout(&field_0x08, field_0x04,
                  lbl_eu_8050AC70 + 0x109);
    bindLayoutAnimTransform(field_0x08, &field_0x0C,
                  field_0x04, lbl_eu_8050AC70 + 0x122);
    bindLayoutAnimTransform(field_0x08, &field_0x10,
                  field_0x04, lbl_eu_8050AC70 + 0x140);
    field_0x08->SetAnimationEnable(field_0x10, 0);
    field_0x08->SetAnimationEnable(field_0x0C, 1);
    field_0x08->Animate(0);
    setPaneVisible(field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x15C, 1), 0);
    setPaneVisible(field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x16A, 1), 0);
    buildLayout(&field_0x14, field_0x04,
                  lbl_eu_8050AC70 + 0x178);
    bindLayoutAnimTransform(field_0x14, &field_0x18,
                  field_0x04, lbl_eu_8050AC70 + 0x190);
    bindLayoutAnimTransform(field_0x14, &field_0x1C,
                  field_0x04, lbl_eu_8050AC70 + 0x1AD);
    field_0x14->SetAnimationEnable(field_0x1C, 0);
    field_0x14->SetAnimationEnable(field_0x18, 1);
    field_0x14->Animate(0);
    setPaneVisible(field_0x14->GetRootPane(), 0);
    refreshCursor();
}

// Release helper for the mSubObj148 pair (called from CMenuArtsSet_teardown).
// `delete` on the virtual-dtor Layout adds its own null test, which MWCC
// merges with the outer guard into retail's one cmpwi + two beq.
void SArts3042C::release() {
    if (field_0x08 != 0) {
        delete field_0x08;
        field_0x08 = 0;
    }
    if (field_0x14 != 0) {
        delete field_0x14;
        field_0x14 = 0;
    }
}

// State-machine advance for the 0x148 sub-object: while enabled (0x22), run
// the current phase handler selected by 0x24 (layout-in/out pair), then the
// secondary one selected by 0x25, and finally reset both +0x38 pointees via
// their vtable slot (arg 0).
// Phase handlers driven by SArts3042C::advancePhases (defined later in this TU; C-linkage
// retail names declared in the header).
void SArts3042C::advancePhases() {
    if (field_0x22 != 0) {
        switch (field_0x24) {
            case 0: runLayoutOut(); break;
            case 1: runLayoutIn(); break;
        }
        switch (field_0x25) {
            case 2: runTwinLayoutOut(); break;
            case 3: runTwinLayoutIn(); break;
        }
        field_0x08->Animate(0);
        field_0x14->Animate(0);
    }
}

void SArts3042C::draw(nw4r::lyt::DrawInfo* info) {
    if (field_0x22 != 0 && field_0x28 != 0) {
        drawLayout(field_0x08, info, 0, 1);
        drawLayout(field_0x14, info, 0, 1);
    }
}

void SArts3042C::setCursorVisible(bool val) {
    if (field_0x27 != 0) {
        setPaneVisible(field_0x08->GetRootPane(), val);
    } else {
        field_0x22 = val;
        return refreshCursor();
    }
}

// Cursor-store helpers used by CMenuArtsSet_slotCursorUp/CMenuArtsSet_slotCursorDown etc. C-linkage +
void SArts3042C::cursorDown(int a) {
    field_0x20 = (s8)(field_0x20 + 1);
    if ((s8)field_0x20 >= 9) {
        field_0x20 = 0;
    }
    if (a != 0 && field_0x20 == 4) {
        field_0x20 = 5;
    }
    return refreshCursor();
}

void SArts3042C::cursorUp(int a) {
    field_0x20 = (s8)(field_0x20 - 1);
    if ((s8)field_0x20 < 0) {
        field_0x20 = 8;
    }
    if (a != 0 && field_0x20 == 4) {
        field_0x20 = 3;
    }
    return refreshCursor();
}

// Arts-slot pane refresh (SArts3042C::syncSlots). Stores the character id, reloads
// the object's 8-word pane-name block and a stack copy of the icon-name
// table, then for each of the 8 slots asks the arts receiver
// (CActorParam_getArtsSet result) for the current record and binds or hides its
// panes; finally maps the character id through the message tables to a
// help-text id and binds that text onto both panes.
// name-guess: these static arrays define the retail .rodata pane-name tables.
static const SArts308B0Block sArtsPaneNamePtrs = {
    "pic_arts01", "pic_arts02", "pic_arts03", "pic_arts04",
    "pic_arts05", "pic_arts06", "pic_arts07", "pic_arts08",
};
static const SArts308B0Block sArtsIconNamePtrs = {
    "pic_icon01", "pic_icon02", "pic_icon03", "pic_icon04",
    "pic_icon05", "pic_icon06", "pic_icon07", "pic_icon08",
};
void SArts3042C::syncSlots(u8 v) {
    field_0x26 = v;
    // Reload the two 8-word label tables onto the stack (MWCC counted
    // word-copy loops): the AB88 table feeds PaneSetTexPaletteByName resource binds,
    // the AB08 table feeds the FindPaneByName calls.
    SArts308B0Block panes = sArtsPaneNamePtrs;
    SArts308B0Block names = sArtsIconNamePtrs;

    cf::CArtsSet* recv = (CtrlObjectParam_GetCharEntry(v))->mParam.CActorParam_getArtsSet();
    char* base = lbl_eu_8050AC70;

    u32 msg;
    for (u32 i = 0; i < 8; i++) {
        // Demo gate: only character 1 with the demo flag clear uses the
        // player-specific slot view.
        int flag = 0;
        if (sArtsDemoModeFlag[0] != 0 || field_0x26 != 1) {
            flag = 1;
        }
        int sel = (flag == 0);
        u32 id =
            BdatGetU16ByTableKey(base + 0x1C8, base + 0x1D0, recv->getArtsSlotRC(sel, i));
        if ((u16)id != 0) {
            char* name = MakeTplNameSysFile((u16)id);
            TPLPalette* res =
                static_cast<TPLPalette*>(field_0x04->GetResource(0x74696D67, name, 0));
            if (res != NULL) {
                PaneSetTexPaletteByName(field_0x00,
                              names.w[i], res);
                setPaneVisible(
                    field_0x00->GetRootPane()->FindPaneByName(
                        panes.w[i], 1),
                    1);
                // Second label (level/counter text): re-queries the slot
                // record and binds over the same pane.
                u32 id2 = BdatGetU16ByTableKey(base + 0x1C8, base + 0x1D5,
                                        recv->getArtsSlotRC(sel, i));
                if ((u16)id2 != 0) {
                    char* name2 = MakeTplNameSysFile((u16)id2);
                    TPLPalette* res2 = static_cast<TPLPalette*>(field_0x04->GetResource(0x74696D67, name2, 0));
                    if (res2 != NULL) {
                        PaneSetTexPaletteByName(field_0x00,
                                      panes.w[i], res2);
                    }
                }
            } else {
                setPaneVisible(
                    field_0x00->GetRootPane()->FindPaneByName(
                        panes.w[i], 1),
                    0);
            }
        } else {
            setPaneVisible(
                field_0x00->GetRootPane()->FindPaneByName(
                    panes.w[i], 1),
                0);
        }
    }

    // Map the requested character id to a help-text id. Case 1 resolves the
    // category live; case 8 reads the current entry row through the BDAT
    // grid (rows 4..12 map to ids 0x77..0x7f).
    msg = 0;
    if (v <= 8U) {
        switch (v) {
        case 0:
            break;
        case 1:
            if (CtrlObjectParam_GetCharEntry(1)->getCurrentRowKey() == 0) {
                msg = 1;
            } else {
                msg = 2;
            }
            break;
        case 2:
            msg = 0x13;
            break;
        case 3:
            msg = 0x24;
            break;
        case 4:
            msg = 0x29;
            break;
        case 5:
            msg = 0x3d;
            break;
        case 6:
            msg = 0x4f;
            break;
        case 7:
            msg = 0x60;
            break;
        case 8: {
            cf::CtrlObjectParamEntry* cd = CtrlObjectParam_GetCharEntry(8);
            if (cd->equip.items[4] == -1) {
                msg = 0x77;
                break;
            }
            CItemData* e = CItem_kindPtr(8, cd->equip.items[4]);
            if (e == NULL || e->field_00 == 0) {
                msg = 0x77;
                break;
            }
            u32 w = e->field_00;
            u32 tblEntry = *(u32*)((char*)&::cf::CfBdat::spItmEquipListFileData + w);
            u32 cat = (u16)BdatGetItemId(w >> 20);
            u32 k = BdatGetU8Direct((const void*)tblEntry, lbl_eu_8050AC70 + 0x1df,
                                  cat) -
                    4;
            switch (k) {
            case 0:
                msg = 0x77;
                break;
            case 1:
                msg = 0x78;
                break;
            case 2:
                msg = 0x79;
                break;
            case 3:
                msg = 0x7a;
                break;
            case 4:
                msg = 0x7b;
                break;
            case 5:
                msg = 0x7c;
                break;
            case 6:
                msg = 0x7d;
                break;
            case 7:
                msg = 0x7e;
                break;
            case 8:
                msg = 0x7f;
                break;
            default:
                msg = 0x77;
                break;
            }
            break;
        }
        default:
            break;
        }
    }

    // Bind the selected help text onto both label panes.
    if (msg != 0) {
        u32 id = BdatGetU16ByTableKey(lbl_eu_8050AC70 + 0x1C8, lbl_eu_8050AC70 + 0x1D5,
                               msg);
        if ((u16)id != 0) {
            char* name = MakeTplNameSysFile((u16)id);
            TPLPalette* res =
                static_cast<TPLPalette*>(field_0x04->GetResource(0x74696D67, name, 0));
            if (res != NULL) {
                PaneSetTexPaletteByName(field_0x00,
                              lbl_eu_8050AC70 + 0x1e8, res);
            }
        }
        u32 id2 = BdatGetU16ByTableKey(lbl_eu_8050AC70 + 0x1C8, lbl_eu_8050AC70 + 0x1D0,
                                msg);
        if ((u16)id2 != 0) {
            char* name2 = MakeTplNameSysFile((u16)id2);
            TPLPalette* res =
                static_cast<TPLPalette*>(field_0x04->GetResource(0x74696D67, name2, 0));
            if (res != NULL) {
                PaneSetTexPaletteByName(field_0x00,
                              lbl_eu_8050AC70 + 0x1f3, res);
            }
        }
    }
}

// Drive both pointees when the 0x23 state is set: reset 0x24, show the
// first pane, hide the second.
void SArts3042C::showPrimary() {
    if (field_0x23 != 0) {
        field_0x24 = 0;
        setPaneVisible(field_0x08->GetRootPane(), 1);
        setPaneVisible(field_0x14->GetRootPane(), 0);
    }
}

// Shared tail of both SArts3042C::claimSlot arms
// inlines it into each arm): re-arm the arts list, then if the player object
// exists and its +0x3F28 id matches the sub-object's character byte, run its
// refresh virtual (vtable +0x32C) and re-apply the slot view.
#define ARTS_D74_TAIL(artsObj, root)                                              \
    do {                                                                       \
        root->syncParamFromActorEx(1);                                              \
        root->rebuildArtsSet();                                                \
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);                        \
        if (player != 0) {                                                     \
            cf::CfObjectPc* pc = getCfObjectPc(player);                        \
            if (pc != 0 && pc->unk8C_3 == (artsObj)->field_0x26) {             \
                pc->CActorParam_UnkVirtualFunc166();                           \
            }                                                                  \
        }                                                                      \
        (artsObj)->syncSlots((artsObj)->field_0x26);                \
    } while (0)

// Arts-slot update: val == -1 clears the current cursor entries; otherwise
// the entry is claimed in the selected row (moving it out of any other slot
// holding a lower value first). Both arms resolve the manager themselves:
// the 8-byte data window starts at data[8] only when the demo gate is clear
// AND the character id is 1 (sel = !gate).
void SArts3042C::claimSlot(s32 val) {
    // All locals declared at function scope: retail keeps every one of them in
    // a callee-saved home across both arms (stmw r25, frame 0x30).
    s32 v;
    cf::CtrlObjectParamEntry* root;
    cf::CtrlObjectParamArtsRow* elems;
    cf::CtrlObjectParamArtsRow* e;
    u8 arts;
    int flag;
    u8 sel;
    u8 c20;
    u8 c21;
    u8 cur;
    u8 curVal;
    u32 i;

    v = val;
    if (v == -1) {
        // Clear arm: clamp both cursors (4 -> none), then write each old row
        // value back into the cursor-0x20 slot (clearing both entries).
        root = CtrlObjectParam_GetCharEntry(field_0x26);
        elems = root->artsRows;
        arts = (u8)root->getCurrentRowKey();
        flag = (sArtsDemoModeFlag[0] != 0) || (field_0x26 != 1);
        c20 = field_0x20;
        sel = (flag == 0);
        if ((u32)c20 >= 4) {
            c20 -= 1;
        }
        c21 = field_0x21;
        if ((u32)c21 >= 4) {
            c21 -= 1;
        }
        e = &elems[arts];
        ArtsElem_setDataByte(elems, e->palette[sel][c20], arts, sel, c20);
        ArtsElem_setDataByte(elems, e->palette[sel][c21], arts, sel, c20);
        ARTS_D74_TAIL(this, root);
    } else {
        // Claim arm: pick the active cursor (busy flag selects 0x21 over
        // 0x20), clear the previous owner when it held a smaller value.
        root = CtrlObjectParam_GetCharEntry(field_0x26);
        elems = root->artsRows;
        arts = (u8)root->getCurrentRowKey();
        if (field_0x27 != 0) {
            cur = field_0x21;
        } else {
            cur = field_0x20;
        }
        if ((u32)cur >= 4) {
            cur -= 1;
        }
        flag = (sArtsDemoModeFlag[0] != 0) || (field_0x26 != 1);
        sel = (flag == 0);
        e = &elems[arts];
        curVal = e->palette[sel][cur];
        // Retail gates the previous-owner scan on val > 0 (not on curVal).
        if (v > 0) {
            for (i = 0; i < 8; i++) {
                if (v == e->palette[sel][i]) {
                    ArtsElem_setDataByte(elems, curVal, arts, sel, i);
                    break;
                }
            }
        }
        ArtsElem_setDataByte(elems, (u8)v, arts, sel, cur);
        ARTS_D74_TAIL(this, root);
    }
}

void ArtsElem_setDataByte(cf::CtrlObjectParamArtsRow* elem, u8 val, u32 idx, u32 sub, u32 off) {
    cf::CtrlObjectParamArtsRow* e = &elem[idx];
    u8* d = e->palette[sub];
    d[off] = val;
    e->dirty = 1;
}

// Arts-list selected-entry query (retail C symbol). Refreshes the character
// manager, then branches on the 0x20 mode. Mode 4 (locked-entry state)
// dispatches on the 0x26 character id: id 0 returns 0, ids 2-7 map to fixed
// action ids, id 1 probes character 1's category, and id 8 resolves the
// current item entry through the BDAT text table. Other modes read the
// palette slot from the current arts row (palette 1 for character 1 outside
// the demo mode).
u8 SArts3042C::getSelectedId() {
    cf::CtrlObjectParamEntry* root = CtrlObjectParam_GetCharEntry(field_0x26);
    root->mParam.CActorParam_getArtsSet();
    cf::CtrlObjectParamArtsRow* elems = root->artsRows;
    u8 arts = (u8)root->getCurrentRowKey();
    u8 result = 0;
    u8 mode = field_0x20;
    if ((s32)mode == 4) {
        switch (field_0x26) {
        case 1:
            // Branchy form: retail emits cmpwi/bne around two constant arms.
            if (CtrlObjectParam_GetCharEntry(1)->getCurrentRowKey() == 0) {
                result = 1;
            } else {
                result = 2;
            }
            break;
        case 2: result = 0x13; break;
        case 3: result = 0x24; break;
        case 4: result = 0x29; break;
        case 5: result = 0x3d; break;
        case 6: result = 0x4f; break;
        case 7: result = 0x60; break;
        case 8: {
            // Slot-8 record: -1 entry id means nothing to resolve.
            cf::CtrlObjectParamEntry* rec = CtrlObjectParam_GetCharEntry(8);
            if (rec->equip.items[4] == -1) {
                result = 0x77;
                break;
            }
            CItemData* entry = CItem_kindPtr(8, rec->equip.items[4]);
            if (entry == 0 || entry->field_00 == 0) {
                result = 0x77;
                break;
            }
            // Item word top 12 bits -> category; BDAT row keyed by category.
            // tbl is loaded ahead of the category lookup (retail schedule).
            BdatHeader* tbl = ::cf::CfBdat::spItmEquipListFileData;
            u16 cat = (u16)BdatGetItemId(entry->field_00 >> 20);
            u8 row = BdatGetU8Direct(tbl, lbl_eu_8050AC70 + 0x1df, cat);
            switch (row) {
            case 4: result = 119; break;    // 119 == 0x77: distinct arm keeps
                                            // the retail 9-entry table shape
            case 5: result = 0x78; break;
            case 6: result = 0x79; break;
            case 7: result = 0x7a; break;
            case 8: result = 0x7b; break;
            case 9: result = 0x7c; break;
            case 10: result = 0x7d; break;
            case 11: result = 0x7e; break;
            case 12: result = 0x7f; break;
            default: result = 0x77; break;
            }
            break;
        }
        default:
            break;
        }
    } else {
        u8 idx = mode;
        if ((u32)idx >= 4) {
            idx -= 1;
        }
        cf::CtrlObjectParamArtsRow* e = &elems[arts];
        // Same gate idiom as SArts3042C::isWindowEmpty: phi-stored byte flag, re-booleaned
        // so the negate-multiply extract stays on the full 8-bit lane.
        u8 flag = 0;
        if (sArtsDemoModeFlag[0] != 0 || field_0x26 != 1) {
            flag = 1;
        }
        flag = (flag == 0);
        return e->palette[flag][idx];
    }
    return result;
}

// Arts-list availability query: ask the arts manager to refresh, then pick
// the arts element for the current character, clamp the 0x20 cursor
// (4 -> none), read the state byte from the element's data window (offset 8
// when the byte-table entry and mode byte are both valid), translate it
// through the 0x1C8/0x1FE string table, and - when the learn-arts flag grid
// reports the entry set - return the high byte of the 16-bit value at the
// flagged offset.
u8 SArts3042C::getAvailFlag() {
    cf::CtrlObjectParamEntry* root = CtrlObjectParam_GetCharEntry(field_0x26);
    root->mParam.CActorParam_getArtsSet();
    cf::CtrlObjectParamArtsRow* elems = root->artsRows;
    u8 arts = (u8)root->getCurrentRowKey();
    u8 result = 0;
    u8 idx = field_0x20;
    if ((s32)idx != 4) {
        if ((u32)idx >= 4) {
            idx -= 1;
        }
        // Constant [0]: MWCC fuses the sda21 displacement, leaving clamped
        // idx as the dead d-form base register.
        int flag = (sArtsDemoModeFlag[0] != 0) || (field_0x26 != 1);
        u8 v = elems[arts].palette[flag == 0][idx];
        char* base = lbl_eu_8050AC70;
        u32 r = BdatGetU8ByTableKey(base + 0x1C8, base + 0x1FE, v);
        if (ResTbox_IsCellBitSet(elems, arts, (u8)r) != 0) {
            cf::CtrlObjectParamArtsState st = elems[arts].arts[(u8)r];
            result = st.mLevel;
        }
    }
    return result;
}

// Arts-list availability check: ask the arts manager (vtable +0x27C) to
// recompute the list, then scan one 8-slot palette of the current arts row for
// all-zero state. Palette 1 is used for character 1 outside the demo mode,
// else palette 0.
// Returns 1 when all scanned bytes are zero.
u32 SArts3042C::isWindowEmpty() {
    cf::CtrlObjectParamEntry* root = CtrlObjectParam_GetCharEntry(field_0x26);
    root->mParam.CActorParam_getArtsSet();
    cf::CtrlObjectParamArtsRow* base = root->artsRows;
    u8 arts = (u8)root->getCurrentRowKey();
    u8 b = 0;
    if (sArtsDemoModeFlag[0] != 0 || field_0x26 != 1) {
        b = 1;
    }
    b = (b == 0);
    cf::CtrlObjectParamArtsRow* e = &base[arts];
    for (u8 i = 0; i < 8; i++) {
        if (e->palette[b][i] != 0) return 0;
    }
    return 1;
}

// Toggle the 0x27 busy flag: while busy, clear it and park both panes
// (first visible, second hidden); otherwise set it, stash the old 0x20
// cursor into 0x21, and run the layout-out animation.
void SArts3042C::toggleBusy() {
    if (field_0x27 != 0) {
        field_0x27 = 0;
        setPaneVisible(field_0x08->GetRootPane(), 1);
        setPaneVisible(field_0x14->GetRootPane(), 0);
    } else {
        field_0x27 = 1;
        field_0x21 = field_0x20;
        refreshBusyCursor();
        setPaneVisible(field_0x14->GetRootPane(), 1);
    }
}

void SArts3042C::clampFromEmpty() {
    if (field_0x20 != 4) {
        return;
    }
    field_0x20 = 3;
    return refreshCursor();
}

// Refresh the arts-list cursor: copy the 9-word label block, look up the
// pane for the current 0x20 cursor entry, scale its translate by the 0xA6
// label pane's scale, move the 0x08 sub-pane onto it, then write the
// precomputed 9-entry position table (entry 4 uses the smaller
// lbl_eu_80668654 value) into the pane scale.
static const SArts316F8Block sArtsSlotPaneNamePtrs = {
    "pic_arts01", "pic_arts02", "pic_arts03", "pic_arts04", "pic_arts00",
    "pic_arts05", "pic_arts06", "pic_arts07", "pic_arts08",
};
void SArts3042C::refreshCursor() {
    SArts316F8Block tmp;
    tmp = sArtsSlotPaneNamePtrs;
    // Retail lays 9 fully-initialized entries (entry 4 is the 654 pair);
    // a short list makes MWCC emit a zero-fill loop instead of stores.
    nw4r::math::_VEC2 vecs[9] = {
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668654, lbl_eu_80668654},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
    };
    nw4r::lyt::Pane* pane =
        field_0x00->GetRootPane()->FindPaneByName(tmp.w[field_0x20], 1);
    nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);
    pane = field_0x00->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0xA6, 1);
    pos.x *= pane->GetScale().x;
    CBaseCur::SetPaneTranslate(field_0x08->GetRootPane(), &pos);
    field_0x08->GetRootPane()->SetScale(static_cast<const nw4r::math::VEC2&>(vecs[field_0x20]));
}

// Run the layout-out animation; when the busy flag (0x23) is clear, drive
// both sub-panels via SetAnimationEnable then bump the 0x24 state.
// Layout-in driver twin of SArts3042C::runLayoutIn's shape (0x08/0x0C/0x10 fields).
void SArts3042C::runLayoutOut() {
    float duration = 1.0f;
    advanceAnimTransform(field_0x0C, duration);
    if (field_0x23 == 0) {
        field_0x08->SetAnimationEnable(field_0x0C, 0);
        field_0x08->SetAnimationEnable(field_0x10, 1);
        field_0x10->SetFrame(0.0f);
        field_0x24 = 1;
    }
}

// Twin driver: run the AnimTransform at 0x10; when the frame check reports
// the animation finished, drive both sub-panes (SetAnimationEnable), reset the
// 0x0C float, show the panes, and bump the 0x23/0x24 state.
void SArts3042C::runLayoutIn() {
    float duration = 1.0f;
    if (advanceAnimTransform(field_0x10, duration) != 0) {
        field_0x08->SetAnimationEnable(field_0x10, 0);
        field_0x08->SetAnimationEnable(field_0x0C, 1);
        field_0x0C->SetFrame(0.0f);
        setPaneVisible(field_0x08->GetRootPane(), 0);
        setPaneVisible(field_0x14->GetRootPane(), 1);
        field_0x24 = 2;
        field_0x23 = 1;
    }
}

// Same driver as SArts3042C::runLayoutOut but for the offset-0x14 sub-object; the
// 0x24 state is bumped to 3 instead of 1.
void SArts3042C::runTwinLayoutOut() {
    float duration = 1.0f;
    advanceAnimTransform(field_0x18, duration);
    if (field_0x23 == 0) {
        field_0x14->SetAnimationEnable(field_0x18, 0);
        field_0x14->SetAnimationEnable(field_0x1C, 1);
        field_0x1C->SetFrame(0.0f);
        field_0x24 = 3;
    }
}

// Layout-out completion driver for the mSubObj148+0x2C twin: run the
// AnimTransform at 0x1C; when finished, drive both panes via the 0x14
// layout's SetAnimationEnable, reset the 0x18 frame, show/hide via the 0x08/0x14 pane
// pointees, and mark state 0x24=0 / busy 0x23=1.
void SArts3042C::runTwinLayoutIn() {
    float duration = 1.0f;
    if (advanceAnimTransform(field_0x1C, duration) != 0) {
        field_0x14->SetAnimationEnable(field_0x1C, 0);
        field_0x14->SetAnimationEnable(field_0x18, 1);
        field_0x18->SetFrame(0.0f);
        setPaneVisible(field_0x08->GetRootPane(), 1);
        setPaneVisible(field_0x14->GetRootPane(), 0);
        field_0x24 = 0;
        field_0x23 = 1;
    }
}

static const SArts316F8Block sArtsBusyPaneNamePtrs = {
    "pic_arts01", "pic_arts02", "pic_arts03", "pic_arts04", "pic_arts00",
    "pic_arts05", "pic_arts06", "pic_arts07", "pic_arts08",
};
void SArts3042C::refreshBusyCursor() {
    SArts316F8Block tmp;
    tmp = sArtsBusyPaneNamePtrs;
    // Retail lays 9 fully-initialized entries (entry 4 is the 654 pair);
    // a short list makes MWCC emit a zero-fill loop instead of stores.
    nw4r::math::_VEC2 vecs[9] = {
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668654, lbl_eu_80668654},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
    };
    nw4r::lyt::Pane* pane =
        field_0x00->GetRootPane()->FindPaneByName(tmp.w[field_0x21], 1);
    nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);
    pane = field_0x00->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0xA6, 1);
    pos.x *= pane->GetScale().x;
    CBaseCur::SetPaneTranslate(field_0x14->GetRootPane(), &pos);
    field_0x14->GetRootPane()->SetScale(static_cast<const nw4r::math::VEC2&>(vecs[field_0x21]));
}

SArts319AC::SArts319AC(nw4r::lyt::Layout* a, nw4r::lyt::ArcResourceAccessor* b, CScrollBar* c) {
    field_0x00 = a;
    field_0x04 = b;
    field_0x08 = 0;
    field_0x0C = 0;
    field_0x10 = 0;
    field_0x14 = 0;
    field_0x18 = 0;
    field_0x1C = 0;
    field_0x20 = 0;
    field_0x21 = 0;
    field_0x22 = 0;
    field_0x23 = 1;
    field_0x24 = 0;
    field_0x25 = 2;
    field_0x26 = 0;
    field_0x28 = c;
    field_0x12C = 0;
    field_0x12D = 0;
    field_0x12E = 1;
}

SArts319AC::~SArts319AC() {}

// Layout-pair init twin of SArts3042C::load with different label strings
// (+0x202/+0x210): after parking both panes, reset the pane translate of
// each layout's root pane scale, then refresh the
// cursor drivers (SArts319AC::refreshCursor).
void SArts319AC::load() {
    buildLayout(&field_0x08, field_0x04,
                  lbl_eu_8050AC70 + 0x109);
    bindLayoutAnimTransform(field_0x08, &field_0x0C,
                  field_0x04, lbl_eu_8050AC70 + 0x122);
    bindLayoutAnimTransform(field_0x08, &field_0x10,
                  field_0x04, lbl_eu_8050AC70 + 0x140);
    field_0x08->SetAnimationEnable(field_0x10, 0);
    field_0x08->SetAnimationEnable(field_0x0C, 1);
    field_0x08->Animate(0);
    setPaneVisible(field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x202, 1), 0);
    setPaneVisible(field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x210, 1), 0);
    nw4r::math::VEC2 v1(lbl_eu_80668658, lbl_eu_80668658);
    field_0x08->GetRootPane()->SetScale(v1);
    buildLayout(&field_0x14, field_0x04,
                  lbl_eu_8050AC70 + 0x178);
    bindLayoutAnimTransform(field_0x14, &field_0x18,
                  field_0x04, lbl_eu_8050AC70 + 0x190);
    bindLayoutAnimTransform(field_0x14, &field_0x1C,
                  field_0x04, lbl_eu_8050AC70 + 0x1AD);
    field_0x14->SetAnimationEnable(field_0x1C, 0);
    field_0x14->SetAnimationEnable(field_0x18, 1);
    field_0x14->Animate(0);
    setPaneVisible(field_0x14->GetRootPane(), 0);
    nw4r::math::VEC2 v2(lbl_eu_80668658, lbl_eu_80668658);
    field_0x14->GetRootPane()->SetScale(v2);
    refreshCursor();
}

// Delete both layouts (virtual Layout dtor, vtable +0x08), then null each
// field (delete's own null test is retail's redundant null-check branch).
void SArts319AC::release() {
    if (field_0x08 != 0) {
        delete field_0x08;
        field_0x08 = 0;
    }
    if (field_0x14 != 0) {
        delete field_0x14;
        field_0x14 = 0;
    }
}

// State-machine advance for the +0x2C twin of SArts3042C::advancePhases: while enabled
// (0x22), run the current phase handler selected by 0x24 (layout-in/out pair,
// SArts319AC::runLayoutOut/SArts319AC::runLayoutIn), then the secondary one selected by 0x25
// (SArts319AC::runTwinLayoutOut/SArts319AC::runTwinLayoutIn), and finally reset both +0x38 pointees via
// their vtable slot (arg 0).
void SArts319AC::advancePhases() {
    if (field_0x22 != 0) {
        switch (field_0x24) {
            case 0: runLayoutOut(); break;
            case 1: runLayoutIn(); break;
        }
        switch (field_0x25) {
            case 2: runTwinLayoutOut(); break;
            case 3: runTwinLayoutIn(); break;
        }
        field_0x08->Animate(0);
        field_0x14->Animate(0);
    }
}

// Draw both layouts when the box is enabled (0x22) and the arts table is
// visible (0x12E).
void SArts319AC::draw(nw4r::lyt::DrawInfo* info) {
    if (field_0x22 != 0 && field_0x12E != 0) {
        drawLayout(field_0x08, info, 0, 1);
        drawLayout(field_0x14, info, 0, 1);
    }
}

// Scroll the arts-table cursor up one entry: decrement the 0x20 row cursor,
// and when it wraps past 0 borrow into the 0x21 page offset. When both wrap,
// jump to the previous 5-row page (0x20 = 4, 0x21 = count-5) or, for counts
// below 5, park the cursor with a saturating 0x20 = count-1. Then refresh the
// scrollbar and both cursor drivers.
// The unit is -O4,s: the saturating decrement lowers to addic/subfe.
void SArts319AC::scrollUp() {
    // Assignment-in-condition: MWCC keeps the stored value in-register and
    // re-truncates it to u8 for the sign test (clrlwi/extsb idiom).
    if ((s8)(u8)(field_0x20 = field_0x20 - 1) < 0) {
        field_0x20 = 0;
        if ((s8)(u8)(field_0x21 = field_0x21 - 1) < 0) {
            u8 c = field_0x12C;
            if (c > 5) {
                field_0x20 = 4;
                field_0x21 = c - 5;
            } else {
                field_0x21 = 0;
                // Saturating decrement; size-opt lowers to addic/subfe/andc.
                field_0x21 = 0;
                // Saturating decrement; size-opt lowers to the addic/subfe mask.
                field_0x20 = c == 0 ? 0 : c - 1;
            }
        }
    }
    // Args evaluated right-to-left: cursor byte first, scrollbar second.
    field_0x28->PlaceThumb(field_0x21);
    refreshCursor();
    renderRows();
}

void SArts319AC::scrollDown() {
    u8 count = field_0x12C;
    if (count >= 5) {
        // Row cursor forward; on overflow park at row 4 and step the page
        // offset, resetting both when the page runs past count-5.
        u8 a = field_0x20 + 1;
        field_0x20 = a;
        if ((s8)a >= 5) {
            field_0x20 = 4;
            u8 b = field_0x21;
            // Double use of b: MWCC CSEs to one increment while keeping the
            // old value in its own register (retail r4 old / r5 sum).
            field_0x21 = b + 1;
            if ((s8)(u8)(b + 1) > (s32)(count - 5)) {
                field_0x20 = 0;
                field_0x21 = 0;
            }
        }
    } else {
        u8 a = field_0x20 + 1;
        field_0x20 = a;
        if ((s8)a >= (s32)count) {
            field_0x20 = 0;
            field_0x21 = 0;
        }
    }
    // Named in retail evaluation order: cursor byte first (lands in the
    // arg-2 register), scrollbar pointer second.
    u16 c = field_0x21;
    CScrollBar* sb = field_0x28;
    sb->PlaceThumb(c);
    refreshCursor();
    renderRows();
}

// Scroll the arts-table cursor up one 5-row page: when the 0x12C count is
// below 5 the cursor is cleared entirely; otherwise step 0x21 back by 5 and
// wrap a negative offset into the previous page via 0x20. Then refresh the
// scrollbar and both cursor drivers.
void SArts319AC::pageUp() {
    if (field_0x12C >= 5) {
        u8 a = field_0x21 - 5;
        field_0x21 = a;
        if ((s8)a < 0) {
            u8 t = a + 4;
            field_0x20 = t;
            field_0x21 = 0;
            if ((s8)field_0x20 < 0) {
                field_0x20 = 0;
            }
        }
    } else {
        field_0x20 = 0;
        field_0x21 = 0;
    }
    // Named in retail evaluation order: cursor byte first (lands in the
    // arg-2 register), scrollbar pointer second.
    u16 c = field_0x21;
    CScrollBar* sb = field_0x28;
    sb->PlaceThumb(c);
    refreshCursor();
    renderRows();
}

// Scroll the arts-table cursor down one 5-row page: when the 0x12C count is
// at least 5, step the 0x21 page offset forward by 5 and wrap any overshoot
// back into the 0x20 row cursor (clamped at 4); otherwise the cursor is
// simply cleared. Then refresh the scrollbar and both cursor drivers.
void SArts319AC::pageDown() {
    u8 c = field_0x12C;
    if (c >= 5) {
        u8 a = field_0x21 + 5;
        field_0x21 = a;
        if ((s8)a > (s32)(c - 5)) {
            u8 t = (u8)(a - (c - 5));
            field_0x20 = t;
            field_0x21 = (u8)(c - 5);
            if ((s8)t >= 5) field_0x20 = 4;
        }
    } else {
        field_0x20 = c - 1;
        field_0x21 = 0;
        if ((s8)(u8)(c - 1) < 0) field_0x20 = 0;
    }
    // Sibling 80231F60: cursor byte first so the (s8) load births in r4.
    s8 page = field_0x21;
    CScrollBar* sb = field_0x28;
    sb->PlaceThumb((u16)page);
    refreshCursor();
    renderRows();
}

// Rebuild the arts table for a character: clear the cursor and row count,
// fetch the character's arts-availability list (copied per-character block),
// then for each available art append a 16-byte row to the 0x2C table with
// its id/name/flag fields, finally refreshing the scrollbar and cursors.
void SArts319AC::fill(u8 arg) {
    field_0x20 = 0;
    field_0x21 = 0;
    field_0x26 = arg;
    field_0x12C = 0;
    cf::CtrlObjectParamEntry* root = CtrlObjectParam_GetCharEntry(arg);
    cf::CtrlObjectParamArtsRow* elems = root->artsRows;
    SArts320C0Block tmp;
    tmp = lbl_eu_8050ABFC;
    u32 charIdx = root->getCurrentRowKey();
    SArts320C0Entry* p = (SArts320C0Entry*)&tmp + arg;
    // Demo/default override: first character gets a fixed starting art.
    if (sArtsDemoModeFlag[0] == 0 && arg == 1) {
        p->id = 3;
    }
    for (u8 i = 0; i < p->count; i++) {
        u8 artId = BdatGetU8ByTableKey(lbl_eu_8050AC70 + 0x1C8, lbl_eu_8050AC70 + 0x1FE,
                                  p->id + i);
        if (ResTbox_IsCellBitSet(elems, charIdx, artId) == 0) {
            continue;
        }
        cf::CtrlObjectParamArtsState st = elems[charIdx].arts[(u8)artId];
        if (st.mLevel == 0) {
            continue;
        }
        u8 n = field_0x12C++;
        SArts32C78Row* row = &mRows[n];
        row->field_0x00 = p->id + i;
        row->field_0x01 = artId;
        row->field_0x02 = st.mLevel;
        row->field_0x04 = BdatGetU16ByTableKey(lbl_eu_8050AC70 + 0x1C8, lbl_eu_8050AC70 + 0x1D0,
                                       p->id + i);
        row->field_0x06 = BdatGetU16ByTableKey(lbl_eu_8050AC70 + 0x1C8, lbl_eu_8050AC70 + 0x1D5,
                                       p->id + i);
        row->field_0x0C =
            BdatTouchStringCell(lbl_eu_8050AC70 + 0x1C8, lbl_eu_8050AC70 + 0x5B,
                               p->id + i);
        const u32 lo = st.mFlags;
        row->field_0x08 = ((lo & 0x80) >> 7) != 0;
        row->field_0x09 = ((lo & 0x40) >> 6) != 0;
    }
    field_0x28->UpdateThumb(5, field_0x12C);
    field_0x28->PlaceThumb((u16)field_0x21);
    renderRows();
    refreshCursor();
}

u8 SArts319AC::getSelectedId() {
    if (field_0x12C != 0) {
        return mRows[field_0x21 + field_0x20].field_0x00;
    }
    return 0;
}

u8 SArts319AC::getRowValue(int key) {
    u8 count = field_0x12C;
    if (count == 0) return 0;
    if (key == -1) {
        return mRows[(int)field_0x21 + (int)field_0x20].field_0x02;
    }
    for (u8 i = 0; i < count; i++) {
        if ((int)mRows[i].field_0x00 == key) {
            return mRows[i].field_0x02;
        }
    }
    return 0;
}

// Arts-table percent query: for the current cursor row (key == -1) or the
// row whose id byte matches key, compute a percentage from the row's value
// byte (BdatGetU16ByTableKey string-table lookup, +1) times the arts count byte
// (BdatGetU8ByTableKey lookup keyed by the buffer formatted from the row's
// second byte), divided by 100 when positive.
u16 SArts319AC::getRowPct(int key) {
    u8 count = field_0x12C;
    u16 result = 0;
    if (count != 0) {
        if (key == -1) {
            char buf[0x20];
            SArts32C78Row* row = &mRows[(int)field_0x21 + (int)field_0x20];
            u16 v = BdatGetU16ByTableKey(lbl_eu_8050AC70 + 0x21E, lbl_eu_8050AC70 + 0x22D, row->field_0x02 + 1);
            sprintf(buf, lbl_eu_8050AC70 + 0x233, row->field_0x01);
            u8 raw = BdatGetU8ByTableKey(lbl_eu_8050AC70 + 0x23C, buf, field_0x26);
            s32 prod = v * raw;
            if (prod > 0) prod /= 100;
            result = (u16)prod;
        } else {
            char buf[0x20];
            for (u8 i = 0; i < count; i++) {
                SArts32C78Row* row = &mRows[i];
                if (key == (int)row->field_0x00) {
                    u16 v = BdatGetU16ByTableKey(lbl_eu_8050AC70 + 0x21E, lbl_eu_8050AC70 + 0x22D, row->field_0x02 + 1);
                    sprintf(buf, lbl_eu_8050AC70 + 0x233, row->field_0x01);
                    u8 raw = BdatGetU8ByTableKey(lbl_eu_8050AC70 + 0x23C, buf, field_0x26);
                    s32 prod = v * raw;
                    if (prod > 0) prod /= 100;
                    result = (u16)prod;
                    break;
                }
            }
        }
    }
    return result;
}

// Arts-list usage-counter bump: pick a row (current cursor row when
// key == -1, else the first row whose id byte equals key), then ask the arts
// manager (vtable +0x27C) to recompute, increment the counter pair indexed
// by row->field_0x01 inside the current arts element, mirror the new count into
// row->field_0x02, and refresh the character data plus both list panes.
// The whole body is written out per arm (manager fetch included): retail
// duplicates it instead of hoisting a shared prelude/tail.
void SArts319AC::bumpUsage(int key) {
    if (key == -1) {
        // base declared ahead of root: MWCC hands out callee-saved regs to
        // pointer locals top-down, so this ordering yields root=r29/base=r30.
        cf::CtrlObjectParamArtsRow* base;
        cf::CtrlObjectParamEntry* root = CtrlObjectParam_GetCharEntry(field_0x26);
        root->mParam.CActorParam_getArtsSet();
        base = root->artsRows;
        u8 arts = (u8)root->getCurrentRowKey();
        SArts32C78Row* row = &mRows[(int)field_0x21 + (int)field_0x20];
        // Usage counters live as byte pairs inside the arts element block,
        // indexed by arts*0x49 + row-slot*2; low byte mirrors into the row.
        cf::CtrlObjectParamArtsState* state = &base[arts].arts[(u8)row->field_0x01];
        state->mLevel += 1;
        row->field_0x02 = state->mLevel;
        SysWinLog_ScanGrid(base);
        root->syncParamFromActor();
        renderRows();
        refreshCursor();
    } else {
        cf::CtrlObjectParamEntry* root;
        cf::CtrlObjectParamArtsRow* base;
        root = CtrlObjectParam_GetCharEntry(field_0x26);
        root->mParam.CActorParam_getArtsSet();
        base = root->artsRows;
        // Call first, truncate after reading count: retail emits the count
        // load ahead of the arts clrlwi.
        int raw = root->getCurrentRowKey();
        u8 count = field_0x12C;
        u8 arts = (u8)raw;
        SArts32C78Row* row = 0;
        for (u8 i = 0; i < count; i++) {
            SArts32C78Row* r = &mRows[i];
            if (key == (int)r->field_0x00) {
                row = r;
                break;
            }
        }
        cf::CtrlObjectParamArtsState* state = &base[arts].arts[(u8)row->field_0x01];
        state->mLevel += 1;
        row->field_0x02 = state->mLevel;
        SysWinLog_ScanGrid(base);
        root->syncParamFromActor();
        renderRows();
        refreshCursor();
    }
}

// Arts-table row availability check: for key -1 use the current cursor row
// ((0x21 + 0x20) << 4), else scan for the row whose id byte equals key.
// A row qualifies when its state byte (row->field_0x02) is 4 with a clear flag at
// row->field_0x08, or 7 with a clear flag at row->field_0x09.
int SArts319AC::isRowSelectable(int key) {
    if (key == -1) {
        SArts32C78Row* row = &mRows[(int)field_0x21 + (int)field_0x20];
        if (row->field_0x02 == 4) {
            if (row->field_0x08 == 0) return 1;
        } else if (row->field_0x02 == 7) {
            if (row->field_0x09 == 0) return 1;
        }
    } else {
        u8 count = field_0x12C;
        for (u8 i = 0; i < count; i++) {
            SArts32C78Row* row = &mRows[i];
            if (key == (int)row->field_0x00) {
                if (row->field_0x02 == 4) {
                    if (row->field_0x08 == 0) return 1;
                } else if (row->field_0x02 == 7) {
                    if (row->field_0x09 == 0) return 1;
                }
                break;
            }
        }
    }
    return 0;
}

int SArts319AC::isAtTop() {
    int r = 0;
    if (field_0x20 == 0 && field_0x21 == 0) {
        r = 1;
    }
    return r;
}

// -O4,s: the saturating decrement uses the subic/subfe carry idiom.
int SArts319AC::isAtBottom() {
    u8 count = field_0x12C;
    if (count > 5) {
        s32 r = 0;
        if (field_0x20 == 4 && (s8)field_0x21 == (s32)count - 5) {
            r = 1;
        }
        return r;
    }
    // Saturating decrement of the page cursor (count-1 clamped at 0).
    s32 r = 0;
    u8 last = count == 0 ? 0 : count - 1;
    if ((s8)field_0x20 == last && !(s8)field_0x21) {
        r = 1;
    }
    return r;
}

void SArts319AC::resetCursor() {
    field_0x20 = 0;
    field_0x21 = 0;
    field_0x28->PlaceThumb(0);
    refreshCursor();
    renderRows();
}

// Clamp the arts-table cursor: for counts above 5 the cursor sits at row 4
// with a 0x21 offset; otherwise 0x21 is cleared and 0x20 is the count
// saturated at 0. Then refresh the scrollbar and both cursor drivers.
void SArts319AC::clampCursor() {
    u8 count = field_0x12C;
    if (count > 5) {
        field_0x20 = 4;
        field_0x21 = count - 5;
    } else {
        field_0x20 = count == 0 ? 0 : count - 1;
        field_0x21 = 0;
    }
    s8 row = field_0x21;
    field_0x28->PlaceThumb(row);
    refreshCursor();
    renderRows();
}

// Toggle the 0x12D busy flag and drive both pointees: when clearing, the
// first pane is shown and the second hidden; when setting, the reverse.
void SArts319AC::toggleBusyPanes() {
    if (field_0x12D != 0) {
        field_0x12D = 0;
        setPaneVisible(field_0x08->GetRootPane(), 1);
        setPaneVisible(field_0x14->GetRootPane(), 0);
    } else {
        field_0x12D = 1;
        setPaneVisible(field_0x08->GetRootPane(), 0);
        setPaneVisible(field_0x14->GetRootPane(), 1);
    }
}

// Twin of SArts3042C::runLayoutOut (same 0x08/0x0C/0x10 driver layout).
void SArts319AC::runLayoutOut() {
    float duration = 1.0f;
    advanceAnimTransform(field_0x0C, duration);
    if (field_0x23 == 0) {
        field_0x08->SetAnimationEnable(field_0x0C, 0);
        field_0x08->SetAnimationEnable(field_0x10, 1);
        field_0x10->SetFrame(0.0f);
        field_0x24 = 1;
    }
}

// Twin of SArts3042C::runLayoutIn (identical object view): run the AnimTransform at
// 0x10; when finished, drive both panes via the 0x08 driver, reset the 0x0C
// float, show the 0x14 pane, and mark state 0x24=2 / busy 0x23=1.
void SArts319AC::runLayoutIn() {
    float duration = 1.0f;
    if (advanceAnimTransform(field_0x10, duration) != 0) {
        field_0x08->SetAnimationEnable(field_0x10, 0);
        field_0x08->SetAnimationEnable(field_0x0C, 1);
        field_0x0C->SetFrame(0.0f);
        setPaneVisible(field_0x08->GetRootPane(), 0);
        setPaneVisible(field_0x14->GetRootPane(), 1);
        field_0x24 = 2;
        field_0x23 = 1;
    }
}

// Twin of SArts3042C::runTwinLayoutOut (offset-0x14 driver layout, state bump to 3).
void SArts319AC::runTwinLayoutOut() {
    float duration = 1.0f;
    advanceAnimTransform(field_0x18, duration);
    if (field_0x23 == 0) {
        field_0x14->SetAnimationEnable(field_0x18, 0);
        field_0x14->SetAnimationEnable(field_0x1C, 1);
        field_0x1C->SetFrame(0.0f);
        field_0x24 = 3;
    }
}

// Twin of SArts3042C::runTwinLayoutIn (identical body, separate retail symbol).
void SArts319AC::runTwinLayoutIn() {
    float duration = 1.0f;
    if (advanceAnimTransform(field_0x1C, duration) != 0) {
        field_0x14->SetAnimationEnable(field_0x1C, 0);
        field_0x14->SetAnimationEnable(field_0x18, 1);
        field_0x18->SetFrame(0.0f);
        setPaneVisible(field_0x08->GetRootPane(), 1);
        setPaneVisible(field_0x14->GetRootPane(), 0);
        field_0x24 = 0;
        field_0x23 = 1;
    }
}

// Refresh the arts-table cursor: copy the 5-word label block from
// lbl_eu_8050AC4C, look up the pane for the current 0x20 cursor entry, scale
// its translate by the 0xA6 label pane's scale, then position both the
// 0x08/0x14 sub-panes onto it.
void SArts319AC::refreshCursor() {
    SArtsB88Block tmp;
    tmp = lbl_eu_8050AC4C;
    nw4r::lyt::Pane* pane =
        field_0x00->GetRootPane()->FindPaneByName(tmp.w[field_0x20], 1);
    nw4r::math::VEC3 pos = AccumPaneWorldPos(pane);
    pane = field_0x00->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0xA6, 1);
    pos.x *= pane->GetScale().x;
    CBaseCur::SetPaneTranslate(field_0x08->GetRootPane(), &pos);
    CBaseCur::SetPaneTranslate(field_0x14->GetRootPane(), &pos);
}

// Arts-list 5-row refresh (SArts319AC::renderRows). The /100 stays a literal divw
// under -O4,s (retail li r31,0x64; divw). For each visible row: bind the name/sub resources onto per-row
// panes, set the description text, locate which slot holds the row's art
// and re-show the slot pane, draw the level gauge percentage, then position
// three panes from the row's flags.
//
// Residual vs retail (structural 280): decomp frame is 0xF0 vs retail 0xC0
// (48B extra spill slots shift every sp-relative operand), self lands in
// r27 vs retail r25, and _savegpr/_restgpr start at r22 vs r21. Needs
// regalloc-level iteration with full asm visibility.
void SArts319AC::renderRows() {
    nw4r::lyt::Size pos;
    char buf[0x60];
    char* base = lbl_eu_8050AC70;

    for (int i = 0; i < 5; i++) {
        sprintf(buf, base + 0x24b, i + 9);
        nw4r::lyt::Pane* pane = field_0x00->GetRootPane()->FindPaneByName(buf, 1);
        if ((s8)field_0x21 + i >= (int)field_0x12C) {
            // Row past the end of the table: hide its label pane entirely.
            setPaneVisible(pane, 0);
            continue;
        }
        setPaneVisible(pane, 1);
        SArts32C78Row* row = &mRows[(s8)field_0x21 + i];

        char* name = MakeTplNameSysFile(row->field_0x04);
        TPLPalette* res = static_cast<TPLPalette*>(field_0x04->GetResource(0x74696D67, name, 0));
        if (res != NULL) {
            sprintf(buf, base + 0x257, i + 9);
            PaneSetTexPaletteByName(field_0x00, buf, res);
        }
        char* name2 = MakeTplNameSysFile(row->field_0x06);
        TPLPalette* res2 = static_cast<TPLPalette*>(field_0x04->GetResource(0x74696D67, name2, 0));
        if (res2 != NULL) {
            sprintf(buf, base + 0x264, i + 9);
            PaneSetTexPaletteByName(field_0x00, buf, res2);
        }

        sprintf(buf, base + 0x271, i + 9);
        LayoutSetTextBoxFmtValue(
            field_0x00, buf, row->field_0x0C, 0);

        sprintf(buf, base + 0x27e, i + 9);
        nw4r::lyt::Pane* pane2 = field_0x00->GetRootPane()->FindPaneByName(buf, 1);
        if (pane2 != NULL) {
            setPaneVisible(pane2, 0);
        }

        // Find which of the 8 slots currently holds this row's art; when
        // found, re-show the slot pane fetched above.
        cf::CArtsSet* recv =
            (CtrlObjectParam_GetCharEntry(field_0x26))->mParam.CActorParam_getArtsSet();
        for (int j = 0; j < 8; j++) {
            int flag = (sArtsDemoModeFlag[0] != 0 || field_0x26 != 1);
            int sel = (flag == 0);
            if (row->field_0x00 == recv->getArtsSlotRC(sel, j)) {
                if (pane2 != NULL) {
                    setPaneVisible(pane2, 1);
                }
                break;
            }
        }

        if (row->field_0x02 < 10) {
            u16 msgId = BdatGetU16ByTableKey(
                base + 0x21e, base + 0x22d,
                row->field_0x02 + 1);
            sprintf(buf, base + 0x233, msgId);
            s32 n = BdatGetU8ByTableKey(
                base + 0x23c, buf, field_0x26);
            s32 pct = (s32)(u16)msgId * (s32)(n & 0xff);
            if (pct > 0) {
                pct /= 100;
            }
            sprintf(buf, base + 0x28a, i + 9);
            setLayoutTextBoxNumber(
                field_0x00, buf, pct);
            char* txt = BdatTouchStringCell(
                base + 0x50, base + 0x5b, 0x18);
            sprintf(buf, base + 0x295, i + 9);
            LayoutSetTextBoxFmtValue(
                field_0x00, buf, txt, 0);
        } else {
            sprintf(buf, base + 0x28a, i + 9);
            char* big = BdatTouchStringCell(
                base + 0x50, base + 0x5b, 0x1e);
            LayoutSetTextBoxFmtValue(
                field_0x00, buf, big, 0);
            char* mid = BdatTouchStringCell(
                base + 0x50, base + 0x5b, 0x18);
            sprintf(buf, base + 0x295, i + 9);
            LayoutSetTextBoxFmtValue(
                field_0x00, buf, mid, 0);
        }

        // Position pass: read y from the first pane, derive x from the row
        // level via the sdata2 scale, write it back to two panes, then apply
        // the flag-selected offsets to a third.
        sprintf(buf, base + 0x2a0, i + 9);
        nw4r::lyt::Pane* p3 =
            field_0x00->GetRootPane()->FindPaneByName(buf, 1);
        pos.height = p3->GetSize().height;
        pos.width = (float)(
            (double)(row->field_0x02 - 1) * lbl_eu_8066865C + lbl_eu_8066865C);
        p3->SetSize(pos);
        sprintf(buf, base + 0x2ab, i + 9);
        nw4r::lyt::Pane* p4 =
            field_0x00->GetRootPane()->FindPaneByName(buf, 1);
        p4->SetSize(pos);
        pos.width = lbl_eu_80668660;
        if (row->field_0x08 != 0) {
            pos.width = lbl_eu_80668664;
        }
        if (row->field_0x09 != 0) {
            pos.width = lbl_eu_80668668;
        }
        nw4r::lyt::Pane* p5 =
            field_0x00->GetRootPane()->FindPaneByName(buf, 1);
        p5->SetSize(pos);
    }
}

// CArtsList constructor (retail symbol __ct__CArtsList). Stores the retail
// vtable and builds the sub-objects, then rebuilds the three widget bodies
// from stack temporaries:
//
//   - CScrollBar(4) is assigned to mScrollBar; its implicit copy operator
//     starts with the shared 16-byte memory-region assignment and then
//     copies each scalar field in declaration order (skipping the vptr).
//   - CArtsInfo still uses the raw temp-buffer body copy (its real class
//     header cannot be included from CMenuArtsSet.hpp yet).
//   - CSysWin(0) is assigned to mSysWinE8; again the implicit copy operator
//     reproduces the field-by-field body copy after the vtable.
//
// Each temporary is destroyed at the end of its scope, and the shared
// arts-mode byte table is primed last. MWCC gives the temporaries the
// retail stack slots (0x88/0x48/0x8) with this declaration order.
// (The member constructors in the initializer list install the vtables.)
CArtsList::CArtsList()
    : field_0x14(0), field_0x18(0), field_0x1C(0), field_0x20(0), field_0x24(0),
      field_0x28(0), field_0x2C(0), field_0x30(0), field_0x31(1), mScrollBar(0),
      mSubObj74(), mSysWinE8(0), mSubObj124(0, 0), mSubObj148(0, 0), mSubObj174(0, 0, 0),
      field_0x2A4(0), field_0x2A5(0), field_0x2A6(0) {
    // Rebuild the scroll bar from a temporary (re-inits the direction byte,
    // which the member ctor above set to 0). The implicit operator= copies
    // the body, starting with the shared memory-region operator=.
    this->mScrollBar = CScrollBar(4);
    // The temporary is destroyed at the end of the full-expression, after
    // the copy; retail emits the same dtor call with flags -1 here.

    // Rebuild the arts info from a temporary; the implicit operator= copies
    // the body (after the vtable), starting with the memory-region operator=.
    this->mSubObj74 = CArtsInfo();

    // Rebuild the system window from a temporary; the implicit operator=
    // copies the body (after the vtable) field-by-field.
    this->mSysWinE8 = CSysWin(0);
    // The arts-mode byte table is primed once, after all three rebuilds.

    sArtsDemoModeFlag[0] = 1;
}

// Retail dtor (stmw/lmw frame, -O4,s); the four member dtors
// (+0xE8 CSysWin, +0x74 CArtsInfo, +0x34 CScrollBar, +0x4 UnkClass_8045F564)
// are emitted by the auto-generated body now that the member classes declare
// their destructors.
CArtsList::~CArtsList() {}

void CArtsList::CArtsList_startLoad() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    field_0x14 = CDeviceFile::readFile(
        (u32)handle, lbl_eu_8050AC70 + 0x2ba, this, 0, 0);
    mScrollBar.loadLayoutArc();
    mSubObj74.LoadFiles();
    mSysWinE8.loadSystemArc();
}

void CArtsList::artsStepState() {
    if (field_0x28 != 0 && field_0x2C != 0) {
        switch (field_0x2C) {
            case 1: CMenuArtsSet_completeLayoutIn(); break;
            case 2: CMenuArtsSet_enterInteract(); break;
            case 4: CMenuArtsSet_completeLayoutOut(); break;
            case 5: CMenuArtsSet_finishCloseAnim(); break;
            case 6: CMenuArtsSet_returnFromInfo(); break;
        }
        field_0x1C->Animate(0);
        mScrollBar.UpdateDispatch();
        mSubObj74.UpdateAnims();
        (&mSysWinE8)->dispatchPhase();
        mSubObj124.advance();
        mSubObj148.advancePhases();
        mSubObj174.advancePhases();
    }
}

// Draw the arts-selection menu: when the menu is active (0x28) and a state
// machine is running (0x2C), draw the main layout, the draw object at 0x34,
// then - when the arts info and syswin are idle and the list cursor is not
// armed (0x139 clear) - mark the 0x170/0x2A2 flags. The 0x12C layout is
// drawn when the 0x139 cursor byte is set, followed by the 0x148/0x174
// box pair, the arts info, and the syswin.
void CArtsList::CMenuArtsSet_draw(nw4r::lyt::DrawInfo* info) {
    if (field_0x28 == 0) return;
    if (field_0x2C == 0) return;
    drawLayout(field_0x1C, info, 0, 1);
    mScrollBar.draw(info);
    u8 v = 0;
    if ((&mSysWinE8)->isOpened() == 0) {
        if (mSubObj124.field_0x15 == 0) {
            if (mSubObj74.IsStateGE6() == 0) {
                v = 1;
            }
        }
    }
    mSubObj148.field_0x28 = v;
    mSubObj174.field_0x12E = v;
    if (mSubObj124.field_0x15 != 0) {
        drawLayout(mSubObj124.field_0x08, info, 0, 1);
    }
    mSubObj148.draw(info);
    mSubObj174.draw(info);
    mSubObj74.Draw(info);
    (&mSysWinE8)->drawLayout(info);
}

// Teardown: release the file handle, reset the ready flag, drop the three
// sub-objects, delete the field_0x1C layout (delete's null test plus the
// outer guard give retail's double beq on one CR0 test, as in COption),
// release the arc accessor, and clean up the mem region / scroll bar /
// info / syswin sub-objects.
void CArtsList::CMenuArtsSet_teardown() {
    closeFileHandle(&field_0x14);
    field_0x28 = 0;
    mSubObj124.release();
    mSubObj148.release();
    mSubObj174.release();
    if (field_0x1C != 0) {
        delete field_0x1C;
        field_0x1C = 0;
    }
    releaseArcResourceAccessor(field_0x18);
    field_0x18 = 0;
    mMemRegion.deleteRegion();
    mScrollBar.Teardown();
    mSubObj74.Cleanup();
    (&mSysWinE8)->termLayout();
}

int CArtsList::CArtsList_isReady() {
    if (mScrollBar.isVisible() == 0) return 0;
    if (mSubObj74.GetFlag48() == 0) return 0;
    if ((&mSysWinE8)->isReady() != 0) {
        return field_0x30;
    }
    return 0;
}

int CArtsList::CMenuArtsSet_getReadyFlag() { return field_0x31; }

// True while the arts menu is busy: either the 0x2A1/0x16F flags are set,
// the CArtsInfo or CSysWin sub-object is active, or the raw 0x2A6 flag.
int CArtsList::CMenuArtsSet_isBusy() {
    if (mSubObj174.field_0x12D != 0) return 1;
    if (mSubObj148.field_0x27 != 0) return 1;
    if (mSubObj74.IsStateGE6() != 0) return 1;
    if (mSysWinE8.isOpened() != 0) return 1;
    return field_0x2A6;
}

int CArtsList::CMenuArtsSet_isWindowBusy() {
    if (mSubObj74.IsStateGE6() != 0) return 1;
    if ((&mSysWinE8)->isOpened() != 0) return 1;
    return field_0x2A6;
}

u32 CArtsList::CMenuArtsSet_isArtsInfoActive() { return mSubObj74.IsStateGE6(); }

void CArtsList::CMenuArtsSet_beginOpen() {
    if (field_0x2C != 0) return;
    if ((&mSysWinE8)->isOpened() != 0) return;
    field_0x2C = 1;
    field_0x31 = 0;
    mSubObj74.ReqState1();
    CMenuArtsSet_refreshArtsInfo();
}

void CArtsList::CMenuArtsSet_beginClose() {
    if (field_0x2C != 3) return;
    if ((&mSysWinE8)->isOpened() != 0) return;
    field_0x2C = 4;
    field_0x31 = 0;
    mSubObj148.setCursorVisible(0);
    mSubObj174.field_0x22 = 0;
    mSubObj174.refreshCursor();
    mSubObj74.ReqState4();
    playUISound(6);
}

// Arts-menu cursor-up handler (list-page twin of CMenuArtsSet_slotCursorUp, gated by
// the 0x2A1 busy flag and the CArtsInfo window instead of the 0x16B armed
// flag): when the arts-info window is running, step it backwards and play
// the cursor sound. Otherwise, when the list busy flag (0x16F) is set and
// the entry pane is visible, clear the 0x148 busy state and re-clamp the
// 0x174 list cursor; when the cursor is already at the top, re-arm the
// entry; otherwise page the list up. When 0x16F is clear, the 0x16A armed
// flag picks the same three-way step on the list cursor. Each step ends
// with the cursor sound (1).
void CArtsList::CMenuArtsSet_cursorUp() {
    if ((&mSysWinE8)->isOpened() != 0) return;
    if (mSubObj174.field_0x12D != 0) return;
    if (mSubObj74.IsStateGE6() != 0) {
        if (mSubObj74.GetFlag49() != 0) {
            mSubObj74.CursorPrev();
            playUISound(1);
        }
        return;
    }
    if (mSubObj74.IsStateGE6() != 0) return;
    if (mSubObj148.field_0x27 != 0) {
        if (isPaneVisible(mSubObj148.field_0x08->GetRootPane()) != 0) {
            mSubObj148.setCursorVisible(0);
            mSubObj174.clampCursor();
            mSubObj174.field_0x22 = 1;
            mSubObj174.refreshCursor();
            CMenuArtsSet_refreshArtsInfo();
        } else if (mSubObj174.isAtTop() != 0) {
            mSubObj174.field_0x22 = 0;
            mSubObj174.refreshCursor();
            mSubObj148.setCursorVisible(1);
            CMenuArtsSet_refreshArtsInfo();
        } else {
            mSubObj174.scrollUp();
            CMenuArtsSet_refreshArtsInfo();
        }
        playUISound(1);
        return;
    }
    if (mSubObj148.field_0x22 != 0) {
        mSubObj148.setCursorVisible(0);
        mSubObj174.clampCursor();
        mSubObj174.field_0x22 = 1;
        mSubObj174.refreshCursor();
        CMenuArtsSet_refreshArtsInfo();
    } else if (mSubObj174.isAtTop() != 0) {
        mSubObj174.field_0x22 = 0;
        mSubObj174.refreshCursor();
        mSubObj148.setCursorVisible(1);
        CMenuArtsSet_refreshArtsInfo();
    } else {
        mSubObj174.scrollUp();
        CMenuArtsSet_refreshArtsInfo();
    }
    playUISound(1);
}

// Arts-menu cursor-down handler: mirror of CMenuArtsSet_cursorUp, but the arts-info
// window is stepped forwards (CArtsInfo::CursorNext) and the list cursor is
// re-clamped with SArts319AC::resetCursor, checked against the page end with
// SArts319AC::isAtBottom, and paged with SArts319AC::scrollDown.
void CArtsList::CMenuArtsSet_cursorDown() {
    if ((&mSysWinE8)->isOpened() != 0) return;
    if (mSubObj174.field_0x12D != 0) return;
    if (mSubObj74.IsStateGE6() != 0) {
        if (mSubObj74.GetFlag49() != 0) {
            mSubObj74.CursorNext();
            playUISound(1);
        }
        return;
    }
    if (mSubObj74.IsStateGE6() != 0) return;
    if (mSubObj148.field_0x27 != 0) {
        if (isPaneVisible(mSubObj148.field_0x08->GetRootPane()) != 0) {
            mSubObj148.setCursorVisible(0);
            mSubObj174.resetCursor();
            mSubObj174.field_0x22 = 1;
            mSubObj174.refreshCursor();
            CMenuArtsSet_refreshArtsInfo();
        } else if (mSubObj174.isAtBottom() != 0) {
            mSubObj174.field_0x22 = 0;
            mSubObj174.refreshCursor();
            mSubObj148.setCursorVisible(1);
            CMenuArtsSet_refreshArtsInfo();
        } else {
            mSubObj174.scrollDown();
            CMenuArtsSet_refreshArtsInfo();
        }
        playUISound(1);
        return;
    }
    if (mSubObj148.field_0x22 != 0) {
        mSubObj148.setCursorVisible(0);
        mSubObj174.resetCursor();
        mSubObj174.field_0x22 = 1;
        mSubObj174.refreshCursor();
        CMenuArtsSet_refreshArtsInfo();
    } else if (mSubObj174.isAtBottom() != 0) {
        mSubObj174.field_0x22 = 0;
        mSubObj174.refreshCursor();
        mSubObj148.setCursorVisible(1);
        CMenuArtsSet_refreshArtsInfo();
    } else {
        mSubObj174.scrollDown();
        CMenuArtsSet_refreshArtsInfo();
    }
    playUISound(1);
}

// Cursor-up handler: when the arts info and syswin are idle and the list is
// armed (0x16B), step the arts cursor backwards via the 0x148 sub-object
// (SArts3042C::cursorUp) or, when the cursor is at the top (pane check) or the
// 0x16A flag is clear, page the list up (SArts319AC::pageUp). Plays the cursor
// sound after any move.
void CArtsList::CMenuArtsSet_slotCursorUp() {
    if (mSubObj74.IsStateGE6() != 0) return;
    if (mSubObj148.field_0x23 == 0) return;
    if ((&mSysWinE8)->isOpened() != 0) return;
    if (mSubObj148.field_0x27 != 0) {
        if (isPaneVisible(mSubObj148.field_0x08->GetRootPane()) != 0) {
            mSubObj148.cursorUp(mSubObj148.field_0x27);
            CMenuArtsSet_refreshArtsInfo();
        } else {
            mSubObj174.pageUp();
            CMenuArtsSet_refreshArtsInfo();
        }
    } else if (mSubObj148.field_0x22 != 0) {
        mSubObj148.cursorUp(mSubObj174.field_0x12D);
        CMenuArtsSet_refreshArtsInfo();
    } else {
        mSubObj174.pageUp();
        CMenuArtsSet_refreshArtsInfo();
    }
    playUISound(1);
}

// Cursor-down handler: mirror of CMenuArtsSet_slotCursorUp but stepping the arts cursor
// forwards (SArts3042C::cursorDown) and paging the list down (SArts319AC::pageDown).
void CArtsList::CMenuArtsSet_slotCursorDown() {
    if (mSubObj74.IsStateGE6() != 0) return;
    if (mSubObj148.field_0x23 == 0) return;
    if ((&mSysWinE8)->isOpened() != 0) return;
    if (mSubObj148.field_0x27 != 0) {
        if (isPaneVisible(mSubObj148.field_0x08->GetRootPane()) != 0) {
            mSubObj148.cursorDown(mSubObj148.field_0x27);
            CMenuArtsSet_refreshArtsInfo();
        } else {
            mSubObj174.pageDown();
            CMenuArtsSet_refreshArtsInfo();
        }
    } else if (mSubObj148.field_0x22 != 0) {
        mSubObj148.cursorDown(mSubObj174.field_0x12D);
        CMenuArtsSet_refreshArtsInfo();
    } else {
        mSubObj174.pageDown();
        CMenuArtsSet_refreshArtsInfo();
    }
    playUISound(1);
}

// Arts-menu idle/advance handler: dispatch on the sub-object busy states.
// While the syswin or arts-info window is armed, drive its progress;
// otherwise handle the list-cursor busy flags (0x2A1 / 0x16F) or the armed
// window state (0x2A6/0x16B), playing the advance sound (6) on each menu
// step. The sound is shared by the 0x16B body and the 0x2A6-clear path;
// the 0x16B-clear path exits without it (retail L_80235FA0 block).
void CArtsList::CMenuArtsSet_advanceIdle() {
    if ((&mSysWinE8)->isOpened() != 0) {
        if ((&mSysWinE8)->isActive() != 0) {
            (&mSysWinE8)->advancePhase3();
            field_0x2A6 = 0;
        }
        return;
    }
    if (mSubObj74.IsStateGE6() != 0) {
        if (mSubObj74.GetFlag49() != 0) {
            mSubObj74.ToStateA();
            field_0x2A6 = 0;
        }
        return;
    }
    if (mSubObj174.field_0x12D != 0) {
        mSubObj174.toggleBusyPanes();
        if (mSubObj174.field_0x22 != 0) {
            mSubObj174.field_0x22 = 0;
            mSubObj174.refreshCursor();
        }
        playUISound(6);
        return;
    }
    if (mSubObj148.field_0x27 != 0) {   // absolute 0x16F busy flag
        mSubObj148.toggleBusy();
        if (mSubObj174.field_0x22 != 0) {
            mSubObj148.setCursorVisible(0);
        }
        playUISound(6);
        return;
    }
    if (field_0x2A6 != 0) {
        if (mSubObj148.field_0x23 == 0) {   // absolute 0x16B armed flag
            return;   // 0x16B clear: no sound, exit
        }
        mSubObj148.showPrimary();
            mSubObj174.field_0x22 = 1;
            mSubObj174.refreshCursor();
            field_0x2A6 = 0;
            CMenuArtsSet_refreshArtsInfo();
    }
    playUISound(6);
}

// Arts-menu per-frame advance: dispatch on the help-window / arts-info /
// list busy states and the 0x16A/0x16F mode flags, arming help strings or
// stepping the 0x174 list as each state resolves. The final help-id dispatch
// is duplicated in retail (once for a valid selection key, once for key -1),
// so it is written out twice here instead of being shared.
void CArtsList::artsDriveMenu() {
    if (field_0x2C != 3) return;
    if ((&mSysWinE8)->isOpened() != 0) {
        if ((&mSysWinE8)->isActive() != 0) {
            (&mSysWinE8)->advancePhase3();
            field_0x2A6 = 0;
            playUISound(3);
        }
        return;
    }
    if (mSubObj74.IsStateGE6() != 0) {
        if (mSubObj74.GetFlag49() != 0) {
            if (mSubObj74.IsCursorZero() != 0) {
                if (mSubObj148.field_0x22 != 0) {
                    // Result of SArts319AC::getRowPct feeds SArtsSub8022::shiftProgress directly
                    // (zero-extended into the argument register, no temp).
                    mSubObj124.shiftProgress(mSubObj174.getRowPct(mSubObj148.getSelectedId()));
                    mSubObj174.bumpUsage(mSubObj148.getSelectedId());
                } else {
                    mSubObj124.shiftProgress(mSubObj174.getRowPct(-1));
                    mSubObj174.bumpUsage(-1);
                }
                playUISound(0x96);
                mSubObj74.ToStateC();
            } else {
                playUISound(6);
                mSubObj74.ToStateA();
            }
            field_0x2A6 = 0;
            field_0x31 = 0;
            field_0x2C = 6;
        }
        return;
    }
    if (mSubObj174.field_0x12D != 0) {
        if (mSubObj148.field_0x20 == 4) return;
        mSubObj174.toggleBusyPanes();
        mSubObj174.field_0x22 = 0;
        mSubObj174.refreshCursor();
        // u32 cursor: masked once on assignment, compared directly after.
        u32 cur = mSubObj174.getSelectedId();
        if (cur == (u8)mSubObj148.getSelectedId()) {
            playUISound(6);
            return;
        }
        mSubObj148.claimSlot(mSubObj174.getSelectedId());
        CMenuArtsSet_refreshArtsInfo();
        playUISound(0x15);
        return;
    }
    if (mSubObj148.field_0x27 != 0) {   // abs 0x16F busy flag
        if (mSubObj148.field_0x20 == 4) return;
        int matched = 0;
        u32 cur = mSubObj174.getSelectedId();
        if (cur == (u8)mSubObj148.getSelectedId() &&
            isPaneVisible(
                mSubObj148.field_0x14->GetRootPane()) == 0) {
            matched = 1;
        }
        if (matched == 0) {
            if (mSubObj174.field_0x22 != 0) {
                mSubObj148.claimSlot(mSubObj174.getSelectedId());
            } else {
                mSubObj148.claimSlot(-1);
            }
        }
        mSubObj148.toggleBusy();
        mSubObj174.field_0x22 = 0;
        mSubObj174.refreshCursor();
        if (matched == 0) {
            CMenuArtsSet_refreshArtsInfo();
            playUISound(0x15);
            return;
        }
        playUISound(6);
        return;
    }
    if (field_0x2A6 != 0) {
        if (mSubObj148.field_0x23 == 0) return;   // abs 0x16B armed flag
        mSubObj148.field_0x23 = 0;                // abs 0x16B
        mSubObj174.field_0x22 = 1;
        mSubObj174.refreshCursor();
        field_0x2A6 = 0;
        mSubObj148.claimSlot(mSubObj174.getSelectedId());
        CMenuArtsSet_refreshArtsInfo();
        playUISound(0x15);
        return;
    }
    if (mSubObj148.field_0x22 != 0) {
        // Signed-typed read: retail emits cmpi (not cmpli) for this check.
        if (mSubObj148.field_0x20 == 4) {
            CMenuArtsSet_confirmLockedArt();
            return;
        }
        u8 key = mSubObj148.getSelectedId();
        if (key == 0) return;
        if (mSubObj174.getRowValue(key) >= 10) {
            char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                       lbl_eu_8050AC70 + 0x5b, 0x35);
            (&mSysWinE8)->setKindContent(name, 0);
            (&mSysWinE8)->applyKind(1);
            (&mSysWinE8)->openPhase1();
        } else if (mSubObj174.isRowSelectable(key) != 0) {
            // Selectable entry: pick the help id from the learn-state table.
            u16 id;
            if (sArtsDemoModeFlag[0] == 0 &&
                mSubObj124.getId(mSubObj124.field_0x14) == 1) {
                id = 0x38;
            } else {
                id = 0x36;
                if (mSubObj174.getRowValue(key) == 7)
                    id = 0x37;
            }
            char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                       lbl_eu_8050AC70 + 0x5b, id);
            (&mSysWinE8)->setKindContent(name, 0);
            (&mSysWinE8)->applyKind(1);
            (&mSysWinE8)->openPhase1();
        } else {
            u16 pct = mSubObj174.getRowPct(key);
            // Retail computes the advance arm as the fall-through (>=).
            if ((u32)mSubObj124.getProgress() >=
                pct) {
                mSubObj74.OpenDetail6();
            } else {
                char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                           lbl_eu_8050AC70 + 0x5b, 0x34);
                (&mSysWinE8)->setKindContent(name, 0);
                (&mSysWinE8)->applyKind(1);
                (&mSysWinE8)->openPhase1();
            }
        }
        playUISound(3);
        return;
    }
    // Duplicated tail for key -1 (retail does not share this chain).
    if (mSubObj174.getRowValue(-1) >= 10) {
        char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                   lbl_eu_8050AC70 + 0x5b, 0x35);
        (&mSysWinE8)->setKindContent(name, 0);
        (&mSysWinE8)->applyKind(1);
        (&mSysWinE8)->openPhase1();
    } else if (mSubObj174.isRowSelectable(-1) != 0) {
        u16 id;
        if (sArtsDemoModeFlag[0] == 0 &&
            mSubObj124.getId(mSubObj124.field_0x14) == 1) {
            id = 0x38;
        } else {
            id = 0x36;
            if (mSubObj174.getRowValue(-1) == 7)
                id = 0x37;
        }
        char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                   lbl_eu_8050AC70 + 0x5b, id);
        (&mSysWinE8)->setKindContent(name, 0);
        (&mSysWinE8)->applyKind(1);
        (&mSysWinE8)->openPhase1();
    } else {
        u16 pct = mSubObj174.getRowPct(-1);
        if ((u32)mSubObj124.getProgress() >= pct) {
            mSubObj74.OpenDetail6();
        } else {
            char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                       lbl_eu_8050AC70 + 0x5b, 0x34);
            (&mSysWinE8)->setKindContent(name, 0);
            (&mSysWinE8)->applyKind(1);
            (&mSysWinE8)->openPhase1();
        }
    }
    playUISound(3);
}

// Arts-menu advance (page-down): when the menu is idle (0x2A6/0x2A1/0x16F
// clear, CArtsInfo inactive, state 3, 0x124 sub-object armed at 0x16), step
// the list cursor with SArtsSub8022::selectNext, drive both list sub-panels with the
// current entry, refresh the driver state, and play the advance sound.
void CArtsList::artsStepAhead() {
    if (field_0x2A6 != 0) return;
    if (mSubObj74.IsStateGE6() != 0) return;
    if (field_0x2C != 3) return;
    if (mSubObj124.field_0x16 == 0) return;
    if (mSubObj174.field_0x12D != 0) return;
    if (mSubObj148.field_0x27 != 0) return;
    mSubObj124.selectNext();
    u8 v = mSubObj124.getId(mSubObj124.field_0x14);
    mSubObj148.syncSlots(v);
    v = mSubObj124.getId(mSubObj124.field_0x14);
    mSubObj174.fill(v);
    CMenuArtsSet_refreshArtsInfo();
    playUISound(10);
}

// Twin of artsStepAhead but stepping the cursor with SArtsSub8022::selectPrev
// (backwards instead of forwards).
// Scroll-down input handler (cursor-back twin of artsStepAhead): guarded by
// the shared busy flags, then step the arts cursor back and refresh both
// list sub-panels with the entry under the new cursor.
void CArtsList::CMenuArtsSet_selectPrevChar() {
    if (field_0x2A6 != 0) return;
    if (mSubObj74.IsStateGE6() != 0) return;
    if (field_0x2C != 3) return;
    if (mSubObj124.field_0x16 == 0) return;
    if (mSubObj174.field_0x12D != 0) return;
    if (mSubObj148.field_0x27 != 0) return;
    mSubObj124.selectPrev();
    u8 v = mSubObj124.getId(mSubObj124.field_0x14);
    mSubObj148.syncSlots(v);
    v = mSubObj124.getId(mSubObj124.field_0x14);
    mSubObj174.fill(v);
    CMenuArtsSet_refreshArtsInfo();
    playUISound(10);
}

// Arts-list confirm: when the menu is idle and the current arts entry
// (index 0x138) is the locked arts id (1), arm the window if the arts
// manager reports the entry unavailable, else toggle the shared
// availability byte, refresh both list sub-panels with the entry, and play
// the confirm sound.
void CArtsList::CMenuArtsSet_confirmLockedArt() {
    if (field_0x2A6 != 0) return;
    if (mSubObj74.IsStateGE6() != 0) return;
    if (mSubObj174.field_0x12D != 0) return;
    if (mSubObj148.field_0x27 != 0) return;
    u8 v = mSubObj124.getId(mSubObj124.field_0x14);
    if (v != 1) return;
    if (CtrlObjectParam_GetCharEntry(1)->getCurrentRowKey() != 0) return;
    if (mSubObj148.isWindowEmpty() != 0) {
        CMenuArtsSet_armSysWin();
        return;
    }
    sArtsDemoModeFlag[0] = (sArtsDemoModeFlag[0] ^ 1) != 0;
    mSubObj148.syncSlots(v);
    mSubObj174.fill(v);
    CMenuArtsSet_refreshArtsInfo();
    playUISound(0xA);
}

// Scroll-up input handler: guarded by the shared busy flags plus the
// 0x168 mode / 0x16A flag pair, skip when the current entry is the locked
// arts id while the byte-table gate is clear, then play either the
// list-end sound or the move sound, reset the sub-list, and refresh.
void CArtsList::CMenuArtsSet_resetSubList() {
    if (field_0x2A6 != 0) return;
    if (mSubObj74.IsStateGE6() != 0) return;
    if (mSubObj148.field_0x22 == 0) return;           // abs 0x16A
    if (mSubObj148.field_0x20 == 4) return;           // abs 0x168 (signed cmp)
    if (mSubObj174.field_0x12D != 0) return;
    if (mSubObj148.field_0x27 != 0) return;
    u8 v = mSubObj124.getId(mSubObj124.field_0x14);
    // Byte-table probe: retail fuses tbl[0] into lbz @sda21(r0), r0 being the
    // dead index register left over from the (v == 1) test.
    if (v == 1 && sArtsDemoModeFlag[0] == 0) return;
    if (mSubObj148.getSelectedId() != 0) {
        playUISound(0x77);
    } else {
        playUISound(5);
    }
    mSubObj148.claimSlot(0);
    CMenuArtsSet_refreshArtsInfo();
}

void CArtsList::CMenuArtsSet_setArmedFlag(u8 val) { mSubObj124.field_0x15 = val; }

u32 CArtsList::CMenuArtsSet_isSlotWindowEmpty() { return mSubObj148.isWindowEmpty(); }

// Arm the CSysWin sub-object with a new label pair and mark the 0x2A6 flag.
// Guarded by the syswin/info busy checks; the string pair is built from the
// shared arts archive path base (lbl_eu_8050AC70).
void CArtsList::CMenuArtsSet_armSysWin() {
    if ((&mSysWinE8)->isOpened() != 0) return;
    if (mSubObj74.IsStateGE6() != 0) return;
    char* base = lbl_eu_8050AC70;
    char* name = BdatTouchStringCell(base + 0x50, base + 0x5b, 0x3c);
    (&mSysWinE8)->setKindContent(name, 0);
    (&mSysWinE8)->applyKind(1);
    (&mSysWinE8)->openPhase1();
    field_0x2A6 = 1;
}

// Arts-menu confirm handler: when the arts-info window is idle, branch on
// the 0x16A armed flag and the 0x2A1 busy flag. In the armed state, check
// whether the current list entry (SArts319AC::getSelectedId on the 0x174 list) matches
// the selected arts entry (SArts3042C::getSelectedId on the 0x148 sub-object) and the
// entry pane is hidden - if so, mark it matched and, when matched, re-arm
// via SArts3042C::toggleBusy + SArts3042C::claimSlot. When 0x16A is clear or 0x2A1 is set,
// toggle the 0x2A1 busy state through SArts319AC::toggleBusyPanes on the 0x174 list
// object and either re-arm (entries differ) or re-show the entry pane.
void CArtsList::CMenuArtsSet_confirmSelect() {
    u32 cur;
    int matched;
    if ((&mSysWinE8)->isOpened() != 0) return;
    if (mSubObj74.IsStateGE6() != 0) return;
    if (mSubObj148.field_0x22 != 0 && mSubObj174.field_0x12D == 0) {
        if (mSubObj148.field_0x20 == 4) return;
        if (mSubObj148.field_0x27 != 0) {
            matched = 0;
            cur = mSubObj174.getSelectedId();
            u8 r = mSubObj148.getSelectedId();
            if (r == cur) {
                if (isPaneVisible(mSubObj148.field_0x14->GetRootPane()) == 0) {
                    matched = 1;
                }
            }
            if (matched == 0) {
                if (mSubObj174.field_0x22 != 0) {
                    mSubObj148.claimSlot(mSubObj174.getSelectedId());
                } else {
                    mSubObj148.claimSlot(0xFFFFFFFF);
                }
            }
            mSubObj148.toggleBusy();
            mSubObj174.field_0x22 = 0;
            mSubObj174.refreshCursor();
            if (matched == 0) {
                CMenuArtsSet_refreshArtsInfo();
                playUISound(0x15);
            } else {
                playUISound(6);
            }
            return;
        }
        mSubObj148.toggleBusy();
        playUISound(2);
        return;
    }
    if (mSubObj174.field_0x12D != 0) {
        if (mSubObj148.field_0x20 == 4) return;
        mSubObj174.toggleBusyPanes();
        mSubObj174.field_0x22 = 0;
        mSubObj174.refreshCursor();
        cur = mSubObj174.getSelectedId();
        u8 r = mSubObj148.getSelectedId();
        if (r == cur) {
            playUISound(6);
            return;
        }
        mSubObj148.claimSlot(mSubObj174.getSelectedId());
        CMenuArtsSet_refreshArtsInfo();
        playUISound(0x15);
        return;
    }
    mSubObj174.toggleBusyPanes();
    mSubObj148.setCursorVisible(1);
    mSubObj148.clampFromEmpty();
    CMenuArtsSet_refreshArtsInfo();
    playUISound(2);
}

int CArtsList::CMenuArtsSet_isListBusy() {
    if (mSubObj148.field_0x27 != 0) {
        return 1;
    }
    return mSubObj174.field_0x12D;
}

int CArtsList::CMenuArtsSet_isLockedArtOpen() {
    if (mSubObj148.field_0x22 == 0) return 0;
    if ((int)(u8)mSubObj148.field_0x20 != 4) return 0;
    u8 v = mSubObj124.getId(mSubObj124.field_0x14);
    if (v != 1) return 0;
    return CtrlObjectParam_GetCharEntry(v)->getCurrentRowKey() == 0;
}

int CArtsList::CMenuArtsSet_isDemoLockedArt() {
    // Retail loads sArtsDemoModeFlag[0] (fused lbz @sda21(r0); the r0 there is
    // the dead index register, not the subscript - PPC d-forms cannot encode
    // SDA base + variable index). Equivalent since r==1 and tbl[1..7]==0.
    int ret = 0;
    u8 r = mSubObj124.getId(mSubObj124.field_0x14);
    if (r == 1 && sArtsDemoModeFlag[0] == 0) {
        ret = 1;
    }
    return ret;
}

// Arts-menu action-id query: returns the sound/action id for the current
// list state. The syswin / arts-info busy guards, the 0x139 armed flag, and
// the 0x16F/0x2A1 busy pair each short-circuit to a fixed id; otherwise the
// id depends on whether more than one arts entry is unlocked and on the
// 0x148 sub-object / 0x168 mode / 0x16A flag state.
u32 CArtsList::CMenuArtsSet_getHelpMode() {
    if ((&mSysWinE8)->isOpened() != 0) return 0;
    if (mSubObj74.IsStateGE6() != 0) return 0;
    if (mSubObj124.field_0x15 != 0) return 0x42;
    if (CMenuArtsSet_isListBusy() != 0) return 0x40;
    int more = code80135FDC_getByte_64077() > 1;
    if (mSubObj148.field_0x22 != 0) {          // abs 0x16A
        if (mSubObj148.getSelectedId() == 0) {
            u8 r = 0x49;
            if (more) r = 0x48;
            return r;
        }
        if ((int)(u8)mSubObj148.field_0x20 != 4) {  // abs 0x168
            if (CMenuArtsSet_isDemoLockedArt() != 0) {
                u8 r = 0x47;
                if (more) r = 0x46;
                return r;
            }
            u8 r = 0x41;
            if (more) r = 0x3F;
            return r;
        }
        if (CMenuArtsSet_isLockedArtOpen() != 0) {
            u8 r = 0x44;
            if (more) r = 0x43;
            return r;
        }
        u8 r = 0x00;
        if (more) r = 0x45;
        return r;
    }
    u8 r = 0x47;
    if (more) r = 0x46;
    return r;
}

// Confirm/advance handler: when idle and armed, run the layout-in animation
// driver at field_0x20 via the field_0x1C interface, mark state 2, refresh
// both list sub-panels with the current entry, scroll the bar in with the
// 3-float init vector, then kick the scrollbar tick.
void CArtsList::CMenuArtsSet_completeLayoutIn() {
    if (advanceAnimTransform(field_0x20, 1.0f) == 0) return;
    field_0x1C->SetAnimationEnable(field_0x20, 0);
    field_0x1C->SetAnimationEnable(field_0x24, 1);
    field_0x2C = 2;
    u8 v = mSubObj124.getId(mSubObj124.field_0x14);
    mSubObj174.fill(v);
    nw4r::math::VEC3 vec;
    vec.x = lbl_eu_80668678;
    vec.y = lbl_eu_8066867C;
    vec.z = 0.0f;
    mScrollBar.InitRootPane(&vec);
    mScrollBar.requestScrollIn();
}

void CArtsList::CMenuArtsSet_enterInteract() {
    if (advanceAnimTransform(field_0x24, 1.0f) != 0) {
        field_0x2C = 3;
        field_0x31 = 1;
        mSubObj148.setCursorVisible(1);
        CMenuArtsSet_refreshArtsInfo();
    }
}

// State-4 handler: when the layout-in animation has finished, drive both
// sub-panes via the field_0x1C interface, advance the state to 5, reset the
// 0x148 sub-object, and request the scroll bar scroll-out.
void CArtsList::CMenuArtsSet_completeLayoutOut() {
    float duration = 1.0f;
    if (AnimRewindFrame(field_0x24, duration) != 0) {
        field_0x1C->SetAnimationEnable(field_0x24, 0);
        field_0x1C->SetAnimationEnable(field_0x20, 1);
        field_0x2C = 5;
        mSubObj148.setCursorVisible(0);
        mScrollBar.requestScrollOut();
    }
}

void CArtsList::CMenuArtsSet_finishCloseAnim() {
    if (AnimRewindFrame(field_0x20, 1.0f) != 0) {
        field_0x31 = 1;
        field_0x2C = 0;
    }
}

void CArtsList::CMenuArtsSet_returnFromInfo() {
    if (mSubObj74.GetFlag49() != 0) {
        field_0x31 = 1;
        field_0x2C = 3;
        CMenuArtsSet_refreshArtsInfo();
    }
}

void CArtsList::CMenuArtsSet_markLayoutsReady() {
    if (field_0x1C != 0) {
        field_0x30 = 1;
        field_0x28 = 1;
    }
}

// Refresh the arts-info fields from the active source: pick the selected
// arts id via the 0x124 list cursor, then - depending on the 0x16A/0x16F/
// 0x196/0x2A6 mode flags - read the id/key/percent triple either from the
// 0x148 sub-object or the 0x174 arts table, and store all four into the
// CArtsInfo before refreshing its cursor driver.
void CArtsList::CMenuArtsSet_refreshArtsInfo() {
    u8 id = 0;   // arts-table row id / sub-object result
    u8 key = 0;  // key byte fed to SArts319AC::getRowValue/SArts319AC::getRowPct
    u16 pct = 0; // percent value from SArts319AC::getRowPct
    u8 sel = mSubObj124.getId(mSubObj124.field_0x14);
    if (mSubObj148.field_0x22 != 0) {
        if (mSubObj148.field_0x27 != 0) {
            if (mSubObj174.field_0x22 != 0) {
                id = mSubObj174.getSelectedId();
                key = mSubObj174.getRowValue(-1);
                pct = mSubObj174.getRowPct(-1);
            } else {
                id = mSubObj148.getSelectedId();
                key = mSubObj148.getAvailFlag();
            }
        } else if (field_0x2A6 != 0) {
            id = mSubObj174.getSelectedId();
            key = mSubObj174.getRowValue(-1);
            pct = mSubObj174.getRowPct(-1);
        } else {
            id = mSubObj148.getSelectedId();
            key = mSubObj174.getRowValue(id);
            pct = mSubObj174.getRowPct(id);
        }
    } else {
        id = mSubObj174.getSelectedId();
        key = mSubObj174.getRowValue(-1);
        pct = mSubObj174.getRowPct(-1);
    }
    mSubObj74.SetCharId(sel);
    mSubObj74.SetField55(id);
    mSubObj74.SetField56(key);
    mSubObj74.SetLevel58(pct);
    mSubObj74.RefreshIfReady();
    mSubObj174.renderRows();
}

// CArtsList::OnFileEvent (retail OnFileEvent__9CArtsListFP10CEventFile):
// file-load completion for the arts list. Resizes the mem region, attaches
// the loaded arc data to the accessor, binds the layout/anims, re-inits the
// three sub-objects (0x124 list, 0x148 layout pair, 0x174 arts table) from
// stack temps (declared largest-first so MWCC assigns the retail slots
// 0x60/0x38/0xC/0x8), then drops the file handle and frees the region guard.
bool CArtsList::OnFileEvent(CEventFile* pEventFile) {
    if (field_0x14 == pEventFile->mFileHandle) {
    mMemRegion.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x16000,
                            lbl_eu_8050AC70 + 0x2CF, 0);
    Class_8045F858 regionGuard(&mMemRegion);
    u8* fileData = field_0x14->mData;
    field_0x14->mData = 0;
    mtl::MemManager::setMemInitFlag(false);
    field_0x18 = CLibLayout::createArcResourceAccessor();
    field_0x18->Attach(fileData,
                       lbl_eu_8050AC70 + 0x2D9);
    buildLayout(&field_0x1C, field_0x18,
                  lbl_eu_8050AC70 + 0x2DD);
    bindLayoutAnimTransform(field_0x1C, &field_0x20, field_0x18,
                  lbl_eu_8050AC70 + 0x2F7);
    bindLayoutAnimTransform(field_0x1C, &field_0x24, field_0x18,
                  lbl_eu_8050AC70 + 0x314);
    nw4r::lyt::Pane* pane = field_0x1C->GetRootPane();
    nw4r::ut::Font* font =
        static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1))->getFont();
    ApplyFontToTxtPanes(pane, font);
    nw4r::ut::PackedFont* font9C = CUICfManager_getPackedFont9C();
    if (font9C != 0) {
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x6F, font9C);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x336, font9C);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x33F, font9C);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x348, font9C);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x351, font9C);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x35A, font9C);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x100, font9C);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x363, font9C);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x36C, font9C);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x375, font9C);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x37E, font9C);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x387, font9C);
    }
    field_0x1C->SetAnimationEnable(field_0x24, 0);
    field_0x1C->SetAnimationEnable(field_0x20, 1);
    field_0x1C->Animate(0);
    mSubObj124 = SArtsSub8022FA58Short(field_0x1C, field_0x18);
    mSubObj124.rebuildUI();
    mSubObj148 = SArts3042C(field_0x1C, field_0x18);
    mSubObj148.load();
    mSubObj148.syncSlots(mSubObj124.getId(mSubObj124.field_0x14));
    mSubObj174 = SArts319AC(field_0x1C, field_0x18, &mScrollBar);
    mSubObj174.load();
    CMenuArtsSet_markLayoutsReady();
    field_0x14 = 0;
    mMemRegion.validateHeap();
    return 1;
    }
    return 0;
}

