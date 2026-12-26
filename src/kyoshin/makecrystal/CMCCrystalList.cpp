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
#include "kyoshin/MenuUtil.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

CMCCrystalList::CMCCrystalList()
{
    mArcFile = nullptr;
    mIconFile = nullptr;
    mArcResAccessor = nullptr;
    mIconArcResAccessor = nullptr;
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
        mHeatPlaying[i] = 0;
    }
}

CMCCrystalList::~CMCCrystalList() {}

void CMCCrystalList::loadFiles()
{
    mArcFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/MCCrystalList.arc", this, 0, 0);
    mIconFile = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/tpl/CrystalIcon.arc", this, 0, 0);
    mReady = false;
}

void CMCCrystalList::update()
{
    if (mLoaded != 0) {
        switch (mState) {
        case CMCCrystalList::CRYSTAL_LIST_STATE_CLOSED: break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_IN: stepIn(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_INFO_IN: stepInfoIn(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_OPEN: stepSlots(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_INFO_OUT: stepInfoOut(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_OUT: stepOut(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_BL_IN: stepBlIn(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_BL_OUT: stepBlOut(); break;
        case CMCCrystalList::CRYSTAL_LIST_STATE_DROP: stepDrop(); break;
        }
        mLayout->Animate(0);
    }
}

namespace nw4r { namespace lyt { class DrawInfo; } }

void CMCCrystalList::draw(nw4r::lyt::DrawInfo* drawInfo)
{
    if (mLoaded != 0) {
        drawLayout(mLayout, drawInfo, 0, 1);
    }
}

void CMCCrystalList::term() {
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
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
    releaseArcResourceAccessor(mIconArcResAccessor);
    mArcResAccessor = nullptr;
    mIconArcResAccessor = nullptr;
    mMemRegion.deleteRegion();
    mIconMemRegion.deleteRegion();
}

bool CMCCrystalList::isReady() { return mReady; }

u32 CMCCrystalList::isIdle() { return mIdle; }

void CMCCrystalList::open()
{
    if (mState == CMCCrystalList::CRYSTAL_LIST_STATE_CLOSED) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_IN;
        mIdle = 0;
        enableInAnim();
    }
}

void CMCCrystalList::playBlIn()
{
    if (mState == CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_BL_IN;
        mIdle = 0;
        enableBlAnim();
    }
}

void CMCCrystalList::playBlOut()
{
    if (mState == CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_BL_OUT;
        mIdle = 0;
        enableBlAnim();
    }
}

void CMCCrystalList::playDrop()
{
    if (mState == CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_DROP;
        mIdle = 0;
        enableDropAnim();
    }
}

void CMCCrystalList::close()
{
    if (mState == CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_INFO_OUT;
        mIdle = 0;
        enableInfoAnim();
    }
}

// Shows skill id with its value and the picture of its element in row idx.
void CMCCrystalList::setSlot(u32 idx, u32 skillId, u16 value) {
    u32 number;
    char* name = BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", skillId);
    number = idx + 1;
    char buf[0x20];
    sprintf(buf, "txt_listname%02d", number);
    LayoutSetTextBoxFmtValue(mLayout, buf, name, nullptr);
    sprintf(buf, "txt_listvalue%02d", number);
    setLayoutTextBoxNumber(mLayout, buf, value);
    sprintf(buf, "txt_listpara%02d", number);
    char* percent = BdatGetStrByTableKey("MNU_item", "name", 0x21);
    LayoutSetTextBoxFmtValue(mLayout, buf, percent, nullptr);

    TPLPalette* tex = nullptr;
    switch (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", skillId)) {
    case cf::ELEMENT_NONE:
        tex = (TPLPalette*)mIconArcResAccessor->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys00.tpl", nullptr);
        break;
    case cf::ELEMENT_FIRE:
        tex = (TPLPalette*)mIconArcResAccessor->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys01.tpl", nullptr);
        break;
    case cf::ELEMENT_WATER:
        tex = (TPLPalette*)mIconArcResAccessor->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys02.tpl", nullptr);
        break;
    case cf::ELEMENT_ELECTRIC:
        tex = (TPLPalette*)mIconArcResAccessor->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys03.tpl", nullptr);
        break;
    case cf::ELEMENT_ICE:
        tex = (TPLPalette*)mIconArcResAccessor->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys04.tpl", nullptr);
        break;
    case cf::ELEMENT_WIND:
        tex = (TPLPalette*)mIconArcResAccessor->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys05.tpl", nullptr);
        break;
    case cf::ELEMENT_EARTH:
        tex = (TPLPalette*)mIconArcResAccessor->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf00_reg30_crys06.tpl", nullptr);
        break;
    }
    if (tex != nullptr) {
        sprintf(buf, "pic_ethcol%02d", number);
        PaneSetTexPaletteByName(mLayout, buf, tex);
    }
}

// Empties all rows, and their heat marks too unless they are kept. In the original the loop clears
// mHeatPlaying[1] to [8]: the first state stays and the byte behind the array is written.
void CMCCrystalList::clearSlots(u32 keepHeat) {
    if (keepHeat == 0 && mState >= CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
        enableHeatAnim();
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

        if (keepHeat == 0 && mState >= CMCCrystalList::CRYSTAL_LIST_STATE_OPEN) {
            sprintf(buf, "pic_heat%02d", i);
            mLayout->GetRootPane()->FindPaneByName(buf, true)->SetVisible(false);
            AnimJumpToLast(
                mLayout->GetRootPane()->FindPaneByName(buf, true),
                mAnimHeat);
            mHeatPlaying[i] = 0;
        }
    }
    mLayout->Animate(0);
}

// Place of a list row on the screen.
nw4r::math::VEC3 CMCCrystalList::getSlotPos(u8 idx)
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

// A row shows its value below 200, the heat mark from 200 on and the mega mark from 300 on. heat is the
// mark it had before (0 none, 1 heat, 2 mega); a new mark plays its animation, an old one stands.
void CMCCrystalList::showHeat(u32 idx, u32 value, u8 heat) {
    u32 number = idx + 1;
    char buf[0x20];

    sprintf(buf, "txt_listpara%02d", number);
    nw4r::lyt::Pane* percentPane = mLayout->GetRootPane()->FindPaneByName(buf, true);
    sprintf(buf, "txt_listvalue%02d", number);
    nw4r::lyt::Pane* valuePane = mLayout->GetRootPane()->FindPaneByName(buf, true);
    sprintf(buf, "pic_heat%02d", number);
    nw4r::lyt::Pane* heatPane = mLayout->GetRootPane()->FindPaneByName(buf, true);

    bool showValue = true;
    switch (heat) {
    case 0:
        if (value >= 200) {
            mHeatPlaying[idx] = 1;
            enableHeatAnim();
            AnimResetToFirst(heatPane, mAnimHeat);
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf10_cry00_heat.tpl", nullptr);
            if (tex != nullptr) {
                PaneSetTexPalette(heatPane, tex);
            }
            showValue = false;
        } else {
            mHeatPlaying[idx] = 0;
            enableHeatAnim();
            AnimResetToFirst(heatPane, mAnimHeat);
        }
        break;
    case 1:
        if (value >= 300) {
            mHeatPlaying[idx] = 1;
            enableHeatAnim();
            AnimResetToFirst(heatPane, mAnimHeat);
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf10_cry00_mega.tpl", nullptr);
            if (tex != nullptr) {
                PaneSetTexPalette(heatPane, tex);
            }
            showValue = false;
        } else {
            mHeatPlaying[idx] = 0;
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf10_cry00_heat.tpl", nullptr);
            if (tex != nullptr) {
                PaneSetTexPalette(heatPane, tex);
                enableHeatAnim();
                AnimJumpToLast(heatPane, mAnimHeat);
            }
            showValue = false;
        }
        break;
    case 2:
        mHeatPlaying[idx] = 0;
        {
            TPLPalette* tex = (TPLPalette*)mArcResAccessor->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf10_cry00_mega.tpl", nullptr);
            if (tex != nullptr) {
                PaneSetTexPalette(heatPane, tex);
                enableHeatAnim();
                AnimJumpToLast(heatPane, mAnimHeat);
            }
        }
        showValue = false;
        break;
    }

    percentPane->SetVisible(showValue);
    valuePane->SetVisible(showValue);
    heatPane->SetVisible(!showValue);
}

void CMCCrystalList::resetDrop()
{
    enableDropAnim();
    mAnimDrop->SetFrame(0.0f);
    mLayout->Animate(0);
}

void CMCCrystalList::finishBlIn()
{
    enableBlAnim();
    float f = mAnimBlIn->GetFrameSize();
    f = f - 1.0f;
    mAnimBlIn->SetFrame(f);
    mLayout->Animate(0);
}

void CMCCrystalList::stepIn()
{
    if (advanceAnimTransform(mAnimIn, 1.0f)) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_INFO_IN;
        enableInfoAnim();
    }
}

void CMCCrystalList::stepInfoIn()
{
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_OPEN;
        mIdle = 1;
    }
}

void CMCCrystalList::stepSlots()
{
    for (u8 i = 0; i < 8; i++) {
        if ((s8)mHeatPlaying[i] == 1) {
            stepSlot(i);
        }
    }
}

void CMCCrystalList::stepInfoOut()
{
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_OUT;
        enableInAnim();
    }
}

void CMCCrystalList::stepOut()
{
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_CLOSED;
        mIdle = 1;
    }
}

void CMCCrystalList::stepBlIn()
{
    if (advanceAnimTransform(mAnimBlIn, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_OPEN;
        mIdle = 1;
    }
}

void CMCCrystalList::stepBlOut()
{
    if (AnimRewindFrame(mAnimBlIn, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_OPEN;
        mIdle = 1;
    }
}

void CMCCrystalList::stepDrop()
{
    if (advanceAnimTransform(mAnimDrop, 1.0f) != 0) {
        mState = CMCCrystalList::CRYSTAL_LIST_STATE_OPEN;
        mIdle = 1;
    }
}

void CMCCrystalList::stepSlot(u32 idx) {
    char buf[0x20];
    sprintf(buf, "pic_heat%02d", idx + 1);
    nw4r::lyt::Pane* pane =
        mLayout->GetRootPane()->FindPaneByName(buf, true);
    if (StepAnimLinkFrame(pane, mAnimHeat) != 0) {
        mHeatPlaying[idx] = 0;
    }
}

void CMCCrystalList::enableInAnim()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimHeat, false, true);
    mLayout->SetAnimationEnable(mAnimDrop, false);
    mLayout->SetAnimationEnable(mAnimBlIn, false);
    mLayout->SetAnimationEnable(mAnimInfoIn, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
}

void CMCCrystalList::enableInfoAnim()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimHeat, false, true);
    mLayout->SetAnimationEnable(mAnimDrop, false);
    mLayout->SetAnimationEnable(mAnimBlIn, false);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimInfoIn, true);
}

void CMCCrystalList::enableBlAnim()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimHeat, false, true);
    mLayout->SetAnimationEnable(mAnimDrop, false);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimInfoIn, false);
    mLayout->SetAnimationEnable(mAnimBlIn, true);
}

void CMCCrystalList::enableDropAnim()
{
    mLayout->GetRootPane()->SetAnimationEnable(*mAnimHeat, false, true);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimInfoIn, false);
    mLayout->SetAnimationEnable(mAnimBlIn, false);
    mLayout->SetAnimationEnable(mAnimDrop, true);
}

// Hands the panes over to the heat animation: the animations of the layout go off.
void CMCCrystalList::enableHeatAnim() {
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
    if (mArcFile == pEventFile->mFileHandle) {
        mMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x10000,
            "CMCCrystalList", 0);
        CLayoutRegionScope regionGuard1(&mMemRegion);

        fileData = mArcFile->mData;
        mArcFile->mData = nullptr;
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

        char* crystalName = BdatGetStrByTableKey("MNU_crystal", "info", 0x2c);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listname00", crystalName, nullptr);
        char* crystalValue = BdatGetStrByTableKey("MNU_crystal", "info", 0x2d);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listvalue00", crystalValue, nullptr);

        enableInAnim();
        mLayout->Animate(0);

        if (mIconArcResAccessor != nullptr) {
            mReady = true;
            mLoaded = 1;
        }
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    } else if (mIconFile == pEventFile->mFileHandle) {
        mIconMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x100,
            "CItemBoxInfoTex", 0);
        CLayoutRegionScope regionGuard2(&mIconMemRegion);

        fileData = mIconFile->mData;
        mIconFile->mData = nullptr;
        mtl::MemManager::setMemInitFlag(false);

        mIconArcResAccessor = CLibLayout::createArcResourceAccessor();
        mIconArcResAccessor->Attach(fileData, "arc");

        if (mArcResAccessor != nullptr) {
            mReady = true;
            mLoaded = 1;
        }
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }

    return false;
}
