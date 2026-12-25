
#pragma push
#pragma optimize_for_size off
#include <nw4r/lyt/material.h>
#include <nw4r/ut/ut_PackedFont.h>
#pragma pop

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include <cstring>
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"

#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

static const char itemBoxRankE[] = "percent_E"; // name-guess
static const char itemBoxRankD[] = "percent_D";
static const char itemBoxRankC[] = "percent_C";
static const char itemBoxRankB[] = "percent_B";
static const char itemBoxRankA[] = "percent_A";
static const char itemBoxRankS[] = "percent_S";

CColorS10 itemBoxInfo_labelNeutralTop(0);
CColorS10 itemBoxInfo_labelNeutralBottom(0);
CColorS10 itemBoxInfo_labelUpTop(0x25, 0x8a, 0xce, 0);
CColorS10 itemBoxInfo_labelUpBottom(0x25, 0x8a, 0xce, 0);
CColorS10 itemBoxInfo_labelDownTop(0xd2, 0x28, 0x14, 0);
CColorS10 itemBoxInfo_labelDownBottom(0xd2, 0x28, 0x14, 0);
CColorS10 itemBoxInfo_labelSpecialTop(0x1f, 0xb0, 0x1a, 0);
CColorS10 itemBoxInfo_labelSpecialBottom(0x1f, 0xb0, 0x1a, 0);
CColorS10 itemBoxInfo_valueNeutralTop(0);
CColorS10 itemBoxInfo_valueNeutralBottom(0);
CColorS10 itemBoxInfo_valueUpTop(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxInfo_valueUpBottom(0x25, 0x8a, 0xce, 0);
CColorS10 itemBoxInfo_valueDownTop(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxInfo_valueDownBottom(0xd2, 0x28, 0x14, 0);
CColorS10 itemBoxInfo_valueSpecialTop(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxInfo_valueSpecialBottom(0x1f, 0xa6, 0x1a, 0);
CColorS10 itemBoxInfo_slotLabelTop(0);
CColorS10 itemBoxInfo_slotLabelBottom(0);
CColorS10 itemBoxInfo_slotValueTop(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxInfo_slotValueBottom(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxInfo_nameLabelTop(0);
CColorS10 itemBoxInfo_nameLabelBottom(0);
CColorS10 itemBoxInfo_nameValueTop(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxInfo_nameValueBottom(0x80, 0x80, 0x80, 0);

#include "decomp.h"

#include "monolib/util.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include <nw4r/db/db_assert.h>
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include <new>
#include "kyoshin/CUICfManager.hpp"

namespace nw4r { namespace lyt { class Layout; class DrawInfo; class AnimTransform; } }

// Text of an item's effect: $1 in the caption stands for the value, $2 for the chance at
// the item's rank (columns percent_E to percent_S).
char* CItemBoxPage::GetItemName(u8 index) {
    if (index >= 12) return NULL;
    BdatHeader* skills;
    u16 item_id = mItemIds[index];
    if (item_id == 0) return NULL;
    u8 category = mRanks[index];
    s16 val = mValues[index];
    skills = ::cf::CfBdat::spBtlSkillListFileData;
    char buf[0x20];
    sprintf(buf, "%d", val);
    u8 fmt = BdatGetU8Direct(skills, "rvs_type", item_id);
    char* name = BdatGetPtrDirect(skills, "rvs_caption", item_id);
    sprintf(mText.mName, "%s", name);
    u8 spaced = IsPercentSpacedLanguage();
    char* scan = mText.mName;
    while (*scan) {
        if (*scan == '$') {
            char tmp[0x20];
            memset(tmp, 0, sizeof(tmp));
            switch (*++scan) {
            case '1':
                scan++;
                switch (fmt) {
                    case 1: sprintf(tmp, "<col=red>%s<col=def>", buf); break;
                    case 2: sprintf(tmp, "<col=red>%s<col=def>", buf); break;
                    case 3:
                        if (spaced) sprintf(tmp, "<col=red>%s %%<col=def>", buf);
                        else sprintf(tmp, "<col=red>%s%%<col=def>", buf);
                        break;
                    case 4:
                        if (spaced) sprintf(tmp, "<col=red>%s %%<col=def>", buf);
                        else sprintf(tmp, "<col=red>%s%%<col=def>", buf);
                        break;
                }
                break;
            case '2': {
                scan++;
                const char* columns[7] = {
                    "", itemBoxRankE, itemBoxRankD, itemBoxRankC, itemBoxRankB, itemBoxRankA, itemBoxRankS
                };
                u8 r = BdatGetU8Direct(skills, columns[category], item_id);
                if (spaced) sprintf(tmp, "<col=red>%d %%<col=def>", r);
                else sprintf(tmp, "<col=red>%d%%<col=def>", r);
                break;
            }
            }
            // Put the text in place of the two-character tag.
            u32 len = 0;
            while (tmp[len++] != '\0') {}
            char tailBuf[0x80];
            sprintf(tailBuf, "%s", scan);
            scan -= 2;
            sprintf(scan, "%s", tmp);
            scan += len - 1;
            sprintf(scan, "%s", tailBuf);
        } else if ((0x81 <= *scan && *scan <= 0x9F) || (0xE0 <= *scan && *scan <= 0xEF)) {
            scan += 2;
        } else {
            scan += 1;
        }
    }
    return mText.mName;
}

CItemBoxInfo::CItemBoxInfo(u8 kind, u16 mode)
    : mFileHandle1(NULL), mFileHandle2(NULL), mArcResAcc(NULL), mTexArcResAcc(NULL), mpLayout(NULL),
      mAnimIn(NULL), mAnimInfoIn(NULL),
      mSlotPane0(NULL), mSlotPane1(NULL), mSlotPane2(NULL), mSlotPane3(NULL), mSlotPane4(NULL),
      mSlotPane5(NULL), mSlotPane6(NULL), mSlotPane7(NULL), mSlotPane8(NULL), mSlotPane9(NULL),
      mSlotPane10(NULL), mSlotPane11(NULL), mSlotPane12(NULL), mSlotPane13(NULL), mSlotPane14(NULL),
      mSlotPane15(NULL), mSlotPane16(NULL), mSlotPane17(NULL), mSlotPane18(NULL), mSlotPane19(NULL),
      mActive(0), mState(0), mCurrent(0), mVisible(1),
      mKind(kind), mMode(mode), mFlagAE(0) {
    mPage.Reset();
}

// Reads every slot and does nothing with it; both box classes run it at the end of their constructor.
void CItemBoxPage::Reset() {
    for (int i = 0; i < 12; i++) {
        (void)mItemIds[i];
    }
}

CItemBoxInfo::~CItemBoxInfo() {}

void CItemBoxInfo::LoadFiles() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    CFileHandle* fh1 = CDeviceFile::readFile(handle, "menu/jp/ItemBoxInfo.arc", this, 0, 0);
    mFileHandle1 = fh1;
    CDeviceFile::setHandleTailAlloc(fh1);
    handle = mtl::MemManager::getHandleMEM2();
    CFileHandle* fh2 = CDeviceFile::readFile(handle, "menu/jp/tpl/CrystalIcon.arc", this, 0, 0);
    mFileHandle2 = fh2;
    CDeviceFile::setHandleTailAlloc(fh2);
}

void CItemBoxInfo::UpdateAnims() {
    if (mActive != 0) {
        switch (mState) {
            case STATE_OPENING: OpenPhase1(); break;
            case STATE_OPENING_INFO: OpenPhase2(); break;
            case STATE_CLOSING_INFO: ClosePhase1(); break;
            case STATE_CLOSING: ClosePhase2(); break;
        }
        mpLayout->Animate(0);
    }
}

void CItemBoxInfo::DrawLayout(nw4r::lyt::DrawInfo* drawInfo) {
    if (mActive != 0) {
        drawLayout(mpLayout, drawInfo, 0, 1);
    }
}

void CItemBoxInfo::UnloadFiles() {
    closeFileHandle(&mFileHandle1);
    closeFileHandle(&mFileHandle2);
    mActive = 0;
    if (mpLayout != 0) {
        delete mpLayout;
        mpLayout = 0;
    }
    mAnimIn = 0;
    mAnimInfoIn = 0;
    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mTexArcResAcc);
    mArcResAcc = 0;
    mTexArcResAcc = 0;
    mRegion1.deleteRegion();
    mRegion2.deleteRegion();
}
u32 CItemBoxInfo::GetState() {
    return mCurrent;
}

void CItemBoxInfo::Open() {
    if (mState != STATE_CLOSED) return;
    mState = STATE_OPENING;
    mVisible = 0;
    StampSlotTex();
}

void CItemBoxInfo::Close() {
    if (mState == STATE_OPEN) {
        mState = STATE_CLOSING_INFO;
        mVisible = 0;
    }
}

// Shows the parameter block that belongs to the item type.
void CItemBoxInfo::HidePanes(u16 category) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_30", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_60", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_80", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_700", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_eth", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_infbcln01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_infbcln700", true)->SetVisible(false);
    if (mKind == 4) {
        if (mFlagAE == 0) {
            mpLayout->GetRootPane()->FindPaneByName("nul_para_700", true)->SetVisible(true);
            mpLayout->GetRootPane()->FindPaneByName("nul_infbcln700", true)->SetVisible(true);
        } else {
            mpLayout->GetRootPane()->FindPaneByName("nul_infbcln01", true)->SetVisible(true);
            switch (category) {
            case ITEM_KIND_WEAPON:
                mpLayout->GetRootPane()->FindPaneByName("nul_para_01", true)->SetVisible(true);
                mpLayout->GetRootPane()->FindPaneByName("nul_eth", true)->SetVisible(true);
                break;
            case ITEM_KIND_GEM:
                mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(true);
                break;
            case ITEM_KIND_HEAD:
            case ITEM_KIND_BODY:
            case ITEM_KIND_ARM:
            case ITEM_KIND_WAIST:
            case ITEM_KIND_LEGG:
                mpLayout->GetRootPane()->FindPaneByName("nul_para_01", true)->SetVisible(true);
                mpLayout->GetRootPane()->FindPaneByName("nul_eth", true)->SetVisible(true);
                break;
            case ITEM_KIND_CRYSTAL:
                mpLayout->GetRootPane()->FindPaneByName("nul_para_30", true)->SetVisible(true);
                break;
            case ITEM_KIND_COLLECT:
                mpLayout->GetRootPane()->FindPaneByName("nul_para_60", true)->SetVisible(true);
                break;
            case ITEM_KIND_ARTS:
                mpLayout->GetRootPane()->FindPaneByName("nul_para_80", true)->SetVisible(true);
                break;
            }
        }
    } else {
        mpLayout->GetRootPane()->FindPaneByName("nul_infbcln01", true)->SetVisible(true);
        switch (category) {
        case ITEM_KIND_WEAPON:
            mpLayout->GetRootPane()->FindPaneByName("nul_para_01", true)->SetVisible(true);
            mpLayout->GetRootPane()->FindPaneByName("nul_eth", true)->SetVisible(true);
            break;
        case ITEM_KIND_GEM:
            mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(true);
            break;
        case ITEM_KIND_HEAD:
        case ITEM_KIND_BODY:
        case ITEM_KIND_ARM:
        case ITEM_KIND_WAIST:
        case ITEM_KIND_LEGG:
            mpLayout->GetRootPane()->FindPaneByName("nul_para_01", true)->SetVisible(true);
            mpLayout->GetRootPane()->FindPaneByName("nul_eth", true)->SetVisible(true);
            break;
        case ITEM_KIND_CRYSTAL:
            mpLayout->GetRootPane()->FindPaneByName("nul_para_30", true)->SetVisible(true);
            break;
        case ITEM_KIND_COLLECT:
            mpLayout->GetRootPane()->FindPaneByName("nul_para_60", true)->SetVisible(true);
            break;
        case ITEM_KIND_ARTS:
            mpLayout->GetRootPane()->FindPaneByName("nul_para_80", true)->SetVisible(true);
            break;
        }
    }
}

inline void CItemBoxPage::Clear() {
    float f = 0.0f;
    for (u8 i = 0; i < 12; i++) {
        mItemIds[i] = 0;
        nw4r::math::VEC3 temp(f, f, f);
        static_cast<nw4r::math::VEC3&>(mPos[i]) = temp;
    }
}

// Fills the box for an item: a candidate item counts before the plain id. Ends with
// the money line.
void CItemBoxInfo::SetItem(u16 itemOrTarget, CItemData* data, u32 canEquip) {
    mPage.Clear();
    if (mKind == 4) {
        SetupDetail(itemOrTarget, data, canEquip);
    }
    CItemData* item = data != NULL ? data : NULL;
    u16 id = item != NULL ? item->mWord.mId : 0;
    u16 slot = mKind == 4 ? id : itemOrTarget;
    int kind = (u8)BdatGetItemType(slot);
    if (item != NULL && (item->IsKind9State2() != 0 || item->IsKind9State3())) {
        kind = 9;
    }
    switch (kind) {
    case ITEM_KIND_WEAPON:
        RenderKind2(slot, data, (u16)(mKind > 2 ? (s32)itemOrTarget : -1));
        break;
    case ITEM_KIND_GEM:
        RenderKind3(slot, data, (u16)(mKind > 2 ? (s32)itemOrTarget : -1));
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        RenderDetail(slot, data, (u16)(mKind > 2 ? (s32)itemOrTarget : -1));
        break;
    case ITEM_KIND_CRYSTAL:
        RenderSlotList(slot, data);
        break;
    case ITEM_KIND_COLLECT:
        RenderLabels(slot);
        break;
    case ITEM_KIND_ARTS:
        RefreshSlotRows(slot);
        break;
    default:
        SetupSlotPanes();
        ResetRowPanes();
        ClearTripleRows();
        ApplySelColors();
        ClearQuadTexts();
        ClearPairTexts();
        ClearSlotTexts();
        break;
    }
    char* label = BdatTouchStringCell("MNU_item", "name", 3);
    ml::FixStr<32> text;
    text.format("%d%s", CItemBlock::getMoney(), label);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_gold01_00",
                  text.c_str(), NULL);
}
//

void CItemBoxInfo::SetNamedText(int index, char* text) {
    char buf[0x20];
    sprintf(buf, "txt_excange%02d", index);
    LayoutSetTextBoxFmtValue(mpLayout, buf, text, 0);
}

nw4r::math::VEC3 CItemBoxInfo::GetSlotPos(u8 index) {
    char buf[0x20];
    sprintf(buf, "pic_pcbs%02d", index + 1);
    nw4r::lyt::Pane* root = mpLayout->GetRootPane();
    nw4r::math::VEC3 pos = ScalePaneWorldPos(root->FindPaneByName(buf, true),
                      root->FindPaneByName("nul_proportion", true), root);
    return pos;
}

void CItemBoxInfo::SetCounts(u8 count, u8 total) {
    if (mpLayout != 0) {
        setLayoutTextBoxNumber(mpLayout, "txt_scnd01", count);
        setLayoutTextBoxNumber(mpLayout, "txt_scnd03", total);
    }
}

void CItemBoxInfo::SetResultPane(bool visible) {
    if (mpLayout == 0) return;
    nw4r::lyt::Pane* child = mpLayout->GetRootPane();
    nw4r::lyt::Pane* result = child->FindPaneByName("nul_scnd", true);
    result->SetVisible(visible);
}

void CItemBoxInfo::OpenPhase1() {
    float arg = 1.0f;
    if (advanceAnimTransform(mAnimIn, arg) != 0) {
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimInfoIn, true);
        mState = STATE_OPENING_INFO;
    }
}

void CItemBoxInfo::OpenPhase2() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = STATE_OPEN;
        mVisible = 1;
    }
}

void CItemBoxInfo::ClosePhase1() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mState = STATE_CLOSING;
    }
}

void CItemBoxInfo::ClosePhase2() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mVisible = 1;
        mState = STATE_CLOSED;
    }
}

CItemBoxCompRecord CItemBoxInfo::BuildCmpRecord(u16 itemId) {
    BdatHeader* global = ::cf::CfBdat::getItmWpnList();
    BdatGetItemType(itemId);
    u16 v2 = BdatGetItemId(itemId);
    CItemBoxCompRecord rec;
    rec.s2C = BdatGetU16Direct(global, "dmg_low", v2);
    rec.s2E = BdatGetU16Direct(global, "dmg_hi", v2);
    rec.s30 = BdatGetU8Direct(global, "arm_phy", v2);
    rec.s32 = BdatGetU8Direct(global, "arm_eth", v2);
    rec.s34 = BdatGetU8Direct(global, "att_lev", v2);
    rec.f38 = BdatGetU8Direct(global, "speed", v2) / 10.0f;
    rec.s3C = BdatGetU8Direct(global, "grd_rate", v2);
    if (BdatGetU8Direct(global, "flag", v2) & 4) {
        cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
        u16 r = lookup->getTableLevel();
        rec.s2C = 1.4f * (f32)(rec.s2C * r);
        u32 artsWord2 = lookup->getTableLevel();
        rec.s2E = (s16)(1.5f * (f32)(rec.s2E * (u16)artsWord2));
        if (rec.s2C >= 999) rec.s2C = 999;
        if (rec.s2E >= 999) rec.s2E = 999;
    }
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 slot = getPartyPcId(i);
        char buf[0x20];
        sprintf(buf, "equip_pc%d", (u8)slot);
        // Member 11 may use weapon 0x4C although the table does not say so.
        rec.flags[0][(u8)i] = BdatGetU8Direct(global, buf, v2) != 0;
        if ((u8)slot == 0xb && v2 == 0x4c) rec.flags[0][(u8)i] = 1;
        if (rec.flags[0][(u8)i] == 0) continue;
        rec.f38 += getAttackInterval((u8)slot);
        cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)slot);
        CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, lookup->equip.items[5]);
        if (item == NULL || item->mBits == 0) continue;
        u32 cat = BdatGetItemId(item->mWord.mId);
        u16 a = BdatGetU16Direct(global, "dmg_low", cat);
        u16 b = BdatGetU16Direct(global, "dmg_hi", cat);
        f32 ratio = (f32)(BdatGetU8Direct(global, "speed", cat) / 10.0f);
        f32 slotRatio = calcDamageRate((u32)a, (u32)b, 0, ratio);
        u8 armPhy = BdatGetU8Direct(global, "arm_phy", cat);
        u8 armEth = BdatGetU8Direct(global, "arm_eth", cat);
        if (rec.blendScore > slotRatio) rec.flags[1][(u8)i] = 1;
        else if (rec.blendScore < slotRatio) rec.flags[1][(u8)i] = 2;
        else rec.flags[1][(u8)i] = 0;
        if (rec.s30 > armPhy) rec.flags[2][(u8)i] = 1;
        else if (rec.s30 < armPhy) rec.flags[2][(u8)i] = 2;
        else rec.flags[2][(u8)i] = 0;
        if (rec.s32 > armEth) rec.flags[3][(u8)i] = 1;
        else if (rec.s32 < armEth) rec.flags[3][(u8)i] = 2;
        else rec.flags[3][(u8)i] = 0;
    }
    rec.blendScore = calcDamageRate((u16)rec.s2C, (u16)rec.s2E, 0, rec.f38);
    return rec;
}
CItemBoxSlotFlags CItemBoxInfo::BuildSlotFlags(u16 item) {
    CItemBoxSlotFlags rec;
    if (item == 0) {
        memset(&rec, 0, 0x1C);
        return rec;
    }
    BdatHeader* global = ::cf::CfBdat::getItmEquipList();
    u16 type = BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    rec.v[0] = BdatGetU8Direct(global, "arm_phy", id);
    rec.v[1] = BdatGetU8Direct(global, "arm_eth", id);
    rec.v[2] = BdatGetU8Direct(global, "eva_rate", id);
    u8 reqKind = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", id);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 slot = getPartyPcId(i);
        char buf[0x20];
        sprintf(buf, "pc%d", (u8)slot);
        rec.equipable[(u8)i] = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, buf, id) != 0;
        if (rec.equipable[(u8)i] == 0) continue;
        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry((u8)slot);
        cf::CActorParamStatusTable* counters = &member->mStatusTable;
        // Medium and heavy armour also need the member's skill for it.
        if ((u8)reqKind == 3) {
            if (counters->TestBit(0x85) == 0) {
                rec.equipable[(u8)i] = 0;
                continue;
            }
        } else if ((u8)reqKind == 2) {
            if (counters->TestBit(0x84) == 0) {
                rec.equipable[(u8)i] = 0;
                continue;
            }
        }
        s16 value = -1;
        switch ((u16)type) {
            case ITEM_KIND_HEAD: value = member->equip.items[0]; break;
            case ITEM_KIND_BODY: value = member->equip.items[1]; break;
            case ITEM_KIND_ARM: value = member->equip.items[2]; break;
            case ITEM_KIND_WAIST: value = member->equip.items[3]; break;
            case ITEM_KIND_LEGG: value = member->equip.items[4]; break;
        }
        if (value < 0) continue;
        CItemData* equipped = CItemBlock::getKindItem((u16)type, value);
        if (equipped == NULL || equipped->mBits == 0) continue;
        u32 cat = BdatGetItemId(equipped->mWord.mId);
        u8 n1 = BdatGetU8Direct(global, "arm_phy", cat);
        u8 n2 = BdatGetU8Direct(global, "arm_eth", cat);
        if (rec.v[0] > n1) rec.cmp0[(u8)i] = 1;
        else if (rec.v[0] < n1) rec.cmp0[(u8)i] = 2;
        else rec.cmp0[(u8)i] = 0;
        if (rec.v[1] > n2) rec.cmp1[(u8)i] = 1;
        else if (rec.v[1] < n2) rec.cmp1[(u8)i] = 2;
        else rec.cmp1[(u8)i] = 0;
    }
    return rec;
}
CItemBoxNameRecord CItemBoxInfo::BuildNameRec(u16 itemId, CItemData* data) {
    u16 cat;
    u32 wide;
    CItemData* item = data != NULL ? data : NULL;
    BdatHeader* gd8 = ::cf::CfBdat::spBtlSkillListFileData;
    if (data == NULL) {
        BdatGetItemType(itemId);
    }
    if (data != NULL) {
        CItemImpl* inst = item->getImpl();
        cat = inst->getSkillId(item);
    } else {
        cat = BdatGetItemId(itemId);
    }
    u32 count;
    if (data != NULL) {
        CItemImpl* inst = item->getImpl();
        count = (u16)inst->getRank(item);
    } else {
        count = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", itemId);
    }
    CItemBoxNameRecord rec;
    rec.rank = (u8)count;
    rec.rankName = BdatTouchStringCell("MNU_item", "name", 0x1e - ((u8)count - 1));
    char* s2 = BdatTouchStringCell("MNU_shop", "name", 0xf);
    if (data != NULL) {
        CItemImpl* inst = item->getImpl();
        sprintf(rec.value, "%d", inst->getSkillValue(item));
    } else {
        sprintf(rec.value, "%s", s2);
    }
    rec.valueType = BdatGetU8Direct(gd8, "rvs_type", (u16)cat);
    rec.element = BdatGetU8Direct(gd8, "atr_type", (u16)cat);
    rec.color = 0xFFFFFFFF;
    switch (rec.element) {
        case cf::ELEMENT_FIRE: rec.color = 0xFF0000FF; break;
        case cf::ELEMENT_WATER: rec.color = 0x0000FFFF; break;
        case cf::ELEMENT_ELECTRIC: rec.color = 0xFFFF00FF; break;
        case cf::ELEMENT_ICE: rec.color = 0x00FFFFFF; break;
        case cf::ELEMENT_WIND: rec.color = 0x00FF00FF; break;
        case cf::ELEMENT_EARTH: rec.color = 0x775544FF; break;
    }
    sprintf(rec.text, "%s",
            BdatGetPtrDirect(gd8, "rvs_caption", (u16)cat));
    wide = 1;
    if (CDeviceSC::getLanguage() != SC_LANG_FR) {
        if (CDeviceSC::getLanguage() != SC_LANG_DE) {
            wide = 0;
        }
    }
    char* cur = rec.text;
    while (*cur != 0) {
        if (*cur == '$') {
            char tagText[0x20];
            memset(tagText, 0, sizeof(tagText));
            switch (*++cur) {
            case '1':
                cur++;
                switch (rec.valueType) {
                    case CItemBoxNameRecord::VALUE_NUMBER: sprintf(tagText, "<col=red>%s<col=def>", rec.value); break;
                    case CItemBoxNameRecord::VALUE_NUMBER_2: sprintf(tagText, "<col=red>%s<col=def>", rec.value); break;
                    case CItemBoxNameRecord::VALUE_PERCENT:
                        if (wide) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                    case CItemBoxNameRecord::VALUE_PERCENT_2:
                        if (wide) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                }
                break;
            case '2': {
                cur++;
                const char* labels[7] = { "", itemBoxRankS, itemBoxRankA, itemBoxRankB,
                                          itemBoxRankC, itemBoxRankD, itemBoxRankE };
                u8 r = BdatGetU8Direct(gd8, labels[rec.rank], (u16)cat);
                if (wide) sprintf(tagText, "<col=red>%d %%<col=def>", r);
                else sprintf(tagText, "<col=red>%d%%<col=def>", r);
                break;
            }
            }
            // Put the text in place of the two-character tag.
            u32 len = 0;
            while (tagText[len++] != '\0') {}
            char rest[0x80];
            sprintf(rest, "%s", cur);
            cur -= 2;
            sprintf(cur, "%s", tagText);
            cur += len - 1;
            sprintf(cur, "%s", rest);
        } else if ((0x81 <= *cur && *cur <= 0x9F) || (0xE0 <= *cur && *cur <= 0xEF)) {
            cur += 2;
        } else {
            cur += 1;
        }
    }
    return rec;
}

CItemBoxLabelRec CItemBoxInfo::GetLabelRec(u16 item) {
    BdatHeader* tbl = ::cf::CfBdat::spItmCollectListFileData;
    BdatGetItemType(item);
    u16 cat = BdatGetItemId(item);
    CItemBoxLabelRec r;
    r.type = BdatGetU8Direct(tbl, "type", cat);
    r.typeName = BdatTouchStringCell("MNU_collect", "name", r.type);
    r.mapId = BdatGetU8Direct(tbl, "mapID", cat);
    if (r.mapId == 0x1A) {
        r.mapName = BdatTouchStringCell("MNU_collect", "name", 0x14);
    } else {
        r.mapName = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", r.mapId);
    }
    return r;
}

CItemBoxSelRec CItemBoxInfo::BuildSelRec(u16 item) {
    BdatHeader* global = ::cf::CfBdat::spItmArtsListFileData;
    BdatGetItemType(item);
    u16 v2 = BdatGetItemId(item);
    CItemBoxSelRec rec;
    rec.category = BdatGetU8Direct(global, "memory_type", v2);
    u8 count = BdatGetU8Direct(global, "pc_type", v2);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 a = getPartyPcId(i);
        rec.selected[(u8)i] = a == (u8)count;
    }
    u8 key = BdatGetU8Direct(global, "get_arts", v2);
    u8 val = BdatGetU8ByTableKey("pc_arts", "idx", (u8)key);
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)count);
    u8 cat = (u8)lookup->getCurrentRowKey();
    rec.learned = 0;
    cf::CtrlObjectParamArtsState* entry = &lookup->artsTable.rows[cat].arts[val];
    switch (rec.category) {
        case CItemBoxSelRec::ITEM_SEL_CATEGORY_1: if (entry->mLevel != 0) rec.learned = 1; break;
        case CItemBoxSelRec::ITEM_SEL_CATEGORY_2: if ((entry->mFlags >> 7) & 1) rec.learned = 1; break;
        case CItemBoxSelRec::ITEM_SEL_CATEGORY_3: if ((entry->mFlags >> 6) & 1) rec.learned = 1; break;
    }
    return rec;
}
CItemBoxSlotRecord1 CItemBoxInfo::BuildSlotRec(u16 item, CItemData* data) {
    CItemData* p;
    if (data != NULL)
        p = data;
    else
        p = NULL;
    BdatGetItemType(item);
    BdatGetItemId(item);
    u32 rank = p->getImpl()->getRank(p);
    CItemBoxSlotRecord1 rec;
    rec.rank = rank;
    rec.rankName = BdatTouchStringCell("MNU_item", "name", 0x1e - ((u8)rank - 1));
    rec.count = 0;
    for (u32 i = 0; i < 4; i++) {
        u32 n = (u16)p->getImpl()->getSlotSkillId(p, (u8)i);
        if ((s32)n > 0) {
            rec.names[rec.count] =
                BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", n);
            rec.values[rec.count] = p->getImpl()->getSlotSkillValue(p, (u8)i);
            rec.skillIds[rec.count] = n;
            rec.count++;
        }
    }
    return rec;
}
void CItemBoxInfo::RenderKind2(u16 itemId, CItemData* data, u32 equipTarget) {
    SetupSlotPanes();
    CItemBoxCompRecord local = BuildCmpRecord(itemId);
    ml::FixStr<32> text;
    text.format("%d%s%d", local.s2C, BdatTouchStringCell("MNU_item", "name", 0xb), local.s2E);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", text.mString, 0);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", local.s30);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", local.s32);
    char* str7f = BdatTouchStringCell("MNU_item", "name", 0x7f);
    char* str80 = BdatTouchStringCell("MNU_item", "name", 0x80);
    if (local.s34 != 0) {
        text.format("%s%d%s", str7f, local.s34, str80);
    } else {
        text.format("%d%s", local.s34, str80);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", text.mString, 0);
    char* str7f_2 = BdatTouchStringCell("MNU_item", "name", 0x7f);
    char* str80_2 = BdatTouchStringCell("MNU_item", "name", 0x80);
    if (local.s3C != 0) {
        text.format("%s%d%s", str7f_2, local.s3C, str80_2);
    } else {
        text.format("%d%s", local.s3C, str80_2);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", text.mString, 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", 0);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotLabelTop, &itemBoxInfo_slotLabelBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotLabelTop, &itemBoxInfo_slotLabelBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotLabelTop, &itemBoxInfo_slotLabelBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotLabelTop, &itemBoxInfo_slotLabelBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotLabelTop, &itemBoxInfo_slotLabelBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 flag = local.flags[0][(u8)i];
        u32 color = flag != 0 ? 0xFFFFFFFF : 0x777777FF;
        char paneName[0x20];
        sprintf(paneName, "pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, paneName, color);
        // Only the alpha of the highlight colours.
        GXColorS10 dimA;
        dimA.r = dimA.g = dimA.b = 0;
        dimA.a = mColorA.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mColorB.a;
        GXColorS10 colors[2] = {
            flag ? mColorA : dimA,
            flag ? mColorB : dimB,
        };
        sprintf(paneName, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneName, true);
        if (pane != NULL) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (flag != 0 && data != NULL) {
            u8 slot = (u8)getPartyPcId((u8)i);
            if (slot != 0) {
                cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(slot);
                CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, member->equip.items[5]);
                if (item != NULL && item->mBits != 0 && data == item) {
                    char label[0x20];
                    sprintf(label, "pic_eq%02d", (u8)i + 1);
                    u8 otherSlot = getPartyPcId((equipTarget >> 8) & 0xFF);
                    TPLPalette* tex;
                    if ((s32)slot == (s32)otherSlot) {
                        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", NULL));
                    } else {
                        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", NULL));
                    }
                    if (tex == NULL) {
                        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
                    }
                    if (tex != NULL) {
                        PaneSetTexPaletteByName(mpLayout, label, tex);
                    }
                }
            }
        }
    }
    RenderTripleRows(itemId, data);
}

void CItemBoxInfo::RenderDetail(u16 itemId, CItemData* record, u32 equipTarget) {
    ResetRowPanes();
    CItemBoxSlotFlags flags = BuildSlotFlags(itemId);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", "", 0);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", flags.v[0]);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", flags.v[1]);
    setLayoutTextBoxNumber(mpLayout, "txt_value22", flags.v[2]);
    BdatHeader* equipList = ::cf::CfBdat::spItmEquipListFileData;
    u8 v1 = BdatGetU8Direct(equipList, "arm_type", BdatGetItemId(itemId));
    char* s1;
    switch (v1) {
        case 3: s1 = BdatTouchStringCell("MNU_item", "name", 0x32); break;
        case 2: s1 = BdatTouchStringCell("MNU_item", "name", 0x31); break;
        case 1: s1 = BdatTouchStringCell("MNU_item", "name", 0x30); break;
        case 4: case 5: case 6: case 7: case 8:
        case 9: case 10: case 11: case 12: case 13:
            s1 = BdatTouchStringCell("MNU_item", "name", 0x2e); break;
        default: s1 = 0; break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", s1, 0);
    char* s2 = NULL;
    switch (v1) {
        case 4: s2 = BdatTouchStringCell("pc_arts", "name", 0x77); break;
        case 5: s2 = BdatTouchStringCell("pc_arts", "name", 0x78); break;
        case 6: s2 = BdatTouchStringCell("pc_arts", "name", 0x79); break;
        case 7: s2 = BdatTouchStringCell("pc_arts", "name", 0x7a); break;
        case 8: s2 = BdatTouchStringCell("pc_arts", "name", 0x7b); break;
        case 9: s2 = BdatTouchStringCell("pc_arts", "name", 0x7c); break;
        case 10: s2 = BdatTouchStringCell("pc_arts", "name", 0x7d); break;
        case 11: s2 = BdatTouchStringCell("pc_arts", "name", 0x7e); break;
        case 12: s2 = BdatTouchStringCell("pc_arts", "name", 0x7f); break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", s2, 0);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotLabelTop, &itemBoxInfo_slotLabelBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotLabelTop, &itemBoxInfo_slotLabelBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotLabelTop, &itemBoxInfo_slotLabelBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_slotLabelTop, &itemBoxInfo_slotLabelBottom);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 flag = flags.equipable[(u8)i];
        u32 color = flag != 0 ? 0xFFFFFFFF : 0x777777FF;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, buf, color);
        GXColorS10 dimA;
        dimA.r = dimA.g = dimA.b = 0;
        dimA.a = mColorA.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mColorB.a;
        GXColorS10 colors[2] = {
            flag ? mColorA : dimA,
            flag ? mColorB : dimB,
        };
        sprintf(buf, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != NULL) {
            nw4r::lyt::Material* mat = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                mat->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (flag == 0 || record == NULL) continue;
        int slot = getPartyPcId(i);
        if (slot == 0) continue;
        cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(slot);
        u16 cat = BdatGetItemType(itemId);
        s16 value = -1;
        switch (cat) {
            case ITEM_KIND_HEAD: value = lookup->equip.items[0]; break;
            case ITEM_KIND_BODY: value = lookup->equip.items[1]; break;
            case ITEM_KIND_ARM: value = lookup->equip.items[2]; break;
            case ITEM_KIND_WAIST: value = lookup->equip.items[3]; break;
            case ITEM_KIND_LEGG: value = lookup->equip.items[4]; break;
        }
        CItemData* r = CItemBlock::getKindItem((u16)cat, value);
        if (r == NULL || r->mBits == 0 || record != r) continue;
        char buf2[0x20];
        sprintf(buf2, "pic_eq%02d", (u8)i + 1);
        int curSlot = getPartyPcId((equipTarget >> 8) & 0xFF);
        TPLPalette* tex;
        if (slot == (u8)curSlot) {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", NULL));
        } else {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", NULL));
        }
        if (tex == NULL) {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
        }
        if (tex != NULL) {
            PaneSetTexPaletteByName(mpLayout, buf2, tex);
        }
    }
    RenderTripleRows(itemId, record);
}
void CItemBoxInfo::RenderTripleRows(u16 itemId, CItemData* record) {
    ml::FixStr<32> text;
    ClearTripleRows();
    record = record != NULL ? record : NULL;
    if (record != NULL && record->mBits != 0) {
        u8 itemCount;
        u32 idx;
        u16 count = (u16)record->getImpl()->getSlotNum(record);
        u32 tag = nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE;
        for (u32 i = 0; i < 3; i++) {
            idx = (u8)i + 1;
            char buf[0x20];
            sprintf(buf, "pic_ethcol%02d", idx);
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
            if ((u8)i < count) {
                pane->SetVisible(true);
                s16 value;
                TPLPalette* tex;
                u16 itemVal = 0;
                itemCount = 0;
                value = 0;
                tex = NULL;
                s16 gemId = (s16)record->getImpl()->getSlotGemId(record, (u8)i);
                if (gemId != -1) {
                    CItemData* rec = CItemBlock::getKindItem(ITEM_KIND_GEM, gemId);
                    CItemBoxNameRecord rec2 = BuildNameRec(rec->mWord.mId, rec);
                    switch (rec2.element) {
                    case cf::ELEMENT_NONE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys00.tpl", NULL));
                        break;
                    case cf::ELEMENT_FIRE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys01.tpl", NULL));
                        break;
                    case cf::ELEMENT_WATER:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys02.tpl", NULL));
                        break;
                    case cf::ELEMENT_ELECTRIC:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys03.tpl", NULL));
                        break;
                    case cf::ELEMENT_ICE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys04.tpl", NULL));
                        break;
                    case cf::ELEMENT_WIND:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys05.tpl", NULL));
                        break;
                    case cf::ELEMENT_EARTH:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys06.tpl", NULL));
                        break;
                    }
                    if (rec2.value[0] == '0') {
                        sprintf(buf, "txt_ethvalue%02d", idx);
                        LayoutSetTextBoxFmtValue(mpLayout, buf, "", 0);
                    } else {
                        if (rec2.valueType != CItemBoxNameRecord::VALUE_NONE) {
                            if (rec2.valueType >= CItemBoxNameRecord::VALUE_PERCENT &&
                                rec2.valueType <= CItemBoxNameRecord::VALUE_PERCENT_2) {
                                text.format("%s%s", rec2.value, BdatTouchStringCell("MNU_item", "name", 0x21));
                            } else {
                                text.format("%s ", rec2.value);
                            }
                        } else {
                            text.format("%s ", rec2.value);
                        }
                        sprintf(buf, "txt_ethvalue%02d", idx);
                        LayoutSetTextBoxFmtValue(mpLayout, buf, text.c_str(), 0);
                    }
                    u16 skillId = rec->getImpl()->getSkillId(rec);
                    char* skillName = BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", skillId);
                    text.format("%s%s", skillName, rec2.rankName);
                    itemVal = rec->getImpl()->getSkillId(rec);
                    itemCount = (rec)->getRank();
                    value = (s16)rec->getImpl()->getSkillValue(rec);
                } else {
                    CItemRec* sub = record->getImpl()->getSlotGem(record, (u8)i);
                    if (sub != NULL && sub->mSlot.mEnabled != 0) {
                        char* label;
                        itemVal = sub->mSlot.mId;
                        BdatHeader* skillBdat = ::cf::CfBdat::spBtlSkillListFileData;
                        label = BdatTouchStringCell("MNU_item", "name", 0x1e - (sub->mWord.mRank - 1));
                        u8 st = BdatGetU8Direct(skillBdat, "atr_type", itemVal);
                        switch (st) {
                        case cf::ELEMENT_NONE:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys00.tpl", NULL));
                            break;
                        case cf::ELEMENT_FIRE:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys01.tpl", NULL));
                            break;
                        case cf::ELEMENT_WATER:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys02.tpl", NULL));
                            break;
                        case cf::ELEMENT_ELECTRIC:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys03.tpl", NULL));
                            break;
                        case cf::ELEMENT_ICE:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys04.tpl", NULL));
                            break;
                        case cf::ELEMENT_WIND:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys05.tpl", NULL));
                            break;
                        case cf::ELEMENT_EARTH:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys06.tpl", NULL));
                            break;
                        }
                        if ((s16)sub->mWord.mValue == 0) {
                            sprintf(buf, "txt_ethvalue%02d", idx);
                            LayoutSetTextBoxFmtValue(mpLayout, buf, "", 0);
                        } else {
                            u8 v2 = BdatGetU8Direct(skillBdat, "rvs_type", itemVal);
                            if (v2 != 0) {
                                if (v2 >= 3 && v2 <= 4) {
                                    text.format("%d%s", (s16)sub->mWord.mValue, BdatTouchStringCell("MNU_item", "name", 0x21));
                                } else {
                                    text.format("%d ", (s16)sub->mWord.mValue);
                                }
                            } else {
                                text.format("%d ", (s16)sub->mWord.mValue);
                            }
                            sprintf(buf, "txt_ethvalue%02d", idx);
                            LayoutSetTextBoxFmtValue(mpLayout, buf, text.c_str(), 0);
                        }
                        char* s = BdatGetPtrDirect(skillBdat, "name", itemVal);
                        text.format("%s%s", s, label);
                        itemCount = (u8)sub->mWord.mRank;
                        value = (s16)sub->mWord.mValue;
                    } else {
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys00.tpl", NULL));
                        text.format("%s", BdatTouchStringCell("MNU_item", "name", 0x2a));
                    }
                }
                sprintf(buf, "txt_eth%02d", idx);
                LayoutSetTextBoxFmtValue(mpLayout, buf, text.c_str(), 0);
                if (tex != NULL) PaneSetTexPalette(pane, tex);
                if (mKind != 4) {
                    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
                    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, pane2, mpLayout->GetRootPane());
                    if ((u8)i < 12) mPage.mItemIds[(u8)i] = itemVal;
                    if ((u8)i < 12) mPage.mKinds[(u8)i] = 3;
                    if ((u8)i < 12) mPage.mRanks[(u8)i] = itemCount;
                    if ((u8)i < 12) mPage.mValues[(u8)i] = value;
                    mPage.SetPos((u8)i, pos);
                }
            } else {
                pane->SetVisible(false);
            }
        }
    } else {
        BdatHeader* obj = LookupItemTypeTable(itemId);
        u16 cat = BdatGetItemId(itemId);
        int sel = (u8)BdatGetU8Direct(obj, "jwl_slot", cat);
        u32 tag = nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE;
        for (u32 i = 0; i < 3; i++) {
            nw4r::lyt::Pane* pane;
            u16 itemVal;
            u8 itemCount;
            u32 idx = (u8)i + 1;
            char buf2[0x20];
            sprintf(buf2, "pic_ethcol%02d", idx);
            pane = mpLayout->GetRootPane()->FindPaneByName(buf2, true);
            itemVal = 0;
            itemCount = 0;
            u8 val = 0;
            if ((int)(u8)i < sel) {
                pane->SetVisible(true);
                TPLPalette* tex = NULL;
                text.format("jwl_skill%d", idx);
                u16 nameId = BdatGetU16Direct(obj, text.c_str(), cat);
                if (nameId != 0) {
                    CItemBoxNameRecord rec3 = BuildNameRec(nameId, NULL);
                    switch (rec3.element) {
                    case cf::ELEMENT_NONE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys00.tpl", NULL));
                        break;
                    case cf::ELEMENT_FIRE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys01.tpl", NULL));
                        break;
                    case cf::ELEMENT_WATER:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys02.tpl", NULL));
                        break;
                    case cf::ELEMENT_ELECTRIC:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys03.tpl", NULL));
                        break;
                    case cf::ELEMENT_ICE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys04.tpl", NULL));
                        break;
                    case cf::ELEMENT_WIND:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys05.tpl", NULL));
                        break;
                    case cf::ELEMENT_EARTH:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys06.tpl", NULL));
                        break;
                    }
                    if (rec3.value[0] == '0') {
                        sprintf(buf2, "txt_ethvalue%02d", idx);
                        LayoutSetTextBoxFmtValue(mpLayout, buf2, "", 0);
                    } else {
                        if (rec3.valueType != CItemBoxNameRecord::VALUE_NONE) {
                            if (rec3.valueType >= CItemBoxNameRecord::VALUE_PERCENT &&
                                rec3.valueType <= CItemBoxNameRecord::VALUE_PERCENT_2) {
                                text.format("%s%s", rec3.value, BdatTouchStringCell("MNU_item", "name", 0x21));
                            } else {
                                text.format("%s ", rec3.value);
                            }
                        } else {
                            text.format("%s ", rec3.value);
                        }
                        sprintf(buf2, "txt_ethvalue%02d", idx);
                        LayoutSetTextBoxFmtValue(mpLayout, buf2, text.c_str(), 0);
                    }
                    char* s = BuildItemNameStr(nameId);
                    text.format("%s%s", s, rec3.rankName);
                    itemVal = BdatGetItemId(nameId);
                    itemCount = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", nameId);
                    val = (u8)BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", nameId);
                } else {
                    tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys00.tpl", NULL));
                    text.format("%s", BdatTouchStringCell("MNU_item", "name", 0x2a));
                }
                sprintf(buf2, "txt_eth%02d", idx);
                LayoutSetTextBoxFmtValue(mpLayout, buf2, text.c_str(), 0);
                if (tex != NULL) PaneSetTexPalette(pane, tex);
                if (mKind != 4) {
                    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
                    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, pane2, mpLayout->GetRootPane());
                    if ((u8)i < 12) mPage.mItemIds[(u8)i] = (s16)itemVal;
                    if ((u8)i < 12) mPage.mKinds[(u8)i] = 3;
                    if ((u8)i < 12) mPage.mRanks[(u8)i] = (u8)itemCount;
                    if ((u8)i < 12) mPage.mValues[(u8)i] = (s16)val;
                    mPage.SetPos((u8)i, pos);
                }
            } else {
                pane->SetVisible(false);
            }
        }
    }
}

__declspec(noinline) void CItemBoxPage::SetValue(unsigned char index, short value) { // noinline-ok: every compiler version tried inlines it
    if (index >= 12) return;
    mValues[index] = value;
}

void CItemBoxInfo::RefreshSlotRows(u16 itemId) {
    ApplySelColors();
    ResetRowPanes();
    CItemBoxSelRec local = BuildSelRec(itemId);
    const char* tbl = "MNU_item";
    const char* col = "name";
    u32 row = 0x2c;
    if (local.learned) row = 0x2b;
    char* label = BdatTouchStringCell(tbl, col, row);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", label, 0);
    u32 color;
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 flag = local.selected[(u8)i];
        color = 0x777777ff;
        if (flag) color = 0xFFFFFFFF;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, buf, color);
        // Only the alpha of the highlight colours.
        GXColorS10 dimA;
        dimA.r = dimA.g = dimA.b = 0;
        dimA.a = mColorA.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mColorB.a;
        GXColorS10 colors[2] = {
            flag ? mColorA : dimA,
            flag ? mColorB : dimB,
        };
        sprintf(buf, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != NULL) {
            nw4r::lyt::Material* material = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                material->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
    }
}
void CItemBoxInfo::RenderKind3(u16 itemId, CItemData* data, u32 equipTarget) {
    ClearQuadTexts();
    ResetRowPanes();
    CItemBoxNameRecord rec = BuildNameRec(itemId, data);

    LayoutSetTextBoxFmtValue(mpLayout, "txt_value50", rec.rankName, 0);
    ml::FixStr<32> caption;
    if ((s8)rec.value[0] == 0x30) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", "", 0);
    } else {
        if (rec.valueType != CItemBoxNameRecord::VALUE_NONE) {
            if (rec.valueType >= CItemBoxNameRecord::VALUE_PERCENT &&
                rec.valueType <= CItemBoxNameRecord::VALUE_PERCENT_2) {
                caption.format("%s%s", rec.value, BdatTouchStringCell("MNU_item", "name", 0x21));
            } else {
                caption.format("%s ", rec.value);
            }
        } else {
            caption.format("%s ", rec.value);
        }
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", caption.mString, 0);
    }

    CItemData* item = data != NULL ? data : NULL;
    const char* txt;
    if (data != NULL) {
        txt = item->getImpl()->getName(item);
    } else {
        txt = BuildItemNameStr(itemId);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para51", txt, 0);

    if (mKind != 4) {
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("txt_para51", true);
        nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, pane2, mpLayout->GetRootPane());
        u16 id;
        if (data != NULL) {
            id = item->getImpl()->getSkillId(item);
        } else {
            id = BdatGetItemId(itemId);
        }
        mPage.mItemIds[0] = id;
        mPage.mKinds[0] = (data != NULL) ? 3 : 9;
        mPage.mRanks[0] = (data != NULL)
            ? item->getRank()
            : 0;
        mPage.SetValue(0, (data != NULL)
            ? item->getImpl()->getSkillValue(item)
            : 0);
        mPage.SetPos(0, pos);
    }

    u16 cat;
    if (data != NULL) {
        cat = item->getImpl()->getSkillId(item);
    } else {
        cat = BdatGetItemId(itemId);
    }
    u8 st = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", (u16)cat);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para52",
                             BdatTouchStringCell("MNU_item", "name", (u8)st + 0x15), 0);

    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        caption.format("pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, caption.mString, -1);
        GXColorS10 colors[2] = { mColorA, mColorB };
        caption.format("pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(caption.mString, true);
        if (pane != NULL) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (data == NULL) continue;
        int slot = getPartyPcId(i);
        if (slot == 0) continue;
        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(slot);
        // Equipment kinds and the member's equipped ids, weapon first.
        u8 kinds[6] = { 2, 4, 5, 6, 7, 8 };
        s16 ids[6] = { member->equip.items[5], member->equip.items[0], member->equip.items[1],
                       member->equip.items[2], member->equip.items[3], member->equip.items[4] };
        for (u32 j = 0; (u8)j < 6; j++) {
            CItemData* cand = CItemBlock::getKindItem(kinds[(u8)j], ids[(u8)j]);
            if (cand == NULL || cand->mBits == 0) continue;
            u8 cnt = cand->getImpl()->getSlotNum(cand);
            for (u32 k = 0; (u8)k < cnt; k++) {
                int itemVal =
                    cand->getImpl()->getSlotGemId(cand, (u8)k);
                CItemData* hit = CItemBlock::getKindItem(ITEM_KIND_GEM, itemVal);
                if (hit == NULL || hit->mBits == 0 || data != hit) continue;
                caption.format("pic_eq%02d", (u8)i + 1);
                TPLPalette* tex;
                if (slot == getPartyPcId((equipTarget >> 8) & 0xFF)) {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", NULL));
                } else {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", NULL));
                }
                if (tex == NULL) {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
                }
                if (tex != NULL) {
                    PaneSetTexPaletteByName(mpLayout, caption.mString, tex);
                }
            }
        }
    }
}

void CItemBoxInfo::RenderLabels(u16 itemId) {
    ClearPairTexts();
    ResetRowPanes();
    CItemBoxLabelRec rec = GetLabelRec(itemId);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value60", rec.typeName, 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value61", rec.mapName, 0);
}

void CItemBoxInfo::RenderSlotList(u16 itemId, CItemData* data) {
    u8 slotState = 9;
    ClearSlotTexts();
    ResetRowPanes();
    CItemBoxSlotRecord1 cur = BuildSlotRec(itemId, data);
    ml::FixStr<32> text(false);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value30", cur.rankName, 0);
    for (u8 i = 0; i < cur.count; i++) {
        char buf[0x20];
        sprintf(buf, "txt_para%02d", i * 2 + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, buf, cur.names[i], 0);
        if (mKind != 4) {
            nw4r::lyt::Pane* pane =
                mpLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 =
                mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, pane2,
                          mpLayout->GetRootPane());
            {
                u16 v = cur.skillIds[i];
                if (i < 12) mPage.mItemIds[i] = v;
            }
            if (i < 12) mPage.mKinds[i] = slotState;
            nw4r::math::_VEC3 tmp = pos;
            if (i < 12) static_cast<nw4r::math::VEC3&>(mPage.mPos[i]) = static_cast<const nw4r::math::VEC3&>(tmp);
        }
        text.clear();
        sprintf(buf, "txt_value%02d", i + 0x1f);
        text.format("%d%s", cur.values[i],
                    BdatTouchStringCell("MNU_item", "name", 0x21));
        LayoutSetTextBoxFmtValue(mpLayout, buf, text.c_str(), 0);
    }
}
void CItemBoxInfo::SetupSlotPanes() {
    u32 idx;
    s16 zero = 0;
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value08", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value09", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", 0);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    for (u32 i = 0; (u8)i < getPartyCount(); i++) {
        idx = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", idx);
        PaneSetVtxColorByName(mpLayout, buf, 0x777777ff);
        GXColorS10 c0;
        c0.b = zero;
        c0.a = mColorA.a;
        c0.g = zero;
        c0.r = zero;
        GXColorS10 c1;
        c1.b = zero;
        c1.a = mColorB.a;
        c1.g = zero;
        c1.r = zero;
        GXColorS10 args[2] = {c0, c1};
        sprintf(buf, "pic_pcbs%02d", idx);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != NULL) {
            nw4r::lyt::Material* material = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                material->SetTevColor((u8)j, args[(u8)j]);
            }
        }
        sprintf(buf, "pic_eq%02d", idx);
        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
        if (tex != NULL) {
            PaneSetTexPaletteByName(mpLayout, buf, tex);
        }
    }
}
void CItemBoxInfo::ResetRowPanes() {
    u32 idx;
    s16 shade = 0;
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value08", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value09", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", 0);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    for (u32 i = 0; (u8)i < getPartyCount(); i++) {
        idx = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", idx);
        PaneSetVtxColorByName(mpLayout, buf, 0x777777ff);
        GXColorS10 colorA;
        colorA.b = shade;
        colorA.a = mColorA.a;
        colorA.g = shade;
        colorA.r = shade;
        GXColorS10 colorB;
        colorB.b = shade;
        colorB.a = mColorB.a;
        colorB.g = shade;
        colorB.r = shade;
        GXColorS10 args[2] = {colorA, colorB};
        sprintf(buf, "pic_pcbs%02d", idx);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != NULL) {
            nw4r::lyt::Material* material = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                material->SetTevColor((u8)j, args[(u8)j]);
            }
        }
        sprintf(buf, "pic_eq%02d", idx);
        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
        if (tex != NULL) {
            PaneSetTexPaletteByName(mpLayout, buf, tex);
        }
    }
}

void CItemBoxInfo::ClearTripleRows() {
    u32 index;
    for (u32 i = 0; i < 3; i++) {
        index = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_ethcol%02d", index);
        nw4r::lyt::Pane* r = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        r->SetVisible(false);
        sprintf(buf, "txt_ethvalue%02d", index);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", 0);
        sprintf(buf, "txt_eth%02d", index);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", 0);
    }
}
void CItemBoxInfo::ApplySelColors() {
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", "", 0);
    u32 idx;
    for (u32 i = 0; (u8)i < getPartyCount(); i++) {
        idx = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", idx);
        PaneSetVtxColorByName(mpLayout, buf, 0x777777ff);
        // Selection colours: only the alpha of each highlight colour is kept.
        s16 zero = 0;
        GXColorS10 c0;
        c0.b = zero;
        c0.a = mColorA.a;
        c0.g = zero;
        c0.r = zero;
        GXColorS10 c1;
        c1.b = zero;
        c1.a = mColorB.a;
        c1.g = zero;
        c1.r = zero;
        GXColorS10 args[2] = {c0, c1};
        sprintf(buf, "pic_pcbs%02d", idx);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != NULL) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, args[(u8)j]);
            }
        }
    }
}

void CItemBoxInfo::ClearQuadTexts() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value50",
                  "", 0);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value51",
                  "", 0);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_para52",
                  "", 0);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_para51",
                  "", 0);
}

void CItemBoxInfo::ClearPairTexts() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value60",
                  "", 0);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value61",
                  "", 0);
}

void CItemBoxInfo::ClearSlotTexts() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value30",
                  "", 0);
    for (u32 i = 0; i < 4; i++) {
        char buf[0x20];
        sprintf(buf, "txt_para%02d", (u8)i * 2 + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, buf,
                      "", 0);
        sprintf(buf, "txt_value%02d", (u8)i + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, buf,
                      "", 0);
    }
}

void CItemBoxInfo::StampSlotTex() {
    u8 count = getPartyCount();
    u32 idx;
    for (u32 i = 0; i < 7; i++) {
        if ((u8)i >= count) {
            char bufElse[0x20];
            sprintf(bufElse, "pic_pcbs%02d", (u8)i + 1);
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(bufElse, true);
            pane->SetVisible(false);
        } else {
            u8 slot = (u8)getPartyPcId((u8)i);
            u32 tag = nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE;
            u32 nameId = (u16)BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", slot);
            char* tplName = MakeTplNameSysFile(nameId);
            TPLPalette* found = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(tag, tplName, NULL));
            if (found != NULL) {
                idx = (u32)((u8)i + 1);
                char buf[0x20];
                sprintf(buf, "pic_pc%02d", idx);
                nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
                PaneSetTexPalette(pane2, found);
                PaneSetVtxColorAll(pane2, 0x777777ffu);
                s16 zero = 0;
                GXColorS10 c0;
                c0.b = zero;
                c0.a = mColorA.a;
                c0.g = zero;
                c0.r = zero;
                GXColorS10 c1;
                c1.b = zero;
                c1.a = mColorB.a;
                c1.g = zero;
                c1.r = zero;
                GXColorS10 args[2] = {c0, c1};
                sprintf(buf, "pic_pcbs%02d", idx);
                nw4r::lyt::Pane* pane3 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
                nw4r::lyt::Material* vertexObj = pane3->GetMaterial();
                for (u32 j = 0; j < 2; j++) {
                    vertexObj->SetTevColor((u8)j, args[(u8)j]);
                }
            }
        }
    }
}
// Tints a stat row by the sign of the change: red for worse, green for better.
#define ITEMBOX_DELTA_COLOR(valuePane, labelPane, delta)                \
    do {                                                                \
        GXColorS10 labelTop = itemBoxInfo_labelNeutralTop;              \
        GXColorS10 labelBottom = itemBoxInfo_labelNeutralBottom;        \
        GXColorS10 valueTop = itemBoxInfo_valueNeutralTop;              \
        GXColorS10 valueBottom = itemBoxInfo_valueNeutralBottom;        \
        if ((delta) < 0) {                                              \
            labelTop = itemBoxInfo_labelDownTop;                        \
            labelBottom = itemBoxInfo_labelDownBottom;                  \
            valueTop = itemBoxInfo_valueDownTop;                        \
            valueBottom = itemBoxInfo_valueDownBottom;                  \
        } else if ((delta) > 0) {                                       \
            labelTop = itemBoxInfo_labelUpTop;                          \
            labelBottom = itemBoxInfo_labelUpBottom;                    \
            valueTop = itemBoxInfo_valueUpTop;                          \
            valueBottom = itemBoxInfo_valueUpBottom;                    \
        }                                                               \
        PaneMatSetTevColors((valuePane), &valueTop, &valueBottom);      \
        PaneMatSetTevColors((labelPane), &labelTop, &labelBottom);      \
    } while (0)

// HP row tint: three value panes share one label pane.
#define ITEMBOX_DELTA_COLOR3(valuePane, valuePane2, valuePane3, labelPane, delta) \
    do {                                                                \
        GXColorS10 labelTop = itemBoxInfo_labelNeutralTop;              \
        GXColorS10 labelBottom = itemBoxInfo_labelNeutralBottom;        \
        GXColorS10 valueTop = itemBoxInfo_valueNeutralTop;              \
        GXColorS10 valueBottom = itemBoxInfo_valueNeutralBottom;        \
        if ((delta) < 0) {                                              \
            labelTop = itemBoxInfo_labelDownTop;                        \
            labelBottom = itemBoxInfo_labelDownBottom;                  \
            valueTop = itemBoxInfo_valueDownTop;                        \
            valueBottom = itemBoxInfo_valueDownBottom;                  \
        } else if ((delta) > 0) {                                       \
            labelTop = itemBoxInfo_labelUpTop;                          \
            labelBottom = itemBoxInfo_labelUpBottom;                    \
            valueTop = itemBoxInfo_valueUpTop;                          \
            valueBottom = itemBoxInfo_valueUpBottom;                    \
        }                                                               \
        PaneMatSetTevColors((valuePane), &valueTop, &valueBottom);      \
        PaneMatSetTevColors((valuePane2), &valueTop, &valueBottom);     \
        PaneMatSetTevColors((valuePane3), &valueTop, &valueBottom);     \
        PaneMatSetTevColors((labelPane), &labelTop, &labelBottom);      \
    } while (0)

void CItemBoxInfo::Activate() {
    if (mpLayout == 0 || mTexArcResAcc == 0) {
        return;
    }
    mCurrent = 1;
    mActive = 1;
}

void CItemBoxInfo::SetupDetail(u16 equipTarget, CItemData* newItem, u32 canEquip) {
    u8 memberRaw = (u8)((equipTarget >> 8) & 0xFF);
    u8 type = (u8)((equipTarget >> 4) & 0xF);
    u8 slot = (u8)(equipTarget & 0xF);
    if (slot == 0) {
        CItemData* selectedItem = newItem != NULL ? newItem : NULL;
        if (selectedItem != NULL) {
            type = (u8)(selectedItem)->mWord.mKind;
        }
    }

    cf::CtrlObjectParamPartyIds partyData = cf::CtrlObjectParamWork::getSlots()->ids;
    for (u32 row = 0; row < 2; row++) {
        for (u8 col = 0; col < 3; col++) {
            u8 id = (u8)partyData.arr1[col];
            if (id != 0) {
                cf::CfObjectActor* actor = findPcByDataId(id);
                if (actor != NULL) {
                    actor->updateStats(NULL);
                }
            }
        }
    }

    // ---- character setup ----
    u8 memberId = getPartyPcId(memberRaw);
    int member = memberId;
    cf::CtrlObjectParamEntry* charObj = cf::CtrlObjectParamWork::getCharEntry(memberId);
    if (findPcByDataId(member) == NULL) {
        charObj->syncParamFromActorEx(1);
    }
    cf::CActorParam* stats = &charObj->mParam;

    s32 hp1 = (s32)stats->getHp();
    s32 hp2 = (s32)stats->getMaxHp();
    if (hp1 > 9999) hp1 = 9999;
    if (hp2 > 9999) hp2 = 9999;

    LayoutSetTextBoxFmtValue(mpLayout, "txt_para736",
        BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name", member), 0);
    setLayoutTextBoxNumber(mpLayout, "txt_value700", stats->getLevel());
    setLayoutTextBoxNumber(mpLayout, "txt_value702", stats->getTotalExp());
    LayoutSetTextBoxInt(mSlotPane0, hp1);
    LayoutSetTextBoxInt(mSlotPane2, hp2);
    SetLayoutSelfText(mSlotPane3, BdatTouchStringCell("MNU_item", "name", 0x82), 0);

    // ---- stat sub-objects ----
    cf::CActorStats* stA = stats->getTotalStats();
    cf::CActorStats* stB = stats->getTableStats();
    cf::CActorStatRates* stC = stats->getRateBonusSum();
    charObj->equip.getStats(5);

    // ---- arts sum ----
    s32 artsSum = (s32)SumTypeCounts(member, 0);
    u32 w = GetCondStat(member, 0x97);
    if (w != 0) {
        artsSum = artsSum - (s32)w;
        if (artsSum < 0) artsSum = 0;
    }

    // ---- stat bars (display formula) ----
    s16 bar1 = (0.01f * ((100.0f + (f32)stC->eth) * (f32)(stA->eth + GetEffect(member, 0x21, NULL))));
    s16 bar2 = (0.01f * ((100.0f + (f32)stC->str) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
    s16 bar3 = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)(stA->armEth + GetEffect(member, 0x31, NULL))));
    s16 bar4 = (0.01f * ((100.0f + (f32)stC->agi) * (f32)(stA->agi + GetEffect(member, 0x41, NULL) - artsSum)));
    s16 bar5 = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)(stA->armPhy + GetEffect(member, 0x51, NULL))));
    s16 bar6 = (0.01f * ((100.0f + (f32)stC->critRate) * (f32)(stA->critRate + GetEffect(member, 0x54, NULL))));
    s16 hpStat = (stA->maxHp + (f32)RoundHalfAway0(
        0.01f * (stB->maxHp * (f32)(stC->maxHp + GetEffect(member, 0x11, NULL)))));
    if (hpStat > 9999) hpStat = 9999;

    // With skill 0x30 the bars are worked out again.
    if (CheckGemChain(member, NULL)) {
        s32 eq = GetCondStat(member, 0x30);
        if (eq != 0) {
            bar1 = (0.01f * ((100.0f + (f32)stC->eth + (f32)eq) * (f32)(stA->eth + GetEffect(member, 0x21, NULL))));
            bar2 = (0.01f * ((100.0f + (f32)stC->str + (f32)eq) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
            bar4 = (0.01f * ((100.0f + (f32)stC->agi + (f32)eq) * (f32)(stA->agi + GetEffect(member, 0x41, NULL) - artsSum)));
            hpStat = (stA->maxHp + (f32)RoundHalfAway0(
                0.01f * (stB->maxHp * (f32)(stC->maxHp + (eq + GetEffect(member, 0x11, NULL))))));
            if (hpStat > 9999) hpStat = 9999;
        }
    }

    // ---- current weapon block ----
    CItemData* item2 = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
    if (item2 != NULL && item2->mBits != 0) {
        CItemBoxCompRecord e2 = BuildCmpRecord(item2->mWord.mId);
        s32 atk1 = bar2 + CalcBonus1(member, (u16)e2.s2C, NULL);
        s32 atk2 = bar2 + CalcBonus2(member, (u16)e2.s2E, NULL);
        if (atk1 > atk2) atk1 = atk2;
        char* rangeSeparator = BdatTouchStringCell("MNU_item", "name", 0xB);
        ml::FixStr<32> str;
        str.format("%d%s%d", atk1, rangeSeparator, atk2);
        SetLayoutSelfText(mSlotPane10, str.c_str(), 0);
    }

    // ---- numbers ----
    if (bar4 <= 0) bar4 = 1;
    LayoutSetTextBoxInt(mSlotPane4, bar2);
    LayoutSetTextBoxInt(mSlotPane6, bar4);
    LayoutSetTextBoxInt(mSlotPane8, bar1);
    LayoutSetTextBoxInt(mSlotPane12, bar5);
    LayoutSetTextBoxInt(mSlotPane14, bar3);
    LayoutSetTextBoxInt(mSlotPane2, hpStat);
    ml::FixStr<32> textBuffer;
    char* percentSuffix = BdatTouchStringCell(
        "MNU_item", "name", 0x80);
    textBuffer.format("%d%s", bar6, percentSuffix);
    SetLayoutSelfText(mSlotPane16, textBuffer.mString, 0);
    textBuffer.format("%d%s", (s16)(stA->guardRate), percentSuffix);
    SetLayoutSelfText(mSlotPane18, textBuffer.mString, 0);

    // ---- 20x color application ----
    GXColorS10 q1 = itemBoxInfo_labelNeutralTop;
    GXColorS10 q2 = itemBoxInfo_labelNeutralBottom;
    GXColorS10 q3 = itemBoxInfo_valueNeutralTop;
    GXColorS10 q4 = itemBoxInfo_valueNeutralBottom;
    PaneMatSetTevColors(mSlotPane0, &q3, &q4);
    PaneMatSetTevColors(mSlotPane2, &q3, &q4);
    PaneMatSetTevColors(mSlotPane3, &q3, &q4);
    PaneMatSetTevColors(mSlotPane1, &q1, &q2);
    PaneMatSetTevColors(mSlotPane4, &q3, &q4);
    PaneMatSetTevColors(mSlotPane5, &q1, &q2);
    PaneMatSetTevColors(mSlotPane6, &q3, &q4);
    PaneMatSetTevColors(mSlotPane7, &q1, &q2);
    PaneMatSetTevColors(mSlotPane8, &q3, &q4);
    PaneMatSetTevColors(mSlotPane9, &q1, &q2);
    PaneMatSetTevColors(mSlotPane10, &q3, &q4);
    PaneMatSetTevColors(mSlotPane11, &q1, &q2);
    PaneMatSetTevColors(mSlotPane12, &q3, &q4);
    PaneMatSetTevColors(mSlotPane13, &q1, &q2);
    PaneMatSetTevColors(mSlotPane14, &q3, &q4);
    PaneMatSetTevColors(mSlotPane15, &q1, &q2);
    PaneMatSetTevColors(mSlotPane16, &q3, &q4);
    PaneMatSetTevColors(mSlotPane17, &q1, &q2);
    PaneMatSetTevColors(mSlotPane18, &q3, &q4);
    PaneMatSetTevColors(mSlotPane19, &q1, &q2);

    // ---- stat panel (newItem != NULL, canEquip != 0) ----
    if (newItem != NULL && canEquip != 0) {
        if (slot == 0) {
        s32 e1 = 0;
        s32 e2 = 0;
        if (CheckGemChain(member, NULL)) e1 = GetCondStat(member, 0x30);
        if (CheckGemChain(member, newItem)) e2 = GetCondStat(member, 0x30);

        // row A: 0x21 -> panes 0x60/0x64
        s16 dB = 0;
        {
            s16 pb = (0.01f * ((100.0f + (f32)stC->eth + (f32)e1) * (f32)(stA->eth + GetEffect(member, 0x21, NULL))));
            s16 nb = (0.01f * ((100.0f + (f32)stC->eth + (f32)e2) * (f32)(stA->eth + GetEffect(member, 0x21, newItem))));
            s16 d = (s16)(nb - pb);
            LayoutSetTextBoxInt(mSlotPane8, nb);
            ITEMBOX_DELTA_COLOR(mSlotPane8, mSlotPane9, d);
        }

        // row B: 0x1 -> panes 0x50/0x54
        {
            s16 pb = (0.01f * ((100.0f + (f32)stC->str + (f32)e1) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
            s16 nb = (0.01f * ((100.0f + (f32)stC->str + (f32)e2) * (f32)(stA->str + GetEffect(member, 0x1, newItem))));
            dB = (s16)(nb - pb);
            LayoutSetTextBoxInt(mSlotPane4, nb);
            ITEMBOX_DELTA_COLOR(mSlotPane4, mSlotPane5, dB);
        }

        s16 oldAgilityBase = stA->agi;
        s32 comparisonArtsSum = (s32)SumTypeCounts(member, 0);
        u32 comparisonWeight = GetCondStat(member, 0x97);
        if (comparisonWeight != 0) {
            comparisonArtsSum -= (s32)comparisonWeight;
            if (comparisonArtsSum < 0) comparisonArtsSum = 0;
        }

        // row C: 0x41 -> panes 0x58/0x5C
        {
            oldAgilityBase -= (s16)comparisonArtsSum;
            if (oldAgilityBase <= 0) oldAgilityBase = 1;
            s16 pb = (0.01f * ((100.0f + (f32)stC->agi + (f32)e1) *
                (f32)(oldAgilityBase + GetEffect(member, 0x41, NULL))));
            s16 nb = (0.01f * ((100.0f + (f32)stC->agi + (f32)e2) *
                (f32)(oldAgilityBase + GetEffect(member, 0x41, newItem))));
            s16 dC = (s16)(nb - pb);
            LayoutSetTextBoxInt(mSlotPane6, nb);
            ITEMBOX_DELTA_COLOR(mSlotPane6, mSlotPane7, dC);
        }

        // row D: 0x11 + RoundHalfAway0 -> panes 0x40/0x48
        {
            s16 pb = (stA->maxHp + (f32)RoundHalfAway0(0.01f * (stB->maxHp * (f32)(stC->maxHp + (e1 + GetEffect(member, 0x11, NULL))))));
            s16 nb = (stA->maxHp + (f32)RoundHalfAway0(0.01f * (stB->maxHp * (f32)(stC->maxHp + (e2 + GetEffect(member, 0x11, newItem))))));
            if (pb > 9999) pb = 9999;
            if (nb > 9999) nb = 9999;
            s16 dD = (s16)(nb - pb);
            if (stats->getHp() > (f32)nb) {
                LayoutSetTextBoxInt(mSlotPane0, nb);
            }
            LayoutSetTextBoxInt(mSlotPane2, nb);
            GXColorS10 q1 = itemBoxInfo_labelNeutralTop;
            GXColorS10 q2 = itemBoxInfo_labelNeutralBottom;
            GXColorS10 q3 = itemBoxInfo_valueNeutralTop;
            GXColorS10 q4 = itemBoxInfo_valueNeutralBottom;
            if (dD < 0) {
                q1 = itemBoxInfo_labelDownTop;
                q2 = itemBoxInfo_labelDownBottom;
                q3 = itemBoxInfo_valueDownTop;
                q4 = itemBoxInfo_valueDownBottom;
            } else if (dD > 0) {
                q1 = itemBoxInfo_labelUpTop;
                q2 = itemBoxInfo_labelUpBottom;
                q3 = itemBoxInfo_valueUpTop;
                q4 = itemBoxInfo_valueUpBottom;
            }
            PaneMatSetTevColors(mSlotPane0, &q3, &q4);
            PaneMatSetTevColors(mSlotPane2, &q3, &q4);
            PaneMatSetTevColors(mSlotPane3, &q3, &q4);
            PaneMatSetTevColors(mSlotPane1, &q1, &q2);
        }
        s16 slotId = 0;
        switch (type) {
        case ITEM_KIND_WEAPON: slotId = charObj->equip.items[5]; break;
        case ITEM_KIND_HEAD: slotId = charObj->equip.items[0]; break;
        case ITEM_KIND_BODY: slotId = charObj->equip.items[1]; break;
        case ITEM_KIND_ARM: slotId = charObj->equip.items[2]; break;
        case ITEM_KIND_WAIST: slotId = charObj->equip.items[3]; break;
        case ITEM_KIND_LEGG: slotId = charObj->equip.items[4]; break;
        }
        CItemData* item = CItemBlock::getKindItem(type, slotId);
        if (type == ITEM_KIND_WEAPON) {
            u16 w0 = (item != NULL && item->mBits != 0) ? (u16)(item->mWord.mId) : 0;
            CItemBoxCompRecord c_cur = BuildCmpRecord(w0);
            CItemBoxCompRecord c_new = BuildCmpRecord(newItem->mWord.mId);
            s32 eq1 = 0;
            s32 eq2 = 0;
            if (CheckGemChain(member, NULL)) eq1 = GetCondStat(member, 0x30);
            if (CheckGemChain(member, newItem)) eq2 = GetCondStat(member, 0x30);
            s16 pb = (0.01f * ((100.0f + (f32)stC->str + (f32)eq1) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
            s16 nb = (0.01f * ((100.0f + (f32)stC->str + (f32)eq2) * (f32)(stA->str + GetEffect(member, 0x1, newItem))));
            // atkA is not used, but retail works it out.
            s32 atkA = (s32)pb + CalcBonus1(member, (u16)c_cur.s2C, NULL);
            s32 atkC = (s32)pb + CalcBonus2(member, (u16)c_cur.s2E, NULL);
            s32 atkB = (s32)nb + CalcBonus1(member, (u16)c_new.s2C, newItem);
            s32 atkD = (s32)nb + CalcBonus2(member, (u16)c_new.s2E, newItem);
            if (atkB > atkD) atkB = atkD;
            s32 dW = atkD - atkC;
            c_new.s32 = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)((stA->armEth - c_cur.s32) + c_new.s32 + GetEffect(member, 0x31, newItem))));
            c_cur.s32 = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)(stA->armEth + GetEffect(member, 0x31, NULL))));
            c_new.s30 = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)((stA->armPhy - c_cur.s30) + c_new.s30 + GetEffect(member, 0x51, newItem))));
            c_cur.s30 = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)(stA->armPhy + GetEffect(member, 0x51, NULL))));
            c_new.s34 = (0.01f * ((100.0f + (f32)stC->critRate) * (f32)((stA->critRate - c_cur.s34) + c_new.s34 + GetEffect(member, 0x54, newItem))));
            c_cur.s34 = (0.01f * ((100.0f + (f32)stC->critRate) * (f32)(stA->critRate + GetEffect(member, 0x54, NULL))));
            s16 d1 = (s16)(c_new.s30 - c_cur.s30);
            s16 d2 = (s16)(c_new.s32 - c_cur.s32);
            s16 d4 = (s16)(c_new.s34 - c_cur.s34);
            s16 d3 = (s16)(c_new.s3C - c_cur.s3C);
            textBuffer.format("%d%s%d", atkB, BdatTouchStringCell("MNU_item", "name", 0xB), atkD);
            SetLayoutSelfText(mSlotPane10, textBuffer.mString, 0);
            LayoutSetTextBoxInt(mSlotPane12, c_new.s30);
            LayoutSetTextBoxInt(mSlotPane14, c_new.s32);
            textBuffer.format("%d%s", c_new.s34, BdatTouchStringCell("MNU_item", "name", 0x80));
            SetLayoutSelfText(mSlotPane16, textBuffer.mString, 0);
            textBuffer.format("%d%s", (s32)stA->guardRate + (s32)d3, BdatTouchStringCell("MNU_item", "name", 0x80));
            SetLayoutSelfText(mSlotPane18, textBuffer.mString, 0);
            // delta colors (5 rows)
            ITEMBOX_DELTA_COLOR(mSlotPane10, mSlotPane11, dW);
            ITEMBOX_DELTA_COLOR(mSlotPane12, mSlotPane13, d1);
            ITEMBOX_DELTA_COLOR(mSlotPane14, mSlotPane15, d2);
            ITEMBOX_DELTA_COLOR(mSlotPane16, mSlotPane17, d4);
            ITEMBOX_DELTA_COLOR(mSlotPane18, mSlotPane19, d3);
        } else {
            CItemBoxSlotFlags c_cur = BuildSlotFlags(((item != NULL && item->mBits != 0) ? item->mWord.mId : 0));
            CItemBoxSlotFlags c_new = BuildSlotFlags(newItem->mWord.mId);
            c_cur.v[2] = (s16)SumTypeCounts(member, ((item != NULL && item->mBits != 0) ? item->mWord.mId : 0));
            c_new.v[2] = (s16)SumTypeCounts(member, newItem->mWord.mId);
            s32 eq1 = 0;
            s32 eq2 = 0;
            if (CheckGemChain(member, NULL)) eq1 = GetCondStat(member, 0x30);
            if (CheckGemChain(member, newItem)) eq2 = GetCondStat(member, 0x30);
            // arm-type scaling of the entry value pairs
            u8 arm1 = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(((item != NULL && item->mBits != 0) ? item->mWord.mId : 0)));
            {
                    switch (arm1) {
                        case 3: {
                            s32 effect_3 = GetCondStat(member, 0x0D);
                            if (effect_3 != 0) {
                                f32 scale_3 = 100.0f + (f32)effect_3; scale_3 *= 0.01f;
                                c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale_3);
                                c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale_3);
                            }
                            s32 effect_24 = GetCondStat(member, 0x24);
                            if (effect_24 != 0) {
                                c_cur.v[1] = (s16)(c_cur.v[1] + (s16)effect_24);
                            }
                            break;
                        }
                        case 2: {
                            s32 effect_2 = GetCondStat(member, 0x0C);
                            if (effect_2 != 0) {
                                f32 scale_2 = 100.0f + (f32)effect_2; scale_2 *= 0.01f;
                                c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale_2);
                                c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale_2);
                            }
                            break;
                        }
                        case 1: {
                            s32 effect_1 = GetCondStat(member, 0x0B);
                            if (effect_1 != 0) {
                                f32 scale_1 = 100.0f + (f32)effect_1; scale_1 *= 0.01f;
                                c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale_1);
                                c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale_1);
                            }
                            break;
                        }
                    }
                }
            u8 arm2 = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(newItem->mWord.mId));
            {
                    switch (arm2) {
                        case 3: {
                            s32 effect_3 = GetCondStat(member, 0x0D);
                            if (effect_3 != 0) {
                                f32 scale_3 = 100.0f + (f32)effect_3; scale_3 *= 0.01f;
                                c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale_3);
                                c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale_3);
                            }
                            s32 effect_24 = GetCondStat(member, 0x24);
                            if (effect_24 != 0) {
                                c_new.v[1] = (s16)(c_new.v[1] + (s16)effect_24);
                            }
                            break;
                        }
                        case 2: {
                            s32 effect_2 = GetCondStat(member, 0x0C);
                            if (effect_2 != 0) {
                                f32 scale_2 = 100.0f + (f32)effect_2; scale_2 *= 0.01f;
                                c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale_2);
                                c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale_2);
                            }
                            break;
                        }
                        case 1: {
                            s32 effect_1 = GetCondStat(member, 0x0B);
                            if (effect_1 != 0) {
                                f32 scale_1 = 100.0f + (f32)effect_1; scale_1 *= 0.01f;
                                c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale_1);
                                c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale_1);
                            }
                            break;
                        }
                    }
                }
            // weight
            s32 wv = GetCondStat(member, 0x97);
            if (wv != 0) {
                c_cur.v[2] = (s16)(c_cur.v[2] - (s16)wv);
                c_new.v[2] = (s16)(c_new.v[2] - (s16)wv);
                if (c_cur.v[2] < 0) c_cur.v[2] = 0;
                if (c_new.v[2] < 0) c_new.v[2] = 0;
            }
            s16 ssum = (s16)(charObj->equip.items[0] + charObj->equip.items[1] + charObj->equip.items[2] + charObj->equip.items[3] + charObj->equip.items[4]);
            if (ssum <= -5) {
                GetCondStat(member, 0x1A);
            }
            c_new.v[1] = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)((stA->armEth - c_cur.v[1]) + c_new.v[1] + GetEffect(member, 0x31, newItem))));
            c_cur.v[1] = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)(stA->armEth + GetEffect(member, 0x31, NULL))));
            c_new.v[0] = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)((stA->armPhy - c_cur.v[0]) + c_new.v[0] + GetEffect(member, 0x51, newItem))));
            c_cur.v[0] = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)(stA->armPhy + GetEffect(member, 0x51, NULL))));
            s16 d2;
            s16 d1;
            s16 percentDelta = 0;
            s16 agilityDelta;
            // embedded weapon block
            CItemData* item2 = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
            if (item2 != NULL && item2->mBits != 0) {
                BuildCmpRecord(item2->mWord.mId);
                s16 newPercent = (0.01f * ((100.0f + (f32)stC->critRate) *
                    (f32)(stA->critRate + GetEffect(member, 0x54, newItem))));
                s16 oldPercent = (0.01f * ((100.0f + (f32)stC->critRate) *
                    (f32)(stA->critRate + GetEffect(member, 0x54, NULL))));
                percentDelta = (s16)(newPercent - oldPercent);
                char* percentSuffix = BdatTouchStringCell(
                    "MNU_item", "name", 0x80);
                textBuffer.format("%d%s", newPercent,
                                   percentSuffix);
                SetLayoutSelfText(mSlotPane16,
                              textBuffer.mString, 0);
            }

            d2 = (s16)(c_new.v[0] - c_cur.v[0]);
            d1 = (s16)(c_new.v[1] - c_cur.v[1]);

            s16 oldAgility = (0.01f *
                ((100.0f + (f32)stC->agi + (f32)eq1) *
                 (f32)((stA->agi - c_cur.v[2]) + GetEffect(member, 0x41, NULL))));
            s16 newAgility = (0.01f *
                ((100.0f + (f32)eq2) *
                 (f32)((stA->agi - c_new.v[2]) + GetEffect(member, 0x41, newItem))));
            if (oldAgility <= 0) oldAgility = 1;
            if (newAgility <= 0) newAgility = 1;
            agilityDelta = (s16)(newAgility - oldAgility);
            s32 attackDelta = 0;
            if (item2 != NULL && item2->mBits != 0) {
                CItemBoxCompRecord cw = BuildCmpRecord(item2->mWord.mId);
                s16 wpb = (0.01f * ((100.0f + (f32)stC->str + (f32)eq1) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
                s16 wnb = (0.01f * ((100.0f + (f32)stC->str + (f32)eq2) * (f32)(stA->str + GetEffect(member, 0x1, newItem))));
                s32 wa = (s32)wpb + CalcBonus1(member, (u16)cw.s2C, NULL); // not used
                s32 wb = (s32)wpb + CalcBonus2(member, (u16)cw.s2E, NULL);
                s32 wc = (s32)wnb + CalcBonus1(member, (u16)cw.s2C, newItem);
                s32 wd = (s32)wnb + CalcBonus2(member, (u16)cw.s2E, newItem);
                if (wc > wd) wc = wd;
                attackDelta = wd - wb;
                textBuffer.format("%d%s%d", wc, BdatTouchStringCell("MNU_item", "name", 0xB), wd);
                SetLayoutSelfText(mSlotPane10, textBuffer.mString, 0);
            }
            // numbers
            LayoutSetTextBoxInt(mSlotPane12, c_new.v[0]);
            LayoutSetTextBoxInt(mSlotPane14, c_new.v[1]);
            LayoutSetTextBoxInt(mSlotPane6, (s16)newAgility);
            // delta colors (4 rows)
            ITEMBOX_DELTA_COLOR(mSlotPane10, mSlotPane11, attackDelta);
            ITEMBOX_DELTA_COLOR(mSlotPane12, mSlotPane13, d2);
            ITEMBOX_DELTA_COLOR(mSlotPane14, mSlotPane15, d1);
            ITEMBOX_DELTA_COLOR(mSlotPane16, mSlotPane17, percentDelta);
            ITEMBOX_DELTA_COLOR(mSlotPane6, mSlotPane7, agilityDelta);
        }
        } else {
        // The values with the item that is shown in place of the worn one.
        {
        s32 currentEquipBonus = 0;
        if (CheckGemChain(member, NULL)) {
            currentEquipBonus = GetCondStat(member, 0x30);
        }
        s16 oldStrength = (0.01f * ((100.0f + (f32)stC->eth + (f32)currentEquipBonus) * (f32)((stA->eth) + (GetEffect(member, 0x21, NULL)))));
        s16 newStrength = (0.01f * ((100.0f + (f32)stC->eth) * (f32)((stA->eth) + (SumGemBonus(member, 0x21, newItem, slot)))));
        s16 strengthDelta = (s16)(newStrength - oldStrength);
        LayoutSetTextBoxInt(mSlotPane8, newStrength);
        ITEMBOX_DELTA_COLOR(mSlotPane8, mSlotPane9, strengthDelta);

        s16 oldPhysical = (0.01f * ((100.0f + (f32)stC->str + (f32)currentEquipBonus) * (f32)((stA->str) + (GetEffect(member, 0x01, NULL)))));
        s16 newPhysical = (0.01f * ((100.0f + (f32)stC->str) * (f32)((stA->str) + (SumGemBonus(member, 0x01, newItem, slot)))));
        s16 physicalDelta = (s16)(newPhysical - oldPhysical);
        LayoutSetTextBoxInt(mSlotPane4, newPhysical);
        ITEMBOX_DELTA_COLOR(mSlotPane4, mSlotPane5, physicalDelta);

        s16 oldHp = (stA->maxHp + (f32)RoundHalfAway0(
            0.01f * (stB->maxHp * (f32)(stC->maxHp + (currentEquipBonus +
                GetEffect(member, 0x11, NULL))))));
        s16 newHp = (stA->maxHp + (f32)RoundHalfAway0(
            0.01f * (stB->maxHp * (f32)(stC->maxHp +
                SumGemBonus(member, 0x11, newItem, slot)))));
        if (oldHp > 9999) oldHp = 9999;
        if (newHp > 9999) newHp = 9999;
        s16 hpDelta = (s16)(newHp - oldHp);
        if (stats->getHp() > (f32)newHp) {
            LayoutSetTextBoxInt(mSlotPane0, newHp);
        }
        LayoutSetTextBoxInt(mSlotPane2, newHp);
        {
            ITEMBOX_DELTA_COLOR3(mSlotPane0, mSlotPane2, mSlotPane3, mSlotPane1, hpDelta);
        }

        s16 oldEther = (0.01f * ((100.0f + (f32)(stC->armEth)) * (f32)((stA->armEth) + (GetEffect(member, 0x31, NULL)))));
        s16 newEther = (0.01f * ((100.0f + (f32)(stC->armEth)) * (f32)((stA->armEth) + (SumGemBonus(member, 0x31, newItem, slot)))));
        s16 etherDelta = (s16)(newEther - oldEther);
        LayoutSetTextBoxInt(mSlotPane14, newEther);
        ITEMBOX_DELTA_COLOR(mSlotPane14, mSlotPane15, etherDelta);

        s16 oldAgilityBase = stA->agi;
        s32 oldArtsTotal = (s32)SumTypeCounts(member, 0);
        s32 weightPenalty = (s32)GetCondStat(member, 0x97);
        if (weightPenalty != 0) {
            oldArtsTotal -= weightPenalty;
            if (oldArtsTotal < 0) oldArtsTotal = 0;
        }
        oldAgilityBase -= (s16)oldArtsTotal;
        if (oldAgilityBase <= 0) oldAgilityBase = 1;
        s16 oldAgility = (0.01f *
            ((100.0f + (f32)stC->agi + (f32)currentEquipBonus) *
             (f32)(oldAgilityBase + GetEffect(member, 0x41, NULL))));

        s16 newAgility = (0.01f * ((100.0f + (f32)(stC->agi)) * (f32)((oldAgilityBase) + (SumGemBonus(member, 0x41, newItem, slot)))));
        s16 agilityDelta = (s16)(newAgility - oldAgility);
        LayoutSetTextBoxInt(mSlotPane6, newAgility);
        ITEMBOX_DELTA_COLOR(mSlotPane6, mSlotPane7, agilityDelta);

        s16 oldDefense = (0.01f * ((100.0f + (f32)(stC->armPhy)) * (f32)((stA->armPhy) + (GetEffect(member, 0x51, NULL)))));
        s16 newDefense = (0.01f * ((100.0f + (f32)(stC->armPhy)) * (f32)((stA->armPhy) + (SumGemBonus(member, 0x51, newItem, slot)))));
        s16 defenseDelta = (s16)(newDefense - oldDefense);
        LayoutSetTextBoxInt(mSlotPane12, newDefense);
        ITEMBOX_DELTA_COLOR(mSlotPane12, mSlotPane13, defenseDelta);

        s16 oldResistance = (0.01f * ((100.0f + (f32)(stC->critRate)) * (f32)((stA->critRate) + (GetEffect(member, 0x54, NULL)))));
        s16 newResistance = (0.01f * ((100.0f + (f32)(stC->critRate)) * (f32)((stA->critRate) + (SumGemBonus(member, 0x54, newItem, slot)))));
        s16 resistanceDelta = (s16)(newResistance - oldResistance);
        textBuffer.format("%d%s", newResistance, BdatTouchStringCell("MNU_item", "name", 0x80));
        SetLayoutSelfText(mSlotPane16, textBuffer.mString, 0);
        ITEMBOX_DELTA_COLOR(mSlotPane16, mSlotPane17, resistanceDelta);

        s32 attackDelta = 0;
        CItemData* currentWeaponItem = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
        if (currentWeaponItem != NULL && currentWeaponItem->mBits != 0) {
            CItemBoxCompRecord weaponStats = BuildCmpRecord(currentWeaponItem->mWord.mId);
            s16 oldAttackBase = (0.01f * ((100.0f + (f32)stC->str + (f32)currentEquipBonus) * (f32)(stA->str + GetEffect(member, 0x01, NULL))));
            s16 newAttackBase = (0.01f * ((100.0f + (f32)stC->str) * (f32)(stA->str + SumGemBonus(member, 0x01, newItem, slot))));

            // The result is not used: the comparison starts from the upper bound.
            CalcBonus1(member, (u16)weaponStats.s2C, NULL);
            u16 oldAttackHigh = oldAttackBase + CalcBonus2(member, (u16)weaponStats.s2E, NULL);
            u16 newAttackLow = newAttackBase + (s32)(0.01f * (f32)((u16)weaponStats.s2C *
                (SumGemBonus(member, 0x52, newItem, slot) + GetCondStat(member, 0x2D) + 100)));
            u16 newAttackHigh = newAttackBase + (s32)(0.01f * (f32)((u16)weaponStats.s2E *
                (SumGemBonus(member, 0x53, newItem, slot) + GetCondStat(member, 0x2D) + 100)));
            if (newAttackLow > newAttackHigh) newAttackLow = newAttackHigh;
            attackDelta = newAttackHigh - oldAttackHigh;

            textBuffer.format("%d%s%d", newAttackLow, BdatTouchStringCell("MNU_item", "name", 0xB), newAttackHigh);
            SetLayoutSelfText(mSlotPane10,
                          textBuffer.mString, 0);
        }
        ITEMBOX_DELTA_COLOR(mSlotPane10, mSlotPane11, attackDelta);
        }
        }

    } else if (newItem != NULL && canEquip == 0) {
        // ---- equip-detail / simple path (canEquip == 0) ----
        if (slot == 0 && type != ITEM_KIND_WEAPON && TestBdatFlag(member, newItem)) {
            s16 slotId = 0;
            switch (type) {
            case ITEM_KIND_WEAPON: slotId = charObj->equip.items[5]; break;
            case ITEM_KIND_HEAD: slotId = charObj->equip.items[0]; break;
            case ITEM_KIND_BODY: slotId = charObj->equip.items[1]; break;
            case ITEM_KIND_ARM: slotId = charObj->equip.items[2]; break;
            case ITEM_KIND_WAIST: slotId = charObj->equip.items[3]; break;
            case ITEM_KIND_LEGG: slotId = charObj->equip.items[4]; break;
            }
            CItemData* item = CItemBlock::getKindItem(type, slotId);
            CItemBoxSlotFlags c_cur = BuildSlotFlags(((item != NULL && item->mBits != 0) ? item->mWord.mId : 0));
            CItemBoxSlotFlags c_new = BuildSlotFlags(newItem->mWord.mId);
            c_cur.v[2] = (s16)SumTypeCounts(member, ((item != NULL && item->mBits != 0) ? item->mWord.mId : 0));
            c_new.v[2] = (s16)SumTypeCounts(member, newItem->mWord.mId);
            s32 eq1 = 0;
            s32 eq2 = 0;
            if (CheckGemChain(member, NULL)) eq1 = GetCondStat(member, 0x30);
            if (CheckGemChain(member, newItem)) eq2 = GetCondStat(member, 0x30);
            // The three values without the new item (pA, pB, pb) are not used, but retail works them out.
            s16 pA = (0.01f * ((100.0f + (f32)stC->eth + (f32)eq1) * (f32)(stA->eth + GetEffect(member, 0x21, NULL))));
            s16 bA = (0.01f * ((100.0f + (f32)stC->eth + (f32)eq2) * (f32)(stA->eth + GetEffect(member, 0x21, newItem))));
            LayoutSetTextBoxInt(mSlotPane8, (s16)bA);
            s16 pB = (0.01f * ((100.0f + (f32)stC->str + (f32)eq1) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
            s16 bB = (0.01f * ((100.0f + (f32)stC->str + (f32)eq2) * (f32)(stA->str + GetEffect(member, 0x1, newItem))));
            LayoutSetTextBoxInt(mSlotPane4, (s16)bB);
            s16 pb = (stA->maxHp + (f32)RoundHalfAway0(0.01f * (stB->maxHp * (f32)(stC->maxHp + (eq1 + GetEffect(member, 0x11, NULL))))));
            s16 nb = (stA->maxHp + (f32)RoundHalfAway0(0.01f * (stB->maxHp * (f32)(stC->maxHp + (eq2 + GetEffect(member, 0x11, newItem))))));
            if (nb > 9999) nb = 9999;
            if (stats->getHp() > (f32)nb) {
                LayoutSetTextBoxInt(mSlotPane0, nb);
            }
            LayoutSetTextBoxInt(mSlotPane2, nb);
            // arm-type scaling of entry value pairs
            u8 arm1 = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(((item != NULL && item->mBits != 0) ? item->mWord.mId : 0)));
            {
                    switch (arm1) {
                        case 3: {
                            s32 effect_3 = GetCondStat(member, 0x0D);
                            if (effect_3 != 0) {
                                f32 scale_3 = 100.0f + (f32)effect_3; scale_3 *= 0.01f;
                                c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale_3);
                                c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale_3);
                            }
                            s32 effect_24 = GetCondStat(member, 0x24);
                            if (effect_24 != 0) {
                                c_cur.v[1] = (s16)(c_cur.v[1] + (s16)effect_24);
                            }
                            break;
                        }
                        case 2: {
                            s32 effect_2 = GetCondStat(member, 0x0C);
                            if (effect_2 != 0) {
                                f32 scale_2 = 100.0f + (f32)effect_2; scale_2 *= 0.01f;
                                c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale_2);
                                c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale_2);
                            }
                            break;
                        }
                        case 1: {
                            s32 effect_1 = GetCondStat(member, 0x0B);
                            if (effect_1 != 0) {
                                f32 scale_1 = 100.0f + (f32)effect_1; scale_1 *= 0.01f;
                                c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale_1);
                                c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale_1);
                            }
                            break;
                        }
                    }
                }
            u8 arm2 = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(newItem->mWord.mId));
            {
                    switch (arm2) {
                        case 3: {
                            s32 effect_3 = GetCondStat(member, 0x0D);
                            if (effect_3 != 0) {
                                f32 scale_3 = 100.0f + (f32)effect_3; scale_3 *= 0.01f;
                                c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale_3);
                                c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale_3);
                            }
                            s32 effect_24 = GetCondStat(member, 0x24);
                            if (effect_24 != 0) {
                                c_new.v[1] = (s16)(c_new.v[1] + (s16)effect_24);
                            }
                            break;
                        }
                        case 2: {
                            s32 effect_2 = GetCondStat(member, 0x0C);
                            if (effect_2 != 0) {
                                f32 scale_2 = 100.0f + (f32)effect_2; scale_2 *= 0.01f;
                                c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale_2);
                                c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale_2);
                            }
                            break;
                        }
                        case 1: {
                            s32 effect_1 = GetCondStat(member, 0x0B);
                            if (effect_1 != 0) {
                                f32 scale_1 = 100.0f + (f32)effect_1; scale_1 *= 0.01f;
                                c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale_1);
                                c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale_1);
                            }
                            break;
                        }
                    }
                }
            // weight
            s32 wv = GetCondStat(member, 0x97);
            if (wv != 0) {
                c_cur.v[2] = (s16)(c_cur.v[2] - (s16)wv);
                c_new.v[2] = (s16)(c_new.v[2] - (s16)wv);
                if (c_cur.v[2] < 0) c_cur.v[2] = 0;
                if (c_new.v[2] < 0) c_new.v[2] = 0;
            }
            s16 ssum = (s16)(charObj->equip.items[0] + charObj->equip.items[1] + charObj->equip.items[2] + charObj->equip.items[3] + charObj->equip.items[4]);
            if (ssum <= -5) {
                GetCondStat(member, 0x1A);
            }
            c_new.v[1] = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)((stA->armEth - c_cur.v[1]) + c_new.v[1] + GetEffect(member, 0x31, newItem))));
            c_cur.v[1] = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)(stA->armEth + GetEffect(member, 0x31, NULL))));
            c_new.v[0] = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)((stA->armPhy - c_cur.v[0]) + c_new.v[0] + GetEffect(member, 0x51, newItem))));
            c_cur.v[0] = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)(stA->armPhy + GetEffect(member, 0x51, NULL))));
            // curAgi is not used, but retail works it out.
            s16 curAgi = (0.01f * ((100.0f + (f32)stC->agi + (f32)eq1) * (f32)((stA->agi - c_cur.v[2]) + GetEffect(member, 0x41, NULL))));
            s16 newAgi = (0.01f * ((100.0f + (f32)eq2) * (f32)((stA->agi - c_new.v[2]) + GetEffect(member, 0x41, newItem))));
            if (newAgi <= 0) newAgi = 1;
            // embedded weapon block
            CItemData* item2 = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
            if (item2 != NULL && item2->mBits != 0) {
                CItemBoxCompRecord cw = BuildCmpRecord(item2->mWord.mId);
                s16 wpb = (0.01f * ((100.0f + (f32)stC->str) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
                s16 wnb = (0.01f * ((100.0f + (f32)stC->str) * (f32)(stA->str + GetEffect(member, 0x1, newItem))));
                s32 wa = (s32)wpb + CalcBonus1(member, (u16)cw.s2C, NULL); // not used
                s32 wb = (s32)wpb + CalcBonus2(member, (u16)cw.s2E, NULL);
                s32 wc = (s32)wnb + CalcBonus1(member, (u16)cw.s2C, NULL);
                s32 wd = (s32)wnb + CalcBonus2(member, (u16)cw.s2E, NULL);
                if (wc > wd) wc = wd;
                textBuffer.format("%d%s%d", wc, BdatTouchStringCell("MNU_item", "name", 0xB), wd);
                SetLayoutSelfText(mSlotPane10, textBuffer.mString, 0);
            }
            // numbers
            LayoutSetTextBoxInt(mSlotPane12, c_new.v[0]);
            LayoutSetTextBoxInt(mSlotPane14, c_new.v[1]);
            LayoutSetTextBoxInt(mSlotPane6, (s16)newAgi);
            // 20x color application (selected palette A8/B0/C8/D0)
            GXColorS10 q1 = itemBoxInfo_slotValueTop;
            GXColorS10 q2 = itemBoxInfo_slotValueBottom;
            GXColorS10 q3 = itemBoxInfo_nameValueTop;
            GXColorS10 q4 = itemBoxInfo_nameValueBottom;
            PaneMatSetTevColors(mSlotPane0, &q3, &q4);
            PaneMatSetTevColors(mSlotPane2, &q3, &q4);
            PaneMatSetTevColors(mSlotPane3, &q3, &q4);
            PaneMatSetTevColors(mSlotPane1, &q1, &q2);
            PaneMatSetTevColors(mSlotPane4, &q3, &q4);
            PaneMatSetTevColors(mSlotPane5, &q1, &q2);
            PaneMatSetTevColors(mSlotPane6, &q3, &q4);
            PaneMatSetTevColors(mSlotPane7, &q1, &q2);
            PaneMatSetTevColors(mSlotPane8, &q3, &q4);
            PaneMatSetTevColors(mSlotPane9, &q1, &q2);
            PaneMatSetTevColors(mSlotPane10, &q3, &q4);
            PaneMatSetTevColors(mSlotPane11, &q1, &q2);
            PaneMatSetTevColors(mSlotPane12, &q3, &q4);
            PaneMatSetTevColors(mSlotPane13, &q1, &q2);
            PaneMatSetTevColors(mSlotPane14, &q3, &q4);
            PaneMatSetTevColors(mSlotPane15, &q1, &q2);
            PaneMatSetTevColors(mSlotPane16, &q3, &q4);
            PaneMatSetTevColors(mSlotPane17, &q1, &q2);
            PaneMatSetTevColors(mSlotPane18, &q3, &q4);
            PaneMatSetTevColors(mSlotPane19, &q1, &q2);

        } else {
        // ---- simple path ----
        GXColorS10 q1 = itemBoxInfo_slotValueTop;
        GXColorS10 q2 = itemBoxInfo_slotValueBottom;
        GXColorS10 q3 = itemBoxInfo_nameValueTop;
        GXColorS10 q4 = itemBoxInfo_nameValueBottom;
        SetLayoutSelfText(mSlotPane0, "", 0);
        SetLayoutSelfText(mSlotPane2, "", 0);
        SetLayoutSelfText(mSlotPane3, "", 0);
        PaneMatSetTevColors(mSlotPane1, &q1, &q2);
        SetLayoutSelfText(mSlotPane4, "", 0);
        PaneMatSetTevColors(mSlotPane4, &q3, &q4);
        PaneMatSetTevColors(mSlotPane5, &q1, &q2);
        SetLayoutSelfText(mSlotPane6, "", 0);
        PaneMatSetTevColors(mSlotPane6, &q3, &q4);
        PaneMatSetTevColors(mSlotPane7, &q1, &q2);
        SetLayoutSelfText(mSlotPane8, "", 0);
        PaneMatSetTevColors(mSlotPane8, &q3, &q4);
        PaneMatSetTevColors(mSlotPane9, &q1, &q2);
        SetLayoutSelfText(mSlotPane10, "", 0);
        PaneMatSetTevColors(mSlotPane10, &q3, &q4);
        PaneMatSetTevColors(mSlotPane11, &q1, &q2);
        SetLayoutSelfText(mSlotPane12, "", 0);
        PaneMatSetTevColors(mSlotPane12, &q3, &q4);
        PaneMatSetTevColors(mSlotPane13, &q1, &q2);
        SetLayoutSelfText(mSlotPane14, "", 0);
        PaneMatSetTevColors(mSlotPane14, &q3, &q4);
        PaneMatSetTevColors(mSlotPane15, &q1, &q2);
        SetLayoutSelfText(mSlotPane16, "", 0);
        PaneMatSetTevColors(mSlotPane16, &q3, &q4);
        PaneMatSetTevColors(mSlotPane17, &q1, &q2);
        SetLayoutSelfText(mSlotPane18, "", 0);
        PaneMatSetTevColors(mSlotPane18, &q3, &q4);
        PaneMatSetTevColors(mSlotPane19, &q1, &q2);
        }
    }

    // ---- common tail: two 8-entry item lists ----
    CItemBoxInfoEntry listA[8];
    u8 listIdxA = 0;
    CItemBoxInfoEntry listB[8];
    u8 listIdxB = 0;

    // weapon slot
    {
        s16 weaponId = charObj->equip.items[5];
        s16 headId = charObj->equip.items[0];
        s16 torsoId = charObj->equip.items[1];
        s16 armId = charObj->equip.items[2];
        s16 legId = charObj->equip.items[3];
        s16 footId = charObj->equip.items[4];
        CItemData* itemW = CItemBlock::getKindItem(ITEM_KIND_WEAPON, weaponId);
        CItemData* items[5];
        items[0] = CItemBlock::getKindItem(ITEM_KIND_HEAD, headId);
        items[1] = CItemBlock::getKindItem(ITEM_KIND_BODY, torsoId);
        items[2] = CItemBlock::getKindItem(ITEM_KIND_ARM, armId);
        items[3] = CItemBlock::getKindItem(ITEM_KIND_WAIST, legId);
        items[4] = CItemBlock::getKindItem(ITEM_KIND_LEGG, footId);
        if (itemW != NULL) {
            CItemImpl* itemImpl = itemW->getImpl();
            u8 cnt = itemImpl->getSlotNum(itemW);
            for (u8 i = 0; i < 3; i++) {
                CItemBoxInfoEntry tmp;
                if (i < cnt) {
                    CItemImpl* recordImpl = itemW->getImpl();
                    CItemRec* e = recordImpl->getSlotGem(itemW, i);
                    if (e != NULL) {
                        tmp = CItemBoxInfoEntry(e->mSlot.mId,
                                                (s16)e->mWord.mValue, e->mWord.mRank);
                    }
                }
                listA[listIdxA++] = tmp;
                if (type != ITEM_KIND_WEAPON || newItem == NULL) {
                    listB[listIdxB++] = tmp;
                }
            }
        }
        // A weapon of kind 3 has one crystal of its own; others have up to three.
        if (type == ITEM_KIND_WEAPON && newItem != NULL) {
            CItemData* candidateWeapon = newItem != NULL ? newItem : NULL;
            if (candidateWeapon != NULL && candidateWeapon->mBits != 0) {
            bool synthesized = (candidateWeapon)->mWord.mKind == ITEM_KIND_GEM;
            if (synthesized) {
                if (canEquip != 0) {
                    for (u8 i = 0; i < 3; i++) {
                        CItemBoxInfoEntry tmp;
                        if (i == slot - 1) {
                            tmp = CItemBoxInfoEntry(
                                (candidateWeapon)->getSkillId(),
                                (candidateWeapon)->getSkillValue(),
                                (candidateWeapon)->getRank());
                        }
                        listB[listIdxB++] = tmp;
                    }
                } else {
                    listB[listIdxB++] = CItemBoxInfoEntry();
                    listB[listIdxB++] = CItemBoxInfoEntry();
                    listB[listIdxB++] = CItemBoxInfoEntry();
                }
            } else if (canEquip != 0) {
                CItemImpl* countImpl = candidateWeapon->getImpl();
                u8 count = countImpl->getSlotNum(candidateWeapon);
                for (u8 i = 0; i < 3; i++) {
                    CItemBoxInfoEntry tmp;
                    if (i < count) {
                        CItemImpl* recordImpl = candidateWeapon->getImpl();
                        CItemRec* record = recordImpl->getSlotGem(candidateWeapon, i);
                        if (record != NULL) {
                            tmp = CItemBoxInfoEntry(record->mSlot.mId,
                                                    (s16)record->mWord.mValue, record->mWord.mRank);
                        }
                    }
                    listB[listIdxB++] = tmp;
                }
            } else {
                listB[listIdxB++] = CItemBoxInfoEntry();
                listB[listIdxB++] = CItemBoxInfoEntry();
                listB[listIdxB++] = CItemBoxInfoEntry();
            }
            } else {
                listB[listIdxB++] = CItemBoxInfoEntry();
                listB[listIdxB++] = CItemBoxInfoEntry();
                listB[listIdxB++] = CItemBoxInfoEntry();
            }
        }
        // armor slots
        {
            u8 slotTypes[5] = { 4, 5, 6, 7, 8 };
            for (u8 i = 0; i < 5; i++) {
                CItemBoxInfoEntry tmp;
                CItemData* item = items[i];
                if (item != NULL) {
                    CItemImpl* itemImpl = item->getImpl();
                    u8 cnt = itemImpl->getSlotNum(item);
                    if (cnt != 0) {
                        CItemImpl* recordImpl = item->getImpl();
                        CItemRec* e = recordImpl->getSlotGem(item, 0);
                        if (e != NULL) {
                            tmp = CItemBoxInfoEntry(e->mSlot.mId,
                                                    (s16)e->mWord.mValue, e->mWord.mRank);
                        }
                    }
                }
                listA[listIdxA++] = tmp;
                if (type != slotTypes[i] || newItem == NULL) {
                    listB[listIdxB++] = tmp;
                }
                if (type == slotTypes[i] && newItem != NULL) {
                    CItemBoxInfoEntry added;
                    CItemData* cand = newItem != NULL ? newItem : NULL;
                    if (cand != NULL && cand->mBits != 0) {
                        if ((cand)->mWord.mKind == ITEM_KIND_GEM) {
                            added = CItemBoxInfoEntry(
                                (cand)->getSkillId(),
                                (cand)->getSkillValue(),
                                (cand)->getRank());
                        } else if (canEquip != 0 || newItem != NULL) {
                            CItemImpl* countImpl = cand->getImpl();
                            u8 count = countImpl->getSlotNum(cand);
                            if (count != 0) {
                                CItemImpl* recordImpl = cand->getImpl();
                                CItemRec* record = recordImpl->getSlotGem(cand, 0);
                                if (record != NULL) {
                                    added = CItemBoxInfoEntry(record->mSlot.mId,
                                                             (s16)record->mWord.mValue, record->mWord.mRank);
                                }
                            }
                        }
                    }
                    listB[listIdxB++] = added;
                }
            }
        }

        // A crystal takes the place of the one in the selected slot.
        if (type == ITEM_KIND_GEM) {
            CItemBoxInfoEntry candidate;
            CItemData* replacement = newItem != NULL ? newItem : NULL;
            if (replacement != NULL && canEquip != 0) {
                u16 recordState;
                s16 recordValue;
                u8 destination = 0;
                u32 equippedTypes[6] = { 2, 4, 5, 6, 7, 8 };
                s16 equippedIds[6] = {
                    charObj->equip.items[5], charObj->equip.items[0],
                    charObj->equip.items[1], charObj->equip.items[2],
                    charObj->equip.items[3], charObj->equip.items[4]
                };
                for (u8 equipmentIndex = 0; equipmentIndex < 6; equipmentIndex++) {
                    CItemData* equipped = CItemBlock::getKindItem(
                                                    (u8)equippedTypes[equipmentIndex],
                                                    equippedIds[equipmentIndex]);
                    if (equipped != NULL && equipped->mBits != 0) {
                        CItemImpl* countImpl = equipped->getImpl();
                        u16 count = (u16)countImpl->getSlotNum(equipped);
                        for (u8 itemIndex = 0; itemIndex < count; itemIndex++) {
                            CItemImpl* indexImpl = equipped->getImpl();
                            s16 crystalId = (s16)indexImpl->getSlotGemId(equipped, itemIndex);
                            if (crystalId != -1) {
                                CItemData* crystal = CItemBlock::getKindItem(ITEM_KIND_GEM, crystalId);
                                if (crystal != NULL && crystal->mBits != 0 &&
                                    crystal == replacement) {
                                    if (equipmentIndex == 0) {
                                        destination = itemIndex + 1;
                                    } else {
                                        destination = equipmentIndex + 3;
                                    }
                                    break;
                                }
                            } else if (replacement == NULL) {
                                CItemImpl* recordImpl = equipped->getImpl();
                                CItemRec* record = recordImpl->getSlotGem(equipped, itemIndex);
                                if (record == NULL || record->mSlot.mEnabled == 0) continue;

                                recordState = record->mSlot.mId;
                                u16 candidateState = replacement->getSkillId();
                                recordValue = record->mWord.mValue;
                                u32 candidateValue = replacement->getSkillValue();
                                int stateDiff = candidateState - recordState;
                                int valueDiff = candidateValue - recordValue;
                                if (stateDiff == 0 && valueDiff == 0) {
                                    if (equipmentIndex == 0) {
                                        destination = itemIndex + 1;
                                    } else {
                                        destination = equipmentIndex + 3;
                                    }
                                    break;
                                }
                            }
                        }
                    }
                    if (destination != 0) break;
                }

                if (destination == 0 || slot == destination) {
                    candidate = CItemBoxInfoEntry(
                        (replacement)->getSkillId(),
                        (replacement)->getSkillValue(),
                        (replacement)->getRank());
                }
            }
            listB[slot - 1] = candidate;
        }
    }

    // Adds up the effects that can be added, up to their limit.
    {
        u16 ids[8] = {0};
        s32 vals[8] = {0};
        u8 flags[8] = {0};
        u16 ids2[8] = {0};
        s32 vals2[8] = {0};
        u8 flags2[8] = {0};
        u8 n = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = listA[i].itemId;
            u32 val = listA[i].value;
            u8 flag = listA[i].state;
            if (id == 0) {
                ids[n] = id;
                vals[n] = val;
                flags[n] = flag;
                n++;
            } else {
                u8 found = 0;
                if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", id) != 0) {
                    for (u8 j = 0; j < n; j++) {
                        if (id == ids[j]) {
                            vals[j] += val;
                            for (u8 k = j + 1; k < n; k++) {
                                if (id == ids[k]) vals[k] = vals[j];
                            }
                            found = 1;
                            ids[n] = id;
                            vals[n] = vals[j];
                            flags[n] = flag;
                            n++;
                            break;
                        }
                    }
                }
                if (!found) {
                    ids[n] = id;
                    vals[n] = val;
                    flags[n] = flag;
                    n++;
                }
            }
        }
        // same for listB
        u8 n2 = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = listB[i].itemId;
            u32 val = listB[i].value;
            u8 flag = listB[i].state;
            if (id == 0) {
                ids2[n2] = id;
                vals2[n2] = val;
                flags2[n2] = flag;
                n2++;
            } else {
                u8 found = 0;
                if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", id) != 0) {
                    for (u8 j = 0; j < n2; j++) {
                        if (id == ids2[j]) {
                            vals2[j] += val;
                            for (u8 k = j + 1; k < n2; k++) {
                                if (id == ids2[k]) vals2[k] = vals2[j];
                            }
                            found = 1;
                            ids2[n2] = id;
                            vals2[n2] = vals2[j];
                            flags2[n2] = flag;
                            n2++;
                            break;
                        }
                    }
                }
                if (!found) {
                    ids2[n2] = id;
                    vals2[n2] = val;
                    flags2[n2] = flag;
                    n2++;
                }
            }
        }
        for (u8 i = 0; i < 8; i++) {
            if (ids[i] != 0) {
                u16 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", ids[i]);
                if (vals[i] > cap) vals[i] = cap;
            }
            if (ids2[i] != 0) {
                u16 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", ids2[i]);
                if (vals2[i] > cap) vals2[i] = cap;
            }
        }

        // better/worse flags comparing listB vs listA
        u8 cmp[8] = {0};
        for (u8 i = 0; i < 8; i++) {
            u16 compareId = ids2[i];
            s32 compareValue = vals2[i];
            if (compareId == 0) continue;
            if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", compareId) != 0) {
                u8 done = 0;
                for (u8 j = 0; j < 8; j++) {
                    s32 listValue = vals[j];
                    if (compareId == ids[j]) {
                        if (compareValue > listValue) cmp[i] = 1;
                        else if (compareValue < listValue) cmp[i] = 2;
                        done = 1;
                        break;
                    }
                }
                if (!done) cmp[i] = 1;
            } else {
                u8 done = 0;
                s32 listValue = vals[i];
                if (compareId == ids[i]) {
                    if (compareValue > listValue) cmp[i] = 1;
                    else if (compareValue < listValue) cmp[i] = 2;
                    done = 1;
                }
                if (!done) cmp[i] = 1;
            }
        }
        // clear duplicate ids in listB
        for (u8 i = 0; i < 8; i++) {
            u16 dupId = ids2[i];
            if (dupId != 0 && BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", dupId) != 0) {
                for (u8 j = i + 1; j < 8; j++) {
                    if (dupId == ids2[j]) ids2[j] = 0;
                }
            }
        }

        // pane name setup
        nw4r::lyt::Pane* root = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::lyt::Pane* layoutRoot = mpLayout->GetRootPane();
        char buf1[0x20];
        char buf2[0x20];
        for (u8 i = 0; i < 8; i++) {
            sprintf(buf1, "txt_para7%02d", i * 2 + 0x13);
            sprintf(buf2, "txt_value7%02d", i + 0x10);
            LayoutSetTextBoxFmtValue(mpLayout, buf1, "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, buf2, "", 0);
        }

        u8 row = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = ids2[i];
            s32 val = vals2[i];
            u8 flag = flags2[i];
            u8 cf = cmp[i];
            if (id == 0) continue;
            sprintf(buf1, "txt_para7%02d", row * 2 + 0x13);
            sprintf(buf2, "txt_value7%02d", row + 0x10);
            nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName(buf1, true);
            nw4r::math::VEC3 quad = ScalePaneWorldPos(pane1, root, layoutRoot);
            // The rows go into two columns of four by turns.
            u8 idx = 0.5f * (f32)row;
            if ((row % 2) != 0) idx += 4;
            if ((u8)idx < 12) {
                mPage.mItemIds[(u8)idx] = id;
            }
            if ((u8)idx < 12) {
                mPage.mKinds[(u8)idx] = 3;
            }
            if ((u8)idx < 12) {
                mPage.mRanks[(u8)idx] = flag;
            }
            if ((u8)idx < 12) {
                mPage.mValues[(u8)idx] = (s16)val;
            }
            mPage.SetPos((u8)idx, quad);
            LayoutSetTextBoxFmtValue(mpLayout, buf1, BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", id), 0);
            if (val == 0) {
                LayoutSetTextBoxFmtValue(mpLayout, buf2, "", 0);
            } else {
                u8 rvs = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "rvs_type", id);
                if (rvs != 0) {
                    if (rvs == 3 || rvs == 4) {
                        textBuffer.format("%d%s", (s32)val, BdatTouchStringCell("MNU_item", "name", 0x21));
                    } else {
                        textBuffer.format("%d ", (s32)val);
                    }
                } else {
                    textBuffer.format("%d ", (s32)val);
                }
                LayoutSetTextBoxFmtValue(mpLayout, buf2, textBuffer.mString, 0);
                if (newItem != NULL && canEquip == 0 &&
                    (slot != 0 || type == ITEM_KIND_WEAPON || !TestBdatFlag(member, newItem))) {
                    LayoutSetTextBoxFmtValue(mpLayout, buf2, "", 0);
                }
            }
            GXColorS10 q1 = itemBoxInfo_labelNeutralTop;
            GXColorS10 q2 = itemBoxInfo_labelNeutralBottom;
            GXColorS10 q3 = itemBoxInfo_valueNeutralTop;
            GXColorS10 q4 = itemBoxInfo_valueNeutralBottom;
            s32 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", id);
            if (val >= cap) {
                q1 = itemBoxInfo_labelSpecialTop;
                q2 = itemBoxInfo_labelSpecialBottom;
                q3 = itemBoxInfo_valueSpecialTop;
                q4 = itemBoxInfo_valueSpecialBottom;
            } else if (cf == 1) {
                q1 = itemBoxInfo_labelUpTop;
                q2 = itemBoxInfo_labelUpBottom;
                q3 = itemBoxInfo_valueUpTop;
                q4 = itemBoxInfo_valueUpBottom;
            } else if (cf == 2) {
                q1 = itemBoxInfo_labelDownTop;
                q2 = itemBoxInfo_labelDownBottom;
                q3 = itemBoxInfo_valueDownTop;
                q4 = itemBoxInfo_valueDownBottom;
            }
            if (newItem != NULL && canEquip == 0) {
                q1 = itemBoxInfo_slotValueTop;
                q2 = itemBoxInfo_slotValueBottom;
                q3 = itemBoxInfo_nameValueTop;
                q4 = itemBoxInfo_nameValueBottom;
            }
            PaneMatSetTevColorsByName(mpLayout, buf1, &q1, &q2);
            PaneMatSetTevColorsByName(mpLayout, buf2, &q3, &q4);
            row++;
        }
    }
}

CItemBoxInfoEntry::CItemBoxInfoEntry(u16 id, u32 v, u8 st) {
    itemId = id;
    value = v;
    state = st;
}

s32 CItemBoxInfo::CalcBonus1(u16 member, s32 damage, CItemData* data) {
    u32 t1 = GetCondStat(member, 0x2d);
    u32 t2 = GetEffect(member, 0x52, data);
    return 0.01f * (damage * (s32)(t2 + t1 + 0x64));
}

s32 CItemBoxInfo::CalcBonus2(u16 member, s32 damage, CItemData* data) {
    u32 t1 = GetCondStat(member, 0x2d);
    u32 t2 = GetEffect(member, 0x53, data);
    return 0.01f * (damage * (s32)(t2 + t1 + 0x64));
}
// Sum of one effect over the member's equipment, with the candidate in place of the item
// it would replace. Limited by the skill's cap.
s32 CItemBoxInfo::GetEffect(u16 member, u32 category, CItemData* data) {
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    s16 slotIds[6];
    slotIds[0] = lookup->equip.items[5];
    slotIds[1] = lookup->equip.items[0];
    slotIds[2] = lookup->equip.items[1];
    slotIds[3] = lookup->equip.items[2];
    slotIds[4] = lookup->equip.items[3];
    slotIds[5] = lookup->equip.items[4];
    u8 bytes[6] = { 2, 4, 5, 6, 7, 8 };
    u32 result = 0;
    for (u32 slot = 0; slot < 6; slot++) {
        s16 id = slotIds[(u8)slot];
        if (id != -1) {
            CItemData* item = CItemBlock::getKindItem(bytes[(u8)slot], id);
            if (data != NULL &&
                (s32)bytes[(u8)slot] == (s32)(data)->mWord.mKind)
                item = data;
            if (item != NULL && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                u8 count = inst->getSlotNum(item);
                for (u8 j = 0; j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 v = inst2->getSlotGemId(item, j);
                    if (v != -1) {
                        CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                        if (r != NULL && r->mBits != 0) {
                            CItemImpl* inst3 = r->getImpl();
                            u16 cat = inst3->getSkillId(r);
                            if (category == cat) {
                                CItemImpl* inst4 = r->getImpl();
                                result += inst4->getSkillValue(r);
                            }
                        }
                    } else {
                        CItemImpl* inst5 = item->getImpl();
                        CItemRec* sub = inst5->getSlotGem(item, j);
                        if (sub != NULL) {
                            if (category == sub->mSlot.mId) {
                                result += (s16)sub->mWord.mValue;
                            }
                        }
                    }
                }
            }
        } else {
            if (data != NULL) {
                CItemData* itemB = NULL;
                if ((s32)bytes[(u8)slot] ==
                    (s32)(data)->mWord.mKind)
                    itemB = data;
                if (itemB != NULL && itemB->mBits != 0) {
                    CItemImpl* instB = itemB->getImpl();
                    u8 countB = instB->getSlotNum(itemB);
                    for (u8 j = 0; j < countB; j++) {
                        CItemImpl* inst2B = itemB->getImpl();
                        s16 v = inst2B->getSlotGemId(itemB, j);
                        if (v != -1) {
                            CItemData* rB = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                            if (rB != NULL && rB->mBits != 0) {
                                CItemImpl* inst3B = rB->getImpl();
                                u16 catB = inst3B->getSkillId(rB);
                                if (category == catB) {
                                    CItemImpl* inst4B = rB->getImpl();
                                    result += inst4B->getSkillValue(rB);
                                }
                            }
                        } else {
                            CItemImpl* inst5B = itemB->getImpl();
                            CItemRec* subB = inst5B->getSlotGem(itemB, j);
                            if (subB != NULL) {
                                if (category == subB->mSlot.mId) {
                                    result += (s16)subB->mWord.mValue;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    u16 cap = (u16)BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", category);
    if ((s32)cap < (s32)result) result = cap;
    return result;
}

// Slots 1 to 3 are the weapon's gems, 4 to 8 the gems of the armour pieces. An equipped
// candidate counts as absent, so it is not added twice.
s32 CItemBoxInfo::SumGemBonus(u16 member, u32 category, CItemData* candidate, s32 slot) {
    (void)this;
    u32 type = 0;
    u32 index = 0;
    switch (slot) {
        case 1:
        case 2:
        case 3:
            index = (u8)(slot - 1);
            type = ITEM_KIND_WEAPON;
            break;
        case 4: type = ITEM_KIND_HEAD; index = 0; break;
        case 5: type = ITEM_KIND_BODY; index = 0; break;
        case 6: type = ITEM_KIND_ARM; index = 0; break;
        case 7: type = ITEM_KIND_WAIST; index = 0; break;
        case 8: type = ITEM_KIND_LEGG; index = 0; break;
        default: break;
    }
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    s16 ids[6];
    ids[0] = lookup->equip.items[5];
    ids[1] = lookup->equip.items[0];
    ids[2] = lookup->equip.items[1];
    ids[3] = lookup->equip.items[2];
    ids[4] = lookup->equip.items[3];
    ids[5] = lookup->equip.items[4];
    // item type of each equipment slot
    u8 bytes[6] = { 2, 4, 5, 6, 7, 8 };
    s32 sum = 0;
    // Is the candidate one of the gems already set?
    u32 found = 0;
    for (u32 i = 0; i < 6; i++) {
        s16 id = ids[(u8)i];
        if (id == -1) continue;
        CItemData* item = CItemBlock::getKindItem(bytes[(u8)i], id);
        if (item == NULL || item->mBits == 0) continue;
        CItemImpl* inst = item->getImpl();
        u8 count = inst->getSlotNum(item);
        for (u32 j = 0; (u8)j < count; j++) {
            CItemImpl* inst2 = item->getImpl();
            s16 v = inst2->getSlotGemId(item, (u8)j);
            if (v == -1) continue;
            CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
            if (r == NULL || r->mBits == 0) continue;
            if (r == candidate) {
                candidate = NULL;
                found = 1;
                break;
            }
        }
        if (found) break;
    }
    for (u32 i = 0; i < 6; i++) {
        s16 id = ids[(u8)i];
        if (id == -1) continue;
        u8 slotB = bytes[(u8)i];
        CItemData* item = CItemBlock::getKindItem(slotB, id);
        if (item == NULL || item->mBits == 0) continue;
        CItemImpl* inst = item->getImpl();
        u8 count = inst->getSlotNum(item);
        for (u32 j = 0; (u8)j < count; j++) {
            if (candidate != NULL && slotB == type && (u8)j == index) {
                CItemImpl* instA = candidate->getImpl();
                u16 cat = instA->getSkillId(candidate);
                if (category == (u32)cat) {
                    CItemImpl* instB = candidate->getImpl();
                    sum += (s32)instB->getSkillValue(candidate);
                }
            } else {
                CItemImpl* instC = item->getImpl();
                s16 v = instC->getSlotGemId(item, (u8)j);
                if (v != -1) {
                    CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                    if (r != NULL && r->mBits != 0) {
                        CItemImpl* instD = r->getImpl();
                        u16 cat2 = instD->getSkillId(r);
                        if (category == (u32)cat2) {
                            CItemImpl* instE = r->getImpl();
                            sum += (s32)instE->getSkillValue(r);
                        }
                    }
                } else {
                    CItemImpl* instF = item->getImpl();
                    CItemRec* sub = instF->getSlotGem(item, (u8)j);
                    if (sub != NULL && category == (u32)sub->mSlot.mId) {
                        sum += (s16)sub->mWord.mValue;
                    }
                }
            }
        }
    }
    u16 max = (u16)BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", category);
    if (max < sum) sum = max;
    return (u32)sum;
}
s32 CItemBoxInfo::GetCondStat(u16 member, u32 skillId) {
    cf::CActorParamStatusTable* obj;
    s32 result = 0;
    obj = &cf::CtrlObjectParamWork::getCharEntry(member)->mStatusTable;
    if (obj->TestBit(skillId) != 0) {
        result = obj->SumValues(skillId);
    }
    return result;
}

u32 CItemBoxInfo::TestBdatFlag(u32 member, CItemData* data) {
    if (member == 0 || data == 0) return 0;
    char buf[0x20];
    sprintf(buf, "pc%d", member);
    BdatHeader* g = ::cf::CfBdat::spItmEquipListFileData;
    u8 result = BdatGetU8Direct(g, buf, BdatGetItemId(data->mWord.mId));
    return result != 0;
}
u32 CItemBoxInfo::SumTypeCounts(u16 member, u16 itemId) {
    if (member == 0) return 0;
    BdatHeader* g = ::cf::CfBdat::spItmEquipListFileData;
    u16 v1 = itemId ? BdatGetItemType(itemId) : 0;
    u16 v2 = itemId ? BdatGetItemId(itemId) : 0;
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    u32 result = 0;
    for (u32 i = 4; i <= 8; i++) {
        u8 ii = (u8)i;
        if (ii == v1) continue;
        s16 val = -1;
        switch (ii) {
            case ITEM_KIND_HEAD: val = lookup->equip.items[0]; break;
            case ITEM_KIND_BODY: val = lookup->equip.items[1]; break;
            case ITEM_KIND_ARM: val = lookup->equip.items[2]; break;
            case ITEM_KIND_WAIST: val = lookup->equip.items[3]; break;
            case ITEM_KIND_LEGG: val = lookup->equip.items[4]; break;
        }
        if (val == -1) continue;
        CItemData* r = CItemBlock::getKindItem((u8)i, val);
        if (r == NULL) continue;
        if (r->mBits == 0) continue;
        result += BdatGetU8Direct(g, "eva_rate", BdatGetItemId(r->mWord.mId));
    }
    if (itemId != NULL) {
        result += BdatGetU8Direct(g, "eva_rate", v2);
    }
    return result;
}
// True if the member's equipment, with the candidate put on, holds no gem at all.
u32 CItemBoxInfo::CheckGemChain(u16 member, CItemData* data) {
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    s16 ids[6];
    ids[0] = lookup->equip.items[5];
    ids[1] = lookup->equip.items[0];
    ids[2] = lookup->equip.items[1];
    ids[3] = lookup->equip.items[2];
    ids[4] = lookup->equip.items[3];
    ids[5] = lookup->equip.items[4];
    // item type of each equipment slot
    u8 bytes[6] = { 2, 4, 5, 6, 7, 8 };
    for (u8 i = 0; i < 6; i++) {
        s16 id = ids[i];
        if (id != -1) {
            u8 slot = bytes[i];
            CItemData* item = CItemBlock::getKindItem(slot, id);
            if (data != NULL && slot == (s32)data->mWord.mKind) item = data;
            if (item != NULL && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                u8 count = inst->getSlotNum(item);
                for (u8 j = 0; j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 v = inst2->getSlotGemId(item, j);
                    if (v != -1) {
                        CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                        if (r != NULL && r->mBits != 0) return 0;
                    } else {
                        CItemImpl* inst3 = item->getImpl();
                        CItemRec* sub = inst3->getSlotGem(item, j);
                        if (sub != NULL && sub->mSlot.mId != 0) return 0;
                    }
                }
            }
        } else {
            if (data != NULL) {
                CItemData* item = NULL;
                if (bytes[i] == (s32)data->mWord.mKind) item = data;
                if (item != NULL && item->mBits != 0) {
                    CItemImpl* inst = item->getImpl();
                    u8 count = inst->getSlotNum(item);
                    for (u8 j = 0; j < count; j++) {
                        CItemImpl* inst2 = item->getImpl();
                        s16 v = inst2->getSlotGemId(item, j);
                        if (v != -1) {
                            CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                            if (r != NULL && r->mBits != 0) return 0;
                        } else {
                            CItemImpl* inst3 = item->getImpl();
                            CItemRec* sub = inst3->getSlotGem(item, j);
                            if (sub != NULL && sub->mSlot.mId != 0) return 0;
                        }
                    }
                }
            }
        }
    }
    return 1;
}

bool CItemBoxInfo::OnFileEvent(CEventFile* file) {
    CFileHandle* fh = file->mFileHandle;
    if (mFileHandle1 == fh) {
        mRegion1.createRegion(mtl::MemManager::getHandleMEM2(), 0x14000,
                                      "CItemBoxInfo", 1);
        CLayoutRegionScope host(&mRegion1);
        u8* data = mFileHandle1->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(data, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf02_box02_inf.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf02_box02_inf_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc, "mf02_box02_inf_info_in.brlan");
        nw4r::lyt::Pane* root = mpLayout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(root, fontObj->getFont());

        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        setLayoutTextBoxFont(mpLayout, "txt_value02", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value08", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value09", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value04", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value07", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value22", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value50", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value51", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value30", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value31", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value32", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value33", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value34", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_ethvalue01", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_ethvalue02", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_ethvalue03", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_gold01_00", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value700", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value702", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value703", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value704", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value705", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value708", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value710", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value706", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value709", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value712", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value714", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value715", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value716", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value717", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value718", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value719", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value720", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value721", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value722", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value723", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_para704", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_scnd01", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_scnd02", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_scnd03", battleFont02);

        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mpLayout->Animate(0);

        if (mKind != 1 && mKind != 2) {
            mpLayout->GetRootPane()->FindPaneByName("nul_shop", true)->SetVisible(false);
        }
        if (mKind != 3) {
            mpLayout->GetRootPane()->FindPaneByName("nul_excange", true)->SetVisible(false);
        }

        LayoutSetTextBoxFmtValue(mpLayout, "txt_para01",
                      BdatTouchStringCell("MNU_item", "name", 0xa), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para04",
                      BdatTouchStringCell("MNU_item", "name", 0xd), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para08",
                      BdatTouchStringCell("MNU_item", "name", 0x11), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para10",
                      BdatTouchStringCell("MNU_item", "name", 0x12), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para11",
                      BdatTouchStringCell("MNU_item", "name", 0xc), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para22",
                      BdatTouchStringCell("MNU_item", "name", 0x13), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para30",
                      BdatTouchStringCell("MNU_item", "name", 0x18), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para50",
                      BdatTouchStringCell("MNU_item", "name", 0x18), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para60",
                      BdatTouchStringCell("MNU_item", "name", 0x24), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para61",
                      BdatTouchStringCell("MNU_item", "name", 0x25), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para700",
                      BdatTouchStringCell("MNU_item", "name", 0x70), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para702",
                      BdatTouchStringCell("MNU_item", "name", 0x72), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para703",
                      BdatTouchStringCell("MNU_item", "name", 0x73), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para705",
                      BdatTouchStringCell("MNU_item", "name", 0x74), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para706",
                      BdatTouchStringCell("MNU_item", "name", 0x79), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para708",
                      BdatTouchStringCell("MNU_item", "name", 0x75), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para709",
                      BdatTouchStringCell("MNU_item", "name", 0x7b), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para710",
                      BdatTouchStringCell("MNU_item", "name", 0x76), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para713",
                      BdatTouchStringCell("MNU_item", "name", 0x77), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para716",
                      BdatTouchStringCell("MNU_item", "name", 0x78), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para717",
                      BdatTouchStringCell("MNU_item", "name", 0x7e), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para23",
                      BdatTouchStringCell("MNU_item", "name", 0x2f), 0);

        if ((u8)(mKind + 255) <= 1) {
            char* label = BdatTouchStringCell("MNU_item", "name", 3);
            ml::FixStr<32> caption;
            caption.format("%d%s", CItemBlock::getMoney(), label);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_gold01_00",
                          caption.c_str(), 0);
        } else if (mKind == 3) {
            u8 kind = (u8)getNpcRace(mMode);
            char* s;
            if (kind == 0) {
                s = BdatTouchStringCell("MNU_relate", "name", 0x24);
            } else {
                s = BdatTouchStringCell("MNU_relate", "name", kind + 0x1F);
            }
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npctype", s, 0);
            char* name = BdatGetPtrDirect(
                ::cf::CfBdat::spFldNpcListFileData, "name", mMode);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npcname",
                          GetBdatNameByNumId(name), 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npcframe",
                          BdatTouchStringCell("MNU_item", "name", 0x2d), 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_excange00",
                          "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_excange01",
                          "", 0);
        }

        // Take the colours of the layout as they are; the renderers swap them per row.
        nw4r::lyt::Pane* hl = mpLayout->GetRootPane()->FindPaneByName("pic_pcbs01", true);
        GXColorS10 c1 = PaneMatGetS16Quad(hl, 0);
        mColorA = c1;
        GXColorS10 c2 = PaneMatGetS16Quad(hl, 1);
        mColorB = c2;

        nw4r::lyt::Pane* labelPane = mpLayout->GetRootPane()->FindPaneByName("txt_para700", true);
        GXColorS10 c3 = PaneMatGetS16Quad(labelPane, 0);
        itemBoxInfo_labelNeutralTop = c3;
        GXColorS10 c4 = PaneMatGetS16Quad(labelPane, 1);
        itemBoxInfo_labelNeutralBottom = c4;
        {
            s16 a0 = itemBoxInfo_labelNeutralTop.a;
            s16 a1 = itemBoxInfo_labelNeutralBottom.a;
            itemBoxInfo_labelUpTop.a = a0;
            itemBoxInfo_labelUpBottom.a = a1;
            itemBoxInfo_labelDownTop.a = a0;
            itemBoxInfo_labelDownBottom.a = a1;
            itemBoxInfo_labelSpecialTop.a = a0;
            itemBoxInfo_labelSpecialBottom.a = a1;
        }

        nw4r::lyt::Pane* valuePane = mpLayout->GetRootPane()->FindPaneByName("txt_value700", true);
        GXColorS10 c5 = PaneMatGetS16Quad(valuePane, 0);
        itemBoxInfo_valueNeutralTop = c5;
        GXColorS10 c6 = PaneMatGetS16Quad(valuePane, 1);
        itemBoxInfo_valueNeutralBottom = c6;
        {
            s16 a0 = itemBoxInfo_valueNeutralTop.a;
            s16 a1 = itemBoxInfo_valueNeutralBottom.a;
            itemBoxInfo_valueUpTop.a = a0;
            itemBoxInfo_valueUpBottom.a = a1;
            itemBoxInfo_valueDownTop.a = a0;
            itemBoxInfo_valueDownBottom.a = a1;
            itemBoxInfo_valueSpecialTop.a = a0;
            itemBoxInfo_valueSpecialBottom.a = a1;
        }

        nw4r::lyt::Pane* slotPane = mpLayout->GetRootPane()->FindPaneByName("txt_para01", true);
        GXColorS10 c7 = PaneMatGetS16Quad(slotPane, 0);
        itemBoxInfo_slotLabelTop = c7;
        GXColorS10 c8 = PaneMatGetS16Quad(slotPane, 1);
        itemBoxInfo_slotLabelBottom = c8;
        itemBoxInfo_slotValueTop.a = itemBoxInfo_slotLabelTop.a;
        itemBoxInfo_slotValueBottom.a = itemBoxInfo_slotLabelBottom.a;

        nw4r::lyt::Pane* namePane = mpLayout->GetRootPane()->FindPaneByName("txt_value02", true);
        GXColorS10 c9 = PaneMatGetS16Quad(namePane, 0);
        itemBoxInfo_nameLabelTop = c9;
        GXColorS10 c10 = PaneMatGetS16Quad(namePane, 1);
        itemBoxInfo_nameLabelBottom = c10;
        itemBoxInfo_nameValueTop.a = itemBoxInfo_nameLabelTop.a;
        itemBoxInfo_nameValueBottom.a = itemBoxInfo_nameLabelBottom.a;

        StampSlotTex();

        LayoutSetTextBoxFmtValue(mpLayout, "txt_scnd00",
                      BdatTouchStringCell("MNU_item", "name", 6), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_scnd02",
                      BdatTouchStringCell("MNU_item", "name", 9), 0);
        setLayoutTextBoxNumber(mpLayout, "txt_scnd01", (u8)0);
        setLayoutTextBoxNumber(mpLayout, "txt_scnd03", (u8)0);
        mpLayout->GetRootPane()->FindPaneByName("nul_scnd", true)->SetVisible(false);

        nw4r::lyt::Pane* cacheRoot = mpLayout->GetRootPane();
        mSlotPane0 = cacheRoot->FindPaneByName("txt_value703", true);
        mSlotPane1 = cacheRoot->FindPaneByName("txt_para703", true);
        mSlotPane2 = cacheRoot->FindPaneByName("txt_value704", true);
        mSlotPane3 = cacheRoot->FindPaneByName("txt_para704", true);
        mSlotPane4 = cacheRoot->FindPaneByName("txt_value705", true);
        mSlotPane5 = cacheRoot->FindPaneByName("txt_para705", true);
        mSlotPane6 = cacheRoot->FindPaneByName("txt_value708", true);
        mSlotPane7 = cacheRoot->FindPaneByName("txt_para708", true);
        mSlotPane8 = cacheRoot->FindPaneByName("txt_value710", true);
        mSlotPane9 = cacheRoot->FindPaneByName("txt_para710", true);
        mSlotPane10 = cacheRoot->FindPaneByName("txt_value706", true);
        mSlotPane11 = cacheRoot->FindPaneByName("txt_para706", true);
        mSlotPane12 = cacheRoot->FindPaneByName("txt_value712", true);
        mSlotPane13 = cacheRoot->FindPaneByName("txt_para713", true);
        mSlotPane14 = cacheRoot->FindPaneByName("txt_value714", true);
        mSlotPane15 = cacheRoot->FindPaneByName("txt_para716", true);
        mSlotPane16 = cacheRoot->FindPaneByName("txt_value709", true);
        mSlotPane17 = cacheRoot->FindPaneByName("txt_para709", true);
        mSlotPane18 = cacheRoot->FindPaneByName("txt_value715", true);
        mSlotPane19 = cacheRoot->FindPaneByName("txt_para717", true);

        Activate();
        mFileHandle1 = 0;
        mRegion1.validateHeap();
        return true;
    }
    if (mFileHandle2 == fh) {
        mRegion2.createRegion(mtl::MemManager::getHandleMEM2(), 0x100,
                                      "CItemBoxInfoTex", 1);
        CLayoutRegionScope host(&mRegion2);
        u8* texData = mFileHandle2->getData();
        mtl::MemManager::setMemInitFlag(false);
        nw4r::lyt::ArcResourceAccessor* acc2 = CLibLayout::createArcResourceAccessor();
        mTexArcResAcc = acc2;
        acc2->Attach(texData, "arc");
        Activate();
        mFileHandle2 = 0;
        mRegion2.validateHeap();
        return true;
    }
    return false;
}

CItemBoxInfo2::CItemBoxInfo2(u8 kind, u16 mode)
    : mFileHandle1(NULL), mFileHandle2(NULL), mArcResAcc(NULL), mTexArcResAcc(NULL), mpLayout(NULL),
      mAnimIn(NULL), mAnimInfoIn(NULL),
      mSlotPane0(NULL), mSlotPane1(NULL), mSlotPane2(NULL), mSlotPane3(NULL), mSlotPane4(NULL),
      mSlotPane5(NULL), mSlotPane6(NULL), mSlotPane7(NULL), mSlotPane8(NULL), mSlotPane9(NULL),
      mSlotPane10(NULL), mSlotPane11(NULL), mSlotPane12(NULL), mSlotPane13(NULL), mSlotPane14(NULL),
      mSlotPane15(NULL), mSlotPane16(NULL), mSlotPane17(NULL), mSlotPane18(NULL), mSlotPane19(NULL),
      mActive(0), mState(0), mCurrent(0), mVisible(1),
      mKind(kind), mMode(mode) {
    mPage.Reset();
}

CItemBoxInfo2::~CItemBoxInfo2() {}

void CItemBoxInfo2::LoadFiles() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mFileHandle1 = CDeviceFile::readFile(handle, "menu/jp/ItemBoxInfo.arc", this, 0, 0);
    handle = mtl::MemManager::getHandleMEM2();
    mFileHandle2 = CDeviceFile::readFile(handle, "menu/jp/tpl/CrystalIcon.arc", this, 0, 0);
}

void CItemBoxInfo2::UpdateAnims() {
    if (mActive != 0) {
        switch (mState) {
            case CItemBoxInfo::STATE_OPENING: OpenPhase1(); break;
            case CItemBoxInfo::STATE_OPENING_INFO: OpenPhase2(); break;
            case CItemBoxInfo::STATE_CLOSING_INFO: ClosePhase1(); break;
            case CItemBoxInfo::STATE_CLOSING: ClosePhase2(); break;
        }
        mpLayout->Animate(0);
    }
}

void CItemBoxInfo2::DrawLayout(nw4r::lyt::DrawInfo* drawInfo) {
    if (mActive != 0) {
        drawLayout(mpLayout, drawInfo, 0, 1);
    }
}

void CItemBoxInfo2::UnloadFiles() {
    closeFileHandle(&mFileHandle1);
    closeFileHandle(&mFileHandle2);
    mActive = 0;
    if (mpLayout != 0) {
        delete mpLayout;
        mpLayout = 0;
    }
    mAnimIn = 0;
    mAnimInfoIn = 0;
    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mTexArcResAcc);
    mRegion1.deleteRegion();
    mRegion2.deleteRegion();
}

u32 CItemBoxInfo2::GetState() {
    return mCurrent;
}

void CItemBoxInfo2::Open() {
    if (mState != CItemBoxInfo::STATE_CLOSED) return;
    mState = CItemBoxInfo::STATE_OPENING;
    mVisible = 0;
    StampSlotTex();
}

void CItemBoxInfo2::Close() {
    if (mState == CItemBoxInfo::STATE_OPEN) {
        mState = CItemBoxInfo::STATE_CLOSING_INFO;
        mVisible = 0;
    }
}

void CItemBoxInfo2::SetItem(u16 itemId, CItemData* data, u8 partyIndex, u32 canEquip) {
    mPage.Clear();
    SetupDetail(itemId, data, partyIndex, canEquip);
    CItemData* item = data != NULL ? data : NULL;
    u16 id = item != NULL ? item->mWord.mId : 0;
    if (mKind == 4) itemId = id;
    int kind = (u8)BdatGetItemType(itemId);
    if (item != NULL && (item->IsKind9State2() != 0 || item->IsKind9State3())) kind = 9;
    switch (kind) {
    case ITEM_KIND_WEAPON:
        RenderKind2(itemId, data, partyIndex);
        break;
    case ITEM_KIND_GEM:
        RenderKind3(itemId, data, partyIndex);
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        RenderDetail(itemId, data, partyIndex);
        break;
    case ITEM_KIND_CRYSTAL:
        RenderSlotList(itemId, data);
        break;
    case ITEM_KIND_COLLECT:
        RenderLabels(itemId);
        break;
    case ITEM_KIND_ARTS:
        RefreshSlotRows(itemId);
        break;
    default:
        SetupSlotPanes();
        ResetRowPanes();
        ClearTripleRows();
        ApplySelColors();
        ClearQuadTexts();
        ClearPairTexts();
        ClearSlotTexts();
        break;
    }
    char* s = BdatTouchStringCell("MNU_item", "name", 3);
    ml::FixStr<32> caption;
    caption.format("%d%s", CItemBlock::getMoney(), s);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_gold01_00", caption.c_str(), 0);
}
void CItemBoxInfo2::SetNamedText(int index, char* text) {
    char buf[0x20];
    sprintf(buf, "txt_excange%02d", index);
    LayoutSetTextBoxFmtValue(mpLayout, buf, text, 0);
}

nw4r::math::VEC3 CItemBoxInfo2::GetSlotPos(u8 index) {
    char buf[0x20];
    sprintf(buf, "pic_pcbs%02d", index + 1);
    nw4r::lyt::Pane* root = mpLayout->GetRootPane();
    nw4r::math::VEC3 pos = ScalePaneWorldPos(root->FindPaneByName(buf, true),
                      root->FindPaneByName("nul_proportion", true), root);
    return pos;
}
void CItemBoxInfo2::OpenPhase1() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimInfoIn, true);
        mState = CItemBoxInfo::STATE_OPENING_INFO;
    }
}

void CItemBoxInfo2::OpenPhase2() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = CItemBoxInfo::STATE_OPEN;
        mVisible = 1;
    }
}

void CItemBoxInfo2::ClosePhase1() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mState = CItemBoxInfo::STATE_CLOSING;
    }
}
void CItemBoxInfo2::ClosePhase2() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mVisible = 1;
        mState = CItemBoxInfo::STATE_CLOSED;
    }
}

CItemBoxCompRecord CItemBoxInfo2::BuildCmpRecord(u16 itemId) {
    CItemBoxCompRecord rec;
    if (itemId == 0) {
        memset(&rec, 0, 0x34);
        return rec;
    }
    {
        BdatHeader* global = ::cf::CfBdat::spItmWpnListFileData;
        BdatGetItemType(itemId);
        u16 v2 = BdatGetItemId(itemId);
        rec.s2C = BdatGetU16Direct(global, "dmg_low", v2);
        rec.s2E = BdatGetU16Direct(global, "dmg_hi", v2);
        rec.s30 = BdatGetU8Direct(global, "arm_phy", v2);
        rec.s32 = BdatGetU8Direct(global, "arm_eth", v2);
        rec.s34 = BdatGetU8Direct(global, "att_lev", v2);
        rec.f38 = BdatGetU8Direct(global, "speed", v2) / 10.0f;
        rec.s3C = BdatGetU8Direct(global, "grd_rate", v2);
        if (BdatGetU8Direct(global, "flag", v2) & 4) {
            cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
            u16 r = lookup->getTableLevel();
            rec.s2C = 1.4f * (f32)(rec.s2C * r);
            u32 artsWord2 = lookup->getTableLevel();
            rec.s2E = (s16)(1.5f * (f32)(rec.s2E * (u16)artsWord2));
            if (rec.s2C >= 999) rec.s2C = 999;
            if (rec.s2E >= 999) rec.s2E = 999;
        }
        for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
            u8 slot = getPartyPcId(i);
            char buf[0x20];
            sprintf(buf, "equip_pc%d", (u8)slot);
            rec.flags[0][(u8)i] = BdatGetU8Direct(global, buf, v2) != 0;
            if ((u8)slot == 0xb && v2 == 0x4c) rec.flags[0][(u8)i] = 1;
            if (rec.flags[0][(u8)i] == 0) continue;
            rec.f38 += getAttackInterval((u8)slot);
            cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)slot);
            CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, lookup->equip.items[5]);
            if (item == NULL || item->mBits == 0) continue;
            u32 cat = BdatGetItemId(item->mWord.mId);
            u16 n1 = BdatGetU16Direct(global, "dmg_low", cat);
            u16 n2 = BdatGetU16Direct(global, "dmg_hi", cat);
            f32 ratio = (f32)(BdatGetU8Direct(global, "speed", cat) / 10.0f);
            f32 slotRatio = calcDamageRate((u32)n1, (u32)n2, 0, ratio);
            u8 armPhy = BdatGetU8Direct(global, "arm_phy", cat);
            u8 armEth = BdatGetU8Direct(global, "arm_eth", cat);
            if (rec.blendScore > slotRatio) rec.flags[1][(u8)i] = 1;
            else if (rec.blendScore < slotRatio) rec.flags[1][(u8)i] = 2;
            else rec.flags[1][(u8)i] = 0;
            if (rec.s30 > armPhy) rec.flags[2][(u8)i] = 1;
            else if (rec.s30 < armPhy) rec.flags[2][(u8)i] = 2;
            else rec.flags[2][(u8)i] = 0;
            if (rec.s32 > armEth) rec.flags[3][(u8)i] = 1;
            else if (rec.s32 < armEth) rec.flags[3][(u8)i] = 2;
            else rec.flags[3][(u8)i] = 0;
        }
        rec.blendScore = calcDamageRate((u16)rec.s2C, (u16)rec.s2E, 0, rec.f38);
    }
    return rec;
}
// As CItemBoxInfo::BuildSlotFlags, but a member without the needed armour skill still gets
// the comparison.
CItemBoxSlotFlags CItemBoxInfo2::BuildSlotFlags(u16 item) {
    CItemBoxSlotFlags rec;
    if (item == 0) {
        memset(&rec, 0, 0x1C);
        return rec;
    }
    BdatHeader* global = ::cf::CfBdat::getItmEquipList();
    u16 type = BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    rec.v[0] = BdatGetU8Direct(global, "arm_phy", id);
    rec.v[1] = BdatGetU8Direct(global, "arm_eth", id);
    rec.v[2] = BdatGetU8Direct(global, "eva_rate", id);
    u8 reqKind = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", id);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 slot = getPartyPcId(i);
        char buf[0x20];
        sprintf(buf, "pc%d", (u8)slot);
        rec.equipable[(u8)i] = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, buf, id) != 0;
        if (rec.equipable[(u8)i] == 0) continue;
        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry((u8)slot);
        cf::CActorParamStatusTable* counters = &member->mStatusTable;
        // Medium and heavy armour also need the member's skill for it.
        if ((u8)reqKind == 3) {
            if (counters->TestBit(0x85) == 0) {
                rec.equipable[(u8)i] = 0;
                continue;
            }
        } else if ((u8)reqKind == 2) {
            if (counters->TestBit(0x84) == 0) {
                rec.equipable[(u8)i] = 0;
                continue;
            }
        }
        s16 value = -1;
        switch ((u16)type) {
            case ITEM_KIND_HEAD: value = member->equip.items[0]; break;
            case ITEM_KIND_BODY: value = member->equip.items[1]; break;
            case ITEM_KIND_ARM: value = member->equip.items[2]; break;
            case ITEM_KIND_WAIST: value = member->equip.items[3]; break;
            case ITEM_KIND_LEGG: value = member->equip.items[4]; break;
        }
        if (value < 0) continue;
        CItemData* equipped = CItemBlock::getKindItem((u16)type, value);
        if (equipped == NULL || equipped->mBits == 0) continue;
        u32 cat = BdatGetItemId(equipped->mWord.mId);
        u8 n1 = BdatGetU8Direct(global, "arm_phy", cat);
        u8 n2 = BdatGetU8Direct(global, "arm_eth", cat);
        if (rec.v[0] > n1) rec.cmp0[(u8)i] = 1;
        else if (rec.v[0] < n1) rec.cmp0[(u8)i] = 2;
        else rec.cmp0[(u8)i] = 0;
        if (rec.v[1] > n2) rec.cmp1[(u8)i] = 1;
        else if (rec.v[1] < n2) rec.cmp1[(u8)i] = 2;
        else rec.cmp1[(u8)i] = 0;
    }
    return rec;
}
CItemBoxNameRecord CItemBoxInfo2::BuildNameRec(u16 itemId, CItemData* data) {
    u16 cat;
    u32 wide;
    CItemData* item = data != NULL ? data : NULL;
    BdatHeader* gd8 = ::cf::CfBdat::spBtlSkillListFileData;
    if (data == NULL) {
        BdatGetItemType(itemId);
    }
    if (data != NULL) {
        CItemImpl* inst = item->getImpl();
        cat = inst->getSkillId(item);
    } else {
        cat = BdatGetItemId(itemId);
    }
    u32 count;
    if (data != NULL) {
        CItemImpl* inst = item->getImpl();
        count = (u16)inst->getRank(item);
    } else {
        count = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", itemId);
    }
    CItemBoxNameRecord rec;
    rec.rank = (u8)count;
    rec.rankName = BdatTouchStringCell("MNU_item", "name", 0x1e - ((u8)count - 1));
    char* s2 = BdatTouchStringCell("MNU_shop", "name", 0xf);
    if (data != NULL) {
        CItemImpl* inst = item->getImpl();
        sprintf(rec.value, "%d", inst->getSkillValue(item));
    } else {
        sprintf(rec.value, "%s", s2);
    }
    rec.valueType = BdatGetU8Direct(gd8, "rvs_type", (u16)cat);
    rec.element = BdatGetU8Direct(gd8, "atr_type", (u16)cat);
    rec.color = 0xFFFFFFFF;
    switch (rec.element) {
        case cf::ELEMENT_FIRE: rec.color = 0xFF0000FF; break;
        case cf::ELEMENT_WATER: rec.color = 0x0000FFFF; break;
        case cf::ELEMENT_ELECTRIC: rec.color = 0xFFFF00FF; break;
        case cf::ELEMENT_ICE: rec.color = 0x00FFFFFF; break;
        case cf::ELEMENT_WIND: rec.color = 0x00FF00FF; break;
        case cf::ELEMENT_EARTH: rec.color = 0x775544FF; break;
    }
    sprintf(rec.text, "%s", BdatGetPtrDirect(gd8, "rvs_caption", (u16)cat));
    wide = 1;
    if (CDeviceSC::getLanguage() != SC_LANG_FR) {
        if (CDeviceSC::getLanguage() != SC_LANG_DE) {
            wide = 0;
        }
    }
    // $1 stands for the value, $2 for the chance at the item's rank.
    char* cur = rec.text;
    while (*cur != 0) {
        if (*cur == '$') {
            char tagText[0x20];
            memset(tagText, 0, sizeof(tagText));
            switch (*++cur) {
            case '1':
                cur++;
                switch (rec.valueType) {
                    case CItemBoxNameRecord::VALUE_NUMBER: sprintf(tagText, "<col=red>%s<col=def>", rec.value); break;
                    case CItemBoxNameRecord::VALUE_NUMBER_2: sprintf(tagText, "<col=red>%s<col=def>", rec.value); break;
                    case CItemBoxNameRecord::VALUE_PERCENT:
                        if (wide) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                    case CItemBoxNameRecord::VALUE_PERCENT_2:
                        if (wide) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                }
                break;
            case '2': {
                cur++;
                const char* labels[7] = { "", itemBoxRankS, itemBoxRankA, itemBoxRankB,
                                          itemBoxRankC, itemBoxRankD, itemBoxRankE };
                u8 r = BdatGetU8Direct(gd8, labels[rec.rank], (u16)cat);
                if (wide) sprintf(tagText, "<col=red>%d %%<col=def>", r);
                else sprintf(tagText, "<col=red>%d%%<col=def>", r);
                break;
            }
            }
            u32 len = 0;
            while (tagText[len++] != '\0') {}
            char rest[0x80];
            sprintf(rest, "%s", cur);
            cur -= 2;
            sprintf(cur, "%s", tagText);
            cur += len - 1;
            sprintf(cur, "%s", rest);
        } else if ((0x81 <= *cur && *cur <= 0x9F) || (0xE0 <= *cur && *cur <= 0xEF)) {
            cur += 2;
        } else {
            cur += 1;
        }
    }
    return rec;
}

CItemBoxLabelRec CItemBoxInfo2::GetLabelRec(u16 item) {
    BdatHeader* tbl = ::cf::CfBdat::spItmCollectListFileData;
    BdatGetItemType(item);
    u16 cat = BdatGetItemId(item);
    CItemBoxLabelRec r;
    r.type = BdatGetU8Direct(tbl, "type", cat);
    r.typeName = BdatTouchStringCell("MNU_collect", "name", r.type);
    r.mapId = BdatGetU8Direct(tbl, "mapID", cat);
    if (r.mapId == 0x1A) {
        r.mapName = BdatTouchStringCell("MNU_collect", "name", 0x14);
    } else {
        r.mapName = BdatGetPtrDirect(::cf::CfBdat::spFldMapListFileData, "name", r.mapId);
    }
    return r;
}

CItemBoxSelRec CItemBoxInfo2::BuildSelRec(u16 item) {
    BdatHeader* global = ::cf::CfBdat::spItmArtsListFileData;
    BdatGetItemType(item);
    u16 v2 = BdatGetItemId(item);
    CItemBoxSelRec rec;
    rec.category = BdatGetU8Direct(global, "memory_type", v2);
    u8 count = BdatGetU8Direct(global, "pc_type", v2);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 a = getPartyPcId(i);
        rec.selected[(u8)i] = a == (u8)count;
    }
    u8 key = BdatGetU8Direct(global, "get_arts", v2);
    u8 val = BdatGetU8ByTableKey("pc_arts", "idx", (u8)key);
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)count);
    u8 cat = (u8)lookup->getCurrentRowKey();
    rec.learned = 0;
    cf::CtrlObjectParamArtsState* entry = &lookup->artsTable.rows[cat].arts[val];
    switch (rec.category) {
        case CItemBoxSelRec::ITEM_SEL_CATEGORY_1: if (entry->mLevel != 0) rec.learned = 1; break;
        case CItemBoxSelRec::ITEM_SEL_CATEGORY_2: if ((entry->mFlags >> 7) & 1) rec.learned = 1; break;
        case CItemBoxSelRec::ITEM_SEL_CATEGORY_3: if ((entry->mFlags >> 6) & 1) rec.learned = 1; break;
    }
    return rec;
}
// As CItemBoxInfo::BuildSlotRec without the skill ids.
CItemBoxSlotRecord CItemBoxInfo2::BuildSlotRec(u16 item, CItemData* data) {
    CItemData* p = data != 0 ? data : 0;
    BdatGetItemType(item);
    BdatGetItemId(item);
    u32 rank = p->getImpl()->getRank(p);
    CItemBoxSlotRecord rec;
    rec.rank = rank;
    rec.rankName = BdatTouchStringCell("MNU_item", "name", 0x1e - ((u8)rank - 1));
    rec.count = 0;
    for (u32 i = 0; i < 4; i++) {
        u32 n = (u16)p->getImpl()->getSlotSkillId(p, (u8)i);
        if ((s32)n > 0) {
            rec.names[rec.count] =
                BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", n);
            rec.values[rec.count] = p->getImpl()->getSlotSkillValue(p, (u8)i);
            rec.count++;
        }
    }
    return rec;
}

void CItemBoxInfo2::RenderKind2(u16 itemId, CItemData* data, u8 partyIndex) {
    SetupSlotPanes();
    CItemBoxCompRecord local = BuildCmpRecord(itemId);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 flag = local.flags[0][(u8)i];
        u32 color = 0x777777FF;
        if (flag != 0) color = 0xFFFFFFFF;
        char paneName[0x20];
        sprintf(paneName, "pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, paneName, color);
        // Only the alpha of the highlight colours.
        GXColorS10 dimA;
        dimA.r = dimA.g = dimA.b = 0;
        dimA.a = mColorA.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mColorB.a;
        GXColorS10 colors[2] = {
            flag ? mColorA : dimA,
            flag ? mColorB : dimB,
        };
        sprintf(paneName, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneName, true);
        if (pane != NULL) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (flag != 0 && (data != NULL || itemId != 0)) {
            u8 slot = (u8)getPartyPcId((u8)i);
            if (slot != 0) {
                cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(slot);
                CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, member->equip.items[5]);
                if (item != NULL && item->mBits != 0) {
                    if (data == item || itemId == (u32)(item->mWord.mId)) {
                        char label[0x20];
                        sprintf(label, "pic_eq%02d", (u8)i + 1);
                        u8 otherSlot = getPartyPcId(partyIndex);
                        TPLPalette* tex;
                        if ((s32)slot == (s32)otherSlot) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", NULL));
                        } else {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", NULL));
                        }
                        if (tex == NULL) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
                        }
                        if (tex != NULL) {
                            PaneSetTexPaletteByName(mpLayout, label, tex);
                        }
                    }
                }
            }
        }
    }
}

void CItemBoxInfo2::RenderDetail(u16 itemId, CItemData* data, u8 partyIndex) {
    ResetRowPanes();
    CItemBoxSlotFlags record = BuildSlotFlags(itemId);
    u32 darkBase = 0x77770000;
    u32 tagHi = 0x74690000;
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 flag = record.equipable[(u8)i];
        u32 color = darkBase + 0x77ff;
        if (flag != 0) color = 0xFFFFFFFF;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, buf, color);
        // Only the alpha of the highlight colours.
        GXColorS10 dimA;
        dimA.r = dimA.g = dimA.b = 0;
        dimA.a = mColorA.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mColorB.a;
        GXColorS10 colors[2] = {
            flag ? mColorA : dimA,
            flag ? mColorB : dimB,
        };
        sprintf(buf, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != NULL) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (flag != 0 && (data != NULL || itemId != 0)) {
            int slot = getPartyPcId(i);
            if (slot != 0) {
                cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(slot);
                u16 category = BdatGetItemType(itemId);
                s16 value = -1;
                switch (category) {
                    case ITEM_KIND_HEAD: value = member->equip.items[0]; break;
                    case ITEM_KIND_BODY: value = member->equip.items[1]; break;
                    case ITEM_KIND_ARM: value = member->equip.items[2]; break;
                    case ITEM_KIND_WAIST: value = member->equip.items[3]; break;
                    case ITEM_KIND_LEGG: value = member->equip.items[4]; break;
                }
                CItemData* item = CItemBlock::getKindItem((u16)category, value);
                if (item != NULL && item->mBits != 0) {
                    if (data == item || itemId == (item->mWord.mId)) {
                        char bufName[0x20];
                        sprintf(bufName, "pic_eq%02d", (u8)i + 1);
                        TPLPalette* tex;
                        if (slot == getPartyPcId(partyIndex)) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(tagHi + 0x6d67, "mf00_reg00_eq01.tpl", NULL));
                        } else {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(tagHi + 0x6d67, "mf00_reg00_eq00.tpl", NULL));
                        }
                        if (tex == NULL) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(tagHi + 0x6d67, "mf00_com00_dmy.tpl", NULL));
                        }
                        if (tex != NULL) {
                            PaneSetTexPaletteByName(mpLayout, bufName, tex);
                        }
                    }
                }
            }
        }
    }
}
void CItemBoxInfo2::RefreshSlotRows(u16 itemId) {
    ApplySelColors();
    ResetRowPanes();
    CItemBoxSelRec local = BuildSelRec(itemId);
    const char* tbl = "MNU_item";
    const char* col = "name";
    u32 row = 0x2c;
    if (local.learned) row = 0x2b;
    char* label = BdatTouchStringCell(tbl, col, row);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", label, 0);
    u32 color;
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 flag = local.selected[(u8)i];
        color = 0x777777ff;
        if (flag) color = 0xFFFFFFFF;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, buf, color);
        // Only the alpha of the highlight colours.
        GXColorS10 dimA;
        dimA.r = dimA.g = dimA.b = 0;
        dimA.a = mColorA.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mColorB.a;
        GXColorS10 colors[2] = {
            flag ? mColorA : dimA,
            flag ? mColorB : dimB,
        };
        sprintf(buf, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != NULL) {
            nw4r::lyt::Material* material = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                material->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
    }
}
void CItemBoxInfo2::RenderKind3(u16 itemId, CItemData* data, u8 partyIndex) {
    ClearQuadTexts();
    ResetRowPanes();
    CItemBoxNameRecord vals = BuildNameRec(itemId, data);
    char textBuf[0x20];

    LayoutSetTextBoxFmtValue(mpLayout, "txt_value50", vals.rankName, 0);
    if ((s8)vals.value[0] == 0x30) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", "", 0);
    } else {
        if (vals.valueType != CItemBoxNameRecord::VALUE_NONE) {
            if (vals.valueType >= CItemBoxNameRecord::VALUE_PERCENT &&
                vals.valueType <= CItemBoxNameRecord::VALUE_PERCENT_2) {
                sprintf(textBuf, "%s%s", vals.value,
                        BdatTouchStringCell("MNU_item", "name", 0x21));
            } else {
                sprintf(textBuf, "%s ", vals.value);
            }
        } else {
            sprintf(textBuf, "%s ", vals.value);
        }
        LayoutSetTextBoxText(mpLayout, "txt_value51", textBuf, 0);
    }

    CItemData* item = data != NULL ? data : NULL;
    const char* txt;
    if (data != NULL) {
        txt = item->getImpl()->getName(item);
    } else {
        txt = BuildItemNameStr(itemId);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para51", txt, 0);

    u16 cat;
    if (data != NULL) {
        cat = item->getImpl()->getSkillId(item);
    } else {
        cat = BdatGetItemId(itemId);
    }
    u8 st = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", (u16)cat);
    char* label = BdatTouchStringCell("MNU_item", "name", (u8)st + 0x15);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para52", label, 0);

    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        sprintf(textBuf, "pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, textBuf, -1);
        GXColorS10 colors[2] = { mColorA, mColorB };
        sprintf(textBuf, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(textBuf, true);
        if (pane != NULL) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (data == NULL) continue;
        int slot = getPartyPcId(i);
        if (slot == 0) continue;
        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(slot);
        // Equipment kinds and the member's equipped ids, weapon first.
        u8 kinds[6] = { 2, 4, 5, 6, 7, 8 };
        s16 ids[6] = { member->equip.items[5], member->equip.items[0], member->equip.items[1],
                       member->equip.items[2], member->equip.items[3], member->equip.items[4] };
        for (u32 j = 0; (u8)j < 6; j++) {
            CItemData* cand = CItemBlock::getKindItem(kinds[(u8)j], ids[(u8)j]);
            if (cand == NULL || cand->mBits == 0) continue;
            u8 cnt = cand->getImpl()->getSlotNum(cand);
            for (u32 k = 0; (u8)k < cnt; k++) {
                int itemVal =
                    cand->getImpl()->getSlotGemId(cand, (u8)k);
                CItemData* hit = CItemBlock::getKindItem(ITEM_KIND_GEM, itemVal);
                if (hit == NULL || hit->mBits == 0 || data != hit) continue;
                char buf2[0x20];
                sprintf(buf2, "pic_eq%02d", (u8)i + 1);
                TPLPalette* tex;
                if (slot == getPartyPcId(partyIndex)) {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", NULL));
                } else {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", NULL));
                }
                if (tex == NULL) {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
                }
                if (tex != NULL) {
                    PaneSetTexPaletteByName(mpLayout, buf2, tex);
                }
            }
        }
    }
}
void CItemBoxInfo2::RenderLabels(u16 itemId) {
    ClearPairTexts();
    ResetRowPanes();
    CItemBoxLabelRec rec = GetLabelRec(itemId);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value60", rec.typeName, 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value61", rec.mapName, 0);
}
union CItemBoxSlotRecAny {
    CItemBoxSlotRecord rec;
    u32 w[9];
};
void CItemBoxInfo2::RenderSlotList(u16 itemId, CItemData* data) {
    ClearSlotTexts();
    ResetRowPanes();
    CItemBoxSlotRecord cur = BuildSlotRec(itemId, data);
    ml::FixStr<32> text(false);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value30", cur.rankName, 0);
    for (u8 i = 0; i < cur.count; i++) {
        char paneName[0x20];
        sprintf(paneName, "txt_para%02d", i * 2 + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, paneName, cur.names[i], 0);
        text.clear();
        sprintf(paneName, "txt_value%02d", i + 0x1f);
        text.format("%d%s", cur.values[i],
                    BdatTouchStringCell("MNU_item", "name", 0x21));
        LayoutSetTextBoxFmtValue(mpLayout, paneName, text.c_str(), 0);
    }
}

void CItemBoxInfo2::SetupSlotPanes() {
    u32 idx;
    s16 zero = 0;
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value08", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value09", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", 0);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        idx = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", idx);
        PaneSetVtxColorByName(mpLayout, buf, 0x777777ff);
        GXColorS10 c0;
        c0.b = zero;
        c0.a = mColorA.a;
        c0.g = zero;
        c0.r = zero;
        GXColorS10 c1;
        c1.b = zero;
        c1.a = mColorB.a;
        c1.g = zero;
        c1.r = zero;
        GXColorS10 args[2] = {c0, c1};
        sprintf(buf, "pic_pcbs%02d", idx);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != NULL) {
            nw4r::lyt::Material* material = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                material->SetTevColor((u8)j, args[(u8)j]);
            }
        }
        sprintf(buf, "pic_eq%02d", idx);
        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
        if (tex != NULL) {
            PaneSetTexPaletteByName(mpLayout, buf, tex);
        }
    }
}

void CItemBoxInfo2::ResetRowPanes() {
    u32 slot;
    s16 shade = 0;
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value08", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value09", "", 0);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", 0);
    PaneMatSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    PaneMatSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotValueTop, &itemBoxInfo_slotValueBottom);
    for (u32 index = 0; (u8)index < (u8)getPartyCount(); index++) {
        slot = (u8)index + 1;
        char text[0x20];
        sprintf(text, "pic_pc%02d", slot);
        PaneSetVtxColorByName(mpLayout, text, 0x777777ff);
        GXColorS10 colorA;
        colorA.b = shade;
        colorA.a = mColorA.a;
        colorA.g = shade;
        colorA.r = shade;
        GXColorS10 colorB;
        colorB.b = shade;
        colorB.a = mColorB.a;
        colorB.g = shade;
        colorB.r = shade;
        GXColorS10 args[2] = {colorA, colorB};
        sprintf(text, "pic_pcbs%02d", slot);
        nw4r::lyt::Pane* pPane = mpLayout->GetRootPane()->FindPaneByName(text, true);
        if (pPane != NULL) {
            nw4r::lyt::Material* pMaterial = pPane->GetMaterial();
            for (u32 k = 0; k < 2; k++) {
                pMaterial->SetTevColor((u8)k, args[(u8)k]);
            }
        }
        sprintf(text, "pic_eq%02d", slot);
        TPLPalette* texId = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", NULL));
        if (texId != NULL) {
            PaneSetTexPaletteByName(mpLayout, text, texId);
        }
    }
}
void CItemBoxInfo2::ClearTripleRows() {
    u32 index;
    for (u32 i = 0; i < 3; i++) {
        index = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_ethcol%02d", index);
        nw4r::lyt::Pane* r = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        r->SetVisible(false);
        sprintf(buf, "txt_ethvalue%02d", index);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", 0);
        sprintf(buf, "txt_eth%02d", index);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", 0);
    }
}
void CItemBoxInfo2::ApplySelColors() {
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", "", 0);
    u32 idx;
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        idx = (u32)((u8)i + 1);
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", idx);
        PaneSetVtxColorByName(mpLayout, buf, 0x777777ff);
        // Selection colours: only the alpha of each highlight colour is kept.
        s16 zero = 0;
        GXColorS10 c0;
        c0.b = zero;
        c0.a = mColorA.a;
        c0.g = zero;
        c0.r = zero;
        GXColorS10 c1;
        c1.b = zero;
        c1.a = mColorB.a;
        c1.g = zero;
        c1.r = zero;
        GXColorS10 args[2] = {c0, c1};
        sprintf(buf, "pic_pcbs%02d", idx);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != NULL) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, args[(u8)j]);
            }
        }
    }
}

void CItemBoxInfo2::ClearQuadTexts() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value50",
                  "", 0);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value51",
                  "", 0);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_para52",
                  "", 0);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_para51",
                  "", 0);
}

void CItemBoxInfo2::ClearPairTexts() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value60",
                  "", 0);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value61",
                  "", 0);
}

void CItemBoxInfo2::ClearSlotTexts() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value30",
                  "", 0);
    for (u32 i = 0; i < 4; i++) {
        char buf[0x20];
        sprintf(buf, "txt_para%02d", (u8)i * 2 + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, buf,
                      "", 0);
        sprintf(buf, "txt_value%02d", (u8)i + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, buf,
                      "", 0);
    }
}

void CItemBoxInfo2::StampSlotTex() {
    u8 count = getPartyCount();
    u32 idx;
    for (u32 i = 0; i < 7; i++) {
        if ((u8)i >= count) {
            char bufElse[0x20];
            sprintf(bufElse, "pic_pcbs%02d", (u8)i + 1);
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(bufElse, true);
            pane->SetVisible(false);
        } else {
            u8 slot = (u8)getPartyPcId((u8)i);
            u32 tag = nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE;
            u32 nameId = (u16)BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", slot);
            char* tplName = MakeTplNameSysFile(nameId);
            TPLPalette* found = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(tag, tplName, NULL));
            if (found != NULL) {
                idx = (u32)((u8)i + 1);
                char buf[0x20];
                sprintf(buf, "pic_pc%02d", idx);
                nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
                PaneSetTexPalette(pane2, found);
                PaneSetVtxColorAll(pane2, 0x777777ffu);
                // Selection colours: only the alpha of each highlight colour is kept.
                s16 zero = 0;
                GXColorS10 c0;
                c0.b = zero;
                c0.a = mColorA.a;
                c0.g = zero;
                c0.r = zero;
                GXColorS10 c1;
                c1.b = zero;
                c1.a = mColorB.a;
                c1.g = zero;
                c1.r = zero;
                GXColorS10 args[2] = {c0, c1};
                sprintf(buf, "pic_pcbs%02d", idx);
                nw4r::lyt::Pane* pane3 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
                nw4r::lyt::Material* vertexObj = pane3->GetMaterial();
                for (u32 j = 0; j < 2; j++) {
                    vertexObj->SetTevColor((u8)j, args[(u8)j]);
                }
            }
        }
    }
}
// Shows the box once both its layout and the gem icons are loaded.
void CItemBoxInfo2::Activate() {
    if (mpLayout == 0 || mTexArcResAcc == 0) {
        return;
    }
    mCurrent = 1;
    mActive = 1;
}

// The same as CItemBoxInfoEntry; the original has one for each of the two classes.
struct ItemBoxInfoCopy {
    ItemBoxInfoCopy(unsigned short id = 0, unsigned int v = 0, unsigned char st = 0);

    unsigned short itemId;
    unsigned int value;
    unsigned char state;
};

void CItemBoxInfo2::SetupDetail(u16 itemId, CItemData* data, u8 partyIndex, u32 canEquip) {
    ml::FixStr<32> str;
    // ---- type (main switch key) ----
    u8 type = (u8)BdatGetItemType(itemId);

    cf::CtrlObjectParamPartyIds partyData = cf::CtrlObjectParamWork::getSlots()->ids;
    for (u32 row = 0; row < 2; row++) {
        for (u32 col = 0; col < 3; col++) {
            u8 id = (u8)partyData.arr1[(u8)col];
            if (id != 0) {
                cf::CfObjectActor* actor = findPcByDataId(id);
                if (actor != NULL) {
                    actor->updateStats(NULL);
                }
            }
        }
    }

    // ---- character setup ----
    u8 memberId = getPartyPcId(partyIndex);
    int member = memberId;
    cf::CtrlObjectParamEntry* charObj = cf::CtrlObjectParamWork::getCharEntry(memberId);
    if (findPcByDataId(member) == NULL) {
        charObj->syncParamFromActorEx(1);
    }
    cf::CActorParam* stats = &charObj->mParam;

    // ---- HP values (clamped to 9999) ----
    s32 hp1 = (s32)stats->getHp();
    s32 hp2 = (s32)stats->getMaxHp();
    if (hp1 > 9999) hp1 = 9999;
    if (hp2 > 9999) hp2 = 9999;

    // ---- name / pane text ----
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para736", BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name", member), 0);
    setLayoutTextBoxNumber(mpLayout, "txt_value700", stats->getLevel());
    setLayoutTextBoxNumber(mpLayout, "txt_value702", stats->getTotalExp());
    LayoutSetTextBoxInt(mSlotPane0, hp1);
    LayoutSetTextBoxInt(mSlotPane2, hp2);
    SetLayoutSelfText(mSlotPane3, BdatTouchStringCell("MNU_item", "name", 0x82), 0);

    // ---- stat sub-objects ----
    cf::CActorStats* stA = stats->getTotalStats();
    cf::CActorStats* stB = stats->getTableStats();
    cf::CActorStatRates* stC = stats->getRateBonusSum();
    charObj->equip.getStats(5);

    // ---- arts sum ----
    s32 artsSum = (s32)SumTypeCounts(member, 0);
    u32 w = GetCondStatById(member, 0x97);
    if (w != 0) {
        artsSum = artsSum - (s32)w;
        if (artsSum < 0) artsSum = 0;
    }

    // ---- stat bars (display formula) ----
    s32 bar1 = (s32)(0.01f * ((100.0f + (f32)stC->eth) * (f32)(stA->eth + GetEffect(member, 0x21, NULL))));
    s32 bar2 = (s32)(0.01f * ((100.0f + (f32)stC->str) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
    s16 bar3 = 0.01f * ((100.0f + (f32)stC->armEth) * (f32)(stA->armEth + GetEffect(member, 0x31, NULL)));
    s16 bar4 = (0.01f * ((100.0f + (f32)stC->agi) * (f32)(stA->agi + GetEffect(member, 0x41, NULL) - artsSum)));
    s32 bar5 = (s32)(0.01f * ((100.0f + (f32)stC->armPhy) * (f32)(stA->armPhy + GetEffect(member, 0x51, NULL))));
    s32 bar6 = (s32)(0.01f * ((100.0f + (f32)stC->critRate) * (f32)(stA->critRate + GetEffect(member, 0x54, NULL))));
    // Nothing shows barHp, but retail works it out.
    s16 barHp = (stA->maxHp + (f32)RoundHalfAway0(0.01f * (stB->maxHp * (f32)(stC->maxHp + GetEffect(member, 0x11, NULL)))));

    // With skill 0x30 the bars are worked out again.
    if (TestEquip(member, 0)) {
        s32 eq = GetCondStatById(member, 0x30);
        if (eq != 0) {
            bar1 = (s32)(0.01f * ((100.0f + (f32)stC->eth + (f32)eq) * (f32)(stA->eth + GetEffect(member, 0x21, NULL))));
            bar2 = (s32)(0.01f * ((100.0f + (f32)stC->str + (f32)eq) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
            bar4 = (0.01f * ((100.0f + (f32)stC->agi + (f32)eq) * (f32)(stA->agi + GetEffect(member, 0x41, NULL) - artsSum)));
            barHp = (stA->maxHp + (f32)RoundHalfAway0(0.01f * (stB->maxHp * (f32)(stC->maxHp + (eq + GetEffect(member, 0x11, NULL))))));
        }
    }

    // ---- current weapon block ----
    {
        CItemData* item2 = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
        if (item2 != NULL && item2->mBits != 0) {
            CItemBoxCompRecord e2 = BuildCmpRecord(item2->mWord.mId);
            s32 atk1 = (s16)bar2 + CalcBonus1(member, (u16)e2.s2C, NULL);
            s32 atk2 = (s16)bar2 + CalcBonus2(member, (u16)e2.s2E, NULL);
            if (atk1 > atk2) atk1 = atk2;
            str.format("%d%s%d", atk1, BdatTouchStringCell("MNU_item", "name", 0xB), atk2);
            SetLayoutSelfText(mSlotPane10, str.c_str(), 0);
        }

        // ---- numbers ----
        if (bar4 <= 0) bar4 = 1;
        LayoutSetTextBoxInt(mSlotPane4, (s16)bar2);
        LayoutSetTextBoxInt(mSlotPane6, (s16)bar4);
        LayoutSetTextBoxInt(mSlotPane8, (s16)bar1);
        LayoutSetTextBoxInt(mSlotPane12, (s16)bar5);
        LayoutSetTextBoxInt(mSlotPane14, bar3);
        char* percentSuffix = BdatTouchStringCell("MNU_item", "name", 0x80);
        str.format("%d%s", (s16)bar6, percentSuffix);
        SetLayoutSelfText(mSlotPane16, str.c_str(), 0);
        str.format("%d%s", stA->guardRate, percentSuffix);
        SetLayoutSelfText(mSlotPane18, str.c_str(), 0);

        // ---- 20x color application ----
        GXColorS10 q1 = itemBoxInfo_labelNeutralTop;
        GXColorS10 q2 = itemBoxInfo_labelNeutralBottom;
        GXColorS10 q3 = itemBoxInfo_valueNeutralTop;
        GXColorS10 q4 = itemBoxInfo_valueNeutralBottom;
        PaneMatSetTevColors(mSlotPane0, &q3, &q4);
        PaneMatSetTevColors(mSlotPane2, &q3, &q4);
        PaneMatSetTevColors(mSlotPane3, &q3, &q4);
        PaneMatSetTevColors(mSlotPane1, &q1, &q2);
        PaneMatSetTevColors(mSlotPane4, &q3, &q4);
        PaneMatSetTevColors(mSlotPane5, &q1, &q2);
        PaneMatSetTevColors(mSlotPane6, &q3, &q4);
        PaneMatSetTevColors(mSlotPane7, &q1, &q2);
        PaneMatSetTevColors(mSlotPane8, &q3, &q4);
        PaneMatSetTevColors(mSlotPane9, &q1, &q2);
        PaneMatSetTevColors(mSlotPane10, &q3, &q4);
        PaneMatSetTevColors(mSlotPane11, &q1, &q2);
        PaneMatSetTevColors(mSlotPane12, &q3, &q4);
        PaneMatSetTevColors(mSlotPane13, &q1, &q2);
        PaneMatSetTevColors(mSlotPane14, &q3, &q4);
        PaneMatSetTevColors(mSlotPane15, &q1, &q2);
        PaneMatSetTevColors(mSlotPane16, &q3, &q4);
        PaneMatSetTevColors(mSlotPane17, &q1, &q2);
        PaneMatSetTevColors(mSlotPane18, &q3, &q4);
        PaneMatSetTevColors(mSlotPane19, &q1, &q2);
    }

    // ---- stat panel (canEquip != 0, type in {2,4,5,6,7,8}) ----
    if (canEquip != 0 && (type == ITEM_KIND_WEAPON || (type >= ITEM_KIND_HEAD && type <= ITEM_KIND_LEGG))) {
        s32 e1 = 0;
        s32 e2 = 0;
        if (TestEquip(member, 0)) e1 = GetCondStatById(member, 0x30);
        if (TestEquip(member, itemId)) e2 = GetCondStatById(member, 0x30);

        // row A: 0x21 -> panes 0x60/0x64
        s16 dB = 0;
        {
            s16 pb = (0.01f * ((100.0f + (f32)stC->eth + (f32)e1) * (f32)(stA->eth + GetEffect(member, 0x21, NULL))));
            s16 nb = (0.01f * ((100.0f + (f32)stC->eth + (f32)e2) * (f32)(stA->eth + GetEffect(member, 0x21, itemId))));
            s16 d = (s16)(nb - pb);
            LayoutSetTextBoxInt(mSlotPane8, nb);
            ITEMBOX_DELTA_COLOR(mSlotPane8, mSlotPane9, d);
        }

        // row B: 0x1 -> panes 0x50/0x54
        {
            s16 pb = (0.01f * ((100.0f + (f32)stC->str + (f32)e1) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
            s16 nb = (0.01f * ((100.0f + (f32)stC->str + (f32)e2) * (f32)(stA->str + GetEffect(member, 0x1, itemId))));
            dB = (s16)(nb - pb);
            LayoutSetTextBoxInt(mSlotPane4, nb);
            ITEMBOX_DELTA_COLOR(mSlotPane4, mSlotPane5, dB);
        }

        // row C: 0x41 -> panes 0x58/0x5C
        {
            s16 agi = stA->agi;
            s32 wt = SumTypeCounts(member, 0);
            s32 cond = GetCondStatById(member, 151);
            if (cond != 0) {
                wt -= cond;
                if (wt < 0) wt = 0;
            }
            agi -= (s16)wt;
            if (agi <= 0) agi = 1;
            s16 pb = (0.01f * ((100.0f + (f32)stC->agi + (f32)e1) * (f32)(agi + GetEffect(member, 0x41, NULL))));
            s16 nb = (0.01f * ((100.0f + (f32)stC->agi + (f32)e2) * (f32)(agi + GetEffect(member, 0x41, itemId))));
            s16 dC = (s16)(nb - pb);
            LayoutSetTextBoxInt(mSlotPane6, nb);
            ITEMBOX_DELTA_COLOR(mSlotPane6, mSlotPane7, dC);
        }

        // row D: 0x11 + RoundHalfAway0 -> panes 0x40/0x48
        {
            s16 pb = (stA->maxHp + (f32)RoundHalfAway0(0.01f * (stB->maxHp * (f32)(stC->maxHp + (e1 + GetEffect(member, 0x11, NULL))))));
            s16 nb = (stA->maxHp + (f32)RoundHalfAway0(0.01f * (stB->maxHp * (f32)(stC->maxHp + (e2 + GetEffect(member, 0x11, itemId))))));
            if (pb > 9999) pb = 9999;
            if (nb > 9999) nb = 9999;
            s16 dD = (s16)(nb - pb);
            if (stats->getHp() > (f32)nb) {
                LayoutSetTextBoxInt(mSlotPane0, nb);
            }
            LayoutSetTextBoxInt(mSlotPane2, nb);
            GXColorS10 q1 = itemBoxInfo_labelNeutralTop;
            GXColorS10 q2 = itemBoxInfo_labelNeutralBottom;
            GXColorS10 q3 = itemBoxInfo_valueNeutralTop;
            GXColorS10 q4 = itemBoxInfo_valueNeutralBottom;
            if (dD < 0) {
                q1 = itemBoxInfo_labelDownTop;
                q2 = itemBoxInfo_labelDownBottom;
                q3 = itemBoxInfo_valueDownTop;
                q4 = itemBoxInfo_valueDownBottom;
            } else if (dD > 0) {
                q1 = itemBoxInfo_labelUpTop;
                q2 = itemBoxInfo_labelUpBottom;
                q3 = itemBoxInfo_valueUpTop;
                q4 = itemBoxInfo_valueUpBottom;
            }
            PaneMatSetTevColors(mSlotPane0, &q3, &q4);
            PaneMatSetTevColors(mSlotPane2, &q3, &q4);
            PaneMatSetTevColors(mSlotPane3, &q3, &q4);
            PaneMatSetTevColors(mSlotPane1, &q1, &q2);
        }
        s16 slotId = 0;
        switch (type) {
        case ITEM_KIND_WEAPON: slotId = charObj->equip.items[5]; break;
        case ITEM_KIND_HEAD: slotId = charObj->equip.items[0]; break;
        case ITEM_KIND_BODY: slotId = charObj->equip.items[1]; break;
        case ITEM_KIND_ARM: slotId = charObj->equip.items[2]; break;
        case ITEM_KIND_WAIST: slotId = charObj->equip.items[3]; break;
        case ITEM_KIND_LEGG: slotId = charObj->equip.items[4]; break;
        }
        CItemData* item = CItemBlock::getKindItem(type, slotId);
        if (type == ITEM_KIND_WEAPON) {
            u16 w0 = (item != NULL && item->mBits != 0) ? (u16)(item->mWord.mId) : 0;
            CItemBoxCompRecord c_cur = BuildCmpRecord(w0);
            CItemBoxCompRecord c_new = BuildCmpRecord(itemId);
            s32 eq1 = 0;
            s32 eq2 = 0;
            if (TestEquip(member, 0)) eq1 = GetCondStatById(member, 0x30);
            if (TestEquip(member, itemId)) eq2 = GetCondStatById(member, 0x30);
            s16 pb = (0.01f * ((100.0f + (f32)stC->str + (f32)eq1) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
            s16 nb = (0.01f * ((100.0f + (f32)stC->str + (f32)eq2) * (f32)(stA->str + GetEffect(member, 0x1, itemId))));
            // atkA is not used, but retail works it out.
            s32 atkA = (s32)pb + CalcBonus1(member, (u16)c_cur.s2C, NULL);
            s32 atkC = (s32)pb + CalcBonus2(member, (u16)c_cur.s2E, NULL);
            s32 atkB = (s32)nb + CalcBonus1(member, (u16)c_new.s2C, itemId);
            s32 atkD = (s32)nb + CalcBonus2(member, (u16)c_new.s2E, itemId);
            if (atkB > atkD) atkB = atkD;
            s16 dW = (s16)(atkD - atkC);
            c_new.s32 = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)((stA->armEth - c_cur.s32) + c_new.s32 + GetEffect(member, 0x31, itemId))));
            c_cur.s32 = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)(stA->armEth + GetEffect(member, 0x31, NULL))));
            c_new.s30 = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)((stA->armPhy - c_cur.s30) + c_new.s30 + GetEffect(member, 0x51, itemId))));
            c_cur.s30 = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)(stA->armPhy + GetEffect(member, 0x51, NULL))));
            c_new.s34 = (0.01f * ((100.0f + (f32)stC->critRate) * (f32)((stA->critRate - c_cur.s34) + c_new.s34 + GetEffect(member, 0x54, itemId))));
            c_cur.s34 = (0.01f * ((100.0f + (f32)stC->critRate) * (f32)(stA->critRate + GetEffect(member, 0x54, NULL))));
            s16 d1 = (s16)(c_new.s30 - c_cur.s30);
            s16 d2 = (s16)(c_new.s32 - c_cur.s32);
            s16 d4 = (s16)(c_new.s34 - c_cur.s34);
            s16 d3 = (s16)(c_new.s3C - c_cur.s3C);
            if (canEquip == 0) {
                dW = 0;
                d1 = 0;
                d2 = 0;
                d4 = 0;
                d3 = 0;
            }
            str.format("%d%s%d", atkB, BdatTouchStringCell("MNU_item", "name", 0xB), atkD);
            SetLayoutSelfText(mSlotPane10, str.c_str(), 0);
            bool hide = canEquip == 0;
            LayoutSetTextBoxInt(mSlotPane12, hide ? c_cur.s30 : c_new.s30);
            LayoutSetTextBoxInt(mSlotPane14, hide ? c_cur.s32 : c_new.s32);
            const char* unit = BdatTouchStringCell("MNU_item", "name", 0x80);
            str.format("%d%s", hide ? c_cur.s34 : c_new.s34, unit);
            SetLayoutSelfText(mSlotPane16, str.c_str(), 0);
            str.format("%d%s", (s32)stA->guardRate + (s32)d3, BdatTouchStringCell("MNU_item", "name", 0x80));
            SetLayoutSelfText(mSlotPane18, str.c_str(), 0);
            // delta colors (5 rows)
            ITEMBOX_DELTA_COLOR(mSlotPane10, mSlotPane11, dW);
            ITEMBOX_DELTA_COLOR(mSlotPane12, mSlotPane13, d1);
            ITEMBOX_DELTA_COLOR(mSlotPane14, mSlotPane15, d2);
            ITEMBOX_DELTA_COLOR(mSlotPane16, mSlotPane17, d4);
            ITEMBOX_DELTA_COLOR(mSlotPane18, mSlotPane19, d3);
        } else {
            CItemBoxSlotFlags c_cur = BuildSlotFlags(((item != NULL && item->mBits != 0) ? item->mWord.mId : 0));
            CItemBoxSlotFlags c_new = BuildSlotFlags(itemId);
            c_cur.v[2] = (s16)SumTypeCounts(member, ((item != NULL && item->mBits != 0) ? item->mWord.mId : 0));
            c_new.v[2] = (s16)SumTypeCounts(member, itemId);
            s32 eq1 = 0;
            s32 eq2 = 0;
            if (TestEquip(member, 0)) eq1 = GetCondStatById(member, 0x30);
            if (TestEquip(member, itemId)) eq2 = GetCondStatById(member, 0x30);
            // arm-type scaling of the entry value pairs
            u8 arm1 = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(((item != NULL && item->mBits != 0) ? item->mWord.mId : 0)));
            switch (arm1) {
                case 3: {
                    s32 v = GetCondStatById(member, 0xD);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale);
                        c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale);
                    }
                    v = GetCondStatById(member, 0x24);
                    if (v != 0) {
                        c_cur.v[1] = (s16)(c_cur.v[1] + (s16)v);
                    }
                    break;
                }
                case 2: {
                    s32 v = GetCondStatById(member, 0xC);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale);
                        c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale);
                    }
                    break;
                }
                case 1: {
                    s32 v = GetCondStatById(member, 0xB);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale);
                        c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale);
                    }
                    break;
                }
            }
            u8 arm2 = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(itemId));
            switch (arm2) {
                case 3: {
                    s32 v = GetCondStatById(member, 0xD);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale);
                        c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale);
                    }
                    v = GetCondStatById(member, 0x24);
                    if (v != 0) {
                        c_new.v[1] = (s16)(c_new.v[1] + (s16)v);
                    }
                    break;
                }
                case 2: {
                    s32 v = GetCondStatById(member, 0xC);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale);
                        c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale);
                    }
                    break;
                }
                case 1: {
                    s32 v = GetCondStatById(member, 0xB);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale);
                        c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale);
                    }
                    break;
                }
            }
            // weight
            s32 wv = GetCondStatById(member, 0x97);
            if (wv != 0) {
                c_cur.v[2] = (s16)(c_cur.v[2] - (s16)wv);
                c_new.v[2] = (s16)(c_new.v[2] - (s16)wv);
                if (c_cur.v[2] < 0) c_cur.v[2] = 0;
                if (c_new.v[2] < 0) c_new.v[2] = 0;
            }
            s16 ssum = (s16)(charObj->equip.items[0] + charObj->equip.items[1] + charObj->equip.items[2] + charObj->equip.items[3] + charObj->equip.items[4]);
            if (ssum <= -5) {
                GetCondStatById(member, 0x1A);
            }
            // bars (armor stat pair updates)
            c_new.v[1] = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)((stA->armEth - c_cur.v[1]) + c_new.v[1] + GetEffect(member, 0x31, itemId))));
            c_cur.v[1] = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)(stA->armEth + GetEffect(member, 0x31, NULL))));
            c_new.v[0] = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)((stA->armPhy - c_cur.v[0]) + c_new.v[0] + GetEffect(member, 0x51, itemId))));
            c_cur.v[0] = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)(stA->armPhy + GetEffect(member, 0x51, NULL))));
            s16 d2 = (s16)(c_new.v[0] - c_cur.v[0]);
            s16 d1 = (s16)(c_new.v[1] - c_cur.v[1]);
            s16 dW;
            s16 curAgi = (0.01f * ((100.0f + (f32)stC->agi + (f32)eq1) * (f32)((stA->agi - c_cur.v[2]) + GetEffect(member, 0x41, NULL))));
            s16 newAgi = (0.01f * ((100.0f + (f32)eq2) * (f32)((stA->agi - c_new.v[2]) + GetEffect(member, 0x41, itemId))));
            if (curAgi <= 0) curAgi = 1;
            if (newAgi <= 0) newAgi = 1;
            dW = (s16)(newAgi - curAgi);
            s32 attackDelta = 0;
            // embedded weapon block
            CItemData* item2 = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
            if (item2 != NULL && item2->mBits != 0) {
                CItemBoxCompRecord cw = BuildCmpRecord(item2->mWord.mId);
                s16 wpb = (0.01f * ((100.0f + (f32)stC->str + (f32)eq1) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
                s16 wnb = (0.01f * ((100.0f + (f32)stC->str + (f32)eq2) * (f32)(stA->str + GetEffect(member, 0x1, itemId))));
                s32 wa = (s32)wpb + CalcBonus1(member, (u16)cw.s2C, NULL); // not used
                s32 wb = (s32)wpb + CalcBonus2(member, (u16)cw.s2E, NULL);
                s32 wc = (s32)wnb + CalcBonus1(member, (u16)cw.s2C, itemId);
                s32 wd = (s32)wnb + CalcBonus2(member, (u16)cw.s2E, itemId);
                if (wc > wd) wc = wd;
                attackDelta = wd - wb;
                str.format("%d%s%d", wc, BdatTouchStringCell("MNU_item", "name", 0xB), wd);
                SetLayoutSelfText(mSlotPane10, str.c_str(), 0);
            }
            // numbers
            LayoutSetTextBoxInt(mSlotPane12, c_new.v[0]);
            LayoutSetTextBoxInt(mSlotPane14, c_new.v[1]);
            LayoutSetTextBoxInt(mSlotPane6, newAgi);
            // delta colors (4 rows)
            ITEMBOX_DELTA_COLOR(mSlotPane10, mSlotPane11, attackDelta);
            ITEMBOX_DELTA_COLOR(mSlotPane12, mSlotPane13, d2);
            ITEMBOX_DELTA_COLOR(mSlotPane14, mSlotPane15, d1);
            ITEMBOX_DELTA_COLOR(mSlotPane6, mSlotPane7, dW);
        }

    } else if (canEquip == 0 && (type == ITEM_KIND_WEAPON || (type >= ITEM_KIND_HEAD && type <= ITEM_KIND_LEGG))) {
        if (type != ITEM_KIND_WEAPON && TestBdatFlag(member, itemId)) {
            s16 slotId = 0;
            switch (type) {
                case ITEM_KIND_HEAD: slotId = charObj->equip.items[0]; break;
                case ITEM_KIND_BODY: slotId = charObj->equip.items[1]; break;
                case ITEM_KIND_ARM: slotId = charObj->equip.items[2]; break;
                case ITEM_KIND_WAIST: slotId = charObj->equip.items[3]; break;
                case ITEM_KIND_LEGG: slotId = charObj->equip.items[4]; break;
            }
            CItemData* item = CItemBlock::getKindItem(type, slotId);
            CItemBoxSlotFlags c_cur = BuildSlotFlags(((item != NULL && item->mBits != 0) ? item->mWord.mId : 0));
            CItemBoxSlotFlags c_new = BuildSlotFlags(itemId);
            c_cur.v[2] = (s16)SumTypeCounts(member, ((item != NULL && item->mBits != 0) ? item->mWord.mId : 0));
            c_new.v[2] = (s16)SumTypeCounts(member, itemId);
            s32 eq1 = 0;
            s32 eq2 = 0;
            if (TestEquip(member, 0)) eq1 = GetCondStatById(member, 0x30);
            if (TestEquip(member, itemId)) eq2 = GetCondStatById(member, 0x30);
            // The three values without the new item (pA, pB, pb) are not used, but retail works them out.
            s16 pA = (0.01f * ((100.0f + (f32)stC->eth + (f32)eq1) * (f32)(stA->eth + GetEffect(member, 0x21, NULL))));
            s16 bA = (0.01f * ((100.0f + (f32)stC->eth + (f32)eq2) * (f32)(stA->eth + GetEffect(member, 0x21, itemId))));
            LayoutSetTextBoxInt(mSlotPane8, (s16)bA);
            s16 pB = (0.01f * ((100.0f + (f32)stC->str + (f32)eq1) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
            s16 bB = (0.01f * ((100.0f + (f32)stC->str + (f32)eq2) * (f32)(stA->str + GetEffect(member, 0x1, itemId))));
            LayoutSetTextBoxInt(mSlotPane4, (s16)bB);
            s16 pb = (stA->maxHp + (f32)RoundHalfAway0(0.01f * (stB->maxHp * (f32)(stC->maxHp + (eq1 + GetEffect(member, 0x11, NULL))))));
            s16 nb = (stA->maxHp + (f32)RoundHalfAway0(0.01f * (stB->maxHp * (f32)(stC->maxHp + (eq2 + GetEffect(member, 0x11, itemId))))));
            if (nb > 9999) nb = 9999;
            if (stats->getHp() > (f32)nb) {
                LayoutSetTextBoxInt(mSlotPane0, nb);
            }
            LayoutSetTextBoxInt(mSlotPane2, nb);
            // arm-type scaling of entry value pairs
            u8 arm1 = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(((item != NULL && item->mBits != 0) ? item->mWord.mId : 0)));
            switch (arm1) {
                case 3: {
                    s32 v = GetCondStatById(member, 0xD);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale);
                        c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale);
                    }
                    v = GetCondStatById(member, 0x24);
                    if (v != 0) {
                        c_cur.v[1] = (s16)(c_cur.v[1] + (s16)v);
                    }
                    break;
                }
                case 2: {
                    s32 v = GetCondStatById(member, 0xC);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale);
                        c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale);
                    }
                    break;
                }
                case 1: {
                    s32 v = GetCondStatById(member, 0xB);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_cur.v[0] = (s16)(s32)((f32)c_cur.v[0] * scale);
                        c_cur.v[1] = (s16)(s32)((f32)c_cur.v[1] * scale);
                    }
                    break;
                }
            }
            u8 arm2 = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(itemId));
            switch (arm2) {
                case 3: {
                    s32 v = GetCondStatById(member, 0xD);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale);
                        c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale);
                    }
                    v = GetCondStatById(member, 0x24);
                    if (v != 0) {
                        c_new.v[1] = (s16)(c_new.v[1] + (s16)v);
                    }
                    break;
                }
                case 2: {
                    s32 v = GetCondStatById(member, 0xC);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale);
                        c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale);
                    }
                    break;
                }
                case 1: {
                    s32 v = GetCondStatById(member, 0xB);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        c_new.v[0] = (s16)(s32)((f32)c_new.v[0] * scale);
                        c_new.v[1] = (s16)(s32)((f32)c_new.v[1] * scale);
                    }
                    break;
                }
            }
            // weight
            s32 wv = GetCondStatById(member, 0x97);
            if (wv != 0) {
                c_cur.v[2] = (s16)(c_cur.v[2] - (s16)wv);
                c_new.v[2] = (s16)(c_new.v[2] - (s16)wv);
                if (c_cur.v[2] < 0) c_cur.v[2] = 0;
                if (c_new.v[2] < 0) c_new.v[2] = 0;
            }
            s16 ssum = (s16)(charObj->equip.items[0] + charObj->equip.items[1] + charObj->equip.items[2] + charObj->equip.items[3] + charObj->equip.items[4]);
            if (ssum <= -5) {
                GetCondStatById(member, 0x1A);
            }
            // bars (armor stat pair updates)
            c_new.v[1] = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)((stA->armEth - c_cur.v[1]) + c_new.v[1] + GetEffect(member, 0x31, itemId))));
            c_cur.v[1] = (0.01f * ((100.0f + (f32)stC->armEth) * (f32)(stA->armEth + GetEffect(member, 0x31, NULL))));
            c_new.v[0] = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)((stA->armPhy - c_cur.v[0]) + c_new.v[0] + GetEffect(member, 0x51, itemId))));
            c_cur.v[0] = (0.01f * ((100.0f + (f32)stC->armPhy) * (f32)(stA->armPhy + GetEffect(member, 0x51, NULL))));
            // curAgi is not used, but retail works it out.
            s16 curAgi = (0.01f * ((100.0f + (f32)stC->agi + (f32)eq1) * (f32)((stA->agi - c_cur.v[2]) + GetEffect(member, 0x41, NULL))));
            s16 newAgi = (0.01f * ((100.0f + (f32)eq2) * (f32)((stA->agi - c_new.v[2]) + GetEffect(member, 0x41, itemId))));
            if (newAgi <= 0) newAgi = 1;
            // embedded weapon block
            CItemData* item2 = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
            if (item2 != NULL && item2->mBits != 0) {
                CItemBoxCompRecord cw = BuildCmpRecord(item2->mWord.mId);
                s16 wpb = (0.01f * ((100.0f + (f32)stC->str + (f32)eq1) * (f32)(stA->str + GetEffect(member, 0x1, NULL))));
                s16 wnb = (0.01f * ((100.0f + (f32)stC->str + (f32)eq2) * (f32)(stA->str + GetEffect(member, 0x1, itemId))));
                s32 wa = (s32)wpb + CalcBonus1(member, (u16)cw.s2C, NULL); // not used
                s32 wb = (s32)wpb + CalcBonus2(member, (u16)cw.s2E, NULL);
                s32 wc = (s32)wnb + CalcBonus1(member, (u16)cw.s2C, itemId);
                s32 wd = (s32)wnb + CalcBonus2(member, (u16)cw.s2E, itemId);
                if (wc > wd) wc = wd;
                str.format("%d%s%d", wc, BdatTouchStringCell("MNU_item", "name", 0xB), wd);
                SetLayoutSelfText(mSlotPane10, str.c_str(), 0);
            }
            // numbers
            LayoutSetTextBoxInt(mSlotPane12, c_new.v[0]);
            LayoutSetTextBoxInt(mSlotPane14, c_new.v[1]);
            LayoutSetTextBoxInt(mSlotPane6, newAgi);
            // 20x color application (selected palette A8/B0/C8/D0)
            GXColorS10 q1 = itemBoxInfo_slotValueTop;
            GXColorS10 q2 = itemBoxInfo_slotValueBottom;
            GXColorS10 q3 = itemBoxInfo_nameValueTop;
            GXColorS10 q4 = itemBoxInfo_nameValueBottom;
            PaneMatSetTevColors(mSlotPane0, &q3, &q4);
            PaneMatSetTevColors(mSlotPane2, &q3, &q4);
            PaneMatSetTevColors(mSlotPane3, &q3, &q4);
            PaneMatSetTevColors(mSlotPane1, &q1, &q2);
            PaneMatSetTevColors(mSlotPane4, &q3, &q4);
            PaneMatSetTevColors(mSlotPane5, &q1, &q2);
            PaneMatSetTevColors(mSlotPane6, &q3, &q4);
            PaneMatSetTevColors(mSlotPane7, &q1, &q2);
            PaneMatSetTevColors(mSlotPane8, &q3, &q4);
            PaneMatSetTevColors(mSlotPane9, &q1, &q2);
            PaneMatSetTevColors(mSlotPane10, &q3, &q4);
            PaneMatSetTevColors(mSlotPane11, &q1, &q2);
            PaneMatSetTevColors(mSlotPane12, &q3, &q4);
            PaneMatSetTevColors(mSlotPane13, &q1, &q2);
            PaneMatSetTevColors(mSlotPane14, &q3, &q4);
            PaneMatSetTevColors(mSlotPane15, &q1, &q2);
            PaneMatSetTevColors(mSlotPane16, &q3, &q4);
            PaneMatSetTevColors(mSlotPane17, &q1, &q2);
            PaneMatSetTevColors(mSlotPane18, &q3, &q4);
            PaneMatSetTevColors(mSlotPane19, &q1, &q2);

        } else {
        // ---- simple path ----
        GXColorS10 q1 = itemBoxInfo_slotValueTop;
        GXColorS10 q2 = itemBoxInfo_slotValueBottom;
        GXColorS10 q3 = itemBoxInfo_nameValueTop;
        GXColorS10 q4 = itemBoxInfo_nameValueBottom;
        SetLayoutSelfText(mSlotPane0, "", 0);
        SetLayoutSelfText(mSlotPane2, "", 0);
        SetLayoutSelfText(mSlotPane3, "", 0);
        PaneMatSetTevColors(mSlotPane1, &q1, &q2);
        SetLayoutSelfText(mSlotPane4, "", 0);
        PaneMatSetTevColors(mSlotPane4, &q3, &q4);
        PaneMatSetTevColors(mSlotPane5, &q1, &q2);
        SetLayoutSelfText(mSlotPane6, "", 0);
        PaneMatSetTevColors(mSlotPane6, &q3, &q4);
        PaneMatSetTevColors(mSlotPane7, &q1, &q2);
        SetLayoutSelfText(mSlotPane8, "", 0);
        PaneMatSetTevColors(mSlotPane8, &q3, &q4);
        PaneMatSetTevColors(mSlotPane9, &q1, &q2);
        SetLayoutSelfText(mSlotPane10, "", 0);
        PaneMatSetTevColors(mSlotPane10, &q3, &q4);
        PaneMatSetTevColors(mSlotPane11, &q1, &q2);
        SetLayoutSelfText(mSlotPane12, "", 0);
        PaneMatSetTevColors(mSlotPane12, &q3, &q4);
        PaneMatSetTevColors(mSlotPane13, &q1, &q2);
        SetLayoutSelfText(mSlotPane14, "", 0);
        PaneMatSetTevColors(mSlotPane14, &q3, &q4);
        PaneMatSetTevColors(mSlotPane15, &q1, &q2);
        SetLayoutSelfText(mSlotPane16, "", 0);
        PaneMatSetTevColors(mSlotPane16, &q3, &q4);
        PaneMatSetTevColors(mSlotPane17, &q1, &q2);
        SetLayoutSelfText(mSlotPane18, "", 0);
        PaneMatSetTevColors(mSlotPane18, &q3, &q4);
        PaneMatSetTevColors(mSlotPane19, &q1, &q2);
        }
    }

    // ---- common tail: two 8-entry item lists ----
    ItemBoxInfoCopy listA[8];
    u8 listIdxA = 0;
    ItemBoxInfoCopy listB[8];
    u8 listIdxB = 0;

    // weapon slot
    {
        s16 weaponId = charObj->equip.items[5];
        s16 headId = charObj->equip.items[0];
        s16 torsoId = charObj->equip.items[1];
        s16 armId = charObj->equip.items[2];
        s16 legId = charObj->equip.items[3];
        s16 footId = charObj->equip.items[4];
        CItemData* itemW = CItemBlock::getKindItem(ITEM_KIND_WEAPON, weaponId);
        CItemData* items[5];
        items[0] = CItemBlock::getKindItem(ITEM_KIND_HEAD, headId);
        items[1] = CItemBlock::getKindItem(ITEM_KIND_BODY, torsoId);
        items[2] = CItemBlock::getKindItem(ITEM_KIND_ARM, armId);
        items[3] = CItemBlock::getKindItem(ITEM_KIND_WAIST, legId);
        items[4] = CItemBlock::getKindItem(ITEM_KIND_LEGG, footId);
        if (itemW != NULL) {
            u8 cnt = itemW->getImpl()->getSlotNum(itemW);
            for (u8 i = 0; i < 3; i++) {
                ItemBoxInfoCopy tmp;
                if (i < cnt) {
                    CItemRec* e = itemW->getImpl()->getSlotGem(itemW, i);
                    if (e != NULL) {
                        tmp = ItemBoxInfoCopy(e->mSlot.mId, (s16)e->mWord.mValue, e->mWord.mRank);
                    }
                }
                listA[listIdxA++] = tmp;
                if (type != ITEM_KIND_WEAPON) {
                    listB[listIdxB++] = tmp;
                }
            }
        }
        // weapon: its gem slots, or blanks without a candidate
        if (type == ITEM_KIND_WEAPON) {
        if (canEquip != 0) {
            u8 cnt = BdatGetU8Direct(::cf::CfBdat::getItmWpnList(), "jwl_slot", BdatGetItemId(itemId));
            for (u8 i = 0; i < 3; i++) {
                ItemBoxInfoCopy tmp;
                if (i < cnt) {
                    char buf[0x20];
                    sprintf(buf, "jwl_skill%d", i + 1);
                    u16 id = BdatGetU16Direct(::cf::CfBdat::getItmWpnList(), buf, BdatGetItemId(itemId));
                    u16 nameId = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "itemID", id);
                    u8 icon = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", id);
                    u8 val = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", id);
                    if (id != 0) {
                        tmp = ItemBoxInfoCopy(nameId, icon, val);
                    }
                }
                listB[listIdxB++] = tmp;
            }
        } else {
            listB[listIdxB++] = ItemBoxInfoCopy();
            listB[listIdxB++] = ItemBoxInfoCopy();
            listB[listIdxB++] = ItemBoxInfoCopy();
        }
        }
        // armor slots
        {
            u8 slotTypes[5] = { 4, 5, 6, 7, 8 };
            for (u8 i = 0; i < 5; i++) {
                ItemBoxInfoCopy tmp;
                CItemData* item = items[i];
                if (item != NULL) {
                    if ((u8)item->getImpl()->getSlotNum(item) != 0) {
                        CItemRec* e = item->getImpl()->getSlotGem(item, 0);
                        if (e != NULL) {
                            tmp = ItemBoxInfoCopy(e->mSlot.mId, (s16)e->mWord.mValue, e->mWord.mRank);
                        }
                    }
                }
                listA[listIdxA++] = tmp;
                if (type != slotTypes[i]) {
                    listB[listIdxB++] = tmp;
                }
                if (type == slotTypes[i]) {
                    ItemBoxInfoCopy added;
                    if (canEquip != 0) {
                        if (BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "jwl_slot", BdatGetItemId(itemId)) != 0) {
                            u16 nameId = BdatGetU16Direct(::cf::CfBdat::getItmEquipList(), "jwl_skill1", BdatGetItemId(itemId));
                            u16 capId = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "itemID", nameId);
                            u8 icon = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", nameId);
                            u8 val = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", nameId);
                            if (nameId != 0) {
                                added = ItemBoxInfoCopy(capId, icon, val);
                            }
                        }
                    }
                    listB[listIdxB++] = added;
                }
            }
        }
    }

    // Adds up the effects that can be added, up to their limit.
    {
        u16 ids[8] = {0};
        s32 vals[8] = {0};
        u8 flags[8] = {0};
        u16 ids2[8] = {0};
        s32 vals2[8] = {0};
        u8 flags2[8] = {0};
        u8 n = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = listA[i].itemId;
            u32 val = listA[i].value;
            u8 flag = listA[i].state;
            if (id == 0) {
                ids[n] = id;
                vals[n] = val;
                flags[n] = flag;
                n++;
            } else {
                u8 found = 0;
                if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", id) != 0) {
                    for (u8 j = 0; j < n; j++) {
                        if (id == ids[j]) {
                            vals[j] += val;
                            for (u8 k = j + 1; k < n; k++) {
                                if (id == ids[k]) vals[k] = vals[j];
                            }
                            found = 1;
                            ids[n] = id;
                            vals[n] = vals[j];
                            flags[n] = flag;
                            n++;
                            break;
                        }
                    }
                }
                if (!found) {
                    ids[n] = id;
                    vals[n] = val;
                    flags[n] = flag;
                    n++;
                }
            }
        }
        // same for listB
        u8 n2 = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = listB[i].itemId;
            u32 val = listB[i].value;
            u8 flag = listB[i].state;
            if (id == 0) {
                ids2[n2] = id;
                vals2[n2] = val;
                flags2[n2] = flag;
                n2++;
            } else {
                u8 found = 0;
                if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", id) != 0) {
                    for (u8 j = 0; j < n2; j++) {
                        if (id == ids2[j]) {
                            vals2[j] += val;
                            for (u8 k = j + 1; k < n2; k++) {
                                if (id == ids2[k]) vals2[k] = vals2[j];
                            }
                            found = 1;
                            ids2[n2] = id;
                            vals2[n2] = vals2[j];
                            flags2[n2] = flag;
                            n2++;
                            break;
                        }
                    }
                }
                if (!found) {
                    ids2[n2] = id;
                    vals2[n2] = val;
                    flags2[n2] = flag;
                    n2++;
                }
            }
        }
        for (u8 i = 0; i < 8; i++) {
            if (ids[i] != 0) {
                u16 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", ids[i]);
                if (vals[i] > cap) vals[i] = cap;
            }
            if (ids2[i] != 0) {
                u16 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", ids2[i]);
                if (vals2[i] > cap) vals2[i] = cap;
            }
        }

        // better/worse flags comparing listB vs listA
        u8 cmp[8] = {0};
        for (u8 i = 0; i < 8; i++) {
            u16 compareId = ids2[i];
            s32 compareValue = (s32)vals2[i];
            if (compareId == 0) continue;
            if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", compareId) != 0) {
                u8 done = 0;
                for (u8 j = 0; j < 8; j++) {
                    s32 listValue = vals[j];
                    if (compareId == ids[j]) {
                        if (compareValue > listValue) cmp[i] = 1;
                        else if (compareValue < listValue) cmp[i] = 2;
                        done = 1;
                        break;
                    }
                }
                if (!done) cmp[i] = 1;
            } else {
                u8 done = 0;
                s32 listValue = vals[i];
                if (compareId == ids[i]) {
                    if (compareValue > listValue) cmp[i] = 1;
                    else if (compareValue < listValue) cmp[i] = 2;
                    done = 1;
                }
                if (!done) cmp[i] = 1;
            }
        }
        // clear duplicate ids in listB
        for (u8 i = 0; i < 8; i++) {
            u16 dupId = ids2[i];
            if (dupId != 0 && BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", dupId) != 0) {
                for (u8 j = i + 1; j < 8; j++) {
                    if (dupId == ids2[j]) ids2[j] = 0;
                }
            }
        }

        // pane name setup
        nw4r::lyt::Pane* root = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::lyt::Pane* layoutRoot = mpLayout->GetRootPane();
        char buf1[0x20];
        char buf2[0x20];
        for (u8 i = 0; i < 8; i++) {
            sprintf(buf1, "txt_para7%02d", i * 2 + 0x13);
            sprintf(buf2, "txt_value7%02d", i + 0x10);
            LayoutSetTextBoxFmtValue(mpLayout, buf1, "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, buf2, "", 0);
        }

        u8 row = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = ids2[i];
            s32 val = vals2[i];
            u8 flag = flags2[i];
            u8 cf = cmp[i];
            if (id == 0) continue;
            sprintf(buf1, "txt_para7%02d", row * 2 + 0x13);
            sprintf(buf2, "txt_value7%02d", row + 0x10);
            nw4r::lyt::Pane* pane1 = mpLayout->GetRootPane()->FindPaneByName(buf1, true);
            nw4r::math::VEC3 quad = ScalePaneWorldPos(pane1, root, layoutRoot);
            u8 idx = 0.5f * (f32)row;
            if ((row % 2) != 0) idx += 4;
            if ((u8)idx < 12) {
                mPage.mItemIds[(u8)idx] = id;
            }
            if ((u8)idx < 12) {
                mPage.mKinds[(u8)idx] = 3;
            }
            if ((u8)idx < 12) {
                mPage.mRanks[(u8)idx] = flag;
            }
            if ((u8)idx < 12) {
                mPage.mValues[(u8)idx] = (s16)val;
            }
            mPage.SetPos((u8)idx, quad);
            LayoutSetTextBoxFmtValue(mpLayout, buf1, BdatGetPtrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", id), 0);
            if (val == 0) {
                LayoutSetTextBoxFmtValue(mpLayout, buf2, "", 0);
            } else {
                u8 rvs = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "rvs_type", id);
                if (rvs != 0) {
                    if (rvs >= 3 && rvs <= 4) {
                        str.format("%d%s", (s32)val, BdatTouchStringCell("MNU_item", "name", 0x21));
                    } else {
                        str.format("%d ", (s32)val);
                    }
                } else {
                    str.format("%d ", (s32)val);
                }
                LayoutSetTextBoxFmtValue(mpLayout, buf2, str.c_str(), 0);
                if (canEquip == 0) {
                    LayoutSetTextBoxFmtValue(mpLayout, buf2, "", 0);
                }
            }
            GXColorS10 q1 = itemBoxInfo_labelNeutralTop;
            GXColorS10 q2 = itemBoxInfo_labelNeutralBottom;
            GXColorS10 q3 = itemBoxInfo_valueNeutralTop;
            GXColorS10 q4 = itemBoxInfo_valueNeutralBottom;
            s32 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", id);
            if (val >= cap) {
                q1 = itemBoxInfo_labelSpecialTop;
                q2 = itemBoxInfo_labelSpecialBottom;
                q3 = itemBoxInfo_valueSpecialTop;
                q4 = itemBoxInfo_valueSpecialBottom;
            } else if (cf == 1) {
                q1 = itemBoxInfo_labelUpTop;
                q2 = itemBoxInfo_labelUpBottom;
                q3 = itemBoxInfo_valueUpTop;
                q4 = itemBoxInfo_valueUpBottom;
            } else if (cf == 2) {
                q1 = itemBoxInfo_labelDownTop;
                q2 = itemBoxInfo_labelDownBottom;
                q3 = itemBoxInfo_valueDownTop;
                q4 = itemBoxInfo_valueDownBottom;
            }
            if (canEquip == 0) {
                q1 = itemBoxInfo_slotValueTop;
                q2 = itemBoxInfo_slotValueBottom;
                q3 = itemBoxInfo_nameValueTop;
                q4 = itemBoxInfo_nameValueBottom;
            }
            PaneMatSetTevColors(mpLayout->GetRootPane()->FindPaneByName(buf1, true), &q1, &q2);
            PaneMatSetTevColors(mpLayout->GetRootPane()->FindPaneByName(buf2, true), &q3, &q4);
            row++;
        }
    }
}

ItemBoxInfoCopy::ItemBoxInfoCopy(unsigned short id, unsigned int v, unsigned char st) {
    itemId = id;
    value = v;
    state = st;
}

s32 CItemBoxInfo2::CalcBonus1(u16 member, s32 damage, u16 itemId) {
    s32 prod = damage * (GetEffect(member, 0x52, itemId) + GetCondStat2D(member) + 0x64);
    return 0.01f * prod;
}

s32 CItemBoxInfo2::CalcBonus2(u16 member, s32 damage, u16 itemId) {
    s32 prod = (GetEffect(member, 0x53, itemId) + GetCondStat2D(member) + 0x64) * damage;
    return 0.01f * prod;
}

u32 CItemBoxInfo2::GetCondStat2D(u32 member) {
    cf::CActorParamStatusTable* obj = &cf::CtrlObjectParamWork::getCharEntry((u8)member)->mStatusTable;
    if (obj->TestBit(0x2d) != 0) {
        return obj->SumValues(0x2d);
    }
    return 0;
}
// As CItemBoxInfo::GetEffect, but the candidate is only an item id: its fixed gems come
// from the item table.
s32 CItemBoxInfo2::GetEffect(u16 pcId, u32 skillId, u16 itemId) {
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(pcId);
    BdatHeader* nameObj = LookupItemTypeTable(itemId);
    u16 nameId = BdatGetItemId(itemId);
    u8 equipSlot = (u8)BdatGetItemType(itemId);
    s16 slotIds[6];
    slotIds[0] = lookup->equip.items[5];
    slotIds[1] = lookup->equip.items[0];
    slotIds[2] = lookup->equip.items[1];
    slotIds[3] = lookup->equip.items[2];
    slotIds[4] = lookup->equip.items[3];
    slotIds[5] = lookup->equip.items[4];
    u8 bytes[6] = { 2, 4, 5, 6, 7, 8 };
    u32 result = 0;
    for (u32 slot = 0; slot < 6; slot++) {
        s16 id = slotIds[(u8)slot];
        char buf[0x20];
        if (id != -1) {
            u8 slotByte = bytes[(u8)slot];
            CItemData* item = CItemBlock::getKindItem(slotByte, id);
            if (itemId != NULL && slotByte == equipSlot) {
                // The candidate's fixed gems.
                u8 count = BdatGetU8Direct(nameObj, "jwl_slot", (u16)nameId);
                for (u8 j = 0; (u8)j < count; j++) {
                    sprintf(buf, "jwl_skill%d", (u8)j + 1);
                    u16 v = BdatGetU16Direct(nameObj, buf, nameId);
                    if (v != 0) {
                        u16 cat = BdatGetItemId(v);
                        if (skillId == cat) {
                            result += BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", v);
                        }
                    }
                }
            } else if (item != NULL && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                u8 count = inst->getSlotNum(item);
                for (u8 j = 0; (u8)j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 v = inst2->getSlotGemId(item, (u8)j);
                    if (v != -1) {
                        CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                        if (r != NULL && r->mBits != 0) {
                            CItemImpl* inst3 = r->getImpl();
                            u16 cat = (u16)inst3->getSkillId(r);
                            if (skillId == cat) {
                                CItemImpl* inst4 = r->getImpl();
                                result += inst4->getSkillValue(r);
                            }
                        }
                    } else {
                        CItemImpl* inst5 = item->getImpl();
                        CItemRec* sub = inst5->getSlotGem(item, (u8)j);
                        if (sub != NULL) {
                            if (skillId == sub->mSlot.mId) {
                                result += (s16)sub->mWord.mValue;
                            }
                        }
                    }
                }
            }
        } else {
            if (itemId != NULL && bytes[(u8)slot] == equipSlot) {
                // The candidate's fixed gems.
                u8 count = BdatGetU8Direct(nameObj, "jwl_slot", (u16)nameId);
                for (u8 j = 0; (u8)j < count; j++) {
                    sprintf(buf, "jwl_skill%d", (u8)j + 1);
                    u16 v = BdatGetU16Direct(nameObj, buf, nameId);
                    if (v != 0) {
                        if (skillId == BdatGetItemId(v)) {
                            result += BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", v);
                        }
                    }
                }
            }
        }
    }
    u16 cap = (u16)BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", skillId);
    if ((s32)cap < (s32)result) result = cap;
    return result;
}

u32 CItemBoxInfo2::GetCondStatById(u16 member, u32 skillId) {
    cf::CActorParamStatusTable* obj;
    u32 result = 0;
    obj = &cf::CtrlObjectParamWork::getCharEntry(member)->mStatusTable;
    if (obj->TestBit(skillId) != 0) {
        result = obj->SumValues(skillId);
    }
    return result;
}
u32 CItemBoxInfo2::TestBdatFlag(u32 member, u16 itemId) {
    if (member == 0 || itemId == 0) return 0;
    char buf[0x20];
    sprintf(buf, "pc%d", member);
    BdatHeader* g = ::cf::CfBdat::spItmEquipListFileData;
    return BdatGetU8Direct(g, buf, BdatGetItemId(itemId)) != 0;
}
u32 CItemBoxInfo2::SumTypeCounts(u16 member, u16 itemId) {
    if (member == 0) return 0;
    BdatHeader* g = ::cf::CfBdat::spItmEquipListFileData;
    u16 v1 = itemId ? (u16)BdatGetItemType(itemId) : (u16)0;
    u16 v2 = itemId ? (u16)BdatGetItemId(itemId) : (u16)0;
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    u32 result = 0;
    for (u32 i = 4; i <= 8; i++) {
        u8 ii = (u8)i;
        if (ii == v1) continue;
        s16 val = -1;
        switch (ii) {
            case ITEM_KIND_HEAD: val = lookup->equip.items[0]; break;
            case ITEM_KIND_BODY: val = lookup->equip.items[1]; break;
            case ITEM_KIND_ARM: val = lookup->equip.items[2]; break;
            case ITEM_KIND_WAIST: val = lookup->equip.items[3]; break;
            case ITEM_KIND_LEGG: val = lookup->equip.items[4]; break;
        }
        if (val == -1) continue;
        CItemData* r = CItemBlock::getKindItem((u8)i, val);
        if (r == NULL) continue;
        if (r->mBits == 0) continue;
        result += BdatGetU8Direct(g, "eva_rate", BdatGetItemId(r->mWord.mId));
    }
    if (itemId != NULL) {
        result += BdatGetU8Direct(g, "eva_rate", v2);
    }
    return result;
}
// True if the member's equipment, with the candidate put on, holds no gem at all.
bool CItemBoxInfo2::TestEquip(u16 pcId, u16 itemId) {
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(pcId);
    BdatHeader* nameObj = LookupItemTypeTable(itemId);
    u16 nameId = BdatGetItemId(itemId);
    u8 slotId = BdatGetItemType(itemId);
    s16 ids[6];
    ids[0] = lookup->equip.items[5];
    ids[1] = lookup->equip.items[0];
    ids[2] = lookup->equip.items[1];
    ids[3] = lookup->equip.items[2];
    ids[4] = lookup->equip.items[3];
    ids[5] = lookup->equip.items[4];
    u8 tbl[6] = { 2, 4, 5, 6, 7, 8 };
    for (u8 i = 0; i < 6; i++) {
        u8 count;
        char buf[0x20];
        if (ids[i] != -1) {
            u8 slot = tbl[i];
            CItemData* item = CItemBlock::getKindItem(slot, ids[i]);
            if (itemId != NULL && slot == slotId) {
                count = BdatGetU8Direct(nameObj, "jwl_slot", nameId);
                for (u8 j = 0; j < count; j++) {
                    sprintf(buf, "jwl_skill%d", j + 1);
                    if (BdatGetU16Direct(nameObj, buf, nameId) != 0) return false;
                }
            } else if (item != NULL && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                count = inst->getSlotNum(item);
                for (u8 j = 0; j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 v = inst2->getSlotGemId(item, j);
                    if (v != -1) {
                        CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                        if (r != NULL && r->mBits != 0) return false;
                    } else {
                        CItemImpl* inst3 = item->getImpl();
                        CItemRec* sub = inst3->getSlotGem(item, j);
                        if (sub != NULL && sub->mSlot.mId != 0) return false;
                    }
                }
            }
        } else {
            if (itemId != NULL && tbl[i] == slotId) {
                count = BdatGetU8Direct(nameObj, "jwl_slot", nameId);
                for (u8 j = 0; j < count; j++) {
                    sprintf(buf, "jwl_skill%d", j + 1);
                    if (BdatGetU16Direct(nameObj, buf, nameId) != 0) return false;
                }
            }
        }
    }
    return true;
}

bool CItemBoxInfo2::OnFileEvent(CEventFile* file) {
    CFileHandle* fh = file->mFileHandle;
    if (mFileHandle1 == fh) {
        mRegion1.createRegion(mtl::MemManager::getHandleMEM2(), 0x18000,
                                      "CItemBoxInfo2", 1);
        CLayoutRegionScope host(&mRegion1);
        u8* data = mFileHandle1->getData();
        mtl::MemManager::setMemInitFlag(false);
        mArcResAcc = CLibLayout::createArcResourceAccessor();
        mArcResAcc->Attach(data, "arc");
        buildLayout(&mpLayout, mArcResAcc, "mf02_box02_inf.brlyt");
        bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc, "mf02_box02_inf_in.brlan");
        bindLayoutAnimTransform(mpLayout, &mAnimInfoIn, mArcResAcc, "mf02_box02_inf_info_in.brlan");
        nw4r::lyt::Pane* root = mpLayout->GetRootPane();
        IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
        ApplyFontToTxtPanes(root, fontObj->getFont());

        nw4r::ut::PackedFont* battleFont02 = CUICfManager::getBattleFont02();
        setLayoutTextBoxFont(mpLayout, "txt_value02", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value08", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value09", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value04", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value07", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value22", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value50", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value51", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value30", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value31", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value32", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value33", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value34", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_ethvalue01", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_ethvalue02", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_ethvalue03", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_gold01_00", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value700", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value702", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value703", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value704", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value705", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value708", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value710", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value706", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value709", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value712", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value714", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value715", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value716", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value717", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value718", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value719", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value720", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value721", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value722", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_value723", battleFont02);
        setLayoutTextBoxFont(mpLayout, "txt_para704", battleFont02);

        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mpLayout->Animate(0);

        if (mKind != 1 && mKind != 2) {
            mpLayout->GetRootPane()->FindPaneByName("nul_shop", true)->SetVisible(false);
        }
        if (mKind != 3) {
            mpLayout->GetRootPane()->FindPaneByName("nul_excange", true)->SetVisible(false);
        }

        LayoutSetTextBoxFmtValue(mpLayout, "txt_para01", BdatTouchStringCell("MNU_item", "name", 10), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para04", BdatTouchStringCell("MNU_item", "name", 13), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para08", BdatTouchStringCell("MNU_item", "name", 17), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para10", BdatTouchStringCell("MNU_item", "name", 18), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para11", BdatTouchStringCell("MNU_item", "name", 12), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para22", BdatTouchStringCell("MNU_item", "name", 19), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para30", BdatTouchStringCell("MNU_item", "name", 24), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para50", BdatTouchStringCell("MNU_item", "name", 24), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para60", BdatTouchStringCell("MNU_item", "name", 36), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para61", BdatTouchStringCell("MNU_item", "name", 37), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para700", BdatTouchStringCell("MNU_item", "name", 112), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para702", BdatTouchStringCell("MNU_item", "name", 114), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para703", BdatTouchStringCell("MNU_item", "name", 115), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para705", BdatTouchStringCell("MNU_item", "name", 116), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para706", BdatTouchStringCell("MNU_item", "name", 121), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para708", BdatTouchStringCell("MNU_item", "name", 117), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para709", BdatTouchStringCell("MNU_item", "name", 123), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para710", BdatTouchStringCell("MNU_item", "name", 118), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para713", BdatTouchStringCell("MNU_item", "name", 119), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para716", BdatTouchStringCell("MNU_item", "name", 120), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para717", BdatTouchStringCell("MNU_item", "name", 126), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para23", BdatTouchStringCell("MNU_item", "name", 47), 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para704", BdatTouchStringCell("MNU_item", "name", 130), 0);

        if ((u8)(mKind + 255) <= 1) {
            char* label = BdatTouchStringCell("MNU_item", "name", 3);
            ml::FixStr<32> caption;
            caption.format("%d%s", CItemBlock::getMoney(), label);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_gold01_00",
                          caption.c_str(), 0);
        } else if (mKind == 3) {
            u8 kind = (u8)getNpcRace(mMode);
            char* s;
            if (kind == 0) {
                s = BdatTouchStringCell("MNU_relate", "name", 0x24);
            } else {
                s = BdatTouchStringCell("MNU_relate", "name", kind + 0x1F);
            }
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npctype", s, 0);
            char* name = BdatGetPtrDirect(
                ::cf::CfBdat::spFldNpcListFileData, "name", mMode);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npcname",
                          GetBdatNameByNumId(name), 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npcframe",
                          BdatTouchStringCell("MNU_item", "name", 0x2d), 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_excange00",
                          "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_excange01",
                          "", 0);
        }

        // Take the colours of the layout as they are; the renderers swap them per row.
        nw4r::lyt::Pane* hl = mpLayout->GetRootPane()->FindPaneByName("pic_pcbs01", true);
        GXColorS10 c1 = PaneMatGetS16Quad(hl, 0);
        mColorA = c1;
        GXColorS10 c2 = PaneMatGetS16Quad(hl, 1);
        mColorB = c2;

        nw4r::lyt::Pane* labelPane = mpLayout->GetRootPane()->FindPaneByName("txt_para700", true);
        GXColorS10 c3 = PaneMatGetS16Quad(labelPane, 0);
        itemBoxInfo_labelNeutralTop = c3;
        GXColorS10 c4 = PaneMatGetS16Quad(labelPane, 1);
        itemBoxInfo_labelNeutralBottom = c4;
        {
            s16 a0 = itemBoxInfo_labelNeutralTop.a;
            s16 a1 = itemBoxInfo_labelNeutralBottom.a;
            itemBoxInfo_labelUpTop.a = a0;
            itemBoxInfo_labelUpBottom.a = a1;
            itemBoxInfo_labelDownTop.a = a0;
            itemBoxInfo_labelDownBottom.a = a1;
            itemBoxInfo_labelSpecialTop.a = a0;
            itemBoxInfo_labelSpecialBottom.a = a1;
        }

        nw4r::lyt::Pane* valuePane = mpLayout->GetRootPane()->FindPaneByName("txt_value700", true);
        GXColorS10 c5 = PaneMatGetS16Quad(valuePane, 0);
        itemBoxInfo_valueNeutralTop = c5;
        GXColorS10 c6 = PaneMatGetS16Quad(valuePane, 1);
        itemBoxInfo_valueNeutralBottom = c6;
        {
            s16 a0 = itemBoxInfo_valueNeutralTop.a;
            s16 a1 = itemBoxInfo_valueNeutralBottom.a;
            itemBoxInfo_valueUpTop.a = a0;
            itemBoxInfo_valueUpBottom.a = a1;
            itemBoxInfo_valueDownTop.a = a0;
            itemBoxInfo_valueDownBottom.a = a1;
            itemBoxInfo_valueSpecialTop.a = a0;
            itemBoxInfo_valueSpecialBottom.a = a1;
        }

        nw4r::lyt::Pane* slotPane = mpLayout->GetRootPane()->FindPaneByName("txt_para01", true);
        GXColorS10 c7 = PaneMatGetS16Quad(slotPane, 0);
        itemBoxInfo_slotLabelTop = c7;
        GXColorS10 c8 = PaneMatGetS16Quad(slotPane, 1);
        itemBoxInfo_slotLabelBottom = c8;
        itemBoxInfo_slotValueTop.a = itemBoxInfo_slotLabelTop.a;
        itemBoxInfo_slotValueBottom.a = itemBoxInfo_slotLabelBottom.a;

        nw4r::lyt::Pane* namePane = mpLayout->GetRootPane()->FindPaneByName("txt_value02", true);
        GXColorS10 c9 = PaneMatGetS16Quad(namePane, 0);
        itemBoxInfo_nameLabelTop = c9;
        GXColorS10 c10 = PaneMatGetS16Quad(namePane, 1);
        itemBoxInfo_nameLabelBottom = c10;
        itemBoxInfo_nameValueTop.a = itemBoxInfo_nameLabelTop.a;
        itemBoxInfo_nameValueBottom.a = itemBoxInfo_nameLabelBottom.a;

        StampSlotTex();

        mpLayout->GetRootPane()->FindPaneByName("nul_para_01", true)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("nul_para_30", true)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("nul_para_60", true)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("nul_para_80", true)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("nul_para_700", true)->SetVisible(true);
        mpLayout->GetRootPane()->FindPaneByName("nul_eth", true)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("nul_infbcln01", true)->SetVisible(false);
        mpLayout->GetRootPane()->FindPaneByName("nul_infbcln700", true)->SetVisible(true);
        mpLayout->GetRootPane()->FindPaneByName("nul_scnd", true)->SetVisible(false);

        nw4r::lyt::Pane* cacheRoot = mpLayout->GetRootPane();
        mSlotPane0 = cacheRoot->FindPaneByName("txt_value703", true);
        mSlotPane1 = cacheRoot->FindPaneByName("txt_para703", true);
        mSlotPane2 = cacheRoot->FindPaneByName("txt_value704", true);
        mSlotPane3 = cacheRoot->FindPaneByName("txt_para704", true);
        mSlotPane4 = cacheRoot->FindPaneByName("txt_value705", true);
        mSlotPane5 = cacheRoot->FindPaneByName("txt_para705", true);
        mSlotPane6 = cacheRoot->FindPaneByName("txt_value708", true);
        mSlotPane7 = cacheRoot->FindPaneByName("txt_para708", true);
        mSlotPane8 = cacheRoot->FindPaneByName("txt_value710", true);
        mSlotPane9 = cacheRoot->FindPaneByName("txt_para710", true);
        mSlotPane10 = cacheRoot->FindPaneByName("txt_value706", true);
        mSlotPane11 = cacheRoot->FindPaneByName("txt_para706", true);
        mSlotPane12 = cacheRoot->FindPaneByName("txt_value712", true);
        mSlotPane13 = cacheRoot->FindPaneByName("txt_para713", true);
        mSlotPane14 = cacheRoot->FindPaneByName("txt_value714", true);
        mSlotPane15 = cacheRoot->FindPaneByName("txt_para716", true);
        mSlotPane16 = cacheRoot->FindPaneByName("txt_value709", true);
        mSlotPane17 = cacheRoot->FindPaneByName("txt_para709", true);
        mSlotPane18 = cacheRoot->FindPaneByName("txt_value715", true);
        mSlotPane19 = cacheRoot->FindPaneByName("txt_para717", true);

        Activate();
        mFileHandle1 = 0;
        mRegion1.validateHeap();
        return true;
    }
    if (mFileHandle2 == fh) {
        mRegion2.createRegion(mtl::MemManager::getHandleMEM2(), 0x100,
                                      "CItemBoxInfo2Tex", 1);
        CLayoutRegionScope host(&mRegion2);
        u8* texData = mFileHandle2->getData();
        mtl::MemManager::setMemInitFlag(false);
        nw4r::lyt::ArcResourceAccessor* acc2 = CLibLayout::createArcResourceAccessor();
        mTexArcResAcc = acc2;
        acc2->Attach(texData, "arc");
        Activate();
        mFileHandle2 = 0;
        mRegion2.validateHeap();
        return true;
    }
    return false;
}

