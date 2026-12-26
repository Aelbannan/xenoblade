#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/makecrystal/CMCCrystalInfo.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/work/CEventFile.hpp"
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
    : mArcFile(nullptr), mIconFile(nullptr), mArcResAccessor(nullptr), mIconArcResAccessor(nullptr), mLayout(nullptr),
      mAnimIn(nullptr), mAnimInfoIn(nullptr), mAnimBox(nullptr), mAnimOut(nullptr),
      mLoaded(0), mState(CRYSTAL_INFO_CLOSED), mReady(false), mIdle(true) {}
CMCCrystalInfo::~CMCCrystalInfo() {}
void CMCCrystalInfo::LoadLayouts() {
    u32 handle = (u32)mtl::MemManager::getHandleMEM2();
    mArcFile = CDeviceFile::readFile(handle, "menu/jp/McCrystalInfo.arc", this, 0, 0);
    handle = (u32)mtl::MemManager::getHandleMEM2();
    mIconFile = CDeviceFile::readFile(handle, "menu/jp/tpl/CrystalIcon.arc", this, 0, 0);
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
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    mLoaded = 0;
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAccessor);
    releaseArcResourceAccessor(mIconArcResAccessor);
    mMemRegion.deleteRegion();
    mIconMemRegion.deleteRegion();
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
    if (p != nullptr && p->mBits != 0 && (p->isDropCrystal() || p->isMadeCrystal())) {
        type = ITEM_KIND_CRYSTAL;
    }
    switch (type) {
    case ITEM_KIND_CRYSTAL:
        ShowCrystal(no, item);
        break;
    default:
        ClearTexts();
        break;
    }
}

void CMCCrystalInfo::SetSkill(u8 idxBase, u16 skillId, u16 value, u8 fromCursor) {
    u32 idx;

    // Name of the skill.
    char* msgName = BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", skillId);
    idx = idxBase + 1;
    char buf[0x20];
    sprintf(buf, "txt_listname%02d", idx);
    LayoutSetTextBoxFmtValue(mLayout, buf, msgName, nullptr);
    PaneSetTevColorsByName(mLayout, buf,
        (fromCursor ? &sCursorSkillNameBlack : &sSkillNameBlack),
        (fromCursor ? &sCursorSkillNameWhite : &sSkillNameWhite));

    // Its value.
    sprintf(buf, "txt_listvalue%02d", idx);
    setLayoutTextBoxNumber(mLayout, buf, value);
    PaneSetTevColorsByName(mLayout, buf,
        (fromCursor ? &sCursorSkillValueBlack : &sSkillValueBlack),
        (fromCursor ? &sCursorSkillValueWhite : &sSkillValueWhite));

    sprintf(buf, "txt_listpara%02d", idx);
    LayoutSetTextBoxFmtValue(mLayout, buf,
        BdatGetStrByTableKey("MNU_item", "name", 0x21), nullptr);
    PaneSetTevColorsByName(mLayout, buf,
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
void CMCCrystalInfo::ClearSkills() {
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
nw4r::math::VEC3 CMCCrystalInfo::GetListPos(u32 paneIdx) {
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
CMCCrystalInfoRec CMCCrystalInfo::BuildCrystalRec(u16 itemNo, CItemData* item)
{
    CMCCrystalInfoRec rec;
    CItemData* crystal;
    if (item != nullptr) {
        crystal = item;
    } else {
        crystal = nullptr;
    }
    BdatGetItemType(itemNo);
    BdatGetItemId(itemNo);
    CItemImpl* inst = crystal->getImpl();
    rec.rank = (u8)inst->getRank(crystal);
    rec.rankName = BdatGetStrByTableKey("MNU_item", "name",
                                   0x1e - (rec.rank - 1));
    rec.skillCount = 0;
    for (u32 i = 0; i < 4; i++) {
        CItemImpl* inst2 = crystal->getImpl();
        s32 skillId = (s32)(u16)inst2->getSlotSkillId(crystal, (u8)i);
        if (skillId > 0) {
            rec.skillNames[rec.skillCount] = BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData,
                                                   "name", (u16)skillId);
            CItemImpl* inst3 = crystal->getImpl();
            rec.skillValues[rec.skillCount] = (u8)inst3->getSlotSkillValue(crystal, (u8)i);
            rec.skillCount++;
        }
    }
    return rec;
}

// Shows the rank name and up to four skills of a crystal.
void CMCCrystalInfo::ShowCrystal(u16 itemId, CItemData* item) {
    ClearTexts();
    CMCCrystalInfoRec rec = BuildCrystalRec(itemId, item);
    LayoutSetTextBoxFmtValue(mLayout, "txt_value30",
                  rec.rankName, nullptr);
    for (u8 i = 0; i < rec.skillCount; i++) {
        char buf[0x20];
        sprintf(buf, "txt_para%02d", (i * 2) + 0x1f);
        LayoutSetTextBoxFmtValue(mLayout, buf, rec.skillNames[i], nullptr);
        sprintf(buf, "txt_value%02d", i + 0x1f);
        setLayoutTextBoxNumber(mLayout, buf, rec.skillValues[i]);
        sprintf(buf, "txt_para%02d", (i * 2) + 0x20);
        char* s = BdatGetStrByTableKey("MNU_item", "name", 0x21);
        LayoutSetTextBoxFmtValue(mLayout, buf, s, nullptr);
    }
}

// Empties the texts that ShowCrystal fills.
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
void CMCCrystalInfo::OnFileLoaded() {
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
    if (mArcFile == pEventFile->mFileHandle) {
        mMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x18000,
            "CMCCrystalInfo", 0);
        CLayoutRegionScope regionGuard1(&mMemRegion);

        u8* fileData = mArcFile->getData();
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
            BdatGetStrByTableKey("MNU_item", "name", 0x18), nullptr);
        char* strListName = BdatGetStrByTableKey("MNU_crystal", "info", 0x2c);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listname00",
            strListName, nullptr);
        char* strListVal = BdatGetStrByTableKey("MNU_crystal", "info", 0x2d);
        LayoutSetTextBoxFmtValue(mLayout, "txt_listvalue00",
            strListVal, nullptr);

        ClearSkills();

        // The two text colours of the list come from its first row.
        nw4r::lyt::Pane* pane1 = mLayout->GetRootPane()
            ->FindPaneByName("txt_listname01", true);
        sSkillNameBlack = PaneGetTevColor(pane1, 0);
        sSkillNameWhite = PaneGetTevColor(pane1, 1);
        sCursorSkillNameBlack.a = sSkillNameBlack.a;
        sCursorSkillNameWhite.a = sSkillNameWhite.a;

        nw4r::lyt::Pane* pane2 = mLayout->GetRootPane()
            ->FindPaneByName("txt_listvalue01", true);
        sSkillValueBlack = PaneGetTevColor(pane2, 0);
        sSkillValueWhite = PaneGetTevColor(pane2, 1);
        sCursorSkillValueBlack.a = sSkillValueBlack.a;
        sCursorSkillValueWhite.a = sSkillValueWhite.a;

        OnFileLoaded();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    } else if (mIconFile == pEventFile->mFileHandle) {
        mIconMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0x100, "CItemBoxInfoTex", 0);
        CLayoutRegionScope regionGuard2(&mIconMemRegion);

        u8* fileData = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);

        mIconArcResAccessor = CLibLayout::createArcResourceAccessor();
        mIconArcResAccessor
            ->Attach(fileData, "arc");

        OnFileLoaded();
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }

    return false;
}

