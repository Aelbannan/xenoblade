
#include "kyoshin/CItemBoxGridSubMenu.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include <types.h>

#include "kyoshin/cf/CfGameManager.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

CItemBoxGridSubMenu::CItemBoxGridSubMenu() {
    mAccessor = nullptr;
    mLayout = nullptr;
    mAnimIn = nullptr;
    mRootPane = nullptr;
    mOptionText1 = nullptr;
    mOptionText2 = nullptr;
    mOptionText3 = nullptr;
    mIsVisible = false;
    mIsIdle = true;
    mAnimState = ANIM_STATE_CLOSED;
    mOptionCount = 0;
    mSelectedIdx = 0;
}

CItemBoxGridSubMenu::~CItemBoxGridSubMenu() {
}

void CItemBoxGridSubMenu::initLayout(nw4r::lyt::ArcResourceAccessor* accessor) {
    mAccessor = accessor;

    buildLayout(&mLayout, accessor, "mf70_cf60_syswin07.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimIn, mAccessor, "mf70_cf60_syswin07_in.brlan");

    ApplyFontToTxtPanes(mLayout->GetRootPane(),
                        CDeviceFont::getFontInfo(1)->getFont());

    nw4r::ut::PackedFont* font = CUICfManager::getBattleFont01();
    setLayoutTextBoxFont(mLayout, "txt_point", font);

    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);

    mRootPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    mOptionText1 = (nw4r::lyt::TextBox*)mLayout->GetRootPane()->FindPaneByName("txt_slct01", true);
    mOptionText2 = (nw4r::lyt::TextBox*)mLayout->GetRootPane()->FindPaneByName("txt_slct02", true);
    mOptionText3 = (nw4r::lyt::TextBox*)mLayout->GetRootPane()->FindPaneByName("txt_slct03", true);

    nw4r::lyt::Pane* collPane = mLayout->GetRootPane()->FindPaneByName("nul_coll", true);
    collPane->SetVisible(false);

    char* str = BdatGetStrByTableKey("MNU_kyeassign", "help", 0x2b);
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

bool CItemBoxGridSubMenu::isIdle() {
    return mIsIdle;
}

void CItemBoxGridSubMenu::beginOpen() {
    if (mAnimState != ANIM_STATE_CLOSED)
        return;
    if (mOptionCount == 0)
        return;

    mAnimState = ANIM_STATE_OPENING;
    mIsIdle = false;
    mSelectedIdx = 0;
    mIsVisible = true;
    playUISound(13);
}

void CItemBoxGridSubMenu::beginClose() {
    if (mAnimState == ANIM_STATE_OPEN) {
        mAnimState = ANIM_STATE_CLOSING;
        mIsIdle = false;
        playUISound(0xE);
    }
}

void CItemBoxGridSubMenu::selectPrev() {
    if (mAnimState != ANIM_STATE_OPEN)
        return;

    switch (mOptionCount) {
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

    switch (mOptionCount) {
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
    mOptionCount = 0;
    if (mAnimState != ANIM_STATE_CLOSED) {
        return;
    }

    mOptionCount = 1;

    SetLayoutSelfText(mOptionText1, "", nullptr);
    SetLayoutSelfText(mOptionText2, "", nullptr);
    SetLayoutSelfText(mOptionText3, "", nullptr);

    switch (itemKind) {
    case ITEM_KIND_COLLECT:
        SetLayoutSelfText(mOptionText1, BdatGetStrByTableKey("MNU_item", "name", 'A'), nullptr);
        SetLayoutSelfText(mOptionText2, BdatGetStrByTableKey("MNU_item", "name", 'C'), nullptr);
        mOptionCount = 2;
        break;
    case ITEM_KIND_ARTS:
        SetLayoutSelfText(mOptionText1, BdatGetStrByTableKey("MNU_item", "name", '@'), nullptr);
        SetLayoutSelfText(mOptionText2, BdatGetStrByTableKey("MNU_item", "name", 'C'), nullptr);
        mOptionCount = 2;
        break;
    default:
        SetLayoutSelfText(mOptionText1, BdatGetStrByTableKey("MNU_item", "name", 'C'), nullptr);
        break;
    }

    nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()->FindPaneByName("win_slct", true);
    nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()->FindPaneByName("nul_close01", true);

    switch (mOptionCount) {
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

// Position of the selected option on the screen.
nw4r::math::VEC3 CItemBoxGridSubMenu::getCursorPos() {
    nw4r::lyt::Pane* options[3] = { mOptionText1, mOptionText2, mOptionText3 };
    nw4r::lyt::Pane* sel = options[(s8)mSelectedIdx];
    return ScalePaneWorldPos(sel, mRootPane,
                      mLayout->GetRootPane());
}

// What the selected option does; the last option always throws the item away.
u8 CItemBoxGridSubMenu::getChosenAction() {
    u8 action = ACTION_NONE;
    switch (mOptionCount) {
    case 1:
        action = ACTION_THROW_AWAY;
        break;
    case 2:
        switch (mSelectedIdx) {
        case 0:
            action = ACTION_USE;
            break;
        case 1:
            action = ACTION_THROW_AWAY;
            break;
        }
        break;
    case 3:
        switch (mSelectedIdx) {
        case 0:
            action = ACTION_USE;
            break;
        case 2:
            action = ACTION_THROW_AWAY;
            break;
        }
        break;
    }
    return action;
}

void CItemBoxGridSubMenu::clearSelection() {
    mSelectedIdx = -1;
}

void CItemBoxGridSubMenu::advanceOpen() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mAnimState = ANIM_STATE_OPEN;
        mIsIdle = true;
    }
}

void CItemBoxGridSubMenu::advanceClose() {
    if (AnimRewindFrame(mAnimIn, 1.0f)) {
        mAnimState = ANIM_STATE_CLOSED;
        mIsIdle = true;
        mIsVisible = false;
    }
}
