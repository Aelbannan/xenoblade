
#include "kyoshin/menu/CMenuGetItemMulti.hpp"
#include "kyoshin/cf/CfBdat.hpp"

#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>
#include <nw4r/ut/ut_PackedFont.h>

#include "kyoshin/code_80135FDC.hpp"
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
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CErrMes.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/menu/CMenuItem.hpp"
#include "kyoshin/CFlagBuffer.hpp"

CMenuGetItemColor gItemMultiPaneColor00(0, 0, 0, 0);
CMenuGetItemColor gItemMultiPaneColor01(0, 0, 0, 0);
CMenuGetItemColor gItemMultiPaneColor02(0x80, 0x80, 0x80, 0);
CMenuGetItemColor gItemMultiPaneColor03(0x80, 0x80, 0x80, 0);
CMenuGetItemColor gItemMultiPaneColor04(0, 0, 0, 0);
CMenuGetItemColor gItemMultiPaneColor05(0, 0, 0, 0);
CMenuGetItemColor gItemMultiPaneColor06(0xff, 0xff, 0xfa, 0);
CMenuGetItemColor gItemMultiPaneColor07(0x80, 0x80, 0x80, 0);
CMenuGetItemColor gItemMultiPaneColor08(0, 0, 0, 0);
CMenuGetItemColor gItemMultiPaneColor09(0, 0, 0, 0);
CMenuGetItemColor gItemMultiPaneColor0A(0x12, 0xa3, 0xe7, 0);
CMenuGetItemColor gItemMultiPaneColor0B(0xff, 0xff, 0xff, 0);
CMenuGetItemColor gItemMultiPaneColor0C(0xb3, 0x09, 0xc0, 0);
CMenuGetItemColor gItemMultiPaneColor0D(0xff, 0xff, 0xff, 0);
u32 gItemMultiClosePaneWord;
CMenuGetItemMulti* gpItemMultiInstance;
BdatHeader* gpItemMultiSkillBdat;

CMenuGetItemMulti::CMenuGetItemMulti(CScn* scn, u32 item0, u32 item1,
                                     u32 item2, u32 item3, bool hasItemData,
                                     bool pauseItemMenu, bool hasSpecialItem)
    : mScn(scn), mAnim(0), mInitialItem0(item0), mInitialItem1(item1),
      mInitialItem2(item2), mInitialItem3(item3), mVisibleItemCount(0),
      mCursor(NULL), mSystemWindow(0) {
    mMaxVisibleItems = 4;
    mHasSpecialItem = hasSpecialItem;
    mWindowPaneIndex = 1;
    mConfirmPending = 0;
    mHasItemData = hasItemData;
    mMoveState = MOVE_STATE_LOADING;
    field_1FC = 0;
    mPadInputLockout = 0;
    mPauseItemMenuFlag = pauseItemMenu;
    mFileHandle = 0;
    mLoadedFileData = 0;
    mSlotCursorActive = 0;
    mSlotCursorRow = 0;
    mSlotCursorCol = 0;
    mInitialSpecialItem = hasSpecialItem;
    for (int i = 0; i < 6; i++) {
        mPaneVisible[i] = 0;
        mVisibleEntries[i] = 0;
        mVisibleItemIds[i] = 0;
    }
    mItems.mCount = 0;
}

// The items come with their own data instead of four ids.
CMenuGetItemMulti::CMenuGetItemMulti(CScn* scn, const CItemFour& items)
    : mScn(scn), mAnim(0), mInitialItem0(0), mInitialItem1(0), mInitialItem2(0),
      mInitialItem3(0), mVisibleItemCount(0),
      mItems(items), mCursor(NULL), mSystemWindow(0) {
    mMaxVisibleItems = 4;
    mHasSpecialItem = 0;
    mWindowPaneIndex = 1;
    mConfirmPending = 0;
    mHasItemData = 0;
    mMoveState = MOVE_STATE_LOADING;
    field_1FC = 0;
    mPadInputLockout = 0;
    mPauseItemMenuFlag = 1;
    mFileHandle = 0;
    mLoadedFileData = 0;
    mSlotCursorActive = 0;
    mSlotCursorRow = 0;
    mSlotCursorCol = 0;
    mInitialSpecialItem = 0;
    for (int i = 0; i < 6; i++) {
        mPaneVisible[i] = 0;
        mVisibleEntries[i] = 0;
        mVisibleItemIds[i] = 0;
    }
}

CMenuGetItemMulti::~CMenuGetItemMulti() {
}

void CMenuGetItemMulti::clearSkillBdat() { gpItemMultiSkillBdat = 0; }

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
        int count = CItemBlock::getFamilyCount(id);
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
        cf::CfGameManager::setPresentationFlag(1);
        pushMenuDepth();
    }

    mFileHandle = CDeviceFile::readFile(memHandle, "common/jp/bdat_menu_mes.bin", this, 0, 0);

    buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(), "mf70_cf60_syswin09.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnim, CUICfManager::getArcResourceAccessor(), "mf70_cf60_syswin09_in.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    IDeviceFontInfo* fontObject = CDeviceFont::getFontInfo(1);
    ApplyFontToTxtPanes(rootPane, fontObject->getFont());

    nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
    if (battleFont02 != 0) {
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

    char* helpCellText = BdatTouchStringCell("MNU_kyeassign", "help", 43);
    LayoutSetTextBoxFmtValue(mLayout, "txt_help", helpCellText, 0);

    const char* fileName;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        fileName = "fileID_2";
    } else {
        fileName = "fileID_1";
    }
    u32 keyTextId = BdatGetU16ByTableKey("MNU_kyeassign", fileName, 43);
    char* buttonTexture = MakeTplNameSysFile((u16)keyTextId);
    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    TPLPalette* texture = static_cast<TPLPalette*>(
        accessor->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                              buttonTexture, NULL));
    if (texture != NULL) {
        PaneSetTexPaletteByName(mLayout, "pic_btn00", texture);
        u16 textureWidth = texture->descriptorArray->textureHeader->width;
        u16 textureHeight = texture->descriptorArray->textureHeader->height;
        nw4r::lyt::Pane* buttonPane = mLayout->GetRootPane()->FindPaneByName(
            "pic_btn00", true);
        if (buttonPane != NULL) {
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
    gItemMultiClosePaneWord = closeColor;

    const char* itemNameText = BdatTouchStringCell("MNU_sysmes", "name", 6);
    LayoutSetTextBoxFmtValue(mLayout, "txt_item05", itemNameText, 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_close00",
                   BdatTouchStringCell("MNU_kyeassign", "help", 79), 0);

    {
        u32 paneIndex;
        for (u8 i = 0; i < 4; ++i) {
            paneIndex = (u8)i + 1;
            sprintf(setupPaneName, "txt_item%02d", paneIndex);
            LayoutSetTextBoxFmtValue(mLayout, setupPaneName, "", 0);
            sprintf(setupPaneName, "txt_num%02d", paneIndex);
            LayoutSetTextBoxFmtValue(mLayout, setupPaneName, "", 0);
        }
    }

    char* collectNameText = BdatTouchStringCell("MNU_collect", "name", 16);
    LayoutSetTextBoxFmtValue(mLayout, "txt_have", collectNameText, 0);

    BdatHeader* itemFP = CBdat::getFP("MNU_item");
    LayoutSetTextBoxFmtValue(mLayout, "txt_para01",
                   BdatGetPtrDirect(itemFP, "name", 10), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para04",
                   BdatGetPtrDirect(itemFP, "name", 13), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para08",
                   BdatGetPtrDirect(itemFP, "name", 17), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para10",
                   BdatGetPtrDirect(itemFP, "name", 18), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para11",
                   BdatGetPtrDirect(itemFP, "name", 12), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para22",
                   BdatGetPtrDirect(itemFP, "name", 19), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para50",
                   BdatGetPtrDirect(itemFP, "name", 24), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para60",
                   BdatGetPtrDirect(itemFP, "name", 36), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para61",
                   BdatGetPtrDirect(itemFP, "name", 37), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para30",
                   BdatGetPtrDirect(itemFP, "name", 24), 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para23",
                   BdatGetPtrDirect(itemFP, "name", 47), 0);
    char* mainNameText = BdatTouchStringCell("MNU_main", "name", 30);
    LayoutSetTextBoxFmtValue(mLayout, "txt_titlemes", mainNameText, 0);

    nw4r::lyt::Pane* rectPane = mLayout->GetRootPane()->FindPaneByName(
        "txt_num01", true);
    gItemMultiPaneColor08 = PaneMatGetS16Quad(rectPane, 0);
    gItemMultiPaneColor09 = PaneMatGetS16Quad(rectPane, 1);
    gItemMultiPaneColor0A.a = gItemMultiPaneColor08.a;
    gItemMultiPaneColor0B.a = gItemMultiPaneColor09.a;
    gItemMultiPaneColor0C.a = gItemMultiPaneColor08.a;
    gItemMultiPaneColor0D.a = gItemMultiPaneColor09.a;

    rectPane = mLayout->GetRootPane()->FindPaneByName("txt_para01", true);
    gItemMultiPaneColor00 = PaneMatGetS16Quad(rectPane, 0);
    gItemMultiPaneColor01 = PaneMatGetS16Quad(rectPane, 1);
    gItemMultiPaneColor02.a = gItemMultiPaneColor00.a;
    gItemMultiPaneColor03.a = gItemMultiPaneColor01.a;

    rectPane = mLayout->GetRootPane()->FindPaneByName("txt_value02", true);
    gItemMultiPaneColor04 = PaneMatGetS16Quad(rectPane, 0);
    gItemMultiPaneColor05 = PaneMatGetS16Quad(rectPane, 1);
    gItemMultiPaneColor06.a = gItemMultiPaneColor04.a;
    gItemMultiPaneColor07.a = gItemMultiPaneColor05.a;

    if (mItems.mCount != 0) {
        CItemData* entry = &mItems.mItems[0];
        while (entry != &mItems.mItems[0] + mItems.mCount) {
            if (entry != NULL) {
                sprintf(itemPaneName, "txt_item%02d", mVisibleItemCount + 1);
                const char* itemName;
                if (((entry->mBits >> 16) & 0xf) == 3) {
                    ml::FixStr<32> rankText(false);
                    rankText.mString[0] = 0;
                    rankText.mLength = 0;
                    u16 rankCount = (u16)entry->getImpl()->getRank(entry);
                    itemName = entry->getImpl()->getName(entry);
                    char* rankName = BdatTouchStringCell("MNU_item",
                                                   "name",
                                                   30 - (rankCount - 1));
                    rankText.format("%s%s", itemName, rankName);
                    LayoutSetTextBoxFmtValue(mLayout, itemPaneName, rankText.mString, 0);
                } else {
                    itemName = entry->getImpl()->getName(entry);
                    LayoutSetTextBoxFmtValue(mLayout, itemPaneName, itemName, 0);
                }

                sprintf(itemPaneName, "pic_item%02d", mVisibleItemCount + 1);
                nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
                    itemPaneName, true);
                if (pane != NULL) {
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
                nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
                void* itemTexture = accessor->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, textureName, NULL);
                if (itemTexture == NULL) {
                    accessor = CUICfManager::getArcResourceAccessor();
                    itemTexture = accessor->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_com00_dmy.tpl", NULL);
                }
                if (itemTexture != NULL) {
                    PaneSetTexPaletteByName(mLayout, itemPaneName, static_cast<TPLPalette*>(itemTexture));
                }

                sprintf(itemPaneName, "txt_num%02d", mVisibleItemCount + 1);
                LayoutSetTextBoxFmtValue(mLayout, itemPaneName, "", 0);
                PaneMatSetTevColorsByName(mLayout, itemPaneName, &gItemMultiPaneColor08, &gItemMultiPaneColor09);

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
                            LayoutSetTextBoxFmtValue(mLayout, itemPaneName, getGemSlotMarkText(), 0);
                            PaneMatSetTevColorsByName(mLayout, itemPaneName, &gItemMultiPaneColor0A,
                                         &gItemMultiPaneColor0B);
                            for (u8 slot = 0; slot < slotCount; ++slot) {
                                if ((s16)entry->getImpl()->getSlotGemId(entry, slot) == -1) {
                                    CItemRec* gem = entry->getImpl()->getSlotGem(entry, slot);
                                    if (gem != NULL && gem->mSlot.mEnabled) {
                                        LayoutSetTextBoxFmtValue(mLayout, itemPaneName, getFixedGemMarkText(), 0);
                                        PaneMatSetTevColorsByName(mLayout, itemPaneName, &gItemMultiPaneColor0C,
                                                     &gItemMultiPaneColor0D);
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
                                       BdatTouchStringCell("MNU_item",
                                                    "name",
                                                    30 - ((u8)rankCount - 1)), 0);
                        PaneMatSetTevColorsByName(mLayout, itemPaneName, &gItemMultiPaneColor08,
                                     &gItemMultiPaneColor09);
                    }
                    break;
                }

                {
                    u32 special = 0;
                    u32 catN = (entry->mBits >> 16) & 0xf;
                    if (catN != 3 && catN != 9) {
                        u32 hit = BdatGetU8Direct(
                            ::cf::CfBdat::spItmItemListFileData, "item_keep",
                            (u16)(entry->mBits >> 20));
                        special = hit != 0;
                    }
                    if (catN == 12 || special != 0) {
                        mHasSpecialItem = 1;
                    }
                }
                if (!GetItemMulti_CanStoreItem(entry->mWord.mId, entry->mWord.mKind)) {
                    mPaneVisible[mVisibleItemCount] = 1;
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
                LayoutSetTextBoxFmtValue(mLayout, initialTextPaneName, BuildItemNameStr(itemId), 0);
                u32 special = 0;
                if (category != ITEM_KIND_GEM && category != ITEM_KIND_CRYSTAL) {
                    u32 hit = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData,
                                                "item_keep",
                                                itemId);
                    special = hit != 0;
                }
                if (category == ITEM_KIND_VALUABLE || special != 0) {
                    mHasSpecialItem = 1;
                }
                if (!GetItemMulti_CanStoreItem(itemId, 0)) {
                    mPaneVisible[mVisibleItemCount] = 1;
                }
                mVisibleItemIds[mVisibleItemCount++] = itemId;
            }

            sprintf(initialItemPaneName, "pic_item%02d", sourceIndex + 1);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
                initialItemPaneName, true);
            if (pane != NULL) {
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
            nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
            void* itemTexture = accessor->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, textureName, NULL);
            if (itemTexture == NULL) {
                accessor = CUICfManager::getArcResourceAccessor();
                itemTexture = accessor->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_com00_dmy.tpl", NULL);
            }
            if (itemTexture != NULL) {
                PaneSetTexPaletteByName(mLayout, initialItemPaneName, static_cast<TPLPalette*>(itemTexture));
            }

            sprintf(initialItemPaneName, "txt_num%02d", sourceIndex + 1);
            LayoutSetTextBoxFmtValue(mLayout, initialItemPaneName, "", 0);
            PaneMatSetTevColorsByName(mLayout, initialItemPaneName, &gItemMultiPaneColor08,
                         &gItemMultiPaneColor09);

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
                        LayoutSetTextBoxFmtValue(mLayout, initialItemPaneName, getGemSlotMarkText(), 0);
                        PaneMatSetTevColorsByName(mLayout, initialItemPaneName, &gItemMultiPaneColor0A,
                                     &gItemMultiPaneColor0B);
                        for (u8 slot = 0; slot < slotCount; ++slot) {
                            char slotPaneName[32];
                            sprintf(slotPaneName, "jwl_skill%d", slot + 1);
                            if (BdatGetU16Direct(itemTable, slotPaneName,
                                              (u16)tableId) != 0) {
                                LayoutSetTextBoxFmtValue(mLayout, initialItemPaneName,
                                               getFixedGemMarkText(), 0);
                                PaneMatSetTevColorsByName(mLayout, initialItemPaneName,
                                             &gItemMultiPaneColor0C, &gItemMultiPaneColor0D);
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
                                   BdatTouchStringCell("MNU_item",
                                                "name",
                                                30 - (rankCount - 1)), 0);
                    PaneMatSetTevColorsByName(mLayout, initialItemPaneName, &gItemMultiPaneColor08,
                                 &gItemMultiPaneColor09);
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
            mLayout->GetRootPane()->FindPaneByName(fullPaneName, true)->SetVisible(mPaneVisible[i]);
        }
    }

    ShowDetail(0, 0);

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
    if (mLoadedFileData != 0) {
        mtl::MemManager::deallocate(mLoadedFileData);
        mLoadedFileData = 0;
    }
    mCursor.cleanup();
    mSystemWindow.termLayout();
    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }
    mRegion.deleteRegion();
    gpItemMultiInstance = 0;
    gpItemMultiSkillBdat = 0;
    if (mItems.mCount != 0 || mHasItemData != 0) {
        popMenuDepth();
        if (getMenuDepth() == 0) {
            cf::CfGameManager::setPresentationFlag(0);
        }
        if (mItems.mCount != 0) {
            gmGameFlags &= ~GAME_FLAG_TBOX_OPENING;
            cf::CfObject* srcObj = findObjectById(cf::CfGameManager::getInstance()->mOpenTboxId);
            if (srcObj != 0 && (srcObj->mKindFlags & cf::CfObject::KIND_TBOX) != 0) {
                cf::CfGameManager::getInstance()->mOpenTboxId = 0;
                removeTboxInfo(srcObj);
                srcObj->mObjectFlags |= cf::CfObject::OBJ_FADE_REMOVE | cf::CfObject::OBJ_REMOVE;
            }
        }
    }
}

// name-guess: moves the cursor onto the selected item row (HandlePad A/up/down).
void CMenuGetItemMulti::SetCursorToSelection() {
    char buf[32];
    if (mMaxVisibleItems == 5) {
        sprintf(buf, "txt_close00");
    } else if (mMaxVisibleItems == 4) {
        sprintf(buf, "txt_item%02d", mMaxVisibleItems + 1);
    } else {
        sprintf(buf, "nul_item%02d", mMaxVisibleItems + 1);
    }
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* refPane = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, refPane, mLayout->GetRootPane());
    mCursor.setRootPaneTranslate(&pos);
}

// name-guess
void CMenuGetItemMulti::SetCursorToWindowPane() {
    nw4r::math::VEC3 pos = CSysWin::getPaneScreenPos(&mSystemWindow, mWindowPaneIndex);
    mCursor.setRootPaneTranslate(&pos);
}

void CMenuGetItemMulti::Move() {
    if (CTaskGame::getInstance()->isExiting() != 0 || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }

    switch (mMoveState) {
    case MOVE_STATE_LOADING:  // window ready: show the item-select cursor
        if (mSystemWindow.isReady() == 0) break;
        if (gpItemMultiSkillBdat == 0) break;
        mMoveState = MOVE_STATE_OPENING;
        playUISound(0x2d);
        break;
    case MOVE_STATE_OPENING:  // opening animation: position the cursor on the active item
        if (advanceAnimTransform(mAnim, 1.0f) == 0) break;
        mCursor.SetVisible(1);
        SetCursorToSelection();
        mMoveState = MOVE_STATE_SELECT;
        break;
    case MOVE_STATE_SELECT:  // idle: pad-input handler
        HandlePad();
        break;
    case MOVE_STATE_CLOSING:  // closing animation: flag the fade-out
        if (AnimRewindFrame(mAnim, 1.0f) == 0) break;
        mRemoveRequest = 1;
        break;
    case MOVE_STATE_TAKE_ITEM:  // closing: teardown handler
        PruneEntries();
        break;
    case MOVE_STATE_OPENING_FULL:  // window active: cursor follows the slot selection
        if (mSystemWindow.isIdle() == 0) break;
        mCursor.SetVisible(1);
        SetCursorToWindowPane();
        mMoveState = MOVE_STATE_ASK_FULL;
        break;
    case MOVE_STATE_ASK_FULL:  // window selection: pad-input handler
        HandleWindowPadOnce();
        break;
    case MOVE_STATE_CLOSING_FULL:  // confirm selection: open the item menu for the active item
        if (mSystemWindow.isIdle() == 0) break;
        if (mConfirmPending != 0) {
            u32 cat;
            if (mItems.mCount != 0) {
                cat = (mVisibleEntries[mMaxVisibleItems]->mBits >> 16) & 0xF;
            } else {
                cat = BdatGetItemType(mVisibleItemIds[mMaxVisibleItems]) & 0xff;
            }
            CUICfManager::queueItemMenu((u8)cat, nullptr, mPauseItemMenuFlag);
            mMoveState = MOVE_STATE_ITEM_MENU;
            mConfirmPending = 0;
        } else {
            mCursor.SetVisible(1);
            mMoveState = MOVE_STATE_SELECT;
        }
        break;
    case MOVE_STATE_OPENING_LEAVE:  // window active (alt): cursor follows the slot selection
        if (mSystemWindow.isIdle() == 0) break;
        mCursor.SetVisible(1);
        SetCursorToWindowPane();
        mMoveState = MOVE_STATE_ASK_LEAVE;
        break;
    case MOVE_STATE_ASK_LEAVE:  // window selection (alt): pad-input handler
        HandleWindowPadAuto();
        break;
    case MOVE_STATE_CLOSING_LEAVE: // confirm from slot state: reopen or confirm
        if (mSystemWindow.isIdle() == 0) break;
        if (mWindowPaneIndex == 0) {
            mMoveState = MOVE_STATE_CLOSING;
            playUISound(0x89);
        } else {
            mCursor.SetVisible(1);
            mMoveState = MOVE_STATE_SELECT;
        }
        break;
    case MOVE_STATE_ITEM_MENU: // menu closing: reposition the cursor on the active item
        if (CMenuItem::isCreated() != 0) break;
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
        mFileHandle->mData = 0;
        mLoadedFileData = data;
        if (CBdat::getInstance()->getFP("MNU_skill") == 0) {
            CBdat::setBdatEntry(5, mLoadedFileData);
        }
        gpItemMultiSkillBdat = CBdat::getFP("MNU_skill");
        mFileHandle = 0;
        return true;
    }
    return false;
}

void CMenuGetItemMulti::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() != 0 || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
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

CMenuGetItemMulti* CMenuGetItemMulti::create(CProcess* pParent, CScn* pScene, u32 a, u32 b, u32 c,
                         u32 d, bool e, bool f, bool g) {
    if (gpItemMultiInstance != 0) {
        return 0;
    }
    CMenuGetItemMulti* obj = new (CWorkThreadSystem::getWorkMem())
        CMenuGetItemMulti(pScene, a, b, c, d, e, f, g);
    gpItemMultiInstance = obj;
    obj->Regist(pParent, false);
    return gpItemMultiInstance;
}

CMenuGetItemMulti* CMenuGetItemMulti::createSimple(CProcess* parent, CScn* pScene, CItemFour* pItems) {
    if (gpItemMultiInstance != 0) {
        return 0;
    }
    CMenuGetItemMulti* obj = new (CWorkThreadSystem::getWorkMem())
        CMenuGetItemMulti(pScene, *pItems);
    gpItemMultiInstance = obj;
    obj->Regist(parent, false);
    return gpItemMultiInstance;
}

unsigned long CMenuGetItemMulti::isActive() { return gpItemMultiInstance != 0; }

// Moves the remaining items together and shows them.
void CMenuGetItemMulti::RefreshList() {
    mHasSpecialItem = 0;
    for (u8 i = 0; i < 4; ++i) {
        char buf[32];
        sprintf(buf, "txt_item%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
        sprintf(buf, "txt_num%02d", i + 1);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
        sprintf(buf, "pic_item%02d", i + 1);
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != 0) {
            pane->SetVisible(false);
        }
        mPaneVisible[i] = 0;
    }

    if (mItems.mCount != 0) {
        // Compact the non-null visible entries into the front of the list.
        CItemData* tmp[4] = {0, 0, 0, 0};
        u8 n = 0;
        for (u8 i = 0; i < mVisibleItemCount; ++i) {
            if (mVisibleEntries[i] != 0) {
                tmp[n++] = mVisibleEntries[i];
            }
        }
        mVisibleEntries[0] = tmp[0];
        mVisibleEntries[1] = tmp[1];
        mVisibleEntries[2] = tmp[2];
        mVisibleEntries[3] = tmp[3];
        mVisibleItemCount = n;

        for (u8 i = 0; i < mVisibleItemCount; ++i) {
            CItemData* entry = mVisibleEntries[i];
            if (entry != 0) {
                char nameBuf[32];
                sprintf(nameBuf, "txt_item%02d", i + 1);
                const char* itemName;
                if (((entry->mBits >> 16) & 0xF) == 3) {
                    ml::FixStr<32> rankText(false);
                    rankText.mString[0] = 0;
                    rankText.mLength = 0;
                    u16 rankCount = (u16)entry->getImpl()->getRank(entry);
                    itemName = entry->getImpl()->getName(entry);
                    char* rankName = BdatTouchStringCell("MNU_item",
                                                   "name",
                                                   30 - (rankCount - 1));
                    rankText.format("%s%s", itemName, rankName);
                    LayoutSetTextBoxFmtValue(mLayout, nameBuf, rankText.mString, 0);
                } else {
                    itemName = entry->getImpl()->getName(entry);
                    LayoutSetTextBoxFmtValue(mLayout, nameBuf, itemName, 0);
                }

                if (!GetItemMulti_CanStoreItem(entry->mWord.mId, entry->mWord.mKind)) {
                    mPaneVisible[i] = 1;
                } else {
                    mPaneVisible[i] = 0;
                }

                u32 raw = entry->mBits;
                u32 cat2 = (raw >> 16) & 0xF;
                int special2 = 0;
                if (cat2 != ITEM_KIND_GEM && cat2 != ITEM_KIND_CRYSTAL) {
                    special2 = GetItemMulti_GetFlag(::cf::CfBdat::spItmItemListFileData, "item_keep",
                                                    raw >> 20);
                }
                if (cat2 == ITEM_KIND_VALUABLE || special2 != 0) {
                    mHasSpecialItem = 1;
                }
            } else {
                mPaneVisible[i] = 0;
            }

            char paneName[32];
            sprintf(paneName, "pic_item%02d", i + 1);
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(paneName, true);
            if (pane != 0) {
                pane->SetVisible(entry != 0);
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
            void* itemTexture = CUICfManager::getArcResourceAccessor()->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, textureName, NULL);
            if (itemTexture == NULL) {
                itemTexture = CUICfManager::getArcResourceAccessor()->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_com00_dmy.tpl", NULL);
            }
            if (itemTexture != NULL) {
                PaneSetTexPaletteByName(mLayout, paneName, static_cast<TPLPalette*>(itemTexture));
            }

            sprintf(paneName, "txt_num%02d", i + 1);
            LayoutSetTextBoxFmtValue(mLayout, paneName, "", 0);
            PaneMatSetTevColorsByName(mLayout, paneName, &gItemMultiPaneColor08,
                         &gItemMultiPaneColor09);

            switch ((int)((entry->mBits >> 16) & 0xF)) {
            case ITEM_KIND_WEAPON:
            case ITEM_KIND_HEAD:
            case ITEM_KIND_BODY:
            case ITEM_KIND_ARM:
            case ITEM_KIND_WAIST:
            case ITEM_KIND_LEGG: {
                u8 slotCount = (u8)entry->getImpl()->getSlotNum(entry);
                if (slotCount != 0) {
                    LayoutSetTextBoxFmtValue(mLayout, paneName, getGemSlotMarkText(), 0);
                    PaneMatSetTevColorsByName(mLayout, paneName, &gItemMultiPaneColor0A,
                                 &gItemMultiPaneColor0B);
                    for (u8 slot = 0; slot < slotCount; ++slot) {
                        if ((s16)entry->getImpl()->getSlotGemId(entry, slot) == -1) {
                            CItemRec* gem = entry->getImpl()->getSlotGem(entry, slot);
                            if (gem != NULL && gem->mSlot.mEnabled) {
                                LayoutSetTextBoxFmtValue(mLayout, paneName, getFixedGemMarkText(), 0);
                                PaneMatSetTevColorsByName(mLayout, paneName, &gItemMultiPaneColor0C,
                                             &gItemMultiPaneColor0D);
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
                               BdatTouchStringCell("MNU_item",
                                            "name",
                                            30 - ((u8)rankCount - 1)), 0);
                PaneMatSetTevColorsByName(mLayout, paneName, &gItemMultiPaneColor08,
                             &gItemMultiPaneColor09);
                break;
            }
            }
        }
    } else {
        // Compact the non-null visible item ids into the front of the list.
        u16 tmp[4] = {0, 0, 0, 0};
        u8 n = 0;
        for (u8 i = 0; i < mVisibleItemCount; ++i) {
            if (mVisibleItemIds[i] != 0) {
                tmp[n++] = mVisibleItemIds[i];
            }
        }
        mVisibleItemIds[0] = tmp[0];
        mVisibleItemIds[1] = tmp[1];
        mVisibleItemIds[2] = tmp[2];
        mVisibleItemIds[3] = tmp[3];
        mVisibleItemCount = n;

        for (u8 i = 0; i < mVisibleItemCount; ++i) {
            u16 itemId = mVisibleItemIds[i];
            BdatHeader* itemTable = LookupItemTypeTable(itemId);
            u8 category = (u8)BdatGetItemType(itemId);
            u16 tableId = BdatGetItemId(itemId);
            if (itemId != 0) {
                char nameBuf[32];
                sprintf(nameBuf, "txt_item%02d", i + 1);
                LayoutSetTextBoxFmtValue(mLayout, nameBuf, BuildItemNameStr(itemId), 0);

                mPaneVisible[i] = GetItemMulti_CanStoreItem(itemId, 0) == 0;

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
            if (pane != 0) {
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
            void* itemTexture = CUICfManager::getArcResourceAccessor()->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, textureName, NULL);
            if (itemTexture == NULL) {
                itemTexture = CUICfManager::getArcResourceAccessor()->GetResource(
                    nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf00_com00_dmy.tpl", NULL);
            }
            if (itemTexture != NULL) {
                PaneSetTexPaletteByName(mLayout, paneName, static_cast<TPLPalette*>(itemTexture));
            }

            sprintf(paneName, "txt_num%02d", i + 1);
            LayoutSetTextBoxFmtValue(mLayout, paneName, "", 0);
            PaneMatSetTevColorsByName(mLayout, paneName, &gItemMultiPaneColor08,
                         &gItemMultiPaneColor09);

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
                    LayoutSetTextBoxFmtValue(mLayout, paneName, getGemSlotMarkText(), 0);
                    PaneMatSetTevColorsByName(mLayout, paneName, &gItemMultiPaneColor0A,
                                 &gItemMultiPaneColor0B);
                    for (u8 slot = 0; slot < slotCount; ++slot) {
                        char slotPaneName[32];
                        sprintf(slotPaneName, "jwl_skill%d", slot + 1);
                        if (BdatGetU16Direct(itemTable, slotPaneName, tableId) != 0) {
                            LayoutSetTextBoxFmtValue(mLayout, paneName, getFixedGemMarkText(), 0);
                            PaneMatSetTevColorsByName(mLayout, paneName, &gItemMultiPaneColor0C,
                                         &gItemMultiPaneColor0D);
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
                               BdatTouchStringCell("MNU_item",
                                            "name",
                                            30 - (rankCount - 1)), 0);
                PaneMatSetTevColorsByName(mLayout, paneName, &gItemMultiPaneColor08,
                             &gItemMultiPaneColor09);
                break;
            }
            }
        }
    }

    // Full-pane visibility + special-item colour, then re-centre the cursor.
    for (u8 i = 0; i < 4; ++i) {
        char buf[32];
        sprintf(buf, "pic_full%02d", i + 1);
        mLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(mPaneVisible[i]);
    }
    if (mInitialSpecialItem != 0) {
        mHasSpecialItem = 1;
    }
    if (mHasSpecialItem != 0) {
        PaneSetVtxColorByName(mLayout, "txt_close00", 0x777777ff);
    } else {
        PaneSetVtxColorByName(mLayout, "txt_close00", gItemMultiClosePaneWord);
    }
    mMaxVisibleItems = 0;
    SetCursorToSelection();

    if (mItems.mCount != 0) {
        CItemData* entry = mVisibleEntries[mMaxVisibleItems];
        if (entry != 0) {
            ShowDetail(entry->mBits >> 20, entry);
        } else {
            ShowDetail(0, 0);
        }
    } else {
        u16 id = mVisibleItemIds[mMaxVisibleItems];
        if (id != 0) {
            ShowDetail(id, 0);
        } else {
            ShowDetail(0, 0);
        }
    }
}

// Adjust the item-multi pane layout for the visible-item count: each hidden
// item (4 - mVisibleItemCount, clamped at 0) shrinks the item-text pane
// height and shifts the close/other panes down by 32 units per step.
void CMenuGetItemMulti::FitPanes() {
    s32 count = 4 - (s32)mVisibleItemCount;
    if (count < 0) {
        count = 0;
    }

    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "win_main", true);
    if (pane != 0) {
        nw4r::lyt::Size size = pane->GetSize();
        size.height -= 32.0f * (f32)count;
        pane->SetSize(size);
    }
    pane = mLayout->GetRootPane()->FindPaneByName(
        "txt_item05", true);
    if (pane != 0) {
        nw4r::math::VEC3 pos = pane->GetTranslate();
        pos.y = pos.y + 32.0f * (f32)count;
        pane->SetTranslate(pos);
    }
    pane = mLayout->GetRootPane()->FindPaneByName(
        "txt_close00", true);
    if (pane != 0) {
        nw4r::math::VEC3 pos = pane->GetTranslate();
        pos.y = pos.y + 32.0f * (f32)count;
        pane->SetTranslate(pos);
    }
    pane = mLayout->GetRootPane()->FindPaneByName(
        "nul_close00", true);
    if (pane != 0) {
        nw4r::math::VEC3 pos = pane->GetTranslate();
        pos.y = pos.y + 32.0f * (f32)count;
        pane->SetTranslate(pos);
    }
}

// The details of an item, by its category.
void CMenuGetItemMulti::ShowDetail(u16 itemId, CItemData* data) {
    ClearRanks();
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "nul_inf", true);
    if (pane != 0) {
        pane->SetVisible(itemId != 0);
    }
    if (itemId != 0) {
        setLayoutTextBoxNumber(mLayout, "txt_havenum", CItemBlock::getFamilyCount((data != 0) ? data->getId() : itemId));
        u8 cat = (data != 0) ? data->getKind() : BdatGetItemType(itemId);
        switch (cat) {
        case ITEM_KIND_WEAPON:
            ShowEquipped(itemId, data);
            break;
        case ITEM_KIND_HEAD:
        case ITEM_KIND_BODY:
        case ITEM_KIND_ARM:
        case ITEM_KIND_WAIST:
        case ITEM_KIND_LEGG:
            ShowEntryDetailPanes(itemId, data);
            break;
        case ITEM_KIND_GEM:
            ShowItemRank(itemId, data);
            break;
        case ITEM_KIND_CRYSTAL:
            FillEntryRankPane(data);
            break;
        case ITEM_KIND_COLLECT:
            ShowIdCategoryPanes(itemId);
            break;
        case ITEM_KIND_ARTS:
            ShowCat13(itemId);
            break;
        }
    }
}

// Empties the details.
void CMenuGetItemMulti::ClearRanks() {
    f32 f = 0.0f;
    for (u8 i = 0; i < 12; i++) {
        mPage.mItemIds[i] = 0;
        f32 temp[3] = {f, f, f};
        mPage.mPos[i].x = temp[0];
        mPage.mPos[i].y = temp[1];
        mPage.mPos[i].z = temp[2];
    }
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
    LayoutSetTextBoxFmtValue(mLayout, "txt_havenum", "", 0);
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
    LayoutSetTextBoxFmtValue(mLayout, "txt_value30", "", 0);

    for (u8 i = 0; i < 4; ++i) {
        char buf[32];
        sprintf(buf, "txt_para%02d", i * 2 + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
        sprintf(buf, "txt_value%02d", i + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
    }
}

// The details of a weapon.
void CMenuGetItemMulti::ShowEquipped(u16 itemId,
                                        CItemData* data) {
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

    BdatHeader* font = ::cf::CfBdat::spItmWpnListFileData;
    BdatGetItemType(itemId);
    u16 tableId = BdatGetItemId(itemId);

    u16 w1 = BdatGetU16Direct(font, "dmg_low", (u16)tableId);
    u16 w2 = BdatGetU16Direct(font, "dmg_hi", (u16)tableId);
    u8 armPhy = BdatGetU8Direct(font, "arm_phy", (u16)tableId);
    u8 armEth = BdatGetU8Direct(font, "arm_eth", (u16)tableId);
    u8 attLev = BdatGetU8Direct(font, "att_lev", (u16)tableId);
    u8 speed = BdatGetU8Direct(font, "speed", (u16)tableId);
    f32 total = (f32)(u32)speed / 10.0f;
    u8 grdRate = BdatGetU8Direct(font, "grd_rate", (u16)tableId);
    u8 flags = BdatGetU8Direct(font, "flag", (u16)tableId);

    if ((flags & 4) != 0) {
        cf::CtrlObjectParamEntry* mgr = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
        w1 = 1.4f * (f32)(int)(w1 * (u16)mgr->getTableLevel());
        w2 = 1.5f * (f32)(int)(w2 * (u16)mgr->getTableLevel());
        if (w1 >= 999) {
            w1 = 999;
        }
        if (w2 >= 999) {
            w2 = 999;
        }
    }

    // First non-empty per-level entry contributes its height to the total.
    for (u32 i = 1; i <= 10; ++i) {
        char buf[0x20];
        sprintf(buf, "equip_pc%d", (u8)i);
        if (BdatGetU8Direct(font, buf, (u16)tableId) != 0) {
            total += getAttackInterval((u8)i);
            break;
        }
    }

    calcDamageRate((u16)w1, (u16)w2, 0, total);

    ml::FixStr<32> str;
    char* midText = BdatTouchStringCell("MNU_item", "name", 11);
    str.format("%d%s%d", (u16)w1, midText, (u16)w2);
    LayoutSetTextBoxFmtValue(mLayout, "txt_value02", str.mString, 0);
    setLayoutTextBoxNumber(mLayout, "txt_value08", (u8)armPhy);
    setLayoutTextBoxNumber(mLayout, "txt_value09", (u8)armEth);

    // Two more formatted lines: when the lookup byte is set they show the
    // 127/128 rank strings, otherwise the raw byte value.
    char* s7f = BdatTouchStringCell("MNU_item", "name", 0x7f);
    char* s80 = BdatTouchStringCell("MNU_item", "name", 0x80);
    if ((u8)attLev != 0) {
        str.format("%s%d%s", s7f, attLev, s80);
    } else {
        str.format("%d%s", (u8)attLev, s80);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_value04", str.mString, 0);

    char* t7f = BdatTouchStringCell("MNU_item", "name", 0x7f);
    char* t80 = BdatTouchStringCell("MNU_item", "name", 0x80);
    if ((u8)grdRate != 0) {
        str.format("%s%d%s", t7f, grdRate, t80);
    } else {
        str.format("%d%s", (u8)grdRate, t80);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_value07", str.mString, 0);

    // Clear the description panes.
    LayoutSetTextBoxFmtValue(mLayout, "txt_value22", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para24", "", 0);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para25", "", 0);

    PaneMatSetTevColorsByName(mLayout, "txt_para01", &gItemMultiPaneColor00, &gItemMultiPaneColor01);
    PaneMatSetTevColorsByName(mLayout, "txt_para10", &gItemMultiPaneColor00, &gItemMultiPaneColor01);
    PaneMatSetTevColorsByName(mLayout, "txt_para11", &gItemMultiPaneColor00, &gItemMultiPaneColor01);
    PaneMatSetTevColorsByName(mLayout, "txt_para04", &gItemMultiPaneColor00, &gItemMultiPaneColor01);
    PaneMatSetTevColorsByName(mLayout, "txt_para08", &gItemMultiPaneColor00, &gItemMultiPaneColor01);
    PaneMatSetTevColorsByName(mLayout, "txt_para22", &gItemMultiPaneColor02, &gItemMultiPaneColor03);
    PaneMatSetTevColorsByName(mLayout, "txt_para23", &gItemMultiPaneColor02, &gItemMultiPaneColor03);

    FillRankSlots(itemId, data);
}

// The details of armour.
void CMenuGetItemMulti::ShowEntryDetailPanes(u16 itemId, CItemData* data) {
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

    BdatHeader* itemFont = ::cf::CfBdat::spItmEquipListFileData;
    BdatGetItemType(itemId);
    u16 tableId = BdatGetItemId(itemId);
    u8 v1 = BdatGetU8Direct(itemFont, "arm_phy", (u16)tableId);
    u8 v2 = BdatGetU8Direct(itemFont, "arm_eth", (u16)tableId);
    u8 v3 = BdatGetU8Direct(itemFont, "eva_rate", (u16)tableId);
    setLayoutTextBoxNumber(mLayout, "txt_value08", (u8)v1);
    setLayoutTextBoxNumber(mLayout, "txt_value09", (u8)v2);
    setLayoutTextBoxNumber(mLayout, "txt_value22", (u8)v3);

    // The kind of armour.
    BdatHeader* rankFont = ::cf::CfBdat::spItmEquipListFileData;
    u8 rankVal = BdatGetU8Direct(rankFont, "arm_type",
                                BdatGetItemId(itemId));
    s32 rank = rankVal & 0xff;
    char* rankName;
    switch (rank) {
    case 3:
        rankName = BdatTouchStringCell("MNU_item", "name", 0x32);
        break;
    case 2:
        rankName = BdatTouchStringCell("MNU_item", "name", 0x31);
        break;
    case 1:
        rankName = BdatTouchStringCell("MNU_item", "name", 0x30);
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
        rankName = BdatTouchStringCell("MNU_item", "name", 0x2e);
        break;
    default:
        rankName = 0;
        break;
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_para24", rankName, 0);

    // The weight class.
    char* rankSuffix = 0;
    switch ((u8)rankVal - 4) {
    case 0:
        rankSuffix = BdatTouchStringCell("pc_arts", "name", 0x77);
        break;
    case 1:
        rankSuffix = BdatTouchStringCell("pc_arts", "name", 0x78);
        break;
    case 2:
        rankSuffix = BdatTouchStringCell("pc_arts", "name", 0x79);
        break;
    case 3:
        rankSuffix = BdatTouchStringCell("pc_arts", "name", 0x7a);
        break;
    case 4:
        rankSuffix = BdatTouchStringCell("pc_arts", "name", 0x7b);
        break;
    case 5:
        rankSuffix = BdatTouchStringCell("pc_arts", "name", 0x7c);
        break;
    case 6:
        rankSuffix = BdatTouchStringCell("pc_arts", "name", 0x7d);
        break;
    case 7:
        rankSuffix = BdatTouchStringCell("pc_arts", "name", 0x7e);
        break;
    case 8:
        rankSuffix = BdatTouchStringCell("pc_arts", "name", 0x7f);
        break;
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_para25", rankSuffix, 0);

    PaneMatSetTevColorsByName(mLayout, "txt_para01", &gItemMultiPaneColor02, &gItemMultiPaneColor03);
    PaneMatSetTevColorsByName(mLayout, "txt_para10", &gItemMultiPaneColor00, &gItemMultiPaneColor01);
    PaneMatSetTevColorsByName(mLayout, "txt_para11", &gItemMultiPaneColor00, &gItemMultiPaneColor01);
    PaneMatSetTevColorsByName(mLayout, "txt_para04", &gItemMultiPaneColor02, &gItemMultiPaneColor03);
    PaneMatSetTevColorsByName(mLayout, "txt_para08", &gItemMultiPaneColor02, &gItemMultiPaneColor03);
    PaneMatSetTevColorsByName(mLayout, "txt_para22", &gItemMultiPaneColor00, &gItemMultiPaneColor01);
    PaneMatSetTevColorsByName(mLayout, "txt_para23", &gItemMultiPaneColor00, &gItemMultiPaneColor01);

    FillRankSlots(itemId, data);
}

// The details of a gem.
void CMenuGetItemMulti::ShowItemRank(u16 itemId, CItemData* data) {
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
    if (data != 0) {
        curId = data->mBits >> 20;
    }

    // No-entry path validates the id through the item table (result unused).
    if (data == 0) {
        BdatGetItemType(curId);
    }

    u16 rowId = data != 0 ? data->getSkillId() : BdatGetItemId(curId);

    u8 rank = data != 0 ? data->getRank() : BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", curId);
    char* rankName = BdatTouchStringCell("MNU_item", "name", 30 - (rank - 1));
    LayoutSetTextBoxFmtValue(mLayout, "txt_value50", rankName, 0);

    u16 v = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", rowId);
    char* rankText = BdatTouchStringCell("MNU_shop", "name", 0xf);
    if (data != 0) {
        setLayoutTextBoxNumber(mLayout, "txt_value51",
                      data->getImpl()->getSkillValue(data));
    } else {
        LayoutSetTextBoxFmtValue(mLayout, "txt_value51",
                      (v == 1) ? "" : rankText, 0);
    }

    const char* itemName = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", rowId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para51", itemName, 0);

    u8 attach = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", rowId);
    LayoutSetTextBoxFmtValue(mLayout, "txt_para52",
                             BdatTouchStringCell("MNU_item", "name", attach + 0x15), 0);

    nw4r::lyt::Pane* slotPane = mLayout->GetRootPane()->FindPaneByName(
        "txt_para51", true);
    nw4r::lyt::Pane* refPane = mLayout->GetRootPane()->FindPaneByName(
        "nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(slotPane, refPane, mLayout->GetRootPane());

    mPage.mItemIds[8] = rowId;
    mPage.mKinds[8] = 0;
    mPage.SetPos(8, pos);
}

// The details of a crystal: its skills.
void CMenuGetItemMulti::FillEntryRankPane(CItemData* data) {
    if (data == 0) {
        return;
    }

    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "nul_para_30", true);
    pane->SetVisible(true);

    u16 rankCount = (u16)data->getImpl()->getRank(data);
    char* rankName = BdatTouchStringCell("MNU_item",
                                   "name",
                                   30 - ((u8)rankCount - 1));
    LayoutSetTextBoxFmtValue(mLayout, "txt_value30", rankName, 0);

    u8 paneNo = 0;
    for (u8 i = 0; i < 4; ++i) {
        s32 itemId = (u16)data->getImpl()->getSlotSkillId(data, i);
        if (itemId <= 0) {
            continue;
        }
        char paneName[32];
        sprintf(paneName, "txt_para%02d", paneNo * 2 + 0x1f);
        const char* itemName = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", itemId);
        LayoutSetTextBoxFmtValue(mLayout, paneName, itemName, 0);

        nw4r::lyt::Pane* slotPane =
            mLayout->GetRootPane()->FindPaneByName(paneName, true);
        nw4r::lyt::Pane* refPane = mLayout->GetRootPane()->FindPaneByName(
            "nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(slotPane, refPane, mLayout->GetRootPane());

        u8 idx = (u8)(i + 8);
        if (idx < 0xc) {
            mPage.mItemIds[idx] = itemId;
        }
        if (idx < 0xc) {
            mPage.mKinds[idx] = 9;
        }
        mPage.SetPos(idx, pos);

        ml::FixStr<32> str;
        sprintf(paneName, "txt_value%02d", paneNo + 0x1f);
        u32 slotId = data->getImpl()->getSlotSkillValue(data, i);
        str.format("%d%s", (u16)slotId,
                   BdatTouchStringCell("MNU_item", "name", 0x21));
        LayoutSetTextBoxFmtValue(mLayout, paneName, str.mString, 0);

        ++paneNo;
    }
}

void CMenuGetItemMulti::ShowIdCategoryPanes(u16 itemId) {
    // Show the five panes this category touches.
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

    // Item id -> table id, then fill the rank-name and description panes.
    BdatHeader* tbl = ::cf::CfBdat::spItmCollectListFileData;
    BdatGetItemType(itemId);
    u16 tableId = BdatGetItemId(itemId);
    u8 rankN = BdatGetU8Direct(tbl, "type", (u16)tableId);
    char* rankText = BdatTouchStringCell(
        "MNU_collect", "name", (u8)rankN);
    LayoutSetTextBoxFmtValue(mLayout, "txt_value60", rankText, 0);

    u8 descId = BdatGetU8Direct(tbl, "mapID", (u16)tableId);
    char* text;
    if ((u8)descId == 0x1a) {
        text = BdatTouchStringCell("MNU_collect", "name", 20);
    } else {
        text = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", (u8)descId);
    }
    LayoutSetTextBoxFmtValue(mLayout, "txt_value61", text, 0);
}

// The details of an arts book: whether the character has learnt it.
void CMenuGetItemMulti::ShowCat13(u16 itemId) {
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
        "nul_para_80", true);
    pane->SetVisible(true);

    BdatHeader* tbl = ::cf::CfBdat::spItmArtsListFileData;
    BdatGetItemType(itemId);
    u16 tableId = BdatGetItemId(itemId);
    u8 kind = BdatGetU8Direct(tbl, "memory_type", tableId);
    u8 pcType = BdatGetU8Direct(tbl, "pc_type", tableId);
    u8 getArts = BdatGetU8Direct(tbl, "get_arts", tableId);
    u8 artIdx = BdatGetU8ByTableKey("pc_arts", "idx", getArts);
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(pcType);
    u8 row = (u8)lookup->getCurrentRowKey();
    cf::CtrlObjectParamArtsState* art = &lookup->artsTable.rows[row].arts[artIdx];
    char* rankName = BdatTouchStringCell("MNU_item", "name", 0x2c);

    switch (kind) {
    case 1:
        if (art->mLevel != 0) {
            rankName = BdatTouchStringCell("MNU_item", "name", 0x2b);
        }
        break;
    case 2:
        if ((art->mFlags >> 7) & 1) {
            rankName = BdatTouchStringCell("MNU_item", "name", 0x2b);
        }
        break;
    case 3:
        if ((art->mFlags >> 6) & 1) {
            rankName = BdatTouchStringCell("MNU_item", "name", 0x2b);
        }
        break;
    }

    LayoutSetTextBoxFmtValue(mLayout, "txt_para80", rankName, 0);
}

// The gem slots of a weapon or armour.
void CMenuGetItemMulti::FillRankSlots(u16 itemId, CItemData* data) {
    ml::FixStr<32> str(false);
    str.mString[0] = 0;
    str.mLength = 0;
    char buf[32];
    if (data != NULL && data->mBits != 0) {
        int count = data->getGemSlotNum();
        for (u8 i = 0; i < 3; ++i) {
            sprintf(buf, "pic_ethcol%02d", (u8)i + 1);
            nw4r::lyt::Pane* pane =
                mLayout->GetRootPane()->FindPaneByName(buf, true);
            u16 slotItemId = 0;
            u8 slotRank = 0;
            s16 slotVal = 0;
            if ((u8)i < count) {
                void* texture = 0;
                pane->SetVisible(true);
                const CItemRec* slot = data->getGemSlot(i);
                if (slot != 0 && slot->mSlot.mEnabled) {
                    u16 skillId = slot->mSlot.mId;
                    BdatHeader* fontTbl = ::cf::CfBdat::getBtlSkillList();
                    slotRank = slot->mWord.mRank;
                    slotVal = slot->mWord.mValue;
                    char* rankStr = BdatTouchStringCell(
                        "MNU_item", "name",
                        30 - (slotRank - 1));
                    u8 type = BdatGetU8Direct(fontTbl, "atr_type", skillId);
                    switch (type) {
                    case cf::ELEMENT_NONE:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys00.tpl", NULL);
                        break;
                    case cf::ELEMENT_FIRE:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys01.tpl", NULL);
                        break;
                    case cf::ELEMENT_WATER:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys02.tpl", NULL);
                        break;
                    case cf::ELEMENT_ELECTRIC:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys03.tpl", NULL);
                        break;
                    case cf::ELEMENT_ICE:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys04.tpl", NULL);
                        break;
                    case cf::ELEMENT_WIND:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys05.tpl", NULL);
                        break;
                    case cf::ELEMENT_EARTH:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys06.tpl", NULL);
                        break;
                    }
                    str.format("%s%s",
                               BdatGetPtrDirect(fontTbl, "name",
                                             skillId),
                               rankStr);
                    slotItemId = skillId;
                } else {
                    texture = CUICfManager::getArcResourceAccessor()->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys00.tpl", NULL);
                    str.format("%s",
                               BdatTouchStringCell("MNU_item",
                                             "name", 0x2a));
                }
                sprintf(buf, "txt_eth%02d", (u8)i + 1);
                LayoutSetTextBoxFmtValue(mLayout, buf, str.mString, 0);
                if (texture != 0) {
                    PaneSetTexPalette(pane, static_cast<TPLPalette*>(texture));
                }
            } else {
                pane->SetVisible(false);
                sprintf(buf, "txt_eth%02d", (u8)i + 1);
                LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
            }

            nw4r::lyt::Pane* refPane = mLayout->GetRootPane()->FindPaneByName(
                "nul_proportion", true);
            nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, refPane, mLayout->GetRootPane());
            u8 idx = (u8)(i + 8);
            if (idx < 0xc) {
                mPage.mItemIds[idx] = slotItemId;
            }
            if (idx < 0xc) {
                mPage.mKinds[idx] = 3;
            }
            if (idx < 0xc) {
                mPage.mRanks[idx] = slotRank;
            }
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
            u16 slotId = 0;
            u8 rankCnt = 0;
            s16 altFlag = 0;
            if ((u8)j < count) {
                void* texture = 0;
                pane->SetVisible(true);
                str.format("jwl_skill%d", (u8)j + 1);
                u16 id = BdatGetU16Direct(itemTable, str.mString, (u16)tableId);
                if (id != 0) {
                    altFlag = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData,
                                            "percent", id);
                    rankCnt = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData,
                                            "rankType", id);
                    BdatHeader* skillTbl = ::cf::CfBdat::getBtlSkillList();
                    u32 skillId = BdatGetItemId(id);
                    switch (BdatGetU8Direct(skillTbl, "atr_type", skillId)) {
                    case cf::ELEMENT_NONE:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys00.tpl", NULL);
                        break;
                    case cf::ELEMENT_FIRE:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys01.tpl", NULL);
                        break;
                    case cf::ELEMENT_WATER:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys02.tpl", NULL);
                        break;
                    case cf::ELEMENT_ELECTRIC:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys03.tpl", NULL);
                        break;
                    case cf::ELEMENT_ICE:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys04.tpl", NULL);
                        break;
                    case cf::ELEMENT_WIND:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys05.tpl", NULL);
                        break;
                    case cf::ELEMENT_EARTH:
                        texture = CUICfManager::getArcResourceAccessor()->GetResource(
                            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf00_reg30_crys06.tpl", NULL);
                        break;
                    }
                    str.format("%s", BuildItemNameStr(id));
                    slotId = BdatGetItemId(id);
                } else {
                    texture = CUICfManager::getArcResourceAccessor()->GetResource(
                        nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf00_reg30_crys00.tpl", NULL);
                    str.format("%s",
                               BdatTouchStringCell("MNU_item",
                                             "name", 0x2a));
                }
                sprintf(buf, "txt_eth%02d", (u8)j + 1);
                LayoutSetTextBoxFmtValue(mLayout, buf, str.mString, 0);
                if (texture != 0) {
                    PaneSetTexPalette(pane, static_cast<TPLPalette*>(texture));
                }
            } else {
                sprintf(buf, "txt_eth%02d", (u8)j + 1);
                LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
                pane->SetVisible(false);
            }

            nw4r::lyt::Pane* refPane = mLayout->GetRootPane()->FindPaneByName(
                "nul_proportion", true);
            nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, refPane, mLayout->GetRootPane());
            u8 idx = (u8)(j + 8);
            if (idx < 0xc) {
                mPage.mItemIds[idx] = slotId;
            }
            if (idx < 0xc) {
                mPage.mKinds[idx] = 3;
            }
            if (idx < 0xc) {
                mPage.mRanks[idx] = rankCnt;
            }
            if (idx < 0xc) {
                mPage.mValues[idx] = altFlag;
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

    u32 up, down, curHeld, maskHeld, aPressed;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        curHeld = (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                  (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN);
        maskHeld = pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP);
        up = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        down = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        aPressed = (pad->mPad.mPressedButtonFlags >> 9) & 1;
        maskHeld = maskHeld != 0;
        curHeld = curHeld != 0;
    } else {
        curHeld = (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                  (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN);
        maskHeld = pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP);
        up = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        down = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        aPressed = (pad->mPad.mPressedButtonFlags >> 9) & 1;
        maskHeld = maskHeld != 0;
        curHeld = curHeld != 0;
    }

    if (up) {
        // Up over the close pane: a live system window wins; otherwise open
        // the rank-up window for the selected rank item (or refuse with a
        // buzz when the pane list is not in the rank state).
        if (mSystemWindow.isOpened() != 0) {
            if (mSystemWindow.isIdle() == 0) {
                return;
            }
            mSystemWindow.advancePhase3();
            mCursor.SetVisible(1);
            return;
        }
        if (mSlotCursorActive != 0) {
            return;
        }
        if (mMaxVisibleItems == 5) {
            if (mHasSpecialItem == 0) {
                mMoveState = MOVE_STATE_OPENING_LEAVE;
                char* n1 = BdatTouchStringCell("MNU_sysmes", "name", 0x1c);
                char* n2 = BdatTouchStringCell("MNU_sysmes", "name", 0x1d);
                char* n3 = BdatTouchStringCell("MNU_sysmes", "name", 0x1e);
                mSystemWindow.switchKindPane(2);
                mSystemWindow.setKindContent(n1, 0);
                mSystemWindow.setTwoTextValues(n2, n3);
                mSystemWindow.applyKind(0);
                mSystemWindow.openPhase1();
                mCursor.SetVisible(0);
                mWindowPaneIndex = 1;
            } else {
                playUISound(5);
            }
            return;
        }
        mMoveState = MOVE_STATE_TAKE_ITEM;
        playUISound(3);
        return;
    }

    if (down) {
        // Back from the details to the items.
        if (mSlotCursorActive == 0) {
            return;
        }
        if (mSystemWindow.isOpened() != 0) {
            if (mSystemWindow.isIdle() == 0) {
                return;
            }
            mSystemWindow.advancePhase3();
            mCursor.SetVisible(1);
            return;
        }
        mSlotCursorActive = 0;
        SetCursorToSelection();
        playUISound(6);
        return;
    }

    if (maskHeld) {
        // One step back, among the filled slots of the details or among the items.
        if (mSystemWindow.isOpened() != 0) {
            return;
        }
        if (mSlotCursorActive != 0) {
            CItemBoxPage* page = &mPage;
            for (s8 cand = mSlotCursorCol - 1; cand != mSlotCursorCol; cand--) {
                if (cand < 0) {
                    cand = 3;
                }
                if (page->GetItemId(mSlotCursorRow * 4 + cand) != 0) {
                    mSlotCursorCol = cand;
                    break;
                }
            }
            mCursor.setRootPaneTranslate(&page->GetPos(mSlotCursorRow * 4 + mSlotCursorCol));
            return;
        }

        if (mMaxVisibleItems == 4) {
            mMaxVisibleItems = mVisibleItemCount - 1;
        } else {
            mMaxVisibleItems = mMaxVisibleItems - 1;
            if (mMaxVisibleItems < 0) {
                mMaxVisibleItems = 5;
            }
        }
        if (mItems.mCount != 0) {
            CItemData* entry = mVisibleEntries[mMaxVisibleItems];
            if (entry != 0) {
                ShowDetail(entry->mBits >> 20, entry);
            } else {
                ShowDetail(0, 0);
            }
        } else {
            u16 id = mVisibleItemIds[mMaxVisibleItems];
            if (id != 0) {
                ShowDetail(id, 0);
            } else {
                ShowDetail(0, 0);
            }
        }
        SetCursorToSelection();
        playUISound(1);
        return;
    }

    if (curHeld) {
        // One step on.
        if (mSystemWindow.isOpened() != 0) {
            return;
        }
        if (mSlotCursorActive != 0) {
            CItemBoxPage* page = &mPage;
            for (s8 cand = mSlotCursorCol + 1; cand != mSlotCursorCol; cand++) {
                if (cand >= 4) {
                    cand = 0;
                }
                if (page->GetItemId(mSlotCursorRow * 4 + cand) != 0) {
                    mSlotCursorCol = cand;
                    break;
                }
            }
            mCursor.setRootPaneTranslate(&page->GetPos(mSlotCursorRow * 4 + mSlotCursorCol));
            return;
        }

        if (mMaxVisibleItems == 5) {
            mMaxVisibleItems = 0;
        } else {
            mMaxVisibleItems = mMaxVisibleItems + 1;
            if (mMaxVisibleItems >= (s32)mVisibleItemCount &&
                mMaxVisibleItems != 5) {
                mMaxVisibleItems = 4;
            }
        }
        if (mItems.mCount != 0) {
            CItemData* entry = mVisibleEntries[mMaxVisibleItems];
            if (entry != 0) {
                ShowDetail(entry->mBits >> 20, entry);
            } else {
                ShowDetail(0, 0);
            }
        } else {
            u16 id = mVisibleItemIds[mMaxVisibleItems];
            if (id != 0) {
                ShowDetail(id, 0);
            } else {
                ShowDetail(0, 0);
            }
        }
        SetCursorToSelection();
        playUISound(1);
        return;
    }

    if (aPressed) {
        // Into the details, or the help of the chosen slot.
        nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(
            "nul_inf", true);
        if (pane->IsVisible()) {
            if (mSlotCursorActive != 0) {
                if (mSystemWindow.isOpened() != 0) {
                    if (mSystemWindow.isIdle() == 0) {
                        return;
                    }
                    mSystemWindow.advancePhase3();
                    mCursor.SetVisible(1);
                    return;
                }
                CItemBoxPage* page = &mPage;
                u8 idx = mSlotCursorRow * 4 + mSlotCursorCol;
                u16 slotId = page->GetItemId(idx);
                if (slotId == 0) {
                    return;
                }
                char* text;
                if (page->GetKind(idx) == 3) {
                    text = page->GetItemName(idx);
                } else {
                    text = BdatGetPtrDirect(gpItemMultiSkillBdat,
                                         "help", slotId);
                }
                mSystemWindow.switchKindPane(0);
                mSystemWindow.setKindContent(text, 0);
                mSystemWindow.applyKind(1);
                mSystemWindow.openPhase1();
                mCursor.SetVisible(0);
                return;
            }

            if (mSystemWindow.isOpened() != 0) {
                return;
            }
            CItemBoxPage* page = &mPage;
            if (page->SelectFirstSlot()) {
                u8 sel = page->mSelSlot;
                mSlotCursorRow = sel * 0.25f;
                mSlotCursorActive = 1;
                mSlotCursorCol = sel - mSlotCursorRow * 4;
                mCursor.setRootPaneTranslate(&page->GetPos(sel));
                playUISound(2);
            } else {
                playUISound(5);
            }
            return;
        }
        if (mSystemWindow.isOpened() == 0) {
            playUISound(5);
        }
    }
}

// Takes the chosen item, or all of them on the "take all" button. What does not fit stays.
void CMenuGetItemMulti::PruneEntries() {
    if (mMaxVisibleItems == 4) {
        if (mItems.mCount != 0) {
            for (u8 i = 0; i < mVisibleItemCount; ++i) {
                CItemData* entry = mVisibleEntries[i];
                if (entry == 0) {
                    continue;
                }
                if (mPaneVisible[i] != 0) {
                    continue;
                }
                if (GetItemMulti_CanStoreItem(entry->mWord.mId, entry->mWord.mKind)) {
                    entry->lookupOrAlloc(0);
                    mVisibleEntries[i] = 0;
                    CFlagBuffer::updateRecord(2, entry->mWord.mId, 0);
                }
            }
        } else {
            for (u8 i = 0; i < mVisibleItemCount; ++i) {
                u16 id = mVisibleItemIds[i];
                if (id == 0) {
                    continue;
                }
                if (mPaneVisible[i] != 0) {
                    continue;
                }
                if (GetItemMulti_CanStoreItem(id, 0)) {
                    CItemBlock::addItem(id, 1);
                    mVisibleItemIds[i] = 0;
                    CFlagBuffer::updateRecord(2, id, 0);
                }
            }
        }

        // Refresh the display and reposition the cursor on the active item.
        RefreshList();
        SetCursorToSelection();
        if (mVisibleItemCount == 0) {
            mCursor.SetVisible(0);
            mMoveState = MOVE_STATE_CLOSING;
            playUISound(0x89);
        } else {
            mMoveState = MOVE_STATE_SELECT;
        }
        return;
    }

    // One item.
    if (mItems.mCount != 0) {
        CItemData* entry = mVisibleEntries[mMaxVisibleItems];
        if (entry == 0) {
            return;
        }
        if (mPaneVisible[mMaxVisibleItems] == 0) {
            entry->lookupOrAlloc(0);
            mVisibleEntries[mMaxVisibleItems] = 0;
            CFlagBuffer::updateRecord(2, entry->mBits >> 20, 0);
            RefreshList();
            SetCursorToSelection();
            if (mVisibleItemCount == 0) {
                mCursor.SetVisible(0);
                mMoveState = MOVE_STATE_CLOSING;
                playUISound(0x89);
            } else {
                mMoveState = MOVE_STATE_SELECT;
            }
            return;
        }
        u8 cat = entry->mWord.mKind;
        if (cat >= ITEM_KIND_COLLECT && cat <= ITEM_KIND_ARTS) {
            if ((int)CItemBlock::getFamilyCount(entry->mWord.mId) >= 99) {
                mMoveState = MOVE_STATE_SELECT;
                char* name = BdatTouchStringCell("MNU_sysmes",
                                           "name", 3);
                mSystemWindow.switchKindPane(0);
                mSystemWindow.setKindContent(name, 0);
                mSystemWindow.applyKind(1);
                mSystemWindow.openPhase1();
                mCursor.SetVisible(0);
            } else {
                mMoveState = MOVE_STATE_OPENING_FULL;
                char* n2 = BdatTouchStringCell("MNU_sysmes",
                                         "name", 2);
                char* n4 = BdatTouchStringCell("MNU_sysmes",
                                         "name", 4);
                char* n5 = BdatTouchStringCell("MNU_sysmes",
                                         "name", 5);
                mSystemWindow.switchKindPane(2);
                mSystemWindow.setKindContent(n2, 0);
                mSystemWindow.setTwoTextValues(n4, n5);
                mSystemWindow.applyKind(0);
                mSystemWindow.openPhase1();
                mCursor.SetVisible(0);
                mWindowPaneIndex = 1;
            }
        } else {
            mMoveState = MOVE_STATE_OPENING_FULL;
            char* n2 = BdatTouchStringCell("MNU_sysmes",
                                     "name", 2);
            char* n4 = BdatTouchStringCell("MNU_sysmes",
                                     "name", 4);
            char* n5 = BdatTouchStringCell("MNU_sysmes",
                                     "name", 5);
            mSystemWindow.switchKindPane(2);
            mSystemWindow.setKindContent(n2, 0);
            mSystemWindow.setTwoTextValues(n4, n5);
            mSystemWindow.applyKind(0);
            mSystemWindow.openPhase1();
            mCursor.SetVisible(0);
            mWindowPaneIndex = 1;
        }
        return;
    }

    u16 id = mVisibleItemIds[mMaxVisibleItems];
    if (id == 0) {
        return;
    }
    if (mPaneVisible[mMaxVisibleItems] == 0) {
        CItemBlock::addItem(id, 1);
        mVisibleItemIds[mMaxVisibleItems] = 0;
        CFlagBuffer::updateRecord(2, id, 0);
        RefreshList();
        SetCursorToSelection();
        if (mVisibleItemCount == 0) {
            mCursor.SetVisible(0);
            mMoveState = MOVE_STATE_CLOSING;
            playUISound(0x89);
        } else {
            mMoveState = MOVE_STATE_SELECT;
        }
        return;
    }
    u8 cat = BdatGetItemType(id);
    if (cat >= ITEM_KIND_COLLECT && cat <= ITEM_KIND_ARTS) {
        if ((int)CItemBlock::getFamilyCount(id) >= 99) {
            mMoveState = MOVE_STATE_SELECT;
            char* name = BdatTouchStringCell("MNU_sysmes",
                                       "name", 3);
            mSystemWindow.switchKindPane(0);
            mSystemWindow.setKindContent(name, 0);
            mSystemWindow.applyKind(1);
            mSystemWindow.openPhase1();
            mCursor.SetVisible(0);
        } else {
            mMoveState = MOVE_STATE_OPENING_FULL;
            char* n2 = BdatTouchStringCell("MNU_sysmes",
                                     "name", 2);
            char* n4 = BdatTouchStringCell("MNU_sysmes",
                                     "name", 4);
            char* n5 = BdatTouchStringCell("MNU_sysmes",
                                     "name", 5);
            mSystemWindow.switchKindPane(2);
            mSystemWindow.setKindContent(n2, 0);
            mSystemWindow.setTwoTextValues(n4, n5);
            mSystemWindow.applyKind(0);
            mSystemWindow.openPhase1();
            mCursor.SetVisible(0);
            mWindowPaneIndex = 1;
        }
    } else {
        mMoveState = MOVE_STATE_OPENING_FULL;
        char* n2 = BdatTouchStringCell("MNU_sysmes",
                                 "name", 2);
        char* n4 = BdatTouchStringCell("MNU_sysmes",
                                 "name", 4);
        char* n5 = BdatTouchStringCell("MNU_sysmes",
                                 "name", 5);
        mSystemWindow.switchKindPane(2);
        mSystemWindow.setKindContent(n2, 0);
        mSystemWindow.setTwoTextValues(n4, n5);
        mSystemWindow.applyKind(0);
        mSystemWindow.openPhase1();
        mCursor.SetVisible(0);
        mWindowPaneIndex = 1;
    }
}

// Input of the window. HandleWindowPadAuto is nearly the same.
void CMenuGetItemMulti::HandleWindowPadOnce() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    u32 up, down, curHeld, maskHeld;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        maskHeld = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        curHeld = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                   (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        up = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        down = (pad->mPad.mPressedButtonFlags >> 22) & 1;
    } else {
        maskHeld = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        curHeld = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                   (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        up = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        down = (pad->mPad.mPressedButtonFlags >> 5) & 1;
    }

    if (up) {
        if (mWindowPaneIndex == 0) {
            mConfirmPending = 1;
        }
        mMoveState = MOVE_STATE_CLOSING_FULL;
        mSystemWindow.advancePhase3();
        mCursor.SetVisible(0);
        SetCursorToSelection();
        playUISound(3);
    } else if (down) {
        mMoveState = MOVE_STATE_CLOSING_FULL;
        mSystemWindow.advancePhase3();
        mCursor.SetVisible(0);
        SetCursorToSelection();
        playUISound(6);
    } else if (maskHeld) {
        mWindowPaneIndex = mWindowPaneIndex - 1;
        if (mWindowPaneIndex < 0) {
            mWindowPaneIndex = 1;
        }
        SetCursorToWindowPane();
        playUISound(1);
    } else if (curHeld) {
        mWindowPaneIndex = mWindowPaneIndex + 1;
        if (mWindowPaneIndex > 1) {
            mWindowPaneIndex = 0;
        }
        SetCursorToWindowPane();
        playUISound(1);
    }
}

// Input while the items are only shown.
void CMenuGetItemMulti::HandleWindowPadAuto() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    u32 up, down, curHeld, maskHeld;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        maskHeld = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        curHeld = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                   (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        up = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        down = (pad->mPad.mPressedButtonFlags >> 22) & 1;
    } else {
        maskHeld = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        curHeld = ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) |
                   (pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN)) != 0;
        up = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        down = (pad->mPad.mPressedButtonFlags >> 5) & 1;
    }

    if (up) {
        mMoveState = MOVE_STATE_CLOSING_LEAVE;
        mSystemWindow.advancePhase3();
        mCursor.SetVisible(0);
        SetCursorToSelection();
        playUISound(3);
    } else if (down) {
        mMoveState = MOVE_STATE_CLOSING_LEAVE;
        mSystemWindow.advancePhase3();
        mCursor.SetVisible(0);
        SetCursorToSelection();
        mWindowPaneIndex = 1;
        playUISound(6);
    } else if (maskHeld) {
        mWindowPaneIndex = mWindowPaneIndex - 1;
        if (mWindowPaneIndex < 0) {
            mWindowPaneIndex = 1;
        }
        SetCursorToWindowPane();
        playUISound(1);
    } else if (curHeld) {
        mWindowPaneIndex = mWindowPaneIndex + 1;
        if (mWindowPaneIndex > 1) {
            mWindowPaneIndex = 0;
        }
        SetCursorToWindowPane();
        playUISound(1);
    }
}

