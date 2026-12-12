// kyoshin/menu/code_80231950 - the arts-set widget internals (CArtsList,
// SArts*-view helpers and their Arts*_ free functions).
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

// Unit-private imports (shared with code_80231950.cpp): see CMenuArtsSetImports.hpp.

// Pad state import: cf::CfGameManager::getCfPadData() comes from the
// harness_catalog include chain; CfPadData.hpp supplies the struct layout.
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"

// Struct view of the null pointer-to-member-function constant. Reading
// through named members keeps MWCC from emitting duplicate @l references.
struct PtmfNullWordsArts {
    u32 w0;
    u32 w1;
    u32 w2;
};


// C++-linkage draw helper (mangles to the retail symbol).

// Arts archive path string (accessed via sda21 small-data relocation).
extern char lbl_eu_8050AC70[];

// Sub-object ctors (retail unmangled C symbols). extern "C" keeps the
// definition symbol and call-site relocs on the retail name.
SArtsSub8022FA58Short::SArtsSub8022FA58Short(u32 a, u32 b) {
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
void artsRebuildUI(SArtsSub8022FA58* selfRaw) {
    SArtsFAD0* artsUI = (SArtsFAD0*)selfRaw;

    // Reset per-slot state for every active player slot.
    BuildSlotItemLists(1);
    for (u8 i = 0; i < code80135FDC_getByte_64077(); i++) {
        u8 v = GetCollectedFlagByte(i);
        if (v != 0) {
            CtrlObjectParam_SyncParamFromActorEx(CtrlObjectParam_GetCharEntry(v), 1);
        }
    }

    ArtsCharList_build(selfRaw);

    buildLayout(&artsUI->field_0x08, artsUI->field_0x04,
                  lbl_eu_8050AC70);
    char* base = lbl_eu_8050AC70;
    bindLayoutAnimTransform(artsUI->field_0x08, &artsUI->field_0x0C,
                  artsUI->field_0x04, base + 0x18);
    bindLayoutAnimTransform(artsUI->field_0x08, &artsUI->field_0x10,
                  artsUI->field_0x04, base + 0x35);
    artsUI->field_0x08->SetAnimationEnable(artsUI->field_0x10, 0);
    artsUI->field_0x08->SetAnimationEnable(artsUI->field_0x0C, 1);
    artsUI->field_0x08->Animate(0);

    // Title textbox: fixed-width name buffer, no formatting.
    char* name = BdatTouchStringCell(base + 0x50, base + 0x5b, 0x17);
    LayoutSetTextBoxFmtValue(artsUI->field_0x00, base + 0x60, name, 0);

    // Info textbox: formatted entry label via sprintf.
    char* label = BdatTouchStringCell(base + 0x50, base + 0x5b, 0x18);
    char buf[0x18];
    sprintf(buf, base + 0x6a, 0, label);
    LayoutSetTextBoxFmtValue(artsUI->field_0x00, base + 0x6f, label, 0);

    // Static caption textboxes on the main layout.
    setPaneVisible(artsUI->field_0x08->GetRootPane()->FindPaneByName(base + 0x78, 1), 0);
    setPaneVisible(artsUI->field_0x08->GetRootPane()->FindPaneByName(base + 0x7f, 1), 0);
    setPaneVisible(artsUI->field_0x08->GetRootPane()->FindPaneByName(base + 0x8f, 1), 0);

    // Cursor anchor: resolve both panes on the label layout and convert the
    // first pane's position into root-pane space; retail copies the result
    // temp into pos.
    nw4r::lyt::Pane* anchor =
        artsUI->field_0x00->GetRootPane()->FindPaneByName(base + 0x9f, 1);
    nw4r::lyt::Pane* rootPane =
        artsUI->field_0x00->GetRootPane()->FindPaneByName(base + 0xa6, 1);
    nw4r::math::VEC3 tmp;
    ScalePaneWorldPos(&tmp, anchor, rootPane, artsUI->field_0x00->GetRootPane());
    nw4r::math::VEC3 pos = tmp;
    CBaseCur::SetPaneTranslate(artsUI->field_0x08->GetRootPane(), &pos);

    // Single-player builds also refresh the two help captions.
    if (code80135FDC_getByte_64077() <= 1) {
        setPaneVisible(artsUI->field_0x00->GetRootPane()->FindPaneByName(base + 0xb5, 1), 0);
        setPaneVisible(artsUI->field_0x00->GetRootPane()->FindPaneByName(base + 0xc0, 1), 0);
    }

    ArtsCharList_refreshDisplay(selfRaw);
}

// Switch-case handlers used by ArtsLayoutPair_advance (same TU, defined below).
void ArtsLayoutPair_completeLayoutIn(SArts30070* pair);

void ArtsLayoutPair_release(SArts2FDF4* pair) {
    if (pair->field_0x8) {
        delete pair->field_0x8;
        pair->field_0x8 = 0;
    }
}

void ArtsLayoutPair_advance(SArts2FDF4* pair) {
    switch (pair->field_0x18) {
        case 0: ArtsLayoutPair_completeLayoutOut((SArts2FF74*)pair); break;
        case 1: ArtsLayoutPair_completeLayoutIn((SArts30070*)pair); break;
    }
    pair->field_0x8->Animate(0);
}


// AnimTransform frame-check helper (defined in COption.cpp / CArtsInfo.cpp).
// State-progression byte table (sdata, 8 bytes). Fixed-size decl: incomplete
// array types are not sdata-eligible and force lis/addi instead of sda21.
extern u8 sArtsDemoModeFlag[8];
// Switch-case handlers used by ArtsLayoutPair_advance (same TU, defined below).
void ArtsLayoutPair_completeLayoutIn(SArts30070* pair);

void ArtsCharList_selectNext(SArtsSub8022FA58* slotCursor) {
    slotCursor->field_0x16 = 0;
    slotCursor->field_0x17 = 1;
    u8 next = slotCursor->field_0x14 + 1;
    slotCursor->field_0x14 = next;
    if ((s8)next >= slotCursor->field_0x21) {
        slotCursor->field_0x14 = 0;
    }
    return ArtsCharList_refreshDisplay(slotCursor);
}

void artsGoPrevItem(SArtsSub8022FA58* slotCursor) {
    slotCursor->field_0x16 = 0;
    slotCursor->field_0x17 = 0;
    slotCursor->field_0x14--;
    if ((s8)slotCursor->field_0x14 < 0) {
        slotCursor->field_0x14 = (u8)(slotCursor->field_0x21 - 1);
    }
    return ArtsCharList_refreshDisplay(slotCursor);
}

// CActorParam_getSecondCurrency (vtable +0x200) on the +0x17C CActorParam.
int ArtsCharList_getProgress(SArtsSub8022FA58* slotCursor) {
    SArtsManagerRoot* root =
        (SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(ArtsCharList_getId(slotCursor, slotCursor->field_0x14));
    cf::CActorParam* obj = &root->mObj17C;
    return obj->CActorParam_getSecondCurrency();
}

void artsShiftProg(SArtsSub8022FA58* slotCursor, int arg2) {
    SArtsManagerRoot* root =
        (SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(ArtsCharList_getId(slotCursor, slotCursor->field_0x14));
    cf::CActorParam* obj = &root->mObj17C;
    s32 prev = obj->CActorParam_getSecondCurrency();
    obj->CActorParam_setSecondCurrency(prev - arg2);
    ArtsCharList_refreshDisplay(slotCursor);
}

// Layout-out completion handler (case-0 sibling of ArtsLayoutPair_advance's switch):
// run the AnimTransform at 0x0C; when the 0x16 flag is clear, drive both
// sub-panes via the 0x08 layout, reset the 0x10 frame, mark the 0x18 state,
// then show the 0x17-dependent window label found under the layout's root
// pane. (0x0C/0x10 roles are swapped vs the matched
// ArtsLayoutPair_completeLayoutIn twin.)
void ArtsLayoutPair_completeLayoutOut(SArts2FF74* pair) {
    float duration = 1.0f;
    advanceAnimTransform(pair->field_0x0C, duration);
    if (pair->field_0x16 == 0) {
        pair->field_0x08->SetAnimationEnable(pair->field_0x0C, 0);
        pair->field_0x08->SetAnimationEnable(pair->field_0x10, 1);
        pair->field_0x10->SetFrame(0.0f);
        pair->field_0x18 = 1;
        if (pair->field_0x17 != 0) {
            setPaneVisible(pair->field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x8F, 1), 1);
        } else {
            setPaneVisible(pair->field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x7F, 1), 1);
        }
    }
}

// Layout-in completion handler (case-1 sibling of ArtsLayoutPair_advance's switch):
// when the AnimTransform at 0x10 finishes, drive both sub-panes via the
// 0x08 driver, reset the 0x0C float, mark the 0x18/0x16 state, then load
// hide both window labels found under the layout's root pane.
void ArtsLayoutPair_completeLayoutIn(SArts30070* pair) {
    float duration = 1.0f;
    if (advanceAnimTransform(pair->field_0x10, duration) != 0) {
        pair->field_0x08->SetAnimationEnable(pair->field_0x10, 0);
        pair->field_0x08->SetAnimationEnable(pair->field_0x0C, 1);
        pair->field_0x0C->SetFrame(0.0f);
        pair->field_0x18 = 0;
        pair->field_0x16 = 1;
        setPaneVisible(pair->field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x7F, 1), 0);
        setPaneVisible(pair->field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x8F, 1), 0);
    }
}



// Build the arts-selection list: clear the cursor, then append each of the
// first `count` arts entries that pass the (v>8) / (v==4 && locked) filters.
void ArtsCharList_build(SArtsSub8022FA58* slotCursor) {
    slotCursor->field_0x21 = 0;
    u8 count = code80135FDC_getByte_64077();
    for (u8 i = 0; i < count; i++) {
        u8 v = GetCollectedFlagByte(i);
        if (v > 8) continue;
        if (v == 4 && CtrlObjectParam_GetCurrentRowKey(CtrlObjectParam_GetCharEntry(v)) != 0) continue;
        u8 idx = slotCursor->field_0x21;
        slotCursor->field_0x19[idx] = v;
        slotCursor->field_0x21 = idx + 1;
    }
}

u8 ArtsCharList_getId(SArtsSub8022FA58* slotCursor, u32 idx) {
    if (idx >= slotCursor->field_0x21) {
        return 0;
    }
    return slotCursor->field_0x19[idx];
}

// Refresh the arts-entry list display (three texture swaps + info window):
// resolve a message id for the current / previous / next list entry through
// the shared BDAT table, load the named 'timg' texture through the entry's
// arc accessor (the shared one for the prev/next arms), bind it to the label
// pane, then finally write the manager's progress value and the formatted
// name into the layout.
void ArtsCharList_refreshDisplay(SArtsSub8022FA58* list) {
    // Current entry: texture comes from the sub-object's own accessor.
    {
        u8 id = ArtsCharList_getId(list, list->field_0x14);
        char* tex =
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, lbl_eu_8050AC70 + 0xcb,
                                        id) &
                          0xFFFF);
        TPLPalette* res = (TPLPalette*)list->field_0x04
                        ->GetResource(0x74696D67u, tex, 0);
        if (res != 0) {
            PaneSetTexPaletteByName(list->field_0x00,
                          lbl_eu_8050AC70 + 0xd6, res);
        }
    }

    // Previous entry: wraps below 0 into the entry count (count-1). Texture
    // is fetched via the shared CLibLayout accessor.
    {
        s8 prev = list->field_0x14 - 1;
        if (prev < 0) {
            prev = list->field_0x21 - 1;
        }
        u8 id = ArtsCharList_getId(list, (u8)prev);
        char* tex =
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, lbl_eu_8050AC70 + 0xe1,
                                        id) &
                          0xFFFF);
        TPLPalette* res = (TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67u, tex, 0);
        if (res != 0) {
            PaneSetTexPaletteByName(list->field_0x00,
                          lbl_eu_8050AC70 + 0xea, res);
        }
    }

    // Next entry: wraps past the end back to entry 0.
    {
        s8 next = list->field_0x14 + 1;
        if ((s8)next >= list->field_0x21) {
            next = 0;
        }
        u8 id = ArtsCharList_getId(list, (u8)next);
        char* tex =
            MakeTplNameSysFile(BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, lbl_eu_8050AC70 + 0xe1,
                                        id) &
                          0xFFFF);
        TPLPalette* res = (TPLPalette*)CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67u, tex, 0);
        if (res != 0) {
            PaneSetTexPaletteByName(list->field_0x00,
                          lbl_eu_8050AC70 + 0xf5, res);
        }
    }

    // Info window: format the entry name and push the manager progress.
    u8 id = ArtsCharList_getId(list, list->field_0x14);
    SArtsManagerRoot* root = (SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(id);
    char* buf = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50, lbl_eu_8050AC70 + 0x5b,
                              0x18);
    setLayoutTextBoxNumber(
        list->field_0x00, lbl_eu_8050AC70 + 0x6f,
        root->mObj17C.CActorParam_getSecondCurrency());
    LayoutSetTextBoxFmtValue(list->field_0x00, lbl_eu_8050AC70 + 0x100,
                  buf, 0);
}

SArts3042C::SArts3042C(u32 a, u32 b) {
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

// Load the layout-pair object (twin of ArtsTableLayout_load): bind the 0x08/0x14
// layout drivers to the arc accessor, attach the four AnimTransforms, park
// both panes via SetAnimationEnable, reset via Animate, hide the two label
// panes (FindPaneByName) then refresh the cursor drivers (ArtsSlotCursor_refresh).
void ArtsLayoutPair_loadSlots(SArts304C4* layoutPair) {
    buildLayout(&layoutPair->field_0x08, layoutPair->field_0x04,
                  lbl_eu_8050AC70 + 0x109);
    bindLayoutAnimTransform(layoutPair->field_0x08, &layoutPair->field_0x0C,
                  layoutPair->field_0x04, lbl_eu_8050AC70 + 0x122);
    bindLayoutAnimTransform(layoutPair->field_0x08, &layoutPair->field_0x10,
                  layoutPair->field_0x04, lbl_eu_8050AC70 + 0x140);
    layoutPair->field_0x08->SetAnimationEnable(layoutPair->field_0x10, 0);
    layoutPair->field_0x08->SetAnimationEnable(layoutPair->field_0x0C, 1);
    layoutPair->field_0x08->Animate(0);
    setPaneVisible(layoutPair->field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x15C, 1), 0);
    setPaneVisible(layoutPair->field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x16A, 1), 0);
    buildLayout(&layoutPair->field_0x14, layoutPair->field_0x04,
                  lbl_eu_8050AC70 + 0x178);
    bindLayoutAnimTransform(layoutPair->field_0x14, &layoutPair->field_0x18,
                  layoutPair->field_0x04, lbl_eu_8050AC70 + 0x190);
    bindLayoutAnimTransform(layoutPair->field_0x14, &layoutPair->field_0x1C,
                  layoutPair->field_0x04, lbl_eu_8050AC70 + 0x1AD);
    layoutPair->field_0x14->SetAnimationEnable(layoutPair->field_0x1C, 0);
    layoutPair->field_0x14->SetAnimationEnable(layoutPair->field_0x18, 1);
    layoutPair->field_0x14->Animate(0);
    setPaneVisible(layoutPair->field_0x14->GetRootPane(), 0);
    ArtsSlotCursor_refresh((SArtsSub8022FA58*)layoutPair);
}

// Release helper for the mSubObj148 pair (called from CMenuArtsSet_teardown).
// `delete` on the virtual-dtor Layout adds its own null test, which MWCC
// merges with the outer guard into retail's one cmpwi + two beq.
void ArtsLayoutPair_releaseSlots(SArts3066C* layout) {
    if (layout->field_0x08 != 0) {
        delete layout->field_0x08;
        layout->field_0x08 = 0;
    }
    if (layout->field_0x14 != 0) {
        delete layout->field_0x14;
        layout->field_0x14 = 0;
    }
}

// State-machine advance for the 0x148 sub-object: while enabled (0x22), run
// the current phase handler selected by 0x24 (layout-in/out pair), then the
// secondary one selected by 0x25, and finally reset both +0x38 pointees via
// their vtable slot (arg 0).
// Phase handlers driven by ArtsLayoutPair_advancePhases (defined later in this TU; C-linkage
// retail names declared in the header).
void ArtsLayoutPair_advancePhases(SArts306F0* pair) {
    if (pair->field_0x22 != 0) {
        switch (pair->field_0x24) {
            case 0: ArtsLayout_runLayoutOut((SArts31480*)pair); break;
            case 1: ArtsLayout_runLayoutIn((SArts3150C*)pair); break;
        }
        switch (pair->field_0x25) {
            case 2: ArtsLayout_runTwinLayoutOut((SArts315BC*)pair); break;
            case 3: ArtsLayout_runTwinLayoutIn((SArts31648*)pair); break;
        }
        pair->field_0x08->Animate(0);
        pair->field_0x14->Animate(0);
    }
}

void ArtsDrawBox_draw(SArtsDrawBox* box, nw4r::lyt::DrawInfo* info) {
    if (box->field_0x22 != 0 && box->field_0x28 != 0) {
        drawLayout(box->mLayout08, info, 0, 1);
        drawLayout(box->mLayout14, info, 0, 1);
    }
}

void ArtsSubCursor_setVisible(SArtsSub8022FA58* slotCursor, bool val) {
    if (slotCursor->field_0x27 != 0) {
        setPaneVisible(slotCursor->field_0x08->GetRootPane(), val);
    } else {
        slotCursor->field_0x22 = val;
        return ArtsSlotCursor_refresh(slotCursor);
    }
}

// Cursor-store helpers used by CMenuArtsSet_slotCursorUp/CMenuArtsSet_slotCursorDown etc. C-linkage +
void ArtsSlotCursor_moveDown(SArtsSub8022FA58* slotCursor, int a) {
    slotCursor->field_0x20 = (s8)(slotCursor->field_0x20 + 1);
    if ((s8)slotCursor->field_0x20 >= 9) {
        slotCursor->field_0x20 = 0;
    }
    if (a != 0 && slotCursor->field_0x20 == 4) {
        slotCursor->field_0x20 = 5;
    }
    return ArtsSlotCursor_refresh(slotCursor);
}

void ArtsSlotCursor_moveUp(SArtsSub8022FA58* slotCursor, int a) {
    slotCursor->field_0x20 = (s8)(slotCursor->field_0x20 - 1);
    if ((s8)slotCursor->field_0x20 < 0) {
        slotCursor->field_0x20 = 8;
    }
    if (a != 0 && slotCursor->field_0x20 == 4) {
        slotCursor->field_0x20 = 3;
    }
    return ArtsSlotCursor_refresh(slotCursor);
}

// Arts-slot pane refresh (artsSyncSlots). Stores the character id, reloads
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
void artsSyncSlots(SArtsSub8022FA58* slotCursor, u8 v) {
    slotCursor->field_0x26 = v;
    // Reload the two 8-word label tables onto the stack (MWCC counted
    // word-copy loops): the AB88 table feeds PaneSetTexPaletteByName resource binds,
    // the AB08 table feeds the FindPaneByName calls.
    SArts308B0Block panes = sArtsPaneNamePtrs;
    SArts308B0Block names = sArtsIconNamePtrs;

    cf::CArtsSet* recv = ((SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(v))->mObj17C.CActorParam_getArtsSet();
    char* base = lbl_eu_8050AC70;

    u32 msg;
    for (u32 i = 0; i < 8; i++) {
        // Demo gate: only character 1 with the demo flag clear uses the
        // player-specific slot view.
        int flag = 0;
        if (sArtsDemoModeFlag[0] != 0 || slotCursor->field_0x26 != 1) {
            flag = 1;
        }
        int sel = (flag == 0);
        u32 id =
            BdatGetU16ByTableKey(base + 0x1C8, base + 0x1D0, recv->getArtsSlotRC(sel, i));
        if ((u16)id != 0) {
            char* name = MakeTplNameSysFile((u16)id);
            void* res =
                slotCursor->field_0x04->GetResource(0x74696D67, name, 0);
            if (res != NULL) {
                PaneSetTexPaletteByName(slotCursor->field_0x00,
                              (char*)names.w[i], (TPLPalette*)res);
                setPaneVisible(
                    slotCursor->field_0x00->GetRootPane()->FindPaneByName(
                        panes.w[i], 1),
                    1);
                // Second label (level/counter text): re-queries the slot
                // record and binds over the same pane.
                u32 id2 = BdatGetU16ByTableKey(base + 0x1C8, base + 0x1D5,
                                        recv->getArtsSlotRC(sel, i));
                if ((u16)id2 != 0) {
                    char* name2 = MakeTplNameSysFile((u16)id2);
                    void* res2 = slotCursor->field_0x04->GetResource(0x74696D67, name2, 0);
                    if (res2 != NULL) {
                        PaneSetTexPaletteByName(slotCursor->field_0x00,
                                      (char*)panes.w[i], (TPLPalette*)res2);
                    }
                }
            } else {
                setPaneVisible(
                    slotCursor->field_0x00->GetRootPane()->FindPaneByName(
                        panes.w[i], 1),
                    0);
            }
        } else {
            setPaneVisible(
                slotCursor->field_0x00->GetRootPane()->FindPaneByName(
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
            if (CtrlObjectParam_GetCurrentRowKey(CtrlObjectParam_GetCharEntry(1)) == 0) {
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
            SArtsCharData24* cd = (SArtsCharData24*)CtrlObjectParam_GetCharEntry(8);
            if (cd->field_0x24 == -1) {
                msg = 0x77;
                break;
            }
            SArtsEntryWord* e = CItem_kindPtr(8);
            if (e == NULL || e->field_0x00 == 0) {
                msg = 0x77;
                break;
            }
            u32 w = e->field_0x00;
            u32 tblEntry = *(u32*)((char*)&::cf::CfBdat::spItmEquipListFileData + w);
            u32 cat = (u16)BdatGetItemId(w >> 20);
            u32 k = BdatGetU8Direct((const void*)tblEntry, (char*)lbl_eu_8050AC70 + 0x1df,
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
            void* res =
                slotCursor->field_0x04->GetResource(0x74696D67, name, 0);
            if (res != NULL) {
                PaneSetTexPaletteByName(slotCursor->field_0x00,
                              (char*)lbl_eu_8050AC70 + 0x1e8, (TPLPalette*)res);
            }
        }
        u32 id2 = BdatGetU16ByTableKey(lbl_eu_8050AC70 + 0x1C8, lbl_eu_8050AC70 + 0x1D0,
                                msg);
        if ((u16)id2 != 0) {
            char* name2 = MakeTplNameSysFile((u16)id2);
            void* res =
                slotCursor->field_0x04->GetResource(0x74696D67, name2, 0);
            if (res != NULL) {
                PaneSetTexPaletteByName(slotCursor->field_0x00,
                              (char*)lbl_eu_8050AC70 + 0x1f3, (TPLPalette*)res);
            }
        }
    }
}

// Drive both pointees when the 0x23 state is set: reset 0x24, show the
// first pane, hide the second.
void ArtsBusyPane_showPrimary(SArts30D18* pane) {
    if (pane->field_0x23 != 0) {
        pane->field_0x24 = 0;
        setPaneVisible(pane->field_0x08->GetRootPane(), 1);
        setPaneVisible(pane->field_0x14->GetRootPane(), 0);
    }
}

// Shared tail of both artsClaimSlot arms
// inlines it into each arm): re-arm the arts list, then if the player object
// exists and its +0x3F28 id matches the sub-object's character byte, run its
// refresh virtual (vtable +0x32C) and re-apply the slot view.
#define ARTS_D74_TAIL(artsObj, root)                                              \
    do {                                                                       \
        CtrlObjectParam_SyncParamFromActorEx((root), 1);                                              \
        __ct__8009F8B8((root));                                                \
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);                        \
        if (player != 0) {                                                     \
            SArtsPlayerRefresh* pc =                                           \
                (SArtsPlayerRefresh*)getCfObjectPc__FPQ22cf12CfObjectMove(     \
                    player);                                                   \
            if (pc != 0 && pc->field_3F28 == (artsObj)->field_0x26) {             \
                pc->vf32C();                                                   \
            }                                                                  \
        }                                                                      \
        artsSyncSlots(artsObj, (artsObj)->field_0x26);                \
    } while (0)

// Arts-slot update: val == -1 clears the current cursor entries; otherwise
// the entry is claimed in the selected row (moving it out of any other slot
// holding a lower value first). Both arms resolve the manager themselves:
// the 8-byte data window starts at data[8] only when the demo gate is clear
// AND the character id is 1 (sel = !gate).
void artsClaimSlot(SArtsSub8022FA58* slotCursor,
                                                   s32 val) {
    // All locals declared at function scope: retail keeps every one of them in
    // a callee-saved home across both arms (stmw r25, frame 0x30).
    s32 v;
    SArtsManagerRoot* root;
    SArtsSubDElem* elems;
    SArtsSubDElem* e;
    u8 arts;
    int flag;
    u8 sel;
    int off;
    u8 c20;
    u8 c21;
    u8 cur;
    u8 curVal;
    u32 i;

    v = val;
    if (v == -1) {
        // Clear arm: clamp both cursors (4 -> none), then write each old row
        // value back into the cursor-0x20 slot (clearing both entries).
        root = (SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(slotCursor->field_0x26);
        elems = &root->mElemsE8[0];
        arts = (u8)CtrlObjectParam_GetCurrentRowKey(root);
        flag = (sArtsDemoModeFlag[0] != 0) || (slotCursor->field_0x26 != 1);
        c20 = slotCursor->field_0x20;
        sel = (flag == 0);
        if ((u32)c20 >= 4) {
            c20 -= 1;
        }
        c21 = slotCursor->field_0x21;
        if ((u32)c21 >= 4) {
            c21 -= 1;
        }
        off = sel * 8;
        e = &elems[arts];
        ArtsElem_setDataByte(elems, (&e->data[off])[c20], arts, sel, c20);
        ArtsElem_setDataByte(elems, (&e->data[off])[c21], arts, sel, c20);
        ARTS_D74_TAIL(slotCursor, root);
    } else {
        // Claim arm: pick the active cursor (busy flag selects 0x21 over
        // 0x20), clear the previous owner when it held a smaller value.
        root = (SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(slotCursor->field_0x26);
        elems = &root->mElemsE8[0];
        arts = (u8)CtrlObjectParam_GetCurrentRowKey(root);
        if (slotCursor->field_0x27 != 0) {
            cur = slotCursor->field_0x21;
        } else {
            cur = slotCursor->field_0x20;
        }
        if ((u32)cur >= 4) {
            cur -= 1;
        }
        flag = (sArtsDemoModeFlag[0] != 0) || (slotCursor->field_0x26 != 1);
        sel = (flag == 0);
        off = sel * 8;
        e = &elems[arts];
        curVal = (&e->data[off])[cur];
        // Retail gates the previous-owner scan on val > 0 (not on curVal).
        if (v > 0) {
            for (i = 0; i < 8; i++) {
                if (v == (&e->data[off])[i]) {
                    ArtsElem_setDataByte(elems, curVal, arts, sel, i);
                    break;
                }
            }
        }
        ArtsElem_setDataByte(elems, (u8)v, arts, sel, cur);
        ARTS_D74_TAIL(slotCursor, root);
    }
}

void ArtsElem_setDataByte(SArtsSubDElem* elem, u8 val, u32 idx, u32 sub, u32 off) {
    SArtsSubDElem* e = &elem[idx];
    u8* d = e->data + sub * 8;
    d[off] = val;
    e->field_0x30 = 1;
}

// Arts-list selected-entry query (retail C symbol). Refreshes the character
// manager, then branches on the 0x20 mode. Mode 4 (locked-entry state)
// dispatches on the 0x26 character id: id 0 returns 0, ids 2-7 map to fixed
// action ids, id 1 probes character 1's category, and id 8 resolves the
// current item entry through the BDAT text table. Other modes read the
// per-character state byte from the 0x49-byte arts element row (offset 8
// when the byte-table gate and the mode byte are both valid).
u8 artsReadSelId(SArtsSub8022FA58* slotCursor) {
    SArtsManagerRoot* root = (SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(slotCursor->field_0x26);
    root->mObj17C.CActorParam_getArtsSet();
    SArtsSubDElem* elems = &root->mElemsE8[0];
    u8 arts = (u8)CtrlObjectParam_GetCurrentRowKey(root);
    u8 result = 0;
    u8 mode = slotCursor->field_0x20;
    if ((s32)mode == 4) {
        switch (slotCursor->field_0x26) {
        case 1:
            // Branchy form: retail emits cmpwi/bne around two constant arms.
            if (CtrlObjectParam_GetCurrentRowKey(CtrlObjectParam_GetCharEntry(1)) == 0) {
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
            SArtsCharData24* rec = (SArtsCharData24*)CtrlObjectParam_GetCharEntry(8);
            if (rec->field_0x24 == -1) {
                result = 0x77;
                break;
            }
            SArtsEntryWord* entry = CItem_kindPtr(8);
            if (entry == 0 || entry->field_0x00 == 0) {
                result = 0x77;
                break;
            }
            // Item word top 12 bits -> category; BDAT row keyed by category.
            // tbl is loaded ahead of the category lookup (retail schedule).
            u32 tbl = (u32)::cf::CfBdat::spItmEquipListFileData;
            u16 cat = (u16)BdatGetItemId(entry->field_0x00 >> 20);
            u8 row = BdatGetU8Direct((const void*)tbl, lbl_eu_8050AC70 + 0x1df, cat);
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
        SArtsSubDElem* e = &elems[arts];
        // Same gate idiom as ArtsSlot_isWindowEmpty: phi-stored byte flag, re-booleaned
        // so the negate-multiply extract stays on the full 8-bit lane.
        u8 flag = 0;
        if (sArtsDemoModeFlag[0] != 0 || slotCursor->field_0x26 != 1) {
            flag = 1;
        }
        flag = (flag == 0);
        int off = flag * 8;
        return (&e->data[off])[idx];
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
u8 artsAvailFlag(SArtsSub8022FA58* slotCursor) {
    SArtsManagerRoot* root = (SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(slotCursor->field_0x26);
    root->mObj17C.CActorParam_getArtsSet();
    SArtsSubDElem* elems = &root->mElemsE8[0];
    u8 arts = (u8)CtrlObjectParam_GetCurrentRowKey(root);
    u8 result = 0;
    u8 idx = slotCursor->field_0x20;
    if ((s32)idx != 4) {
        if ((u32)idx >= 4) {
            idx -= 1;
        }
        // Constant [0]: MWCC fuses the sda21 displacement, leaving clamped
        // idx as the dead d-form base register.
        int flag = (sArtsDemoModeFlag[0] != 0) || (slotCursor->field_0x26 != 1);
        int off = (flag == 0) * 8;
        u8 v = elems[arts].data[off + idx];
        char* base = lbl_eu_8050AC70;
        u32 r = BdatGetU8ByTableKey(base + 0x1C8, base + 0x1FE, v);
        if (ResTbox_IsCellBitSet((u8*)elems, arts, (u8)r) != 0) {
            u16 w = *(const u16*)((u8*)&elems[arts] + ((u8)r << 1));
            result = *(const u8*)&w;
        }
    }
    return result;
}

// Arts-list availability check: ask the arts manager (vtable +0x27C) to
// recompute the list, then scan the 8-byte window at data[off..off+7] of the
// current arts element for all-zero state. The window starts at data[8] when
// the arts id is valid (byte-table entry 0 and mode byte 1), else at data[0].
// Returns 1 when all scanned bytes are zero.
u32 ArtsSlot_isWindowEmpty(SArtsSub8022FA58* slotCursor) {
    SArtsManagerRoot* root = (SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(slotCursor->field_0x26);
    root->mObj17C.CActorParam_getArtsSet();
    SArtsSubDElem* base = &root->mElemsE8[0];
    u8 arts = (u8)CtrlObjectParam_GetCurrentRowKey(root);
    u8 b = 0;
    if (sArtsDemoModeFlag[0] != 0 || slotCursor->field_0x26 != 1) {
        b = 1;
    }
    b = (b == 0);
    SArtsSubDElem* e = &base[arts];
    int off = b * 8;
    for (u8 i = 0; i < 8; i++) {
        if (e->data[off + i] != 0) return 0;
    }
    return 1;
}

// Toggle the 0x27 busy flag: while busy, clear it and park both panes
// (first visible, second hidden); otherwise set it, stash the old 0x20
// cursor into 0x21, and run the layout-out animation.
void ArtsBusyPane_toggle(SArts313E0* busyPane) {
    if (busyPane->field_0x27 != 0) {
        busyPane->field_0x27 = 0;
        setPaneVisible(busyPane->field_0x08->GetRootPane(), 1);
        setPaneVisible(busyPane->field_0x14->GetRootPane(), 0);
    } else {
        busyPane->field_0x27 = 1;
        busyPane->field_0x21 = busyPane->field_0x20;
        ArtsBusyPane_refreshCursor(busyPane);
        setPaneVisible(busyPane->field_0x14->GetRootPane(), 1);
    }
}

void ArtsSlotCursor_clampFromEmpty(SArtsSub8022FA58* slotCursor) {
    if (slotCursor->field_0x20 != 4) {
        return;
    }
    slotCursor->field_0x20 = 3;
    return ArtsSlotCursor_refresh(slotCursor);
}

// CMenuArtsSet_setPaneScale is defined later in this TU (writes the 0x44/0x48 floats of
// the pane-like object passed to ArtsSlotCursor_refresh). C-linkage retail name.
extern "C" void CMenuArtsSet_setPaneScale(SArtsPaneScaleObj* paneObj, const SArtsVec2* src);

// Refresh the arts-list cursor: copy the 9-word label block, look up the
// pane for the current 0x20 cursor entry, scale its translate by the 0xA6
// label pane's scale, move the 0x08 sub-pane onto it, then write the
// precomputed 9-entry position table (entry 4 uses the smaller
// lbl_eu_80668654 value) into the pane's layout offsets via
// CMenuArtsSet_setPaneScale.
static const SArts316F8Block sArtsSlotPaneNamePtrs = {
    "pic_arts01", "pic_arts02", "pic_arts03", "pic_arts04", "pic_arts00",
    "pic_arts05", "pic_arts06", "pic_arts07", "pic_arts08",
};
void ArtsSlotCursor_refresh(SArtsSub8022FA58* slotCursor) {
    nw4r::math::VEC3 pos;
    SArts316F8Block tmp;
    tmp = sArtsSlotPaneNamePtrs;
    // Retail lays 9 fully-initialized entries (entry 4 is the 654 pair);
    // a short list makes MWCC emit a zero-fill loop instead of stores.
    SArtsVec2 vecs[9] = {
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668654, lbl_eu_80668654},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
    };
    nw4r::lyt::Pane* pane =
        slotCursor->field_0x00->GetRootPane()->FindPaneByName(tmp.w[slotCursor->field_0x20], 1);
    AccumPaneWorldPos(&pos, pane);
    pane = slotCursor->field_0x00->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0xA6, 1);
    pos.x *= pane->GetScale().x;
    CBaseCur::SetPaneTranslate(slotCursor->field_0x08->GetRootPane(), &pos);
    CMenuArtsSet_setPaneScale((SArtsPaneScaleObj*)slotCursor->field_0x08->GetRootPane(),
                  &vecs[slotCursor->field_0x20]);
}

// Run the layout-out animation; when the busy flag (0x23) is clear, drive
// both sub-panels via SetAnimationEnable then bump the 0x24 state.
// Layout-in driver twin of ArtsLayout_runLayoutIn's shape (0x08/0x0C/0x10 fields).
void ArtsLayout_runLayoutOut(SArts31480* layout) {
    float duration = 1.0f;
    advanceAnimTransform(layout->field_0x0C, duration);
    if (layout->field_0x23 == 0) {
        layout->field_0x08->SetAnimationEnable(layout->field_0x0C, 0);
        layout->field_0x08->SetAnimationEnable(layout->field_0x10, 1);
        layout->field_0x10->SetFrame(0.0f);
        layout->field_0x24 = 1;
    }
}

// Twin driver: run the AnimTransform at 0x10; when the frame check reports
// the animation finished, drive both sub-panes (SetAnimationEnable), reset the
// 0x0C float, show the panes, and bump the 0x23/0x24 state.
void ArtsLayout_runLayoutIn(SArts3150C* layout) {
    float duration = 1.0f;
    if (advanceAnimTransform(layout->field_0x10, duration) != 0) {
        layout->field_0x08->SetAnimationEnable(layout->field_0x10, 0);
        layout->field_0x08->SetAnimationEnable(layout->field_0x0C, 1);
        layout->field_0x0C->SetFrame(0.0f);
        setPaneVisible(layout->field_0x08->GetRootPane(), 0);
        setPaneVisible(layout->field_0x14->GetRootPane(), 1);
        layout->field_0x24 = 2;
        layout->field_0x23 = 1;
    }
}

// Same driver as ArtsLayout_runLayoutOut but for the offset-0x14 sub-object; the
// 0x24 state is bumped to 3 instead of 1.
void ArtsLayout_runTwinLayoutOut(SArts315BC* layout) {
    float duration = 1.0f;
    advanceAnimTransform(layout->field_0x18, duration);
    if (layout->field_0x23 == 0) {
        layout->field_0x14->SetAnimationEnable(layout->field_0x18, 0);
        layout->field_0x14->SetAnimationEnable(layout->field_0x1C, 1);
        layout->field_0x1C->SetFrame(0.0f);
        layout->field_0x24 = 3;
    }
}

// Layout-out completion driver for the mSubObj148+0x2C twin: run the
// AnimTransform at 0x1C; when finished, drive both panes via the 0x14
// layout's SetAnimationEnable, reset the 0x18 frame, show/hide via the 0x08/0x14 pane
// pointees, and mark state 0x24=0 / busy 0x23=1.
void ArtsLayout_runTwinLayoutIn(SArts31648* layout) {
    float duration = 1.0f;
    if (advanceAnimTransform(layout->field_0x1C, duration) != 0) {
        layout->field_0x14->SetAnimationEnable(layout->field_0x1C, 0);
        layout->field_0x14->SetAnimationEnable(layout->field_0x18, 1);
        layout->field_0x18->SetFrame(0.0f);
        setPaneVisible(layout->field_0x08->GetRootPane(), 1);
        setPaneVisible(layout->field_0x14->GetRootPane(), 0);
        layout->field_0x24 = 0;
        layout->field_0x23 = 1;
    }
}

// Writes the 0x44/0x48 floats (pane scale view) of the object passed in.
extern "C" void CMenuArtsSet_setPaneScale(SArtsPaneScaleObj* paneObj, const SArtsVec2* src) {
    paneObj->mField44 = src->x;
    paneObj->mField48 = src->y;
}

static const SArts316F8Block sArtsBusyPaneNamePtrs = {
    "pic_arts01", "pic_arts02", "pic_arts03", "pic_arts04", "pic_arts00",
    "pic_arts05", "pic_arts06", "pic_arts07", "pic_arts08",
};
void ArtsBusyPane_refreshCursor(SArts313E0* busyPane) {
    nw4r::math::VEC3 pos;
    SArts316F8Block tmp;
    tmp = sArtsBusyPaneNamePtrs;
    // Retail lays 9 fully-initialized entries (entry 4 is the 654 pair);
    // a short list makes MWCC emit a zero-fill loop instead of stores.
    SArtsVec2 vecs[9] = {
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668654, lbl_eu_80668654},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
        {lbl_eu_80668650, lbl_eu_80668650}, {lbl_eu_80668650, lbl_eu_80668650},
    };
    nw4r::lyt::Pane* pane =
        busyPane->field_0x00->GetRootPane()->FindPaneByName(tmp.w[busyPane->field_0x21], 1);
    AccumPaneWorldPos(&pos, pane);
    pane = busyPane->field_0x00->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0xA6, 1);
    pos.x *= pane->GetScale().x;
    CBaseCur::SetPaneTranslate(busyPane->field_0x14->GetRootPane(), &pos);
    CMenuArtsSet_setPaneScale((SArtsPaneScaleObj*)busyPane->field_0x14->GetRootPane(), &vecs[busyPane->field_0x21]);
}

SArts319AC::SArts319AC(u32 a, u32 b, u32 c) {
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

// Layout-pair init twin of ArtsLayoutPair_loadSlots with different label strings
// (+0x202/+0x210): after parking both panes, reset the pane translate of
// each layout's root pane scale via CMenuArtsSet_setPaneScale, then refresh the
// cursor drivers (ArtsTableCursor_refresh).
void ArtsTableLayout_load(SArts304C4* layoutPair) {
    buildLayout(&layoutPair->field_0x08, layoutPair->field_0x04,
                  lbl_eu_8050AC70 + 0x109);
    bindLayoutAnimTransform(layoutPair->field_0x08, &layoutPair->field_0x0C,
                  layoutPair->field_0x04, lbl_eu_8050AC70 + 0x122);
    bindLayoutAnimTransform(layoutPair->field_0x08, &layoutPair->field_0x10,
                  layoutPair->field_0x04, lbl_eu_8050AC70 + 0x140);
    layoutPair->field_0x08->SetAnimationEnable(layoutPair->field_0x10, 0);
    layoutPair->field_0x08->SetAnimationEnable(layoutPair->field_0x0C, 1);
    layoutPair->field_0x08->Animate(0);
    setPaneVisible(layoutPair->field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x202, 1), 0);
    setPaneVisible(layoutPair->field_0x08->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0x210, 1), 0);
    SArtsVec2 v1 = {lbl_eu_80668658, lbl_eu_80668658};
    CMenuArtsSet_setPaneScale((SArtsPaneScaleObj*)layoutPair->field_0x08->GetRootPane(), &v1);
    buildLayout(&layoutPair->field_0x14, layoutPair->field_0x04,
                  lbl_eu_8050AC70 + 0x178);
    bindLayoutAnimTransform(layoutPair->field_0x14, &layoutPair->field_0x18,
                  layoutPair->field_0x04, lbl_eu_8050AC70 + 0x190);
    bindLayoutAnimTransform(layoutPair->field_0x14, &layoutPair->field_0x1C,
                  layoutPair->field_0x04, lbl_eu_8050AC70 + 0x1AD);
    layoutPair->field_0x14->SetAnimationEnable(layoutPair->field_0x1C, 0);
    layoutPair->field_0x14->SetAnimationEnable(layoutPair->field_0x18, 1);
    layoutPair->field_0x14->Animate(0);
    setPaneVisible(layoutPair->field_0x14->GetRootPane(), 0);
    SArtsVec2 v2 = {lbl_eu_80668658, lbl_eu_80668658};
    CMenuArtsSet_setPaneScale((SArtsPaneScaleObj*)layoutPair->field_0x14->GetRootPane(), &v2);
    ArtsTableCursor_refresh((SArts327B0*)layoutPair);
}

// Delete both layouts (virtual Layout dtor, vtable +0x08), then null each
// field (delete's own null test is retail's redundant null-check branch).
void ArtsTableLayout_release(SArts3066C* layout) {
    if (layout->field_0x08 != 0) {
        delete layout->field_0x08;
        layout->field_0x08 = 0;
    }
    if (layout->field_0x14 != 0) {
        delete layout->field_0x14;
        layout->field_0x14 = 0;
    }
}

// Same-TU phase handlers (defined below); retail keeps real bl calls.
void ArtsTableLayout_runLayoutOut(SArts31480* layout);
void ArtsTableLayout_runTwinLayoutOut(SArts315BC* layout);

// State-machine advance for the +0x2C twin of ArtsLayoutPair_advancePhases: while enabled
// (0x22), run the current phase handler selected by 0x24 (layout-in/out pair,
// ArtsTableLayout_runLayoutOut/ArtsTableLayout_runLayoutIn), then the secondary one selected by 0x25
// (ArtsTableLayout_runTwinLayoutOut/ArtsTableLayout_runTwinLayoutIn), and finally reset both +0x38 pointees via
// their vtable slot (arg 0).
void ArtsTableLayout_advancePhases(SArts306F0* tableLayout) {
    if (tableLayout->field_0x22 != 0) {
        switch (tableLayout->field_0x24) {
            case 0: ArtsTableLayout_runLayoutOut((SArts31480*)tableLayout); break;
            case 1: ArtsTableLayout_runLayoutIn((SArts3150C*)tableLayout); break;
        }
        switch (tableLayout->field_0x25) {
            case 2: ArtsTableLayout_runTwinLayoutOut((SArts315BC*)tableLayout); break;
            case 3: ArtsTableLayout_runTwinLayoutIn((SArts31648*)tableLayout); break;
        }
        tableLayout->field_0x08->Animate(0);
        tableLayout->field_0x14->Animate(0);
    }
}

// Draw both layouts when the box is enabled (0x22) and the arts table is
// visible (0x12E).
void ArtsTableDrawBox_draw(SArtsDrawBox* box, nw4r::lyt::DrawInfo* info) {
    if (box->field_0x22 != 0 && box->field_0x12E != 0) {
        drawLayout(box->mLayout08, info, 0, 1);
        drawLayout(box->mLayout14, info, 0, 1);
    }
}

// Cursor-driver refresh helpers (defined below in this TU; C-linkage retail
// names). Declared here because ArtsTable_scrollUp / ArtsTable_pageDown call them.
void ArtsTableCursor_refresh(SArts327B0* table);
void artsRenderRow(SArts327B0* table);

// Scroll the arts-table cursor up one entry: decrement the 0x20 row cursor,
// and when it wraps past 0 borrow into the 0x21 page offset. When both wrap,
// jump to the previous 5-row page (0x20 = 4, 0x21 = count-5) or, for counts
// below 5, park the cursor with a saturating 0x20 = count-1. Then refresh the
// scrollbar and both cursor drivers.
// The unit is -O4,s: the saturating decrement lowers to addic/subfe.
void ArtsTable_scrollUp(SArts322BC* table) {
    // Assignment-in-condition: MWCC keeps the stored value in-register and
    // re-truncates it to u8 for the sign test (clrlwi/extsb idiom).
    if ((s8)(u8)(table->field_0x20 = table->field_0x20 - 1) < 0) {
        table->field_0x20 = 0;
        if ((s8)(u8)(table->field_0x21 = table->field_0x21 - 1) < 0) {
            u8 c = table->field_0x12C;
            if (c > 5) {
                table->field_0x20 = 4;
                table->field_0x21 = c - 5;
            } else {
                table->field_0x21 = 0;
                // Saturating decrement; size-opt lowers to addic/subfe/andc.
                table->field_0x21 = 0;
                // Saturating decrement; size-opt lowers to the addic/subfe mask.
                table->field_0x20 = c == 0 ? 0 : c - 1;
            }
        }
    }
    // Args evaluated right-to-left: cursor byte first, scrollbar second.
    reinterpret_cast<CScrollBar*>(table->field_0x28)->PlaceThumb(table->field_0x21);
    ArtsTableCursor_refresh((SArts327B0*)table);
    artsRenderRow((SArts327B0*)table);
}

void ArtsTable_scrollDown(SArts322BC* table) {
    u8 count = table->field_0x12C;
    if (count >= 5) {
        // Row cursor forward; on overflow park at row 4 and step the page
        // offset, resetting both when the page runs past count-5.
        u8 a = table->field_0x20 + 1;
        table->field_0x20 = a;
        if ((s8)a >= 5) {
            table->field_0x20 = 4;
            u8 b = table->field_0x21;
            // Double use of b: MWCC CSEs to one increment while keeping the
            // old value in its own register (retail r4 old / r5 sum).
            table->field_0x21 = b + 1;
            if ((s8)(u8)(b + 1) > (s32)(count - 5)) {
                table->field_0x20 = 0;
                table->field_0x21 = 0;
            }
        }
    } else {
        u8 a = table->field_0x20 + 1;
        table->field_0x20 = a;
        if ((s8)a >= (s32)count) {
            table->field_0x20 = 0;
            table->field_0x21 = 0;
        }
    }
    // Named in retail evaluation order: cursor byte first (lands in the
    // arg-2 register), scrollbar pointer second.
    u16 c = table->field_0x21;
    u8* sb = table->field_0x28;
    reinterpret_cast<CScrollBar*>(sb)->PlaceThumb(c);
    ArtsTableCursor_refresh((SArts327B0*)table);
    artsRenderRow((SArts327B0*)table);
}

// Cursor-driver refresh helpers (defined below in this TU; C-linkage retail
// names). Declared here because ArtsTable_pageUp calls them.
void ArtsTableCursor_refresh(SArts327B0* table);
void artsRenderRow(SArts327B0* table);

// Scroll the arts-table cursor up one 5-row page: when the 0x12C count is
// below 5 the cursor is cleared entirely; otherwise step 0x21 back by 5 and
// wrap a negative offset into the previous page via 0x20. Then refresh the
// scrollbar and both cursor drivers.
void ArtsTable_pageUp(SArts322BC* table) {
    if (table->field_0x12C >= 5) {
        u8 a = table->field_0x21 - 5;
        table->field_0x21 = a;
        if ((s8)a < 0) {
            u8 t = a + 4;
            table->field_0x20 = t;
            table->field_0x21 = 0;
            if ((s8)table->field_0x20 < 0) {
                table->field_0x20 = 0;
            }
        }
    } else {
        table->field_0x20 = 0;
        table->field_0x21 = 0;
    }
    // Named in retail evaluation order: cursor byte first (lands in the
    // arg-2 register), scrollbar pointer second.
    u16 c = table->field_0x21;
    u8* sb = table->field_0x28;
    reinterpret_cast<CScrollBar*>(sb)->PlaceThumb(c);
    ArtsTableCursor_refresh((SArts327B0*)table);
    artsRenderRow((SArts327B0*)table);
}

// Scroll the arts-table cursor down one 5-row page: when the 0x12C count is
// at least 5, step the 0x21 page offset forward by 5 and wrap any overshoot
// back into the 0x20 row cursor (clamped at 4); otherwise the cursor is
// simply cleared. Then refresh the scrollbar and both cursor drivers.
void ArtsTable_pageDown(SArts322BC* table) {
    u8 c = table->field_0x12C;
    if (c >= 5) {
        u8 a = table->field_0x21 + 5;
        table->field_0x21 = a;
        if ((s8)a > (s32)(c - 5)) {
            u8 t = (u8)(a - (c - 5));
            table->field_0x20 = t;
            table->field_0x21 = (u8)(c - 5);
            if ((s8)t >= 5) table->field_0x20 = 4;
        }
    } else {
        table->field_0x20 = c - 1;
        table->field_0x21 = 0;
        if ((s8)(u8)(c - 1) < 0) table->field_0x20 = 0;
    }
    // Sibling 80231F60: cursor byte first so the (s8) load births in r4.
    s8 page = table->field_0x21;
    u8* sb = table->field_0x28;
    reinterpret_cast<CScrollBar*>(sb)->PlaceThumb((u16)page);
    ArtsTableCursor_refresh((SArts327B0*)table);
    artsRenderRow((SArts327B0*)table);
}

// Rebuild the arts table for a character: clear the cursor and row count,
// fetch the character's arts-availability list (copied per-character block),
// then for each available art append a 16-byte row to the 0x2C table with
// its id/name/flag fields, finally refreshing the scrollbar and cursors.
void artsFillTable(SArts322BC* table, u8 arg) {
    table->field_0x20 = 0;
    table->field_0x21 = 0;
    table->field_0x26 = arg;
    table->field_0x12C = 0;
    SArtsManagerRoot* root = (SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(arg);
    SArtsSubDElem* elems = &root->mElemsE8[0];
    SArts320C0Block tmp;
    tmp = lbl_eu_8050ABFC;
    u32 charIdx = CtrlObjectParam_GetCurrentRowKey(root);
    SArts320C0Entry* p = (SArts320C0Entry*)&tmp + arg;
    // Demo/default override: first character gets a fixed starting art.
    if (sArtsDemoModeFlag[0] == 0 && arg == 1) {
        p->id = 3;
    }
    for (u8 i = 0; i < p->count; i++) {
        u8 artId = BdatGetU8ByTableKey(lbl_eu_8050AC70 + 0x1C8, lbl_eu_8050AC70 + 0x1FE,
                                  p->id + i);
        if (ResTbox_IsCellBitSet((u8*)elems, charIdx, artId) == 0) {
            continue;
        }
        const u8* elemBytes = (const u8*)&elems[charIdx];
        u16 w = *(const u16*)&elemBytes[(u8)artId << 1];
        if (*(const u8*)&w == 0) {
            continue;
        }
        u8 n = table->field_0x12C++;
        u8* row = &table->mTable[n << 4];
        row[0] = p->id + i;
        row[1] = artId;
        row[2] = *(const u8*)&w;
        *(u16*)&row[4] = BdatGetU16ByTableKey(lbl_eu_8050AC70 + 0x1C8, lbl_eu_8050AC70 + 0x1D0,
                                       p->id + i);
        *(u16*)&row[6] = BdatGetU16ByTableKey(lbl_eu_8050AC70 + 0x1C8, lbl_eu_8050AC70 + 0x1D5,
                                       p->id + i);
        *(u32*)&row[0xC] =
            (u32)BdatTouchStringCell((char*)lbl_eu_8050AC70 + 0x1C8, lbl_eu_8050AC70 + 0x5B,
                               p->id + i);
        const u32 lo = ((const u8*)&w)[1];
        row[8] = ((lo & 0x80) >> 7) != 0;
        row[9] = ((lo & 0x40) >> 6) != 0;
    }
    reinterpret_cast<CScrollBar*>(table->field_0x28)->UpdateThumb(5, table->field_0x12C);
    reinterpret_cast<CScrollBar*>(table->field_0x28)->PlaceThumb((u16)table->field_0x21);
    artsRenderRow((SArts327B0*)table);
    ArtsTableCursor_refresh((SArts327B0*)table);
}

u8 ArtsTable_getSelectedId(SArts322BC* table) {
    if (table->field_0x12C != 0) {
        s32 off = (table->field_0x21 + table->field_0x20) << 4;
        return table->mTable[off];
    }
    return 0;
}

u8 ArtsTable_getRowValue(SArts322BC* table, int key) {
    u8 count = table->field_0x12C;
    if (count == 0) return 0;
    if (key == -1) {
        int o = (((int)table->field_0x21 + (int)table->field_0x20) << 4);
        return *(table->mTable + o + 2);
    }
    for (u8 i = 0; i < count; i++) {
        if ((int)table->mTable[i * 16] == key) {
            return table->mTable[i * 16 + 2];
        }
    }
    return 0;
}

// Arts-table percent query: for the current cursor row (key == -1) or the
// row whose id byte matches key, compute a percentage from the row's value
// byte (BdatGetU16ByTableKey string-table lookup, +1) times the arts count byte
// (BdatGetU8ByTableKey lookup keyed by the buffer formatted from the row's
// second byte), divided by 100 when positive.
u16 artsGetRowPct(SArts322BC* table, int key) {
    u8 count = table->field_0x12C;
    u16 result = 0;
    if (count != 0) {
        if (key == -1) {
            char buf[0x20];
            u8* row = &table->mTable[((int)table->field_0x21 + (int)table->field_0x20) * 16];
            u16 v = BdatGetU16ByTableKey(lbl_eu_8050AC70 + 0x21E, lbl_eu_8050AC70 + 0x22D, row[2] + 1);
            sprintf(buf, lbl_eu_8050AC70 + 0x233, row[1]);
            u8 raw = BdatGetU8ByTableKey(lbl_eu_8050AC70 + 0x23C, buf, table->field_0x26);
            s32 prod = v * raw;
            if (prod > 0) prod /= 100;
            result = (u16)prod;
        } else {
            char buf[0x20];
            for (u8 i = 0; i < count; i++) {
                u8* row = &table->mTable[i * 16];
                if (key == (int)row[0]) {
                    u16 v = BdatGetU16ByTableKey(lbl_eu_8050AC70 + 0x21E, lbl_eu_8050AC70 + 0x22D, row[2] + 1);
                    sprintf(buf, lbl_eu_8050AC70 + 0x233, row[1]);
                    u8 raw = BdatGetU8ByTableKey(lbl_eu_8050AC70 + 0x23C, buf, table->field_0x26);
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
// by row[1] inside the current arts element, mirror the new count into
// row[2], and refresh the character data plus both list panes.
// The whole body is written out per arm (manager fetch included): retail
// duplicates it instead of hoisting a shared prelude/tail.
void ArtsTable_bumpUsage(SArts322BC* table, int key) {
    if (key == -1) {
        // base declared ahead of root: MWCC hands out callee-saved regs to
        // pointer locals top-down, so this ordering yields root=r29/base=r30.
        SArtsSubDElem* base;
        SArtsManagerRoot* root = (SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(table->field_0x26);
        root->mObj17C.CActorParam_getArtsSet();
        base = &root->mElemsE8[0];
        u8 arts = (u8)CtrlObjectParam_GetCurrentRowKey(root);
        u8* row = &table->mTable[((int)table->field_0x21 + (int)table->field_0x20) << 4];
        // Usage counters live as byte pairs inside the arts element block,
        // indexed by arts*0x49 + row-slot*2; low byte mirrors into the row.
        u8* p = (u8*)base + arts * 0x49 + ((u8)row[1] << 1);
        *p += 1;
        row[2] = *p;
        SysWinLog_ScanGrid((u8*)base);
        CtrlObjectParam_SyncParamFromActor(root);
        artsRenderRow((SArts327B0*)table);
        ArtsTableCursor_refresh((SArts327B0*)table);
    } else {
        SArtsManagerRoot* root;
        SArtsSubDElem* base;
        root = (SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(table->field_0x26);
        root->mObj17C.CActorParam_getArtsSet();
        base = &root->mElemsE8[0];
        // Call first, truncate after reading count: retail emits the count
        // load ahead of the arts clrlwi.
        int raw = CtrlObjectParam_GetCurrentRowKey(root);
        u8 count = table->field_0x12C;
        u8 arts = (u8)raw;
        u8* row = 0;
        for (u8 i = 0; i < count; i++) {
            u8* r = &table->mTable[i << 4];
            if (key == (int)r[0]) {
                row = r;
                break;
            }
        }
        u8* p = (u8*)base + arts * 0x49 + ((u8)row[1] << 1);
        *p += 1;
        row[2] = *p;
        SysWinLog_ScanGrid((u8*)base);
        CtrlObjectParam_SyncParamFromActor(root);
        artsRenderRow((SArts327B0*)table);
        ArtsTableCursor_refresh((SArts327B0*)table);
    }
}

// Arts-table row availability check: for key -1 use the current cursor row
// ((0x21 + 0x20) << 4), else scan for the row whose id byte equals key.
// A row qualifies when its state byte (row[2]) is 4 with a clear flag at
// row[8], or 7 with a clear flag at row[9].
int ArtsTable_isRowSelectable(SArts322BC* table, int key) {
    if (key == -1) {
        u8* row = &table->mTable[((int)table->field_0x21 + (int)table->field_0x20) << 4];
        if (row[2] == 4) {
            if (row[8] == 0) return 1;
        } else if (row[2] == 7) {
            if (row[9] == 0) return 1;
        }
    } else {
        u8 count = table->field_0x12C;
        for (u8 i = 0; i < count; i++) {
            u8* row = &table->mTable[i << 4];
            if (key == (int)row[0]) {
                if (row[2] == 4) {
                    if (row[8] == 0) return 1;
                } else if (row[2] == 7) {
                    if (row[9] == 0) return 1;
                }
                break;
            }
        }
    }
    return 0;
}

int ArtsTable_isAtTop(SArts3270C* table) {
    int r = 0;
    if (table->field_0x20 == 0 && table->field_0x21 == 0) {
        r = 1;
    }
    return r;
}

void ArtsTableCursor_refresh(SArts327B0* table);
void artsRenderRow(SArts327B0* table);

// -O4,s: the saturating decrement uses the subic/subfe carry idiom.
int ArtsTable_isAtBottom(SArts322BC* table) {
    u8 count = table->field_0x12C;
    if (count > 5) {
        s32 r = 0;
        if (table->field_0x20 == 4 && (s8)table->field_0x21 == (s32)count - 5) {
            r = 1;
        }
        return r;
    }
    // Saturating decrement of the page cursor (count-1 clamped at 0).
    s32 r = 0;
    u8 last = count == 0 ? 0 : count - 1;
    if ((s8)table->field_0x20 == last && !(s8)table->field_0x21) {
        r = 1;
    }
    return r;
}

void ArtsTable_resetCursor(SArts327B0* table) {
    table->field_0x20 = 0;
    table->field_0x21 = 0;
    reinterpret_cast<CScrollBar*>(table->field_0x28)->PlaceThumb(0);
    ArtsTableCursor_refresh(table);
    artsRenderRow(table);
}

// Clamp the arts-table cursor: for counts above 5 the cursor sits at row 4
// with a 0x21 offset; otherwise 0x21 is cleared and 0x20 is the count
// saturated at 0. Then refresh the scrollbar and both cursor drivers.
void artsCursorFix(SArts322BC* table) {
    u8 count = table->field_0x12C;
    if (count > 5) {
        table->field_0x20 = 4;
        table->field_0x21 = count - 5;
    } else {
        table->field_0x20 = count == 0 ? 0 : count - 1;
        table->field_0x21 = 0;
    }
    s8 row = table->field_0x21;
    reinterpret_cast<CScrollBar*>(table->field_0x28)->PlaceThumb(row);
    ArtsTableCursor_refresh((SArts327B0*)table);
    artsRenderRow((SArts327B0*)table);
}

// Toggle the 0x12D busy flag and drive both pointees: when clearing, the
// first pane is shown and the second hidden; when setting, the reverse.
void ArtsTable_toggleBusyPanes(SArts32888* table) {
    if (table->field_0x12D != 0) {
        table->field_0x12D = 0;
        setPaneVisible(table->field_0x08->GetRootPane(), 1);
        setPaneVisible(table->field_0x14->GetRootPane(), 0);
    } else {
        table->field_0x12D = 1;
        setPaneVisible(table->field_0x08->GetRootPane(), 0);
        setPaneVisible(table->field_0x14->GetRootPane(), 1);
    }
}

// Twin of ArtsLayout_runLayoutOut (same 0x08/0x0C/0x10 driver layout).
void ArtsTableLayout_runLayoutOut(SArts31480* layout) {
    float duration = 1.0f;
    advanceAnimTransform(layout->field_0x0C, duration);
    if (layout->field_0x23 == 0) {
        layout->field_0x08->SetAnimationEnable(layout->field_0x0C, 0);
        layout->field_0x08->SetAnimationEnable(layout->field_0x10, 1);
        layout->field_0x10->SetFrame(0.0f);
        layout->field_0x24 = 1;
    }
}

// Twin of ArtsLayout_runLayoutIn (identical object view): run the AnimTransform at
// 0x10; when finished, drive both panes via the 0x08 driver, reset the 0x0C
// float, show the 0x14 pane, and mark state 0x24=2 / busy 0x23=1.
void ArtsTableLayout_runLayoutIn(SArts3150C* layout) {
    float duration = 1.0f;
    if (advanceAnimTransform(layout->field_0x10, duration) != 0) {
        layout->field_0x08->SetAnimationEnable(layout->field_0x10, 0);
        layout->field_0x08->SetAnimationEnable(layout->field_0x0C, 1);
        layout->field_0x0C->SetFrame(0.0f);
        setPaneVisible(layout->field_0x08->GetRootPane(), 0);
        setPaneVisible(layout->field_0x14->GetRootPane(), 1);
        layout->field_0x24 = 2;
        layout->field_0x23 = 1;
    }
}

// Twin of ArtsLayout_runTwinLayoutOut (offset-0x14 driver layout, state bump to 3).
void ArtsTableLayout_runTwinLayoutOut(SArts315BC* layout) {
    float duration = 1.0f;
    advanceAnimTransform(layout->field_0x18, duration);
    if (layout->field_0x23 == 0) {
        layout->field_0x14->SetAnimationEnable(layout->field_0x18, 0);
        layout->field_0x14->SetAnimationEnable(layout->field_0x1C, 1);
        layout->field_0x1C->SetFrame(0.0f);
        layout->field_0x24 = 3;
    }
}

// Twin of ArtsLayout_runTwinLayoutIn (identical body, separate retail symbol).
void ArtsTableLayout_runTwinLayoutIn(SArts31648* layout) {
    float duration = 1.0f;
    if (advanceAnimTransform(layout->field_0x1C, duration) != 0) {
        layout->field_0x14->SetAnimationEnable(layout->field_0x1C, 0);
        layout->field_0x14->SetAnimationEnable(layout->field_0x18, 1);
        layout->field_0x18->SetFrame(0.0f);
        setPaneVisible(layout->field_0x08->GetRootPane(), 1);
        setPaneVisible(layout->field_0x14->GetRootPane(), 0);
        layout->field_0x24 = 0;
        layout->field_0x23 = 1;
    }
}

// Refresh the arts-table cursor: copy the 5-word label block from
// lbl_eu_8050AC4C, look up the pane for the current 0x20 cursor entry, scale
// its translate by the 0xA6 label pane's scale, then position both the
// 0x08/0x14 sub-panes onto it.
void ArtsTableCursor_refresh(SArts327B0* table) {
    nw4r::math::VEC3 pos;
    SArtsB88Block tmp;
    tmp = lbl_eu_8050AC4C;
    nw4r::lyt::Pane* pane =
        table->field_0x00->GetRootPane()->FindPaneByName(tmp.w[table->field_0x20], 1);
    AccumPaneWorldPos(&pos, pane);
    pane = table->field_0x00->GetRootPane()->FindPaneByName(lbl_eu_8050AC70 + 0xA6, 1);
    pos.x *= pane->GetScale().x;
    CBaseCur::SetPaneTranslate(table->field_0x08->GetRootPane(), &pos);
    CBaseCur::SetPaneTranslate(table->field_0x14->GetRootPane(), &pos);
}

// Arts-list 5-row refresh (artsRenderRow). The /100 stays a literal divw
// under -O4,s (retail li r31,0x64; divw). For each visible row: bind the name/sub resources onto per-row
// panes, set the description text, locate which slot holds the row's art
// and re-show the slot pane, draw the level gauge percentage, then position
// three panes from the row's flags.
//
// Residual vs retail (structural 280): decomp frame is 0xF0 vs retail 0xC0
// (48B extra spill slots shift every sp-relative operand), self lands in
// r27 vs retail r25, and _savegpr/_restgpr start at r22 vs r21. Needs
// regalloc-level iteration with full asm visibility.
void artsRenderRow(SArts327B0* selfRaw) {
    SArts32C78* table = (SArts32C78*)selfRaw;
    float pos[2];
    char buf[0x60];
    char* base = lbl_eu_8050AC70;

    for (int i = 0; i < 5; i++) {
        sprintf(buf, base + 0x24b, i + 9);
        nw4r::lyt::Pane* pane = table->field_0x00->GetRootPane()->FindPaneByName(buf, 1);
        if ((s8)table->field_0x21 + i >= (int)table->field_0x12C) {
            // Row past the end of the table: hide its label pane entirely.
            setPaneVisible(pane, 0);
            continue;
        }
        setPaneVisible(pane, 1);
        SArts32C78Row* row = &table->mRows[(s8)table->field_0x21 + i];

        char* name = MakeTplNameSysFile(row->field_0x04);
        void* res = table->field_0x04->GetResource(0x74696D67, name, 0);
        if (res != NULL) {
            sprintf(buf, base + 0x257, i + 9);
            PaneSetTexPaletteByName(table->field_0x00, (const char*)buf, (TPLPalette*)res);
        }
        char* name2 = MakeTplNameSysFile(row->field_0x06);
        void* res2 = table->field_0x04->GetResource(0x74696D67, name2, 0);
        if (res2 != NULL) {
            sprintf(buf, base + 0x264, i + 9);
            PaneSetTexPaletteByName(table->field_0x00, (const char*)buf, (TPLPalette*)res2);
        }

        sprintf(buf, base + 0x271, i + 9);
        LayoutSetTextBoxFmtValue(
            table->field_0x00, buf, row->field_0x0C, 0);

        sprintf(buf, base + 0x27e, i + 9);
        nw4r::lyt::Pane* pane2 = table->field_0x00->GetRootPane()->FindPaneByName(buf, 1);
        if (pane2 != NULL) {
            setPaneVisible(pane2, 0);
        }

        // Find which of the 8 slots currently holds this row's art; when
        // found, re-show the slot pane fetched above.
        cf::CArtsSet* recv =
            ((SArtsManagerRoot*)CtrlObjectParam_GetCharEntry(table->field_0x26))->mObj17C.CActorParam_getArtsSet();
        for (int j = 0; j < 8; j++) {
            int flag = (sArtsDemoModeFlag[0] != 0 || table->field_0x26 != 1);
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
                base + 0x23c, buf, table->field_0x26);
            s32 pct = (s32)(u16)msgId * (s32)(n & 0xff);
            if (pct > 0) {
                pct /= 100;
            }
            sprintf(buf, base + 0x28a, i + 9);
            setLayoutTextBoxNumber(
                table->field_0x00, buf, pct);
            char* txt = BdatTouchStringCell(
                base + 0x50, base + 0x5b, 0x18);
            sprintf(buf, base + 0x295, i + 9);
            LayoutSetTextBoxFmtValue(
                table->field_0x00, buf, txt, 0);
        } else {
            sprintf(buf, base + 0x28a, i + 9);
            char* big = BdatTouchStringCell(
                base + 0x50, base + 0x5b, 0x1e);
            LayoutSetTextBoxFmtValue(
                table->field_0x00, buf, big, 0);
            char* mid = BdatTouchStringCell(
                base + 0x50, base + 0x5b, 0x18);
            sprintf(buf, base + 0x295, i + 9);
            LayoutSetTextBoxFmtValue(
                table->field_0x00, buf, mid, 0);
        }

        // Position pass: read y from the first pane, derive x from the row
        // level via the sdata2 scale, write it back to two panes, then apply
        // the flag-selected offsets to a third.
        sprintf(buf, base + 0x2a0, i + 9);
        SArts32C78Pane* p3 =
            (SArts32C78Pane*)(table->field_0x00->GetRootPane()->FindPaneByName(buf, 1));
        pos[1] = p3->xy[1];
        pos[0] = (float)(
            (double)(row->field_0x02 - 1) * lbl_eu_8066865C + lbl_eu_8066865C);
        copyVEC2(p3->xy, pos);
        sprintf(buf, base + 0x2ab, i + 9);
        SArts32C78Pane* p4 =
            (SArts32C78Pane*)(table->field_0x00->GetRootPane()->FindPaneByName(buf, 1));
        copyVEC2(p4->xy, pos);
        pos[0] = lbl_eu_80668660;
        if (row->field_0x08 != 0) {
            pos[0] = lbl_eu_80668664;
        }
        if (row->field_0x09 != 0) {
            pos[0] = lbl_eu_80668668;
        }
        SArts32C78Pane* p5 =
            (SArts32C78Pane*)(table->field_0x00->GetRootPane()->FindPaneByName(buf, 1));
        copyVEC2(p5->xy, pos);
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

    // Temp CArtsInfo: copy its body (after the vtable) into the member.
    u8 tempInfo[0x74];
    __ct__9CArtsInfoFv(tempInfo);
    __as__17UnkClass_8045F564FRC17UnkClass_8045F564(&this->mSubObj74.data[4], tempInfo + 4);
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x14 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x14;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x18 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x18;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x1C =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x1C;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x20 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x20;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x24 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x24;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x28 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x28;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x2C =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x2C;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x30 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x30;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x34 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x34;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x38 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x38;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x3C =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x3C;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x40 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x40;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x44 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x44;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x48 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x48;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x49 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x49;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x4C =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x4C;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x50 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x50;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x54 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x54;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x55 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x55;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x56 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x56;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x58 =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x58;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->field_0x5A =
            ((SArtsInfoBody*)(tempInfo + 4))->field_0x5A;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->mCursor.field_0x04 =
            ((SArtsInfoBody*)(tempInfo + 4))->mCursor.field_0x04;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->mCursor.field_0x08 =
            ((SArtsInfoBody*)(tempInfo + 4))->mCursor.field_0x08;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->mCursor.field_0x0C =
            ((SArtsInfoBody*)(tempInfo + 4))->mCursor.field_0x0C;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->mCursor.field_0x10 =
            ((SArtsInfoBody*)(tempInfo + 4))->mCursor.field_0x10;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->mCursor.field_0x14 =
            ((SArtsInfoBody*)(tempInfo + 4))->mCursor.field_0x14;
        ((SArtsInfoBody*)((u8*)&this->mSubObj74 + 4))->mCursor.field_0x15 =
            ((SArtsInfoBody*)(tempInfo + 4))->mCursor.field_0x15;
    __dt__9CArtsInfoFv(tempInfo, -1);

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

void CArtsList_startLoad(CArtsList* artsList) {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    artsList->field_0x14 = CDeviceFile::readFile(
        (u32)handle, lbl_eu_8050AC70 + 0x2ba, artsList, 0, 0);
    artsList->mScrollBar.loadLayoutArc();
    CArtsInfo_LoadFiles(&artsList->mSubObj74);
    artsList->mSysWinE8.loadSystemArc();
}

void artsStepState(CArtsList* artsList) {
    if (artsList->field_0x28 != 0 && artsList->field_0x2C != 0) {
        switch (artsList->field_0x2C) {
            case 1: CMenuArtsSet_completeLayoutIn(artsList); break;
            case 2: CMenuArtsSet_enterInteract(artsList); break;
            case 4: CMenuArtsSet_completeLayoutOut(artsList); break;
            case 5: CMenuArtsSet_finishCloseAnim((SArts3506C*)artsList); break;
            case 6: CMenuArtsSet_returnFromInfo(artsList); break;
        }
        artsList->field_0x1C->Animate(0);
        artsList->mScrollBar.UpdateDispatch();
        CArtsInfo_UpdateAnims(&artsList->mSubObj74);
        reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->dispatchPhase();
        ArtsLayoutPair_advance((SArts2FDF4*)&artsList->mSubObj124);
        ArtsLayoutPair_advancePhases((SArts306F0*)&artsList->mSubObj148);
        ArtsTableLayout_advancePhases((SArts306F0*)&artsList->mSubObj174);
    }
}

// Draw the arts-selection menu: when the menu is active (0x28) and a state
// machine is running (0x2C), draw the main layout, the draw object at 0x34,
// then - when the arts info and syswin are idle and the list cursor is not
// armed (0x139 clear) - mark the 0x170/0x2A2 flags. The 0x12C layout is
// drawn when the 0x139 cursor byte is set, followed by the 0x148/0x174
// box pair, the arts info, and the syswin.
void CMenuArtsSet_draw(CArtsList* artsList, nw4r::lyt::DrawInfo* info) {
    if (artsList->field_0x28 == 0) return;
    if (artsList->field_0x2C == 0) return;
    drawLayout(artsList->field_0x1C, info, 0, 1);
    artsList->mScrollBar.draw(info);
    u8 v = 0;
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() == 0) {
        if (artsList->mSubObj124.field_0x15 == 0) {
            if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) == 0) {
                v = 1;
            }
        }
    }
    artsList->mSubObj148.field_0x28 = v;
    artsList->mSubObj174.field_0x12E = v;
    if (artsList->mSubObj124.field_0x15 != 0) {
        drawLayout((nw4r::lyt::Layout*)artsList->mSubObj124.field_0x08, info, 0, 1);
    }
    ArtsDrawBox_draw((SArtsDrawBox*)&artsList->mSubObj148, info);
    ArtsTableDrawBox_draw((SArtsDrawBox*)&artsList->mSubObj174, info);
    CArtsInfo_Draw(&artsList->mSubObj74, info);
    reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->drawLayout(reinterpret_cast<nw4r::lyt::DrawInfo*>(info));
}

// Teardown: release the file handle, reset the ready flag, drop the three
// sub-objects, delete the field_0x1C layout (delete's null test plus the
// outer guard give retail's double beq on one CR0 test, as in COption),
// release the arc accessor, and clean up the mem region / scroll bar /
// info / syswin sub-objects.
void CMenuArtsSet_teardown(CArtsList* artsList) {
    closeFileHandle(&artsList->field_0x14);
    artsList->field_0x28 = 0;
    ArtsLayoutPair_release((SArts2FDF4*)&artsList->mSubObj124);
    ArtsLayoutPair_releaseSlots((SArts3066C*)&artsList->mSubObj148);
    ArtsTableLayout_release((SArts3066C*)(SArts322BC*)&artsList->mSubObj174);
    if (artsList->field_0x1C != 0) {
        delete artsList->field_0x1C;
        artsList->field_0x1C = 0;
    }
    releaseArcResourceAccessor(artsList->field_0x18);
    artsList->field_0x18 = 0;
    artsList->mMemRegion.deleteRegion();
    artsList->mScrollBar.Teardown();
    CArtsInfo_Cleanup(&artsList->mSubObj74);
    reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->termLayout();
}

int CArtsList_isReady(CArtsList* artsList) {
    if (artsList->mScrollBar.isVisible() == 0) return 0;
    if (CArtsInfo_GetFlag48(&artsList->mSubObj74) == 0) return 0;
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isReady() != 0) {
        return artsList->field_0x30;
    }
    return 0;
}

int CArtsList::CMenuArtsSet_getReadyFlag() { return field_0x31; }

// True while the arts menu is busy: either the 0x2A1/0x16F flags are set,
// the CArtsInfo or CSysWin sub-object is active, or the raw 0x2A6 flag.
int CMenuArtsSet_isBusy(CArtsList* artsList) {
    if (artsList->mSubObj174.field_0x12D != 0) return 1;
    if (artsList->mSubObj148.field_0x27 != 0) return 1;
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return 1;
    if (artsList->mSysWinE8.isOpened() != 0) return 1;
    return artsList->field_0x2A6;
}

int CMenuArtsSet_isWindowBusy(CArtsList* artsList) {
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return 1;
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) return 1;
    return artsList->field_0x2A6;
}

u32 CArtsList::CMenuArtsSet_isArtsInfoActive() { return CArtsInfo_IsStateGE6(&mSubObj74); }

void CMenuArtsSet_beginOpen(CArtsList* artsList) {
    if (artsList->field_0x2C != 0) return;
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) return;
    artsList->field_0x2C = 1;
    artsList->field_0x31 = 0;
    CArtsInfo_ReqState1(&artsList->mSubObj74);
    CMenuArtsSet_refreshArtsInfo(artsList);
}

void CMenuArtsSet_beginClose(CArtsList* artsList) {
    if (artsList->field_0x2C != 3) return;
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) return;
    artsList->field_0x2C = 4;
    artsList->field_0x31 = 0;
    ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 0);
    artsList->mSubObj174.field_0x22 = 0;
    ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
    CArtsInfo_ReqState4(&artsList->mSubObj74);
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
void CMenuArtsSet_cursorUp(CArtsList* artsList) {
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) return;
    if (artsList->mSubObj174.field_0x12D != 0) return;
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) {
        if (CArtsInfo_GetFlag49(&artsList->mSubObj74) != 0) {
            CArtsInfo_CursorPrev(&artsList->mSubObj74);
            playUISound(1);
        }
        return;
    }
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return;
    if (artsList->mSubObj148.field_0x27 != 0) {
        if (isPaneVisible(((SArts313E0*)&artsList->mSubObj148)
                              ->field_0x08->GetRootPane()) != 0) {
            ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 0);
            artsCursorFix((SArts322BC*)&artsList->mSubObj174);
            artsList->mSubObj174.field_0x22 = 1;
            ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
            CMenuArtsSet_refreshArtsInfo(artsList);
        } else if (ArtsTable_isAtTop((SArts3270C*)(SArts322BC*)&artsList->mSubObj174) != 0) {
            artsList->mSubObj174.field_0x22 = 0;
            ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
            ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 1);
            CMenuArtsSet_refreshArtsInfo(artsList);
        } else {
            ArtsTable_scrollUp((SArts322BC*)&artsList->mSubObj174);
            CMenuArtsSet_refreshArtsInfo(artsList);
        }
        playUISound(1);
        return;
    }
    if (artsList->mSubObj148.field_0x22 != 0) {
        ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 0);
        artsCursorFix((SArts322BC*)&artsList->mSubObj174);
        artsList->mSubObj174.field_0x22 = 1;
        ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
        CMenuArtsSet_refreshArtsInfo(artsList);
    } else if (ArtsTable_isAtTop((SArts3270C*)(SArts322BC*)&artsList->mSubObj174) != 0) {
        artsList->mSubObj174.field_0x22 = 0;
        ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
        ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 1);
        CMenuArtsSet_refreshArtsInfo(artsList);
    } else {
        ArtsTable_scrollUp((SArts322BC*)&artsList->mSubObj174);
        CMenuArtsSet_refreshArtsInfo(artsList);
    }
    playUISound(1);
}

// Arts-menu cursor-down handler: mirror of CMenuArtsSet_cursorUp, but the arts-info
// window is stepped forwards (CArtsInfo_CursorNext) and the list cursor is
// re-clamped with ArtsTable_resetCursor, checked against the page end with
// ArtsTable_isAtBottom, and paged with ArtsTable_scrollDown.
void CMenuArtsSet_cursorDown(CArtsList* artsList) {
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) return;
    if (artsList->mSubObj174.field_0x12D != 0) return;
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) {
        if (CArtsInfo_GetFlag49(&artsList->mSubObj74) != 0) {
            CArtsInfo_CursorNext(&artsList->mSubObj74);
            playUISound(1);
        }
        return;
    }
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return;
    if (artsList->mSubObj148.field_0x27 != 0) {
        if (isPaneVisible(((SArts313E0*)&artsList->mSubObj148)
                              ->field_0x08->GetRootPane()) != 0) {
            ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 0);
            ArtsTable_resetCursor((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
            artsList->mSubObj174.field_0x22 = 1;
            ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
            CMenuArtsSet_refreshArtsInfo(artsList);
        } else if (ArtsTable_isAtBottom((SArts322BC*)(SArts322BC*)&artsList->mSubObj174) != 0) {
            artsList->mSubObj174.field_0x22 = 0;
            ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
            ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 1);
            CMenuArtsSet_refreshArtsInfo(artsList);
        } else {
            ArtsTable_scrollDown((SArts322BC*)&artsList->mSubObj174);
            CMenuArtsSet_refreshArtsInfo(artsList);
        }
        playUISound(1);
        return;
    }
    if (artsList->mSubObj148.field_0x22 != 0) {
        ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 0);
        ArtsTable_resetCursor((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
        artsList->mSubObj174.field_0x22 = 1;
        ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
        CMenuArtsSet_refreshArtsInfo(artsList);
    } else if (ArtsTable_isAtBottom((SArts322BC*)(SArts322BC*)&artsList->mSubObj174) != 0) {
        artsList->mSubObj174.field_0x22 = 0;
        ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
        ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 1);
        CMenuArtsSet_refreshArtsInfo(artsList);
    } else {
        ArtsTable_scrollDown((SArts322BC*)&artsList->mSubObj174);
        CMenuArtsSet_refreshArtsInfo(artsList);
    }
    playUISound(1);
}

// Cursor-up handler: when the arts info and syswin are idle and the list is
// armed (0x16B), step the arts cursor backwards via the 0x148 sub-object
// (ArtsSlotCursor_moveUp) or, when the cursor is at the top (pane check) or the
// 0x16A flag is clear, page the list up (ArtsTable_pageUp). Plays the cursor
// sound after any move.
void CMenuArtsSet_slotCursorUp(CArtsList* artsList) {
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return;
    if (artsList->mSubObj148.field_0x23 == 0) return;
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) return;
    if (artsList->mSubObj148.field_0x27 != 0) {
        if (isPaneVisible(((nw4r::lyt::Layout*)artsList->mSubObj148.field_0x08)->GetRootPane()) != 0) {
            ArtsSlotCursor_moveUp((SArtsSub8022FA58*)&artsList->mSubObj148, artsList->mSubObj148.field_0x27);
            CMenuArtsSet_refreshArtsInfo(artsList);
        } else {
            ArtsTable_pageUp((SArts322BC*)&artsList->mSubObj174);
            CMenuArtsSet_refreshArtsInfo(artsList);
        }
    } else if (artsList->mSubObj148.field_0x22 != 0) {
        ArtsSlotCursor_moveUp((SArtsSub8022FA58*)&artsList->mSubObj148, artsList->mSubObj174.field_0x12D);
        CMenuArtsSet_refreshArtsInfo(artsList);
    } else {
        ArtsTable_pageUp((SArts322BC*)&artsList->mSubObj174);
        CMenuArtsSet_refreshArtsInfo(artsList);
    }
    playUISound(1);
}

// Cursor-down handler: mirror of CMenuArtsSet_slotCursorUp but stepping the arts cursor
// forwards (ArtsSlotCursor_moveDown) and paging the list down (ArtsTable_pageDown).
void CMenuArtsSet_slotCursorDown(CArtsList* artsList) {
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return;
    if (artsList->mSubObj148.field_0x23 == 0) return;
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) return;
    if (artsList->mSubObj148.field_0x27 != 0) {
        if (isPaneVisible(((nw4r::lyt::Layout*)artsList->mSubObj148.field_0x08)->GetRootPane()) != 0) {
            ArtsSlotCursor_moveDown((SArtsSub8022FA58*)&artsList->mSubObj148, artsList->mSubObj148.field_0x27);
            CMenuArtsSet_refreshArtsInfo(artsList);
        } else {
            ArtsTable_pageDown((SArts322BC*)&artsList->mSubObj174);
            CMenuArtsSet_refreshArtsInfo(artsList);
        }
    } else if (artsList->mSubObj148.field_0x22 != 0) {
        ArtsSlotCursor_moveDown((SArtsSub8022FA58*)&artsList->mSubObj148, artsList->mSubObj174.field_0x12D);
        CMenuArtsSet_refreshArtsInfo(artsList);
    } else {
        ArtsTable_pageDown((SArts322BC*)&artsList->mSubObj174);
        CMenuArtsSet_refreshArtsInfo(artsList);
    }
    playUISound(1);
}

// Arts-menu idle/advance handler: dispatch on the sub-object busy states.
// While the syswin or arts-info window is armed, drive its progress;
// otherwise handle the list-cursor busy flags (0x2A1 / 0x16F) or the armed
// window state (0x2A6/0x16B), playing the advance sound (6) on each menu
// step. The sound is shared by the 0x16B body and the 0x2A6-clear path;
// the 0x16B-clear path exits without it (retail L_80235FA0 block).
void CMenuArtsSet_advanceIdle(CArtsList* artsList) {
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) {
        if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isActive() != 0) {
            reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->advancePhase3();
            artsList->field_0x2A6 = 0;
        }
        return;
    }
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) {
        if (CArtsInfo_GetFlag49(&artsList->mSubObj74) != 0) {
            CArtsInfo_ToStateA(&artsList->mSubObj74);
            artsList->field_0x2A6 = 0;
        }
        return;
    }
    if (artsList->mSubObj174.field_0x12D != 0) {
        ArtsTable_toggleBusyPanes((SArts32888*)(SArts322BC*)&artsList->mSubObj174);
        if (artsList->mSubObj174.field_0x22 != 0) {
            artsList->mSubObj174.field_0x22 = 0;
            ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
        }
        playUISound(6);
        return;
    }
    if (artsList->mSubObj148.field_0x27 != 0) {   // absolute 0x16F busy flag
        ArtsBusyPane_toggle((SArts313E0*)&artsList->mSubObj148);
        if (artsList->mSubObj174.field_0x22 != 0) {
            ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 0);
        }
        playUISound(6);
        return;
    }
    if (artsList->field_0x2A6 != 0) {
        if (artsList->mSubObj148.field_0x23 == 0) {   // absolute 0x16B armed flag
            return;   // 0x16B clear: no sound, exit
        }
        ArtsBusyPane_showPrimary((SArts30D18*)&artsList->mSubObj148);
            artsList->mSubObj174.field_0x22 = 1;
            ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
            artsList->field_0x2A6 = 0;
            CMenuArtsSet_refreshArtsInfo(artsList);
    }
    playUISound(6);
}

// Arts-menu per-frame advance: dispatch on the help-window / arts-info /
// list busy states and the 0x16A/0x16F mode flags, arming help strings or
// stepping the 0x174 list as each state resolves. The final help-id dispatch
// is duplicated in retail (once for a valid selection key, once for key -1),
// so it is written out twice here instead of being shared.
void artsDriveMenu(CArtsList* artsList) {
    // NOTE: no persistent SArts34D14* local - retail keeps r29/r30 free for
    // the per-block cursor/matched locals instead of a cached cast pointer.
    if (artsList->field_0x2C != 3) return;
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) {
        if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isActive() != 0) {
            reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->advancePhase3();
            artsList->field_0x2A6 = 0;
            playUISound(3);
        }
        return;
    }
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) {
        if (CArtsInfo_GetFlag49(&artsList->mSubObj74) != 0) {
            if (CArtsInfo_IsCursorZero(&artsList->mSubObj74) != 0) {
                if (((SArts34D14*)artsList)->field_0x16A != 0) {
                    // Result of artsGetRowPct feeds artsShiftProg directly
                    // (zero-extended into the argument register, no temp).
                    artsShiftProg((SArtsSub8022FA58*)&artsList->mSubObj124,
                                  artsGetRowPct((SArts322BC*)&artsList->mSubObj174,
                                                artsReadSelId((SArtsSub8022FA58*)&artsList->mSubObj148)));
                    ArtsTable_bumpUsage((SArts322BC*)&artsList->mSubObj174,
                                  artsReadSelId((SArtsSub8022FA58*)&artsList->mSubObj148));
                } else {
                    artsShiftProg((SArtsSub8022FA58*)&artsList->mSubObj124,
                                  artsGetRowPct((SArts322BC*)&artsList->mSubObj174, -1));
                    ArtsTable_bumpUsage((SArts322BC*)&artsList->mSubObj174, -1);
                }
                playUISound(0x96);
                CArtsInfo_ToStateC(&artsList->mSubObj74);
            } else {
                playUISound(6);
                CArtsInfo_ToStateA(&artsList->mSubObj74);
            }
            artsList->field_0x2A6 = 0;
            artsList->field_0x31 = 0;
            artsList->field_0x2C = 6;
        }
        return;
    }
    if (artsList->mSubObj174.field_0x12D != 0) {
        if ((s8)((SArts34D14*)artsList)->field_0x168 == 4) return;
        ArtsTable_toggleBusyPanes((SArts32888*)(SArts322BC*)&artsList->mSubObj174);
        artsList->mSubObj174.field_0x22 = 0;
        ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
        // u32 cursor: masked once on assignment, compared directly after.
        u32 cur = ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174);
        if (cur == (u8)artsReadSelId((SArtsSub8022FA58*)&artsList->mSubObj148)) {
            playUISound(6);
            return;
        }
        artsClaimSlot((SArtsSub8022FA58*)&artsList->mSubObj148, ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174));
        CMenuArtsSet_refreshArtsInfo(artsList);
        playUISound(0x15);
        return;
    }
    if (artsList->mSubObj148.field_0x27 != 0) {   // abs 0x16F busy flag
        if ((s8)((SArts34D14*)artsList)->field_0x168 == 4) return;
        int matched = 0;
        u32 cur = ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174);
        if (cur == (u8)artsReadSelId((SArtsSub8022FA58*)&artsList->mSubObj148) &&
            isPaneVisible(
                ((SArts313E0*)&artsList->mSubObj148)
                    ->field_0x14->GetRootPane()) == 0) {
            matched = 1;
        }
        if (matched == 0) {
            if (artsList->mSubObj174.field_0x22 != 0) {
                artsClaimSlot((SArtsSub8022FA58*)&artsList->mSubObj148,
                              ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174));
            } else {
                artsClaimSlot((SArtsSub8022FA58*)&artsList->mSubObj148, -1);
            }
        }
        ArtsBusyPane_toggle((SArts313E0*)&artsList->mSubObj148);
        artsList->mSubObj174.field_0x22 = 0;
        ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
        if (matched == 0) {
            CMenuArtsSet_refreshArtsInfo(artsList);
            playUISound(0x15);
            return;
        }
        playUISound(6);
        return;
    }
    if (artsList->field_0x2A6 != 0) {
        if (artsList->mSubObj148.field_0x23 == 0) return;   // abs 0x16B armed flag
        artsList->mSubObj148.field_0x23 = 0;                // abs 0x16B
        artsList->mSubObj174.field_0x22 = 1;
        ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
        artsList->field_0x2A6 = 0;
        artsClaimSlot((SArtsSub8022FA58*)&artsList->mSubObj148, ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174));
        CMenuArtsSet_refreshArtsInfo(artsList);
        playUISound(0x15);
        return;
    }
    if (((SArts34D14*)artsList)->field_0x16A != 0) {
        // Signed-typed read: retail emits cmpi (not cmpli) for this check.
        if ((s8)((SArts34D14*)artsList)->field_0x168 == 4) {
            CMenuArtsSet_confirmLockedArt(artsList);
            return;
        }
        u8 key = artsReadSelId((SArtsSub8022FA58*)&artsList->mSubObj148);
        if (key == 0) return;
        if (ArtsTable_getRowValue((SArts322BC*)(SArts322BC*)&artsList->mSubObj174, key) >= 10) {
            char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                       lbl_eu_8050AC70 + 0x5b, 0x35);
            reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->setKindContent(reinterpret_cast<char*>(name), 0);
            reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->applyKind(1);
            reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->openPhase1();
        } else if (ArtsTable_isRowSelectable((SArts322BC*)(SArts322BC*)&artsList->mSubObj174, key) != 0) {
            // Selectable entry: pick the help id from the learn-state table.
            u16 id;
            if (sArtsDemoModeFlag[0] == 0 &&
                ArtsCharList_getId((SArtsSub8022FA58*)&artsList->mSubObj124,
                              ((SArts34D14*)artsList)->mSubObj124.field_0x14) == 1) {
                id = 0x38;
            } else {
                id = 0x36;
                if (ArtsTable_getRowValue((SArts322BC*)(SArts322BC*)&artsList->mSubObj174, key) == 7)
                    id = 0x37;
            }
            char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                       lbl_eu_8050AC70 + 0x5b, id);
            reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->setKindContent(reinterpret_cast<char*>(name), 0);
            reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->applyKind(1);
            reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->openPhase1();
        } else {
            u16 pct = artsGetRowPct((SArts322BC*)(SArts322BC*)&artsList->mSubObj174, key);
            // Retail computes the advance arm as the fall-through (>=).
            if ((u32)ArtsCharList_getProgress((SArtsSub8022FA58*)&artsList->mSubObj124) >=
                pct) {
                CArtsInfo_OpenDetail6(&artsList->mSubObj74);
            } else {
                char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                           lbl_eu_8050AC70 + 0x5b, 0x34);
                reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->setKindContent(reinterpret_cast<char*>(name), 0);
                reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->applyKind(1);
                reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->openPhase1();
            }
        }
        playUISound(3);
        return;
    }
    // Duplicated tail for key -1 (retail does not share this chain).
    if (ArtsTable_getRowValue((SArts322BC*)(SArts322BC*)&artsList->mSubObj174, -1) >= 10) {
        char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                   lbl_eu_8050AC70 + 0x5b, 0x35);
        reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->setKindContent(reinterpret_cast<char*>(name), 0);
        reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->applyKind(1);
        reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->openPhase1();
    } else if (ArtsTable_isRowSelectable((SArts322BC*)(SArts322BC*)&artsList->mSubObj174, -1) != 0) {
        u16 id;
        if (sArtsDemoModeFlag[0] == 0 &&
            ArtsCharList_getId((SArtsSub8022FA58*)&artsList->mSubObj124,
                          ((SArts34D14*)artsList)->mSubObj124.field_0x14) == 1) {
            id = 0x38;
        } else {
            id = 0x36;
            if (ArtsTable_getRowValue((SArts322BC*)(SArts322BC*)&artsList->mSubObj174, -1) == 7)
                id = 0x37;
        }
        char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                   lbl_eu_8050AC70 + 0x5b, id);
        reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->setKindContent(reinterpret_cast<char*>(name), 0);
        reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->applyKind(1);
        reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->openPhase1();
    } else {
        u16 pct = artsGetRowPct((SArts322BC*)(SArts322BC*)&artsList->mSubObj174, -1);
        if ((u32)ArtsCharList_getProgress((SArtsSub8022FA58*)&artsList->mSubObj124) >= pct) {
            CArtsInfo_OpenDetail6(&artsList->mSubObj74);
        } else {
            char* name = BdatTouchStringCell(lbl_eu_8050AC70 + 0x50,
                                       lbl_eu_8050AC70 + 0x5b, 0x34);
            reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->setKindContent(reinterpret_cast<char*>(name), 0);
            reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->applyKind(1);
            reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->openPhase1();
        }
    }
    playUISound(3);
}

// Arts-menu advance (page-down): when the menu is idle (0x2A6/0x2A1/0x16F
// clear, CArtsInfo inactive, state 3, 0x124 sub-object armed at 0x16), step
// the list cursor with ArtsCharList_selectNext, drive both list sub-panels with the
// current entry, refresh the driver state, and play the advance sound.
void artsStepAhead(CArtsList* artsList) {
    if (artsList->field_0x2A6 != 0) return;
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return;
    if (artsList->field_0x2C != 3) return;
    if (artsList->mSubObj124.field_0x16 == 0) return;
    if (artsList->mSubObj174.field_0x12D != 0) return;
    if (artsList->mSubObj148.field_0x27 != 0) return;
    ArtsCharList_selectNext((SArtsSub8022FA58*)&artsList->mSubObj124);
    u8 v = ArtsCharList_getId((SArtsSub8022FA58*)&artsList->mSubObj124, artsList->mSubObj124.field_0x14);
    artsSyncSlots((SArtsSub8022FA58*)&artsList->mSubObj148, v);
    v = ArtsCharList_getId((SArtsSub8022FA58*)&artsList->mSubObj124, artsList->mSubObj124.field_0x14);
    artsFillTable((SArts322BC*)&artsList->mSubObj174, v);
    CMenuArtsSet_refreshArtsInfo(artsList);
    playUISound(10);
}

// Twin of artsStepAhead but stepping the cursor with artsGoPrevItem
// (backwards instead of forwards).
// Scroll-down input handler (cursor-back twin of artsStepAhead): guarded by
// the shared busy flags, then step the arts cursor back and refresh both
// list sub-panels with the entry under the new cursor.
void CMenuArtsSet_selectPrevChar(CArtsList* artsList) {
    if (artsList->field_0x2A6 != 0) return;
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return;
    if (artsList->field_0x2C != 3) return;
    if (artsList->mSubObj124.field_0x16 == 0) return;
    if (artsList->mSubObj174.field_0x12D != 0) return;
    if (artsList->mSubObj148.field_0x27 != 0) return;
    artsGoPrevItem((SArtsSub8022FA58*)&artsList->mSubObj124);
    u8 v = ArtsCharList_getId((SArtsSub8022FA58*)&artsList->mSubObj124, artsList->mSubObj124.field_0x14);
    artsSyncSlots((SArtsSub8022FA58*)&artsList->mSubObj148, v);
    v = ArtsCharList_getId((SArtsSub8022FA58*)&artsList->mSubObj124, artsList->mSubObj124.field_0x14);
    artsFillTable((SArts322BC*)&artsList->mSubObj174, v);
    CMenuArtsSet_refreshArtsInfo(artsList);
    playUISound(10);
}

// Arts-list confirm: when the menu is idle and the current arts entry
// (index 0x138) is the locked arts id (1), arm the window if the arts
// manager reports the entry unavailable, else toggle the shared
// availability byte, refresh both list sub-panels with the entry, and play
// the confirm sound.
void CMenuArtsSet_armSysWin(CArtsList* artsList); // defined below (window-arm chain)
void CMenuArtsSet_confirmLockedArt(CArtsList* artsList) {
    if (artsList->field_0x2A6 != 0) return;
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return;
    if (artsList->mSubObj174.field_0x12D != 0) return;
    if (artsList->mSubObj148.field_0x27 != 0) return;
    u8 v = ArtsCharList_getId((SArtsSub8022FA58*)&artsList->mSubObj124, artsList->mSubObj124.field_0x14);
    if (v != 1) return;
    if (CtrlObjectParam_GetCurrentRowKey(CtrlObjectParam_GetCharEntry(1)) != 0) return;
    if (ArtsSlot_isWindowEmpty((SArtsSub8022FA58*)&artsList->mSubObj148) != 0) {
        CMenuArtsSet_armSysWin(artsList);
        return;
    }
    sArtsDemoModeFlag[0] = (sArtsDemoModeFlag[0] ^ 1) != 0;
    artsSyncSlots((SArtsSub8022FA58*)&artsList->mSubObj148, v);
    artsFillTable((SArts322BC*)&artsList->mSubObj174, v);
    CMenuArtsSet_refreshArtsInfo(artsList);
    playUISound(0xA);
}

// Scroll-up input handler: guarded by the shared busy flags plus the
// 0x168 mode / 0x16A flag pair, skip when the current entry is the locked
// arts id while the byte-table gate is clear, then play either the
// list-end sound or the move sound, reset the sub-list, and refresh.
void CMenuArtsSet_resetSubList(CArtsList* artsList) {
    if (artsList->field_0x2A6 != 0) return;
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return;
    SArts34D14* ext = (SArts34D14*)artsList;
    if (ext->field_0x16A == 0) return;                 // abs 0x16A
    if ((s8)ext->field_0x168 == 4) return;             // abs 0x168 (signed cmp)
    if (artsList->mSubObj174.field_0x12D != 0) return;
    if (artsList->mSubObj148.field_0x27 != 0) return;
    u8 v = ArtsCharList_getId((SArtsSub8022FA58*)&artsList->mSubObj124, artsList->mSubObj124.field_0x14);
    // Byte-table probe: retail fuses tbl[0] into lbz @sda21(r0), r0 being the
    // dead index register left over from the (v == 1) test.
    if (v == 1 && sArtsDemoModeFlag[0] == 0) return;
    if (artsReadSelId((SArtsSub8022FA58*)&artsList->mSubObj148) != 0) {
        playUISound(0x77);
    } else {
        playUISound(5);
    }
    artsClaimSlot((SArtsSub8022FA58*)&artsList->mSubObj148, 0);
    CMenuArtsSet_refreshArtsInfo(artsList);
}

void CArtsList::CMenuArtsSet_setArmedFlag(u8 val) { mSubObj124.field_0x15 = val; }

u32 CArtsList::CMenuArtsSet_isSlotWindowEmpty() { return ArtsSlot_isWindowEmpty((SArtsSub8022FA58*)&mSubObj148); }

// Arm the CSysWin sub-object with a new label pair and mark the 0x2A6 flag.
// Guarded by the syswin/info busy checks; the string pair is built from the
// shared arts archive path base (lbl_eu_8050AC70).
void CMenuArtsSet_armSysWin(CArtsList* artsList) {
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) return;
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return;
    char* base = lbl_eu_8050AC70;
    char* name = BdatTouchStringCell(base + 0x50, base + 0x5b, 0x3c);
    reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->setKindContent(reinterpret_cast<char*>(name), 0);
    reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->applyKind(1);
    reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->openPhase1();
    artsList->field_0x2A6 = 1;
}

// Arts-menu confirm handler: when the arts-info window is idle, branch on
// the 0x16A armed flag and the 0x2A1 busy flag. In the armed state, check
// whether the current list entry (ArtsTable_getSelectedId on the 0x174 list) matches
// the selected arts entry (artsReadSelId on the 0x148 sub-object) and the
// entry pane is hidden - if so, mark it matched and, when matched, re-arm
// via ArtsBusyPane_toggle + artsClaimSlot. When 0x16A is clear or 0x2A1 is set,
// toggle the 0x2A1 busy state through ArtsTable_toggleBusyPanes on the 0x174 list
// object and either re-arm (entries differ) or re-show the entry pane.
void CMenuArtsSet_confirmSelect(CArtsList* artsList) {
    u32 cur;
    int matched;
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) return;
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return;
    if (artsList->mSubObj148.field_0x22 != 0 && artsList->mSubObj174.field_0x12D == 0) {
        if (artsList->mSubObj148.field_0x20 == 4) return;
        if (artsList->mSubObj148.field_0x27 != 0) {
            matched = 0;
            cur = ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174);
            u8 r = artsReadSelId((SArtsSub8022FA58*)&artsList->mSubObj148);
            if (r == cur) {
                if (isPaneVisible(((SArts313E0*)&artsList->mSubObj148)
                                      ->field_0x14->GetRootPane()) == 0) {
                    matched = 1;
                }
            }
            if (matched == 0) {
                if (artsList->mSubObj174.field_0x22 != 0) {
                    artsClaimSlot((SArtsSub8022FA58*)&artsList->mSubObj148, ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174));
                } else {
                    artsClaimSlot((SArtsSub8022FA58*)&artsList->mSubObj148, 0xFFFFFFFF);
                }
            }
            ArtsBusyPane_toggle((SArts313E0*)&artsList->mSubObj148);
            artsList->mSubObj174.field_0x22 = 0;
            ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
            if (matched == 0) {
                CMenuArtsSet_refreshArtsInfo(artsList);
                playUISound(0x15);
            } else {
                playUISound(6);
            }
            return;
        }
        ArtsBusyPane_toggle((SArts313E0*)&artsList->mSubObj148);
        playUISound(2);
        return;
    }
    if (artsList->mSubObj174.field_0x12D != 0) {
        if (artsList->mSubObj148.field_0x20 == 4) return;
        ArtsTable_toggleBusyPanes((SArts32888*)(SArts322BC*)&artsList->mSubObj174);
        artsList->mSubObj174.field_0x22 = 0;
        ArtsTableCursor_refresh((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
        cur = ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174);
        u8 r = artsReadSelId((SArtsSub8022FA58*)&artsList->mSubObj148);
        if (r == cur) {
            playUISound(6);
            return;
        }
        artsClaimSlot((SArtsSub8022FA58*)&artsList->mSubObj148, ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174));
        CMenuArtsSet_refreshArtsInfo(artsList);
        playUISound(0x15);
        return;
    }
    ArtsTable_toggleBusyPanes((SArts32888*)(SArts322BC*)&artsList->mSubObj174);
    ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 1);
    ArtsSlotCursor_clampFromEmpty((SArtsSub8022FA58*)&artsList->mSubObj148);
    CMenuArtsSet_refreshArtsInfo(artsList);
    playUISound(2);
}

int CMenuArtsSet_isListBusy(CArtsList* artsList) {
    if (artsList->mSubObj148.field_0x27 != 0) {
        return 1;
    }
    return artsList->mSubObj174.field_0x12D;
}

int CMenuArtsSet_isLockedArtOpen(SArts34D14* obj) {
    if (obj->field_0x16A == 0) return 0;
    if ((int)obj->field_0x168 != 4) return 0;
    u8 v = ArtsCharList_getId(&obj->mSubObj124, obj->mSubObj124.field_0x14);
    if (v != 1) return 0;
    return CtrlObjectParam_GetCurrentRowKey((void*)CtrlObjectParam_GetCharEntry(v)) == 0;
}

int CMenuArtsSet_isDemoLockedArt(SArts34D14* obj) {
    // Retail loads sArtsDemoModeFlag[0] (fused lbz @sda21(r0); the r0 there is
    // the dead index register, not the subscript - PPC d-forms cannot encode
    // SDA base + variable index). Equivalent since r==1 and tbl[1..7]==0.
    int ret = 0;
    u8 r = ArtsCharList_getId(&obj->mSubObj124, obj->mSubObj124.field_0x14);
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
u32 CMenuArtsSet_getHelpMode(CArtsList* artsList) {
    if (reinterpret_cast<CSysWin*>(&artsList->mSysWinE8)->isOpened() != 0) return 0;
    if (CArtsInfo_IsStateGE6(&artsList->mSubObj74) != 0) return 0;
    if (artsList->mSubObj124.field_0x15 != 0) return 0x42;
    if (CMenuArtsSet_isListBusy(artsList) != 0) return 0x40;
    int more = code80135FDC_getByte_64077() > 1;
    if (artsList->mSubObj148.field_0x22 != 0) {          // abs 0x16A
        if (artsReadSelId((SArtsSub8022FA58*)&artsList->mSubObj148) == 0) {
            u8 r = 0x49;
            if (more) r = 0x48;
            return r;
        }
        if ((int)((SArts34D14*)artsList)->field_0x168 != 4) {  // abs 0x168
            if (CMenuArtsSet_isDemoLockedArt((SArts34D14*)artsList) != 0) {
                u8 r = 0x47;
                if (more) r = 0x46;
                return r;
            }
            u8 r = 0x41;
            if (more) r = 0x3F;
            return r;
        }
        if (CMenuArtsSet_isLockedArtOpen((SArts34D14*)artsList) != 0) {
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
void CMenuArtsSet_completeLayoutIn(CArtsList* artsList) {
    if (advanceAnimTransform(artsList->field_0x20, 1.0f) == 0) return;
    artsList->field_0x1C->SetAnimationEnable(artsList->field_0x20, 0);
    artsList->field_0x1C->SetAnimationEnable(artsList->field_0x24, 1);
    artsList->field_0x2C = 2;
    u8 v = ArtsCharList_getId((SArtsSub8022FA58*)&artsList->mSubObj124, artsList->mSubObj124.field_0x14);
    artsFillTable((SArts322BC*)&artsList->mSubObj174, v);
    float vec[3];
    vec[0] = lbl_eu_80668678;
    vec[1] = lbl_eu_8066867C;
    vec[2] = 0.0f;
    reinterpret_cast<CScrollBar*>((u8*)&artsList->mScrollBar)->InitRootPane(reinterpret_cast<const nw4r::math::VEC3*>(vec));
    reinterpret_cast<CScrollBar*>((u8*)&artsList->mScrollBar)->requestScrollIn();
}

void CMenuArtsSet_enterInteract(CArtsList* artsList) {
    if (advanceAnimTransform(artsList->field_0x24, 1.0f) != 0) {
        artsList->field_0x2C = 3;
        artsList->field_0x31 = 1;
        ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 1);
        CMenuArtsSet_refreshArtsInfo(artsList);
    }
}

// State-4 handler: when the layout-in animation has finished, drive both
// sub-panes via the field_0x1C interface, advance the state to 5, reset the
// 0x148 sub-object, and request the scroll bar scroll-out.
void CMenuArtsSet_completeLayoutOut(CArtsList* artsList) {
    float duration = 1.0f;
    if (AnimRewindFrame(artsList->field_0x24, duration) != 0) {
        artsList->field_0x1C->SetAnimationEnable(artsList->field_0x24, 0);
        artsList->field_0x1C->SetAnimationEnable(artsList->field_0x20, 1);
        artsList->field_0x2C = 5;
        ArtsSubCursor_setVisible((SArtsSub8022FA58*)&artsList->mSubObj148, 0);
        artsList->mScrollBar.requestScrollOut();
    }
}

void CMenuArtsSet_finishCloseAnim(SArts3506C* obj) {
    if (AnimRewindFrame(obj->mAnim20, 1.0f) != 0) {
        obj->field_0x31 = 1;
        obj->field_0x2C = 0;
    }
}

void CMenuArtsSet_returnFromInfo(CArtsList* artsList) {
    if (CArtsInfo_GetFlag49(&artsList->mSubObj74) != 0) {
        artsList->field_0x31 = 1;
        artsList->field_0x2C = 3;
        CMenuArtsSet_refreshArtsInfo(artsList);
    }
}

void CMenuArtsSet_markLayoutsReady(SArts35108* obj) {
    if (obj->field_0x1C != 0) {
        obj->field_0x30 = 1;
        obj->field_0x28 = 1;
    }
}

// Refresh the arts-info fields from the active source: pick the selected
// arts id via the 0x124 list cursor, then - depending on the 0x16A/0x16F/
// 0x196/0x2A6 mode flags - read the id/key/percent triple either from the
// 0x148 sub-object or the 0x174 arts table, and store all four into the
// CArtsInfo before refreshing its cursor driver.
void CMenuArtsSet_refreshArtsInfo(CArtsList* artsList) {
    u8 id = 0;   // arts-table row id / sub-object result
    u8 key = 0;  // key byte fed to ArtsTable_getRowValue/artsGetRowPct
    u16 pct = 0; // percent value from artsGetRowPct
    u8 sel = ArtsCharList_getId((SArtsSub8022FA58*)&artsList->mSubObj124,
                           artsList->mSubObj124.field_0x14);
    if (artsList->mSubObj148.field_0x22 != 0) {
        if (artsList->mSubObj148.field_0x27 != 0) {
            if (artsList->mSubObj174.field_0x22 != 0) {
                id = ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174);
                key = ArtsTable_getRowValue((SArts322BC*)&artsList->mSubObj174, -1);
                pct = artsGetRowPct((SArts322BC*)&artsList->mSubObj174, -1);
            } else {
                id = artsReadSelId((SArtsSub8022FA58*)&artsList->mSubObj148);
                key = artsAvailFlag((SArtsSub8022FA58*)&artsList->mSubObj148);
            }
        } else if (artsList->field_0x2A6 != 0) {
            id = ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174);
            key = ArtsTable_getRowValue((SArts322BC*)&artsList->mSubObj174, -1);
            pct = artsGetRowPct((SArts322BC*)&artsList->mSubObj174, -1);
        } else {
            id = artsReadSelId((SArtsSub8022FA58*)&artsList->mSubObj148);
            key = ArtsTable_getRowValue((SArts322BC*)&artsList->mSubObj174, id);
            pct = artsGetRowPct((SArts322BC*)&artsList->mSubObj174, id);
        }
    } else {
        id = ArtsTable_getSelectedId((SArts322BC*)&artsList->mSubObj174);
        key = ArtsTable_getRowValue((SArts322BC*)&artsList->mSubObj174, -1);
        pct = artsGetRowPct((SArts322BC*)&artsList->mSubObj174, -1);
    }
    CArtsInfo_SetCharId(&artsList->mSubObj74, sel);
    CArtsInfo_SetField55(&artsList->mSubObj74, id);
    CArtsInfo_SetField56(&artsList->mSubObj74, key);
    CArtsInfo_SetLevel58(&artsList->mSubObj74, pct);
    CArtsInfo_RefreshIfReady(&artsList->mSubObj74);
    artsRenderRow((SArts327B0*)(SArts322BC*)&artsList->mSubObj174);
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
        static_cast<IDeviceFontInfo*>(CDeviceFont::getFontInfo(1, field_0x1C))->getFont();
    ApplyFontToTxtPanes(pane, font);
    nw4r::ut::PackedFont* text = CUICfManager_getPackedFont9C();
    if (text != 0) {
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x6F, (u32)text);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x336, (u32)text);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x33F, (u32)text);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x348, (u32)text);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x351, (u32)text);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x35A, (u32)text);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x100, (u32)text);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x363, (u32)text);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x36C, (u32)text);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x375, (u32)text);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x37E, (u32)text);
        setLayoutTextBoxFont(field_0x1C,
                                                lbl_eu_8050AC70 + 0x387, (u32)text);
    }
    field_0x1C->SetAnimationEnable(field_0x24, 0);
    field_0x1C->SetAnimationEnable(field_0x20, 1);
    field_0x1C->Animate(0);
    mSubObj124 = SArtsSub8022FA58Short((u32)field_0x1C, (u32)field_0x18);
    artsRebuildUI((SArtsSub8022FA58*)&mSubObj124);
    mSubObj148 = SArts3042C((u32)field_0x1C, (u32)field_0x18);
    ArtsLayoutPair_loadSlots((SArts304C4*)&mSubObj148);
    artsSyncSlots((SArtsSub8022FA58*)&mSubObj148,
                  ArtsCharList_getId((SArtsSub8022FA58*)&mSubObj124, mSubObj124.field_0x14));
    mSubObj174 = SArts319AC((u32)field_0x1C, (u32)field_0x18, (u32)&mScrollBar);
    ArtsTableLayout_load((SArts304C4*)&mSubObj174);
    CMenuArtsSet_markLayoutsReady((SArts35108*)this);
    field_0x14 = 0;
    mMemRegion.validateHeap();
    return 1;
    }
    return 0;
}

