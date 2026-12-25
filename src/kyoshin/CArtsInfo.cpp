#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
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
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include <nw4r/ut/ut_PackedFont.h>
#include "kyoshin/CUICfManager.hpp"

// Colours of the "txt_sysmes03" pane, and of a value that changes with the next level.
CColorS10 sArtsPaneTevColorA(0);
CColorS10 sArtsPaneTevColorB(0);
CColorS10 sArtsChangeColorA(0xff, 0xff, 0xfa, 0);
CColorS10 sArtsChangeColorB(0x25, 0x8a, 0xce, 0);

// Table that GetEquipValue reads the limit of a skill from.

CArtsInfo::CArtsInfo()
    : mArcFile(0),
      mBdatFile(0),
      mArcResAcc(0),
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
      mReady(0),
      mIdle(1),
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
        CDeviceFile::readCommonArchiveFile(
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

u32 CArtsInfo::IsReady() { return mReady; }

u32 CArtsInfo::IsIdle() { return mIdle; }

void CArtsInfo::Open() {
    if (mState != ARTS_INFO_STATE_CLOSED) return;
    mState = ARTS_INFO_STATE_OPENING;
    mIdle = 0;
}

void CArtsInfo::Close() {
    if (mState != ARTS_INFO_STATE_OPEN) return;
    mState = ARTS_INFO_STATE_CLOSING_INFO;
    mIdle = 0;
}

void CArtsInfo::OpenLevelUp() {
    if (mState != ARTS_INFO_STATE_OPEN) return;

    mState = ARTS_INFO_STATE_LVUP_OUT;
    mIdle = 0;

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
    char* str1 = BdatTouchStringCell("MNU_battle", "name", 0x18);
    int dispVal = obj->mParam.getAp();

    char buf[32];
    sprintf(buf, "%d%s", dispVal, str1);

    LayoutSetTextBoxText(mpLayout, "txt_ap00", buf, 0);

    playUISound(0x6D);
}

void CArtsInfo::CancelLevelUp() {
    if (mState != ARTS_INFO_STATE_LVUP) return;

    mState = ARTS_INFO_STATE_LVUP_CANCEL;
    mIdle = 0;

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
    mIdle = 0;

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

void CArtsInfo::RefreshIfReady() {
    BindAllPanes();

    if (mCharId != 0 && mArtsId != 0) {
        RefreshLayout();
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

// Whether the cursor is on the first button.
u32 CArtsInfo::IsCursorZero() {
    return (mCursorIndex == 0) ? 1 : 0;
}

u32 CArtsInfo::IsLevelUpOpen() {
    return (mState >= 6) ? 1 : 0;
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
        mIdle = 1;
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

    mIdle = 1;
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
    mIdle = 1;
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
    mIdle = 1;
}

void CArtsInfo::TickLvupApply() {
    if (advanceAnimTransform(mNextAnimLvup, 1.0f) == 0) return;

    mState = ARTS_INFO_STATE_LVUP_RETURN;

    mpLayout->SetAnimationEnable(mAnimInfoIn, false);
    mpLayout->SetAnimationEnable(mAnimIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupIn, false);
    mpLayout->SetAnimationEnable(mAnimLvupOut, true);
}

// Gives every pane that moves its in and level-up animations.
void CArtsInfo::BindAllPanes() {
    LayoutSetTextBoxFmtValue(mpLayout, "txt_tit", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para00", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para01_00", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para01_01", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para03", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para04", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para05", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para06", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para07", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para08", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para09", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para10", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para11", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02_02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value03_02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04_02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value05_02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value06_02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07_02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value08_02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value09_02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value10_02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value11_02", "", 0);

    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_tit", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para00", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para01_00", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para01_01", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para02", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para03", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para04", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para05", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para06", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para07", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para08", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para09", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para10", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para11", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value02_02", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value03_02", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value04_02", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value05_02", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value06_02", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value07_02", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value08_02", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value09_02", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value10_02", "", 0);
    LayoutSetTextBoxFmtValue(mpNextLayout, "txt_value11_02", "", 0);

    PaneMatSetTevColorsByName(mpNextLayout, "txt_value02_02", &sArtsPaneTevColorA, &sArtsPaneTevColorB);
    PaneMatSetTevColorsByName(mpNextLayout, "txt_value03_02", &sArtsPaneTevColorA, &sArtsPaneTevColorB);
    PaneMatSetTevColorsByName(mpNextLayout, "txt_value04_02", &sArtsPaneTevColorA, &sArtsPaneTevColorB);
    PaneMatSetTevColorsByName(mpNextLayout, "txt_value05_02", &sArtsPaneTevColorA, &sArtsPaneTevColorB);
    PaneMatSetTevColorsByName(mpNextLayout, "txt_value06_02", &sArtsPaneTevColorA, &sArtsPaneTevColorB);
    PaneMatSetTevColorsByName(mpNextLayout, "txt_value07_02", &sArtsPaneTevColorA, &sArtsPaneTevColorB);
    PaneMatSetTevColorsByName(mpNextLayout, "txt_value08_02", &sArtsPaneTevColorA, &sArtsPaneTevColorB);
    PaneMatSetTevColorsByName(mpNextLayout, "txt_value09_02", &sArtsPaneTevColorA, &sArtsPaneTevColorB);
    PaneMatSetTevColorsByName(mpNextLayout, "txt_value10_02", &sArtsPaneTevColorA, &sArtsPaneTevColorB);
    PaneMatSetTevColorsByName(mpNextLayout, "txt_value11_02", &sArtsPaneTevColorA, &sArtsPaneTevColorB);
}

// Shows the art: name with level, AP, text and the rows of its up to ten tags.
void CArtsInfo::RefreshLayout() {
    char* str1 = BdatTouchStringCell("MNU_battle", "name", 0x18);
    char buf[32];
    sprintf(buf, "%d%s", mNeedAp, str1);
    LayoutSetTextBoxText(mpLayout, "txt_ap", buf, 0);

    char* str2 = BdatTouchStringCell("pc_arts", "name", mArtsId);
    char* str3 = 0;
    if (mLevel != 0) {
        str3 = BdatTouchStringCell("MNU_battle", "name", mLevel + 0x1e);
    }
    sprintf(buf, "%s%s", str2, str3);
    LayoutSetTextBoxText(mpLayout, "txt_tit", buf, 0);

    char* str4 = 0;
    if (mLevel < 0xA) {
        if (mLevel != 0) {
            str4 = BdatTouchStringCell("MNU_battle", "name", mLevel + 0x1f);
        }
        sprintf(buf, "%s%s", str2, str4);
        LayoutSetTextBoxText(mpNextLayout, "txt_tit", buf, 0);
    }

    char* s = BdatGetPtrDirect(mArtsBdat, "msg", mArtsId);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para00", s, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para00", s, 0);
    }

    u8 trgA = BdatGetU8Direct(mArtsBdat, "trgA", mArtsId);
    u8 trgB = BdatGetU8Direct(mArtsBdat, "trgB", mArtsId);
    u8 trgC = BdatGetU8Direct(mArtsBdat, "trgC", mArtsId);
    char* p1 = 0;
    char* p2 = 0;
    char* p3 = 0;
    if (trgA != 0) p1 = BdatGetPtrDirect(mTagBdat, "tagStr", trgA);
    if (trgB != 0) p2 = BdatGetPtrDirect(mTagBdat, "tagStr", trgB);
    if (trgC != 0) p3 = BdatGetPtrDirect(mTagBdat, "tagStr", trgC);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para01_00", p1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para01_00", p1, 0);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para02", p2, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para02", p2, 0);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para03", p3, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxFmtValue(mpNextLayout, "txt_para03", p3, 0);
    }

    u8 n = 2;
    for (u8 i = 1; i <= 10; i++) {
        sprintf(buf, "tag%d", i);
        u8 f = BdatGetU8Direct(mArtsBdat, buf, mArtsId);
        if (f != 0) {
            UpdateArtsRow(f, n++);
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

// The stat at 0x1C of the current stats.
int CArtsInfo::GetStatId1C() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    cf::CActorStats* st = obj->mParam.getCurrentStats();
    return st->str;
}

// The stat at 0x20 of the current stats.
int CArtsInfo::GetStatId20() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    cf::CActorStats* st = obj->mParam.getCurrentStats();
    return st->eth;
}

// The float at 0x10 of the current stats, as an int.
int CArtsInfo::GetStatF10() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    cf::CActorStats* st = obj->mParam.getCurrentStats();
    return st->maxHp;
}

// Sum of a gem skill over the weapon and the five pieces of armour, at most the limit of the skill.
int CArtsInfo::GetEquipValue(int arg2) {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    s16 ids[6] = {obj->equip.items[5], obj->equip.items[0], obj->equip.items[1],
                  obj->equip.items[2], obj->equip.items[3], obj->equip.items[4]};
    u8 kinds[6] = {2, 4, 5, 6, 7, 8};
    int result = 0;

    for (u8 i = 0; i < 6; i++) {
        if (ids[i] == -1) continue;
        CItemData* e = CItemBlock::getKindItem(kinds[i], ids[i]);
        if (e == 0) continue;
        if (e->mBits == 0) continue;
        // The item implementation is asked for again before every call.
        u8 count = e->getImpl()->getSlotNum(e);
        for (u8 j = 0; j < count; j++) {
            s16 id = e->getImpl()->getSlotGemId(e, j);
            if (id != -1) {
                CItemData* e3 = CItemBlock::getKindItem(3, id);
                if (e3 != 0 && e3->mBits != 0) {
                    if ((u32)arg2 == e3->getImpl()->getSkillId(e3)) {
                        result += e3->getImpl()->getSkillValue(e3);
                    }
                }
            } else {
                CItemRec* gem = e->getImpl()->getSlotGem(e, j);
                if (gem != 0) {
                    if ((u32)arg2 == gem->mSlot.mId) {
                        result += (s16)gem->mWord.mValue;
                    }
                }
            }
        }
    }
    u16 t = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", arg2);
    if (t < result) result = t;
    return result;
}

int CArtsInfo::GetSkill5C() {
    cf::CActorParamStatusTable* obj = &cf::CtrlObjectParamWork::getCharEntry(mCharId)->mStatusTable;
    if (obj->TestBit(0x5C) != 0) {
        return obj->SumValues(0x5C);
    }
    return 0;
}

u32 CArtsInfo::GetSkill2D() {
    cf::CActorParamStatusTable* obj = &cf::CtrlObjectParamWork::getCharEntry(mCharId)->mStatusTable;
    if (obj->TestBit(0x2D) != 0) {
        return obj->SumValues(0x2D);
    }
    return 0;
}

// rate1 of an art (this one when arg3 is 0) at the given level.
int CArtsInfo::GetGridA(u8 arg2, u8 arg3) {
    u16 a = BdatGetU16ByTableKey("pc_arts", "rate1", (arg3 != 0) ? arg3 : mArtsId);
    u8 b = BdatGetU8ByTableKey("pc_arts", "grow_powl", (arg3 != 0) ? arg3 : mArtsId);
    return a + b * (arg2 - 1);
}

// rate2 of an art (this one when arg3 is 0) at the given level.
int CArtsInfo::GetGridB(u8 arg2, u8 arg3) {
    u16 a = BdatGetU16ByTableKey("pc_arts", "rate2", (arg3 != 0) ? arg3 : mArtsId);
    u8 b = BdatGetU8ByTableKey("pc_arts", "grow_powh", (arg3 != 0) ? arg3 : mArtsId);
    return a + b * (arg2 - 1);
}

// Lowest weapon damage with the gem skill 0x52 and skill 0x2D. A weapon with flag 4 grows with the character's
// level, up to 999.
int CArtsInfo::CalcDmg52() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    s16 weapon = obj->equip.items[5];
    if (weapon != -1) {
        CItemData* e = CItemBlock::getKindItem(2, weapon);
        if (e != 0) {
            if (e->mBits != 0) {
                u16 id = BdatGetItemId(e->mBits >> 20);
                u16 hp = BdatGetU16Direct(::cf::CfBdat::spItmWpnListFileData, "dmg_low", id);
                u8 b = BdatGetU8Direct(::cf::CfBdat::spItmWpnListFileData, "flag", id);
                if ((b & 4) != 0) {
                    hp = 1.4f * (hp * (u16)obj->getTableLevel());
                    if (hp >= 999) hp = 999;  // unsigned cmpli, clamp 999
                }
                return (int)(0.01f * (hp * (GetEquipValue(0x52) + (int)GetSkill2D() + 100))) & 0xffff;
            }
        }
    }
    return 0;
}

// Highest weapon damage, with the gem skill 0x53 instead.
int CArtsInfo::CalcDmg53() {
    cf::CtrlObjectParamEntry* obj = cf::CtrlObjectParamWork::getCharEntry(mCharId);
    s16 weapon = obj->equip.items[5];
    if (weapon != -1) {
        CItemData* e = CItemBlock::getKindItem(2, weapon);
        if (e != 0) {
            if (e->mBits != 0) {
                u16 id = BdatGetItemId(e->mBits >> 20);
                u16 hp = BdatGetU16Direct(::cf::CfBdat::spItmWpnListFileData, "dmg_hi", id);
                u8 b = BdatGetU8Direct(::cf::CfBdat::spItmWpnListFileData, "flag", id);
                if ((b & 4) != 0) {
                    hp = 1.5f * (hp * (u16)obj->getTableLevel());
                    if (hp >= 999) hp = 999;
                }
                return (int)(0.01f * (hp * (GetEquipValue(0x53) + (int)GetSkill2D() + 100))) & 0xffff;
            }
        }
    }
    return 0;
}

// The text that stands before the value of a tag, if it has one.
char* CArtsInfo::GetSkill20C(u32 arg2) {
    char* result = 0;
    u8 r = BdatGetU8Direct(mTagBdat, "tagFS", arg2);
    if (r != 0) {
        result = BdatTouchStringCell("MNU_battle", "name", r);
    }
    return result;
}

// The text that stands behind the value of a tag, if it has one.
char* CArtsInfo::GetSkillStr(u32 arg2) {
    char* result = 0;
    u8 r = BdatGetU8Direct(mTagBdat, "tagBS", arg2);
    if (r != 0) {
        result = BdatTouchStringCell("MNU_battle", "name", r);
    }
    return result;
}

// Shows one tag of the art, on the second window as well while the art can still rise. Column tagCALC selects how the
// value is worked out; FmtRowStrDamage also serves 0x29-0x2B with the arts that follow. The rows are named after the
// column or stat they show (guesses); a row with a number does the same as another one or shows a constant.

void CArtsInfo::UpdateArtsRow(u8 arg2, u8 arg3) {
    char* s = BdatGetPtrDirect(mTagBdat, "tagStr", arg2);
    char buf[32];
    sprintf(buf, "txt_para%02d", arg3 + 2);
    LayoutSetTextBoxFmtValue(mpLayout, buf, s, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxFmtValue(mpNextLayout, buf, s, 0);
    }
    switch (BdatGetU8Direct(mTagBdat, "tagCALC", arg2)) {
    case 0x01: FmtRowCast(arg2, arg3); break;
    case 0x02: FmtRowRecast(arg2, arg3); break;
    case 0x03: FmtRowTp(arg2, arg3); break;
    case 0x04: FmtRowStTime(arg2, arg3); break;
    case 0x05: FmtRowStrDamage(arg2, arg3, 0); break;
    case 0x06: FmtRowEthDamage(arg2, arg3); break;
    case 0x07: FmtRowStrDamageOverTime(arg2, arg3); break;
    case 0x08: FmtRowEthDamageOverTime(arg2, arg3); break;
    case 0x09: FmtRow09(arg2, arg3); break;
    case 0x0A: FmtRowEthRates(arg2, arg3); break;
    case 0x0B: FmtRowMaxHpStVal(arg2, arg3); break;
    case 0x0C: FmtRowMaxHpRates(arg2, arg3); break;
    case 0x0D: FmtRowRates(arg2, arg3); break;
    case 0x0E: FmtRow0E(arg2, arg3); break;
    case 0x0F: FmtRow0F(arg2, arg3); break;
    case 0x10: FmtRowStValTimes10(arg2, arg3); break;
    case 0x11: FmtRowStValTenths(arg2, arg3); break;
    case 0x12: FmtRow12(arg2, arg3); break;
    case 0x13: FmtRowStVal2PlusHalfLevel(arg2, arg3); break;
    case 0x14: FmtRow14(arg2, arg3); break;
    case 0x15: FmtRow15(arg2, arg3); break;
    case 0x16: FmtRowEthTimes2(arg2, arg3); break;
    case 0x17: FmtRow17(arg2, arg3); break;
    case 0x18: FmtRowSpVal1Tenths(arg2, arg3); break;
    case 0x19: FmtRow19(arg2, arg3); break;
    case 0x1A: FmtRow1A(arg2, arg3); break;
    case 0x1B: FmtRow1B(arg2, arg3); break;
    case 0x1C: FmtRow1C(arg2, arg3); break;
    case 0x1D: FmtRow1D(arg2, arg3); break;
    case 0x1E: FmtRow1E(arg2, arg3); break;
    case 0x1F: FmtRow1F(arg2, arg3); break;
    case 0x20: FmtRow20(arg2, arg3); break;
    case 0x21: FmtRow21(arg2, arg3); break;
    case 0x22: FmtRowOnePlusStVal(arg2, arg3); break;
    case 0x23: FmtRowStVal2(arg2, arg3); break;
    case 0x24: FmtRow24(arg2, arg3); break;
    case 0x25: FmtRowLevel(arg2, arg3); break;
    case 0x26: FmtRow26(arg2, arg3); break;
    case 0x27: FmtRowStValFrom5(arg2, arg3); break;
    case 0x28: FmtRowSpVal1Decimal(arg2, arg3); break;
    case 0x29: FmtRowStrDamage(arg2, arg3, mArtsId + 1); break;
    case 0x2A: FmtRowStrDamage(arg2, arg3, mArtsId + 2); break;
    case 0x2B: FmtRowStrDamage(arg2, arg3, mArtsId + 3); break;
    case 0x2C: FmtRowSpVal2(arg2, arg3); break;
    default: break;
    }
}

// Cast time, shortened by the gem skill 0x2D and skill 0x5C.
void CArtsInfo::FmtRowCast(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    u8 r = BdatGetU8ByTableKey("pc_arts", "cast", mArtsId);
    float d = r;
    if (r != 0) {
        d *= 0.1f;
    }
    float f = d - 0.01f * (d * GetEquipValue(0x2d));
    f -= 0.01f * (d * GetSkill5C());
    char buf1[32];
    sprintf(buf1, "%s%.1f%s", s1, f, s2);
    SjisDotToCommaEU(buf1);
    DotToCommaDE(arg2, buf1);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// Recast time, which falls with the level.
void CArtsInfo::FmtRowRecast(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    cf::CtrlObjectParamWork::getCharEntry(mCharId)->getCurrentRowKey();
    BdatGetU8ByTableKey("pc_arts", "idx", mArtsId);
    u8 v = BdatGetU8ByTableKey("pc_arts", "recast", mArtsId);
    u8 w = BdatGetU8ByTableKey("pc_arts", "glow_recast", mArtsId);
    float fv = v;
    float fw = w;
    float cur = fv - 0.01f * ((mLevel - 1) * (fv * fw));
    char buf1[32];
    sprintf(buf1, "%s%.1f%s", s1, cur, s2);
    SjisDotToCommaEU(buf1);
    DotToCommaDE(arg2, buf1);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        float nxt = fv - 0.01f * ((float)(int)mLevel * (fv * fw));
        char buf3[32];
        sprintf(buf3, "%s%.1f%s", s1, nxt, s2);
        SjisDotToCommaEU(buf3);
        DotToCommaDE(arg2, buf3);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf3, 0);
        if (fv != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// Column tp, the change of the talent gauge, without its sign.
void CArtsInfo::FmtRowTp(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    s8 r = BdatGetS8ByTableKey("pc_arts", "tp", mArtsId);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, (s8)abs(r), s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// Column st_time, the duration of the effect; three arts have a fixed one.
void CArtsInfo::FmtRowStTime(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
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
    char buf1[32];
    sprintf(buf1, "%s%.1f%s", s1, cur, s2);
    SjisDotToCommaEU(buf1);
    DotToCommaDE(arg2, buf1);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        float nxt = baseTime + growTime * (float)(int)mLevel;
        sprintf(buf1, "%s%.1f%s", s1, nxt, s2);
        SjisDotToCommaEU(buf1);
        DotToCommaDE(arg2, buf1);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (cur != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// Damage range with the strength; arg4 is the art that gives the rates, 0 this one.
void CArtsInfo::FmtRowStrDamage(u8 arg2, int arg3, u8 arg4) {
    int level;
    int v1n;
    int v2n;
    GetSkill20C(arg2);
    GetSkillStr(arg2);
    int stat = GetStatId1C();
    int g1 = GetGridA(mLevel, arg4);
    int g2 = GetGridB(mLevel, arg4);
    int m1 = CalcDmg52();
    int m2 = CalcDmg53();
    if (m1 > m2) m1 = m2;
    int v1 = RoundHalfAway0(0.01f * (g1 * (m1 + stat)));
    int v2 = RoundHalfAway0(0.01f * (g2 * (m2 + stat)));
    char* str = BdatTouchStringCell("MNU_battle", "name", 0x52);
    char buf1[32];
    sprintf(buf1, "%d%s%d", v1, str, v2);
    level = arg3 + 2;
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", level);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        int g1n = GetGridA(mLevel + 1, arg4);
        int g2n = GetGridB(mLevel + 1, arg4);
        v1n = RoundHalfAway0(0.01f * (g1n * (m1 + stat)));
        v2n = RoundHalfAway0(0.01f * (g2n * (m2 + stat)));
        char* str2 = BdatTouchStringCell("MNU_battle", "name", 0x52);
        sprintf(buf1, "%d%s%d", v1n, str2, v2n);
        sprintf(buf2, "txt_value%02d_02", level);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
    }
}

// Damage range with the ether.
void CArtsInfo::FmtRowEthDamage(u8 arg2, int arg3) {
    int level;
    GetSkill20C(arg2);
    GetSkillStr(arg2);
    int stat = GetStatId20();
    int g1 = GetGridA(mLevel, 0);
    int g2 = GetGridB(mLevel, 0);
    int m1 = CalcDmg52();
    int m2 = CalcDmg53();
    if (m1 > m2) m1 = m2;
    int v1 = RoundHalfAway0(0.01f * (g1 * (m1 + stat)));
    int v2 = RoundHalfAway0(0.01f * (g2 * (m2 + stat)));
    char* str = BdatTouchStringCell("MNU_battle", "name", 0x52);
    char buf1[32];
    sprintf(buf1, "%d%s%d", v1, str, v2);
    level = arg3 + 2;
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", level);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        int g1n = GetGridA(mLevel + 1, 0);
        int g2n = GetGridB(mLevel + 1, 0);
        v1 = RoundHalfAway0(0.01f * (g1n * (m1 + stat)));
        v2 = RoundHalfAway0(0.01f * (g2n * (m2 + stat)));
        char* str2 = BdatTouchStringCell("MNU_battle", "name", 0x52);
        sprintf(buf1, "%d%s%d", v1, str2, v2);
        sprintf(buf2, "txt_value%02d_02", level);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
    }
}

// Damage range of a lasting effect with the strength, with the gem skill 0x49.
void CArtsInfo::FmtRowStrDamageOverTime(u8 arg2, int arg3) {
    GetSkill20C(arg2);
    GetSkillStr(arg2);
    int stat = GetStatId1C();
    int g1 = GetGridA(mLevel, 0);
    int g2 = GetGridB(mLevel, 0);
    int m1 = CalcDmg52();
    int m2 = CalcDmg53();
    if (m1 > m2) m1 = m2;
    int s = m1 + stat;
    int v1 = RoundHalfAway0(0.01f * (g1 * s));
    int t = m2 + stat;
    int v2 = RoundHalfAway0(0.01f * (g2 * t));
    u8 v3 = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    BdatGetU16ByTableKey("pc_arts", "st_time", mArtsId);
    BdatGetU16ByTableKey("pc_arts", "st_itv", mArtsId);
    v1 = RoundHalfAway0(0.01f * (v1 * v3));
    int a = GetEquipValue(0x49);
    int value1 = v1 + RoundHalfAway0(0.01f * (v1 * a));
    v2 = RoundHalfAway0(0.01f * (v2 * v3));
    a = GetEquipValue(0x49);
    int value2 = v2 + RoundHalfAway0(0.01f * (v2 * a));
    char* str = BdatTouchStringCell("MNU_battle", "name", 0x52);
    char buf1[32];
    sprintf(buf1, "%d%s%d", value1, str, value2);
    int level = arg3 + 2;
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", level);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        int g1n = GetGridA(mLevel + 1, 0);
        int g2n = GetGridB(mLevel + 1, 0);
        int v1n = RoundHalfAway0(0.01f * (g1n * s));
        int v2n = RoundHalfAway0(0.01f * (g2n * t));
        v1n = RoundHalfAway0(0.01f * (v1n * v3));
        a = GetEquipValue(0x49);
        int value1n = v1n + RoundHalfAway0(0.01f * (v1n * a));
        v2n = RoundHalfAway0(0.01f * (v2n * v3));
        a = GetEquipValue(0x49);
        int value2n = v2n + RoundHalfAway0(0.01f * (v2n * a));
        char* str2 = BdatTouchStringCell("MNU_battle", "name", 0x52);
        sprintf(buf1, "%d%s%d", value1n, str2, value2n);
        sprintf(buf2, "txt_value%02d_02", level);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
    }
}

// Damage range of a lasting effect with the ether, with the gem skill of the effect.
void CArtsInfo::FmtRowEthDamageOverTime(u8 arg2, int arg3) {
    int level;
    int v2n;
    GetSkill20C(arg2);
    GetSkillStr(arg2);
    int stat = GetStatId20();
    int g1 = GetGridA(mLevel, 0);
    int g2 = GetGridB(mLevel, 0);
    int m1 = CalcDmg52();
    int m2 = CalcDmg53();
    if (m1 > m2) m1 = m2;
    int v1 = RoundHalfAway0(0.01f * (g1 * (m1 + stat)));
    int v2_0 = RoundHalfAway0(0.01f * (g2 * (m2 + stat)));
    u8 base = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    switch (mArtsId) {
    case 0x68:
        base = 0x28;
        break;
    case 0x69:
        base = 0x3c;
        break;
    case 0x70:
        base = 0x64;
        break;
    }
    v1 = RoundHalfAway0(0.01f * (v1 * base));
    int v2 = RoundHalfAway0(0.01f * (v2_0 * base));
    u16 k = BdatGetU16ByTableKey("pc_arts", "st_type", mArtsId);
    if (k == 0x66) {
        v1 += RoundHalfAway0(0.01f * (v1 * GetEquipValue(0x49)));
        v2 += RoundHalfAway0(0.01f * (v2 * GetEquipValue(0x49)));
    } else if (k == 0x67) {
        v1 += RoundHalfAway0(0.01f * (v1 * GetEquipValue(0x9)));
        v2 += RoundHalfAway0(0.01f * (v2 * GetEquipValue(0x9)));
    } else if (k == 0x68) {
        v1 += RoundHalfAway0(0.01f * (v1 * GetEquipValue(0x3a)));
        v2 += RoundHalfAway0(0.01f * (v2 * GetEquipValue(0x3a)));
    } else if (k == 0x69) {
        v1 += RoundHalfAway0(0.01f * (v1 * GetEquipValue(0x5c)));
        v2 += RoundHalfAway0(0.01f * (v2 * GetEquipValue(0x5c)));
    }
    char* str = BdatTouchStringCell("MNU_battle", "name", 0x52);
    char buf1[32];
    sprintf(buf1, "%d%s%d", v1, str, v2);
    level = arg3 + 2;
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", level);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        int g1n = GetGridA(mLevel + 1, 0);
        int g2n = GetGridB(mLevel + 1, 0);
        v1 = RoundHalfAway0(0.01f * (g1n * (m1 + stat)));
        int v2n_0 = RoundHalfAway0(0.01f * (g2n * (m2 + stat)));
        v1 = RoundHalfAway0(0.01f * (v1 * base));
        v2n = RoundHalfAway0(0.01f * (v2n_0 * base));
        k = BdatGetU16ByTableKey("pc_arts", "st_type", mArtsId);
        if (k == 0x66) {
            v1 += RoundHalfAway0(0.01f * (v1 * GetEquipValue(0x49)));
            v2n += RoundHalfAway0(0.01f * (v2n * GetEquipValue(0x49)));
        } else if (k == 0x67) {
            v1 += RoundHalfAway0(0.01f * (v1 * GetEquipValue(0x9)));
            v2n += RoundHalfAway0(0.01f * (v2n * GetEquipValue(0x9)));
        } else if (k == 0x68) {
            v1 += RoundHalfAway0(0.01f * (v1 * GetEquipValue(0x3a)));
            v2n += RoundHalfAway0(0.01f * (v2n * GetEquipValue(0x3a)));
        } else if (k == 0x69) {
            v1 += RoundHalfAway0(0.01f * (v1 * GetEquipValue(0x5c)));
            v2n += RoundHalfAway0(0.01f * (v2n * GetEquipValue(0x5c)));
        }
        char* str2 = BdatTouchStringCell("MNU_battle", "name", 0x52);
        sprintf(buf1, "%d%s%d", v1, str2, v2n);
        sprintf(buf2, "txt_value%02d_02", level);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
    }
}

// Effect value, which grows with the level.
void CArtsInfo::FmtRow09(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    u8 v1 = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 v2 = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = v1 + v2 * (mLevel - 1);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, cur, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        u32 nxt = v1 + v2 * mLevel;
        sprintf(buf1, "%s%d%s", s1, nxt, s2);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (cur != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// The ether times the two rates.
void CArtsInfo::FmtRowEthRates(u8 arg2, int arg3) {
    int level;
    GetSkill20C(arg2);
    GetSkillStr(arg2);
    int stat = GetStatId20();
    int g1 = GetGridA(mLevel, 0);
    int g2 = GetGridB(mLevel, 0);
    int v1 = RoundHalfAway0(0.01f * (g1 * stat));
    int v2 = RoundHalfAway0(0.01f * (g2 * stat));
    char* str = BdatTouchStringCell("MNU_battle", "name", 0x52);
    char buf1[32];
    sprintf(buf1, "%d%s%d", v1, str, v2);
    level = arg3 + 2;
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", level);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        int g1n = GetGridA(mLevel + 1, 0);
        int g2n = GetGridB(mLevel + 1, 0);
        int v1n = RoundHalfAway0(0.01f * (g1n * stat));
        int v2n = RoundHalfAway0(0.01f * (g2n * stat));
        char* str2 = BdatTouchStringCell("MNU_battle", "name", 0x52);
        sprintf(buf1, "%d%s%d", v1n, str2, v2n);
        sprintf(buf2, "txt_value%02d_02", level);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
    }
}

// Effect value as a share of the maximum HP.
void CArtsInfo::FmtRowMaxHpStVal(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    int stat = GetStatF10();
    u8 v1 = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 v2 = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    int cur = 0.01f * (stat * 100);
    int val1 = 0.01f * (cur * (v1 + v2 * (mLevel - 1)));
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, val1, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        v1 = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
        v2 = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
        int val2 = 0.01f * (cur * (v1 + v2 * mLevel));
        sprintf(buf1, "%s%d%s", s1, val2, s2);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (val1 != val2) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// The maximum HP times the two rates.
void CArtsInfo::FmtRowMaxHpRates(u8 arg2, int arg3) {
    int level;

    // The two texts are fetched and not used.
    GetSkill20C(arg2);
    GetSkillStr(arg2);
    int stat = GetStatF10();
    int g1 = GetGridA(mLevel, 0);
    int g2 = GetGridB(mLevel, 0);
    int x1 = RoundHalfAway0(0.01f * (stat * 100));
    int x2 = RoundHalfAway0(0.01f * (x1 * g1));
    int x3 = RoundHalfAway0(0.01f * (x1 * g2));
    char* str = BdatTouchStringCell("MNU_battle", "name", 0x52);
    char buf1[32];
    sprintf(buf1, "%d%s%d", x2, str, x3);
    level = arg3 + 2;
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", level);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        int g1n = GetGridA(mLevel + 1, 0);
        int g2n = GetGridB(mLevel + 1, 0);
        int x2n = RoundHalfAway0(0.01f * (x1 * g1n));
        int x3n = RoundHalfAway0(0.01f * (x1 * g2n));
        char* str2 = BdatTouchStringCell("MNU_battle", "name", 0x52);
        sprintf(buf1, "%d%s%d", x2n, str2, x3n);
        sprintf(buf2, "txt_value%02d_02", level);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
    }
}

// The two rates themselves.
void CArtsInfo::FmtRowRates(u8 arg2, int arg3) {
    int level;
    u32 g1n;
    u32 g2n;
    GetSkill20C(arg2);
    GetSkillStr(arg2);
    u32 grid1 = GetGridA(mLevel, 0);
    u32 grid2 = GetGridB(mLevel, 0);
    char* str = BdatTouchStringCell("MNU_battle", "name", 0x52);
    char buf1[32];
    sprintf(buf1, "%d%s%d", grid1, str, grid2);
    level = arg3 + 2;
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", level);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        g1n = GetGridA(mLevel + 1, 0);
        g2n = GetGridB(mLevel + 1, 0);
        char* str2 = BdatTouchStringCell("MNU_battle", "name", 0x52);
        sprintf(buf1, "%d%s%d", g1n, str2, g2n);
        sprintf(buf2, "txt_value%02d_02", level);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
    }
}

// The same as FmtRow09.
void CArtsInfo::FmtRow0E(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    u8 v1 = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 v2 = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = v1 + v2 * (mLevel - 1);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, cur, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        u32 nxt = v1 + v2 * mLevel;
        sprintf(buf1, "%s%d%s", s1, nxt, s2);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (cur != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// The same as FmtRow09.
void CArtsInfo::FmtRow0F(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    u8 v1 = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 v2 = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = v1 + v2 * (mLevel - 1);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, cur, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        u32 nxt = v1 + v2 * mLevel;
        sprintf(buf1, "%s%d%s", s1, nxt, s2);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (cur != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// Effect value times ten.
void CArtsInfo::FmtRowStValTimes10(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    u8 v1 = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 v2 = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = (v1 + v2 * (mLevel - 1)) * 10;
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, cur, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        u32 nxt = (v1 + v2 * mLevel) * 10;
        sprintf(buf1, "%s%d%s", s1, nxt, s2);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (cur != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// Effect value in tenths. `fb` stands before `fa`: the other order swaps their registers.
void CArtsInfo::FmtRowStValTenths(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    float fb;
    float fa = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    fb = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    if (fa) {
        fa *= 0.1f;
    }
    float cur = fa + 0.1f * (fb * (mLevel - 1));
    char buf1[32];
    sprintf(buf1, "%s%.1f%s", s1, cur, s2);
    SjisDotToCommaEU(buf1);
    DotToCommaDE(arg2, buf1);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        float nxt = fa + 0.1f * (fb * (float)(int)mLevel);
        sprintf(buf1, "%s%.1f%s", s1, nxt, s2);
        SjisDotToCommaEU(buf1);
        DotToCommaDE(arg2, buf1);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (cur != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

void CArtsInfo::FmtRow12(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    u8 r = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, r, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// Second effect value plus half the level.
void CArtsInfo::FmtRowStVal2PlusHalfLevel(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    u8 r = BdatGetU8ByTableKey("pc_arts", "st_val2", mArtsId);
    u32 cur = 0.5f * mLevel + r;
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, cur, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        u32 nxt = 0.5f * (mLevel + 1) + r;
        sprintf(buf1, "%s%d%s", s1, nxt, s2);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (cur != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// First special value.
void CArtsInfo::FmtRow14(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    s16 r = BdatGetS16ByTableKey("pc_arts", "sp_val1", mArtsId);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, r, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// The same as FmtRow14.
void CArtsInfo::FmtRow15(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    s16 r = BdatGetS16ByTableKey("pc_arts", "sp_val1", mArtsId);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, r, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// Twice the ether.
void CArtsInfo::FmtRowEthTimes2(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    int id = GetStatId20();
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, id * 2, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// The same as FmtRow12.
void CArtsInfo::FmtRow17(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    u8 r = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, r, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// First special value in tenths.
void CArtsInfo::FmtRowSpVal1Tenths(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    s16 r = BdatGetS16ByTableKey("pc_arts", "sp_val1", mArtsId);
    float d = r;
    if (r != 0) {
        d *= 0.1f;
    }
    char buf1[32];
    sprintf(buf1, "%s%.1f%s", s1, d, s2);
    SjisDotToCommaEU(buf1);
    DotToCommaDE(arg2, buf1);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

void CArtsInfo::FmtRow19(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, 5, GetSkillStr(arg2));
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// The fixed value 5.0.
void CArtsInfo::FmtRow1A(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    char buf1[32];
    sprintf(buf1, "%s%.1f%s", s1, 5.0, s2);
    SjisDotToCommaEU(buf1);
    DotToCommaDE(arg2, buf1);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

void CArtsInfo::FmtRow1B(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, 25, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

void CArtsInfo::FmtRow1C(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, 25, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

void CArtsInfo::FmtRow1D(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, 50, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

void CArtsInfo::FmtRow1E(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, 100, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

void CArtsInfo::FmtRow1F(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    char buf1[32];
    sprintf(buf1, "%s%.2f%s", s1, 1.25, s2);
    SjisDotToCommaEU(buf1);
    DotToCommaDE(arg2, buf1);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

void CArtsInfo::FmtRow20(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, 50, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

void CArtsInfo::FmtRow21(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, 2, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// One plus the effect value in tenths, which grows by one a level.
void CArtsInfo::FmtRowOnePlusStVal(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    float fa = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    float fb = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    float cur = 1.0f + (0.1f * fa + fb * (mLevel - 1));
    char buf1[32];
    sprintf(buf1, "%s%.1f%s", s1, cur, s2);
    SjisDotToCommaEU(buf1);
    DotToCommaDE(arg2, buf1);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        float nxt = 1.0f + (0.1f * fa + fb * (float)(int)mLevel);
        sprintf(buf1, "%s%.1f%s", s1, nxt, s2);
        SjisDotToCommaEU(buf1);
        DotToCommaDE(arg2, buf1);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (cur != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// Second effect value.
void CArtsInfo::FmtRowStVal2(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    u8 r = BdatGetU8ByTableKey("pc_arts", "st_val2", mArtsId);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, r, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// The same as FmtRow09.
void CArtsInfo::FmtRow24(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    u8 v1 = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 v2 = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = v1 + v2 * (mLevel - 1);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, cur, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        u32 nxt = v1 + v2 * mLevel;
        sprintf(buf1, "%s%d%s", s1, nxt, s2);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (cur != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// The level of the art. Two effect values are fetched and not used.
void CArtsInfo::FmtRowLevel(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 level = mLevel;
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, level, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        u32 nxt = mLevel + 1;
        sprintf(buf1, "%s%d%s", s1, nxt, s2);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (level != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// The fixed value 1.5; a float variable, not a constant in the call.
void CArtsInfo::FmtRow26(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    float rate = 1.5f;
    char buf1[32];
    sprintf(buf1, "%s%.1f%s", s1, rate, s2);
    SjisDotToCommaEU(buf1);
    DotToCommaDE(arg2, buf1);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// The fixed value 5 and the effect value.
void CArtsInfo::FmtRowStValFrom5(u8 arg2, int arg3) {
    GetSkill20C(arg2);
    GetSkillStr(arg2);
    u8 v1 = BdatGetU8ByTableKey("pc_arts", "st_val", mArtsId);
    u8 v2 = BdatGetU8ByTableKey("pc_arts", "grow_st_val", mArtsId);
    u32 cur = v1 + v2 * (mLevel - 1);
    char* str = BdatTouchStringCell("MNU_battle", "name", 0x52);
    char buf1[32];
    sprintf(buf1, "%d%s%d", 5, str, cur);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        u32 nxt = v1 + v2 * mLevel;
        char* str2 = BdatTouchStringCell("MNU_battle", "name", 0x52);
        sprintf(buf1, "%d%s%d", 5, str2, nxt);
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
        if (cur != nxt) {
            PaneMatSetTevColorsByName(mpNextLayout, buf2, &sArtsChangeColorA, &sArtsChangeColorB);
        }
    }
}

// First special value with one decimal.
void CArtsInfo::FmtRowSpVal1Decimal(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    s16 r = BdatGetS16ByTableKey("pc_arts", "sp_val1", mArtsId);
    float d = r;
    char buf1[32];
    sprintf(buf1, "%s%.1f%s", s1, d, s2);
    SjisDotToCommaEU(buf1);
    DotToCommaDE(arg2, buf1);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// Second special value.
void CArtsInfo::FmtRowSpVal2(u8 arg2, int arg3) {
    char* s1 = GetSkill20C(arg2);
    char* s2 = GetSkillStr(arg2);
    s16 r = BdatGetS16ByTableKey("pc_arts", "sp_val2", mArtsId);
    char buf1[32];
    sprintf(buf1, "%s%d%s", s1, r, s2);
    char buf2[32];
    sprintf(buf2, "txt_value%02d_02", arg3 + 2);
    LayoutSetTextBoxText(mpLayout, buf2, buf1, 0);
    if (mLevel < 0xA) {
        LayoutSetTextBoxText(mpNextLayout, buf2, buf1, 0);
    }
}

// In German the value of a tag with text 0x4F gets a decimal comma. Skips the second byte of Shift-JIS characters.
void CArtsInfo::DotToCommaDE(u32 arg2, char* str) {
    if (CDeviceSC::getLanguage() != 5) return;

    if (BdatGetU8Direct(mTagBdat, "tagFS", arg2) != 0x4f) return;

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

void CArtsInfo::Refresh() {
    if (mpLayout == nullptr || mArtsBdat == 0 || mTagBdat == 0) {
        return;
    }
    mReady = 1;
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
        if (battleFont02 != 0) {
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
                      BdatTouchStringCell("MNU_battle", "name", 47), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_rd_ap",
                      BdatTouchStringCell("MNU_battle", "name", 23), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_slct01",
                      BdatTouchStringCell("MNU_battle", "name", 49), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_slct02",
                      BdatTouchStringCell("MNU_battle", "name", 50), 0);
        char* closeText = BdatTouchStringCell("MNU_kyeassign", "help", 43);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", closeText, 0);

        const char* detailPane = cf::CfGameManager::isClassicController(-1)
                                     ? "fileID_2"
                                     : "fileID_1";
        char* resName = MakeTplNameSysFile(
            BdatGetU16ByTableKey("MNU_kyeassign", detailPane, 43));
        TPLPalette* tpl = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, resName, 0);
        if (tpl != 0) {
            PaneSetTexPaletteByName(mpLayout, "pic_btn00", tpl);
            u16 width = tpl->descriptorArray->textureHeader->width;
            u16 height = tpl->descriptorArray->textureHeader->height;
            nw4r::lyt::Pane* btnPane = mpLayout->GetRootPane()->FindPaneByName("pic_btn00", true);
            if (btnPane != 0) {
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

        if (battleFont02 != 0) {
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

        sArtsPaneTevColorA = PaneMatGetS16Quad(pane, 0);
        sArtsPaneTevColorB = PaneMatGetS16Quad(pane, 1);

        // The change colours keep the pane's original alpha.
        sArtsChangeColorA.a = sArtsPaneTevColorA.a;
        sArtsChangeColorB.a = sArtsPaneTevColorB.a;

        mCursor = CCur18(CUICfManager::getArcResourceAccessor());
        mCursor.initLayout();
        BindAllPanes();
        Refresh();
        mArcFile = 0;
        mMemRegion.validateHeap();
        return true;
    }

    if (mBdatFile == event->mFileHandle) {
        u8* data = mBdatFile->getData();
        CBdat::setBdatEntry(2, data);
        mArtsBdat = CBdat::getInstance()->getFP("MNU_arts");
        mTagBdat = CBdat::getInstance()->getFP("MNU_arts_tag");
        Refresh();
        mBdatFile = 0;
        return true;
    }
    return false;
}
