#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CItem.hpp"  // CItem_initItemImplInstances (owner)
#include "kyoshin/makecrystal/CMCCrystalInfo.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/work/CEventFile.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include <nw4r/ut/ut_PackedFont.h>

namespace nw4r { namespace lyt { class DrawInfo; } }

#include "kyoshin/CTitleAHelp.hpp"  // setGXColorS10 (defined in CTitleAHelp.cpp)
#include "kyoshin/CItemBoxGrid.hpp"


// Small-data symbol (plain C++ extern; lives in another TU).


CColorS10 sPane1Color0(0);
CColorS10 sPane1Color1(0);
CColorS10 sPane1Alpha0(0xd2, 0x28, 0x14, 0);
CColorS10 sPane1Alpha1(0xd2, 0x28, 0x14, 0);
CColorS10 sPane2Color0(0);
CColorS10 sPane2Color1(0);
CColorS10 sPane2Alpha0(0xff, 0xff, 0xfa, 0);
CColorS10 sPane2Alpha1(0xd2, 0x28, 0x14, 0);


CMCCrystalInfo::CMCCrystalInfo()
    : mFileHandle1(0), mFileHandle2(0), mArcResAccessor(0), mIconArcResAccessor(0), mLayout(0),
      mAnimIn(0), mAnimInfoIn(0), mAnimBox(0), mAnimOut(0),
      mLoaded(0), mState(CRYSTAL_INFO_CLOSED), mReady(0), mIdle(1) {}
CMCCrystalInfo::~CMCCrystalInfo() {}
void CMCCrystalInfo::LoadLayouts() {
    // Load the two crystal-this layout files (names at lbl_eu_80508DF8/+0x1a).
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
    nw4r::lyt::Layout* layout = mLayout;
    mLoaded = 0;
    if (layout != 0) {
        // Deleting dtor: MWCC emits a virtual call to ~Layout (vtable +8)
        // with the delete flag in r4, guarded by its own null check.
        delete layout;
        mLayout = 0;
    }
    releaseArcResourceAccessor(mArcResAccessor);
    releaseArcResourceAccessor(mIconArcResAccessor);
    mMemRegion1.deleteRegion();
    mMemRegion2.deleteRegion();
}

int CMCCrystalInfo::isReady() const {
    return mReady;
}

void CMCCrystalInfo::Open() {
    if (mState == CRYSTAL_INFO_CLOSED) {
        mState = CRYSTAL_INFO_IN;
        mIdle = 0;
        return BindInAnim();
    }
}

void CMCCrystalInfo::Close() {
    if (mState == CRYSTAL_INFO_OPEN) {
        mState = CRYSTAL_INFO_INFO_OUT;
        mIdle = 0;
        return BindInfoAnim();
    }
}

void CMCCrystalInfo::PlayOut() {
    if (mState == CRYSTAL_INFO_OPEN) {
        mState = CRYSTAL_INFO_OUT;
        mIdle = 0;
        return BindOutAnim();
    }
}

void CMCCrystalInfo::PlayBox() {
    if (mState == CRYSTAL_INFO_OPEN) {
        mState = CRYSTAL_INFO_BOX;
        mIdle = 0;
        return BindBoxAnim();
    }
}

void CMCCrystalInfo::PlayBoxBack() {
    if (mState == CRYSTAL_INFO_OPEN) {
        mState = CRYSTAL_INFO_BOX_BACK;
        mIdle = 0;
        return BindBoxAnim();
    }
}
void CMCCrystalInfo::ShowItem(u16 itemNo, CItemData* item) {
    const CItemData* p = item != nullptr ? item : nullptr;
    u32 no = p != nullptr ? p->mWord.mId : itemNo;
    u16 type = BdatGetItemType(no);
    // A crystal in state 2 or 3 takes the crystal display whatever its row's type is.
    if (p != nullptr && p->mBits != 0 && (p->IsKind9State2() || p->IsKind9State3())) {
        type = 9;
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

void CMCCrystalInfo::FillSlot(u8 idxBase, u16 skillId, u16 value, u8 dimmed) {
    char buf[0x20];
    u32 idx;
    char* msgName;

    // Crystal name for slot idx, then colour it (colour pair depends on dimmed).
    msgName = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", skillId);
    idx = idxBase + 1;
    sprintf(buf, "txt_listname%02d", idx);
    LayoutSetTextBoxFmtValue(mLayout, buf, msgName, 0);
    PaneMatSetTevColorsByName(mLayout, buf,
        (dimmed ? &sPane1Alpha0 : &sPane1Color0),
        (dimmed ? &sPane1Alpha1 : &sPane1Color1));

    // Slot number text + element image index, coloured with the second pair.
    sprintf(buf, "txt_listvalue%02d", idx);
    setLayoutTextBoxNumber(mLayout, buf, value);
    PaneMatSetTevColorsByName(mLayout, buf,
        (dimmed ? &sPane2Alpha0 : &sPane2Color0),
        (dimmed ? &sPane2Alpha1 : &sPane2Color1));

    // Description string + colour.
    sprintf(buf, "txt_listpara%02d", idx);
    LayoutSetTextBoxFmtValue(mLayout, buf,
        BdatTouchStringCell("MNU_item", "name", 0x21), 0);
    PaneMatSetTevColorsByName(mLayout, buf,
        (dimmed ? &sPane2Alpha0 : &sPane2Color0),
        (dimmed ? &sPane2Alpha1 : &sPane2Color1));

    // Pick the crystal picture to show for this slot based on the item code.
    TPLPalette* res = 0;
    u8 code = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "atr_type", skillId);
    switch (code) {
    case 0:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys00.tpl", 0);
        break;
    case 4:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys01.tpl", 0);
        break;
    case 5:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys02.tpl", 0);
        break;
    case 6:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys03.tpl", 0);
        break;
    case 7:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys04.tpl", 0);
        break;
    case 8:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys05.tpl", 0);
        break;
    case 9:
        res = (TPLPalette*)mIconArcResAccessor
            ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                          "mf00_reg30_crys06.tpl", 0);
        break;
    }

    if (res != 0) {
        sprintf(buf, "pic_ethcol%02d", idx);
        PaneSetTexPaletteByName(mLayout, (const char*)buf, res);
    }
}

// Clears every crystal-slot display buffer.
void CMCCrystalInfo::ClearSlots() {
    char buf[0x20];
    for (u8 i = 1; i <= 8; i++) {
        sprintf(buf, "txt_listname%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
        sprintf(buf, "txt_listvalue%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
        sprintf(buf, "txt_listpara%02d", i);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
        TPLPalette* res = (TPLPalette*)mArcResAccessor
                        ->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                                      "mf00_com00_dmy.tpl", NULL);
        if (res != 0) {
            sprintf(buf, "pic_ethcol%02d", i);
            PaneSetTexPaletteByName(mLayout, (const char*)buf, res);
        }
    }
}
// Retail 0x8021CD28: world position of list row paneIdx, scaled by the
// nul_proportion pane. Returns the VEC3 through the hidden result pointer (r3).
nw4r::math::VEC3 CMCCrystalInfo::GetListPanePos(u32 paneIdx) {
    char buf[0x20];
    sprintf(buf, "nul_list%02d", paneIdx + 1);
    nw4r::lyt::Pane* r1 = mLayout->GetRootPane()->FindPaneByName(buf, true);
    // Retail reloads mLayout and its root pane for every lookup.
    nw4r::lyt::Pane* r2 = mLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(r1, r2, mLayout->GetRootPane());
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
        mIdle = 1;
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
        mIdle = 1;
    }
}

void CMCCrystalInfo::StepOut() {
    if (advanceAnimTransform(mAnimOut, 1.0f)) {
        mIdle = 1;
        mState = CRYSTAL_INFO_CLOSED;
    }
}

void CMCCrystalInfo::StepBox() {
    if (advanceAnimTransform(mAnimBox, 1.0f)) {
        mIdle = 1;
        mState = CRYSTAL_INFO_OPEN;
    }
}

void CMCCrystalInfo::StepBoxBack() {
    if (AnimRewindFrame(mAnimBox, 1.0f)) {
        mIdle = 1;
        mState = CRYSTAL_INFO_OPEN;
    }
}

// Build the crystal-slot display buffers.
CrystalItemBuf CMCCrystalInfo::BuildItemBuf(u16 data, CItemData* item)
{
    CrystalItemBuf buf;
    CItemData* item2;
    if (item != 0) {
        item2 = item;
    } else {
        item2 = 0;
    }
    BdatGetItemType(data);
    BdatGetItemId(data);
    CItemImpl* inst = CItem_initItemImplInstances(item2);
    buf.count = (u8)inst->getRank(item2);
    buf.str = BdatTouchStringCell("MNU_item", "name",
                                   0x1e - (buf.count - 1));
    buf.storedEntryCount = 0;
    for (u32 i = 0; i < 4; i++) {
        CItemImpl* inst2 = CItem_initItemImplInstances(item2);
        s32 n = (s32)(u16)inst2->getSlotSkillId(item2, (u8)i);
        if (n > 0) {
            buf.names[buf.storedEntryCount] = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData,
                                                   "name", (u16)n);
            CItemImpl* inst3 = CItem_initItemImplInstances(item2);
            buf.flags[buf.storedEntryCount] = (u8)inst3->getSlotSkillValue(item2, (u8)i);
            buf.storedEntryCount++;
        }
    }
    return buf;
}

// Fill the crystal slot texts from the item's crystal entries.
void CMCCrystalInfo::ShowSlots(u16 arg2, CItemData* item) {
    char buf[0x20];
    ClearTexts();
    CrystalItemBuf slots = BuildItemBuf(arg2, item);
    LayoutSetTextBoxFmtValue(mLayout, "txt_value30",
                  slots.str, 0);
    for (u8 i = 0; i < slots.storedEntryCount; i++) {
        sprintf(buf, "txt_para%02d", (i * 2) + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, buf, slots.names[i], 0);
        sprintf(buf, "txt_value%02d", i + 0x1f);
        setLayoutTextBoxNumber(mLayout, buf, slots.flags[i]);
        sprintf(buf, "txt_para%02d", (i * 2) + 0x20);
        char* s = BdatTouchStringCell("MNU_item", "name", 0x21);
        LayoutSetTextBoxFmtValue(mLayout, buf, s, 0);
    }
}

// Clears every crystal-slot text entry (used before refilling the display).
void CMCCrystalInfo::ClearTexts() {
    char buf[0x20];
    LayoutSetTextBoxFmtValue(mLayout, "txt_value30",
                  "", 0);
    for (u8 i = 0; i < 4; i++) {
        sprintf(buf, "txt_para%02d", (i * 2) + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
        sprintf(buf, "txt_value%02d", i + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
        sprintf(buf, "txt_para%02d", (i * 2) + 0x20);
        LayoutSetTextBoxFmtValue(mLayout, buf, "", 0);
    }
}

// Sets the ready/active flags once both the layout and its resource accessor
// are present. // name-guess: ActivateIfReady
void ActivateIfReady(CMCCrystalInfo* info) {
    if (info->mLayout == 0 || info->mIconArcResAccessor == 0) return;
    info->mReady = 1;
    info->mLoaded = 1;
}

// Bind the crystal-info intro animation to the layout and start it playing.
// (Called on state 0->1 and 4->5 transitions.)
void CMCCrystalInfo::BindInAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimIn);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);
}

// Bind the crystal-info outro animation to the layout and start it playing.
// (Called on state 3->4 transitions.)
void CMCCrystalInfo::BindInfoAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimInfoIn);
    mLayout->SetAnimationEnable(mAnimInfoIn, true);
    mLayout->Animate(0);
}

// Bind the crystal-info intro animation variant for the 3rd anim transform
// (mAnimBox) and start it playing. Called on state 3->7/3->8.
void CMCCrystalInfo::BindBoxAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimBox);
    mLayout->SetAnimationEnable(mAnimBox, true);
    mLayout->Animate(0);
}

// Bind the crystal-info intro animation variant for the 4th anim transform
// (mAnimOut) and start it playing. Called on state 3->6.
void CMCCrystalInfo::BindOutAnim() {
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimOut);
    mLayout->SetAnimationEnable(mAnimOut, true);
    mLayout->Animate(0);
}

bool CMCCrystalInfo::OnFileEvent(CEventFile* pEventFile)
{
    if (mFileHandle1 == pEventFile->mFileHandle) {
        // === crystal info file 1 loaded ===
        mMemRegion1.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x18000,
            "CMCCrystalInfo", 0);
        CLayoutRegionScope regionGuard1(&mMemRegion1);

        u8* fileData = static_cast<u8*>(mFileHandle1->getData());
        mtl::MemManager::setMemInitFlag(false);

        mArcResAccessor = CLibLayout::createArcResourceAccessor();
        mArcResAccessor
            ->Attach(fileData, "arc");

        buildLayout(&mLayout, mArcResAccessor, "mf10_cry00_inf00.brlyt");

        bindLayoutAnimTransform(mLayout, &mAnimIn, mArcResAccessor, "mf10_cry00_inf00_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimInfoIn, mArcResAccessor, "mf10_cry00_inf00_info_in.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimBox, mArcResAccessor, "mf10_cry00_inf00_box.brlan");
        bindLayoutAnimTransform(mLayout, &mAnimOut, mArcResAccessor, "mf10_cry00_inf00_out.brlan");

        // Bind the loaded font's pane into the layout root.
        ApplyFontToTxtPanes(mLayout->GetRootPane(),
            CDeviceFont::getFontInfo(1)
                ->getFont());

        // If a character set is loaded, stamp every text pane with it.

        nw4r::ut::PackedFont* font9C = getBattleFont02();
        if (font9C != 0) {
            setLayoutTextBoxFont(mLayout, "txt_value30", font9C);
            setLayoutTextBoxFont(mLayout, "txt_value31", font9C);
            setLayoutTextBoxFont(mLayout, "txt_value32", font9C);
            setLayoutTextBoxFont(mLayout, "txt_value33", font9C);
            setLayoutTextBoxFont(mLayout, "txt_value34", font9C);
            setLayoutTextBoxFont(mLayout, "txt_para32", font9C);
            setLayoutTextBoxFont(mLayout, "txt_para34", font9C);
            setLayoutTextBoxFont(mLayout, "txt_para36", font9C);
            setLayoutTextBoxFont(mLayout, "txt_para38", font9C);
            char buf[0x20];
            for (u8 i = 1; i <= 8; i++) {
                sprintf(buf, "txt_listvalue%02d", i);
                setLayoutTextBoxFont(mLayout, buf, font9C);
                sprintf(buf, "txt_listpara%02d", i);
                setLayoutTextBoxFont(mLayout, buf, font9C);
            }
        }

        this->BindInAnim();
        mLayout->Animate(0);

        LayoutSetTextBoxFmtValue(mLayout, "txt_para30",
            BdatTouchStringCell("MNU_item", "name", 0x18), 0);
        char* strListName = BdatTouchStringCell("MNU_crystal", "info", 0x2c);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listname00",
            strListName, 0);
        char* strListVal = BdatTouchStringCell("MNU_crystal", "info", 0x2d);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listvalue00",
            strListVal, 0);

        this->ClearSlots();

        // Pull the two colour pairs off their panes and refresh the alpha
        // channel of the shared slot colours.
        nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()
            ->FindPaneByName("txt_listname01", true);
        sPane1Color0 = PaneMatGetS16Quad(pane1, 0);
        sPane1Color1 = PaneMatGetS16Quad(pane1, 1);
        sPane1Alpha0.a = sPane1Color0.a;
        sPane1Alpha1.a = sPane1Color1.a;

        nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()
            ->FindPaneByName("txt_listvalue01", true);
        sPane2Color0 = PaneMatGetS16Quad(pane2, 0);
        sPane2Color1 = PaneMatGetS16Quad(pane2, 1);
        sPane2Alpha0.a = sPane2Color0.a;
        sPane2Alpha1.a = sPane2Color1.a;

        ActivateIfReady(this);
        mFileHandle1 = 0;
        mMemRegion1.validateHeap();
        return true;
    } else if (mFileHandle2 == pEventFile->mFileHandle) {
        // === crystal info file 2 loaded ===
        mMemRegion2.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x100, "CItemBoxInfoTex", 0);
        CLayoutRegionScope regionGuard2(&mMemRegion2);

        u8* fileData = static_cast<u8*>(mFileHandle2->getData());
        mtl::MemManager::setMemInitFlag(false);

        mIconArcResAccessor = CLibLayout::createArcResourceAccessor();
        mIconArcResAccessor
            ->Attach(fileData, "arc");

        ActivateIfReady(this);
        mFileHandle2 = 0;
        mMemRegion2.validateHeap();
        return true;
    }

    return false;
}


