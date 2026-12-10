#define IWORK_EVENT_INLINE_DTOR
// TU for kyoshin/CItemBoxGridSubMenu
// Submenu overlay widget for the item grid screen.

#include "kyoshin/CItemBoxGridSubMenu.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

#include "kyoshin/cf/CfGameManager.hpp"

// C-linkage imports for this TU (playUISound__FUl, getPackedFont__Fv,
// CUICfManager_getArcResourceAccessor,
// drawLayout__FPQ34nw4r3lyt6LayoutPQ34nw4r3lyt8DrawInfoii) come from the
// headers included above; all .sdata2 constants are TU-local literals.

// Forward declarations for functions not in included headers
void TagCopyVec2f(char*, const char*);
extern "C" void writePanePos(nw4r::lyt::Pane* pane, float* size);

CItemBoxGridSubMenu::CItemBoxGridSubMenu() {
    mAccessor = NULL;
    mLayout = NULL;
    mAnimDefault = NULL;
    mRootPane = NULL;
    mTxtBoxA = NULL;
    mTxtBoxB = NULL;
    mTxtBoxC = NULL;
    mIsVisible = 0;
    mIsOpened = 1;
    mAnimState = 0;
    mSubState = 0;
    mSelectedIdx = 0;
}

CItemBoxGridSubMenu::~CItemBoxGridSubMenu() {
}

// Initialization function: loads layout, resources, finds panes
void CItemBoxGridSubMenu::GridSubMenu_InitLayout(nw4r::lyt::ArcResourceAccessor* accessor) {
    mAccessor = accessor;

    buildLayout(&mLayout, accessor, "mf70_cf60_syswin07.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimDefault, mAccessor, "mf70_cf60_syswin07_in.brlan");

    ApplyFontToTxtPanes(mLayout->GetRootPane(),
                        (const nw4r::ut::Font*)((IDeviceFontInfo*)CDeviceFont::getFontInfo(1, mLayout))->getFont());

    u32 color = (u32)getPackedFont();
    setLayoutTextBoxFont(mLayout, "txt_point", color);

    mLayout->SetAnimationEnable(mAnimDefault, true);
    mLayout->Animate(0);

    mRootPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    mTxtBoxA = (nw4r::lyt::TextBox*)mLayout->GetRootPane()->FindPaneByName("txt_slct01", true);
    mTxtBoxB = (nw4r::lyt::TextBox*)mLayout->GetRootPane()->FindPaneByName("txt_slct02", true);
    mTxtBoxC = (nw4r::lyt::TextBox*)mLayout->GetRootPane()->FindPaneByName("txt_slct03", true);

    nw4r::lyt::Pane* collPane = mLayout->GetRootPane()->FindPaneByName("nul_coll", true);
    collPane->SetVisible(false);

    char* str = (char*)BdatTouchStringCell("MNU_kyeassign", "help", 0x2b);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close01", str, 0);

    u16 msgId = BdatGetU16ByTableKey("MNU_kyeassign",
                                     cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1", 0x2b);
    u8* tex = (u8*)MakeTplNameSysFile(msgId);

    TPLPalette* pal = (TPLPalette*)((nw4r::lyt::ArcResourceAccessor*)CUICfManager_getArcResourceAccessor())
                          ->GetResource(0x74696d67, (const char*)tex, 0);
    if (pal != NULL) {
        PaneSetTexPaletteByName(mLayout, "pic_btn01", pal);
        TPLHeader* th = pal->descriptorArray->textureHeader;
        u16 w = th->width;
        u16 h = th->height;
        nw4r::lyt::Pane* picPane = mLayout->GetRootPane()->FindPaneByName("pic_btn01", true);
        if (picPane != NULL) {
            nw4r::lyt::Size sz(w, h);
            writePanePos(picPane, (float*)&sz);
        }
    }
}

// retail: if (field_20) tail drawLayout(*(self+8), drawInfo passthrough, 0, 1)
void CItemBoxGridSubMenu::GridSubMenu_Move() {
    if (mIsVisible) {
        switch (mAnimState) {
        case 1:
            GridSubMenu_FinishOpenAnim();
            break;
        case 3:
            GridSubMenu_RewindSelection();
            break;
        }
        mLayout->Animate(0);
    }
}

void CItemBoxGridSubMenu::GridSubMenu_DrawLayoutGated(void* drawInfo) {
    if (mIsVisible == 0) return;
    drawLayout(mLayout, (nw4r::lyt::DrawInfo*)drawInfo, 0, 1);
}

void CItemBoxGridSubMenu::GridSubMenu_TermLayout() {
    mIsVisible = 0;
    if (mLayout != NULL) {
        delete mLayout;
        mLayout = NULL;
    }
    mAccessor = NULL;
}

int CItemBoxGridSubMenu::GridSubMenu_IsVisibleFlag() {
    return mIsVisible;
}

int CItemBoxGridSubMenu::GridSubMenu_IsOpenedFlag() {
    return mIsOpened;
}

void CItemBoxGridSubMenu::GridSubMenu_BeginOpenAnim() {
    if (mAnimState != 0)
        return;
    if (mSubState == 0)
        return;

    mAnimState = 1;
    mIsOpened = 0;
    mSelectedIdx = 0;
    mIsVisible = 1;
    playUISound(13);
}

// retail: if (field_22 == 2) { field_22 = 3; field_21 = 0; tail playUISound(0xE) }
void CItemBoxGridSubMenu::GridSubMenu_AdvanceState2To3() {
    if (mAnimState == 2) {
        mAnimState = 3;
        mIsOpened = 0;
        playUISound(0xE);
    }
}

void CItemBoxGridSubMenu::GridSubMenu_MoveSelectionPrev() {
    if (mAnimState != 2)
        return;

    switch (mSubState) {
    case 1:
        mSelectedIdx = 0;
        break;
    case 2:
        mSelectedIdx = (unsigned char)(mSelectedIdx - 1);
        if ((signed char)mSelectedIdx < 0)
            mSelectedIdx = 1;
        break;
    case 3:
        mSelectedIdx = (unsigned char)(mSelectedIdx - 1);
        if ((signed char)mSelectedIdx < 0)
            mSelectedIdx = 2;
        break;
    }
}

void CItemBoxGridSubMenu::GridSubMenu_MoveSelectionNext() {
    if (mAnimState != 2)
        return;

    switch (mSubState) {
    case 1:
        mSelectedIdx = 0;
        break;
    case 2:
        mSelectedIdx++;
        if (mSelectedIdx > 1)
            mSelectedIdx = 0;
        break;
    case 3:
        mSelectedIdx++;
        if (mSelectedIdx > 2)
            mSelectedIdx = 0;
        break;
    }
}

void CItemBoxGridSubMenu::GridSubMenu_SetupOptions(int arg) {
    mSubState = 0;
    if (mAnimState != 0) {
        return;
    }

    mSubState = 1;

    SetLayoutSelfText((nw4r::lyt::Layout*)((char*)mTxtBoxA), "", 0);
    SetLayoutSelfText((nw4r::lyt::Layout*)((char*)mTxtBoxB), "", 0);
    SetLayoutSelfText((nw4r::lyt::Layout*)((char*)mTxtBoxC), "", 0);

    if (arg == 10) {
        SetLayoutSelfText((nw4r::lyt::Layout*)((char*)mTxtBoxA), (char*)BdatTouchStringCell("MNU_item", "name", 'A'), 0);
        SetLayoutSelfText((nw4r::lyt::Layout*)((char*)mTxtBoxB), (char*)BdatTouchStringCell("MNU_item", "name", 'C'), 0);
        mSubState = 2;
    } else if (arg == 13) {
        SetLayoutSelfText((nw4r::lyt::Layout*)((char*)mTxtBoxA), (char*)BdatTouchStringCell("MNU_item", "name", '@'), 0);
        SetLayoutSelfText((nw4r::lyt::Layout*)((char*)mTxtBoxB), (char*)BdatTouchStringCell("MNU_item", "name", 'C'), 0);
        mSubState = 2;
    } else {
        SetLayoutSelfText((nw4r::lyt::Layout*)((char*)mTxtBoxA), (char*)BdatTouchStringCell("MNU_item", "name", 'C'), 0);
    }

    nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName("win_slct", true);
    nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName("nul_close01", true);

    switch (mSubState) {
    case 1: {
        nw4r::lyt::Size sz = pane1->GetSize();
        sz.height = 80.0f;
        pane1->SetSize(sz);

        nw4r::math::VEC3 v;
        v.x = 0.0f;
        v.y = 3.0f;
        v.z = 0.0f;
        CBaseCur::SetPaneTranslate(pane2, &v);
        break;
    }
    case 2: {
        nw4r::lyt::Size sz = pane1->GetSize();
        sz.height = 100.0f;
        pane1->SetSize(sz);

        nw4r::math::VEC3 v;
        v.x = 0.0f;
        v.y = -17.0f;
        v.z = 0.0f;
        CBaseCur::SetPaneTranslate(pane2, &v);
        break;
    }
    case 3: {
        nw4r::lyt::Size sz = pane1->GetSize();
        sz.height = 120.0f;
        pane1->SetSize(sz);

        nw4r::math::VEC3 v;
        v.x = 0.0f;
        v.y = -37.0f;
        v.z = 0.0f;
        CBaseCur::SetPaneTranslate(pane2, &v);
        break;
    }
    }
}

// Select one of the three +0x14/+0x18/+0x1C pointers by the sign-extended
// +0x24 index and forward the pair through ScalePaneWorldPos. The VEC3
// destination is r3 and the submenu r4, so this stays a free function.
void GridSubMenu_GetCursorPos(void* self, CItemBoxGridSubMenu* src) {
    nw4r::lyt::Pane* options[3] = { src->mTxtBoxA, src->mTxtBoxB, src->mTxtBoxC };
    nw4r::lyt::Pane* sel = options[(s8)src->mSelectedIdx];
    ScalePaneWorldPos((nw4r::math::VEC3*)self, sel, src->mRootPane,
                      src->mLayout->GetRootPane());
}

// Option count for the current sub-action (+0x23) and selection (+0x24).
u8 GridSubMenu_GetOptionCount(CItemBoxGridSubMenu* self) {
    u8 count = 0;
    switch (self->mSubState) {
    case 1:
        count = 1;
        break;
    case 2:
        switch (self->mSelectedIdx) {
        case 0:
            count = 2;
            break;
        case 1:
            count = 1;
            break;
        }
        break;
    case 3:
        switch (self->mSelectedIdx) {
        case 0:
            count = 2;
            break;
        case 2:
            count = 1;
            break;
        }
        break;
    }
    return count;
}

void CItemBoxGridSubMenu::GridSubMenu_ClearSelection() {
    mSelectedIdx = -1;
}

void CItemBoxGridSubMenu::GridSubMenu_FinishOpenAnim() {
    if (advanceAnimTransform(mAnimDefault, 1.0f) != 0) {
        mAnimState = 2;
        mIsOpened = 1;
    }
}

// When the +0xC sub-object is visible (AnimRewindFrame with the constant),
// reset the selection bytes (descending store order matches the retail).
void CItemBoxGridSubMenu::GridSubMenu_RewindSelection() {
    if (AnimRewindFrame(mAnimDefault, 1.0f)) {
        mAnimState = 0;
        mIsOpened = 1;
        mIsVisible = 0;
    }
}
