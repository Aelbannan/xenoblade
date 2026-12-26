
#include "kyoshin/CItemBoxGridSubMenu.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>

#include "kyoshin/cf/CfGameManager.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

CItemBoxGridSubMenu::CItemBoxGridSubMenu() {
    mAccessor = nullptr;
    mLayout = nullptr;
    mAnimDefault = nullptr;
    mRootPane = nullptr;
    mTxtBoxA = nullptr;
    mTxtBoxB = nullptr;
    mTxtBoxC = nullptr;
    mIsVisible = false;
    mIsOpened = true;
    mAnimState = ANIM_STATE_CLOSED;
    mSubState = 0;
    mSelectedIdx = 0;
}

CItemBoxGridSubMenu::~CItemBoxGridSubMenu() {
}

// Initialization function: loads layout, resources, finds panes
void CItemBoxGridSubMenu::initLayout(nw4r::lyt::ArcResourceAccessor* accessor) {
    mAccessor = accessor;

    buildLayout(&mLayout, accessor, "mf70_cf60_syswin07.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimDefault, mAccessor, "mf70_cf60_syswin07_in.brlan");

    ApplyFontToTxtPanes(mLayout->GetRootPane(),
                        CDeviceFont::getFontInfo(1)->getFont());

    nw4r::ut::PackedFont* font = CUICfManager::getBattleFont01();
    setLayoutTextBoxFont(mLayout, "txt_point", font);

    mLayout->SetAnimationEnable(mAnimDefault, true);
    mLayout->Animate(0);

    mRootPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    mTxtBoxA = (nw4r::lyt::TextBox*)mLayout->GetRootPane()->FindPaneByName("txt_slct01", true);
    mTxtBoxB = (nw4r::lyt::TextBox*)mLayout->GetRootPane()->FindPaneByName("txt_slct02", true);
    mTxtBoxC = (nw4r::lyt::TextBox*)mLayout->GetRootPane()->FindPaneByName("txt_slct03", true);

    nw4r::lyt::Pane* collPane = mLayout->GetRootPane()->FindPaneByName("nul_coll", true);
    collPane->SetVisible(false);

    char* str = BdatTouchStringCell("MNU_kyeassign", "help", 0x2b);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close01", str, nullptr);

    u16 msgId = BdatGetU16ByTableKey("MNU_kyeassign",
                                     cf::CfGameManager::isClassicController(-1) ? "fileID_2" : "fileID_1", 0x2b);
    char* texName = MakeTplNameSysFile(msgId);

    TPLPalette* pal = static_cast<TPLPalette*>(
        CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
    if (pal != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_btn01", pal);
        TPLHeader* th = pal->descriptorArray->textureHeader;
        u16 w = th->width;
        u16 h = th->height;
        nw4r::lyt::Pane* picPane = mLayout->GetRootPane()->FindPaneByName("pic_btn01", true);
        if (picPane != nullptr) {
            nw4r::lyt::Size sz(w, h);
            picPane->SetSize(sz);
        }
    }
}

void CItemBoxGridSubMenu::move() {
    if (mIsVisible) {
        switch (mAnimState) {
        case ANIM_STATE_OPENING:
            advanceOpen();
            break;
        case ANIM_STATE_CLOSING:
            advanceClose();
            break;
        }
        mLayout->Animate(0);
    }
}

void CItemBoxGridSubMenu::draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (!mIsVisible) return;
    drawLayout(mLayout, drawInfo, 0, 1);
}

void CItemBoxGridSubMenu::termLayout() {
    mIsVisible = false;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    mAccessor = nullptr;
}

bool CItemBoxGridSubMenu::isVisible() {
    return mIsVisible;
}

bool CItemBoxGridSubMenu::isOpened() {
    return mIsOpened;
}

void CItemBoxGridSubMenu::beginOpen() {
    if (mAnimState != ANIM_STATE_CLOSED)
        return;
    if (mSubState == 0)
        return;

    mAnimState = ANIM_STATE_OPENING;
    mIsOpened = false;
    mSelectedIdx = 0;
    mIsVisible = true;
    playUISound(13);
}

void CItemBoxGridSubMenu::beginClose() {
    if (mAnimState == ANIM_STATE_OPEN) {
        mAnimState = ANIM_STATE_CLOSING;
        mIsOpened = false;
        playUISound(0xE);
    }
}

void CItemBoxGridSubMenu::selectPrev() {
    if (mAnimState != ANIM_STATE_OPEN)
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

void CItemBoxGridSubMenu::selectNext() {
    if (mAnimState != ANIM_STATE_OPEN)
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

void CItemBoxGridSubMenu::setupOptions(int itemKind) {
    mSubState = 0;
    if (mAnimState != ANIM_STATE_CLOSED) {
        return;
    }

    mSubState = 1;

    SetLayoutSelfText(mTxtBoxA, "", nullptr);
    SetLayoutSelfText(mTxtBoxB, "", nullptr);
    SetLayoutSelfText(mTxtBoxC, "", nullptr);

    switch (itemKind) {
    case ITEM_KIND_COLLECT:
        SetLayoutSelfText(mTxtBoxA, BdatTouchStringCell("MNU_item", "name", 'A'), nullptr);
        SetLayoutSelfText(mTxtBoxB, BdatTouchStringCell("MNU_item", "name", 'C'), nullptr);
        mSubState = 2;
        break;
    case ITEM_KIND_ARTS:
        SetLayoutSelfText(mTxtBoxA, BdatTouchStringCell("MNU_item", "name", '@'), nullptr);
        SetLayoutSelfText(mTxtBoxB, BdatTouchStringCell("MNU_item", "name", 'C'), nullptr);
        mSubState = 2;
        break;
    default:
        SetLayoutSelfText(mTxtBoxA, BdatTouchStringCell("MNU_item", "name", 'C'), nullptr);
        break;
    }

    nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName("win_slct", true);
    nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName("nul_close01", true);

    switch (mSubState) {
    case 1: {
        nw4r::lyt::Size sz = pane1->GetSize();
        sz.height = 80.0f;
        pane1->SetSize(sz);

        pane2->SetTranslate(nw4r::math::VEC3(0.0f, 3.0f, 0.0f));
        break;
    }
    case 2: {
        nw4r::lyt::Size sz = pane1->GetSize();
        sz.height = 100.0f;
        pane1->SetSize(sz);

        pane2->SetTranslate(nw4r::math::VEC3(0.0f, -17.0f, 0.0f));
        break;
    }
    case 3: {
        nw4r::lyt::Size sz = pane1->GetSize();
        sz.height = 120.0f;
        pane1->SetSize(sz);

        pane2->SetTranslate(nw4r::math::VEC3(0.0f, -37.0f, 0.0f));
        break;
    }
    }
}

// Position of the selected answer on the screen.
nw4r::math::VEC3 CItemBoxGridSubMenu::getCursorPos() {
    nw4r::lyt::Pane* options[3] = { mTxtBoxA, mTxtBoxB, mTxtBoxC };
    nw4r::lyt::Pane* sel = options[(s8)mSelectedIdx];
    return ScalePaneWorldPos(sel, mRootPane,
                      mLayout->GetRootPane());
}

// Number of answers for the current question.
u8 CItemBoxGridSubMenu::getOptionCount() {
    u8 count = 0;
    switch (mSubState) {
    case 1:
        count = 1;
        break;
    case 2:
        switch (mSelectedIdx) {
        case 0:
            count = 2;
            break;
        case 1:
            count = 1;
            break;
        }
        break;
    case 3:
        switch (mSelectedIdx) {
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

void CItemBoxGridSubMenu::clearSelection() {
    mSelectedIdx = -1;
}

void CItemBoxGridSubMenu::advanceOpen() {
    if (advanceAnimTransform(mAnimDefault, 1.0f) != 0) {
        mAnimState = ANIM_STATE_OPEN;
        mIsOpened = true;
    }
}

// When the closing animation has ended, the window is closed.
void CItemBoxGridSubMenu::advanceClose() {
    if (AnimRewindFrame(mAnimDefault, 1.0f)) {
        mAnimState = ANIM_STATE_CLOSED;
        mIsOpened = true;
        mIsVisible = false;
    }
}
