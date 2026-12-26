#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/CItemBoxInfo.hpp" // GemSkill
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/CTitle.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceFile.hpp"

#include <stdlib.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

// TEV colours of a value of the next level: the layout's own, and when it differs from now. name-guess
CColorS10 sArtsNextValueBlack(0);
CColorS10 sArtsNextValueWhite(0);
CColorS10 sArtsChangedValueBlack(0xff, 0xff, 0xfa, 0);
CColorS10 sArtsChangedValueWhite(0x25, 0x8a, 0xce, 0);

CArtsInfo::CArtsInfo()
    : mArcFile(nullptr),
      mBdatFile(nullptr),
      mArcResAcc(nullptr),
      mpLayout(nullptr),
      mAnimIn(nullptr),
      mAnimInfoIn(nullptr),
      mAnimLvupOut(nullptr),
      mAnimLvupIn(nullptr),
      mpNextLayout(nullptr),
      mNextAnimLvupIn(nullptr),
      mNextAnimLvup(nullptr),
      mLoaded(0),
      mState(ARTS_INFO_STATE_CLOSED),
      mReady(false),
      mIdle(true),
      mArtsBdat(nullptr),
      mTagBdat(nullptr),
      mCharId(0),
      mArtsId(0),
      mLevel(0),
      mNeedAp(0),
      mCursorIndex(0),
      mCursor(nullptr) {}

CArtsInfo::~CArtsInfo() {}

void CArtsInfo::LoadFiles() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mArcFile = CDeviceFile::readFile(
        handle, "menu/jp/ArtsInfo.arc", this, 0, 0);

    mBdatFile =
        CDeviceFile::readFileToBuffer(
            KyoshinHeap::getMenuBdatBuffer(), "common/jp/bdat_menu_arts.bin",
            this, 0, 0);
}

void CArtsInfo::UpdateAnims() {
    if (mLoaded == 0) return;

    switch (mState) {
    case ARTS_INFO_STATE_OPENING: TickOpenAnim(); break;
    case ARTS_INFO_STATE_OPENING_INFO: TickInfoOpenAnim(); break;
    case ARTS_INFO_STATE_CLOSING_INFO: TickInfoCloseAnim(); break;
    case ARTS_INFO_STATE_CLOSING: TickCloseAnim(); break;
    case ARTS_INFO_STATE_LVUP_OUT: TickLvupOut(); break;
    case ARTS_INFO_STATE_LVUP_IN: TickLvupIn(); break;
    case ARTS_INFO_STATE_LVUP_NEXT_IN: TickNextLvupIn(); break;
    case ARTS_INFO_STATE_LVUP_CANCEL: TickLvupCancel(); break;
    case ARTS_INFO_STATE_LVUP_RETURN: TickLvupReturn(); break;
    case ARTS_INFO_STATE_LVUP_APPLY: TickLvupApply(); break;
    default:
        break;
    }

    mpLayout->Animate(0);
    mpNextLayout->Animate(0);
    mCursor.Update();
}

void CArtsInfo::Draw(nw4r::lyt::DrawInfo* drawInfo) {
    if (mLoaded == 0) return;

    drawLayout(mpLayout, drawInfo, 0, 1);
    drawLayout(mpNextLayout, drawInfo, 0, 1);

    if (mCursorIndex >= 0) {
        mCursor.DrawLayout(drawInfo);
    }
}

void CArtsInfo::Cleanup() {
    CBdat::clearEntry(2);

    closeFileHandle(&mArcFile);
    closeFileHandle(&mBdatFile);

    mLoaded = 0;

    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }

    if (mpNextLayout != nullptr) {
        delete mpNextLayout;
        mpNextLayout = nullptr;
    }

    releaseArcResourceAccessor(mArcResAcc);

    mCursor.cleanup();

    mMemRegion.deleteRegion();
}

bool CArtsInfo::IsReady() { return mReady; }

bool CArtsInfo::IsIdle() { return mIdle; }

void CArtsInfo::Open() {
    if (mState != ARTS_INFO_STATE_CLOSED) return;
    mState = ARTS_INFO_STATE_OPENING;
    mIdle = false;
}

void CArtsInfo::Close() {
    if (mState != ARTS_INFO_STATE_OPEN) return;
    mState = ARTS_INFO_STATE_CLOSING_INFO;
    mIdle = false;
}

void CArtsInfo::OpenLevelUp() {
    if (mState != ARTS_INFO_STATE_OPEN) return;

    mState = ARTS_INFO_STATE_LVUP_OUT;
    mIdle = false;

    mpLayout->SetAnimationEnable(mAnimInfoIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupOut, false);
    mpLayout->SetAnimationEnable(mAnimIn, true);

    mAnimLvupIn->SetFrame(0.0f);

    mpLayout->Animate(0);

    mpLayout->SetAnimationEnable(mAnimInfoIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupIn, false);
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupOut, true);

    mAnimLvupOut->SetFrame(0.0f);

    mpLayout->Animate(0);

    mpNextLayout->SetAnimationEnable(mNextAnimLvup, false);
    mpNextLayout->SetAnimationEnable(mNextAnimLvupIn, true);

    mNextAnimLvupIn->SetFrame(0.0f);

    mpNextLayout->Animate(0);

    mCursorIndex = 0;

    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    char* str1 = BdatGetStrByTableKey("MNU_battle", "name", 0x18);
    int dispVal = obj->mParam.getAp();

    char buf[32];
    sprintf(buf, "%d%s", dispVal, str1);

    LayoutSetTextBoxText(mpLayout, "txt_ap00", buf, nullptr);

    playUISound(0x6D);
}

void CArtsInfo::CancelLevelUp() {
    if (mState != ARTS_INFO_STATE_LVUP) return;

    mState = ARTS_INFO_STATE_LVUP_CANCEL;
    mIdle = false;

    mCursor.SetVisible(0);

    mpNextLayout->SetAnimationEnable(mNextAnimLvup, false);
    mpNextLayout->SetAnimationEnable(mNextAnimLvupIn, true);

    mNextAnimLvupIn->SetFrame(0.0f);

    mpNextLayout->Animate(0);

    playUISound(6);
}

void CArtsInfo::ApplyLevelUp() {
    if (mState != ARTS_INFO_STATE_LVUP) return;

    mState = ARTS_INFO_STATE_LVUP_APPLY;
    mIdle = false;

    mCursor.SetVisible(0);

    mpNextLayout->SetAnimationEnable(mNextAnimLvupIn, false);
    mpNextLayout->SetAnimationEnable(mNextAnimLvup, true);

    mNextAnimLvup->SetFrame(0.0f);

    mpNextLayout->Animate(0);
}

void CArtsInfo::SetCharId(u8 val) { mCharId = val; }

void CArtsInfo::SetArtsId(u8 val) { mArtsId = val; }

void CArtsInfo::SetLevel(u8 val) { mLevel = val; }

void CArtsInfo::SetNeedAp(u16 val) { mNeedAp = val; }

void CArtsInfo::Refresh() {
    ClearTexts();

    if (mCharId != 0 && mArtsId != 0) {
        ShowArt();
    }
}

void CArtsInfo::CursorPrev() {
    mCursorIndex--;
    if (mCursorIndex < 0) mCursorIndex = 1;
    UpdateCursor();
}

void CArtsInfo::CursorNext() {
    mCursorIndex++;
    if (mCursorIndex > 1) mCursorIndex = 0;
    UpdateCursor();
}

// Whether the level-up question is answered with yes.
bool CArtsInfo::IsCursorOnYes() {
    return mCursorIndex == 0;
}

bool CArtsInfo::IsLevelUpOpen() {
    return mState >= ARTS_INFO_STATE_LVUP_OUT;
}

void CArtsInfo::TickOpenAnim() {
    if (advanceAnimTransform(mAnimIn, 1.0f) == 0) return;

    mpLayout->SetAnimationEnable(mAnimLvupOut, false);
    mpLayout->SetAnimationEnable(mAnimLvupIn, false);
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimInfoIn, true);

    mState = ARTS_INFO_STATE_OPENING_INFO;
}

void CArtsInfo::TickInfoOpenAnim() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f)) {
        mState = ARTS_INFO_STATE_OPEN;
        mIdle = true;
    }
}

void CArtsInfo::TickInfoCloseAnim() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) == 0) return;

    mpLayout->SetAnimationEnable(mAnimInfoIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupOut, false);
    mpLayout->SetAnimationEnable(mAnimLvupIn, false);
    mpLayout->SetAnimationEnable(mAnimIn, true);

    mState = ARTS_INFO_STATE_CLOSING;
}

void CArtsInfo::TickCloseAnim() {
    if (AnimRewindFrame(mAnimIn, 1.0f) == 0) return;

    mIdle = true;
    mState = ARTS_INFO_STATE_CLOSED;
}

void CArtsInfo::TickLvupOut() {
    if (advanceAnimTransform(mAnimLvupOut, 1.0f) == 0) return;

    mState = ARTS_INFO_STATE_LVUP_IN;

    mpLayout->SetAnimationEnable(mAnimInfoIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupOut, false);
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupIn, true);
}

void CArtsInfo::TickLvupIn() {
    if (advanceAnimTransform(mAnimLvupIn, 1.0f) == 0) return;

    mState = ARTS_INFO_STATE_LVUP_NEXT_IN;

    mpLayout->SetAnimationEnable(mAnimInfoIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupOut, false);
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupIn, true);
}

void CArtsInfo::TickNextLvupIn() {
    if (advanceAnimTransform(mNextAnimLvupIn, 1.0f) == 0) return;

    mState = ARTS_INFO_STATE_LVUP;
    mIdle = true;
    mCursor.SetVisible(1);
    UpdateCursor();
}

void CArtsInfo::TickLvupCancel() {
    u32 done1 = AnimRewindFrame(mAnimLvupIn, 1.0f);
    u32 done2 = AnimRewindFrame(mNextAnimLvupIn, 1.0f);

    if (done1 == 0) return;
    if (done2 == 0) return;

    mState = ARTS_INFO_STATE_LVUP_RETURN;

    mpLayout->SetAnimationEnable(mAnimInfoIn, false);
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupOut, true);
}

void CArtsInfo::TickLvupReturn() {
    if (AnimRewindFrame(mAnimLvupOut, 1.0f) == 0) return;

    mState = ARTS_INFO_STATE_OPEN;
    mIdle = true;
}

void CArtsInfo::TickLvupApply() {
    if (advanceAnimTransform(mNextAnimLvup, 1.0f) == 0) return;

    mState = ARTS_INFO_STATE_LVUP_RETURN;

    mpLayout->SetAnimationEnable(mAnimInfoIn, false);
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupOut, true);
}

// Empties every text of both windows and gives the values of the second one their own colour.
void CArtsInfo::ClearTexts() {
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para00", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para01_00", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para01_01", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para03", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para04", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para05", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para06", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para07", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para08", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para09", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para10", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para11", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value03_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value05_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value06_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value08_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value09_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value10_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value11_02", "", nullptr);

    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_tit", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para00", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para01_00", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para01_01", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para03", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para04", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para05", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para06", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para07", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para08", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para09", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para10", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para11", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value02_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value03_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value04_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value05_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value06_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value07_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value08_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value09_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value10_02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value11_02", "", nullptr);

    PaneSetTevColorsByName(mpNextLayout, "txt_value02_02", &sArtsNextValueBlack, &sArtsNextValueWhite);
    PaneSetTevColorsByName(mpNextLayout, "txt_value03_02", &sArtsNextValueBlack, &sArtsNextValueWhite);
    PaneSetTevColorsByName(mpNextLayout, "txt_value04_02", &sArtsNextValueBlack, &sArtsNextValueWhite);
    PaneSetTevColorsByName(mpNextLayout, "txt_value05_02", &sArtsNextValueBlack, &sArtsNextValueWhite);
    PaneSetTevColorsByName(mpNextLayout, "txt_value06_02", &sArtsNextValueBlack, &sArtsNextValueWhite);
    PaneSetTevColorsByName(mpNextLayout, "txt_value07_02", &sArtsNextValueBlack, &sArtsNextValueWhite);
    PaneSetTevColorsByName(mpNextLayout, "txt_value08_02", &sArtsNextValueBlack, &sArtsNextValueWhite);
    PaneSetTevColorsByName(mpNextLayout, "txt_value09_02", &sArtsNextValueBlack, &sArtsNextValueWhite);
    PaneSetTevColorsByName(mpNextLayout, "txt_value10_02", &sArtsNextValueBlack, &sArtsNextValueWhite);
    PaneSetTevColorsByName(mpNextLayout, "txt_value11_02", &sArtsNextValueBlack, &sArtsNextValueWhite);
}

// Shows the art: name with level, AP, text and the rows of its up to ten tags.
void CArtsInfo::ShowArt() {
    char* apText = BdatGetStrByTableKey("MNU_battle", "name", 0x18);
    char buf[32];
    sprintf(buf, "%d%s", mNeedAp, apText);
    LayoutSetTextBoxText(mpLayout, "txt_ap", buf, nullptr);

    char* name = BdatGetStrByTableKey("pc_arts", "name", mArtsId);
    char* level = nullptr;
    if (mLevel != 0) {
        level = BdatGetStrByTableKey("MNU_battle", "name", mLevel + 0x1e);
    }
    sprintf(buf, "%s%s", name, level);
    LayoutSetTextBoxText(mpLayout, "txt_tit", buf, nullptr);

    char* nextLevel = nullptr;
    if (mLevel < 0xA) {
        if (mLevel != 0) {
            nextLevel = BdatGetStrByTableKey("MNU_battle", "name", mLevel + 0x1f);
        }
        sprintf(buf, "%s%s", name, nextLevel);
        LayoutSetTextBoxText(mpNextLayout, "txt_tit", buf, nullptr);
    }

    char* text = BdatGetStrDirect(mArtsBdat, "msg", mArtsId);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para00", text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para00", text, nullptr);
    }

    u8 trgA = BdatGetU8Direct(mArtsBdat, "trgA", mArtsId);
    u8 trgB = BdatGetU8Direct(mArtsBdat, "trgB", mArtsId);
    u8 trgC = BdatGetU8Direct(mArtsBdat, "trgC", mArtsId);
    char* tagTextA = nullptr;
    char* tagTextB = nullptr;
    char* tagTextC = nullptr;
    if (trgA != 0) tagTextA = BdatGetStrDirect(mTagBdat, "tagStr", trgA);
    if (trgB != 0) tagTextB = BdatGetStrDirect(mTagBdat, "tagStr", trgB);
    if (trgC != 0) tagTextC = BdatGetStrDirect(mTagBdat, "tagStr", trgC);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para01_00", tagTextA, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para01_00", tagTextA, nullptr);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para02", tagTextB, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para02", tagTextB, nullptr);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para03", tagTextC, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para03", tagTextC, nullptr);
    }

    u8 n = 2;
    for (u8 i = 1; i <= 10; i++) {
        sprintf(buf, "tag%d", i);
        u8 tag = BdatGetU8Direct(mArtsBdat, buf, mArtsId);
        if (tag != 0) {
            ShowTag(tag, n++);
        }
    }
}

// Puts the cursor on its button.
void CArtsInfo::UpdateCursor() {
    if (mCursorIndex < 0) return;

    char buf[0x20];
    sprintf(buf, "txt_slct%02d", mCursorIndex + 1);
    nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane1, pane2, mpLayout->GetRootPane());
    mCursor.setRootPaneTranslate(&pos);
}

// The strength of the character.
int CArtsInfo::GetStr() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    cf::CActorStats* st = obj->mParam.getCurrentStats();
    return st->str;
}

// The ether of the character.
int CArtsInfo::GetEther() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    cf::CActorStats* st = obj->mParam.getCurrentStats();
    return st->eth;
}

// The maximum HP of the character.
int CArtsInfo::GetMaxHp() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    cf::CActorStats* st = obj->mParam.getCurrentStats();
    return st->maxHp;
}

// Sum of a gem skill over the weapon and the five pieces of armour, at most the limit of the skill.
int CArtsInfo::GetGemSkillValue(int skillId) {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    s16 ids[6] = {
        obj->equip.items[cf::CtrlObjectParamEquipStats::SLOT_WEAPON], obj->equip.items[cf::CtrlObjectParamEquipStats::SLOT_HEAD],
        obj->equip.items[cf::CtrlObjectParamEquipStats::SLOT_BODY], obj->equip.items[cf::CtrlObjectParamEquipStats::SLOT_ARM],
        obj->equip.items[cf::CtrlObjectParamEquipStats::SLOT_WAIST], obj->equip.items[cf::CtrlObjectParamEquipStats::SLOT_LEGG]
    };
    u8 kinds[6] = {ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG};
    int result = 0;

    for (u8 i = 0; i < 6; i++) {
        if (ids[i] == -1) continue;
        CItemData* equipment = CItemBlock::getKindItem(kinds[i], ids[i]);
        if (equipment == nullptr) continue;
        if (equipment->mBits == 0) continue;
        // The item implementation is asked for again before every call.
        u8 count = equipment->getImpl()->getSlotNum(equipment);
        for (u8 j = 0; j < count; j++) {
            s16 id = equipment->getImpl()->getSlotGemId(equipment, j);
            if (id != -1) {
                CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, id);
                if (gem != nullptr && gem->mBits != 0) {
                    if ((u32)skillId == gem->getImpl()->getSkillId(gem)) {
                        result += gem->getImpl()->getSkillValue(gem);
                    }
                }
            } else {
                CItemRec* gem = equipment->getImpl()->getSlotGem(equipment, j);
                if (gem != nullptr) {
                    if ((u32)skillId == gem->mSlot.mId) {
                        result += (s16)gem->mWord.mValue;
                    }
                }
            }
        }
    }
    u16 limit = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", skillId);
    if (limit < result) result = limit;
    return result;
}

int CArtsInfo::GetSkill5C() {
    cf::CActorParamSkillTable* obj = &cf::CtrlObjectParamWork::getCharEntry(mCharId)->mSkillTable;
    if (obj->TestBit(cf::SKILL_CAST_FASTER) != 0) {
        return obj->SumValues(cf::SKILL_CAST_FASTER);
    }
    return 0;
}

u32 CArtsInfo::GetSkill2D() {
    cf::CActorParamSkillTable* obj = &cf::CtrlObjectParamWork::getCharEntry(mCharId)->mSkillTable;
    if (obj->TestBit(cf::SKILL_WEAPON_DAMAGE_UP) != 0) {
        return obj->SumValues(cf::SKILL_WEAPON_DAMAGE_UP);
    }
    return 0;
}

// rate1 of an art (this one when artsId is 0) at the given level.
int CArtsInfo::GetRateLow(u8 level, u8 artsId) {
    u16 rate = BdatGetU16ByTableKey("pc_arts", "rate1", (artsId != 0) ? artsId : mArtsId);
    u8 grow = BdatGetU8ByTableKey("pc_arts", "grow_powl", (artsId != 0) ? artsId : mArtsId);
    return rate + grow * (level - 1);
}

// rate2 of an art (this one when artsId is 0) at the given level.
int CArtsInfo::GetRateHigh(u8 level, u8 artsId) {
    u16 rate = BdatGetU16ByTableKey("pc_arts", "rate2", (artsId != 0) ? artsId : mArtsId);
    u8 grow = BdatGetU8ByTableKey("pc_arts", "grow_powh", (artsId != 0) ? artsId : mArtsId);
    return rate + grow * (level - 1);
}

// Lowest weapon damage with GEM_SKILL_DAMAGE_LOW and SKILL_WEAPON_DAMAGE_UP. A weapon with WEAPON_GROWS grows with the
// character's level, up to 999.
int CArtsInfo::CalcWeaponDmgLow() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    s16 weapon = obj->equip.items[cf::CtrlObjectParamEquipStats::SLOT_WEAPON];
    if (weapon != -1) {
        CItemData* data = CItemBlock::getKindItem(ITEM_KIND_WEAPON, weapon);
        if (data != nullptr) {
            if (data->mBits != 0) {
                u16 id = BdatGetItemId(data->mWord.mId);
                u16 damage = BdatGetU16Direct(::cf::CfBdat::spItmWpnListFileData, "dmg_low", id);
                u8 flag = BdatGetU8Direct(::cf::CfBdat::spItmWpnListFileData, "flag", id);
                if ((flag & cf::CtrlObjectParamItemStats::WEAPON_GROWS) != 0) {
                    damage = 1.4f * (damage * (u16)obj->getTableLevel());
                    if (damage >= 999) damage = 999;
                }
                return (int)(0.01f * (damage * (GetGemSkillValue(GEM_SKILL_DAMAGE_LOW) + (int)GetSkill2D() + 100))) & 0xffff;
            }
        }
    }
    return 0;
}

// Highest weapon damage, with GEM_SKILL_DAMAGE_HIGH instead.
int CArtsInfo::CalcWeaponDmgHigh() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    s16 weapon = obj->equip.items[cf::CtrlObjectParamEquipStats::SLOT_WEAPON];
    if (weapon != -1) {
        CItemData* data = CItemBlock::getKindItem(ITEM_KIND_WEAPON, weapon);
        if (data != nullptr) {
            if (data->mBits != 0) {
                u16 id = BdatGetItemId(data->mWord.mId);
                u16 damage = BdatGetU16Direct(::cf::CfBdat::spItmWpnListFileData, "dmg_hi", id);
                u8 flag = BdatGetU8Direct(::cf::CfBdat::spItmWpnListFileData, "flag", id);
                if ((flag & cf::CtrlObjectParamItemStats::WEAPON_GROWS) != 0) {
                    damage = 1.5f * (damage * (u16)obj->getTableLevel());
                    if (damage >= 999) damage = 999;
                }
                return (int)(0.01f * (damage * (GetGemSkillValue(GEM_SKILL_DAMAGE_HIGH) + (int)GetSkill2D() + 100))) & 0xffff;
            }
        }
    }
    return 0;
}

// The text that stands before the value of a tag, if it has one.
char* CArtsInfo::GetTagPrefix(u32 tag) {
    char* result = nullptr;
    u8 textRow = BdatGetU8Direct(mTagBdat, "tagFS", tag);
    if (textRow != 0) {
        result = BdatGetStrByTableKey("MNU_battle", "name", textRow);
    }
    return result;
}

// The text that stands behind the value of a tag, if it has one.
char* CArtsInfo::GetTagSuffix(u32 tag) {
    char* result = nullptr;
    u8 textRow = BdatGetU8Direct(mTagBdat, "tagBS", tag);
    if (textRow != 0) {
        result = BdatGetStrByTableKey("MNU_battle", "name", textRow);
    }
    return result;
}

// Shows one tag of the art, on the second window as well while the art can still rise. Column tagCALC selects how the
// value is worked out; FmtRowStrDamage also serves 0x29-0x2B with the arts that follow. The rows are named after the
// column or stat they show (guesses); a row with a number does the same as another one or shows a constant.
void CArtsInfo::ShowTag(u8 tag, u8 row) {
    char* s = BdatGetStrDirect(mTagBdat, "tagStr", tag);
    char buf[32];
    sprintf(buf, "txt_para%02d", row + 2);
    LayoutSetTextBoxFmtValue(mpLayout, buf, s, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxFmtValue(mpNextLayout, buf, s, nullptr);
    }
    switch (BdatGetU8Direct(mTagBdat, "tagCALC", tag)) {
    case 0x01: FmtRowCast(tag, row); break;
    case 0x02: FmtRowRecast(tag, row); break;
    case 0x03: FmtRowTp(tag, row); break;
    case 0x04: FmtRowStTime(tag, row); break;
    case 0x05: FmtRowStrDamage(tag, row, 0); break;
    case 0x06: FmtRowEthDamage(tag, row); break;
    case 0x07: FmtRowStrDamageOverTime(tag, row); break;
    case 0x08: FmtRowEthDamageOverTime(tag, row); break;
    case 0x09: FmtRow09(tag, row); break;
    case 0x0A: FmtRowEthRates(tag, row); break;
    case 0x0B: FmtRowMaxHpStVal(tag, row); break;
    case 0x0C: FmtRowMaxHpRates(tag, row); break;
    case 0x0D: FmtRowRates(tag, row); break;
    case 0x0E: FmtRow0E(tag, row); break;
    case 0x0F: FmtRow0F(tag, row); break;
    case 0x10: FmtRowStValTimes10(tag, row); break;
    case 0x11: FmtRowStValTenths(tag, row); break;
    case 0x12: FmtRow12(tag, row); break;
    case 0x13: FmtRowStVal2PlusHalfLevel(tag, row); break;
    case 0x14: FmtRow14(tag, row); break;
    case 0x15: FmtRow15(tag, row); break;
    case 0x16: FmtRowEthTimes2(tag, row); break;
    case 0x17: FmtRow17(tag, row); break;
    case 0x18: FmtRowSpVal1Tenths(tag, row); break;
    case 0x19: FmtRow19(tag, row); break;
    case 0x1A: FmtRow1A(tag, row); break;
    case 0x1B: FmtRow1B(tag, row); break;
    case 0x1C: FmtRow1C(tag, row); break;
    case 0x1D: FmtRow1D(tag, row); break;
    case 0x1E: FmtRow1E(tag, row); break;
    case 0x1F: FmtRow1F(tag, row); break;
    case 0x20: FmtRow20(tag, row); break;
    case 0x21: FmtRow21(tag, row); break;
    case 0x22: FmtRowOnePlusStVal(tag, row); break;
    case 0x23: FmtRowStVal2(tag, row); break;
    case 0x24: FmtRow24(tag, row); break;
    case 0x25: FmtRowLevel(tag, row); break;
    case 0x26: FmtRow26(tag, row); break;
    case 0x27: FmtRowStValFrom5(tag, row); break;
    case 0x28: FmtRowSpVal1Decimal(tag, row); break;
    case 0x29: FmtRowStrDamage(tag, row, mArtsId + 1); break;
    case 0x2A: FmtRowStrDamage(tag, row, mArtsId + 2); break;
    case 0x2B: FmtRowStrDamage(tag, row, mArtsId + 3); break;
    case 0x2C: FmtRowSpVal2(tag, row); break;
    default: break;
    }
}

// Cast time, shortened by the gem skill 0x2D and SKILL_CAST_FASTER.
void CArtsInfo::FmtRowCast(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    u8 cast = BdatGetU8ByTableKey("pc_arts", "cast", mArtsId);
    float baseTime = cast;
    if (cast != 0) {
        baseTime *= 0.1f;
    }
    float time = baseTime - 0.01f * (baseTime * GetGemSkillValue(0x2d));
    time -= 0.01f * (baseTime * GetSkill5C());
    char text[32];
    sprintf(text, "%s%.1f%s", prefix, time, suffix);
    SjisDotToCommaEU(text);
    DotToCommaIT(tag, text);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// Recast time, which falls with the level.
void CArtsInfo::FmtRowRecast(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    cf::CtrlObjectParamWork::getCharEntry(mCharId)->getWeaponType();
    BdatGetU8ByTableKey("pc_arts", "idx", mArtsId);
    u8 recast = BdatGetU8ByTableKey("pc_arts", "recast", mArtsId);
    u8 growth = BdatGetU8ByTableKey("pc_arts", "glow_recast", mArtsId);
    float baseTime = recast;
    float growthRate = growth;
    float cur = baseTime - 0.01f * ((mLevel - 1) * (baseTime * growthRate));
    char text[32];
    sprintf(text, "%s%.1f%s", prefix, cur, suffix);
    SjisDotToCommaEU(text);
    DotToCommaIT(tag, text);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        float nxt = baseTime - 0.01f * ((float)(int)mLevel * (baseTime * growthRate));
        char nextText[32];
        sprintf(nextText, "%s%.1f%s", prefix, nxt, suffix);
        SjisDotToCommaEU(nextText);
        DotToCommaIT(tag, nextText);
        LayoutSetTextBoxText(mpNextLayout, paneName, nextText, nullptr);
        if (baseTime != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// Column tp, the change of the talent gauge, without its sign.
void CArtsInfo::FmtRowTp(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    s8 tp = BdatGetS8ByTableKey("pc_arts", "tp", mArtsId);
    char text[32];
    sprintf(text, "%s%d%s", prefix, (s8)abs(tp), suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// Column st_time, the duration of the effect; three arts have a fixed one.
void CArtsInfo::FmtRowStTime(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    float baseTime = BdatGetU16ByTableKey("pc_arts", "st_time", mArtsId);
    float growTime = BdatGetU8ByTableKey("pc_arts", "grow_st_time", mArtsId);
    if (baseTime) {
        baseTime *= 0.1f;
    }
    switch (mArtsId) {
    case 0x68:
        baseTime = 20.0f;
        break;
    case 0x69:
        baseTime = 10.0f;
        break;
    case 0x70:
        baseTime = 30.0f;
        break;
    default:
        break;
    }
    if (growTime) {
        growTime *= 0.1f;
    }
    float cur = baseTime + growTime * (mLevel - 1);
    char text[32];
    sprintf(text, "%s%.1f%s", prefix, cur, suffix);
    SjisDotToCommaEU(text);
    DotToCommaIT(tag, text);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        float nxt = baseTime + growTime * (float)(int)mLevel;
        sprintf(text, "%s%.1f%s", prefix, nxt, suffix);
        SjisDotToCommaEU(text);
        DotToCommaIT(tag, text);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (cur != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// Damage range with the strength; artsId is the art that gives the rates, 0 this one.
void CArtsInfo::FmtRowStrDamage(u8 tag, int row, u8 artsId) {
    int line;
    int nextDamageLow;
    int nextDamageHigh;
    GetTagPrefix(tag);
    GetTagSuffix(tag);
    int stat = GetStr();
    int rateLow = GetRateLow(mLevel, artsId);
    int rateHigh = GetRateHigh(mLevel, artsId);
    int weaponLow = CalcWeaponDmgLow();
    int weaponHigh = CalcWeaponDmgHigh();
    if (weaponLow > weaponHigh) weaponLow = weaponHigh;
    int damageLow = RoundHalfAway0(0.01f * (rateLow * (weaponLow + stat)));
    int damageHigh = RoundHalfAway0(0.01f * (rateHigh * (weaponHigh + stat)));
    char* separator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
    char text[32];
    sprintf(text, "%d%s%d", damageLow, separator, damageHigh);
    line = row + 2;
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", line);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        int nextRateLow = GetRateLow(mLevel + 1, artsId);
        int nextRateHigh = GetRateHigh(mLevel + 1, artsId);
        nextDamageLow = RoundHalfAway0(0.01f * (nextRateLow * (weaponLow + stat)));
        nextDamageHigh = RoundHalfAway0(0.01f * (nextRateHigh * (weaponHigh + stat)));
        char* nextSeparator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
        sprintf(text, "%d%s%d", nextDamageLow, nextSeparator, nextDamageHigh);
        sprintf(paneName, "txt_value%02d_02", line);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
    }
}

// Damage range with the ether.
void CArtsInfo::FmtRowEthDamage(u8 tag, int row) {
    int line;
    GetTagPrefix(tag);
    GetTagSuffix(tag);
    int stat = GetEther();
    int rateLow = GetRateLow(mLevel, 0);
    int rateHigh = GetRateHigh(mLevel, 0);
    int weaponLow = CalcWeaponDmgLow();
    int weaponHigh = CalcWeaponDmgHigh();
    if (weaponLow > weaponHigh) weaponLow = weaponHigh;
    int damageLow = RoundHalfAway0(0.01f * (rateLow * (weaponLow + stat)));
    int damageHigh = RoundHalfAway0(0.01f * (rateHigh * (weaponHigh + stat)));
    char* separator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
    char text[32];
    sprintf(text, "%d%s%d", damageLow, separator, damageHigh);
    line = row + 2;
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", line);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        int nextRateLow = GetRateLow(mLevel + 1, 0);
        int nextRateHigh = GetRateHigh(mLevel + 1, 0);
        damageLow = RoundHalfAway0(0.01f * (nextRateLow * (weaponLow + stat)));
        damageHigh = RoundHalfAway0(0.01f * (nextRateHigh * (weaponHigh + stat)));
        char* nextSeparator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
        sprintf(text, "%d%s%d", damageLow, nextSeparator, damageHigh);
        sprintf(paneName, "txt_value%02d_02", line);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
    }
}

// Damage range of a lasting effect with the strength, with the gem skill 0x49.
void CArtsInfo::FmtRowStrDamageOverTime(u8 tag, int row) {
    GetTagPrefix(tag);
    GetTagSuffix(tag);
    int stat = GetStr();
    int rateLow = GetRateLow(mLevel, 0);
    int rateHigh = GetRateHigh(mLevel, 0);
    int weaponLow = CalcWeaponDmgLow();
    int weaponHigh = CalcWeaponDmgHigh();
    if (weaponLow > weaponHigh) weaponLow = weaponHigh;
    int attackLow = weaponLow + stat;
    int damageLow = RoundHalfAway0(0.01f * (rateLow * attackLow));
    int attackHigh = weaponHigh + stat;
    int damageHigh = RoundHalfAway0(0.01f * (rateHigh * attackHigh));
    u8 effectRate = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    BdatGetU16ByTableKey("pc_arts", "st_time", mArtsId);
    BdatGetU16ByTableKey("pc_arts", "st_itv", mArtsId);
    damageLow = RoundHalfAway0(0.01f * (damageLow * effectRate));
    int gemBonus = GetGemSkillValue(0x49);
    int tickLow = damageLow + RoundHalfAway0(0.01f * (damageLow * gemBonus));
    damageHigh = RoundHalfAway0(0.01f * (damageHigh * effectRate));
    gemBonus = GetGemSkillValue(0x49);
    int tickHigh = damageHigh + RoundHalfAway0(0.01f * (damageHigh * gemBonus));
    char* separator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
    char text[32];
    sprintf(text, "%d%s%d", tickLow, separator, tickHigh);
    int line = row + 2;
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", line);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        int nextRateLow = GetRateLow(mLevel + 1, 0);
        int nextRateHigh = GetRateHigh(mLevel + 1, 0);
        int nextDamageLow = RoundHalfAway0(0.01f * (nextRateLow * attackLow));
        int nextDamageHigh = RoundHalfAway0(0.01f * (nextRateHigh * attackHigh));
        nextDamageLow = RoundHalfAway0(0.01f * (nextDamageLow * effectRate));
        gemBonus = GetGemSkillValue(0x49);
        int nextTickLow = nextDamageLow + RoundHalfAway0(0.01f * (nextDamageLow * gemBonus));
        nextDamageHigh = RoundHalfAway0(0.01f * (nextDamageHigh * effectRate));
        gemBonus = GetGemSkillValue(0x49);
        int nextTickHigh = nextDamageHigh + RoundHalfAway0(0.01f * (nextDamageHigh * gemBonus));
        char* nextSeparator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
        sprintf(text, "%d%s%d", nextTickLow, nextSeparator, nextTickHigh);
        sprintf(paneName, "txt_value%02d_02", line);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
    }
}

// Damage range of a lasting effect with the ether, with the gem skill of the effect.
void CArtsInfo::FmtRowEthDamageOverTime(u8 tag, int row) {
    int line;
    int nextDamageHigh;
    GetTagPrefix(tag);
    GetTagSuffix(tag);
    int stat = GetEther();
    int rateLow = GetRateLow(mLevel, 0);
    int rateHigh = GetRateHigh(mLevel, 0);
    int weaponLow = CalcWeaponDmgLow();
    int weaponHigh = CalcWeaponDmgHigh();
    if (weaponLow > weaponHigh) weaponLow = weaponHigh;
    int damageLow = RoundHalfAway0(0.01f * (rateLow * (weaponLow + stat)));
    int hitHigh = RoundHalfAway0(0.01f * (rateHigh * (weaponHigh + stat)));
    u8 effectRate = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    switch (mArtsId) {
    case 0x68:
        effectRate = 0x28;
        break;
    case 0x69:
        effectRate = 0x3c;
        break;
    case 0x70:
        effectRate = 0x64;
        break;
    }
    damageLow = RoundHalfAway0(0.01f * (damageLow * effectRate));
    int damageHigh = RoundHalfAway0(0.01f * (hitHigh * effectRate));
    u16 statusType = BdatGetU16ByTableKey("pc_arts", "st_type", mArtsId);
    if (statusType == cf::BATTLE_STATUS_DOT_A) {
        damageLow += RoundHalfAway0(0.01f * (damageLow * GetGemSkillValue(0x49)));
        damageHigh += RoundHalfAway0(0.01f * (damageHigh * GetGemSkillValue(0x49)));
    } else if (statusType == cf::BATTLE_STATUS_DOT_B) {
        damageLow += RoundHalfAway0(0.01f * (damageLow * GetGemSkillValue(0x9)));
        damageHigh += RoundHalfAway0(0.01f * (damageHigh * GetGemSkillValue(0x9)));
    } else if (statusType == cf::BATTLE_STATUS_DOT_C) {
        damageLow += RoundHalfAway0(0.01f * (damageLow * GetGemSkillValue(0x3a)));
        damageHigh += RoundHalfAway0(0.01f * (damageHigh * GetGemSkillValue(0x3a)));
    } else if (statusType == cf::BATTLE_STATUS_DOT_D) {
        damageLow += RoundHalfAway0(0.01f * (damageLow * GetGemSkillValue(0x5c)));
        damageHigh += RoundHalfAway0(0.01f * (damageHigh * GetGemSkillValue(0x5c)));
    }
    char* separator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
    char text[32];
    sprintf(text, "%d%s%d", damageLow, separator, damageHigh);
    line = row + 2;
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", line);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        int nextRateLow = GetRateLow(mLevel + 1, 0);
        int nextRateHigh = GetRateHigh(mLevel + 1, 0);
        damageLow = RoundHalfAway0(0.01f * (nextRateLow * (weaponLow + stat)));
        int nextHitHigh = RoundHalfAway0(0.01f * (nextRateHigh * (weaponHigh + stat)));
        damageLow = RoundHalfAway0(0.01f * (damageLow * effectRate));
        nextDamageHigh = RoundHalfAway0(0.01f * (nextHitHigh * effectRate));
        statusType = BdatGetU16ByTableKey("pc_arts", "st_type", mArtsId);
        if (statusType == cf::BATTLE_STATUS_DOT_A) {
            damageLow += RoundHalfAway0(0.01f * (damageLow * GetGemSkillValue(0x49)));
            nextDamageHigh += RoundHalfAway0(0.01f * (nextDamageHigh * GetGemSkillValue(0x49)));
        } else if (statusType == cf::BATTLE_STATUS_DOT_B) {
            damageLow += RoundHalfAway0(0.01f * (damageLow * GetGemSkillValue(0x9)));
            nextDamageHigh += RoundHalfAway0(0.01f * (nextDamageHigh * GetGemSkillValue(0x9)));
        } else if (statusType == cf::BATTLE_STATUS_DOT_C) {
            damageLow += RoundHalfAway0(0.01f * (damageLow * GetGemSkillValue(0x3a)));
            nextDamageHigh += RoundHalfAway0(0.01f * (nextDamageHigh * GetGemSkillValue(0x3a)));
        } else if (statusType == cf::BATTLE_STATUS_DOT_D) {
            damageLow += RoundHalfAway0(0.01f * (damageLow * GetGemSkillValue(0x5c)));
            nextDamageHigh += RoundHalfAway0(0.01f * (nextDamageHigh * GetGemSkillValue(0x5c)));
        }
        char* nextSeparator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
        sprintf(text, "%d%s%d", damageLow, nextSeparator, nextDamageHigh);
        sprintf(paneName, "txt_value%02d_02", line);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
    }
}

// Effect value, which grows with the level.
void CArtsInfo::FmtRow09(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    u8 baseValue = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 growth = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = baseValue + growth * (mLevel - 1);
    char text[32];
    sprintf(text, "%s%d%s", prefix, cur, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        u32 nxt = baseValue + growth * mLevel;
        sprintf(text, "%s%d%s", prefix, nxt, suffix);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (cur != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// The ether times the two rates.
void CArtsInfo::FmtRowEthRates(u8 tag, int row) {
    int line;
    GetTagPrefix(tag);
    GetTagSuffix(tag);
    int stat = GetEther();
    int rateLow = GetRateLow(mLevel, 0);
    int rateHigh = GetRateHigh(mLevel, 0);
    int valueLow = RoundHalfAway0(0.01f * (rateLow * stat));
    int valueHigh = RoundHalfAway0(0.01f * (rateHigh * stat));
    char* separator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
    char text[32];
    sprintf(text, "%d%s%d", valueLow, separator, valueHigh);
    line = row + 2;
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", line);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        int nextRateLow = GetRateLow(mLevel + 1, 0);
        int nextRateHigh = GetRateHigh(mLevel + 1, 0);
        int nextValueLow = RoundHalfAway0(0.01f * (nextRateLow * stat));
        int nextValueHigh = RoundHalfAway0(0.01f * (nextRateHigh * stat));
        char* nextSeparator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
        sprintf(text, "%d%s%d", nextValueLow, nextSeparator, nextValueHigh);
        sprintf(paneName, "txt_value%02d_02", line);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
    }
}

// Effect value as a share of the maximum HP.
void CArtsInfo::FmtRowMaxHpStVal(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    int maxHp = GetMaxHp();
    u8 baseRate = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 growth = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    int hpUnits = 0.01f * (maxHp * 100);
    int value = 0.01f * (hpUnits * (baseRate + growth * (mLevel - 1)));
    char text[32];
    sprintf(text, "%s%d%s", prefix, value, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        baseRate = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
        growth = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
        int nextValue = 0.01f * (hpUnits * (baseRate + growth * mLevel));
        sprintf(text, "%s%d%s", prefix, nextValue, suffix);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (value != nextValue) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// The maximum HP times the two rates.
void CArtsInfo::FmtRowMaxHpRates(u8 tag, int row) {
    int line;

    // The two texts are fetched and not used.
    GetTagPrefix(tag);
    GetTagSuffix(tag);
    int maxHp = GetMaxHp();
    int rateLow = GetRateLow(mLevel, 0);
    int rateHigh = GetRateHigh(mLevel, 0);
    int hpUnits = RoundHalfAway0(0.01f * (maxHp * 100));
    int valueLow = RoundHalfAway0(0.01f * (hpUnits * rateLow));
    int valueHigh = RoundHalfAway0(0.01f * (hpUnits * rateHigh));
    char* separator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
    char text[32];
    sprintf(text, "%d%s%d", valueLow, separator, valueHigh);
    line = row + 2;
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", line);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        int nextRateLow = GetRateLow(mLevel + 1, 0);
        int nextRateHigh = GetRateHigh(mLevel + 1, 0);
        int nextValueLow = RoundHalfAway0(0.01f * (hpUnits * nextRateLow));
        int nextValueHigh = RoundHalfAway0(0.01f * (hpUnits * nextRateHigh));
        char* nextSeparator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
        sprintf(text, "%d%s%d", nextValueLow, nextSeparator, nextValueHigh);
        sprintf(paneName, "txt_value%02d_02", line);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
    }
}

// The two rates themselves.
void CArtsInfo::FmtRowRates(u8 tag, int row) {
    int line;
    u32 nextRateLow;
    u32 nextRateHigh;
    GetTagPrefix(tag);
    GetTagSuffix(tag);
    u32 rateLow = GetRateLow(mLevel, 0);
    u32 rateHigh = GetRateHigh(mLevel, 0);
    char* separator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
    char text[32];
    sprintf(text, "%d%s%d", rateLow, separator, rateHigh);
    line = row + 2;
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", line);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        nextRateLow = GetRateLow(mLevel + 1, 0);
        nextRateHigh = GetRateHigh(mLevel + 1, 0);
        char* nextSeparator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
        sprintf(text, "%d%s%d", nextRateLow, nextSeparator, nextRateHigh);
        sprintf(paneName, "txt_value%02d_02", line);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
    }
}

// The same as FmtRow09.
void CArtsInfo::FmtRow0E(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    u8 baseValue = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 growth = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = baseValue + growth * (mLevel - 1);
    char text[32];
    sprintf(text, "%s%d%s", prefix, cur, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        u32 nxt = baseValue + growth * mLevel;
        sprintf(text, "%s%d%s", prefix, nxt, suffix);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (cur != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// The same as FmtRow09.
void CArtsInfo::FmtRow0F(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    u8 baseValue = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 growth = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = baseValue + growth * (mLevel - 1);
    char text[32];
    sprintf(text, "%s%d%s", prefix, cur, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        u32 nxt = baseValue + growth * mLevel;
        sprintf(text, "%s%d%s", prefix, nxt, suffix);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (cur != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// Effect value times ten.
void CArtsInfo::FmtRowStValTimes10(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    u8 baseValue = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 growth = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = (baseValue + growth * (mLevel - 1)) * 10;
    char text[32];
    sprintf(text, "%s%d%s", prefix, cur, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        u32 nxt = (baseValue + growth * mLevel) * 10;
        sprintf(text, "%s%d%s", prefix, nxt, suffix);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (cur != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// Effect value in tenths.
void CArtsInfo::FmtRowStValTenths(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    float growth;
    float baseValue = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    growth = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    if (baseValue) {
        baseValue *= 0.1f;
    }
    float cur = baseValue + 0.1f * (growth * (mLevel - 1));
    char text[32];
    sprintf(text, "%s%.1f%s", prefix, cur, suffix);
    SjisDotToCommaEU(text);
    DotToCommaIT(tag, text);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        float nxt = baseValue + 0.1f * (growth * (float)(int)mLevel);
        sprintf(text, "%s%.1f%s", prefix, nxt, suffix);
        SjisDotToCommaEU(text);
        DotToCommaIT(tag, text);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (cur != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

void CArtsInfo::FmtRow12(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    u8 value = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    char text[32];
    sprintf(text, "%s%d%s", prefix, value, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// Second effect value plus half the level.
void CArtsInfo::FmtRowStVal2PlusHalfLevel(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    u8 value = BdatGetU8ByTableKey("pc_arts", "st_val2", mArtsId);
    u32 cur = 0.5f * mLevel + value;
    char text[32];
    sprintf(text, "%s%d%s", prefix, cur, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        u32 nxt = 0.5f * (mLevel + 1) + value;
        sprintf(text, "%s%d%s", prefix, nxt, suffix);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (cur != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// First special value.
void CArtsInfo::FmtRow14(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    s16 value = BdatGetS16ByTableKey("pc_arts", "sp_val1", mArtsId);
    char text[32];
    sprintf(text, "%s%d%s", prefix, value, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// The same as FmtRow14.
void CArtsInfo::FmtRow15(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    s16 value = BdatGetS16ByTableKey("pc_arts", "sp_val1", mArtsId);
    char text[32];
    sprintf(text, "%s%d%s", prefix, value, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// Twice the ether.
void CArtsInfo::FmtRowEthTimes2(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    int ether = GetEther();
    char text[32];
    sprintf(text, "%s%d%s", prefix, ether * 2, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// The same as FmtRow12.
void CArtsInfo::FmtRow17(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    u8 value = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    char text[32];
    sprintf(text, "%s%d%s", prefix, value, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// First special value in tenths.
void CArtsInfo::FmtRowSpVal1Tenths(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    s16 value = BdatGetS16ByTableKey("pc_arts", "sp_val1", mArtsId);
    float shown = value;
    if (value != 0) {
        shown *= 0.1f;
    }
    char text[32];
    sprintf(text, "%s%.1f%s", prefix, shown, suffix);
    SjisDotToCommaEU(text);
    DotToCommaIT(tag, text);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

void CArtsInfo::FmtRow19(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char text[32];
    sprintf(text, "%s%d%s", prefix, 5, GetTagSuffix(tag));
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// The fixed value 5.0.
void CArtsInfo::FmtRow1A(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    char text[32];
    sprintf(text, "%s%.1f%s", prefix, 5.0, suffix);
    SjisDotToCommaEU(text);
    DotToCommaIT(tag, text);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

void CArtsInfo::FmtRow1B(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    char text[32];
    sprintf(text, "%s%d%s", prefix, 25, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

void CArtsInfo::FmtRow1C(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    char text[32];
    sprintf(text, "%s%d%s", prefix, 25, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

void CArtsInfo::FmtRow1D(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    char text[32];
    sprintf(text, "%s%d%s", prefix, 50, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

void CArtsInfo::FmtRow1E(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    char text[32];
    sprintf(text, "%s%d%s", prefix, 100, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

void CArtsInfo::FmtRow1F(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    char text[32];
    sprintf(text, "%s%.2f%s", prefix, 1.25, suffix);
    SjisDotToCommaEU(text);
    DotToCommaIT(tag, text);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

void CArtsInfo::FmtRow20(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    char text[32];
    sprintf(text, "%s%d%s", prefix, 50, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

void CArtsInfo::FmtRow21(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    char text[32];
    sprintf(text, "%s%d%s", prefix, 2, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// One plus the effect value in tenths, which grows by one a level.
void CArtsInfo::FmtRowOnePlusStVal(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    float baseValue = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    float growth = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    float cur = 1.0f + (0.1f * baseValue + growth * (mLevel - 1));
    char text[32];
    sprintf(text, "%s%.1f%s", prefix, cur, suffix);
    SjisDotToCommaEU(text);
    DotToCommaIT(tag, text);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        float nxt = 1.0f + (0.1f * baseValue + growth * (float)(int)mLevel);
        sprintf(text, "%s%.1f%s", prefix, nxt, suffix);
        SjisDotToCommaEU(text);
        DotToCommaIT(tag, text);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (cur != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// Second effect value.
void CArtsInfo::FmtRowStVal2(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    u8 value = BdatGetU8ByTableKey("pc_arts", "st_val2", mArtsId);
    char text[32];
    sprintf(text, "%s%d%s", prefix, value, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// The same as FmtRow09.
void CArtsInfo::FmtRow24(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    u8 baseValue = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 growth = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = baseValue + growth * (mLevel - 1);
    char text[32];
    sprintf(text, "%s%d%s", prefix, cur, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        u32 nxt = baseValue + growth * mLevel;
        sprintf(text, "%s%d%s", prefix, nxt, suffix);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (cur != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// The level of the art. Two effect values are fetched and not used.
void CArtsInfo::FmtRowLevel(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 level = mLevel;
    char text[32];
    sprintf(text, "%s%d%s", prefix, level, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        u32 nxt = mLevel + 1;
        sprintf(text, "%s%d%s", prefix, nxt, suffix);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (level != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// The fixed value 1.5; a float variable, not a constant in the call.
void CArtsInfo::FmtRow26(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    float rate = 1.5f;
    char text[32];
    sprintf(text, "%s%.1f%s", prefix, rate, suffix);
    SjisDotToCommaEU(text);
    DotToCommaIT(tag, text);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// The fixed value 5 and the effect value.
void CArtsInfo::FmtRowStValFrom5(u8 tag, int row) {
    GetTagPrefix(tag);
    GetTagSuffix(tag);
    u8 baseValue = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 growth = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = baseValue + growth * (mLevel - 1);
    char* separator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
    char text[32];
    sprintf(text, "%d%s%d", 5, separator, cur);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        u32 nxt = baseValue + growth * mLevel;
        char* nextSeparator = BdatGetStrByTableKey("MNU_battle", "name", 0x52);
        sprintf(text, "%d%s%d", 5, nextSeparator, nxt);
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
        if (cur != nxt) {
            PaneSetTevColorsByName(mpNextLayout, paneName, &sArtsChangedValueBlack, &sArtsChangedValueWhite);
        }
    }
}

// First special value with one decimal.
void CArtsInfo::FmtRowSpVal1Decimal(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    s16 value = BdatGetS16ByTableKey("pc_arts", "sp_val1", mArtsId);
    float shown = value;
    char text[32];
    sprintf(text, "%s%.1f%s", prefix, shown, suffix);
    SjisDotToCommaEU(text);
    DotToCommaIT(tag, text);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// Second special value.
void CArtsInfo::FmtRowSpVal2(u8 tag, int row) {
    char* prefix = GetTagPrefix(tag);
    char* suffix = GetTagSuffix(tag);
    s16 value = BdatGetS16ByTableKey("pc_arts", "sp_val2", mArtsId);
    char text[32];
    sprintf(text, "%s%d%s", prefix, value, suffix);
    char paneName[32];
    sprintf(paneName, "txt_value%02d_02", row + 2);
    LayoutSetTextBoxText(mpLayout, paneName, text, nullptr);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, paneName, text, nullptr);
    }
}

// In Italian the value of a tag whose prefix is text 0x4F gets a decimal comma; SjisDotToCommaEU leaves Italian out.
// Skips the second byte of Shift-JIS characters.
void CArtsInfo::DotToCommaIT(u32 tag, char* str) {
    if (CDeviceSC::getLanguage() != SC_LANG_IT) return;

    if (BdatGetU8Direct(mTagBdat, "tagFS", tag) != 0x4f) return;

    int len = strlen(str);
    for (int i = 0; i < len; i++, str++) {
        if (*str == '.') {
            *str = ',';
        } else if ((0x81 <= *str && *str <= 0x9f) || (0xe0 <= *str && *str <= 0xef)) {
            i++;
            str++;
        }
    }
}

void CArtsInfo::OnFileLoaded() {
    if (mpLayout == nullptr || mArtsBdat == nullptr || mTagBdat == nullptr) {
        return;
    }
    mReady = true;
    mLoaded = 1;
}

bool CArtsInfo::OnFileEvent(CEventFile* event) {
    if (mArcFile == event->mFileHandle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(),
                                0x18000, "CArtsInfo", 0);
        CLayoutRegionScope host(&mMemRegion);
        u8* arcData = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(arcData, "arc");

        buildLayout(&mpLayout, mArcResAcc, "mf15_arts30_set_inf.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf15_arts30_set_inf_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc, "mf15_arts30_set_inf_info_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimLvupOut, mArcResAcc, "mf15_arts30_set_inf_lvup_out.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimLvupIn, mArcResAcc, "mf15_arts30_set_inf_lvup_in.brlan");

        nw4r::lyt::Pane* root1 = mpLayout->GetRootPane();
        ApplyFontToTxtPanes(root1, CDeviceFont::getFontInfo(1)->getFont());

        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        if (battleFont02 != nullptr) {
            setLayoutTextBoxFont(mpLayout, "txt_ap00", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_ap", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_value02_02", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_value03_02", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_value04_02", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_value05_02", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_value06_02", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_value07_02", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_value08_02", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_value09_02", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_value10_02", battleFont02);
            setLayoutTextBoxFont(mpLayout, "txt_value11_02", battleFont02);
        }
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimLvupOut, false);
        mpLayout->SetAnimationEnable(mAnimLvupIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mpLayout->Animate(0);

        LayoutSetTextBoxFmtValue(mpLayout, "txt_aptit",
                      BdatGetStrByTableKey("MNU_battle", "name", 47), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_rd_ap",
                      BdatGetStrByTableKey("MNU_battle", "name", 23), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_slct01",
                      BdatGetStrByTableKey("MNU_battle", "name", 49), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_slct02",
                      BdatGetStrByTableKey("MNU_battle", "name", 50), nullptr);
        char* closeText = BdatGetStrByTableKey("MNU_kyeassign", "help", 43);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", closeText, nullptr);

        const char* detailPane = cf::CfGameManager::isClassicController(-1)
                                     ? "fileID_2"
                                     : "fileID_1";
        char* resName = MakeTplNameSysFile(
            BdatGetU16ByTableKey("MNU_kyeassign", detailPane, 43));
        TPLPalette* tpl = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, resName, nullptr);
        if (tpl != nullptr) {
            PaneSetTexPaletteByName(mpLayout, "pic_btn00", tpl);
            u16 width = tpl->descriptorArray->textureHeader->width;
            u16 height = tpl->descriptorArray->textureHeader->height;
            nw4r::lyt::Pane* btnPane = mpLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
            if (btnPane != nullptr) {
                nw4r::lyt::Size size((f32)width, (f32)height);
                btnPane->SetSize(size);
            }
        }

        buildLayout(&mpNextLayout, mArcResAcc, "mf15_arts30_set_inf.brlyt");
        bindLayoutAnimTransform(mpNextLayout, &mNextAnimLvupIn, mArcResAcc, "mf15_arts30_set_inf_lvup_in.brlan");
        bindLayoutAnimTransform(mpNextLayout, &mNextAnimLvup, mArcResAcc, "mf15_arts30_set_inf_lvup.brlan");

        nw4r::lyt::Pane* root2 = mpNextLayout->GetRootPane();
        ApplyFontToTxtPanes(root2,
                      CDeviceFont::getFontInfo(1)->getFont());

        if (battleFont02 != nullptr) {
            setLayoutTextBoxFont(mpNextLayout, "txt_value02_02", battleFont02);
            setLayoutTextBoxFont(mpNextLayout, "txt_value03_02", battleFont02);
            setLayoutTextBoxFont(mpNextLayout, "txt_value04_02", battleFont02);
            setLayoutTextBoxFont(mpNextLayout, "txt_value05_02", battleFont02);
            setLayoutTextBoxFont(mpNextLayout, "txt_value06_02", battleFont02);
            setLayoutTextBoxFont(mpNextLayout, "txt_value07_02", battleFont02);
            setLayoutTextBoxFont(mpNextLayout, "txt_value08_02", battleFont02);
            setLayoutTextBoxFont(mpNextLayout, "txt_value09_02", battleFont02);
            setLayoutTextBoxFont(mpNextLayout, "txt_value10_02", battleFont02);
            setLayoutTextBoxFont(mpNextLayout, "txt_value11_02", battleFont02);
        }
        mpNextLayout->SetAnimationEnable(mNextAnimLvup, false);
        mpNextLayout->SetAnimationEnable(mNextAnimLvupIn, true);
        mpNextLayout->Animate(0);

        nw4r::lyt::Pane* pane = mpNextLayout->GetRootPane()->FindPaneByName("nul_inf", true);
        nw4r::math::VEC3 trans = pane->GetTranslate();
        trans.x = 476.0f;
        pane->SetTranslate(trans);
        mpNextLayout->GetRootPane()->FindPaneByName("pic_bl", true)->SetVisible(false);
        mpNextLayout->GetRootPane()->FindPaneByName("nul_arw", true)->SetVisible(false);
        mpNextLayout->GetRootPane()->FindPaneByName("txt_aptit", true)->SetVisible(false);
        mpNextLayout->GetRootPane()->FindPaneByName("txt_ap", true)->SetVisible(false);
        mpNextLayout->GetRootPane()->FindPaneByName("nul_meswin", true)->SetVisible(false);
        pane = mpNextLayout->GetRootPane()->FindPaneByName("txt_value02_02", true);

        sArtsNextValueBlack = PaneGetTevColor(pane, 0);
        sArtsNextValueWhite = PaneGetTevColor(pane, 1);

        // The change colours keep the pane's original alpha.
        sArtsChangedValueBlack.a = sArtsNextValueBlack.a;
        sArtsChangedValueWhite.a = sArtsNextValueWhite.a;

        mCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mCursor.initLayout();
        ClearTexts();
        OnFileLoaded();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }

    if (mBdatFile == event->mFileHandle) {
        u8* data = mBdatFile->getData();
        CBdat::setBdatEntry(2, data);
        mArtsBdat = CBdat::getInstance()->getFP("MNU_arts");
        mTagBdat = CBdat::getInstance()->getFP("MNU_arts_tag");
        OnFileLoaded();
        mBdatFile = nullptr;
        return true;
    }
    return false;
}
