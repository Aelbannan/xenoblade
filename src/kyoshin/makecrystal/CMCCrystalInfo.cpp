#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/makecrystal/CMCCrystalInfo.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/work/CEventFile.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

namespace nw4r { namespace lyt { class DrawInfo; } }

#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CItemBoxGrid.hpp"

CColorS10 sSkillNameBlack(0);
CColorS10 sSkillNameWhite(0);
CColorS10 sCursorSkillNameBlack(0xd2, 0x28, 0x14, 0);
CColorS10 sCursorSkillNameWhite(0xd2, 0x28, 0x14, 0);
CColorS10 sSkillValueBlack(0);
CColorS10 sSkillValueWhite(0);
CColorS10 sCursorSkillValueBlack(0xff, 0xff, 0xfa, 0);
CColorS10 sCursorSkillValueWhite(0xd2, 0x28, 0x14, 0);

CMCCrystalInfo::CMCCrystalInfo()
    : mFileHandle1(nullptr), mFileHandle2(nullptr), mArcResAccessor(nullptr), mIconArcResAccessor(nullptr), mLayout(nullptr),
      mAnimIn(nullptr), mAnimInfoIn(nullptr), mAnimBox(nullptr), mAnimOut(nullptr),
      mLoaded(0), mState(CRYSTAL_INFO_CLOSED), mReady(false), mIdle(true) {}
CMCCrystalInfo::~CMCCrystalInfo() {}
void CMCCrystalInfo::LoadLayouts() {
    u32 handle = (u32)mtl::MemManager::getHandleMEM2();
    mFileHandle1 = CDeviceFile::readFile(handle, "menu/jp/McCrystalInfo.arc", this, 0, 0);
    handle = (u32)mtl::MemManager::getHandleMEM2();
    mFileHandle2 = CDeviceFile::readFile(handle, "menu/jp/tpl/CrystalIcon.arc", this, 0, 0);
}

void CMCCrystalInfo::StepState() {
    if (mLoaded) {
        switch (mState) {
        case CRYSTAL_INFO_IN:
            StepIn();
            break;
        case CRYSTAL_INFO_INFO_IN:
            StepInfoIn();
            break;
        case CRYSTAL_INFO_INFO_OUT:
            StepInfoOut();
            break;
        case CRYSTAL_INFO_IN_BACK:
            StepInBack();
            break;
        case CRYSTAL_INFO_OUT:
            StepOut();
            break;
        case CRYSTAL_INFO_BOX:
            StepBox();
            break;
        case CRYSTAL_INFO_BOX_BACK:
            StepBoxBack();
            break;
        }
        mLayout->Animate(0);
    }
}

void CMCCrystalInfo::DrawLayout(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded) {
        drawLayout(
            mLayout, drawInfo, 0, 1);
    }
}

void CMCCrystalInfo::Teardown() {
    closeFileHandle(&mFileHandle1);
    closeFileHandle(&mFileHandle2);
    mLoaded = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAccessor);
    releaseArcResourceAccessor(mIconArcResAccessor);
    mMemRegion1.deleteRegion();
    mMemRegion2.deleteRegion();
}

bool CMCCrystalInfo::isReady() const {
    return mReady;
}

void CMCCrystalInfo::Open() {
    if (mState == CRYSTAL_INFO_CLOSED) {
        mState = CRYSTAL_INFO_IN;
        mIdle = false;
        return BindInAnim();
    }
}

void CMCCrystalInfo::Close() {
    if (mState == CRYSTAL_INFO_OPEN) {
        mState = CRYSTAL_INFO_INFO_OUT;
        mIdle = false;
        return BindInfoAnim();
    }
}

void CMCCrystalInfo::PlayOut() {
    if (mState == CRYSTAL_INFO_OPEN) {
        mState = CRYSTAL_INFO_OUT;
        mIdle = false;
        return BindOutAnim();
    }
}

void CMCCrystalInfo::PlayBox() {
    if (mState == CRYSTAL_INFO_OPEN) {
        mState = CRYSTAL_INFO_BOX;
        mIdle = false;
        return BindBoxAnim();
    }
}

void CMCCrystalInfo::PlayBoxBack() {
    if (mState == CRYSTAL_INFO_OPEN) {
        mState = CRYSTAL_INFO_BOX_BACK;
        mIdle = false;
        return BindBoxAnim();
    }
}
void CMCCrystalInfo::ShowItem(u16 itemNo, CItemData* item) {
    const CItemData* p = item != nullptr ? item : nullptr;
    u32 no = p != nullptr ? p->mWord.mId : itemNo;
    u16 type = BdatGetItemType(no);
    // A crystal in state 2 or 3 takes the crystal display whatever its row's type is.
    if (p != nullptr && p->mBits != 0 && (p->IsKind9State2() || p->IsKind9State3())) {
        type = ITEM_KIND_CRYSTAL;
    }
    switch (type) {
    case 9: // crystal
        ShowSlots(no, item);
        break;
    default:
        ClearTexts();
        break;
    }
}

void CMCCrystalInfo::FillSlot(u8 idxBase, u16 skillId, u16 value, u8 fromCursor) {
    u32 idx;

    // Name of the skill.
    char* msgName = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", skillId);
    idx = idxBase + 1;
    char buf[0x20];
    sprintf(buf, "txt_listname%02d", idx);
    LayoutSetTextBoxFmtValue(mLayout, buf, msgName, nullptr);
    PaneMatSetTevColorsByName(mLayout, buf,
        (fromCursor ? &sCursorSkillNameBlack : &sSkillNameBlack),
        (fromCursor ? &sCursorSkillNameWhite : &sSkillNameWhite));

    // Its value.
    sprintf(buf, "txt_listvalue%02d", idx);
    setLayoutTextBoxNumber(mLayout, buf, value);
    PaneMatSetTevColorsByName(mLayout, buf,
        (fromCursor ? &sCursorSkillValueBlack : &sSkillValueBlack),
        (fromCursor ? &sCursorSkillValueWhite : &sSkillValueWhite));

    sprintf(buf, "txt_listpara%02d", idx);
    LayoutSetTextBoxFmtValue(mLayout, buf,
        BdatTouchStringCell("MNU_item", "name", 0x21), nullptr);
    PaneMatSetTevColorsByName(mLayout, buf,
        (fromCursor ? &sCursorSkillValueBlack : &sSkillValueBlack),
        (fromCursor ? &sCursorSkillValueWhite : &sSkillValueWhite));

    // Picture of its element.
    TPLPalette* res = nullptr;
    u8 code = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", skillId);
    switch (code) {
    case cf::ELEMENT_NONE:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys00.tpl", nullptr);
        break;
    case cf::ELEMENT_FIRE:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys01.tpl", nullptr);
        break;
    case cf::ELEMENT_WATER:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys02.tpl", nullptr);
        break;
    case cf::ELEMENT_ELECTRIC:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys03.tpl", nullptr);
        break;
    case cf::ELEMENT_ICE:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys04.tpl", nullptr);
        break;
    case cf::ELEMENT_WIND:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys05.tpl", nullptr);
        break;
    case cf::ELEMENT_EARTH:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys06.tpl", nullptr);
        break;
    }

    if (res != nullptr) {
        sprintf(buf, "pic_ethcol%02d", idx);
        PaneSetTexPaletteByName(mLayout, buf, res);
    }
}

// Empties the eight skill rows.
void CMCCrystalInfo::ClearSlots() {
    for (u8 i = 1; i <= 8; i++) {
        char buf[0x20];
        sprintf(buf, "txt_listname%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
        sprintf(buf, "txt_listvalue%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
        sprintf(buf, "txt_listpara%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
        TPLPalette* res = (TPLPalette*)mArcResAccessor
                        ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                                      "mf00_com00_dmy.tpl", nullptr);
        if (res != nullptr) {
            sprintf(buf, "pic_ethcol%02d", i);
            PaneSetTexPaletteByName(mLayout, buf, res);
        }
    }
}
// Place of a list row on the screen.
nw4r::math::VEC3 CMCCrystalInfo::GetListPanePos(u32 paneIdx) {
    char buf[0x20];
    sprintf(buf, "nul_list%02d", paneIdx + 1);
    nw4r::lyt::Pane* pane = mLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* root = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, root, mLayout->GetRootPane());
    return pos;
}

void CMCCrystalInfo::StepIn() {
    if (advanceAnimTransform(mAnimIn, 1.0f)) {
        mState = CRYSTAL_INFO_INFO_IN;
        return BindInfoAnim();
    }
}

void CMCCrystalInfo::StepInfoIn() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f)) {
        mState = CRYSTAL_INFO_OPEN;
        mIdle = true;
    }
}

void CMCCrystalInfo::StepInfoOut() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f)) {
        mState = CRYSTAL_INFO_IN_BACK;
        return BindInAnim();
    }
}

void CMCCrystalInfo::StepInBack() {
    if (AnimRewindFrame(mAnimIn, 1.0f)) {
        mState = CRYSTAL_INFO_CLOSED;
        mIdle = true;
    }
}

void CMCCrystalInfo::StepOut() {
    if (advanceAnimTransform(mAnimOut, 1.0f)) {
        mIdle = true;
        mState = CRYSTAL_INFO_CLOSED;
    }
}

void CMCCrystalInfo::StepBox() {
    if (advanceAnimTransform(mAnimBox, 1.0f)) {
        mIdle = true;
        mState = CRYSTAL_INFO_OPEN;
    }
}

void CMCCrystalInfo::StepBoxBack() {
    if (AnimRewindFrame(mAnimBox, 1.0f)) {
        mIdle = true;
        mState = CRYSTAL_INFO_OPEN;
    }
}

// Collects the rank name and the skills of a crystal.
CrystalItemBuf CMCCrystalInfo::BuildItemBuf(u16 data, CItemData* item)
{
    CrystalItemBuf buf;
    CItemData* item2;
    if (item != nullptr) {
        item2 = item;
    } else {
        item2 = nullptr;
    }
    BdatGetItemType(data);
    BdatGetItemId(data);
    CItemImpl* inst = item2->getImpl();
    buf.count = (u8)inst->getRank(item2);
    buf.str = BdatTouchStringCell("MNU_item", "name",
                                   0x1e - (buf.count - 1));
    buf.storedEntryCount = 0;
    for (u32 i = 0; i < 4; i++) {
        CItemImpl* inst2 = item2->getImpl();
        s32 n = (s32)(u16)inst2->getSlotSkillId(item2, (u8)i);
        if (n > 0) {
            buf.names[buf.storedEntryCount] = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData,
                                                   "name", (u16)n);
            CItemImpl* inst3 = item2->getImpl();
            buf.flags[buf.storedEntryCount] = (u8)inst3->getSlotSkillValue(item2, (u8)i);
            buf.storedEntryCount++;
        }
    }
    return buf;
}

// Shows the rank name and up to four skills of a crystal.
void CMCCrystalInfo::ShowSlots(u16 itemId, CItemData* item) {
    ClearTexts();
    CrystalItemBuf slots = BuildItemBuf(itemId, item);
    LayoutSetTextBoxFmtValue(mLayout, "txt_value30",
                  slots.str, nullptr);
    for (u8 i = 0; i < slots.storedEntryCount; i++) {
        char buf[0x20];
        sprintf(buf, "txt_para%02d", (i * 2) + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, buf, slots.names[i], nullptr);
        sprintf(buf, "txt_value%02d", i + 0x1f);
        setLayoutTextBoxNumber(mLayout, buf, slots.flags[i]);
        sprintf(buf, "txt_para%02d", (i * 2) + 0x20);
        char* s = BdatTouchStringCell("MNU_item", "name", 0x21);
        LayoutSetTextBoxFmtValue(mLayout, buf, s, nullptr);
    }
}

// Empties the texts that ShowSlots fills.
void CMCCrystalInfo::ClearTexts() {
    LayoutSetTextBoxFmtValue(mLayout, "txt_value30",
                  "", nullptr);
    for (u8 i = 0; i < 4; i++) {
        char buf[0x20];
        sprintf(buf, "txt_para%02d", (i * 2) + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
        sprintf(buf, "txt_value%02d", i + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
        sprintf(buf, "txt_para%02d", (i * 2) + 0x20);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", nullptr);
    }
}

// name-guess
void CMCCrystalInfo::activateIfReady() {
    if (mLayout == nullptr || mIconArcResAccessor == nullptr) return;
    mReady = true;
    mLoaded = 1;
}

void CMCCrystalInfo::BindInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimIn);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);
}

void CMCCrystalInfo::BindInfoAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimInfoIn);
    mLayout->SetAnimationEnable(mAnimInfoIn, true);
    mLayout->Animate(0);
}

void CMCCrystalInfo::BindBoxAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimBox);
    mLayout->SetAnimationEnable(mAnimBox, true);
    mLayout->Animate(0);
}

void CMCCrystalInfo::BindOutAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimOut);
    mLayout->SetAnimationEnable(mAnimOut, true);
    mLayout->Animate(0);
}

bool CMCCrystalInfo::OnFileEvent(CEventFile* pEventFile)
{
    if (mFileHandle1 == pEventFile->mFileHandle) {
        mMemRegion1.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x18000,
            "CMCCrystalInfo", 0);
        CLayoutRegionScope regionGuard1(&mMemRegion1);

        u8* fileData = mFileHandle1->getData();
        mtl::MemManager::setMemInitFlag(false);

        mArcResAccessor = CLibLayout::createArcResourceAccessor();
        mArcResAccessor
            ->Attach(fileData, "arc");

        buildLayout(&mLayout, mArcResAccessor, "mf10_cry00_inf00.brlyt");

        bindLayoutAnimTransform(mLayout, &mAnimIn, mArcResAccessor, "mf10_cry00_inf00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcResAccessor, "mf10_cry00_inf00_info_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimBox, mArcResAccessor, "mf10_cry00_inf00_box.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimOut, mArcResAccessor, "mf10_cry00_inf00_out.brlan");

        ApplyFontToTxtPanes(mLayout->GetRootPane(),
            CDeviceFont::getFontInfo(1)
                ->getFont());

        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        if (battleFont02 != nullptr) {
            setLayoutTextBoxFont(mLayout, "txt_value30", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_value31", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_value32", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_value33", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_value34", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_para32", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_para34", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_para36", battleFont02);
            setLayoutTextBoxFont(mLayout, "txt_para38", battleFont02);
            for (u8 i = 1; i <= 8; i++) {
                char buf[0x20];
                sprintf(buf, "txt_listvalue%02d", i);
                setLayoutTextBoxFont(mLayout, buf, battleFont02);
                sprintf(buf, "txt_listpara%02d", i);
                setLayoutTextBoxFont(mLayout, buf, battleFont02);
            }
        }

        BindInAnim();
        mLayout->Animate(0);

        LayoutSetTextBoxFmtValue(mLayout, "txt_para30",
            BdatTouchStringCell("MNU_item", "name", 0x18), nullptr);
        char* strListName = BdatTouchStringCell("MNU_crystal", "info", 0x2c);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listname00",
            strListName, nullptr);
        char* strListVal = BdatTouchStringCell("MNU_crystal", "info", 0x2d);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listvalue00",
            strListVal, nullptr);

        ClearSlots();

        // The two text colours of the list come from its first row.
        nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()
            ->FindPaneByName("txt_listname01", true);
        sSkillNameBlack = PaneMatGetS16Quad(pane1, 0);
        sSkillNameWhite = PaneMatGetS16Quad(pane1, 1);
        sCursorSkillNameBlack.a = sSkillNameBlack.a;
        sCursorSkillNameWhite.a = sSkillNameWhite.a;

        nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()
            ->FindPaneByName("txt_listvalue01", true);
        sSkillValueBlack = PaneMatGetS16Quad(pane2, 0);
        sSkillValueWhite = PaneMatGetS16Quad(pane2, 1);
        sCursorSkillValueBlack.a = sSkillValueBlack.a;
        sCursorSkillValueWhite.a = sSkillValueWhite.a;

        activateIfReady();
        mFileHandle1 = nullptr;
        mMemRegion1.validateHeap();
        return true;
    } else if (mFileHandle2 == pEventFile->mFileHandle) {
        mMemRegion2.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x100, "CItemBoxInfoTex", 0);
        CLayoutRegionScope regionGuard2(&mMemRegion2);

        u8* fileData = mFileHandle2->getData();
        mtl::MemManager::setMemInitFlag(false);

        mIconArcResAccessor = CLibLayout::createArcResourceAccessor();
        mIconArcResAccessor
            ->Attach(fileData, "arc");

        activateIfReady();
        mFileHandle2 = nullptr;
        mMemRegion2.validateHeap();
        return true;
    }

    return false;
}

