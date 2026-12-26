#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/makecrystal/CMCCrystalList.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

#include <cstdio>
#include <nw4r/lyt.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/CEventFile.hpp"

#include <revolution/os/OSError.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

CMCCrystalList::CMCCrystalList()
{
    mFileHandle1 = nullptr;
    mFileHandle2 = nullptr;
    mArcResAccessor = nullptr;
    mArcResAccessor2 = nullptr;
    mLayout = nullptr;
    mAnimIn = nullptr;
    mAnimInfoIn = nullptr;
    mAnimBlIn = nullptr;
    mAnimDrop = nullptr;
    mAnimHeat = nullptr;
    mLoaded = 0;
    mState = CRYSTAL_LIST_STATE_CLOSED;
    mReady = false;
    mIdle = 1;
    for (u8 i = 0; i < 8; i++) {
        mSlotStates[i] = 0;
    }
}

CMCCrystalList::~CMCCrystalList() {}

void CMCCrystalList::crystalListLoadFiles()
{
    mFileHandle1 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/MCCrystalList.arc", this, 0, 0);
    mFileHandle2 = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/tpl/CrystalIcon.arc", this, 0, 0);
    mReady = false;
}

void CMCCrystalList::crystalListDispatch()
{
    if (mLoaded != 0) {
        switch (mState) {
        case CMCCrystalList::CRYSTAL_LIST_STATE_CLOSED: break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_IN: crystalListStepIn(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_INFO_IN: crystalListStepInfoIn(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_OPEN: crystalListPollSlots(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_INFO_OUT: crystalListStepInfoOut(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_OUT: crystalListStepOut(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_BL_IN: crystalListStepBlIn(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_BL_OUT: crystalListStepBlOut(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_DROP: crystalListStepDrop(); break;
        }
        mLayout->Animate(0);
    }
}

namespace nw4r { namespace lyt { class DrawInfo; } }

void CMCCrystalList::crystalListDrawIfActive(nw4r::lyt::DrawInfo* drawInfo)
{
    if (mLoaded != 0) {
        drawLayout(mLayout, drawInfo, 0, 1);
    }
}

void CMCCrystalList::crystalListTerm() {
    closeFileHandle(&mFileHandle1);
    closeFileHandle(&mFileHandle2);
    mLoaded = 0;
    if (mLayout != nullptr) {
        mLayout->UnbindAllAnimation();
    }
    if (mAnimHeat != nullptr) {
        delete mAnimHeat;
        mAnimHeat = nullptr;
    }
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAccessor);
    releaseArcResourceAccessor(mArcResAccessor2);
    mArcResAccessor = nullptr;
    mArcResAccessor2 = nullptr;
    mMemRegion1.deleteRegion();
    mMemRegion2.deleteRegion();
}

bool CMCCrystalList::crystalListIsReady() { return mReady; }

u32 CMCCrystalList::crystalListIsIdle() { return mIdle; }

void CMCCrystalList::crystalListOpen()
{
    if (mState == CMCCrystalList::CRYSTAL_LIST_STATE_CLOSED) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_IN;
        mIdle = 0;
        crystalListEnableInAnim();
    }
}

void CMCCrystalList::crystalListPlayBlIn()
{
    if (mState == CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_BL_IN;
        mIdle = 0;
        crystalListEnableBlAnim();
    }
}

void CMCCrystalList::crystalListPlayBlOut()
{
    if (mState == CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_BL_OUT;
        mIdle = 0;
        crystalListEnableBlAnim();
    }
}

void CMCCrystalList::crystalListPlayDrop()
{
    if (mState == CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_DROP;
        mIdle = 0;
        crystalListEnableDropAnim();
    }
}

void CMCCrystalList::crystalListClose()
{
    if (mState == CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_INFO_OUT;
        mIdle = 0;
        crystalListEnableInfoAnim();
    }
}

// Shows skill id with its value and the picture of its element in row idx.
void CMCCrystalList::crystalListSetSlot(u32 idx, u32 id, u16 countArg) {
    u32 slot;
    char* name = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", id);
    slot = idx + 1;
    char buf[0x20];
    sprintf(buf, "txt_listname%02d", slot);
    LayoutSetTextBoxFmtValue(mLayout, buf, name, nullptr);
    sprintf(buf, "txt_listvalue%02d", slot);
    setLayoutTextBoxNumber(mLayout, buf, countArg);
    sprintf(buf, "txt_listpara%02d", slot);
    char* desc = BdatTouchStringCell("MNU_item", "name", 0x21);
    LayoutSetTextBoxFmtValue(mLayout, buf, desc, nullptr);

    TPLPalette* tex = nullptr;
    switch (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", id)) {
    case cf::ELEMENT_NONE:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys00.tpl", nullptr);
        break;
    case cf::ELEMENT_FIRE:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys01.tpl", nullptr);
        break;
    case cf::ELEMENT_WATER:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys02.tpl", nullptr);
        break;
    case cf::ELEMENT_ELECTRIC:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys03.tpl", nullptr);
        break;
    case cf::ELEMENT_ICE:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys04.tpl", nullptr);
        break;
    case cf::ELEMENT_WIND:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys05.tpl", nullptr);
        break;
    case cf::ELEMENT_EARTH:
        tex = (TPLPalette*)mArcResAccessor2->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys06.tpl", nullptr);
        break;
    }
    if (tex != nullptr) {
        sprintf(buf, "pic_ethcol%02d", slot);
        PaneSetTexPaletteByName(mLayout, buf, tex);
    }
}

// Empties all rows. In the original the loop clears mSlotStates[1] to [8]: the first state stays
// and the byte behind the array is written.
void CMCCrystalList::crystalListClearSlots(u32 keepRows) {
    if (keepRows == 0 && mState >= CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
        crystalListDisableAnims();
    }
    for (u8 i = 1; i <= 8; i++) {
        char buf[0x28];
        sprintf(buf, "txt_listname%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
        sprintf(buf, "txt_listvalue%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
        sprintf(buf, "txt_listpara%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);

        TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_com00_dmy.tpl", nullptr);
        if (tex != nullptr) {
            sprintf(buf, "pic_ethcol%02d", i);
            PaneSetTexPaletteByName(mLayout, buf, tex);
        }

        if (keepRows == 0 && mState >= CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
            sprintf(buf, "pic_heat%02d", i);
            mLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(false);
            AnimJumpToLast(
                mLayout->GetRootPane()->FindPaneByName(buf, true),
                mAnimHeat);
            mSlotStates[i] = 0;
        }
    }
    mLayout->Animate(0);
}

// Place of a list row on the screen.
nw4r::math::VEC3 CMCCrystalList::crystalListAlignSlot(u8 idx)
{
    char buf[0x28];
    sprintf(buf, "nul_list%02d", idx + 1);
    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    nw4r::math::VEC3 pos = ScalePaneWorldPos(
        
        rootPane->FindPaneByName(buf, true),
        rootPane->FindPaneByName("nul_proportion", true),
        rootPane);
    return pos;
}

// A row shows its value below 200, the heat mark from 200 on and the mega mark from 300 on. kind is the
// mark it had before (0 none, 1 heat, 2 mega); a new mark plays its animation, an old one stands.
void CMCCrystalList::crystalListUpdateSlot(u32 idx, u32 val, u8 kind) {
    u32 slot = idx + 1;
    char buf[0x20];

    sprintf(buf, "txt_listpara%02d", slot);
    nw4r::lyt::Pane* paneA = mLayout->GetRootPane()->FindPaneByName(buf, true);
    sprintf(buf, "txt_listvalue%02d", slot);
    nw4r::lyt::Pane* paneB = mLayout->GetRootPane()->FindPaneByName(buf, true);
    sprintf(buf, "pic_heat%02d", slot);
    nw4r::lyt::Pane* paneC = mLayout->GetRootPane()->FindPaneByName(buf, true);

    bool result = true;
    switch (kind) {
    case 0:
        if (val >= 200) {
            mSlotStates[idx] = 1;
            crystalListDisableAnims();
            AnimResetToFirst(paneC, mAnimHeat);
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf10_cry00_heat.tpl", nullptr);
            if (tex != nullptr) {
                PaneSetTexPalette(paneC, tex);
            }
            result = false;
        } else {
            mSlotStates[idx] = 0;
            crystalListDisableAnims();
            AnimResetToFirst(paneC, mAnimHeat);
        }
        break;
    case 1:
        if (val >= 300) {
            mSlotStates[idx] = 1;
            crystalListDisableAnims();
            AnimResetToFirst(paneC, mAnimHeat);
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf10_cry00_mega.tpl", nullptr);
            if (tex != nullptr) {
                PaneSetTexPalette(paneC, tex);
            }
            result = false;
        } else {
            mSlotStates[idx] = 0;
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf10_cry00_heat.tpl", nullptr);
            if (tex != nullptr) {
                PaneSetTexPalette(paneC, tex);
                crystalListDisableAnims();
                AnimJumpToLast(paneC, mAnimHeat);
            }
            result = false;
        }
        break;
    case 2:
        mSlotStates[idx] = 0;
        {
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf10_cry00_mega.tpl", nullptr);
            if (tex != nullptr) {
                PaneSetTexPalette(paneC, tex);
                crystalListDisableAnims();
                AnimJumpToLast(paneC, mAnimHeat);
            }
        }
        result = false;
        break;
    }

    paneA->SetVisible(result);
    paneB->SetVisible(result);
    paneC->SetVisible(!result);
}

void CMCCrystalList::crystalListRewindDrop()
{
    crystalListEnableDropAnim();
    mAnimDrop->SetFrame(0.0f);
    mLayout->Animate(0);
}

void CMCCrystalList::crystalListEndBlIn()
{
    crystalListEnableBlAnim();
    float f = mAnimBlIn->GetFrameSize();
    f = f - 1.0f;
    mAnimBlIn->SetFrame(f);
    mLayout->Animate(0);
}

void CMCCrystalList::crystalListStepIn()
{
    if (advanceAnimTransform(mAnimIn, 1.0f)) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_INFO_IN;
        crystalListEnableInfoAnim();
    }
}

void CMCCrystalList::crystalListStepInfoIn()
{
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_OPEN;
        mIdle = 1;
    }
}

void CMCCrystalList::crystalListPollSlots()
{
    for (u8 i = 0; i < 8; i++) {
        if ((s8)mSlotStates[i] == 1) {
            crystalListStepSlot(i);
        }
    }
}

void CMCCrystalList::crystalListStepInfoOut()
{
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_OUT;
        crystalListEnableInAnim();
    }
}

void CMCCrystalList::crystalListStepOut()
{
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_CLOSED;
        mIdle = 1;
    }
}

void CMCCrystalList::crystalListStepBlIn()
{
    if (advanceAnimTransform(mAnimBlIn, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_OPEN;
        mIdle = 1;
    }
}

void CMCCrystalList::crystalListStepBlOut()
{
    if (AnimRewindFrame(mAnimBlIn, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_OPEN;
        mIdle = 1;
    }
}

void CMCCrystalList::crystalListStepDrop()
{
    if (advanceAnimTransform(mAnimDrop, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_OPEN;
        mIdle = 1;
    }
}

void CMCCrystalList::crystalListStepSlot(u32 idx) {
    char buf[0x20];
    sprintf(buf, "pic_heat%02d", idx + 1);
    nw4r::lyt::Pane* pane =
        mLayout->GetRootPane()->FindPaneByName(buf, true);
    if (StepAnimLinkFrame(pane, mAnimHeat) != 0) {
        mSlotStates[idx] = 0;
    }
}

void CMCCrystalList::crystalListEnableInAnim()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimHeat, false, true);
    mLayout->SetAnimationEnable(mAnimDrop, false);
    mLayout->SetAnimationEnable(mAnimBlIn, false);
    mLayout->SetAnimationEnable(mAnimInfoIn, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
}

void CMCCrystalList::crystalListEnableInfoAnim()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimHeat, false, true);
    mLayout->SetAnimationEnable(mAnimDrop, false);
    mLayout->SetAnimationEnable(mAnimBlIn, false);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimInfoIn, true);
}

void CMCCrystalList::crystalListEnableBlAnim()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimHeat, false, true);
    mLayout->SetAnimationEnable(mAnimDrop, false);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimInfoIn, false);
    mLayout->SetAnimationEnable(mAnimBlIn, true);
}

void CMCCrystalList::crystalListEnableDropAnim()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimHeat, false, true);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimInfoIn, false);
    mLayout->SetAnimationEnable(mAnimBlIn, false);
    mLayout->SetAnimationEnable(mAnimDrop, true);
}

void CMCCrystalList::crystalListDisableAnims() {
    if (mState >= CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
        mLayout->SetAnimationEnable(mAnimIn, false);
        mLayout->SetAnimationEnable(mAnimInfoIn, false);
        mLayout->SetAnimationEnable(mAnimBlIn, false);
        mLayout->SetAnimationEnable(mAnimDrop, false);
        mLayout->GetRootPane()->SetAnimationEnable(*mAnimHeat, true, true);
    }
}

bool CMCCrystalList::OnFileEvent(CEventFile* pEventFile)
{
    u8* fileData;
    if (mFileHandle1 == pEventFile->mFileHandle) {
        mMemRegion1.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x10000,
            "CMCCrystalList", 0);
        CLayoutRegionScope regionGuard1(&mMemRegion1);

        fileData = mFileHandle1->mData;
        mFileHandle1->mData = nullptr;
        mtl::MemManager::setMemInitFlag(false);

        mArcResAccessor = CLibLayout::createArcResourceAccessor();
        mArcResAccessor->Attach(fileData, "arc");

        buildLayout(&mLayout, mArcResAccessor, "mf10_cry00_inf01.brlyt");

        bindLayoutAnimTransform(mLayout, &mAnimIn, mArcResAccessor, "mf10_cry00_inf01_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcResAccessor, "mf10_cry00_inf01_info_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimBlIn, mArcResAccessor, "mf10_cry00_inf01_bl_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimDrop, mArcResAccessor, "mf10_cry00_inf01_drop.brlan");
        LayoutBindAnimResource(mLayout, &mAnimHeat, mArcResAccessor, "mf10_cry00_inf01_heat.brlan");

        nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
        ApplyFontToTxtPanes(rootPane,
            CDeviceFont::getFontInfo(1)
                ->getFont());

        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        if (battleFont02 != nullptr) {
            char buf[0x20];
            for (u8 i = 1; i <= 8; i++) {
                sprintf(buf, "txt_listvalue%02d", i);
                setLayoutTextBoxFont(mLayout, buf, battleFont02);
                sprintf(buf, "txt_listpara%02d", i);
                setLayoutTextBoxFont(mLayout, buf, battleFont02);
            }
        }

        char* crystalName = BdatTouchStringCell("MNU_crystal", "info", 0x2c);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listname00", crystalName, nullptr);
        char* crystalValue = BdatTouchStringCell("MNU_crystal", "info", 0x2d);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listvalue00", crystalValue, nullptr);

        crystalListEnableInAnim();
        mLayout->Animate(0);

        if (mArcResAccessor2 != nullptr) {
            mReady = true;
            mLoaded = 1;
        }
        mFileHandle1 = nullptr;
        mMemRegion1.validateHeap();
        return true;
    } else if (mFileHandle2 == pEventFile->mFileHandle) {
        mMemRegion2.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x100,
            "CItemBoxInfoTex", 0);
        CLayoutRegionScope regionGuard2(&mMemRegion2);

        fileData = mFileHandle2->mData;
        mFileHandle2->mData = nullptr;
        mtl::MemManager::setMemInitFlag(false);

        mArcResAccessor2 = CLibLayout::createArcResourceAccessor();
        mArcResAccessor2->Attach(fileData, "arc");

        if (mArcResAccessor != nullptr) {
            mReady = true;
            mLoaded = 1;
        }
        mFileHandle2 = nullptr;
        mMemRegion2.validateHeap();
        return true;
    }

    return false;
}
