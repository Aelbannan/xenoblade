
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/cf/CfBdat.hpp"

#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include <types.h>
#include <nw4r/ut/ut_PackedFont.h>

#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <nw4r/lyt.h>
#include <stdio.h>
#include "revolution/gx/GXPixel.h"
#include "decomp.h"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CErrMes.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/menu/CMenuItem.hpp"
#include "kyoshin/CQuestData.hpp"

// TEV colours of the text panes: labels, values, and the gem marks or rank in txt_numNN. name-guess
CMenuGetItemColor gItemMultiLabelBlack(0, 0, 0, 0);
CMenuGetItemColor gItemMultiLabelWhite(0, 0, 0, 0);
CMenuGetItemColor gItemMultiLabelMutedBlack(0x80, 0x80, 0x80, 0);
CMenuGetItemColor gItemMultiLabelMutedWhite(0x80, 0x80, 0x80, 0);
CMenuGetItemColor gItemMultiValueBlack(0, 0, 0, 0);
CMenuGetItemColor gItemMultiValueWhite(0, 0, 0, 0);
CMenuGetItemColor gItemMultiValueMutedBlack(0xff, 0xff, 0xfa, 0);
CMenuGetItemColor gItemMultiValueMutedWhite(0x80, 0x80, 0x80, 0);
CMenuGetItemColor gItemMultiNumberBlack(0, 0, 0, 0);
CMenuGetItemColor gItemMultiNumberWhite(0, 0, 0, 0);
CMenuGetItemColor gItemMultiGemSlotMarkBlack(0x12, 0xa3, 0xe7, 0);
CMenuGetItemColor gItemMultiGemSlotMarkWhite(0xff, 0xff, 0xff, 0);
CMenuGetItemColor gItemMultiFixedGemMarkBlack(0xb3, 0x09, 0xc0, 0);
CMenuGetItemColor gItemMultiFixedGemMarkWhite(0xff, 0xff, 0xff, 0);
u32 gItemMultiCloseColor;
CMenuGetItemMulti* gpItemMultiInstance;
BdatHeader* gpItemMultiSkillBdat;

CMenuGetItemMulti::CMenuGetItemMulti(CScn* scn, u32 item0, u32 item1,
                                     u32 item2, u32 item3, bool hasItemData,
                                     bool pauseItemMenu, bool hasSpecialItem)
    : mScn(scn), mAnim(nullptr), mInitialItem0(item0), mInitialItem1(item1),
      mInitialItem2(item2), mInitialItem3(item3), mVisibleItemCount(0),
      mCursor(nullptr), mSystemWindow(0) {
    mCursorIndex = 4;
    mHasSpecialItem = hasSpecialItem;
    mAnswer = 1;
    mOpenItemMenu = 0;
    mHasItemData = hasItemData;
    mMoveState = MOVE_STATE_LOADING;
    field_1FC = 0;
    mPadInputLockout = 0;
    mPauseItemMenuFlag = pauseItemMenu;
    mFileHandle = nullptr;
    mLoadedFileData = nullptr;
    mSlotCursorActive = 0;
    mSlotCursorCol = 0;
    mSlotCursorRow = 0;
    mInitialSpecialItem = hasSpecialItem;
    for (int i = 0; i < 6; i++) {
        mIsFull[i] = false;
        mVisibleEntries[i] = nullptr;
        mVisibleItemIds[i] = 0;
    }
    mItems.mCount = 0;
}

// The items come with their own data instead of four ids.
CMenuGetItemMulti::CMenuGetItemMulti(CScn* scn, const CItemFour& items)
    : mScn(scn), mAnim(nullptr), mInitialItem0(0), mInitialItem1(0), mInitialItem2(0),
      mInitialItem3(0), mVisibleItemCount(0),
      mItems(items), mCursor(nullptr), mSystemWindow(0) {
    mCursorIndex = 4;
    mHasSpecialItem = 0;
    mAnswer = 1;
    mOpenItemMenu = 0;
    mHasItemData = 0;
    mMoveState = MOVE_STATE_LOADING;
    field_1FC = 0;
    mPadInputLockout = 0;
    mPauseItemMenuFlag = 1;
    mFileHandle = nullptr;
    mLoadedFileData = nullptr;
    mSlotCursorActive = 0;
    mSlotCursorCol = 0;
    mSlotCursorRow = 0;
    mInitialSpecialItem = 0;
    for (int i = 0; i < 6; i++) {
        mIsFull[i] = false;
        mVisibleEntries[i] = nullptr;
        mVisibleItemIds[i] = 0;
    }
}

CMenuGetItemMulti::~CMenuGetItemMulti() {
}

void CMenuGetItemMulti::clearSkillBdat() { gpItemMultiSkillBdat = nullptr; }

// name-guess: whether the item fits into the inventory: a free slot, or fewer than 99 of a kind that stacks.
static bool GetItemMulti_CanStoreItem(u16 id, u32 kind) {
    u16 cat = kind != 0 ? kind : BdatGetItemType(id);
    BdatGetItemId(id);
    switch (cat) {
    case ITEM_KIND_WEAPON: case ITEM_KIND_GEM: case ITEM_KIND_HEAD: case ITEM_KIND_BODY: case ITEM_KIND_ARM: case ITEM_KIND_WAIST: case ITEM_KIND_LEGG: case ITEM_KIND_CRYSTAL:
        if (CItemBlock::countEmpty(cat) != 0) {
            return true;
        }
        break;
    case ITEM_KIND_COLLECT: case ITEM_KIND_MATERIAL: case ITEM_KIND_VALUABLE: case ITEM_KIND_ARTS: {
        int count = CItemBlock::countItem(id);
        if (count >= 1) {
            if (count < 99) {
                return true;
            }
        } else if (CItemBlock::countEmpty(cat) != 0) {
            return true;
        }
        break;
    }
    }
    return false;
}

static inline bool GetItemMulti_GetFlag(BdatHeader* table, const char* column, u32 row) {
    return BdatGetU8Direct(table, column, row) != 0;
}

// name-guess: GetGemTexture. The picture of a gem slot by the element of its skill.
static inline void GetGemTexture(void*& texture, u8 element) {
    switch (element) {
    case cf::ELEMENT_NONE:
        texture = CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys00.tpl", nullptr);
        break;
    case cf::ELEMENT_FIRE:
        texture = CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys01.tpl", nullptr);
        break;
    case cf::ELEMENT_WATER:
        texture = CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys02.tpl", nullptr);
        break;
    case cf::ELEMENT_ELECTRIC:
        texture = CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys03.tpl", nullptr);
        break;
    case cf::ELEMENT_ICE:
        texture = CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys04.tpl", nullptr);
        break;
    case cf::ELEMENT_WIND:
        texture = CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys05.tpl", nullptr);
        break;
    case cf::ELEMENT_EARTH:
        texture = CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys06.tpl", nullptr);
        break;
    }
}

// name-guess: CMenuGetItemMulti::SelectNextAnswer
inline void CMenuGetItemMulti::SelectNextAnswer() {
    mAnswer = mAnswer + 1;
    if (mAnswer > 1) {
        mAnswer = 0;
    }
    SetCursorToAnswer();
    playUISound(1);
}

// name-guess: CMenuGetItemMulti::SelectPrevAnswer
inline void CMenuGetItemMulti::SelectPrevAnswer() {
    mAnswer = mAnswer - 1;
    if (mAnswer < 0) {
        mAnswer = 1;
    }
    SetCursorToAnswer();
    playUISound(1);
}

// name-guess: readWindowPad. The buttons for a window with two answers.
static inline void readWindowPad(u32& confirm, u32& cancel, u32& down, u32& up) {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1)) {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                   (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
    } else {
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                   (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
    }
}

// name-guess: CMenuGetItemMulti::OpenQuestion. A window with two answers, the cursor on the second.
inline void CMenuGetItemMulti::OpenQuestion(char* text, char* yes, char* no) {
    mSystemWindow.switchKindPane(2);
    mSystemWindow.setTexts(text, nullptr);
    mSystemWindow.setAnswers(yes, no);
    mSystemWindow.setButtonHelp(0);
    mSystemWindow.open();
    mCursor.SetVisible(0);
    mAnswer = 1;
}

// name-guess: CMenuGetItemMulti::OpenNotice. A window that only tells something.
inline void CMenuGetItemMulti::OpenNotice(char* text) {
    mSystemWindow.switchKindPane(0);
    mSystemWindow.setTexts(text, nullptr);
    mSystemWindow.setButtonHelp(1);
    mSystemWindow.open();
    mCursor.SetVisible(0);
}

// name-guess: CMenuGetItemMulti::UpdateAfterTake. Draws the list without what was taken. The window closes when it is empty.
inline void CMenuGetItemMulti::UpdateAfterTake() {
    RefreshList();
    SetCursorToSelection();
    if (mVisibleItemCount == 0) {
        mCursor.SetVisible(0);
        mMoveState = MOVE_STATE_CLOSING;
        playUISound(0x89);
    } else {
        mMoveState = MOVE_STATE_SELECT;
    }
}

// name-guess: CMenuGetItemMulti::ShowSelectedDetail. The details of the item under the cursor.
inline void CMenuGetItemMulti::ShowSelectedDetail() {
    if (mItems.mCount != 0) {
        CItemData* entry = mVisibleEntries[mCursorIndex];
        if (entry != nullptr) {
            ShowDetail(entry->mBits >> 20, entry);
        } else {
            ShowDetail(0, nullptr);
        }
    } else {
        u16 id = mVisibleItemIds[mCursorIndex];
        if (id != 0) {
            ShowDetail(id, nullptr);
        } else {
            ShowDetail(0, nullptr);
        }
    }
}

void CMenuGetItemMulti::Init() {
    int memHandle = (int)mtl::MemManager::getHandleMEM2();
    mRegion.createRegion(
        memHandle, 0x10000, "CMenuGetItemMulti", 0);
    CLayoutRegionScope regionHost(&mRegion);

    char setupPaneName[32];
    char itemPaneName[32];
    char initialTextPaneName[32];
    char initialItemPaneName[32];

    if (mItems.mCount != 0 || mHasItemData != 0) {
        cf::CfGameManager::setTimeStop(1);
        pushMenuDepth();
    }

    mFileHandle = CDeviceFile::readFile(memHandle, "common/jp/bdat_menu_mes.bin", this, 0, 0);

    buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(), "mf70_cf60_syswin09.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnim, CUICfManager::getArcResourceAccessor(), "mf70_cf60_syswin09_in.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    IDeviceFontInfo* fontObject = CDeviceFont::getFontInfo(1);
    ApplyFontToTxtPanes(rootPane, fontObject->getFont());

    nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
    if (battleFont02 != nullptr) {
        setLayoutTextBoxFont(mLayout, "txt_num01", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_num02", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_num03", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_num04", battleFont02);

        battleFont02 = CUICfManager::getBattleFont02();
        setLayoutTextBoxFont(mLayout, "txt_value02", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value08", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value09", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value04", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value07", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value22", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value50", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value51", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_havenum", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_num01", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_num02", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_num03", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_num04", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value30", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value31", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value32", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value33", battleFont02);
        setLayoutTextBoxFont(mLayout, "txt_value34", battleFont02);

    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "txt_num01", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_num02", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_num03", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_num04", true);
    pane->SetVisible(true);

    char* helpText = BdatGetStrByTableKey("MNU_kyeassign", "help", 43);
    LayoutSetTextBoxFmtValue(mLayout, "txt_help", helpText, nullptr);

    const char* fileName;
    if (cf::CfGameManager::isClassicController(-1)) {
        fileName = "fileID_2";
    } else {
        fileName = "fileID_1";
    }
    u32 fileId = BdatGetU16ByTableKey("MNU_kyeassign", fileName, 43);
    char* buttonTexture = MakeTplNameSysFile((u16)fileId);
    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    TPLPalette* texture = static_cast<TPLPalette*>(
        accessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                              buttonTexture, nullptr));
    if (texture != nullptr) {
        PaneSetTexPaletteByName(mLayout, "pic_btn00", texture);
        u16 textureWidth = texture->descriptorArray->textureHeader->width;
        u16 textureHeight = texture->descriptorArray->textureHeader->height;
        nw4r::lyt::Pane* buttonPane = mLayout->GetRootPane()->FindPaneByName(
            "pic_btn00", true);
        if (buttonPane != nullptr) {
            buttonPane->SetSize(nw4r::lyt::Size((f32)textureWidth,
                                                (f32)textureHeight));
        }
    }

    }

    mLayout->SetAnimationEnable(mAnim, true);
    mAnim->SetFrame(0.0f);
    mLayout->Animate(0);

    nw4r::lyt::Pane* closePane = mLayout->GetRootPane()->FindPaneByName(
        "txt_close00", true);
    nw4r::ut::Color closeColor = closePane->GetVtxColor(0);
    gItemMultiCloseColor = closeColor;

    const char* takeAllText = BdatGetStrByTableKey("MNU_sysmes", "name", 6);
    LayoutSetTextBoxFmtValue(mLayout, "txt_item05", takeAllText, nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close00",
                   BdatGetStrByTableKey("MNU_kyeassign", "help", 79), nullptr);

    {
        u32 paneIndex;
        for (u8 i = 0; i < 4; ++i) {
            paneIndex = (u8)i + 1;
            sprintf(setupPaneName, "txt_item%02d", paneIndex);
            LayoutSetTextBoxFmtValue(mLayout, setupPaneName, "", nullptr);
            sprintf(setupPaneName, "txt_num%02d", paneIndex);
            LayoutSetTextBoxFmtValue(mLayout, setupPaneName, "", nullptr);
        }
    }

    char* haveText = BdatGetStrByTableKey("MNU_collect", "name", 16);
    LayoutSetTextBoxFmtValue(mLayout, "txt_have", haveText, nullptr);

    BdatHeader* itemFP = CBdat::getFP("MNU_item");
    LayoutSetTextBoxFmtValue(mLayout, "txt_para01",
                   BdatGetStrDirect(itemFP, "name", 10), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para04",
                   BdatGetStrDirect(itemFP, "name", 13), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para08",
                   BdatGetStrDirect(itemFP, "name", 17), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para10",
                   BdatGetStrDirect(itemFP, "name", 18), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para11",
                   BdatGetStrDirect(itemFP, "name", 12), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para22",
                   BdatGetStrDirect(itemFP, "name", 19), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para50",
                   BdatGetStrDirect(itemFP, "name", 24), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para60",
                   BdatGetStrDirect(itemFP, "name", 36), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para61",
                   BdatGetStrDirect(itemFP, "name", 37), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para30",
                   BdatGetStrDirect(itemFP, "name", 24), nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para23",
                   BdatGetStrDirect(itemFP, "name", 47), nullptr);
    char* titleText = BdatGetStrByTableKey("MNU_main", "name", 30);
    LayoutSetTextBoxFmtValue(mLayout, "txt_titlemes", titleText, nullptr);

    nw4r::lyt::Pane* colorPane = mLayout->GetRootPane()->FindPaneByName(
        "txt_num01", true);
    gItemMultiNumberBlack = PaneGetTevColor(colorPane, 0);
    gItemMultiNumberWhite = PaneGetTevColor(colorPane, 1);
    gItemMultiGemSlotMarkBlack.a = gItemMultiNumberBlack.a;
    gItemMultiGemSlotMarkWhite.a = gItemMultiNumberWhite.a;
    gItemMultiFixedGemMarkBlack.a = gItemMultiNumberBlack.a;
    gItemMultiFixedGemMarkWhite.a = gItemMultiNumberWhite.a;

    colorPane = mLayout->GetRootPane()->FindPaneByName("txt_para01", true);
    gItemMultiLabelBlack = PaneGetTevColor(colorPane, 0);
    gItemMultiLabelWhite = PaneGetTevColor(colorPane, 1);
    gItemMultiLabelMutedBlack.a = gItemMultiLabelBlack.a;
    gItemMultiLabelMutedWhite.a = gItemMultiLabelWhite.a;

    colorPane = mLayout->GetRootPane()->FindPaneByName("txt_value02", true);
    gItemMultiValueBlack = PaneGetTevColor(colorPane, 0);
    gItemMultiValueWhite = PaneGetTevColor(colorPane, 1);
    gItemMultiValueMutedBlack.a = gItemMultiValueBlack.a;
    gItemMultiValueMutedWhite.a = gItemMultiValueWhite.a;

    if (mItems.mCount != 0) {
        CItemData* entry = &mItems.mItems[0];
        while (entry != &mItems.mItems[0] + mItems.mCount) {
            if (entry != nullptr) {
                sprintf(itemPaneName, "txt_item%02d", mVisibleItemCount + 1);
                const char* itemName;
                if (((entry->mBits >> 16) & 0xf) == ITEM_KIND_GEM) {
                    ml::FixStr<32> rankText(false);
                    rankText.mString[0] = 0;
                    rankText.mLength = 0;
                    u16 rankCount = (u16)entry->getImpl()->getRank(entry);
                    itemName = entry->getImpl()->getName(entry);
                    char* rankName = BdatGetStrByTableKey("MNU_item",
                                                   "name",
                                                   30 - (rankCount - 1));
                    rankText.format("%s%s", itemName, rankName);
                    LayoutSetTextBoxFmtValue(mLayout, itemPaneName, rankText.mString, nullptr);
                } else {
                    itemName = entry->getImpl()->getName(entry);
                    LayoutSetTextBoxFmtValue(mLayout, itemPaneName, itemName, nullptr);
                }

                sprintf(itemPaneName, "pic_item%02d", mVisibleItemCount + 1);
                nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
                    itemPaneName, true);
                if (pane != nullptr) {
                    pane->SetVisible(true);
                }

                const char* textureName = "mf00_com00_dmy.tpl";
                switch ((entry->mBits >> 16) & 0xf) {
                case ITEM_KIND_WEAPON: textureName = "mf00_reg20_cat00.tpl"; break;
                case ITEM_KIND_GEM: textureName = "mf00_reg20_cat07.tpl"; break;
                case ITEM_KIND_HEAD: textureName = "mf00_reg20_cat01.tpl"; break;
                case ITEM_KIND_BODY: textureName = "mf00_reg20_cat02.tpl"; break;
                case ITEM_KIND_ARM: textureName = "mf00_reg20_cat03.tpl"; break;
                case ITEM_KIND_WAIST: textureName = "mf00_reg20_cat04.tpl"; break;
                case ITEM_KIND_LEGG: textureName = "mf00_reg20_cat05.tpl"; break;
                case ITEM_KIND_CRYSTAL: textureName = "mf00_reg20_cat06.tpl"; break;
                case ITEM_KIND_COLLECT: textureName = "mf00_reg20_cat09.tpl"; break;
                case ITEM_KIND_MATERIAL: {
                    BdatHeader* materialTbl = ::cf::CfBdat::spItmMaterialListFileData;
                    bool rare = GetItemMulti_GetFlag(materialTbl, "rare",
                                                     BdatGetItemId(entry->mBits >> 20));
                    textureName = rare ? "mf00_reg20_cat12.tpl" : "mf00_reg20_cat10.tpl";
                    break;
                }
                case ITEM_KIND_VALUABLE: textureName = "mf00_reg20_cat11.tpl"; break;
                case ITEM_KIND_ARTS: textureName = "mf00_reg20_cat08.tpl"; break;
                }
                SetPicture(itemPaneName, textureName);

                sprintf(itemPaneName, "txt_num%02d", mVisibleItemCount + 1);
                LayoutSetTextBoxFmtValue(mLayout, itemPaneName, "", nullptr);
                PaneSetTevColorsByName(mLayout, itemPaneName, &gItemMultiNumberBlack, &gItemMultiNumberWhite);

                switch ((int)((entry->mBits >> 16) & 0xF)) {
                case ITEM_KIND_WEAPON:
                case ITEM_KIND_HEAD:
                case ITEM_KIND_BODY:
                case ITEM_KIND_ARM:
                case ITEM_KIND_WAIST:
                case ITEM_KIND_LEGG:
                    {
                        u32 slotCount = (u8)entry->getImpl()->getSlotNum(entry);
                        if (slotCount != 0) {
                            LayoutSetTextBoxFmtValue(mLayout, itemPaneName, getGemSlotMarkText(), nullptr);
                            PaneSetTevColorsByName(mLayout, itemPaneName, &gItemMultiGemSlotMarkBlack,
                                         &gItemMultiGemSlotMarkWhite);
                            for (u8 slot = 0; slot < slotCount; ++slot) {
                                if ((s16)entry->getImpl()->getSlotGemId(entry, slot) == -1) {
                                    CItemRec* gem = entry->getImpl()->getSlotGem(entry, slot);
                                    if (gem != nullptr && gem->mSlot.mEnabled) {
                                        LayoutSetTextBoxFmtValue(mLayout, itemPaneName, getFixedGemMarkText(), nullptr);
                                        PaneSetTevColorsByName(mLayout, itemPaneName, &gItemMultiFixedGemMarkBlack,
                                                     &gItemMultiFixedGemMarkWhite);
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    break;
                case ITEM_KIND_GEM:
                case ITEM_KIND_CRYSTAL:
                    {
                        u16 rankCount = (u16)entry->getImpl()->getRank(entry);
                        LayoutSetTextBoxFmtValue(mLayout, itemPaneName,
                                       BdatGetStrByTableKey("MNU_item",
                                                    "name",
                                                    30 - ((u8)rankCount - 1)), nullptr);
                        PaneSetTevColorsByName(mLayout, itemPaneName, &gItemMultiNumberBlack,
                                     &gItemMultiNumberWhite);
                    }
                    break;
                }

                {
                    u32 mustKeep = 0;
                    u32 kind = (entry->mBits >> 16) & 0xf;
                    if (kind != ITEM_KIND_GEM && kind != ITEM_KIND_CRYSTAL) {
                        u32 keep = BdatGetU8Direct(
                            ::cf::CfBdat::spItmItemListFileData, "item_keep",
                            (u16)(entry->mBits >> 20));
                        mustKeep = keep != 0;
                    }
                    if (kind == ITEM_KIND_VALUABLE || mustKeep != 0) {
                        mHasSpecialItem = 1;
                    }
                }
                if (!GetItemMulti_CanStoreItem(entry->mWord.mId, entry->mWord.mKind)) {
                    mIsFull[mVisibleItemCount] = true;
                }
                mVisibleEntries[mVisibleItemCount++] = entry;
            }
            ++entry;
        }
    } else {
        u32 initialItems[4];
        initialItems[0] = mInitialItem0;
        initialItems[1] = mInitialItem1;
        initialItems[2] = mInitialItem2;
        initialItems[3] = mInitialItem3;
        for (u8 sourceIndex = 0; sourceIndex < 4; ++sourceIndex) {
            u16 itemId = (u16)initialItems[sourceIndex];
            BdatHeader* itemTable = LookupItemTypeTable(itemId);
            u8 category = BdatGetItemType(itemId);
            u16 tableId = BdatGetItemId(itemId);
            if (itemId != 0) {
                sprintf(initialTextPaneName, "txt_item%02d",
                        mVisibleItemCount + 1);
                LayoutSetTextBoxFmtValue(mLayout, initialTextPaneName, BuildItemNameStr(itemId), nullptr);
                u32 mustKeep = 0;
                if (category != ITEM_KIND_GEM && category != ITEM_KIND_CRYSTAL) {
                    u32 keep = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData,
                                                "item_keep",
                                                itemId);
                    mustKeep = keep != 0;
                }
                if (category == ITEM_KIND_VALUABLE || mustKeep != 0) {
                    mHasSpecialItem = 1;
                }
                if (!GetItemMulti_CanStoreItem(itemId, 0)) {
                    mIsFull[mVisibleItemCount] = true;
                }
                mVisibleItemIds[mVisibleItemCount++] = itemId;
            }

            sprintf(initialItemPaneName, "pic_item%02d", sourceIndex + 1);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
                initialItemPaneName, true);
            if (pane != nullptr) {
                pane->SetVisible(itemId != 0);
            }

            const char* textureName = "mf00_com00_dmy.tpl";
            switch (category) {
            case ITEM_KIND_WEAPON: textureName = "mf00_reg20_cat00.tpl"; break;
            case ITEM_KIND_GEM: textureName = "mf00_reg20_cat07.tpl"; break;
            case ITEM_KIND_HEAD: textureName = "mf00_reg20_cat01.tpl"; break;
            case ITEM_KIND_BODY: textureName = "mf00_reg20_cat02.tpl"; break;
            case ITEM_KIND_ARM: textureName = "mf00_reg20_cat03.tpl"; break;
            case ITEM_KIND_WAIST: textureName = "mf00_reg20_cat04.tpl"; break;
            case ITEM_KIND_LEGG: textureName = "mf00_reg20_cat05.tpl"; break;
            case ITEM_KIND_CRYSTAL: textureName = "mf00_reg20_cat06.tpl"; break;
            case ITEM_KIND_COLLECT: textureName = "mf00_reg20_cat09.tpl"; break;
            case ITEM_KIND_MATERIAL: {
                BdatHeader* materialTbl = ::cf::CfBdat::spItmMaterialListFileData;
                bool rare = GetItemMulti_GetFlag(materialTbl, "rare", tableId);
                textureName = rare ? "mf00_reg20_cat12.tpl" : "mf00_reg20_cat10.tpl";
                break;
            }
            case ITEM_KIND_VALUABLE: textureName = "mf00_reg20_cat11.tpl"; break;
            case ITEM_KIND_ARTS: textureName = "mf00_reg20_cat08.tpl"; break;
            }
            SetPicture(initialItemPaneName, textureName);

            sprintf(initialItemPaneName, "txt_num%02d", sourceIndex + 1);
            LayoutSetTextBoxFmtValue(mLayout, initialItemPaneName, "", nullptr);
            PaneSetTevColorsByName(mLayout, initialItemPaneName, &gItemMultiNumberBlack,
                         &gItemMultiNumberWhite);

            switch (category) {
            case ITEM_KIND_WEAPON:
            case ITEM_KIND_HEAD:
            case ITEM_KIND_BODY:
            case ITEM_KIND_ARM:
            case ITEM_KIND_WAIST:
            case ITEM_KIND_LEGG:
                {
                    u8 slotCount = BdatGetU8Direct(
                        itemTable, "jwl_slot", (u16)tableId);
                    if (slotCount != 0) {
                        LayoutSetTextBoxFmtValue(mLayout, initialItemPaneName, getGemSlotMarkText(), nullptr);
                        PaneSetTevColorsByName(mLayout, initialItemPaneName, &gItemMultiGemSlotMarkBlack,
                                     &gItemMultiGemSlotMarkWhite);
                        for (u8 slot = 0; slot < slotCount; ++slot) {
                            char slotPaneName[32];
                            sprintf(slotPaneName, "jwl_skill%d", slot + 1);
                            if (BdatGetU16Direct(itemTable, slotPaneName,
                                              (u16)tableId) != 0) {
                                LayoutSetTextBoxFmtValue(mLayout, initialItemPaneName,
                                               getFixedGemMarkText(), nullptr);
                                PaneSetTevColorsByName(mLayout, initialItemPaneName,
                                             &gItemMultiFixedGemMarkBlack, &gItemMultiFixedGemMarkWhite);
                                break;
                            }
                        }
                    }
                }
                break;
            case ITEM_KIND_GEM:
            case ITEM_KIND_CRYSTAL:
                {
                    u8 rankCount = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData,
                                                  "rankType", itemId);
                    LayoutSetTextBoxFmtValue(mLayout, initialItemPaneName,
                                   BdatGetStrByTableKey("MNU_item",
                                                "name",
                                                30 - (rankCount - 1)), nullptr);
                    PaneSetTevColorsByName(mLayout, initialItemPaneName, &gItemMultiNumberBlack,
                                 &gItemMultiNumberWhite);
                }
                break;
            }
        }
    }

    FitPanes();
    if (mHasSpecialItem != 0) {
        PaneSetVtxColorByName(mLayout, "txt_close00", 0x777777ff);
    }
    {
        for (u8 i = 0; i < 4; ++i) {
            char fullPaneName[32];
            sprintf(fullPaneName, "pic_full%02d", i + 1);
            mLayout->GetRootPane()->FindPaneByName(fullPaneName, true)->SetVisible(mIsFull[i]);
        }
    }

    ShowDetail(0, nullptr);

    mCursor = CCur18(CUICfManager::getArcResourceAccessor());
    mCursor.initLayout();

    mSystemWindow = CSysWin(CSysWin::SYS_WIN_KIND_SELECT_SINGLE);
    mSystemWindow.loadSystemArc();

    if ((cf::CfGameManager::getCurrentPad()->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK) != 0) {
        mPadInputLockout = 1;
    }

    mScn->addRenderCB(this, 13, 0);
    mRegion.validateHeap();
}

void CMenuGetItemMulti::Term() {
    CDeviceVI::waitForDrawDone();
    IScnRender* render = this;
    mScn->removeRenderCB(render);
    CBdat::clearEntry(5);
    closeFileHandle(&mFileHandle);
    if (mLoadedFileData != nullptr) {
        mtl::MemManager::deallocate(mLoadedFileData);
        mLoadedFileData = nullptr;
    }
    mCursor.cleanup();
    mSystemWindow.termLayout();
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    mRegion.deleteRegion();
    gpItemMultiInstance = nullptr;
    gpItemMultiSkillBdat = nullptr;
    if (mItems.mCount != 0 || mHasItemData != 0) {
        popMenuDepth();
        if (getMenuDepth() == 0) {
            cf::CfGameManager::setTimeStop(0);
        }
        if (mItems.mCount != 0) {
            gmGameFlags &= ~GAME_FLAG_TBOX_OPENING;
            cf::CfObject* srcObj = findObjectById(cf::CfGameManager::getInstance()->mOpenTboxId);
            if (srcObj != nullptr && (srcObj->mKindFlags & cf::CfObject::KIND_TBOX) != 0) {
                cf::CfGameManager::getInstance()->mOpenTboxId = 0;
                removeTboxInfo(srcObj);
                srcObj->mObjectFlags |= cf::CfObject::OBJ_FADE_REMOVE | cf::CfObject::OBJ_REMOVE;
            }
        }
    }
}

// name-guess: puts the cursor on the selected line.
void CMenuGetItemMulti::SetCursorToSelection() {
    char buf[32];
    if (mCursorIndex == 5) {
        sprintf(buf, "txt_close00");
    } else if (mCursorIndex == 4) {
        sprintf(buf, "txt_item%02d", mCursorIndex + 1);
    } else {
        sprintf(buf, "nul_item%02d", mCursorIndex + 1);
    }
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* refPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, refPane, mLayout->GetRootPane());
    mCursor.setRootPaneTranslate(&pos);
}

// name-guess: puts the cursor on the selected answer.
void CMenuGetItemMulti::SetCursorToAnswer() {
    nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSystemWindow, mAnswer);
    mCursor.setRootPaneTranslate(&pos);
}

void CMenuGetItemMulti::Move() {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }

    switch (mMoveState) {
    case MOVE_STATE_LOADING:
        if (!mSystemWindow.isReady()) break;
        if (gpItemMultiSkillBdat == nullptr) break;
        mMoveState = MOVE_STATE_OPENING;
        playUISound(0x2d);
        break;
    case MOVE_STATE_OPENING:
        if (advanceAnimTransform(mAnim, 1.0f) == 0) break;
        mCursor.SetVisible(1);
        SetCursorToSelection();
        mMoveState = MOVE_STATE_SELECT;
        break;
    case MOVE_STATE_SELECT:
        HandlePad();
        break;
    case MOVE_STATE_CLOSING:
        if (AnimRewindFrame(mAnim, 1.0f) == 0) break;
        mRemoveRequest = true;
        break;
    case MOVE_STATE_TAKE_ITEM:
        TakeItems();
        break;
    case MOVE_STATE_OPENING_FULL:
        if (!mSystemWindow.isIdle()) break;
        mCursor.SetVisible(1);
        SetCursorToAnswer();
        mMoveState = MOVE_STATE_ASK_FULL;
        break;
    case MOVE_STATE_ASK_FULL:
        HandleFullAnswer();
        break;
    case MOVE_STATE_CLOSING_FULL:  // after "yes" the item menu opens at the kind of the item
        if (!mSystemWindow.isIdle()) break;
        if (mOpenItemMenu != 0) {
            u32 cat;
            if (mItems.mCount != 0) {
                cat = (mVisibleEntries[mCursorIndex]->mBits >> 16) & 0xF;
            } else {
                cat = BdatGetItemType(mVisibleItemIds[mCursorIndex]) & 0xff;
            }
            CUICfManager::createItemMenu((u8)cat, nullptr, mPauseItemMenuFlag);
            mMoveState = MOVE_STATE_ITEM_MENU;
            mOpenItemMenu = 0;
        } else {
            mCursor.SetVisible(1);
            mMoveState = MOVE_STATE_SELECT;
        }
        break;
    case MOVE_STATE_OPENING_LEAVE:
        if (!mSystemWindow.isIdle()) break;
        mCursor.SetVisible(1);
        SetCursorToAnswer();
        mMoveState = MOVE_STATE_ASK_LEAVE;
        break;
    case MOVE_STATE_ASK_LEAVE:
        HandleLeaveAnswer();
        break;
    case MOVE_STATE_CLOSING_LEAVE:
        if (!mSystemWindow.isIdle()) break;
        if (mAnswer == 0) {
            mMoveState = MOVE_STATE_CLOSING;
            playUISound(0x89);
        } else {
            mCursor.SetVisible(1);
            mMoveState = MOVE_STATE_SELECT;
        }
        break;
    case MOVE_STATE_ITEM_MENU:
        if (CMenuItem::isCreated()) break;
        mCursor.SetVisible(1);
        RefreshList();
        SetCursorToSelection();
        mMoveState = MOVE_STATE_SELECT;
        break;
    }

    mLayout->Animate(0);
    mCursor.Update();
    mSystemWindow.dispatchPhase();
}

bool CMenuGetItemMulti::OnFileEvent(CEventFile* event) {
    if (mFileHandle == event->mFileHandle) {
        u8* data = mFileHandle->mData;
        mFileHandle->mData = nullptr;
        mLoadedFileData = data;
        if (CBdat::getInstance()->getFP("MNU_skill") == nullptr) {
            CBdat::setBdatEntry(5, mLoadedFileData);
        }
        gpItemMultiSkillBdat = CBdat::getFP("MNU_skill");
        mFileHandle = nullptr;
        return true;
    }
    return false;
}

void CMenuGetItemMulti::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        drawLayout(mLayout, &drawInfo, 0, 1);
        mSystemWindow.drawLayout(&drawInfo);
        mCursor.DrawLayout(&drawInfo);
    }
}

CMenuGetItemMulti* CMenuGetItemMulti::create(CProcess* parent, CScn* scene, u32 item0, u32 item1, u32 item2, u32 item3,
                                             bool hasItemData, bool pauseItemMenu, bool hasSpecialItem) {
    if (gpItemMultiInstance != nullptr) {
        return nullptr;
    }
    CMenuGetItemMulti* menu = new (CWorkThreadSystem::getWorkMem())
        CMenuGetItemMulti(scene, item0, item1, item2, item3, hasItemData, pauseItemMenu, hasSpecialItem);
    gpItemMultiInstance = menu;
    menu->Regist(parent, false);
    return gpItemMultiInstance;
}

CMenuGetItemMulti* CMenuGetItemMulti::createSimple(CProcess* parent, CScn* scene, CItemFour* items) {
    if (gpItemMultiInstance != nullptr) {
        return nullptr;
    }
    CMenuGetItemMulti* menu = new (CWorkThreadSystem::getWorkMem())
        CMenuGetItemMulti(scene, *items);
    gpItemMultiInstance = menu;
    menu->Regist(parent, false);
    return gpItemMultiInstance;
}

bool CMenuGetItemMulti::isActive() { return gpItemMultiInstance != nullptr; }

// Moves the remaining items together and shows them.
void CMenuGetItemMulti::RefreshList() {
    mHasSpecialItem = 0;
    for (u8 i = 0; i < 4; ++i) {
        char buf[32];
        sprintf(buf, "txt_item%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
        sprintf(buf, "txt_num%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
        sprintf(buf, "pic_item%02d", i + 1);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            pane->SetVisible(false);
        }
        mIsFull[i] = false;
    }

    if (mItems.mCount != 0) {
        // Close the gaps.
        CItemData* packed[4] = {nullptr, nullptr, nullptr, nullptr};
        u8 n = 0;
        for (u8 i = 0; i < mVisibleItemCount; ++i) {
            if (mVisibleEntries[i] != nullptr) {
                packed[n++] = mVisibleEntries[i];
            }
        }
        mVisibleEntries[0] = packed[0];
        mVisibleEntries[1] = packed[1];
        mVisibleEntries[2] = packed[2];
        mVisibleEntries[3] = packed[3];
        mVisibleItemCount = n;

        for (u8 i = 0; i < mVisibleItemCount; ++i) {
            CItemData* entry = mVisibleEntries[i];
            if (entry != nullptr) {
                char nameBuf[32];
                sprintf(nameBuf, "txt_item%02d", i + 1);
                const char* itemName;
                if (((entry->mBits >> 16) & 0xF) == ITEM_KIND_GEM) {
                    ml::FixStr<32> rankText(false);
                    rankText.mString[0] = 0;
                    rankText.mLength = 0;
                    u16 rankCount = (u16)entry->getImpl()->getRank(entry);
                    itemName = entry->getImpl()->getName(entry);
                    char* rankName = BdatGetStrByTableKey("MNU_item",
                                                   "name",
                                                   30 - (rankCount - 1));
                    rankText.format("%s%s", itemName, rankName);
                    LayoutSetTextBoxFmtValue(mLayout, nameBuf, rankText.mString, nullptr);
                } else {
                    itemName = entry->getImpl()->getName(entry);
                    LayoutSetTextBoxFmtValue(mLayout, nameBuf, itemName, nullptr);
                }

                if (!GetItemMulti_CanStoreItem(entry->mWord.mId, entry->mWord.mKind)) {
                    mIsFull[i] = true;
                } else {
                    mIsFull[i] = false;
                }

                u32 raw = entry->mBits;
                u32 kind = (raw >> 16) & 0xF;
                int mustKeep = 0;
                if (kind != ITEM_KIND_GEM && kind != ITEM_KIND_CRYSTAL) {
                    mustKeep = GetItemMulti_GetFlag(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                                    raw >> 20);
                }
                if (kind == ITEM_KIND_VALUABLE || mustKeep != 0) {
                    mHasSpecialItem = 1;
                }
            } else {
                mIsFull[i] = false;
            }

            char paneName[32];
            sprintf(paneName, "pic_item%02d", i + 1);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
            if (pane != nullptr) {
                pane->SetVisible(entry != nullptr);
            }

            const char* textureName = "mf00_com00_dmy.tpl";
            switch ((entry->mBits >> 16) & 0xF) {
            case ITEM_KIND_WEAPON: textureName = "mf00_reg20_cat00.tpl"; break;
            case ITEM_KIND_GEM: textureName = "mf00_reg20_cat07.tpl"; break;
            case ITEM_KIND_HEAD: textureName = "mf00_reg20_cat01.tpl"; break;
            case ITEM_KIND_BODY: textureName = "mf00_reg20_cat02.tpl"; break;
            case ITEM_KIND_ARM: textureName = "mf00_reg20_cat03.tpl"; break;
            case ITEM_KIND_WAIST: textureName = "mf00_reg20_cat04.tpl"; break;
            case ITEM_KIND_LEGG: textureName = "mf00_reg20_cat05.tpl"; break;
            case ITEM_KIND_CRYSTAL: textureName = "mf00_reg20_cat06.tpl"; break;
            case ITEM_KIND_COLLECT: textureName = "mf00_reg20_cat09.tpl"; break;
            case ITEM_KIND_MATERIAL: {
                BdatHeader* materialTbl = ::cf::CfBdat::spItmMaterialListFileData;
                bool rare = GetItemMulti_GetFlag(materialTbl, "rare",
                                                 BdatGetItemId(entry->mBits >> 20));
                textureName = "mf00_reg20_cat10.tpl";
                if (rare) {
                    textureName = "mf00_reg20_cat12.tpl";
                }
                break;
            }
            case ITEM_KIND_VALUABLE: textureName = "mf00_reg20_cat11.tpl"; break;
            case ITEM_KIND_ARTS: textureName = "mf00_reg20_cat08.tpl"; break;
            }
            SetPicture(paneName, textureName);

            sprintf(paneName, "txt_num%02d", i + 1);
            LayoutSetTextBoxFmtValue(mLayout, paneName, "", nullptr);
            PaneSetTevColorsByName(mLayout, paneName, &gItemMultiNumberBlack,
                         &gItemMultiNumberWhite);

            switch ((int)((entry->mBits >> 16) & 0xF)) {
            case ITEM_KIND_WEAPON:
            case ITEM_KIND_HEAD:
            case ITEM_KIND_BODY:
            case ITEM_KIND_ARM:
            case ITEM_KIND_WAIST:
            case ITEM_KIND_LEGG: {
                u8 slotCount = (u8)entry->getImpl()->getSlotNum(entry);
                if (slotCount != 0) {
                    LayoutSetTextBoxFmtValue(mLayout, paneName, getGemSlotMarkText(), nullptr);
                    PaneSetTevColorsByName(mLayout, paneName, &gItemMultiGemSlotMarkBlack,
                                 &gItemMultiGemSlotMarkWhite);
                    for (u8 slot = 0; slot < slotCount; ++slot) {
                        if ((s16)entry->getImpl()->getSlotGemId(entry, slot) == -1) {
                            CItemRec* gem = entry->getImpl()->getSlotGem(entry, slot);
                            if (gem != nullptr && gem->mSlot.mEnabled) {
                                LayoutSetTextBoxFmtValue(mLayout, paneName, getFixedGemMarkText(), nullptr);
                                PaneSetTevColorsByName(mLayout, paneName, &gItemMultiFixedGemMarkBlack,
                                             &gItemMultiFixedGemMarkWhite);
                                break;
                            }
                        }
                    }
                }
                break;
            }
            case ITEM_KIND_GEM:
            case ITEM_KIND_CRYSTAL: {
                u16 rankCount = (u16)entry->getImpl()->getRank(entry);
                LayoutSetTextBoxFmtValue(mLayout, paneName,
                               BdatGetStrByTableKey("MNU_item",
                                            "name",
                                            30 - ((u8)rankCount - 1)), nullptr);
                PaneSetTevColorsByName(mLayout, paneName, &gItemMultiNumberBlack,
                             &gItemMultiNumberWhite);
                break;
            }
            }
        }
    } else {
        // Close the gaps.
        u16 packed[4] = {0, 0, 0, 0};
        u8 n = 0;
        for (u8 i = 0; i < mVisibleItemCount; ++i) {
            if (mVisibleItemIds[i] != 0) {
                packed[n++] = mVisibleItemIds[i];
            }
        }
        mVisibleItemIds[0] = packed[0];
        mVisibleItemIds[1] = packed[1];
        mVisibleItemIds[2] = packed[2];
        mVisibleItemIds[3] = packed[3];
        mVisibleItemCount = n;

        for (u8 i = 0; i < mVisibleItemCount; ++i) {
            u16 itemId = mVisibleItemIds[i];
            BdatHeader* itemTable = LookupItemTypeTable(itemId);
            u8 category = (u8)BdatGetItemType(itemId);
            u16 tableId = BdatGetItemId(itemId);
            if (itemId != 0) {
                char nameBuf[32];
                sprintf(nameBuf, "txt_item%02d", i + 1);
                LayoutSetTextBoxFmtValue(mLayout, nameBuf, BuildItemNameStr(itemId), nullptr);

                mIsFull[i] = !GetItemMulti_CanStoreItem(itemId, 0);

                int keep = 0;
                if (category != ITEM_KIND_GEM && category != ITEM_KIND_CRYSTAL) {
                    keep = GetItemMulti_GetFlag(::cf::CfBdat::spItmItemListFileData, "item_keep", itemId);
                }
                if (category == ITEM_KIND_VALUABLE || keep != 0) {
                    mHasSpecialItem = 1;
                }
            }

            char paneName[32];
            sprintf(paneName, "pic_item%02d", i + 1);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
                paneName, true);
            if (pane != nullptr) {
                u8 visible = itemId != 0;
                pane->SetVisible(visible != 0);
            }

            const char* textureName = "mf00_com00_dmy.tpl";
            switch (category) {
            case ITEM_KIND_WEAPON: textureName = "mf00_reg20_cat00.tpl"; break;
            case ITEM_KIND_GEM: textureName = "mf00_reg20_cat07.tpl"; break;
            case ITEM_KIND_HEAD: textureName = "mf00_reg20_cat01.tpl"; break;
            case ITEM_KIND_BODY: textureName = "mf00_reg20_cat02.tpl"; break;
            case ITEM_KIND_ARM: textureName = "mf00_reg20_cat03.tpl"; break;
            case ITEM_KIND_WAIST: textureName = "mf00_reg20_cat04.tpl"; break;
            case ITEM_KIND_LEGG: textureName = "mf00_reg20_cat05.tpl"; break;
            case ITEM_KIND_CRYSTAL: textureName = "mf00_reg20_cat06.tpl"; break;
            case ITEM_KIND_COLLECT: textureName = "mf00_reg20_cat09.tpl"; break;
            case ITEM_KIND_MATERIAL: {
                bool rare = GetItemMulti_GetFlag(::cf::CfBdat::spItmMaterialListFileData, "rare", tableId);
                textureName = "mf00_reg20_cat10.tpl";
                if (rare) {
                    textureName = "mf00_reg20_cat12.tpl";
                }
                break;
            }
            case ITEM_KIND_VALUABLE: textureName = "mf00_reg20_cat11.tpl"; break;
            case ITEM_KIND_ARTS: textureName = "mf00_reg20_cat08.tpl"; break;
            }
            SetPicture(paneName, textureName);

            sprintf(paneName, "txt_num%02d", i + 1);
            LayoutSetTextBoxFmtValue(mLayout, paneName, "", nullptr);
            PaneSetTevColorsByName(mLayout, paneName, &gItemMultiNumberBlack,
                         &gItemMultiNumberWhite);

            switch (category) {
            case ITEM_KIND_WEAPON:
            case ITEM_KIND_HEAD:
            case ITEM_KIND_BODY:
            case ITEM_KIND_ARM:
            case ITEM_KIND_WAIST:
            case ITEM_KIND_LEGG: {
                u8 slotCount = BdatGetU8Direct(itemTable, "jwl_slot",
                                             tableId);
                if (slotCount != 0) {
                    LayoutSetTextBoxFmtValue(mLayout, paneName, getGemSlotMarkText(), nullptr);
                    PaneSetTevColorsByName(mLayout, paneName, &gItemMultiGemSlotMarkBlack,
                                 &gItemMultiGemSlotMarkWhite);
                    for (u8 slot = 0; slot < slotCount; ++slot) {
                        char slotPaneName[32];
                        sprintf(slotPaneName, "jwl_skill%d", slot + 1);
                        if (BdatGetU16Direct(itemTable, slotPaneName, tableId) != 0) {
                            LayoutSetTextBoxFmtValue(mLayout, paneName, getFixedGemMarkText(), nullptr);
                            PaneSetTevColorsByName(mLayout, paneName, &gItemMultiFixedGemMarkBlack,
                                         &gItemMultiFixedGemMarkWhite);
                            break;
                        }
                    }
                }
                break;
            }
            case ITEM_KIND_GEM:
            case ITEM_KIND_CRYSTAL: {
                u8 rankCount = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType",
                                             itemId);
                LayoutSetTextBoxFmtValue(mLayout, paneName,
                               BdatGetStrByTableKey("MNU_item",
                                            "name",
                                            30 - (rankCount - 1)), nullptr);
                PaneSetTevColorsByName(mLayout, paneName, &gItemMultiNumberBlack,
                             &gItemMultiNumberWhite);
                break;
            }
            }
        }
    }

    // Mark the items that do not fit. "Leave" is grey while an item must be taken.
    for (u8 i = 0; i < 4; ++i) {
        char buf[32];
        sprintf(buf, "pic_full%02d", i + 1);
        mLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(mIsFull[i]);
    }
    if (mInitialSpecialItem != 0) {
        mHasSpecialItem = 1;
    }
    if (mHasSpecialItem != 0) {
        PaneSetVtxColorByName(mLayout, "txt_close00", 0x777777ff);
    } else {
        PaneSetVtxColorByName(mLayout, "txt_close00", gItemMultiCloseColor);
    }
    mCursorIndex = 0;
    SetCursorToSelection();

    ShowSelectedDetail();
}

// name-guess: CMenuGetItemMulti::SetPicture. Puts a texture in a pane, the empty one when it is missing.
// Not in the retail image, which has it inline at every call.
void CMenuGetItemMulti::SetPicture(const char* paneName, const char* textureName) {
    void* itemTexture = CUICfManager::getArcResourceAccessor()->GetResource(
        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, textureName, nullptr);
    if (itemTexture == nullptr) {
        itemTexture = CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr);
    }
    if (itemTexture != nullptr) {
        PaneSetTexPaletteByName(mLayout, paneName, static_cast<TPLPalette*>(itemTexture));
    }
}

// Makes the window 32 lower for each of the four rows that is empty and moves the lines below the items up.
void CMenuGetItemMulti::FitPanes() {
    s32 count = 4 - (s32)mVisibleItemCount;
    if (count < 0) {
        count = 0;
    }

    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "win_main", true);
    if (pane != nullptr) {
        nw4r::lyt::Size size = pane->GetSize();
        size.height -= 32.0f * (f32)count;
        pane->SetSize(size);
    }
    pane = mLayout->GetRootPane()->FindPaneByName(
        "txt_item05", true);
    if (pane != nullptr) {
        nw4r::math::VEC3 pos = pane->GetTranslate();
        pos.y = pos.y + 32.0f * (f32)count;
        pane->SetTranslate(pos);
    }
    pane = mLayout->GetRootPane()->FindPaneByName(
        "txt_close00", true);
    if (pane != nullptr) {
        nw4r::math::VEC3 pos = pane->GetTranslate();
        pos.y = pos.y + 32.0f * (f32)count;
        pane->SetTranslate(pos);
    }
    pane = mLayout->GetRootPane()->FindPaneByName(
        "nul_close00", true);
    if (pane != nullptr) {
        nw4r::math::VEC3 pos = pane->GetTranslate();
        pos.y = pos.y + 32.0f * (f32)count;
        pane->SetTranslate(pos);
    }
}

// The details of an item, by its category.
void CMenuGetItemMulti::ShowDetail(u16 itemId, CItemData* data) {
    ClearDetail();
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "nul_inf", true);
    if (pane != nullptr) {
        pane->SetVisible(itemId != 0);
    }
    if (itemId != 0) {
        setLayoutTextBoxNumber(mLayout, "txt_havenum", CItemBlock::countItem((data != nullptr) ? data->getId() : itemId));
        u8 cat = (data != nullptr) ? data->getKind() : BdatGetItemType(itemId);
        switch (cat) {
        case ITEM_KIND_WEAPON:
            ShowWeapon(itemId, data);
            break;
        case ITEM_KIND_HEAD:
        case ITEM_KIND_BODY:
        case ITEM_KIND_ARM:
        case ITEM_KIND_WAIST:
        case ITEM_KIND_LEGG:
            ShowArmor(itemId, data);
            break;
        case ITEM_KIND_GEM:
            ShowGem(itemId, data);
            break;
        case ITEM_KIND_CRYSTAL:
            ShowCrystal(data);
            break;
        case ITEM_KIND_COLLECT:
            ShowCollect(itemId);
            break;
        case ITEM_KIND_ARTS:
            ShowArtsBook(itemId);
            break;
        }
    }
}

// Empties the details.
void CMenuGetItemMulti::ClearDetail() {
    mPage.Clear();
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_para_01", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("nul_para_30", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("nul_para_50", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("nul_para_60", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("nul_para_80", true);
    pane->SetVisible(false);
    LayoutSetTextBoxFmtValue(mLayout, "txt_havenum", "", nullptr);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para01", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para04", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para08", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para10", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para11", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para22", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para23", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para24", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para25", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value02", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value04", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value07", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value08", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value09", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value22", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("pic_ethcol01", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("pic_ethcol02", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("pic_ethcol03", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_eth01", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_eth02", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_eth03", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para50", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para51", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value50", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value51", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para60", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para61", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value60", true);
    pane->SetVisible(false);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value61", true);
    pane->SetVisible(false);
    LayoutSetTextBoxFmtValue(mLayout, "txt_value30", "", nullptr);

    for (u8 i = 0; i < 4; ++i) {
        char buf[32];
        sprintf(buf, "txt_para%02d", i * 2 + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
        sprintf(buf, "txt_value%02d", i + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
    }
}

// The details of a weapon.
void CMenuGetItemMulti::ShowWeapon(u16 itemId, CItemData* data) {
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_para_01", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para01", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para04", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para08", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para10", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para11", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para22", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para23", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para24", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para25", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value02", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value04", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value07", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value08", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value09", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("pic_ethcol01", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("pic_ethcol02", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("pic_ethcol03", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_eth01", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_eth02", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_eth03", true);
    pane->SetVisible(true);

    BdatHeader* table = ::cf::CfBdat::spItmWpnListFileData;
    BdatGetItemType(itemId);
    u16 tableId = BdatGetItemId(itemId);

    u16 damageLow = BdatGetU16Direct(table, "dmg_low", (u16)tableId);
    u16 damageHigh = BdatGetU16Direct(table, "dmg_hi", (u16)tableId);
    u8 defense = BdatGetU8Direct(table, "arm_phy", (u16)tableId);
    u8 etherDefense = BdatGetU8Direct(table, "arm_eth", (u16)tableId);
    u8 criticalRate = BdatGetU8Direct(table, "att_lev", (u16)tableId);
    u8 speed = BdatGetU8Direct(table, "speed", (u16)tableId);
    f32 interval = (f32)(u32)speed / 10.0f;
    u8 guardRate = BdatGetU8Direct(table, "grd_rate", (u16)tableId);
    u8 flags = BdatGetU8Direct(table, "flag", (u16)tableId);

    if ((flags & cf::CtrlObjectParamItemStats::WEAPON_GROWS) != 0) {
        cf::CtrlObjectParamEntry* shulk = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
        damageLow = 1.4f * (f32)(int)(damageLow * (u16)shulk->getTableLevel());
        damageHigh = 1.5f * (f32)(int)(damageHigh * (u16)shulk->getTableLevel());
        if (damageLow >= 999) {
            damageLow = 999;
        }
        if (damageHigh >= 999) {
            damageHigh = 999;
        }
    }

    // The interval of the first character that can equip the weapon counts, too.
    for (u32 i = 1; i <= 10; ++i) {
        char buf[0x20];
        sprintf(buf, "equip_pc%d", (u8)i);
        if (BdatGetU8Direct(table, buf, (u16)tableId) != 0) {
            interval += getAttackInterval((u8)i);
            break;
        }
    }

    calcDamageRate((u16)damageLow, (u16)damageHigh, 0, interval);

    ml::FixStr<32> str;
    char* toText = BdatGetStrByTableKey("MNU_item", "name", 11);
    str.format("%d%s%d", (u16)damageLow, toText, (u16)damageHigh);
    LayoutSetTextBoxFmtValue(mLayout, "txt_value02", str.mString, nullptr);
    setLayoutTextBoxNumber(mLayout, "txt_value08", (u8)defense);
    setLayoutTextBoxNumber(mLayout, "txt_value09", (u8)etherDefense);

    // Critical rate and guard rate, with a sign unless they are 0.
    char* critPrefix = BdatGetStrByTableKey("MNU_item", "name", 0x7f);
    char* critSuffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
    if ((u8)criticalRate != 0) {
        str.format("%s%d%s", critPrefix, criticalRate, critSuffix);
    } else {
        str.format("%d%s", (u8)criticalRate, critSuffix);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_value04", str.mString, nullptr);

    char* guardPrefix = BdatGetStrByTableKey("MNU_item", "name", 0x7f);
    char* guardSuffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
    if ((u8)guardRate != 0) {
        str.format("%s%d%s", guardPrefix, guardRate, guardSuffix);
    } else {
        str.format("%d%s", (u8)guardRate, guardSuffix);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_value07", str.mString, nullptr);

    // These lines are for armour.
    LayoutSetTextBoxFmtValue(mLayout, "txt_value22", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para24", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para25", "", nullptr);

    PaneSetTevColorsByName(mLayout, "txt_para01", &gItemMultiLabelBlack, &gItemMultiLabelWhite);
    PaneSetTevColorsByName(mLayout, "txt_para10", &gItemMultiLabelBlack, &gItemMultiLabelWhite);
    PaneSetTevColorsByName(mLayout, "txt_para11", &gItemMultiLabelBlack, &gItemMultiLabelWhite);
    PaneSetTevColorsByName(mLayout, "txt_para04", &gItemMultiLabelBlack, &gItemMultiLabelWhite);
    PaneSetTevColorsByName(mLayout, "txt_para08", &gItemMultiLabelBlack, &gItemMultiLabelWhite);
    PaneSetTevColorsByName(mLayout, "txt_para22", &gItemMultiLabelMutedBlack, &gItemMultiLabelMutedWhite);
    PaneSetTevColorsByName(mLayout, "txt_para23", &gItemMultiLabelMutedBlack, &gItemMultiLabelMutedWhite);

    ShowGemSlots(itemId, data);
}

// The details of armour.
void CMenuGetItemMulti::ShowArmor(u16 itemId, CItemData* data) {
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName("nul_para_01", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para01", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para04", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para08", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para10", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para11", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para22", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para23", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para24", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para25", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value08", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value09", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value22", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("pic_ethcol01", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("pic_ethcol02", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("pic_ethcol03", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_eth01", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_eth02", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_eth03", true);
    pane->SetVisible(true);

    BdatHeader* table = ::cf::CfBdat::spItmEquipListFileData;
    BdatGetItemType(itemId);
    u16 tableId = BdatGetItemId(itemId);
    u8 defense = BdatGetU8Direct(table, "arm_phy", (u16)tableId);
    u8 etherDefense = BdatGetU8Direct(table, "arm_eth", (u16)tableId);
    u8 weight = BdatGetU8Direct(table, "eva_rate", (u16)tableId);
    setLayoutTextBoxNumber(mLayout, "txt_value08", (u8)defense);
    setLayoutTextBoxNumber(mLayout, "txt_value09", (u8)etherDefense);
    setLayoutTextBoxNumber(mLayout, "txt_value22", (u8)weight);

    // The kind of armour.
    BdatHeader* typeTable = ::cf::CfBdat::spItmEquipListFileData;
    u8 armType = BdatGetU8Direct(typeTable, "arm_type",
                                BdatGetItemId(itemId));
    s32 type = armType & 0xff;
    char* typeName;
    switch (type) {
    case ARM_TYPE_HEAVY:
        typeName = BdatGetStrByTableKey("MNU_item", "name", 0x32);
        break;
    case ARM_TYPE_MEDIUM:
        typeName = BdatGetStrByTableKey("MNU_item", "name", 0x31);
        break;
    case ARM_TYPE_LIGHT:
        typeName = BdatGetStrByTableKey("MNU_item", "name", 0x30);
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        typeName = BdatGetStrByTableKey("MNU_item", "name", 0x2e);
        break;
    default:
        typeName = nullptr;
        break;
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_para24", typeName, nullptr);

    // Armour of the types from 4 on brings a talent art.
    char* artsName = nullptr;
    switch ((u8)armType - 4) {
    case 0:
        artsName = BdatGetStrByTableKey("pc_arts", "name", 0x77);
        break;
    case 1:
        artsName = BdatGetStrByTableKey("pc_arts", "name", 0x78);
        break;
    case 2:
        artsName = BdatGetStrByTableKey("pc_arts", "name", 0x79);
        break;
    case 3:
        artsName = BdatGetStrByTableKey("pc_arts", "name", 0x7a);
        break;
    case 4:
        artsName = BdatGetStrByTableKey("pc_arts", "name", 0x7b);
        break;
    case 5:
        artsName = BdatGetStrByTableKey("pc_arts", "name", 0x7c);
        break;
    case 6:
        artsName = BdatGetStrByTableKey("pc_arts", "name", 0x7d);
        break;
    case 7:
        artsName = BdatGetStrByTableKey("pc_arts", "name", 0x7e);
        break;
    case 8:
        artsName = BdatGetStrByTableKey("pc_arts", "name", 0x7f);
        break;
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_para25", artsName, nullptr);

    PaneSetTevColorsByName(mLayout, "txt_para01", &gItemMultiLabelMutedBlack, &gItemMultiLabelMutedWhite);
    PaneSetTevColorsByName(mLayout, "txt_para10", &gItemMultiLabelBlack, &gItemMultiLabelWhite);
    PaneSetTevColorsByName(mLayout, "txt_para11", &gItemMultiLabelBlack, &gItemMultiLabelWhite);
    PaneSetTevColorsByName(mLayout, "txt_para04", &gItemMultiLabelMutedBlack, &gItemMultiLabelMutedWhite);
    PaneSetTevColorsByName(mLayout, "txt_para08", &gItemMultiLabelMutedBlack, &gItemMultiLabelMutedWhite);
    PaneSetTevColorsByName(mLayout, "txt_para22", &gItemMultiLabelBlack, &gItemMultiLabelWhite);
    PaneSetTevColorsByName(mLayout, "txt_para23", &gItemMultiLabelBlack, &gItemMultiLabelWhite);

    ShowGemSlots(itemId, data);
}

// The details of a gem.
void CMenuGetItemMulti::ShowGem(u16 itemId, CItemData* data) {
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "nul_para_50", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para50", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para51", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value50", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value51", true);
    pane->SetVisible(true);

    u16 curId = itemId;
    if (data != nullptr) {
        curId = data->mBits >> 20;
    }

    if (data == nullptr) {
        BdatGetItemType(curId);
    }

    u16 skillId = data != nullptr ? data->getSkillId() : BdatGetItemId(curId);

    u8 rank = data != nullptr ? data->getRank() : BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", curId);
    char* rankName = BdatGetStrByTableKey("MNU_item", "name", 30 - (rank - 1));
    LayoutSetTextBoxFmtValue(mLayout, "txt_value50", rankName, nullptr);

    u16 max = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", skillId);
    char* unknownText = BdatGetStrByTableKey("MNU_shop", "name", 0xf);
    if (data != nullptr) {
        setLayoutTextBoxNumber(mLayout, "txt_value51",
                      data->getImpl()->getSkillValue(data));
    } else {
        LayoutSetTextBoxFmtValue(mLayout, "txt_value51",
                      (max == 1) ? "" : unknownText, nullptr);
    }

    const char* skillName = BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", skillId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para51", skillName, nullptr);

    u8 attach = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", skillId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para52",
                             BdatGetStrByTableKey("MNU_item", "name", attach + 0x15), nullptr);

    nw4r::lyt::Pane* slotPane = mLayout->GetRootPane()->FindPaneByName(
        "txt_para51", true);
    nw4r::lyt::Pane* refPane = mLayout->GetRootPane()->FindPaneByName(
        "nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(slotPane, refPane, mLayout->GetRootPane());

    mPage.SetSkillId(8, skillId);
    mPage.SetKind(8, 0);
    mPage.SetPos(8, pos);
}

// The details of a crystal: its skills.
void CMenuGetItemMulti::ShowCrystal(CItemData* data) {
    if (data == nullptr) {
        return;
    }

    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "nul_para_30", true);
    pane->SetVisible(true);

    u16 rank = (u16)data->getImpl()->getRank(data);
    char* rankName = BdatGetStrByTableKey("MNU_item",
                                   "name",
                                   30 - ((u8)rank - 1));
    LayoutSetTextBoxFmtValue(mLayout, "txt_value30", rankName, nullptr);

    u8 paneNo = 0;
    for (u8 i = 0; i < 4; ++i) {
        s32 skillId = (u16)data->getImpl()->getSlotSkillId(data, i);
        if (skillId <= 0) {
            continue;
        }
        char paneName[32];
        sprintf(paneName, "txt_para%02d", paneNo * 2 + 0x1f);
        const char* skillName = BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", skillId);
        LayoutSetTextBoxFmtValue(mLayout, paneName, skillName, nullptr);

        nw4r::lyt::Pane* slotPane =
            mLayout->GetRootPane()->FindPaneByName(paneName, true);
        nw4r::lyt::Pane* refPane = mLayout->GetRootPane()->FindPaneByName(
            "nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(slotPane, refPane, mLayout->GetRootPane());

        u8 idx = (u8)(i + 8);
        mPage.SetSkillId(idx, skillId);
        mPage.SetKind(idx, ITEM_KIND_CRYSTAL);
        mPage.SetPos(idx, pos);

        ml::FixStr<32> str;
        sprintf(paneName, "txt_value%02d", paneNo + 0x1f);
        u32 skillValue = data->getImpl()->getSlotSkillValue(data, i);
        str.format("%d%s", (u16)skillValue,
                   BdatGetStrByTableKey("MNU_item", "name", 0x21));
        LayoutSetTextBoxFmtValue(mLayout, paneName, str.mString, nullptr);

        ++paneNo;
    }
}

// The details of a collectable.
void CMenuGetItemMulti::ShowCollect(u16 itemId) {
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "nul_para_60", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para60", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_para61", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value60", true);
    pane->SetVisible(true);
    pane = mLayout->GetRootPane()->FindPaneByName("txt_value61", true);
    pane->SetVisible(true);

    // The kind of the collectable and the map where it is found.
    BdatHeader* table = ::cf::CfBdat::spItmCollectListFileData;
    BdatGetItemType(itemId);
    u16 tableId = BdatGetItemId(itemId);
    u8 type = BdatGetU8Direct(table, "type", (u16)tableId);
    char* typeName = BdatGetStrByTableKey(
        "MNU_collect", "name", (u8)type);
    LayoutSetTextBoxFmtValue(mLayout, "txt_value60", typeName, nullptr);

    u8 mapId = BdatGetU8Direct(table, "mapID", (u16)tableId);
    char* text;
    if ((u8)mapId == 0x1a) {
        text = BdatGetStrByTableKey("MNU_collect", "name", 0x14);
    } else {
        text = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", (u8)mapId);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_value61", text, nullptr);
}

// The details of an arts book: whether the character has learnt it.
void CMenuGetItemMulti::ShowArtsBook(u16 itemId) {
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "nul_para_80", true);
    pane->SetVisible(true);

    BdatHeader* table = ::cf::CfBdat::spItmArtsListFileData;
    BdatGetItemType(itemId);
    u16 tableId = BdatGetItemId(itemId);
    u8 bookType = BdatGetU8Direct(table, "memory_type", tableId);
    u8 pcId = BdatGetU8Direct(table, "pc_type", tableId);
    u8 arts = BdatGetU8Direct(table, "get_arts", tableId);
    u8 artsIndex = BdatGetU8ByTableKey("pc_arts", "idx", arts);
    cf::CtrlObjectParamEntry* entry = cf::CtrlObjectParamWork::getCharEntry(pcId);
    u8 set = (u8)entry->getWeaponType();
    cf::CtrlObjectParamArtsState* state = &entry->artsTable.rows[set].arts[artsIndex];
    char* text = BdatGetStrByTableKey("MNU_item", "name", 0x2c);

    switch (bookType) {
    case CItemBoxArtsBookRec::BOOK_LEARN:
        if (state->mLevel != 0) {
            text = BdatGetStrByTableKey("MNU_item", "name", 0x2b);
        }
        break;
    case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT:
        if ((state->mFlags >> 7) & 1) { // UNLOCK_LEVEL_7
            text = BdatGetStrByTableKey("MNU_item", "name", 0x2b);
        }
        break;
    case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH:
        if ((state->mFlags >> 6) & 1) { // UNLOCK_LEVEL_10
            text = BdatGetStrByTableKey("MNU_item", "name", 0x2b);
        }
        break;
    }

    LayoutSetTextBoxFmtValue(mLayout, "txt_para80", text, nullptr);
}

// The gem slots of a weapon or armour.
void CMenuGetItemMulti::ShowGemSlots(u16 itemId, CItemData* data) {
    ml::FixStr<32> str(false);
    str.mString[0] = 0;
    str.mLength = 0;
    char buf[32];
    if (data != nullptr && data->mBits != 0) {
        int count = data->getGemSlotNum();
        for (u8 i = 0; i < 3; ++i) {
            sprintf(buf, "pic_ethcol%02d", (u8)i + 1);
            nw4r::lyt::Pane* pane =
                mLayout->GetRootPane()->FindPaneByName(buf, true);
            u16 slotSkillId = 0;
            u8 slotRank = 0;
            s16 slotVal = 0;
            if ((u8)i < count) {
                void* texture = nullptr;
                pane->SetVisible(true);
                const CItemRec* slot = data->getGemSlot(i);
                if (slot != nullptr && slot->mSlot.mEnabled) {
                    u16 skillId = slot->mSlot.mId;
                    BdatHeader* skillTbl = ::cf::CfBdat::getBtlSkillList();
                    slotRank = slot->mWord.mRank;
                    slotVal = slot->mWord.mValue;
                    char* rankStr = BdatGetStrByTableKey(
                        "MNU_item", "name",
                        30 - (slotRank - 1));
                    u8 type = BdatGetU8Direct(skillTbl, "atr_type", skillId);
                    GetGemTexture(texture, type);
                    str.format("%s%s",
                               BdatGetStrDirect(skillTbl, "name",
                                             skillId),
                               rankStr);
                    slotSkillId = skillId;
                } else {
                    texture = CUICfManager::getArcResourceAccessor()->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys00.tpl", nullptr);
                    str.format("%s",
                               BdatGetStrByTableKey("MNU_item",
                                             "name", 0x2a));
                }
                sprintf(buf, "txt_eth%02d", (u8)i + 1);
                LayoutSetTextBoxFmtValue(mLayout, buf, str.mString, nullptr);
                if (texture != nullptr) {
                    PaneSetTexPalette(pane, static_cast<TPLPalette*>(texture));
                }
            } else {
                pane->SetVisible(false);
                sprintf(buf, "txt_eth%02d", (u8)i + 1);
                LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
            }

            nw4r::lyt::Pane* refPane = mLayout->GetRootPane()->FindPaneByName(
                "nul_proportion", true);
            nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, refPane, mLayout->GetRootPane());
            u8 idx = (u8)(i + 8);
            mPage.SetSkillId(idx, slotSkillId);
            mPage.SetKind(idx, ITEM_KIND_GEM);
            mPage.SetRank(idx, slotRank);
            if (idx < 0xc) {
                mPage.mValues[idx] = slotVal;
            }
            mPage.SetPos(idx, pos);
        }
    } else {
        BdatHeader* itemTable = LookupItemTypeTable(itemId);
        u16 tableId = BdatGetItemId(itemId);
        u16 count =
            BdatGetU8Direct(itemTable, "jwl_slot", (u16)tableId);
        for (u8 j = 0; j < 3; ++j) {
            sprintf(buf, "pic_ethcol%02d", (u8)j + 1);
            nw4r::lyt::Pane* pane =
                mLayout->GetRootPane()->FindPaneByName(buf, true);
            u16 slotSkillId = 0;
            u8 slotRank = 0;
            s16 slotVal = 0;
            if ((u8)j < count) {
                void* texture = nullptr;
                pane->SetVisible(true);
                str.format("jwl_skill%d", (u8)j + 1);
                u16 gemId = BdatGetU16Direct(itemTable, str.mString, (u16)tableId);
                if (gemId != 0) {
                    slotVal = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData,
                                            "percent", gemId);
                    slotRank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData,
                                            "rankType", gemId);
                    BdatHeader* skillTbl = ::cf::CfBdat::getBtlSkillList();
                    u32 skillId = BdatGetItemId(gemId);
                    GetGemTexture(texture, BdatGetU8Direct(skillTbl, "atr_type", skillId));
                    str.format("%s", BuildItemNameStr(gemId));
                    slotSkillId = BdatGetItemId(gemId);
                } else {
                    texture = CUICfManager::getArcResourceAccessor()->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys00.tpl", nullptr);
                    str.format("%s",
                               BdatGetStrByTableKey("MNU_item",
                                             "name", 0x2a));
                }
                sprintf(buf, "txt_eth%02d", (u8)j + 1);
                LayoutSetTextBoxFmtValue(mLayout, buf, str.mString, nullptr);
                if (texture != nullptr) {
                    PaneSetTexPalette(pane, static_cast<TPLPalette*>(texture));
                }
            } else {
                sprintf(buf, "txt_eth%02d", (u8)j + 1);
                LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
                pane->SetVisible(false);
            }

            nw4r::lyt::Pane* refPane = mLayout->GetRootPane()->FindPaneByName(
                "nul_proportion", true);
            nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, refPane, mLayout->GetRootPane());
            u8 idx = (u8)(j + 8);
            mPage.SetSkillId(idx, slotSkillId);
            mPage.SetKind(idx, ITEM_KIND_GEM);
            mPage.SetRank(idx, slotRank);
            if (idx < 0xc) {
                mPage.mValues[idx] = slotVal;
            }
            mPage.SetPos(idx, pos);
        }
    }
}

// Input while the window is open.
void CMenuGetItemMulti::HandlePad() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    if ((pad->mPad.mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK) == 0) {
        mPadInputLockout = 0;
    }
    if (mPadInputLockout != 0) {
        return;
    }

    u32 confirm, cancel, down, up, detail;
    if (cf::CfGameManager::isClassicController(-1)) {
        down = (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                  (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN);
        up = pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP);
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
        up = up != 0;
        down = down != 0;
    } else {
        down = (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                  (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN);
        up = pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP);
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
        up = up != 0;
        down = down != 0;
    }

    if (confirm) {
        // Closes the help of a slot, asks whether to leave, or takes the chosen item.
        if (mSystemWindow.isOpened()) {
            if (!mSystemWindow.isIdle()) {
                return;
            }
            mSystemWindow.close();
            mCursor.SetVisible(1);
            return;
        }
        if (mSlotCursorActive != 0) {
            return;
        }
        if (mCursorIndex == 5) {
            if (mHasSpecialItem == 0) {
                mMoveState = MOVE_STATE_OPENING_LEAVE;
                char* question = BdatGetStrByTableKey("MNU_sysmes", "name", 0x1c);
                char* choiceA = BdatGetStrByTableKey("MNU_sysmes", "name", 0x1d);
                char* choiceB = BdatGetStrByTableKey("MNU_sysmes", "name", 0x1e);
                mSystemWindow.switchKindPane(2);
                mSystemWindow.setTexts(question, nullptr);
                mSystemWindow.setAnswers(choiceA, choiceB);
                mSystemWindow.setButtonHelp(0);
                mSystemWindow.open();
                mCursor.SetVisible(0);
                mAnswer = 1;
            } else {
                playUISound(5);
            }
            return;
        }
        mMoveState = MOVE_STATE_TAKE_ITEM;
        playUISound(3);
        return;
    }

    if (cancel) {
        // Back from the details to the items.
        if (mSlotCursorActive == 0) {
            return;
        }
        if (mSystemWindow.isOpened()) {
            if (!mSystemWindow.isIdle()) {
                return;
            }
            mSystemWindow.close();
            mCursor.SetVisible(1);
            return;
        }
        mSlotCursorActive = 0;
        SetCursorToSelection();
        playUISound(6);
        return;
    }

    if (up) {
        // One step back, among the filled slots of the details or among the items.
        if (mSystemWindow.isOpened()) {
            return;
        }
        if (mSlotCursorActive != 0) {
            CItemBoxPage* page = &mPage;
            for (s8 cand = mSlotCursorRow - 1; cand != mSlotCursorRow; cand--) {
                if (cand < 0) {
                    cand = 3;
                }
                if (page->GetSkillId(mSlotCursorCol * 4 + cand) != 0) {
                    mSlotCursorRow = cand;
                    break;
                }
            }
            mCursor.setRootPaneTranslate(&page->GetPos(mSlotCursorCol * 4 + mSlotCursorRow));
            return;
        }

        if (mCursorIndex == 4) {
            mCursorIndex = mVisibleItemCount - 1;
        } else {
            mCursorIndex = mCursorIndex - 1;
            if (mCursorIndex < 0) {
                mCursorIndex = 5;
            }
        }
        ShowSelectedDetail();
        SetCursorToSelection();
        playUISound(1);
        return;
    }

    if (down) {
        // One step on.
        if (mSystemWindow.isOpened()) {
            return;
        }
        if (mSlotCursorActive != 0) {
            CItemBoxPage* page = &mPage;
            for (s8 cand = mSlotCursorRow + 1; cand != mSlotCursorRow; cand++) {
                if (cand >= 4) {
                    cand = 0;
                }
                if (page->GetSkillId(mSlotCursorCol * 4 + cand) != 0) {
                    mSlotCursorRow = cand;
                    break;
                }
            }
            mCursor.setRootPaneTranslate(&page->GetPos(mSlotCursorCol * 4 + mSlotCursorRow));
            return;
        }

        if (mCursorIndex == 5) {
            mCursorIndex = 0;
        } else {
            mCursorIndex = mCursorIndex + 1;
            if (mCursorIndex >= (s32)mVisibleItemCount &&
                mCursorIndex != 5) {
                mCursorIndex = 4;
            }
        }
        ShowSelectedDetail();
        SetCursorToSelection();
        playUISound(1);
        return;
    }

    if (detail) {
        // Into the details, or the help of the chosen slot.
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
            "nul_inf", true);
        if (pane->IsVisible()) {
            if (mSlotCursorActive != 0) {
                if (mSystemWindow.isOpened()) {
                    if (!mSystemWindow.isIdle()) {
                        return;
                    }
                    mSystemWindow.close();
                    mCursor.SetVisible(1);
                    return;
                }
                CItemBoxPage* page = &mPage;
                u8 idx = mSlotCursorCol * 4 + mSlotCursorRow;
                u16 slotId = page->GetSkillId(idx);
                if (slotId == 0) {
                    return;
                }
                char* text;
                if (page->GetKind(idx) == ITEM_KIND_GEM) {
                    text = page->GetSkillText(idx);
                } else {
                    text = BdatGetStrDirect(gpItemMultiSkillBdat,
                                         "help", slotId);
                }
                mSystemWindow.switchKindPane(CSysWin::SYS_WIN_KIND_CLOSE_SINGLE);
                mSystemWindow.setTexts(text, nullptr);
                mSystemWindow.setButtonHelp(1);
                mSystemWindow.open();
                mCursor.SetVisible(0);
                return;
            }

            if (mSystemWindow.isOpened()) {
                return;
            }
            CItemBoxPage* page = &mPage;
            if (page->SelectFirstSlot()) {
                u8 sel = page->mSelSlot;
                mSlotCursorCol = sel * 0.25f;
                mSlotCursorActive = 1;
                mSlotCursorRow = sel - mSlotCursorCol * 4;
                mCursor.setRootPaneTranslate(&page->GetPos(sel));
                playUISound(2);
            } else {
                playUISound(5);
            }
            return;
        }
        if (!mSystemWindow.isOpened()) {
            playUISound(5);
        }
    }
}

// Takes the chosen item, or all of them on the "take all" button. What does not fit stays.
void CMenuGetItemMulti::TakeItems() {
    if (mCursorIndex == 4) {
        if (mItems.mCount != 0) {
            for (u8 i = 0; i < mVisibleItemCount; ++i) {
                CItemData* entry = mVisibleEntries[i];
                if (entry == nullptr) {
                    continue;
                }
                if (mIsFull[i]) {
                    continue;
                }
                if (GetItemMulti_CanStoreItem(entry->mWord.mId, entry->mWord.mKind)) {
                    entry->addToItemBlock(nullptr);
                    mVisibleEntries[i] = nullptr;
                    CQuestData::reportToQuests(QUEST_GOAL_ITEM, entry->mWord.mId, 0);
                }
            }
        } else {
            for (u8 i = 0; i < mVisibleItemCount; ++i) {
                u16 id = mVisibleItemIds[i];
                if (id == 0) {
                    continue;
                }
                if (mIsFull[i]) {
                    continue;
                }
                if (GetItemMulti_CanStoreItem(id, 0)) {
                    CItemBlock::addItem(id, 1);
                    mVisibleItemIds[i] = 0;
                    CQuestData::reportToQuests(QUEST_GOAL_ITEM, id, 0);
                }
            }
        }

        UpdateAfterTake();
        return;
    }

    // One item.
    if (mItems.mCount != 0) {
        CItemData* entry = mVisibleEntries[mCursorIndex];
        if (entry == nullptr) {
            return;
        }
        if (!mIsFull[mCursorIndex]) {
            entry->addToItemBlock(nullptr);
            mVisibleEntries[mCursorIndex] = nullptr;
            CQuestData::reportToQuests(QUEST_GOAL_ITEM, entry->mBits >> 20, 0);
            UpdateAfterTake();
            return;
        }
        u8 kind = entry->mWord.mKind;
        if (kind >= ITEM_KIND_COLLECT && kind <= ITEM_KIND_ARTS) {
            if ((int)CItemBlock::countItem(entry->mWord.mId) >= 99) {
                mMoveState = MOVE_STATE_SELECT;
                char* text = BdatGetStrByTableKey("MNU_sysmes", "name", 3);
                OpenNotice(text);
            } else {
                mMoveState = MOVE_STATE_OPENING_FULL;
                char* text = BdatGetStrByTableKey("MNU_sysmes", "name", 2);
                char* yes = BdatGetStrByTableKey("MNU_sysmes", "name", 4);
                char* no = BdatGetStrByTableKey("MNU_sysmes", "name", 5);
                OpenQuestion(text, yes, no);
            }
        } else {
            mMoveState = MOVE_STATE_OPENING_FULL;
            char* text = BdatGetStrByTableKey("MNU_sysmes", "name", 2);
            char* yes = BdatGetStrByTableKey("MNU_sysmes", "name", 4);
            char* no = BdatGetStrByTableKey("MNU_sysmes", "name", 5);
            OpenQuestion(text, yes, no);
        }
        return;
    }

    u16 id = mVisibleItemIds[mCursorIndex];
    if (id == 0) {
        return;
    }
    if (!mIsFull[mCursorIndex]) {
        CItemBlock::addItem(id, 1);
        mVisibleItemIds[mCursorIndex] = 0;
        CQuestData::reportToQuests(QUEST_GOAL_ITEM, id, 0);
        UpdateAfterTake();
        return;
    }
    u8 kind = BdatGetItemType(id);
    if (kind >= ITEM_KIND_COLLECT && kind <= ITEM_KIND_ARTS) {
        if ((int)CItemBlock::countItem(id) >= 99) {
            mMoveState = MOVE_STATE_SELECT;
            char* text = BdatGetStrByTableKey("MNU_sysmes", "name", 3);
            OpenNotice(text);
        } else {
            mMoveState = MOVE_STATE_OPENING_FULL;
            char* text = BdatGetStrByTableKey("MNU_sysmes", "name", 2);
            char* yes = BdatGetStrByTableKey("MNU_sysmes", "name", 4);
            char* no = BdatGetStrByTableKey("MNU_sysmes", "name", 5);
            OpenQuestion(text, yes, no);
        }
    } else {
        mMoveState = MOVE_STATE_OPENING_FULL;
        char* text = BdatGetStrByTableKey("MNU_sysmes", "name", 2);
        char* yes = BdatGetStrByTableKey("MNU_sysmes", "name", 4);
        char* no = BdatGetStrByTableKey("MNU_sysmes", "name", 5);
        OpenQuestion(text, yes, no);
    }
}

// Answers the question whether to open the item menu.
void CMenuGetItemMulti::HandleFullAnswer() {
    u32 confirm, cancel, down, up;
    readWindowPad(confirm, cancel, down, up);

    if (confirm) {
        if (mAnswer == 0) {
            mOpenItemMenu = 1;
        }
        mMoveState = MOVE_STATE_CLOSING_FULL;
        mSystemWindow.close();
        mCursor.SetVisible(0);
        SetCursorToSelection();
        playUISound(3);
    } else if (cancel) {
        mMoveState = MOVE_STATE_CLOSING_FULL;
        mSystemWindow.close();
        mCursor.SetVisible(0);
        SetCursorToSelection();
        playUISound(6);
    } else if (up) {
        SelectPrevAnswer();
    } else if (down) {
        SelectNextAnswer();
    }
}

// Answers the question whether to leave the rest.
void CMenuGetItemMulti::HandleLeaveAnswer() {
    u32 confirm, cancel, down, up;
    readWindowPad(confirm, cancel, down, up);

    if (confirm) {
        mMoveState = MOVE_STATE_CLOSING_LEAVE;
        mSystemWindow.close();
        mCursor.SetVisible(0);
        SetCursorToSelection();
        playUISound(3);
    } else if (cancel) {
        mMoveState = MOVE_STATE_CLOSING_LEAVE;
        mSystemWindow.close();
        mCursor.SetVisible(0);
        SetCursorToSelection();
        mAnswer = 1;
        playUISound(6);
    } else if (up) {
        SelectPrevAnswer();
    } else if (down) {
        SelectNextAnswer();
    }
}

